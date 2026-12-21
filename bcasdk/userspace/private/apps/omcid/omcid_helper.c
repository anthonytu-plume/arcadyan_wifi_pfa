/***********************************************************************
 *
 *  Copyright (c) 2017 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:omcid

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
 *
 ************************************************************************/

/*****************************************************************************
*    Description:
*
*      OMCID helper functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "owrut_api.h"
#include "omciutl_cmn.h"
#include "omcid_priv.h"
#include "omcisdk_api.h"
#include "omcid_pktapi.h"
#include "omci_pm_api.h"
#include "ctlutils_api.h"
#include "rdpactl_api.h"

#ifdef BUILD_OMCI_AUTH
#ifndef BUILD_OLD_OPENSSL_VER1
#include <openssl/crypto.h>
#include <openssl/core_names.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/params.h>
#endif
#include <openssl/cmac.h>
#endif /* BUILD_OMCI_AUTH */


/* ---- Private Constants and Types --------------------------------------- */

#define ONU_SLOT 0

#define OMCI_MEMSTAT_DEBUG

/* It is OK to have some outstanding allocation. */
#define MEMSTAT_CMP_TOLERANCE 32


/* ---- Macro API definitions --------------------------------------------- */

#define isOmciInitDone() (omciInitDone == TRUE)

#define initVpdLog() \
{ \
    if (NULL != (OmciVpd.pVpdLogFile = fopen(OMCI_VPD_LOG_NAME, "wb+"))) \
    { \
        omciPrintf("\nOMCI vpd log open.\n"); \
    } \
    else \
    { \
        omciPrintf("\nOMCI vpd log %s failed to open.\n", OMCI_VPD_LOG_NAME); \
    } \
}


/* ---- Private Function Prototypes --------------------------------------- */

static void memStatCompare(void);
static CmsRet ploamReboot(UINT8 rebootImage, UINT8 flags);


/* ---- Private Variables ------------------------------------------------- */

static CmsMemStats initMemStats;
static UBOOL8 omciInitDone = FALSE;
static OmciVpd_t OmciVpd = {NULL, ""};

#ifdef BUILD_OMCI_AUTH
#ifndef BUILD_OLD_OPENSSL_VER1
static const char *propq = NULL;
#endif /* BUILD_OLD_OPENSSL_VER1 */
#endif /* BUILD_OMCI_AUTH */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omcidHelper_init
*  PURPOSE:   Set the OMCI init done flag and record the memory allocation.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcidHelper_init(void)
{
    omciInitDone = TRUE;
#ifdef OMCI_MEMSTAT_DEBUG
    cmsMem_getStats(&initMemStats);
#endif /* OMCI_MEMSTAT_DEBUG */

#ifdef ENABLE_OMCID_VPD
    initVpdLog();
#endif /* ENABLE_OMCID_VPD */
}

/*****************************************************************************
*  FUNCTION:  omcidHelper_preExit
*  PURPOSE:   Actions before omcid replys to CMS_MSG_TERMINATE.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcidHelper_preExit(void)
{
    /*
     * In the BDK environment, when rebooting the CPE with a huge number of
     * flows, gpon_md might get SIGSEGV. The exact root cause was unknown.
     * Cleaning up flows before omcid exit resolved the SIGSEGV issue.
     */
#ifdef SUPPORT_FCCTL
    if (system("fc flush --silent") != 0)
    {
        fprintf(stderr, "Failed to execute system() command! \n");
    }
#endif /* SUPPORT_FCCTL */
}

/*****************************************************************************
*  FUNCTION:  omcidHelper_exit
*  PURPOSE:   Misc. helper handling when omcid exits.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcidHelper_exit(void)
{
    /* Close the OMCI VPD (vital process data) log. */
    if (OmciVpd.pVpdLogFile != NULL)
    {
        fclose(OmciVpd.pVpdLogFile);
    }
}

