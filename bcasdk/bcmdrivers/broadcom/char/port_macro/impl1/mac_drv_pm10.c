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

#include "mac_drv.h"
#include "pm_drv_defs.h"
#include "pm_drv_pm10_cfg.h"
#if defined(CONFIG_BCM_PTP_1588)
#include "pm_intr.h"
#endif

static mac_stats_t cached_stats[PM10_LANES];
static mac_speed_t mac_speed[PM10_LANES];
static u8 instance;

static int _mac_read_status(mac_dev_t *mac_dev, mac_status_t *mac_status)
{
	int lane = mac_dev->mac_id;

	if (mac_speed[lane] > MAC_SPEED_UNKNOWN) {
		mac_status->link = 1;
		mac_status->speed = mac_speed[lane];
		mac_status->duplex = MAC_DUPLEX_FULL;
	} else {
		mac_status->link = 0;
		mac_status->speed = MAC_SPEED_UNKNOWN;
		mac_status->duplex = MAC_DUPLEX_UNKNOWN;
	}

	mac_dev_pause_get(mac_dev, &mac_status->pause_rx, &mac_status->pause_tx);

	return 0;
}

static int _mac_enable(mac_dev_t *mac_dev)
{
	int err = 0;
	int lane = mac_dev->mac_id;

	err |= pm_drv_pm10_mac_enable_set(instance, lane, 1, 1);

	return err;
}

static int _mac_disable(mac_dev_t *mac_dev)
{
	int err = 0;
	int lane = mac_dev->mac_id;

	err |= pm_drv_pm10_mac_enable_set(instance, lane, 0, 0);

	return err;
}

static int _mac_cfg_get(mac_dev_t *mac_dev, mac_cfg_t *mac_cfg)
{
	int lane = mac_dev->mac_id;

	mac_cfg->speed = mac_speed[lane];

	return 0;
}

static int _mac_cfg_set(mac_dev_t *mac_dev, mac_cfg_t *mac_cfg)
{
	int lane = mac_dev->mac_id;

	mac_speed[lane] = mac_cfg->speed;

	if (mac_cfg->speed != MAC_SPEED_UNKNOWN)
		mac_dev->stats_refresh_interval = mac_dev_get_stats_refresh_interval(mac_dev, 48, 40, mac_cfg->speed);

	return 0;
}

static int _mac_stats_get(mac_dev_t *mac_dev, mac_stats_t *mac_stats)
{
	int lane = mac_dev->mac_id;
	mac_stats_t *cached = &cached_stats[lane];
	pm10_stats_t stats = {};

	pm_drv_pm10_stats_get(instance, lane, &stats);

	cached->rx_byte +=						stats.GRXBYT;
	cached->rx_packet +=					stats.GRXPOK;
	cached->rx_frame_64 +=					stats.GRX64;
	cached->rx_frame_65_127 +=				stats.GRX127;
	cached->rx_frame_128_255 +=				stats.GRX255;
	cached->rx_frame_256_511 +=				stats.GRX511;
	cached->rx_frame_512_1023 +=			stats.GRX1023;
	cached->rx_frame_1024_1518 +=			stats.GRX1518;
	cached->rx_frame_1519_mtu +=			stats.GRX1522 + stats.GRX2047 + stats.GRX4095 +
		stats.GRX9216 + stats.GRX16383;
	cached->rx_multicast_packet +=			stats.GRXMCA;
	cached->rx_broadcast_packet +=			stats.GRXBCA;
	cached->rx_unicast_packet +=			stats.GRXUCA;
	cached->rx_alignment_error +=			stats.GRXALN;
	cached->rx_frame_length_error +=		stats.GRXFLR;
	cached->rx_code_error +=				stats.GRXFRERR;
	cached->rx_carrier_sense_error +=		stats.GRXFCR;
	cached->rx_fcs_error +=					stats.GRXFCS;
	cached->rx_undersize_packet +=			stats.GRXUND;
	cached->rx_oversize_packet +=			stats.GRXOVR;
	cached->rx_fragments +=					stats.GRXFRG;
	cached->rx_jabber +=					stats.GRXJBR;
	cached->rx_overflow +=					stats.GRXTRFU;
	cached->rx_control_frame +=				stats.GRXCF;
	cached->rx_pause_control_frame +=		stats.GRXPF;
	cached->rx_unknown_opcode +=			stats.GRXUO;

	cached->tx_byte +=						stats.GTXBYT;
	cached->tx_packet +=					stats.GTXPOK;
	cached->tx_frame_64 +=					stats.GTX64;
	cached->tx_frame_65_127 +=				stats.GTX127;
	cached->tx_frame_128_255 +=				stats.GTX255;
	cached->tx_frame_256_511 +=				stats.GTX511;
	cached->tx_frame_512_1023 +=			stats.GTX1023;
	cached->tx_frame_1024_1518 +=			stats.GTX1518;
	cached->tx_frame_1519_mtu +=			stats.GTX1522 + stats.GTX2047 + stats.GTX4095 +
		stats.GTX9216 + stats.GTX16383;
	cached->tx_fcs_error +=					stats.GTXFCS;
	cached->tx_multicast_packet +=			stats.GTXMCA;
	cached->tx_broadcast_packet +=			stats.GTXBCA;
	cached->tx_unicast_packet +=			stats.GTXUCA;
	cached->tx_total_collision +=			stats.GTXNCL;
	cached->tx_jabber_frame +=				stats.GTXJBR;
	cached->tx_oversize_frame +=			stats.GTXOVR;
	cached->tx_undersize_frame +=			stats.GTXRPKT;
	cached->tx_fragments_frame +=			stats.GTXFRG;
	cached->tx_error +=						stats.GTXERR;
	cached->tx_underrun +=					stats.GTXUFL;
	cached->tx_excessive_collision +=		stats.GTXXCL;
	cached->tx_late_collision +=			stats.GTXLCL;
	cached->tx_single_collision +=			stats.GTXSCL;
	cached->tx_multiple_collision +=		stats.GTXMCL;
	cached->tx_pause_control_frame +=		stats.GTXPF;
	cached->tx_deferral_packet +=			stats.GTXDFR;
	cached->tx_excessive_deferral_packet +=	stats.GTXEDF;
	cached->tx_control_frame +=				stats.GTXCF;
	cached->tx_fifo_errors +=				stats.GTXUFL;

	memcpy(mac_stats, cached, sizeof(mac_stats_t));

	return 0;
}

