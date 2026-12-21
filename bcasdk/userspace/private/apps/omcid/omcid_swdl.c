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
*      OMCI software download (software image ME) functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "owrut_api.h"
#include "omciutl_cmn.h"
#include "omcid_priv.h"
#include "omcid_mibhelper.h"


/* ---- Private Constants and Types --------------------------------------- */

#define CMS_SWIMAGE_VER_LEN ((OMCI_SWIMAGE_VER_LEN * 2))
#define BASELINE_SWDL_SECTION_SIZE (31)

#define SWDL_RSP_PRINT_FMT "\n%s %d is responded with %s\n"
#define SWDL_FIS_PRINT_FMT \
  "\n%s %d is received when flashing is being started\n"
#define SWDL_FIP_PRINT_FMT \
  "\n%s %d is received when flashing is still in progress\n"
#define SWDL_FIT_PRINT_FMT \
  "\n%s %d is received when flashing is terminated, responded with %s\n"

typedef struct
{
    UINT16 WindowSize;
    UINT32 ImageSize;
    /* Total size of the received image data in the current SWDL session. */
    UINT32 CurrentImageSize;
    /* The size of the received image data in the current window. */
    UINT32 CurrentWindowSize;
    /* Download section number in the current Download section message. */
    UINT32 CurrentSectionNumber;
    /* AR flag in the current Download section message. */
    UBOOL8 AckRequested;
    UINT32 ExpectedSectionNumber;
    UINT8 *pWindowBuffer;
    UINT32 BufferSizeMax;
    struct
    {
        UINT32 SectionMissing:1;
        /*
         * SW download is considered active from the start up to a reboot,
         * activation, or restart of download.
         */
        UINT32 DownloadActive:1;
    } Flags;
    UINT8 Instance;
    UINT8 ActiveInstance;
    UINT8 EndSwdlMsgCnt;
    /* Download section in error state. */
    UBOOL8 ErrorState;
} SoftwareDownload_t;


/* ---- Macro API definitions --------------------------------------------- */

#define getSlotNo(pkt) (OMCI_PACKET_ME_INST(pkt) >> 8)

/* Prepare OMCI response. */
#define swdlPrepRsp(pkt, reason, pad) \
{ \
    OMCI_PACKET_MSG(pkt)[0] = reason; \
    omci_msg_padding(pkt, pad); \
}

/* Prepare OMCI response for download section: message content size = 2. */
#define dlSectionPrepRsp(pkt, reason, sectionNum) \
{ \
    OMCI_PACKET_MSG(pkt)[0] = reason; \
    OMCI_PACKET_MSG(pkt)[1] = sectionNum; \
    omci_msg_padding(pkt, 2); \
}

/* Send OMCI response with error code and return. */
#define swdlSendErrRspRet(pkt, reason, pad) \
{ \
    OMCI_PACKET_MSG(pkt)[0] = reason; \
    omci_msg_padding(pkt, pad); \
    omci_msg_send_response(pkt); \
    return OMCI_PACKET_MSG(pkt)[0]; \
}

/* Reset SWDL data and free memory. */
#define swdlDataInit() \
{ \
    CMSMEM_FREE_BUF_AND_NULL_PTR(SoftwareDownload.pWindowBuffer); \
    memset(&SoftwareDownload, 0x0, sizeof(SoftwareDownload_t)); \
}

/* Reset SWDL data and send OMCI response with error code. */
#define startSwdlSendErrRspRet(pkt, reason, window) \
{ \
    swdlDataInit(); \
    OMCI_PACKET_MSG(pkt)[1] = window; \
    swdlSendErrRspRet(pkt, reason, 2); \
}

#define swdlLog omciPrintf

#define dumpSwdlData() \
{ \
    swdlLog( \
     "\n----------------------------------------------------------------\n" \
     "SWDL Data: \n" \
     "windowSize = %u, imageSize = %u, curImageSize = %u\n" \
     "curSectionNum = %u, AR = %d, expectedSectionNum = %u\n" \
     "windowBuf = %p, windowBufMax = %u, curWindowBufSize = %u\n" \
     "flags (sectionMiss = %u, dlActive = %u) \n" \
     "inst = %u, activeInst = %u, endSwdlMsgCnt = %u, errorState = %d\n", \
     SoftwareDownload.WindowSize, \
     SoftwareDownload.ImageSize, \
     SoftwareDownload.CurrentImageSize, \
     SoftwareDownload.CurrentSectionNumber, \
     SoftwareDownload.AckRequested, \
     SoftwareDownload.ExpectedSectionNumber, \
     SoftwareDownload.pWindowBuffer, \
     SoftwareDownload.BufferSizeMax, \
     SoftwareDownload.CurrentWindowSize, \
     SoftwareDownload.Flags.SectionMissing, \
     SoftwareDownload.Flags.DownloadActive, \
     SoftwareDownload.Instance, \
     SoftwareDownload.ActiveInstance, \
     SoftwareDownload.EndSwdlMsgCnt, \
     SoftwareDownload.ErrorState); \
}

#define getSwdlErrState() (SoftwareDownload.ErrorState)
#define setSwdlErrState(_val) {SoftwareDownload.ErrorState = (_val);}


/* ---- Private Function Prototypes --------------------------------------- */

static void updateDownloadedSoftwareImageObject(UINT8 instanceId,
  char *versionStr);
static void endswdlCallback(OmciSwImgId swId, OmciSwImgInfo *swInfoP);
static UINT8 getActiveInstanceId(void);
static CmsRet validateMessageIdentifier(omciPacket *pPacket);
static UBOOL8 isFlashImageInProgress(OmciSwImgId swId, CmsRet *resultP);


/* ---- Private Variables ------------------------------------------------- */

static SoftwareDownload_t SoftwareDownload =
  {0, 0, 0, 0, 0, 0, 0, NULL, 0, {0, 0}, 0, 0, 0, FALSE};

