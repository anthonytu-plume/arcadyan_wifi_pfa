/** @file rte_pmu.c
 *
 * RTE support for PMU
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
* $Id: rte_pmu.c 877461 2026-08-17 02:04:56Z $
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <osl_ext.h>
#include <sbchipc.h>
#include <hndpmu.h>
#include <sbgci.h>
#include <hndsoc.h>
#include <rte_chipc.h>
#include "rte_pmu_priv.h"
#include <bcm_intr_mgmt.h>
#include <rte_pmu.h>
#include <rte.h>
#include "rte_priv.h"
#include <bcmdevs.h>
#include <cc_intr.h>
#include <bcm_context.h>

#ifdef BCMDBG
#define PMU_MSG(x)	printf x
#else
#define PMU_MSG(x)
#endif /* BCMDBG */

struct pmu_extwake_ctx {
	pmu_extwake_event_t event;
	void *ctx;
	pmu_extwake_event_isr_cb_t event_isr_cb;
	pmu_extwake_event_worklet_cb_t event_worklet_cb;
	struct pmu_extwake_ctx *next;
};

struct pmu_info {
	si_t *sih;
	uint32 pmu_int_status; /* preserves pmu_isr_status for worklet */
	uint32 pmu_extwake_status; /* preserves pmu_extwake_status for worklet */
	pmu_extwake_ctx_t *pmu_extwake_ctx_list;
};
typedef struct pmu_info pmu_info_t;

static pmu_info_t pmu_info;

static bool pmu_isr(uint32 intstatus, void *cbdata);
static uint32 pmu_handler(uint32 intstatus, void *cbdata);

static pmuregs_t *hnd_pmur = NULL;	/* PMU core regs */

#define PMUTICK_CALC_COUNT_SHIFT 4	/* 1<<4 times around loop) */

/* ILP clock speed default to 32KHz */
/* ms_per_pmutick is scaled (shifted) to improve accuracy */
#define MS_PER_PMUTICK_DEFAULT_SCALE 32
static uint32 ms_per_pmutick =	((uint64) 1000 << MS_PER_PMUTICK_DEFAULT_SCALE) / ILP_CLOCK;
static uint32 ms_per_pmutick_scale = MS_PER_PMUTICK_DEFAULT_SCALE;

/* pmuticks_per_ms is now scaled (shifted) to improve accuracy */
#define PMUTICKS_PER_MS_SCALE_DEFAULT PMUTICK_CALC_COUNT_SHIFT
static uint32 pmuticks_per_ms = (ILP_CLOCK << PMUTICKS_PER_MS_SCALE_DEFAULT) / 1000;
static uint32 pmuticks_per_ms_scale = PMUTICKS_PER_MS_SCALE_DEFAULT;

/* params for converting ticks <-> usec */
static uint32 pmutick_per_us;
static uint32 pmutick_per_us_scale;
static uint32 us_per_pmutick;
static uint32 us_per_pmutick_scale;

static pmu_info_t*
BCMRAMFN(hnd_pmu_get_pmu_info)(si_t *sih)
{
	return &pmu_info;
}

