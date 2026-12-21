/***********************************************************************
 *
 *  Copyright (c) 2017  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:standard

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

#include "archer_api.h"

#define ARCHER_SUCCESS                          0
#define ARCHER_ERROR                            -1

/* Limit values */
#define CMD_NAME_LEN                            16
#define MAX_OPTS                                64
#define MAX_PARMS                               16

/* Argument type values. */
#define ARG_TYPE_COMMAND                        1
#define ARG_TYPE_OPTION                         2
#define ARG_TYPE_PARAMETER                      3

/* Return codes. */
#define ARCHER_GENERAL_ERROR                    100
#define ARCHER_NOT_FOUND                        101
#define ARCHER_ALLOC_ERROR                      102
#define ARCHER_INVALID_COMMAND                  103

#define ARCHER_INVALID_OPTION                   104
#define ARCHER_INVALID_PARAMETER                105
#define ARCHER_INVALID_NUMBER_OF_OPTIONS        106
#define ARCHER_INVALID_NUMBER_OF_PARAMETERS     107

/*** Typedefs. ***/

typedef struct
{
    char    * pOptName;
    char    * pParms[MAX_PARMS];
    int     nNumParms;
} OPTION_INFO, *POPTION_INFO;

typedef int (*FN_COMMAND_HANDLER) (POPTION_INFO pOptions, int nNumOptions);

typedef struct
{
    char    szCmdName[CMD_NAME_LEN];
    char    *pszOptionNames[MAX_OPTS];
    FN_COMMAND_HANDLER pfnCmdHandler;
} COMMAND_INFO, *PCOMMAND_INFO;

//#define CC_ARCHER_API_DEBUG

