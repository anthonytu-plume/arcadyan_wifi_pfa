/*
   Copyright (c) 2015 Broadcom Corporation
   All Rights Reserved

    <:label-BRCM:2015:DUAL/GPL:standard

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

/*
 *  Created on: Dec 2016
 *      Author: steven.hsieh@broadcom.com
 */

/*
 * Phy drivers for 63138, 63148, 4908
 */

#include "phy_drv_dsl_phy.h"
#include <linux/pm.h>
#include <linux/reboot.h>
#include "clk_rst.h"
#include "8486x_defs.h"

#if (defined(CONFIG_BCM94918) || defined(CONFIG_BCM96775)) && !defined(CONFIG_BCM_QEMU_SIM)
#include "mdio_drv_v2.h"
extern int ReadBPCMRegister(int devAddr, int wordOffset, uint32_t * value);
extern int WriteBPCMRegister(int devAddr, int wordOffset, uint32_t value);
#endif

typedef struct phy_cl45_s {
    phy_dsl_priv_m;
    void *descriptor;
    phy_drv_t *public_drv;
    int support_speed_caps; /* The hardware does not tell us correct thing, so need to guess and save here */
    int full_support_speed_caps; /* Including half duplex that MAC does not support */
} phy_cl45_t;

int dsl_runner_ext3_phy_init(phy_dev_t *phy_dev);

typedef struct phyDesc {
    int devId;
    char *devName;
    int flag;
#define CL45PHY_BRCM2P5G_CAP (1<<0)
#define CL45PHY_BRCM10G_CAP  (1<<1)
} phyDesc_t;

static phyDesc_t phyDesc[] = {
    {0xae025048, "84860", CL45PHY_BRCM2P5G_CAP},
    {0xae025040, "84861", CL45PHY_BRCM10G_CAP},
};

static inline int IsBrcm2P5G10GPhy(phy_dev_t *phy_dev)
{
    phy_cl45_t *phy_cl45 = phy_dev->priv;
    phyDesc_t *phyDesc;

    if (phy_cl45 == 0)
        return 0;

    phyDesc = phy_cl45->descriptor;
    if (phyDesc == 0)
        return 0;

    return phyDesc->flag & (CL45PHY_BRCM2P5G_CAP|CL45PHY_BRCM10G_CAP);
}

static inline int IsBrcm2P5GPhy(phy_dev_t *phy_dev)
{
    return (IsBrcm2P5G10GPhy(phy_dev) & CL45PHY_BRCM2P5G_CAP);
}

static inline int IsBrcm10GPhy(phy_dev_t *phy_dev)
{
    return (IsBrcm2P5G10GPhy(phy_dev) & CL45PHY_BRCM10G_CAP);
}

/* Adjust single port USXGMII_M or USXGMII_S so that single board ID applies */
static void dsl_usxgmii_single_port_adjustment(phy_dev_t *phy_dev)
{
    if (IS_USXGMII_MULTI_PORTS(phy_dev))
        return;

    if (!(phy_dev->inter_phy_types & INTER_PHY_TYPE_USXGMII_MP_M))
        phy_dev->usxgmii_m_type = USXGMII_S;
}

static int dsl_cl45phy_speed_set_with_an_eanbled(phy_dev_t *phy_dev, phy_speed_t speed, phy_duplex_t duplex)
{
    return phy_dev_speed_set_with_an_ctrl(phy_dev, speed, duplex, 1);
}

static int dsl_cl45phy_read_status(phy_dev_t *phy_dev);
static int dsl_cl45phy_speed_set_with_an_eanbled(phy_dev_t *phy_dev, phy_speed_t speed, phy_duplex_t duplex);
static int dsl_cl45phy_caps_get(phy_dev_t *phy_dev, int caps_type, uint32_t *caps);
static int dsl_cl45phy_loopback_set(phy_dev_t *phy_dev, int enable, phy_speed_t speed);
static int dsl_cl45phy_loopback_get(phy_dev_t *phy_dev, int *enable, phy_speed_t *speed);
static int dsl_cl45phy_wol_enable(phy_dev_t *phy_dev, wol_params_t *wol_params);
static int dsl_cl45phy_get_config_speed(phy_dev_t *phy_dev, phy_speed_t *speed, phy_duplex_t *duplex);

