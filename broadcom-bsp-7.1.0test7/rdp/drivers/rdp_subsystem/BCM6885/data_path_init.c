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

#include "data_path_init.h"
#include "data_path_init_common.h"
#ifndef RDP_SIM
#include <linux/bcm_log.h>
#endif
#include "rdp_drv_cnpl.h"
#include "rdp_drv_cntr.h"
#include "rdp_drv_rnr.h"
#include "rdp_drv_dis_reor.h"
#include "rdp_drv_bbh_rx.h"
#include "rdp_drv_bbh_tx.h"
#include "rdp_drv_natc.h"
#include "rdp_drv_sbpm.h"
#include "rdp_drv_tcam.h"
#include "rdd_dhd_helper_basic.h"
#include "rdd_natc.h"
#include "rdp_drv_qm.h"
#include "rdp_drv_fpm.h"
#include "rdp_drv_gsu.h"
#include "rdp_drv_bkpt.h"
#include "xrdp_autogens.h"

#include "rdp_drv_hash.h"
#include "rdp_drv_pfb.h"
#include "xrdp_drv_crdp_egr_bbh_tx_ag.h"


#include "rdd_runner_proj_defs.h"
#include "rdd_data_structures_auto.h"
#include "drv_tm_global.h"
#include "hw_defs.h"
#include "rdd_image_macros.h"
#include "rdd_ghost_reporting.h"

#ifdef RDP_SIM
#include "sim_support.h"
#else
#include "rdp_mm.h"
#endif

/* Hash configuration */
hash_lkup_tbl_cfg_cntxt_cfg lkup_tbl_cfg_cntxt_cfg[HASH_TABLES_CFG_NUM] = {};
hash_mask mask[HASH_TABLES_CFG_NUM] = {};

static bdmf_error_t drv_pfb_qm_init(void);
static bdmf_error_t drv_pfb_reprocessing_init(void);
static bdmf_error_t data_path_pfb_lan_config(dpi_params_t *dpi_params);
static bdmf_error_t data_path_pfb_wan_config(rdd_mac_type mac_type);
static int data_path_natc_key_mask_cfg(int tbl_idx, natc_table_cfg_t *p_tbl_cfg);
static bdmf_error_t _rdp_aqm_control_init(void);
#if ((!defined(RDP_SIM))  && (!defined(CONFIG_BRCM_QEMU)))
static __attribute__((unused))  int data_path_init_pwr_up(void);
#endif
static int data_path_dispatcher_reorder_init(void);
static uint32_t _fpm_init_ex(dpi_params_t *dpi_params);
#if defined(CONFIG_BRCM_QEMU) 
static void write_to_direct_address(uint32_t physical_addr, uint32_t val);
#endif
#if defined(CONFIG_BRCM_SMC_BASED) && defined(CONFIG_BRCM_SMC_BOOT)
extern int bcm_rpc_ba_notify_runner_load_sram_done(void);
#endif

typedef struct _tmgroup_entry_s
{
    tmgroup_id_e                tmgroup_id;
    port_state_e                port_state;
    rdpa_port_type              port_type;
    SLIST_ENTRY(_tmgroup_entry_s) next_member;
    SLIST_HEAD(member_list_head, _tmgroup_entry_s) member_list_head;
    struct _tmgroup_entry_s*      parent_tmgroup_entry;
    /* list of fields that we included on OLT but not yet used on ONU:
       bcmolt_rdp_port_index     port_index;
       uint32_t                  member_cnt;
       bcmolt_rdp_eligible_state eligible_state;
       bdmf_rdp_port_speed     actual_port_speed;
       bcmolt_rdp_mac_type_e     mac_type;
    */
} _tmgroup_entry_s;

#define TMGROUP_ENTRY_POOL_SIZE (TMGROUP_SIZE)


dpi_params_t *p_dpi_cfg;
FPM_GLOBAL_CFG_STRUCT g_fpm_hw_cfg;

int bbh_rx_channels[BBH_RX_NUM_OF_BLOCKS];

/* for now only bb_rx_id is configured\relevant*/
port_mapping_t emac_port_mapping[]=
    /* bb_rx_id                               / bbh_tx_id  / bb_tx_id    / port_index_map / tx_rnr / core  / viq /tm_ds/ TM  / TM            / port name */
    /*                                        /            / bb_tx_id    / bbh_queue      / core   / index /     /idx  / idx / identity      /           */
    {{BB_ID_BBHRX0_INGPIPE0_INGRESS0_HALF0_ID, 0,           0,              0,               12,    2,      0,   2,     0,     TM_ETH_PORTS_0,   "QGPHY0", NO_PATTERN_MATCH_MASK}, //0
     {BB_ID_BBHRX0_INGPIPE0_INGRESS0_HALF0_ID, 0,           0,              1,               12,    2,      0,   2,     0,     TM_ETH_PORTS_1,   "QGPHY1", NO_PATTERN_MATCH_MASK}, //1
     {BB_ID_BBHRX0_INGPIPE0_INGRESS0_HALF0_ID, 0,           0,              2,               12,    2,      0,   2,     0,     TM_ETH_PORTS_2,   "QGPHY2", NO_PATTERN_MATCH_MASK}, //2
#if ((!defined(RDP_SIM)) && !defined(CONFIG_BCM_QEMU_SIM))
     {BB_ID_BBHRX0_INGPIPE0_INGRESS0_HALF0_ID, 0,           0,              3,               12,    2,      0,   2,     0,     TM_ETH_PORTS_3,   "QGPHY2", NO_PATTERN_MATCH_MASK}, //3
     {BB_ID_BBHRX0_INGPIPE0_INGRESS0_HALF0_ID, 0,           0,              4,               12,    2,      0,   2,     0,     TM_ETH_PORTS_4,   "QGPHY2", NO_PATTERN_MATCH_MASK}, //4
#else
     {BB_ID_BBHRX0_INGPIPE0_INGRESS0_HALF0_ID, 0,           0,              2,               12,    2,      0,   2,     0,     TM_ETH_PORTS_3,   "QGPHY2", NO_PATTERN_MATCH_MASK}, //3
     {BB_ID_BBHRX0_INGPIPE0_INGRESS0_HALF0_ID, 0,           0,              2,               12,    2,      0,   2,     0,     TM_ETH_PORTS_4,   "QGPHY2", NO_PATTERN_MATCH_MASK}, //4
#endif
    };

port_mapping_t pon_port_mapping[]=
    {{BB_ID_BBHRX0_INGPIPE1_INGRESS0_HALF0_ID, 0,           0,              0,                0,    0,      0,   0,     1,      TM_PON_DSL_AE,      "PON", PON_PATTERN_MATCH_MASK}};


phy_tmgroup_egress_map_s phy_tmgroup_egress_map[TMGROUP_SIZE] = {};
static _tmgroup_entry_s _tmgroup_entry_pool[TMGROUP_ENTRY_POOL_SIZE] = {};

uint32_t port_vport_mapping[rdpa_port_type__num_of][PROJ_DEFS_NUMBER_OF_VPORTS] =
                                {[rdpa_port_emac][rdpa_emac0] = RDD_LAN0_VPORT
                                ,[rdpa_port_emac][rdpa_emac1] = RDD_LAN1_VPORT
                                ,[rdpa_port_emac][rdpa_emac2] = RDD_LAN2_VPORT
                                ,[rdpa_port_emac][rdpa_emac3] = RDD_LAN3_VPORT
                                ,[rdpa_port_emac][rdpa_emac4] = RDD_LAN4_VPORT
                                };

rdd_bbh_rx port_bbh_mapping[rdpa_port_type__num_of][PROJ_DEFS_NUMBER_OF_VPORTS] =
                                {[rdpa_port_emac][rdpa_emac0] = BBH_RX_LAN,
                                [rdpa_port_emac][rdpa_emac1] = BBH_RX_LAN,
                                [rdpa_port_emac][rdpa_emac2] = BBH_RX_LAN,
                                [rdpa_port_emac][rdpa_emac3] = BBH_RX_LAN,
                                [rdpa_port_emac][rdpa_emac4] = BBH_RX_LAN,

                                [rdpa_port_gpon][0] = BBH_RX_WAN,
                                [rdpa_port_xgpon][0] = BBH_RX_WAN,
                                [rdpa_port_epon][0] = BBH_RX_WAN,
                                [rdpa_port_emac_ae][0] = BBH_RX_WAN,
                                [rdpa_port_xepon][0] = BBH_RX_WAN,
                                [rdpa_port_hsp][0] = BBH_RX_WAN,
                                [rdpa_port_gspon][0] = BBH_RX_WAN,
                                [rdpa_port_xepon][0] = BBH_RX_WAN,
                                };



/* list of pattern match profiles, each having up to 8 pattern match rules */
bbh_rx_pattern_match_profile bbh_rx_pattern_match_profile_array[][BBH_RX_PATTERN_MATCH_NUM] = {
    /* BBH_RX_PATTERN_MATCH_PROFILE_ID_0 - used by WAN port */
    {
        /* BBH_RX_PATTERN_MATCH_IDX_0 */ {DISP_REOR_VIQ_1_PON_EXCLUSIVE, BDMF_TRUE, ETHER_TYPE_OFFSET, {PATTERN_EPON_OAM_DATA, 0}, {PATTERN_EPON_OAM_MASK, 0}, DISPATCHER_GROUP_DIRECT_FLOWS},
        /* BBH_RX_PATTERN_MATCH_IDX_1 */ {DISP_REOR_VIQ_1_PON_EXCLUSIVE, BDMF_TRUE, ETHER_TYPE_OFFSET, {PATTERN_MPCP_DATA,     0}, {PATTERN_MPCP_MASK,     0}, DISPATCHER_GROUP_DIRECT_FLOWS},
        /* BBH_RX_PATTERN_MATCH_IDX_2 */ {DISPATCHER_CHAN_VIQ_IDX_UNUSED},
        /* BBH_RX_PATTERN_MATCH_IDX_3 */ {DISPATCHER_CHAN_VIQ_IDX_UNUSED},
        /* BBH_RX_PATTERN_MATCH_IDX_4 */ {DISPATCHER_CHAN_VIQ_IDX_UNUSED},
        /* BBH_RX_PATTERN_MATCH_IDX_5 */ {DISPATCHER_CHAN_VIQ_IDX_UNUSED},
        /* BBH_RX_PATTERN_MATCH_IDX_6 */ {DISPATCHER_CHAN_VIQ_IDX_UNUSED},
        /* BBH_RX_PATTERN_MATCH_IDX_7 */ {DISPATCHER_CHAN_VIQ_IDX_UNUSED},
    },
};

typedef struct _extra_viq_map {
    bbh_rx_pattern_match_profile_id_e pattern_match_profile_id;
} _extra_viq_map;


/* mapping from each of the 3 bbh_rx/dispatcher blocks to a pattern match profile */
_extra_viq_map bbh_rx_extra_viq_map[] = {
        {BBH_RX_PATTERN_MATCH_PROFILE_ID_NOT_SET}, /* LAN BBH_RX*/
        {BBH_RX_PATTERN_MATCH_PROFILE_ID_0},       /* WAN BBH_RX*/
        {BBH_RX_PATTERN_MATCH_PROFILE_ID_NOT_SET}, /* REPROCESSING*/
};

static uint16_t _data_path_bbh_rx_chan_pattern_match_viq_mask_get(uint8_t bbh_id, uint8_t pattern_match_filter_mask);

/* configure set of pattern match rules per bbh rx block */
static bdmf_error_t _data_path_bbh_rx_pattern_match_filter_config(uint8_t bbh_id, bcmos_bool reset)
{
    bdmf_error_t rc = BDMF_ERR_OK;

    if (bbh_rx_extra_viq_map[bbh_id].pattern_match_profile_id == BBH_RX_PATTERN_MATCH_PROFILE_ID_NOT_SET)
        return rc;
    else
    {
        bbh_rx_pattern_match_profile* profile = bbh_rx_pattern_match_profile_array[bbh_rx_extra_viq_map[bbh_id].pattern_match_profile_id];
        rc = drv_bbh_rx_pattern_match_filter_config(bbh_id, profile, reset);
    }

    return rc;
}


uint32_t bbh_rh_port_to_viq_mapping[BBHRX_2_LINKED_BBHTX_TOTAL] = {DISP_REOR_VIQ_2_IPTV,
                                                           DISP_REOR_VIQ_2_MIRROR,
                                                        DISP_REOR_VIQ_2_CPU_TX_FORWARD};

void *natc_mem_end_addr;
int32_t natc_mem_available_size;        
dsptchr_config dsptchr_cfg = {};          


static void _phy_tmgroup_map_init(void)
{
    int tmgroup_id;
    int k;
#define NUM_TO_FILL 8
    phy_tmgroup_egress_map_s  to_fill[NUM_TO_FILL] = {
        /* tmgroup_id           is_phy, multi_root, bbh_tx_chan_id, bbh_tx_local_port_id,   gsu_id, egress_default_port_profile_id */
         { TMGROUP_LAN0,            1,          0,              0,                    0,                 0, EGRESS_PORT_PROFILE_NNI_50GBPS },
         { TMGROUP_LAN1,            1,          0,              0,                    1,                 1, EGRESS_PORT_PROFILE_NNI_50GBPS },
         { TMGROUP_LAN2,            1,          0,              0,                    2,                 2, EGRESS_PORT_PROFILE_NNI_50GBPS },
         { TMGROUP_LAN3,            1,          0,              0,                    3,                 3, EGRESS_PORT_PROFILE_NNI_50GBPS },
         { TMGROUP_LAN4,            1,          0,              0,                    4,                 4, EGRESS_PORT_PROFILE_NNI_50GBPS },
         { TMGROUP_WAN0,            1,          1,              1,                    0,                 5, EGRESS_PORT_PROFILE_NNI_50GBPS },
         { TMGROUP_CPU0,            1,          1,              2, BBHTX_2_CHANNEL_CPU0,    CPU_RX_GSU_IDX, EGRESS_PORT_PROFILE_NNI_50GBPS },
         { TMGROUP_SERVICE_Q,       1,          0,      /*N/A*/ 0,            /*N/A*/ 0, SERVICE_Q_GSU_IDX, EGRESS_PORT_PROFILE_NNI_50GBPS }

    };
    
    for (tmgroup_id = 0; tmgroup_id < TMGROUP_SIZE; tmgroup_id++)
    {
        phy_tmgroup_egress_map[tmgroup_id].gsu_id     = INVALID_GSU_ID;
        phy_tmgroup_egress_map[tmgroup_id].tmgroup_id = tmgroup_id;
    }

    for (k=0; k< NUM_TO_FILL; k++){
        phy_tmgroup_egress_map[to_fill[k].tmgroup_id] = to_fill[k];
    }
}

