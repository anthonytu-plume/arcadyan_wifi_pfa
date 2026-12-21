/*
 * DHD and NIC debug ring API and structures - implementation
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
#include <typedefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <bcmstdlib_s.h>
#include <bcmendian.h>
#include <linux_dbg.h>

#define DBG_RING_LOCK_INIT(osh)		osl_spin_lock_init(osh)
#define DBG_RING_LOCK_DEINIT(osh, lock)	osl_spin_lock_deinit(osh, (lock))
#define DBG_RING_LOCK(lock, flags)	((flags) = osl_spin_lock(lock))
#define DBG_RING_UNLOCK(lock, flags)	osl_spin_unlock((lock), flags)

uint32 eldbg_ring_element_size[DEBUG_RING_ID_MAX] = {3, 3, 3, 3, 3, 3, 3, 3, 3, 3};

#define RING_SIZE_NIC_MULTIPLIER	(4u)
#ifndef DUMP_FILENAME_SZ
#define DUMP_FILENAME_SZ		128u
#endif
#define DUMP_BASE_PATH			"/tmp"
#define IFNAME_STR			"wl%d"

int eldbg_ring_create(eldbg_cmn_t *dbg, eldbg_ring_cmn_t *ring, uint16 id, uint8 *name,
		uint32 ring_sz, bool do_alloc_buf, bool pull_inactive);
void eldbg_ring_deinit(osl_t *osh, eldbg_ring_cmn_t *ring);

/* eldbg_ring_attach will be used for dhd also after porting dhd_debug.c */
int
eldbg_ring_attach(eldbg_cmn_t *dbg, bool isnic)
{
	int ret = BCME_OK;
	uint ring_size;
	static bool iscreated = FALSE;

	if (dbg == NULL || dbg->osh == NULL) {
		ASSERT(dbg);
		return BCME_BADARG;
	}

#if defined(EVENT_LOG_ACCESS)

	/* Ring for main string log via event log */
	if (isnic) {
		/* NIC mode need more size to store logs from multiple chipsets */
		ring_size = EVENT_LOG_STR_RING_SIZE * RING_SIZE_NIC_MULTIPLIER;
	} else {
		ring_size = EVENT_LOG_STR_RING_SIZE;
	}

	if (!iscreated) {
		ret = eldbg_ring_create(dbg, &dbg->dbg_rings[EVENT_LOG_STR_RING_ID],
			EVENT_LOG_STR_RING_ID, (uint8 *)EVENT_LOG_STR_RING_NAME,
			ring_size, TRUE, TRUE);

		if (ret != BCME_OK) {
			goto error;
		}
	}

	/* Ring per chipset for TAF log via event log
	 * it is only for NIC and it stores TAF logs until TAF log dump is triggered
	 * the logs will be moved to string proc fs when TAF log dump is triggered
	 */
	if (isnic) {
		/* NIC mode need more size to store logs from multiple chipsets */
		ring_size = EVENT_LOG_TAF_LOG_RING_SIZE * RING_SIZE_NIC_MULTIPLIER;
		ret = eldbg_ring_create(dbg, &dbg->dbg_rings[EVENT_LOG_TAF_LOG_RING_ID],
			EVENT_LOG_TAF_LOG_RING_ID, (uint8 *)EVENT_LOG_TAF_LOG_RING_NAME,
			ring_size, TRUE, TRUE);
		if (ret != BCME_OK) {
			goto error;
		}
	}

	/* Ring per chipset for binary data via event_log_buffer() */
	ret = eldbg_ring_create(dbg, &dbg->dbg_rings[EVENT_LOG_BIN_RING_ID],
		EVENT_LOG_BIN_RING_ID, (uint8 *)EVENT_LOG_BIN_RING_NAME,
		EVENT_LOG_BIN_RING_SIZE, TRUE, TRUE);

	if (ret != BCME_OK) {
		goto error;
	}

	if (isnic) {
		iscreated = TRUE;
	}
#endif /* EVENT_LOG_ACCESS */

	return ret;

error:

	eldbg_ring_detach(dbg);

	return ret;
}

