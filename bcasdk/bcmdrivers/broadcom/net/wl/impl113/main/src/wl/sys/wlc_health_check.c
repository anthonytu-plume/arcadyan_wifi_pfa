/*
 * Health check module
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
 * $Id: wlc_health_check.c 877811 2026-08-23 21:37:16Z $
 *
 */

#ifdef HEALTH_CHECK
#include <osl.h>
#include <siutils.h>
#include <bcmutils.h>
#include <wlioctl.h>
#include <bcmwifi_channels.h>
#include <wlc.h>
#include <wlc_bsscfg.h>
#include <wlc_hw.h>
#include <wlc_hw_priv.h>
#if defined(DONGLEBUILD)
#include <hnd_event.h>
#endif /* DONGLEBUILD */
#include <wlioctl.h>
#include <wlc_event_utils.h>
#include "wlc_health_check.h"
#define HEALTH_CHECK_XTLV_HEADER_SIZE	4
#define HEALTH_CHECK_TOP_LEVEL_ENTITY_XTLV_HEADER_SIZE	4
#define	HC_ALIGN(ad, al)	(((ad) + ((al) - 1)) & ~((al) - 1))

/* client health check struct */
struct health_check_client_info {
	wlc_info_t *wlc;
	struct  health_check_client_info *next;
	health_check_event_mask_fn      evt_fn;
	health_check_fn fn; /* hc client call back pointer */
	void    *context;
	uint8   *buffer;	/* buffer for information */
	uint16  buf_length; /* Length of the buffer. */
	uint16  max_length; /* Buffer len + hdrs + fillers/pad */
	uint16  module_id;	/* any unique  module specific id */
};

/* health check module struct */
struct health_check_info {
	wlc_info_t			*wlc;		/* pointer to wlc */
	health_check_client_info_t *client_health_check; /* list of registered clients info */
};

static watchdog_result_t wlc_hchk_watchdog(void* hdl);
static void wlc_hchk_execute_all_clients(health_check_info_t *hc);
static int wlc_hchk_module_unregister_all_clients(osl_t *osh,
	health_check_client_info_t *client_info);

/* health check attach function
 * allocate memory for health_check_info.
 * register health check watchdog function.
 */
health_check_info_t *
BCMATTACHFN(wlc_hchk_attach)(void* ctx)
{
	wlc_info_t *wlc = (wlc_info_t*) ctx;
	health_check_info_t *hc = NULL;
	int err;

	hc = (health_check_info_t*)MALLOCZ(wlc->osh, sizeof(health_check_info_t));
	if (hc == NULL)
	{
		WL_ERROR(("Health Check attach failed\n"));
		return NULL;
	}

	hc->wlc = wlc;
	hc->client_health_check = NULL;

	err = wlc_module_register(wlc->pub, NULL, "wlc_hchk", hc, NULL, NULL, NULL, NULL);
	if (err != BCME_OK) {
		WL_ERROR(("Health check watchdog fail\n"));
		return NULL;
	}
	wlc_watchdog_add(wlc, wlc_hchk_watchdog, hc);
	return hc;
}

/* Health check detach
 */
void
BCMATTACHFN(wlc_hchk_detach)(health_check_info_t *hc)
{
	wlc_info_t *wlc = hc->wlc;

	/* dregister  clients  */
	wlc_hchk_module_unregister_all_clients(wlc->osh, hc->client_health_check);
	wlc_module_unregister(wlc->pub, "wlc_hchk", hc);
	MFREE(hc->wlc->osh, hc, sizeof(health_check_info_t));
}

/* Registers clients to the health check module.
 * This is a public function and should be called by any
 * module/client whosoever wants to register itself for health check service.
 */
