/***********************************************************************
 *
 *
<:copyright-BRCM:2024:proprietary:voice

   Copyright (c) 2024 Broadcom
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
*      ETPAPP CLI command handling.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "framework_cli.h"
#include "ept_ipc.h"


/* ---- Private Constants and Types --------------------------------------- */

#define MAX_OPTS 16


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static void processEptCliCmd(char *cmdLine);
static void processVoiceEptCliCmd(char *cmdLine);

/* ---- Private Variables ------------------------------------------------- */

static CLI_CMD_ITEM cliCmdTableEptApp[] =
{
   {"eptapp", "EPTAPP commands", processEptCliCmd},
   {"voice",  "EPTAPP commands", processVoiceEptCliCmd},
};
static UINT32 cliCmdTableEptAppTableSize =
  sizeof(cliCmdTableEptApp)/sizeof(CLI_CMD_ITEM);

/* ---- Private Variables ------------------------------------------------- */

/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  cmdDataSend
*  PURPOSE:   Request EPTAPP to create cnx on lineId and cnxId.
*  PARAMETERS:
*      dataBu - pointer to input data buffer.
*      bufSize - data buffer size.
*  RETURNS:
*      -1 failed, 0 success
*  NOTES:
*      None.
*****************************************************************************/
static int cmdDataSend(UINT16 cmdType, char *dataBuf, UINT32 bufSize)
{
    int ret;
    VoiceDiagMsgBody cmdData;

    if (bufSize >= MAX_BUFLEN_128)
    {
        printf("Error: maximum allowed cmd length %d", MAX_BUFLEN_128);
        return -1;
    }

    memset((void *)&cmdData, 0, sizeof(cmdData));
    cmdData.type = cmdType;
    cmdData.dataLen = bufSize;
    memcpy(cmdData.cmdLine, dataBuf, bufSize);
    ret = eptIpc_sendCmdData(&cmdData);
    if(ret < 0)
    {
        printf("%s() failed, ret=%d", __FUNCTION__, ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  processVoiceEptCliCmd
*  PURPOSE:   Parse and handle EPTAPP CLI command.
*  PARAMETERS:
*      cmdLine - pointer to command line string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void processVoiceEptCliCmd(char *cmdLine)
{
    SINT32 argc = 0;
    char *argv[MAX_OPTS]={NULL};
    char *last = NULL;
    char cmdLineNew[MAX_BUFLEN_128];
    UINT16 cmdType = VOICE_DIAG_EPTAPP_HELP;

    strncpy(cmdLineNew, cmdLine, MAX_BUFLEN_128 - 1);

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

    if (NULL == argv[0] || NULL == argv[1])
    {
        cmdType = VOICE_DIAG_EPTAPP_HELP;
    }
    else if(strcasecmp(argv[0], "eptapp") == 0)
    {
        processEptCliCmd( &(cmdLineNew[argv[1] - argv[0]]));
        return;
    }
    else
    {
        cmdType = VOICE_DIAG_EPTAPP_HELP;
    }

    cmdDataSend(cmdType, cmdLineNew, strlen(cmdLineNew));
}
/*****************************************************************************
*  FUNCTION:  processEptCliCmd
*  PURPOSE:   Parse and handle EPTAPP CLI command.
*  PARAMETERS:
*      cmdLine - pointer to command line string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void processEptCliCmd(char *cmdLine)
{
    SINT32 argc = 0;
    char *argv[MAX_OPTS]={NULL};
    char *last = NULL;
    char cmdLineNew[MAX_BUFLEN_128];
    UINT16 cmdType = VOICE_DIAG_EPTAPP_HELP;

    strncpy(cmdLineNew, cmdLine, MAX_BUFLEN_128 - 1);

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
        cmdType = VOICE_DIAG_EPTAPP_HELP;
    }
    else if (strcasecmp(argv[0], "help") == 0)
    {
        cmdType = VOICE_DIAG_EPTAPP_HELP;
    }
    else if (strcasecmp(argv[0], "createcnx") == 0)
    {
        cmdType = VOICE_DIAG_EPTAPP_CREATECNX;
    }
    else if (strcasecmp(argv[0], "modifycnx") == 0)
    {
        cmdType = VOICE_DIAG_EPTAPP_MODIFYCNX;
    }
    else if (strcasecmp(argv[0], "deletecnx") == 0)
    {
        cmdType = VOICE_DIAG_EPTAPP_DELETECNX;
    }
    else if (strcasecmp(argv[0], "set") == 0)
    {
        cmdType = VOICE_DIAG_EPTAPP_SET;
    }
    else if( strcasecmp(argv[0], "show") == 0 )
    {
        cmdType = VOICE_DIAG_EPTAPP_SHOW;
    }
    else if( strcasecmp(argv[0], "eptsig") == 0 )
    {
        cmdType = VOICE_DIAG_EPTAPP_EPTSIG;
    }
    else if( strcasecmp(argv[0], "vas") == 0 )
    {
        cmdType = VOICE_DIAG_EPTAPP_VAS;
    }
    else if ( strcasecmp(argv[0], "vrs") == 0 )
    {
        cmdType = VOICE_DIAG_EPTAPP_VRS;
    }
    else if (strcasecmp(argv[0], "loglevel") == 0)
    {
        cmdType = VOICE_DIAG_EPTAPP_LOG_LEVEL;
    }
    else
    {
        cmdType = VOICE_DIAG_EPTAPP_HELP;
    }

    cmdDataSend(cmdType, cmdLineNew, strlen(cmdLineNew));
}

/*****************************************************************************
*  FUNCTION:  eptCli_registerCmds
*  PURPOSE:   Add the given array of commands to the list of CLI commands.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void eptCli_registerCmds(void)
{
    frameworkCli_registerAppCmds(cliCmdTableEptApp, cliCmdTableEptAppTableSize);
}