static eOmciDbgErr OmciDbgErr = OMCIDBG_ERR_NONE;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  updateDownloadedSoftwareImageObject
*  PURPOSE:   Update version and valid flag of the downloaded image.
*  PARAMETERS:
*      instanceId - software image instance.
*      versionStr - pointer to the version string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateDownloadedSoftwareImageObject(UINT8 instanceId,
  char *versionStr)
{
    UBOOL8 newState = TRUE;
    char version[CMS_SWIMAGE_VER_LEN + 1] = {0};
    int imgVerLen = strlen(versionStr);
    UINT16 offset = 0, wrote = 0, max = sizeof(version);
    int i;

    swdlLog("Software image %d, AsciiVerStr len =%d, %s ...\n",
      instanceId, imgVerLen, versionStr);
    if (imgVerLen > OMCI_SWIMAGE_VER_LEN)
    {
        imgVerLen = OMCI_SWIMAGE_VER_LEN;
    }

    for (i = 0; i < (int)imgVerLen; i++)
    {
        wrote = snprintf(&version[offset], max - offset,
          "%.2X", versionStr[i]);
        offset += wrote;
    }

    mibHelper_modifySoftwareImageObject(instanceId,
      OMCI_SOFTWARE_IMAGE_VALID, (char*)&newState);
    mibHelper_modifySoftwareImageObject(instanceId,
      OMCI_SOFTWARE_IMAGE_VERSION, (char*)&version);
}

/*****************************************************************************
*  FUNCTION:  endswdlCallback
*  PURPOSE:   End SWDL callback function.
*  PARAMETERS:
*      swId - software image id.
*      swInfoP - software image information.
*  RETURNS:
*      None.
*  NOTES:
*      The downloaded image may take some significant time to write into
*      flash. It is expected that owapi_rut_endSwdl() returns immediately,
*      then this callback function is invoked with the image version and
*      final result.
*****************************************************************************/
static void endswdlCallback(OmciSwImgId swId, OmciSwImgInfo *swInfoP)
{
    updateDownloadedSoftwareImageObject(swId.id, swInfoP->imgVersion);
}

/*****************************************************************************
*  FUNCTION:  getActiveInstanceId
*  PURPOSE:   Get the instance id of active software image.
*  PARAMETERS:
*      None.
*  RETURNS:
*      instanceId.
*  NOTES:
*      None.
*****************************************************************************/
static UINT8 getActiveInstanceId(void)
{
    UINT8 activeInstanceId;

    activeInstanceId = (mibHelper_getSoftwareImageAttribute(0,
      OMCI_SOFTWARE_IMAGE_ACTIVE) == TRUE) ? 0 : 1;

    return activeInstanceId;
}

