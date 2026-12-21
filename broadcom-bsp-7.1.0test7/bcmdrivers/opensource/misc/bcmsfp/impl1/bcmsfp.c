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

/*
 *  Created on: Nov/2019
 *      Author: ido.brezel@broadcom.com
 */

// #define DEBUG
#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/workqueue.h>
#include <linux/i2c.h>
#include <linux/slab.h>
#include <linux/of_platform.h>
#include <linux/gpio/consumer.h>
#include <bcm_bca_extintr.h>
#include <linux/pinctrl/consumer.h>
#include <linux/of.h>
#include <linux/of_irq.h>
#include "trxbus.h"
#include <linux/version.h>
#include <linux/platform_device.h>

struct sfp_eeprom_base
{
    u8 phys_id;
    u8 phys_ext_id;
    u8 connector;
    u8 cc[8];
    u8 more_stuff[9]; /* XXX: fill this */
    char vendor_name[16];
    u8 extended_cc;
    char vendor_oui[3];
    char vendor_pn[16];
    union {
        struct {
            char vendor_rev[4];
            union {
                __be16 optical_wavelength;
                __be16 cable_compliance;
            } __packed passive;
        } __packed sfp;
        struct {
            char vendor_rev[2];
            __be16 optical_wavelength;
            __be16 optical_wavelength_tolerance;
        } __packed xfp;
    } __packed;
    u8 reserved62;
    u8 cc_base;
} __packed;

struct sfp_eeprom_ext
{
    __be16 options;
    u8 br_max;
    u8 br_min;
    char vendor_sn[16];
    char datecode[8];
    u8 diagmon;
    u8 enhopts;
    u8 sff8472_compliance;
    u8 cc_ext;
} __packed;

/* raw SFP module identification information:
 * @base SFP module identification structure
 * @exta extended SFP module identification structure
 *
 * See the SFF-8472 specification and related documents for the definition
 * of these structure members. This can be obtained from
 * ftp://ftp.seagate.com/sff
 */
struct sfp_eeprom
{
    union {
        struct sfp_eeprom_base base;
        u8 baseraw[64];
    };
    union {
        struct sfp_eeprom_ext ext;
        u8 extraw[32];
    };
    u8 vendorraw[32];
    u8 sff8079rsvd[128];
} __packed;

enum {
    SFP_E_INSERT,
    SFP_E_REMOVE,
    SFP_E_TIMEOUT,

    SFP_MOD_REMOVED = 0,
    SFP_MOD_PROBING,
    SFP_MOD_INSERTED,
    SFP_MOD_ERROR,
};

#define T_PROBE_INIT msecs_to_jiffies(500)
#define T_PROBE_RETRY msecs_to_jiffies(1000)
#define T_PROBE_RETRY_NUM 100

typedef enum
{
    GPIO_MODDEF0,
    GPIO_LOS,
    GPIO_TX_FAULT,
    GPIO_TX_DISABLE,
    GPIO_TX_POWER_DOWN,
    GPIO_TX_POWER,
    GPIO_RX_POWER,
    GPIO_MAX,
} GPIOTypes;

/**
 * @brief defines gpio component
 */
struct gpiod_component{
    /**
     * @brief  name of gpio component as it defined in xXx.dts file
     */
    char *name;
    /**
     * @brief defines direction i.e:xxx_IN for input & XXX_ASIS for HW default
     */
    enum gpiod_flags flag;
};

struct sfp_data
{
    struct device *dev;
    struct i2c_adapter *i2c;

    unsigned int (*get_present)(struct sfp_data *);

    struct gpio_desc *gpio[GPIO_MAX];
    int gpio_irq[GPIO_MAX];

    struct pinctrl_state *idle_state;
    struct pinctrl_state *active_state;
    struct pinctrl_state *active_wan50_state;
    int has_txsd;      /* DTS "tx-sd" boolean: cage wires SFP TX-SD output to SerDes input */
    struct pinctrl *pctrl;          /* single stable handle; p->state cache must persist */
    struct device_node *cage_np;    /* node describing THIS cage's GPIOs. Same as dev->of_node
                                     * for a plain cage; on 'brcm,sfp-mux' boards it is the
                                     * per-channel child (the mux parent carries only the
                                     * pinctrl scheme), so every per-cage property/GPIO lookup
                                     * must use this and not dev->of_node. */
    int rxsd_pin;
    int mod_state;
    int present;
    int retries_left;
    struct sfp_eeprom eeprom;
    struct delayed_work dwork;
    struct delayed_work dwork_poll;
    struct delayed_work dwork_irq;
    struct mutex st_mutex;
    struct mutex sm_mutex;

    int has_fixed_attribues;

    unsigned long force_tx_power; /* bcmsfp_mon_force_tx_power requester bitmask (bit 0: a bound MAC's
                             * force_tx_enable_before_detect via trxbus_module_probe(); bit 1:
                             * this board's own sfp-tx-power-for-detect opt-in via sfp_sm_event). TX
                             * rail is raised early, for the base EEPROM probe, while any bit is
                             * set, and drops once every requester has released its bit. */

    int tx_power_down_configured; /* 1 once opticaldet/trx_fixup has configured bcmsfp_mon_tx_power_down */
    int tx_power_down_val;        /* cached polarity value (0 or 1) to restore upon wake-up */

    int has_mux_attribues;
    int selected_chan;
    struct gpio_descs *gpios;
    int supports_highz;     /* float (High-Z) the inactive LBE pin instead of driving it off.
                             * = tx-disable-gpio present && !no-highz-support (High-Z is the
                             * default; see bcmsfp-background.txt §11). Electrical choice, not
                             * a guard by itself - the guard is the SFP's own pull, which only
                             * dominates while the pad genuinely floats. */
    int guard_txpower;      /* tx-power-gpio present: cut the TX rail as the polarity-independent
                             * laser-off guard while a module is present-but-inactive */
    int i2c_poll_detect;    /* no presence signal (no MODDEF0/irq): insertion is found by polling
                             * the EEPROM, so the module must stay powered while the cage is empty.
                             * Implies RX power kept on when empty (the module's Vcc/RX rail). */
    int tx_power_for_detect; /* sfp-tx-power-for-detect: opt-in for cages whose module needs
                             * the TX rail up to answer EEPROM reads. TX is raised only from insert
                             * through the base EEPROM probe (sfp_sm_event -> bcmsfp_mon_force_tx_power),
                             * not held on continuously. Board-level equivalent of a MAC's own
                             * force_tx_enable_before_detect. Requires guard_txpower. */
};

enum { sff_data, sfp_data, mux_data, };

/************** F O R W A R D  D E C L A R A T I O N S ************/
int bcmsfp_debug = 0;
EXPORT_SYMBOL(bcmsfp_debug);

static ssize_t _show_status(struct device *dev, struct device_attribute *dev_attr, char *buf);
static int sfp_mon_read(struct sfp_data *psfp, enum bcmsfp_mon_attr attr, int channel, long *value);
static int sfp_mon_read_buf(struct sfp_data *psfp, enum bcmsfp_mon_attr attr, int channel, char **buf, int *len);
static int sfp_mon_write(struct sfp_data *psfp, enum bcmsfp_mon_attr attr, int channel, long value);
static int sfp_mon_write_buf(struct sfp_data *psfp, enum bcmsfp_mon_attr attr, int channel, char *buf, int len);
static int sfp_mon_read_eeprom_raw(struct sfp_data *psfp, int addr, int reg, uint8_t *data, int len);
static int sfp_lbe_set_owner(struct sfp_data *psfp, enum bcmsfp_lbe_owner owner, enum bcmsfp_wan_variant variant);
static void sfp_lbe_protect(struct sfp_data *psfp);
static int sfp_rail_set(struct sfp_data *psfp, int on);
static int sfp_power_save_set(struct sfp_data *psfp, int on);

/*********************** S T A T I C  D A T A *********************/
/**
 * @brief list of supported gpio components that may be resident in SFP
 */
static const struct gpiod_component gpio_components[GPIO_MAX] = 
{
   { .name = "mod-def0",      .flag = GPIOD_IN  },  
   { .name = "los",           .flag = GPIOD_IN  },
   { .name = "tx-fault",      .flag = GPIOD_IN  },
   { .name = "tx-disable",    .flag = GPIOD_ASIS},
   { .name = "tx-power-down", .flag = GPIOD_ASIS},
   { .name = "tx-power",      .flag = GPIOD_ASIS},
   { .name = "rx-power",      .flag = GPIOD_ASIS},
};
static unsigned long poll_jiffies;
static struct bcmsfp_ops sfp_ops = {
    .mon_read = sfp_mon_read,
    .mon_read_buf = sfp_mon_read_buf,
    .mon_write = sfp_mon_write,
    .mon_write_buf = sfp_mon_write_buf,
    .mon_read_raw = sfp_mon_read_eeprom_raw,
    .lbe_set_owner = sfp_lbe_set_owner,
    .rail_set = sfp_rail_set,
    .power_save_set = sfp_power_save_set,
};

static const struct of_device_id of_platform_sfp_table[] = {
    { .compatible = "brcm,sfp", .data = (void *)sfp_data, },
    { .compatible = "brcm,sff", .data = (void *)sff_data, },
    { .compatible = "brcm,sfp-mux", .data = (void *)mux_data, },
    { /* end of list */ },
};

static const char * const event_strings[] = {
    [SFP_E_INSERT] = "insert",
    [SFP_E_REMOVE] = "remove",
    [SFP_E_TIMEOUT] = "timeout",
};

/******************************************************************/
static const char *event_to_str(unsigned short event)
{
    if (event >= ARRAY_SIZE(event_strings))
        return "Unknown event";
    return event_strings[event];
}

static const char *const mod_state_strings[] = {
    [SFP_MOD_REMOVED] = "empty",
    [SFP_MOD_PROBING] = "probe",
    [SFP_MOD_INSERTED] = "present",
    [SFP_MOD_ERROR] = "error",
};

static const char *mod_state_to_str(unsigned short mod_state)
{
    if (mod_state >= ARRAY_SIZE(mod_state_strings))
        return "Unknown module state";
    return mod_state_strings[mod_state];
}

static int i2c_write(struct sfp_data *psfp, u8 bus_addr, u8 dev_addr, void *buf, size_t len)
{
    struct i2c_msg msgs[1];
    int ret;

    msgs[0].addr = bus_addr;
    msgs[0].flags = 0;
    msgs[0].len = 1 + len;
    msgs[0].buf = kmalloc(1 + len, GFP_KERNEL);
    if (!msgs[0].buf)
        return -ENOMEM;

    msgs[0].buf[0] = dev_addr;
    memcpy(&msgs[0].buf[1], buf, len);

    ret = i2c_transfer(psfp->i2c, msgs, ARRAY_SIZE(msgs));

    kfree(msgs[0].buf);

    if (ret < 0)
        return ret;

    return ret == ARRAY_SIZE(msgs) ? len : 0;
}

