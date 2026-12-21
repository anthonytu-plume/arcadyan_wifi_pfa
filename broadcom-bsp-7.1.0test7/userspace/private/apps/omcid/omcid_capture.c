/***********************************************************************
 *
 *  Copyright (c) 2008 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:omcid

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
*      OMCI message capture and playback related functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <errno.h>
#include <fcntl.h>

#include "owsvc_api.h"
#include "omcipkt_defs.h"
#include "omcid_priv.h"
#include "omcid_capture.h"


/* ---- Macros ------------------------------------------------------------ */

/* OMCI capture file header format and arguments. */
#define OMCI_CAPTURE_HEADER_FORMAT_WRITE \
  "%s %s %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n"
#define OMCI_CAPTURE_HEADER_FORMAT_READ \
  "%30s %30s %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n"

#define OMCI_CAPTURE_HEADER_ARGS_WRITE(start_time, stop_time) \
  start_time, stop_time, \
  OmciCapture.logFileAllocSize, OmciCapture.maxMsgCount, \
  OmciCapture.actualMsgCnt, OmciCapture.eofOption, \
  OmciCapture.section[0].maxMsgCnt, OmciCapture.section[0].actualMsgCnt, \
  OmciCapture.section[0].lostMsgCnt, OmciCapture.section[0].nextMsg, \
  OmciCapture.section[0].oldestMsg, \
  OmciCapture.section[1].maxMsgCnt, OmciCapture.section[1].actualMsgCnt, \
  OmciCapture.section[1].lostMsgCnt, OmciCapture.section[1].nextMsg, \
  OmciCapture.section[1].oldestMsg

#define OMCI_CAPTURE_HEADER_ARGS_READ() \
  OmciCapture.startTimeStamp, OmciCapture.stopTimeStamp, \
  &OmciCapture.logFileAllocSize, &OmciCapture.maxMsgCount, \
  &OmciCapture.actualMsgCnt, (UINT32*)&OmciCapture.eofOption, \
  &OmciCapture.section[0].maxMsgCnt, &OmciCapture.section[0].actualMsgCnt, \
  &OmciCapture.section[0].lostMsgCnt, &OmciCapture.section[0].nextMsg, \
  &OmciCapture.section[0].oldestMsg, &OmciCapture.section[1].maxMsgCnt, \
  &OmciCapture.section[1].actualMsgCnt, &OmciCapture.section[1].lostMsgCnt, \
  &OmciCapture.section[1].nextMsg, &OmciCapture.section[1].oldestMsg


/* ---- Private Constants and Types --------------------------------------- */

/* Fixed length of timestamp tag format "%010d.%010d:omci capture:". */
#define CAPTURE_TAG_LENGTH              35
/* Total record size: 35 bytes tag + 96 bytes message + 1 newline char. */
#define LOG_FILE_RECORD_SIZE            132


/* ---- Macro API definitions --------------------------------------------- */

#define printFileOpError(name, rc) \
{ \
    if (rc < 0) \
    { \
        omciLog_error("%s() failed, errno=%s(%d)", \
          name, strerror(errno), errno); \
    } \
}


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

OmciCaptureReplay_t OmciCapture = {STOP_ON_EOF,NULL,NULL,\
  "%010d.%010d:omci capture:",OMCI_CAPTURE_DIR,OMCI_CAPTURE_BASENAME,\
  "","","","",0,0,0,0,{{0,0,0,0,0},{0,0,0,0,0}},{0,0,0,0}};