/*****************************************************************************
*  FUNCTION:  omcidHelper_mibDataReset
*  PURPOSE:   OMCI MIB reset actions.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet omcidHelper_mibDataReset(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    CmsRet finalRet = CMSRET_SUCCESS;

    /* Inform other processes. */
    ret = (CmsRet)_owsal_event(OWSAL_EVENT_MIBRESET, NULL);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("_owsal_event(MIBRESET) failed, ret=%d", ret);
        finalRet = ret;
    }

    ret = osapi_mibreset();
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("osapi_mibreset() failed, ret=%d", ret);
        if (finalRet == CMSRET_SUCCESS)
        {
            finalRet = ret;
        }
    }

    /* cleanup pending MIB Uploads, if any */
    msgHelper_clearUploadData();

    pmapi_release(TRUE);

    /* Initialize OMCI ME table attributes. */
    omci_msg_initOmciObject();

    return finalRet;
}

/*****************************************************************************
*  FUNCTION:  omcidHelper_cryptoAesCmac128
*  PURPOSE:   Compute the AES_CMAC_128 hash result.
*  PARAMETERS:
*      key - pointer to the key.
*      dataIn - pointer to message to be hashed.
*      lenIn - length of the message to be hashed.
*      dataOut - pointer to result.
*      lenOUt - length of the result.
*  RETURNS:
*      None.
*  NOTES:
*      The AES_CMAC_128 algorithm is from OpenSSL. Alternatively, user may
*      port the same algorithm from the Broadcom PON MAC driver.
*****************************************************************************/
void omcidHelper_cryptoAesCmac128(UINT8 *key __attribute__((unused)),
  UINT8 *dataIn __attribute__((unused)),
  UINT32 lenIn __attribute__((unused)),
  UINT8 *dataOut __attribute__((unused)),
  UINT32 lenOut __attribute__((unused)))
{
    if ((dataIn == NULL) || (dataOut == NULL) || (lenOut < ONU_PSK_LEN))
    {
        omciLog_error("Invalid input");
        return;
    }

#ifdef BUILD_OMCI_AUTH
#ifdef BUILD_OLD_OPENSSL_VER1
    UINT8 result[ONU_PSK_LEN] = {0};
    CMAC_CTX *ctx = NULL;
    size_t dummySize;

    ctx = CMAC_CTX_new();
    if (ctx != NULL)
    {
        (void)CMAC_Init(ctx, key, 16, EVP_aes_128_cbc(), NULL);
        (void)CMAC_Update(ctx, dataIn, lenIn);
        (void)CMAC_Final(ctx, result, &dummySize);
        CMAC_CTX_free(ctx);
    }
    else
    {
        omciLog_error("CMAC_CTX_new() failed");
        return;
    }

#ifdef OMCI_SECDATA_DEBUG
    omciUtl_printHash("AES_CMAC_128:   ", result, 16);
#endif /* OMCI_SECDATA_DEBUG */
    (void)memcpy_s(dataOut, lenOut, result, sizeof(result));
#else /* BUILD_OLD_OPENSSL_VER1 */
    int rv = EXIT_FAILURE;
    OSSL_LIB_CTX *library_context = NULL;
    EVP_MAC *mac = NULL;
    EVP_MAC_CTX *mctx = NULL;
    unsigned char *out = NULL;
    size_t out_len = 0;
    OSSL_PARAM params[4], *p = params;
    char cipher_name[] = "aes-128-cbc";

    /* Fetch the CMAC implementation. */
    mac = EVP_MAC_fetch(library_context, "CMAC", propq);
    if (mac == NULL)
    {
        omciLog_error("EVP_MAC_fetch() returned NULL");
        goto end;
    }

    /* Create a context for the CMAC operation. */
    mctx = EVP_MAC_CTX_new(mac);
    if (mctx == NULL)
    {
        omciLog_error("EVP_MAC_CTX_new() returned NULL");
        goto end;
    }

    /* The underlying cipher to be used. */
    *p++ = OSSL_PARAM_construct_utf8_string(OSSL_MAC_PARAM_CIPHER, cipher_name,
      sizeof(cipher_name));
    *p = OSSL_PARAM_construct_end();

    /* Initialise the CMAC operation. */
    if (!EVP_MAC_init(mctx, key, ONU_PSK_LEN, params))
    {
        omciLog_error("EVP_MAC_init() failed");
        goto end;
    }

    /* Make one or more calls to process the data to be authenticated. */
    if (!EVP_MAC_update(mctx, dataIn, lenIn))
    {
        omciLog_error("EVP_MAC_update() failed");
        goto end;
    }

    /* Make a call to the final with a NULL buffer to get the length of the MAC. */
    if (!EVP_MAC_final(mctx, NULL, &out_len, 0))
    {
        omciLog_error("EVP_MAC_final() failed");
        goto end;
    }
    out = OPENSSL_malloc(out_len);
    if (out == NULL)
    {
        omciLog_error("OPENSSL_malloc(%zu) failed", out_len);
        goto end;
    }
    /* Make one call to the final to get the MAC. */
    if (!EVP_MAC_final(mctx, out, &out_len, out_len))
    {
        omciLog_error("EVP_MAC_final() failed");
        goto end;
    }

#ifdef OMCI_SECDATA_DEBUG
    printf("Generated MAC:\n");
    BIO_dump_indent_fp(stdout, out, out_len, 2);
    putchar('\n');
#endif /* OMCI_SECDATA_DEBUG */

    if (out_len != ONU_PSK_LEN)
    {
        omciLog_error("Generated MAC has an unexpected length %zu", out_len);
        goto end;
    }

    rv = EXIT_SUCCESS;
    (void)memcpy_s(dataOut, lenOut, out, out_len);
end:
    if (rv != EXIT_SUCCESS)
    {
        unsigned long errCode = 0;
        char errBuf[256] = {0};

        while ((errCode = ERR_get_error()) != 0)
        {
            ERR_error_string_n(errCode, errBuf, sizeof(errBuf));
            omciLog_error("%s", errBuf);
        }
    }

    /* OpenSSL free functions will ignore NULL arguments. */
    OPENSSL_free(out);
    EVP_MAC_CTX_free(mctx);
    EVP_MAC_free(mac);
    OSSL_LIB_CTX_free(library_context);

#endif /* BUILD_OLD_OPENSSL_VER1 */
#else /* BUILD_OMCI_AUTH */
    omciLog_error("AES_CMAC_128 not supported");
#endif /* BUILD_OMCI_AUTH */
}