static int i2c_read(struct sfp_data *psfp, u8 addr, u8 dev_addr, void *buf, int len)
{
    struct i2c_msg msg[2];
    int ret;
    size_t this_len;

    msg[0].addr = addr;
    msg[0].flags = 0;
    msg[0].len = 1;
    msg[0].buf = &dev_addr; /* Offset to read from */

    msg[1].addr = addr;
    msg[1].flags = I2C_M_RD;
    msg[1].len = len;
    msg[1].buf = buf;

    while (len)
    {
        this_len = len;
        if (this_len > 16)
            this_len = 16;

        msg[1].len = this_len;

        ret = i2c_transfer(psfp->i2c, msg, ARRAY_SIZE(msg));
        if (ret < 0)
            return ret;

        if (ret != ARRAY_SIZE(msg))
            break;

        msg[1].buf += this_len;
        dev_addr += this_len;
        len -= this_len;
    }

    return msg[1].buf - (u8 *)buf;
}

static int sfp_module_supported(struct sfp_data *psfp, char *buf, int size)
{
    return 1; /* TODO: */
}

static enum bcmsfp_mon_attr get_mon_ext_attr(struct device_attribute *attr)
{
    return (enum bcmsfp_mon_attr)container_of(attr, struct dev_ext_attribute, attr)->var;
}

static int sfp_mon_read_buf(struct sfp_data *psfp, enum bcmsfp_mon_attr attr, int channel, char **buf, int *len);
static ssize_t _show_buf(struct device *dev, struct device_attribute *dev_attr, char *buf)
{
    char *s = NULL;
    int ret, len = 0;
    enum bcmsfp_mon_attr attr = get_mon_ext_attr(dev_attr);
    struct sfp_data *psfp = dev_get_drvdata(dev);

    ret = sfp_mon_read_buf(psfp, attr, 0, &s, &len);
    if (ret < 0)
        return ret;

    if (s != NULL)
    {
        /* When len is not set - be cautious with non-NULL terminated buffers! */
        if (len)
        {
            return scnprintf(buf, PAGE_SIZE, "%.*s\n", len, s);
        }
        else
            return sprintf(buf, "%s\n", s);
   } 
   return 0;
}

static int sfp_mon_write_buf(struct sfp_data *psfp, enum bcmsfp_mon_attr attr, int channel, char *buf, int count);
static ssize_t _store_buf(struct device *dev, struct device_attribute *dev_attr, const char *buf, size_t count)
{
    int ret;
    enum bcmsfp_mon_attr attr = get_mon_ext_attr(dev_attr);
    struct sfp_data *psfp = dev_get_drvdata(dev);

    if ((ret = sfp_mon_write_buf(psfp, attr, 0, (char *)buf, count)))
        return ret;

    return count;
}

static int sfp_mon_read(struct sfp_data *psfp, enum bcmsfp_mon_attr attr, int channel, long *value);
static ssize_t _show(struct device *dev, struct device_attribute *dev_attr, char *buf)
{
    long v;
    int ret;
    enum bcmsfp_mon_attr attr = get_mon_ext_attr(dev_attr);
    struct sfp_data *psfp = dev_get_drvdata(dev);

    ret = sfp_mon_read(psfp, attr, 0, &v);
    if (ret < 0)
        return ret;

    return sprintf(buf, "%ld\n", v) + 1;
}

static int sfp_mon_write(struct sfp_data *psfp, enum bcmsfp_mon_attr attr, int channel, long value);
static ssize_t _store(struct device *dev, struct device_attribute *dev_attr, const char *buf, size_t count)
{
    long v;
    int ret;
    enum bcmsfp_mon_attr attr = get_mon_ext_attr(dev_attr);
    struct sfp_data *psfp = dev_get_drvdata(dev);

    ret = kstrtol(buf, 10, &v);
    if (ret)
        return ret;

    if ((ret = sfp_mon_write(psfp, attr, 0, v)) < 0)
        return ret;

    return count;
}

#define DEVICE_SFP_MON_ATTR(_name, _mode, _var) \
    static struct dev_ext_attribute dev_attr_##_name = \
        { __ATTR(_name, _mode, _show, _store), (void *)(_var) }
#define DEVICE_SFP_MON_STR_ATTR(_name, _mode, _var) \
    static struct dev_ext_attribute dev_attr_##_name = \
        { __ATTR(_name, _mode, _show_buf, _store_buf), (void *)(_var) }

DEVICE_SFP_MON_ATTR(chan, 0644, bcmsfp_mon_chan_select);

/* SFP status & properties */
DEVICE_SFP_MON_ATTR(has_txsd, 0644, bcmsfp_mon_has_txsd);
DEVICE_SFP_MON_ATTR(rxsd_pin, 0644, bcmsfp_mon_rxsd_pin);
DEVICE_SFP_MON_ATTR(present, 0644, bcmsfp_mon_present);
DEVICE_SFP_MON_ATTR(los, 0644, bcmsfp_mon_los);
DEVICE_SFP_MON_ATTR(tx_enable, 0644, bcmsfp_mon_tx_enable);
DEVICE_SFP_MON_ATTR(rx_enable, 0644, bcmsfp_mon_rx_enable);
DEVICE_SFP_MON_ATTR(tx_power_down, 0644, bcmsfp_mon_tx_power_down);
DEVICE_SFP_MON_ATTR(tx_disable, 0644, bcmsfp_mon_tx_disable);
DEVICE_SFP_MON_ATTR(trx_compliance, 0644, bcmsfp_mon_trx_compliance);
DEVICE_SFP_MON_ATTR(debug, 0644, bcmsfp_mon_debug);
static DEVICE_ATTR(status, 0444, _show_status, NULL);

/* EEPROM ID */
DEVICE_SFP_MON_ATTR(id_phys_id, 0644, bcmsfp_mon_id_phys_id);
DEVICE_SFP_MON_ATTR(id_phys_ext_id, 0644, bcmsfp_mon_id_phys_ext_id);
DEVICE_SFP_MON_ATTR(id_connector, 0644, bcmsfp_mon_id_connector);
DEVICE_SFP_MON_STR_ATTR(id_vendor_name, 0644, bcmsfp_mon_id_vendor_name);
DEVICE_SFP_MON_STR_ATTR(id_vendor_pn, 0644, bcmsfp_mon_id_vendor_pn);
DEVICE_SFP_MON_STR_ATTR(id_vendor_rev, 0644, bcmsfp_mon_id_vendor_rev);
DEVICE_SFP_MON_STR_ATTR(id_vendor_sn, 0644, bcmsfp_mon_id_vendor_sn);
DEVICE_SFP_MON_STR_ATTR(id_date_code, 0644, bcmsfp_mon_id_date_code);
DEVICE_SFP_MON_ATTR(id_optical_wavelength, 0644, bcmsfp_mon_id_optical_wavelength);

/* EEPROM HW monitoring */
DEVICE_SFP_MON_ATTR(mon_rx_power, 0644, bcmsfp_mon_rx_power);
DEVICE_SFP_MON_ATTR(mon_tx_power, 0644, bcmsfp_mon_tx_power);
DEVICE_SFP_MON_ATTR(mon_temp, 0644, bcmsfp_mon_temp);
DEVICE_SFP_MON_ATTR(mon_vcc, 0644, bcmsfp_mon_vcc);
DEVICE_SFP_MON_ATTR(mon_bias_current, 0644, bcmsfp_mon_bias_current);
DEVICE_SFP_MON_ATTR(mon_xfp_rx_channel, 0644, bcmsfp_mon_xfp_rx_channel);
DEVICE_SFP_MON_ATTR(mon_xfp_tx_channel, 0644, bcmsfp_mon_xfp_tx_channel);
DEVICE_SFP_MON_STR_ATTR(mon_xfp_password, 0644, bcmsfp_mon_xfp_password);

/* Ethernet PHY register monitoring */
DEVICE_SFP_MON_STR_ATTR(mon_phy_reg, 0644, bcmsfp_mon_phy_reg);

static struct attribute *sfp_mux_attributes[] = {
    &dev_attr_chan.attr.attr,
    NULL
};

static struct attribute *sfp_fixed_attributes[] = {
    &dev_attr_present.attr.attr,
    &dev_attr_los.attr.attr,
    &dev_attr_tx_enable.attr.attr,
    &dev_attr_rx_enable.attr.attr,
    &dev_attr_tx_power_down.attr.attr,
    &dev_attr_tx_disable.attr.attr,
    &dev_attr_has_txsd.attr.attr,
    &dev_attr_rxsd_pin.attr.attr,
    &dev_attr_debug.attr.attr,
    &dev_attr_status.attr,
    NULL,
};

static struct attribute *sfp_mon_attributes[] = {
    &dev_attr_trx_compliance.attr.attr,

    &dev_attr_id_phys_id.attr.attr,
    &dev_attr_id_phys_ext_id.attr.attr,
    &dev_attr_id_connector.attr.attr,
    &dev_attr_id_vendor_name.attr.attr,
    &dev_attr_id_vendor_pn.attr.attr,
    &dev_attr_id_vendor_rev.attr.attr,
    &dev_attr_id_vendor_sn.attr.attr,
    &dev_attr_id_date_code.attr.attr,
    &dev_attr_id_optical_wavelength.attr.attr,

    &dev_attr_mon_rx_power.attr.attr,
    &dev_attr_mon_tx_power.attr.attr,
    &dev_attr_mon_temp.attr.attr,
    &dev_attr_mon_vcc.attr.attr,
    &dev_attr_mon_bias_current.attr.attr,

    /* XXX: Should register these only for XFP */
    &dev_attr_mon_xfp_rx_channel.attr.attr,
    &dev_attr_mon_xfp_tx_channel.attr.attr,
    &dev_attr_mon_xfp_password.attr.attr,

    &dev_attr_mon_phy_reg.attr.attr,
    NULL,
};

static const struct attribute_group bcmsfp_mux_attribute_group = {
    .attrs = sfp_mux_attributes,
};

static const struct attribute_group bcmsfp_fixed_attribute_group = {
    .attrs = sfp_fixed_attributes,
};

static const struct attribute_group bcmsfp_attribute_group = {
    .attrs = sfp_mon_attributes,
};

static void sfp_mon_remove(struct sfp_data *psfp)
{
    sysfs_remove_group(&psfp->dev->kobj, &bcmsfp_attribute_group);
}

static int sfp_mon_insert(struct sfp_data *psfp)
{
    return sysfs_create_group(&psfp->dev->kobj, &bcmsfp_attribute_group);
}

static int xfp_table_select(struct sfp_data *psfp)
{
    unsigned char table = 1;
    int ret;

#define TRX_XFP_EEPROM_PAGE_SELECT 127
    if ((ret = i2c_write(psfp, XFP_I2C_ADDR, TRX_XFP_EEPROM_PAGE_SELECT, &table, 1)) < 0)
        return ret;

    dev_info(psfp->dev, "selected page %d\n", table);
    return 0;
}