#define NUM_OF_PFBS_COPY 6
static bdmf_error_t drv_pfb_qm_init(void)
{
    int pfb_index;
    /* QM_CM PFB */
    /* The order of the regs is: 3 PFB-BBHTX-DS -> 3 PFB-QM-DS 
        (need to configure only the PFBs in the QM, the ones in the BBHTX will
        get credits from the QMs) 
        Note ingress is enabled by default - egress must be enabled during the confiugration
    */

    for (pfb_index = 0;  pfb_index < NUM_OF_PFBS_COPY; pfb_index++)
    {
        if (pfb_index >= NUM_OF_PFBS_COPY/2)
        {
            crdp_ds_cmn_pfb_cfg_egr pfb_cfg_egr = {};
            
            ag_drv_crdp_ds_cmn_pfb_cfg_egr_get(pfb_index, 0, &pfb_cfg_egr);
            pfb_cfg_egr.fifo_en = 1;
            pfb_cfg_egr.cr_rep_gran = 0; // align init wiht Noam's python script
            ag_drv_crdp_ds_cmn_pfb_cfg_egr_set(pfb_index, 0, &pfb_cfg_egr);
        }
    }
    return 0;
}

static bdmf_error_t drv_pfb_reprocessing_init(void)
{
    /*IPTV
    pfb_id 2
    channel 0
    my_ch_addr = 0;
    ing_ch_addr = 0;
    ing_bb_id = 2;
    if_width = 2;
    */

    drv_pfb_ing_egress_set(PFB_REPROCESSING, 0, 0, 2, PFB_WIDTH_256);

    /* TX mirror
    pfb_id 2
    channel 1
    my_ch_addr = 1;
    ing_ch_addr = 1;
    ing_bb_id = 2;
    if_width = 2;*/

    drv_pfb_ing_egress_set(PFB_REPROCESSING, 1, 1, 2, PFB_WIDTH_256);

    /*ABS 
    pfb_id 2
    channel 2
    my_ch_addr = 2;
    ing_ch_addr = 2;
    ing_bb_id = 2;
    if_width = 2;
    */
    drv_pfb_ing_egress_set(PFB_REPROCESSING, 2, 2, 2, PFB_WIDTH_256);
    return 0;
}

static bdmf_error_t data_path_pfb_lan_config(dpi_params_t *dpi_params)
{
    if (dpi_params->port_profiles[PORT_REG_SLAN0].port_enable)
    {
        /*
        (SLAN 0 50G\25G\10G)
        pfb_id 0
        channel 0
        my_ch_addr = 0;
        ing_ch_addr = 0; - PM50_0
        ing_bb_id = 7;
        if_width = 2;
        */
        drv_pfb_ing_egress_set(PFB_LAN, 0, 0, 7, PFB_WIDTH_256);
    }

    if (dpi_params->port_profiles[PORT_REG_SLAN1].port_enable)
    {
        /*
        (SLAN 1 50G\25G\10G)
        pfb_id 0
        channel 1
        my_ch_addr = 1;
        ing_ch_addr = 1; - PM50_1
        ing_bb_id = 7;
        if_width = 2;
        */
        drv_pfb_ing_egress_set(PFB_LAN, 1, 1, 7, PFB_WIDTH_256);
    }
    

    if (dpi_params->port_profiles[PORT_REG_QLAN0].port_enable)
    {
        /*
        QLAN0 10G or less
        pfb_id 0
        channel 1
        my_ch_addr = 1;
        ing_ch_addr = 0;
        ing_bb_id = 6; - PM10_0
        if_width = 2;
        */
        drv_pfb_ing_egress_set(PFB_LAN, 1, 0, 6, PFB_WIDTH_256);
    }

    if (dpi_params->port_profiles[PORT_REG_QLAN1].port_enable)
    {
        /*
        QLAN1 10G or less
        pfb_id 0
        channel 2
        my_ch_addr = 2;
        ing_ch_addr = 1;
        ing_bb_id = 6;
        if_width = 2;
        */
        drv_pfb_ing_egress_set(PFB_LAN, 2, 1, 6, PFB_WIDTH_256);
    }

    if (dpi_params->port_profiles[PORT_REG_QLAN2].port_enable)
    {
        /*
        QLAN2 10G or less
        pfb_id 0
        channel 3
        my_ch_addr = 3;
        ing_ch_addr = 2;
        ing_bb_id = 6;
        if_width = 2;
        */
        drv_pfb_ing_egress_set(PFB_LAN, 3, 2, 6, PFB_WIDTH_256);
    }

    if (dpi_params->port_profiles[PORT_REG_QLAN3].port_enable)
    {
        /*
        QLAN3 10G or less
        pfb_id 0
        channel 4
        my_ch_addr = 4;
        ing_ch_addr = 3;
        ing_bb_id = 6; - PM10_0
        if_width = 2;
        */
        drv_pfb_ing_egress_set(PFB_LAN, 4, 3, 6, PFB_WIDTH_256);
    }
    
    return 0;
}

static bdmf_error_t data_path_pfb_wan_config(rdd_mac_type mac_type)
{
    switch (mac_type)
    {
        case MAC_TYPE_AE:      /*< Active Ethernet */
            /*
            set ingress crdp pfb
            pfb_id 1
            channel 0
            my_ch_addr = 0;
            ing_ch_addr = 0;
            ing_bb_id = 8;
            if_width = 2;*/
            drv_pfb_ing_egress_set(PFB_WAN, 0, 0, 8, PFB_WIDTH_256);
            return 0;

        case MAC_TYPE_GSPON:   /*< 25G GS-PON */
        case MAC_TYPE_HSP:     /*< 50G HSP */
        case MAC_TYPE_GEPON:   /*< 25G GEPON - new type, need to use it?*/
#ifndef RDP_SIM
            bdmf_trace("PFB-crdp\n");
#endif
            /* this is WAN50 case
                set ingress crdp pfb
                pfb_id 1
                channel 0
                my_ch_addr = 0;
                ing_ch_addr = 0;
                ing_bb_id = 9;
                if_width = 1;
            */
            drv_pfb_ing_egress_set(PFB_WAN, 0, 0, 9, PFB_WIDTH_128);

            /* set 2 egress channels
            first:
            pfb_id 1
            channel 0
            my_ch_addr = 0;
            ing_ch_addr = 1;
            ing_bb_id = 9;
            if_width = 1;

            second:
            pfb_id 1
            channel 1
            my_ch_addr = 1;
            ing_ch_addr = 2;
            ing_bb_id = 9;
            if_width = 1;
            */

            drv_pfb_egr_egress_set(PFB_WAN, 0, 1, 9, PFB_WIDTH_128);
            drv_pfb_egr_egress_set(PFB_WAN, 1, 2, 9, PFB_WIDTH_128);
            return 0;

        case MAC_TYPE_GPON:    /*< 1G PON is it suppurted in redwood?*/
        case MAC_TYPE_XGPON:   /*< 10G XG-PON/XGS-PON */
        case MAC_TYPE_EPON:    /*< EPON 10G and less */
        case MAC_TYPE_XEPON:
            /*
            WAN10 XGS mode
            ingress crdp pfb:
            pfb_id 1
            channel 0
            my_ch_addr = 0;
            ing_ch_addr = 0;
            ing_bb_id = 10;
            if_width = 1;
            */

            drv_pfb_ing_egress_set(PFB_WAN, 0, 0, 10, PFB_WIDTH_128);

            /* egress 2 channels :
            1:
            pfb_id 1
            channel 0
            my_ch_addr = 0;
            ing_ch_addr = 1;
            ing_bb_id = 10;
            if_width = 1;

            2:
            pfb_id 1
            channel 1
            my_ch_addr = 1;
            ing_ch_addr = 2;
            ing_bb_id = 10;
            if_width = 1;*/

            drv_pfb_egr_egress_set(PFB_WAN, 0, 1, 10, PFB_WIDTH_128);
            drv_pfb_egr_egress_set(PFB_WAN, 1, 2, 10, PFB_WIDTH_128);
            return 0;

        default:
            /* not WAN configuration, do nothing*/
            return 0;
    }
}

#ifndef RDP_SIM
static int data_path_pfb_wan_config_hook(void *context)
{
    rdpa_port_type wan_type = (rdpa_port_type)(long)context;
    rdd_mac_type mac_type;

    switch (wan_type)
    {
    case rdpa_port_gpon:
        mac_type = MAC_TYPE_GPON;
        break;
    case rdpa_port_epon:
        mac_type = MAC_TYPE_EPON;
        break;
    case rdpa_port_xgpon:
        mac_type = MAC_TYPE_XGPON;
        break;
    case rdpa_port_xepon:
        mac_type = MAC_TYPE_XEPON;
        break;
    case rdpa_port_emac:
        mac_type = MAC_TYPE_AE;
        break;
    case rdpa_port_gspon:
        mac_type = MAC_TYPE_GSPON;
        break;
    case rdpa_port_hsp:
        mac_type = MAC_TYPE_HSP;
        break;
    case rdpa_port_gepon:
        mac_type = MAC_TYPE_GEPON;
        break;
    default:
        return 0;
    }

    return data_path_pfb_wan_config(mac_type);
}
#endif

uint32_t data_path_init_fiber(rdd_mac_type mac_type, rdpa_speed_type speed)
{
    int rc;

    if (mac_type == MAC_TYPE_AE)
    {
        drv_bbh_rx_set_mac_type(BBH_RX_WAN, 0, BBH_RX_MAC_TYPE_ONU_NNI_WAN);
    }
    else if (mac_type == MAC_TYPE_XEPON)
    {
        drv_bbh_rx_set_mac_type(BBH_RX_WAN, 0, BBH_RX_MAC_TYPE_OLT_25G_EPON);
    }
    else
    {
        drv_bbh_rx_set_mac_type(BBH_RX_WAN, 0, BBH_RX_MAC_TYPE_ONU_ITU_WITH_TS);
    }

    if (mac_type == MAC_TYPE_GSPON || mac_type == MAC_TYPE_HSP || mac_type == MAC_TYPE_GEPON || mac_type == MAC_TYPE_XEPON)
    {
        ag_drv_crdp_egr_bbh_tx_per_port_configurations_gem_en_init_set(BBHTX_ID_WAN, 1);
        ag_drv_crdp_egr_bbh_tx_per_port_configurations_gem_trns_init_set(BBHTX_ID_WAN, 1);
    }


    rdd_mac_type_cfg(mac_type);
    /* Enable ghost\dbr reporting */
    rdd_ghost_reporting_mac_type_init(mac_type);
    rc = rdd_ghost_reporting_timer_set();

    /* EPON match patterns are set by default in case of GPON/HSP reset them */
    {
        if (mac_type == MAC_TYPE_GPON || mac_type == MAC_TYPE_XGPON || 
            mac_type == MAC_TYPE_HSP || mac_type == MAC_TYPE_GSPON)
        {
            int32_t i;
            for (i = 0; i < BBH_RX_CHN_NUM_WAN; i++)
            {             
                uint8_t pattern_match_filter_mask = pon_port_mapping[i].pattern_match_filter_mask; /*pon_port_mapping emac_port_mapping*/

                if (PON_PATTERN_MATCH_MASK == pattern_match_filter_mask)
                {
                    uint16_t pattern_match_viq_mask = _data_path_bbh_rx_chan_pattern_match_viq_mask_get(BBH_RX_WAN, pattern_match_filter_mask);
                    rc = rc ? rc : drv_bbh_rx_channel_pattern_match_enable(BBH_RX_WAN, i, pattern_match_filter_mask, pattern_match_viq_mask, IS_DISABLE);
                }
            }
        }
    }

    return rc;
}

uint32_t data_path_init_gbe(rdpa_emac wan_emac)
{
    if (wan_emac == EMAC_ID_AE)
    {
        /* handle pfb for WAN, in case not WAN, it wont do anything*/
        data_path_pfb_wan_config(MAC_TYPE_AE);
        drv_bbh_rx_set_mac_type(BBH_RX_WAN, 0, BBH_RX_MAC_TYPE_ONU_NNI_WAN);
    }
    else
    {
        /* GBE*/
        drv_bbh_rx_set_mac_type(BBH_RX_LAN, wan_emac, BBH_RX_MAC_TYPE_NNI);
    }
    
    return 0;    
}

uint32_t runner_enable(void)
{
    return 0;
}

static int data_path_natc_key_mask_cfg(int tbl_idx, natc_table_cfg_t *p_tbl_cfg)
{
    natc_key_mask key_mask_16_byte = NATC_16BYTE_KEY_MASK;

    /* Table specific exceptions */
    switch (tbl_idx)
    {
        case NATC_TBL_IDX_CT:
#if !(IS_ENABLED(CONFIG_BCM_HW_FIREWALL))
            break;;
#endif

        case NATC_TBL_IDX_L3:
        case NATC_TBL_IDX_L2:
        case NATC_TBL_IDX_MCAST:
            memcpy(&p_tbl_cfg->mask, &key_mask_16_byte, sizeof(natc_key_mask));
            bdmf_trace("%s:%d:tbl_idx = %d, tbl_size = %d\n", __func__, __LINE__,
                       tbl_idx, p_tbl_cfg->tbl_size);
            break;

        default:
            /* Error */
            BDMF_TRACE_ERR("Invalid NATC table %d\n",tbl_idx);
            return BDMF_ERR_INTERNAL;
    }
    return 0;
}

