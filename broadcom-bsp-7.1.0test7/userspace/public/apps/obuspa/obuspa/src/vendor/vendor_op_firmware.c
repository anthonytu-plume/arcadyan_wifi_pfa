/* 
 * <:copyright-BRCM:2025:proprietary:standard
 * 
 *    Copyright (c) 2025 Broadcom 
 *    All Rights Reserved
 * 
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 * 
 *  Except as expressly set forth in the Authorized License,
 * 
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 * 
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 * 
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 */


/**
 * \file vendor_op_firmware.c
 *
 * Implements the Device.DeviceInfo.FirmwareImage.{i}.Download()
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <pthread.h>
#include <openssl/evp.h>
#include <errno.h>
#include <time.h>
#include <unistd.h>
#include <stdint.h>

#include "usp_err_codes.h"
#include "vendor_defs.h"
#include "vendor_api.h"
#include "usp_api.h"
#include "usp_log.h"
#include "data_model.h"
#include "msg_handler.h"
#include "bdk_usp.h"
#include "vendor_op_firmware.h"
#include "bcm_webproto.h"

#include "bcm_flashutil.h"
#include "bcm_imgutil_api.h"
#include "bcm_imgutil.h"
#include "bcm_boardutils.h"
#include "bcm_ulog.h"
#include "bcm_retcodes.h"
#include "cms_util.h"
#include "cms_msg_usp.h"
#include "cms_mdm.h"
#include "cms_obj.h"
#include "mdm_object.h"
#include "bcm_zbus_intf.h"


// Defined in retry_wait.c.  For random number generation.
extern unsigned GenerateSeed(void);

// Defined in userspace/private/libs/cms_core/linux/device2/rut2_firmware.c
extern CmsRet rutFwImg_updateFirmwareObject(eFileType efileType);
extern CmsRet rutFwImg_getAlternFwObj(MdmPathDescriptor *pathDesc,
                                      Dev2FirmwareImageObject **fwObj);

// in src/vendor/device_request.c
CmsRet getRequestObjByInstance(int instance, Dev2LocalagentRequestObject **reqObj);

// in vendor_op_configfile.c
extern void saveVendorConfigFileInfoToScratchPad(void);

// In bdk_main.c
BcmRet msgHandle_init(CmsEntityId eid, void **msgHandle);

VendorDownloadState gDownloadState;  // global var for the download state
VendorActivateState gActivateState;  // global var for the activate state


// hooks needed by bcm_webproto, defined in vendor_httpDownload.c
WebprotoCB downloadWebprotoCB;
extern const char *webproto_getRedirectUrl(void);
extern CmsRet webproto_getFault(void);
extern void webproto_setFault(CmsRet fault);


// Forward declarations
int   startDownload_parent(void);
void *startDownload_child(void *arg);
int   startActivate_parent(void);
void *startActivate_child(void *arg);
static UINT32 checkCommandOnAlternPart(int requestInstance);
static UINT32 getInstanceFromCmdStr(const char *cmd);



/* callback routine for agent when receiving FirmwareDownload command */
// int vendorFirmwareDownloadCb(dm_req_t *req, kv_vector_t *input_args, kv_vector_t *output_args)
// USP TR181 says this command is ASYNC, so we just start the download here but
// do not wait for completion.  Upon completion, obuspa must generate a
// TransferComplete event.
int vendorFirmwareDownloadCb(dm_req_t *req, kv_vector_t *input_args, int instance)
{
   bool boolval = 0;
   int  uspErr = USP_ERR_OK;

   bcmuLog_notice("Entered: request instance=%d (current status=%d)",
                 instance, gDownloadState.status);

   // According to TR-369 Section 9.7.5 Concurrent Operations, device must not
   // cancel an operation in progress unless explicitly told to do so by
   // controller.  So we reject a new download operation request if there is
   // one in progress already.
   // Atomically claim the slot (check-then-set in one step) so two concurrent
   // USP Operate() entry points cannot both see status==0 and proceed.
   if (!__sync_bool_compare_and_swap(&gDownloadState.status, 0, 1))
   {
      bcmuLog_error("Already a download in progress! status=%d (isFirmware=%d, isConfigFile=%d)",
                    gDownloadState.status,
                    gDownloadState.isFirmwareDownload,
                    gDownloadState.isConfigFileRestore);
      return USP_ERR_RESOURCES_EXCEEDED;
   }

   // Maybe the obuspa core code already checks this, but oh well, we also
   // check it in the vendor code.
   // get RequestObj, look at command path, and make sure it is pointing to
   // the alternate partition (not the active partition).
   {
      UINT32 cmdPart = checkCommandOnAlternPart(instance);
      if (cmdPart == 0)
      {
         gDownloadState.status = 0;  // release the slot claimed above
         return USP_ERR_INVALID_ARGUMENTS;
      }
   }

   gDownloadState.isFirmwareDownload = 1;
   gDownloadState.uspErr = 0;
   memset(gDownloadState.errMsg, 0, sizeof(gDownloadState.errMsg));
   gDownloadState.requestInstance = instance;

   // copy input params to gDownloadState.
   // There are no output arguments for this operation.
   memset(&(gDownloadState.body), 0, sizeof(gDownloadState.body));

    /* Get input values from the input_args URL, autoactive, username,.... */
    strncpy(gDownloadState.body.url, USP_ARG_Get(input_args, "URL", ""),
            sizeof(gDownloadState.body.url)-1);
    USP_ARG_GetBool(input_args, "AutoActivate", 0, &boolval);
    gDownloadState.body.autoActivate = (UBOOL8) boolval;
    strncpy(gDownloadState.body.username, USP_ARG_Get(input_args, "Username", ""),
            sizeof(gDownloadState.body.username)-1);
    strncpy(gDownloadState.body.password, USP_ARG_Get(input_args, "Password", ""),
            sizeof(gDownloadState.body.password)-1);
    USP_ARG_GetUnsigned(input_args, "FileSize", 0, &(gDownloadState.body.fileSize));
    strncpy(gDownloadState.body.checkSumAlgorithm, USP_ARG_Get(input_args, "CheckSumAlgorithm", ""),
            sizeof(gDownloadState.body.checkSumAlgorithm)-1);
    strncpy(gDownloadState.body.expectedCheckSum, USP_ARG_Get(input_args, "CheckSum", ""),
            sizeof(gDownloadState.body.expectedCheckSum)-1);

    bcmuLog_debug("args: URL=%s autoActivate=%d username=%s password=%s filesize=%d checkSumAlgo=%s checkSum=%s",
                  gDownloadState.body.url, gDownloadState.body.autoActivate,
                  gDownloadState.body.username[0] != '\0' ? "<provided>" : "<empty>",
                  gDownloadState.body.password[0] != '\0' ? "***" : "<empty>",
                  gDownloadState.body.fileSize,
                  gDownloadState.body.checkSumAlgorithm,
                  gDownloadState.body.expectedCheckSum);

    // Start the download process.
    uspErr = startDownload_parent();

   // Due to above issue, AutoActivate=TRUE is problematic.
   // Better to not auto activate, so obuspa can definitely send the TransferComplete, and then
   // the controller can reboot the system.
   if (uspErr == USP_ERR_OK)
   {
      USP_SIGNAL_OperationStatus(instance, MDMVS_ACTIVE);
   }
   else
   {
      USP_SIGNAL_OperationStatus(instance, MDMVS_ERROR);
   }
   return uspErr;
}