health_check_client_info_t*
wlc_hchk_module_register(void* ctx, health_check_fn fn,
	health_check_event_mask_fn evt_fn, void* context, int module_id, uint16 buffer_size)
{
	wlc_info_t *wlc = (wlc_info_t*) ctx;
	health_check_client_info_t *client_info;
	health_check_info_t* desc;
	uint16 local_buf_size = 0;

	desc = wlc->hc;

	ASSERT(fn != NULL);
	ASSERT(desc != NULL);
	/* Add the header and make buf size word align */
	local_buf_size = ROUNDUP(buffer_size + HEALTH_CHECK_XTLV_HEADER_SIZE +
		HEALTH_CHECK_TOP_LEVEL_ENTITY_XTLV_HEADER_SIZE + sizeof(uint32),
		sizeof(uintptr));

	if (local_buf_size > WL_HEALTH_CHECK_MODULE_BUF_MAXSIZE) {
		WL_ERROR(("%s: Client's requested buffer size(%d) is too big", __FUNCTION__,
			local_buf_size));
		return NULL;
	}
	client_info = (health_check_client_info_t*)MALLOCZ(wlc->osh,
		sizeof(health_check_client_info_t));

	if (client_info == NULL) {
		WL_ERROR(("%s: Out of memory on buffer "
			"for creating client info for entity: %d\n", __FUNCTION__, module_id));
		return NULL;
	}
	client_info->buffer = (uint8*)MALLOCZ(wlc->osh, local_buf_size);
	if (client_info->buffer == NULL) {
		WL_ERROR(("Health check init: Out of memory on buffer "
			"Out of memory on buffer allocation for top level SW entity: %d\n",
			client_info->module_id));
		MFREE(wlc->osh, client_info, sizeof(health_check_client_info_t));
		return NULL;
	}
	client_info->max_length = local_buf_size;
	client_info->buf_length = buffer_size;

	client_info->fn = fn;
	client_info->evt_fn = evt_fn;
	client_info->context = context;
	client_info->module_id = module_id;
	client_info->next = desc->client_health_check;
	client_info->wlc = ctx;
	desc->client_health_check = client_info;

	return client_info;
}

/* health check client dregistration
 *
 */
int
wlc_hchk_module_unregister_all_clients(osl_t *osh, health_check_client_info_t *client_info)
{
	health_check_client_info_t *client_info_next = NULL;

	while (client_info) {
		client_info_next = client_info->next;
		if (client_info->buffer) {

			MFREE(osh, client_info->buffer, client_info->max_length);
		}
		MFREE(osh, client_info, sizeof(health_check_client_info_t));
		client_info = client_info_next;
	}
	return BCME_OK;
}

/* Free an already registered client */
int
wlc_hchk_module_unregister(void *ctx, health_check_client_info_t *client)
{
	wlc_info_t *wlc = (wlc_info_t*) ctx;
	health_check_info_t *desc;
	health_check_client_info_t *head;
	int rc;

	ASSERT(wlc);

	desc = wlc->hc;
	head = desc->client_health_check;

	if ((!client) || (!head)) {
		return BCME_ERROR;
	}

	if (head == client) {
		desc->client_health_check = client->next;
		MFREE(wlc->osh, client->buffer, client->max_length);
		MFREE(wlc->osh, client, sizeof(health_check_client_info_t));
		return BCME_OK;
	}
	else {
		while (head->next) {
			if (head->next == client) {
				head->next = client->next;
				MFREE(wlc->osh, client->buffer, client->max_length);
				MFREE(wlc->osh, client, sizeof(health_check_client_info_t));
				return BCME_OK;
			}
			head = head->next;
		}
		rc = BCME_NOTFOUND;
	}
	return rc;
}

/* Description:
 * This routine will be invoked from  wlc_watchdog() peoridically.
 * It will call the registered client's call back one after another.
 */
static watchdog_result_t
wlc_hchk_watchdog(void* hdl)
{
	health_check_info_t *hc = (health_check_info_t*)hdl;

	ASSERT(hc != NULL);

	if (hc->client_health_check) {
		wlc_hchk_execute_all_clients(hc);
	}

	return WATCHDOG_RESULT_OK;
}