static char blankMsg[132] = "0000000000000000000000000000000000000000000000000"
  "00000000000000000000000000000000000000000000000000000000000000000000"
  "00000000000000";


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omci_capture_msg
*  PURPOSE:   Perform the capture of each msg provided as input to the log
*             file, console, or both.
*  PARAMETERS:
*      rxBuffer - pointer to the receive buffer holding the msg to be captured.
*      len - actual size of the received msg.
*  RETURN:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_capture_msg(UINT8 *rxBuffer, int len)
{
    CmsTimestamp tms;
    char *hexString = NULL;
    int wrote = 0;
    int rc = 0;

    if ((TRUE != omciCaptureIsActive()) ||
      (FALSE != omciCaptureIsReplaying()))
    {
        return;
    }

    /* Only log a maximum length of OMCI_PACKET_A_SIZE. */
    len = (len > OMCI_PACKET_A_SIZE) ? OMCI_PACKET_A_SIZE : len;

    memset(OmciCapture.textBuffer, 0, LOG_FILE_RECORD_SIZE);

    /* First write capture tag with timestamp. */
    cmsTms_get(&tms);
    wrote = snprintf(OmciCapture.textBuffer, LOG_FILE_RECORD_SIZE,
      OmciCapture.tagFormatStr, tms.sec, tms.nsec);
    rc = (wrote != CAPTURE_TAG_LENGTH) ? -1 : 0;
    rc = (rc < 0) ? rc :
      ((cmsUtl_binaryBufToHexString(rxBuffer, len, &hexString)
      != CMSRET_SUCCESS) ? -1 : 0);

    /* Then write the OMCI message in hex string. */
    rc = (rc < 0) ? rc :
      ((memcpy_s(&OmciCapture.textBuffer[CAPTURE_TAG_LENGTH],
      (sizeof(OmciCapture.textBuffer) - CAPTURE_TAG_LENGTH),
      hexString, len * 2) != 0) ? -1 : 0);
    cmsMem_free(hexString);

    if (rc < 0)
    {
        omciLog_error("len=%d, wrote=%d, rc=%d", len, wrote, rc);
        return;
    }

    fprintf(OmciCapture.pDstLogFile, "%s\n", OmciCapture.textBuffer);
    OmciCapture.actualMsgCnt++;
    OmciCapture.section[0].actualMsgCnt++;
    OmciCapture.section[0].nextMsg = OmciCapture.section[0].actualMsgCnt + 1;
    if (OmciCapture.actualMsgCnt >= OmciCapture.maxMsgCount)
    {
        omciCaptureSetActive(FALSE);
        omciPrintf("Omci capture: End of file reached, capture terminated\n");
    }
}

/*****************************************************************************
*  FUNCTION:  omci_capture_view
*  PURPOSE:   View a set of captured OMCI messages by printing each one in
*             the file.
*  PARAMETERS:
*      useAltFilenameFlag - indication of using the pAltFilename.
*      pAltFilename - location of the saved captured file.
*  RETURN:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_capture_view(UINT32 useAltFilenameFlag, char *pAltCaptureFilename)
{
    char *pFilename = OmciCapture.fullFileName;

    if (FALSE == omciCaptureIsActiveOrReplaying())
    {
        if (NULL != OmciCapture.pDstLogFile)
        {
            omci_capture_control(0, STOP);
        }

        /* Use alternative filename if provided by user. */
        if (TRUE == useAltFilenameFlag)
        {
            pFilename = pAltCaptureFilename;
        }

        omciPrintf("OMCI Capture view: Opening file %s ...\n", pFilename);

        OmciCapture.pSrcLogFile = fopen(pFilename, "r");

        if (NULL != OmciCapture.pSrcLogFile)
        {
            UINT32 msgCounter = 0;

            omci_capture_get_log_file_header();

            omciPrintf("\nOMCI capture view: message viewing is enabled.\n\n");

            snprintf(OmciCapture.textBuffer, sizeof(OmciCapture.textBuffer),
              OMCI_CAPTURE_HEADER_FORMAT_WRITE,
              OMCI_CAPTURE_HEADER_ARGS_WRITE(OmciCapture.startTimeStamp,
              OmciCapture.stopTimeStamp));
            omciPrintf("%-256.256s\n", OmciCapture.textBuffer);

            /* Copy message data from source file to destination file. */
            while ((msgCounter < OmciCapture.actualMsgCnt) &&
              (NULL != fgets(OmciCapture.textBuffer, LOG_FILE_RECORD_SIZE + 2,
              OmciCapture.pSrcLogFile)))
            {
                omciPrintf("%s", OmciCapture.textBuffer);
                msgCounter++;
            }
            omciPrintf("\nOMCI capture view: %d messages displayed from %s. "
              "Msg file viewing complete.\n", msgCounter, pFilename);

            fclose(OmciCapture.pSrcLogFile);
            OmciCapture.pSrcLogFile = NULL;
        }
        else
        {
            omciPrintf("\nFailed to open internal omci message capture file "
              "%s for viewing \n", OmciCapture.fullFileName);
        }
    }
    else
    {
        omciPrintf("\nCan't start OMCI captured message viewing while capture or "
          "replay are active\n");
    }
}

