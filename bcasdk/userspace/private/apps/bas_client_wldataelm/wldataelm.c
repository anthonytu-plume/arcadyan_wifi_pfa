/*****************************************************************************
 *
 *  Copyright (c) 2023  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:standard

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
*********************************************************************/

#include <unistd.h>
#include <signal.h>
#include "bas.h"
#include "bas_client.h"
#include "bas_debug_log.h"
#include "bas_wldataelm.h"

#include "cms_log.h"

#include <cms.h>
#include <cms_core.h>
#include <cms_log.h>
#include <cms_msg.h>
#include <cms_util.h>
#include <sysutil_fs.h>

#include <bcm_retcodes.h>

/* ---- Global Variables ------------------------------------ */
int bBasdConnected = FALSE;     /* Guards against notification requests if BAS-D is not connected */

void *msgHandle = NULL;

int pid_wldataeld = -1;

static int looping = 1;

#define RUN_LOCK_TIMEOUT (15*1000)

/*
*****************************************************************************
** FUNCTION:   getShmId
**
** PURPOSE:    Obtains shared memory ID of the voice message bus
**
** PARAMETERS: handle      (in)   Message handle for the bus
**             shmId       (out)  Shared memory ID
**
** RETURNS:    BCMRET_SUCCESS if successful, BCMRET_TIMED_OUT otherwise
**
** NOTE:
** 
** *****************************************************************************
*/
static BcmRet getShmId(void *handle, SINT32 *shmId)
{
   UINT32 timeoutMs=1000;
   CmsMsgHeader msg = EMPTY_MSG_HEADER;
   BcmRet ret;

   msg.src = EID_BAS_CLIENT_WLDATAELM;

   // Traditionally, this was sent to SMD.  In Distributed MDM, it will be
   // handled by the bus manager (*_md).
   msg.dst = EID_SMD;
   msg.type = CMS_MSG_GET_SHMID;
   msg.flags_request = 1;

   ret = cmsMsg_sendAndGetReplyWithTimeout(handle, &msg, timeoutMs);
   if (ret == BCMRET_TIMED_OUT)  /* assumes shmId is never 9809, which is value of BCMRET_TIMED_OUT */
   {
      cmsLog_error("could not get shmId from smd (ret=%d)", ret);
      return ret;
   }

   *shmId = (SINT32) ret;
   cmsLog_debug("got smdId=%d", *shmId);
   return BCMRET_SUCCESS;
}

void wldataelm_disconnect(void* context, void* param)
{
    printf("Client wldataelm disconnect callback!\n");
    return;
}

void wldataelm_connect(void* context, void* param)
{
    printf("Client wldataelm connect callback.\n");
    return;
}

void wldataelm_config(void* context, void* param)
{
    printf("Client wldataelm config callback.\n");
    return;
}

/*
 * As reported in [JIRA BCAWLAN-237249], if a process receives a signal kill
 * or an unhandled signal and would exit while holding the semaphore for shared memory
 * mangement in bget.c, the internal data structure of bpool may be inconsistent.
 * Ideally, we want graceful restart of all processes. But to address this issue as a
 * partial fix, here we send out SIGKILL and SIGTERM to wifi apps after
 * acquried MDM locks to make sure no other wifi processes is in the critical section
 * of bget operations. This is because wifi apps always grabs MDM clocks before proceeding
 * to acquire the bget semaphore via the nvram API.
 */