/* eldbg_ring_detach will be used for dhd also after porting dhd_debug.c */
void eldbg_ring_detach(eldbg_cmn_t *dbg)
{
#if defined(EVENT_LOG_ACCESS)
	int ring_id;
	eldbg_ring_cmn_t *ring = NULL;
#endif /* EVENT_LOG_ACCESS */

	if (dbg == NULL || dbg->osh == NULL) {
		ASSERT(dbg);
		return;
	}

#if defined(EVENT_LOG_ACCESS)
	for (ring_id = DEBUG_RING_ID_INVALID + 1; ring_id < DEBUG_RING_ID_MAX; ring_id++) {
		if (VALID_RING(dbg->dbg_rings[ring_id].id)) {
			ring = &dbg->dbg_rings[ring_id];
			eldbg_ring_deinit(dbg->osh, ring);
			if (ring->ring_buf) {
				VMFREE(dbg->osh, ring->ring_buf, ring->ring_size);
				ring->ring_buf = NULL;
			}
			ring->ring_size = 0;
			if (ring->trace_buf) {
				VMFREE(dbg->osh, ring->trace_buf, TRACE_LOG_BUF_MAX_SIZE);
				ring->trace_buf = NULL;
			}
			if (ring->el_ring_parser.parser_buf) {
				VMFREE(dbg->osh, ring->el_ring_parser.parser_buf,
					PARSER_BUF_MAX_SIZE);
				ring->el_ring_parser.parser_buf = NULL;
				ring->el_ring_parser.parser_buflen = 0;
			}
		}
	}
#endif /* EVENT_LOG_ACCESS */

	return;
}

int
eldbg_ring_create(eldbg_cmn_t *dbg, eldbg_ring_cmn_t *ring, uint16 id, uint8 *name,
		uint32 ring_sz, bool do_alloc_buf, bool pull_inactive)
{
	void *buf, *buf1, *buf2;
	osl_t *osh = dbg->osh;

	unsigned long flags = 0;

	if (do_alloc_buf == FALSE) {
		/* for DEBUG_DUMP and MEM_DUMP, buffer can be NULL
		 * since act as delayed allocation or fake rings
		 */
		if (id != DEBUG_DUMP_RING1_ID && id != DEBUG_DUMP_RING2_ID &&
				id != MEM_DUMP_RING_ID) {
			return BCME_NOMEM;
		}
		buf = NULL;
		buf1 = NULL;
		buf2 = NULL;
	} else {
		buf = VMALLOCZ(osh, ring_sz);
		if (!buf) {
			DBG_ERROR(("%s: VMALLOC failed for size %d, name %s\n",
				__FUNCTION__, ring_sz, name));
			return BCME_NOMEM;
		}
		/* alloc temp buf to be used for the size alignment in ring_proc_read */
		buf1 = VMALLOCZ(osh, TRACE_LOG_BUF_MAX_SIZE);
		if (!buf1) {
			/* free prior malloc */
			VMFREE(osh, buf, ring_sz);

			DBG_ERROR(("%s: VMALLOC failed for temp_buf size %d, name %s\n",
				__FUNCTION__, TRACE_LOG_BUF_MAX_SIZE, name));
			return BCME_NOMEM;
		}
		/* alloc buf to be used for parsing encoded logs of one block in ring_proc_read */
		buf2 = VMALLOCZ(osh, PARSER_BUF_MAX_SIZE);
		if (!buf2) {
			/* free prior malloc */
			VMFREE(osh, buf, ring_sz);
			VMFREE(osh, buf1, TRACE_LOG_BUF_MAX_SIZE);
			DBG_ERROR(("%s: VMALLOC failed for temp_buf size %d, name %s\n",
				__FUNCTION__, TRACE_LOG_BUF_MAX_SIZE, name));
			return BCME_NOMEM;
		}
	}

	ring->lock = DBG_RING_LOCK_INIT(osh);

	DBG_RING_LOCK(ring->lock, flags);
	ring->id = id;
	strlcpy((char *)ring->name, (char *)name, sizeof(ring->name));
	ring->procfs_name[0] = 0;
	ring->ring_size = ring_sz;
	ring->wp = ring->rp = 0;
	ring->ring_buf = buf;
	ring->threshold = ELDBG_RING_FLUSH_THRESHOLD(ring);
	ring->state = RING_ACTIVE;
	ring->rem_len = 0;
	ring->sched_pull = TRUE;
	ring->pull_inactive = pull_inactive;
	ring->unit = dbg->unit;
	ring->trace_remained_len = 0;
	ring->trace_offset = 0;
	ring->trace_buf = buf1;
	ring->el_ring_parser.parser_buf = buf2;
	ring->el_ring_parser.parser_pos = 0;
	ring->el_ring_parser.parser_buflen = PARSER_BUF_MAX_SIZE;
	ring->dbg_hdl = (void *)dbg;
	DBG_RING_UNLOCK(ring->lock, flags);

	return BCME_OK;
}