/*****************************************************************************
*  FUNCTION:  omci_capture_replay_control
*  PURPOSE:   OMCI replay control.
*  PARAMETERS:
*      useAltFilenameFlag - indication of using the pAltCaptureFilename.
*      pAltFilename - file name.
*      option - start, stop or restart.
*  RETURN:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_capture_replay_control(UINT32 useAltFilenameFlag,
  char *pAltCaptureFilename, OmciCaptureState_t option)
{
    char *pFilename = OmciCapture.fullFileName;

    switch (option)
    {
        case STOP:
        {
            if (omciCaptureIsReplaying())
            {
                if (NULL != OmciCapture.pSrcLogFile)
                {
                    fclose(OmciCapture.pSrcLogFile);
                }
                OmciCapture.pSrcLogFile     = NULL;
                omciCaptureSetReplaying(FALSE);
            }

            omciPrintf("\nOMCI message replay is disabled.\n");
            break;
        }
        case RESTART:
        case START:
        {
            if (FALSE == omciCaptureIsActive())
            {
                if (NULL != OmciCapture.pDstLogFile)
                {
                    omci_capture_control(0, STOP);
                }
                /* Use alternative filename if provided by user. */
                if (TRUE == useAltFilenameFlag)
                {
                    pFilename = pAltCaptureFilename;
                }

                omciPrintf("OMCI Capture Replay: Opening file %s ...\n", pFilename);
                OmciCapture.pSrcLogFile = fopen(pFilename, "r");

                if (NULL == OmciCapture.pSrcLogFile)
                {
                    omciPrintf("\nFailed to open omci message file %s for replay\n",
                      pFilename);
                    break;
                }

                /* Read in file header and position read pointer at first msg. */
                omci_capture_get_log_file_header();

                omciPrintf("\nOMCI Capture Replay: "
                  "Will replay %d messages from %s\n",
                  OmciCapture.actualMsgCnt, pFilename);

                omciCaptureSetReplaying(TRUE);

                OmciCapture.replayedMsgCount = 0;
            }
            else
            {
                omciPrintf("\nCan't start OMCI message replay while "
                  "capture or viewing are active\n");
            }

            break;
        }
    }
}

/*****************************************************************************
*  FUNCTION:  omci_capture_put_log_file_header
*  PURPOSE:   Write log file header to the beginning of the destination file.
*             This reserves space for final header values that will be written
*             when capture terminates.
*  PARAMETERS:
*      tempStr - pointer to a string representing the current value of the
*        stop time stamp, which may just be a dummy value.
*  RETURN:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_capture_put_log_file_header(char *tempStr)
{
    int rc;

    rc = fseek(OmciCapture.pDstLogFile, 0, 0);
    printFileOpError("fseek", rc);

    snprintf(OmciCapture.textBuffer, sizeof(OmciCapture.textBuffer),
      OMCI_CAPTURE_HEADER_FORMAT_WRITE,
      OMCI_CAPTURE_HEADER_ARGS_WRITE(OmciCapture.startTimeStamp, tempStr));
    fprintf(OmciCapture.pDstLogFile, "%-256.256s\n", OmciCapture.textBuffer);
}

/*****************************************************************************
*  FUNCTION:  omci_capture_get_log_file_header
*  PURPOSE:   Perform a read from the beginning of the file currently opened
*             as the src log file and input the previously written values
*             of the log file header. This operation is put into a function
*             because it needs to be performed at multiple locations in the
*             code.
*  PARAMETERS:
*      None.
*  RETURN:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_capture_get_log_file_header(void)
{
    int rc;

    rc = fseek(OmciCapture.pSrcLogFile, 0, 0);
    printFileOpError("fseek", rc);

    /* Timestamp format: 10 digits.10 digits (21 chars total including dot). */
    rc = fscanf(OmciCapture.pSrcLogFile,
      OMCI_CAPTURE_HEADER_FORMAT_READ,
      OMCI_CAPTURE_HEADER_ARGS_READ());
    if (rc < 0)
    {
        omciLog_error("fscanf() failed");
    }
}

