/*
* <:copyright-BRCM:2014:proprietary:standard
* 
*    Copyright (c) 2014 Broadcom 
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


#include "rdd.h"
#include "rdd_common.h"
#include "rdp_common.h"
#include "rdd_mirroring.h"
#include "rdp_cpu_ring.h"
#include "rdp_mm.h"

#if defined(DQM_MINI_FPM_MODE)
#include "rdp_drv_xpm.h"
#endif

#ifdef DCL_SUPPORT
#include "rdp_drv_dcl.h"
#endif

#include "rdpa_dhd_helper_basic.h"

void rdd_mirroring_set_rx(rdd_mirroring_cfg_t *rdd_mirroring_cfg)
{
    RDD_BTRACE("Configuring RDD mirroring: rx_dst_queue = %d, rx_dst_vport = %d\n", rdd_mirroring_cfg->rx_dst_queue, (uint16_t)rdd_mirroring_cfg->rx_dst_vport);
    if ((uint16_t)rdd_mirroring_cfg->rx_dst_vport == RDD_CPU_MIRROR_VPORT)
    {
        rdd_mirroring_cfg->rx_dst_queue = __RDD_QM_QUEUE_CPU_RX_NORMAL__;
    }
    RDD_MIRRORING_DESCRIPTOR_DST_QUEUE_WRITE_G(rdd_mirroring_cfg->rx_dst_queue,
        RDD_RX_MIRRORING_CONFIGURATION_ADDRESS_ARR, 0);
    RDD_MIRRORING_DESCRIPTOR_DST_VPORT_WRITE_G(rdd_mirroring_cfg->rx_dst_vport,
        RDD_RX_MIRRORING_CONFIGURATION_ADDRESS_ARR, 0);
#if defined(RDP_UFC) && defined(CONFIG_BCM_TCONT)
    if (rdd_mirroring_cfg->rx_gem != (uint8_t)-1 && rdd_mirroring_cfg->rx_gem_en)
    {
        RDD_MIRRORING_DESCRIPTOR_RX_GEM_EN_WRITE_G(rdd_mirroring_cfg->rx_gem_en,
            RDD_RX_MIRRORING_CONFIGURATION_ADDRESS_ARR, 0);
        RDD_MIRRORING_DESCRIPTOR_RX_GEM_WRITE_G(rdd_mirroring_cfg->rx_gem,
            RDD_RX_MIRRORING_CONFIGURATION_ADDRESS_ARR, 0);
    }
    else
    {
        RDD_MIRRORING_DESCRIPTOR_RX_GEM_EN_WRITE_G(0,
            RDD_RX_MIRRORING_CONFIGURATION_ADDRESS_ARR, 0);
        RDD_MIRRORING_DESCRIPTOR_RX_GEM_WRITE_G(0,
            RDD_RX_MIRRORING_CONFIGURATION_ADDRESS_ARR, 0);
    }
#elif defined(RDP_UFC)
    RDD_MIRRORING_DESCRIPTOR_RX_GEM_EN_WRITE_G(0,
        RDD_RX_MIRRORING_CONFIGURATION_ADDRESS_ARR, 0);
    RDD_MIRRORING_DESCRIPTOR_RX_GEM_WRITE_G(0,
        RDD_RX_MIRRORING_CONFIGURATION_ADDRESS_ARR, 0);
#endif
}

void rdd_mirroring_set_tx(rdd_mirroring_cfg_t *rdd_mirroring_cfg)
{
#if (CHIP_VER < RDP_GEN_100) /* CRDP-TODO SWBCACPE-71598 */
    int32_t core_id = ALL_DS_CORES; /* all cores */
    uint8_t enable = IS_MIRRORING_CFG(rdd_mirroring_cfg->tx_dst_queue);
#ifdef CONFIG_MIRROR_MAX_PKT_SIZE
    uint16_t tx_truncate_size = rdd_mirroring_cfg->tx_truncate_size;
