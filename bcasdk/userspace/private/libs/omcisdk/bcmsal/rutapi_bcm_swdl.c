/***********************************************************************
 *
 *  Copyright (c) 2018 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:omcid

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
*      OMCI Wrapper (OW) System Configuration/Adaptation Layer (SAL)
*      implementation - functions related to OMCI SoftWare DownLoad.
*
*****************************************************************************/

#if defined(OMCISAL_SWDL_1)

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "owrut_proc.h"
#include "omciutl_cmn.h"
#include "owrut_bcmapi.h"
#include "bcm_boardctl.h"
#include "bcm_flashutil.h"
#include "bcm_imgutil_api.h"
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "cms_mgm.h"            /* For cmsMgm_invalidateConfigFlash(). */
#include "owrut_cmsdefs.h"
#include "owrut_cmsapi.h"
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */


/* ---- Private Constants and Types --------------------------------------- */

#define SWIMG_VALID_FLAG_KEY  "SwImgValid"
#define SWIMG_VALID_FLAG_SIZE 2

typedef enum
{
    SW_IMG_DL_STATE_INIT,
    SW_IMG_DL_STATE_START,
    SW_IMG_DL_STATE_DOWNLOAD,
    SW_IMG_DL_STATE_END_PENDING,
    SW_IMG_DL_STATE_END_SUCCESS,
    SW_IMG_DL_STATE_END_FAIL,
    SW_IMG_DL_STATE_ACTIVATE,
    SW_IMG_DL_STATE_COMMIT
} OmciSwImgDlState_t;

typedef struct
{
    UINT8 instance;
    UINT32 imageSize;
    OmciSwImgDlState_t state;
    UBOOL8 isFlashPidCreated;
    pthread_t flashPid;
    /*
     * Handler of the image flashing utility. The utility supports
     * both whole image flashing and incremental image flashing.
     */
    IMGUTIL_HANDLE imgutilHandle;
    int imgBootState;
} RutSwDlInfo_t;


/* ---- Macro API definitions --------------------------------------------- */

#define swdlInfoInit() \
{ \
    memset(&SwdlInfo, 0x0, sizeof(RutSwDlInfo_t)); \
}
#define updateSwImgInfoCommit(_i) \
{ \
    if ((_i) < OMCI_SW_IMAGE_NUM_MAX) \
    { \
        SwImageInfo[(_i)].isCommitted = TRUE; \
        SwImageInfo[1 - (_i)].isCommitted = FALSE; \
    } \
}

#define updateSwImgInfoIsValid(_i, _v) \
{ \
    if ((_i) < OMCI_SW_IMAGE_NUM_MAX) \
    { \
        SwImageInfo[(_i)].isValid = (_v); \
    } \
}

#define isFlashImageInProgress() (SwdlInfo.isFlashPidCreated)

#define dumpSwdlInfo(_cond) \
{ \
    omciPrintf( \
     "\n------------------------------------------------------------\n" \
     "SWDL info (%s):\n" \
     "inst = %d, imageSize = %d, state = %d, flashPid = %u (created = %d)\n" \
     "imgutilHandle = %p, imgBootState = %d\n", \
     (_cond), \
     SwdlInfo.instance, \
     SwdlInfo.imageSize, \
     SwdlInfo.state, \
     (UINT32)(uintptr_t)SwdlInfo.flashPid, \
     SwdlInfo.isFlashPidCreated, \
     SwdlInfo.imgutilHandle, \
     SwdlInfo.imgBootState); \
}

#define printFuncProcTime(startTms, funcName) \
{ \
    CmsTimestamp endTms; \
    UINT32 deltaMs = 0; \
 \
    cmsTms_get(&endTms); \
    deltaMs = cmsTms_deltaInMilliSeconds(&endTms, &startTms); \
    if (deltaMs >= (1 * MSECS_IN_SEC)) \
    { \
        omciLog_error("Long %s() time %d ms", funcName, deltaMs); \
    } \
}


/* ---- Private Function Prototypes --------------------------------------- */