#define MAX_CL45_PHYS 8
int dsl_runner_ext3_phy_init(phy_dev_t *phy_dev)
{
    static phy_cl45_t phys_cl45[MAX_CL45_PHYS];
    static int init;
    phy_drv_t *phy_drv = phy_dev->phy_drv;
    phy_cl45_t *phy_cl45;
    static phy_drv_t _phy_drv;
    uint32_t phy_id;
    uint32_t caps, support_caps;
    int i, rc;
    u16 v16;

    if (phy_dev->flag & PHY_FLAG_INITED)
        return 0;
    phy_dev->flag |= PHY_FLAG_INITED;

    phy_dev->inter_phy_types = 0;
    if ((rc = phy_bus_c45_read32(phy_dev, 0x10000, &v16)))
    {
        BUG_CHECK("No PHY device at address %d exist.\n", phy_dev->addr);
        return rc;
    }

    phy_dev->autogreeen = 1;    /* By default, we use AutoGreeen mode for EEE */

    if (init > (MAX_CL45_PHYS - 1))
    {
        printk(" Error: More CL45 PHY %d requeted than supported %d\n", init+1, MAX_CL45_PHYS);
        BUG();
    }

    if (init == 0)
    {
        _phy_drv.read_status = dsl_cl45phy_read_status;
        _phy_drv.phy_type = phy_drv->phy_type;
        _phy_drv.name = phy_drv->name;
        _phy_drv.initialized = phy_drv->initialized;
        _phy_drv.speed_set = dsl_cl45phy_speed_set_with_an_eanbled;
        _phy_drv.speed_set_with_an_ctrl = phy_drv->speed_set_with_an_ctrl;
        _phy_drv.caps_get = dsl_cl45phy_caps_get;
        _phy_drv.caps_set = phy_drv->caps_set;
        _phy_drv.config_speed_get = dsl_cl45phy_get_config_speed;
        _phy_drv.phyid_get = phy_drv->phyid_get;
        _phy_drv.init = dsl_runner_ext3_phy_init;
        _phy_drv.loopback_set = dsl_cl45phy_loopback_set;
        _phy_drv.loopback_get = dsl_cl45phy_loopback_get;
        _phy_drv.pair_swap_set = phy_drv->pair_swap_set;
        _phy_drv.isolate_phy = phy_drv->isolate_phy;
        _phy_drv.super_isolate_phy = phy_drv->super_isolate_phy;
        _phy_drv.apd_get = phy_drv->apd_get;
        _phy_drv.apd_set = phy_drv->apd_set;
        _phy_drv.eee_get = phy_drv->eee_get;
        _phy_drv.eee_set = phy_drv->eee_set;
        _phy_drv.eee_resolution_get = phy_drv->eee_resolution_get;
        _phy_drv.eee_mode_set = phy_drv->eee_mode_set;
        _phy_drv.eee_mode_get = phy_drv->eee_mode_get;
        _phy_drv.cable_diag_run = phy_drv->cable_diag_run;
        _phy_drv.inter_phy_types_get = phy_drv->inter_phy_types_get;
        _phy_drv.configured_inter_phy_types_set = phy_drv->configured_inter_phy_types_set;
        _phy_drv.priv_fun = dsl_phy_exp_op;
        _phy_drv.power_set = phy_drv->power_set;
        _phy_drv.power_get = phy_drv->power_get;
        _phy_drv.get_phy_name = phy_drv->get_phy_name;
        _phy_drv.current_inter_phy_type_get = phy_drv->current_inter_phy_type_get;
#ifdef MACSEC_SUPPORT
        _phy_drv.macsec_oper = phy_drv->macsec_oper;
#endif
        _phy_drv.wol_enable = dsl_cl45phy_wol_enable;
	_phy_drv.an_restart = phy_drv->an_restart;
        _phy_drv.configured_inter_phy_speed_type_set = phy_drv->configured_inter_phy_speed_type_set;
        _phy_drv.xfi_tx_polarity_inverse_set = phy_drv->xfi_tx_polarity_inverse_set;
        _phy_drv.xfi_rx_polarity_inverse_set = phy_drv->xfi_rx_polarity_inverse_set;
        _phy_drv.wirespeed_get = phy_drv->wirespeed_get;
        _phy_drv.wirespeed_set = phy_drv->wirespeed_set;
        _phy_drv.mdix_mode_set = phy_drv->mdix_mode_set;
        _phy_drv.mdix_mode_get = phy_drv->mdix_mode_get;
        _phy_drv.mdix_status_get = phy_drv->mdix_status_get,
        _phy_drv.leds_init = dsl_phy_leds_init;
        _phy_drv.drv_init = phy_drv->drv_init;
        _phy_drv.tx_pwr_get = phy_drv->tx_pwr_get;
        _phy_drv.tx_pwr_set = phy_drv->tx_pwr_set;
    }

    phy_cl45 = phy_dev->priv = &phys_cl45[init++];
    phy_cl45->config_speed = -1;
    phy_cl45->public_drv = phy_drv;
    phy_dev->phy_drv = &_phy_drv;

    for (i=0; i<ARRAY_SIZE(phyDesc); i++)
    {
        phy_dev_phyid_get(phy_dev, &phy_id);
        if (phyDesc[i].devId == phy_id)
        {
            phy_cl45->descriptor = &phyDesc[i];
            break;
        }
    }

    dsl_usxgmii_single_port_adjustment(phy_dev);

    /* Reset PHY */
    phy_bus_c45_write32(phy_dev, 0x10000, 0x8000);
    {
        u16 timeout = 4000;
        while (--timeout) {
            phy_bus_c45_read32(phy_dev, 0x10000, &v16);
            if ((v16 & 0x8000) == 0)
                break;
            udelay(500);
        }
#ifdef __UBOOT__
        if (!timeout)
            printk("Could not reset PHY. Your PHY rev is unsupported in u-boot.\n");
#else
        if (!timeout)
            BUG_CHECK("PHY at address %d failed to reset.", phy_dev->addr);
#endif
    }

    if (phy_dev->cascade_prev)
        cascade_phy_set_common_inter_types(phy_dev->cascade_prev);
    phy_dev_configured_inter_phy_types_set(phy_dev, INTER_PHY_TYPE_UP, phy_dev->common_inter_phy_types);
    phy_dev_pair_swap_set(phy_dev, phy_dev->swap_pair);
    phy_dev_speed_set(phy_dev, PHY_SPEED_AUTO, PHY_DUPLEX_FULL);
    phy_dev_super_isolate_phy(phy_dev, 0);
    phy_dev->an_enabled = 1; /* We always use AN even for specific speed */

    if (PhyHasWakeOnLan(phy_dev)) {
        printk("%s:%d: setting phy_dev %p addr 0x%x CORE_CFG_LED4_OVERRIDE to support Wake-on-Lan\n",
               __func__, __LINE__, phy_dev, phy_dev->addr);
        phy_bus_c45_write32(phy_dev, 0x1e407d, 0x5);

        printk("%s:%d: disabling xtal_clk\n", __func__, __LINE__);
        bcm_disable_xtal_clk();
    }

    if (phy_dev->xfi_tx_polarity_inverse)
        printk("Invert XFI Tx Polarity of PHY %s at %d\n", phy_dev_get_phy_name(phy_dev), phy_dev->addr);
    phy_dev_xfi_tx_polarity_set(phy_dev, phy_dev->xfi_tx_polarity_inverse);

    if (phy_dev->xfi_rx_polarity_inverse)
        printk("Invert XFI Rx Polarity of PHY %s at %d\n", phy_dev_get_phy_name(phy_dev), phy_dev->addr);
    phy_dev_xfi_rx_polarity_set(phy_dev, phy_dev->xfi_rx_polarity_inverse);

    phy_dev_wirespeed_set(phy_dev, 0);
    
    /* Correct default Speed Caps and Repeter bit by read caps and write it back */
    phy_dev_caps_get(phy_dev, CAPS_TYPE_SUPPORTED, &support_caps);
    caps = phy_xfi_speed_cap_adjust(phy_dev, support_caps);
    caps |= support_caps & PHY_CAP_NON_SPEED_CAPS;
    phy_dev_caps_set(phy_dev, caps);

    return 0;
}