static char g_PgmName[128];

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_status_handler
 * Description  : Processes the archer status command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_status_handler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = archer_cmd_send( ARCHER_IOC_STATUS, 0 );

    if ( nRet != ARCHER_SUCCESS )
    {
        fprintf( stderr, "%s: failed to dump ARCHER status\n", g_PgmName );
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_flow_dump_handler
 * Description  : Processes the ARCHER flow dump command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_flow_dump_handler(POPTION_INFO pOptions, int nNumOptions, archer_ioctl_cmd_t cmd)
{
    int max_flows = 8;
    int nRet;

    if ( nNumOptions == 1 )
    {
        if ( !strcmp( pOptions->pOptName, "--all" ) )
        {
            if ( pOptions->nNumParms != 0 )
            {
                fprintf( stderr, "%s: --all does not take a parameter\n", g_PgmName );
                return ARCHER_INVALID_OPTION;
            }

            max_flows = 0;
        }
        else if ( !strcmp( pOptions->pOptName, "--max" ) )
        {
            if ( pOptions->nNumParms != 1 )
            {
                fprintf( stderr, "%s: must specify max_flows\n", g_PgmName );
                return ARCHER_INVALID_OPTION;
            }

            max_flows = atoi( pOptions->pParms[0] );
            if(max_flows < 1)
            {
                fprintf( stderr, "%s: must specify max_flows >= 1\n", g_PgmName );
                return ARCHER_INVALID_OPTION;
            }
        }
        else
        {
            fprintf( stderr, "%s: Invalid option name\n", g_PgmName );
            return ARCHER_INVALID_OPTION;
        }
    }
    else if ( nNumOptions > 1 )
    {
        fprintf( stderr, "%s: Too many options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }

    nRet = archer_cmd_send( cmd, max_flows );

    if ( nRet != ARCHER_SUCCESS )
    {
        fprintf( stderr, "%s: failed to dump ARCHER flows\n", g_PgmName );
    }

    return nRet;
}

int archer_flows_handler(POPTION_INFO pOptions, int nNumOptions)
{
    return archer_flow_dump_handler(pOptions, nNumOptions, ARCHER_IOC_FLOWS);
}

int archer_ucast_l3_handler(POPTION_INFO pOptions, int nNumOptions)
{
    return archer_flow_dump_handler(pOptions, nNumOptions, ARCHER_IOC_UCAST_L3);
}

int archer_ucast_l2_handler(POPTION_INFO pOptions, int nNumOptions)
{
    return archer_flow_dump_handler(pOptions, nNumOptions, ARCHER_IOC_UCAST_L2);
}

int archer_mcast_handler(POPTION_INFO pOptions, int nNumOptions)
{
    return archer_flow_dump_handler(pOptions, nNumOptions, ARCHER_IOC_MCAST);
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_host_handler
 * Description  : Processes the ARCHER print command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_host_handler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = archer_cmd_send( ARCHER_IOC_HOST, 0 );

    if ( nRet != ARCHER_SUCCESS )
    {
        fprintf( stderr, "%s: failed to dump ARCHER host\n", g_PgmName );
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_stats_handler
 * Description  : Processes the archer stats command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_stats_handler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = archer_cmd_send( ARCHER_IOC_STATS, 0);

    if ( nRet != ARCHER_SUCCESS )
    {
        fprintf( stderr, "%s: failed to stats ARCHER\n", g_PgmName );
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_mode_handler
 * Description  : Processes the ARCHER mode command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_mode_handler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet;

    if ( nNumOptions == 0 )
    {
        fprintf( stderr, "%s: No options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( nNumOptions > 1 )
    {
        fprintf( stderr, "%s: Too many options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( !strcmp( pOptions->pOptName, "--l3" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }

        nRet = archer_cmd_send( ARCHER_IOC_MODE, ARCHER_MODE_L3 );
    }
    else if ( !strcmp( pOptions->pOptName, "--l2+l3" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }

        nRet = archer_cmd_send( ARCHER_IOC_MODE, ARCHER_MODE_L2_L3 );
    }
    else
    {
        fprintf( stderr, "%s: invalid option [%s]\n", g_PgmName, pOptions->pOptName );
        return ARCHER_INVALID_OPTION;
    }

    if ( nRet != ARCHER_SUCCESS )
    {
        fprintf( stderr, "%s: failed to set ARCHER mode\n", g_PgmName );
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_mpdcfg_handler
 * Description  : Processes the ARCHER MPD config command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_mpdcfg_handler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet;

    if ( nNumOptions == 0 )
    {
        fprintf( stderr, "%s: No options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( nNumOptions > 1 )
    {
        fprintf( stderr, "%s: Too many options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( !strcmp( pOptions->pOptName, "--int" ) )
    {
        archer_mpd_cfg_t mpd_cfg;

        memcpy( mpd_cfg.intf_name, pOptions->pParms[0], 16 );

        if ( pOptions->nNumParms > 1 )
        {
            int i;
            char tmp[2];
            unsigned char v8;

            mpd_cfg.mode = ARCHER_MPD_ADDR_SPEC;
            // extract the specified mac address
            for (i=0; i < 6; i++)
            {
                tmp[0] = pOptions->pParms[1][i*3];
                tmp[1] = pOptions->pParms[1][i*3 + 1];

                v8 = strtol(tmp, NULL, 16);

                mpd_cfg.mac_addr[i] = v8;
            }
        }
        else
        {
            mpd_cfg.mode = ARCHER_MPD_INTF;
        }
        nRet = archer_cmd_send( ARCHER_IOC_MPDCFG, (unsigned long)&mpd_cfg);
    }
    else
    {
        fprintf( stderr, "%s: invalid option [%s]\n", g_PgmName, pOptions->pOptName );
        return ARCHER_INVALID_OPTION;
    }

    if ( nRet != ARCHER_SUCCESS )
    {
        fprintf( stderr, "%s: failed to set ARCHER MPD config\n", g_PgmName );
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_wol_handler
 * Description  : Processes the ARCHER WOL enter command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_wol_handler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = ARCHER_INVALID_OPTION;

    if ( nNumOptions == 1 )
    {
        if (!strcmp( pOptions->pOptName, "--int" ))
        {
            if (pOptions->nNumParms != 1)
            {
                fprintf( stderr, "%s must specify the debug parameter\n", g_PgmName );
            }
            else
            {
                char intf_name[16];;

                memcpy( intf_name, pOptions->pParms[0], 16 );

                nRet = archer_cmd_send (ARCHER_IOC_WOL, (unsigned long)intf_name);
            }
        }
    }
    else
    {
        fprintf( stderr, "%s failed to enter wol mode\n", g_PgmName );
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_dpi_handler
 * Description  : Processes the ARCHER dpi command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_dpi_handler(POPTION_INFO pOptions, int nNumOptions)
{
    if ( nNumOptions == 0 )
    {
        fprintf( stderr, "%s: No options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( nNumOptions > 1 )
    {
        fprintf( stderr, "%s: Too many options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( !strcmp( pOptions->pOptName, "--enable" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }

        return archer_dpi_mode_set(ARCHER_DPI_MODE_ENABLE);
    }
    else if ( !strcmp( pOptions->pOptName, "--sq" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }

        return archer_dpi_mode_set(ARCHER_DPI_MODE_SERVICE_QUEUE);
    }
    else if ( !strcmp( pOptions->pOptName, "--disable" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }

        return archer_dpi_mode_set(ARCHER_DPI_MODE_DISABLE);
    }
    else if ( !strcmp( pOptions->pOptName, "--stats" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }

        return archer_dpi_stats();
    }
    else
    {
        fprintf( stderr, "%s: invalid option [%s]\n", g_PgmName, pOptions->pOptName );
        return ARCHER_INVALID_OPTION;
    }
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_sq_handler
 * Description  : Processes the ARCHER DPI SQ command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_sq_handler(POPTION_INFO pOptions, int nNumOptions)
{
    if ( nNumOptions == 0 )
    {
        fprintf( stderr, "%s: No options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( nNumOptions > 1 )
    {
        fprintf( stderr, "%s: Too many options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( !strcmp( pOptions->pOptName, "stats" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }

        return archer_dpi_stats();
    }
    else if ( !strcmp( pOptions->pOptName, "qmap-get" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }

        return archer_dpi_sq_queue_map_dump();
    }
    else if ( !strcmp( pOptions->pOptName, "qmap-set" ) )
    {
        int paramIndex = 0;
        int queue_index = -1;
        int group_index = 0;
        int group_queue_index = 0;

        if ( pOptions->nNumParms != 6 )
        {
            fprintf( stderr, "%s: queue-set expects 6 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--qid"))
            {
                queue_index = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--grpid"))
            {
                group_index = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--grp_qid"))
            {
                group_queue_index = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for queue-set [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        return archer_dpi_sq_queue_map(queue_index, group_index, group_queue_index);
    }
    else if ( !strcmp( pOptions->pOptName, "queue-set" ) )
    {
        int paramIndex = 0;
        int queue_index = -1;
        int min_kbps = -1;
        int max_kbps = -1;
        int is_2rate = 0;

#if defined(HW_SVQ_SHAPER)
        if ( (pOptions->nNumParms != 6) && (pOptions->nNumParms != 7) )
        {
            fprintf( stderr, "%s: queue-set expects 6 or 7 parameters (%d)\n",
#else
        if (pOptions->nNumParms != 6)
        {
            fprintf( stderr, "%s: queue-set expects 6 parameters (%d)\n",
#endif
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--qid"))
            {
                queue_index = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--min_kbps"))
            {
                min_kbps = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--max_kbps"))
            {
                max_kbps = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
#if defined(HW_SVQ_SHAPER)
            else if (!strcmp(pOptions->pParms[paramIndex], "--2rate"))
            {
                is_2rate = 1;
                ++paramIndex;
            }
#endif
            else
            {
                fprintf( stderr, "%s: invalid parameter for queue-set [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        if (is_2rate)
            queue_index |= QUEUE_IS_2RATE;
        return archer_dpi_sq_queue_set(queue_index, min_kbps, max_kbps);
    }
    else if ( !strcmp( pOptions->pOptName, "queue-get" ) )
    {
        int paramIndex = 0;
        int queue_index = -1;
        int min_kbps;
        int max_kbps;
        int ret;

        if ( pOptions->nNumParms != 2 )
        {
            fprintf( stderr, "%s: queue-get expects 2 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--qid"))
            {
                queue_index = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for queue-get [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        ret = archer_dpi_sq_queue_get(queue_index, &min_kbps, &max_kbps);
        if(!ret)
        {
#if defined(HW_SVQ_SHAPER)
            fprintf(stderr, "Archer SQ: queue_index %u, min_kbps %d, max_kbps %d %s\n",
                    queue_index, min_kbps, max_kbps&(~1) , (max_kbps&1) ? "2rate":"");
#else
            fprintf(stderr, "Archer SQ: queue_index %u, min_kbps %d, max_kbps %d\n",
                    queue_index, min_kbps, max_kbps);
#endif
        }

        return ret;
    }
    else if ( !strcmp( pOptions->pOptName, "queue-stats" ) )
    {
        int paramIndex = 0;
        int queue_index = -1;
        uint32_t txPackets;
        uint32_t txBytes;
        uint32_t droppedPackets;
        uint32_t droppedBytes;
        int ret;

        if ( pOptions->nNumParms != 2 )
        {
            fprintf( stderr, "%s: queue-stats expects 2 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--qid"))
            {
                queue_index = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for queue-stats [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }
        ret = archer_dpi_sq_queue_stats_get(queue_index, &txPackets, &txBytes,
                                            &droppedPackets, &droppedBytes);
        if(!ret)
        {
            fprintf(stderr, "SVQ[%d] Packets %u, Bytes %u, Discards %u\n",
                    queue_index, txPackets, txBytes, droppedPackets);
        }

        return ret;
    }
    else if ( !strcmp( pOptions->pOptName, "group-enable" ) )
    {
        int paramIndex = 0;
        int group_index = 0;

        if ( pOptions->nNumParms != 2 )
        {
            fprintf( stderr, "%s: group-enable expects 2 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--grpid"))
            {
                group_index = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for group-enable [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        return archer_dpi_sq_group_enable(group_index);
    }
    else if ( !strcmp( pOptions->pOptName, "group-set" ) )
    {
        int paramIndex = 0;
        int group_index = 0;
        int kbps = -1;

        if ( pOptions->nNumParms != 4 )
        {
            fprintf( stderr, "%s: group-set expects 4 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--grpid"))
            {
                group_index = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--kbps"))
            {
                kbps = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for group-set [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        return archer_dpi_sq_group_set(group_index, kbps);
    }
    else if ( !strcmp( pOptions->pOptName, "group-get" ) )
    {
        int paramIndex = 0;
        int group_index = 0;
        int kbps;
        int ret;

        if ( pOptions->nNumParms != 2 )
        {
            fprintf( stderr, "%s: group-get expects 2 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--grpid"))
            {
                group_index = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for group-get [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        ret = archer_dpi_sq_group_get(group_index, &kbps);
        if(!ret)
        {
            fprintf(stderr, "Archer SQ: grpid %d, kbps %d\n", group_index, kbps);
        }

        return ret;
    }
    else if ( !strcmp( pOptions->pOptName, "arbiter-set" ) )
    {
        int paramIndex = 0;
        int group_index = 0;
        archer_sq_arbiter_t arbiter = ARCHER_SQ_ARBITER_MAX;

        if ( pOptions->nNumParms != 3 )
        {
            fprintf( stderr, "%s: arbiter-set expects 3 parameter (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--grpid"))
            {
                group_index = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--sp"))
            {
                arbiter = ARCHER_SQ_ARBITER_SP;
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--rr"))
            {
                arbiter = ARCHER_SQ_ARBITER_RR;
                ++paramIndex;
            }
#if defined(HW_SVQ_SHAPER)
            else if (!strcmp(pOptions->pParms[paramIndex], "--wrr"))
            {
                arbiter = ARCHER_SQ_ARBITER_WRR;
                ++paramIndex;
            }
#endif
            else
            {
                fprintf( stderr, "%s: invalid parameter for arbiter-set [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        return archer_dpi_sq_arbiter_set(group_index, arbiter);
    }
    else if ( !strcmp( pOptions->pOptName, "arbiter-get" ) )
    {
        int paramIndex = 0;
        int group_index = 0;
        archer_sq_arbiter_t arbiter;
        int ret;

        if ( pOptions->nNumParms != 2 )
        {
            fprintf( stderr, "%s: arbiter-get expects 2 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--grpid"))
            {
                group_index = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for arbiter-get [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        ret = archer_dpi_sq_arbiter_get(group_index, &arbiter);
        if(!ret)
        {
            char *arbiter_name;

            switch(arbiter)
            {
                case ARCHER_SQ_ARBITER_SP:
                    arbiter_name = "SP";
                    break;

                case ARCHER_SQ_ARBITER_RR:
                    arbiter_name = "RR";
                    break;

#if defined(HW_SVQ_SHAPER)
                case ARCHER_SQ_ARBITER_WRR:
                    arbiter_name = "WRR";
                    break;
#endif

                default:
                    arbiter_name = NULL;
            }

            fprintf(stderr, "Archer SQ: arbiter %s\n", arbiter_name);
        }

        return ret;
    }
    else
    {
        fprintf( stderr, "%s: invalid option [%s]\n", g_PgmName, pOptions->pOptName );
        return ARCHER_INVALID_OPTION;
    }
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_sysport_tm_handler
 * Description  : Processes the ARCHER SYSPORT TM command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_sysport_tm_handler(POPTION_INFO pOptions, int nNumOptions)
{
    if ( nNumOptions == 0 )
    {
        fprintf( stderr, "%s: No options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( nNumOptions > 1 )
    {
        fprintf( stderr, "%s: Too many options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( !strcmp( pOptions->pOptName, "enable" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }

        return archer_sysport_tm_enable();
    }
    else if ( !strcmp( pOptions->pOptName, "disable" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }

        return archer_sysport_tm_disable();
    }
    else if ( !strcmp( pOptions->pOptName, "stats" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }

        return archer_sysport_tm_stats();
    }
    else if ( !strcmp( pOptions->pOptName, "queue-set" ) )
    {
        int paramIndex = 0;
        const char *if_name = NULL;
        int queue_index = -1;
        int min_kbps = -1;
        int min_mbs = -1;
        int max_kbps = -1;
        int max_mbs = -1;

#if defined(HW_TXQ_SHAPER)
        if ( pOptions->nNumParms != 8 )
        {
            fprintf( stderr, "%s: queue-set expects 8 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }
#else
        if ( pOptions->nNumParms != 12 )
        {
            fprintf( stderr, "%s: queue-set expects 12 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }
#endif

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--if"))
            {
                if_name = pOptions->pParms[++paramIndex];
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--qid"))
            {
                queue_index = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--min_kbps"))
            {
                min_kbps = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--min_mbs"))
            {
                min_mbs = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--max_kbps"))
            {
                max_kbps = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--max_mbs"))
            {
                max_mbs = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for sysport_tm queue-set [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        /* fprintf(stderr, "sysport_tm queue-set: if_name %s, queue_index %u, " */
        /*         "min_kbps %u, min_mbs %u, max_kbps %u, max_mbs %u\n", */
        /*         if_name, queue_index, min_kbps, min_mbs, max_kbps, max_mbs); */

        return archer_sysport_tm_queue_set(if_name, queue_index,
                                           min_kbps, min_mbs,
                                           max_kbps, max_mbs);
    }
    else if ( !strcmp( pOptions->pOptName, "queue-get" ) )
    {
        int paramIndex = 0;
        const char *if_name = NULL;
        int queue_index = -1;
        int min_kbps;
        int min_mbs;
        int max_kbps;
        int max_mbs;
        int ret;

        if ( pOptions->nNumParms != 4 )
        {
            fprintf( stderr, "%s: queue-get expects 4 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--if"))
            {
                if_name = pOptions->pParms[++paramIndex];
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--qid"))
            {
                queue_index = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for sysport_tm queue-get [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        ret = archer_sysport_tm_queue_get(if_name, queue_index,
                                          &min_kbps, &min_mbs,
                                          &max_kbps, &max_mbs);
        if(!ret)
        {
#if defined(HW_TXQ_SHAPER)
            fprintf(stderr, "sysport_tm queue-get: if_name %s, queue_index %u, "
                    "min_kbps %d, max_kbps %d\n",
                    if_name, queue_index, min_kbps, max_kbps);
#else
            fprintf(stderr, "sysport_tm queue-get: if_name %s, queue_index %u, "
                    "min_kbps %d, min_mbs %d, max_kbps %d, max_mbs %d\n",
                    if_name, queue_index, min_kbps, min_mbs, max_kbps, max_mbs);
#endif
        }

        return ret;
    }
    else if ( !strcmp( pOptions->pOptName, "port-set" ) )
    {
        int paramIndex = 0;
        const char *if_name = NULL;
        int kbps = -1;
        int mbs = -1;

#if defined(HW_TXQ_SHAPER)
        if ( pOptions->nNumParms != 4 )
        {
            fprintf( stderr, "%s: port-set expects 4 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }
#else
        if ( pOptions->nNumParms != 6 )
        {
            fprintf( stderr, "%s: port-set expects 6 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }
#endif

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--if"))
            {
                if_name = pOptions->pParms[++paramIndex];
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--kbps"))
            {
                kbps = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--mbs"))
            {
                mbs = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for sysport_tm port-set [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        return archer_sysport_tm_port_set(if_name, kbps, mbs);
    }
    else if ( !strcmp( pOptions->pOptName, "port-get" ) )
    {
        int paramIndex = 0;
        const char *if_name = NULL;
        int kbps;
        int mbs;
        int ret;

        if ( pOptions->nNumParms != 2 )
        {
            fprintf( stderr, "%s: port-get expects 2 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--if"))
            {
                if_name = pOptions->pParms[++paramIndex];
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for sysport_tm port-get [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        ret = archer_sysport_tm_port_get(if_name, &kbps, &mbs);
        if(!ret)
        {
#if defined(HW_TXQ_SHAPER)
            fprintf(stderr, "sysport_tm port-get: if_name %s, kbps %d\n",
                    if_name, kbps);
#else
            fprintf(stderr, "sysport_tm port-get: if_name %s, kbps %d, mbs %d\n",
                    if_name, kbps, mbs);
#endif
        }

        return ret;
    }
    else if ( !strcmp( pOptions->pOptName, "arbiter-set" ) )
    {
#if defined(HW_TXQ_SHAPER)
        int paramIndex = 0;
        const char *if_name = NULL;
        sysport_hw_tm_arbiter_t arbiter = SYSPORT_HW_TM_ARBITER_MAX;

        if ( pOptions->nNumParms != 3 )
        {
            fprintf( stderr, "%s: arbiter-set expects 3 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--if"))
            {
                if_name = pOptions->pParms[++paramIndex];
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--sp"))
            {
                arbiter = SYSPORT_HW_TM_ARBITER_SP;
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--rr"))
            {
                arbiter = SYSPORT_HW_TM_ARBITER_RR;
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--wrr"))
            {
                arbiter = SYSPORT_HW_TM_ARBITER_WRR;
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--drr"))
            {
                arbiter = SYSPORT_HW_TM_ARBITER_DRR;
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for sysport_tm arbiter-set [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        return archer_sysport_hw_tm_port_arbiter_set(if_name, arbiter);
#else
        int paramIndex = 0;
        const char *if_name = NULL;
        sysport_tm_arbiter_t arbiter = SYSPORT_TM_ARBITER_MAX;

        if ( pOptions->nNumParms != 3 )
        {
            fprintf( stderr, "%s: arbiter-set expects 3 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--if"))
            {
                if_name = pOptions->pParms[++paramIndex];
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--sp"))
            {
                arbiter = SYSPORT_TM_ARBITER_SP;
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--wfq"))
            {
                arbiter = SYSPORT_TM_ARBITER_WFQ;
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for sysport_tm arbiter-set [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        return archer_sysport_tm_arbiter_set(if_name, arbiter);
#endif
    }
    else if ( !strcmp( pOptions->pOptName, "arbiter-get" ) )
    {
#if defined(HW_TXQ_SHAPER)
        int paramIndex = 0;
        const char *if_name = NULL;
        sysport_hw_tm_arbiter_t arbiter;
        int ret;

        if ( pOptions->nNumParms != 2 )
        {
            fprintf( stderr, "%s: arbiter-get expects 2 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--if"))
            {
                if_name = pOptions->pParms[++paramIndex];
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for sysport_tm arbiter-get [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        ret = archer_sysport_hw_tm_port_arbiter_get(if_name, &arbiter);
        if(!ret)
        {
            char *arbiter_name;

            switch(arbiter)
            {
                case SYSPORT_HW_TM_ARBITER_SP:
                    arbiter_name = "SP";
                    break;

                case SYSPORT_HW_TM_ARBITER_RR:
                    arbiter_name = "RR";
                    break;

                case SYSPORT_HW_TM_ARBITER_WRR:
                    arbiter_name = "WRR";
                    break;

                case SYSPORT_HW_TM_ARBITER_DRR:
                    arbiter_name = "DRR";
                    break;

                default:
                    arbiter_name = NULL;
            }

            fprintf(stderr, "sysport_tm arbiter-get: if_name %s, arbiter %s\n",
                    if_name, arbiter_name);
        }

        return ret;
#else
        int paramIndex = 0;
        const char *if_name = NULL;
        sysport_tm_arbiter_t arbiter;
        int ret;

        if ( pOptions->nNumParms != 2 )
        {
            fprintf( stderr, "%s: arbiter-get expects 2 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--if"))
            {
                if_name = pOptions->pParms[++paramIndex];
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for sysport_tm arbiter-get [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        ret = archer_sysport_tm_arbiter_get(if_name, &arbiter);
        if(!ret)
        {
            char *arbiter_name;

            switch(arbiter)
            {
                case SYSPORT_TM_ARBITER_SP:
                    arbiter_name = "SP";
                    break;

                case SYSPORT_TM_ARBITER_WFQ:
                    arbiter_name = "WFQ";
                    break;

                default:
                    arbiter_name = NULL;
            }

            fprintf(stderr, "sysport_tm arbiter-get: if_name %s, arbiter %s\n",
                    if_name, arbiter_name);
        }

        return ret;
#endif
    }
    else if ( !strcmp( pOptions->pOptName, "mode-set" ) )
    {
        int paramIndex = 0;
        const char *if_name = NULL;
        sysport_tm_mode_t mode = SYSPORT_TM_MODE_MAX;

        if ( pOptions->nNumParms != 3 )
        {
            fprintf( stderr, "%s: mode-set expects 3 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--if"))
            {
                if_name = pOptions->pParms[++paramIndex];
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--auto"))
            {
                mode = SYSPORT_TM_MODE_AUTO;
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--manual"))
            {
                mode = SYSPORT_TM_MODE_MANUAL;
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for sysport_tm mode-set [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        return archer_sysport_tm_mode_set(if_name, mode);
    }
    else if ( !strcmp( pOptions->pOptName, "mode-get" ) )
    {
        int paramIndex = 0;
        const char *if_name = NULL;
        sysport_tm_mode_t mode;
        int ret;

        if ( pOptions->nNumParms != 2 )
        {
            fprintf( stderr, "%s: mode-get expects 2 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--if"))
            {
                if_name = pOptions->pParms[++paramIndex];
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for sysport_tm mode-get [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        ret = archer_sysport_tm_mode_get(if_name, &mode);
        if(!ret)
        {
            char *mode_name;

            switch(mode)
            {
                case SYSPORT_TM_MODE_AUTO:
                    mode_name = "AUTO";
                    break;

                case SYSPORT_TM_MODE_MANUAL:
                    mode_name = "MANUAL";
                    break;

                default:
                    mode_name = NULL;
            }

            fprintf(stderr, "sysport_tm mode-get: if_name %s, mode %s\n",
                    if_name, mode_name);
        }

        return ret;
    }
#if defined(HW_TXQ_SHAPER)
    else if ( !strcmp( pOptions->pOptName, "credit-set" ) )
    {
        int paramIndex = 0;
        const char *if_name = NULL;
        int queue_index = -1;
        int credit = 0;

        if ( pOptions->nNumParms != 6 )
        {
            fprintf( stderr, "%s: credit-set expects 6 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--if"))
            {
                if_name = pOptions->pParms[++paramIndex];
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--qid"))
            {
                queue_index = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--credit"))
            {
                credit = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for sysport_tm credit-set [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        return archer_sysport_hw_tm_txq_credit_set(if_name, queue_index, credit);
    }
    else if ( !strcmp( pOptions->pOptName, "credit-get" ) )
    {
        int paramIndex = 0;
        const char *if_name = NULL;
        int queue_index = -1;
        int credit;
        int ret;

        if ( pOptions->nNumParms != 4 )
        {
            fprintf( stderr, "%s: credit-get expects 4 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--if"))
            {
                if_name = pOptions->pParms[++paramIndex];
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--qid"))
            {
                queue_index = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for sysport_tm credit-get [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        ret = archer_sysport_hw_tm_txq_credit_get(if_name, queue_index, &credit);
        if(!ret)
        {
            fprintf(stderr, "sysport_tm credit-get: if_name %s, queue_index %u, credit %d\n",
                    if_name, queue_index, credit);
        }

        return ret;
    }
    else if ( !strcmp( pOptions->pOptName, "size-set" ) )
    {
        int paramIndex = 0;
        int queue_index = -1;
        int log2 = 16, size;

        if ( pOptions->nNumParms != 4 )
        {
            fprintf( stderr, "%s: size-set expects 4 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }
        
        while (paramIndex < pOptions->nNumParms)
        {
           if (!strcmp(pOptions->pParms[paramIndex], "--qid"))
            {
                queue_index = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--size"))
            {
                size = atoi(pOptions->pParms[++paramIndex]);
                for (log2 = 1; log2 < 16; log2++)
                    if (size == 1<<log2)
                        break;
                ++paramIndex;
                
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for size-set [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        if (log2 == 16)
        {
            fprintf( stderr, "%s: size needs to be power of 2 up to 2^15\n",
                     g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }

        return archer_syport_hw_tm_queue_size_set(queue_index, log2);
    }
    else if ( !strcmp( pOptions->pOptName, "size-get" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }
        return archer_syport_hw_tm_queue_size_get();
    }
    else if ( !strcmp( pOptions->pOptName, "size-reset" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }
        return archer_syport_hw_tm_queue_size_reset();
    }
    else if ( !strcmp( pOptions->pOptName, "size-save" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }
        return archer_syport_hw_tm_queue_size_save();
    }
#endif
    fprintf( stderr, "%s: invalid options [%d]\n", g_PgmName, nNumOptions );

    return ARCHER_INVALID_OPTION;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_sysport_crl_handler
 * Description  : Processes the ARCHER SYSPORT CPU Receive Rate Limiter (CRL) command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_sysport_crl_handler(POPTION_INFO pOptions, int nNumOptions)
{
    if ( nNumOptions == 0 )
    {
        fprintf( stderr, "%s: No options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( nNumOptions > 1 )
    {
        fprintf( stderr, "%s: Too many options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( !strcmp( pOptions->pOptName, "enable" ) )
    {
        int paramIndex = 0;
        const char *if_name = NULL;

        if ( pOptions->nNumParms != 2 )
        {
            fprintf( stderr, "%s: enable expects 2 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--if"))
            {
                if_name = pOptions->pParms[++paramIndex];
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for sysport_crl enable [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        return archer_sysport_crl_enable(if_name);
    }
    else if ( !strcmp( pOptions->pOptName, "disable" ) )
    {
        int paramIndex = 0;
        const char *if_name = NULL;

        if ( pOptions->nNumParms != 2 )
        {
            fprintf( stderr, "%s: disable expects 2 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--if"))
            {
                if_name = pOptions->pParms[++paramIndex];
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for sysport_crl disable [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        return archer_sysport_crl_disable(if_name);
    }
    else if ( !strcmp( pOptions->pOptName, "stats" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }

        return archer_sysport_crl_stats();
    }
    else if ( !strcmp( pOptions->pOptName, "set" ) )
    {
        int paramIndex = 0;
        const char *if_name = NULL;
        int kbps = -1;

        if ( pOptions->nNumParms != 4 )
        {
            fprintf( stderr, "%s: set expects 4 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--if"))
            {
                if_name = pOptions->pParms[++paramIndex];
                ++paramIndex;
            }
            else if (!strcmp(pOptions->pParms[paramIndex], "--kbps"))
            {
                kbps = atoi(pOptions->pParms[++paramIndex]);
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for sysport_crl set [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        return archer_sysport_crl_set(if_name, kbps);
    }
    else if ( !strcmp( pOptions->pOptName, "get" ) )
    {
        int paramIndex = 0;
        const char *if_name = NULL;
        int kbps;
        int ret;

        if ( pOptions->nNumParms != 2 )
        {
            fprintf( stderr, "%s: get expects 2 parameters (%d)\n",
                     g_PgmName, pOptions->nNumParms );
            return ARCHER_INVALID_PARAMETER;
        }

        while (paramIndex < pOptions->nNumParms)
        {
            if (!strcmp(pOptions->pParms[paramIndex], "--if"))
            {
                if_name = pOptions->pParms[++paramIndex];
                ++paramIndex;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for sysport_crl get [%s]\n",
                         g_PgmName, pOptions->pParms[paramIndex] );
                return ARCHER_INVALID_OPTION;
            }
        }

        ret = archer_sysport_crl_get(if_name, &kbps);
        if(!ret)
        {
            fprintf(stderr, "sysport_crl get: if_name %s, kbps %d\n",
                    if_name, kbps);
        }

        return ret;
    }

    fprintf( stderr, "%s: invalid options [%d]\n", g_PgmName, nNumOptions );

    return ARCHER_INVALID_OPTION;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_drop_alg_handler
 * Description  : Processes the ARCHER drop_alg command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_drop_alg_handler(POPTION_INFO pOptions, int nNumOptions)
{
    archer_drop_ioctl_t drop_ioctl;
    archer_drop_config_t *config_p = &drop_ioctl.config;
    archer_ioctl_cmd_t ioctl_cmd = ARCHER_IOC_MAX;
    int nRet;

    memset (&drop_ioctl, 0, sizeof(archer_drop_ioctl_t));

    if ( nNumOptions == 0 )
    {
        fprintf( stderr, "%s: No options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( nNumOptions > 1 )
    {
        fprintf( stderr, "%s: Too many options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( !strcmp( pOptions->pOptName, "--get" ) )
    {
        int arg_idx = 0;

        while (arg_idx < pOptions->nNumParms)
        {
            if (!strcmp (pOptions->pParms[arg_idx], "--xtm"))
            {
                strncpy(drop_ioctl.if_name, "xtm", ARCHER_IFNAMSIZ);
                arg_idx += 1;

                ioctl_cmd = ARCHER_IOC_XTMDROPALG_GET;
            }
            else if (!strcmp (pOptions->pParms[arg_idx], "--if"))
            {
                strncpy(drop_ioctl.if_name, pOptions->pParms[arg_idx+1],
                        ARCHER_IFNAMSIZ-1);
                drop_ioctl.if_name[ARCHER_IFNAMSIZ-1] = '\0';
                arg_idx += 2;

                ioctl_cmd = ARCHER_IOC_ENETDROPALG_GET;
            }
            else if (!strcmp (pOptions->pParms[arg_idx], "--qid"))
            {
                drop_ioctl.queue_id = atoi(pOptions->pParms[arg_idx+1]);
                arg_idx += 2;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for drop_alg --get [%s]\n",
                         g_PgmName, pOptions->pParms[arg_idx] );
                return ARCHER_INVALID_OPTION;
            }
        }

        nRet = archer_cmd_send( ioctl_cmd, (unsigned long)&drop_ioctl );

        fprintf(stderr, "alg %d, lo (%d %d %d), hi (%d %d %d)\n",
                config_p->algorithm,
                config_p->profile[ARCHER_DROP_PROFILE_LOW].dropProb,
                config_p->profile[ARCHER_DROP_PROFILE_LOW].minThres,
                config_p->profile[ARCHER_DROP_PROFILE_LOW].maxThres,
                config_p->profile[ARCHER_DROP_PROFILE_HIGH].dropProb,
                config_p->profile[ARCHER_DROP_PROFILE_HIGH].minThres,
                config_p->profile[ARCHER_DROP_PROFILE_HIGH].maxThres);
    }
    else if ( !strcmp( pOptions->pOptName, "--set" ) )
    {
        int arg_idx = 0;

        while (arg_idx < pOptions->nNumParms)
        {
            if (!strcmp (pOptions->pParms[arg_idx], "--xtm"))
            {
                strncpy(drop_ioctl.if_name, "xtm", ARCHER_IFNAMSIZ);
                arg_idx += 1;

                ioctl_cmd = ARCHER_IOC_XTMDROPALG_SET;
            }
            else if (!strcmp (pOptions->pParms[arg_idx], "--if"))
            {
                strncpy(drop_ioctl.if_name, pOptions->pParms[arg_idx+1],
                        ARCHER_IFNAMSIZ-1);
                drop_ioctl.if_name[ARCHER_IFNAMSIZ-1] = '\0';
                arg_idx += 2;

                ioctl_cmd = ARCHER_IOC_ENETDROPALG_SET;
            }
            else if (!strcmp (pOptions->pParms[arg_idx], "--qid"))
            {
                drop_ioctl.queue_id = atoi(pOptions->pParms[arg_idx+1]);
                arg_idx += 2;
            }
            else if (!strcmp (pOptions->pParms[arg_idx], "--alg"))
            {
                config_p->algorithm = atoi(pOptions->pParms[arg_idx+1]);
                arg_idx += 2;
            }
            else if (!strcmp (pOptions->pParms[arg_idx], "--lo"))
            {
                config_p->profile[ARCHER_DROP_PROFILE_LOW].dropProb = atoi(pOptions->pParms[arg_idx+1]);
                config_p->profile[ARCHER_DROP_PROFILE_LOW].minThres = atoi(pOptions->pParms[arg_idx+2]);
                config_p->profile[ARCHER_DROP_PROFILE_LOW].maxThres = atoi(pOptions->pParms[arg_idx+3]);
                arg_idx += 4;
            }
            else if (!strcmp (pOptions->pParms[arg_idx], "--hi"))
            {
                config_p->profile[ARCHER_DROP_PROFILE_HIGH].dropProb = atoi(pOptions->pParms[arg_idx+1]);
                config_p->profile[ARCHER_DROP_PROFILE_HIGH].minThres = atoi(pOptions->pParms[arg_idx+2]);
                config_p->profile[ARCHER_DROP_PROFILE_HIGH].maxThres = atoi(pOptions->pParms[arg_idx+3]);
                arg_idx += 4;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for drop_alg --set [%s]\n",
                         g_PgmName, pOptions->pParms[arg_idx] );
                return ARCHER_INVALID_OPTION;
            }
        }

        fprintf(stderr, "Drop Alg set for if %s queue %d alg %d lo (%d %d %d) hi (%d %d %d)\n",
                drop_ioctl.if_name, drop_ioctl.queue_id, config_p->algorithm,
                config_p->profile[ARCHER_DROP_PROFILE_LOW].dropProb,
                config_p->profile[ARCHER_DROP_PROFILE_LOW].minThres,
                config_p->profile[ARCHER_DROP_PROFILE_LOW].maxThres,
                config_p->profile[ARCHER_DROP_PROFILE_HIGH].dropProb,
                config_p->profile[ARCHER_DROP_PROFILE_HIGH].minThres,
                config_p->profile[ARCHER_DROP_PROFILE_HIGH].maxThres);

        nRet = archer_cmd_send( ioctl_cmd, (unsigned long)&drop_ioctl );
    }
    else
    {
        fprintf( stderr, "%s: invalid option [%s]\n", g_PgmName, pOptions->pOptName );
        return ARCHER_INVALID_OPTION;
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_debug_handler
 * Description  : Processes the ARCHER debug command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_debug_handler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet;
    int log;

    if ( nNumOptions == 0 )
    {
        fprintf( stderr, "%s: No options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( nNumOptions > 1 )
    {
        fprintf( stderr, "%s: Too many options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( !strcmp( pOptions->pOptName, "--log" ) )
    {
        if ( pOptions->nNumParms != 1 )
        {
            fprintf( stderr, "%s: must specify the Debug log level\n", g_PgmName );
            return ARCHER_INVALID_OPTION;
        }

        log = atoi( pOptions->pParms[0] );

        /* aligned with kernel/bcmkernel/include/linux/bcm_log_mod.h */
        if (log >= 0 && log < 4)
        {
            nRet = archer_cmd_send( ARCHER_IOC_DEBUG, log);
        }
        else
        {
            fprintf( stderr, "%s: invalid log level [%d]\n", g_PgmName, log );
            return ARCHER_INVALID_OPTION;
        }
    }
    else
    {
        fprintf( stderr, "%s: invalid option [%s]\n", g_PgmName, pOptions->pOptName );
        return ARCHER_INVALID_OPTION;
    }

    if ( nRet != ARCHER_SUCCESS )
    {
        fprintf( stderr, "%s: failed to set ARCHER Debug Level\n", g_PgmName );
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_sysport_handler
 * Description  : Processes the archer sysport command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_sysport_handler(POPTION_INFO pOptions, int nNumOptions)
{
    archer_sysport_cmd_t sysport_cmd = ARCHER_SYSPORT_CMD_MAX;
    int nRet;

    if ( nNumOptions == 0 )
    {
        fprintf( stderr, "%s: No options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( nNumOptions > 1 )
    {
        fprintf( stderr, "%s: Too many options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( !strcmp( pOptions->pOptName, "--reg" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }

        sysport_cmd = ARCHER_SYSPORT_CMD_REG_DUMP;
    }
    else if ( !strcmp( pOptions->pOptName, "--port" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }

        sysport_cmd = ARCHER_SYSPORT_CMD_PORT_DUMP;
    }
    else
    {
        fprintf( stderr, "%s: invalid option [%s]\n", g_PgmName, pOptions->pOptName );
        return ARCHER_INVALID_OPTION;
    }

    nRet = archer_cmd_send( ARCHER_IOC_SYSPORT, sysport_cmd );

    if ( nRet != ARCHER_SUCCESS )
    {
        fprintf( stderr, "%s: failed to send ARCHER Sysport command\n", g_PgmName );
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_socket_budget_handler
 * Description  : Sets the number of packets processed by either the FWQ or STQ
 * processing loop at a time.
 * socket
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_socket_budget_handler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = 0;

    if ( nNumOptions == 0 )
    {
        fprintf( stderr, "%s: No options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( nNumOptions > 1 )
    {
        fprintf( stderr, "%s: Too many options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( !strcmp( pOptions->pOptName, "--get" ) )
    {
        nRet = archer_cmd_send( ARCHER_IOC_SOCKET_BUDGET_GET, 0 );
    }
    else if ( !strcmp( pOptions->pOptName, "--set" ) )
    {
        archer_socket_budget_ioctl_t budget_ioctl;
        if (pOptions->nNumParms != 3)
        {
            fprintf( stderr, "%s: invalid number of parameters for --set\n", g_PgmName );
            return ARCHER_INVALID_OPTION;
        }
        if (!strcmp (pOptions->pParms[0], "--stq"))
        {
            budget_ioctl.fwq = 0;
        }
        else if (!strcmp (pOptions->pParms[0], "--fwq"))
        {
            budget_ioctl.fwq = 1;
        }
        else
        {
            fprintf( stderr, "%s: Please provide --stq or --fwq for --set\n", g_PgmName );
            return ARCHER_INVALID_OPTION;
        }
        budget_ioctl.socket = atoi(pOptions->pParms[1]);
        budget_ioctl.budget = atoi(pOptions->pParms[2]);

        if ((budget_ioctl.socket < 0) || (budget_ioctl.budget < 0))
        {
            fprintf( stderr, "%s: invalid parameter for --set\n", g_PgmName );
            return ARCHER_INVALID_OPTION;
        }
        nRet = archer_cmd_send( ARCHER_IOC_SOCKET_BUDGET_SET, (unsigned long)&budget_ioctl );
    }
    else
    {
        fprintf( stderr, "%s: invalid option [%s]\n", g_PgmName, pOptions->pOptName );
        return ARCHER_INVALID_OPTION;
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_socket_rxq_cfg_handler
 * Description  : Configure crossbow RXQ params max_pkts and budget
 * socket
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_socket_rxq_cfg_handler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = 0;

    if ( nNumOptions == 0 )
    {
        fprintf( stderr, "%s: No options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( nNumOptions > 1 )
    {
        fprintf( stderr, "%s: Too many options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( !strcmp( pOptions->pOptName, "--get" ) )
    {
        nRet = archer_cmd_send( ARCHER_IOC_SOCKET_RXQ_CFG_GET, 0 );
    }
    else if ( !strcmp( pOptions->pOptName, "--set" ) )
    {
        archer_socket_rxq_cfg_ioctl_t rxq_cfg_ioctl;
        if (pOptions->nNumParms != 3)
        {
            fprintf( stderr, "%s: invalid number of parameters for --set\n", g_PgmName );
            return ARCHER_INVALID_OPTION;
        }

        rxq_cfg_ioctl.socket = atoi(pOptions->pParms[0]);
        rxq_cfg_ioctl.max_pkts = atoi(pOptions->pParms[1]);
        rxq_cfg_ioctl.budget = atoi(pOptions->pParms[2]);

        if ((rxq_cfg_ioctl.socket < 0) || (rxq_cfg_ioctl.max_pkts < 0) || (rxq_cfg_ioctl.budget < 0))
        {
            fprintf( stderr, "%s: invalid parameter for --set\n", g_PgmName );
            return ARCHER_INVALID_OPTION;
        }
        nRet = archer_cmd_send( ARCHER_IOC_SOCKET_RXQ_CFG_SET, (unsigned long)&rxq_cfg_ioctl);
    }
    else
    {
        fprintf( stderr, "%s: invalid option [%s]\n", g_PgmName, pOptions->pOptName );
        return ARCHER_INVALID_OPTION;
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_wlflctlcfg_handler
 * Description  : Processes the ARCHER WLAN Flow Control Configuration command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_wlflctlcfg_handler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet;
    archer_wlflctl_config_t flctlcfg;

    if ( nNumOptions == 0 )
    {
        fprintf( stderr, "%s: No options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( nNumOptions > 1 )
    {
        fprintf( stderr, "%s: Too many options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( !strcmp( pOptions->pOptName, "--get" ) )
    {
        if (pOptions->nNumParms < 1)
        {
            fprintf( stderr, "%s: radio number not specified\n", g_PgmName );
            return ARCHER_INVALID_OPTION;
        }

        flctlcfg.radio_idx = atoi(pOptions->pParms[0]);

        fprintf(stderr, "getting WLAN flow control configuration for radio [%d]\n\n",
            flctlcfg.radio_idx);

        nRet = archer_cmd_send( ARCHER_IOC_WLFLCTLCFG_GET, (unsigned long)&flctlcfg );

        if (nRet == 0)
        {
            fprintf(stderr, "radio [%d] wlflctlcfg\n"
                        "    skb exhaustion low    - %d\n"
                        "    skb exhaustion high   - %d\n"
                        "    packet priority favor - %d\n",
                flctlcfg.radio_idx, flctlcfg.skb_exhaustion_lo,
                flctlcfg.skb_exhaustion_hi, flctlcfg.pkt_prio_favor);
        }
    }
    else if ( !strcmp( pOptions->pOptName, "--set" ) )
    {
        int arg_idx = 0;

        memset (&flctlcfg, 0, sizeof (archer_wlflctl_config_t));

        if (pOptions->nNumParms < 1)
        {
            fprintf( stderr, "%s: radio number not specified\n", g_PgmName );
            return ARCHER_INVALID_OPTION;
        }

        flctlcfg.radio_idx = atoi(pOptions->pParms[arg_idx]);

        nRet = archer_cmd_send( ARCHER_IOC_WLFLCTLCFG_GET, (unsigned long)&flctlcfg );

        if (nRet != 0)
        {
            fprintf( stderr, "%s: invalid option [%s]\n", g_PgmName, pOptions->pParms[arg_idx] );
            return ARCHER_INVALID_OPTION;
        }
        arg_idx += 1;

        while (arg_idx < pOptions->nNumParms)
        {
            if (!strcmp (pOptions->pParms[arg_idx], "--lo"))
            {
                flctlcfg.skb_exhaustion_lo = atoi(pOptions->pParms[arg_idx+1]);
                arg_idx += 2;
            }
            else if (!strcmp (pOptions->pParms[arg_idx], "--hi"))
            {
                flctlcfg.skb_exhaustion_hi = atoi(pOptions->pParms[arg_idx+1]);
                arg_idx += 2;
            }
            else if (!strcmp (pOptions->pParms[arg_idx], "--prio"))
            {
                flctlcfg.pkt_prio_favor = atoi(pOptions->pParms[arg_idx+1]);
                arg_idx += 2;
            }
            else
            {
                fprintf( stderr, "%s: invalid parameter for wlflctl --set [%s]\n", g_PgmName, pOptions->pParms[arg_idx] );
                return ARCHER_INVALID_OPTION;
            }
        }

        fprintf(stderr, "attempting to set radio [%d] wlflctlcfg\n"
                    "    skb exhaustion low    - %d\n"
                    "    skb exhaustion high   - %d\n"
                    "    packet priority favor - %d\n",
           flctlcfg.radio_idx, flctlcfg.skb_exhaustion_lo,
           flctlcfg.skb_exhaustion_hi, flctlcfg.pkt_prio_favor);

        nRet = archer_cmd_send( ARCHER_IOC_WLFLCTLCFG_SET, (unsigned long)&flctlcfg );
    }
    else
    {
        fprintf( stderr, "%s: invalid option [%s]\n", g_PgmName, pOptions->pOptName );
        return ARCHER_INVALID_OPTION;
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_pktfwd_spc_handler
 * Description  : Processes the ARCHER PKTFWD SPC control command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_pktfwd_spc_handler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet;
    archer_pktfwd_spc_cmd_t pktfwd_spc_cmd;

    if ( nNumOptions == 0 )
    {
        fprintf( stderr, "%s: No options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( nNumOptions > 1 )
    {
        fprintf( stderr, "%s: Too many options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( !strcmp( pOptions->pOptName, "--get" ) )
    {
        if (pOptions->nNumParms < 1)
        {
            fprintf( stderr, "%s: radio number not specified\n", g_PgmName );
            return ARCHER_INVALID_OPTION;
        }

        pktfwd_spc_cmd.radio_idx = atoi(pOptions->pParms[0]);

        nRet = archer_cmd_send( ARCHER_IOC_PKTFWD_SPC_GET, (unsigned long)&pktfwd_spc_cmd);

        if (nRet == 0)
        {
            fprintf(stderr, "radio [%d] PKTFWD SPC [%s]\n",
                pktfwd_spc_cmd.radio_idx,
                pktfwd_spc_cmd.spc_capable ? "enable" : "disable" );
        }
    }
    else if ( !strcmp( pOptions->pOptName, "--set" ) )
    {
        int arg_idx = 0;

        memset (&pktfwd_spc_cmd, 0, sizeof (archer_pktfwd_spc_cmd_t));

        if (pOptions->nNumParms < 1)
        {
            fprintf( stderr, "%s: radio number not specified\n", g_PgmName );
            return ARCHER_INVALID_OPTION;
        }

        pktfwd_spc_cmd.radio_idx = atoi(pOptions->pParms[arg_idx]);
        arg_idx++;

        if (pOptions->nNumParms < 2)
        {
            fprintf( stderr, "%s: SPC config not specified\n", g_PgmName );
            return ARCHER_INVALID_OPTION;
        }

        pktfwd_spc_cmd.spc_capable = atoi(pOptions->pParms[arg_idx]);
        arg_idx++;

        fprintf(stderr, "attempting to set radio [%d] pktfwd_spc [%s]\n",
            pktfwd_spc_cmd.radio_idx,
            pktfwd_spc_cmd.spc_capable ? "enable" : "disable" );

        nRet = archer_cmd_send( ARCHER_IOC_PKTFWD_SPC_SET, (unsigned long)&pktfwd_spc_cmd);
    }
    else
    {
        fprintf( stderr, "%s: invalid option [%s]\n", g_PgmName, pOptions->pOptName );
        return ARCHER_INVALID_OPTION;
    }

    return nRet;
}

#if defined(CC_CROSSBOW_QMON)
/*
 *------------------------------------------------------------------------------
 * Function Name: archer_qmon_handler
 * Description  : Processes the ARCHER queue latency monitoring command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int archer_qmon_handler(POPTION_INFO pOptions, int nNumOptions)
{
    archer_qmon_cfg_t qmon_cfg;

    if ( nNumOptions == 0 )
    {
        fprintf( stderr, "%s: No options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( nNumOptions > 1 )
    {
        fprintf( stderr, "%s: Too many options specified\n", g_PgmName );
        return ARCHER_INVALID_OPTION;
    }
    else if ( !strcmp( pOptions->pOptName, "stats" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }

        qmon_cfg.cmd = ARCHER_QMON_CMD_STAT;
        return archer_cmd_send( ARCHER_IOC_QMON, (unsigned long)&qmon_cfg);
    }
    else if ( !strcmp( pOptions->pOptName, "disable" ) )
    {
        if ( pOptions->nNumParms )
        {
            fprintf( stderr, "%s: Too many parameters specified\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }

        qmon_cfg.cmd = ARCHER_QMON_CMD_DISABLE;
        return archer_cmd_send( ARCHER_IOC_QMON, (unsigned long)&qmon_cfg);
    }
    else if ( !strcmp( pOptions->pOptName, "fwq" ) )
    {
        if ( pOptions->nNumParms != 1 )
        {
            fprintf( stderr, "%s: invalid number of parameters for fwq\n", g_PgmName );
            return ARCHER_INVALID_PARAMETER;
        }

        qmon_cfg.cmd = ARCHER_QMON_CMD_FWQ;
        qmon_cfg.qmap = strtol(pOptions->pParms[0], NULL, 16);
        return archer_cmd_send( ARCHER_IOC_QMON, (unsigned long)&qmon_cfg);
    }
    else
    {
        fprintf( stderr, "%s: invalid option [%s]\n", g_PgmName, pOptions->pOptName );
        return ARCHER_INVALID_OPTION;
    }
}
#endif /* CC_CROSSBOW_QMON */

/*** File Scoped Globals. ***/
COMMAND_INFO g_Cmds[] =
{
    {"status",            {""},                    archer_status_handler},
    {"flows",             {"--max", "--all", ""},  archer_flows_handler},
    {"ucast_l3",          {"--max", "--all", ""},  archer_ucast_l3_handler},
    {"ucast_l2",          {"--max", "--all", ""},  archer_ucast_l2_handler},
    {"mcast",             {"--max", "--all", ""},  archer_mcast_handler},
    {"host",              {""},                    archer_host_handler},
    {"stats",             {""},                    archer_stats_handler},
    {"mode",              {"--l3", "--l2+l3", ""}, archer_mode_handler},
    {"mpd_cfg",           {"--int", "", ""},       archer_mpdcfg_handler},
    {"wol_enter",         {"--int", ""},           archer_wol_handler},
    {"dpi",               {"--enable", "--sq", "--disable", "--stats", ""}, archer_dpi_handler},
    {"sq",                {"stats",
                           "qmap-set", "qmap-get",
                           "queue-set", "queue-get", "queue-stats",
                           "group-enable", "group-set", "group-get",
                           "arbiter-set", "arbiter-get", ""}, archer_sq_handler},
#if defined(HW_TXQ_SHAPER)
    {"hw_txq",            {"enable", "disable", "stats",
                           "queue-set", "queue-get",
                           "port-set", "port-get",
                           "credit-set", "credit-get",
                           "arbiter-set", "arbiter-get",
                           "size-get", "size-set", "size-reset", "size-save", ""}, archer_sysport_tm_handler},
#else
    {"sysport_tm",        {"enable", "disable", "stats",
                           "queue-set", "queue-get",
                           "port-set", "port-get",
                           "arbiter-set", "arbiter-get",
                           "mode-set", "mode-get", ""}, archer_sysport_tm_handler},
#endif
    {"sysport_crl",       {"enable", "disable", "stats",
                           "set", "get", ""}, archer_sysport_crl_handler},
    {"drop_alg",          {"--get", "--set", ""},  archer_drop_alg_handler},
    {"debug",             {"--log", ""},           archer_debug_handler},
    {"sysport",           {"--reg", "--port", ""}, archer_sysport_handler},
    {"wlflctl_cfg",       {"--get", "--set", ""},  archer_wlflctlcfg_handler},
    {"pktfwd_spc",        {"--get", "--set", ""},  archer_pktfwd_spc_handler},
    {"socket_budget",     {"--get", "--set", ""},  archer_socket_budget_handler},
    {"socket_rxq_cfg",    {"--get", "--set", ""},  archer_socket_rxq_cfg_handler},
#if defined(CC_CROSSBOW_QMON)
    {"qmon",              {"disable", "fwq", "stats", ""}, archer_qmon_handler},
#endif
    {""}
};

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_help
 * Description  : Displays the BCM Archer CLI help
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
void archer_help(void)
{
    printf(
        ARCHER_MODNAME " Control Utility:\n\n"

        "::::::  Usage  ::::::\n\n"

        ":::: System :::::\n\n"
        "     archerctl status\n"
        "     archerctl flows    ( --max <nbr_of_flows>, --all )\n"
        "     archerctl ucast_l3 ( --max <nbr_of_flows>, --all )\n"
        "     archerctl ucast_l2 ( --max <nbr_of_flows>, --all )\n"
        "     archerctl mcast    ( --max <nbr_of_flows>, --all )\n"
        "     archerctl host\n"
        "     archerctl stats\n"
        "     archerctl mpd_cfg   [ --int <interface> <mac_addr> ]\n"
        "     archerctl wol_enter [ --int <interface> ]\n\n"

        ":::: Debug :::::\n\n"
        "     archerctl debug [ --log <log_level> ]\n"
        "     archerctl mode [ --l3 | --l2+l3 ]\n"
        "     archerctl dpi [ --enable, --sq, --disable, --stats ]\n"
#if defined(HW_SVQ_SHAPER)
        "     archerctl sq [ stats ]\n"
        "                  [ qmap-set --qid <queue_index> --grpid <group_id> --grp_qid <group_qid/weight> ]\n"
        "                  [ qmap-get ]\n"
        "                  [ queue-set --qid <queue_index> --min_kbps <kbps> --max_kbps <kbps> [--2rate ] ]\n"
        "                  [ queue-get --qid <queue_index> ]\n"
        "                  [ queue-stats --qid <queue_index> ]\n"
        "                  [ group-enable --grpid <group_id> ]\n"
        "                  [ group-set --grpid <group_id> --kbps <kbps> ]\n"
        "                  [ group-get --grpid <group_id> ]\n"
        "                  [ arbiter-set [ --grpid <group_id> [--sp | --rr | --wrr ] ]\n"
        "                  [ arbiter-get [ --grpid <group_id> ]\n"
#else
        "     archerctl sq [ stats ]\n"
        "                  [ qmap-set --qid <queue_index> --grpid <group_id> --grp_qid <group_qid> ]\n"
        "                  [ qmap-get ]\n"
        "                  [ queue-set --qid <queue_index> --min_kbps <kbps> --max_kbps <kbps> ]\n"
        "                  [ queue-get --qid <queue_index> ]\n"
        "                  [ queue-stats --qid <queue_index> ]\n"
        "                  [ group-enable --grpid <group_id> ]\n"
        "                  [ group-set --grpid <group_id> --kbps <kbps> ]\n"
        "                  [ group-get --grpid <group_id> ]\n"
        "                  [ arbiter-set [ --grpid <group_id> [--sp | --rr] ]\n"
        "                  [ arbiter-get [ --grpid <group_id> ]\n"
#endif
#if defined(HW_TXQ_SHAPER)
        "     archerctl hw_txq [ enable, disable, stats ]\n"
        "                      [ queue-set --if <ifname> --qid <queue_index>\n"
        "                        --min_kbps <kbps> --max_kbps <kbps> ]\n"
        "                      [ queue-get --if <ifname> --qid <queue_index> ]\n"
        "                      [ port-set --if <ifname> --kbps <kbps> ]\n"
        "                      [ port-get --if <ifname> ]\n"
        "                      [ credit-set --if <ifname> --qid <queue_index> --credit <val> ]\n"
        "                      [ credit-get --if <ifname> --qid <queue_index> ]\n"
        "                      [ arbiter-set --if <ifname> [ --sp | --rr | --wrr | --drr ] ]\n"
        "                      [ arbiter-get --if <ifname> ]\n"
        "                      [ size-set --qid <queue_index> --size <val> ]\n"
        "                      [ size-get, size-reset, size-save ]\n"
#else
        "     archerctl sysport_tm  [ enable, disable, stats ]\n"
        "                           [ queue-set --if <ifname> --qid <queue_index>\n"
        "                             --min_kbps <kbps> --min_mbs <mbs> --max_kbps <kbps> --max_mbs <mbs> ]\n"
        "                           [ queue-get --if <ifname> --qid <queue_index> ]\n"
        "                           [ port-set --if <ifname> --kbps <kbps> --mbs <mbs> ]\n"
        "                           [ port-get --if <ifname> ]\n"
        "                           [ arbiter-set --if <ifname> [ --sp | --wfq ] ]\n"
        "                           [ arbiter-get --if <ifname> ]\n"
        "                           [ mode-set --if <ifname> [ --auto | --manual ] ]\n"
        "                           [ mode-get --if <ifname> ]\n"
#endif
        "     archerctl sysport_crl [ enable --if <ifname> ]\n"
        "                           [ disable --if <ifname> ]\n"
        "                           [ stats ]\n"
        "                           [ set --if <ifname> --kbps <kbps> ]\n"
        "                           [ get --if <ifname> ]\n"
        "     archerctl drop_alg [ --get <params>, --set <params> ]\n"
        "            get params: [ --xtm | --if <ifname> ] --qid <queue_index>\n"
        "            set params: [ --xtm | --if <ifname> ] --qid <queue_index>,\n"
        "                          --alg [ 0 | 1 | 2 ],\n"
        "                          --lo <dropProb> <minThres> <maxThres>,\n"
        "                          --hi <dropProb> <minThres> <maxThres>\n"
        "     archerctl wlflctl_cfg [ --get <radio_idx>, --set <radio_idx> <params>]\n"
        "                           set parameters: --lo, --hi, --prio\n"
        "     archerctl pktfwd_spc [ --get <radio_idx>, --set <radio_idx> <0/1>]\n"
        "     archerctl sysport [ --reg | --port ]\n\n"
        "     archerctl socket_budget [ --get | --set [--stq | --fwq ] <socket> <budget> ]\n\n"
        "     archerctl socket_rxq_cfg [ --get | --set <socket> <max_pkts> <budget> ]\n\n"
#if defined(CC_CROSSBOW_QMON)
        "     archerctl qmon [ disable | fwq <qmap> | stats]\n\n"
#endif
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
    int nRet = ARCHER_SUCCESS, nNumOptInfo = 0, nArgType = 0;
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
                    nRet = ARCHER_INVALID_NUMBER_OF_OPTIONS;
                    fprintf( stderr, "%s: too many options\n", g_PgmName );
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
                        nRet = ARCHER_INVALID_OPTION;
                        fprintf( stderr, "%s: invalid option\n", g_PgmName );
                    }
                    else
                    {
                        nRet = ARCHER_INVALID_NUMBER_OF_OPTIONS;
                        fprintf( stderr, "%s: too many options\n", g_PgmName );
                    }
                }
                (*pnArgNext)++;
                break;

            case ARG_TYPE_COMMAND:
                /* The current command is done. */
                break;
        } /* switch ( nArgType ) */

        argc--, argv++;

    } while ( (nRet == ARCHER_SUCCESS) && (nArgType!=ARG_TYPE_COMMAND) );

    if ( nRet == ARCHER_SUCCESS )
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
int archerctl_main(int argc, char **argv)
#else
int main(int argc, char **argv)
#endif
{
    int nExitCode = 0;
    PCOMMAND_INFO pCmd;
    /* Save the name that started this program into a global variable. */
    strncpy( g_PgmName, *argv, sizeof(g_PgmName)-1 );
    g_PgmName[sizeof(g_PgmName)-1] = '\0';
    if ( argc == 1 )
    {
        archer_help( );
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
            nExitCode = ARCHER_INVALID_COMMAND;
            fprintf( stderr, "%s: invalid command\n", g_PgmName );
        }
    }
    exit( nExitCode );
}