extern UBOOL8 bcmImg_willFitInFlash(UINT32 imageSize);


/* ---- Private Variables ------------------------------------------------- */

static OmciSwImgInfo SwImageInfo[OMCI_SW_IMAGE_NUM_MAX];
static char *DefaultSwImgVersion[OMCI_SW_IMAGE_NUM_MAX] =
{
    OMCI_SW_IMAGE_0_VERDFLT,
    OMCI_SW_IMAGE_1_VERDFLT
};

static UINT8 Inst2PartTable[OMCI_SW_IMAGE_NUM_MAX] =
{
    [0] = CMS_IMAGE_WR_OPT_PART1,
    [1] = CMS_IMAGE_WR_OPT_PART2
};

static UINT8 Inst2BootPartTableActivate[OMCI_SW_IMAGE_NUM_MAX] =
{
    [0] = BOOT_SET_PART1_IMAGE_ONCE,
    [1] = BOOT_SET_PART2_IMAGE_ONCE
};

static UINT8 Inst2BootPartTableCommit[OMCI_SW_IMAGE_NUM_MAX] =
{
    [0] = BOOT_SET_PART1_IMAGE,
    [1] = BOOT_SET_PART2_IMAGE
};

static RutSwDlInfo_t SwdlInfo = {0, 0, SW_IMG_DL_STATE_INIT, FALSE, 0, NULL, -1};


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  flashImageInThread
*  PURPOSE:   Flashing the image in a thread context.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      When the incremental flashing feature is enabled, the actual flashing
*      is performed during download.
*****************************************************************************/
static void flashImageInThread(void *data)
{
    int rc1, rc2;
    imgutil_img_info_t imgInfo = {0};
    OmciEndswdlCallback cbFunc = (OmciEndswdlCallback)data;
    OmciSwImgId swId = {0};
    OmciSwImgInfo swInfo = {0};

    SwdlInfo.imgBootState = devCtl_getImageState();

    devCtl_setImageState(BOOT_SET_OLD_IMAGE);

    /*
     * Since upgrade isnot complete yet, this call will NOT return
     * actual version info as the new image is not committed yet. Instead
     * it will setup the following img_util_close call to retrieve the
     * version info.
     */
    rc1 = img_util_get_imginfo(SwdlInfo.imgutilHandle, IMGINFO_SRC_BLTIN,
      IMGUTIL_IMGINFO_BIT_VERSION, &imgInfo);

    /*
     * Call img_util_close with imginfo, as we want to retrive image info
     * after the upgrade is complete and the new image is committed.
     */
    rc2 = img_util_close(SwdlInfo.imgutilHandle, NULL, &imgInfo);

    SwdlInfo.imgutilHandle = NULL;
    if (rc2 < 0)
    {
        SwdlInfo.state = SW_IMG_DL_STATE_END_FAIL;
        omciLog_error("img_util_close() failed, ret=%d", rc2);
        goto flashing_exit;
    }
    else
    {
        SwdlInfo.state = SW_IMG_DL_STATE_END_SUCCESS;
        if (rc1 == 0)
        {
            /* Ignore swId.slotNo for now. */
            swId.id = SwdlInfo.instance;
            swInfo.isCommitted = FALSE;
            swInfo.isActive = FALSE;
            swInfo.isValid = TRUE;
            cmsUtl_strncpy(swInfo.imgVersion, (char*)imgInfo.version,
              OMCI_SWIMAGE_VER_LEN + 1);

            if (cbFunc != NULL)
            {
                cbFunc(swId, &swInfo);
            }
        }
        omciPrintf("End flashing image!! rc1=%d\n", rc1);
    }

flashing_exit:
    if (SwdlInfo.state == SW_IMG_DL_STATE_END_SUCCESS)
    {
        devCtl_setImageState(BOOT_SET_OLD_IMAGE);
    }
    else
    {
        devCtl_setImageState(SwdlInfo.imgBootState);
    }

    /* Refresh the SwImageInfo[] content. */
    swdl_initSwImgInfo();

    SwdlInfo.imgBootState = -1;
    SwdlInfo.flashPid = 0;
    SwdlInfo.isFlashPidCreated = FALSE;
    pthread_exit(0);
}

