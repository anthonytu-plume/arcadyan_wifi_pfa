/*
<:copyright-BRCM:2020:DUAL/GPL:standard 

   Copyright (c) 2020 Broadcom 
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

#include <linux/kernel.h>
#include <linux/of.h>
#include <linux/i2c.h>
#include <linux/workqueue.h>
#include <wan_drv.h>
#include <trxbus.h>
#include "opticaldet.h" /* for TRX_SIG_ACTIVE_POLARITY defines */
#define MAX_I2C_BUS 32

/* Pure function: no side effects, no locking. Returns the target ownership state. */
static enum bcmsfp_lbe_owner trxbus_owner_target(bool present, bool identified,
        bool mac_bound, bool serdes_ready, bool force_continuous)
{
    if (force_continuous)
        return BCMSFP_OWNER_BCMSFP;   /* continuous path drives the pad directly */
    if (present && identified && mac_bound && serdes_ready)
        return BCMSFP_OWNER_MAC;
    return BCMSFP_OWNER_BCMSFP;
}

struct bus_to_sfp_t
{
    struct sfp_data *psfp;
    void *opticaldet_desc;
    struct device_node *np;

    int (*mac_trx_detect_cb)(int bus, void *opticaldet_desc);
    int (*mac_trx_remove_cb)(int bus);

    int (*serdes_control)(TRX_SIG_ACTIVE_POLARITY lbe, TRX_SIG_ACTIVE_POLARITY tx_sd, int mode);
    struct bcmsfp_ops *sfpops;

    /* ownership SM (background §13/§14) */
    int present, identified, mac_bound, serdes_ready, force_continuous;
    int tx_enable_before_detect;  /* MAC opted in via trxbus_register_mac() - see trxbus.h */
    enum bcmsfp_lbe_owner owner;
    int continuous_on;         /* §4.5 continuous (AE) laser is currently enabled by the MAC.
                                * The continuous path never enters OWNER_MAC, so the transition-only
                                * eval cannot see it; this flag is what lets removal / MAC
                                * teardown still re-protect such a cage (background §12). */
    int prbs_on;               /* §4.5 PRBS test-mode continuous laser override. */
    int rail_desired;          /* §13 coarse/PWM rail intent within OWNER_MAC */
    int laser_forced_off;      /* §15 eye-safety; a sub-state of OWNER_MAC only - cleared
                                * whenever the cage returns to the protected posture */
    struct work_struct rail_work;   /* §9 deferral; initialised in trxbus_module_init() */
    int wan_variant;          /* BCMSFP_WAN_WAN50=1, BCMSFP_WAN_NORMAL=0; set by trxbus_wan_type_set */
};
static struct bus_to_sfp_t bus_to_sfp[MAX_I2C_BUS];

#define sfp_to_bus(b) (int)((struct bus_to_sfp_t *)(b) - &bus_to_sfp[0])

static void *(*opticaldet_detect)(int bus);


static struct bus_to_sfp_t *bus2sfp(int bus)
{
    if (bus < 0 || bus >= ARRAY_SIZE(bus_to_sfp))
        return NULL;

    return &bus_to_sfp[bus];
}

/* Same, but only for buses that have a registered bcmsfp/PMD actuator. Required by the entry
 * points that may DEFER to b->rail_work: that work_struct is initialised in
 * trxbus_module_init(), so queueing it on a bus that never registered would operate on an
 * uninitialised work_struct. Paths that only actuate synchronously use bus2sfp() instead -
 * trxbus_lbe()/trxbus_rail()/serdes_control() each no-op on their own when unregistered, and
 * the intent still needs recording for when the actuator does show up. */
static struct bus_to_sfp_t *bus2sfp_actuator(int bus)
{
    struct bus_to_sfp_t *b = bus2sfp(bus);

    return (b && b->sfpops) ? b : NULL;
}

/* Program the SerDes FORCE_LBE table for 'mode' (enum transmitter_control: laser_off /
 * mac_control / laser_on) with the polarities read from this module's EEPROM. The mode is a
 * parameter rather than cached state: every caller knows the mode it wants at the point of the
 * call, and a cached copy could only ever go stale. */