static int probe_i2c(struct sfp_data *psfp)
{
    struct sfp_eeprom eeprom;
    int ret, eeprom_base = 0, addr = SFP_I2C_A0_ADDR;

    if ((ret = i2c_read(psfp, SFP_I2C_A0_ADDR, 0, &eeprom, 1)) < 0)
    {
        dev_dbg(psfp->dev, "failed to read EEPROM %d\n", ret);
        return -EAGAIN;
    }

#define PHYS_ID_XFP 0x6 /* INF 8077 */
    if (eeprom.base.phys_id == PHYS_ID_XFP)
    {
        eeprom_base = 128;
        if (xfp_table_select(psfp))
            return -EAGAIN;
    }

    if ((ret = i2c_read(psfp, addr, eeprom_base, &eeprom, sizeof(eeprom))) < 0)
    {
        dev_dbg(psfp->dev, "failed to read EEPROM %d\n", ret);
        return -EAGAIN;
    }

    if (ret != sizeof(eeprom))
    {
        dev_err(psfp->dev, "EEPROM short read: %d\n", ret);
        return -EAGAIN;
    }

    dev_info(psfp->dev, "module %.*s %.*s rev %.*s sn %.*s dc %.*s\n",
        (int)sizeof(eeprom.base.vendor_name), eeprom.base.vendor_name,
        (int)sizeof(eeprom.base.vendor_pn), eeprom.base.vendor_pn,
        (psfp->eeprom.base.phys_id == PHYS_ID_XFP) ? (int)sizeof(eeprom.base.xfp.vendor_rev) : (int)sizeof(eeprom.base.sfp.vendor_rev),
        (psfp->eeprom.base.phys_id == PHYS_ID_XFP) ? eeprom.base.xfp.vendor_rev : eeprom.base.sfp.vendor_rev,
        (int)sizeof(eeprom.ext.vendor_sn), eeprom.ext.vendor_sn,
        (int)sizeof(eeprom.ext.datecode), eeprom.ext.datecode);

    if (!sfp_module_supported(psfp, (char *)&eeprom, sizeof(eeprom)))
    {
        dev_err(psfp->dev, "module is not supported\n");
        return -EINVAL;
    }

    if (eeprom.ext.diagmon & SFP_DIAGMON_ADDRMODE)
        dev_warn(psfp->dev,
             "module address swap to access page 0xA2 is not supported.\n");
	
    psfp->eeprom = eeprom;

    sfp_mon_insert(psfp);

    return 0;
}

static unsigned int sff_get_present(struct sfp_data *psfp)
{
    return 1;
}

static unsigned int sfp_i2c_get_present(struct sfp_data *psfp)
{
    char buf;
#define SFP_PROBE_READ_BYTES 1

    return i2c_read(psfp, SFP_I2C_A0_ADDR, 0, &buf, SFP_PROBE_READ_BYTES) == SFP_PROBE_READ_BYTES ? buf : 0;
}

static unsigned int sfp_gpio_get_present(struct sfp_data *psfp)
{
    int v;

    v = gpiod_get_value_cansleep(psfp->gpio[GPIO_MODDEF0]);
    if (v < 0)
        dev_err(psfp->dev, "gpiod_get_value_cansleep failed %d %p\n", v, psfp->gpio[GPIO_MODDEF0]);

    return v;
}

static void sfp_sm_next(struct sfp_data *psfp, int mod_state, int timeout)
{
    dev_dbg(psfp->dev, "SM next: new state %s timeout %d\n", mod_state_to_str(mod_state), timeout);
    BCMSFP_DBG("SM next: state %s -> %s (timeout=%d)\n",
        mod_state_to_str(psfp->mod_state), mod_state_to_str(mod_state), timeout);

    psfp->mod_state = mod_state;
    if (timeout)
        mod_delayed_work(system_power_efficient_wq, &psfp->dwork, timeout); 
    else
        cancel_delayed_work(&psfp->dwork);
}

static int _sfp_module_gpio_get(struct sfp_data *psfp, int gpio)
{
    if (psfp->gpio[gpio])
        return gpiod_get_value_cansleep(psfp->gpio[gpio]);

    return -1;
}

static void _sfp_module_gpio_set(struct sfp_data *psfp, int gpio, int value)
{
    if (psfp->gpio[gpio])
    {
        BCMSFP_DBG("gpio_set: gpio %d (%s) -> %d\n", gpio,
            (gpio >= 0 && gpio < GPIO_MAX) ? gpio_components[gpio].name : "unknown", value);
        gpiod_direction_output(psfp->gpio[gpio], value);
    }
}

static ssize_t _show_status(struct device *dev, struct device_attribute *dev_attr, char *buf)
{
    struct sfp_data *psfp = dev_get_drvdata(dev);
    int len = 0;
    int bus = psfp->i2c ? psfp->i2c->nr : -1;

    len += scnprintf(buf + len, PAGE_SIZE - len,
        "=== BCMSFP Cage Status ===\n"
        "  Module SM State       : %s\n"
        "  Probe Retries Left    : %d/%d\n"
        "  Presence Mode         : %s\n"
        "  Present Flag          : %d\n"
        "  Guard TX-Power        : %d (%s)\n"
        "  Supports High-Z       : %d (%s)\n"
        "  TX-Power-For-Detect   : %d\n"
        "  Force TX-Power Mask   : 0x%lx (MAC: %d, Board: %d)\n"
        "  Pinctrl Handle        : %s\n"
        "  Has TX-SD             : %d\n"
        "  GPIOs:\n"
        "    RX_POWER            : %d\n"
        "    TX_POWER            : %d\n"
        "    TX_DISABLE (LBE)    : %d\n"
        "    MODDEF0             : %d\n"
        "    LOS                 : %d\n"
        "    TX_POWER_DOWN       : %d\n\n",
        mod_state_to_str(psfp->mod_state),
        psfp->retries_left, T_PROBE_RETRY_NUM,
        psfp->i2c_poll_detect ? "i2c-poll" : (psfp->gpio[GPIO_MODDEF0] ? "moddef0" : "sff"),
        psfp->present,
        psfp->guard_txpower, psfp->guard_txpower ? "tx-power-gpio" : "none",
        psfp->supports_highz, psfp->supports_highz ? "High-Z float" : "Driven-off",
        psfp->tx_power_for_detect,
        psfp->force_tx_power,
        test_bit(BCMSFP_TX_POWER_REQ_MAC, &psfp->force_tx_power) ? 1 : 0,
        test_bit(BCMSFP_TX_POWER_REQ_BOARD, &psfp->force_tx_power) ? 1 : 0,
        psfp->pctrl ? "active" : "none",
        psfp->has_txsd,
        _sfp_module_gpio_get(psfp, GPIO_RX_POWER),
        _sfp_module_gpio_get(psfp, GPIO_TX_POWER),
        _sfp_module_gpio_get(psfp, GPIO_TX_DISABLE),
        _sfp_module_gpio_get(psfp, GPIO_MODDEF0),
        _sfp_module_gpio_get(psfp, GPIO_LOS),
        _sfp_module_gpio_get(psfp, GPIO_TX_POWER_DOWN)
    );

    if (bus >= 0)
        len += trxbus_status_show(bus, buf + len, PAGE_SIZE - len);

    return len;
}

/* Deeper empty-cage power saving (background §4): float output-type control GPIOs to input.
 * On I2C-poll cages, RX rail (and TX rail if needed for detect) stays driven to power the EEPROM poll,
 * but control GPIOs (TX_DISABLE, TX_POWER_DOWN) must still be floated to input.
 * MUST run AFTER sfp_lbe_protect(): that call (re-)claims and drives the LBE/TX-DISABLE
 * pad, so floating it first would immediately be undone. */
static void bcmsfp_empty_cage_gpios_float(struct sfp_data *psfp)
{
    if (!psfp->i2c_poll_detect)
    {
        if (psfp->gpio[GPIO_TX_POWER])
            gpiod_direction_input(psfp->gpio[GPIO_TX_POWER]);
        if (psfp->gpio[GPIO_RX_POWER])
            gpiod_direction_input(psfp->gpio[GPIO_RX_POWER]);
    }

    if (psfp->gpio[GPIO_TX_DISABLE] && psfp->supports_highz)
        gpiod_direction_input(psfp->gpio[GPIO_TX_DISABLE]);

    if (psfp->gpio[GPIO_TX_POWER_DOWN])
        gpiod_direction_input(psfp->gpio[GPIO_TX_POWER_DOWN]);
}

/* Empty-cage module-power posture - the single owner of the background §4 table. Used by
 * probe (cage starts out empty) and by removal. bcmsfp owns module power end-to-end; trxbus
 * never drives the RX rail and only cuts the TX rail as the laser guard. */
static void bcmsfp_empty_cage_power_apply(struct sfp_data *psfp)
{
    int keep_tx = psfp->i2c_poll_detect && (psfp->tx_power_for_detect ||
        test_bit(BCMSFP_TX_POWER_REQ_MAC, &psfp->force_tx_power));

    BCMSFP_DBG("empty_cage_power_apply: i2c_poll=%d, force_tx_power=0x%lx, keep_tx=%d\n",
        psfp->i2c_poll_detect, psfp->force_tx_power, keep_tx);

    /* A cage that detects insertion by I2C-polling the EEPROM (no MODDEF0/irq) must keep the
     * module powered to see the next insertion - RX power stays on, and TX power too if
     * force_tx_enable_before_detect or sfp-tx-power-for-detect is set (for transceivers that
     * require TX bias to answer I2C reads). Every other cage powers down completely. */
    _sfp_module_gpio_set(psfp, GPIO_RX_POWER, psfp->i2c_poll_detect ? 1 : 0);

    if (keep_tx) {
        if (psfp->tx_power_for_detect)
            set_bit(BCMSFP_TX_POWER_REQ_BOARD, &psfp->force_tx_power);
    } else {
        psfp->force_tx_power = 0;
    }
    _sfp_module_gpio_set(psfp, GPIO_TX_POWER, psfp->force_tx_power != 0);

    bcmsfp_empty_cage_gpios_float(psfp);
}

static void sfp_sm_mod_present(struct sfp_data *psfp)
{
    trxbus_module_present(psfp->i2c->nr);
}

/* Return the module-side hardware to the guaranteed-laser-off posture. bcmsfp owns every
 * step here (TX rail, LBE pad, module power); the SerDes is trxbus's to quiesce.
 *
 * Guards are re-armed in the exact reverse of the order they are removed
 * (see trxbus_tx_enable(): SerDes config -> LBE handover -> TX rail):
 *   1. cut the TX rail   - the hot side, and the polarity-independent guard
 *   2. LBE pad protected - float (High-Z) so the SFP's own pull asserts TX-DISABLE, else
 *                          driven to the disable level
 *   3. module power       - only when the cage is empty
 */