/* Call the registered health check fn for clients */
static void
wlc_hchk_execute_all_clients(health_check_info_t *hc)
{
	health_check_client_info_t *head;
	head = hc->client_health_check;
	while (head) {
		wlc_hchk_execute(head);
		head = head->next;
		}
}

/* Tx Health check status to string format
 * Health check status codes
 */
static char *wlc_hchk_status2str(int hc_status)
{
	switch (hc_status & HEALTH_CHECK_STATUS_MASK_FAIL)
	{
		case WL_HEALTH_CHECK_STATUS_OK:
			return "HC_OK";
		case WL_HEALTH_CHECK_STATUS_WARN:
			return "HC_WARN";
		case WL_HEALTH_CHECK_STATUS_ERROR:
			return "HC_ERROR";
		case WL_HEALTH_CHECK_STATUS_TRAP:
			return "HC_TRAP";
		case WL_HEALTH_CHECK_STATUS_NOEVENT:
			return "HC_NONE";
		default:
			return "UNDEFINED";
	}
}

/* Tx Health check module id's.
 * Used in enum to string conversion
 */
static const char *wlc_hchk_reason_strings[WL_HC_DD_MAX] =
	{ HC_MODULE_NAME_ARRAY_INITIALIZER };

static uint16
wlc_hc_prefill_hc_hdrs(uint8 *buff_start, uint8 *evdata,
		int16 datalen, int health_status, uint8 unit,
		uint16 module_id)
{
	uint16 totlen = 0;
	uint16 type;
	uint16 sw_entity;

	if (health_status & WL_HEALTH_CHECK_STATUS_ERROR)
		type = ALERT_IND_TAG_HEALTH_CHECK_ERR;
	else if (health_status & WL_HEALTH_CHECK_STATUS_TRAP)
		type = ALERT_IND_TAG_HEALTH_CHECK_ERR;

	if (datalen > 0) {
		/* Send boundry aligned datalen, scope left during alloc */
		datalen = ROUNDUP(datalen, sizeof(uint32));

		/* modify the buf_ptr (the unaligned location where to write next)
		* only when bytes were written. This is to make sure that buf
		* does not overrun allocated buffer space
		*/
		evdata += datalen;
	}

	/* Doing this way because in future there could be a user supplied buffer that is
	 * not aligned to a word boundary.
	 */

	/* Fill XTLV header for health check and top level module. */
	totlen = evdata - buff_start - HEALTH_CHECK_XTLV_HEADER_SIZE;

	/* Put health check type.
	 * type size = uint16
	 */
	type = ALERT_IND_TAG_HEALTH_CHECK_ERR;

	evdata = buff_start;
	memcpy(evdata, &type, sizeof(type));

	/* Followed by length
	 * len size = uint16
	 */
	evdata += sizeof(type);
	memcpy(evdata, &totlen, sizeof(totlen));

	/* The value portion of health check TLV contains sub TLV.
	 * Set the type as top_level_sw_entity_type.
	 * sw_entity size = uint16
	 */
	evdata += sizeof(totlen);
	sw_entity = (uint16)module_id;
	/* Fill the higher 8 bits with unit info, if client has updated any */
	sw_entity |= (unit << 8);

	memcpy(evdata, &sw_entity, sizeof(sw_entity));

	/* Set the length of data in this top level module's TLV. */
	evdata += sizeof(sw_entity);
	totlen -= HEALTH_CHECK_TOP_LEVEL_ENTITY_XTLV_HEADER_SIZE;
	memcpy(evdata, &totlen, sizeof(totlen));

	/* Update the len to the total size of the event buffer */
	totlen += HEALTH_CHECK_XTLV_HEADER_SIZE +
		HEALTH_CHECK_TOP_LEVEL_ENTITY_XTLV_HEADER_SIZE;

	return totlen;

}

/* Send a pre notification of the error scenation.
 * It can be used to send eg CEVENT with partial hc report.
 */
