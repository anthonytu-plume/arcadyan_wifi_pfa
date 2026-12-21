/***********************************************************************
 *
 *
<:copyright-BRCM:2023:proprietary:omcid

   Copyright (c) 2023 Broadcom
   All Rights Reserved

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
*      OMCI CLI command handling.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "framework_cli.h"
#include "cms_tms.h"        /* For SECS_IN_MINUTE, MSECS_IN_SEC. */
#include "cms_hexbinary.h"
#include "cms_mem.h"
#include "omci_ipc.h"
#include "omciutl_cmn.h"
#include "omcicfg_defs.h"
#include "omcidbgctl_api.h"


/* ---- Private Constants and Types --------------------------------------- */

#define MAX_OPTS 12


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static void processOmciCliCmd(char *cmdLine);


/* ---- Private Variables ------------------------------------------------- */

static CLI_CMD_ITEM cliCmdTableOmci[] =
{
   {"omci", "OMCI debug commands", processOmciCliCmd},
};
static UINT32 cliCmdTableOmciTableSize =
  sizeof(cliCmdTableOmci)/sizeof(CLI_CMD_ITEM);


/* ---- Private Variables ------------------------------------------------- */

static const char omciusage[] = "\nUsage:\n";

static const char omciHelpSummary[] =
"Usage: omci <command> or omci <command> --help\n\n"
"OMCI troubleshooting:\n"
"        omci auth          OMCI authentication functions\n"
"        omci conf          OMCI configuration settings help\n"
"        omci capture       OMCI message capture and playback function\n"
"        omci ddi           Developer debug interface\n"
"        omci debug         OMCI debug options\n"
"        omci mibsync       OMCI MIB data sync counter\n"
"        omci pm            OMCI performance monitoring settings\n"
"        omci setme         Setting OMCI ME attribute value\n"
"        omci test          OMCI testing functions\n";

static const char omciauth[] =
"        omci auth --help\n"
"        omci auth --cmac --m <msg(n*2 chars)>\n"
"        omci auth --msk --clear\n"
"        omci auth --msk --show\n";

static const char omcicapture[] =
"        omci capture control --state <on [--overwrite <y|n>] | off>\n"
"        omci capture replay --state <on [--filename <full_src_file_name>] | off>\n"
"        omci capture view [--filename <full_src_file_name>] \n"
"        omci capture runcmd --cmd <text_omci_cmd>\n"
"        omci capture runcmd --file <omci_cmd_file>\n"
"        omci capture save [--filename <partial_dest_file_name>]\n"
"        omci capture restore [--filename <partial_src_file_name>]\n";

static const char omciconf[] =
  OMCICONF_HELP_STR_SUMMARY
  OMCICONF_HELP_STR_ANI
  OMCICONF_HELP_STR_ETH
  OMCICONF_HELP_STR_MOCA
  OMCICONF_HELP_STR_VOICE
  OMCICONF_HELP_STR_OMCI
  OMCICONF_HELP_STR_DATAPATH
  OMCICONF_HELP_STR_EQPT
  OMCICONF_HELP_STR_MCAST
  OMCICONF_HELP_STR_MISC;

static const char omciruncmd[] =
"       Send OMCI messages to omcid. The command format is:\n"
"       omci capture runcmd --cmd omciReq(deviceId,command,meClass,meId,{attrName,attrVal...});\n"
"       or,\n"
"       omci capture runcmd --file <omci_cmd_file>\n"
"       Use the \"omci debug --schema\" command to get OMCI message types and the ME schema definition.\n"
"       Examples:\n"
"         omciReq(A,MIBReset,OnuData,0);\n"
"         omciReq(A,Set,TCont,32768,AllocId,2299);\n"
"         omciReq(B,Create,VlanTaggingFilterData,1,VlanFilterList,\"02eb08260000000000000000000000000000000000000000\",ForwardOperation,16,NumberOfEntries,2);\n";

static const char omciddi[] =
"        omci ddi <omcid|omcisdk> funcname arg0 0xarg1 \"arg2\" ...\n";

static const char omcidebug[] =
"        omci debug --help\n"
"        omci debug --status\n"
"        omci debug --dump <class ID>\n"
"        omci debug --loglevel <0(err)|1(notice)|2(debug)>\n"
"        omci debug --schema <class ID | 0 (all)>\n"
"        omci debug --mcast\n"
"        omci debug --mkerr <swdlerr1(Window hole error)|swdlerr2(Download \n"
"                     section msg rsp error)|swdlerr3(SW image CRC error)>\n"
#if defined(DMP_X_ITU_ORG_VOICE_1)
"        omci debug --module <all|omci|model|vlan|mib|flow|rule|mcast|\n"
"                             voice|file|handler|pm|pal|ext|util>\n"
"                   --state <on|off>\n"
#else /* DMP_X_ITU_ORG_VOICE_1 */
"        omci debug --module <all|omci|model|vlan|mib|flow|rule|mcast|file|\n"
"                             handler|pm|pal|ext|util>\n"
"                   --state <on|off>\n"
#endif /* DMP_X_ITU_ORG_VOICE_1 */
"        omci debug --info <0(mib)|1(metadata)|pm|paltc|conf>\n";

static const char omcimibsync[] =
"        omci mibsync --help\n"
"        omci mibsync --get\n";

static const char omcipm[] =
"        omci pm --help\n"
"        omci pm --getAlarmSeq\n"
"        omci pm --setAlarmSeq <1..255>\n";

static const char omcitest[] =
"        omci test --genalarm --meclass <class ID> --meid <meid>\n"
"                  --num <alarmnum> --state <0|1>\n"
"        omci test --genavc --meclass <class ID> --meid <meid>\n"
"                  --attrmask <attrmask>\n";

static const char omcisetme[] =
"        omci setme <meclass> <meid> <attrname> <bool|int|octstr> <val>|<\"val\">\n";

#ifdef OMCI_DEBUG_CMD
static const char omcimedebug[] =
"        omci medebug --getme <oid> <meid>\n"
"                     --getnextme <oid>\n";
#endif /* OMCI_DEBUG_CMD */

static char omciCmdBuf[BUFLEN_1024];


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  cmdOmciHelp
*  PURPOSE:   Print help information about the OMCI commands.
*  PARAMETERS:
*      help - pointer to command line string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void cmdOmciHelp(char *help)
{
    if (help == NULL || strcasecmp(help, "--help") == 0)
    {
        printf("%s",  omciHelpSummary);
    }
    else if (strcasecmp(help, "auth") == 0)
    {
        printf("%s%s", omciusage, omciauth);
    }
    else if (strcasecmp(help, "capture") == 0)
    {
        printf("%s%s", omciusage, omcicapture);
    }
    else if (strcasecmp(help, "runcmd") == 0)
    {
        printf("%s%s", omciusage, omciruncmd);
    }
    else if (strcasecmp(help, "ddi") == 0)
    {
        printf("%s%s", omciusage, omciddi);
    }
    else if (strcasecmp(help, "debug") == 0)
    {
        printf("%s%s", omciusage, omcidebug);
    }
    else if (strcasecmp(help, "conf") == 0)
    {
        printf("%s%s", omciusage, omciconf);
    }
#ifdef OMCI_DEBUG_CMD
    else if (strcasecmp(help, "medebug") == 0)
    {
        printf("%s%s", omciusage, omcimedebug);
    }
#endif /* OMCI_DEBUG_CMD */
    else if (strcasecmp(help, "mibsync") == 0)
    {
        printf("%s%s", omciusage, omcimibsync);
    }
    else if (strcasecmp(help, "pm") == 0)
    {
        printf("%s%s", omciusage, omcipm);
    }
    else if (strcasecmp(help, "setme") == 0)
    {
        printf("%s%s", omciusage, omcisetme);
    }
    else if (strcasecmp(help, "test") == 0)
    {
        printf("%s%s", omciusage, omcitest);
    }
}