static void lock_and_run(const char *str)
{
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
	CmsRet ret;
	if ((ret = cmsLck_acquireAllZoneLocksWithBackoff(0, RUN_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
	{
		cmsLog_error("could not get lock, ret=%d", ret);
		cmsLck_dumpInfo();
		return;
	}
#endif

	system(str);

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
	cmsLck_releaseAllZoneLocks();
#endif

}

static void start_wldataeld(void)
{
    /* only launch wldataeld when no wldataeld process exists
     */
    if (system("pidof wldataeld > /dev/null") != 0)
    {
        FILE *fp;
        char pidBuf[6] = {0};

        fp = popen("wldataeld -n & echo $!", "r");
        if (fp)
        {
            fgets(pidBuf, sizeof(pidBuf), fp);
            pid_wldataeld = atoi(pidBuf); // store pid
            pclose(fp);
            BAS_LOG_MSG(("launch wldataeld...(PID=%d)\n", pid_wldataeld));
        }
    }
}

static void stop_wldataeld(void)
{
    FILE *fp;
    char pidBuf[6] = {0};
    char wldataeld_enable[2] = {0};
    char cmdBuf[32] = {0};

    fp = popen("nvram get wldataeld_enable", "r");
    if (fp)
    {
        fgets(wldataeld_enable, sizeof(wldataeld_enable), fp);
        pclose(fp);

        /* only kill wldataeld if the nvram "wldataeld_enable" is unequal to "1"
         */
        if (strcmp(wldataeld_enable, "1") != 0)
        {
            // get the pid of wldataeld running in the system
            fp = popen("pidof wldataeld", "r");
            if (fp)
            {
                fgets(pidBuf, sizeof(pidBuf), fp);
                pclose(fp);
            }

            // check if the current pid is the same as the one what we stored 
            if (pid_wldataeld == atoi(pidBuf))
            {
                BAS_LOG_MSG(("stopping wldataeld...(PID=%d)\n", pid_wldataeld));
                snprintf(cmdBuf, sizeof(cmdBuf), "kill -9 %d 2>/dev/null", pid_wldataeld);
                lock_and_run(cmdBuf);
                unlink("/var/wldataeld_notify");
            }
        }
    }
}

static void wldataelm_sigHandler(int sig)
{
    BAS_LOG_MSG(("Caught signal %d\n", sig));
    looping = 0;
}

int main(int argc, char** argv)
{
    int debug = Bas_DebugError;
    BAS_ClientOptions options;
    MdmInitConfig mdmConfig;
    SINT32 shmId = UNINITIALIZED_SHM_ID;
    CmsRet ret = CMSRET_UNKNOWN_ERROR;
    BcmRet bcmret = BCMRET_SUCCESS;
    CmsMsgHeader *msgHeader = NULL;
    struct sigaction sigIntHandler;

    // SigHandler Init
    sigIntHandler.sa_handler = wldataelm_sigHandler;
    sigemptyset(&sigIntHandler.sa_mask);
    sigIntHandler.sa_flags = 0;

    sigaction(SIGINT, &sigIntHandler, NULL);
    sigaction(SIGQUIT, &sigIntHandler, NULL);
    sigaction(SIGTERM, &sigIntHandler, NULL);
    sigaction(SIGILL, &sigIntHandler, NULL);
    sigaction(SIGABRT, &sigIntHandler, NULL);
    sigaction(SIGFPE, &sigIntHandler, NULL);
    sigaction(SIGSEGV, &sigIntHandler, NULL);
    sigaction(SIGPIPE, &sigIntHandler, NULL);        
    sigaction(SIGBUS, &sigIntHandler, NULL);
    sigaction(SIGXCPU, &sigIntHandler, NULL);
    sigaction(SIGXFSZ, &sigIntHandler, NULL);

#if defined(BRCM_BDK_BUILD)
     /* Initialize for BDK mode */
    if ((ret = cmsMsg_initOnBusWithTimeout(EID_BAS_CLIENT_WLDATAELM, 0, WIFI_MSG_BUS,
               20 * MSECS_IN_SEC, &msgHandle)) != CMSRET_SUCCESS)
    {
        cmsLog_error("bas_wldataelm: cmsMsg_initOnBus failed, ret=%d", ret);
        exit(-1);
    }

    while ( ((bcmret = getShmId(msgHandle, &shmId)) != BCMRET_SUCCESS) || (shmId == UNINITIALIZED_SHM_ID) )
    {
        cmsLog_error("Failed to obtain getShmId %d for wifi message bus, ret=%d",shmId,bcmret);
        sleep(1);
    }

    memset(&mdmConfig, 0, sizeof(MdmInitConfig));
    mdmConfig.shmAttachAddr = (void *) MDM_SHM_ATTACH_ADDR_WIFI;
    mdmConfig.lockKeyOffset = WIFI_KEY_OFFSET;
    mdmConfig.intfStackEid = EID_WLDATAELD;
    mdmConfig.accessBit = NDA_ACCESS_BDK_MD;

    if ((ret = cmsMdm_initWithConfig(&mdmConfig, msgHandle, &shmId))
         != CMSRET_SUCCESS)
    {
        cmsLog_error("cmsMdm_initWithConfig failed, ret=%d", ret);
        cmsMsg_cleanup(&msgHandle);
        exit(-1);
    }
    else
    {
        cmsLog_debug("Initialized BAS CMS successfully, shmId %d\n", shmId);
    }
#else
     /* Initialize for CMS mode */
    if ((ret = cmsMsg_init(EID_BAS_CLIENT_WLDATAELM, &msgHandle)) != CMSRET_SUCCESS)
    {
        cmsLog_error("cmsMsg_init failed, ret=%d", ret);
        return ret;
    }

    while ( ((bcmret = getShmId(msgHandle, &shmId)) != BCMRET_SUCCESS) || (shmId == UNINITIALIZED_SHM_ID) )
    {
        cmsLog_error("Failed to obtain getShmId %d for wifi message bus, ret=%d",shmId,bcmret);
        sleep(1);
    }

    if ((ret = cmsMdm_init(EID_BAS_CLIENT_WLDATAELM, msgHandle, &shmId)) != CMSRET_SUCCESS)
    {
        cmsLog_error("cmsMdm_init failed, ret=%d", shmId);
        cmsMsg_cleanup(&msgHandle);
        return ret;
    }
#endif // defined(BRCM_BDK_BUILD)


    BAS_Client_GetDefaultOptions(&options);

    if (argv[1] &&
      ((strcmp(argv[1], "--debug") == 0) || (strcmp(argv[1], "-d") == 0)))
    {
        debug = atoi(argv[2]);
    }

    BAS_Log_SetLevel(debug);

    BAS_ClientHandle client = BAS_Client_Create(&options);
    BAS_Client_AddConnectCallback(client,wldataelm_connect,NULL);
    BAS_Client_AddDisconnectCallback(client,wldataelm_disconnect,NULL);
    BAS_Client_AddConfigurationChangeCallback(client,wldataelm_config,NULL); 

    // Register datasets wldataelm client supports
    BAS_ServiceHandle dataService = BAS_TelemetryService_Create();
    BAS_TelemetryService_AddDataset(dataService, WLDATAELM_TELEMETRY_NAME, wldataelm_telemetry_handler);
    BAS_Client_AddService(client, dataService);

    // Use a BAS eventloop to check for notifications
    // The first parameter tells eventloop to create its own thread and not use the caller's
    BAS_EventLoop loop = BAS_EventLoop_Create(false, "BAS_Notification");
    BAS_EventLoop_Run(loop);

    start_wldataeld();
    BAS_Client_Start(client);

    while(looping)
    {
        ret = cmsMsg_receiveWithTimeout(msgHandle, &msgHeader, 1000);
        if (ret == CMSRET_SUCCESS)
        {
            if (bBasdConnected == FALSE)
            {
                cmsLog_error("BASD disconnected. Cannot handle notifications");
                cmsMem_free(msgHeader);
                continue;
            }

            cmsMem_free(msgHeader);
        }
    }

    BAS_Client_Stop(client);
    BAS_Client_Destroy(client);

    stop_wldataeld();

    cmsMdm_cleanup();
    cmsMsg_cleanup(&msgHandle);
    return 1;
}
