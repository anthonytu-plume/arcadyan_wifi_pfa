/*
 * <:copyright-BRCM:2026:proprietary:standard
 * 
 *    Copyright (c) 2026 Broadcom 
 *    All Rights Reserved
 * 
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 * 
 *  Except as expressly set forth in the Authorized License,
 * 
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 * 
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 * 
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 */
/*
*******************************************************************************
* File Name  : crossbow_blog.h
*
* Description: This file contains the Crossbow BLOG API
*
*******************************************************************************
*/

#ifndef __CROSSBOW_BLOG_H__
#define __CROSSBOW_BLOG_H__

#define __dump_blog(_blog_p)                    \
    BCM_LOGCODE(                                \
        if(isLogDebug)                          \
        {                                       \
            blog_dump((_blog_p));               \
            bcm_print("\n");                    \
        } )

#define __dump_cmdlist(_cmdList)                                        \
    BCM_LOGCODE(                                                        \
        if(isLogDebug)                                                  \
        {                                                               \
            bcm_print("\n********** Command List **********\n");        \
            cmdlist_dump((_cmdList), CMDLIST_CMD_LIST_SIZE_MAX_32);     \
        } )

#define CROSSBOW_RX_WLAN(_blog_p) ( (_blog_p)->rx.info.phyHdrType == BLOG_WLANPHY )

#define CROSSBOW_TX_WLAN(_blog_p) ( (_blog_p)->tx.info.phyHdrType == BLOG_WLANPHY )

#define CROSSBOW_RX_ENET(_blog_p) ( (_blog_p)->rx.info.phyHdrType == BLOG_ENETPHY )

#define CROSSBOW_TX_ENET(_blog_p) ( (_blog_p)->tx.info.phyHdrType == BLOG_ENETPHY )

#define CROSSBOW_TX_SPU_US(_blog_p) ( (_blog_p)->tx.info.phyHdrType == BLOG_SPU_US )
#define CROSSBOW_TX_SPU_DS(_blog_p) ( (_blog_p)->tx.info.phyHdrType == BLOG_SPU_DS )
#define CROSSBOW_RX_SPU_US(_blog_p) ( (_blog_p)->rx.info.phyHdrType == BLOG_SPU_US )
#define CROSSBOW_RX_SPU_DS(_blog_p) ( (_blog_p)->rx.info.phyHdrType == BLOG_SPU_DS )

#define CROSSBOW_RX_ENET_LAN(_blog_p)                                   \
    ( CROSSBOW_RX_ENET(_blog_p) && !crossbow_is_enet_wan_port((_blog_p)->rx.info.channel) )

#define CROSSBOW_TX_ENET_LAN(_blog_p)                                   \
    ( CROSSBOW_TX_ENET(_blog_p) && !crossbow_is_enet_wan_port((_blog_p)->tx.info.channel) )

#define CROSSBOW_RX_ENET_WAN(_blog_p)                                   \
    ( CROSSBOW_RX_ENET(_blog_p) && crossbow_is_enet_wan_port((_blog_p)->rx.info.channel) )

#define CROSSBOW_TX_ENET_WAN(_blog_p)                                   \
    ( CROSSBOW_TX_ENET(_blog_p) && crossbow_is_enet_wan_port((_blog_p)->tx.info.channel) )

static inline int crossbow_is_enet_wan_port(uint32_t logicalPort)
{
    bcmFun_t *enetIsWanPortFun = bcmFun_get(BCM_FUN_ID_ENET_IS_WAN_PORT);

    BCM_ASSERT(enetIsWanPortFun);

    return enetIsWanPortFun(&logicalPort);
}

int crossbow_ucast_ipv4_addresses_table_add(Blog_t *blog_p,
                                            uint32_t *table_sram_address_p);

int crossbow_ucast_wlan_egress_port(Blog_t *blog_p, int *egress_port_p);

int crossbow_ucast_wlan_egress_queue(Blog_t *blog_p, crossbow_classifier_flow_t *flow_p);

int crossbow_ucast_wlan_ingress_port(Blog_t *blog_p);

int crossbow_ucast_brcm_tag_get(crossbow_classifier_flow_t *flow_p,
                                cmdlist_brcm_tag_t *brcm_tag_p);

int crossbow_ucast_common_flow_set(Blog_t *blog_p, crossbow_classifier_flow_t *flow_p,
                                   crossbow_rsb_flow_type_t flow_type,
                                   crossbow_rsb_flow_tuple_info_t *flow_info_p);

int crossbow_ucast_activate(Blog_t *blog_p, crossbow_flow_key_t *flow_key_p,
                            BCM_HwAccelPrepend_t *prepend_p);

int crossbow_ucast_deactivate(crossbow_flow_key_t flow_key);

int crossbow_ucast_l2_activate(Blog_t *blog_p, crossbow_flow_key_t *flow_key_p,
                               BCM_HwAccelPrepend_t *prepend_p);

int crossbow_ucast_l2_deactivate(crossbow_flow_key_t flow_key);

int crossbow_mcast_activate(Blog_t *blog_p, crossbow_flow_key_t *flow_key_p);

int crossbow_mcast_deactivate(crossbow_flow_key_t flow_key);

int crossbow_activate(Blog_t *blog_p, uint32_t *flow_index_p, uint32_t key_in);

int crossbow_refresh(uint32_t fhw_tuple, uint32_t *packets_p, uint64_t *octets_p);

void crossbow_blog_status(struct seq_file *s);

int crossbow_blog_construct(void);

void crossbow_blog_destruct(void);

#endif /* __CROSSBOW_BLOG_H__ */