/*****************************************************************************
*  FUNCTION:  omcidHelper_cryptoHash
*  PURPOSE:   Compute the crypto hash result.
*  PARAMETERS:
*      algo - selected algorithm.
*      key - pointer to the key.
*      dataIn - pointer to message to be hashed.
*      lenIn - length of the message to be hashed.
*      dataOut - pointer to result.
*      lenOUt - length of the result.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcidHelper_cryptoHash(UINT32 algo, UINT8 *key, UINT8 *dataIn,
  UINT32 lenIn, UINT8 *dataOut, UINT32 lenOut)
{
    if (algo == OMCI_CRYPTO_AES_CMAC_128)
    {
        omcidHelper_cryptoAesCmac128(key, dataIn, lenIn, dataOut, lenOut);
    }
    else
    {
        omciLog_error("Support AES_CMAC_128 only");
    }
}

/*****************************************************************************
*  FUNCTION:  omcidHelper_registerMeCallback
*  PURPOSE:   Register OMCID-provided ME callback functions.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcidHelper_registerMeCallback(void)
{
    OmciMeCbFuncs cbFuncs = {0};

    cbFuncs.hashFunc = omcidHelper_cryptoHash;
    cbFuncs.sendAvcFunc = omci_msg_send_avc;

    osapi_registerOmciMeCallbacks(&cbFuncs);
}

/*****************************************************************************
*  FUNCTION:  memStatDelta
*  PURPOSE:   Calculate the delta between alloc and free.
*  PARAMETERS:
*      numFree - number of free operation.
*      numAlloc - number of alloc operation.
*  RETURNS:
*      Delta.
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 memStatDelta(UINT32 numFree, UINT32 numAlloc)
{
    UINT32 deltaValue;

    /* Test for rollover. */
    if (numFree > numAlloc)
    {
        deltaValue = ~numFree + numAlloc + 1;
    }
    else
    {
        deltaValue = numAlloc - numFree;
    }

    return deltaValue;
}