static char *getParamValueFromArgs(kv_vector_t *input_args, const char *param)
{
   int i;
   kv_pair_t *kv;

   for (i=0; i < input_args->num_entries; i++)
   {
        kv = &(input_args->vector[i]);
        if (cmsUtl_strcmp(kv->key, param) == 0)
        {
           return kv->value;
        }
   }
   return NULL;
}

// callback function for Firmware.{i}.Activate() command.
// This is an ASYNC command.
int vendorFirmwareActivateCb(dm_req_t *req, kv_vector_t *input_args, int instance)
{
   int  uspErr = USP_ERR_OK;
   char *valuePtr = NULL;

   bcmuLog_notice("Entered: request instance=%d (current status=%d)",
                 instance, gActivateState.status);

   if (gActivateState.status != 0)
   {
      bcmuLog_error("Already an Activate command in progress! status=%d", gActivateState.status);
      return USP_ERR_RESOURCES_EXCEEDED;
   }

   // Maybe the obuspa core code already checks this, but oh well, we also
   // check it in the vendor code.
   // get RequestObj, look at command path, and make sure it is pointing to
   // the alternate partition (not the active partition).
   gActivateState.fwInstance = checkCommandOnAlternPart(instance);
   if (gActivateState.fwInstance == 0)
   {
      return USP_ERR_INVALID_ARGUMENTS;
   }

   gActivateState.status = 1;  // consider it running right after the check
   gActivateState.requestInstance = instance;


    // Get input values from the input_args.  USP_ARG_Getxxx cannot handle
    // instance numbers, and we only support TimeWindow.1. so use our own
    // param extraction function.
    valuePtr = getParamValueFromArgs(input_args, "TimeWindow.1.Start");
    if (valuePtr)
       gActivateState.body.start = atoi(valuePtr);

    valuePtr = getParamValueFromArgs(input_args, "TimeWindow.1.End");
    if (valuePtr)
       gActivateState.body.end = atoi(valuePtr);

    valuePtr = getParamValueFromArgs(input_args, "TimeWindow.1.MaxRetries");
    if (valuePtr)
       gActivateState.body.maxRetries = atoi(valuePtr);

    valuePtr = getParamValueFromArgs(input_args, "TimeWindow.1.Mode");
    if (valuePtr)
       strncpy(gActivateState.body.mode, valuePtr, sizeof(gActivateState.body.mode)-1);

    valuePtr = getParamValueFromArgs(input_args, "TimeWindow.1.UserMessage");
    if (valuePtr)
       strncpy(gActivateState.body.userMessage, valuePtr, sizeof(gActivateState.body.userMessage)-1);

    bcmuLog_debug("args: start=%d end=%d maxRetries=%d mode=%s",
                  gActivateState.body.start, gActivateState.body.end,
                  gActivateState.body.maxRetries, gActivateState.body.mode);

   // Start the download process.
   uspErr = startActivate_parent();

   if (uspErr == USP_ERR_OK)
   {
      USP_SIGNAL_OperationStatus(instance, MDMVS_ACTIVE);
   }
   else
   {
      USP_SIGNAL_OperationStatus(instance, MDMVS_ERROR);
   }
   return uspErr;
}


#ifdef later
// Add support for restart later if needed.
int vendorFirmwareActivateRestartCb(dm_req_t *req, int instance,
                          bool *is_restart, int *err_code, char *err_msg, int err_msg_len,
                          kv_vector_t *output_args)
{

   return 0;
}
#endif


// Verify the command is on the alternate (not active partition).
// Both the Download and Activate command can only be called on the alternate partition.
// Return 0 on error, otherwise, return the alternate partition number (1 or 2),
// which is the same as the instance number.
UINT32 checkCommandOnAlternPart(int requestInstance)
{
   CmsRet r2;
   Dev2LocalagentRequestObject *reqObj = NULL;
   UINT32 activePart = (UINT32) getBootPartition();
   UINT32 cmdPart = 0;

   r2 = getRequestObjByInstance(requestInstance, &reqObj);
   if (r2 != CMSRET_SUCCESS)
   {
      bcmuLog_error("Could not find requestObj instance %d", requestInstance);
      return 0;
   }

   // get the partition/instance number from the command
   cmdPart = getInstanceFromCmdStr(reqObj->command);
   if (cmdPart == 0)  // not a valid instance number, indicates error
   {
      bcmuLog_error("bad command path %s (instance %d)",
                    reqObj->command, requestInstance);
      cmsObj_free((void **)&reqObj);
      return 0;
   }
   cmsObj_free((void **)&reqObj);
   bcmuLog_debug("activepart %d cmdPart=%d", activePart, cmdPart);
   if (cmdPart == activePart)
   {
      bcmuLog_error("Cannot download/activate on active partition (%d)",
                    activePart);
      return 0;
   }

   return cmdPart;
}

// This is a specialized helper function to extract the instance number from
// a command string that looks like:
// Device.DeviceInfo.FirmwareImage.1.Download()
UINT32 getInstanceFromCmdStr(const char *cmd)
{
   char *cmd2;
   char *p = NULL;
   int instance = 0;

   if (cmd == NULL)
   {
      bcmuLog_error("NULL cmd str");
      return 0;  // 0 is an invalid instance number
   }
   cmd2 = cmsMem_strdup(cmd);

   bcmuLog_notice("Entered: %s", cmd);
   p = strrchr(cmd2, '.');
   if (p == NULL)
   {
      bcmuLog_error("Bad command str %s", cmd);
      cmsMem_free(cmd2);
      return 0;
   }
   *p = '\0';

   // back up one more dot to right before the instance number
   p = strrchr(cmd2, '.');
   if (p == NULL)
   {
      bcmuLog_error("Bad cmd2 %s", cmd2);
      cmsMem_free(cmd2);
      return 0;
   }

   p++;
   instance = atoi(p);
   cmsMem_free(cmd2);
   return ((UINT32) instance);
}

/* vendor_init calls this func to register FirmwareImage.Download op to obuspa 
 * When this command is received from the controller, obuspa will call the registered callback
 * vendorFirmwareDownloadCb() with request along with the input_args to handle the operation.
 */