static void sfp_sm_hw_deactivate(struct sfp_data *psfp, int physical_removal)
{
    sfp_lbe_protect(psfp);

    if (physical_removal)
    {
        bcmsfp_empty_cage_power_apply(psfp);
    }
    else
    {
        /* Probing failure / error with the module still seated. TX power stays off (no
         * emission) but RX power is left on so the module can recover or be re-probed. */
        psfp->force_tx_power = 0;
        _sfp_module_gpio_set(psfp, GPIO_TX_POWER, 0);
    }
}

static void sfp_sm_mod_remove(struct sfp_data *psfp)
{
    sfp_mon_remove(psfp);

    /* trxbus first: it owns the SerDes and, while the EEPROM-derived polarities are still
     * valid, drives the protected sequence (TX rail off -> LBE pad protected -> SerDes
     * laser_off). Our own posture is applied afterwards so the empty-cage GPIO float is the
     * last word and is not undone by trxbus re-driving the rail. */
    trxbus_module_removed(psfp->i2c->nr);

    sfp_sm_hw_deactivate(psfp, 1);

    memset(&psfp->eeprom, 0, sizeof(struct sfp_eeprom));
    psfp->tx_power_down_configured = 0;
    psfp->tx_power_down_val = 0;

    dev_info(psfp->dev, "module removed\n");
}

static void sfp_sm_event(struct sfp_data *psfp, int event)
{
    mutex_lock(&psfp->sm_mutex);
    dev_dbg(psfp->dev, "SM event: current state %s event %s\n", mod_state_to_str(psfp->mod_state), event_to_str(event));
    BCMSFP_DBG("SM event: current state %s event %s (retries left %d)\n",
        mod_state_to_str(psfp->mod_state), event_to_str(event), psfp->retries_left);

    switch (psfp->mod_state)
    {
        case SFP_MOD_PROBING:
            if (event == SFP_E_REMOVE)
            {
                sfp_sm_mod_remove(psfp);
                sfp_sm_next(psfp, SFP_MOD_REMOVED, 0);
            }
            if (event == SFP_E_TIMEOUT)
            {
                int val = probe_i2c(psfp);

                trxbus_module_probe(psfp->i2c->nr);

                psfp->retries_left--;
                BCMSFP_DBG("probe_i2c res=%d, retries left now %d\n", val, psfp->retries_left);
                if (val == 0)
                {
                    sfp_sm_next(psfp, SFP_MOD_INSERTED, 0);
                    sfp_sm_mod_present(psfp);
                    if (psfp->tx_power_for_detect)   /* EEPROM read done, release our hold */
                        sfp_mon_write(psfp, bcmsfp_mon_force_tx_power,
                            BCMSFP_TX_POWER_REQ_BOARD, 0);
                }
                else if (val != -EAGAIN)
                {
                    /* Error, do not remove the module logically, but disable its laser */
                    sfp_sm_hw_deactivate(psfp, 0);
                    sfp_sm_next(psfp, SFP_MOD_ERROR, 0);
                }
                else if (psfp->retries_left <= 0)
                {
                    /* Failed to detect after retries, deactivate laser and move to error state */
                    sfp_sm_hw_deactivate(psfp, 0);
                    sfp_sm_next(psfp, SFP_MOD_ERROR, 0);
                    dev_info(psfp->dev, "Failed to detect SFP: %d retries exhausted\n", T_PROBE_RETRY_NUM);
                }
                else
                    sfp_sm_next(psfp, SFP_MOD_PROBING, T_PROBE_RETRY);
            }
            break;
        case SFP_MOD_INSERTED:
        case SFP_MOD_ERROR:
            if ((event == SFP_E_REMOVE) || (event == SFP_E_INSERT))
            {
                sfp_sm_mod_remove(psfp); 
                sfp_sm_next(psfp, SFP_MOD_REMOVED, 0);
            }
            if (event != SFP_E_INSERT)
                break;
            /* fallthru only if INSERT */
             __attribute__((__fallthrough__));
        default:
            if (event == SFP_E_INSERT)
            {
                psfp->retries_left = T_PROBE_RETRY_NUM;
                dev_info(psfp->dev, "module inserted\n");
                /* Reclaim the control GPIOs the empty-cage policy floated for power saving
                 * (background §4) and re-establish the protected LBE posture before the module
                 * is powered: on a board that drives TX-DISABLE rather than floating it, the
                 * pad must be driven to the disable level again now that a module is seated. */
                sfp_lbe_protect(psfp);
                _sfp_module_gpio_set(psfp, GPIO_RX_POWER, 1);
                /* Raise TX before the *first* probe_i2c() attempt for boards that declared
                 * sfp-tx-power-for-detect (independent of whichever MAC, if any, is bound - see
                 * trxbus_module_probe() below for the MAC-opted-in equivalent). */
                if (psfp->tx_power_for_detect)
                    sfp_mon_write(psfp, bcmsfp_mon_force_tx_power,
                        BCMSFP_TX_POWER_REQ_BOARD, 1);
                trxbus_module_probe(psfp->i2c->nr);
                sfp_sm_next(psfp, SFP_MOD_PROBING, T_PROBE_INIT);
            }
            break;
    }

    mutex_unlock(&psfp->sm_mutex);
}

static void check_sfp_present(struct sfp_data *psfp)
{
    int new_present, present_changed;

    mutex_lock(&psfp->st_mutex);

    new_present = psfp->get_present(psfp);
    present_changed = new_present != psfp->present;
    psfp->present = new_present;

    if (present_changed)
        sfp_sm_event(psfp, new_present ? SFP_E_INSERT : SFP_E_REMOVE);

    mutex_unlock(&psfp->st_mutex);
}

static void sfp_timeout(struct work_struct *work_arg)
{
    struct sfp_data *psfp = container_of(work_arg, struct sfp_data, dwork.work);

    sfp_sm_event(psfp, SFP_E_TIMEOUT);
}

static void sfp_poll(struct work_struct *work_arg)
{
    struct sfp_data *psfp = container_of(work_arg, struct sfp_data, dwork_poll.work);

    check_sfp_present(psfp);
    mod_delayed_work(system_wq, &psfp->dwork_poll, poll_jiffies);
}

static void sfp_cb_irq(struct work_struct *work_arg)
{
    struct sfp_data *psfp = container_of(work_arg, struct sfp_data, dwork_irq.work);

    check_sfp_present(psfp);
}

static irqreturn_t sfp_isr(int irq, void *arg)
{
    struct sfp_data *psfp = arg;

#if defined(CONFIG_BCM_BCA_EXTINTR)
    bcm_bca_extintr_mask(irq);
#endif
    dev_dbg(psfp->dev, "sfp_isr interrupt called irq %d!\n", irq);
    mod_delayed_work(system_power_efficient_wq, &psfp->dwork_irq, msecs_to_jiffies(1)); 

#if defined(CONFIG_BCM_BCA_EXTINTR)
    bcm_bca_extintr_clear(irq);
    bcm_bca_extintr_unmask(irq);
#endif

    return IRQ_HANDLED;
}

static struct sfp_data *sfp_data_alloc(struct device *dev)
{
    struct sfp_data *psfp;

    psfp = kzalloc(sizeof(*psfp), GFP_KERNEL);
    if (!psfp)
        return ERR_PTR(-ENOMEM);

    psfp->dev = dev;
    psfp->idle_state = ERR_PTR(-ENODEV);
    psfp->active_state = ERR_PTR(-ENODEV);
    psfp->active_wan50_state = ERR_PTR(-ENODEV);
    psfp->rxsd_pin = -1;

    mutex_init(&psfp->st_mutex);
    mutex_init(&psfp->sm_mutex);
    INIT_DELAYED_WORK(&psfp->dwork, sfp_timeout);
    INIT_DELAYED_WORK(&psfp->dwork_poll, sfp_poll);
    INIT_DELAYED_WORK(&psfp->dwork_irq, sfp_cb_irq);

    return psfp;
}

static int i2c_configure(struct sfp_data *psfp, struct device_node *sfp_node)
{
    struct device_node *i2c_np;

    i2c_np = of_parse_phandle(sfp_node, "i2c-bus", 0);
    if (!i2c_np)
    {
        dev_err(psfp->dev, "missing 'i2c-bus' property\n");
        return -ENODEV;
    }

    psfp->i2c = of_find_i2c_adapter_by_node(i2c_np);
    of_node_put(i2c_np);
    if (!psfp->i2c)
        return -EPROBE_DEFER;

    if (!i2c_check_functionality(psfp->i2c, I2C_FUNC_I2C))
        return -EINVAL;

    return 0;
}

static void sfp_cleanup(void *data)
{
    struct sfp_data *psfp = data;
#if defined(CONFIG_BCM_BCA_EXTINTR)
    int i;
#endif

    if (psfp->has_fixed_attribues)
        sysfs_remove_group(&psfp->dev->kobj, &bcmsfp_fixed_attribute_group);
    if (psfp->has_mux_attribues)
        sysfs_remove_group(&psfp->dev->kobj, &bcmsfp_mux_attribute_group);
    cancel_delayed_work_sync(&psfp->dwork);
    cancel_delayed_work_sync(&psfp->dwork_poll);
    cancel_delayed_work_sync(&psfp->dwork_irq);
    if (psfp->i2c)
    {
        sfp_sm_event(psfp, SFP_E_REMOVE);
        trxbus_module_uninit(psfp->i2c->nr);
        i2c_put_adapter(psfp->i2c);
    }

#if defined(CONFIG_BCM_BCA_EXTINTR)
    for (i = 0; i < GPIO_MAX; i++)
    {
        if (psfp->gpio_irq[i])
        {
            bcm_bca_extintr_free(psfp->dev, psfp->gpio_irq[i], psfp);
            psfp->gpio_irq[i] = 0;
        }
    }
#endif

    kfree(psfp);
}

static int sfp_get_rxsd_pin(struct device_node *np)
{
    struct device_node *pinctrl_np = NULL;
    const char *pin_name[4];
    char pinctr[16];
    int count = 0, pin = -1;
    int i;

    count = of_property_read_string_array(np, "pinctrl-names", pin_name, 4);
    for (i = 0; i < count; i++) {
        if (strncmp(pin_name[i], "rx-sd", 5) == 0)
            break;
    }

    if (i == count) {
        return pin;
    }

    snprintf(pinctr, 16, "pinctrl-%d", i);
    pinctrl_np = of_parse_phandle(np, pinctr, 0);
    if (pinctrl_np) {
        of_property_read_u32(pinctrl_np, "pins", &pin);
        of_node_put(pinctrl_np);
    }

    return pin;
}

/* Runs AFTER i2c_poll_detect is known (set in _probe_node). Validates §5 opt-in, emits §4
 * warning, and logs the policy. background §4/§5. */
