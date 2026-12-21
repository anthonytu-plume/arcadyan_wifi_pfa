/*
    <:copyright-BRCM:2015:DUAL/GPL:standard
    
       Copyright (c) 2015 Broadcom 
       All Rights Reserved
    
    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:
    
       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.
    
    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.
    
    :>
*/

/*****************************************************************************/
/*                                                                           */
/* Include files                                                             */
/*                                                                           */
/*****************************************************************************/

#include "rdp_subsystem_common.h"
#include "rdp_drv_bbh_rx.h"
#include "rdp_common.h"
#include "xrdp_autogens.h"
extern uintptr_t xrdp_virt2phys(const ru_block_rec *ru_block, uint8_t addr_idx);

/******************************************************************************/
/*                                                                            */
/* Types and values definitions                                               */
/*                                                                            */
/******************************************************************************/

/******************************************************************************/
/*                                                                            */
/* Macros definitions                                                         */
/*                                                                            */
/******************************************************************************/

int drv_bbh_rx_pkt_size_set(uint8_t bbh_id, uint8_t min_pkt_size, uint16_t max_pkt_size)
{
#if CHIP_VER >= RDP_GEN_101
    bdmf_error_t rc;
    uint8_t index;

    rc = ag_drv_bbh_rx_general_configuration_minpkt_set(bbh_id, min_pkt_size, MIN_OMCI_PACKET_SIZE_BYTES);
    /* MAXPKT is a per-channel array - apply to all channels of this BBH_RX */
    for (index = 0; !rc && index < NUM_OF_BBH_RX_CHANNELS; index++)
        rc = ag_drv_bbh_rx_general_configuration_maxpkt_set(bbh_id, index, max_pkt_size);
    return rc;
#else
    ag_drv_bbh_rx_general_configuration_minpkt_set(bbh_id, min_pkt_size, MIN_OMCI_PACKET_SIZE_BYTES);
    return ag_drv_bbh_rx_general_configuration_maxpkt_set(bbh_id, max_pkt_size);
#endif
}

int drv_bbh_rx_pkt_size_get(uint8_t bbh_id, uint8_t *min_pkt_size, uint16_t *max_pkt_size)
{
    uint8_t min_pkt_size_omci;
    ag_drv_bbh_rx_general_configuration_minpkt_get(bbh_id, min_pkt_size, &min_pkt_size_omci);
#if CHIP_VER >= RDP_GEN_101
    /* all channel entries are programmed identically by drv_bbh_rx_pkt_size_set() */
    return ag_drv_bbh_rx_general_configuration_maxpkt_get(bbh_id, 0, max_pkt_size);
#else
    return ag_drv_bbh_rx_general_configuration_maxpkt_get(bbh_id, max_pkt_size);
#endif
}

bdmf_error_t drv_bbh_rx_channel_enable(uint8_t bbh_id, int channel_num, int enable)
{
    uint8_t pkten;
    bdmf_boolean sbpmen;
    bdmf_boolean geminit;
    bdmf_boolean grace_dis;
    ag_drv_bbh_rx_general_configuration_enable_get(bbh_id, &pkten, &sbpmen, &geminit, &grace_dis);
    
    if (enable)
    {
        pkten |= (1 << channel_num);
        sbpmen = 1;
    }
    else
    {
        pkten &= ~(1 << channel_num);
    }
    return ag_drv_bbh_rx_general_configuration_enable_set(bbh_id, pkten, sbpmen, geminit, grace_dis);
}

bdmf_error_t drv_bbh_rx_set_mac_type(uint8_t bbh_id, int channel_num, rdd_bbh_rx_mac_type mac_type)
{
    return ag_drv_bbh_rx_general_configuration_mactype_set(bbh_id, channel_num, mac_type);    
}