/*****************************************************************************
*  FUNCTION:  cmdOmciAuthCmacCalcReq
*  PURPOSE:   Request OMCI to calculate CMAC based on PSK and input message.
*  PARAMETERS:
*      dataBu - pointer to input data buffer.
*      bufSize - data buffer size.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet cmdOmciAuthCmacCalcReq(UINT8 *dataBuf, UINT32 bufSize)
{
    int retCode = OMCI_IPC_RET_SUCCESS;
    int ipcRet, rc;
    CmsRet ret = CMSRET_SUCCESS;
    OmciDebugData debugData;

    if ((rc = memcpy_s(debugData.data, sizeof(debugData.data),
      dataBuf, bufSize)) != 0)
    {
        printf("memcpy_s() failed, dsz %zu, bufSize %u, rc %d",
          sizeof(debugData.data), bufSize, rc);
        return CMSRET_INVALID_ARGUMENTS;
    }

    debugData.msgType = OMCI_DEBUG_DATA_CMAC_MSG;
    debugData.dataLen = bufSize;

    ipcRet = omciIpc_sendDebugData(&debugData, &retCode);
    if ((ipcRet < 0) || (retCode != OMCI_IPC_RET_SUCCESS))
    {
        /*
         * Note: in omcicli, bcmuLog_error() is used for internal errors,
         * printf() is used for user input errors.
         */
        bcmuLog_error("omciIpc_sendDebugData() failed, ret=%d", ipcRet);
        ret = CMSRET_INTERNAL_ERROR;
    }
    else
    {
        readOmcidDumpOutput();
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  cmdOmciAuthMskHandler
*  PURPOSE:   OMCI authentication command handler.
*  PARAMETERS:
*      argc - number of command line arguments.
*      argv[] - array of command line argument strings.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void cmdOmciAuthCmacHandler(SINT32 argc, char *argv[])
{
    UINT8 *buf = NULL;
    UINT32 bufSize = 0;
    CmsRet ret = CMSRET_SUCCESS;

    if ((argc == 4) && (strcasecmp(argv[2], "--m") == 0))
    {
        ret = cmsUtl_hexStringToBinaryBuf(argv[3], &buf, &bufSize);
        if (ret == CMSRET_SUCCESS)
        {
            cmdOmciAuthCmacCalcReq(buf, bufSize);
        }
        else
        {
            printf("auth: invalid hex string, ret=%d, bufsize=%d",
              ret, bufSize);
        }

        CMSMEM_FREE_BUF_AND_NULL_PTR(buf);
    }
    else
    {
        printf("auth: missing arguments\n");
        cmdOmciHelp("auth");
    }
}

/*****************************************************************************
*  FUNCTION:  cmdOmciAuthMskHandler
*  PURPOSE:   OMCI authentication command handler.
*  PARAMETERS:
*      argc - number of command line arguments.
*      argv[] - array of command line argument strings.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void cmdOmciAuthMskHandler(SINT32 argc, char *argv[])
{
    int retCode = OMCI_IPC_RET_SUCCESS;
    int ipcRet;
    OmciDebugData debugData;

    if ((argc == 3) && (strcasecmp(argv[2], "--clear") == 0))
    {
        /* Clear MSK. */
        memset(&debugData, 0x0, sizeof(debugData));
        debugData.msgType = OMCI_DEBUG_DATA_CLR_MSK;
        debugData.dataLen = 0;
        ipcRet = omciIpc_sendDebugData(&debugData, &retCode);
        if ((ipcRet < 0) || (retCode != OMCI_IPC_RET_SUCCESS))
        {
            bcmuLog_error("omciIpc_sendDebugData() failed, ret=%d", ipcRet);
        }
        else
        {
            readOmcidDumpOutput();
        }
    }
    else if ((argc == 3) && (strcasecmp(argv[2], "--show") == 0))
    {
        /* Print MSK. */
        memset(&debugData, 0x0, sizeof(debugData));
        debugData.msgType = OMCI_DEBUG_DATA_GET_MSK;
        debugData.dataLen = 0;
        ipcRet = omciIpc_sendDebugData(&debugData, &retCode);
        if ((ipcRet < 0) || (retCode != OMCI_IPC_RET_SUCCESS))
        {
            bcmuLog_error("omciIpc_sendDebugData() failed, ret=%d", ipcRet);
        }
        else
        {
            readOmcidDumpOutput();
        }
    }
    else
    {
        printf("auth: invalid argument\n");
        cmdOmciHelp("auth");
    }
}