static void bcmsfp_power_policy_init(struct sfp_data *psfp)
{
    struct device *dev = psfp->dev;

    /* tx_power_for_detect (raised from insert through the base EEPROM probe via
     * bcmsfp_mon_force_tx_power, see sfp_sm_event) needs a switchable rail to be safe to assert
     * before the module is identified. */
    if (psfp->tx_power_for_detect && !psfp->guard_txpower) {
        dev_warn(dev, "sfp-tx-power-for-detect ignored: requires tx-power-gpio\n");
        psfp->tx_power_for_detect = 0;
    }

    /* I2C-poll keeps RX on while empty; without a switchable TX rail the laser-off guard
     * rests solely on the SFP pull (defeated by a board pull §1b or a shared-rail SFP §3). */
    if (psfp->i2c_poll_detect && !psfp->guard_txpower)
        dev_warn(dev, "I2C-poll keeps RX on while empty with the SFP-pull guard only: a board LBE pull or a shared-rail SFP defeats it. Add tx-power-gpio if this board pulls LBE.\n");

    dev_info(dev, "bcmsfp: supports_highz=%d guard=%s poll_detect=%d tx_for_detect=%d\n",
        psfp->supports_highz, psfp->guard_txpower ? "tx-power" : "sfp-pull",
        psfp->i2c_poll_detect, psfp->tx_power_for_detect);
}

/* Pad-scheme setup. Everything here is a property of the PINCTRL node (dev->of_node) - on a
 * 'brcm,sfp-mux' board that is the mux parent, which is where the shared LBE pinmux and the
 * TX-SD cage wiring are declared. Per-cage GPIO properties are NOT read here; they live in the
 * per-channel child node and are read by bcmsfp_cage_properties_read() from _probe_node(). */
static int pinctrl_set(struct sfp_data *psfp)
{
    int ret = 0;
    struct device *dev = psfp->dev;
    struct device_node *np = dev->of_node;
    struct pinctrl *pctrl = devm_pinctrl_get(dev);

    if (IS_ERR(pctrl) && pctrl != ERR_PTR(-ENODEV))
    {
        dev_err(dev, "Failed to get pinctrl\n");
        return PTR_ERR(pctrl);
    }

    psfp->pctrl = pctrl;
    psfp->has_txsd = of_property_read_bool(np, "tx-sd");
    psfp->rxsd_pin = sfp_get_rxsd_pin(np);

    /* Cages that mux the LBE pad with the SerDes (e.g. xfp_sfp) must define the
     * idle/active[/active_wan50] scheme. Cages with a dedicated LBE GPIO and no pinctrl
     * properties at all hit ERR_PTR(-ENODEV) - a valid configuration, not an error: there the
     * LBE pad is a plain GPIO for its whole life (see sfp_lbe_set_owner()). */
    if (IS_ERR(pctrl))
        return 0;

    psfp->idle_state = pinctrl_lookup_state(pctrl, "idle");
    psfp->active_state = pinctrl_lookup_state(pctrl, "active");
    psfp->active_wan50_state = pinctrl_lookup_state(pctrl, "active_wan50");

    /* A 'default' state is auto-applied by the pinctrl core before probe and would hand LBE to
     * the SerDes before any guard exists (background §8a) - reject it on every board. */
    if (!IS_ERR(pinctrl_lookup_state(pctrl, "default")))
    {
        dev_err(dev, "ERROR: 'default' pinctrl state is forbidden (idle/active scheme). Failing probe.\n");
        ret = -EINVAL;
    }
    else if (IS_ERR(psfp->active_state))
    {
        dev_err(dev, "ERROR: 'active' pinctrl state is required. Failing probe.\n");
        ret = -EINVAL;
    }
    else if (IS_ERR(psfp->idle_state))
    {
        dev_err(dev, "ERROR: empty 'idle' pinctrl state is required (idle-park, §8b). Failing probe.\n");
        ret = -EINVAL;
    }

    return ret;
}

/* Per-cage DTS capability properties. MUST be called with dev->of_node == psfp->cage_np (i.e.
 * from _probe_node), because on 'brcm,sfp-mux' boards these properties are declared per channel
 * in the child node - reading them off the mux parent silently yields 0 for every one of them
 * (see bcmsfp-bindings.txt, "brcm,mux" appendix). */
static void bcmsfp_cage_properties_read(struct sfp_data *psfp)
{
    struct device_node *np = psfp->cage_np;

    /* High-Z float is the DEFAULT; opt out via 'no-highz-support'. Requires tx-disable-gpio
     * (the SoC must be able to release the pad to float). background §11. */
    psfp->supports_highz = of_property_read_bool(np, "tx-disable-gpio") &&
                           !of_property_read_bool(np, "no-highz-support");

    /* Laser-off guard source is derived from hardware, not a dedicated property:
     *  - tx-power-gpio present  -> cut the TX rail while inactive. This is the only
     *    POLARITY-INDEPENDENT guard, so it is mandatory on boards where the LBE sense cannot
     *    be trusted (e.g. a board-level pull on LBE, which is fixed-polarity while the SFP's
     *    LBE sense is module-dependent and may be the opposite).
     *  - tx-power-gpio absent   -> the guard is the SFP's own internal LBE pull, reached by
     *    floating the pin (requires supports_highz and NO board pull strong enough to
     *    override it).
     * A board-level LBE pull is never a guard by itself (it aligns with the SFP only by luck and
     * can drive the laser ON), so such boards MUST provide tx-power-gpio. */
    psfp->guard_txpower = of_property_read_bool(np, "tx-power-gpio");

    /* sfp-tx-power-for-detect: opt-in for cages whose module needs the TX rail up to answer
     * EEPROM reads during detection (see bcmsfp_mon_force_tx_power). Note tx-power-gpio is
     * required for it to have any effect (validated in bcmsfp_power_policy_init). */
    psfp->tx_power_for_detect = of_property_read_bool(np, "sfp-tx-power-for-detect");
}

static void i2c_mux_gpio_set(struct sfp_data *psfp, int desired_child)
{
    DECLARE_BITMAP(values, BITS_PER_TYPE(desired_child));

    values[0] = desired_child;

    gpiod_set_array_value_cansleep(psfp->gpios->ndescs, psfp->gpios->desc,
            psfp->gpios->info, values);
}

static int _mux_selection_put(struct sfp_data *psfp)
{
    struct device *dev = psfp->dev;
    int i;

    cancel_delayed_work_sync(&psfp->dwork);
    cancel_delayed_work_sync(&psfp->dwork_poll);
    cancel_delayed_work_sync(&psfp->dwork_irq);
    sfp_sm_event(psfp, SFP_E_REMOVE);
    trxbus_module_uninit(psfp->i2c->nr);
    if (psfp->i2c)
        i2c_put_adapter(psfp->i2c);

    for (i = 0; i < GPIO_MAX; i++)
    {
        if (psfp->gpio[i])
        {
            /* bcm_bca_extintr_free(), when applicable, will take care of releasing gpio_desc */
            if (psfp->gpio_irq[i])
            {
#if defined(CONFIG_BCM_BCA_EXTINTR)
                /* coverity[double_unlock] - CID 118464 - dev->mutex is paired inside each devm_* call; no double unlock in caller */
                bcm_bca_extintr_free(dev, psfp->gpio_irq[i], psfp);
#else
                devm_free_irq(dev, psfp->gpio_irq[i], NULL);
                devm_gpiod_put(dev, psfp->gpio[i]);
#endif
                psfp->gpio_irq[i] = 0;
            }
            else
                devm_gpiod_put(dev, psfp->gpio[i]);

            psfp->gpio[i] = NULL;
        }
    }

    return 0;
}

static int _probe_node(struct sfp_data *psfp, struct device_node *of_child)
{
    struct device *dev = psfp->dev;
    struct device_node *np = dev->of_node;
    int ret, i, poll = false;
    char *mode;
    struct device_node *of_save = dev->of_node;
    const char *type = NULL;
    const struct of_device_id *of_id;

    of_id = of_match_node(of_platform_sfp_table, np);
    if (WARN_ON(!of_id))
        return -EINVAL;

    if ((ret = i2c_configure(psfp, of_child)))
        return ret;

    dev->of_node = of_child;
    psfp->cage_np = of_child;
    /* Must run while dev->of_node is the cage node - see bcmsfp_cage_properties_read(). */
    bcmsfp_cage_properties_read(psfp);
    mutex_lock(&psfp->st_mutex);
    for (i = 0; i < GPIO_MAX; i++)
    {
        if (i == GPIO_TX_DISABLE)
            continue; /* Claimed/released dynamically by sfp_lbe_set_owner */

        psfp->gpio[i] = devm_gpiod_get_optional(dev, gpio_components[i].name, gpio_components[i].flag);
        if (IS_ERR(psfp->gpio[i]))
        {
            dev_err(psfp->dev, "failed to get GPIO %s from device tree\n", gpio_components[i].name);
            ret = PTR_ERR(psfp->gpio[i]);
            goto label_unlock_return;
        }

#if defined(CONFIG_BCM_BCA_EXTINTR)
        if (psfp->gpio[i] && gpio_components[i].flag == GPIOD_IN)
        {
            gpiod_direction_input(psfp->gpio[i]);
            if (i == GPIO_MODDEF0) /* Don't want I2C polling for other than module present check */
                poll = true;

            continue;
        }

        if (gpio_components[i].flag == GPIOD_IN)
        {
            ret = bcm_bca_extintr_request(dev, NULL, gpio_components[i].name, sfp_isr, psfp, dev_name(dev), NULL);
            if (ret == -ENOENT)
            {
                if (i == GPIO_MODDEF0) /* Don't want I2C polling for other than module present check */
                    poll = true;

                continue;
            }

            if (ret < 0)
            {
                dev_err(dev, "bcm_bca_extintr_request failed %d\n", ret);
                goto label_unlock_return;
            }

            psfp->gpio[i] = bcm_bca_extintr_get_gpiod(ret);
            psfp->gpio_irq[i] = ret;
        }
#else
        if (psfp->gpio[i] && gpio_components[i].flag == GPIOD_IN) {
            gpiod_direction_input(psfp->gpio[i]);
            /* check interrupt for sfp moddef0 pin, fallback to i2c polling if no interrupt  */
            if (i == GPIO_MODDEF0) {
                unsigned long irqflags = 0;
                ret = 0;
                psfp->gpio_irq[i] = irq_of_parse_and_map(dev->of_node, 0);
                if (!psfp->gpio_irq[i]) {
                    /* interupt not defined, try gpiod_to_irq with default both edge interrupt type */
                    psfp->gpio_irq[i] = gpiod_to_irq(psfp->gpio[i]);
                    irqflags |= IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING;
                }

                if (psfp->gpio_irq[i]) {
                    ret = devm_request_threaded_irq(dev, psfp->gpio_irq[i], sfp_isr, NULL, irqflags, dev_name(dev), psfp);
                }

                if (ret || !psfp->gpio_irq[i]) {
                    poll = true;
                }
            }
        }
#endif
    }
    dev->of_node = of_save;

    /* No presence signal (no MODDEF0 gpio, or it has no usable interrupt): the only way to
     * notice an insertion is to poll the EEPROM, which requires the module to be powered. So
     * such a cage must keep RX power on while empty. Detection by MODDEF0/irq does NOT need
     * power while empty - the module is powered on insert (see SFP_E_INSERT). */
    psfp->i2c_poll_detect = (poll && !psfp->gpio[GPIO_MODDEF0]);

    bcmsfp_power_policy_init(psfp);

    /* Start in the protected + empty-cage posture, same order as sfp_sm_hw_deactivate():
     * LBE pad protected first, then the module-power policy (which has the last word on the
     * output GPIO directions). */
    sfp_lbe_protect(psfp);
    bcmsfp_empty_cage_power_apply(psfp);

    psfp->mod_state = SFP_MOD_REMOVED;

    psfp->present = 0;
    /* Default present state checks MODDEF0 gpio */
    psfp->get_present = sfp_gpio_get_present;
    mode = "gpio";

    /* Modules with MODDEF0 / connected to GPIO without interrupt capability are detected by polling */
    if (poll)
    {
        /* If MODDEF0 is not specified, poll for module existance via i2c, otherwise default to polling MODDEF0 */
        if (!psfp->gpio[GPIO_MODDEF0])
        {
            mode = "i2c";
            psfp->get_present = sfp_i2c_get_present;
        }
    }

    if (of_id->data == (void *)mux_data)
        of_property_read_string(of_child, "type", &type);

    /* SFF modules always present */
    if (of_id->data == sff_data || (type && !strcmp("sff", type)))
    {
        psfp->get_present = sff_get_present;
        mode = "sff";
    }

#if defined(CONFIG_BCM96858) || defined(CONFIG_BCM96856)
    /* Workaround for BCM96858XREF boardid, which has either SFF or SFP on same boardid:
     * meaning it has MODDEF0 declared in SFF boardid, but not connected to it.
     * Also for 6856REF*2, that has separate PON_PRESENT signals for XFP and SFP. */
    if (psfp->gpio[GPIO_MODDEF0] && !sfp_gpio_get_present(psfp) && sfp_i2c_get_present(psfp))
    {
        psfp->get_present = sff_get_present;
        mode = "sff workaround";
    }
#endif

    dev_info(psfp->dev, "registered: polling: %s present: %s\n", poll ? "true" : "false", mode);
    mutex_unlock(&psfp->st_mutex);

    trxbus_module_init(psfp->i2c->nr, psfp, &sfp_ops, of_save);

    if (poll)
        mod_delayed_work(system_wq, &psfp->dwork_poll, poll_jiffies);
    else
        check_sfp_present(psfp);

    return 0;

label_unlock_return:
    mutex_unlock(&psfp->st_mutex);
    return ret;
}