static uint32_t phy_cap_patch(phy_dev_t *phy_dev, uint32_t caps)  /* cap patch for some PHYs */
{
    static int _caps[][5] = {
        /* {PHY_CAP_10_FULL, 0xf7a61d40,  0xfffffff0}, // Leave this as an example line */
    };
    int i;
    phy_cl45_t *phy_cl45 = phy_dev->priv;

    for (i = 0; i < (int)ARRAY_SIZE(_caps); i++)
    {
        if ((((phy_dev->phy_id1<<16)|(phy_dev->phy_id2)) & _caps[i][2]) != _caps[i][1] ||
            (((phy_dev->pkg_id1<<16)|(phy_dev->pkg_id2)) & _caps[i][4]) != _caps[i][3])
            continue;
        
        if ((caps & _caps[i][0]) == _caps[i][0])
            printkwarn("PHY at %d firmware has fixed missing caps 0x%08x in 0x%08x, patch can be removed now.", 
                phy_dev->addr, _caps[i][0], caps);
        else
        {
            printk("Patch firmware of PHY at %d missing caps from 0x%08x to 0x%08x", phy_dev->addr, caps, caps | _caps[i][0]);
            caps |= _caps[i][0];
            phy_cl45->public_drv->caps_set(phy_dev, caps);
        }
        break;
    }
    return caps;
}

