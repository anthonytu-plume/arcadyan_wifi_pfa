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

#ifndef _PM_DRV_PM10_CFG_H_
#define _PM_DRV_PM10_CFG_H_

typedef enum {
	PM_LANE_MODE_UNKNOWN,
	PM_LANE_MODE_10,
	PM_LANE_MODE_100,
	PM_LANE_MODE_1000,
	PM_LANE_MODE_2500,
	PM_LANE_MODE_5000,
	PM_LANE_MODE_10000
} pm10_lane_mode_t;

typedef enum {
	PM_LOOPBACK_UNKNOWN,
	PM_LOOPBACK_LOCAL,
	PM_LOOPBACK_REMOTE
} pm10_loopback_t;

typedef struct {
	uint64_t GRX64;		/* Receive 64 Byte Frame Counter */
	uint64_t GRX127;	/* Receive 65 to 127 Byte Frame Counter */
	uint64_t GRX255;	/* Receive 128 to 255 Byte Frame Counter */
	uint64_t GRX511;	/* Receive 256 to 511 Byte Frame Counter */
	uint64_t GRX1023;	/* Receive 512 to 1023 Byte Frame Counter */
	uint64_t GRX1518;	/* Receive 1024 to 1518 Byte Frame Counter */
	uint64_t GRX1522;	/* Receive 1519 to 1522 Byte Good VLAN Frame Counter */
	uint64_t GRX2047;	/* Receive 1519 to 2047 Byte Frame Counter */
	uint64_t GRX4095;	/* Receive 2048 to 4095 Byte Frame Counter */
	uint64_t GRX9216;	/* Receive 4096 to 9216 Byte Frame Counter */
	uint64_t GRX16383;	/* Receive 9217 to 16838 Byte Frame Counter */
	uint64_t GRXPKT;	/* Receive frame/packet Counter */
	uint64_t GRXUCA;	/* Receive Unicast Frame Counter */
	uint64_t GRXMCA;	/* Receive Multicast Frame Counter */
	uint64_t GRXBCA;	/* Receive Broadcast Frame Counter */
	uint64_t GRXFCS;	/* Receive FCS Error Frame Counter */
	uint64_t GRXCF;		/* Receive Control Frame Counter */
	uint64_t GRXPF;		/* Receive PAUSE Frame Counter */
	uint64_t GRXPP;		/* Receive PFC (Per-Priority Pause) Frame Counter */
	uint64_t GRXUO;		/* Receive Unsupported Opcode Frame Counter */
	uint64_t GRXUDA;	/* Receive Unsupported DA for PAUSE/PFC Frame Counter */
	uint64_t GRXWSA;	/* Receive Wrong SA Frame Counter */
	uint64_t GRXALN;	/* Receive Alignment Error Frame Counter */
	uint64_t GRXFLR;	/* Receive Length Out of Range Frame Counter */
	uint64_t GRXFRERR;	/* Receive Code Error Frame Counter */
	uint64_t GRXFCR;	/* Receive False Carrier Counter */
	uint64_t GRXOVR;	/* Receive Oversized Frame Counter */
	uint64_t GRXJBR;	/* Receive Jabber Frame Counter */
	uint64_t GRXMTUE;	/* Receive MTU Check Error Frame Counter */
	uint64_t GRXMCRC;	/* Matched CRC Frame Counter */
	uint64_t GRXPRM;	/* Receive Promiscuous Frame Counter */
	uint64_t GRXVLN;	/* Receive VLAN Tag Frame Counter */
	uint64_t GRXDVLN;	/* Receive Double VLAN Tag Frame Counter */
	uint64_t GRXTRFU;	/* Receive Truncated Frame Counter (due to RX FIFO full)*/
	uint64_t GRXPOK;	/* Receive Good Packet Counter */
	uint64_t GRXSCHCRC;	/* Receive SCH CRC Error*/
	uint64_t GRXBYT;	/* Receive Byte Counter */ // 48bit hw
	uint64_t GRXRPKT;	/* Receive RUNT Frame Counter */
	uint64_t GRXUND;	/* Receive Undersize Frame Counter */
	uint64_t GRXFRG;	/* Receive Fragment Counter */
	uint64_t GRXRBYT;	/* Receive Runt Byte Counter */ // 48bit hw

	uint64_t GTX64;		/* Transmit 64 Byte Frame Counter */
	uint64_t GTX127;	/* Transmit 65 to 127 Byte Frame Counter */
	uint64_t GTX255;	/* Transmit 128 to 255 Byte Frame Counter */
	uint64_t GTX511;	/* Transmit 256 to 511 Byte Frame Counter */
	uint64_t GTX1023;	/* Transmit 512 to 1023 Byte Frame Counter */
	uint64_t GTX1518;	/* Transmit 1024 to 1518 Byte Frame Counter */
	uint64_t GTX1522;	/* Transmit 1519 to 1522 Byte Good VLAN Frame Counter */
	uint64_t GTX2047;	/* Transmit 1519 to 2047 Byte Frame Counter */
	uint64_t GTX4095;	/* Transmit 2048 to 4095 Byte Frame Counter */
	uint64_t GTX9216;	/* Transmit 4096 to 9216 Byte Frame Counter */
	uint64_t GTX16383;	/* Transmit 9217 to 16383 Byte Frame Counter */
	uint64_t GTXPOK;	/* Transmit Good Packet Counter */
	uint64_t GTXPKT;	/* Transmit Packet/Frame Counter */
	uint64_t GTXUCA;	/* Transmit Unicast Frame Counter */
	uint64_t GTXMCA;	/* Transmit Multicast Frame Counter */
	uint64_t GTXBCA;	/* Transmit Broadcast Frame Counter */
	uint64_t GTXPF;		/* Transmit Pause Control Frame Counter */
	uint64_t GTXJBR;	/* Transmit Jabber Counter */
	uint64_t GTXFCS;	/* Transmit FCS Error Counter */
	uint64_t GTXCF;		/* Transmit Control Frame Counter */
	uint64_t GTXOVR;	/* Transmit Oversize Packet Counter */
	uint64_t GTXDFR;	/* Transmit Single Deferral Frame Counter */
	uint64_t GTXEDF;	/* Transmit Multiple Deferral Frame Counter */
	uint64_t GTXSCL;	/* Transmit Single Collision Frame Counter */
	uint64_t GTXMCL;	/* Transmit Multiple Collision Frame Counter */
	uint64_t GTXLCL;	/* Transmit Late Collision Frame Counter */
	uint64_t GTXXCL;	/* Transmit Excessive Collision Frame Counter */
	uint64_t GTXFRG;	/* Transmit Fragment Counter */
	uint64_t GTXERR;	/* Transmit Error (set by system) Counter */
	uint64_t GTXVLN;	/* Transmit VLAN Tag Frame Counter */
	uint64_t GTXDVLN;	/* Transmit Double VLAN Tag Frame Counter */
	uint64_t GTXRPKT;	/* Transmit RUNT Frame Counter */
	uint64_t GTXUFL;	/* Transmit FIFO Underrun Counter.*/
	uint64_t GTXNCL;	/* Transmit Total Collision Counter */
	uint64_t GTXBYT;	/* Transmit Byte Counter */ // 48bit hw
} pm10_stats_t;