static int serdes_control(struct bus_to_sfp_t *b, int mode)
{
    /* MUST be initialised: the getters below leave the output untouched and return -1 when
     * there is no descriptor (no module, or a re-protect after one was removed), and pon_drv
     * indexes a [mode][polarity] table with what we pass - stack garbage there is an
     * out-of-bounds read and a garbage FORCE_LBE write. With no module the polarity is simply
     * unknown and there is no laser to protect, so a defined default is what we want. */
    TRX_SIG_ACTIVE_POLARITY lbe_polarity = TRX_ACTIVE_LOW, tx_sd_polarity = TRX_ACTIVE_LOW;

    if (!b->serdes_control)
        return 0;

    _trx_get_lbe_polarity(b->opticaldet_desc, &lbe_polarity);
    _trx_get_tx_sd_polarity(b->opticaldet_desc, &tx_sd_polarity);

    TRXBUS_DBG("bus %d: serdes_control: mode=%d (%s), lbe_pol=%s, tx_sd_pol=%s\n",
        sfp_to_bus(b), mode,
        mode == laser_on ? "laser_on" : (mode == mac_control ? "mac_control" : "laser_off"),
        lbe_polarity == TRX_ACTIVE_HIGH ? "High" : "Low",
        tx_sd_polarity == TRX_ACTIVE_HIGH ? "High" : "Low");

    return b->serdes_control(lbe_polarity, tx_sd_polarity, mode);
}

static void trxbus_lbe(struct bus_to_sfp_t *b, enum bcmsfp_lbe_owner owner,
                       enum bcmsfp_wan_variant variant)
{
    if (b->sfpops && b->sfpops->lbe_set_owner)
        b->sfpops->lbe_set_owner(b->psfp, owner, variant);
}

/* Deliberately unconditional: cutting the TX rail is THE laser-off guard, so it is never
 * skipped on the grounds that we believe it is already off. bcmsfp_mon_tx_enable /
 * bcmsfp_mon_force_tx_power drive the same GPIO from outside the SM, so any cached "current
 * value" here could be stale in exactly the direction that would swallow a guard. */
static void trxbus_rail(struct bus_to_sfp_t *b, int on)
{
    TRXBUS_DBG("bus %d: trxbus_rail: on=%d\n", sfp_to_bus(b), on);
    if (b->sfpops && b->sfpops->rail_set)
        b->sfpops->rail_set(b->psfp, !!on);
}

static void trxbus_power_save(struct bus_to_sfp_t *b, int on)
{
    TRXBUS_DBG("bus %d: trxbus_power_save: on=%d\n", sfp_to_bus(b), on);
    if (b->sfpops && b->sfpops->power_save_set)
        b->sfpops->power_save_set(b->psfp, on);
}

/* Physical rail = continuous/PRBS laser, or the coarse/PWM intent inside OWNER_MAC. */
static void trxbus_rail_apply(struct bus_to_sfp_t *b)
{
    int on = b->prbs_on || b->continuous_on ||
        ((b->owner == BCMSFP_OWNER_MAC) && b->rail_desired && !b->laser_forced_off);

    trxbus_rail(b, on);
}

static void trxbus_rail_workfn(struct work_struct *w)
{
    struct bus_to_sfp_t *b = container_of(w, struct bus_to_sfp_t, rail_work);

    trxbus_rail_apply(b);
}

/* Actuate the current rail intent. gpiod_* may sleep (background §9), so from a tasklet/ISR the
 * actuation is deferred - but the INTENT (rail_desired / laser_forced_off / owner) is always
 * recorded by the caller before we get here, so an owner transition racing with us still
 * reconciles correctly via trxbus_rail_apply(). */
static void trxbus_rail_commit(struct bus_to_sfp_t *b)
{
    if (in_atomic())
    {
        queue_work(system_wq, &b->rail_work);
        return;
    }

    trxbus_rail_apply(b);
}

/* Remove the transmission guards, in the ONE order that is safe (background §1e, §7a). Every
 * path that enables transmission - the PON handover and the AE/PRBS continuous laser - goes
 * through here:
 *
 *   1. configure the SerDes  (serdes_control: EEPROM-derived LBE/TX-SD polarities + FORCE_LBE
 *      mode) while the LBE pad is still guarded. FORCE_LBE resets to 0b00 = mac_control, so
 *      handing the pad over first would let the SerDes drive LBE from its reset/stale value and
 *      a MAC burst_en=1 in that window fires a rogue burst. Confirmed on HW (968375REF1 XGS
 *      NGPON) during PON activation.
 *   2. hand the LBE guard over so traffic is allowed (pad -> SerDes, or tx-disable de-asserted
 *      on a GPIO-only cage - see bcmsfp's sfp_lbe_set_owner()).
 *   3. power the TX rail - LAST, and deliberately NOT here: it is raised separately and
 *      possibly much later, when the MAC asks via trxbus_mac_rail_request() (the coarse
 *      activation-state envelope, §13) or per burst by PWM (§14). Powering it while the pad is
 *      still guarded is the §1e rogue hazard.
 *
 * Guards are re-armed in the exact reverse order - see trxbus_reprotect(). */
