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
*      OMCI CLI main entry/loop functions.
*
*****************************************************************************/


/* ---- Include Files ----------------------------------------------------- */

#include <sys/file.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "framework_cli.h"
#include "omci_ipc.h"
#include "omcicli_cmds.h"


/* ---- Private Constants and Types --------------------------------------- */

#define ARG_TYPE_COMMAND        1
#define ARG_TYPE_OPTION         2
#define ARG_TYPE_PARAMETER      3

#define OMCICLI_CMD_NAME_LEN    16
#define OMCICLI_CMD_MAX_OPTS    16
#define OMCICLI_CMD_MAX_PARMS   16

typedef enum
{
    CLIRET_CMD_EXEC_OK      =  0,
    CLIRET_INVALID_CMD      = -1,
    CLIRET_INVALID_OPTION   = -2,
    CLIRET_INVALID_PARAM    = -3,
    CLIRET_INVALID_OPTNUM   = -4,
    CLIRET_CMD_EXEC_ERROR   = -5
} OmciCliRet;

typedef struct
{
    char *optNameP;
    char *paramsP[OMCICLI_CMD_MAX_PARMS];
    int numParms;
    int nFlags;
} OPTION_INFO, *POPTION_INFO;

typedef int (*FN_COMMAND_HANDLER)(OPTION_INFO *optP, int optNum);

typedef struct
{
    char cmdName[OMCICLI_CMD_NAME_LEN];
    char *optNamesP[OMCICLI_CMD_MAX_OPTS];
    FN_COMMAND_HANDLER cmdHandlerFn;
} COMMAND_INFO, *PCOMMAND_INFO;

#define OMCICLI_HELP_SHELL \
  "    omcicli shell [--v num]\n"
#define OMCICLI_HELP_DUMPMIB \
  "    omcicli dumpmib [--v num]\n"
#define OMCICLI_HELP_VERBOSITY \
  "    --v { 0: ERR | 1: NOTICE | >=2: DEBUG }\n"


/* ---- Macro API definitions --------------------------------------------- */

#define usage() \
{ \
    printf( \
        "  Commands:\n" \
        OMCICLI_HELP_SHELL \
        OMCICLI_HELP_DUMPMIB); \
}

#define setLogLevel(_v) \
{ \
    if ((_v) == 0) \
    { \
        omciCliLogLevel = BCMULOG_LEVEL_ERR; \
    } \
    else if ((_v) == 1) \
    { \
        omciCliLogLevel = BCMULOG_LEVEL_NOTICE; \
    } \
    else \
    { \
        omciCliLogLevel = BCMULOG_LEVEL_DEBUG; \
    } \
}


/* ---- Private Function Prototypes --------------------------------------- */

static OmciCliRet omcicli_processCommand(PCOMMAND_INFO cmdP, int argc,
  char **argv, PCOMMAND_INFO cmdInfoP, int *nextArgP);
static int omcicli_getArgType(char *argP, PCOMMAND_INFO cmdInfoP,
  char **optPP);
static PCOMMAND_INFO omcicli_getCommand(char *argP, PCOMMAND_INFO cmdInfoP);

static OmciCliRet omcicli_main(void);
static OmciCliRet omcicli_helpHandler(OPTION_INFO *optP, int optNum);
static OmciCliRet omcicli_dumpMibHandler(OPTION_INFO *optP, int optNum);
static OmciCliRet omcicli_shellHandler(OPTION_INFO *optP, int optNum);


/* ---- Private Variables ------------------------------------------------- */

static COMMAND_INFO omciCliCmds[] =
{
    {"help",    {""}, omcicli_helpHandler},
    {"dumpmib", {"--v"}, omcicli_dumpMibHandler},
    {"shell",   {"--v"}, omcicli_shellHandler},
};

static char *pgmName = "omcicli";
static BcmuLogLevel omciCliLogLevel = BCMULOG_DEFAULT_LEVEL;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omcicli_getArgType
*  PURPOSE:   Determine if the specified command line argument is a command,
*             option, or option parameter.
*  PARAMETERS:
*      argP - pointer to argument string.
*      cmdsP - pointer to command info.
*      optPP - pointer to array of options.
*  RETURNS:
*      ARG_TYPE_COMMAND, ARG_TYPE_OPTION, ARG_TYPE_PARAMETER.
*  NOTES:
*      None.
*****************************************************************************/
static int omcicli_getArgType(char *argP, PCOMMAND_INFO cmdInfoP,
  char **optPP)
{
    int argType = ARG_TYPE_PARAMETER;

    if (optPP)
    {
        do
        {
            if (!strcmp(argP, *optPP))
            {
                argType = ARG_TYPE_OPTION;
                break;
            }
        } while (*++optPP);
    }

    if (argType == ARG_TYPE_PARAMETER)
    {
        while (cmdInfoP->cmdName[0] != '\0')
        {
            if (!strcmp(argP, cmdInfoP->cmdName))
            {
                argType = ARG_TYPE_COMMAND;
                break;
            }
            cmdInfoP++;
        }
    }

    return argType;
}