void
eldbg_ring_deinit(osl_t *osh, eldbg_ring_cmn_t *ring)
{
	unsigned long flags = 0;

	DBG_RING_LOCK(ring->lock, flags);
	ring->id = 0;
	ring->name[0] = 0;
	ring->wp = ring->rp = 0;
	bzero(&ring->stat, sizeof(ring->stat));
	ring->threshold = 0;
	ring->state = RING_STOP;
	DBG_RING_UNLOCK(ring->lock, flags);

	DBG_RING_LOCK_DEINIT(osh, ring->lock);
}

void
eldbg_ring_replace_newbuf(eldbg_ring_cmn_t *ring, osl_t *osh, void *buf, uint32 ring_sz)
{
	unsigned long flags = 0;

	DBG_RING_LOCK(ring->lock, flags);

	VMFREE(osh, ring->ring_buf, ring->ring_size);
	ring->ring_buf = buf;
	ring->ring_size = ring_sz;
	ring->wp = ring->rp = 0;
	bzero(&ring->stat, sizeof(ring->stat));
	ring->threshold = ELDBG_RING_FLUSH_THRESHOLD(ring);
	ring->rem_len = 0;
	ring->trace_remained_len = 0;
	ring->trace_offset = 0;
	ring->el_ring_parser.parser_pos = 0;
	ring->el_ring_parser.parser_buflen = PARSER_BUF_MAX_SIZE;

	if (ring_sz == 0) {
		ring->state = RING_SUSPEND;
	} else {
		ring->state = RING_ACTIVE;
	}
	DBG_RING_UNLOCK(ring->lock, flags);

	return;
}