static void trxbus_tx_enable(struct bus_to_sfp_t *b, int mode)
{
    enum bcmsfp_wan_variant variant = b->wan_variant ? BCMSFP_WAN_WAN50 : BCMSFP_WAN_NORMAL;

    TRXBUS_DBG("bus %d: tx_enable: mode=%s, variant=%s (handing LBE to SerDes)\n",
        sfp_to_bus(b),
        mode == laser_on ? "laser_on" : (mode == mac_control ? "mac_control" : "laser_off"),
        variant == BCMSFP_WAN_WAN50 ? "WAN50" : "NORMAL");

    serdes_control(b, mode);                   /* 1: configure the SerDes output */
    trxbus_lbe(b, BCMSFP_OWNER_MAC, variant);  /* 2: hand the LBE guard over */
    /* 3: TX rail stays OFF here - trxbus_mac_rail_request() raises it */
}

/* Re-arm the transmission guards: the exact reverse of trxbus_tx_enable().
 *
 *   1. cut the TX rail       - the hot side, and the polarity-independent guard
 *   2. LBE guard re-armed    - pad back to bcmsfp, which floats it (SFP pull asserts
 *                              TX-DISABLE) or drives it to the disable level
 *   3. quiesce the SerDes    - LAST; by now it no longer owns the pad, so this is HW cleanup
 *                              and must still happen while the EEPROM-derived polarities are
 *                              valid (i.e. before opticaldet_desc is dropped).
 *
 * bcmsfp owns steps 1-2's actuation and its own module-power posture; trxbus owns the SerDes
 * and the ordering. */
static void trxbus_reprotect(struct bus_to_sfp_t *b)
{
    TRXBUS_DBG("bus %d: reprotect: cutting rail and re-arming LBE guard\n", sfp_to_bus(b));
    b->rail_desired = 0;
    b->laser_forced_off = 0;   /* sub-state of OWNER_MAC; must not survive into the next arm */
    b->continuous_on = 0;
    b->prbs_on = 0;
    trxbus_rail(b, 0);                                      /* 1: cut the rail */
    trxbus_lbe(b, BCMSFP_OWNER_BCMSFP, BCMSFP_WAN_NORMAL);  /* 2: LBE guard re-armed */
    serdes_control(b, laser_off);                           /* 3: quiesce the SerDes */
}

/* Transition-only eval: no-op if target == current owner. background §14. */
static void trxbus_owner_eval(struct bus_to_sfp_t *b)
{
    enum bcmsfp_lbe_owner target = trxbus_owner_target(b->present, b->identified,
        b->mac_bound, b->serdes_ready, b->force_continuous);

    TRXBUS_DBG("bus %d: owner_eval: target=%s, current=%s [present=%d, identified=%d, mac_bound=%d, serdes_ready=%d, force_cont=%d]\n",
        sfp_to_bus(b),
        target == BCMSFP_OWNER_MAC ? "MAC" : "BCMSFP",
        b->owner == BCMSFP_OWNER_MAC ? "MAC" : "BCMSFP",
        b->present, b->identified, b->mac_bound, b->serdes_ready, b->force_continuous);

    /* A force_continuous cage never enters OWNER_MAC, so the transition-only test below can
     * never fire for it - yet module removal and MAC teardown must re-protect every cage
     * regardless of the prior MAC type (background §12: the next module may be a
     * rogue-sensitive PON device). Drop the continuous/PRBS laser here. */
    if ((b->continuous_on || b->prbs_on) && !(b->present && b->mac_bound))
        trxbus_reprotect(b);

    if (target == b->owner)
        return;

    if (target == BCMSFP_OWNER_MAC)
        trxbus_tx_enable(b, mac_control);
    else
        trxbus_reprotect(b);

    b->owner = target;
    trxbus_rail_apply(b); /* pick up any rail_desired pre-armed before this transition */
}