static int _data_path_natc_program_mem_cfg(uint16_t dyn_prog_sec_addr, uint8_t dyn_prog_sec_size)
{
    int rc;

    BUG_ON(!dyn_prog_sec_size);
    /* bacif configuration is set globaly for all cores with start thread and base address of image 6 task 6 (multicast)
     * although only image 6 will be using offsets 6 and 7 of the XPE dynamic memory */
    rc = ag_drv_bac_if_bacif_block_bacif_configurations_prgrm_m_prm_set(BACIF_0_NATC_ID,
        (dyn_prog_sec_addr * 4) >> 3, MULTICAST_PROCESSING_START_TASK,
        (dyn_prog_sec_size * 4) >> 3, 1);
    rc = rc ? rc : ag_drv_bac_if_bacif_block_bacif_configurations_prgrm_m_prm_set(BACIF_1_NATC_ID,
        (dyn_prog_sec_addr * 4) >> 3, MULTICAST_PROCESSING_START_TASK,
        (dyn_prog_sec_size * 4) >> 3, 1);

    rc = ag_drv_bac_if_bacif_block_bacif_configurations_prgrm_m_prm_set(BACIF_2_NATC_ID,
        (dyn_prog_sec_addr * 4) >> 3, MULTICAST_PROCESSING_START_TASK,
        (dyn_prog_sec_size * 4) >> 3, 1);
    rc = rc ? rc : ag_drv_bac_if_bacif_block_bacif_configurations_prgrm_m_prm_set(BACIF_3_NATC_ID,
        (dyn_prog_sec_addr * 4) >> 3, MULTICAST_PROCESSING_START_TASK,
        (dyn_prog_sec_size * 4) >> 3, 1);

    return rc;
}

#if IS_ENABLED(CONFIG_BCM_HW_FIREWALL)
static int _data_path_natc_init_ct_tbl(natc_config_t *cfg, rdd_natc_tbl_idx tbl_idx, natc_table_cfg_t *tbl_cfg, dpi_params_t *my_dpi_cfg)
{
    int rc = BDMF_ERR_OK;
    ddr_nat_table_size_t tbl_size;
    uint32_t attempt_tbl_size;
    uint32_t tbl_entry_size = 48; /* total_len_48B */
    int found = 0;

    for (tbl_size = ddr_size_256k; tbl_size > ddr_size_32k; tbl_size--)
    {
        attempt_tbl_size =  _calc_natc_tbl_size(tbl_entry_size, NATC_DEFAULT_BIN_SIZE, tbl_size);
        if (my_dpi_cfg->ddos_tables_mem_size >= attempt_tbl_size)
        {
            found = 1;
            break;
        }
    }

    if (!found)
    {
        bdmf_trace ("failed to allocate ddos tables memory, avil_mem =0x%x, required = 0x%x\n", my_dpi_cfg->ddos_tables_mem_size, attempt_tbl_size);
        return BDMF_ERR_NOMEM;
    }

    /* Found the suitable match */
    tbl_cfg->tbl_size = tbl_size;

    if (my_dpi_cfg->ddos_tables_mem_size - attempt_tbl_size)
    {
        bdmf_trace ("Wastage (%u Bytes) of DDoS table memory allocated_mem =0x%x, required = 0x%x\n", 
                     my_dpi_cfg->ddos_tables_mem_size - attempt_tbl_size, my_dpi_cfg->ddos_tables_mem_size, attempt_tbl_size);
    }

    /* Setup ct_tbl configuration */
    tbl_cfg->key_len = key_len_16B;
    tbl_cfg->var_cntx = 0;
    tbl_cfg->non_cacheable = 0;
    tbl_cfg->bins = NATC_DEFAULT_BIN_SIZE;
    tbl_cfg->total_entry_len = total_len_48B;
    tbl_cfg->tbl_base_addr = my_dpi_cfg->rdp_ddr_ddos_tables_base_virt;

    rc = data_path_natc_key_mask_cfg(tbl_idx, tbl_cfg);
    if (rc)
        return rc;

    /* Build the table configuration */
    drv_natc_init_build_table_cfg(cfg, tbl_idx, tbl_cfg, my_dpi_cfg);

    return rc;
}
#endif

int data_path_natc_init(uint8_t natc_id, dpi_params_t *my_dpi_cfg)
{
    int rc = BDMF_ERR_OK;
    int tbl_idx;
    uint32_t natc_tbls_avail_mem;
    void *tbl_start_addr;
    natc_config_t cfg;
    natc_table_cfg_t tbl_cfg;
    natc_ddr_cfg_natc_ddr_size ddr_size; /* Filled and returned from ddr_size database */
    /* natc_ddr_cfg_total_len struct = tbl7 ... tbl0 */
    natc_ddr_cfg_total_len total_len =
                                    {.total_len_tbl0 = total_len_144B,
                                     .total_len_tbl1 = total_len_144B,
                                     .total_len_tbl2 = total_len_144B,
#if defined(BCM_PON_XRDP)
                                     .total_len_tbl3 = total_len_48B,
#else
                                     .total_len_tbl3 = total_len_48B,   /* CT_lookup table */
#endif
                                     .total_len_tbl4 = total_len_def,
                                     .total_len_tbl5 = total_len_def,
                                     .total_len_tbl6 = total_len_def,
                                     .total_len_tbl7 = total_len_def};
    uint32_t tbl_en_mask;

    natc_key_mask key_mask_16_byte = NATC_16BYTE_KEY_MASK;

   if (natc_id == NATC_IDX_DS)
    {
        tbl_en_mask = (1 << NATC_TBL_IDX_L3) | (1 << NATC_TBL_IDX_L2) | (1 << NATC_TBL_IDX_MCAST) | (1 << NATC_TBL_IDX_CT);

#if !(IS_ENABLED(CONFIG_BCM_HW_FIREWALL))
        tbl_en_mask &= ~(0x1 << NATC_TBL_IDX_CT);
#endif
    }
    else
    {
        tbl_en_mask = (1 << NATC_TBL_IDX_L3) | (1 << NATC_TBL_IDX_L2);
    }

    /* Memory for DHD-Offload Backup Queues comes from Runner-Tables-Memory */
    natc_tbls_avail_mem = my_dpi_cfg->rnr_tables_mem_size - RDD_DHD_BACKUP_QUEUE_MEM_SIZE;

#ifdef DQM_MINI_FPM_MODE
    natc_tbls_avail_mem -= MINI_FPM_DQM_DDR_SEGMENT_SIZE;
#endif

    drv_natc_basic_cfg_init(natc_id, &cfg, tbl_en_mask);

#if IS_ENABLED(CONFIG_BCM_HW_FIREWALL)
    if (natc_id == NATC_CT)
    {
        /* Configure CT_tbl separately as ddr memory comes from its own allocation */
        rc = _data_path_natc_init_ct_tbl(&cfg, NATC_TBL_IDX_CT, &tbl_cfg, my_dpi_cfg);
        if (rc)
            return rc;
    }
#endif

    if (drv_natc_tbl_database_get_tbl_size(&ddr_size, &total_len, tbl_en_mask, natc_tbls_avail_mem))
    {
        bdmf_trace("cant allocate natc tables, no memory\n");
        return BDMF_ERR_NOMEM;
    }
    /* Assign the start address for the first table */
    tbl_start_addr = my_dpi_cfg->rdp_ddr_rnr_tables_base_virt;


    /* we have 2 NATC TBL sizes, 1) RDD_NATC_NUM_TABLES and
     * 2) NATC_MAX_TABLES_NUM.  1) is a project/software defined value that
     * indicates how many tables that we intend to use, but 2) is the real
     * HW supported value.  As long as 1) <= 2), then we can support it.
     * In 6GEN platforms, 1) = 4 and 2) = 8.
     */
    for (tbl_idx = 0; tbl_idx < RDD_NATC_NUM_TABLES; tbl_idx++)
    {
        if ((cfg.tbl_en_mask & (0x1 << tbl_idx)) == 0)
            continue;

        /* Setup default configuration */
        tbl_cfg.key_len = key_len_16B;
#if defined(USE_NATC_VAR_CONTEXT_LEN)
        tbl_cfg.var_cntx = 1;
#else
            tbl_cfg.var_cntx = 0;
#endif
        tbl_cfg.non_cacheable = 0;
        tbl_cfg.tbl_size = _natc_tbl_ddr_size_enum(tbl_idx, &ddr_size);
        tbl_cfg.bins = NATC_DEFAULT_BIN_SIZE;
        tbl_cfg.total_entry_len = _natc_tbl_entry_size_enum(tbl_idx, &total_len);
        tbl_cfg.tbl_base_addr = tbl_start_addr;


        /* Skip CT_tbl since: 1, if NO CT; 2, has CT but configured via DDOS mem */
        if (tbl_idx ==  NATC_TBL_IDX_CT)
            continue;

        rc = data_path_natc_key_mask_cfg(tbl_idx, &tbl_cfg);
        if (rc)
            return rc;


        /* Build the table configuration */
        drv_natc_init_build_table_cfg(&cfg, tbl_idx, &tbl_cfg, my_dpi_cfg);

        /* Update table start address for next table */

        if (tbl_idx == NATC_TBL_IDX_L3)
        {
            cfg.tbl_cfg[tbl_idx].memory_shared_mask = 1 << NATC_TBL_IDX_L2;
        }
        else if (tbl_idx == NATC_TBL_IDX_L2)
        {
            cfg.tbl_cfg[tbl_idx].memory_shared_mask = 1 << NATC_TBL_IDX_L3;
        }

        /* skip moving start address for the first table, so first
         * 2 tables share the same starting address */
        if (tbl_idx >= NATC_TBL_IDX_L2)
        {
            tbl_start_addr = (uint8_t*)tbl_start_addr + cfg.tbl_cfg[tbl_idx].key_tbl_size + cfg.tbl_cfg[tbl_idx].res_tbl_size;
        }
        bdmf_trace("Flow table[%d]:\t\tkey(size@phy_addr) = %d@0x%px, res(size@phy_addr) = %d@0x%px\n",
                   tbl_idx, cfg.tbl_cfg[tbl_idx].key_tbl_size,
                   (void *)cfg.tbl_cfg[tbl_idx].phy_addr.key,
                   cfg.tbl_cfg[tbl_idx].res_tbl_size,
                   (void *)cfg.tbl_cfg[tbl_idx].phy_addr.res);
    }


    /* marks end of NATC memory */
    natc_mem_end_addr = tbl_start_addr;
    natc_mem_available_size = my_dpi_cfg->rnr_tables_mem_size - (int32_t)((uintptr_t)natc_mem_end_addr - (uintptr_t)my_dpi_cfg->rdp_ddr_rnr_tables_base_virt);
    if (natc_mem_available_size < 0)
    {
        bdmf_trace ("failed to allocate natc tables memory, natc_mem_available_size =0x%x\n", natc_mem_available_size);
        return BDMF_ERR_NOMEM;
    }
#ifdef DQM_MINI_FPM_MODE
    natc_mem_available_size -= MINI_FPM_DQM_DDR_SEGMENT_SIZE;
    if (natc_mem_available_size < 0)
    {
        bdmf_trace ("failed to allocate mini fpm tables memory, natc_mem_available_size =0x%x\n",
            natc_mem_available_size);
        return BDMF_ERR_NOMEM;
    }
#endif

    /* DHD backup fifo starting addr is (natc_mem_end_addr + 0x1000) & !0xfff
     * so there are some padding used in between NATC table and that table */
    my_dpi_cfg->rnr_tables_mem_used = (int32_t)((((uintptr_t)natc_mem_end_addr + 0x1000) & ~0xfff) - (uintptr_t)my_dpi_cfg->rdp_ddr_rnr_tables_base_virt);
    if (natc_mem_available_size > RDD_DHD_BACKUP_QUEUE_MEM_SIZE_EXT)
        my_dpi_cfg->rnr_tables_mem_used += RDD_DHD_BACKUP_QUEUE_MEM_SIZE_EXT;
    else
        my_dpi_cfg->rnr_tables_mem_used += RDD_DHD_BACKUP_QUEUE_MEM_SIZE;

#ifdef DQM_MINI_FPM_MODE
    my_dpi_cfg->rnr_tables_mem_used += MINI_FPM_DQM_DDR_SEGMENT_SIZE;
#endif

    rc = ag_drv_natc_ddr_cfg_ddr_bins_per_bucket_0_set(natc_id, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE);
    rc = rc ? rc : ag_drv_natc_ddr_cfg_ddr_bins_per_bucket_1_set(natc_id, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE);
    rc = rc ? rc : ag_drv_natc_ddr_cfg_natc_ddr_size_set(natc_id, &ddr_size);
    rc = rc ? rc : ag_drv_natc_ddr_cfg_total_len_set(natc_id, &total_len);
    rc = rc ? rc : drv_natc_key_mask_set(natc_id, NATC_TBL_IDX_L3, 0, &key_mask_16_byte);
    rc = rc ? rc : drv_natc_key_mask_set(natc_id, NATC_TBL_IDX_L2, 0, &key_mask_16_byte);
    rc = rc ? rc : drv_natc_key_mask_set(natc_id, NATC_TBL_IDX_MCAST, 0, &key_mask_16_byte);
    rc = rc ? rc : _data_path_natc_program_mem_cfg(my_dpi_cfg->xpe_prog_addr, my_dpi_cfg->xpe_prog_size);
    rc = rc ? rc : drv_natc_flow_cntr_cfg(natc_id);
    rc = rc ? rc : drv_natc_init(natc_id, &cfg);
    return rc;
}

bdmf_boolean data_path_vport_is_physical_port(tmgroup_id_e tmgroup_id)
{
    return (bdmf_boolean)(phy_tmgroup_egress_map[tmgroup_id].is_phy);
}

bdmf_boolean data_path_vport_is_multi_root(tmgroup_id_e tmgroup_id)
{
    return (bdmf_boolean)(phy_tmgroup_egress_map[tmgroup_id].multi_root);
}

bdmf_boolean data_path_vport_is_valid(tmgroup_id_e tmgroup_id)
{
    return ((TMGROUP_FIRST <= tmgroup_id) && (tmgroup_id <= TMGROUP_LAST));
}

uint8_t data_path_get_bbh_tx_chan_id_by_vport_id(tmgroup_id_e tmgroup_id)
{
    return phy_tmgroup_egress_map[tmgroup_id].bbh_tx_chan_id;
}