int
eldbg_ring_push(eldbg_ring_cmn_t *ring, eldbg_ring_entry_t *hdr, void *data)
{
	unsigned long flags;
	uint32 w_len;
	uint32 avail_size;
	eldbg_ring_entry_t *w_entry, *r_entry;
	int ret;

	if (!ring || !hdr || !data) {
		return BCME_BADARG;
	}
	BCM_REFERENCE(ret);

#if defined(__linux__)
	/* Prevents the case of accessing the ring buffer in the HardIRQ context.
	 * If an interrupt arise after holding ring lock, It could try the same lock.
	 * This is to use the ring lock as spin_lock_bh instead of spin_lock_irqsave.
	 */
	if (in_irq()) {
		return BCME_BUSY;
	}
#endif /* defined(__linux__) */

	DBG_RING_LOCK(ring->lock, flags);

	if (ring->state != RING_ACTIVE) {
		DBG_RING_UNLOCK(ring->lock, flags);

		return BCME_OK;
	}

	w_len = ELDBG_ENTRY_LENGTH(hdr);

	DBG_INFO(("%s: EL_%d[%s] hdr->len=%u, w_len=%u, wp=%d, rp=%d, ring_start=0x%p;"
		" ring_size=%u\n",
		__FUNCTION__, ring->id, ring->name, hdr->len, w_len, ring->wp, ring->rp,
		ring->ring_buf, ring->ring_size));

	if (w_len > ring->ring_size) {
		DBG_RING_UNLOCK(ring->lock, flags);
		DBG_INFO(("%s: EL_%d[%s] w_len=%u, ring_size=%u,"
			" write size exceeds ring size !\n",
			__FUNCTION__, ring->id, ring->name, w_len, ring->ring_size));
		return BCME_ERROR;
	}
	/* Claim the space */
	do {
		avail_size = ELDBG_RING_CHECK_WRITE_SPACE(ring->rp, ring->wp, ring->ring_size);
		if (avail_size <= w_len) {
			/* Prepare the space */
			if (ring->rp <= ring->wp) {
				ring->tail_padded = TRUE;
				ring->rem_len = ring->ring_size - ring->wp;
				DBG_INFO(("%s: EL_%d[%s] Insuffient tail space,"
					" rp=%d, wp=%d, rem_len=%d, ring_size=%d,"
					" avail_size=%d, w_len=%d\n", __FUNCTION__,
					ring->id, ring->name, ring->rp, ring->wp,
					ring->rem_len, ring->ring_size, avail_size,
					w_len));

				/* 0 pad insufficient tail space */
				bzero((uint8 *)ring->ring_buf + ring->wp, ring->rem_len);
				/* If read pointer is still at the beginning, make some room */
				if (ring->rp == 0) {
					r_entry = (eldbg_ring_entry_t *)((uint8 *)ring->ring_buf +
						ring->rp);
					ring->rp += ELDBG_ENTRY_LENGTH(r_entry);
					ring->stat.read_bytes += ELDBG_ENTRY_LENGTH(r_entry);
					DBG_INFO(("%s: rp at 0, move by one entry length"
						" (%u bytes)\n",
						__FUNCTION__, (uint32)ELDBG_ENTRY_LENGTH(r_entry)));
				}
				if (ring->rp == ring->wp) {
					ring->rp = 0;
				}
				ring->wp = 0;
				DBG_INFO(("%s: new rp=%u, wp=%u\n",
					__FUNCTION__, ring->rp, ring->wp));
			} else {
				/* Not enough space for new entry, free some up */
				r_entry = (eldbg_ring_entry_t *)((uint8 *)ring->ring_buf +
					ring->rp);
				/* check bounds before incrementing read ptr */
				if (ring->rp + ELDBG_ENTRY_LENGTH(r_entry) >= ring->ring_size) {
					DBG_INFO(("%s: EL_%d[%s] rp points out of boundary,"
						"ring->wp=%u, ring->rp=%u, ring->ring_size=%d\n",
						__FUNCTION__, ring->id, ring->name, ring->wp,
						ring->rp, ring->ring_size));
					ASSERT(0);
					DBG_RING_UNLOCK(ring->lock, flags);
					return BCME_BUFTOOSHORT;
				}
				ring->rp += ELDBG_ENTRY_LENGTH(r_entry);
				/* skip padding if there is one */
				if (ring->tail_padded &&
					((ring->rp + ring->rem_len) == ring->ring_size)) {
					DBG_INFO(("%s: EL_%d[%s] Found padding,"
						" avail_size=%d, w_len=%d, set rp = 0\n",
						__FUNCTION__,
						ring->id, ring->name, avail_size, w_len));
					ring->rp = 0;
					ring->tail_padded = FALSE;
					ring->rem_len = 0;
				}
				ring->stat.read_bytes += ELDBG_ENTRY_LENGTH(r_entry);
				DBG_INFO(("%s: EL_%d[%s] read_bytes=%d, wp=%d, rp=%d\n",
					__FUNCTION__, ring->id, ring->name, ring->stat.read_bytes,
					ring->wp, ring->rp));
			}
		} else {
			break;
		}
	} while (TRUE);

	/* check before writing to the ring */
	if (ring->wp + w_len >= ring->ring_size) {
		DBG_ERROR(("%s: EL_%d[%s] wp pointed out of ring boundary, "
			"wp=%d, ring_size=%d, w_len=%u\n", __FUNCTION__, ring->id,
			ring->name, ring->wp, ring->ring_size, w_len));
		ASSERT(0);
		DBG_RING_UNLOCK(ring->lock, flags);
		return BCME_BUFTOOLONG;
	}

	w_entry = (eldbg_ring_entry_t *)((uint8 *)ring->ring_buf + ring->wp);
	/* header */
	ret = memcpy_s(w_entry, avail_size, hdr, ELDBG_RING_ENTRY_SIZE);
	if (ret) {
		DBG_ERROR((" memcpy_s() error : %d, destsz: %d, n: %d\n",
			ret, avail_size, (int)ELDBG_RING_ENTRY_SIZE));
		DBG_RING_UNLOCK(ring->lock, flags);
		return BCME_ERROR;
	}
	w_entry->len = hdr->len;
	/* payload */
	avail_size -= ELDBG_RING_ENTRY_SIZE;
	ret = memcpy_s((char *)w_entry + ELDBG_RING_ENTRY_SIZE,
		avail_size, data, w_entry->len);
	if (ret) {
		DBG_ERROR((" memcpy_s() error : %d, destsz: %d, n: %d\n",
			ret, avail_size, w_entry->len));
		DBG_RING_UNLOCK(ring->lock, flags);
		return BCME_ERROR;
	}
	/* update write pointer */
	ring->wp += w_len;

	/* update statistics */
	ring->stat.written_records++;
	ring->stat.written_bytes += w_len;
	DBG_INFO(("%s : EL_%d[%s] written_records %d, written_bytes %d, read_bytes=%d,"
		" ring->threshold=%d, wp=%d, rp=%d\n", __FUNCTION__, ring->id, ring->name,
		ring->stat.written_records, ring->stat.written_bytes, ring->stat.read_bytes,
		ring->threshold, ring->wp, ring->rp));

	DBG_RING_UNLOCK(ring->lock, flags);
	return BCME_OK;
}