static int try_detect_enable(struct bus_to_sfp_t *b)
{
    if (!b->present)
        return 0;

    if (opticaldet_detect && !b->opticaldet_desc)
    {
        trxbus_power_save(b, 0);
        b->opticaldet_desc = opticaldet_detect(sfp_to_bus(b));
    }

    TRXBUS_DBG("bus %d: try_detect_enable: desc=%p, identified=%d\n",
        sfp_to_bus(b), b->opticaldet_desc, b->identified);

    if (!b->opticaldet_desc)
    {
        /* present == 0: cage simply empty, or no MAC registered yet - not an error.
         * present == 1 means bcmsfp.c's own probe_i2c() already read the base EEPROM
         * page successfully (see sfp_sm_mod_present()) - so reaching here with a module present
         * is NOT an EEPROM-read failure (those are retried and logged separately in bcmsfp.c's
         * own SM). It means detect() read a phys_id it doesn't recognize as a compliant
         * pluggable transceiver (TRX_SFF/SFP/QSFP/XFP) - a non-compliant/unsupported TRX, fatal
         * for this insertion until physically re-seated - or opticaldet.ko isn't loaded at all. */
        if (b->present)
            pr_err("trxbus: bus %d: EEPROM read OK but transceiver not identified (%s) - MAC detect callback withheld\n",
                sfp_to_bus(b), opticaldet_detect ? "non-compliant/unsupported phys_id" : "opticaldet driver not loaded");
        if (!b->mac_bound)
            trxbus_power_save(b, 1);
        return -1;
    }

    if (b->mac_trx_detect_cb)
        b->mac_trx_detect_cb(sfp_to_bus(b), b->opticaldet_desc);

    if (b->tx_enable_before_detect)
        trxbus_mon_write(sfp_to_bus(b), bcmsfp_mon_force_tx_power,
            BCMSFP_TX_POWER_REQ_MAC, 0);   /* detect done, hand VCC back to the MAC */

    b->identified = 1;
    trxbus_owner_eval(b);

    if (b->prbs_on)
    {
        trxbus_tx_enable(b, laser_on);
        trxbus_rail(b, 1);
    }
    else if (b->mac_bound && b->force_continuous && b->continuous_on)
    {
        trxbus_tx_enable(b, laser_on);
        trxbus_rail(b, 1);
    }

    /* If a module was identified while no MAC is bound, put the cage into power savings */
    if (!b->mac_bound)
        trxbus_power_save(b, 1);

    return 0;
}

void trxbus_register_mac(int bus, int force_continuous, int force_tx_enable_before_detect,
    int (*detect_cb)(int bus, void *opticaldet_desc), int (*remove_cb)(int bus))
{
    struct bus_to_sfp_t *b = bus2sfp(bus);

    if (!b)
        return;

    TRXBUS_DBG("bus %d: register_mac: force_continuous=%d, force_tx_pre_detect=%d\n",
        bus, force_continuous, force_tx_enable_before_detect);

    b->mac_trx_detect_cb = detect_cb;
    b->mac_trx_remove_cb = remove_cb;
    b->mac_bound = 1;
    b->force_continuous = force_continuous;
    b->tx_enable_before_detect = force_tx_enable_before_detect;

    /* Wake up the SFP from unbound power savings if present */
    if (b->present)
        trxbus_power_save(b, 0);

    /* If the MAC requests TX power before detect, set the requester bit so empty-cage
     * I2C-polling or re-probing has TX power available to detect the module. */
    if (force_tx_enable_before_detect)
    {
        trxbus_mon_write(bus, bcmsfp_mon_force_tx_power, BCMSFP_TX_POWER_REQ_MAC, 1);
        trxbus_mon_write(bus, bcmsfp_mon_retry_probe, 0, 1);
    }

    try_detect_enable(b);
}
EXPORT_SYMBOL(trxbus_register_mac);

void trxbus_unregister_mac(int bus)
{
    struct bus_to_sfp_t *b = bus2sfp(bus);

    if (!b)
        return;

    TRXBUS_DBG("bus %d: unregister_mac\n", bus);

    if (b->mac_trx_remove_cb)
        b->mac_trx_remove_cb(bus);

    if (b->tx_enable_before_detect)
        trxbus_mon_write(bus, bcmsfp_mon_force_tx_power,
            BCMSFP_TX_POWER_REQ_MAC, 0);   /* undo any outstanding TX-before-detect */

    b->mac_trx_detect_cb = NULL;
    b->mac_trx_remove_cb = NULL;

    b->mac_bound = 0;
    trxbus_owner_eval(b);  /* SM-driven quiesce: re-protects the cage (PON or continuous) */

    /* If a module is present, put the unbound cage into power-savings mode */
    if (b->present)
        trxbus_power_save(b, 1);
}
EXPORT_SYMBOL(trxbus_unregister_mac);

/* Called from bcmsfp to indicate the module has been removed. Called BEFORE bcmsfp applies its
 * own empty-cage power posture, so the re-protect sequence here runs while the EEPROM-derived
 * LBE/TX-SD polarities are still valid, and bcmsfp's GPIO power-down has the last word. */
