/***********************************************************************
 *
 *  Copyright (c) 2020  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:standard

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

#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <ctype.h>
#include <net/if.h>

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

#include "mpm_driver.h"

//#define CC_MPM_CTL_DEBUG

#define MPM_SUCCESS                       0
#define MPM_ERROR                         -1

/* Limit values */
#define CMD_NAME_LEN                      16
#define MAX_OPTS                          64
#define MAX_PARMS                         16

/* Argument type values. */
#define ARG_TYPE_COMMAND                  1
#define ARG_TYPE_OPTION                   2
#define ARG_TYPE_PARAMETER                3

/* Return codes. */
#define MPM_GENERAL_ERROR                 100
#define MPM_NOT_FOUND                     101
#define MPM_ALLOC_ERROR                   102
#define MPM_INVALID_COMMAND               103

#define MPM_INVALID_OPTION                104
#define MPM_INVALID_PARAMETER             105
#define MPM_INVALID_NUMBER_OF_OPTIONS     106
#define MPM_INVALID_NUMBER_OF_PARAMETERS  107

#if defined(CC_MPM_CTL_DEBUG)
#define mpm_ctl_debug(fmt, arg...) printf( "%s,%u: " fmt "\n", __FUNCTION__, __LINE__, ##arg )
#else
#define mpm_ctl_debug(fmt, arg...)
#endif

#define mpm_ctl_error(fmt, arg...) fprintf( stderr, "%s ERROR[%s,%u]: " fmt, \
                                            g_PgmName, __FUNCTION__, __LINE__, ##arg )

/*** Typedefs. ***/

typedef struct
{
    char    *pOptName;
    char    *pParms[MAX_PARMS];
    int     nNumParms;
} OPTION_INFO, *POPTION_INFO;

typedef int (*FN_COMMAND_HANDLER) (POPTION_INFO pOptions, int nNumOptions);

typedef struct
{
    char    szCmdName[CMD_NAME_LEN];
    char    *pszOptionNames[MAX_OPTS];
    FN_COMMAND_HANDLER pfnCmdHandler;
} COMMAND_INFO, *PCOMMAND_INFO;

static char g_PgmName[128];

