/*
 * This module provides scaffolding for registering for and handling events.
 * There is an iovar to register for events, but this is really for testing
 * purposes. The expectation is that an OEM would add code here to register
 * for events of interest and write a callback that processes those events.
 *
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
 * $Id: wlc_customer_event_handler.c 880645 2026-10-15 08:50:19Z $
 */
#include <wlc_cfg.h>

#ifdef WL_CUST_EVENT_HNDLR
#ifndef WL_EVENT_SERVICE
	#error "WL_EVENT_SERVICE must be defined when WL_CUST_EVENT_HNDLR is defined"
#endif

#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmendian.h>
#include <bcmutils.h>
#include <siutils.h>
#include <wlioctl.h>
#include <d11.h>
#include <wlc_rate.h>
#include <wlc_pub.h>
#include <wlc_key.h>
#include <wlc_bsscfg.h>
#include <wlc.h>
#include <wlc_alloc.h>
#include <wlc_scb.h>
#include <wlc_tpc.h>
#include <wlc_csa.h>
#include <wlc_customer_event_handler.h>

/* IOVar table */
/* No ordering is imposed */
enum {
	IOV_EXTERN_CUST_EVENT,
	IOV_LAST
};

static const bcm_iovar_t wlc_cust_event_hndlr_iovars[] = {
	{"extern_cust_events", IOV_EXTERN_CUST_EVENT, (0), 0, IOVT_INT32, 0},
	{NULL, 0, 0, 0, 0, 0}
};

/* This context maintains the list of events for which this module is
 * currently registered.
 */
struct m_cust_event_hndlr_context_info {
	wlc_info_t    *wlc;

	/* Bit mask of events for which we are currently registered. Indexed by
	 * WLC_E_ macros in bcm_event.h.
	 */
	uint8   event_bmp[WLC_EVENT_MASK_LEN];
};

/* Parse the iovar to enable or disable registration for a specific event. The iovar takes
 * a single 32-bit integer. If the value is -1, all event hooks are cleared.
 * If the upper 16 bits of this integer is non-zero, the event hook is enabled.
 * If the upper 16 bits is 0, the event hook is disabled.
 * The lower 16 bits indicates which event is to be enabled or disabled.
 * This interface is for testing and illustrative purposes only. The assumption is that
 * customers will use this module as a template to build other modules that register for
 * and react to events.
 */
static int
wlc_cust_event_hndlr_doiovar(void *ctx, uint32 actionid, void *params, uint params_len,
	void *arg, int arg_len, int val_size, struct wlc_if *wlcif)
{
	wlc_info_t *wlc;
	int32 *ret_int_ptr;
	int32 int_val1 = 0;
	int32 int_val2 = 0;
	struct m_cust_event_hndlr_context_info *m_ctx =
		(struct m_cust_event_hndlr_context_info*) ctx;

	int err = BCME_OK;
	wlc = m_ctx->wlc;
	ret_int_ptr = (int32 *)arg;

	if (params_len >= (int)sizeof(int_val1))
		bcopy(params, &int_val1, sizeof(int_val1));
	int_val2 = int_val1;

	*ret_int_ptr = FALSE;

	/* Do the actual parameter implementation */
	switch (actionid)
	{
		case IOV_SVAL(IOV_EXTERN_CUST_EVENT):
		/* -1 indicates caller is clearing registration for all events */
		if (int_val1 == -1)
		{
			WL_INFORM(("Deregistering for all events.\n"));
			bzero(m_ctx->event_bmp, WLC_EVENT_MASK_LEN);
		}
		else
		{
			int_val2 = (int_val1 >> 16);
			int_val1 &= 0xFFFF;

			if (int_val1 >= WLC_E_LAST)
			{
				WL_ERROR(("wl%d: %s: event index %d out of range (max %d)\n",
					wlc->pub->unit, __FUNCTION__, int_val1, WLC_E_LAST - 1));
				err = BCME_RANGE;
				break;
			}

			if (int_val2)
			{
				/* Add new event to event mask */
				setbit(m_ctx->event_bmp, int_val1);
				WL_INFORM(("Registering for event %s (%03d)\n",
					bcmevent_get_name(int_val1), int_val1));
			}
			else
			{
				/* Remove event from event mask */
				clrbit(m_ctx->event_bmp, int_val1);
				WL_INFORM(("Deregistering for event %s (%03d)\n",
					bcmevent_get_name(int_val1), int_val1));
			}
		}

		/* Update registration for list of events we are interested in. If event_bmp is
		 * empty, our callback is deregistered.
		 */
		wlc_event_register(wlc, wlc_cust_event_hndlr_callback, m_ctx->event_bmp);

		break;

		/* Get is not supported. Event mask is ~14 bytes. Cannot be returned in
		 * a 4-byte integer.
		 */

		default:
			err = BCME_UNSUPPORTED;
			break;
	}

	if (err != BCME_OK)
		WL_ERROR(("wl%d: %s: err %d!\n", wlc->pub->unit, __FUNCTION__, err));
	return err;

}