/*****************************************************************************
*  FUNCTION:  validateMessageIdentifier
*  PURPOSE:   Verify the ME class and instance values. Also set
*             the result code in pPacket.
*  PARAMETERS:
*      pPacket - pointer to the OMCI packet.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      ME Class ID must be OMCI_ME_SOFTWARE_IMAGE (7)
*      ME instance must be either 0 or 1
*      ME instance must remain constant throughout software download process
*****************************************************************************/
static CmsRet validateMessageIdentifier(omciPacket *pPacket)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT16 meClass = OMCI_PACKET_ME_CLASS(pPacket);
    UINT8 meMsInst = (OMCI_PACKET_ME_INST(pPacket) >> 8);
    UINT8 meLsInst = (OMCI_PACKET_ME_INST(pPacket) & 0xFF);

    if (meClass != OMCI_ME_SOFTWARE_IMAGE)
    {
        omciLog_error("unknown managed entity class %d", meClass);
        swdlPrepRsp(pPacket, OMCI_MSG_RESULT_UNKNOWN_ME, 1);
        ret = CMSRET_INVALID_PARAM_VALUE;
    }
    /* Make sure the MEID values are all valid. */
    else if (meMsInst != 0 || (meLsInst != 0 && meLsInst != 1))
    {
        omciLog_error("unknown managed entity instance %d %d",
          meMsInst, meLsInst);
        swdlPrepRsp(pPacket, OMCI_MSG_RESULT_UNKNOWN_ME_INST, 1);
        ret = CMSRET_INVALID_PARAM_VALUE;
    }
    /* Make sure the instance number doesn't change during the download process. */
    else if ((TRUE == SoftwareDownload.Flags.DownloadActive) &&
      (meLsInst != SoftwareDownload.Instance))
    {
        omciLog_error("ME instance %d doesn't match the id provided in "
          "Start Software Download %d", meLsInst, SoftwareDownload.Instance);
        swdlPrepRsp(pPacket, OMCI_MSG_RESULT_PARM_ERROR, 1);
        ret = CMSRET_INVALID_PARAM_VALUE;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  isFlashImageInProgress
*  PURPOSE:   Check whether the image flashing is in progress.
*  PARAMETERS:
*      swId - software image instance id.
*      resultP - flashing result.
*  RETURNS:
*      TRUE or FALSE.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 isFlashImageInProgress(OmciSwImgId swId, CmsRet *resultP)
{
    OwSalResourceId rcId = {0};
    OwSalGetParams getParams = {0};
    UBOOL8 isFlashing = FALSE;

    rcId.swId = swId;
    if (_owsal_get(OWSAL_GET_SWDLSTATUS, &rcId, &getParams) == BCMRET_SUCCESS)
    {
        isFlashing = getParams.swdlStatus.isFlashingInProgress;
        *resultP = (CmsRet)getParams.swdlStatus.flashingResult;
    }

    return isFlashing;
}

/*****************************************************************************
*  FUNCTION:  omciswdl_isFlashImageInProgress
*  PURPOSE:   Check whether the flashing is in progress.
*  PARAMETERS:
*      None.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      Current implementation does not care about parallel download/flashing.
*****************************************************************************/
UBOOL8 omciswdl_isFlashImageInProgress(void)
{
    OmciSwImgId swId = {0, 0};
    CmsRet ret = CMSRET_SUCCESS;

    if (SoftwareDownload.Flags.DownloadActive == FALSE)
    {
        /* No need to check further in case SWDL is inactive. */
        return FALSE;
    }
    else
    {
        swId.id = SoftwareDownload.Instance;
        return isFlashImageInProgress(swId, &ret);
    }
}

/*****************************************************************************
*  FUNCTION:  omciswdl_StartSoftwareDownload
*  PURPOSE:   Handles Start software download command.
*  PARAMETERS:
*      pPacket - pointer to OMCI packet.
*      len -  OMCI packet length.
*  RETURNS:
*      omciMsgResult.
*  NOTES:
*      None.
*****************************************************************************/
int omciswdl_StartSoftwareDownload(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    OmciSwImgId swId = {0};
    CmsRet ret = CMSRET_SUCCESS;
    StartSoftwareDownloadMsg_t *pStartSwDownloadMsg = NULL;
    OwSalActionSwdlParams actionParams = {0};
    UBOOL8 attrVal;
    UINT32 winBufSize = 0;

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

    OMCID_DUMP_OMCICMD_HDR_FLUSH(pPacket);

    if (validateMessageIdentifier(pPacket) != CMSRET_SUCCESS)
    {
        /* Send error response, always include both result and window size. */
        OMCI_PACKET_MSG(pPacket)[1] = 0;
        omci_msg_padding(pPacket, 2);
        omci_msg_send_response(pPacket);
        return OMCI_PACKET_MSG(pPacket)[0];
    }

    /*
     * Do not reset SWDL state while a previous image is still being
     * written to flash - that would race the in-flight ACTSWDL_END
     * write with a fresh ACTSWDL_START to the same partition.
     */
    if (SoftwareDownload.Flags.DownloadActive)
    {
        OmciSwImgId prevSwId = {getSlotNo(pPacket), SoftwareDownload.Instance};
        CmsRet flashRet = CMSRET_SUCCESS;

        if (isFlashImageInProgress(prevSwId, &flashRet) == TRUE)
        {
            omciLog_error("Cannot start new download while image %d is "
              "still flashing", SoftwareDownload.Instance);
            OMCI_PACKET_MSG(pPacket)[1] = 0;
            swdlSendErrRspRet(pPacket, OMCI_MSG_RESULT_DEV_BUSY, 2);
        }
    }

    swdlDataInit();

    pStartSwDownloadMsg = (StartSoftwareDownloadMsg_t*)
      OMCI_PACKET_MSG(pPacket);

    SoftwareDownload.Flags.SectionMissing  = FALSE;
    SoftwareDownload.CurrentImageSize      = 0;
    SoftwareDownload.CurrentWindowSize     = 0;
    SoftwareDownload.ExpectedSectionNumber = 0;
    SoftwareDownload.ImageSize = OMCI_NTOHL(&(pStartSwDownloadMsg->ImageSize));
    SoftwareDownload.WindowSize =
      pStartSwDownloadMsg->WindowSize > OMCI_WINDOW_SIZE_DEF ? \
      OMCI_WINDOW_SIZE_DEF : pStartSwDownloadMsg->WindowSize;
    SoftwareDownload.Instance = OMCI_PACKET_SW_IMG_INST(pPacket);
    SoftwareDownload.ActiveInstance = getActiveInstanceId();

    /* Command validation: cannot overwrite a committed image. */
    attrVal = mibHelper_getSoftwareImageAttribute(SoftwareDownload.Instance,
      OMCI_SOFTWARE_IMAGE_COMMIT);
    if (attrVal == TRUE)
    {
        omciLog_error("Cannot overwrite committed software image %d\n",
          SoftwareDownload.Instance);
        /* Send error response and return. */
        startSwdlSendErrRspRet(pPacket, OMCI_MSG_RESULT_PARM_ERROR, 0);
    }

    /* Command validation: cannot overwrite an active image. */
    if (SoftwareDownload.ActiveInstance == SoftwareDownload.Instance)
    {
        omciLog_error("Cannot download software image %d while it is active\n",
          SoftwareDownload.Instance);
        /* Send error response and return. */
        startSwdlSendErrRspRet(pPacket, OMCI_MSG_RESULT_PARM_ERROR, 0);
    }

    swId.slotNo = getSlotNo(pPacket);
    swId.id = SoftwareDownload.Instance;
    actionParams.startSwdlParams.imgSize = SoftwareDownload.ImageSize;
    ret = (CmsRet)_owsal_actionSwdl(OWSAL_ACTSWDL_START, swId,
      &actionParams);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("_owsal_actionSwdl(START) failed, swId(%d:%d), ret=%d",
          swId.slotNo, swId.id, ret);
        /* Send error response and return. */
        startSwdlSendErrRspRet(pPacket, OMCI_MSG_RESULT_PROC_ERROR, 0);
    }

    omciLog_notice("start software download, image size = %u, window size = %u",
      SoftwareDownload.ImageSize, SoftwareDownload.WindowSize);
    swdlLog("\nStart Software Download\n.");
    swdlLog("\tRequested window size = %d, final window size = %d\n",
      pStartSwDownloadMsg->WindowSize + 1, SoftwareDownload.WindowSize + 1);

    /*
     * Allocate new segment with the given size
     * SoftwareDownload.WindowSize + 1 since section number starts from 0
     * OMCI_PACKET_B_MSG_SIZE_MAX - 1 (1 byte for download section number)
     */
    winBufSize = (SoftwareDownload.WindowSize + 1) *
      (OMCI_PACKET_B_MSG_SIZE_MAX - 1);

    SoftwareDownload.pWindowBuffer = cmsMem_alloc(winBufSize, 0);
    if (SoftwareDownload.pWindowBuffer == NULL)
    {
        omciLog_error("failed to allocate memory for segment size = %u", winBufSize);
        /* Clean up lower-layer flash driver handle opened by ACTSWDL_START. */
        memset(&actionParams, 0, sizeof(OwSalActionSwdlParams));
        actionParams.endSwdlParams.imgCrc = 0;
        (void)_owsal_actionSwdl(OWSAL_ACTSWDL_END, swId, &actionParams);

        SoftwareDownload.BufferSizeMax = 0;
        /* Send error response and return. */
        startSwdlSendErrRspRet(pPacket, OMCI_MSG_RESULT_PROC_ERROR, 0);
    }
    else
    {
        SoftwareDownload.BufferSizeMax = winBufSize;
    }

    mibHelper_invalidateSwImageAttrs(SoftwareDownload.Instance);

    /* Copy (window size - 1) to the response packet. */
    OMCI_PACKET_MSG(pPacket)[1] = SoftwareDownload.WindowSize;

    /* Respond with successful result. */
    swdlPrepRsp(pPacket, OMCI_MSG_RESULT_SUCCESS, 2);

    SoftwareDownload.Flags.DownloadActive = TRUE;

    /* Send response message. */
    omci_msg_send_response(pPacket);

    return OMCI_PACKET_MSG(pPacket)[0];
}

