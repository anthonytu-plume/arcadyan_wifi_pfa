/*
 * <:copyright-BRCM:2017:proprietary:standard
 *
 *    Copyright (c) 2017 Broadcom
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
/******************************************************************************
 Filename: cmdlist_driver.c
           This file implements the Command List Driver
******************************************************************************/

#include "cmdlist_arch.h"

#if defined(CONFIG_BCM_CMDLIST_GPE)
#include "rdpa_api.h"
#endif

#if defined(CONFIG_BCM_CMDLIST_XPE)
#include "rdpa_cmd_list.h"
#endif

#include "cmdlist.h"
#if defined(__KERNEL__)
#include <linux/bcm_skb_defines.h>
#endif

#if defined(CONFIG_BCM_CMDLIST_XPE) && !defined(XPE_PACKET_MODIFICATION)
#error CONFIG_BCM_CMDLIST_XPE is defined but firmware is built for GPE
#elif defined(CONFIG_BCM_CMDLIST_GPE) && defined(XPE_PACKET_MODIFICATION)
#error CONFIG_BCM_CMDLIST_GPE is defined but firmware is built for XPE
#endif

cmdlist_hooks_t cmdlist_hooks_g;
uint32_t cmdlist_err_stats[CMDLIST_MAX_RET_CODES];

#define CMDLIST_RETURN(_ret)                            \
    do {                                                \
        int idx = -(_ret);                              \
        if(idx >= 0 && idx < CMDLIST_MAX_RET_CODES)     \
        {                                               \
            cmdlist_err_stats[idx]++;                   \
        }                                               \
        return (_ret);                                  \
    } while(0)

#define CMDLIST_RET_CODE_STATS(_ret)  cmdlist_err_stats[-(_ret)]

static int cmdlist_tx_adjust_check(int tx_adjust)
{
#if defined(CONFIG_BCM_CMDLIST_XPE)
    /* Every builder below (ucast / l2_ucast / fpe) hands the caller a full-width int tx_adjust that
     * reaches the Runner flow context as a signed 8-bit field, so an out-of-range header delta is
     * silently truncated by the caller and becomes indistinguishable from a legal one downstream.
     * Validate here, at the single public boundary, while the value still has full width. */
    if((tx_adjust < RDPA_CMD_LIST_TX_ADJUST_MIN) || (tx_adjust > RDPA_CMD_LIST_TX_ADJUST_MAX))
    {
        __logError("tx_adjust %d out of range [%d..%d]", tx_adjust,
                   RDPA_CMD_LIST_TX_ADJUST_MIN, RDPA_CMD_LIST_TX_ADJUST_MAX);

        return CMDLIST_RET_ERR_UNSUPPORTED;
    }
#endif
    return CMDLIST_RET_OK;
}

int __init cmdlist_construct(void);
void __exit cmdlist_destruct(void);

/*******************************************************************************
 *
 * Helper Functions
 *
 *******************************************************************************/

int __isTxWlanPhy(Blog_t *blog_p)
{
    return (blog_p->tx.info.phyHdrType == BLOG_WLANPHY);
}

uint32_t __buildBrcmTagType2(Blog_t *blog_p)
{
    int switch_port;
    int switch_queue;
    uint32_t tag;

    if(cmdlist_hooks_g.brcm_tag_info)
    {
        cmdlist_hooks_g.brcm_tag_info(blog_p, &switch_port, &switch_queue);
    }
    else
    {
        switch_port = LOGICAL_PORT_TO_PHYSICAL_PORT(blog_p->tx.info.channel);
        switch_queue = blog_bcmmark_get_q_prio(blog_p);
    }

    tag = (BRCM_TAG2_EGRESS | (switch_queue << 10)) << 16;
    tag |= (uint16_t)(1 << switch_port);

    return tag;
}

