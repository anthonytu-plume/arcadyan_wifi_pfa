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

/***************************************************************************
 * File Name  : maclimit_cmds.c
 * Description: Linux command line utility that controls the Broadcom
 *              Mac Limit feature.
 ***************************************************************************/

#include <maclimit_api.h>
#include "maclimit.h"

void Usage(void);

int  macLmtEnableHandler(POPTION_INFO pOptions, int nNumOptions);
int  macLmtDisableHandler(POPTION_INFO pOptions, int nNumOptions);
int  macLmtClrHandler(POPTION_INFO pOptions, int nNumOptions);
int  macLmtSetHandler(POPTION_INFO pOptions, int nNumOptions);
int  macLmtDumpHandler(POPTION_INFO pOptions, int nNumOptions);

char g_PgmName[PGM_NAME_LEN] = {0};

/*** File Scoped Globals. ***/
COMMAND_INFO g_Cmds[] =
{
    {"dump",        {"--if"}, macLmtDumpHandler},
    {"clr",         {"--if"}, macLmtClrHandler},
    {"enable",      {"--if"}, macLmtEnableHandler},
    {"disable",     {"--if"}, macLmtDisableHandler},
    {"set",         {"--if", "--learning_max", "--learning_min","--max_zero_drop"}, macLmtSetHandler},
};

/*
 *------------------------------------------------------------------------------
 * Function Name: Usage
 * Description  : Displays the fc usage
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
void Usage(void)
{
    printf(
        "Mac Limit Control Utility:\n\n"
        "::: Usage:\n\n"

        "       maclimit set < --if <ifname> >\n"
        "                    [ --learning_max <num>]\n"
        "                    [ --max_zero_drop <num>]\n"
        "                  | [ --learning_min <num>]\n"
        "       maclimit dump \n"
        "              [ --if <ifname> ]\n"
        "       maclimit enable \n"
        "              [ --if <ifname> ]\n"
        "       maclimit disable \n"
        "              [ --if <ifname> ]\n"
        "       maclimit clr \n"
        "              [ --if <ifname> ]\n\n"
        "::: Input Parameters Description:\n"
        "  enable             : MAC limit feature enabled (1) or disabled (0)\n"
        "  learning_max       : Maximum allowed dynamic MAC addresses (0 means unlimited unless max_zero_drop=1)\n"
        "  max_zero_drop      : Drop packets if learning max is 0 (1=drop, 0=forward)\n"
        "  learning_min       : Minimum guaranteed MAC addresses for this device\n\n"
        "::: Output Only Parameters Description:\n"
        "  reserved           : Reserved MAC addresses for lower devices\n"
        "  learning count     : Current number of dynamic MAC addresses learned\n"
        "  drop packets count : Number of packets dropped due to MAC limit\n"
       );

    return;
} /* Usage */