/*****************************************************************************
*  FUNCTION:  memStatCompare
*  PURPOSE:   Compare the current memory delta with the baseline. Check both
*             shared memory and heap.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      When integrated with CMS, OMCI may still alloc/free the shared memory
*      via the RUT API. Examples are auto object configuration, reload
*      mcastCtrl, etc.
*****************************************************************************/
static void memStatCompare(void)
{
    CmsMemStats memStats = {0};
    UINT32 memDeltaShm;
    UINT32 memDeltaHeap;

    cmsMem_getStats(&memStats);

    memDeltaShm = memStatDelta(memStats.shmNumFrees, memStats.shmNumAllocs);
    memDeltaHeap = memStatDelta(memStats.numFrees, memStats.numAllocs);

    if (memDeltaHeap > (initMemStats.numAllocs - initMemStats.numFrees +
      MEMSTAT_CMP_TOLERANCE))
    {
        omciPrintf("\n====================================================\n");
        omciPrintf("OMCI potential memory leak detected\n");
        omciPrintf("\n");
        omciPrintf("Init shared Memory allocs/frees/delta              : "
          "%08d %08d %08d\n",
          initMemStats.shmNumAllocs, initMemStats.shmNumFrees,
          initMemStats.shmNumAllocs - initMemStats.shmNumFrees);
        omciPrintf("Current shared Memory allocs/frees/delta           : "
          "%08d %08d %08d\n",
          memStats.shmNumAllocs, memStats.shmNumFrees, memDeltaShm);
        omciPrintf("Init heap allocs/frees/delta                       : "
          "%08d %08d %08d\n",
          initMemStats.numAllocs, initMemStats.numFrees,
          initMemStats.numAllocs - initMemStats.numFrees);
        omciPrintf("Current heap allocs/frees/delta                    : "
          "%08d %08d %08d\n",
          memStats.numAllocs, memStats.numFrees, memDeltaHeap);
        omciPrintf("\n====================================================\n");
    }
}

/*****************************************************************************
*  FUNCTION:  omcidHelper_gponLinkStatusChangeHandler
*  PURPOSE:   Handler when the GPON link status/ONU state is changed.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet omcidHelper_gponLinkStatusChangeHandler(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    UBOOL8 curState = getOmcidPonLinkUp();
    UBOOL8 newState = curState;

    ret = osapi_handlePonLinkStatusUpdate(curState, &newState);
    if ((ret == CMSRET_SUCCESS) && (curState != newState))
    {
        setOmcidPonLinkUp(newState);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcidHelper_startPonDrv
*  PURPOSE:   Start PON MAC driver and get initial ONU state.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet omcidHelper_startPonDrv(void)
{
    CmsRet ret = CMSRET_SUCCESS;

    if ((ret = osapi_start()) != CMSRET_SUCCESS)
    {
        omciLog_error("osapi_start() failed (%d)", ret);
        return ret;
    }

    /* Get the initial ONU state. */
    omcidHelper_gponLinkStatusChangeHandler();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcidHelper_isGponLinkActive
*  PURPOSE:   Check RDPA PON link type.
*  PARAMETERS:
*      None.
*  RETURNS:
*      TRUE if the WAN is an ITU-T PON link type.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omcidHelper_isGponLinkActive(void)
{
    UBOOL8 active = rdpactl_has_rdpa_port_type_gpon(NULL) ? TRUE : FALSE;
    return active;
}