static int dsl_cl45phy_caps_get(phy_dev_t *phy_dev, int caps_type, uint32_t *caps)
{
    phy_cl45_t *phy_cl45 = phy_dev->priv;

    *caps = 0;
    if (caps_type == CAPS_TYPE_SUPPORTED || caps_type == CAPS_TYPE_FULL_SUPPORTED)
    {
        if (phy_cl45->support_speed_caps)
        {
            *caps = caps_type == CAPS_TYPE_SUPPORTED? phy_cl45->support_speed_caps: phy_cl45->full_support_speed_caps;
            return 0;
        }

        /* Use hardware power on advertisement caps as its support caps, since hw caps is not always correct in every chips */
        dsl_cl45phy_caps_get(phy_dev, CAPS_TYPE_ADVERTISE, caps);
        *caps |= PHY_CAP_PAUSE | PHY_CAP_PAUSE_ASYM | PHY_CAP_REPEATER;
        *caps = (*caps & (~PHY_CAP_PURE_SPEED_CAPS)) | phy_xfi_speed_cap_adjust(phy_dev, *caps);
        *caps = phy_cap_patch(phy_dev, *caps);  /* cap patch for some PHYs */

        /* Add half duplex support for Non AN link partner support */
        if (*caps & PHY_CAP_100_FULL)
            *caps |= PHY_CAP_100_HALF;
        if (*caps & PHY_CAP_10_FULL)
            *caps |= PHY_CAP_10_HALF;

        phy_cl45->full_support_speed_caps = *caps;
        phy_cl45->support_speed_caps = *caps;
        return 0;
    }
    else
        phy_cl45->public_drv->caps_get(phy_dev, caps_type, caps);

    return 0;
}

static int dsl_cl45phy_get_config_speed(phy_dev_t *phy_dev, phy_speed_t *speed, phy_duplex_t *duplex)
{
    phy_cl45_t *phy_cl45 = phy_dev->priv;

    *speed = phy_cl45->config_speed;
    *duplex = PHY_DUPLEX_FULL;
    return 0;
}