/*
 * This function folds ring->lock, so callers of this function
 * should not hold ring->lock.
 */
uint32
eldbg_ring_pull_single(eldbg_ring_cmn_t *ring, void *data, uint32 buf_len, bool strip_header)
{
	eldbg_ring_entry_t *r_entry = NULL;
	uint32 rlen = 0;
	char *buf = NULL;
	unsigned long flags;

	if (!ring || !data || buf_len <= 0) {
		return 0;
	}

	DBG_RING_LOCK(ring->lock, flags);
	/* pull from ring is allowed for inactive (suspended) ring
	 * in case of ecounters only, this is because, for ecounters
	 * when a trap occurs the ring is suspended and data is then
	 * pulled to dump it to a file. For other rings if ring is
	 * not in active state return without processing (as before)
	 */
	if (!ring->pull_inactive && (ring->state != RING_ACTIVE)) {
		goto exit;
	}

	if (ring->rp == ring->wp) {
		goto exit;
	}

	DBG_INFO(("%s: EL_%d[%s] buf_len=%u, wp=%d, rp=%d, ring_start=0x%p; ring_size=%u\n",
		__FUNCTION__, ring->id, ring->name, buf_len, ring->wp, ring->rp,
		ring->ring_buf, ring->ring_size));

	r_entry = (eldbg_ring_entry_t *)((uint8 *)ring->ring_buf + ring->rp);

	/* Boundary Check */
	rlen = ELDBG_ENTRY_LENGTH(r_entry);
	if ((ring->rp + rlen) > ring->ring_size) {
		DBG_INFO(("%s: entry len %d is out of boundary of ring size %d,"
			" current ring %d[%s] - rp=%d\n", __FUNCTION__, rlen,
			ring->ring_size, ring->id, ring->name, ring->rp));
		rlen = 0;
		goto exit;
	}

	if (strip_header) {
		rlen = r_entry->len;
		buf = (char *)r_entry + ELDBG_RING_ENTRY_SIZE;
	} else {
		rlen = ELDBG_ENTRY_LENGTH(r_entry);
		buf = (char *)r_entry;
	}
	if (rlen > buf_len) {
		DBG_INFO(("%s: buf len %d is too small for entry len %d\n",
			__FUNCTION__, buf_len, rlen));
		DBG_INFO(("%s: ring %d[%s] - ring size=%d, wp=%d, rp=%d\n",
			__FUNCTION__, ring->id, ring->name, ring->ring_size,
			ring->wp, ring->rp));
		/* The state of ringbuffer is different between calculating buf_len
		 * and current. ring->rp have chance to be update by pushing data
		 * to ring buffer when unlocking after calculating buf_len.
		 * But, It doesn't need to ASSERT because we only send up the
		 * entries stored so far.
		 */

		rlen = 0;
		goto exit;
	}

	memcpy(data, buf, rlen);
	/* update ring context */
	ring->rp += ELDBG_ENTRY_LENGTH(r_entry);
	/* don't pass wp but skip padding if there is one */
	if (ring->rp != ring->wp &&
	    ring->tail_padded && ((ring->rp + ring->rem_len) >= ring->ring_size)) {
		DBG_INFO(("%s: EL_%d[%s] Found padding, rp=%d, wp=%d\n",
			__FUNCTION__, ring->id, ring->name, ring->rp, ring->wp));
		ring->rp = 0;
		ring->tail_padded = FALSE;
		ring->rem_len = 0;
	}
	if (ring->rp >= ring->ring_size) {
		DBG_INFO(("%s: EL_%d[%s] rp pointed out of ring boundary,"
			" rp=%d, ring_size=%d\n", __FUNCTION__, ring->id,
			ring->name, ring->rp, ring->ring_size));
		ASSERT(0);
		rlen = 0;
		goto exit;
	}
	ring->stat.read_bytes += ELDBG_ENTRY_LENGTH(r_entry);
	DBG_INFO(("%s EL_%d[%s]read_bytes %d, wp=%d, rp=%d\n", __FUNCTION__,
		ring->id, ring->name, ring->stat.read_bytes, ring->wp, ring->rp));

exit:
	DBG_RING_UNLOCK(ring->lock, flags);

	return rlen;
}