/*****************************************************************************
*  FUNCTION:  createFlashImageThread
*  PURPOSE:   Create a thread to flash the image.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void createFlashImageThread(OmciEndswdlCallback cbFunc)
{
    pthread_t flashThread;
    int rc = 0;

    if (SwdlInfo.isFlashPidCreated == TRUE)
    {
        omciLog_error("Flash thread already running, refuse concurrent SWDL");
        return;
    }

    SwdlInfo.isFlashPidCreated = TRUE;
    /* Create a child thread to flash image. */
    if (pthread_create(&flashThread, NULL, (void*)&flashImageInThread,
      cbFunc) == 0)
    {
        SwdlInfo.flashPid = flashThread;
        /*
         * Detach thread to automatically release its resources
         * (avoid memory leak) after the thread exits.
         */
        if ((rc = pthread_detach(flashThread)) != 0)
        {
            omciLog_error("pthread_detach failed, ret=%d", rc);
        }
    }
    else
    {
        SwdlInfo.flashPid = 0;
        SwdlInfo.isFlashPidCreated = FALSE;
        omciLog_error("Failed to create thread to flash image");
    }
}

/*****************************************************************************
*  FUNCTION:  getSwImageValidFlagNvm
*  PURPOSE:   Get the valid flag for the given software image instance.
*  PARAMETERS:
*      swImgId - software image instance id.
*  RETURNS:
*      Valid flag.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 getSwImageValidFlagNvm(UINT8 swImgId)
{
    SINT32 rv = 0;
    char buf[SWIMG_VALID_FLAG_SIZE + 1] = {0};
    UBOOL8 validFlag = FALSE;

    if (swImgId >= OMCI_SW_IMAGE_NUM_MAX)
    {
        omciLog_error("Invalid swimg id %d", swImgId);
        return validFlag;
    }

    /* Read software image valid flag from scratch-pad. */
    rv = cmsPsp_get(SWIMG_VALID_FLAG_KEY, buf, SWIMG_VALID_FLAG_SIZE);
    if (rv < 0)
    {
        omciLog_error("Load swimg valid flag from SP failed, rv=%d", rv);

        return validFlag;
    }

    /* Previous state is empty when this is the first board initialization. */
    if (buf[0] == '\0')
    {
        buf[0] = '0';
        buf[1] = '0';
    }

    validFlag = (buf[swImgId] == '1') ? TRUE : FALSE;

    return validFlag;
}

/*****************************************************************************
*  FUNCTION:  setSwImageValidFlagNvm
*  PURPOSE:   Set the valid flag for the given software image instance.
*  PARAMETERS:
*      swImgId - software image instance id.
*      isValid - Valid flag.
*  RETURNS:
*  NOTES:
*      None.
*****************************************************************************/
static void setSwImageValidFlagNvm(UINT8 swImgId, UBOOL8 isValid)
{
    SINT32 rv = 0;
    char buf[SWIMG_VALID_FLAG_SIZE + 1] = {0};

    if (swImgId >= OMCI_SW_IMAGE_NUM_MAX)
    {
        omciLog_error("Invalid swimg id %d", swImgId);
        return;
    }

    /* Read software image valid flag from scratch-pad. */
    rv = cmsPsp_get(SWIMG_VALID_FLAG_KEY, buf, SWIMG_VALID_FLAG_SIZE);
    if (rv < 0)
    {
        omciLog_error("Load swimg valid flag from SP failed, rv=%d", rv);
    }

    /* Previous state is empty when this is the first board initialization. */
    if (buf[0] == '\0')
    {
        buf[0] = '0';
        buf[1] = '0';
    }

    buf[swImgId] = isValid ? '1' : '0';
    (void)cmsPsp_set(SWIMG_VALID_FLAG_KEY, &buf, SWIMG_VALID_FLAG_SIZE);
}