static int dsl_cl45phy_loopback_set(phy_dev_t *phy_dev, int enable, phy_speed_t speed)
{
    int rc = 0;
    u16 v16;
    int cur_loopback, caps;
    phy_speed_t cur_speed;

    dsl_cl45phy_loopback_get(phy_dev, &cur_loopback, &cur_speed);

    if(enable) {
        if (cur_loopback) {
            printk("Error: Disable loop back first before enabling it.\n");
            return -1;
        }

        if (phy_dev->link) {
            printk("Error: Disconnect the port before renabling loopback.\n");
            return -1;
        }

        if (speed == PHY_SPEED_UNKNOWN)
            speed = cascade_phy_max_speed_get(phy_dev);

        cascade_phy_dev_caps_get(phy_dev, CAPS_TYPE_ADVERTISE, &caps);
        if (!phy_dev_cap_speed_match(caps, speed)) {
            printk("Error: Speed %d Mbps is not supported by this PHY.\n", phy_speed_2_mbps(speed));
            return -1;
        }

        switch(speed) {
            case PHY_SPEED_100:
            case PHY_SPEED_1000:
                rc += phy_bus_c45_read32(phy_dev, CL45_REG_1G100M_CTL, &v16);
                phy_dev->loopback_save = v16;
                v16 &= ~CL45_REG_SPEED_MASK;
                v16 |= (speed==PHY_SPEED_1000? CL45_REG_1000M_SPEED: CL45_REG_100M_SPEED)|CL45_REG_INTNL_LOOPBACK;
                rc += phy_bus_c45_write32(phy_dev, CL45_REG_1G100M_CTL, v16);
                break;
            case PHY_SPEED_2500:
            case PHY_SPEED_10000:
                rc += phy_bus_c45_read32(phy_dev, CL45_REG_PCS_CONTROL_1, &v16);
                phy_dev->loopback_save = v16;
                v16 &= ~CL45_SPEED_SEL_MASK;
                v16 |= CL45_PCS_LOOPBACK|(speed==PHY_SPEED_2500? CL45_SPEED_SEL_2P5G: CL45_SPEED_SEL_10G);
                rc += phy_bus_c45_write32(phy_dev, CL45_REG_PCS_CONTROL_1, v16);
                break;
            default:
                break;
        }
        rc += phy_bus_c45_read32(phy_dev, CL45_REG_1G_TEST_REG, &v16);
        v16 |= CL45_FORCE_LINK_UP;
        rc += phy_bus_c45_write32(phy_dev, CL45_REG_1G_TEST_REG, v16);
    }
    else {
        /* Only do disable if enable is done by the same API, not direct register operation */
        if (!phy_dev->loopback_save) {
            printk("Error: Loopback is not enabled\n");
            return -1;
        }

        rc += phy_bus_c45_write32(phy_dev, cur_speed>PHY_SPEED_1000? CL45_REG_PCS_CONTROL_1:CL45_REG_1G100M_CTL,
                phy_dev->loopback_save);
        rc += phy_bus_c45_read32(phy_dev, CL45_REG_1G_TEST_REG, &v16);
        v16 &= ~CL45_FORCE_LINK_UP;
        rc += phy_bus_c45_write32(phy_dev, CL45_REG_1G_TEST_REG, v16);
        phy_dev->loopback_save = 0;
    }
    return rc;
}

static int dsl_cl45phy_loopback_get(phy_dev_t *phy_dev, int *enable, phy_speed_t *speed)
{
    u16 v16;
    int rc = 0;

    *enable = 0;
    if (phy_dev->loopback_save == 0)
        return 0;

    *enable = 1;

    rc += phy_bus_c45_read32(phy_dev, CL45_REG_1G100M_CTL, &v16);
    if (v16 & CL45_REG_INTNL_LOOPBACK) {
        *speed = (v16&CL45_REG_1000M_SPEED)? PHY_SPEED_1000:PHY_SPEED_100;
    }
    else {
        rc += phy_bus_c45_read32(phy_dev, CL45_REG_PCS_CONTROL_1, &v16);
        *speed = (v16 & CL45_SPEED_SEL_MASK) == CL45_SPEED_SEL_10G? PHY_SPEED_10000: PHY_SPEED_2500;
    }

    return rc;
}

static int dsl_cl45phy_read_status(phy_dev_t *phy_dev)
{
    u16 v16;
    phy_cl45_t *phy_cl45 = phy_dev->priv;
    phy_speed_t org_speed = phy_dev->speed;
    int org_link = phy_dev->link;

    if (phy_cl45->link_changed)
    {
        phy_cl45->link_changed = 0;
        goto ret;
    }

    phy_cl45->public_drv->read_status(phy_dev);

    phy_bus_c45_read32(phy_dev, CL45_REG_UDEF_STATUS, &v16);
    phy_dev->mac_link = ((v16 & CL45_UDEF_STATUS_MAC_LINK)> 0) | PHY_MAC_LINK_VALID;

    if (org_link && phy_dev->link && org_speed != phy_dev->speed)
        phy_dev->link = 0;

    if (!phy_dev->link)
        goto ret;

    /* Check Half Duplex or AN off link partner speed specially */
    if (phy_dev->speed <= PHY_SPEED_100 && phy_dev->duplex == PHY_DUPLEX_HALF)
        phy_dev->duplex = PHY_DUPLEX_FULL;  /* Pretend full duplex for MAC layer */

ret:
    if ((org_link ^ phy_dev->link) && phy_dev->configured_current_inter_phy_type == INTER_PHY_TYPE_AUTO)
    {
        if (!(!phy_dev->link && (phy_cl45->priv_flag & PHY_DSL_AN_RESTARTING)))
            phy_dev_configured_inter_phy_types_set(phy_dev, INTER_PHY_TYPE_UP, phy_dev->configured_inter_phy_types);
    }

    if (phy_dev->link && phy_cl45->priv_flag & PHY_DSL_AN_RESTARTING)
        phy_cl45->priv_flag &= ~PHY_DSL_AN_RESTARTING;

    return 0;
}