bdmf_error_t drv_bbh_rx_init(uint8_t bbh_id, int num_of_channels_in_this_bbhrx, bbh_rx_config *config)
{
    int channel_num, psram_index;
    bdmf_error_t rc;

    for (channel_num = 0; channel_num < num_of_channels_in_this_bbhrx; channel_num++)
    {
        rc = ag_drv_bbh_rx_general_configuration_sopoffset_set(bbh_id, channel_num, config->sopoffset);
        BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_bbh_rx_init. bbh_id: %d ;channel_num: %d\n", bbh_id, channel_num);
    }

    rc = ag_drv_bbh_rx_general_configuration_bbcfg_set(bbh_id, config->disp_bb_id, config->sbpm_bb_id);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_bbh_rx_init\n");
    
    rc = ag_drv_bbh_rx_general_configuration_ingresschannel_set(bbh_id, bbh_id);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_bbh_rx_init. bbh_id: %d\n", bbh_id);

    psram_index =  bbh_id;
    rc = ag_drv_bbh_rx_general_configuration_psrambase_set(bbh_id, xrdp_virt2phys(&RU_BLK(PSRAM_MEM), psram_index) >> 20);
    
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_bbh_rx_init. bbh_id: %d\n", bbh_id);

    rc = ag_drv_bbh_rx_general_configuration_enable_set(bbh_id, 0, 0, 1, 0);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_bbh_rx_init. bbh_id: %d\n", bbh_id);

    for (channel_num = 0; channel_num < NUM_OF_BBH_RX_CHANNELS; channel_num++)
    {
        rc = ag_drv_bbh_rx_general_configuration_mactype_set(bbh_id, channel_num, config->mac_type);
        BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_bbh_rx_init. mactype\n");

        if (bbh_id == BBH_RX_REPROCESSING)
        {
            rc = ag_drv_bbh_rx_flow_ctrl_drop_mode_set(bbh_id, channel_num, BBH_RX_FLOW_CTRL_DROP_MODE_BACKPRESSURE);
            BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_bbh_rx_init. flow_ctrl_drop_mode\n");

            rc = ag_drv_bbh_rx_flow_ctrl_bp_when_not_in_fc_set(bbh_id, channel_num, BBH_RX_FLOW_CTRL_BP_WHEN_NOT_IN_FC);
            BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: drv_bbh_rx_init. flow_ctrl_bp_when_not_in_fc\n");
        }
    }
    return BDMF_ERR_OK;
}

bdmf_error_t drv_bbh_rx_set_viq(uint8_t bbh_id, uint8_t channel_num, uint8_t viq_idx, int32_t exclusive_viq_idx)
{
    bdmf_error_t rc = BDMF_ERR_OK;
#if CHIP_VER >= RDP_GEN_101
    uint16_t portviqmask;
    bbh_rx_general_configuration_excviqmask general_configuration_excviqmask = {};
#else
    uint16_t portviqmask, excviqmask;
    bdmf_boolean excviqen;
#endif
    uint16_t viqfcenmask;

    portviqmask = (1 << viq_idx);
    viqfcenmask = (1 << viq_idx);
    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_dispviq_set(bbh_id, channel_num, viq_idx);
    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_portviqmask_set(bbh_id, channel_num, portviqmask);

    if (exclusive_viq_idx != EXCLUSIVE_VIQ_INVALID)
    {
#if CHIP_VER >= RDP_GEN_101
        general_configuration_excviqmask.excviqmask = (1 << exclusive_viq_idx); /* map each of the BBH RX channels to the exclusive VIQ as well */
        general_configuration_excviqmask.excviqen = 1;
        general_configuration_excviqmask.excviqoamen = 1;
        general_configuration_excviqmask.excviqomcien = 1;
        general_configuration_excviqmask.excviqgemen = 0;
        rc = rc ? rc : ag_drv_bbh_rx_general_configuration_excviqmask_set(bbh_id, channel_num, &general_configuration_excviqmask);
#else
        excviqmask = (1 << exclusive_viq_idx); /* map each of the BBH RX channels to the exclusive VIQ as well */
        excviqen = 1;
        rc = rc ? rc : ag_drv_bbh_rx_general_configuration_excviqmask_set(bbh_id, channel_num, excviqmask, excviqen, 1, 1);
#endif
        viqfcenmask |= (1 << exclusive_viq_idx);
    }

    /* configure dispatcher to bbh rx flow control for this port */
    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_viqfcen_set(bbh_id, channel_num, viqfcenmask);
    return rc;
}

