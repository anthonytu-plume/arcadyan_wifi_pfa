/*
   Copyright (c) 2026 Broadcom Limited
   All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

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

#ifndef _PM_DRV_PM50_CFG_H_
#define _PM_DRV_PM50_CFG_H_

typedef enum {
	PM_LANE_MODE_UNKNOWN,
	PM_LANE_MODE_10000,
	PM_LANE_MODE_10000_FEC_CL74,
	PM_LANE_MODE_25000,
	PM_LANE_MODE_25000_FEC_CL74,
	PM_LANE_MODE_25000_FEC_CL91,
	PM_LANE_MODE_50000,
	PM_LANE_MODE_50000_FEC_CL91,
	PM_LANE_MODE_50000_FEC_RS272,
	PM_LANE_MODE_50000_FEC_RS544
} pm50_lane_mode_t;

typedef enum {
	PM_LOOPBACK_UNKNOWN,
	PM_LOOPBACK_LOCAL,
	PM_LOOPBACK_REMOTE
} pm50_loopback_t;

typedef struct {
	/* Row 0 */
	uint64_t RX_FRAMES_64;
	uint64_t RX_FRAMES_65_127;
	uint64_t RX_FRAMES_128_255;
	uint64_t RX_FRAMES_256_511;
	uint64_t RX_FRAMES_512_1023;
	uint64_t RX_FRAMES_1024_1518;
	uint64_t RX_FRAMES_1519_1522;
	uint64_t RX_FRAMES_1519_2047;

	/* Row 1 */
	uint64_t RX_FRAMES_2048_4095;
	uint64_t RX_FRAMES_4096_9216;
	uint64_t RX_FRAMES_9217_16383;
	uint64_t RX_BROADCAST_FRAMES;

	/* Row 2 */
	uint64_t RX_FRAMES;
	uint64_t RX_GOOD_FRAMES;
	uint64_t RX_UNICAST_FRAMES;
	uint64_t RX_MULTICAST_FRAME;
	uint64_t RX_PAUSE_FRAMES;
	uint64_t RX_PFC_FRAMES;
	uint64_t RX_CONTROL_FRAMES;

	/* Row 3 */
	uint64_t RX_FCS_ERROR;
	uint64_t RX_CODE_ERRORS;
	uint64_t RX_LENGTH_OUT_OF_RANGE;
	uint64_t RX_JABBER_FRAMES;
	uint64_t RX_MTU_CHECK_ERRORS;
	uint64_t RX_OVERSIZE_ERROR;
	uint64_t RX_VLAN_FRAMES;
	uint64_t RX_DOUBLE_VLAN_FRAMES;

	/* Row 4 */
	uint64_t RX_UNSUPPORTED_OPCODE;
	uint64_t RX_UNSUPPORTED_DA;
	uint64_t RX_PROMISCUOUS_FRAMES;

	/* Row 6 */
	uint64_t RX_UNDERSIZE_FRAMES;
	uint64_t RX_FRAGMENTED_FRAMES;
	uint64_t RX_RUNT_ERROR;

	/* Row 7 */
	uint64_t TX_FRAMES_64;
	uint64_t TX_FRAMES_65_127;
	uint64_t TX_FRAMES_128_255;
	uint64_t TX_FRAMES_256_511;
	uint64_t TX_FRAMES_512_1023;
	uint64_t TX_FRAMES_1024_1518;
	uint64_t TX_FRAMES_1519_1522;
	uint64_t TX_FRAMES_1519_2047;

	/* Row 8 */
	uint64_t TX_FRAMES_2048_4095;
	uint64_t TX_FRAMES_4096_9216;
	uint64_t TX_FRAMES_9217_16383;
	uint64_t TX_BROADCAST_FRAMES;

	/* Row 10 */
	uint64_t TX_FRAMES;
	uint64_t TX_GOOD_FRAMES;
	uint64_t TX_UNICAST_FRAMES;
	uint64_t TX_UNDERRUN_FRAMES;

	/* Row 11 */
	uint64_t TX_MULTICAST_FRAMES;
	uint64_t TX_PAUSE_FRAMES;
	uint64_t TX_PFC_FRAMES;
	uint64_t TX_CONTROL_FRAMES;
	uint64_t TX_FCS_ERROR;
	uint64_t TX_ERROR_FRAMES;
	uint64_t TX_OVERSIZE_FRAMES;
	uint64_t TX_JABBER_FRAMES;

	/* Row 12 */
	uint64_t TX_RUNT_FRAMES;
	uint64_t TX_FRAGMENTED_FRAMES;
	uint64_t TX_VLAN_FRAMES;
	uint64_t TX_DOUBLE_VLAN_FRAMES;
	uint64_t RX_BYTES;
	uint64_t TX_BYTES;
} pm50_stats_t;