void trxbus_module_removed(int bus)
{
    struct bus_to_sfp_t *b = bus2sfp(bus);

    if (!b)
        return;

    TRXBUS_DBG("bus %d: module_removed\n", bus);

    b->present = 0;
    b->identified = 0;
    trxbus_owner_eval(b);
    b->opticaldet_desc = NULL;

    if (b->mac_trx_remove_cb)
        b->mac_trx_remove_cb(bus);

    /* If this MAC requested TX power for detection, re-arm it so the next insertion on an
     * I2C-poll cage will have TX power ready to detect the module. */
    if (b->tx_enable_before_detect)
        trxbus_mon_write(bus, bcmsfp_mon_force_tx_power, BCMSFP_TX_POWER_REQ_MAC, 1);
}

/* Called from pmd/bcmsfp to indicate module is present: i2c comm. has been estabilished */
int trxbus_module_present(int bus)
{
    struct bus_to_sfp_t *b = bus2sfp(bus);

    if (!b)
        return -1;

    TRXBUS_DBG("bus %d: module_present\n", bus);
    b->present = 1;
    return try_detect_enable(b);
}
EXPORT_SYMBOL(trxbus_module_present);

/* Called from sfp driver probe. setup the dev pointer as upper driver need certain cage
   property before the SFP module is actually plugged in
 */
int trxbus_module_init(int bus, struct sfp_data *psfp, struct bcmsfp_ops *ops, struct device_node *np)
{
    struct bus_to_sfp_t *b = bus2sfp(bus);

    if (!b)
        return -1;

    TRXBUS_DBG("bus %d: module_init\n", bus);
    b->psfp = psfp;
    b->sfpops = ops;
    b->np = np;
    INIT_WORK(&b->rail_work, trxbus_rail_workfn);
    return 0;
}
EXPORT_SYMBOL(trxbus_module_init);

/* Counterpart of trxbus_module_init(): the bcmsfp/PMD cage behind this bus is going away
 * (driver unload, probe failure, or a mux channel switch). Everything that points at it must
 * go with it - b->psfp is about to be freed, and a queued rail_work would dereference it. */
void trxbus_module_uninit(int bus)
{
    struct bus_to_sfp_t *b = bus2sfp(bus);

    if (!b)
        return;

    TRXBUS_DBG("bus %d: module_uninit\n", bus);

    /* Re-protect while the actuator is still alive, so the cage is not left with the pad on
     * the SerDes and the rail up. */
    trxbus_reprotect(b);

    cancel_work_sync(&b->rail_work);

    b->psfp = NULL;
    b->sfpops = NULL;
    b->np = NULL;

    /* Drop the ownership-SM inputs too: a later re-probe of the same bus must start from the
     * protected posture, not inherit an owner that no longer matches any hardware. */
    b->present = b->identified = 0;
    b->owner = BCMSFP_OWNER_BCMSFP;
    b->opticaldet_desc = NULL;
}

/* Called from bcmsfp to indicate module is being probed */
int trxbus_module_probe(int bus)
{
    struct bus_to_sfp_t *b = bus2sfp(bus);

    if (!b)
        return -1;

    TRXBUS_DBG("bus %d: module_probe (tx_enable_before_detect=%d)\n",
        bus, b->tx_enable_before_detect);

    /* Called at insert and on every probe_i2c() retry (bcmsfp.c sfp_sm_event). Raise TX for the
     * bound MAC's benefit if it asked for it at trxbus_register_mac() time - see
     * force_tx_enable_before_detect in trxbus.h. Released again in try_detect_enable() once
     * mac_trx_detect_cb returns. A board can independently get the same behaviour without any
     * MAC-side change via the 'sfp-tx-power-for-detect' DTS property, handled entirely inside
     * bcmsfp.c's own SM. */
    if (b->tx_enable_before_detect)
        trxbus_mon_write(bus, bcmsfp_mon_force_tx_power, BCMSFP_TX_POWER_REQ_MAC, 1);

    return 0;
}

static void try_detect_enable_all(void)
{
    struct bus_to_sfp_t *b;
    int i = 0;

    while ((b = bus2sfp(i++)))
        try_detect_enable(b);
}

/* register opticaldet module; will trigger detection of existing trx */
void trxbus_register_detect(void *(*detect)(int bus))
{
    opticaldet_detect = detect;
    try_detect_enable_all();
}
EXPORT_SYMBOL(trxbus_register_detect);

void trxbus_register_serdes(int bus, int (*serdes_control)(TRX_SIG_ACTIVE_POLARITY lbe, TRX_SIG_ACTIVE_POLARITY tx_sd, int mode))
{
    struct bus_to_sfp_t *b = bus2sfp(bus);

    if (!b)
        return;

    TRXBUS_DBG("bus %d: register_serdes: hook=%p\n", bus, serdes_control);
    b->serdes_control = serdes_control;
    b->serdes_ready = (serdes_control != NULL);
    trxbus_owner_eval(b);
}
EXPORT_SYMBOL(trxbus_register_serdes);

