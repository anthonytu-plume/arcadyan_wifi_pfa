/***********************************************************************
 *
 *  Copyright (c) 2015  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2015:proprietary:standard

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
*      TMCtl API wrapper functions header file.
*
*****************************************************************************/
#ifndef RUT_TMCTL_WRAP_H
#define RUT_TMCTL_WRAP_H

/* ---- Include Files ----------------------------------------------------- */

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include "tmctl_defs.h"
#include "tmctl_api.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

#define rutcwmp_tmctl_portTmInit            rutwrap_tmctl_portTmInit
#define rutcwmp_tmctl_portTmUninit          rutwrap_tmctl_portTmUninit
#define rutcwmp_tmctl_getQueueCfg           rutwrap_tmctl_getQueueCfg
#define rutcwmp_tmctl_delQueueCfg           rutwrap_tmctl_delQueueCfg
#define rutcwmp_tmctl_getPortShaper         rutwrap_tmctl_getPortShaper
#define rutcwmp_tmctl_setPortShaper         rutwrap_tmctl_setPortShaper
#define rutcwmp_tmctl_getQueueDropAlg       rutwrap_tmctl_getQueueDropAlg
#define rutcwmp_tmctl_setQueueDropAlg       rutwrap_tmctl_setQueueDropAlg
#define rutcwmp_tmctl_getQueueStats         rutwrap_tmctl_getQueueStats
#define rutcwmp_tmctl_getPortTmParms        rutwrap_tmctl_getPortTmParms
#define rutcwmp_tmctl_setQueueCfg           rutwrap_tmctl_setQueueCfg
#define rutcwmp_tmctl_getQueueStats         rutwrap_tmctl_getQueueStats
#define rutcwmp_tmctl_setQueueDropAlgExt    rutwrap_tmctl_setQueueDropAlgExt
#define rutcwmp_tmctl_setQueueSize          rutwrap_tmctl_setQueueSize
#define rutcwmp_tmctl_createPolicer         rutwrap_tmctl_createPolicer
#define rutcwmp_tmctl_modifyPolicer         rutwrap_tmctl_modifyPolicer
#define rutcwmp_tmctl_deletePolicer         rutwrap_tmctl_deletePolicer
#define rutcwmp_tmctl_addMirror             rutwrap_tmctl_addMirror
#define rutcwmp_tmctl_delMirror             rutwrap_tmctl_delMirror

BOOL rut_tmctl_isUserTMCtlOwner(tmctl_devType_e devType, tmctl_if_t *if_p);

UINT32 rut_tmctl_getQueueOwner(void);
UINT32 rut_tmctl_getQueueMap(void);
CmsRet rut_tmctl_getQueueScheme(UINT32 *owner, UINT32 *scheme);

tmctl_ret_e rutwrap_tmctl_portTmInit(tmctl_devType_e devType,
  tmctl_if_t *if_p, uint32_t cfgFlags);
tmctl_ret_e rutwrap_tmctl_portTmInitExt(tmctl_devType_e devType,
  tmctl_if_t *if_p, uint32_t cfgFlags, int numQueues);
tmctl_ret_e rutwrap_tmctl_portTmUninit(tmctl_devType_e devType,
  tmctl_if_t *if_p);
tmctl_ret_e rutwrap_tmctl_getQueueCfg(tmctl_devType_e devType,
  tmctl_if_t *if_p, int queueId, tmctl_queueCfg_t *qcfg_p);
tmctl_ret_e rutwrap_tmctl_delQueueCfg(tmctl_devType_e devType,
  tmctl_if_t *if_p, int queueId);
tmctl_ret_e rutwrap_tmctl_getPortShaper(tmctl_devType_e devType,
  tmctl_if_t *if_p, tmctl_shaper_t *shaper_p);
tmctl_ret_e rutwrap_tmctl_setPortShaper(tmctl_devType_e devType,
  tmctl_if_t *if_p, tmctl_shaper_t *shaper_p);
tmctl_ret_e rutwrap_tmctl_getQueueDropAlg(tmctl_devType_e devType,
  tmctl_if_t *if_p, int queueId, tmctl_queueDropAlg_t *dropAlg_p);
tmctl_ret_e rutwrap_tmctl_setQueueDropAlg(tmctl_devType_e devType,
  tmctl_if_t *if_p, int queueId, tmctl_queueDropAlg_t *dropAlg_p);
tmctl_ret_e rutwrap_tmctl_getQueueStats(tmctl_devType_e devType,
  tmctl_if_t *if_p, int queueId, tmctl_queueStats_t *stats_p);
tmctl_ret_e rutwrap_tmctl_getPortTmParms(tmctl_devType_e devType,
  tmctl_if_t *if_p, tmctl_portTmParms_t *tmParms_p);
tmctl_ret_e rutwrap_tmctl_setQueueCfg(tmctl_devType_e devType,
  tmctl_if_t *if_p, tmctl_queueCfg_t *qcfg_p);
tmctl_ret_e rutwrap_tmctl_getQueueStats(tmctl_devType_e devType,
  tmctl_if_t *if_p, int queueId, tmctl_queueStats_t *stats_p);
tmctl_ret_e rutwrap_tmctl_setQueueDropAlgExt(tmctl_devType_e devType,
  tmctl_if_t *if_p, int queueId, tmctl_queueDropAlg_t *dropAlg_p);
tmctl_ret_e rutwrap_tmctl_setQueueSize(tmctl_devType_e devType,
  tmctl_if_t *if_p, int queueId, int size);
tmctl_ret_e rutwrap_tmctl_setPortState(tmctl_devType_e devType,
  tmctl_if_t *if_p, BOOL state);
tmctl_ret_e rutwrap_tmctl_createPolicer(tmctl_policer_t *policer_p);
tmctl_ret_e rutwrap_tmctl_modifyPolicer(tmctl_policer_t *policer_p);
tmctl_ret_e rutwrap_tmctl_deletePolicer(int policerId);
tmctl_ret_e rutwrap_tmctl_addMirror(tmctl_devType_e devType,
  tmctl_if_t* if_p, tmctl_mirror_op_e op, tmctl_ethIf_t destIf);
tmctl_ret_e rutwrap_tmctl_delMirror(tmctl_devType_e devType,
  tmctl_mirror_op_e op, tmctl_if_t* if_p);

CmsRet rutwrap_tmctl_GetDevInfoByIfName(const char *l2ifname,
                             tmctl_devType_e *devType_p,
                             tmctl_if_t *if_p);

#if defined(DMP_X_BROADCOM_COM_GPONWAN_1) || defined(DMP_X_BROADCOM_COM_EPONWAN_1)
BOOL getPonLinkCfgFlag(int wan_type);
#endif /* DMP_X_BROADCOM_COM_GPONWAN_1 || DMP_X_BROADCOM_COM_EPONWAN_1 */

#endif /* RUT_TMCTL_WRAP_H */