uint32_t cmdlist_get_btag(Blog_t *blog_p, cmdlist_brcm_tag_t brcm_tag_type,
                          uint8_t *brcmTagAction_p)
{
    uint32_t brcmTag = 0;

    *brcmTagAction_p = BRCM_TAG_ACTION_NONE;

    /* Broadcom Tag */
    if(CMDLIST_BRCM_TAG_RX_TX == brcm_tag_type)
    {
        if(blog_p->rx.info.phyHdrType == BLOG_ENETPHY)
        {
            /* Rx: ETH */
            if(__isRxEnetWanPort(blog_p))
            {
                /* Rx: ETH WAN */
                if(blog_p->tx.info.phyHdrType == BLOG_ENETPHY)
                {
                    /* ETH WAN -> ETH LAN: Insert BRCM Tag */
                    *brcmTagAction_p = BRCM_TAG_ACTION_INSERT;
                }
            }
            else
            {
                /* Rx: ETH LAN */
                if(blog_p->tx.info.phyHdrType == BLOG_ENETPHY)
                {
                    if(__isTxEnetWanPort(blog_p) && 
                       !__isEnetBondedLanWanPort(blog_p->tx.info.channel)) /* LAN/WLAN to ENET-WAN */
                    {
                        /* ETH LAN -> ETH WAN: Remove BRCM Tag */
                        *brcmTagAction_p = BRCM_TAG_ACTION_REMOVE;

                        /* Blog L2 headers contains Rx BRCM Tag, but not Tx BRCM Tag,
                           so initial txAdjust computation has already accounted for this */
                    }
                    else
                    {
                        /* ETH LAN -> ETH LAN: Replace BRCM Tag */
                        *brcmTagAction_p = BRCM_TAG_ACTION_REPLACE;
                    }
                }
            }
        }
        else
        {
            /* Rx: DSL */
            if(blog_p->tx.info.phyHdrType == BLOG_ENETPHY)
            {
                if(!__isTxEnetWanPort(blog_p))
                {
                    /* DSL WAN -> ETH LAN: Insert BRCM Tag */
                    *brcmTagAction_p = BRCM_TAG_ACTION_INSERT;
                }
            }
        }
    }

    if(CMDLIST_BRCM_TAG_TX == brcm_tag_type)
    {
        if(blog_p->tx.info.phyHdrType == BLOG_ENETPHY)
        {
            /* ANY -> ETH LAN: Insert BRCM Tag */
            *brcmTagAction_p = BRCM_TAG_ACTION_INSERT;
        }
    }

    switch(*brcmTagAction_p)
    {
        case BRCM_TAG_ACTION_INSERT:
        case BRCM_TAG_ACTION_REPLACE:
        {
            brcmTag = __buildBrcmTagType2(blog_p);
            break;
        }
        case BRCM_TAG_ACTION_REMOVE:
            brcmTag = 0;
            break;

        default:
            brcmTag = 0;
            break;
    }

    __logInfo("\nGet_btag: btag_action=%u, brcmTag 0x%08x\n", *brcmTagAction_p, brcmTag);
    return brcmTag;
}


/*******************************************************************************
 *
 * API
 *
 *******************************************************************************/

int cmdlist_bind(cmdlist_hooks_t *hooks_p)
{
    cmdlist_hooks_g.ipv6_addresses_table_add = hooks_p->ipv6_addresses_table_add;
    cmdlist_hooks_g.ipv4_addresses_table_add = hooks_p->ipv4_addresses_table_add;
    cmdlist_hooks_g.brcm_tag_info = hooks_p->brcm_tag_info;

    CMDLIST_RETURN(CMDLIST_RET_OK);
}

void cmdlist_unbind(void)
{
    memset(&cmdlist_hooks_g, 0, sizeof(cmdlist_hooks_t));
}

void cmdlist_init(uint32_t *cmd_list_p, uint32_t cmd_list_length_max,
                  uint32_t cmd_list_start_offset)
{
    cmdlist_init_bin(cmd_list_p, cmd_list_length_max, cmd_list_start_offset);
}

int cmdlist_ucast_create(Blog_t *blog_p, cmdlist_cmd_target_t target,
                         BCM_HwAccelPrepend_t *prepend_p, void **buffer_pp,
                         cmdlist_brcm_tag_t brcm_tag, int *tx_adjust_p)
{
    int ret;

    if(blog_p->fpe_enabled)
        ret = cmdlist_fpe_create_bin(blog_p, target,
                                       brcm_tag, tx_adjust_p);
    else
        ret = cmdlist_ucast_create_bin(blog_p, target, prepend_p,
                                       buffer_pp, brcm_tag, tx_adjust_p);

    if(!ret)
    {
        ret = cmdlist_tx_adjust_check(*tx_adjust_p);
    }

    if(!ret)
    {
        ret = cmdlist_cmd_end_bin();
        if(ret != 0)
        {
            __logInfo("Could not cmdlist_cmd_end_bin");
        }
    }

    CMDLIST_RETURN(ret);
}