#if CHIP_VER >= RDP_GEN_101
/*
 * Pattern match registers moved from BBH_RX to BBH_RX_COMMON: one global pattern table
 * (PATTERNCFG[0..31] = 4B patterns, PATTERNCFG[32..47] = 8B patterns) with per-port enable
 * vectors (PATTERNEN4B/8B[bbh * 8 + channel]).
 */
#define BBH_RX_COMMON_ID                0
#define BBH_RX_COMMON_PORTS_PER_BBH     8
#define BBH_RX_COMMON_8B_PATTERN_BASE   32

/* configure profile consisting of set of up to 8 pattern match rules to bbh rx common block */
bdmf_error_t drv_bbh_rx_pattern_match_filter_config(uint8_t bbh_id, bbh_rx_pattern_match_profile profile[BBH_RX_PATTERN_MATCH_NUM], bdmf_boolean reset)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t i, k;

    for (i = 0; i < BBH_RX_PATTERN_MATCH_NUM; i++)
    {
        if (profile[i].viq_idx == DISPATCHER_CHAN_VIQ_IDX_UNUSED)
            continue;

        if (i < BBH_RX_PATTERN_MATCH_LONG_IDX)
        {
            /* profile index i -> global 4B pattern i; VIQ is a VIQ number (not one-hot) */
            rc = rc ? rc : ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg_set(BBH_RX_COMMON_ID, i,
                reset ? 0 : profile[i].pattern_byte_offset, 0, reset ? 0 : 1, reset ? 0 : profile[i].viq_idx);
            rc = rc ? rc : ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b_set(BBH_RX_COMMON_ID, i,
                reset ? 0 : profile[i].pattern_data[0]);
            rc = rc ? rc : ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b_set(BBH_RX_COMMON_ID, i,
                reset ? 0 : profile[i].pattern_mask[0]);
        }
        else
        {
            /* profile index i -> global 8B pattern k: PATTERNCFG[32 + k], DATA/MASK8B[2k] and [2k + 1] */
            k = i - BBH_RX_PATTERN_MATCH_LONG_IDX;
            rc = rc ? rc : ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg_set(BBH_RX_COMMON_ID, BBH_RX_COMMON_8B_PATTERN_BASE + k,
                reset ? 0 : profile[i].pattern_byte_offset, 0, reset ? 0 : 1, reset ? 0 : profile[i].viq_idx);
            rc = rc ? rc : ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b_set(BBH_RX_COMMON_ID, 2 * k,
                reset ? 0 : profile[i].pattern_data[0]);
            rc = rc ? rc : ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b_set(BBH_RX_COMMON_ID, 2 * k,
                reset ? 0 : profile[i].pattern_mask[0]);
            rc = rc ? rc : ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b_set(BBH_RX_COMMON_ID, 2 * k + 1,
                reset ? 0 : profile[i].pattern_data[1]);
            rc = rc ? rc : ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b_set(BBH_RX_COMMON_ID, 2 * k + 1,
                reset ? 0 : profile[i].pattern_mask[1]);
        }
    }

    return rc;
}

/* enable/disable bbh rx configured pattern match filters per bbh rx channel and the associated flow control
 * pattern_match_filter_mask bits 0..LONG_IDX-1 -> 4B patterns, bits LONG_IDX..7 -> 8B patterns */