int
__eldbg_get_ring_status(eldbg_ring_cmn_t *ring, eldbg_ring_status_t *get_ring_status)
{
	if (ring == NULL) {
		return BCME_BADADDR;
	}

	bzero(get_ring_status, sizeof(eldbg_ring_status_t));
	(void)memcpy_s(get_ring_status->name, sizeof(get_ring_status->name),
		ring->name, sizeof(ring->name));
	get_ring_status->ring_id = ring->id;
	get_ring_status->ring_buffer_byte_size = ring->ring_size;
	get_ring_status->written_bytes = ring->stat.written_bytes;
	get_ring_status->written_records = ring->stat.written_records;
	get_ring_status->read_bytes = ring->stat.read_bytes;
	get_ring_status->verbose_level = ring->log_level;

	return BCME_OK;
}

void
eldbg_read_ring_into_trace_buf(eldbg_ring_cmn_t *ring, trace_buf_info_t *trace_buf_info)
{
	eldbg_ring_status_t ring_status;
	uint32 rlen = 0;

	rlen = eldbg_ring_pull_single(ring, trace_buf_info->buf, TRACE_LOG_BUF_MAX_SIZE, TRUE);

	trace_buf_info->size = rlen;
	trace_buf_info->availability = NEXT_BUF_NOT_AVAIL;
	if (rlen == 0) {
		trace_buf_info->availability = BUF_NOT_AVAILABLE;
		return;
	}
	__eldbg_get_ring_status(ring, &ring_status);

	if (ring_status.written_bytes != ring_status.read_bytes) {
		trace_buf_info->availability = NEXT_BUF_AVAIL;
	}
}