int vendorRegisterOpFirmware(void)
{
   int err = USP_ERR_OK;
   static char *firmwareDownloadCmd = "Device.DeviceInfo.FirmwareImage.{i}.Download()";
   static char *firmwareActivateCmd = "Device.DeviceInfo.FirmwareImage.{i}.Activate()";
   static char *firmwareDownloadInputArgs[] =
      {"URL", "AutoActivate", "Username", "Password", "FileSize",
       "CheckSumAlgorithm", "CheckSum"};
   static char *firmwareActivateInputArgs[] =
      {"TimeWindow.{i}.Start", "TimeWindow.{i}.End", "TimeWindow.{i}.Mode",
       "TimeWindow.{i}.UserMessage", "TimeWindow.{i}.MaxRetries"};

   /* Register Firmware Download command:  */
   err |= USP_REGISTER_AsyncOperation(firmwareDownloadCmd,
                                      vendorFirmwareDownloadCb, NULL);
   err |= USP_REGISTER_AsyncOperation_MaxConcurrency(firmwareDownloadCmd,1);   
   err |= USP_REGISTER_OperationArguments(firmwareDownloadCmd,
                                      firmwareDownloadInputArgs,
                                      NUM_ELEM(firmwareDownloadInputArgs),
                                      NULL, 0);
   if (err != USP_ERR_OK)
   {
      bcmuLog_error("Failed to register Download cmd, err=%d", err);
      return err;
   }

   /* Register Firmware Activate command:  */
   err |= USP_REGISTER_AsyncOperation(firmwareActivateCmd,
                                      vendorFirmwareActivateCb, NULL);
   err |= USP_REGISTER_AsyncOperation_MaxConcurrency(firmwareActivateCmd,1);   
   err |= USP_REGISTER_OperationArguments(firmwareActivateCmd,
                                      firmwareActivateInputArgs,
                                      NUM_ELEM(firmwareActivateInputArgs),
                                      NULL, 0);
   if (err != USP_ERR_OK)
   {
      bcmuLog_error("Failed to register Activate cmd, err=%d", err);
      return err;
   }

   // TransferComplete event is registered in vendorRegisterOpLocalAgent

   // initialize our download state struct
   memset(&gDownloadState, 0, sizeof(gDownloadState));
   gDownloadState.magicId = WEBPROTO_MAGICID_VENDOR_DLSTATE;

   OpenSSL_add_all_digests();  // for download chksum

   // initialize our activate state struct
   memset(&gActivateState, 0, sizeof(gActivateState));
   gActivateState.magicId = WEBPROTO_MAGICID_VENDOR_ACTIVATE_STATE;

   // set callback funcs needed by libbcm_webproto.  Each instance of the
   // child thread will register and unregister.
   memset(&downloadWebprotoCB, 0, sizeof(downloadWebprotoCB));
   cmsTmr_init(&(downloadWebprotoCB.tmrHandle));
   downloadWebprotoCB.listeners = NULL;
   downloadWebprotoCB.getAcsUrl = webproto_getAcsUrl;
   downloadWebprotoCB.getRedirectUrl = webproto_getRedirectUrl;
   downloadWebprotoCB.getFault = webproto_getFault;
   downloadWebprotoCB.setFault = webproto_setFault;
   downloadWebprotoCB.getWanState = getWanState;
   downloadWebprotoCB.isTimeSynchronized = isTimeSynchronized;
   downloadWebprotoCB.establishConnection = www_EstablishConnection;

   return err;
}


void processUspTestDownload(CmsMsgHeader *msg)
{
   UspTestDownloadMsgBody *body = (UspTestDownloadMsgBody *)(msg+1);
   
   // See comments in vendorFirmwareDownloadCb.  Atomically claim the slot.
   if (!__sync_bool_compare_and_swap(&gDownloadState.status, 0, 1))
   {
      bcmuLog_error("Already a download in progress! status=%d", gDownloadState.status);
      return;
   }

   cmsLog_notice("Entered: url=%s autoActivate=%d username=%s password=%s fileSize=%d checksumAlgo=%s expectedChecksum=%s",
                body->url, body->autoActivate, body->username, body->password,
                body->fileSize, body->checkSumAlgorithm, body->expectedCheckSum);

   memcpy(&(gDownloadState.body), body, sizeof(gDownloadState.body));

   startDownload_parent();
   return;
}


void processUspTestActivate(CmsMsgHeader *msg)
{
   UspTestActivateMsgBody *body = (UspTestActivateMsgBody *)(msg+1);

   // See comments in vendorFirmwareActivateCb
   if (gActivateState.status != 0)
   {
      bcmuLog_error("Already an Activate in progress! status=%d", gActivateState.status);
      return;
   }

   gActivateState.status = 1;  // consider it running right after the check

   // in test mode, automatically fill in for caller.
   {
      UINT32 activePart = (UINT32) getBootPartition();
      gActivateState.fwInstance = (activePart == 1) ? 2 : 1;
   }

   bcmuLog_debug("got args: start=%d end=%d maxRetries=%d mode=%s fwInstance=%d",
                  body->start, body->end, body->maxRetries, body->mode,
                  gActivateState.fwInstance);

   memcpy(&(gActivateState.body), body, sizeof(gActivateState.body));

   startActivate_parent();
   return;
}


int startDownload_parent()
{
   pthread_attr_t attr;
   int rc;
   int uspErr = USP_ERR_OK;

   // create pthread to do the acutal download.  
   // The child thread will ASYCHRONOUSLY do the download, write the image, and generate 
   // the TransferComplete event.
   // Thread is in "detached" state, meaning resources will be freed when thread
   // exits.  No need for parent to pthread_join.
   pthread_attr_init(&attr);
   pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
   rc = pthread_create(&(gDownloadState.pthreadId), &attr, startDownload_child, NULL);
   if (rc != 0)
   {
      bcmuLog_error("pthread_create failed, errno=%d", errno);
      gDownloadState.status = 0;
      uspErr = USP_ERR_INTERNAL_ERROR;
   }

   bcmuLog_debug("Exit: uspErr=%d", uspErr);
   return uspErr;
}

int startActivate_parent()
{
   pthread_attr_t attr;
   int rc;
   int uspErr = USP_ERR_OK;

   // create pthread to do the actual activation.  Activation may be immediate
   // or time delayed.
   // Thread is in "detached" state, meaning resources will be freed when thread
   // exits.  No need for parent to pthread_join.
   pthread_attr_init(&attr);
   pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
   rc = pthread_create(&(gActivateState.pthreadId), &attr, startActivate_child, NULL);
   if (rc != 0)
   {
      bcmuLog_error("pthread_create failed, errno=%d", errno);
      gActivateState.status = 0;
      uspErr = USP_ERR_INTERNAL_ERROR;
   }

   bcmuLog_debug("Exit: uspErr=%d", uspErr);
   return uspErr;
}


/*************************************************************************
 *
 * This next section is code for the child thread for the Activate command.
 *
 *************************************************************************/

// forward decl
static int sleepWithCancelCheck(void *msgHandle, UINT32 timeoutSecs, UINT32 fwInstance);
static int delayInTimeWindow(void);
static void setBootFirmwarePtrAndReboot(int requestInstance, UINT32 fwInstance);