/*****************************************************************************
*  FUNCTION:  omcidHelper_systemReboot
*  PURPOSE:   Reboot the ONU.
*  PARAMETERS:
*      handle - timer callback context data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcidHelper_systemReboot(void *handle)
{
    OwSalActionParams actionParams = {0};

    if (handle != NULL)
    {
        (void)memcpy_s(&(actionParams.rebootParams), sizeof(OmciRebootInfo),
          (OmciRebootInfo*)handle, sizeof(OmciRebootInfo));
        (void)_owsal_action(OWSAL_ACTION_REBOOT, &actionParams);
        cmsMem_free(handle);
    }
    else
    {
        omciLog_error("NULL handle");
    }
}

/*****************************************************************************
*  FUNCTION:  ploamReboot
*  PURPOSE:   PLOAM reboot.
*  PARAMETERS:
*      rebootImage - image id to be loaded and executed.
*      flags - reboot flags.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet ploamReboot(UINT8 rebootImage, UINT8 flags)
{
    OmciRebootInfo *rebootInfoP = NULL;
    CmsRet ret = CMSRET_SUCCESS;
    int activeImage, uncommittedImage;

    activeImage = mibHelper_getSoftwareImageAttribute(1,
      OMCI_SOFTWARE_IMAGE_ACTIVE);

    uncommittedImage =
      mibHelper_getSoftwareImageAttribute(0, OMCI_SOFTWARE_IMAGE_COMMIT) ? 1 :
     (mibHelper_getSoftwareImageAttribute(1, OMCI_SOFTWARE_IMAGE_COMMIT) ? 0 :
      !activeImage);

    rebootInfoP = cmsMem_alloc(sizeof(OmciRebootInfo), ALLOC_ZEROIZE);
    if (rebootInfoP == NULL)
    {
        omciLog_error("cmsMem_alloc(OmciRebootInfo) failed");
        return CMSRET_INTERNAL_ERROR;
    }
    rebootInfoP->slotId = ONU_SLOT;
    rebootInfoP->flag = flags;

    if (rebootImage == reboot_ploam_reboot_image_uncommitted)
    {
        if (mibHelper_getSoftwareImageAttribute(uncommittedImage,
          OMCI_SOFTWARE_IMAGE_VALID))
        {
            OmciSwImgId swId = { .slotNo = ONU_SLOT, .id = uncommittedImage };
            OwSalActionSwdlParams actionParams = {0};
            char newState = TRUE;

            rebootInfoP->reason = REBOOT_REASON_ACTIMG;
            mibHelper_modifySoftwareImageObject(uncommittedImage,
              OMCI_SOFTWARE_IMAGE_ACTIVE, &newState);
            newState = FALSE;
            mibHelper_modifySoftwareImageObject(!uncommittedImage,
              OMCI_SOFTWARE_IMAGE_ACTIVE, &newState);
            actionParams.imgInfoParams.isCommitted = FALSE;
            ret = (CmsRet)_owsal_actionSwdl(OWSAL_ACTSWDL_ACTIVATE,
              swId, &actionParams);
            omciLog_debug("_owsal_actionSwdl(ACTIVATE) %s, "
              "swId(%d:%d), ret=%d",
              ret == CMSRET_SUCCESS ? "succeeded" : "fail",
              swId.slotNo, swId.id, ret);
        }
        else
        {
            omciLog_error("cannot activate image %d whose valid "
              "attribute is not set", uncommittedImage);
            omciLog_error("Activate image %d %s", uncommittedImage, "PARM_ERROR");
            cmsMem_free(rebootInfoP);
            rebootInfoP = NULL;
            return CMSRET_INTERNAL_ERROR;
        }
    }
    else
    {
        rebootInfoP->reason = REBOOT_REASON_REBOOT;
    }

    if (cmsTmr_set(tmrHandle, omcidHelper_systemReboot, rebootInfoP, 1000,
      "omci_reboot") != CMSRET_SUCCESS)
    {
        omciLog_error("setting delayed timer failed.  Rebooting ONU...\n");
        omcidHelper_systemReboot(rebootInfoP);
    }
    else
    {
        omciLog_error("Rebooting ONU in 1000ms...\n");
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcidHelper_mibResetExt
*  PURPOSE:   Extended OMCI MIB reset (includes data sync, MIB model path
*             handling).
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet - CMSRET_SUCCESS on success, error code otherwise.
*  NOTES:
*      Reset the MIB data sync attribute to 0x00, and reset the OMCI MIB to
*      its default. This extended version also performs memory leak detection
*      at the end. This is the complete MIB reset sequence that should be
*      called by OMCI message handlers.
*****************************************************************************/
CmsRet omcidHelper_mibResetExt(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    CmsRet finalRet = CMSRET_SUCCESS;

    /* Delete all OMCI objects that are created dynamically. */
    ret = omcidHelper_mibDataReset();
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("omcidHelper_mibDataReset failed, ret=%d", ret);
        finalRet = ret;  /* Preserve first error. */
    }

    /* Reset the mib data sync counter. */
    ret = mibHelper_updateDataSync(MIB_DATA_SYNC_OP_RESET);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("mibHelper_updateDataSync failed, ret=%d", ret);
        if (finalRet == CMSRET_SUCCESS)
        {
            finalRet = ret;  /* Preserve error if no previous error. */
        }
    }

    /* Schedule model to handle possible change of configuration. */
    omcid_scheduleHandleModelPath(OMCISM_INPUT_MIBRESET);