void
BCMATTACHFN(hnd_pmu_init)(si_t *sih)
{
	uint32 pmutimer, startcycles, cycles, rem, alp, alp_mhz;
	osl_t *osh = si_osh(sih);
	int i;
	uint32 ticks, ticks_high, ticks_low;
	uint64 ticks64;
	pmu_info_t *pmu_i;

	/* get pmu core reg space addr */
	hnd_pmur = intr_regs_for_core(sih, PMU_CORE_ID, 0);
	ASSERT(hnd_pmur != NULL);

	pmu_i = hnd_pmu_get_pmu_info(sih);

	pmu_i->sih = sih;

	/* Configure ALP period */
	alp_mhz = si_alp_clock(sih) / 1000000;
	alp = ((1 << 26) / alp_mhz) & 0x00FFFFFF;

	/* Enable Precision Usec Timer */
	if (OSL_SLICE(osh) == 1) {
		OR_REG(hnd_osh, &hnd_pmur->PrecisionTmrCtrlStatus_1, PMU_PREC_USEC_TIMER_ENABLE);
	} else {
		OR_REG(hnd_osh, &hnd_pmur->PrecisionTmrCtrlStatus, PMU_PREC_USEC_TIMER_ENABLE);
	}

	/* slowclkperiod (0x6DC) register is called 'AlpPeriod' register in the PMU prog guide */
	W_REG(hnd_osh, PMUREGADDR(hnd_pmur, slowclkperiod), PMU30_ALPCLK_ONEMHZ_ENAB | alp);

	/* Configure ILP period, 0xcccc = 65536/1.25 for using 1.25MHz crystal */
	W_REG(hnd_osh, PMUREGADDR(hnd_pmur, ILPPeriod), 0x10000);

	/*
	 * Compute the pmu ticks per ms.  This is done by counting a
	 * few PMU timer transitions and using the ARM cyclecounter as
	 * a more accurate clock to measure the PMU tick interval.
	 */

	/* Loop until we see a change */
	pmutimer = R_REG(osh, PMUREGADDR(hnd_pmur, pmutimer));
	while (pmutimer == R_REG(osh, PMUREGADDR(hnd_pmur, pmutimer))) {
		; /* empty */
	}
	/* There is a clock boundary crosssing so do one more read */
	pmutimer = R_REG(osh, PMUREGADDR(hnd_pmur, pmutimer));

	/* The PMU timer just changed - start the cyclecount timer */
	OSL_GETCYCLES(startcycles);

	for (i = 0; i < (1 << PMUTICK_CALC_COUNT_SHIFT); i++) {
		while (pmutimer == R_REG(osh, PMUREGADDR(hnd_pmur, pmutimer))) {
			/* empty */
		}
		pmutimer = R_REG(osh, PMUREGADDR(hnd_pmur, pmutimer));
	}

	OSL_GETCYCLES(cycles);
	cycles -= startcycles;
	/*
	 * Calculate the pmuticks_per_ms with scaling for greater
	 * accuracy.  We scale by the amount needed to shift the
	 * c0counts_per_ms so the leading bit is set.  Since the
	 * divisor (cycles counted) is implicity shifted by
	 * PMUTICK_CALC_COUNT_SHIFT so that reduces the scale.
	 *
	 * We round up because we want the first tick AFTER the
	 * requested ms - otherwise we will get an extraneuous
	 * interrupt one tick early.
	 */

	pmuticks_per_ms_scale = CLZ(c0counts_per_ms) - PMUTICK_CALC_COUNT_SHIFT;
	pmuticks_per_ms =  ((c0counts_per_ms << CLZ(c0counts_per_ms)) / cycles);
	pmuticks_per_ms++;		/* Round up */

	/* calculate params to convert tick to usec */
	us_per_pmutick_scale = CLZ(cycles) + PMUTICK_CALC_COUNT_SHIFT;
	us_per_pmutick =  ((cycles << CLZ(cycles)) / c0counts_per_us);
	us_per_pmutick++;		/* Round up */

	/* Calculate the PMU clock frequency and set it */
	ticks64 = ((uint64) 1000) * pmuticks_per_ms;	/* ticks per sec */
	ticks_high = ticks64 >> 32;
	ticks_low = (uint32) ticks64;
	ticks = ticks_low >> pmuticks_per_ms_scale;
	ticks += ticks_high << (32 - pmuticks_per_ms_scale);

	si_pmu_ilp_clock_set(ticks);	/* Set */

	/*
	 * Do long-division to get a value that is the
	 * ms_per_pmutick scaled to have 31 bits of accuracy.
	 * Stopping one bit short (i.e., not using 32 bits of
	 * accuracy) leaves a spare bit to handle overflows during
	 * certain 32-bit math operations below.  Since we know that
	 * the pmuticks happen more often than once per ms we know
	 * that the scale will be >32.  This fact is used in other
	 * calculations.
	 */

	rem = cycles;			/* Initial numerator */
	ms_per_pmutick_scale = PMUTICK_CALC_COUNT_SHIFT;
	ms_per_pmutick = 0;

	while ((ms_per_pmutick & 0xc0000000) == 0) {
		uint32 partial, lz;
		/* Scale the remaining dividend */
		lz = MIN(CLZ(rem), CLZ(ms_per_pmutick) - 1);
		ms_per_pmutick <<= lz;
		rem <<= lz;
		ms_per_pmutick_scale += lz;

		partial = rem / c0counts_per_ms;
		ms_per_pmutick += partial;
		rem -= partial * c0counts_per_ms;
	}

	/* calculate params to convert (1/ILPClk)usec to tick */
	rem = c0counts_per_us << PMUTICK_CALC_COUNT_SHIFT;
	pmutick_per_us = 0;
	pmutick_per_us_scale = 0;
	ASSERT(cycles);
	while ((pmutick_per_us & 0xC0000000) == 0) {
		uint32 partial, lz;
		lz = MIN(CLZ(rem), CLZ(pmutick_per_us) - 1);
		pmutick_per_us <<= lz;
		rem <<= lz;
		pmutick_per_us_scale += lz;

		partial = rem / cycles;
		pmutick_per_us += partial;
		rem -= partial * cycles;
	}

	/* AOB chips have PMU (and GCI) interrupts coming from ChipCommon.
	 * Register CC secondary interrupt handlers for PMU (@see pmu_isr, @see pmu_handler).
	 */
	cc_intr_register_and_enable(hnd_osh, CI_PMU, pmu_isr, pmu_i, pmu_handler, pmu_i);
}