/*XXX: can remove this function after all opticaldet_desc is passed by callbacks */
void *trxbus_opticaldet_desc_get(int bus)
{
    struct bus_to_sfp_t *b = bus2sfp(bus);

    if (!b)
        return NULL;

    return b->opticaldet_desc;
}
EXPORT_SYMBOL(trxbus_opticaldet_desc_get);

void trxbus_mac_rail_request(int bus, int on)
{
    struct bus_to_sfp_t *b = bus2sfp_actuator(bus);

    if (!b)
        return;

    TRXBUS_DBG("bus %d: mac_rail_request: on=%d (owner=%s, desired=%d, forced_off=%d)\n",
        bus, on, b->owner == BCMSFP_OWNER_MAC ? "MAC" : "BCMSFP", b->rail_desired, b->laser_forced_off);

    b->rail_desired = on;    /* record the intent unconditionally, even when the actuation is
                              * deferred: a concurrent owner transition then reconciles it
                              * (background §13, MAC transmit-ready before identification) */
    trxbus_rail_commit(b);
}
EXPORT_SYMBOL(trxbus_mac_rail_request);

/* AE continuous laser. Same guard-removal order as the PON handover (see
 * trxbus_tx_enable), except the rail is raised right away because there is no burst schedule
 * to wait for.
 * When enabling (on=1): if module is present and MAC is bound, forces SerDes laser_on, hands over
 * LBE pad to SerDes, and raises TX rail. (On an empty or unbound cage, intent is recorded in continuous_on).
 * When disabling (on=0): clears continuous_on and re-protects the cage (unless PRBS test override is active). */
void trxbus_continuous_set(int bus, int on)
{
    struct bus_to_sfp_t *b = bus2sfp(bus);

    if (!b)
        return;

    TRXBUS_DBG("bus %d: continuous_set: on=%d (prbs_on=%d)\n", bus, on, b->prbs_on);

    b->continuous_on = on;

    if (b->prbs_on)
        return; /* PRBS test override currently controls the laser */

    if (on)
    {
        if (b->present && b->mac_bound)
        {
            trxbus_tx_enable(b, laser_on);   /* 1: SerDes config, 2: LBE guard handover */
            trxbus_rail(b, 1);               /* 3: TX rail last */
        }
    }
    else
    {
        trxbus_reprotect(b);
        b->owner = BCMSFP_OWNER_BCMSFP;
    }
}
EXPORT_SYMBOL(trxbus_continuous_set);

/* PRBS continuous laser test mode override.
 * When enabling (on=1): records prbs_on; if module is present, forces SerDes laser_on, hands over LBE pad to SerDes,
 * and raises TX rail.
 * When disabling (on=0): clears prbs_on and restores ownership and laser state to the baseline
 * required by the registered MAC:
 *  - PON MAC (OWNER_MAC): restores SerDes mac_control, retains LBE pad handover to SerDes,
 *    and reconciles TX rail with rail_desired.
 *  - AE MAC (force_continuous): restores continuous_on state (re-enables laser_on + rail if
 *    continuous_on was set by the AE driver and module is present, or re-protects if continuous_on was 0).
 *  - Unbound / no MAC / empty cage: re-protects the cage (OWNER_BCMSFP). */
void trxbus_prbs_set(int bus, int on)
{
    struct bus_to_sfp_t *b = bus2sfp(bus);

    if (!b)
        return;

    TRXBUS_DBG("bus %d: prbs_set: on=%d (continuous_on=%d, mac_bound=%d, force_cont=%d)\n",
        bus, on, b->continuous_on, b->mac_bound, b->force_continuous);

    if (on)
    {
        b->prbs_on = 1;
        if (b->present)
        {
            trxbus_tx_enable(b, laser_on);   /* 1: SerDes config, 2: LBE guard handover */
            trxbus_rail(b, 1);               /* 3: TX rail last */
        }
    }
    else
    {
        enum bcmsfp_lbe_owner target;

        b->prbs_on = 0;
        target = trxbus_owner_target(b->present, b->identified,
            b->mac_bound, b->serdes_ready, b->force_continuous);

        if (target == BCMSFP_OWNER_MAC)
        {
            /* PON MAC: restore SerDes to MAC burst control and reconcile rail */
            trxbus_tx_enable(b, b->laser_forced_off ? laser_off : mac_control);
            b->owner = BCMSFP_OWNER_MAC;
            trxbus_rail_apply(b);
        }
        else if (b->mac_bound && b->force_continuous && b->continuous_on && b->present)
        {
            /* AE MAC: restore continuous laser if it was enabled and module is present */
            trxbus_tx_enable(b, laser_on);
            b->owner = BCMSFP_OWNER_BCMSFP;
            trxbus_rail(b, 1);
        }
        else
        {
            /* Unbound or AE with silent-start/laser-off: re-protect */
            trxbus_reprotect(b);
            b->owner = BCMSFP_OWNER_BCMSFP;
        }
    }
}
EXPORT_SYMBOL(trxbus_prbs_set);