int cmdlist_l2_ucast_create(Blog_t *blog_p, cmdlist_cmd_target_t target,
                            BCM_HwAccelPrepend_t *prepend_p, void **buffer_pp,
                            cmdlist_brcm_tag_t brcm_tag, int *tx_adjust_p)
{
    int ret;

    /* FPE cmdlist support both L2_ucast and L3_ucast */
    if(blog_p->fpe_enabled)
    {
        ret = cmdlist_fpe_create_bin(blog_p, target,
                                     brcm_tag, tx_adjust_p);
    }
    /* For L2GRE_terminated_flow, use ucast cmdlist which has GRE cmdlist */
    else if(blog_p->is_inner_flow && RX_GRE(blog_p))
    {
        __logInfo("cmdlist_l2_ucast: L2GRE terminated, use ucast cmdlist");
        ret = cmdlist_ucast_create_bin(blog_p, target, prepend_p,
                                       buffer_pp, brcm_tag, tx_adjust_p);
    }
    /* For L2GRE_originating_flow, use L3_ucast cmdlist */
    else if((TG2in4UP(blog_p) || TG2in6UP(blog_p)) && !PT(blog_p))
    {
        __logInfo("cmdlist_l2_ucast: L2GRE originating, use ucast cmdlist");
        ret = cmdlist_ucast_create_bin(blog_p, target, prepend_p,
                                       buffer_pp, brcm_tag, tx_adjust_p);
    }
    /* Vxlan_L2 and other normal L2 flows */
    else
    {
        ret = cmdlist_l2_ucast_create_bin(blog_p, target, prepend_p,
                                          buffer_pp, brcm_tag, tx_adjust_p);
    }

    if(!ret)
    {
        ret = cmdlist_tx_adjust_check(*tx_adjust_p);
    }

    if(!ret)
    {
        ret = cmdlist_cmd_end_bin();
        if(ret != 0)
        {
            __logInfo("Could not cmdlist_cmd_end_bin");
        }
    }

    CMDLIST_RETURN(ret);
}

int cmdlist_get_length(int *data_length_p)
{
    return cmdlist_get_length_bin(data_length_p);
}

void cmdlist_dump(uint32_t *cmd_list_p, int length32)
{
    cmdlist_dump_bin(cmd_list_p, length32);
}

void cmdlist_dump_partial(void)
{
    cmdlist_dump_partial_bin();
}

uint32_t cmdlist_print_stats(void *sf)
{
    uint32_t bytes = 0;

    CMDLIST_STATS_PRINT(sf, bytes, "CMDLIST Stats:\n");
    CMDLIST_STATS_PRINT(sf, bytes, "Success        : %u\n",CMDLIST_RET_CODE_STATS(CMDLIST_RET_OK));
    CMDLIST_STATS_PRINT(sf, bytes, "Errors         : %u\n",CMDLIST_RET_CODE_STATS(CMDLIST_RET_ERR));
    CMDLIST_STATS_PRINT(sf, bytes, "Unsupported    : %u\n",CMDLIST_RET_CODE_STATS(CMDLIST_RET_ERR_UNSUPPORTED));
    CMDLIST_STATS_PRINT(sf, bytes, "Overflow       : %u\n",CMDLIST_RET_CODE_STATS(CMDLIST_RET_ERR_OVERFLOW));
    CMDLIST_STATS_PRINT(sf, bytes, "Invalid Target : %u\n",CMDLIST_RET_CODE_STATS(CMDLIST_RET_ERR_INV_TARGET));

    return bytes;
}

/*******************************************************************************
 *
 * Driver
 *
 *******************************************************************************/
static void __init cmdlist_err_stats_init(void)
{
    memset(cmdlist_err_stats, 0, sizeof(cmdlist_err_stats));
}

int __init cmdlist_construct(void)
{
    int ret;

    bcmLog_setLogLevel(BCM_LOG_ID_CMDLIST, BCM_LOG_LEVEL_ERROR);

    cmdlist_unbind();

#if defined(CONFIG_BCM_CMDLIST_GPE)
    {
#if (defined(BCM63158)) || defined(BCM63146) || defined(BCM6813)
        int target_ddr_supported = 0;
#else
        int target_ddr_supported = 1;
#endif
        cmdlist_config_bin(RDPA_CMD_LIST_PACKET_BUFFER_OFFSET,
                           RDPA_CMD_LIST_PACKET_HEADER_OFFSET,
                           RDPA_CMD_LIST_HEADROOM,
                           target_ddr_supported);
    }
#else // SPE and XPE
    cmdlist_config_bin(0, 0, 0, 0);
#endif

    ret = cmdlist_buffer_construct();

    cmdlist_err_stats_init();

    bcm_print("Broadcom Command List Driver v1.0\n");

    return ret;
}

void __exit cmdlist_destruct(void)
{
    cmdlist_buffer_destruct();
}

module_init(cmdlist_construct);
module_exit(cmdlist_destruct);

EXPORT_SYMBOL(cmdlist_init);
EXPORT_SYMBOL(cmdlist_ucast_create);
EXPORT_SYMBOL(cmdlist_l2_ucast_create);
EXPORT_SYMBOL(cmdlist_get_length);
EXPORT_SYMBOL(cmdlist_bind);
EXPORT_SYMBOL(cmdlist_unbind);
EXPORT_SYMBOL(cmdlist_dump);
EXPORT_SYMBOL(cmdlist_dump_partial);
EXPORT_SYMBOL(cmdlist_buffer_free);
EXPORT_SYMBOL(cmdlist_print_stats);
EXPORT_SYMBOL(cmdlist_get_btag);

MODULE_DESCRIPTION("Broadcom Command List Driver");
MODULE_VERSION("v1.0");

MODULE_LICENSE("Proprietary");