void
eldbg_create_dump_from_ring(eldbg_ring_cmn_t *ring, const char *ext_name,
	uint dbg_unit, uint16 signature)
{
	char dumpfilename[DUMP_FILENAME_SZ + 1] = {0};
	unsigned long ring_flag = 0;
	uint32 file_flag = (O_CREAT | O_WRONLY | O_SYNC | O_APPEND);
	struct file *fp = NULL;
	uint32 rlen, total_rlen = 0, total_parsed_len = 0, all_parsed_len = 0;
	loff_t pos = 0;
	eldbg_cmn_t *dbg;
	uint8 *write_buf = NULL;
	uint32 write_len = 0;
#if LINUX_VERSION_CODE < KERNEL_VERSION(5, 10, 0) || defined(CONFIG_SET_FS)
	/* change to KERNEL_DS address limit */
	mm_segment_t old_fs = get_fs();
	set_fs(KERNEL_DS);
#endif /* KERNEL < 5.10 || CONFIG_SET_FS */

	if (ring == NULL) {
		DBG_ERROR(("%s : ring is null\n", __FUNCTION__));
		return;
	}

	if (ring->id <= DEBUG_RING_ID_INVALID) {
		DBG_ERROR(("%s : ring (%d) is not allocated\n", __FUNCTION__, ring->id));
		return;
	}

	/* use trace_buf to read ring data */
	if (ring->trace_buf == NULL) {
		DBG_ERROR(("%s: buf is not allocated\n", __FUNCTION__));
		return;
	}

	/* create file name & path with caller interface's dbg->unit path
	 * DHD has same unit between caller & ring
	 * but NIC has diff uint for string log if caller's unit is not a default
	 * create file path based on caller's unit information
	 * ex) NIC's /proc/el_string_nic is belong to default g_event_log_top (mostly wl0)
	 * if the caller of wl cmd or trap is wl2,
	 * then create /tmp/wl2/el_string_nic.txt from wl0's /proc/el_string_nic
	 */
	snprintf(dumpfilename, DUMP_FILENAME_SZ, DUMP_BASE_PATH "/"IFNAME_STR"/dump_%s_%04x.%s",
		dbg_unit, ring->procfs_name, signature, ext_name);

	/* open file to write */
	fp = filp_open(dumpfilename, file_flag, 0664);
	if (IS_ERR(fp)) {
		DBG_ERROR(("%s: %s open file error, err = %ld\n", __FUNCTION__,
			dumpfilename, PTR_ERR(fp)));
		return;
	}

	/* do not allow further writes to the ring while flusing */
	DBG_RING_LOCK(ring->lock, ring_flag);
	ring->state = RING_SUSPEND;
	DBG_RING_UNLOCK(ring->lock, ring_flag);

	/* get log from ring and write it to file */
	do {
		rlen = eldbg_ring_pull_single(ring, ring->trace_buf, TRACE_LOG_BUF_MAX_SIZE, TRUE);

		/* if parser function exits, try to parse event log block */
		dbg = (eldbg_cmn_t *)ring->dbg_hdl;
		if (rlen && dbg->func_parser) {
			char *data = (char *)ring->trace_buf;
			uint32 datalen = rlen;

			all_parsed_len = dbg->func_parser(dbg, data, datalen,
				&ring->el_ring_parser, TRUE);
			/* clear parser_pos. it is to append parsed log to the next of buffer */
			ring->el_ring_parser.parser_pos = 0;
		}

		if (all_parsed_len) {
			write_len = all_parsed_len;
			write_buf = ring->el_ring_parser.parser_buf;
		} else {
			write_len = rlen;
			write_buf = ring->trace_buf;
		}

		/* write to file */
		if (write_len) {
			if (append_to_file(fp, write_buf, write_len, &pos) < BCME_OK) {
				DBG_ERROR(("%s: failure to write %s to file\n",
					__FUNCTION__, ring->procfs_name));
				break;
			}
		}
		total_rlen += rlen;
		total_parsed_len += all_parsed_len;
	} while ((rlen > 0) && (total_rlen < ring->ring_size));

	DBG_RING_LOCK(ring->lock, ring_flag);
	ring->state = RING_ACTIVE;
	/* Resetting both read and write pointer */
	ring->rp = ring->wp = 0;
	DBG_RING_UNLOCK(ring->lock, ring_flag);

	DBG_ERROR(("event log dump: wl%d (def wl%d) to %s , data len %d, parsed log len %d\n",
		dbg_unit, ring->unit, dumpfilename, total_rlen, total_parsed_len));
	DBG_INFO(("%s: ring id %d,  proc fs name %s, ring size %d\n",
		__FUNCTION__, ring->id, ring->procfs_name, ring->ring_size));

	/* close file before return */
	if (!IS_ERR(fp)) {
		filp_close(fp, current->files);
	}

#if LINUX_VERSION_CODE < KERNEL_VERSION(5, 10, 0) || defined(CONFIG_SET_FS)
	/* restore previous address limit */
	set_fs(old_fs);
#endif /* KENEL < 5.10 || CONFIG_SET_FS */
}