/*****************************************************************************
*  FUNCTION:  omci_capture_control
*  PURPOSE:   Enable/disable capture control.
*  PARAMETERS:
*      overwriteFlag - yes: overwrite the existing file; no: append.
*      option - start, stop or restart.
*  RETURN:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_capture_control(UINT32 overwriteFlag, OmciCaptureState_t option)
{
    char tempStr[32] = {0};
    CmsTimestamp tms;
    int rc;

    cmsTms_get(&tms);

    snprintf(tempStr, sizeof(tempStr), "%010d.%010d", tms.sec, tms.nsec);

    switch (option)
    {
        case STOP:
        {
            cmsUtl_strncpy(OmciCapture.stopTimeStamp, tempStr, 32);

            if (TRUE == omciCaptureIsActive() ||
              NULL != OmciCapture.pDstLogFile)
            {
                /*
                 * Stopping omci capture so write final record at the top
                 * of the file.
                 */
                omci_capture_put_log_file_header(tempStr);
                fclose(OmciCapture.pDstLogFile);
            }

            OmciCapture.pDstLogFile        = NULL;
            omciCaptureSetActive(FALSE);

            omciPrintf("\nOMCI message capture has been disabled.\n");

            break;
        }
        case START:
        {
            UINT32 i = 0;

            cmsUtl_strncpy(OmciCapture.startTimeStamp, tempStr, 32);

            /* Check if capture is disabled at compile time. */
            if (DEFAULT_LOG_FILE_ALLOC_SIZE == 0)
            {
                omciPrintf("\nOMCI message capture is disabled "
                  "(DEFAULT_LOG_FILE_ALLOC_SIZE=0).\n");
                break;
            }

            /* Open file for first time this session. */
            if (NULL != (OmciCapture.pDstLogFile =
              fopen(OmciCapture.fullFileName, "wb+")))
            {
                omciPrintf("\nOMCI message capture enabled.\n");
            }
            else
            {
                omciPrintf("\nOMCI message capture file %s failed to open.\n",
                  OmciCapture.fullFileName);
                break;
            }

            omciCaptureSetActive(TRUE);
            OmciCapture.logFileAllocSize        = DEFAULT_LOG_FILE_ALLOC_SIZE;
            /* OmciCapture.maxMsgCount          =
               DEFAULT_LOG_FILE_ALLOC_SIZE / LOG_FILE_RECORD_SIZE; */
            OmciCapture.actualMsgCnt            = 0;
            OmciCapture.eofOption               = STOP_ON_EOF;
            OmciCapture.section[0].actualMsgCnt = 0;
            OmciCapture.section[0].nextMsg      = 1;
            OmciCapture.section[0].oldestMsg    = 1;

            /* Write out the file header defaults. */
            omci_capture_put_log_file_header("0000000000.0000000000");

            /* Preallocate file space by writing blank message blocks. */
            OmciCapture.maxMsgCount = DEFAULT_LOG_FILE_ALLOC_SIZE /
              LOG_FILE_RECORD_SIZE;
            for (i = 0; i < OmciCapture.maxMsgCount; i++)
            {
                fprintf(OmciCapture.pDstLogFile, "%s\n", blankMsg);
            }

            OmciCapture.section[0].maxMsgCnt = OmciCapture.maxMsgCount;

            fflush(OmciCapture.pDstLogFile);

            /* Move back to top of file and reposition pointers. */
            rc = fseek(OmciCapture.pDstLogFile, 256, 0);
            printFileOpError("fseek", rc);

            omci_capture_put_log_file_header("0000000000.0000000000");

            break;
        }
        case RESTART:
        {
            /* Save value of overwrite flag. */
            omciCaptureSetOverwrite(overwriteFlag);

            if (omciCaptureIsReplayingOrViewing())
            {
                omciPrintf("\nCan't start OMCI message capture while playback "
                  "or viewing are active\n");
            }
            else
            {
                if (omciCaptureIsActive())
                {
                    omciPrintf("\nOMCI message capture already active\n");
                }
                else
                {
                    if (NULL != OmciCapture.pDstLogFile)
                    {
                        omci_capture_control(0, STOP);
                    }

                    /*
                     * Open file and start capture based on whether
                     * overwrite is true.
                     */
                    if (omciCaptureIsOverwriteMode())
                    {
                        /* This condition degrades to a start operation. */
                        omci_capture_control(0, START);
                        break;
                    }

                    /*
                     * In this case we need to open in append mode to avoid
                     * deleting the contents of the file.
                     */
                    OmciCapture.pDstLogFile = fopen(OmciCapture.fullFileName,
                      "rb+");
                    if (NULL == OmciCapture.pDstLogFile)
                    {
                        /* Failed to open file in append mode. */
                        omciPrintf("\nOMCI message capture file %s could not "
                          "be opened in append mode.\n",
                          OmciCapture.fullFileName);
                        break;
                    }

                    /*
                     * Now read in the file header and reposition the
                     * write pointer.
                     */
                    OmciCapture.pSrcLogFile = OmciCapture.pDstLogFile;
                    omci_capture_get_log_file_header();
                    OmciCapture.pDstLogFile = OmciCapture.pSrcLogFile;
                    OmciCapture.pSrcLogFile = NULL;
                    rc = fseek(OmciCapture.pDstLogFile,
                      OmciCapture.actualMsgCnt*LOG_FILE_RECORD_SIZE, SEEK_CUR);
                    printFileOpError("fseek", rc);

                    snprintf(OmciCapture.stopTimeStamp,
                      sizeof(OmciCapture.stopTimeStamp), "%s",
                      "0000000000.0000000000");
                    omciCaptureSetActive(TRUE);
                    omciPrintf("\nOMCI message capture enabled.\n");
                }
            }

            break;
        }
    }
}