typedef struct {
	uint64_t timestamp;		/* Timestamp in FIFO */
	uint32_t seq_id;		/* Sequence id of TX 1588 packet */
	uint32_t sub_nanosec;	/* Sub nanoseconds of TX 1588 packet */
} pm50_timesync_fifo_status_t;

int pm_drv_pm50_cfg_init(void);
int pm_drv_pm50_reg_access_init(void);
int pm_drv_pm50_init(uint8_t instance, uint8_t lane, pm50_lane_mode_t mode);
int pm_drv_pm50_link_status_get(uint8_t instance, uint8_t lane, uint8_t *link, uint32_t *speed);
int pm_drv_pm50_diag(uint8_t instance, uint8_t lane, int level);
int pm_drv_pm50_stats_get(uint8_t instance, uint8_t lane, pm50_stats_t *stats);
int pm_drv_pm50_mac_enable_get(uint8_t instance, uint8_t lane, uint8_t *rx_en, uint8_t *tx_en);
int pm_drv_pm50_mac_enable_set(uint8_t instance, uint8_t lane, uint8_t rx_en, uint8_t tx_en);
int pm_drv_pm50_mac_loopback_get(uint8_t instance, uint8_t lane, pm50_loopback_t *loopback);
int pm_drv_pm50_mac_loopback_set(uint8_t instance, uint8_t lane, pm50_loopback_t loopback);
int pm_drv_pm50_phy_loopback_get(uint8_t instance, uint8_t lane, pm50_loopback_t *loopback);
int pm_drv_pm50_phy_loopback_set(uint8_t instance, uint8_t lane, pm50_loopback_t loopback);
int pm_drv_pm50_phy_power_set(uint8_t instance, uint8_t lane, uint8_t enable);
int pm_drv_pm50_txfir_cfg_get(uint8_t instance, uint8_t lane, int8_t *pre, int8_t *main, int8_t *post1, int8_t *post2, int8_t *hpf);
int pm_drv_pm50_txfir_cfg_set(uint8_t instance, uint8_t lane, int8_t pre, int8_t main, int8_t post1, int8_t post2, int8_t hpf);
int pm_drv_pm50_prbs(uint8_t instance, uint8_t lane, uint8_t param);
int pm_drv_pm50_mac_pause_get(uint8_t instance, uint8_t lane, int *rx_en, int *tx_en);
int pm_drv_pm50_mac_pause_set(uint8_t instance, uint8_t lane, int rx_en, int tx_en);
int pm_drv_pm50_mac_pfc_get(uint8_t instance, uint8_t lane, int *rx_en, int *tx_en);
int pm_drv_pm50_mac_pfc_set(uint8_t instance, uint8_t lane, int rx_en, int tx_en);
int pm_drv_pm50_mac_mtu_set(uint8_t instance, uint8_t lane, int mtu);
int pm_drv_pm50_timesync_interrupt_enable_get(uint8_t instance, uint8_t lane, uint8_t *enable);
int pm_drv_pm50_timesync_interrupt_enable_set(uint8_t instance, uint8_t lane, uint8_t enable);
int pm_drv_pm50_timesync_tx_info_get(uint8_t instance, uint8_t lane, pm50_timesync_fifo_status_t *timesync_fifo_status);

#endif