static int probe_mux_chan(struct sfp_data *psfp, uint32_t chan)
{
    struct device_node *np = psfp->dev->of_node;
    struct device_node *child;
    uint32_t reg;
    int ret;

    for_each_child_of_node(np, child) {
        if (of_property_read_u32(child, "reg", &reg))
        {
            dev_err(psfp->dev, "Missing reg property in the DT.\n");
            return -1;
        }

        if (reg == chan)
        {
            i2c_mux_gpio_set(psfp, chan);
            ret = _probe_node(psfp, child);
            if (ret)
                return ret;

            psfp->selected_chan = chan;
            return 0;
        }
    }

    dev_err(psfp->dev, "Failed to find requested chan\n");
    return -1;
}

static int _probe_mux(struct sfp_data *psfp)
{
    struct device *dev = psfp->dev;
    struct device_node *np = dev->of_node;
    uint32_t initial_state = 0;
    int ret = 0;

    if ((ret = sysfs_create_group(&psfp->dev->kobj, &bcmsfp_mux_attribute_group)))
    {
        dev_err(dev, "Failed to register sysfs (%d)\n", ret);
        return ret;
    }
    psfp->has_mux_attribues = 1;

    psfp->gpios = devm_gpiod_get_array(psfp->dev, "mux", GPIOD_OUT_LOW);
    if (IS_ERR(psfp->gpios))
        return PTR_ERR(psfp->gpios);

    of_property_read_u32(np, "initial-state", &initial_state);

    return probe_mux_chan(psfp, initial_state);
}

static int _probe(struct platform_device *pdev)
{
    struct device *dev = &pdev->dev;
    struct device_node *np = dev->of_node;
    struct sfp_data *psfp;
    int ret;
    const struct of_device_id *of_id;

    if (!np)
        return -ENODEV;

    of_id = of_match_node(of_platform_sfp_table, np);
    if (WARN_ON(!of_id))
        return -EINVAL;

    psfp = sfp_data_alloc(&pdev->dev);
    if (IS_ERR(psfp))
        return PTR_ERR(psfp);

    platform_set_drvdata(pdev, psfp);
    ret = devm_add_action(psfp->dev, sfp_cleanup, psfp);
    if (ret < 0)
        return ret;

    if ((ret = pinctrl_set(psfp)))
        return ret;

    if ((ret = sysfs_create_group(&psfp->dev->kobj, &bcmsfp_fixed_attribute_group)))
    {
        dev_err(dev, "Failed to register sysfs (%d)\n", ret);
        return ret;
    }
    psfp->has_fixed_attribues = 1;

    if (of_id->data == (void *)mux_data)
        return _probe_mux(psfp);

    return _probe_node(psfp, np);
}