#endif

    if (enable) {
    if (rdd_mirroring_cfg->tx_dst_vport == RDD_CPU_MIRROR_VPORT)
    {
        rdd_mirroring_cfg->tx_dst_queue = __RDD_QM_QUEUE_CPU_RX_NORMAL__;
    }
        RDD_MIRRORING_DESCRIPTOR_DST_QUEUE_WRITE_G(rdd_mirroring_cfg->tx_dst_queue,
            RDD_TX_MIRRORING_CONFIGURATION_ADDRESS_ARR, 0);
        RDD_MIRRORING_DESCRIPTOR_DST_VPORT_WRITE_G(rdd_mirroring_cfg->tx_dst_vport,
            RDD_TX_MIRRORING_CONFIGURATION_ADDRESS_ARR, 0);
    
#if defined(MULTIPLE_BBH_TX_LAN)
        core_id = rdd_mirroring_cfg->core_id;
#endif
    
        if (rdd_mirroring_cfg->tx_mirror_type == MIRROR_OF_LAN)
        {
            RDD_BTRACE("Configuring RDD LAN mirroring: src_tx_bbh_queue_id = %d, tx_dst_queue = %d\n",
                rdd_mirroring_cfg->src_tx_bbh_queue_id, rdd_mirroring_cfg->tx_dst_queue);
        }
        else if ((rdd_mirroring_cfg->wlan_radio_idx >= 0) && (rdd_mirroring_cfg->wlan_radio_idx < RDPA_MAX_DHD_OFFL_RADIOS))
        {
            RDD_DHD_POST_COMMON_RADIO_ENTRY_DST_VPORT_WRITE_G(rdd_mirroring_cfg->tx_dst_vport, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, rdd_mirroring_cfg->wlan_radio_idx);
            RDD_DHD_POST_COMMON_RADIO_ENTRY_DST_QUEUE_WRITE_G(rdd_mirroring_cfg->tx_dst_queue, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, rdd_mirroring_cfg->wlan_radio_idx);
#ifdef CONFIG_MIRROR_MAX_PKT_SIZE
            if (!tx_truncate_size)
                tx_truncate_size = MIRRORING_DEF_DISABLE_TRUNCATION_SIZE; /* dont truncate */
            RDD_DHD_POST_COMMON_RADIO_ENTRY_TX_MIRROR_TRUNCATE_WRITE_G(tx_truncate_size, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, rdd_mirroring_cfg->wlan_radio_idx);
#endif
            RDD_BTRACE("Configuring RDD WLAN mirroring: tx_dst_queue = %d\n", rdd_mirroring_cfg->tx_dst_queue);
        }
        else
        {
            RDD_BTRACE("Configuring RDD WAN mirroring: tx_dst_queue = %d\n", rdd_mirroring_cfg->tx_dst_queue);
        }
    }

    rdd_mirroring_set_tx_src_en(rdd_mirroring_cfg->tx_mirror_type == MIRROR_OF_LAN, 
                                rdd_mirroring_cfg->wlan_radio_idx, 
                                rdd_mirroring_cfg->src_tx_bbh_queue_id, 
                                core_id, 
                                enable);
#endif
}

void rdd_mirror_tx_disable(void)
{
#if (CHIP_VER < RDP_GEN_100) /* CRDP-TODO - SWBCACPE-71598 */
    int bbh_id;

    /* Tx mirror enable bit in general configuration is used for WAN only (EPON task) */
    /* for other ports bit is tested in DHD or BBH configurations. Should not set it for LAN/WLAN !!! */

    for (bbh_id = 0; bbh_id < RDD_DS_TM_BBH_QUEUE_TABLE_SIZE; bbh_id++)
        rdd_mirroring_set_tx_src_en(1, -1, bbh_id, ALL_DS_CORES, 0);

    rdd_mirroring_set_tx_src_en(0, -1, 0, ALL_DS_CORES, 0); /* clear wan tx mirror cfg */

    RDD_MIRRORING_DESCRIPTOR_DST_QUEUE_WRITE_G(0, RDD_TX_MIRRORING_CONFIGURATION_ADDRESS_ARR, 0);
    RDD_MIRRORING_DESCRIPTOR_DST_VPORT_WRITE_G(0, RDD_TX_MIRRORING_CONFIGURATION_ADDRESS_ARR, 0);
   
    {
        int wlan_radio_idx;
        for (wlan_radio_idx = 0;  wlan_radio_idx < RDPA_MAX_DHD_OFFL_RADIOS; wlan_radio_idx++)
        {
            rdd_mirroring_set_tx_src_en(0, wlan_radio_idx, 0, ALL_DS_CORES, 0); /* clear wan dhd mirror cfg */
            RDD_DHD_POST_COMMON_RADIO_ENTRY_DST_VPORT_WRITE_G(0, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, wlan_radio_idx);
            RDD_DHD_POST_COMMON_RADIO_ENTRY_DST_QUEUE_WRITE_G(0, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, wlan_radio_idx);
        }
    }

    RDD_BTRACE("Disabling RDD TX mirroring\n");
#endif
}