/* Callback function we register with the event service. This callback gets invoked
 * whenever an event we have registered for occurs. This example callback simply prints
 * a debug trace statement when a registered event occurs.
 */
void
wlc_cust_event_hndlr_callback(wlc_info_t *wlc, wlc_event_t *event)
{
	char buf[20];

	buf[0] = '\0';

	switch (event->event.event_type)
	{
		case WLC_E_FRAME_FIRST_RX:
		case WLC_E_ASSOC_IND:
		case WLC_E_REASSOC_IND:
		case WLC_E_DISASSOC_IND:
		case WLC_E_BCN_STUCK:
			if (event->addr)
				bcm_ether_ntoa(event->addr, buf);
			break;
	}

	/* using WL_PRINT to make feature verification is convinient */
	WL_PRINT(("wl%d, %s: Processed event %s (%03d) with reason %d. addr = %s\n",
		wlc->pub->unit, __FUNCTION__, bcmevent_get_name(event->event.event_type),
		event->event.event_type, event->event.reason, buf));
}

extern_cust_event_module_context *
BCMATTACHFN(wlc_cust_event_hndlr_module_attach)(wlc_info_t *wlc)
{
	struct m_cust_event_hndlr_context_info *m_ctx;

	if (!wlc)
	{
		WL_ERROR(("%s: wlc NULL!\n", __FUNCTION__));
		return NULL;
	}

	if ((m_ctx = MALLOCZ(wlc->osh, sizeof(struct m_cust_event_hndlr_context_info))) == NULL) {
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		goto fail;
	}
	m_ctx->wlc = wlc;

	/* keep the module registration the last other add module unregistration
	 * in the error handling code below...
	 */
	if (wlc_module_register(wlc->pub, wlc_cust_event_hndlr_iovars,
		"extern_cust_event_module", m_ctx, (wlc_iov_disp_fn_t)
		wlc_cust_event_hndlr_doiovar, NULL, NULL, NULL) != BCME_OK)
	{
		WL_ERROR(("wl%d: %s: wlc_module_register() failed\n",
			wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

	/* Register for certain events at initialization time. */
	bzero(m_ctx->event_bmp, WLC_EVENT_MASK_LEN);
	/* Not registering for any events by default, but code left here as
	 * an example of how to do it.
	 */

	return m_ctx;

	/* error handling */
fail:
	if (m_ctx != NULL)
		MFREE(wlc->osh, m_ctx, sizeof(struct m_cust_event_hndlr_context_info));
	WL_ERROR(("wl%d: %s: attach failed!\n",
		wlc->pub->unit, __FUNCTION__));
	return NULL;
}

void
BCMATTACHFN(wlc_cust_event_hndlr_module_detach)(extern_cust_event_module_context *_m_ctx)
{
	wlc_info_t *wlc;
	struct m_cust_event_hndlr_context_info *m_ctx =
		(struct m_cust_event_hndlr_context_info *)_m_ctx;

	if (!m_ctx)
		return;

	wlc = m_ctx->wlc;
	wlc_module_unregister(wlc->pub, "extern_cust_event_module", m_ctx);

	MFREE(wlc->osh, m_ctx, sizeof(struct m_cust_event_hndlr_context_info));
}

#endif /* WL_CUST_EVENT_HNDLR */