void *startActivate_child(void *arg __attribute__((unused)))
{
   cmsLog_notice("Entered:");

   if (gActivateState.msgHandle != NULL)
   {
      bcmuLog_error("previous msgHandle still open!  (should have been closed).");
      USP_SIGNAL_OperationComplete(gActivateState.requestInstance,
                                   USP_ERR_INTERNAL_ERROR,
                                   "msgHandle still active!", NULL);
      return NULL;
   }

   // Create a msgHandle for use by this activate thread.
   {
      BcmRet r2;
      r2 = msgHandle_init(EID_OBUSPA_ACTIVATE_THREAD, &(gActivateState.msgHandle));
      if (r2 != BCMRET_SUCCESS)
      {
         bcmuLog_error("Could not init msgHandle, r2=%d", r2);
         USP_SIGNAL_OperationComplete(gActivateState.requestInstance,
                                      USP_ERR_INTERNAL_ERROR,
                                      "Could not init msgHandle", NULL);
         goto activate_child_exit;
      }
      bcmuLog_notice("created thread msgHandle");
   }

   // Before writing to DevInfo MDM, we must register our msgHandle so 
   // CMS messages to/from remote_objd will work correctly.
   cmsMdm_registerThreadMsgHandle(TRUE, gActivateState.msgHandle);

   if (!cmsUtl_strcmp(gActivateState.body.mode, MDMVS_ANYTIME))
   {
      int waitResult;
      printf("obuspa: activate firmware partition %d in [%d=%d] seconds (req %d)\n",
              gActivateState.fwInstance,
              gActivateState.body.start,
              gActivateState.body.end,
              gActivateState.requestInstance);
      fflush(stdout);

      // Delay a random amount of time in time window, while looking for
      // a possible CANCEL msg.
      waitResult = delayInTimeWindow();
      if (waitResult == 1)
      {
         printf("obuspa: mark request %d as CANCELLED\n", gActivateState.requestInstance);
         USP_SIGNAL_OperationComplete(gActivateState.requestInstance,
                                      USP_ERR_COMMAND_CANCELLED,
                                      "command cancelled", NULL);
         goto activate_cancel_exit;
      }
      else if (waitResult < 0)
      {
         bcmuLog_error("Activate delay aborted due to IPC communication failure");
         USP_SIGNAL_OperationComplete(gActivateState.requestInstance,
                                      USP_ERR_INTERNAL_ERROR,
                                      "IPC communication failure during activate delay", NULL);
         goto activate_cancel_exit;
      }

      setBootFirmwarePtrAndReboot(gActivateState.requestInstance,
                                  gActivateState.fwInstance);
      // if above is successful, won't get here
      USP_SIGNAL_OperationComplete(gActivateState.requestInstance,
                                   USP_ERR_INTERNAL_ERROR,
                                   "Internal error", NULL);
   }
   else if (!cmsUtl_strcmp(gActivateState.body.mode, MDMVS_IMMEDIATELY))
   {
      printf("obuspa: activate firmware partition %d in %d seconds\n",
              gActivateState.fwInstance,
              VENDOR_DOWNLOAD_ACTIVATE_DELAY);
      fflush(stdout);

      setBootFirmwarePtrAndReboot(gActivateState.requestInstance,
                                  gActivateState.fwInstance);
      // if above is successful, won't get here
      USP_SIGNAL_OperationComplete(gActivateState.requestInstance,
                                   USP_ERR_INTERNAL_ERROR,
                                   "Internal error", NULL);
   }
   else if (!cmsUtl_strcmp(gActivateState.body.mode, MDMVS_WHENIDLE))
   {
      bcmuLog_error("Activate firmwareImage When Idle is not supported...");
      // Software integrator needs to implement a functiion that determines
      // when the system is idle.  Then here, just do a loop where we check
      // for idle and do the same actions as immediate activate.
      USP_SIGNAL_OperationComplete(gActivateState.requestInstance,
                                   USP_ERR_INVALID_COMMAND_ARGS,
                                   "WhenIdle not supported", NULL);
   }
   else if (!cmsUtl_strcmp(gActivateState.body.mode, MDMVS_CONFIRMATIONNEEDED))
   {
      bcmuLog_error("Activate firmwareImage after User Confirmation is not supported...");
      // Software integrator needs to display the confirmation msg to the user
      // and wait for permission.
      USP_SIGNAL_OperationComplete(gActivateState.requestInstance,
                                   USP_ERR_INVALID_COMMAND_ARGS,
                                   "UserConfirmation not supported", NULL);
   }
   else
   {
      bcmuLog_error("Unsupported activate mode %s", gActivateState.body.mode);
      USP_SIGNAL_OperationComplete(gActivateState.requestInstance,
                                   USP_ERR_INVALID_COMMAND_ARGS,
                                   "invalid mode", NULL);
   }

   // If we get here, there was an error and we did not reboot the system.
   // Clean up and exit child thread.

activate_cancel_exit:
   // unregister this msgHandle and close it.
   cmsMdm_registerThreadMsgHandle(FALSE, gActivateState.msgHandle);
   cmsMsg_cleanup(&(gActivateState.msgHandle));

activate_child_exit:
   // Child thread is done.  Reset all shared fields BEFORE releasing status,
   // otherwise the DM thread may observe status==0, repopulate body, and have
   // it wiped by us.  No need to collect/join (thread is detached).
   gActivateState.requestInstance = 0;
   gActivateState.fwInstance = 0;
   memset(&(gActivateState.body), 0, sizeof(gActivateState.body));
   __sync_synchronize();
   gActivateState.status = 0;

   return NULL;
}