#if (CHIP_VER < RDP_GEN_100) /* CRDP-TODO SWBCACPE-71598 */
static uint32_t rdd_mirroring_get_tm_addr(int32_t core_id, int i, bdmf_boolean is_emac)
{
    uint32_t addr;

#if defined(TM_CORE_LOAD_BALANCING)
    if (is_emac && IS_DS_TM_RUNNER_IMAGE(i) && (core_id == ALL_DS_CORES || core_id == i))
    {
        addr = RDD_DS_TM_BBH_QUEUE_TABLE_ADDRESS_ARR[i];
    }
#if defined(BCM63146)
    else if (is_emac && get_runner_idx(us_tm_runner_image) == i)
    {
        /* DSL is bbh_queue 0..15, eth starts from 16 */
        addr = RDD_US_TM_BBH_QUEUE_TABLE_ADDRESS_ARR[i] + RDD_US_CHANNEL_OFFSET_ETHWAN * sizeof(BBH_QUEUE_DESCRIPTOR_STRUCT);
    }
#endif
    else if (get_runner_idx(us_tm_runner_image) == i)
    {
        addr = RDD_US_TM_BBH_QUEUE_TABLE_ADDRESS_ARR[i];
    }
    else
        addr = INVALID_TABLE_ADDRESS;
#else
    if (is_emac)
    {
        addr = (IS_DS_TM_RUNNER_IMAGE(i) && (core_id == ALL_DS_CORES || core_id == i)) ?
                RDD_DS_TM_BBH_QUEUE_TABLE_ADDRESS_ARR[i] : INVALID_TABLE_ADDRESS;
    }
    else
    {
        addr = (get_runner_idx(us_tm_runner_image) == i) ?
                RDD_US_TM_BBH_QUEUE_TABLE_ADDRESS_ARR[i] : INVALID_TABLE_ADDRESS;
    }
#endif

    return addr;
}
#endif

static inline void rdd_mirroring_get_wan_bbh_queue_index_range(uint8_t *start, uint8_t *stop)
{
#if defined(BCM63146)
        /* DSL is bbh_queue 0..15, eth starts from 16 */
        *start = RDD_US_CHANNEL_OFFSET_DSL;
        *stop = RDD_US_CHANNEL_OFFSET_ETHWAN;
#elif defined(BCM6813)
        *start = RDD_US_CHANNEL_OFFSET_TCONT;
        *stop = RDD_US_CHANNEL_OFFSET_TCONT_END;
#else
        *start = 0;
        *stop = RDD_BBH_QUEUE_TABLE_SIZE;
#endif
}

