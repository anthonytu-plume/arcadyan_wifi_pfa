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


#ifndef _RDD_DHD_HELPER_H
#define _RDD_DHD_HELPER_H



#include "rdd_dhd_helper_basic.h"
#include "rdp_cpu_ring.h"
#include "rdp_drv_rnr.h"
#include "rdp_drv_proj_cntr.h"
#include "rdp_drv_xpm.h"
#include "rdp_drv_qm.h"
#include "rdp_mm.h"
#include "rdd_init.h"

#define RDPA_DHD_PCAP_RING_SIZE 2048

/** CPU ring type */
typedef enum {
    rdpa_dhd_cpu_tx = 0,           /**< CPU Tx Post ring */
    rdpa_dhd_cpu_tx_cmpl = 1,      /**< Tx Complete ring */
    rdpa_dhd_cpu_pcap_tx = 2,      /**< PCAP Tx ring */
    rdpa_dhd_cpu_pcap_rx = 3,      /**< PCAP Rx ring */
    /* fwspc rings numbers assumed to be consecutive for easy access */
    rdpa_dhd_cpu_fwspc_in_req = 4, /**< FWSPC SPC_IN request  (S2H: CPU->Runner) */
    rdpa_dhd_cpu_fwspc_in_cnf = 5, /**< FWSPC SPC_IN response (H2S: Runner->CPU) */
    rdpa_dhd_cpu_fwspc_out_req = 6,/**< FWSPC SPC_OUT request (S2H: CPU->Runner) */
    rdpa_dhd_cpu_fwspc_out_cnf = 7,/**< FWSPC SPC_OUT response(H2S: Runner->CPU) */
} rdpa_dhd_ring_type_t;

/* Number of FWSPC SPC rings per radio (in-req, in-cnf, out-req, out-cnf) */
#define RDPA_DHD_FWSPC_RINGS_PER_RADIO   4

void rdd_dhd_get_offload_cfg(void);
void rdd_dhd_hw_cfg(DHD_HW_CONFIGURATION_STRUCT *dhd_hw_config);
void rdd_dhd_helper_aqm_params_set(uint32_t radio_idx, uint8_t enable, uint8_t period, uint16_t target, uint16_t alpha, uint16_t beta);
void rdd_dhd_helper_aqm_params_get(uint32_t radio_idx, uint8_t *enable, uint8_t *period, uint16_t *target, uint16_t *alpha, uint16_t *beta);
void rdd_dhd_helper_l4s_params_set(uint32_t radio_idx, uint8_t enable, uint8_t l4s_weight, uint8_t classic_weight, uint8_t l_mark_threshold, uint8_t coupling_factor);
void rdd_dhd_helper_l4s_params_get(uint32_t radio_idx, uint8_t *enable, uint8_t *l4s_weight, uint8_t *classic_weight, uint8_t *l_mark_threshold, uint8_t *coupling_factor);
void rdd_dhd_complete_ring_init(uint32_t radio_idx, ring_descriptor_t  *descriptor, bdmf_phys_addr_t phy_addr);
void rdd_dhd_cpu_tx_post_ring_init(uint32_t radio_idx, ring_descriptor_t  *descriptor, bdmf_phys_addr_t phy_addr);
void rdd_dhd_pcap_tx_ring_init(uint32_t radio_idx, ring_descriptor_t  *descriptor, bdmf_phys_addr_t phy_addr);
void rdd_dhd_pcap_rx_ring_init(uint32_t radio_idx, ring_descriptor_t  *descriptor, bdmf_phys_addr_t phy_addr);
/* FWSPC (definitions built under FWSPC_SUPPORT; prototypes declared unconditionally) */
void rdd_dhd_fwspc_ring_init(uint32_t radio_idx, rdpa_dhd_ring_type_t ring_type, ring_descriptor_t *descriptor, bdmf_phys_addr_t phy_addr);
int rdd_dhd_fwspc_cfg_interrupts(uint32_t radio_idx, uint8_t int_id);
void rdd_dhd_fwspc_static_config_set(uint32_t radio_idx, uint32_t pcie_dma_h32);

int dhd_get_fr_cache_data(DHD_FLOW_RING_CACHE_CTX_ENTRY_STRUCT *cache_info, DHD_AUX_INFO_CACHE_ENTRY_STRUCT *aux_info,
                          uint32_t radio_idx, uint32_t item_idx);

extern dpi_params_t *p_dpi_cfg;
extern DHD_HW_CONFIGURATION_STRUCT g_dhd_hw_config;

/* Waking up TX complete or RX complete threads */
static inline void rdd_dhd_helper_wakeup(uint32_t radio_idx, bdmf_boolean is_tx_complete)
{
  if (is_tx_complete)
      rdp_runner_cpu_task_wakeup(get_runner_idx(dhd_complete_runner_image), DHD_TX_COMPLETE_0_THREAD_NUMBER + g_dhd_hw_config.radio_to_db_idx_map[radio_idx]);
   else
      rdp_runner_cpu_task_wakeup(get_runner_idx(dhd_complete_runner_image), DHD_RX_COMPLETE_0_THREAD_NUMBER + g_dhd_hw_config.radio_to_db_idx_map[radio_idx]);
}

#endif /* _RDD_DHD_HELPER_H */