static void
hnd_pmu_extwake_req_active_0_isr(void* cbdata)
{
	pmu_info_t *pmu_i = cbdata;
	pmu_extwake_ctx_t *extwk_ctx = pmu_i->pmu_extwake_ctx_list;
	uint32 mask_reg = 0;

	ASSERT(pmu_i->pmu_int_status & PMU_INTR_MASK_EXTWAKE_REQ_ACTIVE_0);

	/* record extwake status */
	mask_reg = R_REG(hnd_osh, PMUREGADDR(hnd_pmur, extwakemask0));
	pmu_i->pmu_extwake_status = R_REG(hnd_osh,
		PMUREGADDR(hnd_pmur, extwakeupstatus));

	pmu_i->pmu_extwake_status = pmu_i->pmu_extwake_status & mask_reg;

	/* event specific isr handling */
	while (extwk_ctx) {

		if (pmu_i->pmu_extwake_status & PMU_EXTWAKE_EVT_MASK(extwk_ctx->event)) {

			/* clear status */
			W_REG(hnd_osh, PMUREGADDR(hnd_pmur, extwakeupstatus),
				(PMU_EXTWAKE_EVT_MASK(extwk_ctx->event)));

			/* disable extwake event */
			AND_REG(hnd_osh, PMUREGADDR(hnd_pmur, extwakemask0),
				~(PMU_EXTWAKE_EVT_MASK(extwk_ctx->event)));

			if (extwk_ctx->event_isr_cb) {
				extwk_ctx->event_isr_cb(extwk_ctx->ctx);
			}
		}

		extwk_ctx = extwk_ctx->next;
	}
}

/**
 * ISR for processing CC PMU interrupts (Intstatus.PmuInt).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of the associated handler function.
 */

static bool
pmu_isr(uint32 intstatus, void *cbdata)
{
	pmu_info_t *pmu_i = (pmu_info_t*)cbdata;
	uint32 pmuintstatus;

	ASSERT(intstatus & CI_PMU);

	pmuintstatus = R_REG(hnd_osh, PMUREGADDR(hnd_pmur, pmuintstatus));
	pmu_i->pmu_int_status |= pmuintstatus;

	if (pmuintstatus & PMU_INTR_MASK_EXTWAKE_REQ_ACTIVE_0) {
		hnd_pmu_extwake_req_active_0_isr(cbdata);
	}

	/* Request handler (@see pmu_handler) */
	return TRUE;
}

static void
pmu_handler_extwake_req_active(void* cbdata)
{
	pmu_info_t *pmu_i = cbdata;
	uint32 processed_events = 0;
	pmu_extwake_ctx_t *extwk_ctx = pmu_i->pmu_extwake_ctx_list;

	/* event specific worklet handling */
	while (extwk_ctx) {

		if (pmu_i->pmu_extwake_status
			& PMU_EXTWAKE_EVT_MASK(extwk_ctx->event)) {
			if (extwk_ctx->event_worklet_cb) {
				extwk_ctx->event_worklet_cb(extwk_ctx->ctx);
				processed_events |= PMU_EXTWAKE_EVT_MASK(extwk_ctx->event);
			}
		}
		pmu_i->pmu_extwake_status = pmu_i->pmu_extwake_status &
			~(PMU_EXTWAKE_EVT_MASK(extwk_ctx->event));

		extwk_ctx = extwk_ctx->next;
	}

	if (processed_events) {
		/* enable extwake event */
		OR_REG(hnd_osh, PMUREGADDR(hnd_pmur, extwakemask0),
			processed_events);
	}
}

/**
 * Interrupt handler for processing CC PMU interrupts (Intstatus.PmuInt).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
pmu_handler(uint32 intstatus, void *cbdata)
{
	pmu_info_t *pmu_i = (pmu_info_t*)cbdata;

	ASSERT(intstatus & CI_PMU);

	if (pmu_i->pmu_int_status & PMU_INTR_MASK_EXTWAKE_REQ_ACTIVE_0) {
		pmu_handler_extwake_req_active(cbdata);
	}

	pmu_i->pmu_int_status = 0;

	/* Don't reschedule */
	return 0;
}