/*****************************************************************************
*  FUNCTION:  omciswdl_DownloadSection
*  PURPOSE:   Handles Download section command.
*  PARAMETERS:
*      pPacket - pointer to OMCI packet.
*      len -  OMCI packet length.
*  RETURNS:
*      omciMsgResult.
*  NOTES:
*      None.
*****************************************************************************/
int omciswdl_DownloadSection(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    OmciSwImgId swId = {0};
    OwSalActionSwdlParams actionParams = {0};
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 tcId = OMCI_PACKET_TC_ID(pPacket);
    UINT8 currentSectionNumber = OMCI_PACKET_MSG(pPacket)[0];
    UBOOL8 ackRequested = OMCI_PACKET_ACK_REQ(pPacket);
    UINT16 sectionLen = OMCI_CHECK_DEV_ID_A(pPacket) ?
      BASELINE_SWDL_SECTION_SIZE :
      (OMCI_NTOHS(&pPacket->B.msgLen) - 1);
    /* remainingImageLen is the amount of image data still to be received. */
    UINT32 remainingImageLen = (SoftwareDownload.CurrentImageSize +
      SoftwareDownload.CurrentWindowSize >= SoftwareDownload.ImageSize) ?
      0 : (SoftwareDownload.ImageSize -
      (SoftwareDownload.CurrentImageSize +
      SoftwareDownload.CurrentWindowSize));
    UINT8 currentImageInstance = 0;

    if (getSwdlErrState() != FALSE)
    {
        /* Dump OMCI message content when SWDL is in error state. */
        /* OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE); */
    }

    SoftwareDownload.CurrentSectionNumber = currentSectionNumber;
    SoftwareDownload.AckRequested = ackRequested;

    /*
     * Validate the MEID and make sure each msg targets the original
     * software image instance.
     */
    if (validateMessageIdentifier(pPacket) != CMSRET_SUCCESS)
    {
        /* Send error response, always include both result and section num. */
        OMCI_PACKET_MSG(pPacket)[1] = currentSectionNumber;
        omci_msg_padding(pPacket, 2);
        goto Exit;
    }

    currentImageInstance = OMCI_PACKET_SW_IMG_INST(pPacket);

    swId.slotNo = getSlotNo(pPacket);
    swId.id = currentImageInstance;

    if (OMCI_CHECK_DEV_ID_B(pPacket))
    {
        if ((OMCI_NTOHS(&pPacket->B.msgLen) < 1) ||
          (sectionLen > (OMCI_PACKET_B_MSG_SIZE_MAX - 1)))
        {
            omciLog_error("Download Section (%u)[tcId=%u,AR=%u]:\n"
              "invalid extended msgLen %u, sectionLen %u (max %u)\n",
              currentSectionNumber, tcId, ackRequested,
              OMCI_NTOHS(&pPacket->B.msgLen), sectionLen,
              (OMCI_PACKET_B_MSG_SIZE_MAX - 1));

            dlSectionPrepRsp(pPacket, OMCI_MSG_RESULT_PROC_ERROR,
              currentSectionNumber);

            goto Exit;
        }

        if (SoftwareDownload.CurrentImageSize +
          SoftwareDownload.CurrentWindowSize + sectionLen >
          SoftwareDownload.ImageSize)
        {
            omciLog_error("Download Section (%u)[tcId=%u,AR=%u]:\n"
              "invalid length, current imagesize %u + windowSize %u + "
              "sectionLen %u > expecting imagesize %u\n",
              currentSectionNumber, tcId, ackRequested,
              SoftwareDownload.CurrentImageSize,
              SoftwareDownload.CurrentWindowSize, sectionLen,
              SoftwareDownload.ImageSize);

            dlSectionPrepRsp(pPacket, OMCI_MSG_RESULT_PROC_ERROR,
              currentSectionNumber);

            goto Exit;
        }
    }
    else if (remainingImageLen < sectionLen)
    {
        /*
         * Change section len if at the end of the image to avoid copying
         * pad bytes.
         */
        sectionLen = remainingImageLen;
    }

    if (TRUE != SoftwareDownload.Flags.DownloadActive)
    {
        omciLog_error("Download Section (%u)[tcId=%u,AR=%d]:\n"
          "received when download not in progress\n",
          currentSectionNumber, tcId, ackRequested);

        dlSectionPrepRsp(pPacket, OMCI_MSG_RESULT_PROC_ERROR,
          currentSectionNumber);

        goto Exit;
    }

    /* Note that this block of code is for handling debugging cli cmds. */
    if (OMCIDBG_ERR_NONE != OmciDbgErr)
    {
        swdlLog("error opt is defined as ");

        if (OMCIDBG_ERR_SWDL_SECTION_HOLE == OmciDbgErr)
        {
            if (TRUE != ackRequested)
            {
                /*
                 * If this is any section other than the last one of
                 * a window, clear error state and return to effect
                 * dropping the packet.
                 */

                swdlLog ("1\n");
                OmciDbgErr = OMCIDBG_ERR_NONE;
                return (OMCI_MSG_RESULT_SUCCESS);
            }
        }
        else if (OMCIDBG_ERR_SWDL_SECTION_RSP == OmciDbgErr)
        {
            if (TRUE == ackRequested)
            {
                /*
                 * If this is the last section of a window, clear
                 * error state and return to effect dropping the
                 * packet.
                 */

                swdlLog ("2\n");
                OmciDbgErr = OMCIDBG_ERR_NONE;
                return (OMCI_MSG_RESULT_SUCCESS);
            }
        }
        else if (OMCIDBG_ERR_SWDL_IMAGE_CRC == OmciDbgErr)
        {
            swdlLog ("3\n");
            /*
             * Overwrite some section data in current pkt to cause
             * CRC error.
             */
            OMCI_PACKET_MSG(pPacket)[1] = 0;
            OMCI_PACKET_MSG(pPacket)[2] = 0xFF;
            OMCI_PACKET_MSG(pPacket)[3] = 0x55;
            OMCI_PACKET_MSG(pPacket)[4] = 0xAA;

            /* Clear error state and process pkt like usual. */
            OmciDbgErr = OMCIDBG_ERR_NONE;
        }
    }
    /* End debugging code. */

    if ((ackRequested == TRUE) &&
      (currentSectionNumber != SoftwareDownload.WindowSize))
    {
        /* Not a real error when currentSectionNumber < windowSize. */
        omciLog_notice("Download Section (%u)[tcId=%u,AR=%d]:\n"
          "sectionNum %u smaller than initial windowSize %u\n",
          currentSectionNumber, tcId, ackRequested,
          currentSectionNumber, SoftwareDownload.WindowSize);
    }

    if (currentSectionNumber > SoftwareDownload.WindowSize)
    {
        setSwdlErrState(TRUE);
        dumpSwdlData();

        omciLog_error("Download Section (%u)[tcId=%u,AR=%d]:\n"
          "invalid current sectionNum %u > windowSize %u\n",
           currentSectionNumber, tcId, ackRequested,
           currentSectionNumber, SoftwareDownload.WindowSize);

        /* Send error response and return. */
        dlSectionPrepRsp(pPacket, OMCI_MSG_RESULT_PROC_ERROR,
          currentSectionNumber);

        goto Exit;
    }

    /* Check for section holes. */
    if (currentSectionNumber != SoftwareDownload.ExpectedSectionNumber)
    {
        setSwdlErrState(TRUE);
        dumpSwdlData();

        omciLog_error("Download Section (%u)[tcId=%u,AR=%d]:\n"
          "section missing, current sectionNum %u, "
          "expected sectionNum %u, windowSize %u\n",
          currentSectionNumber, tcId, ackRequested,
          currentSectionNumber,
          SoftwareDownload.ExpectedSectionNumber,
          SoftwareDownload.WindowSize);

        SoftwareDownload.Flags.SectionMissing = TRUE;
        /*
         * We found a hole and flagged it, so now set the next
         * expected section to 1 past the current.
         */
        SoftwareDownload.ExpectedSectionNumber =
          currentSectionNumber + 1;
        if (SoftwareDownload.ExpectedSectionNumber >
          SoftwareDownload.WindowSize)
        {
            SoftwareDownload.ExpectedSectionNumber = 0;
        }

        dlSectionPrepRsp(pPacket, OMCI_MSG_RESULT_PROC_ERROR,
          currentSectionNumber);

        goto Exit;
    }

    /* Check if the window buffer may overflow. */
    if ((SoftwareDownload.CurrentWindowSize + sectionLen) <=
      SoftwareDownload.BufferSizeMax)
    {
        /* Copy the current section into the window buffer. */
        (void)memcpy_s(&SoftwareDownload.pWindowBuffer[
          SoftwareDownload.CurrentWindowSize], sectionLen,
          &OMCI_PACKET_MSG(pPacket)[1], sectionLen);
        SoftwareDownload.CurrentWindowSize += sectionLen;

        /* By default respond with success result. */
        OMCI_PACKET_MSG(pPacket)[0] = OMCI_MSG_RESULT_SUCCESS;
    }
    else
    {
        /*
         * This is catastrophic. The OLT is not following the protocol,
         * there is no way to recover the SWDL process gracefully.
         * report an error.
         */
        setSwdlErrState(TRUE);
        dumpSwdlData();

        omciLog_error("Download Section (%u)[tcId=%u,AR=%d]:\n"
          "section window overflow, current sectionNum %u, "
          "expected sectionNum %u, windowSize %u, "
          "current windowBufSize %u + sectionLen %u > windowBufMax %u\n",
          currentSectionNumber, tcId, ackRequested,
          currentSectionNumber, SoftwareDownload.ExpectedSectionNumber,
          SoftwareDownload.WindowSize,
          SoftwareDownload.CurrentWindowSize, sectionLen,
          SoftwareDownload.BufferSizeMax);

        dlSectionPrepRsp(pPacket, OMCI_MSG_RESULT_PROC_ERROR,
          currentSectionNumber);
        SoftwareDownload.Flags.SectionMissing = TRUE;
        goto Exit;
    }

    /*
     * Only process end of window and send response if ackRequested
     * is TRUE.
     */
    if (TRUE == ackRequested)
    {
        omciLog_notice("SWDL_INFO before Download Section response, "
          "WindowSize = %u, CurrentSectionNumber = %u, "
          "ImageSize = %u, CurrentImageSize = %u, Segment Size = %u, "
          "RemainingImageSize = %u\n",
          SoftwareDownload.WindowSize,
          currentSectionNumber,
          SoftwareDownload.ImageSize,
          SoftwareDownload.CurrentImageSize,
          SoftwareDownload.CurrentWindowSize,
          remainingImageLen);
        putchar('.');
        fflush(stdout);

        /* Copy download section number to the response packet */
        OMCI_PACKET_MSG(pPacket)[1] = currentSectionNumber;
        omci_msg_padding(pPacket, 2);

        /*
         * Only copy the window to the image buffer if no missing
         * section error.
         */
        if (FALSE == SoftwareDownload.Flags.SectionMissing)
        {
            actionParams.dlSectionParams.bufP =
              &SoftwareDownload.pWindowBuffer[0];
            actionParams.dlSectionParams.bufLen =
             SoftwareDownload.CurrentWindowSize;
            ret = (CmsRet)_owsal_actionSwdl(OWSAL_ACTSWDL_DLSECTION,
              swId, &actionParams);
            if (ret != CMSRET_SUCCESS)
            {
                omciLog_error("_owsal_actionSwdl(DLSECTION) failed, "
                  "swId(%d:%d), ret=%d",
                  swId.slotNo, swId.id, ret);
                dlSectionPrepRsp(pPacket, OMCI_MSG_RESULT_PROC_ERROR,
                  currentSectionNumber);
            }
            else
            {
                setSwdlErrState(FALSE);
                SoftwareDownload.CurrentImageSize +=
                  SoftwareDownload.CurrentWindowSize;
                /* Free segment memory but not image. */
                if (SoftwareDownload.CurrentImageSize ==
                  SoftwareDownload.ImageSize)
                {
                    CMSMEM_FREE_BUF_AND_NULL_PTR(
                      SoftwareDownload.pWindowBuffer);
                    SoftwareDownload.BufferSizeMax = 0;
                }
            }
        }
        else
        {
            setSwdlErrState(TRUE);
            dumpSwdlData();

            omciLog_error("Download Section (%u)[tcId=%u,AR=%d]:\n"
              "section missing\n",
              currentSectionNumber, tcId, ackRequested);

            /* Report section hole if one has been detected. */
            dlSectionPrepRsp(pPacket, OMCI_MSG_RESULT_PROC_ERROR,
              currentSectionNumber);
            SoftwareDownload.Flags.SectionMissing = FALSE;
        }

        /*
         * AR==1 means end of window so next section
         * should be 0 at start of next window.
         */
        SoftwareDownload.ExpectedSectionNumber = 0;
        SoftwareDownload.CurrentWindowSize = 0;
    }
    else
    {
        SoftwareDownload.ExpectedSectionNumber =
        (SoftwareDownload.ExpectedSectionNumber < SoftwareDownload.WindowSize) ?
          SoftwareDownload.ExpectedSectionNumber + 1 : 0;
    }

Exit:
    omci_msg_send_response(pPacket);
    return OMCI_PACKET_MSG(pPacket)[0];
}