static int _mac_stats_clear(mac_dev_t *mac_dev)
{
	int lane = mac_dev->mac_id;
	pm10_stats_t stats = {};

	/* Read hardware registers to flush Clear-on-Read counters */
	pm_drv_pm10_stats_get(instance, lane, &stats);
	memset(&cached_stats[lane], 0, sizeof(mac_stats_t));

	return 0;
}

static int _mac_loopback_get(mac_dev_t *mac_dev, mac_loopback_t *mac_loopback)
{
	int err = 0;
	int lane = mac_dev->mac_id;
	pm10_loopback_t pm10_loopback;

	err |= pm_drv_pm10_mac_loopback_get(instance, lane, &pm10_loopback);

	if (pm10_loopback == PM_LOOPBACK_LOCAL)
		*mac_loopback = MAC_LOOPBACK_LOCAL;
	else
		*mac_loopback = MAC_LOOPBACK_NONE;

	return err;
}

static int _mac_loopback_set(mac_dev_t *mac_dev, mac_loopback_t mac_loopback)
{
	int err = 0;
	int lane = mac_dev->mac_id;
	pm10_loopback_t pm10_loopback;

	if (mac_loopback == MAC_LOOPBACK_LOCAL)
		pm10_loopback = PM_LOOPBACK_LOCAL;
	else
		pm10_loopback = PM_LOOPBACK_UNKNOWN;

	err |= pm_drv_pm10_mac_loopback_set(instance, lane, pm10_loopback);

	return err;
}

static int _mac_pause_get(mac_dev_t *mac_dev, int *rx_enable, int *tx_enable)
{
	int err = 0;
	int lane = mac_dev->mac_id;

	err |= pm_drv_pm10_mac_pause_get(instance, lane, rx_enable, tx_enable);

	return err;
}

static int _mac_pause_set(mac_dev_t *mac_dev, int rx_enable, int tx_enable, char *src_addr)
{
	int err = 0;
	int lane = mac_dev->mac_id;

	err |= pm_drv_pm10_mac_pause_set(instance, lane, rx_enable, tx_enable);

	return err;
}

static int _mac_pfc_get(mac_dev_t *mac_dev, int *rx_enable, int *tx_enable)
{
	int err = 0;
	int lane = mac_dev->mac_id;

	err |= pm_drv_pm10_mac_pfc_get(instance, lane, rx_enable, tx_enable);

	return err;
}