uint8_t data_path_get_bbh_tx_local_port_id_by_vport_id(tmgroup_id_e tmgroup_id)
{
    return phy_tmgroup_egress_map[tmgroup_id].bbh_tx_local_port_id;
}

static bdmf_error_t _init_tmgroup_entry_pool(void)
{
    int i;
    for (i = 0; i < TMGROUP_ENTRY_POOL_SIZE; i++)
    {
        /* BDMF_TRACE_INFO("FUNCTION %s: Initialize vp[%2d].port_state = PORT_STATE_NOT_AVAILABLE_RDP_SYSTEM\n", __FUNCTION__, i); */
        _tmgroup_entry_pool[i].tmgroup_id   = i;
        /* _tmgroup_entry_pool[i].port_index = BCMOLT_RDP_PORT_INDEX_UNKNOWN; */
        _tmgroup_entry_pool[i].port_state = PORT_STATE_NOT_AVAILABLE_RDP_SYSTEM;
        _tmgroup_entry_pool[i].port_type  = rdpa_port_type_none;
        /* _tmgroup_entry_pool[i].eligible_state = BCMOLT_RDP_ELIGIBLE_STATE_USED; */
        /* _tmgroup_entry_pool[i].actual_port_speed = BCMOLT_RDP_PORT_SPEED_SPEED_NOT_SET; */
        /* _tmgroup_entry_pool[i].mac_type   = BCMOLT_RDP_MAC_TYPE_E_NOT_SET; */

    }

    return BCM_ERR_OK;
}

bdmf_boolean data_path_vport_is_configured(tmgroup_id_e tmgroup_id)
{
    return (_tmgroup_entry_pool[tmgroup_id].port_state == PORT_STATE_CONFIGURED);
}

void data_path_vport_port_state_set(tmgroup_id_e tmgroup_id, port_state_e port_state)
{
    _tmgroup_entry_pool[tmgroup_id].port_state = port_state;
}

rdpa_port_type data_path_vport_port_type_get(tmgroup_id_e tmgroup_id)
{
    return _tmgroup_entry_pool[tmgroup_id].port_type;
}

void data_path_vport_port_type_set(tmgroup_id_e tmgroup_id, rdpa_port_type port_type)
{
    _tmgroup_entry_pool[tmgroup_id].port_type = port_type;
}

bdmf_error_t data_path_get_vport_member_list(tmgroup_id_e tmgroup_id, uint32_t *list_size, tmgroup_id_e list[], bdmf_boolean report_phy_members, bdmf_boolean eligible_state_used_only)
{
    if (tmgroup_id >= TMGROUP_ENTRY_POOL_SIZE)
        return BCM_ERR_PARM;

    *list_size = 0;

    /* report own tmgroup_id for physical port */
    if (IS_PHY_VPORT(tmgroup_id))
    {
        list[0] = tmgroup_id;
        *list_size = 1;
        return BCM_ERR_OK;
    }

    return BCM_ERR_OK;
}

tmgroup_id_e data_path_get_vport_id_parent(tmgroup_id_e tmgroup_id)
{
    /* Report the parent tmgroup_id */
    _tmgroup_entry_s *vport_entry = &_tmgroup_entry_pool[tmgroup_id];

    if (vport_entry->parent_tmgroup_entry != NULL)
        vport_entry = vport_entry->parent_tmgroup_entry;

    return vport_entry->tmgroup_id;
}

tmgroup_id_e data_path_get_vport_id_master(tmgroup_id_e tmgroup_id)
{
    /* Report the master tmgroup_id (ultimate parent) */
    _tmgroup_entry_s *vport_entry = &_tmgroup_entry_pool[tmgroup_id];

    while (vport_entry->parent_tmgroup_entry != NULL)
    {
        vport_entry = vport_entry->parent_tmgroup_entry;
    }

    return vport_entry->tmgroup_id;
}

/* Generic function to configure, unconfigure, disable (with or without flush) or enable CRDP port in RX or TX.*/
bdmf_error_t data_path_set_crdp_port_cfg(tmgroup_id_e tmgroup_id, rdpa_speed_type port_speed, rdpa_port_type port_type, /* bdmf_boolean has_proprietary_tag, */ bdmf_boolean tx, bdmf_boolean enable, bdmf_boolean disable, bdmf_boolean configure, bdmf_boolean unconfigure)
{
    bdmf_error_t rc = BCM_ERR_OK;
    /* TODO check with benoit - why we have bdmf_rdp_mac_type_e and not using RDD_MAC_TYPE - seems to me same information in 2 diffrent types, RDD_MAC_TYPE is used all other places*/
    bdmf_rdp_mac_type_e mac_type = BCMOLT_RDP_MAC_TYPE_E_NNI;
    
    int num_bbh_tx_rx_channels = 1;
    assert(!(enable && disable) && !(configure && unconfigure) && !(configure && disable) && !(unconfigure && enable));

    /* convert mac type once we have enough cases, convert this to a switch*/

    switch (port_type)
    {
    case rdpa_port_gpon:
    case rdpa_port_xgpon:
        mac_type = BCMOLT_RDP_MAC_TYPE_E_XGPON;
        break;

    case rdpa_port_gspon:
        mac_type = BCMOLT_RDP_MAC_TYPE_E_GSPON;
        break;
      
    case rdpa_port_hsp:
        mac_type = BCMOLT_RDP_MAC_TYPE_E_HSP;
        break;
    
    case rdpa_port_epon:
    case rdpa_port_xepon:
        mac_type = BCMOLT_RDP_MAC_TYPE_E_EPON;
        break;

    case rdpa_port_gepon:
         mac_type = BCMOLT_RDP_MAC_TYPE_E_GEPON;
         break;
    
    case rdpa_port_emac_ae:
        mac_type = BCMOLT_RDP_MAC_TYPE_E_AE;
        break;
    case rdpa_port_emac:
        mac_type = BCMOLT_RDP_MAC_TYPE_E_NNI;
        break;
    
    default:
        /* not supported */
        BDMF_TRACE_ERR("set crdp port config: port_type = %i value not supported\n",port_type);
        return BDMF_ERR_NOT_SUPPORTED;
    }
    
    /* handle tx/egress */
    /* bbh tx and its pfb channels */
    if (tx)
    {
        int abs_bbh_tx_chan_idx = data_path_get_bbh_tx_chan_id_by_vport_id(tmgroup_id);
        int local_bbh_tx_port_idx = data_path_get_bbh_tx_local_port_id_by_vport_id(tmgroup_id);
        int i;

        if (num_bbh_tx_rx_channels > 1)
        {
            assert(local_bbh_tx_port_idx == 0);
        }

#ifdef REDWOOD_TO_DO
        /* enable PMA TX port */
        if (enable)
        {
            rc = rc ? rc : _data_path_enable_disable_pma_tx_rx_port(vport_id, IS_TX, IS_ENABLE);
            BCM_LOG(DEBUG, log_id_data_path, "PMA TX enable - rc = %d\n", rc);
        }
#endif
        for (i = 0; i < num_bbh_tx_rx_channels && rc == BCM_ERR_OK; i++)
        {
#ifdef REDWOOD_TO_DO
            uint8_t mac_granularity = _data_path_get_mac_granularity(port_speed, mac_type, 0 /* nni_kr_mode dont care */); /* only used for PON ports */
            if (enable)
            {
                /* configure the PFB channel associated with this BBH TX (ingress) and the corresponding egress PFB interface */
                rc = rc ? rc : drv_pfb_from_bbh_tx_configure(abs_bbh_tx_chan_idx + i, local_bbh_tx_port_idx, port_speed, mac_type, mac_granularity, IS_ENABLE);
                BCM_LOG(DEBUG, log_id_data_path, "PFB BBH TX enable for channel %d - rc %d\n", abs_bbh_tx_chan_idx + i, rc);
            }
#endif
            if (enable || configure)
            {
                /* enable and configure (if full set) */
                rc = rc ? rc : drv_bbh_tx_port_configure(abs_bbh_tx_chan_idx + i, local_bbh_tx_port_idx, i, port_speed, mac_type, IS_ENABLE, configure);
            }
            if (disable || unconfigure)
            {
                /* flush and disable and unconfigure (if full set) */
                rc = rc ? rc : drv_bbh_tx_port_configure(abs_bbh_tx_chan_idx + i, local_bbh_tx_port_idx, i, port_speed, mac_type, IS_DISABLE, unconfigure);
            }
#ifdef REDWOOD_TO_DO
            if (disable)
            {
                /* reset the PFB channel associated with this BBH TX (ingress) and the corresponding egress PFB interface */
                rc = rc ? rc : drv_pfb_from_bbh_tx_configure(abs_bbh_tx_chan_idx + i, local_bbh_tx_port_idx, port_speed, mac_type, mac_granularity, IS_DISABLE);
                BCM_LOG(DEBUG, log_id_data_path, "PFB bbh tx disable for channel %d - rc %d\n", abs_bbh_tx_chan_idx + i, rc);
            }
#endif
        }

#ifdef REDWOOD_TO_DO
        /* flush and disable PMA50 tx port */
        if (disable)
        {
            rc = rc ? rc : _data_path_200g_400g_check_tx_rx_empty(vport_id, IS_TX);
            rc = rc ? rc : _data_path_enable_disable_pma_tx_rx_port(vport_id, IS_TX, IS_DISABLE);
            BCM_LOG(DEBUG, log_id_data_path, "PMA TX empty check and disable - rc %d\n", rc);
        }
#endif
    }

    return rc;
}

