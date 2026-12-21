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

/*
 * pm_intr.c - Port Macro PTP 1588 interrupt layer
 *
 * PM10 (XLMAC): ISR checks sum_ts_entry_valid per lane.
 * PM50 (CDMAC): ISR present, no ts_entry_valid bit in CDMAC.
 * Callbacks are responsible for disable/clear/re-enable.
 */

#include <linux/module.h>
#include <linux/interrupt.h>
#include <linux/spinlock.h>
#include "pm_intr.h"
#include "pm_ag_drv_pm10_xlmac.h"
#include "pm_ag_drv_pm50_cdmac.h"

#define PM10_INST 0
#define PM50_INST 0

struct pm_intr_lane {
	pm_intr_ts_cb_t cb;
	void *priv;
};

/* ---- PM10 (XLMAC) ---- */

static struct pm_intr_lane pm10_lanes[PM10_LANES];
static DEFINE_SPINLOCK(pm10_intr_lock);

static irqreturn_t pm10_intr_isr(int irq, void *dev_id)
{
	xlmac_intr_status status;
	int lane;
	int handled = 0;

	for (lane = 0; lane < PM10_LANES; lane++) {
		memset(&status, 0, sizeof(status));
		if (pm_ag_drv_pm10_xlmac_intr_status_get(PM10_INST, lane, &status))
			continue;

		if (!status.sum_ts_entry_valid)
			continue;

		handled = 1;

		if (pm10_lanes[lane].cb)
			pm10_lanes[lane].cb(lane, pm10_lanes[lane].priv);
	}

	return handled ? IRQ_HANDLED : IRQ_NONE;
}

int pm10_intr_init(int irq)
{
	int rc;

	if (irq < 0)
		return 0;

	rc = request_threaded_irq(irq, NULL, pm10_intr_isr, IRQF_SHARED | IRQF_ONESHOT, "pm10_ptp_ts", &pm10_lanes);
	if (rc)
		pr_err("pm10_intr: failed to register IRQ %d, rc=%d\n", irq, rc);

	return rc;
}

int pm10_intr_register(int lane, pm_intr_ts_cb_t cb, void *priv)
{
	unsigned long flags;

	if (lane < 0 || lane >= PM10_LANES || !cb)
		return -EINVAL;

	spin_lock_irqsave(&pm10_intr_lock, flags);
	pm10_lanes[lane].cb = cb;
	pm10_lanes[lane].priv = priv;
	spin_unlock_irqrestore(&pm10_intr_lock, flags);

	return 0;
}

int pm10_intr_unregister(int lane)
{
	unsigned long flags;

	if (lane < 0 || lane >= PM10_LANES)
		return -EINVAL;

	spin_lock_irqsave(&pm10_intr_lock, flags);
	pm10_lanes[lane].cb = NULL;
	pm10_lanes[lane].priv = NULL;
	spin_unlock_irqrestore(&pm10_intr_lock, flags);

	return 0;
}

/* ---- PM50 (CDMAC) ---- */

static struct pm_intr_lane pm50_lanes[PM50_LANES];
static DEFINE_SPINLOCK(pm50_intr_lock);

static irqreturn_t pm50_intr_isr(int irq, void *dev_id)
{
	cdmac_intr_status status;
	int lane;
	int handled = 0;

	for (lane = 0; lane < PM50_LANES; lane++) {
		memset(&status, 0, sizeof(status));
		if (pm_ag_drv_pm50_cdmac_intr_status_get(PM50_INST, lane, &status))
			continue;

		/* CDMAC has no ts_entry_valid; check any active status */
		if (!status.tx_pkt_underflow && !status.tx_pkt_overflow &&
		    !status.local_fault_status && !status.remote_fault_status &&
		    !status.link_interruption_status)
			continue;

		handled = 1;

		if (pm50_lanes[lane].cb)
			pm50_lanes[lane].cb(lane, pm50_lanes[lane].priv);
	}

	return handled ? IRQ_HANDLED : IRQ_NONE;
}

int pm50_intr_init(int irq)
{
	int rc;

	if (irq < 0)
		return 0;

	rc = request_threaded_irq(irq, NULL, pm50_intr_isr, IRQF_SHARED | IRQF_ONESHOT, "pm50_ptp_ts", &pm50_lanes);
	if (rc)
		pr_err("pm50_intr: failed to register IRQ %d, rc=%d\n", irq, rc);

	return rc;
}

int pm50_intr_register(int lane, pm_intr_ts_cb_t cb, void *priv)
{
	unsigned long flags;

	if (lane < 0 || lane >= PM50_LANES || !cb)
		return -EINVAL;

	spin_lock_irqsave(&pm50_intr_lock, flags);
	pm50_lanes[lane].cb = cb;
	pm50_lanes[lane].priv = priv;
	spin_unlock_irqrestore(&pm50_intr_lock, flags);

	return 0;
}

int pm50_intr_unregister(int lane)
{
	unsigned long flags;

	if (lane < 0 || lane >= PM50_LANES)
		return -EINVAL;

	spin_lock_irqsave(&pm50_intr_lock, flags);
	pm50_lanes[lane].cb = NULL;
	pm50_lanes[lane].priv = NULL;
	spin_unlock_irqrestore(&pm50_intr_lock, flags);

	return 0;
}

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Port Macro PTP 1588 Interrupt Support");
