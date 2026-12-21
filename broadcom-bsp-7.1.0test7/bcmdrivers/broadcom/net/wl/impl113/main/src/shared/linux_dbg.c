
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

/* initialize control_logtrace to disabled */
uint8 control_logtrace[OSL_DEV_TO_IFID_INVALID] = {DISABLE_CONTROL_LOGTRACE, };

typedef struct dbg_dump_ring_list_entry {
	uint32	ring_id;
	bool use_def_dbg;
	char *ext_name;
} dbg_dump_ring_list_entry_t;

static dbg_dump_ring_list_entry_t dbg_dump_ring_list[] = {
	{EVENT_LOG_STR_RING_ID, TRUE, "txt"},
	{EVENT_LOG_BIN_RING_ID, FALSE, "bin"},
};

static void dbg_work_resize_procfs(struct work_struct * work);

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

	INIT_WORK(&dbg->dbg_work, dbg_work_resize_procfs);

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

int
dbg_process_el_event(eldbg_cmn_t *dbg, eldbg_cmn_t *def_dbg, void *event_msg, bool isnic)
{
	int ret = BCME_OK;
	el_posting_event_t *el_event = (el_posting_event_t *)event_msg;

	if ((dbg == NULL) || (el_event == NULL)) {
		DBG_ERROR(("%s : invalid NULL pointer dbg %p, el_event %p\n",
			__FUNCTION__, dbg, el_event));
		return BCME_ERROR;
	}

	DBG_INFO(("%s: el_event isnic %d, ver %d, type %d, reason %d, %d\n", __FUNCTION__, isnic,
		el_event->version, el_event->event_type, el_event->data, el_event->action));

	if ((el_event->event_type == EL_POSTING_EVENT_TAF_LOG_DUMP_TRIGGER) && isnic) {
		/* NIC: move TAF logs from TAF ring to unified string proc fs */
		eldbg_move_ring_data(&dbg->dbg_rings[EVENT_LOG_TAF_LOG_RING_ID],
			&def_dbg->dbg_rings[EVENT_LOG_STR_RING_ID],
			NULL, 0, el_event->action);
		/* print host console log to indicate TAF LOG DUMP TRIGGER */
		DBG_ERROR(("\n========== wl%d: TAF TRACE DUMP DONE via EVENT LOG (HOST)"
			"  =========\n\n", dbg->unit));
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
		case EVENT_LOG_SET_STR_LOG_LVL_2:
		case EVENT_LOG_SET_TAF_LOGGING:
		case EVENT_LOG_SET_DBG_STR_LOG_LVL_2:
			ring_id = EVENT_LOG_STR_RING_ID;
			break;
		default:
			ring_id = DEBUG_RING_ID_INVALID;
			break;
	}

	return ring_id;
}

void
dbg_dump_event_log(eldbg_cmn_t *dbg, uint16 signature)
{
	int idx;
	static int write_dump_cnt = 0;

	if (!signature) {
		signature = write_dump_cnt++;
	};

	/* create dump file per ring */
	for (idx = 0; idx < ARRAYSIZE(dbg_dump_ring_list); idx++) {
		eldbg_ring_cmn_t *ring_cmn;
		eldbg_cmn_t *cur_dbg;

		if (dbg_dump_ring_list[idx].use_def_dbg) {
			/* NIC only has one proc fs for str log regarldess of multiple chipsets */
			cur_dbg = EVENT_LOG_GET_DBG_ELTOP_DEF(dbg);
		} else {
			cur_dbg = dbg;
		}
		ring_cmn = &cur_dbg->dbg_rings[dbg_dump_ring_list[idx].ring_id];
		DBG_INFO(("%s: dbg unit %d, ring uint %d, ring_id %d\n", __FUNCTION__,
			dbg->unit, ring_cmn->unit, dbg_dump_ring_list[idx].ring_id));
		eldbg_create_dump_from_ring(ring_cmn, dbg_dump_ring_list[idx].ext_name,
			dbg->unit, signature);
	}
}

uint32
dbg_get_ring_size_from_ring_id(eldbg_cmn_t *dbg, int ring_id)
{
	eldbg_ring_cmn_t *ring = NULL;
	uint32 ring_sz;

	if ((dbg == NULL) || ((ring_id >= DEBUG_RING_ID_MAX) ||
		(ring_id < DEBUG_RING_ID_INVALID))) {
		DBG_ERROR(("%s: dbg %p, ring_id %d is invalid\n", __FUNCTION__, dbg, ring_id));
		return 0;
	}

	if ((ring = &dbg->dbg_rings[ring_id]) == NULL) {
		DBG_ERROR(("%s: invalid ring %p\n", __FUNCTION__, ring));
		return 0;
	}

	ring_sz = ring->ring_size;

	return (ring_sz / 1024);
}