/*****************************************************************************
*  FUNCTION:  omciswdl_EndSoftwareDownload
*  PURPOSE:   Handles End software download command.
*  PARAMETERS:
*      pPacket - pointer to OMCI packet.
*      len -  OMCI packet length.
*  RETURNS:
*      omciMsgResult.
*  NOTES:
*      None.
*****************************************************************************/
int omciswdl_EndSoftwareDownload(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    OmciSwImgId swId = {0};
    OwSalActionSwdlParams actionParams = {0};
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 imageCrc = 0, imageSize = 0;
    UINT8 currentImageInstance = 0;
    UBOOL8 isFlashing = FALSE;
    CmsRet flashingResult = CMSRET_SUCCESS;

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

    OMCID_DUMP_OMCICMD_HDR_FLUSH(pPacket);

    dumpSwdlData();

    if (validateMessageIdentifier(pPacket) != CMSRET_SUCCESS)
    {
        /* Send error response message. */
        goto Exit;
    }

    if (TRUE != SoftwareDownload.Flags.DownloadActive)
    {
        omciLog_error("End software download msg received when download "
          "not in progress");
        swdlPrepRsp(pPacket, OMCI_MSG_RESULT_PROC_ERROR, 1);
        goto Exit;
    }

    /*
     * Any active download ends with receipt of valid occurrence
     * of this msg type, regardless of whether the image is valid,
     * is flashed, etc.
     */

    currentImageInstance = OMCI_PACKET_SW_IMG_INST(pPacket);

    swId.slotNo = getSlotNo(pPacket);
    swId.id = currentImageInstance;

    SoftwareDownload.EndSwdlMsgCnt++;
    isFlashing = isFlashImageInProgress(swId, &flashingResult);
    if ((isFlashing == FALSE) && (SoftwareDownload.EndSwdlMsgCnt > 1))
    {
        omciMsgResult msgResult;

        /* If the flashing is terminated then set DownloadActive to FALSE. */
        SoftwareDownload.Flags.DownloadActive = FALSE;
        msgResult = (flashingResult == CMSRET_SUCCESS) ?
          OMCI_MSG_RESULT_SUCCESS : OMCI_MSG_RESULT_PROC_ERROR;
        swdlPrepRsp(pPacket, msgResult, 1);
        swdlLog(SWDL_FIT_PRINT_FMT, "End download", currentImageInstance,
          ((msgResult == OMCI_MSG_RESULT_SUCCESS) ?
            "SUCCESS" : "ERROR"));
        omci_msg_send_response(pPacket);
        return msgResult;
    }
    else if (isFlashing == TRUE)
    {
        /* If flashing is still in progress then respond DEV_BUSY. */
        swdlLog(SWDL_FIP_PRINT_FMT, "End download", currentImageInstance);
        /* Send error response and return. */
        swdlSendErrRspRet(pPacket, OMCI_MSG_RESULT_DEV_BUSY, 1);
    }

    /* Get the given CRC. */
    imageCrc = OMCI_NTOHL(&OMCI_PACKET_MSG(pPacket)[0]);
    /* Get the given image size. */
    imageSize = OMCI_NTOHL(&OMCI_PACKET_MSG(pPacket)[4]);
    omciLog_notice("End software download %d, "
      "image CRC = 0x%08x, image size = %u",
      currentImageInstance, imageCrc, imageSize);

    actionParams.endSwdlParams.imgCrc = imageCrc;
    actionParams.endSwdlParams.imgSize = imageSize;
    actionParams.endSwdlParams.cbFunc = endswdlCallback;
    ret = (CmsRet)_owsal_actionSwdl(OWSAL_ACTSWDL_END, swId,
      &actionParams);
    if (ret != CMSRET_SUCCESS)
    {
        SoftwareDownload.Flags.DownloadActive = FALSE;
        swdlLog(SWDL_RSP_PRINT_FMT, "End download", currentImageInstance,
          "ERROR");
        /* Send error response and return. */
        swdlSendErrRspRet(pPacket, OMCI_MSG_RESULT_PROC_ERROR, 1);
    }

    /*
     * If no errors then send device busy response message
     * since image should be flashed next.
     */
    swdlLog(SWDL_FIS_PRINT_FMT, "End download", currentImageInstance);
    swdlPrepRsp(pPacket, OMCI_MSG_RESULT_DEV_BUSY, 1);

Exit:
    omci_msg_send_response(pPacket);
    return OMCI_PACKET_MSG(pPacket)[0];
}

