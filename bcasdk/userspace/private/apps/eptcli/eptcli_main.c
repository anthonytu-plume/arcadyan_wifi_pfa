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
*      EPTAPP CLI main entry/loop functions.
*
*****************************************************************************/


/* ---- Include Files ----------------------------------------------------- */
#include "framework_cli.h"
#include "ept_ipc.h"
#include "eptcli_cmds.h"


/* ---- Private Constants and Types --------------------------------------- */

typedef enum
{
    CLIRET_CMD_EXEC_OK      =  0,
    CLIRET_INVALID_CMD      = -1,
    CLIRET_INVALID_OPTION   = -2,
    CLIRET_INVALID_PARAM    = -3,
    CLIRET_INVALID_OPTNUM   = -4,
    CLIRET_CMD_EXEC_ERROR   = -5
} EptCliRet;

/* ---- Macro API definitions --------------------------------------------- */

/* ---- Private Function Prototypes --------------------------------------- */

static EptCliRet eptcli_main(void);
static EptCliRet eptcli_shellHandler( void );


/* ---- Private Variables ------------------------------------------------- */

static char *pgmName = "eptcli";

/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  eptcli_shellHandler
*  PURPOSE:   Handler for EPTCLI shell.
*  PARAMETERS:
*      optP - pointer to option array.
*      optNum - number of options.
*  RETURNS:
*      EptCliRet.
*  NOTES:
*      None.
*****************************************************************************/
static EptCliRet eptcli_shellHandler( void )
{
    EptCliRet ret = CLIRET_CMD_EXEC_OK;

    frameworkCli_setPrompt(pgmName);

    eptCli_registerCmds();

    ret = eptcli_main();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  eptcli_main
*  PURPOSE:   The main loop of EPTAPP CLI.
*  PARAMETERS:
*      None.
*  RETURNS:
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
static EptCliRet eptcli_main(void)
{
    printf("\n\nEntering EPTAPP CLI:\n");

    while (frameworkCli_keepLooping())
    {
        frameworkCli_processCliInput();
    }

    return CLIRET_CMD_EXEC_OK;
}

/*****************************************************************************
*  FUNCTION:  main
*  PURPOSE:   EPTAPP CLI process main entry function.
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
    eptIpc_clientInit();

    eptcli_shellHandler();

    eptIpc_clientShutdown();

    return 0;
}