// Sleep for timeoutSecs seconds, while listening for a Cancel message.
// If any unexpected message is received, log it, discard it, and resume
// sleeping for the remainder of the timeout window.
// Returns:
//   0 : Timeout elapsed successfully without cancellation.
//   1 : Cancel command received.
//  -1 : Fatal IPC error encountered on msgHandle; abort wait immediately.
static int sleepWithCancelCheck(void *msgHandle, UINT32 timeoutSecs, UINT32 fwInstance)
{
   struct timespec startTs, nowTs;
   uint64_t totalMs;
   uint64_t elapsedMs = 0;
   UINT32 unexpMsgCount = 0;
   CmsMsgHeader *msg = NULL;
   BcmRet ret;
   int rc = 0;

   if (timeoutSecs == 0)
      return 0;

   // Using uint64_t prevents 32-bit integer overflow and wrap-around infinite loop
   totalMs = (uint64_t)timeoutSecs * 1000;

   clock_gettime(CLOCK_MONOTONIC, &startTs);

   while (elapsedMs < totalMs)
   {
      uint64_t remainingMs64 = totalMs - elapsedMs;
      UINT32 remainingMs = (remainingMs64 > UINT32_MAX) ? UINT32_MAX : (UINT32)remainingMs64;

      ret = cmsMsg_receiveWithTimeout(msgHandle, &msg, remainingMs);
      if (ret == BCMRET_SUCCESS)
      {
         if (msg != NULL)
         {
            if (msg->type == (CmsMsgType) CMS_MSG_USP_CANCEL_COMMAND)
            {
               printf("obuspa: activate firmware on partition %d cancelled.\n",
                      fwInstance);
               fflush(stdout);
               rc = 1;
               goto out;
            }
            else
            {
               // Fixed (0x%x) format typo, and rate-limit logs to prevent log flooding
               if (unexpMsgCount < 5)
               {
                  bcmuLog_error("Received unexpected msgType 0x%x from %d (0x%x), ignoring and resuming sleep",
                                msg->type, msg->src, msg->src);
               }
               else if (unexpMsgCount == 5)
               {
                  bcmuLog_error("Too many unexpected messages (%u), suppressing further error logs",
                                unexpMsgCount + 1);
               }
               unexpMsgCount++;
            }
            CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
         }
      }
      else if (ret != BCMRET_TIMED_OUT)
      {
         /*
          * A non-timeout error (e.g. BCMRET_DISCONNECTED, BCMRET_INTERNAL_ERROR)
          * indicates an unrecoverable IPC communication failure on msgHandle.
          *
          * Under Broadcom CMS/BDK architecture, msgHandle is not only used for
          * receiving cancellation messages, but is also registered with the MDM
          * subsystem (via cmsMdm_registerThreadMsgHandle) for remote MDM access.
          * If msgHandle is broken, any subsequent MDM operations required for reboot
          * (such as cmsObj_get/set on Dev2DeviceInfoObject) will inevitably fail.
          *
          * CRITICAL: We MUST NOT return 0 or proceed to setBootFirmwarePtrAndReboot(),
          * as that would cause an unexpected premature reboot outside the maintenance
          * window or leave the system in an inconsistent state.
          * Instead, we fail-safe by setting rc = -1 to abort the activate
          * sequence and signal USP_ERR_INTERNAL_ERROR to the USP Controller.
          */
         bcmuLog_error("cmsMsg_receiveWithTimeout failed (ret=%d), aborting activate delay", ret);
         rc = -1;
         goto out;
      }

      clock_gettime(CLOCK_MONOTONIC, &nowTs);
      {
         int64_t secDiff = (int64_t)nowTs.tv_sec - startTs.tv_sec;
         long nsecDiff = nowTs.tv_nsec - startTs.tv_nsec;
         if (nsecDiff < 0)
         {
            secDiff -= 1;
            nsecDiff += 1000000000L;
         }
         if (secDiff < 0)
         {
            elapsedMs = 0;
         }
         else
         {
            // Cast secDiff to int64_t to prevent signed 32-bit multiplication overflow
            elapsedMs = (uint64_t)(secDiff * 1000 + nsecDiff / 1000000);
         }
      }
   }

out:
   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
   return rc;
}

// Delay for a random amount of time in time window, and also listen for
// a Cancel message in msgHandle.
// Returns:
//   0 : Completed successfully.
//   1 : Cancelled.
//  -1 : IPC communication failure.
static int delayInTimeWindow(void)
{
   UINT32 start = gActivateState.body.start;
   UINT32 end = gActivateState.body.end;
   UINT32 randSecs;
   int rc = 0;

   bcmuLog_notice("Entered: time window [%d - %d]", start, end);

   // First sleep for start seconds, while checking for cancel message.
   rc = sleepWithCancelCheck(gActivateState.msgHandle, start, gActivateState.fwInstance);
   if (rc != 0)
      return rc;

   if (end <= start)
   {
      bcmuLog_error("Invalid time window [%d - %d], skipping random delay", start, end);
      return 0;
   }
   // Sleep for random (end-start) secs, while checking for cancel message.
   randSecs = GenerateSeed() % (end-start);
   if (randSecs >= (end-start))
      randSecs = end-start-1;
   if (randSecs < 1)
      randSecs = 1;
   bcmuLog_debug("[%d - %d] => window size %d randSecs %d",
       start, end, (end-start), randSecs);

   rc = sleepWithCancelCheck(gActivateState.msgHandle, randSecs, gActivateState.fwInstance);

   return rc;
}

void setBootFirmwarePtrAndReboot(int requestInstance, UINT32 fwInstance)
{
   MdmPathDescriptor pathDesc = EMPTY_PATH_DESCRIPTOR;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2DeviceInfoObject *devInfoObj = NULL;
   char *bootFullpath = NULL;
   BcmRet ret;

   ret = cmsObj_get_wrapper(mdmoid_dev2_device_info, &iidStack, 0,
                    (void **) &devInfoObj);
   if (ret != BCMRET_SUCCESS)
   {
      cmsLog_error("Could not get DeviceInfo obj! ret=%d", ret);
      return;
   }

   // form new bootFirmwareImage fullpath
   pathDesc.oid = mdmoid_dev2_firmware_image;
   PUSH_INSTANCE_ID(&(pathDesc.iidStack), fwInstance);
   cmsMdm_pathDescriptorToFullPathNoEndDot(&pathDesc, &bootFullpath);
   bcmuLog_debug("Orig bootfirmware %s new bootfirmware %s",
                 devInfoObj->bootFirmwareImage, bootFullpath);
   CMSMEM_REPLACE_STRING_FLAGS(devInfoObj->bootFirmwareImage, bootFullpath, 0);
   CMSMEM_FREE_BUF_AND_NULL_PTR(bootFullpath);

   // set deviceInfoObj and free
   // Since this code only runs in BDK (distributed MDM), and we know this
   // object is in devinfo component, do the setObj and saveConfig in 1 step.
   ret = cmsObj_setFlags(devInfoObj, &iidStack, ZBUS_FLAG_SAVE_ON_SUCCESS);
   cmsObj_free((void **) &devInfoObj);
   if (ret != BCMRET_SUCCESS)
   {
      cmsLog_error("set of DeviceInfo obj failed, ret=%d", ret);
      return;
   }

   USP_SIGNAL_OperationComplete(gActivateState.requestInstance,
                                USP_ERR_OK, NULL, NULL);

   // Just a short sleep to allow obuspa to react to command complete.
   sleep(VENDOR_DOWNLOAD_ACTIVATE_DELAY);
#ifdef SUPPORT_FW_UPGRADE_WDT
   bcmUtl_startRebootWatchdog();
#endif
   bcmUtl_loggedBusybox_reboot("obuspa", REBOOT_REASON_SOFTWARE_UPGRADE);
   // if reboot is successful, won't get here.
   return;
}


/*************************************************************************
 *
 * Everything from this point to the end of the file is code executed by
 * the child download thread.
 *
 *************************************************************************/

// forward declarations for this section
CmsImageFormat downloadComplete(const char *buf, UINT32 bufLen);
int downloadComplete_configFile(const char *buf, UINT32 bufLen);
int downloadComplete_firmwareImage(const char *buf, UINT32 bufLen);
static void calcCheckSum(void);
static void writeCheckSumIntoMdm(void);