/*****************************************************************************
*  FUNCTION:  swdl_initSwImgInfo
*  PURPOSE:   Initialize software image info.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void swdl_initSwImgInfo(void)
{
    int bootPartition = devCtl_getBootedImagePartition();
    int bootState = devCtl_getImageState();
    UINT32 bootedPartition = 1;
    int asciiStrLen;
    char asciiVerStr[OMCI_SWIMAGE_VER_LEN + 1] = {0};
    UINT32 idx;

    /* Use boot state and booted partition values to determine the image state. */
    switch (bootPartition)
    {
        case BOOTED_PART1_IMAGE:
        {
            SwImageInfo[0].isActive  = TRUE;
            /* Must be true because we are booted to this image. */

            if (BOOT_SET_PART1_IMAGE == bootState)
            {
                /* Boot image == boot state. */
                /* Must be true since bootstate points to this image for
                 * the next boot. */
                SwImageInfo[0].isCommitted    = TRUE;
                /* Must be true since we are booting this image at all. */
                SwImageInfo[0].isValid        = TRUE;
            }
            else
            {
                /* Must be true since we are booted to this image. */
                SwImageInfo[0].isValid        = TRUE;
                /* Must be true because boot state points to it for the next boot. */
                SwImageInfo[1].isCommitted    = TRUE;
                /* Must be true because boot state points to it for the next boot. */
                SwImageInfo[1].isValid        = TRUE;
            }

            break;
        }

        case BOOTED_PART2_IMAGE:
        {
            bootedPartition = 2;
            /* Must be true because we are booted to this image. */
            SwImageInfo[1].isActive  = TRUE;

            if (BOOT_SET_PART2_IMAGE == bootState)
            {
                /* Boot image == boot state. */
                /* Must be true since bootstate points to this image for the next boot. */
                SwImageInfo[1].isCommitted    = TRUE;
                /* Must be true since we are booting this image at all. */
                SwImageInfo[1].isValid        = TRUE;
            }
            else
            {
                /* Must be true since we are booted to this image. */
                SwImageInfo[1].isValid        = TRUE;
                /* Must be true because boot state points to it for the next boot. */
                SwImageInfo[0].isCommitted    = TRUE;
                /* Must be true because boot state points to it for the next boot. */
                SwImageInfo[0].isValid        = TRUE;
            }
            break;
        }
        default:
        {
            omciLog_error("Unknown booted partition value %x, failed to set "
              "default attribute for sw image MEs \n", bootPartition);
        }
    }

    for (idx = 0; idx < OMCI_SW_IMAGE_NUM_MAX; idx++)
    {
        memset(&asciiVerStr, 0x0, sizeof(asciiVerStr));
        if (0 != (asciiStrLen = devCtl_getImageVersion(idx + 1,
          asciiVerStr, OMCI_SWIMAGE_VER_LEN)))
        {
            snprintf(SwImageInfo[idx].imgVersion,
              sizeof(SwImageInfo[idx].imgVersion),
              "%s", asciiVerStr);
        }
        else
        {
            snprintf(SwImageInfo[idx].imgVersion,
              sizeof(SwImageInfo[idx].imgVersion),
              "%s", DefaultSwImgVersion[idx]);
        }
    }

    omciLog_notice("Active partition = %d, bootState=%d\n",
      bootedPartition, bootState);
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_getSwImgInfo
*  PURPOSE:   Get software image info.
*  PARAMETERS:
*      swId - software image instance id.
*      swInfoP - pointer to software image info.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_getSwImgInfo(OmciSwImgId swId, OmciSwImgInfo *swInfoP)
{
    UBOOL8 isValidInNvm = FALSE;

    if (swId.id < OMCI_SW_IMAGE_NUM_MAX)
    {
        /* isValid flag in non-volatile memory. */
        isValidInNvm = getSwImageValidFlagNvm(swId.id);

        memcpy(swInfoP, &SwImageInfo[swId.id], sizeof(OmciSwImgInfo));
        swInfoP->isValid |= isValidInNvm;

        omciLog_debug("swId(%d:%d), isValidInNvm=%d, isValid=%d, version=%s",
          swId.slotNo, swId.id, isValidInNvm, swInfoP->isValid,
          swInfoP->imgVersion);

        if ((isValidInNvm == FALSE) && (swInfoP->isValid == TRUE))
        {
            /* Save the valid flag in non-volatile memory. */
            (void)owapi_rut_setSwImageValidFlag(swId, swInfoP->isValid);
        }

        return CMSRET_SUCCESS;
    }

    return CMSRET_INTERNAL_ERROR;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_isFlashImageInProgress
*  PURPOSE:   Check whether the image flashing is in progress.
*  PARAMETERS:
*      swId - software image instance id.
*      resultP - flashing result.
*  RETURNS:
*      TRUE or FALSE.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 owapi_rut_isFlashImageInProgress(OmciSwImgId swId __attribute__((unused)),
  CmsRet *resultP)
{
    if (isFlashImageInProgress() == TRUE)
    {
        *resultP = CMSRET_SUCCESS;
        return TRUE;
    }
    else
    {
        *resultP = (SwdlInfo.state == SW_IMG_DL_STATE_END_FAIL) ?
          CMSRET_INTERNAL_ERROR : CMSRET_SUCCESS;
        return FALSE;
    }
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_startSwdl
*  PURPOSE:   Start software download handler.
*  PARAMETERS:
*      swId - software image instance id.
*      imgSize - software image size.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_startSwdl(OmciSwImgId swId, UINT32 imgSize)
{
    UBOOL8 imgIfEnabled;
    imgutil_open_parms_t openParams = {0};
    CmsRet ret = CMSRET_SUCCESS;
    CmsTimestamp startTms;

    dumpSwdlInfo("Start SWDL 1");

    if (swId.id >= OMCI_SW_IMAGE_NUM_MAX)
    {
        omciLog_error("Invalid swimg id %d\n", swId.id);
        return CMSRET_INVALID_PARAM_VALUE;
    }

    if (isFlashImageInProgress() == TRUE)
    {
        omciLog_error("Flash in progress, rejecting StartSWDL");
        return CMSRET_INTERNAL_ERROR;
    }

    if (((UINT64)imgSize > devCtl_getSdramSize()) ||
      (TRUE != bcmImg_willFitInFlash(imgSize)))
    {
        /* Cannot accept an image that will not fit in RAM or Flash. */
        omciLog_error("software image size of %d bytes exceeds RAM and/or "
          "Flash capacity\n", imgSize);
        return CMSRET_INTERNAL_ERROR;
    }

    /*
     * Clean up any handle left from a previous, incomplete download
     * BEFORE swdlInfoInit() clobbers the pointer to NULL.
     */
    if (SwdlInfo.imgutilHandle != NULL)
    {
        img_util_abort(SwdlInfo.imgutilHandle);
        SwdlInfo.imgutilHandle = NULL;
    }

    swdlInfoInit();

    SwdlInfo.imgBootState = devCtl_getImageState();

    imgIfEnabled = img_util_get_incflash_mode();

    openParams.maxBufSize = imgSize;
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    openParams.clientCtxP = getCmsMsgHandle();
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
    openParams.options = CMS_IMAGE_WR_OPT_NO_REBOOT |
      Inst2PartTable[swId.id];
    openParams.calCrc32Func = (IMGUTIL_CAL_CRC32_FUNC)omciUtl_getCrc32Staged;

    cmsTms_get(&startTms);

    SwdlInfo.imgutilHandle = img_util_open(&openParams);
    SwdlInfo.imageSize = imgSize;
    SwdlInfo.instance = swId.id;
    if (SwdlInfo.imgutilHandle != NULL)
    {
        omciPrintf("omcid: %s image flashing.\n",
          (imgIfEnabled == TRUE) ? "incremental" : "whole");
    }
    else
    {
        omciLog_error("img_util_open() failed");
        ret = CMSRET_INTERNAL_ERROR;
    }

    printFuncProcTime(startTms, "img_util_open");

    SwdlInfo.state = SW_IMG_DL_STATE_START;

    dumpSwdlInfo("Start SWDL 2");

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_dlSection
*  PURPOSE:   Download section handler.
*  PARAMETERS:
*      swId - software image instance id.
*      bufP - segment buffer.
*      bufLen - segment buffer size.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_dlSection(OmciSwImgId swId __attribute__((unused)),
  UINT8 *bufP, UINT32 bufLen)
{
    int byteCount;
    CmsTimestamp startTms;
    CmsRet ret = CMSRET_SUCCESS;

    cmsTms_get(&startTms);

    if (SwdlInfo.imgutilHandle == NULL)
    {
        omciLog_error("dlSection called with no active download");
        return CMSRET_INTERNAL_ERROR;
    }

    byteCount = img_util_write(SwdlInfo.imgutilHandle, bufP, bufLen);
    if ((byteCount < 0) || (byteCount != (int)bufLen))
    {
        omciLog_error("img_util_write() failed, towrite=%d, ret=%d",
          bufLen, byteCount);
        dumpSwdlInfo("Download Section error");
        ret = CMSRET_INTERNAL_ERROR;
    }

    printFuncProcTime(startTms, "img_util_write");

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_endSwdl
*  PURPOSE:   End software download handler.
*  PARAMETERS:
*      swId - software image instance id.
*      imgCrc - software image CRC value.
*      imgSize - software image size.
*      cbFunc - flashing complete callback function.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      The OLT may abort the download operation at any time by sending an
*      end software download message with invalid CRC and image size.
*****************************************************************************/
CmsRet owapi_rut_endSwdl(OmciSwImgId swId __attribute__((unused)),
  UINT32 imgCrc, UINT32 imgSize, OmciEndswdlCallback cbFunc)
{
    imgutil_img_info_t imgInfo = {0};
    int rc;
    CmsTimestamp startTms;

    dumpSwdlInfo("End SWDL");

    cmsTms_get(&startTms);

    if (imgSize != SwdlInfo.imageSize)
    {
        omciLog_error("image size in start software download %u "
          "does not match with image size in end software"
          "download %u",
          SwdlInfo.imageSize, imgSize);

        img_util_abort(SwdlInfo.imgutilHandle);
        SwdlInfo.imgutilHandle = NULL;

        goto err_exit;
    }

    rc = img_util_get_imginfo(SwdlInfo.imgutilHandle, IMGINFO_SRC_CALCOMBO,
      IMGUTIL_IMGINFO_BIT_CRC, &imgInfo);
    if ((rc < 0) || ((rc == 0) && (imgCrc != imgInfo.crc)))
    {
        omciLog_error("image crc 0x%08x in end software download "
          "does not match with the calculated image crc 0x%08x",
          imgCrc, imgInfo.crc);

        img_util_abort(SwdlInfo.imgutilHandle);
        SwdlInfo.imgutilHandle = NULL;

        goto err_exit;
    }

    if (isFlashImageInProgress() == FALSE)
    {
        createFlashImageThread(cbFunc);
        omciPrintf("flash thread created separately...\n");
    }

    SwdlInfo.state = SW_IMG_DL_STATE_END_PENDING;

    return CMSRET_SUCCESS;

err_exit:

    printFuncProcTime(startTms, "img_util_abort");

    return CMSRET_INVALID_PARAM_VALUE;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_activateSwImg
*  PURPOSE:   Activate image handler.
*  PARAMETERS:
*      swId - software image instance id.
*      swInfoP - pointer to software image info.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_activateSwImg(OmciSwImgId swId, OmciSwImgInfo *swInfoP)
{
    UINT8 newState;
    CmsRet ret = CMSRET_SUCCESS;

    dumpSwdlInfo("Activate");

    if (swId.id >= OMCI_SW_IMAGE_NUM_MAX)
    {
        omciLog_error("Invalid swimg id %d\n", swId.id);
        return CMSRET_INVALID_PARAM_VALUE;
    }

    /* Set new boot state. */
    if (swInfoP->isCommitted == TRUE)
    {
        /* Set image state to BOOT_SET_PART(x)_IMAGE. */
        newState = Inst2BootPartTableCommit[swId.id];
    }
    else
    {
        /* Set image state to BOOT_SET_PART(x)_IMAGE_ONCE. */
        newState = Inst2BootPartTableActivate[swId.id];
    }

    ret = devCtl_setImageState(newState);

    SwdlInfo.state = SW_IMG_DL_STATE_ACTIVATE;

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_invalidateConfigFlash
*  PURPOSE:   restoredefault
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_invalidateConfigFlash(void)
{
    char cmd[BUFLEN_512] = {0};

    /*
     * Set uboot env variable to restoredefault (factory reset) on bootup.
     * Refer to targets/fs.src/init.d/system-config.sh.
     */
    snprintf(cmd, sizeof(cmd),
      "echo bcm_restoredefault_on_bootup=1 > /proc/nvram/set");

    owapi_rut_doSystemAction("omcid", cmd);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_commitSwImg
*  PURPOSE:   Commit image handler.
*  PARAMETERS:
*      swId - software image instance id.
*      swInfoP - pointer to software image info.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_commitSwImg(OmciSwImgId swId, OmciSwImgInfo *swInfoP
  __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

    dumpSwdlInfo("Commit");

    if (swId.id >= OMCI_SW_IMAGE_NUM_MAX)
    {
        omciLog_error("Invalid swimg id %d\n", swId.id);
        return CMSRET_INVALID_PARAM_VALUE;
    }

    if (devCtl_setImageState(Inst2BootPartTableCommit[swId.id]) !=
      CMSRET_SUCCESS)
    {
        omciLog_error("setting boot state = %x failed\n",
          Inst2BootPartTableCommit[swId.id]);
        ret = CMSRET_INTERNAL_ERROR;
    }
    else
    {
        /*
         * Commit may occur without ONU reboot, need to refresh the
         * SwImageInfo[] content. Do not call swdl_initSwImgInfo() as
         * devCtl_getImageVersion() can be time-consuming.
         */
        updateSwImgInfoCommit(swId.id);
    }

    SwdlInfo.state = SW_IMG_DL_STATE_COMMIT;

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_setSwImageValidFlag
*  PURPOSE:   Set the valid flag for the given software image instance.
*  PARAMETERS:
*      swId - software image instance id.
*      isValid - whether the software image is valid or not.
*  RETURNS:
*      None.
*  NOTES:
*      This function is to address the issue that the Software image ME
*      instance IsValid attribute value was not correct in certain cases.
*      Test case:
*        - Current committed/active image is version A, inactive image
*          is version B.
*        - Download a valid file. The download is successful (expected).
*        - Reboot the ONU, the inactive image still shows invalid in OMCI MIB.
*          The expected result is valid.
*      A similar case is to download and commit an image, upon activating
*      the image, the other [old] image becomes invalid (incorrect),
*      the expected result is valid but not committed and not active.
*
*      The fix is to save and get software image valid flags from the
*      scratch pad. Get the valid flag during MIB initialization, and set
*      the valid flag during the software operation.
*
*      Alternatively, the valid flag can be saved in the GPON DM.
*****************************************************************************/
CmsRet owapi_rut_setSwImageValidFlag(OmciSwImgId swId, UBOOL8 isValid)
{
    if (swId.id >= OMCI_SW_IMAGE_NUM_MAX)
    {
        omciLog_error("Invalid swimg id %d", swId.id);
        return CMSRET_INVALID_PARAM_VALUE;
    }

    setSwImageValidFlagNvm(swId.id, isValid);

    /*
     * Align the SwImageInfo[] content, set the valid flag for the given
     * software image instance.
     */
    updateSwImgInfoIsValid(swId.id, isValid);

    return CMSRET_SUCCESS;
}

#endif /* OMCISAL_SWDL_1 */