static phy_dev_t *phy_dev_for_pm_power_off;
static void (*pm_power_off_saved) (void);

static void dsl_cl45phy_pm_power_off(void)
{
    if (!phy_dev_for_pm_power_off)
        return;

    printk("%s:%d sleeping for wake-on-lan\n", __func__, __LINE__);
    // set phy speed to 100Mbps to save more power
    phy_dev_speed_set(phy_dev_for_pm_power_off, PHY_SPEED_100, PHY_DUPLEX_FULL);
    phy_bus_c45_write32(phy_dev_for_pm_power_off, 0x1d800, 0x0c01);  // enable wake-on-lan
    phy_bus_c45_write32(phy_dev_for_pm_power_off, 0x1a8ec, 0x401f);  // invert led4 to sleep

    // in case power off failed
    pm_power_off = pm_power_off_saved;
    phy_dev_speed_set(phy_dev_for_pm_power_off, PHY_SPEED_AUTO, PHY_DUPLEX_FULL);
    phy_dev_for_pm_power_off = NULL;
    printk("%s:%d failed to power off. Reboot ...\n", __func__, __LINE__);
    orderly_reboot();
}

#if (defined(CONFIG_BCM94918) || defined(CONFIG_BCM96775)) && !defined(CONFIG_BCM_QEMU_SIM)
int dsl_cl45phy_wake_timer(int minutes);
int dsl_cl45phy_wake_timer(int minutes)
{
    u16 lsb_sec = (minutes * 60) & 0xFFFF;
    u16 msb_sec = (minutes * 60) >> 16;
#if defined(CONFIG_BCM96775)
    int phy_dev_addr = 4;
#else
    int phy_dev_addr = 2;
#endif

    // Set timer value before going to deep sleep
    mdio_write_c45_register(phy_dev_addr, 1, 0xd808, lsb_sec); // set lower timer value
    mdio_write_c45_register(phy_dev_addr, 1, 0xd809, msb_sec); // set upper timer value

    return 0;
}
#endif