/*****************************************************************************
*  FUNCTION:  omci_capture_save
*  PURPOSE:   Save the captured OMCI message file omci.msg to an external
*             device.
*  PARAMETERS:
*      useAltFilenameFlag - indication of using the pAltFilename.
*      pAltFilename - file name.
*  RETURN:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_capture_save(UINT32 useAltFilenameFlag, char *pAltFilename)
{
    char saveFilename[256] = {0};
    char *pFilename = OmciCapture.baseFileName;

    /* Only proceed if capture and replay are not currently active. */
    if (FALSE == omciCaptureIsActiveOrReplaying())
    {
        if (NULL != OmciCapture.pDstLogFile)
        {
            omci_capture_control(0, STOP);
        }

        OmciCapture.pSrcLogFile = fopen(OmciCapture.fullFileName, "r");

        if (NULL != OmciCapture.pSrcLogFile)
        {
            /* Use alternative filename if provided by user. */
            if (TRUE == useAltFilenameFlag)
            {
                pFilename = pAltFilename;
            }

            /* Check if the directory exists for saving the message file. */
            if (access(OMCI_CAPTURE_SAVE_DIR, F_OK) == 0)
            {
                cmsUtl_strncat(saveFilename, 256, OMCI_CAPTURE_SAVE_DIR);
                cmsUtl_strncat(saveFilename, 256, pFilename);
                omciPrintf("OMCI Capture Save: Opening file %s ...\n",
                  saveFilename);
                OmciCapture.pDstLogFile = fopen(saveFilename, "w");
            }
            else
            {
                omciPrintf("OMCI Capture Save: Failed to open external omci "
                  "message file %s on device %s\n",
                  pFilename, OMCI_CAPTURE_SAVE_DIR);
            }

            if (NULL != OmciCapture.pDstLogFile)
            {
                UINT32 msgCounter = 0;

                /*
                 * Read in capture file header and position read pointer
                 * at first msg beyond header.
                 */
                omci_capture_get_log_file_header();

                /*
                 * Write header to dst file and position write pointer
                 * at first msg beyond header.
                 */
                omci_capture_put_log_file_header(OmciCapture.stopTimeStamp);

                omciPrintf("\nOMCI Capture Save: save is enabled.\n");

                /* Copy message data from source file to destination file. */
                while ((msgCounter < OmciCapture.actualMsgCnt) &&
                  (NULL != fgets(OmciCapture.textBuffer,
                  LOG_FILE_RECORD_SIZE+2, OmciCapture.pSrcLogFile)))
                {
                    fputs(OmciCapture.textBuffer, OmciCapture.pDstLogFile);
                    msgCounter++ ;
                }

                omciPrintf("\nOMCI Capture Save: %d msgs written to %s. "
                  "Save operation is complete.\n", msgCounter, saveFilename);

                fclose(OmciCapture.pDstLogFile);
                OmciCapture.pDstLogFile = NULL;
            }

            fclose(OmciCapture.pSrcLogFile);
            OmciCapture.pSrcLogFile = NULL;

        }
        else
        {
            omciPrintf("\nOMCI Capture Save: Failed to open internal omci "
              "message capture file %s\n", OmciCapture.fullFileName);
        }
    }
    else
    {
        omciPrintf("\nCan't save OMCI message capture file while viewing, "
          "capture or replay are active\n");
    }
}