bdmf_error_t drv_bbh_rx_channel_pattern_match_enable(uint8_t bbh_id, uint8_t channel_num, uint8_t pattern_match_filter_mask, uint16_t pattern_match_viq_mask, bdmf_boolean reset)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t port_index = bbh_id * BBH_RX_COMMON_PORTS_PER_BBH + channel_num;
    uint32_t mask_4b = pattern_match_filter_mask & ((1 << BBH_RX_PATTERN_MATCH_LONG_IDX) - 1);
    uint16_t mask_8b = pattern_match_filter_mask >> BBH_RX_PATTERN_MATCH_LONG_IDX;
    uint32_t patternen_4b;
    uint16_t patternen_8b;
    uint16_t viqfcenmask;

    rc = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b_get(BBH_RX_COMMON_ID, port_index, &patternen_4b);
    rc = rc ? rc : ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b_get(BBH_RX_COMMON_ID, port_index, &patternen_8b);
    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_viqfcen_get(bbh_id, channel_num, &viqfcenmask);

    if (reset)
    {
        patternen_4b &= ~mask_4b;
        patternen_8b &= ~mask_8b;
        viqfcenmask &= ~pattern_match_viq_mask;
    }
    else
    {
        patternen_4b |= mask_4b;
        patternen_8b |= mask_8b;
        viqfcenmask |= pattern_match_viq_mask;
    }

    rc = rc ? rc : ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b_set(BBH_RX_COMMON_ID, port_index, patternen_4b);
    rc = rc ? rc : ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b_set(BBH_RX_COMMON_ID, port_index, patternen_8b);
    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_viqfcen_set(bbh_id, channel_num, viqfcenmask);

    return rc;
}
#else
/* configure profile consisting of set of up to 8 pattern match rules to bbh rx block */
bdmf_error_t drv_bbh_rx_pattern_match_filter_config(uint8_t bbh_id, bbh_rx_pattern_match_profile profile[BBH_RX_PATTERN_MATCH_NUM], bdmf_boolean reset)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t i;
    for (i = 0; i < BBH_RX_PATTERN_MATCH_NUM; i++)
    {
        if (profile[i].viq_idx == DISPATCHER_CHAN_VIQ_IDX_UNUSED)
            continue;
        else
        {
            if (!reset)
            {
                rc = rc ? rc : ag_drv_bbh_rx_general_configuration_patterncfg_set(bbh_id, i, profile[i].pattern_byte_offset, 0, 1, 1 << profile[i].viq_idx);
                if (i < BBH_RX_PATTERN_MATCH_LONG_IDX)
                {
                    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_patterndata_set(bbh_id, i, profile[i].pattern_data[0]);
                    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_patternmask_set(bbh_id, i, profile[i].pattern_mask[0]);
                }
                else
                {
                    /* to be verified */
                    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_patterndata8b_set(bbh_id, 2*(i - BBH_RX_PATTERN_MATCH_LONG_IDX), profile[i].pattern_data[0]);
                    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_patternmask8b_set(bbh_id, 2*(i - BBH_RX_PATTERN_MATCH_LONG_IDX), profile[i].pattern_mask[0]);
                    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_patterndata8b_set(bbh_id, 2*(i - BBH_RX_PATTERN_MATCH_LONG_IDX) + 1, profile[i].pattern_data[1]);
                    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_patternmask8b_set(bbh_id, 2*(i - BBH_RX_PATTERN_MATCH_LONG_IDX) + 1, profile[i].pattern_mask[1]);
                }
            }
            else
            {
                rc = rc ? rc : ag_drv_bbh_rx_general_configuration_patterncfg_set(bbh_id, i, 0, 0, 0, 0);
                if (i < BBH_RX_PATTERN_MATCH_LONG_IDX)
                {
                    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_patterndata_set(bbh_id, i, 0);
                    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_patternmask_set(bbh_id, i, 0);
                }
                else
                {
                    /* to be verified */
                    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_patterndata8b_set(bbh_id, 2*(i - BBH_RX_PATTERN_MATCH_LONG_IDX), 0);
                    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_patternmask8b_set(bbh_id, 2*(i - BBH_RX_PATTERN_MATCH_LONG_IDX), 0);
                    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_patterndata8b_set(bbh_id, 2*(i - BBH_RX_PATTERN_MATCH_LONG_IDX) + 1, 0);
                    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_patternmask8b_set(bbh_id, 2*(i - BBH_RX_PATTERN_MATCH_LONG_IDX) + 1, 0);
                }
            }
        }
    }

    return rc;
}