static bdmf_error_t data_path_set_crdp_nogsu_cfg(void)
{
    bdmf_error_t rc = BCM_ERR_OK;
    int tm_reproc_rnr_idx = tm2_reproc_runner_image-tm0_lan_runner_image ;
    int reproc_idx, i;

    /* Configure BBH-Tx for the 1 CSO channels */
    uint32_t task_ids_tbl_cso[] = {
        IMAGE_10_TM_REPROC_CPU_RX_CSO_THREAD_NUMBER,
        IMAGE_5_IMAGE_5_CPU_TX_FPM_THREAD_NUMBER
    };
    uint32_t bbh_tx_wakeup_addr_tbl_cso[] = {
        IMAGE_10_CSO_1_TRANSMIT_TASK_WAKE_UP_BB_MSG_ADDRESS,
        IMAGE_5_CSO_2_TRANSMIT_TASK_WAKE_UP_BB_MSG_ADDRESS
    };

    /* Configure QM for IPTV */
    int first_queue_qm = QM_QUEUE_REPROC_IPTV;
    rc = drv_qm_init_rnr_group_cfg_nogsu(BB_ID_TM_RNR(tm_reproc_rnr_idx) /*rnr_bb_id*/, IMAGE_10_TM_REPROC_TX_REPROC0_THREAD_NUMBER /*rnr_task*/,                                             
                                         first_queue_qm, first_queue_qm + QM_QUEUE_REPROC_QUANTITY - 1 /*last_queue_qm*/,
                                         IMAGE_10_REPROC0_NOGSU_PD_FIFO_TABLE_ADDRESS /*pd_fifo_base*/, RDD_IMAGE_10_REPROC0_NOGSU_PD_FIFO_TABLE_LOG2_SIZE /*pd_fifo_log2_size*/,
                                         IMAGE_10_REPROC0_UPDATE_FIFO_TABLE_ADDRESS /*upd_fifo_base*/, CRDP_TM_DEFS_UPDATE_FIFO_NUM_ENTRIES /*upd_fifo_size*/,
                                         qm_rnr_group_8 /*rnr_group_idx*/, 0 /*reset*/);
    rc = rc ? rc : drv_qm_init_q_context(first_queue_qm /*global_qm_q_idx*/, QM_WRED_PROFILE_CPU_RX /*wred_profile*/, AQM_TYPE_NONE /*aqm_type*/, 0 /*aggr_profile*/, 
                                         0 /*copy_dec_profile*/, 0 /*res_profile*/, 0 /*bufmng_counter_idx*/, 0 /*exclusive_priority*/, DDR_SPARE_ROOM_DEFAULT /*spare_room_0*/,
                                         DDR_SPARE_ROOM_DEFAULT /*spare_room_1*/, NULL /*epon_overhead_cfg*/);

    /* Configure QM for TX_MIRROR */
    first_queue_qm = QM_QUEUE_REPROC_TX_MIRROR;
    rc = drv_qm_init_rnr_group_cfg_nogsu(BB_ID_TM_RNR(tm_reproc_rnr_idx) /*rnr_bb_id*/, IMAGE_10_TM_REPROC_TX_REPROC1_THREAD_NUMBER /*rnr_task*/,
                                         first_queue_qm, first_queue_qm + QM_QUEUE_REPROC_QUANTITY - 1 /*last_queue_qm*/,
                                         IMAGE_10_REPROC1_NOGSU_PD_FIFO_TABLE_ADDRESS /*pd_fifo_base*/, RDD_IMAGE_10_REPROC1_NOGSU_PD_FIFO_TABLE_LOG2_SIZE /*pd_fifo_log2_size*/,
                                         IMAGE_10_REPROC1_UPDATE_FIFO_TABLE_ADDRESS /*upd_fifo_base*/, CRDP_TM_DEFS_UPDATE_FIFO_NUM_ENTRIES /*upd_fifo_size*/,                                             
                                         qm_rnr_group_9 /*rnr_group_idx*/, 0 /*reset*/);
    rc = rc ? rc : drv_qm_init_q_context(first_queue_qm /*global_qm_q_idx*/, QM_WRED_PROFILE_CPU_RX /*wred_profile*/, AQM_TYPE_NONE /*aqm_type*/, 0 /*aggr_profile*/, 
                                         0 /*copy_dec_profile*/, 0 /*res_profile*/, 0 /*bufmng_counter_idx*/, 0 /*exclusive_priority*/, DDR_SPARE_ROOM_DEFAULT /*spare_room_0*/,
                                         DDR_SPARE_ROOM_DEFAULT /*spare_room_1*/, NULL /*epon_overhead_cfg*/);

    /* CSO group: NORMAL, GDX (exclusive), HW; pd fifo holds CRDP_TM_DEFS_CSO_PDFIFO_QUEUE_SIZE pds per queue */
    first_queue_qm = QM_QUEUE_CPU_RX_CSO_NORMAL;
    rc = drv_qm_init_rnr_group_cfg_nogsu(BB_ID_TM_RNR(tm_reproc_rnr_idx) /*rnr_bb_id*/, IMAGE_10_TM_REPROC_CPU_RX_CSO_THREAD_NUMBER /*rnr_task*/,
                                         first_queue_qm, QM_QUEUE_CPU_RX_CSO_HW /*last_queue_qm*/,
                                         IMAGE_10_CPU_RX_CSO_NOGSU_PD_FIFO_TABLE_ADDRESS /*pd_fifo_base*/, CSO_PDFIFO_QUEUE_LOG2_SIZE /*pd_fifo_log2_size*/,
                                         IMAGE_10_CPU_RX_CSO_UPDATE_FIFO_TABLE_ADDRESS /*upd_fifo_base*/, 8 /*upd_fifo_size*/,                                             
                                         qm_rnr_group_12 /*rnr_group_idx*/, 0 /*reset*/);
    rc = rc ? rc : drv_qm_init_q_context(first_queue_qm /*global_qm_q_idx*/, QM_WRED_PROFILE_CPU_RX /*wred_profile*/, AQM_TYPE_NONE /*aqm_type*/, QM_AGGR_PROF_DISABLED /*aggr_profile*/, 
                                         QM_COPY_DEC_PROFILE_HIGH /*copy_dec_profile*/, 0 /*res_profile*/, BUF_MNG_ALL_PASS_CNTR /*bufmng_counter_idx*/, 0 /*exclusive_priority*/, DDR_SPARE_ROOM_CPU_RX /*spare_room_0*/,
                                         DDR_SPARE_ROOM_CPU_RX /*spare_room_1*/, NULL /*epon_overhead_cfg*/);
    rc = rc ? rc : drv_qm_init_q_context(QM_QUEUE_CPU_RX_CSO_HW/*global_qm_q_idx*/, QM_WRED_PROFILE_CPU_RX /*wred_profile*/, AQM_TYPE_NONE /*aqm_type*/, QM_AGGR_PROF_DISABLED /*aggr_profile*/, 
                                         QM_COPY_DEC_PROFILE_HIGH /*copy_dec_profile*/, 0 /*res_profile*/, BUF_MNG_ALL_PASS_CNTR /*bufmng_counter_idx*/, 0 /*exclusive_priority*/, DDR_SPARE_ROOM_CPU_RX /*spare_room_0*/,
                                         DDR_SPARE_ROOM_CPU_RX /*spare_room_1*/, NULL /*epon_overhead_cfg*/);
    rc = rc ? rc : drv_qm_init_q_context(QM_QUEUE_CPU_RX_CSO_GDX/*global_qm_q_idx*/, QM_WRED_PROFILE_CPU_RX /*wred_profile*/, AQM_TYPE_NONE /*aqm_type*/, QM_AGGR_PROF_DISABLED /*aggr_profile*/, 
                                         QM_COPY_DEC_PROFILE_HIGH /*copy_dec_profile*/, 0 /*res_profile*/, BUF_MNG_ALL_PASS_CNTR /*bufmng_counter_idx*/, 1 /*exclusive_priority*/, DDR_SPARE_ROOM_CPU_RX /*spare_room_0*/,
                                         DDR_SPARE_ROOM_CPU_RX /*spare_room_1*/, NULL /*epon_overhead_cfg*/);


    /* Configure BBH-Tx for IPTV, TX_MIRROR */
    for (reproc_idx = BBHTX_2_CHANNEL_IPTV; reproc_idx <= BBHTX_2_CHANNEL_TX_MIRROR; reproc_idx++) 
    {
        int rnr_bb_id; 
        int task_idx; 
        int sram_address_abs;
        
        rnr_bb_id = BB_ID_TM_RNR(tm_reproc_rnr_idx);
        task_idx = GET_TRANSMIT_NOGSU_TASK_ID(reproc_idx);
        sram_address_abs = GET_OFFSET_BBHTX_WAKE_UP(IMAGE_TM_REPROC, NUM_GSU_AT_TM_RNR_IDX(tm_reproc_rnr_idx) + reproc_idx);

        rc = rc ? rc : drv_bbh_tx_common_pdrnrcfg_nogsu(BBHTX_ID_REPROC /*abs_bbh_tx_chan_idx*/,
                                    reproc_idx /*local_bbh_tx_port_idx*/,
                                    rnr_bb_id /*rnr_bb_id*/,
                                    0 /*reset*/,
                                    task_idx /*task_idx*/,
                                    sram_address_abs /*sram_address_abs*/);

        rc = rc ? rc : drv_bbh_tx_port_configure(BBHTX_ID_REPROC /*abs_bbh_tx_chan_idx*/, 
                                    reproc_idx /*local_bbh_tx_port_idx*/,
                                    0 /*channel_group_idx*/, 
                                    rdpa_speed_50g /*port_speed*/, 
                                    BCMOLT_RDP_MAC_TYPE_E_REPROC /*mac_type*/, 
                                    0 /*reset*/, 
                                    BDMF_TRUE /*full*/);
   
    }

    /* Configure BBH-Tx for ABS */

    rc = rc ? rc : drv_bbh_tx_pdrnrcfg_absq(BBHTX_ID_REPROC,
                                            BBHTX_2_CHANNEL_ABS,
                                            BB_ID_IMG(cpu_tx_runner_image),
                                            0,
                                            IMAGE_5_IMAGE_5_CPU_TX_FROM_ABS_THREAD_NUMBER,
                                            IMAGE_5_REPROC2_TRANSMIT_TASK_WAKE_UP_BB_MSG_ADDRESS);

    rc = rc ? rc : drv_bbh_tx_port_configure(BBHTX_ID_REPROC /*abs_bbh_tx_chan_idx*/, 
                                             BBHTX_2_CHANNEL_ABS /*local_bbh_tx_port_idx*/,
                                             0 /*channel_group_idx*/, 
                                             rdpa_speed_50g /*port_speed*/, 
                                             BCMOLT_RDP_MAC_TYPE_E_QM /*mac_type -> BBH TX wants type  4 = COPY*/, 
                                             0 /*reset*/, 
                                             BDMF_TRUE /*full*/);



    for (i = 0, reproc_idx = BBHTX_2_CHANNEL_CSO_0; reproc_idx <= BBHTX_2_CHANNEL_CSO_1; reproc_idx++, i++)
    {
            rc = rc ? rc : drv_bbh_tx_pdrnrcfg_cso(BBHTX_ID_REPROC,
                                                reproc_idx,
                                                i == 0? BB_ID_TM_RNR(tm_reproc_rnr_idx) : BB_ID_RNR(get_runner_idx(cpu_tx_runner_image)), 
                                                0,
                                                task_ids_tbl_cso[i], 
                                                bbh_tx_wakeup_addr_tbl_cso[i]);
            rc = rc ? rc : drv_bbh_tx_port_configure(BBHTX_ID_REPROC /*abs_bbh_tx_chan_idx*/, 
                                                  reproc_idx /*local_bbh_tx_port_idx*/,
                                                  0 /*channel_group_idx*/, 
                                                  rdpa_speed_50g /*port_speed*/, 
                                                  BCMOLT_RDP_MAC_TYPE_E_NNI  /*mac_type -> BBH TX wants type 5 = CSO */, 
                                                  0 /*reset*/, 
                                                  BDMF_TRUE /*full*/);
    }

    for (i = 0; i < BBHRX_2_LINKED_BBHTX_TOTAL; i++)
    {
        /* init viqs map for BBH_RX_2 0, 1, 2 (IPTV, MIRROR, ABS)*/
        drv_bbh_rx_set_viq(BBH_RX_REPROCESSING, i,  bbh_rh_port_to_viq_mapping[i], EXCLUSIVE_VIQ_INVALID);
    }
    
    return rc;
}


/* TM */
uint16_t data_path_get_port_target_pd_size(tmgroup_id_e tmgroup_id, rdpa_speed_type port_speed)
{
    rdpa_port_type port_type = data_path_vport_port_type_get(tmgroup_id);
    uint16_t       pd_size;

    switch (port_type)
    {
        case rdpa_port_gpon:
        case rdpa_port_xgpon:
        case rdpa_port_epon:
        case rdpa_port_xepon:
            pd_size =  256;
            break;
        case rdpa_vport_sq:
            pd_size =  256;
            break;
        default:
            pd_size =   64;
    }

    return pd_size;
}

uint8_t data_path_get_gsu_id_by_vport_id(tmgroup_id_e tmgroup_id)
{
    return phy_tmgroup_egress_map[tmgroup_id].gsu_id;
}

uint32_t data_path_get_vport_id_by_gsu_id(const int gsu_id)
{
    uint32_t vport_id = TMGROUP_NONE;
    uint32_t tmgroup_id;

    for (tmgroup_id = 0; tmgroup_id < TMGROUP_SIZE; tmgroup_id++)
    {
        if (phy_tmgroup_egress_map[tmgroup_id].gsu_id == gsu_id)
        {
            vport_id = tmgroup_id;
            break;
        }
    }

    return vport_id;
}

uint32_t data_path_get_max_aggr_size_by_vport_id(tmgroup_id_e tmgroup_id)
{
    return 4096; /* JB FIXME - TBValidated  and replaced with a define */
}

egress_port_profile_id_e data_path_get_default_profile_id_by_gsu_idx(const int gsu_id)
{
    int tmgroup_id;

    for (tmgroup_id = 0; tmgroup_id < TMGROUP_SIZE; tmgroup_id++)
    {
        if (phy_tmgroup_egress_map[tmgroup_id].gsu_id == gsu_id)
            break;
    }

    return phy_tmgroup_egress_map[tmgroup_id].egress_default_port_profile_id;
}

egress_port_profile_id_e data_path_get_profile_id_by_vport_id_and_port_speed(const tmgroup_id_e tmgroup_id, rdpa_speed_type port_speed, bdmf_boolean half_density)
{
    egress_port_profile_id_e profile_id = EGRESS_PORT_PROFILE_UNUSED;

    profile_id = phy_tmgroup_egress_map[tmgroup_id].egress_default_port_profile_id;

    assert(profile_id != EGRESS_PORT_PROFILE_UNUSED);

    return profile_id;
}

static bdmf_error_t _rdp_aqm_control_init(void)
{
    bdmf_error_t rc = BCM_ERR_OK;

    rc = drv_rnr_aqm_control_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: _rdp_aqm_enable. Runner AQM control init\n");

    /* AQM counter: QM0 will start sending a pulse to all (TM) Runners and to QM1, so the order
     * in which we enable the AQM counter on Runners/QMs is important. QM0 has to be enabled last. */
    {
        qm_enable_ctrl enable_ctrl = {};

        /* First set the number of cycles (=nanoseconds) in 1 count of the
         * AQM counter. It's set to 1000 ns = 1 us to align with XRDP as it's used in 
         * non-AQM code as well (via TIMER_COUNTER_IO_ADDRESS). Note that on Lotus we're
         * using a much finer granularity. */
        rc = ag_drv_qm_global_cfg_aqm_clk_counter_cycle_set(QM_AQM_CLK_COUNTER_CYCLE);

        /* Now let's enable the AQM counter */
        rc = rc ? rc :  ag_drv_qm_enable_ctrl_get(&enable_ctrl);
        enable_ctrl.aqm_clk_counter_enable = 1;             /* HW default is 0 */
        enable_ctrl.aqm_timestamp_counter_enable = 1;       /* HW default is 0 */
        enable_ctrl.aqm_timestamp_write_to_pd_enable = 1;   /* HW default is 1 */
        enable_ctrl.ufifo_msg_with_num_of_bytes_enable = 1;
        rc = rc ? rc :  ag_drv_qm_enable_ctrl_set(&enable_ctrl);
        BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: _rdp_aqm_enable. \n");
    }
    return rc;
}



bdmf_error_t data_path_pre_init()
{
    bdmf_error_t rc = BCM_ERR_OK;
    _phy_tmgroup_map_init();
    return rc;
}

#if ((!defined(RDP_SIM))  && (!defined(CONFIG_BRCM_QEMU)))

extern int pmc_xrdp_init(void);
extern int pmc_rccore_power_up(unsigned int rccore_num);
static int pmc_rccore_power_up_all_cores(void)
{
    int pmc_rccore_zone;
    int rc;
    for (pmc_rccore_zone = 0; pmc_rccore_zone < RC_MAX_PMC_CORES; pmc_rccore_zone++)
    {
        rc = pmc_rccore_power_up(pmc_rccore_zone);
        if (rc)
        {
            bdmf_trace("[%s] rc[%d] pmc_rccore_zone[%d]\n",__FUNCTION__, rc, pmc_rccore_zone);
            return -1;
        }
    }
    return 0;
}
#if ((!defined(RDP_SIM))  && (!defined(CONFIG_BRCM_QEMU)))
static __attribute__((unused))  int data_path_init_pwr_up(void)
{
    int rc;

    rc = pmc_xrdp_init();
    if (rc)
    {
        bdmf_trace("[%s] pmc_xrdp_init failed rc[%d]\n", __FUNCTION__, rc);
        return rc;
    }

    return pmc_rccore_power_up_all_cores();
}
#endif

#endif /* ((!defined(RDP_SIM))  && (!defined(CONFIG_BRCM_QEMU))) */

#ifdef RDP_SIM
extern uint8_t valid_rnr_core[NUM_OF_PROCESSING_RUNNERS + NUM_OF_TM_RUNNERS];

static void _runner_init_sim(void)
{
    if (sim_platform_using_emu())
    {
        /* Only enable rnrs that are 'available' on the emulator (as indicated by the regions listed in the emulator shmem_test.c code) */
        int i;
        for (i = 0; i < RU_BLK_CNT(CRDP_RCG_RNR_REGS); i++)
        {
            valid_rnr_core[i] = sim_platform_shmem_get_emu_available_from_name("RNR_PP",i,"REGS") ? 1 : 0;
        }
        for (i = 0; i < RU_BLK_CNT(CRDP_EGR_RNR_REGS); i++)
        {
            valid_rnr_core[i + NUM_OF_PROCESSING_RUNNERS] = sim_platform_shmem_get_emu_available_from_name("RNR_TM",i,"REGS") ? 1 : 0;
        }
    }
}
#endif

