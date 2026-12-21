
/*
 * Debuggability support for DHD & NIC
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Dual:>>
 *
 * $Id$
 */

#include <linux_dbg.h>
#include <bcmstdlib_s.h>
#include <event_log.h>

eldbg_cmn_t *
dbg_module_attach(void *hdl, void *osh, uint unit, bool isnic,
	dbg_el_block_parser_fn_t paser_fn)
{
	eldbg_cmn_t *dbg = NULL;

	if (hdl == NULL) {
		ASSERT(hdl);
		return NULL;
	}

	if (osh == NULL) {
		ASSERT(osh);
		return NULL;
	}

	dbg = VMALLOCZ(osh, sizeof(eldbg_cmn_t));
	if (!dbg) {
		DBG_ERROR(("%s:%d: VMALLOC failed for dbg, size %d\n",
			__FUNCTION__, __LINE__, (uint32)sizeof(eldbg_cmn_t)));
		return NULL;
	}

	dbg->osh = osh;
	dbg->unit = unit;

	if (eldbg_ring_attach(dbg, isnic) != BCME_OK) {
		VMFREE(osh, dbg, sizeof(eldbg_cmn_t));
		return NULL;
	}

	(void)eldbg_ring_proc_create(dbg, unit, isnic);

	/* attach event log */
	if ((EVENT_LOG_ATTACH(dbg)) != BCME_OK) {
		goto error;
	}

	/* register parser function. it is called when reading proc fs */
	dbg->func_parser = paser_fn;

	return dbg;
error:
	dbg_module_detach(dbg, isnic);

	return NULL;
}

void
dbg_module_detach(eldbg_cmn_t *dbg, bool isnic)
{
	osl_t* osh = NULL;

	if (!dbg) {
		ASSERT(dbg);
		return;
	}

	osh = dbg->osh;

	if (!osh) {
		ASSERT(osh);
		return;
	}

	dbg->func_parser = NULL;

	EVENT_LOG_DETACH(dbg);

	eldbg_ring_proc_destroy(dbg, dbg->unit, isnic);
	eldbg_ring_detach(dbg);

	VMFREE(osh, dbg, sizeof(eldbg_cmn_t));
}

int
dbg_push_to_ring(eldbg_cmn_t *dbg, int ring_id, eldbg_ring_entry_t *hdr, void *data)
{
	int ret = BCME_OK;

	if (dbg == NULL) {
		ASSERT(dbg);
		return BCME_BADADDR;
	}

	if (!VALID_RING(ring_id)) {
		DBG_ERROR(("%s : invalid ring_id : %d\n", __FUNCTION__, ring_id));
		return BCME_RANGE;
	}

	ret = eldbg_ring_push(&dbg->dbg_rings[ring_id], hdr, data);
	if (ret != BCME_OK) {
		return ret;
	}

	return ret;
}

eldbg_ring_cmn_t *
dbg_get_ring_from_ring_id(eldbg_cmn_t *dbg, int ring_id)
{

	if (dbg == NULL) {
		DBG_ERROR(("%s : dbg is NULLn", __FUNCTION__));
		return NULL;
	}

	if (!VALID_RING(ring_id)) {
		DBG_ERROR(("%s : invalid ring_id : %d\n", __FUNCTION__, ring_id));
		return NULL;
	}

	return &dbg->dbg_rings[ring_id];
}

int
dbg_get_str_ring_id_from_set_num(int set_num)
{
	int ring_id;

	switch (set_num) {
		case EVENT_LOG_SET_STR_LOG_LVL_0:
		case EVENT_LOG_SET_STR_LOG_LVL_1:
		case EVENT_LOG_SET_DBG_STR_LOG_LVL_0:
		case EVENT_LOG_SET_DBG_STR_LOG_LVL_1:
			ring_id = EVENT_LOG_STR_RING_ID;
			break;
		case EVENT_LOG_SET_STR_LOG_LVL_2:
		case EVENT_LOG_SET_STR_LOG_LVL_3:
		case EVENT_LOG_SET_DBG_STR_LOG_LVL_2:
			ring_id = EVENT_LOG_STR_CHATTY_RING_ID;
			break;
		default:
			ring_id = DEBUG_RING_ID_INVALID;
			break;
	}

	return ring_id;
}