/* Eye safety on GENUINE link loss (NOT protection switching). Ownership RETAINED. background §15.
 * The emission-cutting FORCE_LBE laser-off is applied promptly (serdes_control is atomic-safe);
 * the sleeping rail-off is deferred. NEVER uses the MAC TX-enable register (§16). */
void trxbus_mac_link_lost(int bus)
{
    struct bus_to_sfp_t *b = bus2sfp_actuator(bus);

    if (!b || b->owner != BCMSFP_OWNER_MAC)
        return;

    TRXBUS_DBG("bus %d: mac_link_lost: laser_forced_off=1\n", bus);

    b->laser_forced_off = 1;
    serdes_control(b, laser_off);       /* prompt: FORCE_LBE holds LBE laser-off */

    trxbus_rail_commit(b);              /* deferred if atomic: rail_apply() now computes off */
}
EXPORT_SYMBOL(trxbus_mac_link_lost);

/* Counterpart of trxbus_mac_link_lost(). Unlike link_lost this is NOT gated on the current
 * owner: laser_forced_off must be cleared even when the cage is not (yet) OWNER_MAC, because a
 * MAC can reach its DS-sync re-arm point before EEPROM identification completes the handover
 * (background §13). Leaving the flag set there would keep the rail down through the following
 * handover and dark the first burst. */
void trxbus_mac_link_restored(int bus)
{
    struct bus_to_sfp_t *b = bus2sfp_actuator(bus);

    if (!b)
        return;

    TRXBUS_DBG("bus %d: mac_link_restored: laser_forced_off=0\n", bus);

    b->laser_forced_off = 0;

    if (b->owner == BCMSFP_OWNER_MAC)
    {
        serdes_control(b, mac_control); /* restore MAC control */
    }

    trxbus_rail_commit(b);
}
EXPORT_SYMBOL(trxbus_mac_link_restored);

/* Set the WAN type for this bus. Re-protects first so the new pinmux variant is applied
 * cleanly on the next handover.
 *
 * Safe to call while the laser is active: the re-protect cuts the rail and re-arms the LBE
 * guard before returning. All current callers in pon_drv.c run after MAC teardown, so the
 * re-protect is typically already a no-op there. */
void trxbus_wan_type_set(int bus, int use_active_wan50)
{
    struct bus_to_sfp_t *b = bus2sfp(bus);

    if (!b)
        return;

    TRXBUS_DBG("bus %d: wan_type_set: use_active_wan50=%d\n", bus, use_active_wan50);

    b->wan_variant = use_active_wan50;
    /* Force re-protect then re-eval so the new variant is applied on next handover. */
    trxbus_reprotect(b);
    b->owner = BCMSFP_OWNER_BCMSFP;
    trxbus_owner_eval(b);
}
EXPORT_SYMBOL(trxbus_wan_type_set);

int trxbus_dt_bus_get(struct device_node *dn)
{
    struct device_node *trx_node = of_parse_phandle(dn, "trx", 0);
    int i = 0;
    struct bus_to_sfp_t *b;

    if (!trx_node)
        return -1;

    while (1)
    {
        b = bus2sfp(i);
        if (!b)
            break;

        if (b->np == trx_node)
            return i;

        i++;
    }

    return -1;
}
EXPORT_SYMBOL(trxbus_dt_bus_get);

int trxbus_module_read_raw(int bus, int addr, int offset, u8 *data, int len)
{
    struct bus_to_sfp_t *b = &bus_to_sfp[bus];

    if (bus < 0 || bus >= ARRAY_SIZE(bus_to_sfp))
    {
        printk("TRXBUS: bus %d is not valid\n", bus);
        return -1;
    }
    if (b->sfpops && b->sfpops->mon_read_raw)
        return b->sfpops->mon_read_raw(b->psfp, addr, offset, data, len);
    return -1;
}
EXPORT_SYMBOL(trxbus_module_read_raw);