/*
 *------------------------------------------------------------------------------
 * Function Name: macLmtSetHandler
 * Description  : Processes mac limit set command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int macLmtSetHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = 0;
    int optNumOffset = nNumOptions;
    char * ifname = NULL;
    int max = -1, max_zero_drop = -1;

    if (nNumOptions < 2)
    {
        fprintf(stderr, "%s: Incorrect options specified\n", g_PgmName);
        return MAC_LIMIT_INVALID_OPTION;
    }
    
    while (optNumOffset)
    {
        if (!strcmp(pOptions->pOptName, "--if"))
        {
            if (pOptions->nNumParms != 1)
                return MAC_LIMIT_INVALID_OPTION;

            ifname = pOptions->pParms[0];
        }
        else if (!strcmp(pOptions->pOptName, "--learning_max"))
        {
            if (pOptions->nNumParms != 1)
                return MAC_LIMIT_INVALID_OPTION;
            
            max = atoi(pOptions->pParms[0]);
            if (nNumOptions == 2)
                nRet = mac_limit_set_max(ifname, max, MAX_ZERO_UNLIMIT);
            else if (max_zero_drop != -1)
                nRet = mac_limit_set_max(ifname, max, max_zero_drop);
           
            if(nRet)
                fprintf(stderr, "%s: failed to configure mac limit max value\n", g_PgmName);
        }
        else if (!strcmp(pOptions->pOptName, "--max_zero_drop"))
        {
            if (pOptions->nNumParms != 1 || nNumOptions == 2)
                return MAC_LIMIT_INVALID_OPTION;

            max_zero_drop = atoi(pOptions->pParms[0]);
            if (max != -1)
                nRet = mac_limit_set_max(ifname, max, max_zero_drop);
            
            if(nRet)
                fprintf(stderr, "%s: failed to configure mac limit max_zero_drop value\n", g_PgmName);
        }
        else if (!strcmp(pOptions->pOptName, "--learning_min"))
        {
            int min;
            if (pOptions->nNumParms != 1)
                return MAC_LIMIT_INVALID_OPTION;

            min = atoi(pOptions->pParms[0]);
            if (min > -1)
                nRet = mac_limit_set_min(ifname, min);

            if(nRet)
                fprintf(stderr, "%s: failed to configure mac limit min value\n", g_PgmName);
        }
        else
        {
                fprintf(stderr, "%s: invalid option [%s]\n",
                         g_PgmName, pOptions->pOptName);
                return MAC_LIMIT_INVALID_OPTION;
        }
        optNumOffset--;
        pOptions++;
    }

    if (nRet)
        fprintf(stderr, "%s: %s failed to set mac limit value\n", g_PgmName, ifname);

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: macLmtEnableHandler
 * Description  : MAC limit processing enable command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int macLmtEnableHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = 0;
    char * ifname = NULL;

    if (nNumOptions == 0)
    {
        nRet = mac_limit_enable(NULL);   // enable mac limit processing globally
        if (nRet)
        {
                fprintf(stderr, "%s: failed to skip mac limit\n", g_PgmName);
        }
    }
    else if (!strcmp(pOptions->pOptName, "--if"))
    {
        if (pOptions->nNumParms != 1)
        {
            fprintf(stderr, "%s: must specify dev name\n", g_PgmName);
            return MAC_LIMIT_INVALID_OPTION;
        }

        ifname = pOptions->pParms[0];
        nRet = mac_limit_enable(ifname);
        if (nRet)
        {
            fprintf(stderr, "%s: failed to skip mac limit for dev %s\n", 
                     g_PgmName, ifname);
        }
    }
    else
    {
        fprintf(stderr, "%s: invalid option [%s]\n",
                     g_PgmName, pOptions->pOptName);
        return MAC_LIMIT_INVALID_OPTION;
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: macLmtDisableHandler
 * Description  : MAC limit processing disable command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int macLmtDisableHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = 0;
    char * ifname = NULL;

    if (nNumOptions == 0)
    {
        mac_limit_disable(NULL);   // disable mac limit process globally
    }
    else if (!strcmp(pOptions->pOptName, "--if"))
    {
        if (pOptions->nNumParms != 1)
        {
            fprintf(stderr, "%s: must specify dev name\n", g_PgmName);
            return MAC_LIMIT_INVALID_OPTION;
        }

        ifname = pOptions->pParms[0];
        nRet = mac_limit_disable(ifname);
        if (nRet)
        {
            fprintf(stderr, "%s: failed to skip mac limit for dev %s\n", 
                     g_PgmName, ifname);
        }
    }
    else
    {
        fprintf(stderr, "%s: invalid option [%s]\n",
                     g_PgmName, pOptions->pOptName);
        return MAC_LIMIT_INVALID_OPTION;
    }

    return nRet;
}


/*
 *------------------------------------------------------------------------------
 * Function Name: macLmtClrHandler
 * Description  : Processes the flow cache config command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int macLmtClrHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = 0;
    char * ifname = NULL;

    if (nNumOptions == 0)
    {
        fprintf(stderr, "%s: Too few options specified\n", g_PgmName);
        return MAC_LIMIT_INVALID_OPTION;
    }
    else if (!strcmp(pOptions->pOptName, "--if"))
    {
        if (pOptions->nNumParms != 1)
        {
            fprintf(stderr, "%s: must specify dev name\n", g_PgmName);
            return MAC_LIMIT_INVALID_OPTION;
        }

        ifname = pOptions->pParms[0];
        nRet = mac_limit_clr(ifname);
        if (nRet)
        {
            fprintf(stderr, "%s: failed to clr mac limit from dev %s\n", 
                     g_PgmName, ifname);
        }
    }
    else
    {
        fprintf(stderr, "%s: invalid option [%s]\n",
                     g_PgmName, pOptions->pOptName);
        return MAC_LIMIT_INVALID_OPTION;
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: macLmtDumpHandler
 * Description  : Processes mac limit dump command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int macLmtDumpHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = 0;
    char * ifname = NULL;
    struct mac_limit mac_limit;

    if (nNumOptions == 0)
    {
        fprintf(stderr, "%s: Too few options specified\n", g_PgmName);
        return MAC_LIMIT_INVALID_OPTION;
    }
    else if (!strcmp(pOptions->pOptName, "--if"))
    {
        if (pOptions->nNumParms != 1)
        {
            fprintf(stderr, "%s: must specify dev name\n", g_PgmName);
            return MAC_LIMIT_INVALID_OPTION;
        }
        ifname = pOptions->pParms[0];
        nRet = mac_limit_get(ifname, &mac_limit);
        if (nRet)
        {
            fprintf(stderr, "%s: failed to get mac limit from dev %s\n", 
                     g_PgmName, pOptions->pParms[0]);
        }        else
        {
            printf("\ndev %s: enable %d, learning max %d, max_zero_drop %d, learning min %d, reserved %d,"
                   " learning count %d, drop packets count %d\n",
                   ifname, mac_limit.enable, mac_limit.learning_max, mac_limit.max_zero_drop,
                   mac_limit.learning_min, mac_limit.reserve, mac_limit.learning_count,
                   mac_limit.drop_count);
        }
    }
    else
    {
        fprintf(stderr, "%s: invalid option [%s]\n",
                     g_PgmName, pOptions->pOptName);
        return MAC_LIMIT_INVALID_OPTION;
    }

    return nRet;
}
