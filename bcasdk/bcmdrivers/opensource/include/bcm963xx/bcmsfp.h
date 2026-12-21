/*
<:copyright-BRCM:2019:DUAL/GPL:standard 

   Copyright (c) 2019 Broadcom 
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

#ifndef _BCMSFP_H_

enum bcmsfp_mon_attr
{
    bcmsfp_mon_chan_select,
    bcmsfp_mon_has_txsd,
    bcmsfp_mon_rxsd_pin,	
    bcmsfp_mon_present,
    bcmsfp_mon_los,
    bcmsfp_mon_trx_compliance,
    bcmsfp_mon_tx_enable,
    bcmsfp_mon_rx_enable,
    bcmsfp_mon_tx_power_down,
    /* Raise the TX (laser bias) rail for a reason other than transmission - identification
     * power for a transceiver that answers I2C only with TX bias present, or the continuous
     * hold an EEPROM-polled cage needs. NOT a transmit enable: the LBE guard is untouched.
     * 'channel' selects the requester bit (BCMSFP_TX_POWER_REQ_*) so independent sources
     * compose and repeated raises from the same source stay idempotent; the rail drops only
     * once every requester has released its bit. */
    bcmsfp_mon_force_tx_power,
    /* Re-arm identification on a cage that already exhausted its EEPROM-read retries, after
     * something changed that could make it succeed (a MAC registering TX-before-detect long
     * after insertion). Write 1; no-op unless the module is seated and in the error state. */
    bcmsfp_mon_retry_probe,
    bcmsfp_mon_tx_disable,

    bcmsfp_mon_id_phys_id,
    bcmsfp_mon_id_phys_ext_id,
    bcmsfp_mon_id_connector,
    bcmsfp_mon_id_vendor_name,
    bcmsfp_mon_id_vendor_pn,
    bcmsfp_mon_id_vendor_rev,
    bcmsfp_mon_id_vendor_sn,
    bcmsfp_mon_id_date_code,
    bcmsfp_mon_id_optical_wavelength,

    bcmsfp_mon_rx_power,
    bcmsfp_mon_tx_power,
    bcmsfp_mon_temp,
    bcmsfp_mon_vcc,
    bcmsfp_mon_bias_current,
    bcmsfp_mon_xfp_rx_channel,
    bcmsfp_mon_xfp_tx_channel,
    bcmsfp_mon_xfp_password,

    /* copper sfp ethernet phy reg access */
    bcmsfp_mon_phy_reg,

    /* verbose debug logging enable toggle (0/1) */
    bcmsfp_mon_debug
};

extern int bcmsfp_debug;
#define BCMSFP_DBG(fmt, ...) do { if (unlikely(bcmsfp_debug)) pr_info("bcmsfp: " fmt, ##__VA_ARGS__); } while (0)
#define TRXBUS_DBG(fmt, ...) do { if (unlikely(bcmsfp_debug)) pr_info("trxbus: " fmt, ##__VA_ARGS__); } while (0)

/* Requester bits for bcmsfp_mon_force_tx_power ('channel' in the mon_write call). */
#define BCMSFP_TX_POWER_REQ_MAC     0   /* trxbus, for a MAC's force_tx_enable_before_detect */
#define BCMSFP_TX_POWER_REQ_BOARD   1   /* the board's own 'sfp-tx-power-for-detect' opt-in */

/* Who is allowed to drive the LBE / TX-DISABLE signal - i.e. whether transmission is
 * guarded or allowed. How that is actuated depends on the cage (SerDes pinmux, or the
 * tx-disable GPIO on a cage where LBE is not routed to the SerDes); see bcmsfp_ops
 * ::lbe_set_owner in trxbus.h. */
enum bcmsfp_lbe_owner {
    BCMSFP_OWNER_BCMSFP = 0,  /* guarded: bcmsfp holds LBE asserted (floated or driven) */
    BCMSFP_OWNER_MAC    = 1,  /* transmission allowed: LBE handed to the SerDes, or the
                               * tx-disable GPIO de-asserted on a GPIO-only cage */
};

/* WAN pinmux flavour for BCMSFP_OWNER_MAC on a SerDes-muxed cage; ignored elsewhere. */
enum bcmsfp_wan_variant {
    BCMSFP_WAN_NORMAL = 0,    /* pinctrl "active" */
    BCMSFP_WAN_WAN50  = 1,    /* pinctrl "active_wan50" */
};

enum bcmsfp_trx_compliance
{
    BCM_TRX_COMPLIANCE_UNKNOWN  = 0,
    BCM_SFF8472_CC_10GBASE_R    = (1 << 0),
    BCM_SFF8472_CC_1GBASE_X     = (1 << 1),
    BCM_SFF8024_ECC_10GBASE_T   = (1 << 2),
    BCM_SFF8024_ECC_5GBASE_T    = (1 << 3),
    BCM_SFF8024_ECC_2_5GBASE_T  = (1 << 4)
};

#define SFF8472_CC_10GBASE_R_BITS 0xf0
#define SFF8472_CC_1GBASE_X_BITS  0x0f

enum bcmsfp_connector
{
    SFF8024_CONNECTOR_COPPER_PIGTAIL    = 0x21,
    SFF8024_CONNECTOR_RJ45              = 0x22,
};

#define SFP_I2C_A0_ADDR (0xA0>>1)
#define SFP_I2C_A2_ADDR (0xA2>>1)
#define SFP_I2C_AC_PHY_ADDR (0xAC>>1)
#define XFP_I2C_ADDR SFP_I2C_A0_ADDR

#define SFP_DIAGMON_ADDRMODE 0x4

struct sfp_data;
#endif