static int dsl_cl45phy_wol_enable(phy_dev_t *phy_dev, wol_params_t *wol_params)
{
  if (phy_dev->phy_id1 == 0xf7a6 && phy_dev->phy_id2 >= 0x1d40 && phy_dev->phy_id2 <= 0x1d6c) {
  	u16 wol_ctrl = 0;

    	if (wol_params->en_rst) {

#if defined(CONFIG_BCM96776)
	      printk("Warn:WOL ultra-low-power not supported\n");
	      return -1;
#endif
	      phy_bus_c45_write32(phy_dev, 0x1d800, 0x18);   // wol config
	      phy_bus_c45_write32(phy_dev, 0x1d802, 0x0000); // wol control

	      phy_bus_c45_write32(phy_dev, 0x1d810, 0x0000); // wol daisy config
	      phy_bus_c45_write32(phy_dev, 0x1d80F, 0x005C); // wol pad config 

	      phy_bus_c45_write32(phy_dev, 0x1d80E, 0x03C5); // wol iso cell control
	}

	phy_bus_c45_write32(phy_dev, 0x1d80b, 0x0001); // clock select

	if (wol_params->repetitions)
		phy_bus_c45_write32(phy_dev, 0x1d840, wol_params->repetitions);  // mpd config

  	phy_bus_c45_write32(phy_dev, 0x1d848,      // set MAC bits 15..0
		      (wol_params->mac_addr[4] << 8) | wol_params->mac_addr[5]);
	phy_bus_c45_write32(phy_dev, 0x1d849,      // set MAC bits 31..16
		      (wol_params->mac_addr[2] << 8) | wol_params->mac_addr[3]);
	phy_bus_c45_write32(phy_dev, 0x1d84a,      // set MAC bits 47..32
		      (wol_params->mac_addr[0] << 8) | wol_params->mac_addr[1]);

    	phy_bus_c45_write32(phy_dev, 0x1d842, 0x0); // Disable MPD
	phy_bus_c45_write32(phy_dev, 0x1d842, 0x1); // Enable MPD

	if (wol_params->en_ard) {
		phy_bus_c45_write32(phy_dev, 0x1d852, 0x1); // Enable ARD
	}

	if (wol_params->en_lnk) {
		wol_ctrl = 0x8; // Enable Link up
	}

#if (defined(CONFIG_BCM94918) || defined(CONFIG_BCM96775)) && !defined(CONFIG_BCM_QEMU_SIM)
	if (wol_params->en_rst) {
		u32 reg;
#if (defined(CONFIG_BCM94918))
		u32 clk_dev = 0x1001;
#else
		u32 clk_dev = 0x0001;

		ReadBPCMRegister(clk_dev,  0x14, &reg); // Get BPCM CLKRST_CLKRST_XTAL_OFFCHIP_BUF
		reg = reg | 0x00403000;
		WriteBPCMRegister(clk_dev, 0x14, reg);  // Set BPCM CLKRST_CLKRST_XTAL_OFFCHIP_BUF
#endif

		wol_ctrl |= 0x27;                       // Enable WOL allowing WAKE-IN signal to wake
		mdio_write_c45_register_nowait(phy_dev->addr, 0x1, 0xd802, wol_ctrl);
		ReadBPCMRegister(clk_dev,  0xE, &reg);  // Get BPCM CLKRST_XTAL_CNTL0
#if (defined(CONFIG_BCM94918))
		reg = (reg & ~0xFF) | 0x10;
#else
		reg = (reg & 0x00F00FFF) | 0x10004000;
#endif
		WriteBPCMRegister(clk_dev, 0xE, reg);   // Set BPCM CLKRST_XTAL_CNTL0
	}
	else
#endif
	{
		wol_ctrl |= 0x7;
		phy_bus_c45_write32(phy_dev, 0x1d802, wol_ctrl); // Enable WOL
	}
  } else {
        phy_bus_c45_write32(phy_dev, 0x1d813, 0);  // clear wol intr mask
	phy_bus_c45_write32(phy_dev, 0x1d804,      // set wol pkt1 bits 15..0
	    (wol_params->mac_addr[4] << 8) | wol_params->mac_addr[5]);
	phy_bus_c45_write32(phy_dev, 0x1d805,      // set wol pkt1 bits 31..16
	    (wol_params->mac_addr[2] << 8) | wol_params->mac_addr[3]);
	phy_bus_c45_write32(phy_dev, 0x1d806,      // set wol pkt1 bits 47..32
	    (wol_params->mac_addr[0] << 8) | wol_params->mac_addr[1]);

	phy_bus_c45_write32(phy_dev, 0x1d807, 0);  // set wol pkt2 bits 15..0
	phy_bus_c45_write32(phy_dev, 0x1d808, 0);  // set wol pkt2 bits 31..16
	phy_bus_c45_write32(phy_dev, 0x1d809, 0);  // set wol pkt2 bits 47..32

	phy_bus_c45_write32(phy_dev, 0x1a83b, 0xa000);  // set led4 on based on source
	phy_bus_c45_write32(phy_dev, 0x1a838, 0x100);   // set led4 source to wake-on-lan
	phy_bus_c45_write32(phy_dev, 0x1a839, 0);       // set led4 high mask
	phy_bus_c45_write32(phy_dev, 0x1a8f3, 0);       // set led4 mask source

	phy_dev_for_pm_power_off = phy_dev;
	pm_power_off_saved = pm_power_off;
	pm_power_off = dsl_cl45phy_pm_power_off;
	printk("%s:%d orderly powering off the system\n", __func__, __LINE__);
	orderly_poweroff(true);
    }
    return 0;
}
