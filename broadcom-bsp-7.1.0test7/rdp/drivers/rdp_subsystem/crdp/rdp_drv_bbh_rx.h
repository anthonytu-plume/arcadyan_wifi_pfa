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

#ifndef DRV_BBH_RX_H_INCLUDED
#define DRV_BBH_RX_H_INCLUDED

#ifdef __cplusplus
extern "C"
{
#endif

#include <ru.h>
#include <bdmf_interface.h>
#include <rdp_common.h>

#ifdef USE_BDMF_SHELL
#include <bdmf_shell.h>
#endif


typedef struct
{
    uint16_t                disp_bb_id;
    uint16_t                sbpm_bb_id;
    rdd_bbh_rx_mac_type     mac_type;
    uint8_t                 sopoffset;
} bbh_rx_config;

/* BBH_RX */
#define SBPM_PACKET_HEADER_OFFSET       24
#define SBPM_PACKET_HEADER_OFFSET_REPROCESSING 16
#define PFB_NNI_RX_WIDTH  2    /* 256   from PMA */
#define PFB_GPON_RX_WIDTH 1    /* 128  from GPON */
#define MIN_OMCI_PACKET_SIZE_BYTES (14)
#define BBHRX_GEMDONE_MAX_WAIT_ATTEMPTS (10)

#define NUM_OF_BBH_RX_CHANNELS         8    /* the number of supported ports, per BBHRX */
#define NUM_OF_BBH_RX_VIQS             9
#define NUM_OF_BBH_RX                  (NUM_OF_INGRESS_LAYOUT_BLOCKS * NUM_OF_CHANNELS_PER_INGRESS)
#define EXCLUSIVE_VIQ_INVALID          -1

/* GENERAL_CONFIGURATION_PORTTH.portthr: per-channel Port Data FIFO drop/back-pressure
 * threshold, in 32-byte resolution (FIFO size is 1KB). Its power-on-reset value is 0,
 * i.e. the FIFO is considered "over threshold" as soon as it holds any data at all, which
 * causes BBH RX to truncate-and-drop packets (PROCESSING_RX_PD error=1/err_type=3) on
 * transient internal stalls. 0x3f is the documented value to disable the effect of this
 * threshold entirely. */
#define BBH_RX_PORT_THRESHOLD_DISABLE  0x3f

/* GENERAL_CONFIGURATION_FLOWCTRL.dropnonexc: what the BBH does with a non-exclusive
 * packet while the Dispatcher is signalling flow control. 0 = back-pressure any new
 * packet (vs. passing the FC indication to the MAC, or dropping non-exclusive traffic). */
#define BBH_RX_FLOW_CTRL_DROP_MODE_BACKPRESSURE  0

/* GENERAL_CONFIGURATION_FLOWCTRL.bpnotfc: when flow control is NOT active, the BBH's
 * default behavior on reaching a full condition is to drop packets. Asserting this bit
 * makes it back-pressure instead of dropping in that case too. */
#define BBH_RX_FLOW_CTRL_BP_WHEN_NOT_IN_FC  1


typedef enum 
{
    BBH_RX_PATTERN_MATCH_IDX_0 = 0,
    BBH_RX_PATTERN_MATCH_IDX_FIRST = BBH_RX_PATTERN_MATCH_IDX_0,
    BBH_RX_PATTERN_MATCH_IDX_1 = 1,
    BBH_RX_PATTERN_MATCH_IDX_2 = 2,
    BBH_RX_PATTERN_MATCH_IDX_3 = 3,
    BBH_RX_PATTERN_MATCH_IDX_4 = 4,
    BBH_RX_PATTERN_MATCH_IDX_5 = 5,
    BBH_RX_PATTERN_MATCH_IDX_6 = 6,
    BBH_RX_PATTERN_MATCH_LONG_IDX = BBH_RX_PATTERN_MATCH_IDX_6,  /* note: idx 6 and 7 allow for 8 byte iso 4 byte matching */
    BBH_RX_PATTERN_MATCH_IDX_7 = 7,
    BBH_RX_PATTERN_MATCH_IDX_LAST = BBH_RX_PATTERN_MATCH_IDX_7,
    BBH_RX_PATTERN_MATCH_NUM = BBH_RX_PATTERN_MATCH_IDX_LAST + 1
} bbh_rx_pattern_match_idx_e;

typedef struct
{
    uint8_t viq_idx;
    bdmf_boolean exclusive_viq;
    uint8_t pattern_byte_offset;
    uint32_t pattern_data[2];
    uint32_t pattern_mask[2];
    runner_task_group_idx_e runner_group_idx;
} bbh_rx_pattern_match_profile;


int drv_bbh_rx_pkt_size_set(uint8_t bbh_id, uint8_t min_pkt_size, uint16_t max_pkt_size);
int drv_bbh_rx_pkt_size_get(uint8_t bbh_id, uint8_t *min_pkt_size, uint16_t *max_pkt_size);
bdmf_error_t drv_bbh_rx_init(uint8_t bbh_id, int num_of_channels_in_this_bbhrx, bbh_rx_config *config);
bdmf_error_t drv_bbh_rx_channel_enable(uint8_t bbh_id, int channel_num, int enable);
bdmf_error_t drv_bbh_rx_set_viq(uint8_t bbh_id, uint8_t channel_num, uint8_t viq_idx, int32_t exclusive_viq_idx);
bdmf_error_t drv_bbh_rx_channel_pattern_match_enable(uint8_t bbh_id, uint8_t channel_num, uint8_t pattern_match_filter_mask, uint16_t pattern_match_viq_mask, bdmf_boolean reset);
bdmf_error_t drv_bbh_rx_pattern_match_filter_config(uint8_t bbh_id, bbh_rx_pattern_match_profile profile[BBH_RX_PATTERN_MATCH_NUM], bdmf_boolean reset);
bdmf_error_t drv_bbh_rx_set_mac_type(uint8_t bbh_id, int channel_num, rdd_bbh_rx_mac_type mac_type);



#ifdef USE_BDMF_SHELL
void drv_bbh_rx_cli_init(bdmfmon_handle_t driver_dir);
void drv_bbh_rx_cli_exit(bdmfmon_handle_t driver_dir);
#endif

#ifdef __cplusplus
}
#endif

#endif