extern void downloadStart(void *handle);

// Use low level format func for time_t instead of UINT32
CmsRet oalTms_getXSIDateTime(time_t t, char *buf, UINT32 bufLen);

void *startDownload_child(void *arg __attribute__((unused)))
{
   CmsImageFormat format = CMS_IMAGE_FORMAT_INVALID;

   cmsLog_notice("Entered:");

   if (gDownloadState.msgHandle != NULL)
   {
      bcmuLog_error("previous msgHandle still open!  (should have been closed).");
      USP_SIGNAL_OperationComplete(gDownloadState.requestInstance,
                                   USP_ERR_INTERNAL_ERROR,
                                   "msgHandle still active!", NULL);
      return NULL;
   }

   // Create a msgHandle for use by this download thread.
   {
      BcmRet r2;
      r2 = msgHandle_init(EID_OBUSPA_DOWNLOAD_THREAD, &(gDownloadState.msgHandle));
      if (r2 != BCMRET_SUCCESS)
      {
         bcmuLog_error("Could not init msgHandle");
         snprintf(gDownloadState.errMsg, sizeof(gDownloadState.errMsg), "internal error");
         gDownloadState.uspErr = USP_ERR_COMMAND_FAILURE;
         return CMS_IMAGE_FORMAT_INVALID;
      }
      bcmuLog_notice("created thread msgHandle");
   }

   // Before writing to DevInfo MDM, we must register our msgHandle so 
   // CMS messages to/from remote_objd will work correctly.
   cmsMdm_registerThreadMsgHandle(TRUE, gDownloadState.msgHandle);

   // Each thread must register the callbacks because bcm_webproto looks up
   // the appCB by threadId
   webproto_setCallbacksForThread(&downloadWebprotoCB);

   gDownloadState.startTime = time(NULL);

   // schedule downloadStart to be called very soon (20ms)
   // This is just the weird way to get the state machine to do something.
   cmsTmr_set(downloadWebprotoCB.tmrHandle, downloadStart, (void *)&gDownloadState, 20, "downloadStart");

   // Do the download in an eventLoop/state machine
   vendor_up_down_eventLoop(&downloadWebprotoCB, &(gDownloadState.status));
   cmsLog_notice("eventLoop returned with uspErr=%d", gDownloadState.uspErr);

   gDownloadState.stopTime = time(NULL);

   // Do initial downloadComplete processing (mainly for detecting image format)
   if (gDownloadState.uspErr == USP_ERR_OK)
   {
      format = downloadComplete(gDownloadState.imgBuf, gDownloadState.actualFileSize);
   }

   // Write image to flash and update FirmwareImage objects in MDM, but don't reboot yet.
   if (gDownloadState.uspErr == USP_ERR_OK)
   {
      // Both firmware download and configfile download can do checksum.
      if (!IS_EMPTY_STRING(gDownloadState.body.checkSumAlgorithm) &&
          !IS_EMPTY_STRING(gDownloadState.body.expectedCheckSum))
      {
         calcCheckSum();
      }

      if (format == CMS_IMAGE_FORMAT_BROADCOM)
      {
         // Always write checksum into MDM.  This is mainly for CDRouter tests
         // where there is one test which creates a bad checksum, and then another
         // test with a good image but no checksum.  So we need to clear the bad
         // checksum.  However, this does not cover the case where obuspa
         // downloads an image with bad checksum, and then httpd tries to write a
         // new image with good checksum.  Should be very rare though.  Workaround
         // is to reboot first.
         writeCheckSumIntoMdm();

         // Eventhough we can compare checksum now, we do not do it yet.
         // Write the image into the flash (as if we are doing a real
         // incremental write).  downloadComplete_firmwareImage and
         // stl_dev2FirmwareImageObject will verify chksum and update
         // firmware obj status.
         downloadComplete_firmwareImage(gDownloadState.imgBuf, gDownloadState.actualFileSize);
      }
      else if (format == CMS_IMAGE_FORMAT_XML_CFG)
      {
          // do checksum now and set error.
          if (strcasecmp(gDownloadState.body.expectedCheckSum,
                         gDownloadState.body.actualCheckSum))
          {
             bcmuLog_error("failed checksum (algo=%s): expected %s got %s",
                           gDownloadState.body.checkSumAlgorithm,
                           gDownloadState.body.expectedCheckSum,
                           gDownloadState.body.actualCheckSum);
             snprintf(gDownloadState.errMsg, sizeof(gDownloadState.errMsg), "checksum mismatch");
             gDownloadState.uspErr = USP_ERR_COMMAND_FAILURE;
          }
      }
      else
      {
         bcmuLog_error("Unsupported image format %d", format);
         snprintf(gDownloadState.errMsg, sizeof(gDownloadState.errMsg), "Unsupported image format");
         gDownloadState.uspErr = USP_ERR_COMMAND_FAILURE;
      }
   }

   // regardlesss of error, send TransferCompleteEvent
   sendTransferCompleteEvent(gDownloadState.requestInstance,
                             MDMVS_DOWNLOAD,
                             gDownloadState.body.url,
                             gDownloadState.startTime,
                             gDownloadState.stopTime,
                             gDownloadState.uspErr,
                             gDownloadState.errMsg);

   // Update request object
   signalOperationComplete(gDownloadState.requestInstance,
                           gDownloadState.uspErr,
                           gDownloadState.errMsg);

   if (gDownloadState.uspErr == USP_ERR_OK)
   {
      if (format == CMS_IMAGE_FORMAT_BROADCOM)
      {
         if (gDownloadState.body.autoActivate)
         {
            // If autoActivate=TRUE, give obuspa 60 seconds to send the TransferCompleteEvent, and
            // then we reboot the system.  Even if obuspa cannot send it out, 
            // controller will still know upgrade was successful because firmwareChanged=TRUE in the 
            // boot event.
            // autoActivate=TRUE is problematic due to the above timing issue.
            // Better to not use autoActivate, and explicitly activate and reboot.
            printf("obuspa: download complete, image written, rebooting system in %d seconds...\n",
                   VENDOR_DOWNLOAD_REBOOT_DELAY);
            fflush(stdout); fflush(stderr);
            sleep(VENDOR_DOWNLOAD_REBOOT_DELAY);
            printf("obuspa: rebooting system.\n");
            fflush(stdout);
#ifdef SUPPORT_FW_UPGRADE_WDT
            bcmUtl_startRebootWatchdog();
#endif
            bcmUtl_loggedBusybox_reboot("obuspa", REBOOT_REASON_SOFTWARE_UPGRADE);
         }
      }
      else if (format == CMS_IMAGE_FORMAT_XML_CFG)
      {
         printf("obuspa: got config file, rebooting in %d seconds...\n",
                VENDOR_CONFIGFILE_REBOOT_DELAY);
         fflush(stdout); fflush(stderr);

         // In theory, this could still fail, but shouldn't.  Too hard to unwind
         // things at this point.
         saveVendorConfigFileInfoToScratchPad();

         // allow obuspa some time to talk to controller.
         sleep(VENDOR_CONFIGFILE_REBOOT_DELAY);

         downloadComplete_configFile(gDownloadState.imgBuf, gDownloadState.actualFileSize);
         // if above function is successful (which it should be), the system
         // will reboot and we will not reach here.
      }
      else
      {
         // We already checked for this above, so should never get here.
         cmsLog_error("Unsupported image format %d", format);
      }
   }

   // Regardless of success or failure, we need to free buf.
   CMSMEM_FREE_BUF_AND_NULL_PTR(gDownloadState.imgBuf);
   gDownloadState.actualFileSize = 0;

   // unregister this msgHandle and close it.
   cmsMdm_registerThreadMsgHandle(FALSE, gDownloadState.msgHandle);
   cmsMsg_cleanup(&(gDownloadState.msgHandle));

   // unregister the appCB
   webproto_clearCallbacksForThread();

   // Child thread is done.  Reset all shared fields BEFORE releasing status,
   // otherwise the DM thread may observe status==0, repopulate body, and have
   // it wiped by us.  No need to collect/join (thread is detached).
   gDownloadState.isFirmwareDownload = 0;
   gDownloadState.isConfigFileRestore = 0;
   gDownloadState.requestInstance = 0;
   memset(&(gDownloadState.body), 0, sizeof(gDownloadState.body));
   __sync_synchronize();
   gDownloadState.status = 0;
   return NULL;
}