/*****************************************************************************
*  FUNCTION:  cmdOmciAuthHandler
*  PURPOSE:   OMCI authentication command handler.
*  PARAMETERS:
*      argc - number of command line arguments.
*      argv[] - array of command line argument strings.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void cmdOmciAuthHandler(SINT32 argc, char *argv[])
{
    if (argv[1] == NULL)
    {
        cmdOmciHelp("auth");
    }
    else if (strcasecmp(argv[1], "--help") == 0)
    {
        cmdOmciHelp("auth");
    }
    else if (strcasecmp(argv[1], "--cmac") == 0)
    {
        cmdOmciAuthCmacHandler(argc, argv);
    }
    else if (strcasecmp(argv[1], "--msk") == 0)
    {
        cmdOmciAuthMskHandler(argc, argv);
    }
    else
    {
        printf("auth: invalid argument\n");
        cmdOmciHelp("auth");
    }
}

/*****************************************************************************
*  FUNCTION:  cmdOmciCaptureControl
*  PURPOSE:   Process the OMCI message capture control command.
*  PARAMETERS:
*      pStateOpt - pointer to the control string.
*      pStateArg - pointer to the control argument string.
*      pOvrOpt - pointer to the overwrite option string.
*      pOvrArg - pointer to the overwrite argument string.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet cmdOmciCaptureControl(char *pStateOpt, char *pStateArg,
  char *pOvrOpt, char *pOvrArg)
{
    UBOOL8 adminMode;
    UBOOL8 ovewriteFlag = FALSE;
    BcmRet ret = BCMRET_SUCCESS;

    if ((NULL == pStateOpt) || (NULL == pStateArg))
    {
        /* Invalid argument. */
        printf("omci capture control: invalid argument\n");
        cmdOmciHelp("capture");
        return BCMRET_INVALID_ARGUMENTS;
    }

    if (strcasecmp(pStateOpt, "--state") != 0)
    {
        /* Missing argument. */
        printf("omci capture control: missing argument\n");
        cmdOmciHelp("capture");
        return BCMRET_INVALID_ARGUMENTS;
    }

    if (strcasecmp(pStateArg, "on") == 0)
    {
        adminMode = TRUE;

        if (NULL != pOvrOpt)
        {
            if ((NULL == pOvrArg) || (strcasecmp(pOvrOpt, "--overwrite") != 0))
            {
                /* Invalid argument. */
                printf("omci capture control: invalid argument\n");
                cmdOmciHelp("capture");
                return BCMRET_INVALID_ARGUMENTS;
            }

            if (strcasecmp(pOvrArg, "y") == 0)
            {
                ovewriteFlag = TRUE;
            }
            else if (strcasecmp(pOvrArg, "n") == 0)
            {
                ovewriteFlag = FALSE;
            }
            else
            {
                /* Invalid argument. */
                printf("omci capture control: invalid argument\n");
                cmdOmciHelp("capture");
                ret = BCMRET_INVALID_ARGUMENTS;
            }
        }
    }
    else if (strcasecmp(pStateArg, "off") == 0)
    {
        adminMode = FALSE;
    }
    else
    {
        /* Invalid argument. */
        printf("omci capture control: invalid argument\n");
        cmdOmciHelp("capture");
        ret = BCMRET_INVALID_ARGUMENTS;
    }

    if (ret == BCMRET_SUCCESS)
    {
        omciDbgCtl_setOmciCaptureMode(adminMode, ovewriteFlag);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  cmdOmciCaptureReplay
*  PURPOSE:   Process the OMCI message capture replay command, which
*             controls the playback of OMCI messages from a file.
*             This command supports an optional filename option and arg
*             that allows the user to replay from a filename different from
*             the default file.
*  PARAMETERS:
*      pStateOpt - pointer to the control string.
*      pStateArg - pointer to the control argument string.
*      pFilenameOpt - pointer to the option string.
*      pFilenameArg - pointer to the argument string.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet cmdOmciCaptureReplay(char *pStateOpt, char *pStateArg,
  char *pFilenameOpt, char *pFilenameArg)
{
    UBOOL8 adminMode;
    UBOOL8 useAltFile = FALSE;
    BcmRet ret = BCMRET_SUCCESS;
    static FILE *pFileHandle = NULL;

    if ((NULL == pStateOpt) || (NULL == pStateArg))
    {
        /* Invalid argument. */
        printf("omci capture replay: invalid argument\n");
        cmdOmciHelp("capture");
        return BCMRET_INVALID_ARGUMENTS;
    }

    if (strcasecmp(pStateOpt, "--state") != 0)
    {
        /* Missing argument. */
        printf("omci capture replay: missing argument\n");
        cmdOmciHelp("capture");
        return BCMRET_INVALID_ARGUMENTS;
    }

    if (strcasecmp(pStateArg, "on") == 0)
    {
        adminMode = TRUE;

        /* Check for user provided file name. */
        if (NULL != pFilenameOpt)
        {
            if ((strcasecmp(pFilenameOpt, "--filename") != 0) ||
              (NULL == pFilenameArg))
            {
                /* Invalid argument. */
                printf("omci capture replay: invalid filename argument\n");
                cmdOmciHelp("capture");
                return BCMRET_INVALID_ARGUMENTS;
            }

            if (strlen(pFilenameArg) > 128)
            {
                printf("omci capture replay: invalid filename argument "
                  "%s too long\n", pFilenameArg);
                return BCMRET_INVALID_ARGUMENTS;
            }

            pFileHandle = fopen(pFilenameArg, "r");

            /* File is valid if we opened it so go ahead and process it. */
            if (NULL != pFileHandle)
            {
                useAltFile = TRUE;
                fclose(pFileHandle);
            }
            else
            {
                printf("omci capture replay: can't open file %s\n",
                  pFilenameArg);
                ret = BCMRET_INVALID_ARGUMENTS;
            }
        }
    }
    else if (strcasecmp(pStateArg, "off") == 0)
    {
        adminMode = FALSE;
        pFileHandle = NULL;
    }
    else
    {
        /* Invalid argument. */
        printf("omci capture replay: invalid argument\n");
        cmdOmciHelp("capture");
        ret = BCMRET_INVALID_ARGUMENTS;
        pFileHandle = NULL;
    }

    if (BCMRET_SUCCESS == ret)
    {
        omciDbgCtl_setOmciCaptureReplayMode(adminMode, useAltFile,
          pFilenameArg);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  cmdOmciCaptureView
*  PURPOSE:   Process the OMCI message capture view command, which controls
*             the display of OMCI messages from a file.
*             This command supports an optional filename option and arg
*             that allows the user to view from a filename different from
*             the default file.
*  PARAMETERS:
*      pFilenameOpt - pointer to the option string.
*      pFilenameArg - pointer to the argument string.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet cmdOmciCaptureView(char *pFilenameOpt, char *pFilenameArg)
{
    UBOOL8 useAltFile = FALSE;
    static FILE *pFileHandle = NULL;
    BcmRet ret = BCMRET_SUCCESS;

    if (NULL != pFilenameOpt)
    {
        if ((strcasecmp(pFilenameOpt, "--filename") != 0) ||
          (NULL == pFilenameArg))
        {
            /* Invalid argument. */
            printf("omci capture view: invalid argument\n");
            cmdOmciHelp("capture");
            return BCMRET_INVALID_ARGUMENTS;
        }

        if (strlen(pFilenameArg) > 128)
        {
            printf("omci capture view: invalid filename argument "
              "%s too long\n", pFilenameArg);
            return BCMRET_INVALID_ARGUMENTS;
        }

        pFileHandle = fopen(pFilenameArg, "r");

        /* File is valid if we opened it so go ahead and process it. */
        if (NULL != pFileHandle)
        {
            useAltFile = TRUE;
            fclose(pFileHandle);
        }
        else
        {
            printf("omci capture view: can't open file %s\n",
              pFilenameArg);
            ret = BCMRET_INVALID_ARGUMENTS;
        }
    }

    if (BCMRET_SUCCESS == ret)
    {
        omciDbgCtl_setOmciCaptureViewMode(useAltFile, pFilenameArg);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciRunCmd
*  PURPOSE:   Send a human-readable OMCI command to omcid.
*  PARAMETERS:
*      cmdPtr - pointer to command line string.
*  RETURNS:
*      None.
*  NOTES:
*      This function modifies the input string by adding a few new characters.
*      Example input string: omciReq(A,Set,TCont,32768,AllocId,2299)
*      debugData.data:       omciReq "(A,Set,TCont,32768,AllocId,2299)";
*****************************************************************************/
static void omciRunCmd(char *cmdPtr)
{
    int cmdLen = 0, dstSize = 0, offset = 0;
    int numOfBytesToAdd = 5;
    OmciDebugData debugData;
    char *cmdP = NULL;
    char seps[] = "(;";
    char *savedP = NULL;
    int retCode = OMCI_IPC_RET_SUCCESS;
    int ipcRet, rc;

    /* Skip leading spaces. */
    while (*cmdPtr == ' ')
    {
        cmdPtr++;
    }

    cmdLen = strlen(cmdPtr);
    if (cmdLen > (int)sizeof(debugData.data) - numOfBytesToAdd)
    {
        printf("omci capture runcmd: input string size %u too long, max %u\n",
          cmdLen, (int)sizeof(debugData.data) - numOfBytesToAdd);
        return;
    }

    debugData.msgType = OMCI_DEBUG_DATA_DDI_OMCID;

    cmdP = strtok_r(cmdPtr, seps, &savedP);
    if ((cmdP == NULL) || ((cmdLen = strlen(cmdP)) == 0))
    {
        printf("Invalid command");
        return;
    }

    dstSize = sizeof(debugData.data) - offset;
    if ((rc = memcpy_s(&debugData.data[offset], dstSize, cmdP, cmdLen)) != 0)
    {
        printf("memcpy_s() failed, dstSize %u, cmdLen %d, rc %d",
          dstSize, cmdLen, rc);
        return;
    }

    offset += cmdLen;

    debugData.data[offset++] = 0x20; /* space */
    debugData.data[offset++] = '"';

    cmdP = strtok_r(savedP, seps, &savedP);
    if ((cmdP == NULL) || ((cmdLen = strlen(cmdP)) == 0))
    {
        printf("Invalid command");
        return;
    }

    dstSize = sizeof(debugData.data) - offset;
    if ((rc = memcpy_s(&debugData.data[offset], dstSize, cmdP, cmdLen)) != 0)
    {
        printf("memcpy_s() failed, dstSize %u, cmdLen %d, rc %d",
          dstSize, cmdLen, rc);
        return;
    }

    offset += cmdLen;

    debugData.data[offset++] = '"';
    debugData.data[offset++] = ';';

    debugData.dataLen = offset + 1;
    debugData.data[offset] = 0;
    ipcRet = omciIpc_sendDebugData(&debugData, &retCode);
    if ((ipcRet < 0) || (retCode != OMCI_IPC_RET_SUCCESS))
    {
        bcmuLog_error("omciIpc_sendDebugData() failed, ret=%d", ipcRet);
    }
    else
    {
        readOmcidDumpOutput();
    }
}

/*****************************************************************************
*  FUNCTION:  omciRunCmdFile
*  PURPOSE:   Read human-readable OMCI commands from a file and send to omcid.
*  PARAMETERS:
*      filePathP - pointer to the file path string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omciRunCmdFile(char *filePathP)
{
    FILE *fp;
    char *cmdStrP;
    UINT32 valMs;

    if (filePathP == NULL)
    {
        printf("filePathP is NULL");
        return;
    }

    fp = fopen(filePathP, "r");
    if (fp == NULL)
    {
        printf("Can not open %s", filePathP);
        return;
    }

    bcmuLog_debug("OMCI replay start");

    while (fgets(omciCmdBuf, BUFLEN_1024, fp) != NULL)
    {
        cmdStrP = omciCmdBuf;
        if (strncmp(cmdStrP, "msleep", 6) == 0)
        {
            /* To simulate OMCI command delay. */
            (void)sscanf(cmdStrP, "msleep(%u)", &valMs);
            /* Limit the maximum delay to 5 minutes. */
            if (valMs <= (5 * SECS_IN_MINUTE * MSECS_IN_SEC))
            {
                usleep(valMs * USECS_IN_MSEC);
            }
            else
            {
                printf("msleep(%u) exceeds maximum delay %u\n",
                  valMs, (5 * SECS_IN_MINUTE * MSECS_IN_SEC));
            }
        }
        else if (strncmp(cmdStrP, "omciReq", 7) == 0)
        {
            omciRunCmd(cmdStrP);
        }
        else
        {
            printf("Unknown command: %s\n", cmdStrP);
        }
    }

    bcmuLog_debug("OMCI replay end");

    fclose(fp);
}

/*****************************************************************************
*  FUNCTION:  cmdOmciCaptureRunCmd
*  PURPOSE:   Runs a human-readable OMCI command, or an OMCI script
*             specified by the file name.
*  PARAMETERS:
*      pCmdOpt - pointer to the option string.
*      pCmdArg - pointer to the argument string.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet cmdOmciCaptureRunCmd(char *pCmdOpt, char *pCmdArg)
{
    char *cmdPtr = pCmdArg;

    if ((pCmdOpt == NULL) || (pCmdArg == NULL))
    {
        printf("omci capture runcmd: invalid argument\n");
        cmdOmciHelp("runcmd");
        return BCMRET_INVALID_ARGUMENTS;
    }

    if (strlen(cmdPtr) > BUFLEN_512)
    {
        printf("omci capture runcmd: argument %s too long\n", cmdPtr);
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Skip leading spaces. */
    while (*cmdPtr == ' ')
    {
        cmdPtr++;
    }

    if (strcasecmp(pCmdOpt, "--cmd") == 0)
    {
        omciRunCmd(cmdPtr);
    }
    else if (strcasecmp(pCmdOpt, "--file") == 0)
    {
        omciRunCmdFile(cmdPtr);
    }
    else
    {
        printf("omci capture runcmd: invalid argument\n");
        cmdOmciHelp("runcmd");
        return BCMRET_INVALID_ARGUMENTS;
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  cmdOmciCaptureSave
*  PURPOSE:   Process the OMCI message capture save command.
*  PARAMETERS:
*      pFilenameOpt - pointer to the option string.
*      pFilenameArg - pointer to the argument string.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet cmdOmciCaptureSave(char *pFilenameOpt, char *pFilenameArg)
{
    UBOOL8 useAltFile = FALSE;
    BcmRet ret = BCMRET_SUCCESS;

    if (NULL != pFilenameOpt)
    {
        if (strcasecmp(pFilenameOpt, "--filename") == 0)
        {
            if (NULL != pFilenameArg)
            {
                useAltFile = TRUE;
            }
            else
            {
                /* Missing argument. */
                printf("omci capture save: missing filename argument\n");
                ret = BCMRET_INVALID_ARGUMENTS;
                cmdOmciHelp("capture");
            }
        }
        else
        {
            /* Invalid argument. */
            printf("omci capture save: invalid argument\n");
            cmdOmciHelp("capture");
            ret = BCMRET_INVALID_ARGUMENTS;
        }
    }

    if (BCMRET_SUCCESS == ret)
    {
        omciDbgCtl_saveOmciCapture(useAltFile, pFilenameArg);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  cmdOmciRestore
*  PURPOSE:   Process the OMCI message capture restore command.
*  PARAMETERS:
*      pFilenameOpt - pointer to the option string.
*      pFilenameArg - pointer to the argument string.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet cmdOmciCaptureRestore(char *pFilenameOpt, char *pFilenameArg)
{
    UBOOL8 useAltFile = FALSE;
    BcmRet ret = BCMRET_SUCCESS;

    if (NULL != pFilenameOpt)
    {
        if (strcasecmp(pFilenameOpt, "--filename") == 0)
        {
            if (NULL != pFilenameArg)
            {
                useAltFile = TRUE;
            }
            else
            {
                /* Missing argument. */
                printf("omci capture restore: missing filename argument\n");
                ret = BCMRET_INVALID_ARGUMENTS;
                cmdOmciHelp("capture");
            }
        }
        else
        {
            /* Invalid argument. */
            printf("omci capture restore: invalid argument\n");
            cmdOmciHelp("capture");
            ret = BCMRET_INVALID_ARGUMENTS;
        }
    }

    if (BCMRET_SUCCESS == ret)
    {
        omciDbgCtl_restoreOmciCapture(useAltFile, pFilenameArg);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  cmdOmciCapture
*  PURPOSE:   Process the OMCI message capture command.
*  PARAMETERS:
*      pCmd - pointer to the capture command.
*      pOptx - pointer to the option string.
*      pArgx - pointer to the argument string.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet cmdOmciCapture(char *pCmd, char *pOpt1, char *pArg1,
  char *pOpt2, char *pArg2)
{
    BcmRet ret = BCMRET_SUCCESS;

    if (NULL == pCmd)
    {
        /* Missing argument. */
        printf("omci capture: missing arguments\n");
        cmdOmciHelp("capture");
    }
    else if (strcasecmp(pCmd, "control") == 0)
    {
        ret = cmdOmciCaptureControl(pOpt1, pArg1, pOpt2, pArg2);
    }
    else if (strcasecmp(pCmd, "replay") == 0)
    {
        ret = cmdOmciCaptureReplay(pOpt1, pArg1, pOpt2, pArg2);
    }
    else if (strcasecmp(pCmd, "view") == 0)
    {
        ret = cmdOmciCaptureView(pOpt1, pArg1);
    }
    else if (strcasecmp(pCmd, "runcmd") == 0)
    {
        ret = cmdOmciCaptureRunCmd(pOpt1, pArg1);
    }
    else if (strcasecmp(pCmd, "save") == 0)
    {
        ret = cmdOmciCaptureSave(pOpt1, pArg1);
    }
    else if (strcasecmp(pCmd, "restore") == 0)
    {
        ret = cmdOmciCaptureRestore(pOpt1, pArg1);
    }
    else
    {
        /* Invalid argument. */
        printf("omci capture: invalid argument\n");
        cmdOmciHelp("capture");
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  cmdOmciDbgMkErr
*  PURPOSE:   Process the OMCI debug mkerr command.
*  PARAMETERS:
*      pCmd - pointer to the option string.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      omci debug --mkerr <swdlerr1(Window hole error)|
*      swdlerr2(Download section msg rsp error)|swdlerr3(SW image CRC error)>
*****************************************************************************/
static BcmRet cmdOmciDbgMkErr(char *pCmd)
{
    eOmciDbgErr dbgErr;
    BcmRet ret = BCMRET_SUCCESS;

    if (NULL == pCmd)
    {
        /* Missing argument. */
        printf("omci debug mkerr: missing argument\n");
        cmdOmciHelp("debug");
        ret = BCMRET_INVALID_ARGUMENTS;
    }
    else if (strcasecmp(pCmd, "swdlerr1") == 0)
    {
        printf("Option is set to 1\n");
        dbgErr = OMCIDBG_ERR_SWDL_SECTION_HOLE;
    }
    else if (strcasecmp(pCmd, "swdlerr2") == 0)
    {
        printf("Option is set to 2\n");
        dbgErr = OMCIDBG_ERR_SWDL_SECTION_RSP;
    }
    else if (strcasecmp(pCmd, "swdlerr3") == 0)
    {
        printf("Option is set to 3\n");
        dbgErr = OMCIDBG_ERR_SWDL_IMAGE_CRC;
    }
    else
    {
        /* Invalid argument. */
        printf("omci debug mkerr: invalid argument\n");
        cmdOmciHelp("debug");
        ret = BCMRET_INVALID_ARGUMENTS;
    }

    if (BCMRET_SUCCESS == ret)
    {
        omciDbgCtl_setSwdlError(dbgErr);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  cmdOmciDebugDumpMe
*  PURPOSE:   Dump OMCI ME instance(s) content for a give ME class ID.
*  PARAMETERS:
*      meClassStr - pointer to the ME class ID string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void cmdOmciDebugDumpMe(const char *meClassStr)
{
    UINT16 classId;

    classId = (UINT16)strtoul(meClassStr, (char**)NULL, 0);
    if ((classId >= OMCI_ME_STD_CLASS_MAX) &&
      (classId < OMCI_ME_VEN_CLASS_START))
    {
        printf("Invalid ME Class: %u", classId);
        return;
    }

    omciDbgCtl_dumpMeClass(classId);
}

/*****************************************************************************
*  FUNCTION:  cmdOmciDebugDumpSchema
*  PURPOSE:   Dump the OMCI ME schema for the given class ID.
*  PARAMETERS:
*      meClassStr - pointer to the ME class ID string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void cmdOmciDebugDumpSchema(const char *meClassStr)
{
    UINT16 classId;

    classId = (UINT16)strtoul(meClassStr, (char**)NULL, 0);
    if ((classId >= OMCI_ME_STD_CLASS_MAX) &&
      (classId < OMCI_ME_VEN_CLASS_START))
    {
        printf("Invalid ME Class: %u", classId);
        return;
    }

    omciDbgCtl_dumpMeSchema(classId);
}

/*****************************************************************************
*  FUNCTION:  cmdOmciDebugLogLevel
*  PURPOSE:   Set omcid logging level.
*  PARAMETERS:
*      logLevelStr - pointer to the logging level string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void cmdOmciDebugLogLevel(const char *logLevelStr)
{
    UINT8 logLevel;

    logLevel = (UINT8)strtoul(logLevelStr, (char**)NULL, 0);

    omciDbgCtl_setLogLevel(logLevel);
}

/*****************************************************************************
*  FUNCTION:  cmdOmciTestHandler
*  PURPOSE:   OMCI avc/alarm command handler.
*  PARAMETERS:
*      argc - number of command line arguments.
*      argv[] - array of command line argument strings.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void cmdOmciTestHandler(SINT32 argc, char *argv[])
{
    UINT16 val0;
    UINT16 val1;
    UINT16 val2;
    UINT16 val3;

    if (argv[1] == NULL)
    {
        cmdOmciHelp("test");
    }
    else if (strcasecmp(argv[1], "--genavc") == 0)
    {
        if ((argc == 8) &&
          (strcasecmp(argv[2], "--meclass") == 0) &&
          (strcasecmp(argv[4], "--meid") == 0) &&
          (strcasecmp(argv[6], "--attrmask") == 0))
        {
            val0 = strtoul(argv[3], (char**)NULL, 0);
            val1 = strtoul(argv[5], (char**)NULL, 0);
            val2 = strtoul(argv[7], (char**)NULL, 0);
            omciDbgCtl_genOmciAvcMsg(val0, val1, val2);
        }
        else
        {
            cmdOmciHelp("test");
        }
    }
    else if (strcasecmp(argv[1], "--genalarm") == 0)
    {
        if ((argc == 10) &&
          (strcasecmp(argv[2], "--meclass") == 0) &&
          (strcasecmp(argv[4], "--meid") == 0) &&
          (strcasecmp(argv[6], "--num") == 0) &&
          (strcasecmp(argv[8], "--state") == 0))
        {
            val0 = strtoul(argv[3], (char**)NULL, 0);
            val1 = strtoul(argv[5], (char**)NULL, 0);
            val2 = strtoul(argv[7], (char**)NULL, 0);
            val3 = strtoul(argv[9], (char**)NULL, 0);
            omciDbgCtl_genOmciAlarmMsg(val0, val1, val2, val3);
        }
        else
        {
            cmdOmciHelp("test");
        }
    }
    else
    {
        cmdOmciHelp("test");
    }
}

/*****************************************************************************
*  FUNCTION:  cmdOmciDdiHandler
*  PURPOSE:   OMCI developer debug interface handler.
*  PARAMETERS:
*      module - debug module, <omcid|omcisdk>.
*      cmdLine - pointer to command line string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void cmdOmciDdiHandler(char *module, char *cmdLine)
{
    int cmdLen = 0;
    OmciDebugData debugData;
    char *cmdPtr = cmdLine;
    int retCode = OMCI_IPC_RET_SUCCESS;
    int ipcRet, rc;

    /* Skip leading spaces. */
    while (*cmdPtr == ' ')
    {
        cmdPtr++;
    }

    if (strcasecmp(module, "omcid") == 0)
    {
        debugData.msgType = OMCI_DEBUG_DATA_DDI_OMCID;
        cmdPtr += strlen("omcid");
    }
    else if (strcasecmp(module, "omcisdk") == 0)
    {
        debugData.msgType = OMCI_DEBUG_DATA_DDI;
        cmdPtr += strlen("omcisdk");
    }
    else
    {
        printf("Invalid module name");
        return;
    }

    /* Skip leading spaces. */
    while (*cmdPtr == ' ')
    {
        cmdPtr++;
    }

    cmdLen = strlen(cmdLine) - (cmdPtr - cmdLine);
    if ((rc = memcpy_s(debugData.data, sizeof(debugData.data),
      cmdPtr, cmdLen)) != 0)
    {
        printf("memcpy_s() failed, dsz %zu, cmdLen %d rc %d",
        sizeof(debugData.data), cmdLen, rc);
        return;
    }

    debugData.dataLen = cmdLen;
    ipcRet = omciIpc_sendDebugData(&debugData, &retCode);
    if ((ipcRet < 0) || (retCode != OMCI_IPC_RET_SUCCESS))
    {
        bcmuLog_error("omciIpc_sendDebugData() failed, ret=%d", ipcRet);
    }
    else
    {
        readOmcidDumpOutput();
    }
}

#ifdef OMCI_DEBUG_CMD

/*****************************************************************************
*  FUNCTION:  cmdOmciIpcDebugGetMe
*  PURPOSE:   OMCI IPC Get ME operation.
*  PARAMETERS:
*      oid - OMCI object ID.
*      meId - OMCI ME ID.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void cmdOmciIpcDebugGetMe(UINT32 oid, UINT32 meId)
{
    OmciGenObject *genObjP = NULL;
    int retCode = OMCI_IPC_RET_SUCCESS;
    int ipcRet = 0;

    ipcRet = omciIpc_getMeObj(oid, meId, (void**)&genObjP, &retCode, NULL);
    if (ipcRet >= 0)
    {
        printf("oid = %u, meId = %u, retcode = %d\n", oid, meId, retCode);
    }

    cmsMem_free((void*)genObjP);
}

/*****************************************************************************
*  FUNCTION:  cmdOmciIpcDebugGetNextMe
*  PURPOSE:   OMCI IPC Get Next ME operation.
*  PARAMETERS:
*      oid - OMCI object ID.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void cmdOmciIpcDebugGetNextMe(UINT32 oid)
{
    UINT32 meId;
    OmciGenObject *genObjP = NULL;
    int retCode = OMCI_IPC_RET_SUCCESS;
    int ipcRet = 0;

    meId = OMCI_MEID_ALL;
    while (ipcRet >= 0)
    {
        ipcRet = omciIpc_getMeObjNext(oid, meId, (void**)&genObjP,
          &retCode, NULL);
        if (ipcRet >= 0)
        {
            meId = genObjP->managedEntityId;
            printf("oid = %u, meId = %u, retcode = %d\n",
              oid, meId, retCode);
            cmsMem_free((void*)genObjP);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  cmdOmciMeDebugHandler
*  PURPOSE:   OMCI ME debug command handler.
*  PARAMETERS:
*      argc - number of command line arguments.
*      argv - array of command line argument strings.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void cmdOmciMeDebugHandler(SINT32 argc, char **argv)
{
    UINT32 oid;
    UINT32 meId;

    if (argc < 3)
    {
        cmdOmciHelp("medebug");
        return;
    }

    if ((argc == 4) && (strcasecmp(argv[1], "--getme") == 0))
    {
        oid = strtoul(argv[2], (char**)NULL, 0);
        meId = strtoul(argv[3], (char**)NULL, 0);
        cmdOmciIpcDebugGetMe(oid, meId);
    }
    else if ((argc == 3) && (strcasecmp(argv[1], "--getnextme") == 0))
    {
        oid = strtoul(argv[2], (char**)NULL, 0);
        cmdOmciIpcDebugGetNextMe(oid);
    }
    else
    {
        cmdOmciHelp("medebug");
    }
}

#endif /* OMCI_DEBUG_CMD */

/*****************************************************************************
*  FUNCTION:  cmdOmciSetMeHandler
*  PURPOSE:   OMCI Set ME command handler.
*  PARAMETERS:
*      argc - number of command line arguments.
*      argv[] - array of command line argument strings.
*  RETURNS:
*      None.
*  NOTES:
*      <meclass> <meid> <attrname> <bool|int|octstr> <val>
*      Examples:
*      11 257 MaxFrameSize int 512
*      7 1 Version octstr "33443344", or 7 1 Version octstr "".
*****************************************************************************/
static void cmdOmciSetMeHandler(SINT32 argc, char *argv[])
{
    char cmdLine[BUFLEN_128] = {0};
    int cmdLen = 0;
    UINT16 classId;
    UINT16 meId;
    UINT32 val = 0;
    char str[BUFLEN_128] = {0};

    if (argc != 6)
    {
        cmdOmciHelp("setme");
        return;
    }

    classId = strtoul(argv[1], (char**)NULL, 0);
    meId = strtoul(argv[2], (char**)NULL, 0);

    if ((classId >= OMCI_ME_STD_CLASS_MAX) &&
      (classId < OMCI_ME_VEN_CLASS_START))
    {
        printf("Invalid ME Class: %d", classId);
        return;
    }

    if (strcasecmp(argv[4], "bool") == 0)
    {
        val = strtoul(argv[5], (char**)NULL, 0);
        cmdLen = snprintf(cmdLine, sizeof(cmdLine),
          "osapi_debugSetAttrValueBool %u %u \"%s\" %u",
          classId, meId, argv[3], val);
    }
    else if (strcasecmp(argv[4], "int") == 0)
    {
        val = strtoul(argv[5], (char**)NULL, 0);
        cmdLen = snprintf(cmdLine, sizeof(cmdLine),
          "osapi_debugSetAttrValueInt %u %u \"%s\" %u",
          classId, meId, argv[3], val);
    }
    else if (strcasecmp(argv[4], "octstr") == 0)
    {
        /* Maximum 64 bytes. */
        if (sscanf(argv[5], "\"%64[^\"]\"", str) == 1)
        {
            cmdLen = snprintf(cmdLine, sizeof(cmdLine),
              "osapi_debugSetAttrValueOctetStr %u %u \"%s\" \"%s\" %u",
              classId, meId, argv[3], str, (int)strlen(str));
        }
        else
        {
            /* Send empty octstring. */
            cmdLen = snprintf(cmdLine, sizeof(cmdLine),
              "osapi_debugSetAttrValueOctetStr %u %u \"%s\" \"\" 0",
              classId, meId, argv[3]);
        }
    }
    else
    {
        printf("Invalid data type: %s", argv[4]);
        cmdOmciHelp("setme");
        return;
    }

    omciDbgCtl_txCmd(OMCI_DEBUG_DATA_DDI, cmdLine, cmdLen);
}

/*****************************************************************************
*  FUNCTION:  cmdOmciAlarmSeq_Set
*  PURPOSE:   Set OMCI new Alarm Sequence Number from input arg.
*  PARAMETERS:
*      numValStr - pointer to the parameter value string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void cmdOmciAlarmSeq_Set(char *numValStr)
{
    int seqVal = 0;

    if (numValStr != NULL)
    {
        seqVal = atoi(numValStr);
    }

    if ((seqVal > 0) && (seqVal < 256))
    {
        omciDbgCtl_setAlarmSeqNum((UINT8)seqVal);
    }
    else
    {
        printf("OMCI alarm sequence num valid range <1...255>\n");
    }
}

/*****************************************************************************
*  FUNCTION:  printOmciTraceStatus
*  PURPOSE:   Show OMCI trace setting status.
*  PARAMETERS:
*      debug - pointer to OMCI trace setting.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void printOmciTraceStatus(omciDebug_t *debug)
{
    printf("\n=========== OMCI Tracing Status ===========\n\n");

    if (debug->flags.bits.omci == OMCID_DEBUG_ON)
        printf("   OMCI:                 ON\n");
    else
        printf("   OMCI:                 OFF\n");
    if (debug->flags.bits.model == OMCID_DEBUG_ON)
        printf("   MODEL:                ON\n");
    else
        printf("   MODEL:                OFF\n");
    if (debug->flags.bits.vlan == OMCID_DEBUG_ON)
        printf("   VLAN:                 ON\n");
    else
        printf("   VLAN:                 OFF\n");
    if (debug->flags.bits.mib == OMCID_DEBUG_ON)
        printf("   MIB:                  ON\n");
    else
        printf("   MIB:                  OFF\n");
    if (debug->flags.bits.flow == OMCID_DEBUG_ON)
        printf("   FLOW:                 ON\n");
    else
        printf("   FLOW:                 OFF\n");
    if (debug->flags.bits.rule == OMCID_DEBUG_ON)
        printf("   RULE:                 ON\n");
    else
        printf("   RULE:                 OFF\n");
    if (debug->flags.bits.mcast == OMCID_DEBUG_ON)
        printf("   MULTICAST:            ON\n");
    else
        printf("   MULTICAST:            OFF\n");
#if defined(DMP_X_ITU_ORG_VOICE_1)
    if (debug->flags.bits.voice == OMCID_DEBUG_ON)
        printf("   VOICE:                ON\n");
    else
        printf("   VOICE:                OFF\n");
#endif    // DMP_X_ITU_ORG_VOICE_1
    if (debug->flags.bits.file == OMCID_DEBUG_ON)
        printf("   Traces logged to:     FILE\n");
    else
        printf("   Traces logged to:     CONSOLE\n");
    if (debug->flags.bits.handler == OMCID_DEBUG_ON)
        printf("   Handlers:             ON\n");
    else
        printf("   Handlers:             OFF\n");
    if (debug->flags.bits.pm == OMCID_DEBUG_ON)
        printf("   PM:                   ON\n");
    else
        printf("   PM:                   OFF\n");
    if (debug->flags.bits.pal == OMCID_DEBUG_ON)
        printf("   PAL:                  ON\n");
    else
        printf("   PAL:                  OFF\n");
    if (debug->flags.bits.ext == OMCID_DEBUG_ON)
        printf("   External IF:          ON\n");
    else
        printf("   External IF:          OFF\n");
    if (debug->flags.bits.util == OMCID_DEBUG_ON)
        printf("   Utilities:            ON\n");
    else
        printf("   Utilities:            OFF\n");

    printf("\n=========================================\n\n");
}

/*****************************************************************************
*  FUNCTION:  cmdOmciTraceControl
*  PURPOSE:   OMCI trace control, show/hide OMCI, MODEL, VLAN, etc.
*             debug messages.
*  PARAMETERS:
*      module - pointer to the module string.
*      state - pointer to the state string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet cmdOmciTraceControl(char *module, char *state)
{
    omciDebug_t debug;
    UINT32 debugFlagsIn, debugFlagsOut;
    BcmRet ret = BCMRET_SUCCESS;
    int retCode = OMCI_IPC_RET_SUCCESS;
    int ipcRet;

    ipcRet = omciIpc_getOmciDebugFlags(&debugFlagsOut, &retCode);
    if ((ipcRet < 0) || (retCode != OMCI_IPC_RET_SUCCESS))
    {
        bcmuLog_error("omciIpc_getOmciDebugFlags() failed, ret=%d", ipcRet);
        ret = BCMRET_INTERNAL_ERROR;
        goto out;
    }

    debug.flags.all = debugFlagsOut;

    if (strcasecmp(module, "all") == 0)
    {
        if (strcasecmp(state, "on") == 0)
        {
            debug.flags.bits.omci = debug.flags.bits.model =
            debug.flags.bits.vlan = debug.flags.bits.mib =
            debug.flags.bits.flow = debug.flags.bits.rule =
            debug.flags.bits.mcast = debug.flags.bits.voice =
            debug.flags.bits.file = debug.flags.bits.handler =
            debug.flags.bits.pm = debug.flags.bits.pal =
            debug.flags.bits.ext = debug.flags.bits.util = OMCID_DEBUG_ON;
        }
        else
        {
            debug.flags.bits.omci = debug.flags.bits.model =
            debug.flags.bits.vlan = debug.flags.bits.mib =
            debug.flags.bits.flow = debug.flags.bits.rule =
            debug.flags.bits.mcast = debug.flags.bits.voice =
            debug.flags.bits.file = debug.flags.bits.handler =
            debug.flags.bits.pm = debug.flags.bits.pal =
            debug.flags.bits.ext = debug.flags.bits.util = OMCID_DEBUG_OFF;
        }
    }
    else if (strcasecmp(module, "omci") == 0)
    {
        if (strcasecmp(state, "on") == 0)
            debug.flags.bits.omci = OMCID_DEBUG_ON;
        else
            debug.flags.bits.omci = OMCID_DEBUG_OFF;
    }
    else if (strcasecmp(module, "model") == 0)
    {
        if (strcasecmp(state, "on") == 0)
            debug.flags.bits.model = OMCID_DEBUG_ON;
        else
            debug.flags.bits.model = OMCID_DEBUG_OFF;
    }
    else if (strcasecmp(module, "vlan") == 0)
    {
        if (strcasecmp(state, "on") == 0)
            debug.flags.bits.vlan = OMCID_DEBUG_ON;
        else
            debug.flags.bits.vlan = OMCID_DEBUG_OFF;
    }
    else if (strcasecmp(module, "mib") == 0)
    {
        if (strcasecmp(state, "on") == 0)
            debug.flags.bits.mib = OMCID_DEBUG_ON;
        else
            debug.flags.bits.mib = OMCID_DEBUG_OFF;
    }
    else if (strcasecmp(module, "flow") == 0)
    {
        if (strcasecmp(state, "on") == 0)
            debug.flags.bits.flow = OMCID_DEBUG_ON;
        else
            debug.flags.bits.flow = OMCID_DEBUG_OFF;
    }
    else if (strcasecmp(module, "rule") == 0)
    {
        if (strcasecmp(state, "on") == 0)
            debug.flags.bits.rule = OMCID_DEBUG_ON;
        else
            debug.flags.bits.rule = OMCID_DEBUG_OFF;
    }
    else if (strcasecmp(module, "mcast") == 0)
    {
        if (strcasecmp(state, "on") == 0)
            debug.flags.bits.mcast = OMCID_DEBUG_ON;
        else
            debug.flags.bits.mcast = OMCID_DEBUG_OFF;
    }
#if defined(DMP_X_ITU_ORG_VOICE_1)
    else if (strcasecmp(module, "voice") == 0)
    {
        if (strcasecmp(state, "on") == 0)
            debug.flags.bits.voice = OMCID_DEBUG_ON;
        else
            debug.flags.bits.voice = OMCID_DEBUG_OFF;
    }
#endif    // DMP_X_ITU_ORG_VOICE_1
    else if (strcasecmp(module, "file") == 0)
    {
        if (strcasecmp(state, "on") == 0)
            debug.flags.bits.file = OMCID_DEBUG_ON;
        else
            debug.flags.bits.file = OMCID_DEBUG_OFF;
    }
    else if (strcasecmp(module, "handler") == 0)
    {
        if (strcasecmp(state, "on") == 0)
            debug.flags.bits.handler = OMCID_DEBUG_ON;
        else
            debug.flags.bits.handler = OMCID_DEBUG_OFF;
    }
    else if (strcasecmp(module, "pm") == 0)
    {
        if (strcasecmp(state, "on") == 0)
            debug.flags.bits.pm = OMCID_DEBUG_ON;
        else
            debug.flags.bits.pm = OMCID_DEBUG_OFF;
    }
    else if (strcasecmp(module, "pal") == 0)
    {
        if (strcasecmp(state, "on") == 0)
            debug.flags.bits.pal = OMCID_DEBUG_ON;
        else
            debug.flags.bits.pal = OMCID_DEBUG_OFF;
    }
    else if (strcasecmp(module, "ext") == 0)
    {
        if (strcasecmp(state, "on") == 0)
            debug.flags.bits.ext = OMCID_DEBUG_ON;
        else
            debug.flags.bits.ext = OMCID_DEBUG_OFF;
    }
    else if (strcasecmp(module, "util") == 0)
    {
        if (strcasecmp(state, "on") == 0)
            debug.flags.bits.util = OMCID_DEBUG_ON;
        else
            debug.flags.bits.util = OMCID_DEBUG_OFF;
    }

    debugFlagsIn = debug.flags.all;

    ipcRet = omciIpc_setOmciDebugFlags(debugFlagsIn, &debugFlagsOut, &retCode);
    if ((ipcRet < 0) || (retCode != OMCI_IPC_RET_SUCCESS))
    {
        bcmuLog_error("omciIpc_setOmciDebugFlags() failed, ret=%d", ipcRet);
        ret = BCMRET_INTERNAL_ERROR;
        goto out;
    }

    debug.flags.all = debugFlagsOut;

    printOmciTraceStatus(&debug);

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  cmdOmciTraceStatus
*  PURPOSE:   Print OMCI trace status.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void cmdOmciTraceStatus(void)
{
    omciDebug_t debug;
    UINT32 debugFlagsOut;
    int retCode = OMCI_IPC_RET_SUCCESS;
    int ipcRet;

    ipcRet = omciIpc_getOmciDebugFlags(&debugFlagsOut, &retCode);
    if ((ipcRet < 0) || (retCode != OMCI_IPC_RET_SUCCESS))
    {
        bcmuLog_error("omciIpc_getOmciDebugFlags() failed, ret=%d", ipcRet);
        return;
    }

    debug.flags.all = debugFlagsOut;

    printOmciTraceStatus(&debug);
}

/*****************************************************************************
*  FUNCTION:  cmdOmciDebugHandler
*  PURPOSE:   OMCI debug command handler.
*  PARAMETERS:
*      argc - number of command line arguments.
*      argv[] - array of command line argument strings.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void cmdOmciDebugHandler(SINT32 argc, char *argv[])
{
    if (argv[1] == NULL)
    {
        cmdOmciHelp("debug");
    }
    else if (strcasecmp(argv[1], "--mkerr") == 0)
    {
        cmdOmciDbgMkErr(argv[2]);
    }
    else if (strcasecmp(argv[1], "--help") == 0)
    {
        cmdOmciHelp("debug");
    }
    else if (strcasecmp(argv[1], "--status") == 0)
    {
        cmdOmciTraceStatus();
    }
    else if (strcasecmp(argv[1], "--dump") == 0)
    {
        if (argv[2] == NULL)
        {
            printf("omci debug: missing arguments\n");
            cmdOmciHelp("debug");
        }
        else
        {
            cmdOmciDebugDumpMe(argv[2]);
        }
    }
    else if (strcasecmp(argv[1], "--schema") == 0)
    {
        if (argv[2] == NULL)
        {
            printf("omci debug: missing arguments\n");
            cmdOmciHelp("debug");
        }
        else
        {
            cmdOmciDebugDumpSchema(argv[2]);
        }
    }
    else if (strcasecmp(argv[1], "--mcast") == 0)
    {
        omciDbgCtl_dumpMcastInfo();
    }
    else if (strcasecmp(argv[1], "--module") == 0)
    {
        if (argc < 5 ||
            argv[2] == NULL ||
            argv[3] == NULL ||
            argv[4] == NULL)
        {
            printf("Debug: Missing arguments\n");
            cmdOmciHelp("debug");
        }
        else if (strcasecmp(argv[2], "all") != 0 &&
            strcasecmp(argv[2], "omci") != 0 &&
            strcasecmp(argv[2], "model") != 0 &&
            strcasecmp(argv[2], "vlan") != 0 &&
            strcasecmp(argv[2], "mib") != 0 &&
            strcasecmp(argv[2], "flow") != 0 &&
            strcasecmp(argv[2], "rule") != 0 &&
            strcasecmp(argv[2], "mcast") != 0 &&
            strcasecmp(argv[2], "voice") != 0 &&
            strcasecmp(argv[2], "file") != 0 &&
            strcasecmp(argv[2], "handler") != 0 &&
            strcasecmp(argv[2], "pm") != 0 &&
            strcasecmp(argv[2], "pal") != 0 &&
            strcasecmp(argv[2], "ext") != 0 &&
            strcasecmp(argv[2], "util") != 0)
        {
            printf("Debug: Invalid argument '%s'\n", argv[2]);
            cmdOmciHelp("debug");
        }
        else if (strcasecmp(argv[3], "--state") != 0)
        {
            printf("Debug: Invalid argument '%s'\n", argv[3]);
            cmdOmciHelp("debug");
        }
        else if (strcasecmp(argv[4], "on") != 0 &&
            strcasecmp(argv[4], "off") != 0)
        {
            printf("Debug: Invalid argument '%s'\n", argv[4]);
            cmdOmciHelp("debug");
        }
        else
        {
            cmdOmciTraceControl(argv[2], argv[4]);
        }
    }
    else if (strcasecmp(argv[1], "--info") == 0)
    {
        if (argc < 3)
        {
            printf("omci debug: missing arguments\n");
            cmdOmciHelp("debug");
        }
        else
        {
            omciDbgCtl_dumpInfo(argv[2]);
        }
    }
    else if (strcasecmp(argv[1], "--loglevel") == 0)
    {
        cmdOmciDebugLogLevel(argv[2]);
    }
    else
    {
        printf("debug: invalid argument '%s'\n", argv[1]);
        cmdOmciHelp("debug");
    }
}

/*****************************************************************************
*  FUNCTION:  cmdOmciPmHandler
*  PURPOSE:   Parses OMCIPM commands.
*  PARAMETERS:
*      argc - number of command line arguments.
*      argv[] - array of command line argument strings.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void cmdOmciPmHandler(SINT32 argc, char *argv[])
{
    if (argv[1] == NULL)
    {
        cmdOmciHelp("pm");
    }
    else if (strcasecmp(argv[1], "--getAlarmSeq") == 0)
    {
        omciDbgCtl_dumpAlarmSeqNum();
    }
    else if (strcasecmp(argv[1], "--setAlarmSeq") == 0)
    {
        if ((argc != 3) || (argv[2] == NULL))
        {
            printf("omci pm: missing arguments\n");
            cmdOmciHelp("pm");
        }
        else
        {
            cmdOmciAlarmSeq_Set(argv[2]);
        }
    }
    else if (strcasecmp(argv[1], "--help") == 0)
    {
        cmdOmciHelp("pm");
    }
    else
    {
        printf("Invalid OMCIPM CLI command\n");
        cmdOmciHelp("pm");
    }
}

/*****************************************************************************
*  FUNCTION:  processOmciCliCmd
*  PURPOSE:   Parse and handle OMCI CLI command.
*  PARAMETERS:
*      cmdLine - pointer to command line string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void processOmciCliCmd(char *cmdLine)
{
    SINT32 argc = 0;
    char *argv[MAX_OPTS] = {NULL};
    char *last = NULL;
    char cmdLineNew[OMCI_DEBUG_MSG_DATA_LEN_MAX] = {0};

    snprintf(cmdLineNew, sizeof(cmdLineNew), "%s", cmdLine);

    /* Parse the command line and build the argument vector. */
    argv[0] = strtok_r(cmdLine, " ", &last);

    if (argv[0] != NULL)
    {
        for (argc = 1; argc < MAX_OPTS; ++argc)
        {
            argv[argc] = strtok_r(NULL, " ", &last);

            if (argv[argc] == NULL)
            {
                break;
            }

            bcmuLog_debug("arg[%d]=%s", argc, argv[argc]);
        }
    }

    if (NULL == argv[0])
    {
        cmdOmciHelp(NULL);
    }
    else if (strcasecmp(argv[0], "--help") == 0)
    {
        cmdOmciHelp(argv[0]);
    }
    else if (strcasecmp(argv[0], "auth") == 0)
    {
        cmdOmciAuthHandler(argc, argv);
    }
    else if (strcasecmp(argv[0], "capture") == 0)
    {
        cmdOmciCapture(argv[1], argv[2], argv[3], argv[4], argv[5]);
    }
    else if (strcasecmp(argv[0], "ddi") == 0)
    {
        if (argc < 3)
        {
            cmdOmciHelp("ddi");
        }
        else if (strcasecmp(argv[1], "--help") == 0)
        {
            cmdOmciHelp("ddi");
        }
        else
        {
            /* Skip the "ddi" command. */
            cmdOmciDdiHandler(argv[1], &cmdLineNew[4]);
        }
    }
    else if (strcasecmp(argv[0], "debug") == 0)
    {
        cmdOmciDebugHandler(argc, argv);
    }
#ifdef OMCI_DEBUG_CMD
    else if (strcasecmp(argv[0], "medebug") == 0)
    {
        cmdOmciMeDebugHandler(argc, argv);
    }
#endif /* OMCI_DEBUG_CMD */
    else if (strcasecmp(argv[0], "setme") == 0)
    {
        cmdOmciSetMeHandler(argc, argv);
    }
    else if (strcasecmp(argv[0], "test") == 0)
    {
        cmdOmciTestHandler(argc, argv);
    }
    else if (strcasecmp(argv[0], "mibsync") == 0)
    {
        if (argv[1] == NULL)
        {
            cmdOmciHelp("mibsync");
        }
        else if (strcasecmp(argv[1], "--help") == 0)
        {
            cmdOmciHelp("mibsync");
        }
        else if (strcasecmp(argv[1], "--get") == 0)
        {
            omciDbgCtl_getMibSync();
        }
    }
    else if (strcasecmp(argv[0], "pm") == 0)
    {
        cmdOmciPmHandler(argc, argv);
    }
    else if (strcasecmp(argv[0], "conf") == 0)
    {
        cmdOmciHelp("conf");
    }
    else
    {
        printf("Invalid OMCI CLI command\n");
        cmdOmciHelp(NULL);
    }
}

/*****************************************************************************
*  FUNCTION:  omciCli_registerCmds
*  PURPOSE:   Add the given array of commands to the list of CLI commands.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciCli_registerCmds(void)
{
    frameworkCli_registerAppCmds(cliCmdTableOmci, cliCmdTableOmciTableSize);
}

/*****************************************************************************
*  FUNCTION:  omciCli_dumpOmciMib
*  PURPOSE:   Dump OMCI MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciCli_dumpOmciMib(void)
{
    omciDbgCtl_dumpInfo("mib");
}