#ifdef OMCI_MEMSTAT_DEBUG
    /*
     * Memory leak detection: upon the completion of OMCI MIB reset, the
     * total number of outstanding memory allocations is expected to be the
     * same as the initial default state.
     */
    if (isOmciInitDone())
    {
        memStatCompare();
    }
#endif /* OMCI_MEMSTAT_DEBUG */

    return finalRet;
}

/*****************************************************************************
*  FUNCTION:  omcidHelper_ploamRebootHandler
*  PURPOSE:   Parse and handler PLOAM reboot options.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcidHelper_ploamRebootHandler(void)
{
    BCM_Ploam_RebootFlagsInfo info =
      { .reboot_depth = reboot_ploam_reboot_depth_omci_reboot,
        .reboot_image = reboot_ploam_reboot_image_committed,
        .onu_state = reboot_ploam_onu_state_any,
        .flags = REBOOT_UC };  /* default if get fails */
    SINT32 rv = 0;

    rv = gponCtl_getRebootFlags(&info);
    if (rv != 0)
    {
        omciLog_error("gponCtl_getRebootFlags() failed, rv=%d.", rv);
    }

    omciLog_notice("PLOAM reboot depth=%x, image=%x, flags=%x",
      info.reboot_depth, info.reboot_image, info.flags);

    switch (info.reboot_depth)
    {
        case reboot_ploam_reboot_depth_mib_reset:
            omcidHelper_mibResetExt();
            break;

        case reboot_ploam_reboot_restoredefaults:
            /*
             * Configuration reset, then reboot. OMCI MIB reset is omitted
             * here to avoid unnecessary complexity; the OMCI persist file
             * will be automatically deleted by the restore-default logic
             * during the next boot cycle.
             */
            (void)_owsal_action(OWSAL_ACTION_RESETCONFIG, NULL);
            /* Fall through. */

        case reboot_ploam_reboot_depth_omci_reboot:
        case reboot_ploam_reboot_depth_power_cycle:
            ploamReboot(info.reboot_image, info.flags);
            break;

        default:
            omciLog_error("Unknown rebootDepth %d", info.reboot_depth);
            break;
    }
}