/*****************************************************************************
*  FUNCTION:  omciswdl_ActivateImage
*  PURPOSE:   Handles Activate image command.
*  PARAMETERS:
*      pPacket - pointer to OMCI packet.
*      len -  OMCI packet length.
*  RETURNS:
*      omciMsgResult.
*  NOTES:
*      None.
*****************************************************************************/
int omciswdl_ActivateImage(omciPacket *pPacket,
  int len __attribute__((unused)))
{
    OmciSwImgId swId = {0};
    OwSalActionSwdlParams actionParams = {0};
    CmsRet ret = CMSRET_SUCCESS;
    UINT8 currentImageInstance = 0, OtherImageInstance = 0;
    UBOOL8 isFlashing = FALSE;
    CmsRet flashingResult = CMSRET_SUCCESS;
    OmciRebootInfo *rebootInfoP = NULL;

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

    OMCID_DUMP_OMCICMD_HDR_FLUSH(pPacket);

    dumpSwdlData();

    if (validateMessageIdentifier(pPacket) != CMSRET_SUCCESS)
    {
        /* Send error response message. */
        omci_msg_send_response(pPacket);
        return OMCI_PACKET_MSG(pPacket)[0];
    }

    currentImageInstance = OMCI_PACKET_SW_IMG_INST(pPacket);
    if (currentImageInstance == 0)
    {
        OtherImageInstance = 1;
    }

    swId.slotNo = getSlotNo(pPacket);
    swId.id = currentImageInstance;

    /* If flashing is still in progress then respond DEV_BUSY. */
    isFlashing = isFlashImageInProgress(swId, &flashingResult);
    if (isFlashing == TRUE)
    {
        swdlLog(SWDL_FIP_PRINT_FMT, "Activate image", currentImageInstance);
        /* Send error response and return. */
        swdlSendErrRspRet(pPacket, OMCI_MSG_RESULT_DEV_BUSY, 1);
    }

    if (mibHelper_getSoftwareImageAttribute(currentImageInstance,
      OMCI_SOFTWARE_IMAGE_VALID) == TRUE)
    {
        UBOOL8 newState = TRUE;

        rebootInfoP = cmsMem_alloc(sizeof(OmciRebootInfo), ALLOC_ZEROIZE);
        if (rebootInfoP == NULL)
        {
            omciLog_error("failed to allocate memory, size %d",
              sizeof(OmciRebootInfo));
            swdlSendErrRspRet(pPacket, OMCI_MSG_RESULT_PROC_ERROR, 1);
        }

        rebootInfoP->slotId = swId.slotNo;
        rebootInfoP->reason = REBOOT_REASON_ACTIMG;
        if (OMCI_CHECK_DEV_ID_B(pPacket) &&
          (OMCI_NTOHS(&pPacket->B.msgLen) == 0))
        {
            rebootInfoP->flag = REBOOT_UC;
        }
        else
        {
            rebootInfoP->flag = OMCI_PACKET_MSG(pPacket)[0];
        }

        swdlPrepRsp(pPacket, OMCI_MSG_RESULT_SUCCESS, 1);

        /*
         * Send successful response message right away
         * since accessing flash is slow in some boards.
         */
        swdlLog(SWDL_RSP_PRINT_FMT, "Activate image", currentImageInstance,
          "SUCCESS");
        omci_msg_send_response(pPacket);

        actionParams.imgInfoParams.isCommitted =
          mibHelper_getSoftwareImageAttribute(currentImageInstance,
          OMCI_SOFTWARE_IMAGE_COMMIT);
        ret = (CmsRet)_owsal_actionSwdl(OWSAL_ACTSWDL_ACTIVATE,
          swId, &actionParams);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("_owsal_actionSwdl(ACTIVATE) failed, "
              "swId(%d:%d), ret=%d - response already sent as SUCCESS, "
              "leaving MIB unmodified and skipping reboot",
              swId.slotNo, swId.id, ret);
            cmsMem_free(rebootInfoP);
            return OMCI_MSG_RESULT_PROC_ERROR;
        }

        /*
         * Only reflect the new active image in the MIB - and only
         * schedule the reboot - once the hardware activation has
         * actually succeeded, so MIB state does not diverge from
         * what's really in the boot partition.
         */

        /*
         * Set "isActive" attribute of the given Software Image
         * instance to be active.
         */
        mibHelper_modifySoftwareImageObject(currentImageInstance,
          OMCI_SOFTWARE_IMAGE_ACTIVE, (char*)&newState);
        /*
         * Set "isActive" attribute of the other Software Image
         * instance to be inactive.
         */
        newState = FALSE;
        mibHelper_modifySoftwareImageObject(OtherImageInstance,
          OMCI_SOFTWARE_IMAGE_ACTIVE, (char*)&newState);

        omciLog_notice("OMCID sleeps 1 seconds before reboot");
        if (cmsTmr_set(tmrHandle, omcidHelper_systemReboot, rebootInfoP,
          1000, "omci_reboot") != CMSRET_SUCCESS)
        {
            omciLog_error("setting delayed timer failed. Rebooting ONU...\n");
            omcidHelper_systemReboot(rebootInfoP);
        }
        else
        {
            swdlLog("Rebooting ONU...\n");
        }
    }
    else
    {
        omciLog_error("cannot activate image %d whose valid "
          "attribute is not set", currentImageInstance);
        swdlLog(SWDL_RSP_PRINT_FMT, "Activate image", currentImageInstance,
          "PARM_ERROR");
        swdlPrepRsp(pPacket, OMCI_MSG_RESULT_PARM_ERROR, 1);
        omci_msg_send_response(pPacket);
    }

    return OMCI_PACKET_MSG(pPacket)[0];
}