static int _mac_pfc_set(mac_dev_t *mac_dev, int rx_enable, int tx_enable, char *src_addr)
{
	int err = 0;
	int lane = mac_dev->mac_id;

	err |= pm_drv_pm10_mac_pfc_set(instance, lane, rx_enable, tx_enable);

	return err;
}

static int _mac_mtu_set(mac_dev_t *mac_dev, int mtu)
{
	int err = 0;
	int lane = mac_dev->mac_id;

	err |= pm_drv_pm10_mac_mtu_set(instance, lane, mtu);

	return err;
}

static int _mac_timesync_interrupt_enable_get(mac_dev_t *mac_dev, uint8_t *enable)
{
	int err = 0;
	int lane = mac_dev->mac_id;

	err |= pm_drv_pm10_timesync_interrupt_enable_get(instance, lane, enable);

	return err;
}

static int _mac_timesync_interrupt_enable_set(mac_dev_t *mac_dev, uint8_t enable)
{
	int err = 0;
	int lane = mac_dev->mac_id;

	err |= pm_drv_pm10_timesync_interrupt_enable_set(instance, lane, enable);

	return err;
}

static int _mac_timesync_tx_info_get(mac_dev_t *mac_dev, mac_timesync_fifo_status_t *mac_timesync_fifo_status)
{
	int err = 0;
	int lane = mac_dev->mac_id;
	pm10_timesync_fifo_status_t timesync_fifo_status = {};

	err |= pm_drv_pm10_timesync_tx_info_get(instance, lane, &timesync_fifo_status);
	mac_timesync_fifo_status->timestamp = timesync_fifo_status.timestamp;
	mac_timesync_fifo_status->seq_id = timesync_fifo_status.seq_id;
	mac_timesync_fifo_status->sub_nanosec = timesync_fifo_status.sub_nanosec;

	return err;
}

#if defined(CONFIG_BCM_PTP_1588)
struct pm10_intr_ctx {
	mac_timesync_intr_cb_t cb;
	mac_dev_t *mac_dev;
	void *priv;
};

static struct pm10_intr_ctx pm10_intr_ctx[PM10_LANES];

static void _pm10_intr_cb(int lane, void *priv)
{
	struct pm10_intr_ctx *ctx = priv;
	if (ctx && ctx->cb)
		ctx->cb(ctx->mac_dev, ctx->priv);
}

static int _mac_timesync_interrupt_register_pm(mac_dev_t *mac_dev, mac_timesync_intr_cb_t cb, void *priv)
{
	int lane = mac_dev->mac_id;
	struct pm10_intr_ctx *ctx;

	if (lane < 0 || lane >= PM10_LANES)
		return -EINVAL;

	ctx = &pm10_intr_ctx[lane];
	ctx->cb = cb;
	ctx->mac_dev = mac_dev;
	ctx->priv = priv;

	pm10_intr_register(lane, _pm10_intr_cb, ctx);

	return 0;
}

static int _mac_timesync_interrupt_unregister_pm(mac_dev_t *mac_dev)
{
	int lane = mac_dev->mac_id;

	if (lane < 0 || lane >= PM10_LANES)
		return -EINVAL;

	pm10_intr_unregister(lane);

	memset(&pm10_intr_ctx[lane], 0, sizeof(pm10_intr_ctx[lane]));

	return 0;
}

#endif

mac_drv_t mac_drv_pm10 = {
	.mac_type = MAC_TYPE_PM10,
	.name = "PM10",
	.read_status = _mac_read_status,
	.enable = _mac_enable,
	.disable = _mac_disable,
	.cfg_get = _mac_cfg_get,
	.cfg_set = _mac_cfg_set,
	.stats_get = _mac_stats_get,
	.stats_clear = _mac_stats_clear,
	.loopback_get = _mac_loopback_get,
	.loopback_set = _mac_loopback_set,
	.pause_get = _mac_pause_get,
	.pause_set = _mac_pause_set,
	.pfc_get = _mac_pfc_get,
	.pfc_set = _mac_pfc_set,
	.mtu_set = _mac_mtu_set,
	.timesync_interrupt_enable_get = _mac_timesync_interrupt_enable_get,
	.timesync_interrupt_enable_set = _mac_timesync_interrupt_enable_set,
	.timesync_tx_info_get = _mac_timesync_tx_info_get,
#if defined(CONFIG_BCM_PTP_1588)
	.timesync_interrupt_register = _mac_timesync_interrupt_register_pm,
	.timesync_interrupt_unregister = _mac_timesync_interrupt_unregister_pm,
#endif
};