void rdd_mirroring_set_tx_src_en(bdmf_boolean is_lan, int wlan_radio_idx, uint32_t src_tx_bbh_queue_id, int32_t core_id, bdmf_boolean mirror_enable)
{
#if (CHIP_VER < RDP_GEN_100) /* CRDP-TODO SWBCACPE-71598 */
    int i;
    uint32_t RDD_BBH_QUEUE_TM_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

    if (is_lan)
    {
        for (i = 0; i < NUM_OF_RUNNER_CORES; i++)
        {
            /* invalidate all not relevant cores, is_lan = 1 */
            RDD_BBH_QUEUE_TM_ADDRESS_ARR[i] = rdd_mirroring_get_tm_addr(core_id, i, 1);
        }
        /* For LAN Configure mirroring only for target BBH */
        RDD_BBH_QUEUE_DESCRIPTOR_MIRRORING_EN_WRITE_G(mirror_enable,
            RDD_BBH_QUEUE_TM_ADDRESS_ARR, src_tx_bbh_queue_id);
    }
    else if ((wlan_radio_idx >= 0) && (wlan_radio_idx < RDPA_MAX_DHD_OFFL_RADIOS))
    {
#if defined(DQM_MINI_FPM_MODE)
        static void *dhd_minifpm_data_ptr;
        static bdmf_phys_addr_t dhd_minifpm_phys_addr;
        uint32_t num_of_tokens;
        bdmf_phys_addr_t phy_addr;
        void *data_ptr;
        uint32_t addr_l, addr_h;    

        if (!dhd_minifpm_data_ptr && mirror_enable)
        {
            num_of_tokens = drv_xpm_get_num_of_tokens();
            data_ptr = (void *)rdp_mm_aligned_alloc((num_of_tokens * sizeof(uint16_t)), &phy_addr);
            if (data_ptr)
            {
                memset(data_ptr, '\0', (num_of_tokens * sizeof(uint16_t)));
                dhd_minifpm_data_ptr = data_ptr;
                dhd_minifpm_phys_addr = phy_addr;
                __rdp_prepare_ptr_address_phys((uintptr_t)phy_addr, &addr_l, &addr_h);
                RDD_BYTES_4_BITS_WRITE_G(addr_l, RDD_DHD_MIRRORING_MINIFPM_PARAMS_ADDRESS_ARR, 0);
                RDD_BYTES_4_BITS_WRITE_G(addr_h, RDD_DHD_MIRRORING_MINIFPM_PARAMS_ADDRESS_ARR, 1);
            }
            else
            {
                BDMF_TRACE_ERR("Failed to allocate mini fpm ids array\n");
            }
        }
        else if (dhd_minifpm_data_ptr && !mirror_enable)
        {
            /* Sanity check SRAM against the PA cached at alloc time; never derive the VA from SRAM (RDD_PHYS_TO_VIRT is not valid for DMA allocations) */
            RDD_BYTES_4_BITS_READ_G(addr_l, RDD_DHD_MIRRORING_MINIFPM_PARAMS_ADDRESS_ARR, 0);
            RDD_BYTES_4_BITS_READ_G(addr_h, RDD_DHD_MIRRORING_MINIFPM_PARAMS_ADDRESS_ARR, 1);
            phy_addr = ((bdmf_phys_addr_t)addr_l) + (((bdmf_phys_addr_t)addr_h) << 32);
            WARN_ON(phy_addr != dhd_minifpm_phys_addr);

            rdp_mm_aligned_free(dhd_minifpm_data_ptr, (drv_xpm_get_num_of_tokens() * sizeof(uint16_t)));
            dhd_minifpm_data_ptr = NULL;
            dhd_minifpm_phys_addr = 0;
            RDD_BYTES_4_BITS_WRITE_G(0, RDD_DHD_MIRRORING_MINIFPM_PARAMS_ADDRESS_ARR, 0);
            RDD_BYTES_4_BITS_WRITE_G(0, RDD_DHD_MIRRORING_MINIFPM_PARAMS_ADDRESS_ARR, 1);
        }
#endif
        /* write enable */
        RDD_DHD_POST_COMMON_RADIO_ENTRY_TX_MIRRORING_EN_WRITE_G(mirror_enable, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, wlan_radio_idx);
    }
    else /* WAN mirroring */
    {
        uint8_t start, stop;
        for (i = 0; i < NUM_OF_RUNNER_CORES; i++)
        {
            /* invalidate all not relevant cores, is_lan = 0 (US) */
            RDD_BBH_QUEUE_TM_ADDRESS_ARR[i] = rdd_mirroring_get_tm_addr(core_id, i, 0);
        }

        rdd_mirroring_get_wan_bbh_queue_index_range(&start, &stop);
        for (i = start; i < stop; i++)
        {
            /* For WAN Configure mirroring only for all TCONTS/LLIDs */
            RDD_BBH_QUEUE_DESCRIPTOR_MIRRORING_EN_WRITE_G(mirror_enable,
                RDD_BBH_QUEUE_TM_ADDRESS_ARR, i);
        }
    }
#endif
}