/*****************************************************************************
*  FUNCTION:  omcidHelper_updateVpdLog
*  PURPOSE:   Update the OMCI VPD (vital process data) log.
*  PARAMETERS:
*      flushFlag - TRUE: flush the log, FALSE otherwise.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcidHelper_updateVpdLog(UBOOL8 flushFlag)
{
    CmsMemStats memStats = {0};
    UINT32 memDeltaShm;
    UINT32 memDeltaHeap;
    OmcidCtrl_t *omcidCtrlP = getOmcidCtrl();
    FILE *fs = OmciVpd.pVpdLogFile;
    omciPacket *pktP = &(omcidCtrlP->prevRspPacket[0]);
    UINT8 prio;
    int rc;

    if (fs == NULL)
    {
        omciLog_debug("Invalid fs");
        return;
    }

    cmsMem_getStats(&memStats);

    memDeltaShm = memStatDelta(memStats.shmNumFrees, memStats.shmNumAllocs);
    memDeltaHeap = memStatDelta(memStats.numFrees, memStats.numAllocs);

    rc = fseek(fs, 0, 0);
    if (rc < 0)
    {
        omciLog_error("fseek() failed, errno=%s(%d)", strerror(errno), errno);
        return;
    }

    snprintf(OmciVpd.vpdBuf, sizeof(OmciVpd.vpdBuf),
      "OMCI msg stat:\n"
      "  rx: good:%u, base:%u, ext:%u, errors {len:%u, crc:%u, other:%u}\n"
      "  tx: avc:%u, alarm:%u, rsp:%u, retrans:%u, error:%u\n"
      "Memory stat:\n"
      "  shared memory allocs/frees/delta: %u, %u, %u\n"
      "  heap allocs/frees/delta:          %u, %u, %u\n"
      "OMCID control data:\n"
      "  prevTcId    : [%d, %d], mibDataSync: %u\n",
      getOmcidStat(rxGoodPackets), getOmcidStat(rxBaseLinePackets),
      getOmcidStat(rxExtendedPackets), getOmcidStat(rxLengthErrors),
      getOmcidStat(rxCrcErrors), getOmcidStat(rxOtherErrors),
      getOmcidStat(txAvcPackets), getOmcidStat(txAlarmPackets),
      getOmcidStat(txResponsePackets), getOmcidStat(txRetransmissions),
      getOmcidStat(txErrors),
      memStats.shmNumAllocs, memStats.shmNumFrees, memDeltaShm,
      memStats.numAllocs, memStats.numFrees, memDeltaHeap,
      omcidCtrlP->prevTcId[0], omcidCtrlP->prevTcId[1],
      omcidCtrlP->mibDataSync);
    fprintf(fs, "%s\n", OmciVpd.vpdBuf);

    /* Dump the last response(s) OMCID sent. */
    for (prio = 0; prio < OMCI_PACKET_PRIORITY_MAX; prio++)
    {
        pktP = &(omcidCtrlP->prevRspPacket[prio]);
        omciUtl_dumpMemWidthToFile(fs, (unsigned char *)pktP,
          OMCI_PACKET_A_HDR_SIZE, OMCI_PACKET_A_HDR_SIZE);
        omciUtl_dumpMemWidthToFile(fs, (unsigned char *)(OMCI_PACKET_MSG(pktP)),
          OMCI_PACKET_A_MSG_SIZE, 16);
    }

    fprintf(fs, "\n");

    if (flushFlag == TRUE)
    {
        fflush(OmciVpd.pVpdLogFile);
    }
}

/*****************************************************************************
*  FUNCTION:  omcidHelper_getRtpStats
*  PURPOSE:   Callback function to get RTP statistics.
*  PARAMETERS:
*      phyPortId - POTS port ID.
*      rtpStatsP - pointer to RTP statistics.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
#ifdef DMP_X_ITU_ORG_VOICE_1
BCM_OMCI_PM_STATUS omcidHelper_getRtpStats(UINT16 phyPortId,
  BCM_OMCI_PM_RTP_COUNTER *rtpStatsP)
{
    OwSalResourceId rcId = {0};
    OwSalGetVoiceParams salParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    rcId.uniPort.phyType = OMCI_PHY_POTS;
    rcId.uniPort.phyId = phyPortId;
    ret = _owsal_getVoice(OWSAL_GETVOICE_RTPSTATS, &rcId, &salParams);
    if (ret == BCMRET_SUCCESS)
    {
        (void)memcpy_s(rtpStatsP, sizeof(BCM_OMCI_PM_RTP_COUNTER),
          &(salParams.rtpStats), sizeof(BCM_OMCI_PM_RTP_COUNTER));
        return OMCI_PM_STATUS_SUCCESS;
    }
    else
    {
        return OMCI_PM_STATUS_ERROR;
    }
}
#endif /* DMP_X_ITU_ORG_VOICE_1 */

/*****************************************************************************
*  FUNCTION:  omcidHelper_getDnsStats
*  PURPOSE:   Callback function to get DNS statistics.
*  PARAMETERS:
*      dnsStatsP - pointer to DNS statistics.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS omcidHelper_getDnsStats(
  BCM_OMCI_PM_IP_HOST_COUNTER *dnsStatsP)
{
    OwSalGetParams getParams = {0};

    getParams.dnsStats.dnsPmP = dnsStatsP;
    (void)_owsal_get(OWSAL_GET_DNSSTAS, NULL, &getParams);

    return (BCM_OMCI_PM_STATUS)getParams.dnsStats.pmStatus;
}