int trxbus_mon_read(int bus, enum bcmsfp_mon_attr attr, int channel, long *value)
{
    struct bus_to_sfp_t *b = bus2sfp(bus);

    if (!b)
    {
        printk("TRXBUS: bus %d is not valid\n", bus);
        return -1;
    }

    if (b->sfpops && b->sfpops->mon_read)
        return b->sfpops->mon_read(b->psfp, attr, channel, value);
    return -1;
}
EXPORT_SYMBOL(trxbus_mon_read);

int trxbus_mon_read_buf(int bus, enum bcmsfp_mon_attr attr, int channel, char **buf, int *len)
{
    struct bus_to_sfp_t *b = bus2sfp(bus);

    if (!b)
    {
        printk("TRXBUS: bus %d is not valid\n", bus);
        return -1;
    }

    if (b->sfpops && b->sfpops->mon_read_buf)
        return b->sfpops->mon_read_buf(b->psfp, attr, channel, buf, len);
    return -1;
}
EXPORT_SYMBOL(trxbus_mon_read_buf);

int trxbus_mon_write(int bus, enum bcmsfp_mon_attr attr, int channel, long value)
{
    struct bus_to_sfp_t *b = bus2sfp(bus);

    if (!b)
    {
        printk("TRXBUS: bus %d is not valid\n", bus);
        return -1;
    }

    if (b->sfpops && b->sfpops->mon_write)
        return b->sfpops->mon_write(b->psfp, attr, channel, value);
    return -1;
}
EXPORT_SYMBOL(trxbus_mon_write);

int trxbus_mon_write_buf(int bus, enum bcmsfp_mon_attr attr, int channel, char *buf, int len)
{
    struct bus_to_sfp_t *b = bus2sfp(bus);

    if (!b)
    {
        printk("TRXBUS: bus %d is not valid\n", bus);
        return -1;
    }

    if (b->sfpops && b->sfpops->mon_write_buf)
        return b->sfpops->mon_write_buf(b->psfp, attr, channel, buf, len);
    return -1;
}
EXPORT_SYMBOL(trxbus_mon_write_buf);

int trxbus_status_show(int bus, char *buf, size_t size)
{
    struct bus_to_sfp_t *b = bus2sfp(bus);
    int len = 0;
    TRX_SIG_ACTIVE_POLARITY lbe_polarity = TRX_ACTIVE_LOW, tx_sd_polarity = TRX_ACTIVE_LOW;

    if (!b)
        return scnprintf(buf, size, "trxbus: bus %d invalid\n", bus);

    if (b->opticaldet_desc)
    {
        _trx_get_lbe_polarity(b->opticaldet_desc, &lbe_polarity);
        _trx_get_tx_sd_polarity(b->opticaldet_desc, &tx_sd_polarity);
    }

    len += scnprintf(buf + len, size - len,
        "=== Trxbus Ownership & Gate Status (Bus %d) ===\n"
        "  Owner State           : %s\n"
        "  4-Gate Checklist      :\n"
        "    [Gate 1] Present    : %d\n"
        "    [Gate 2] Identified : %d\n"
        "    [Gate 3] MAC Bound  : %d\n"
        "    [Gate 4] SerDes Rdy : %d\n"
        "  Force Continuous      : %d\n"
        "  TX Enable Pre-Detect  : %d\n"
        "  Rail Desired (Intent) : %d\n"
        "  Laser Forced Off      : %d (Eye safety)\n"
        "  Continuous Laser On   : %d\n"
        "  PRBS Active           : %d\n"
        "  WAN Variant           : %s\n"
        "  Optical Det Desc      : %s\n"
        "  SerDes Control Hook   : %s\n"
        "  LBE Active Polarity   : %s\n"
        "  TX-SD Active Polarity : %s\n",
        bus,
        (b->owner == BCMSFP_OWNER_MAC) ? "OWNER_MAC (Handover complete)" : "OWNER_BCMSFP (Guarded)",
        b->present, b->identified, b->mac_bound, b->serdes_ready,
        b->force_continuous, b->tx_enable_before_detect,
        b->rail_desired, b->laser_forced_off, b->continuous_on, b->prbs_on,
        b->wan_variant ? "WAN50" : "NORMAL",
        b->opticaldet_desc ? "present" : "none",
        b->serdes_control ? "registered" : "unregistered",
        (lbe_polarity == TRX_ACTIVE_HIGH) ? "Active-High (1)" : "Active-Low (0)",
        (tx_sd_polarity == TRX_ACTIVE_HIGH) ? "Active-High (1)" : "Active-Low (0)"
    );

    return len;
}
EXPORT_SYMBOL(trxbus_status_show);

