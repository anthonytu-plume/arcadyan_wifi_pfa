/***********************************************************************
 *
 *  Copyright (c) 2019  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2019:proprietary:standard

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

#include <stdio.h>
#include <net/if.h>
#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "bcm_comp_md.h"
#include "sysmgmt_md_private.h"


/*!\file sysmgmt_zbus.c
 * \brief sysmgmt specific Z-Bus methods.
 *
 */


#define OP_UP   "UP"
#define OP_DOWN "DOWN"
#define OP_STATE_FORMAT "%s %s %s"
static BcmRet sendWanPortSetOpstate(WanConfPhyType phyType, const char* opState, const char* ifName)
{
    BcmRet ret = BCMRET_SUCCESS;
    char buf[sizeof(CmsMsgHeader) + sizeof(WanConfPhyOpStateMsgBody)] = {0};
    CmsMsgHeader *msg = (CmsMsgHeader*)buf;
    WanConfPhyOpStateMsgBody *info = (WanConfPhyOpStateMsgBody*)(msg+1);
    char state[BUFLEN_16] = {0};
    char wanType[BUFLEN_16] = {0};
    char wanRate[BUFLEN_16] = {0};

    msg->type = CMS_MSG_WAN_PORT_SET_OPSTATE;
    msg->src = EID_SYSMGMT_MD;
    msg->dst = EID_SSK;
    msg->flags_event = 1;
    msg->dataLength = sizeof(WanConfPhyOpStateMsgBody);
    info->phyType = phyType;

    if (opState == NULL)
    {
        bcmuLog_error("NULL opState in phyType=%d ifName=%s", phyType, ifName);
        return BCMRET_INVALID_ARGUMENTS;
    }
    sscanf(opState, OP_STATE_FORMAT, state, wanType, wanRate);

    bcmuLog_notice("Entered: ifName %s opState %s WAN state %s WAN type %s WAN rate %s", 
                  ifName, opState, state, wanType, wanRate);

    if (!strncmp(state, OP_UP, strlen(OP_UP)))
    {
        info->opState = 1;
    }
    else 
    {
        info->opState = 0;
    }

    strncpy(info->wanType, wanType, sizeof(info->wanType)-1);
    strncpy(info->wanRate, wanRate, sizeof(info->wanRate)-1);
    if (ifName)
    {
        strncpy(info->ifName,  ifName, sizeof(info->ifName)-1);   
    }

    ret = (BcmRet) cmsMsg_send(msgHandle, msg);
    if (ret != BCMRET_SUCCESS)
    {
        bcmuLog_error("could not send out WAN_PORT_SET_OPSTATE, ret=%d", ret);
    }
    else
    {
        bcmuLog_notice("Sent WAN_PORT_SET_OPSTATE (%d)", phyType);
    }

    return ret;
}

BcmRet zbus_in_wanConf(const char *cmd, const char *opState)
{
    BcmRet ret = BCMRET_SUCCESS;

    if (cmd == NULL)
    {
        bcmuLog_error("NULL cmd");
        return BCMRET_INVALID_ARGUMENTS;
    }

    bcmuLog_notice("Entered: cmd=%s opState=%s", cmd, opState);

    /*
     * Emulate all the CMS messages that wanconf sends in CMS mode.
     * In EPON or GPON mode, send WAN_PORT_SET_OPSTATE to ssk.
     * In EthWan mode, send out:
     *   WAN_PORT_ENABLE(body=ifname)
     */
    if (!strcmp(cmd, "GPON"))
    {
        ret = sendWanPortSetOpstate(WANCONF_PHY_TYPE_GPON, opState, NULL);
    }
    else if (!strcmp(cmd, "EPON"))
    {
        ret = sendWanPortSetOpstate(WANCONF_PHY_TYPE_EPON, opState, NULL);
    }
    else if (!strncmp(cmd, ETH_IFC_STR, strlen(ETH_IFC_STR)))  // Active Ethernet
    {
        ret = sendWanPortSetOpstate(WANCONF_PHY_TYPE_AE, opState, cmd);
    }

    return ret;
}

BcmRet zbus_in_reloadMcastCtrl(const char *cmd)
{
    CmsMsgHeader msg = EMPTY_MSG_HEADER;
    BcmRet ret;

    if (cmd == NULL)
    {
        bcmuLog_error("NULL cmd");
        return BCMRET_INVALID_ARGUMENTS;
    }

    bcmuLog_notice("Entered: cmd=%s", cmd);

    msg.type = CMS_MSG_MCPD_RELOAD;
    msg.src = EID_SYSMGMT_MD;
    msg.dst = EID_SSK;
    msg.flags_event = 1;

    ret = (BcmRet) cmsMsg_send(msgHandle, &msg);
    if (ret != BCMRET_SUCCESS)
    {
        bcmuLog_error("could not send out CMS_MSG_MCPD_RELOAD, ret=%d", ret);
    }
    else
    {
        bcmuLog_notice("Sent CMS_MSG_MCPD_RELOAD");
    }

    return ret;
}