static bdmf_error_t _runner_init(dpi_params_t *dpi_params)
{
    bdmf_error_t rc = 0;
    int core_index;

#ifdef RDP_SIM
    _runner_init_sim();
#endif    

    rc = drv_rnr_sram_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: _runner_sram_init\n");

    /* Set address spread for RCG and EGR RNR to set DMA by order*/
    /* RCG 0-2 */
    ag_drv_all_rnr_cmn_general_config_address_spread_set(0, 0x00000000);
    ag_drv_all_rnr_cmn_general_config_address_spread_set(1, 0x00028004);
    ag_drv_all_rnr_cmn_general_config_address_spread_set(2, 0x00000000);
    /* EGR */
    ag_drv_all_rnr_cmn_general_config_address_spread_set(3, 0x00028004);

    rc = drv_rnr_power_save_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_rnr_power_save_init\n");
    
    drv_rnr_load_microcode();

    drv_rnr_load_prediction();

    for (core_index = 0; core_index < NUM_OF_RUNNER_CORES; core_index++)
    {
        all_rnr_regs_cfg_gen_cfg cfg_gen_cfg;
        ag_drv_all_rnr_regs_cfg_gen_cfg_get(core_index, &cfg_gen_cfg);
        cfg_gen_cfg.disable_dma_old_flow_control = 1;
        cfg_gen_cfg.chicken_enable_dma_old_mode = 1;
        ag_drv_all_rnr_regs_cfg_gen_cfg_set(core_index, &cfg_gen_cfg);
    }

    drv_rnr_set_sch_cfg();

    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_rnr_dma_cfg\n");
    
    rc = data_path_rdd_data_struct_init(dpi_params);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: data_path_rdd_data_struct_init\n");

    rc = drv_rnr_frequency_set(RNR_FREQ_IN_MHZ);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_rnr_frequency_set\n");
    for (core_index = 0; core_index < NUM_OF_RUNNER_CORES; core_index++)
    {
        /* exclude dynamic part (XPE area) from fit fail logic */
        ag_drv_all_rnr_regs_cfg_fit_fail_cfg_set(core_index, drv_rnr_dynamic_code_start_address_get(core_index), drv_rnr_dynamic_code_end_address_get());
    }
    
    rc = rdp_drv_bkpt_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: rdp_drv_bkpt_init\n");
    drv_rnr_cmn_profiling_init();

    drv_qm_update_queue_tables();

#if defined(CONFIG_BRCM_QEMU) /* temporary for the tests */
    RDD_BYTE_1_BITS_WRITE_G(1, RDD_IS_QEMU_MODE_TABLE_ADDRESS_ARR, 0);
#endif
    return rc;
}

static uint16_t _data_path_bbh_rx_chan_pattern_match_viq_mask_get(uint8_t bbh_id, uint8_t pattern_match_filter_mask)
{
    if (bbh_rx_extra_viq_map[bbh_id].pattern_match_profile_id == BBH_RX_PATTERN_MATCH_PROFILE_ID_NOT_SET)
        return 0;
    else
    {
        uint8_t i;
        uint16_t viq_mask = 0;
        bbh_rx_pattern_match_profile* profile = bbh_rx_pattern_match_profile_array[bbh_rx_extra_viq_map[bbh_id].pattern_match_profile_id];
        for (i = 0; i < BBH_RX_PATTERN_MATCH_NUM; i++)
        {
            if (((pattern_match_filter_mask & (1 << i)) == 0) || (profile[i].viq_idx == DISPATCHER_CHAN_VIQ_IDX_UNUSED))
                continue;
            else
            {
                viq_mask |= (1 << profile[i].viq_idx);
            }
        }
        return viq_mask;
    }
}


static int _bbh_rx_init(void)
{
    bdmf_error_t rc;
    uint16_t bbh_id;
    int i;
    bbh_rx_gem_mode_gemmode gem_mode_gemmode;

    bbh_rx_channels[BBH_RX_LAN] = BBH_RX_CHN_NUM_LAN;
    bbh_rx_channels[BBH_RX_WAN] = BBH_RX_CHN_NUM_WAN;
    bbh_rx_channels[BBH_RX_REPROCESSING] = BBH_RX_CHN_NUM_REPROCESSING;
    
    for (bbh_id = 0; bbh_id < NUM_OF_BBH_RX; bbh_id++)
    {
        int num_of_channels_in_this_bbhrx = bbh_rx_channels[bbh_id];
        bbh_rx_config cfg = {};

        cfg.disp_bb_id = get_dispatcher_bb_id(bbh_id);
        cfg.sbpm_bb_id = get_sbpm_bb_id(bbh_id);
        /* BBH_RX_REPROCESSING receives BBH_TX's CPU_TX_ABS loopback, which always carries an
         * additional PROPRIETARY_TAG_CPU_TX_STRUCT ahead of the packet on top of this offset,
         * so it needs a smaller SOP reservation than the generic ingress default. */
        cfg.sopoffset = (bbh_id == BBH_RX_REPROCESSING) ? SBPM_PACKET_HEADER_OFFSET_REPROCESSING : SBPM_PACKET_HEADER_OFFSET;
        if ((bbh_id == BBH_RX_LAN) || (bbh_id == BBH_RX_REPROCESSING))
        {
            cfg.mac_type = BBH_RX_MAC_TYPE_NNI;
        }
        else
        {
            cfg.mac_type = BBH_RX_MAC_TYPE_ONU_ITU_WITH_TS;
        }
        
        /* TODO handle type when support PON */
        
        /* handled per port */
        rc = drv_bbh_rx_init(bbh_id, num_of_channels_in_this_bbhrx, &cfg);

        BDMF_TRACE_RET_IF_COND(rc , rc, "Err: whlie configuring bbh_rx %d\n", bbh_id);

        /* set gem mode which is actually used in fw as is_emac*/
        if (bbh_id == BBH_RX_LAN)
        {
            /* write 8 Kbyte of 1's, once we have GBE will need to write 1 KB in his port of 0's*/
            gem_mode_gemmode.debug_gem_mode[0] = 0xFFFFFFFF;
            gem_mode_gemmode.debug_gem_mode[1] = 0xFFFFFFFF;
            gem_mode_gemmode.debug_gem_mode[2] = 0xFFFFFFFF;
            gem_mode_gemmode.debug_gem_mode[3] = 0xFFFFFFFF;
            gem_mode_gemmode.debug_gem_mode[4] = 0xFFFFFFFF;
            gem_mode_gemmode.debug_gem_mode[5] = 0xFFFFFFFF;
            gem_mode_gemmode.debug_gem_mode[6] = 0xFFFFFFFF;
            gem_mode_gemmode.debug_gem_mode[7] = 0xFFFFFFFF;
            for (i = 0; i < 32; i++)
            {
                ag_drv_bbh_rx_gem_mode_gemmode_set(bbh_id, i, &gem_mode_gemmode);
            }

            for (i = 0; i < BBH_RX_CHN_NUM_LAN; i++)
            {
                ag_drv_bbh_rx_general_configuration_ingresspid_set(bbh_id, i, i);
                drv_bbh_rx_set_viq(bbh_id, i, DISP_REOR_VIQ_0_LAN_UNIFIED, EXCLUSIVE_VIQ_INVALID);
            }

            _data_path_bbh_rx_pattern_match_filter_config(bbh_id, IS_ENABLE);
            for (i = 0; i < BBH_RX_CHN_NUM_LAN; i++)
            {
                uint8_t pattern_match_filter_mask = emac_port_mapping[i].pattern_match_filter_mask; 
                uint16_t pattern_match_viq_mask = _data_path_bbh_rx_chan_pattern_match_viq_mask_get(bbh_id, pattern_match_filter_mask);
                rc = rc ? rc : drv_bbh_rx_channel_pattern_match_enable(bbh_id, i, pattern_match_filter_mask, pattern_match_viq_mask, IS_ENABLE);                        
            }    


        }
        else
        {
            gem_mode_gemmode.debug_gem_mode[0] = 0;
            gem_mode_gemmode.debug_gem_mode[1] = 0;
            gem_mode_gemmode.debug_gem_mode[2] = 0;
            gem_mode_gemmode.debug_gem_mode[3] = 0;
            gem_mode_gemmode.debug_gem_mode[4] = 0;
            gem_mode_gemmode.debug_gem_mode[5] = 0;
            gem_mode_gemmode.debug_gem_mode[6] = 0;
            gem_mode_gemmode.debug_gem_mode[7] = 0;
            for (i = 0; i < 32; i++)
            {
                ag_drv_bbh_rx_gem_mode_gemmode_set(bbh_id, i, &gem_mode_gemmode);
            }
            if (bbh_id == BBH_RX_WAN)
            {

                for (i = 0; i < BBH_RX_CHN_NUM_WAN; i++)
                {
                    ag_drv_bbh_rx_general_configuration_ingresspid_set(bbh_id, i, 5);
                }
                /* configure bbh rx pattern match filters include epon */
                _data_path_bbh_rx_pattern_match_filter_config(bbh_id, IS_ENABLE);
                for (i = 0; i < BBH_RX_CHN_NUM_WAN; i++)
                {
                    uint8_t pattern_match_filter_mask = pon_port_mapping[i].pattern_match_filter_mask; /*pon_port_mapping emac_port_mapping*/
                    uint16_t pattern_match_viq_mask = _data_path_bbh_rx_chan_pattern_match_viq_mask_get(bbh_id, pattern_match_filter_mask);
                    rc = rc ? rc : drv_bbh_rx_channel_pattern_match_enable(bbh_id, i, pattern_match_filter_mask, pattern_match_viq_mask, IS_ENABLE);   
                    rc = rc ? rc : drv_bbh_rx_set_viq(bbh_id, i, DISP_REOR_VIQ_1_PON_NORMAL, DISP_REOR_VIQ_1_PON_EXCLUSIVE);
                }    
            }
            else
            {
                for (i = 0; i < BBH_RX_CHN_NUM_REPROCESSING; i++)
                {
                    ag_drv_bbh_rx_general_configuration_ingresspid_set(bbh_id, i, 6+i);
                }
            }
            
        }
    }
    return 0;
}

static bdmf_error_t _rdp_block_enable(void)
{
    bdmf_error_t rc = 0;
    uint16_t index;
    
    uint16_t bbh_id;
    /* enable bbh rx, currently here, later might move to port*/
    for (bbh_id = 0; bbh_id < NUM_OF_BBH_RX; bbh_id++)
    {
        int num_of_channels_in_this_bbhrx = bbh_rx_channels[bbh_id];
        int channel_num;

        for (channel_num = 0; channel_num < num_of_channels_in_this_bbhrx; channel_num++) 
        {
            /* enable here, later find in port init ?*/
            drv_bbh_rx_channel_enable(bbh_id, channel_num, 1);
        }
    }

    {
        qm_enable_ctrl enable_ctrl = {};
        qm_global_cfg_esbpmctrl global_cfg_esbpmctrl = {};
        rc = ag_drv_qm_enable_ctrl_get(&enable_ctrl);
        enable_ctrl.fpm_prefetch_enable = 1;
        enable_ctrl.reorder_credit_enable = 1;
        enable_ctrl.dqm_pop_enable = 1;
        enable_ctrl.rmt_fixed_arb_enable = 1;
        rc = ag_drv_qm_enable_ctrl_set(&enable_ctrl);
        BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: ag_drv_qm_enable_ctrl_set.\n");

        // # each QM takes 67 buffers from the ESBPM
        rc = ag_drv_qm_global_cfg_esbpmctrl_get(0, &global_cfg_esbpmctrl);
        global_cfg_esbpmctrl.maxreq = 30;
        global_cfg_esbpmctrl.enable = 1;
        global_cfg_esbpmctrl.bbid = 0;
        
        rc = ag_drv_qm_global_cfg_esbpmctrl_set(0, &global_cfg_esbpmctrl);
        BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: ag_drv_qm_global_cfg_esbpmctrl_set_0. \n");
        rc = ag_drv_qm_global_cfg_esbpmctrl_get(1, &global_cfg_esbpmctrl);
        global_cfg_esbpmctrl.maxreq = 30;
        global_cfg_esbpmctrl.enable = 1;
        global_cfg_esbpmctrl.bbid = 0;
        rc = ag_drv_qm_global_cfg_esbpmctrl_set(1, &global_cfg_esbpmctrl);
        BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: ag_drv_qm_global_cfg_esbpmctrl_set_1. \n");
        rc = ag_drv_qm_global_cfg_esbpmctrl_get(2, &global_cfg_esbpmctrl);
        global_cfg_esbpmctrl.maxreq = 7;
        global_cfg_esbpmctrl.enable = 1;
        global_cfg_esbpmctrl.bbid = 0;
        rc = ag_drv_qm_global_cfg_esbpmctrl_set(2, &global_cfg_esbpmctrl);
        BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: ag_qm_global_cfg_esbpmctrl_set_2. \n");
    }

    for (index = 0; index < RU_BLK_CNT(CRDP_RCG_RNR_REGS); index++)
    {        
        rc = ag_drv_crdp_rcg_rnr_regs_rnr_enable_set(index, 1);
        BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: ag_crdp_rcg_rnr_regs_rnr_enable_set. pp rnr index: %d\n", index);
    }

    for (index = 0; index < RU_BLK_CNT(CRDP_EGR_RNR_REGS); index++)
    {
        rc = ag_drv_crdp_egr_rnr_regs_rnr_enable_set(index, 1);
        BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: ag_crdp_egr_rnr_regs_rnr_enable_set. tm rnr index: %d\n", index);
    }
    for (index = 0; index < RU_BLK_CNT(HASH); index++)
    {
        rc = ag_drv_hash_general_configuration_gen_cfg_set(index, 1, 0, 0, 1);
        BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: ag_hash_general_configuration_gen_cfg_set. hash index: %d\n", index);
    }

    return rc;
}