/*****************************************************************************
*  FUNCTION:  omcicli_getCommand
*  PURPOSE:   Return the COMMAND_INFO structure for the specified command.
*  PARAMETERS:
*      argP - pointer to command name.
*      cmdInfoP - pointer to command info array.
*  RETURNS:
*      Pointer to command info.
*  NOTES:
*      None.
*****************************************************************************/
static PCOMMAND_INFO omcicli_getCommand(char *argP, PCOMMAND_INFO cmdInfoP)
{
    PCOMMAND_INFO cmdP = NULL;

    while (cmdInfoP->cmdName[0] != '\0')
    {
        if (!strcmp(argP, cmdInfoP->cmdName))
        {
            cmdP = cmdInfoP;
            break;
        }
        cmdInfoP++;
    }

    return cmdP;
}

/*****************************************************************************
*  FUNCTION:  omcicli_processCommand
*  PURPOSE:   Gets the options and option parameters for a command and
*             calls the command handler function to process the command.
*  PARAMETERS:
*      cmdP - pointer to command info.
*      argc - number of command line arguments.
*      argv - array of command line argument strings.
*      cmdInfoP - pointer to command info.
*      nextArgP - pointer to next argument.
*  RETURNS:
*      OmciCliRet.
*  NOTES:
*      None.
*****************************************************************************/
static OmciCliRet omcicli_processCommand(PCOMMAND_INFO cmdP, int argc,
  char **argv, PCOMMAND_INFO cmdInfoP, int *nextArgP)
{
    OmciCliRet ret = 0;
    int optNum = 0;
    int argType = 0;
    OPTION_INFO optInfo[OMCICLI_CMD_MAX_OPTS];
    OPTION_INFO *curOptP = NULL;

    memset(optInfo, 0x00, sizeof(optInfo));
    *nextArgP = 0;

    do
    {
        if (argc == 0)
        {
            break;
        }

        argType = omcicli_getArgType(*argv, cmdInfoP, cmdP->optNamesP);
        switch (argType)
        {
            case ARG_TYPE_OPTION:
            {
                if (optNum < OMCICLI_CMD_MAX_OPTS)
                {
                    curOptP = &optInfo[optNum++];
                    curOptP->optNameP = *argv;
                }
                else
                {
                    ret = CLIRET_INVALID_OPTNUM;
                    fprintf(stderr, "%s: too many options, %d\n",
                      pgmName, optNum);
                }
                (*nextArgP)++;
                break;
            }

            case ARG_TYPE_PARAMETER:
            {
                if (curOptP && (curOptP->numParms < OMCICLI_CMD_MAX_PARMS))
                {
                    curOptP->paramsP[curOptP->numParms++] = *argv;
                }
                else
                {
                    ret = CLIRET_INVALID_OPTION;
                    fprintf(stderr, "%s: invalid option\n", pgmName);
                }
                (*nextArgP)++;
                break;
            }

            case ARG_TYPE_COMMAND:
            default:
            {
                break;
            }
        }

        argc--;
        argv++;

    } while ((ret == 0) && (argType != ARG_TYPE_COMMAND));

    if (ret == 0)
    {
        ret = (*cmdP->cmdHandlerFn)(optInfo, optNum);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcicli_helpHandler
*  PURPOSE:   Print OMCI CLI usage.
*  PARAMETERS:
*      optP - pointer to option array.
*      optNum - number of options.
*  RETURNS:
*      OmciCliRet.
*  NOTES:
*      None.
*****************************************************************************/
static OmciCliRet omcicli_helpHandler(OPTION_INFO *optP __attribute__((unused)),
  int optNum __attribute__((unused)))
{
    usage();

    return CLIRET_CMD_EXEC_OK;
}

/*****************************************************************************
*  FUNCTION:  omcicli_genHandler
*  PURPOSE:   Handler for common options.
*  PARAMETERS:
*      optP - pointer to option array.
*      optNum - number of options.
*  RETURNS:
*      OmciCliRet.
*  NOTES:
*      None.
*****************************************************************************/
static OmciCliRet omcicli_genHandler(OPTION_INFO *optP, int optNum)
{
    int optNumOffset = optNum;
    int verbosity;

    while (optNumOffset)
    {
        if (!strcasecmp(optP->optNameP, "--v"))
        {
            if (optP->numParms != 1)
            {
                fprintf(stderr, "%s: %s\n",
                  pgmName, OMCICLI_HELP_VERBOSITY);
                return CLIRET_INVALID_OPTION;
            }
            verbosity = strtoul(optP->paramsP[0], NULL, 0);
            setLogLevel(verbosity);
        }
        else
        {
            fprintf(stderr, "%s: invalid option [%s]\n",
              pgmName, optP->optNameP);
            return CLIRET_INVALID_OPTION;
        }

        optNumOffset--;
        optP++;
    }

    return CLIRET_CMD_EXEC_OK;
}

/*****************************************************************************
*  FUNCTION:  omcicli_dumpMibHandler
*  PURPOSE:   Handler for OMCI MIB dump.
*  PARAMETERS:
*      optP - pointer to option array.
*      optNum - number of options.
*  RETURNS:
*      OmciCliRet.
*  NOTES:
*      None.
*****************************************************************************/
static OmciCliRet omcicli_dumpMibHandler(OPTION_INFO *optP, int optNum)
{
    OmciCliRet ret = 0;

    if ((ret = omcicli_genHandler(optP, optNum)) == CLIRET_CMD_EXEC_OK)
    {
        omciCli_dumpOmciMib();
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcicli_shellHandler
*  PURPOSE:   Handler for OMCICLI shell.
*  PARAMETERS:
*      optP - pointer to option array.
*      optNum - number of options.
*  RETURNS:
*      OmciCliRet.
*  NOTES:
*      None.
*****************************************************************************/
static OmciCliRet omcicli_shellHandler(OPTION_INFO *optP, int optNum)
{
    OmciCliRet ret = 0;

    if ((ret = omcicli_genHandler(optP, optNum)) == CLIRET_CMD_EXEC_OK)
    {
        frameworkCli_setPrompt(pgmName);

        omciCli_registerCmds();

        ret = omcicli_main();
    }

    return ret;
}

#define OMCICLI_LOCK_FILE "/var/tmp/omcicli.lock"

/*****************************************************************************
*  FUNCTION:  omcicli_singleInstanceCheck
*  PURPOSE:   Ensure single-instance omcicli using advisory flock.
*  RETURNS:
*      >= 0 - lock file descriptor (held open).
*      < 0  - another instance is running or failed to open lock file.
*****************************************************************************/
static int omcicli_singleInstanceCheck(void)
{
    int lockFd = open(OMCICLI_LOCK_FILE, O_CREAT | O_RDWR, 0600);

    if (lockFd < 0)
    {
        fprintf(stderr, "%s: failed to open lock file %s (%s)\n",
          pgmName, OMCICLI_LOCK_FILE, strerror(errno));
        return -1;
    }

    if (flock(lockFd, LOCK_EX | LOCK_NB) < 0)
    {
        if (errno == EWOULDBLOCK || errno == EAGAIN)
        {
            fprintf(stderr,
              "%s: another instance of omcicli is already running\n",
              pgmName);
        }
        else
        {
            fprintf(stderr, "%s: flock failed on %s (%s)\n",
              pgmName, OMCICLI_LOCK_FILE, strerror(errno));
        }
        close(lockFd);
        return -1;
    }

    return lockFd;
}

/*****************************************************************************
*  FUNCTION:  omcicli_main
*  PURPOSE:   The main loop of OMCI CLI.
*  PARAMETERS:
*      None.
*  RETURNS:
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
static OmciCliRet omcicli_main(void)
{
    printf("\n\nEntering OMCI CLI:\n");

    while (frameworkCli_keepLooping())
    {
        frameworkCli_processCliInput();
    }

    return CLIRET_CMD_EXEC_OK;
}

/*****************************************************************************
*  FUNCTION:  main
*  PURPOSE:   OMCI CLI process main entry function.
*  PARAMETERS:
*      argc - number of command line arguments.
*      argv - array of command line argument strings.
*  RETURNS:
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int main(int argc, char **argv)
{
    SINT32 r = 0;
    PCOMMAND_INFO cmdP;
    int argnext = 0;
    OmciCliRet ret = 0;
    int lockFd = -1;

    bcmuLog_notice("Entered: argv[0]=%s", argv[0]);

    lockFd = omcicli_singleInstanceCheck();
    if (lockFd < 0)
    {
        return -1;
    }

    if (omciIpc_clientInit(CONSOLED_CLIENT) < 0)
    {
        fprintf(stderr, "%s: omciIpc_clientInit() failed, exit.\n", pgmName);
        close(lockFd);
        return -1;
    }

    if (argc == 1)
    {
        usage();
    }
    else
    {
        argc--;
        argv++;
        while (argc && (ret == 0))
        {
            if (omcicli_getArgType(*argv, omciCliCmds, NULL)
              == ARG_TYPE_COMMAND)
            {
                argnext = 0;
                cmdP = omcicli_getCommand(*argv, omciCliCmds);
                argc--;
                argv++;
                ret = omcicli_processCommand(cmdP, argc, argv, omciCliCmds,
                  &argnext);
                argc -= argnext;
                argv += argnext;
            }
            else
            {
                ret = CLIRET_INVALID_CMD;
                fprintf(stderr, "%s: invalid command.\n", pgmName);
            }
        }
    }

    r = (ret == CLIRET_CMD_EXEC_OK) ? 0 : -1;

    omciIpc_clientShutdown();

    if (lockFd >= 0)
    {
        close(lockFd);
    }

    return r;
}