static long bcmsfp_trx_compliance_get(struct sfp_data *psfp)
{
    unsigned long compliance_bitmap = 0;

    /* not decide copper rate at here */
    if (psfp->eeprom.base.connector == SFF8024_CONNECTOR_COPPER_PIGTAIL
        || psfp->eeprom.base.connector == SFF8024_CONNECTOR_RJ45)
        return BCM_TRX_COMPLIANCE_UNKNOWN;

    if (psfp->eeprom.base.cc[0] & SFF8472_CC_10GBASE_R_BITS)
        compliance_bitmap |= BCM_SFF8472_CC_10GBASE_R;
    
    if (psfp->eeprom.base.cc[3] & SFF8472_CC_1GBASE_X_BITS)
        compliance_bitmap |= BCM_SFF8472_CC_1GBASE_X;
    
    return compliance_bitmap;
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(6,11,0)
static int _remove(struct platform_device *pdev)
{
    return 0;
}
#else
static void _remove(struct platform_device *pdev)
{
}
#endif

struct platform_driver of_platform_sfp_driver = {
    .remove = _remove,
    .driver = {
        .name = "brcm_sfp",
        .of_match_table = of_platform_sfp_table,
    },
    .probe = _probe,
};

static __init int bcm_sfp_init(void)
{
    poll_jiffies = msecs_to_jiffies(500);

    return platform_driver_register(&of_platform_sfp_driver);
}

static void bcm_sfp_uninit(void)
{
    platform_driver_unregister(&of_platform_sfp_driver);
}

static int sfp_mon_read_los(struct sfp_data *psfp, long *value)
{
    int v = 1;

    if (psfp->gpio[GPIO_LOS])
    {
        v = gpiod_get_value_cansleep(psfp->gpio[GPIO_LOS]);
        if (v < 0)
            dev_err(psfp->dev, "gpiod_get_value_cansleep failed %d %p\n", v, psfp->gpio[GPIO_LOS]);
    }

    *value = v;
    return 0;
}

static int sfp_mon_write_phy_reg(struct sfp_data *psfp, int reg, long value)
{
    int ret;
    uint16_t val = (uint16_t)value;

    val = cpu_to_be16(val);
    if ((ret = i2c_write(psfp, SFP_I2C_AC_PHY_ADDR, reg, &val, sizeof(val))) < 0)
        return ret;

    return 0;
}

static int sfp_mon_read_phy_reg(struct sfp_data *psfp, int reg, long *value)
{
    int ret;
    uint16_t val;

    if ((ret = i2c_read(psfp, SFP_I2C_AC_PHY_ADDR, reg, &val, sizeof(val))) < 0)
        return ret;

    *value = be16_to_cpu(val);

    return 0;
}

static int sfp_mon_phy_sysfs_request(struct sfp_data *psfp, char *buf, int len)
{
    char cmd;
    unsigned int reg, data;
    long val;
    int argc, rc = -EINVAL;

    argc = sscanf(buf, "%c %d 0x%x", &cmd, &reg, &data);

    if (argc < 2)
        return -EINVAL;

    if (argc == 2 && cmd == 'r') {
        rc = sfp_mon_read_phy_reg(psfp, reg, &val);
        printk("read sfp phy register %d data 0x%x rc %d\n", reg, (unsigned int)val, rc);
    }

    if (argc == 3 && cmd == 'w') {
        val = (long)data;
        rc = sfp_mon_write_phy_reg(psfp, reg, val);
        printk("write sfp phy register %d data 0x%x rc %d\n", reg, data, rc);
    }

    return rc;
}

static int sfp_mon_read_eeprom_mon_buf(struct sfp_data *psfp, int reg, u8 *data, int len)
{
    uint16_t addr;
    int ret;

    if (psfp->eeprom.base.phys_id == PHYS_ID_XFP)
        addr = XFP_I2C_ADDR;
    else
        addr = SFP_I2C_A2_ADDR;

    ret = i2c_read(psfp, addr, reg, data, len);
    return ret < 0 ? ret : 0;
}

static int sfp_mon_read_eeprom_raw(struct sfp_data *psfp, int addr, int reg, uint8_t *data, int len)
{
    return i2c_read(psfp, addr, reg, data, len);
}

static int sfp_mon_read_eeprom_mon(struct sfp_data *psfp, int reg, long *value)
{
    uint16_t val;
    int ret;

    ret = sfp_mon_read_eeprom_mon_buf(psfp, reg, (uint8_t*)(&val), sizeof(val));
    *value = be16_to_cpu(val);

    return ret;
}

static int sfp_mon_read_byte_eeprom_mon(struct sfp_data *psfp, int reg, uint8_t *value)
{
    return sfp_mon_read_eeprom_mon_buf(psfp, reg, value, sizeof(*value));
}

#define xfp_mon_write_byte_eeprom_mon(psfp, reg, value) \
    i2c_write(psfp, XFP_I2C_ADDR, reg, &value, sizeof(value))

static int sfp_mon_read_eeprom_xfp_vcc(struct sfp_data *psfp, long *value)
{
#define XFP_AUX_INPUT_TYPES 222
#define XFP_AUX_INPUT_TYPE_VOLT 0b0001
#define XFP_AUX_MEASUREMENT1 106
#define XFP_AUX_MEASUREMENT2 108
    u8 types;
    int ret;

    if ((ret = i2c_read(psfp, XFP_I2C_ADDR, XFP_AUX_INPUT_TYPES, &types, sizeof(types))) < 0)
        return ret;

    if ((types & 0xF0) >> 4 == XFP_AUX_INPUT_TYPE_VOLT)
        return sfp_mon_read_eeprom_mon(psfp, XFP_AUX_MEASUREMENT1, value);

    if ((types & 0x0F) == XFP_AUX_INPUT_TYPE_VOLT)
        return sfp_mon_read_eeprom_mon(psfp, XFP_AUX_MEASUREMENT2, value);

    *value = 0;
    return -EOPNOTSUPP;
}

static int sfp_mon_read(struct sfp_data *psfp, enum bcmsfp_mon_attr attr, int channel, long *value)
{
    u8 byte = 0;
    int ret;

    if (psfp->eeprom.base.phys_id == PHYS_ID_XFP)
    {
        switch (attr)
        {
            case bcmsfp_mon_vcc:
                return sfp_mon_read_eeprom_xfp_vcc(psfp, value);
            case bcmsfp_mon_xfp_rx_channel:
#define TRX_RX_CHN_CFG 0x71
                ret = sfp_mon_read_byte_eeprom_mon(psfp, TRX_RX_CHN_CFG, &byte);
                *value = byte;
                return ret;
            case bcmsfp_mon_xfp_tx_channel:
#define TRX_TX_CHN_CFG 0x70
                ret = sfp_mon_read_byte_eeprom_mon(psfp, TRX_TX_CHN_CFG, &byte);
                *value = byte;
                return ret;
            case bcmsfp_mon_id_optical_wavelength:
                *value = be16_to_cpu(psfp->eeprom.base.xfp.optical_wavelength);
                return 0;
            default:
                break;
        }
    }

    /* Common attributes, if not returned in above section */
    switch (attr)
    {
        case bcmsfp_mon_chan_select:
            *value = psfp->selected_chan;
            return 0;
        case bcmsfp_mon_has_txsd:
            *value = psfp->has_txsd;
            return 0;
        case bcmsfp_mon_rxsd_pin:
            /* this is same to PON los gpio that connected the RX_LOS pin of 
               the SFP. dsl chip use hw function and it is always enabled through
               pinmux default state */
            *value = (long)psfp->rxsd_pin;
            return 0;
        case bcmsfp_mon_present:
            *value = !!psfp->present;
            return 0;
        case bcmsfp_mon_los:
             return sfp_mon_read_los(psfp, value);
        case bcmsfp_mon_id_phys_id:
            *value = psfp->eeprom.base.phys_id;
            return 0;
        case bcmsfp_mon_id_phys_ext_id:
            *value = psfp->eeprom.base.phys_ext_id;
            return 0;
        case bcmsfp_mon_id_connector:
            *value = psfp->eeprom.base.connector;
            return 0;
        case bcmsfp_mon_id_optical_wavelength:
            *value = be16_to_cpu(psfp->eeprom.base.sfp.passive.optical_wavelength);
            return 0;
        case bcmsfp_mon_trx_compliance:
            *value = bcmsfp_trx_compliance_get(psfp);
            return 0;
        case bcmsfp_mon_tx_power:
#define SFP_TX_POWER 0x66
            return sfp_mon_read_eeprom_mon(psfp, SFP_TX_POWER, value);
        case bcmsfp_mon_rx_power:
#define SFP_RX_POWER 0x68
            return sfp_mon_read_eeprom_mon(psfp, SFP_RX_POWER, value);
        case bcmsfp_mon_temp:
#define SFP_TEMP 0x60
            return sfp_mon_read_eeprom_mon(psfp, SFP_TEMP, value);
        case bcmsfp_mon_vcc:
#define SFP_VCC 0x62
            return sfp_mon_read_eeprom_mon(psfp, SFP_VCC, value);
        case bcmsfp_mon_bias_current:
#define SFP_TX_BIAS 0x64
            return sfp_mon_read_eeprom_mon(psfp, SFP_TX_BIAS, value);
        case bcmsfp_mon_phy_reg:
            return sfp_mon_read_phy_reg(psfp, channel, value);
        case bcmsfp_mon_tx_enable:
            *value = (long)_sfp_module_gpio_get(psfp, GPIO_TX_POWER);
            return 0;
        case bcmsfp_mon_rx_enable:
            *value = (long)_sfp_module_gpio_get(psfp, GPIO_RX_POWER);
            return 0;
        case bcmsfp_mon_tx_disable:
            *value = (long)_sfp_module_gpio_get(psfp, GPIO_TX_DISABLE);
            return 0;
        case bcmsfp_mon_debug:
            *value = bcmsfp_debug;
            return 0;
        default:
            return -EOPNOTSUPP;
    }
}

static int sfp_mon_read_buf(struct sfp_data *psfp, enum bcmsfp_mon_attr attr, int channel, char **buf, int *len)
{
    if (psfp->eeprom.base.phys_id == PHYS_ID_XFP)
    {
        switch (attr)
        {
            case bcmsfp_mon_id_vendor_rev:
                *buf = psfp->eeprom.base.xfp.vendor_rev;
                *len = sizeof(psfp->eeprom.base.xfp.vendor_rev);
                return 0;
            default:
                break;
        }
    }

    switch (attr)
    {
        case bcmsfp_mon_id_vendor_name:
            *buf = psfp->eeprom.base.vendor_name;
            *len = sizeof(psfp->eeprom.base.vendor_name);
            return 0;
        case bcmsfp_mon_id_vendor_pn:
            *buf = psfp->eeprom.base.vendor_pn;
            *len = sizeof(psfp->eeprom.base.vendor_pn);
            return 0;
        case bcmsfp_mon_id_vendor_rev:
            *buf = psfp->eeprom.base.sfp.vendor_rev;
            *len = sizeof(psfp->eeprom.base.sfp.vendor_rev);
            return 0;
        case bcmsfp_mon_id_vendor_sn:
            *buf = psfp->eeprom.ext.vendor_sn;
            *len = sizeof(psfp->eeprom.ext.vendor_sn);
            return 0;
        case bcmsfp_mon_id_date_code:
            *buf = psfp->eeprom.ext.datecode;
            *len = sizeof(psfp->eeprom.ext.datecode);
            return 0;
        case bcmsfp_mon_phy_reg:
            *buf = NULL;
            *len = 0;
            return 0;
        default:
            return -EOPNOTSUPP;
    }
}

static int sfp_mon_write_buf(struct sfp_data *psfp, enum bcmsfp_mon_attr attr, int channel, char *buf, int len)
{
    if (psfp->eeprom.base.phys_id == PHYS_ID_XFP)
    {
        switch (attr)
        {
            case bcmsfp_mon_xfp_password:
                if (len < 4)
                    return -ENOMEM;

#define XFP_PASSWORD_BASE 0x7b
#define XFP_PASSWORD_LEN 4
                return i2c_write(psfp, XFP_I2C_ADDR, XFP_PASSWORD_BASE, buf, XFP_PASSWORD_LEN);
            default:
                break;
        }
    }

    switch (attr)
    {
        case bcmsfp_mon_phy_reg:
            return sfp_mon_phy_sysfs_request(psfp, buf, len);

        default:
            return -EOPNOTSUPP;
    }
}


/* bcmsfp_ops::rail_set - TX (laser-safety) rail control ONLY; never the pad. trxbus decides
 * when, bcmsfp actuates. The RX rail is a module-power concern owned entirely by bcmsfp (the
 * empty-cage policy) and the MAC drivers (bcmsfp_mon_rx_enable), so this primitive is TX-only. */
static int sfp_rail_set(struct sfp_data *psfp, int on)
{
    _sfp_module_gpio_set(psfp, GPIO_TX_POWER, on);
    return 0;
}

/* The LBE / TX-DISABLE descriptor is claimed and released dynamically, because gpiolib and
 * pinctrl cannot own the same pad at once (background §7a). Look it up against the CAGE node:
 * on 'brcm,sfp-mux' boards the per-cage GPIOs live in the per-channel child, not the mux
 * parent that dev->of_node points at outside _probe_node(). */
static void sfp_tx_disable_gpio_get(struct sfp_data *psfp, enum gpiod_flags flags)
{
    struct device_node *of_save;

    if (psfp->gpio[GPIO_TX_DISABLE])
        return;

    of_save = psfp->dev->of_node;
    if (psfp->cage_np)
        psfp->dev->of_node = psfp->cage_np;

    psfp->gpio[GPIO_TX_DISABLE] = devm_gpiod_get_optional(psfp->dev,
        gpio_components[GPIO_TX_DISABLE].name, flags);

    psfp->dev->of_node = of_save;

    if (IS_ERR(psfp->gpio[GPIO_TX_DISABLE]))
    {
        dev_err(psfp->dev, "failed to get GPIO %s from device tree\n",
            gpio_components[GPIO_TX_DISABLE].name);
        psfp->gpio[GPIO_TX_DISABLE] = NULL;
    }
}

static void sfp_tx_disable_gpio_put(struct sfp_data *psfp)
{
    if (!psfp->gpio[GPIO_TX_DISABLE])
        return;

    devm_gpiod_put(psfp->dev, psfp->gpio[GPIO_TX_DISABLE]);
    psfp->gpio[GPIO_TX_DISABLE] = NULL;
}

/* bcmsfp_ops::lbe_set_owner - move the LBE / TX-DISABLE signal between the two postures.
 * Pad and signal level ONLY; never the TX rail (trxbus sequences that separately).
 *
 *   BCMSFP_OWNER_MAC     "transmission allowed": remove the LBE guard.
 *   BCMSFP_OWNER_BCMSFP  "protected": re-arm the LBE guard.
 *
 * Two cage classes, one meaning (background §6, §7):
 *
 *   SerDes-muxed cage (an 'active' pinctrl state exists - all PON cages):
 *       OWNER_MAC    -> release the GPIO claim, mux the pad to the SerDes 'active'
 *                       (or 'active_wan50') function. The SerDes then drives LBE per burst
 *                       and holds it idle-off in between.
 *       OWNER_BCMSFP -> park on 'idle', claim the pad as a GPIO, float it (High-Z, letting
 *                       the SFP's own pull assert TX-DISABLE) or drive it to the disable
 *                       level.
 *
 *   GPIO-only cage (no pinctrl / no 'active' state - typical for non-PON, Ethernet/AE cages
 *   where LBE is not routed to the SerDes at all):
 *       OWNER_MAC    -> KEEP the GPIO claimed and de-assert TX-DISABLE. Releasing the pad
 *                       here would be wrong: the SFP's internal pull would assert TX-DISABLE
 *                       and the laser would stay dark.
 *       OWNER_BCMSFP -> same as above (float / drive to the disable level).
 *
 * 'variant' selects the WAN pinmux flavour and is meaningless on a GPIO-only cage.
 */
static int sfp_lbe_set_owner(struct sfp_data *psfp, enum bcmsfp_lbe_owner owner,
                             enum bcmsfp_wan_variant variant)
{
    struct pinctrl *pctrl = psfp->pctrl;   /* local alias; do NOT devm_pinctrl_get() here */
    struct pinctrl_state *target_state = ERR_PTR(-ENODEV);

    dev_dbg(psfp->dev, "bcmsfp: lbe_set_owner: owner=%d variant=%d supports_highz=%d\n",
        owner, variant, psfp->supports_highz);
    BCMSFP_DBG("lbe_set_owner: owner=%s variant=%s supports_highz=%d pctrl=%s\n",
        owner == BCMSFP_OWNER_MAC ? "MAC" : "BCMSFP",
        variant == BCMSFP_WAN_WAN50 ? "WAN50" : "NORMAL",
        psfp->supports_highz,
        pctrl ? "present" : "none");

    if (owner == BCMSFP_OWNER_MAC)
    {
        if (variant == BCMSFP_WAN_WAN50 && !IS_ERR_OR_NULL(psfp->active_wan50_state))
            target_state = psfp->active_wan50_state;
        else
            target_state = psfp->active_state;

        if (!IS_ERR_OR_NULL(target_state))
        {
            /* SerDes-muxed cage: the pad must be free before pinctrl can claim it (§7a). */
            sfp_tx_disable_gpio_put(psfp);
            dev_dbg(psfp->dev, "bcmsfp: lbe_set_owner: muxing LBE to the SerDes\n");
            pinctrl_select_state(pctrl, target_state);
        }
        else
        {
            /* GPIO-only cage: LBE is never muxed to the SerDes, so "transmission allowed"
             * means holding the pad and de-asserting TX-DISABLE. */
            sfp_tx_disable_gpio_get(psfp, GPIOD_OUT_LOW);
            dev_dbg(psfp->dev, "bcmsfp: lbe_set_owner: de-asserting tx-disable gpio\n");
            _sfp_module_gpio_set(psfp, GPIO_TX_DISABLE, 0);
        }
    }
    else
    {
        /* Park the pinctrl state machine on the empty 'idle' state before taking the LBE pad to
         * GPIO. This resets p->state (so a later re-select of 'active' is not short-circuited by
         * the p->state == state check in pinctrl_select_state()) and disables the active mux so
         * the GPIO request claims the pad cleanly. No-op on a GPIO-only cage (no 'idle'). */
        if (!IS_ERR_OR_NULL(psfp->idle_state))
        {
            dev_dbg(psfp->dev, "bcmsfp: lbe_set_owner: parking on idle pinctrl state\n");
            pinctrl_select_state(pctrl, psfp->idle_state);
        }

        sfp_tx_disable_gpio_get(psfp,
            psfp->supports_highz ? GPIOD_IN : gpio_components[GPIO_TX_DISABLE].flag);

        if (psfp->gpio[GPIO_TX_DISABLE])
        {
            if (psfp->supports_highz)
            {
                dev_dbg(psfp->dev, "bcmsfp: lbe_set_owner: floating tx-disable gpio (High-Z)\n");
                gpiod_direction_input(psfp->gpio[GPIO_TX_DISABLE]);
            }
            else
            {
                dev_dbg(psfp->dev, "bcmsfp: lbe_set_owner: asserting tx-disable gpio\n");
                gpiod_direction_output(psfp->gpio[GPIO_TX_DISABLE], 1);
            }
        }
    }

    return 0;
}

/* Shorthand for the internal callers that only ever re-arm the guard. */
static void sfp_lbe_protect(struct sfp_data *psfp)
{
    BCMSFP_DBG("lbe_protect: supports_highz=%d pctrl=%s\n",
        psfp->supports_highz, psfp->pctrl ? "present" : "none");
    sfp_lbe_set_owner(psfp, BCMSFP_OWNER_BCMSFP, BCMSFP_WAN_NORMAL);
}

/* bcmsfp_ops::power_save_set - manage module power and GPIO float for unbound/idle cages.
 * When on=1 (power saving enabled):
 *   - LBE pad guarded (sfp_lbe_protect)
 *   - TX rail cut
 *   - On non-I2C-poll cages: RX rail cut
 *   - Output control GPIOs (TX_DISABLE, TX_POWER_DOWN, and on non-I2C-poll TX_POWER/RX_POWER)
 *     floated to input (High-Z).
 * When on=0 (wake-up / active):
 *   - Reclaim LBE pad into protected posture (sfp_lbe_protect)
 *   - Restore RX power (_sfp_module_gpio_set(psfp, GPIO_RX_POWER, 1))
 *   - Ensure TX rail is off (_sfp_module_gpio_set(psfp, GPIO_TX_POWER, 0))
 *   - Restore TX_POWER_DOWN to configured polarity value if configured
 */
static int sfp_power_save_set(struct sfp_data *psfp, int on)
{
    dev_dbg(psfp->dev, "bcmsfp: power_save_set: on=%d i2c_poll=%d\n", on, psfp->i2c_poll_detect);
    BCMSFP_DBG("power_save_set: on=%d, i2c_poll=%d\n", on, psfp->i2c_poll_detect);

    if (on)
    {
        sfp_lbe_protect(psfp);
        _sfp_module_gpio_set(psfp, GPIO_TX_POWER, 0);
        if (!psfp->i2c_poll_detect)
            _sfp_module_gpio_set(psfp, GPIO_RX_POWER, 0);
        bcmsfp_empty_cage_gpios_float(psfp);
    }
    else
    {
        sfp_lbe_protect(psfp);
        _sfp_module_gpio_set(psfp, GPIO_RX_POWER, 1);
        _sfp_module_gpio_set(psfp, GPIO_TX_POWER, 0);
        if (psfp->tx_power_down_configured)
            _sfp_module_gpio_set(psfp, GPIO_TX_POWER_DOWN, psfp->tx_power_down_val);
    }
    return 0;
}

static int sfp_mon_write(struct sfp_data *psfp, enum bcmsfp_mon_attr attr, int channel, long value)
{
    uint8_t byte = value;

    if (psfp->eeprom.base.phys_id == PHYS_ID_XFP)
    {
        switch (attr)
        {
        case bcmsfp_mon_xfp_rx_channel:
#define TRX_RX_CHN_CFG 0x71
            return xfp_mon_write_byte_eeprom_mon(psfp, TRX_RX_CHN_CFG, byte);
        case bcmsfp_mon_xfp_tx_channel:
#define TRX_TX_CHN_CFG 0x70
            return xfp_mon_write_byte_eeprom_mon(psfp, TRX_TX_CHN_CFG, byte);
        default:
            break;
        }
    }

    switch (attr)
    {
    case bcmsfp_mon_chan_select:
        if (psfp->selected_chan >= 0)
            _mux_selection_put(psfp);
        return probe_mux_chan(psfp, value);
    case bcmsfp_mon_tx_enable:
        _sfp_module_gpio_set(psfp, GPIO_TX_POWER, value);
        dev_dbg(psfp->dev, "tx power %sable\n",  value ? "en" : "dis");
        return 0;
    case bcmsfp_mon_rx_enable:
        _sfp_module_gpio_set(psfp, GPIO_RX_POWER, value);
        dev_dbg(psfp->dev, "rx power %sable\n",  value ? "en" : "dis");
        return 0;
    case bcmsfp_mon_tx_disable:
        _sfp_module_gpio_set(psfp, GPIO_TX_DISABLE, value);
        dev_dbg(psfp->dev, "tx disable %sable\n",  value ? "en" : "dis");
        return 0;
    case bcmsfp_mon_tx_power_down:
        psfp->tx_power_down_val = value;
        psfp->tx_power_down_configured = 1;
        _sfp_module_gpio_set(psfp, GPIO_TX_POWER_DOWN, value);
        dev_dbg(psfp->dev, "tx power down %sable\n",  value ? "en" : "dis");
        return 0;
    case bcmsfp_mon_force_tx_power:
        /* channel picks the requester bit: 0 = trxbus, on behalf of a MAC's
         * force_tx_enable_before_detect; 1 = this board's own sfp-tx-power-for-detect, set
         * directly from sfp_sm_event. A bitmask (not a plain refcount) so repeated raise calls
         * from the same requester - e.g. one per probe retry - stay idempotent instead of
         * accumulating; the GPIO drops only once every requester that raised it has released it.
         *
         * Atomic bitops: bit 1 is set from the cage SM (bcmsfp workqueue, sm_mutex held) while
         * bit 0 is set/cleared from trxbus on the MAC driver's thread, so a plain read-modify-
         * write could lose an update on a GPIO that gates laser bias. */
        if (channel < 0 || channel >= BITS_PER_LONG)
            return -EINVAL;
        if (value)
            set_bit(channel, &psfp->force_tx_power);
        else
            clear_bit(channel, &psfp->force_tx_power);
        _sfp_module_gpio_set(psfp, GPIO_TX_POWER, psfp->force_tx_power != 0);
        dev_dbg(psfp->dev, "force tx power %sable (pre-detect, mask=0x%lx)\n",
            value ? "en" : "dis", psfp->force_tx_power);
        BCMSFP_DBG("force_tx_power: requester=%d (%s), val=%ld, mask=0x%lx\n",
            channel, channel == BCMSFP_TX_POWER_REQ_MAC ? "MAC" : (channel == BCMSFP_TX_POWER_REQ_BOARD ? "BOARD" : "OTHER"),
            value, psfp->force_tx_power);
        return 0;
    case bcmsfp_mon_debug:
        bcmsfp_debug = !!value;
        pr_info("bcmsfp: debug logging %s\n", bcmsfp_debug ? "enabled" : "disabled");
        return 0;
    case bcmsfp_mon_retry_probe:
        /* A MAC can register (with force_tx_enable_before_detect) long after a module was
         * physically inserted - e.g. a LAN port brought up well after boot. If our own SM had
         * already exhausted T_PROBE_RETRY_NUM identification retries and given up
         * (SFP_MOD_ERROR) before that MAC ever registered, nothing re-enters SFP_MOD_PROBING
         * until a physical reseat (present is level-triggered on MODDEF0/GPIO, not edge - see
         * check_sfp_present()) - stranding the module even though TX-before-detect is now
         * available and could identify it. Give it one more attempt now that has changed. */
        if (value && psfp->mod_state == SFP_MOD_ERROR && psfp->present)
        {
            mutex_lock(&psfp->sm_mutex);
            if (psfp->mod_state == SFP_MOD_ERROR)
            {
                psfp->retries_left = T_PROBE_RETRY_NUM;
                dev_info(psfp->dev, "bcmsfp: re-arming probe - MAC registered TX-before-detect after retries were exhausted\n");
                sfp_lbe_protect(psfp);
                _sfp_module_gpio_set(psfp, GPIO_RX_POWER, 1);
                if (psfp->tx_power_for_detect)
                    sfp_mon_write(psfp, bcmsfp_mon_force_tx_power,
                        BCMSFP_TX_POWER_REQ_BOARD, 1);
                trxbus_module_probe(psfp->i2c->nr);
                sfp_sm_next(psfp, SFP_MOD_PROBING, T_PROBE_INIT);
            }
            mutex_unlock(&psfp->sm_mutex);
        }
        return 0;
    case bcmsfp_mon_phy_reg:
        return sfp_mon_write_phy_reg(psfp, channel, value);
    default:
        return -EOPNOTSUPP;
    }
}

module_init(bcm_sfp_init);
module_exit(bcm_sfp_uninit);
MODULE_LICENSE("GPL");