static int data_path_dispatcher_reorder_init(void)
{
    dsptchr_cngs_params ingress_congs_init = {
            .frst_lvl = DSPTCHR_CONG_PARAM_INGRESS_NORMAL,
            .scnd_lvl = DSPTCHR_CONG_PARAM_INGRESS_NORMAL,
            .hyst_thrs = DSPTCHR_CONG_PARAM_HYST};
    dsptchr_cngs_params egress_congs_init = {
            .frst_lvl = DSPTCHR_CONG_PARAM_EGRESS_NORMAL,
            .scnd_lvl = DSPTCHR_CONG_PARAM_EGRESS_NORMAL,
            .hyst_thrs = DSPTCHR_CONG_PARAM_HYST};
    int32_t active_viqs[DISP_REOR_BLOCKS_NUM_OF_BLOCKS] = {};

    /* map ports VIQ to VIQ's*/
    port_mapping_viq_set(rdpa_port_emac, rdpa_emac0, DISP_REOR_VIQ_0_LAN_UNIFIED);
    port_mapping_viq_set(rdpa_port_emac, rdpa_emac1, DISP_REOR_VIQ_0_LAN_UNIFIED);
    port_mapping_viq_set(rdpa_port_emac, rdpa_emac2, DISP_REOR_VIQ_0_LAN_UNIFIED);
    port_mapping_viq_set(rdpa_port_emac, rdpa_emac3, DISP_REOR_VIQ_0_LAN_UNIFIED);
    port_mapping_viq_set(rdpa_port_emac, rdpa_emac4, DISP_REOR_VIQ_0_LAN_UNIFIED);
    port_mapping_viq_set(rdpa_port_gpon, DISP_REOR_VIQ_1_PON_NORMAL, DISP_REOR_VIQ_1_PON_NORMAL);
    
    drv_dispatcher_reorder_viq_init(DISP_REOR_BLOCKS_BLOCK_0, &dsptchr_cfg, &ingress_congs_init, &egress_congs_init, port_mapping_bb_rx_id_get(rdpa_port_emac, 0), dsptchr_viq_bbh_target_addr_normal,
        dsptchr_wakeup_crdt_when_possible, dsptchr_viq_dest_disp, DISP_REOR_VIQ_0_LAN_UNIFIED, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1, DISPATCHER_GROUP_PROCESSING, active_viqs);

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    /* VIQ for Speed Test TX */
    drv_dispatcher_reorder_viq_init(DISP_REOR_BLOCKS_BLOCK_2,
                                    &dsptchr_cfg, &ingress_congs_init,
                                    &egress_congs_init,
                                    BB_ID_IMG(spdsvc_gen_runner_image),
                                    (IMAGE_4_SPDSVC_GEN_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) + (IMAGE_4_IMAGE_4_SPDSVC_GEN0_THREAD_NUMBER << 12),  /* unused in this path */
                                    dsptchr_wakeup_crdt_when_possible,
                                    dsptchr_viq_dest_disp,
                                    DISP_REOR_VIQ_2_UDP_SPDSVC_GEN,
                                    DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
                                    DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ,
                                    0 ,
                                    DISPATCHER_GROUP_PROCESSING, active_viqs); /* requier any valid runner task group to be added to the processing mask viq */

    /* VIQ for TCPSPDTEST Download */
    drv_dispatcher_reorder_viq_init(DISP_REOR_BLOCKS_BLOCK_2,
                                    &dsptchr_cfg, &ingress_congs_init,
                                    &egress_congs_init,
                                    BB_ID_IMG(tcpspdtest_download_engine_runner_image),
                                    (IMAGE_4_TCPSPDTEST_DOWNLOAD_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) + (IMAGE_4_IMAGE_4_TCPSPDTEST_DOWNLOAD_THREAD_NUMBER << 12),  /* unused in this path */
                                    dsptchr_wakeup_crdt_when_possible,
                                    dsptchr_viq_dest_disp,
                                    DISP_REOR_VIQ_2_TCP_SPD_TEST_DS,
                                    DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
                                    DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ,
                                    0 ,
                                    DISPATCHER_GROUP_PROCESSING, active_viqs); /* requier any valid runner task group to be added to the processing mask viq */

    /* VIQ for TCPSPDTEST Upload */
    drv_dispatcher_reorder_viq_init(DISP_REOR_BLOCKS_BLOCK_2,
                                    &dsptchr_cfg, &ingress_congs_init,
                                    &egress_congs_init,
                                    BB_ID_IMG(tcpspdtest_upload_engine_runner_image),
                                    (IMAGE_4_TCPSPDTEST_UPLOAD_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) + (IMAGE_4_IMAGE_4_TCPSPDTEST_UPLOAD_THREAD_NUMBER << 12),  /* unused in this path */
                                    dsptchr_wakeup_crdt_when_possible,
                                    dsptchr_viq_dest_disp,
                                    DISP_REOR_VIQ_2_TCP_SPD_TEST_US,
                                    DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
                                    DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ,
                                    0 ,
                                    DISPATCHER_GROUP_PROCESSING, active_viqs); /* requier any valid runner task group to be added to the processing mask viq */
#endif

    /* VIQ for CPU Tx Ingress */
    drv_dispatcher_reorder_viq_init(DISP_REOR_BLOCKS_BLOCK_1,
                                    &dsptchr_cfg, &ingress_congs_init,
                                    &egress_congs_init,
                                    BB_ID_IMG(cpu_tx_runner_image),
                                    (IMAGE_5_CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) + (IMAGE_5_IMAGE_5_CPU_TX_REPRO_THREAD_NUMBER << 12), 
                                    dsptchr_wakeup_crdt_on_request,
                                    dsptchr_viq_dest_disp,
                                    DISP_REOR_VIQ_1_CPU_TX_INGRESS,
                                    DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
                                    DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ,
                                    0 ,
                                    DISPATCHER_GROUP_PROCESSING, active_viqs); /* requier any valid runner task group to be added to the processing mask viq */

    /* VIQ for Processing */
    drv_dispatcher_reorder_viq_init(DISP_REOR_BLOCKS_BLOCK_1, &dsptchr_cfg, &ingress_congs_init, &egress_congs_init, port_mapping_bb_rx_id_get(rdpa_port_gpon, 0), dsptchr_viq_bbh_target_addr_normal,
        dsptchr_wakeup_crdt_when_possible, dsptchr_viq_dest_disp, DISP_REOR_VIQ_1_PON_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1, DISPATCHER_GROUP_PROCESSING, active_viqs);

    /* VIQ for Direct Flow */
    drv_dispatcher_reorder_viq_init(DISP_REOR_BLOCKS_BLOCK_1, &dsptchr_cfg, &ingress_congs_init, &egress_congs_init, port_mapping_bb_rx_id_get(rdpa_port_gpon, 0), dsptchr_viq_bbh_target_addr_normal,
        dsptchr_wakeup_crdt_when_possible, dsptchr_viq_dest_disp, DISP_REOR_VIQ_1_PON_EXCLUSIVE, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1, DISPATCHER_GROUP_DIRECT_FLOWS, active_viqs);

    /* VIQ for CPU Tx Egress */
    drv_dispatcher_reorder_viq_init(DISP_REOR_BLOCKS_BLOCK_1, &dsptchr_cfg, &ingress_congs_init, &egress_congs_init, BB_ID_IMG(cpu_tx_runner_image),
        (IMAGE_5_CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) + (IMAGE_5_IMAGE_5_CPU_TX_FPM_THREAD_NUMBER << 12), dsptchr_wakeup_crdt_on_request, dsptchr_viq_dest_reor,
        DISP_REOR_VIQ_1_CPU_TX_FPM, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0, RUNNER_TASK_GROUP_NONE, active_viqs);

    /* VIQ for CPU Rx CSO
     * The credit is pushed by the dispatcher whenever one is available (the FW polls the credit table, see
     * get_dispatcher_credit(..., 1) in cpu_rx_cso.c) like on the other VIQs served by a TM runner. With a
     * wakeup request per credit the CSO task could be left waiting for a credit that was never delivered. */
    drv_dispatcher_reorder_viq_init(DISP_REOR_BLOCKS_BLOCK_1, &dsptchr_cfg, &ingress_congs_init, &egress_congs_init, BB_ID_IMG(tm2_reproc_runner_image),
        (IMAGE_10_CPU_RX_CSO_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) + (IMAGE_10_TM_REPROC_CPU_RX_CSO_THREAD_NUMBER << 12), dsptchr_wakeup_crdt_when_possible, dsptchr_viq_dest_reor,
        DISP_REOR_VIQ_1_CPU_RX_CSO, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0, RUNNER_TASK_GROUP_NONE, active_viqs);

    /* VIQ for DHD Tx Complete */
    drv_dispatcher_reorder_viq_init(DISP_REOR_BLOCKS_BLOCK_0, &dsptchr_cfg, &ingress_congs_init, &egress_congs_init, BB_ID_IMG(dhd_complete_runner_image),
        (IMAGE_6_DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) + (IMAGE_6_IMAGE_6_DHD_TX_COMPLETE_0_THREAD_NUMBER << 12), dsptchr_wakeup_crdt_when_possible, dsptchr_viq_dest_reor,
        DISP_REOR_VIQ_0_DHD_TX_COMPLETE_1, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0, RUNNER_TASK_GROUP_NONE, active_viqs);

    /* VIQ for DHD Rx Complete */
    drv_dispatcher_reorder_viq_init(DISP_REOR_BLOCKS_BLOCK_0, &dsptchr_cfg, &ingress_congs_init, &egress_congs_init, BB_ID_IMG(dhd_complete_runner_image),
        (IMAGE_6_DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) + (IMAGE_6_IMAGE_6_DHD_RX_COMPLETE_0_THREAD_NUMBER << 12), dsptchr_wakeup_crdt_when_possible, dsptchr_viq_dest_disp,
        DISP_REOR_VIQ_0_DHD_RX_COMPLETE_1, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0, DISPATCHER_GROUP_PROCESSING, active_viqs);

#ifdef CONFIG_RUNNER_SPU_OFFLOAD
    /* VIQ for SPU_RESPONSE */
    drv_dispatcher_reorder_viq_init(DISP_REOR_BLOCKS_BLOCK_0, &dsptchr_cfg, &ingress_congs_init, &egress_congs_init, BB_ID_IMG(spu_response_runner_image),
        (IMAGE_1_SPU_RESPONSE_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) + (IMAGE_1_IMAGE_1_SPU_RESPONSE_THREAD_NUMBER << 12), dsptchr_wakeup_crdt_when_possible, dsptchr_viq_dest_disp,
        DISP_REOR_VIQ_0_SPU_RESPONSE, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0, DISPATCHER_GROUP_PROCESSING, active_viqs);
#endif

    /* VIQ for IPTV */
    drv_dispatcher_reorder_viq_init(DISP_REOR_BLOCKS_BLOCK_2,
                                    &dsptchr_cfg,
                                    &ingress_congs_init,
                                    &egress_congs_init,
                                    BB_ID_BBHRX0_INGPIPE2_INGRESS0_HALF0_ID,
                                    dsptchr_viq_bbh_target_addr_normal,
                                    dsptchr_wakeup_crdt_when_possible,
                                    dsptchr_viq_dest_disp,
                                    DISP_REOR_VIQ_2_IPTV,
                                    DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
                                    DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ,
                                    1,
                                    DISPATCHER_GROUP_REPLICATION, active_viqs);

    /* VIQ for Service Queues */
    drv_dispatcher_reorder_viq_init(DISP_REOR_BLOCKS_BLOCK_2, 
                                    &dsptchr_cfg, 
                                    &ingress_congs_init, 
                                    &egress_congs_init, 
                                    BB_ID_IMG(service_queues_runner_image),
                                    (IMAGE_11_SQ_TM_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) + (IMAGE_11_TM_SERVICE_TX_GSU0_THREAD_NUMBER << 12), 
                                    dsptchr_wakeup_crdt_when_possible,
                                    dsptchr_viq_dest_reor,
                                    DISP_REOR_VIQ_2_SERVICE_QUEUES, 
                                    DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, 
                                    DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 
                                    0,
                                    RUNNER_TASK_GROUP_NONE, active_viqs);


    /* VIQ for CPU Tx Forward */
    drv_dispatcher_reorder_viq_init(DISP_REOR_BLOCKS_BLOCK_2,
        &dsptchr_cfg,
        &ingress_congs_init,
        &egress_congs_init,
        BB_ID_BBHRX0_INGPIPE2_INGRESS0_HALF0_ID,
        dsptchr_viq_bbh_target_addr_normal,
        dsptchr_wakeup_crdt_when_possible,
        dsptchr_viq_dest_disp,
        DISP_REOR_VIQ_2_CPU_TX_FORWARD, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1, DISPATCHER_GROUP_CPU_TX_REPRO, active_viqs);

    /* VIQ for Tx Mirroring 
     * Two options:
     *      - Reprocessing: [target_address = BB_ID_BBHRX0_INGPIPE2_INGRESS0_HALF0_ID; is_bbh_queue = 1; rnr_group_idx = DISPATCHER_GROUP_PROCESSING]
     *      - Requeue: [target_address = (CREDIT_TABLE_ADDRESS >> 3) + (TX_MIRROR_THREAD_NUMBER << 12); is_bbh_queue = 0; rnr_group_idx = RUNNER_TASK_GROUP_NONE] */
    drv_dispatcher_reorder_viq_init(DISP_REOR_BLOCKS_BLOCK_2, 
                                    &dsptchr_cfg, 
                                    &ingress_congs_init, 
                                    &egress_congs_init, 
                                    BB_ID_IMG(service_queues_runner_image),
                                    (IMAGE_11_TX_MIRROR_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) + (IMAGE_11_TM_SERVICE_TX_MIRROR_THREAD_NUMBER << 12), 
                                    dsptchr_wakeup_crdt_when_possible,
                                    dsptchr_viq_dest_reor,
                                    DISP_REOR_VIQ_2_MIRROR, 
                                    DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, 
                                    DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 
                                    0,
                                    RUNNER_TASK_GROUP_NONE, active_viqs);

    dispatcher_reorder_init(DISP_REOR_BLOCKS_BLOCK_0, active_viqs[0]);
    dispatcher_reorder_init(DISP_REOR_BLOCKS_BLOCK_1, active_viqs[1]);
    dispatcher_reorder_init(DISP_REOR_BLOCKS_BLOCK_2, active_viqs[2]);

    return 0;
}

