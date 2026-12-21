/***********************************************************************
 *
 *  Copyright (c) 2006  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:standard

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
 * File Name  : mcpd_omci.c
 *
 * Description: API for IGMP/OMCI operations
 *
 ***************************************************************************/
#include <string.h>
#include <strings.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <net/if.h>
#include "mcpd.h"
#include "common.h"
#include "igmp_snooping.h"
#include "mcpd_nl.h"
#include "mcpd_omci.h"
#include "mcpd_main.h"
#include "obj_hndlr.h"

#if defined(BCMIPC_OMCID)
#include "omci_ipc.h"
#endif

#define isValidVid(_vid) ((UINT32)(_vid) < MCPD_UNTAGGED_VID)

extern t_MCPD_ROUTER mcpd_router;

t_MCPD_RET_CODE mcpd_send_omcid_igmp_msg(const OmciIgmpMsgBody *msgBody, int *pData, int *pRetCode);

void mcpd_omci_init(void)
{
#if defined(BCMIPC_OMCID)
   omciIpc_clientInit(MCPD_CLIENT);
#endif
}

void mcpd_omci_exit(void)
{
#if defined(BCMIPC_OMCID)
    omciIpc_clientShutdown();
#endif
}

static t_MCPD_RET_CODE mcpd_omci_get_phy(int rxdev_ifi,
                                            OmciIgmpPhyType* phyType,
                                            UINT16* phyPort,
                                            char* outIfName,
                                            size_t outIfNameLen)
{
    t_MCPD_RET_CODE ret = MCPD_RET_OK;
    char ifname[IFNAMSIZ]={0};

    if ( if_indextoname(rxdev_ifi, ifname) == NULL )
    {
        return MCPD_RET_GENERR;
    }

    /* G.988 OMCI data model does not manage wl interfaces. */
    if((strncmp(ifname, "wl", 2) == 0) ||
       (strncmp(ifname, "wds", 3) == 0))
    {
        MCPD_TRACE(MCPD_TRC_INFO, "ifname=%s, MCPD_RET_ACCEPT", ifname);
        return MCPD_RET_ACCEPT;
    }

    /* No live OMCI UNI ME instance is provisioned for these interfaces. */
    if((strncmp(ifname, "gpon", 4) == 0) ||
       (strncmp(ifname, "sid", 3) == 0) ||
       (strncmp(ifname, "moca", 4) == 0))
    {
        MCPD_TRACE(MCPD_TRC_INFO, "ifname=%s, MCPD_RET_ACCEPT", ifname);
        return MCPD_RET_ACCEPT;
    }

    if(strncmp(ifname, "eth", 3) == 0)
    {
        *phyType = OMCI_IGMP_PHY_ETHERNET;
    }
    else
    {
        *phyType = OMCI_IGMP_PHY_NONE;
    }

    /*
     * Port index is resolved from ifName on the omcid side; kept 0 here
     * only for wire compatibility with older receivers.
     */
    *phyPort = 0;

    if (outIfName != NULL)
    {
        snprintf(outIfName, outIfNameLen, "%s", ifname);
    }

    MCPD_TRACE(MCPD_TRC_INFO, "ifname=%s, type %d, port %d",
                              ifname, *phyType, *phyPort);

    return ret;
}

t_MCPD_RET_CODE mcpd_omci_igmp_admission_control(int msg_type,
                                            int rxdev_ifi,
                                            UINT8 *gp,
                                            UINT8 *src,
                                            UINT8 *rep,
                                            unsigned short lan_tci,
                                            const int *wan_vlans,
                                            UINT8 rep_proto_ver,
                                            int *p_data)
{
    t_MCPD_RET_CODE ret = MCPD_RET_OK;
    int mcast_vlan = BCM_MCAST_INVALID_VID;
    int ret_code = 0;
    OmciIgmpMsgBody omci_obj;

    MCPD_TRACE(MCPD_TRC_INFO, "Entered: msg_type %d admin_req=%d",
                              msg_type,
                              mcpd_router.igmp_config.admission_required);

    if (0 == mcpd_router.igmp_config.admission_required)
    {
        return ret;
    }

    switch ( msg_type )
    {
        case MCPD_ADMISSION_JOIN:
            msg_type = OMCI_IGMP_MSG_JOIN;
            break;
        case MCPD_ADMISSION_RE_JOIN:
            msg_type = OMCI_IGMP_MSG_RE_JOIN;
            break;
        case MCPD_ADMISSION_LEAVE:
            msg_type = OMCI_IGMP_MSG_LEAVE;
            break;
        default:
            return MCPD_RET_GENERR;
    }

    memset(&omci_obj, 0, sizeof(OmciIgmpMsgBody));

    ret = mcpd_omci_get_phy(rxdev_ifi, &(omci_obj.phyType), &(omci_obj.phyPort),
      omci_obj.ifName, sizeof(omci_obj.ifName));
    if (ret == MCPD_RET_ACCEPT)
    {
         return MCPD_RET_OK;
    }
    else if (ret != MCPD_RET_OK)
    {
         return ret;
    }

    omci_obj.lanTci = lan_tci;
    omciMsg_fillWanTci(omci_obj.wanTci, wan_vlans);

    if(src)
        omci_obj.sourceIpAddress = ntohl((UINT32)(((struct in_addr *)src)->s_addr));
    else
        omci_obj.sourceIpAddress = 0;
    omci_obj.groupIpAddress = ntohl((UINT32)(((struct in_addr *)gp)->s_addr));
    omci_obj.clientIpAddress = ntohl((UINT32)(((struct in_addr *)rep)->s_addr));

    omci_obj.msgType = msg_type;
    omci_obj.igmpVersion = rep_proto_ver;

    ret = mcpd_send_omcid_igmp_msg(&omci_obj, &mcast_vlan, &ret_code);

    if (p_data)
    {
        *p_data = ((ret == MCPD_RET_OK) && isValidVid(mcast_vlan))?
            mcast_vlan:BCM_MCAST_INVALID_VID;
    }

    if ((ret == MCPD_RET_OK) && (ret_code == OMCI_IPC_RET_SUCCESS))
    {
        return MCPD_RET_OK;
    }

    return MCPD_RET_GENERR;
} /* mcpd_omci_igmp_admission_control */

#if defined(BCMIPC_OMCID) /* Use BCM_IPC for communication with OMCID */
t_MCPD_RET_CODE mcpd_send_omcid_igmp_msg(const OmciIgmpMsgBody *msgBody, int *pData, int *pRetCode)
{
    t_MCPD_RET_CODE rv;
    int ipcRet;

    MCPD_TRACE(MCPD_TRC_INFO, "Entered: sending BCMIPC msg");

    ipcRet = omciIpc_sendIgmpAdmissionControl(msgBody, pData, pRetCode);
    if (ipcRet < 0)
    {
        MCPD_TRACE(MCPD_TRC_ERR, "OMCI_IGMP_ADMISSION_CONTROL failed, ipcRet=%d, retCode=%d",
                   ipcRet, *pRetCode);
        rv = MCPD_RET_GENERR;
    }
    else
    {
        MCPD_TRACE(MCPD_TRC_INFO, "OMCI_IGMP_ADMISSION_CONTROL ok");
        rv = MCPD_RET_OK;
    }

    return rv;
} /* mcpd_send_omcid_igmp_msg */

#endif