static int mpm_cmd_send(mpm_ioctl_cmd_t cmd, unsigned long arg)
{
    int ret;
    int fd;

    fd = open(MPM_DRV_DEVICE_NAME, O_RDWR);
    if(fd < 0)
    {
        mpm_ctl_error("%s: %s", MPM_DRV_DEVICE_NAME, strerror(errno));

        return -EINVAL;
    }

    ret = ioctl(fd, cmd, arg);
    if(ret)
    {
        mpm_ctl_error("ioctl: %s\n", strerror(errno));
    }

    close(fd);

    return ret;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: mpm_status_handler
 * Description  : Processes the mpm status command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
static int mpm_status_handler(POPTION_INFO pOptions __attribute((unused)), int nNumOptions __attribute((unused)))
{
    int nRet = mpm_cmd_send( MPM_IOC_STATUS, 0 );

    if ( nRet != MPM_SUCCESS )
    {
        mpm_ctl_error("%s: failed to show MPM status\n", g_PgmName );
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: mpm_stats_handler
 * Description  : Processes the mpm stats command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
static int mpm_stats_handler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = MPM_SUCCESS;

    if (nNumOptions == 1 && !strcmp(pOptions->pOptName, "--cor"))
    {
        if (pOptions->nNumParms == 0)
        {
            nRet = mpm_cmd_send(MPM_IOC_GET_STATS_COR, 0);
            if (nRet >= 0)
            {
                printf("MPM pool stats COR:%d\n", nRet);
                nRet = MPM_SUCCESS;
            }
            else
            {
                mpm_ctl_error("%s: failed to get MPM stats COR\n", g_PgmName);
            }
        }
        else if (pOptions->nNumParms == 1)
        {
            int cor_value = atoi(pOptions->pParms[0]);
            cor_value = (cor_value == 1) ? 1 : 0;
            nRet = mpm_cmd_send(MPM_IOC_SET_STATS_COR, cor_value);
            if (nRet == 0)
            {
                printf("MPM pool stats COR set to :%d\n", cor_value);
            }
            else
            {
                mpm_ctl_error("%s: failed to set MPM stats COR\n", g_PgmName);
            }
        }
        else
        {
            mpm_ctl_error("%s: incorrect number of parameters for --cor\n", g_PgmName);
            nRet = MPM_INVALID_OPTION;
        }
    }
    else if (nNumOptions == 0)
    {
        nRet = mpm_cmd_send(MPM_IOC_STATS, 0);
        if (nRet != MPM_SUCCESS)
        {
            mpm_ctl_error("%s: failed to show MPM stats\n", g_PgmName);
        }
    }
    else
    {
        mpm_ctl_error("%s: Invalid options specified\n", g_PgmName);
        nRet = MPM_INVALID_OPTION;
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: mpm_debug_handler
 * Description  : Processes the MPM debug command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
static int mpm_debug_handler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet;
    int log;

    if ( nNumOptions == 0 )
    {
        mpm_ctl_error("%s: No options specified\n", g_PgmName );
        return MPM_INVALID_OPTION;
    }
    else if ( nNumOptions > 1 )
    {
        mpm_ctl_error("%s: Too many options specified\n", g_PgmName );
        return MPM_INVALID_OPTION;
    }
    else if ( !strcmp( pOptions->pOptName, "--log" ) )
    {
        if ( pOptions->nNumParms != 1 )
        {
            mpm_ctl_error("%s: must specify the Debug log level\n", g_PgmName );
            return MPM_INVALID_OPTION;
        }

        log = atoi( pOptions->pParms[0] );

        nRet = mpm_cmd_send( MPM_IOC_DEBUG, log);
    }
    else
    {
        mpm_ctl_error("%s: invalid option [%s]\n", g_PgmName, pOptions->pOptName );
        return MPM_INVALID_OPTION;
    }

    if ( nRet != MPM_SUCCESS )
    {
        mpm_ctl_error("%s: failed to set MPM Debug Level\n", g_PgmName );
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: mpm_dump_handler
 * Description  : Processes the mpm dump command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
static int mpm_dump_handler(POPTION_INFO pOptions __attribute((unused)), int nNumOptions __attribute((unused)))
{
    int nRet = mpm_cmd_send( MPM_IOC_DUMP, 0);

    if ( nRet != MPM_SUCCESS )
    {
        mpm_ctl_error("%s: failed to dump MPM registers\n", g_PgmName );
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: mpm_ut_handler
 * Description  : Processes the mpm ut command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
static int mpm_ut_handler(POPTION_INFO pOptions, int nNumOptions)
{
    mpm_test_t ut_test;
    int nRet;

    if ( nNumOptions == 0 )
    {
        ut_test = MPM_UT_TEST_MPM;
    }
    else if ( nNumOptions > 1 )
    {
        mpm_ctl_error("%s: Too many options specified\n", g_PgmName );

        return MPM_INVALID_OPTION;
    }
    else if ( !strcmp( pOptions->pOptName, "--test" ) )
    {
        if ( pOptions->nNumParms != 1 )
        {
            mpm_ctl_error("%s: must specify the UT Test number\n", g_PgmName );

            return MPM_INVALID_OPTION;
        }

        if ( !strcmp( pOptions->pParms[0], "mpm" ) )
        {
            ut_test = MPM_UT_TEST_MPM;
        }
        else if ( !strcmp( pOptions->pParms[0], "mpm_vs_bpm" ) )
        {
            ut_test = MPM_UT_TEST_MPM_VS_BPM;
        }
        else
        {
            /* Parse decimal or hex (e.g. 0x10001 for test type 0, test num 1) */
            unsigned long val = strtoul( pOptions->pParms[0], NULL, 0 );
            if ( val > (unsigned long)0xFFFFFFFFUL )
            {
                mpm_ctl_error("%s: test value 0x%lx out of range\n", g_PgmName, val );
                return MPM_INVALID_PARAMETER;
            }
            ut_test = (mpm_test_t)val;
        }
    }
    else
    {
        mpm_ctl_error("%s: invalid option [%s]\n", g_PgmName, pOptions->pOptName );

        return MPM_INVALID_OPTION;
    }

    nRet = mpm_cmd_send( MPM_IOC_UT, ut_test );

    if ( nRet != MPM_SUCCESS )
    {
        mpm_ctl_error("%s: failed to run MPM UT Tests\n", g_PgmName );
    }

    return nRet;
}

/*** File Scoped Globals. ***/
COMMAND_INFO g_Cmds[] =
{
    {"status",            {""},                    mpm_status_handler},
    {"stats",             {"--cor", ""},           mpm_stats_handler},
    {"debug",             {"--log", ""},           mpm_debug_handler},
    {"dump",              {""},                    mpm_dump_handler},
    {"ut",                {"--test", ""},          mpm_ut_handler},
    {"", {}, NULL}
};

/*
 *------------------------------------------------------------------------------
 * Function Name: mpm_help
 * Description  : Displays the BCM Mpm CLI help
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
void mpm_help(void)
{
    printf(
        MPM_MODNAME " Control Utility:\n\n"

        "::::::  Usage  ::::::\n\n"

        "     mpmctl status\n"
        "     mpmctl stats [ --cor <0/1> ]\n"
        "     mpmctl debug [ --log <log_level> ]\n"
        "     mpmctl dump\n"
        "     mpmctl ut ( --test { mpm | mpm_vs_bpm | <test_nbr> }  )\n"
        "\n"
        );

    return;
} /* Usage */

/*
 *------------------------------------------------------------------------------
 * Function Name: GetArgType
 * Description  : Determines if the specified command line argument is a
 *                command, option or option parameter.
 * Returns      : ARG_TYPE_COMMAND, ARG_TYPE_OPTION, ARG_TYPE_PARAMETER
 *------------------------------------------------------------------------------
 */
int GetArgType(char *pszArg, PCOMMAND_INFO pCmds, char **ppszOptions)
{
    int nArgType = ARG_TYPE_PARAMETER;

    if ( ppszOptions )  /* See if the argument is a option. */
    {
        do
        {
            if ( !strcmp( pszArg, *ppszOptions ) )
            {
                nArgType = ARG_TYPE_OPTION;
                break;
            }
        } while ( *++ppszOptions );
    }

    /* Next, see if the argument is an command. */
    if ( nArgType == ARG_TYPE_PARAMETER )
    {
        while ( pCmds->szCmdName[0] != '\0' )
        {
            if ( !strcmp( pszArg, pCmds->szCmdName ) )
            {
                nArgType = ARG_TYPE_COMMAND;
                break;
            }
            pCmds++;
        }
    }

    return nArgType;    /* Otherwise, assume that it is a parameter. */
} /* GetArgType */

/*
 *------------------------------------------------------------------------------
 * Function Name: GetCommand
 * Description  : Returns the COMMAND_INFO structure for the specified
 *                command name.
 * Returns      : COMMAND_INFOR structure pointer
 *------------------------------------------------------------------------------
 */
PCOMMAND_INFO GetCommand(char *pszArg, PCOMMAND_INFO pCmds)
{
    PCOMMAND_INFO pCmd = NULL;

    while ( pCmds->szCmdName[0] != '\0' )
    {
        if ( !strcmp( pszArg, pCmds->szCmdName ) )
        {
            pCmd = pCmds;
            break;
        }
        pCmds++;
    }

    return pCmd;
} /* GetCommand */


/*
 *------------------------------------------------------------------------------
 * Function Name: ProcessCommand
 * Description  : Gets the options and option paramters for a command and
 *                calls the command handler function to process the command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int ProcessCommand(PCOMMAND_INFO pCmd, int argc, char **argv,
                   PCOMMAND_INFO pCmds, int *pnArgNext)
{
    int nRet = MPM_SUCCESS, nNumOptInfo = 0, nArgType = 0;
    OPTION_INFO OptInfo[MAX_OPTS], *pCurrOpt = NULL;

    memset( OptInfo, 0x00, sizeof(OptInfo) );
    *pnArgNext = 0;

    do
    {
        if ( argc == 0 ) break;

        nArgType = GetArgType( *argv, pCmds, pCmd->pszOptionNames );
        switch ( nArgType )
        {
            case ARG_TYPE_OPTION:
                if ( nNumOptInfo < MAX_OPTS )
                {
                    pCurrOpt = &OptInfo[nNumOptInfo++];
                    pCurrOpt->pOptName = *argv;
                }
                else
                {
                    nRet = MPM_INVALID_NUMBER_OF_OPTIONS;
                    mpm_ctl_error("%s: too many options\n", g_PgmName );
                }
                (*pnArgNext)++;
                break;

            case ARG_TYPE_PARAMETER:
                if ( pCurrOpt && pCurrOpt->nNumParms < MAX_PARMS )
                    pCurrOpt->pParms[pCurrOpt->nNumParms++] = *argv;
                else
                {
                    if ( pCurrOpt )
                    {
                        nRet = MPM_INVALID_OPTION;
                        mpm_ctl_error("%s: invalid option\n", g_PgmName );
                    }
                    else
                    {
                        nRet = MPM_INVALID_NUMBER_OF_OPTIONS;
                        mpm_ctl_error("%s: too many options\n", g_PgmName );
                    }
                }
                (*pnArgNext)++;
                break;

            case ARG_TYPE_COMMAND:
                /* The current command is done. */
                break;
        } /* switch ( nArgType ) */

        argc--, argv++;

    } while ( (nRet == MPM_SUCCESS) && (nArgType!=ARG_TYPE_COMMAND) );

    if ( nRet == MPM_SUCCESS )
        nRet = (*pCmd->pfnCmdHandler)( OptInfo, nNumOptInfo );

    return nRet;
} /* ProcessCommand */

/*
 *------------------------------------------------------------------------------
 * Function Name: main
 * Description  : Main program function.
 * Returns      : 0 - success, non-0 - error.
 *------------------------------------------------------------------------------
 */
#ifdef BUILD_STATIC
int mpmctl_main(int argc, char **argv)
#else
    int main(int argc, char **argv)
#endif
{
    int nExitCode = 0;
    PCOMMAND_INFO pCmd;
    /* Save the name that started this program into a global variable. */
    snprintf( g_PgmName, sizeof(g_PgmName), "%s", *argv );
    if ( argc == 1 )
    {
        mpm_help( );
        exit( nExitCode );
    }
    argc--, argv++;
    while ( argc && nExitCode == 0 )
    {
        if ( GetArgType( *argv, g_Cmds, NULL ) == ARG_TYPE_COMMAND )
        {
            int argnext = 0;
            pCmd = GetCommand( *argv, g_Cmds );
            argc--; argv++;
            nExitCode = ProcessCommand( pCmd, argc, argv, g_Cmds, &argnext );
            argc -= argnext;
            argv += argnext;
        }
        else
        {
            nExitCode = MPM_INVALID_COMMAND;
            mpm_ctl_error("%s: invalid command\n", g_PgmName );
        }
    }
    exit( nExitCode );
}