int
wlc_hchk_send_pre_notif(health_check_client_info_t *client_hc_info,
	int health_status, uint8 *evdata, int16 datalen, uint8 unit,
	struct ether_addr *ea)
{
	uint16 ev_buf_size = 0;
	uint8 *evbuff;
	uint8 *evdata_l; /* local copy of ev data */
	wlc_info_t *wlc;
	uint16 len = 0;

	BCM_REFERENCE(len);
	wlc = client_hc_info->wlc;
	/* Add the header and make buf size word align */
	ev_buf_size = ROUNDUP(datalen + HEALTH_CHECK_XTLV_HEADER_SIZE +
		HEALTH_CHECK_TOP_LEVEL_ENTITY_XTLV_HEADER_SIZE + sizeof(uint32),
		sizeof(uintptr));

	if (ev_buf_size > WL_HEALTH_CHECK_MODULE_BUF_MAXSIZE) {
		WL_ERROR(("%s: Client's requested buffer size(%d) is too big", __FUNCTION__,
			ev_buf_size));
		return BCME_ERROR;
	}
	evbuff = (uint8*)MALLOCZ(wlc->osh, ev_buf_size);
	if (evbuff == NULL) {
		WL_ERROR(("wl%d:%s, Out of memory on buffer\n",
			wlc->pub->unit, __FUNCTION__));
		return BCME_ERROR;
	}

	evdata_l = evbuff +
			(HEALTH_CHECK_XTLV_HEADER_SIZE +
			HEALTH_CHECK_TOP_LEVEL_ENTITY_XTLV_HEADER_SIZE);
	memcpy(evdata_l, evdata, datalen);
	/* Fill the hc event header */
	len = wlc_hc_prefill_hc_hdrs(evbuff, evdata_l,
		datalen, health_status, unit,
		(uint16)client_hc_info->module_id);

	/* Send Cevent with the debug buffer, helpful for logging in release builds */
	wlc_send_cevent(wlc, wlc->primary_bsscfg, ea,
			health_status, 0, 0, evbuff,
			len,
			CEVENT_D2C_MT_HC, CEVENT_FRAME_DIR_TX);

	if (evbuff) {
		MFREE(wlc->osh, evbuff, ev_buf_size);
	}
	return BCME_OK;
}

/* This can be called from timer too! Pass in a list of client to run health check on.
 * No need to pass num_modules ideally. The list of modules could be NULL terminated.
 */