void sendTransferCompleteEvent(int requestInstance,
                               char *transferType,
                               char *url,
                               time_t startTime, time_t stopTime,
                               int uspErr, char *errMsg)
{
   char timeBuf[512] = {0};
   kv_vector_t *output_args = USP_ARG_Create();
   Dev2LocalagentRequestObject *reqObj = NULL;
   BcmRet ret;

   cmsLog_notice("Entered:");

   ret = getRequestObjByInstance(requestInstance, &reqObj);
   if (ret == BCMRET_SUCCESS)
   {
      USP_ARG_Add(output_args, "Command", reqObj->command);
      USP_ARG_Add(output_args, "CommandKey", reqObj->commandKey);
      USP_ARG_Add(output_args, "Requester", reqObj->originator);
      USP_ARG_Add(output_args, "TransferType", transferType);
      // Affected is a sub-path of the command.  Terminate at last dot.
      // command =Device.DeviceInfo.FirmwareImage.1.Download()
      // affected=command=Device.DeviceInfo.FirmwareImage.1
      {
         char *c = strrchr(reqObj->command, '.');

         /* Although it is unlikely, Coverity reports that c may be NULL. */
         if (c != NULL)
         {
            *c = '\0';
            USP_ARG_Add(output_args, "Affected", reqObj->command);
         }
      }
      cmsObj_free((void **)&reqObj);
   }
   else
   {
      bcmuLog_error("Could not find requestObj instance %d, ret=%d",
                    gDownloadState.requestInstance, ret);
   }

   USP_ARG_Add(output_args, "TransferURL", url);
   oalTms_getXSIDateTime(startTime, timeBuf, sizeof(timeBuf));
   USP_ARG_Add(output_args, "StartTime", timeBuf);
   oalTms_getXSIDateTime(stopTime, timeBuf, sizeof(timeBuf));
   USP_ARG_Add(output_args, "StopTime", timeBuf);

   if (uspErr == USP_ERR_OK)
   {
      USP_ARG_AddUnsigned(output_args, "FaultCode", 0);
      USP_ARG_Add(output_args, "FaultString", NULL);  // consistent with OperationComplete, when no err, string is NULL
   }
   else
   {
      USP_ARG_AddUnsigned(output_args, "FaultCode", uspErr);
      USP_ARG_Add(output_args, "FaultString", errMsg);
   }

   USP_SIGNAL_DataModelEvent("Device.LocalAgent.TransferComplete!", output_args);

   return;
}

void signalOperationComplete(int requestInstance, int uspErr, char *errMsg)
{
   if (uspErr == USP_ERR_OK)
   {
      // If error is USP_ERR_OK, errMsg must be NULL and not empty string.
      USP_SIGNAL_OperationComplete(requestInstance,
                                   USP_ERR_OK, NULL, NULL);
   }
   else
   {
      USP_SIGNAL_OperationComplete(requestInstance,
                                   uspErr, errMsg, NULL);
   }
   return;
}

void calcCheckSum()
{
   unsigned char checkSumBuf[EVP_MAX_MD_SIZE] = {0};
   UINT32 checkSumBufLen = (UINT32) sizeof(checkSumBuf);
   UINT32 i, j;
   EVP_MD_CTX *mdctx;
   const EVP_MD *md;
   char *sslAlgoName = "Error_None";

   bcmuLog_notice("Entered: usp algo=%s downloaded fileSize=%d",
                 gDownloadState.body.checkSumAlgorithm,
                 gDownloadState.actualFileSize);

   // convert USP/TR181 algo name to SSL algoName.
   // TR181 algo names: SHA-1, SHA-224, etc.
   // OpenSSL algo names: SHA1, SHA224, SHA256, SHA384, SHA512
   if (!strcmp(gDownloadState.body.checkSumAlgorithm, MDMVS_SHA_1))
   {
      sslAlgoName = "SHA1";
   }
   else if (!strcmp(gDownloadState.body.checkSumAlgorithm, MDMVS_SHA_224))
   {
      sslAlgoName = "SHA224";
   }
   else if (!strcmp(gDownloadState.body.checkSumAlgorithm, MDMVS_SHA_256))
   {
      sslAlgoName = "SHA256";
   }
   else if (!strcmp(gDownloadState.body.checkSumAlgorithm, MDMVS_SHA_384))
   {
      sslAlgoName = "SHA384";
   }
   else if (!strcmp(gDownloadState.body.checkSumAlgorithm, MDMVS_SHA_512))
   {
      sslAlgoName = "SHA512";
   }
   else
   {
      bcmuLog_error("Unsupported checksumAlgorithm %s",
                    gDownloadState.body.checkSumAlgorithm);
      return;
   }

   md = EVP_get_digestbyname(sslAlgoName);

   mdctx = EVP_MD_CTX_create();
   EVP_DigestInit_ex(mdctx, md, NULL);
   EVP_DigestUpdate(mdctx, gDownloadState.imgBuf, gDownloadState.actualFileSize);
   EVP_DigestFinal_ex(mdctx, checkSumBuf, &checkSumBufLen);
   EVP_MD_CTX_destroy(mdctx);
   EVP_cleanup();

   // verify checksum will fit into our buf
   if (checkSumBufLen * 2 > sizeof(gDownloadState.body.actualCheckSum) - 1)
   {
      bcmuLog_error("Calculated checksum len=%d buflen=%d (wont' fit)",
                    checkSumBufLen*2, sizeof(gDownloadState.body.actualCheckSum));
      return;
   }

   // convert binary checksum data to hex
   /* coverity[cond_at_most] */
   /* Invalid analysis */
   for (i=0, j=0; i < checkSumBufLen; i++, j+=2)
   {
      /* coverity[overrun-local] */
      /* Invalid analysis */
      sprintf(&(gDownloadState.body.actualCheckSum[j]), "%02x", checkSumBuf[i]);
   }
   bcmuLog_debug("calculatedChecksum=%s", gDownloadState.body.actualCheckSum);
   return;
}