static bcmos_errno _rdp_hash_init(void)
{
    bcmos_errno rc = BCM_ERR_OK;

    /* IPTV lookup: table cfg 0 */
    lkup_tbl_cfg_cntxt_cfg[HASH_TABLE_CFG_0].direct_read_en = 0;
    lkup_tbl_cfg_cntxt_cfg[HASH_TABLE_CFG_0].cam_en = 1;
    lkup_tbl_cfg_cntxt_cfg[HASH_TABLE_CFG_0].move_en = 0;
    lkup_tbl_cfg_cntxt_cfg[HASH_TABLE_CFG_0].storm_en = 0;
    lkup_tbl_cfg_cntxt_cfg[HASH_TABLE_CFG_0].aging_en = 0;
    lkup_tbl_cfg_cntxt_cfg[HASH_TABLE_CFG_0].rslt128_en = 1;
    lkup_tbl_cfg_cntxt_cfg[HASH_TABLE_CFG_0].move_mask = 0;

    mask[HASH_TABLE_CFG_0].maskh = 0xFFFFFFFF;
    mask[HASH_TABLE_CFG_0].maskl = 0xFFFFFFFF;

    /* LOCAL_IP lookup: table cfg 1 */
    lkup_tbl_cfg_cntxt_cfg[HASH_TABLE_CFG_1].direct_read_en = 0;
    lkup_tbl_cfg_cntxt_cfg[HASH_TABLE_CFG_1].cam_en = 1;
    lkup_tbl_cfg_cntxt_cfg[HASH_TABLE_CFG_1].move_en = 0;
    lkup_tbl_cfg_cntxt_cfg[HASH_TABLE_CFG_1].storm_en = 0;
    lkup_tbl_cfg_cntxt_cfg[HASH_TABLE_CFG_1].aging_en = 0;
    lkup_tbl_cfg_cntxt_cfg[HASH_TABLE_CFG_1].rslt128_en = 1;
    lkup_tbl_cfg_cntxt_cfg[HASH_TABLE_CFG_1].move_mask = 0;

    mask[HASH_TABLE_CFG_1].maskh = 0xFFFFFFFF;
    mask[HASH_TABLE_CFG_1].maskl = 0xFFFFFFFF;

    rc = drv_hash_init(lkup_tbl_cfg_cntxt_cfg, mask);

    return rc;
}

static uint32_t _fpm_init_ex(dpi_params_t *dpi_params)
{
    uint32_t rc;

    rc = drv_rnr_dma_cfg(dpi_params);
    rdd_update_global_fpm_cfg();

    return rc;
}

#if defined(CONFIG_BRCM_QEMU) 
#define UBUS_DECODER_WIN_0_31 0x83020A10
#define UBUS_DECODER_WIN_63_32 0x83020A14
#define UBUS_DECODER_WIN_95_64 0x83020A18
#define UBUS_DECODER_WIN_127_96 0x83020A1c

#define UBUS_DECODER_WIN_RGPER_0_31   0x830C8A10
#define UBUS_DECODER_WIN_RGPER_63_32  0x830C8A14
#define UBUS_DECODER_WIN_RGPER_95_64  0x830C8A18
#define UBUS_DECODER_WIN_RGPER_127_96 0x830C8A1c

static void write_to_direct_address(uint32_t physical_addr, uint32_t val)
{
    uint32_t *virt_ptr;
    virt_ptr = (uint32_t *)bdmf_ioremap((uint32_t)physical_addr, 4);
    WRITE_32(virt_ptr, val);
}
#endif

int data_path_init(dpi_params_t *dpi_params)
{
    bdmf_error_t rc = 0;
    p_dpi_cfg = dpi_params;

#if ((!defined(RDP_SIM))  && (!defined(CONFIG_BRCM_QEMU)))
    rc = data_path_init_pwr_up();
    BDMF_TRACE_RET_IF_COND(rc, rc, "ERR: data_path_init_pwr_up failed\n");
#endif

    rc = _init_tmgroup_entry_pool();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: _init_tmgroup_entry_pool failed\n");


    /*
        only programs some global variables inside the QM
        must be done before initializing the runner context (nr of us tones used by the reporting task)
    */
    rc = drv_qm_system_init(dpi_params); 

    rc = drv_fpm_init(dpi_params);

    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: _fpm_init failed\n");
    
    /* drv_cnpl_data_path_init should be before runner_init as runner_init uses counter dynamics offset */
    rc = drv_cnpl_data_path_init(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_COUNTER, CNPL_POLICER_COLOR_AWARE_ENABLE, 1, 0, CNPL_GLB_CTRL_MODE_NORMAL);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_cnpl_data_path_init failed\n");
    
    /* workaround to open decoder, need to be done by SMC to access CRDP_ING CNPL and bacif*/

#if defined(CONFIG_BRCM_QEMU) 

#ifdef RDP_SIM
    if (sim_platform_using_emu())
#endif
    {
        write_to_direct_address(UBUS_DECODER_WIN_0_31, 0x00a22000);
        write_to_direct_address(UBUS_DECODER_WIN_63_32, 0x00a22000);
        write_to_direct_address(UBUS_DECODER_WIN_95_64, 0x00315011);
        write_to_direct_address(UBUS_DECODER_WIN_127_96, 0);

        write_to_direct_address(UBUS_DECODER_WIN_RGPER_0_31, 0x00a22000);
        write_to_direct_address(UBUS_DECODER_WIN_RGPER_63_32, 0x00a22000);
        write_to_direct_address(UBUS_DECODER_WIN_RGPER_95_64, 0x00315011);
        write_to_direct_address(UBUS_DECODER_WIN_RGPER_127_96, 0);
    }

#endif

    rc = drv_cnpl_data_path_init(CNPL_ING, CNPL_ING_HW_BLOCK_ID_PON_GEM_COUNTER, CNPL_POLICER_COLOR_AWARE_ENABLE, 1, 1, CNPL_GLB_CTRL_MODE_NORMAL);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_cnpl_data_path_init failed\n");

    rc = drv_cnpl_data_path_init(CNPL_EGR, CNPL_EGR_HW_BLOCK_ID_BBH_TX_0_COUNTER, CNPL_POLICER_COLOR_AWARE_ENABLE, 1, 1, CNPL_GLB_CTRL_MODE_NORMAL);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_cnpl_data_path_init failed\n");

    rc = drv_cnpl_data_path_init(CNPL_EGR, CNPL_EGR_HW_BLOCK_ID_BBH_TX_1_COUNTER, CNPL_POLICER_COLOR_AWARE_ENABLE, 1, 1, CNPL_GLB_CTRL_MODE_NORMAL);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_cnpl_data_path_init failed\n");

    rc = drv_cnpl_data_path_init(CNPL_EGR, CNPL_EGR_HW_BLOCK_ID_BBH_TX_2_COUNTER, CNPL_POLICER_COLOR_AWARE_ENABLE, 1, 1, CNPL_GLB_CTRL_MODE_NORMAL);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_cnpl_data_path_init failed\n");

    rc = drv_cnpl_data_path_init(CNPL_DS_CMN, CNPL_DS_CMN_HW_BLOCK_ID_DROP_COUNTER, CNPL_POLICER_COLOR_AWARE_ENABLE, 1, 1, CNPL_GLB_CTRL_MODE_QM_COUNTERS);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_cnpl_data_path_init failed\n");

    rc = drv_cnpl_data_path_init(CNPL_DS_CMN, CNPL_DS_CMN_HW_BLOCK_ID_EGRESS_COUNTER, CNPL_POLICER_COLOR_AWARE_ENABLE, 1, 1, CNPL_GLB_CTRL_MODE_QM_COUNTERS);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_cnpl_data_path_init failed\n");

    rc = drv_cnpl_data_path_init(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_POLICER_COLORS, CNPL_POLICER_COLOR_AWARE_ENABLE, 1, 0, CNPL_GLB_CTRL_MODE_NORMAL);
    drv_cnpl_policer_color_group_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_cnpl_data_path_init failed\n");
    
    /* init counter groups according to project, cntr only works with CNPL_ACC and CNPL_ACC_HW_BLOCK_ID_COUNTER*/
    rc = rc ? rc : drv_cntr_group_init();

    /* should be after drv_fpm_init */
    rc = _runner_init(dpi_params);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: runner_init failed\n");

    rc = _fpm_init_ex(dpi_params);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: _fpm_init_ex failed\n");

    /* LAN pfb configuration */
    data_path_pfb_lan_config(dpi_params);

    /* reprocessing pfb configuration */
    drv_pfb_reprocessing_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: reprocessing_pfb_init failed\n");

    /* QM pfb configuration */
    rc =  drv_pfb_qm_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: qm_pfb_init failed\n");

    rc = _bbh_rx_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: bbh_rx_init failed\n");

    static const uint8_t num_ports_per_bbh[ONU_NUM_BBHTX] = { 5, 1, 5 };
    rc = drv_bbh_tx_init(dpi_params, num_ports_per_bbh);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: _bbh_tx_init failed\n");

    rc = data_path_dispatcher_reorder_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: dispatcher_init failed\n");

    /* Use image 7 address as base address for all cores to be used in bacif configuration */
    dpi_params->xpe_prog_addr = NATC_IMAGE_DYN_CODE_FUNC_BASE_ADDR;
    dpi_params->xpe_prog_size = DYNAMIC_SECTION_SIZE_PER_TASK; 
    rc = data_path_natc_init(NATC_IDX_DS, dpi_params);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: data_path_natc_init failed\n");

    rc = data_path_natc_init(NATC_IDX_US, dpi_params);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: data_path_natc_init failed\n");

    rc = drv_sbpm_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: sbpm failed\n");

    rc = drv_qm_init(dpi_params, 0 /* no_DDR = 0 means DDR can be used */);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: QM_init failed\n");

    #if 0
    rc = drv_fpm_init_memcheck(dpi_params);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: FPM sizing failed\n");
    #endif
    
    rc = qm_cpu_rx_queues_init();
    rc = rc ? rc : qm_dhd_queues_init();
#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    rc = rc ? rc : qm_spdsvc_queues_init();
#endif

    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: Custom QM_init failed\n");

#if defined(CONFIG_RUNNER_SPU_OFFLOAD)
    rc = rc ? rc : qm_spu_queue_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: spu_queues_init failed\n");
#endif

#if defined(SCORE_SUPPORT)
    rc = rc ? rc : qm_data_trace_queue_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: qm_data_trace_queue_init failed\n");

    /* Configure the QSTAT spare room profile. PEHS corresponds to QSTAT_PROPRIETARY_EMBEDDED_HEADER + EH_EGR */
    rc = rc ? rc : ag_drv_qm_qm_ddr_spare_room_set(DDR_SPARE_ROOM_QSTAT, 0 /* headroom */, QM_PEHS_16B /* pehs */, 0 /* tailroom */, 1 /* ddr_non_agg */);
#endif

    rc =  drv_gsu_mem_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: gsu_mem_init failed\n");

    rc = _rdp_hash_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: hash_init failed\n");
    
/*
    rc =  _cnpl_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: _cnpl_init failed\n");

*/
    rc = drv_tcam_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: _tcam_init failed\n");

    rc = drv_parser_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: parser_init failed\n");

    rc = tm_global_init();          /* Initialize GSU driver */
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: tm_global_init failed\n");

    if (p_dpi_cfg->number_of_service_queues)
    {
        rc = tm_service_q_init(); /* should be after tm_global_init */
        BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: tm_service_q_init failed\n");
    }

    rc = tm_cpu_rx_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: tm_cpu_rx_init failed\n");

    rc = data_path_set_crdp_nogsu_cfg();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: nogsu_cfg failed\n");

    rc = _rdp_block_enable();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: rdp block enable failed\n");

    rc = _rdp_aqm_control_init();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: rdp aqm enable failed\n");

    rc = rdd_wakeup_timer_tasks();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: rdd wakeup timer tasks failed\n");
/*
    rc = _pma_clk_enable();
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: PMA CLK enabled failed\n");
*/

#ifdef CONFIG_RUNNER_SPU_OFFLOAD
    /* set SPU vport as exception */
    rdd_vport_cfg_exception_cfg(RDD_SPU_VPORT, 1);
#endif
#if defined(CONFIG_RUNNER_GDX_SUPPORT)
    /* set GDX vport as exception */
    rdd_vport_cfg_exception_cfg(RDD_GDX_VPORT, 1);

#if defined(CONFIG_BRCM_QEMU) /* temporary for the tests */
    {
        rdpa_gdx_params_t gdx_params;
        void *temp;

        temp = rdp_mm_aligned_alloc(100, &gdx_params.base_addr);
        gdx_params.hit_value = 2 /*GDX_SKB_STATUS_HIT*/;
        gdx_params.drop_value = 3 /*GDX_SKB_STATUS_DROP*/;
        rdpa_gdx_params_set(&gdx_params);
    }
#endif
#endif
#ifndef RDP_SIM
    bcmFun_reg(BCM_FUN_ID_WAN_PFB_CONFIG, data_path_pfb_wan_config_hook);
#endif
    bdmf_trace("data path end with rc=%d:\n", rc);

#if defined(CONFIG_BRCM_SMC_BASED) && defined(CONFIG_BRCM_SMC_BOOT)
    {
        bdmf_error_t sram_done_rc = bcm_rpc_ba_notify_runner_load_sram_done();
        if (sram_done_rc)
        {
            bdmf_trace("[%s] bcm_rpc_ba_notify_runner_load_sram_done failed rc[%d]\n", __FUNCTION__, sram_done_rc);
            rc = rc ? rc : sram_done_rc;
        }
    }
#endif

    return rc;
} 

int32_t __bb_id_pm_rnr(int32_t rnr_idx)
{
    int32_t bb_id = rnr_idx % 8;
    switch (rnr_idx/8)
    {
        case 0: bb_id += BB_ID_CORE0_RUNNER0_HALF0_ID; break;
        case 1: bb_id += BB_ID_CORE0_RUNNER1_HALF0_ID; break;
        case 2: bb_id += BB_ID_CORE0_RUNNER2_HALF0_ID; break;
        default: BUG();
    }

    return bb_id;
}
