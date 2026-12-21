/*
<:copyright-BRCM:2021:DUAL/GPL:standard 

   Copyright (c) 2021 Broadcom 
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

#ifndef _TRXBUS_H_
#define _TRXBUS_H_

#include "opticaldet.h" /* for TRX_SIG_ACTIVE_POLARITY defines */
#include "bcmsfp.h"

#define BCM_I2C_PON_OPTICS_TYPE_LEGACY          0
#define BCM_I2C_PON_OPTICS_TYPE_NON_BRCM_PMD    2
#define BCM_I2C_PON_OPTICS_TYPE_SMTC            3

#define SMTC_CALIBRATION_FILE_PATH "/data/smtc_calibration" /*keeps smtc calibration values */

#if __KERNEL__
#include <linux/of.h>
int trxbus_dt_bus_get(struct device_node *dn);

struct bcmsfp_ops {
    int (*mon_read_buf)(struct sfp_data *psfp, enum bcmsfp_mon_attr attr, int channel, char **buf, int *len);
    int (*mon_read)(struct sfp_data *psfp, enum bcmsfp_mon_attr attr, int channel, long *value);
    int (*mon_write)(struct sfp_data *psfp, enum bcmsfp_mon_attr attr, int channel, long value);
    int (*mon_write_buf)(struct sfp_data *psfp, enum bcmsfp_mon_attr attr, int channel, char *buf, int count);
    int (*mon_read_raw) (struct sfp_data *psfp, int addr, int reg, u8 *buf, int len);

    /* Laser-safety actuators. trxbus decides WHEN (policy + ordering, plus the SerDes, which
     * bcmsfp never touches); bcmsfp decides HOW on this particular cage.
     *
     * lbe_set_owner: move the LBE / TX-DISABLE signal between "transmission allowed"
     *   (BCMSFP_OWNER_MAC) and "guarded" (BCMSFP_OWNER_BCMSFP). Signal only - never the rail.
     *   How that is actuated depends on the cage and is bcmsfp's business:
     *     - cage with an 'active' pinctrl state (all PON cages): the pad is muxed to the
     *       SerDes, which then drives LBE per burst. 'variant' picks active/active_wan50.
     *     - cage with no 'active' state (typical non-PON/Ethernet cage, LBE not routed to the
     *       SerDes at all): the pad stays a GPIO and TX-DISABLE is de-asserted/asserted.
     *       'variant' is meaningless there.
     * rail_set: the TX (laser bias) rail only - the polarity-independent laser-off guard.
     *   The RX rail is module power, owned by bcmsfp's own policy and by the MAC drivers via
     *   mon_write(bcmsfp_mon_rx_enable); it is deliberately NOT reachable from here.
     *
     * Both may sleep. Ordering between them is trxbus's contract - see trxbus_tx_enable() /
     * trxbus_reprotect() in trxbus.c. */
    int (*lbe_set_owner)(struct sfp_data *psfp, enum bcmsfp_lbe_owner owner,
                         enum bcmsfp_wan_variant variant);
    int (*rail_set)(struct sfp_data *psfp, int on);   /* TX (laser-safety) rail only */
    int (*power_save_set)(struct sfp_data *psfp, int on); /* Unbound / idle power savings */
};

int trxbus_module_init(int bus, struct sfp_data *psfp, struct bcmsfp_ops *ops, struct device_node *dn);
void trxbus_module_uninit(int bus);
int trxbus_module_present(int bus);
int trxbus_module_probe(int bus);
void trxbus_module_removed(int bus);

void trxbus_register_detect(void *(*detect)(int bus));
/* force_continuous: route this MAC via the continuous ownership path (§4.5) instead of the
 * rogue-sensitive handover SM - the pad is never handed to OWNER_MAC. Required for AE/PRBS/
 * Ethernet-SFP MACs; PON MACs MUST pass 0 here.
 *
 * force_tx_enable_before_detect: independent of the above. When set, TX VCC (tx-power-gpio) is
 * raised as soon as the module is inserted so the base EEPROM read (and any further raw I2C the
 * MAC's own detect_cb does) can succeed on transceivers that answer I2C only with TX bias
 * present. It is released again once detect_cb returns - from that point on TX VCC is entirely
 * this MAC's responsibility (bcmsfp_mon_tx_enable etc). Independent of a board's own
 * 'sfp-tx-power-for-detect' DTS opt-in, which provides the same behaviour without requiring a
 * MAC-side change (e.g. to enable it for a PON port without touching the PON driver). */
void trxbus_register_mac(int bus, int force_continuous, int force_tx_enable_before_detect,
    int (*detect_cb)(int bus, void *opticaldet_desc), int (*remove_cb)(int bus));
void trxbus_unregister_mac(int bus);
void trxbus_register_serdes(int bus, int (*serdes_control)(TRX_SIG_ACTIVE_POLARITY trx_lbe_polarity, TRX_SIG_ACTIVE_POLARITY trx_tx_sd_polarity, int mode));

/* Ownership-SM control surface (see docs/internalDocs/bcmsfp/bcmsfp-ownership-design.md).
 *
 * Every path that enables transmission removes the guards in the same order - SerDes config,
 * then the LBE handover, then the TX rail (last, possibly much later) - and re-arms them in the
 * exact reverse. Callers never sequence this themselves; they only declare intent:
 *
 *   trxbus_mac_rail_request  PON rail intent (coarse activation-state envelope, §13, and PWM
 *                            per-burst, §14). Honoured only once the LBE handover has happened;
 *                            a request made earlier is remembered and applied at the handover.
 *                            Safe from a tasklet (actuation is deferred).
 *   trxbus_continuous_set    AE continuous laser: full enable/disable in one call.
 *   trxbus_prbs_set          PRBS continuous laser test mode override: forces continuous laser
 *                            when enabled, and restores registered MAC baseline when disabled.
 *   trxbus_mac_link_lost     eye-safety laser-off on GENUINE link loss (background §15) - NOT
 *   trxbus_mac_link_restored on protection switching. Ownership is retained across the pair.
 *   trxbus_wan_type_set      select the WAN pinmux variant (re-protects, then re-arms).
 *
 * The LBE handover itself is not exported: it is driven by the ownership SM from
 * module-present / register_mac / register_serdes and their teardown counterparts. */
void trxbus_mac_rail_request(int bus, int on);
void trxbus_continuous_set(int bus, int on);
void trxbus_prbs_set(int bus, int on);
void trxbus_mac_link_lost(int bus);
void trxbus_mac_link_restored(int bus);
void trxbus_wan_type_set(int bus, int use_active_wan50);
void *trxbus_opticaldet_desc_get(int bus);
int trxbus_status_show(int bus, char *buf, size_t size);
int trxbus_module_read_raw(int bus, int addr, int offset, u8 *data, int len);
int trxbus_mon_read(int bus, enum bcmsfp_mon_attr attr, int channel, long *value);
int trxbus_mon_read_buf(int bus, enum bcmsfp_mon_attr attr, int channel, char **buf, int *len);
int trxbus_mon_write(int bus, enum bcmsfp_mon_attr attr, int channel, long value);
int trxbus_mon_write_buf(int bus, enum bcmsfp_mon_attr attr, int channel, char *buf, int len);
#endif
#endif