/*****************************************************************************
*  FUNCTION:  omci_capture_restore
*  PURPOSE:   Restore saved OMCI capture file to the internal capture file
*             location, so that it can be replayed.
*  PARAMETERS:
*      useAltFilenameFlag - indication of using the pAltFilename.
*      pAltFilename - file name.
*  RETURN:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_capture_restore(UINT32 useAltFilenameFlag, char *pAltFilename)
{
    char fullFilename[256] = {0};
    char *pFilename = OmciCapture.baseFileName;

    /* Only proceed if capture and replay are not currently active. */
    if (FALSE == omciCaptureIsActiveOrReplaying())
    {
        /*
         * First, determine the source filename and verify it exists
         * before opening the destination file to prevent corruption.
         */

        /* Use alternative filename if provided by user. */
        if (TRUE == useAltFilenameFlag)
        {
            pFilename = pAltFilename;
        }

        /* Check if the directory exists for saving the message file. */
        if (access(OMCI_CAPTURE_SAVE_DIR, F_OK) != 0)
        {
            omciPrintf("\nOMCI Capture Restore: "
              "Couldn't find device at %s\n",
               OMCI_CAPTURE_SAVE_DIR);
            return;  /* Early exit - no device found. */
        }

        cmsUtl_strncat(fullFilename, 256, OMCI_CAPTURE_SAVE_DIR);
        cmsUtl_strncat(fullFilename, 256, pFilename);

        /* Open source file directly - no need for separate existence check. */
        omciPrintf("OMCI Capture Restore: Opening file %s ...\n", fullFilename);
        OmciCapture.pSrcLogFile = fopen(fullFilename, "r");

        if (NULL == OmciCapture.pSrcLogFile)
        {
            omciPrintf("\nOMCI Capture Restore: "
              "Source file %s does not exist or couldn't be opened\n",
              fullFilename);
            return;  /* Early exit - source file doesn't exist or couldn't be opened. */
        }

        /* Only now open destination file (source is confirmed to be readable). */
        if (NULL != OmciCapture.pDstLogFile)
        {
            fclose(OmciCapture.pDstLogFile);
        }

        OmciCapture.pDstLogFile = fopen(OmciCapture.fullFileName, "w");

        if (NULL == OmciCapture.pDstLogFile)
        {
            fclose(OmciCapture.pSrcLogFile);
            OmciCapture.pSrcLogFile = NULL;
            omciPrintf("\nOMCI Capture Restore: "
              "Failed to open internal OMCI capture file %s\n",
              OmciCapture.fullFileName);
            return;
        }

        /* Both files are now open - proceed with restore operation. */
        {
            UINT32 msgCounter = 0;

            omciPrintf("\nOMCI Capture Restore: "
              "restoring file %s from file %s\n",
              OmciCapture.fullFileName, fullFilename);

            /* Pull in the header from the src file being restored. */
            omci_capture_get_log_file_header();

            /* Write the header to the dst file. */
            omci_capture_put_log_file_header(OmciCapture.stopTimeStamp);

            /* Copy messages from source to destination file. */
            while ((msgCounter < OmciCapture.actualMsgCnt) &&
              (NULL != fgets(OmciCapture.textBuffer,
              LOG_FILE_RECORD_SIZE+2 , OmciCapture.pSrcLogFile)))
            {
                fputs(OmciCapture.textBuffer, OmciCapture.pDstLogFile);
                msgCounter++;
            }
            omciPrintf("\nOMCI Capture Restore: "
              "%d messages copied to %s, file restore is complete.\n",
              msgCounter, OmciCapture.fullFileName);

            fclose(OmciCapture.pSrcLogFile);
            OmciCapture.pSrcLogFile = NULL;
            fclose(OmciCapture.pDstLogFile);
            OmciCapture.pDstLogFile = NULL;
        }
    }
    else
    {
        omciPrintf("\nCan't restore OMCI message capture file while viewing, "
          "capture or replay are active\n");
    }
}