static void
dbg_work_resize_procfs(struct work_struct * work)
{
	eldbg_cmn_t *dbg = container_of(work, eldbg_cmn_t, dbg_work);
	void *buf = NULL;

	if ((dbg == NULL) || (dbg->osh == NULL) || (dbg->dbg_resize_ring == NULL)) {
		DBG_ERROR(("%s: invalid pointer\n", __FUNCTION__));
		return;
	}

	if ((buf = VMALLOCZ(dbg->osh, dbg->dbg_resize_ring_sz)) == NULL) {
		DBG_ERROR(("%s: malloc failure size %d, ring %p\n", __FUNCTION__,
			dbg->dbg_resize_ring_sz, dbg->dbg_resize_ring));
		return;
	}

	eldbg_ring_replace_newbuf(dbg->dbg_resize_ring, dbg->osh, buf, dbg->dbg_resize_ring_sz);
}

int
dbg_ring_resize_buf_from_ring_id(eldbg_cmn_t *dbg, int ring_id, uint32 len)
{
	eldbg_ring_cmn_t *ring = NULL;
	uint32 ring_sz;

	if ((dbg == NULL) || ((ring_id >= DEBUG_RING_ID_MAX) ||
		(ring_id < DEBUG_RING_ID_INVALID))) {
		DBG_ERROR(("%s: dbg %p, ring_id %d is invalid\n", __FUNCTION__, dbg, ring_id));
		return BCME_ERROR;
	}

	if ((ring = &dbg->dbg_rings[ring_id]) == NULL) {
		DBG_ERROR(("%s: invalid ring %p\n", __FUNCTION__, ring));
		return BCME_ERROR;
	}

	/* the unit of len is 1 KB */
	ring_sz = (len * 1024);
	if (ring_sz == ring->ring_size) {
		/* if ring size is same, do nothing */
		return BCME_OK;
	}

	dbg->dbg_resize_ring = ring;
	dbg->dbg_resize_ring_sz = ring_sz;

	schedule_work(&dbg->dbg_work);

	return BCME_OK;
}

int
dbg_ring_resize_procfs_buf_from_ring_id(eldbg_cmn_t *dbg, int ring_id, uint32 len)
{
	eldbg_ring_cmn_t *ring = NULL;
	int ret = BCME_OK;
	uint32 cur_len, new_len;

	if ((dbg == NULL) || ((ring_id >= DEBUG_RING_ID_MAX) ||
		(ring_id < DEBUG_RING_ID_INVALID))) {
		DBG_ERROR(("%s: dbg %p, ring_id %d is invalid\n", __FUNCTION__, dbg, ring_id));
		return BCME_ERROR;
	}

	if ((ring = &dbg->dbg_rings[ring_id]) == NULL) {
		DBG_ERROR(("%s: invalid ring %p\n", __FUNCTION__, ring));
		return BCME_ERROR;
	}

	if (ring->procfs_name[0] == 0) {
		DBG_ERROR(("%s: invalid ring %p\n", __FUNCTION__, ring));
		return BCME_ERROR;
	}

	if ((len != 0) && ((len < (EVENT_LOG_STR_RING_SIZE / 1024)) ||
		(len > (((EVENT_LOG_STR_RING_SIZE * 8) / 1024) * 1024)))) {
		DBG_ERROR(("%s failed to resize buf size range (0: reset, 1 MB ~ %d MB)\n",
			__FUNCTION__, (((EVENT_LOG_STR_RING_SIZE * 8) / 1024))));
		return BCME_BADARG;
	}

	if (len == 0) {
		/* set to default size */
		len = EVENT_LOG_STR_RING_SIZE / 1024;
	}
	cur_len = ((ring->ring_size / 1024) < 1024) ? (ring->ring_size / 1024) :
		(ring->ring_size / 1024 / 1024);
	new_len = (len < 1024) ? len : (len / 1024);
	DBG_ERROR(("%s: resize ring %s from %d %s to %d %s\n", __FUNCTION__,
		ring->procfs_name, cur_len, ((ring->ring_size / 1024) < 1024) ? "KB" : "MB",
		new_len, (len < 1024) ? "KB" : "MB"));

	ret = dbg_ring_resize_buf_from_ring_id(dbg, ring_id, len);

	return ret;
}