typedef struct {
	uint64_t timestamp;		/* Timestamp in FIFO */
	uint32_t seq_id;		/* Sequence id of TX 1588 packet */
	uint32_t sub_nanosec;	/* Sub nanoseconds of TX 1588 packet */
} pm10_timesync_fifo_status_t;

int pm_drv_pm10_cfg_init(void);
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
void pm_drv_pm10_diag_lock(int instance);
void pm_drv_pm10_diag_unlock(int instance);
int pm_drv_pm10_diag_trylock(int instance);
int pm_drv_pm10_core_restart(uint8_t instance);
#endif
int pm_drv_pm10_reg_access_init(void);
int pm_drv_pm10_init(uint8_t instance, uint8_t lane, pm10_lane_mode_t mode);
int pm_drv_pm10_link_status_get(uint8_t instance, uint8_t lane, uint8_t *link, uint32_t *speed);
int pm_drv_pm10_diag(uint8_t instance, uint8_t lane, int level);
int pm_drv_pm10_stats_get(uint8_t instance, uint8_t lane, pm10_stats_t *stats);
int pm_drv_pm10_mac_enable_get(uint8_t instance, uint8_t lane, uint8_t *rx_en, uint8_t *tx_en);
int pm_drv_pm10_mac_enable_set(uint8_t instance, uint8_t lane, uint8_t rx_en, uint8_t tx_en);
int pm_drv_pm10_mac_loopback_get(uint8_t instance, uint8_t lane, pm10_loopback_t *loopback);
int pm_drv_pm10_mac_loopback_set(uint8_t instance, uint8_t lane, pm10_loopback_t loopback);
int pm_drv_pm10_phy_loopback_get(uint8_t instance, uint8_t lane, pm10_loopback_t *loopback);
int pm_drv_pm10_phy_loopback_set(uint8_t instance, uint8_t lane, pm10_loopback_t loopback);
int pm_drv_pm10_phy_power_set(uint8_t instance, uint8_t lane, uint8_t enable);
int pm_drv_pm10_txfir_cfg_get(uint8_t instance, uint8_t lane, int8_t *pre, int8_t *main, int8_t *post1, int8_t *post2, int8_t *hpf);
int pm_drv_pm10_txfir_cfg_set(uint8_t instance, uint8_t lane, int8_t pre, int8_t main, int8_t post1, int8_t post2, int8_t hpf);
int pm_drv_pm10_prbs(uint8_t instance, uint8_t lane, uint8_t param);
int pm_drv_pm10_mac_pause_get(uint8_t instance, uint8_t lane, int *rx_en, int *tx_en);
int pm_drv_pm10_mac_pause_set(uint8_t instance, uint8_t lane, int rx_en, int tx_en);
int pm_drv_pm10_mac_pfc_get(uint8_t instance, uint8_t lane, int *rx_en, int *tx_en);
int pm_drv_pm10_mac_pfc_set(uint8_t instance, uint8_t lane, int rx_en, int tx_en);
int pm_drv_pm10_mac_mtu_set(uint8_t instance, uint8_t lane, int mtu);
int pm_drv_pm10_timesync_interrupt_enable_get(uint8_t instance, uint8_t lane, uint8_t *enable);
int pm_drv_pm10_timesync_interrupt_enable_set(uint8_t instance, uint8_t lane, uint8_t enable);
int pm_drv_pm10_timesync_tx_info_get(uint8_t instance, uint8_t lane, pm10_timesync_fifo_status_t *timesync_fifo_status);

#endif