/*****************************************************************************
*  FUNCTION:  omci_capture_get_msg_to_replay
*  PURPOSE:   Convert OMCI message from text to omciPacket format.
*  PARAMETERS:
*      pPacket - pointer to OMCI packet.
*  RETURN:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_capture_get_msg_to_replay(omciPacket *pPacket)
{
    SINT32 charPosition = -1; /* Not found. */
    UINT8 *buf = NULL;
    UINT32 bufSize = 0;
    UINT32 bufLen = 0;
    char *loc = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    /*
     * LOG_FILE_RECORD_SIZE + 2 = 134
     * 35 bytes of tag + 96 bytes of msg + 1 new line char + 1 null char.
     */
    if (((OmciCapture.replayedMsgCount < OmciCapture.actualMsgCnt)) &&
      (NULL != fgets(OmciCapture.textBuffer, LOG_FILE_RECORD_SIZE + 2,
      OmciCapture.pSrcLogFile)))
    {
        /*
         * LOG_FILE_RECORD_SIZE = 132
         * 35 bytes of tag + 96 bytes of msg + 1 new line char.
         * Ensure string buffer is properly terminated without trailing newline.
         */
        OmciCapture.textBuffer[LOG_FILE_RECORD_SIZE - 1] = '\0';
        /* Clear new line and carriage return for the extended message set case. */
        bufLen = strlen(OmciCapture.textBuffer);
        if ((bufLen > 0) &&
          ((OmciCapture.textBuffer[bufLen - 1] == 0x0A) ||
          (OmciCapture.textBuffer[bufLen - 1] == 0x0D)))
        {
            OmciCapture.textBuffer[bufLen - 1] = '\0';
        }

        loc = strstr(OmciCapture.textBuffer, "capture:");
        if (loc != NULL)
        {
            charPosition = loc - OmciCapture.textBuffer;
            /* Got a valid msg so advance char position index. */
            charPosition += 8;
        }

        if ((charPosition >= (LOG_FILE_RECORD_SIZE - 1)) || (charPosition < 0))
        {
            errno = EBADMSG;
            omciLog_error("Bad OMCI message cannot be replayed: '%s'",
              OmciCapture.textBuffer);
            return;
        }

        OmciCapture.replayedMsgCount++;

        /*
         * If we get here, we have some sort of captured packet to work with,
         * but it is in text format.
         */
        ret = cmsUtl_hexStringToBinaryBuf(&OmciCapture.textBuffer[charPosition],
          &buf, &bufSize);
        if ((ret == CMSRET_SUCCESS) && (bufSize > 0) &&
          bufSize <= sizeof(omciPacket))
        {
            (void)memcpy_s(pPacket, sizeof(omciPacket), buf, bufSize);

            /*
             * At this point the pkt has been converted from string to binary
             * we need to see if we replay it or not by checking for AK,
             * alarms and AVCs.
             */
            if (OMCI_REQ_PACKET(pPacket))
            {
                errno = 0;
                omciLog_notice("Replaying OMCI message : %s",
                  OmciCapture.textBuffer);
            }
            else
            {
                /*
                 * This is not a req pkt so loop around and get next line of
                 * text from file.
                 */
                errno = EBADMSG;
            }
        }

        cmsMem_free(buf);
    }
    else
    {
        /* We hit the end of file so shut down replay completely. */
        omci_capture_replay_control(0, "", STOP);
        errno = EBADMSG;
        omciLog_notice("OMCI capture replay has completed\n");
    }
}

/*****************************************************************************
*  FUNCTION:  omci_capture_init
*  PURPOSE:   Initialize capturing data structures.
*  PARAMETERS:
*      None.
*  RETURN:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_capture_init(void)
{
    snprintf(OmciCapture.fullFileName, sizeof(OmciCapture.fullFileName),
      OMCI_CAPTURE_FILE_NAME);

    /* Only start capture if buffer size is configured (non-zero). */
    if (DEFAULT_LOG_FILE_ALLOC_SIZE > 0)
    {
        omci_capture_control(0, START);
    }
    else
    {
        omciLog_notice("OMCI message capture disabled "
          "(DEFAULT_LOG_FILE_ALLOC_SIZE=0)");
    }
}