/* enable/disable bbh rx configured pattern match filters per bbh rx channel and the associated flow control */
bdmf_error_t drv_bbh_rx_channel_pattern_match_enable(uint8_t bbh_id, uint8_t channel_num, uint8_t pattern_match_filter_mask, uint16_t pattern_match_viq_mask, bdmf_boolean reset)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t patternen;
    uint16_t viqfcenmask; 

    rc = ag_drv_bbh_rx_general_configuration_patternen_get(bbh_id, channel_num, &patternen);
    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_viqfcen_get(bbh_id, channel_num, &viqfcenmask);

    if (reset)
    {
        patternen &= ~pattern_match_filter_mask;
        viqfcenmask &= ~pattern_match_viq_mask;
    }
    else
    {
        patternen |= pattern_match_filter_mask;
        viqfcenmask |= pattern_match_viq_mask;
    }

    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_patternen_set(bbh_id, channel_num, patternen);
    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_viqfcen_set(bbh_id, channel_num, viqfcenmask);

    return rc;
}
#endif /* CHIP_VER >= RDP_GEN_101 */


#ifdef USE_BDMF_SHELL
static bdmfmon_handle_t bbh_dir;

static int drv_bbh_rx_cli_config_get(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    rdd_bbh_rx bbh_id = parm[0].value.unumber;

    static uint32_t gen_cfg[] = {cli_bbh_rx_general_configuration_sopoffset,
            cli_bbh_rx_general_configuration_sbpmcfg};
    static uint32_t flow_ctrl_cfg[] = {cli_bbh_rx_flow_ctrl_timer};

    bdmf_session_print(session, "BBH RX configurations for bbid %d:\n", bbh_id);
    HAL_CLI_IDX_PRINT_LIST(session, bbh_rx, gen_cfg, bbh_id);

    bdmf_session_print(session, "\nFlow ctrl configurations:\n");
    HAL_CLI_IDX_PRINT_LIST(session, bbh_rx, flow_ctrl_cfg, bbh_id);
    return 0;
}

static int drv_bbh_rx_cli_port_map_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    static const char *bbh_rx_names[] = {"LAN", "WAN", "REPROCESSING"};
    int i, j;
    bdmf_boolean found;

    bdmf_session_print(session, "BBH RX Port Mapping:\n");
    bdmf_session_print(session, "====================\n");

    for (i = 0; i < BBH_RX_NUM_OF_BLOCKS; i++)
    {
        bdmf_session_print(session, "\nBBH_RX: %d (%s)\n", i, bbh_rx_names[i]);
        found = 0;

        if (i == BBH_RX_LAN)
        {
            for (j = 0; j < PROJ_DEFS_NUMBER_OF_EMACS; j++)
            {
                if (!PORT_MAPPING_ENTRY_IS_VALID(j))
                    continue;
                bdmf_session_print(session, "  emac%d (%s)  bbh_queue=%d\n",
                    j, emac_port_mapping[j].name, emac_port_mapping[j].bbh_queue);
                found = 1;
            }
        }
#ifdef CONFIG_BCM_TCONT
        if (i == BBH_RX_WAN)
        {
            bdmf_session_print(session, "  %s  bbh_queue=%d\n",
                pon_port_mapping[0].name, pon_port_mapping[0].bbh_queue);
            found = 1;
        }
#endif
        if (!found)
            bdmf_session_print(session, "  (none)\n");
    }
    return 0;
}

void drv_bbh_rx_cli_init(bdmfmon_handle_t driver_dir)
{
    bbh_dir = ag_drv_bbh_rx_cli_init(driver_dir);

    BDMFMON_MAKE_CMD(bbh_dir, "cfg_get", "bbh rx configuration", (bdmfmon_cmd_cb_t)drv_bbh_rx_cli_config_get,
        BDMFMON_MAKE_PARM("bbh_id", "bbh_id", BDMFMON_PARM_NUMBER, 0));
    BDMFMON_MAKE_CMD_NOPARM(bbh_dir, "port_map", "port to bbh_rx mapping", (bdmfmon_cmd_cb_t)drv_bbh_rx_cli_port_map_get);
}

void drv_bbh_rx_cli_exit(bdmfmon_handle_t driver_dir)
{
    if (bbh_dir)
    {
        bdmfmon_token_destroy(bbh_dir);
        bbh_dir = NULL;
    }
}
#endif /* USE_BDMF_SHELL */