int
wlc_hchk_execute(health_check_client_info_t *client_hc_info)
{
	wlc_info_t *wlc;
#if defined(DONGLEBUILD)
	int rc = BCME_OK;
#endif /* DONGLEBUILD */
	uint16 len = 0;
	int health_status = WL_HEALTH_CHECK_STATUS_OK;
	int16 bytes_written = 0;
	uint8 *buf_ptr;
	uint8 unit = 0xFF;

	ASSERT(client_hc_info->buffer);
	wlc = client_hc_info->wlc;

	/* Make an offset of 8 bytes into the buffer.
	 * 'buf_ptr' is where all registered clients will put their XTLV payload
	 * First populate the payload on Health check and then fill XTLV header
	 * later
	 */
	buf_ptr = client_hc_info->buffer +
		(HEALTH_CHECK_XTLV_HEADER_SIZE +
			HEALTH_CHECK_TOP_LEVEL_ENTITY_XTLV_HEADER_SIZE);

	/* Call all registered clients and store their health check status.
	 * If remaining_len changes, this mean at least one client put its
	 * stuff in the buffer.
	 * So send it.
	 */
	ASSERT(client_hc_info->fn);

	/* If a hc problem is detected by a module, it must populate its TLV
	 * If there is no space left in the buffer, it can skip populating
	 * its data. It must populate appropriate status bits.
	 */
	bytes_written = 0;

	health_status = client_hc_info->fn(buf_ptr,
		client_hc_info->buf_length,
		client_hc_info->context,
		&bytes_written, &unit);

	if (health_status != WL_HEALTH_CHECK_STATUS_OK) {
		WL_PRINT(("wl%d: Health check Failed: HC module: %s(%d), Status: %s, "
			"health check client info addr: 0x%p, "
			"Debug buffer: %d Bytes\n", unit,
			wlc_hchk_reason_strings[client_hc_info->module_id],
			client_hc_info->module_id, wlc_hchk_status2str(health_status),
			client_hc_info, bytes_written));
	}
	if (bytes_written > client_hc_info->buf_length) {
		WL_PRINT(("HC Client:%s(%d) has over run memory by %d bytes\n",
			wlc_hchk_reason_strings[client_hc_info->module_id],
			client_hc_info->module_id,
			bytes_written - client_hc_info->buf_length));

		ASSERT(0);
		return BCME_OK;
	}
	if ((health_status & WL_HEALTH_CHECK_STATUS_NOEVENT) ||
		((health_status == WL_HEALTH_CHECK_STATUS_OK))) {
		return BCME_OK;
	}

	/* Fill header on trap or error */
	len = wlc_hc_prefill_hc_hdrs(client_hc_info->buffer, buf_ptr,
		bytes_written, health_status, unit,
		(uint16)client_hc_info->module_id);

	if (health_status & WL_HEALTH_CHECK_STATUS_ERROR) {

#if defined(DONGLEBUILD)
		/* Send the SOCRAM dump indication event */
		rc = hnd_send_dngl_event(DNGL_E_SOCRAM_IND, client_hc_info->buffer,
				(uint32)len);
		if (rc != BCME_OK) {
			WL_ERROR(("SocRAM dump indication error. module: %d\n",
				client_hc_info->module_id));
		}
#else
		wlc_mac_event((wlc_info_t *)wlc, WLC_E_HEALTH_CHECK,
				NULL, 0, 0, 0, client_hc_info->buffer,
				(uint32)len);
#endif /* DONGLEBUILD */
	}

	if (!(health_status & HEALTH_CHECK_STATUS_NO_NOTIF)) {
		/* Send Cevent with the debug buffer, helpful for logging in release builds */
		wlc_send_cevent(wlc, wlc->primary_bsscfg, &(wlc->primary_bsscfg->BSSID),
				health_status, 0, 0, client_hc_info->buffer,
				(uint32)len,
				CEVENT_D2C_MT_HC, CEVENT_FRAME_DIR_TX);
	}

	/* Special handling of TRAP. As of now, just send the debug info to host.
	 * OSL_SYS_HALT leads to assert, and need to see if all debug dumps can be taken
	 * when done is in this state. TBD, if needed.
	 */
	if ((health_status & WL_HEALTH_CHECK_STATUS_TRAP) ||
			REINIT_FORCED(wlc, TX_STALL)) {

		/* Assert for debug builds to get full debug dumps */
		ASSERT(0);

		/* For release build, just reinit */
		wlc->hw->need_reinit = WL_REINIT_TX_STALL;
		wlc_fatal_error(wlc);   /* big hammer */
	}
	/* Initialize the hc report for next update */
	bzero(client_hc_info->buffer, len);

	return health_status;
}

int
wlc_hchk_event_mask_update(void *ctx, int module_id, bool get, uint32 *evt_bits)
{
	wlc_info_t *wlc = (wlc_info_t *)ctx;
	health_check_info_t *desc;
	health_check_client_info_t *head;

	if (!wlc) {
		return BCME_ERROR;
	}
	desc = wlc->hc;
	if (desc == NULL || desc->client_health_check == NULL) {
		return BCME_UNSUPPORTED;
	}
	head = desc->client_health_check;

	while (head) {
		if (head->module_id == module_id)
			return head->evt_fn(head->context, get, evt_bits);
		else
			head = head->next;
	}
	return BCME_NOTFOUND;
}
#endif /* HEALTH_CHECK */