// This is only used for FirmwareImage checksum.
void writeCheckSumIntoMdm()
{
   MdmPathDescriptor pathDesc = EMPTY_PATH_DESCRIPTOR;
   Dev2FirmwareImageObject *fwObj = NULL;
   BcmRet r2;

   r2 = rutFwImg_getAlternFwObj(&pathDesc, &fwObj);
   if (r2 != BCMRET_SUCCESS)
   {
      bcmuLog_error("Could not get altern fwObj, r2=%d", r2);
      return;
   }

   if (!IS_EMPTY_STRING(gDownloadState.body.checkSumAlgorithm))
   {
      CMSMEM_REPLACE_STRING(fwObj->X_BROADCOM_COM_checkSumAlgorithm, gDownloadState.body.checkSumAlgorithm);
   }
   CMSMEM_REPLACE_STRING(fwObj->X_BROADCOM_COM_expectedCheckSum, gDownloadState.body.expectedCheckSum);
   CMSMEM_REPLACE_STRING(fwObj->X_BROADCOM_COM_actualCheckSum, gDownloadState.body.actualCheckSum);
   r2 = cmsObj_set(fwObj, &(pathDesc.iidStack));
   if (r2 != BCMRET_SUCCESS)
   {
      bcmuLog_error("set of altern fwObj failed, r2=%d", r2);
   }

   cmsObj_free((void **)&fwObj);
   return;
}


int downloadComplete_configFile(const char *buf, UINT32 bufLen)
{
   BcmRet ret;
   int uspErr = USP_ERR_OK;

   printf("obuspa: write config file and do immediate reboot.\n");
   fflush(stdout);

   // This function will reboot the system on success using cmsImg_reboot
   // So on success, we actually never return from this function.
   ret = cmsImg_writeValidatedConfig((char *) buf, bufLen,
                                    CMS_IMAGE_FORMAT_XML_CFG,
                                    gDownloadState.msgHandle);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("write config file failed, ret=%d", ret);
      uspErr = USP_ERR_GENERAL_FAILURE;
   }

   return uspErr;
}

int downloadComplete_firmwareImage(const char *buf, UINT32 bufLen)
{
   eFileType efileType;
   BcmRet ret;
   int uspErr = USP_ERR_OK;

   ret = cmsImg_writeImageIncremental(buf, bufLen);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("incremental write failed ret=%d", ret);
      // Will we get here if flash write algo detects internal checksum error?
      gDownloadState.uspErr = USP_ERR_INTERNAL_ERROR;
      strncpy(gDownloadState.errMsg, "flash write failed", sizeof(gDownloadState.errMsg));
      return USP_ERR_INTERNAL_ERROR;
   }

   efileType = (gDownloadState.body.autoActivate) ? eFirmwareUpgrade : eFirmwareStored;
   rutFwImg_updateFirmwareObject(efileType);  // this functiion will saveConfig

   // Get the inactive partition in case there was an error during write or
   // or checksum mismatch
   {
      MdmPathDescriptor pathDesc = EMPTY_PATH_DESCRIPTOR;
      Dev2FirmwareImageObject *fwObj = NULL;
      BcmRet r2;
      r2 = rutFwImg_getAlternFwObj(&pathDesc, &fwObj);
      if (r2 != BCMRET_SUCCESS)
      {
         bcmuLog_error("Could not get altern fwObj, r2=%d", r2);
      }
      else
      {
         if (cmsUtl_strcmp(fwObj->status, MDMVS_AVAILABLE))
         {
            bcmuLog_error("After image write, partition %d is not available (%s)",
                         fwObj->X_BROADCOM_COM_FLASH_PARTITION, fwObj->status);
            gDownloadState.uspErr = USP_ERR_CREATION_FAILURE;  // no exact failure code for this situation, picked a close one.
            strncpy(gDownloadState.errMsg, "flash checksum validation failed", sizeof(gDownloadState.errMsg));
         }
         cmsObj_free((void **)&fwObj);
      }
   }

   if (efileType == eFirmwareUpgrade)  // Type-1, AutoActivate
   {
      // don't reboot yet, see downloadStart_child
   }
   else
   {
      // eFirmwareStored == Type-6
      printf("obuspa: download complete, but not AutoActivated\n");
      fflush(stdout);
   }

   return uspErr;
}


// This function is called after the entire firmware image or config file has
// been downloaded into the memory buf.
// This function is very similar to the downloadComplete in tr69c.
CmsImageFormat downloadComplete(const char *buf, UINT32 bufLen)
{
   CmsImageFormat format = CMS_IMAGE_FORMAT_INVALID;

   if ((buf == NULL) || (bufLen == 0))
   {
      bcmuLog_error("NULL buf(%p)! or 0 bufLen(%d)!", buf, bufLen);
      snprintf(gDownloadState.errMsg, sizeof(gDownloadState.errMsg), "internal error");
      gDownloadState.uspErr = USP_ERR_COMMAND_FAILURE;
      return CMS_IMAGE_FORMAT_INVALID;
   }

   cmsLog_notice("Entered: buf=%p len=%d", buf, bufLen);

   // detect format and do some basic validation.
   format = cmsImg_validateImage(buf, bufLen, NULL);
   if (format == CMS_IMAGE_FORMAT_INVALID)
   {
      cmsLog_error("invalid image format");
      snprintf(gDownloadState.errMsg, sizeof(gDownloadState.errMsg), "Invalid image format");
      gDownloadState.uspErr = USP_ERR_COMMAND_FAILURE;
      return CMS_IMAGE_FORMAT_INVALID;
   }

   // It seems like USP spec says download is only used for firmware image,
   // but we can also handle config file here.
   // vendor config files are handled separately, via Device.DeviceInfo.VendorConfigFile.{i}.Restore()
   // (Should system config files also be handled via the vendorConfigFile path?)
   if ((format == CMS_IMAGE_FORMAT_BROADCOM) ||
       (format == CMS_IMAGE_FORMAT_XML_CFG))
   {
      // don't do anything here, let downloadStart_child handle it.
   }
   else
   {
      bcmuLog_error("Unsupported image format %d", format);
      snprintf(gDownloadState.errMsg, sizeof(gDownloadState.errMsg), "Unsupported image format %d", format);
      gDownloadState.uspErr = USP_ERR_COMMAND_FAILURE;
      return CMS_IMAGE_FORMAT_INVALID;
   }

   return format;
}