uint32
eldbg_move_ring_data(eldbg_ring_cmn_t *src_ring, eldbg_ring_cmn_t *dst_ring,
	char *append_buf, uint32 buf_size, bool print)
{
	int ret = BCME_OK;
	eldbg_ring_entry_t ring_hdr;
	uint32 pull_len = 0, total_len = 0, bz_size;
	int count = 0;
	char *buf = NULL;
	bool write_to_append;

	if ((src_ring == NULL) || (dst_ring == NULL) || (src_ring->trace_buf == NULL)) {
		DBG_ERROR(("%s: invalid NULL pointer\n", __FUNCTION__));
		return total_len;
	}

	if (append_buf && buf_size) {
		buf = append_buf;
		write_to_append = TRUE;
		bz_size = buf_size;
	} else {
		buf = (char *)src_ring->trace_buf;
		write_to_append = FALSE;
		bz_size = TRACE_LOG_BUF_MAX_SIZE;
	}
	bzero(buf, bz_size);

	/* add ring header */
	bzero(&ring_hdr, sizeof(ring_hdr));
	ring_hdr.type = DBG_RING_ENTRY_DATA_TYPE;

	do {
		count++;
		/* pull logs from src ring */
		pull_len = eldbg_ring_pull_single(src_ring, buf, TRACE_LOG_BUF_MAX_SIZE, TRUE);

		if (pull_len <= 0) {
			/* no more data. successfully done */
			break;
		}

		/* update length to hdr */
		ring_hdr.len = pull_len;

		/* print option is for string log of NIC */
		if (print && (strlen(buf) < TRACE_LOG_BUF_MAX_SIZE)) {
			/* print to console */
			DBG_ERROR(("%s", buf));
		}

		/* push logs to dest ring */
		ret = eldbg_ring_push(dst_ring, &ring_hdr, buf);
		if (ret != BCME_OK) {
			DBG_ERROR(("%s: eldbg_ring_push failure %d\n", __FUNCTION__, ret));
			break;
		}

		total_len += pull_len;

		if (write_to_append) {
			if (buf_size > total_len) {
				/* move pointer to read the next data */
				buf += pull_len;
			} else {
				break;
			}
		} else {
			bzero(buf, pull_len);
		}
	} while (total_len < dst_ring->ring_size);

	DBG_INFO(("%s: total moved data len %d, count %d\n", __FUNCTION__, total_len, count));

	return total_len;
}