/*****************************************************************************
*  FUNCTION:  omciswdl_CommitImage
*  PURPOSE:   Handles Commit command.
*  PARAMETERS:
*      pPacket - pointer to OMCI packet.
*      len -  OMCI packet length.
*  RETURNS:
*      omciMsgResult.
*  NOTES:
*      None.
*****************************************************************************/
int omciswdl_CommitImage(omciPacket *pPacket, int len __attribute__((unused)))
{
    OmciSwImgId swId = {0, 0};
    OwSalActionSwdlParams actionParams = {0};
    CmsRet ret = CMSRET_SUCCESS;
    UINT8 currentImageInstance = 0, OtherImageInstance = 0;
    UBOOL8 isFlashing = FALSE;
    CmsRet flashingResult = CMSRET_SUCCESS;

    OMCID_DUMP_PACKET(pPacket, OMCI_PACKET_A_SIZE);

    OMCID_DUMP_OMCICMD_HDR_FLUSH(pPacket);

    dumpSwdlData();

    if (validateMessageIdentifier(pPacket) != CMSRET_SUCCESS)
    {
        /* Send error response message. */
        omci_msg_send_response(pPacket);
        return OMCI_PACKET_MSG(pPacket)[0];
    }

    currentImageInstance = OMCI_PACKET_SW_IMG_INST(pPacket);
    if (currentImageInstance == 0)
    {
        OtherImageInstance = 1;
    }

    swId.slotNo = getSlotNo(pPacket);
    swId.id = currentImageInstance;

    /* If flashing is still in progress then respond DEV_BUSY. */
    isFlashing = isFlashImageInProgress(swId, &flashingResult);
    if (isFlashing == TRUE)
    {
        swdlLog(SWDL_FIP_PRINT_FMT, "Commit image", currentImageInstance);
        /* Send error response and return. */
        swdlSendErrRspRet(pPacket, OMCI_MSG_RESULT_DEV_BUSY, 1);
    }

    if (mibHelper_getSoftwareImageAttribute(currentImageInstance,
      OMCI_SOFTWARE_IMAGE_VALID) == TRUE)
    {
        UBOOL8 newState = TRUE;

        /* Respond with successful result. */
        swdlPrepRsp(pPacket, OMCI_MSG_RESULT_SUCCESS, 1);

        /*
         * Send successful response message right away
         * since accessing flash is slow in some boards.
         */
        swdlLog(SWDL_RSP_PRINT_FMT, "Commit image", currentImageInstance,
          "SUCCESS");
        omci_msg_send_response(pPacket);

        swId.slotNo = getSlotNo(pPacket);
        swId.id = currentImageInstance;
        ret = (CmsRet)_owsal_actionSwdl(OWSAL_ACTSWDL_COMMIT,
          swId, &actionParams);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("_owsal_actionSwdl(COMMIT) failed, "
              "swId(%d:%d), ret=%d - response already sent as SUCCESS, "
              "leaving MIB unmodified",
              swId.slotNo, swId.id, ret);
            return OMCI_MSG_RESULT_PROC_ERROR;
        }

        /*
         * Only reflect the commit in the MIB once the hardware
         * commit has actually succeeded, so MIB state does not
         * diverge from the real boot partition state.
         */

        /*
         * Set "isCommited" attribute of the given Software Image
         * instance to be committed.
         */
        mibHelper_modifySoftwareImageObject(currentImageInstance,
          OMCI_SOFTWARE_IMAGE_COMMIT, (char*)&newState);
        /*
         * Set "isCommited" attribute of the other Software Image
         * instance to be un-committed.
         */
        newState = FALSE;
        mibHelper_modifySoftwareImageObject(OtherImageInstance,
          OMCI_SOFTWARE_IMAGE_COMMIT, (char*)&newState);
    }
    else
    {
        omciLog_error("cannot commit image %d whose valid "
          "attribute is not set", currentImageInstance);
        swdlLog(SWDL_RSP_PRINT_FMT, "Commit image", currentImageInstance,
          "PARM_ERROR");
        swdlPrepRsp(pPacket, OMCI_MSG_RESULT_PARM_ERROR, 1);
        omci_msg_send_response(pPacket);
    }

    return OMCI_PACKET_MSG(pPacket)[0];
}

/*****************************************************************************
*  FUNCTION:  omciswdl_setErrorMode
*  PURPOSE:   Debug code to cause SWDL errors.
*  PARAMETERS:
*      mode - SWDL error mode.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciswdl_setErrorMode(eOmciDbgErr mode)
{
    if (mode < OMCIDBG_ERR_MAX)
    {
        OmciDbgErr = mode;
    }
    else
    {
        omciLog_error("Invalid value, mode=%d", mode);
    }
}
