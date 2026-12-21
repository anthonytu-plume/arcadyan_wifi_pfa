/*
  <:copyright-BRCM:2025:DUAL/GPL:standard

  Copyright (c) 2025 Broadcom 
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
*******************************************************************************
* File Name  : crossbow_vrq.h
*
* Description: VRQ telemetry rings, and the Data Collection Profiles that are
*              one client of them.
*
*              This is the whole interface a consumer needs.  It deliberately
*              says nothing about crossbow_hw_g or any other driver internal:
*              the per-VRQ shadow state stays in crossbow_hw.h, so a consumer
*              outside this driver includes this header alone.
*
*******************************************************************************
*/

#ifndef __CROSSBOW_VRQ_H__
#define __CROSSBOW_VRQ_H__

/* The contract only -- deliberately not crossbow_fw.h, which would pull in the
 * DTCM and WQ layout and every firmware subsystem header with it. */
#include "crossbow_vrq_defs.h"

/* vrq_type sizes the VRQ's DTCM footprint (WQ: one slot per WQ index, GP: one)
 * and is fixed at create; DCPs targeting the VRQ inherit it.
 *
 * ext_ring_virt/ext_ring_dma, both set or both 0, hand the driver a ring the
 * caller owns: rec_size * num_entries bytes of coherent memory allocated
 * against crossbow_gpl_dma_dev_get(), page-aligned. The driver programs it but
 * neither allocates nor frees it; delete() still runs the full quiesce, so the
 * caller frees it only after crossbow_vrq_work_flush(). */
typedef struct {
    uint32_t rec_size;
    uint32_t num_entries;
    uint32_t intr_threshold;
    uint32_t push_timeout;
    uint8_t vrq_type;       /* CROSSBOW_VRQ_TYPE_WQ or CROSSBOW_VRQ_TYPE_GP */
    void *ext_ring_virt;
    uint64_t ext_ring_dma;
} crossbow_vrq_cfg_t;

/* Attributes a shortfall to a stage: fw_no_slot_drops (firmware), hw_drops
 * (PFR->DDR), or unread (fw_produced - records_read - drops). Sticky bits latch. */
typedef struct {
    uint64_t records_read;
    uint32_t hw_drops;
    uint32_t fw_produced;      /* summed across CM7 cores */
    uint32_t fw_no_slot_drops; /* summed across CM7 cores */
    uint32_t fw_gp_timeouts;   /* GP requests whose response never came back */
    uint32_t partial_prod;
    uint32_t wait_timeouts;
    /* ring_wraps counts DDR ring laps; index_wraps counts laps of the uint16_t
     * index space the unmasked free-running index arithmetic relies on. */
    uint32_t ring_wraps;
    uint32_t index_wraps;
    /* This VRQ's bit from each status register; polarity is unconfirmed, so
     * prefer the raw maps below over trusting a set/clear bit here. */
    bool local_full;
    bool ddr_full;
    bool local_full_sticky;
    bool ddr_full_sticky;
    /* The four status registers in full, so a caller can tell a per-ring
     * indication from an all-rings one -- a single decoded bit can't. */
    uint32_t local_full_map;
    uint32_t ddr_full_map;
    uint32_t local_full_sticky_map;
    uint32_t ddr_full_sticky_map;
} crossbow_vrq_stats_t;

/* Per-DCP counterpart to crossbow_vrq_stats_t's fw_produced/fw_no_slot_drops,
 * since several DCPs can share a VRQ and the VRQ-level counters can't attribute. */
typedef struct {
    uint32_t enqueued;      /* records this DCP handed to a VRQ, summed across cores */
    uint32_t no_slot_drops; /* records this DCP matched but had no WQ slot for */
    uint32_t coalesced;     /* matches an earlier DCP had already claimed the VRQ for */
    uint32_t suppressed;    /* matches with nothing worth reporting in the packet */
} crossbow_dcp_stats_t;

/* Breaks crossbow_dcp_stats_t.suppressed down by reason, summed across cores and
 * profiles -- a defect (no_l4/rec_small) needs a different response than not_quic. */
typedef struct {
    uint32_t no_l4;      /* L3 is not IP, or an IPv4 header shorter than 20 B */
    uint32_t no_tcp_ts;  /* TCP, but no kind-8 option in the walked header */
    uint32_t not_quic;   /* not TCP, and no QUIC long header at the payload */
    uint32_t rec_small;  /* the target VRQ's record cannot hold the layout */
} crossbow_dcp_suppress_t;

/* DTCM record pool accounting. max_rec_size_wq/_gp differ because a WQ VRQ is
 * charged a slot per WQ index and a GP VRQ just one. */
typedef struct {
    const char *scheme;
    uint32_t total_bytes;
    uint32_t used_bytes;
    uint32_t max_rec_size_wq; /* largest WQ record the pool can still place */
    uint32_t max_rec_size_gp; /* largest GP record the pool can still place */
    struct {
        bool     in_use;
        uint8_t  vrq_type;
        uint16_t offset;
        uint16_t num_slots;
        uint32_t rec_size;
    } vrq[CROSSBOW_VRQ_MAX];
} crossbow_vrq_dtcm_info_t;

typedef struct {
    uint32_t rec_size;
    uint32_t num_entries;
    uint32_t intr_threshold;
    uint32_t push_timeout;
    uint32_t stride;            /* 16-byte units per record */
    uint32_t ring_units;        /* 16-byte units in the ring */
    uint16_t prod;             /* live HW producer index, aligned down to a record */
    uint16_t prod_raw;         /* live HW producer index as read */
    uint16_t cons;             /* SW consumer index */
    uint64_t ring_start_phys;
    uint64_t ring_end_phys;
    void *ring_virt_base;
    /* Live HW register snapshots — read at get_ring_info time */
    uint32_t hw_size_reg;       /* log2(ring_units) as programmed */
    uint32_t hw_ctrl_reg;
    uint16_t hw_cons_reg;       /* should match cons */
    /* Physical addresses of the four key registers (for HW engineer verification) */
    uint32_t reg_size_phys;
    uint32_t reg_ctrl_phys;
    uint32_t reg_prod_phys;
    uint32_t reg_cons_phys;
} crossbow_vrq_ring_info_t;

/**********************************************************************************
 * VRQ: telemetry rings fed by CM7 firmware through the PFR DMA engine.
 *
 * Control plane (create/delete/flush/stats_reset) may sleep. The data plane
 * (avail/wait/read/read_inplace) is lock-free, one consumer per VRQ -- stop it
 * before deleting. handler_register() runs that consumer for you, but only
 * guards against a second push-mode registration, not a concurrent direct reader.
 **********************************************************************************/

/* Called once per record by crossbow_vrq_read_inplace().  Returning non-zero
 * stops the walk without consuming the record it was passed. */
typedef int (*crossbow_vrq_rec_fn)(const void *rec, uint32_t rec_size, void *ctx);

int crossbow_vrq_construct(void);
void crossbow_vrq_destruct(void);

int crossbow_vrq_create(int vrq_id, const crossbow_vrq_cfg_t *cfg);
int crossbow_vrq_delete(int vrq_id);
int crossbow_vrq_flush(int vrq_id);

/* Complete records the host can read right now. */
int crossbow_vrq_avail(int vrq_id);

/* Sleeps until records arrive.  Returns the number available (> 0), 0 on
 * timeout, or -ERESTARTSYS if a signal cut the sleep short. */
int crossbow_vrq_wait(int vrq_id, unsigned int timeout_ms);

int crossbow_vrq_read(int vrq_id, void *buffer, int max_records, bool blocking);
int crossbow_vrq_read_inplace(int vrq_id, int max_records,
                              crossbow_vrq_rec_fn fn, void *ctx);

/* External consumer: something other than read()/read_inplace() reads the ring
 * (an external ring mapped to userspace), so the driver only moves indices.
 * consume() hands n_records back to the hardware (-EINVAL past what is
 * available); rearm() unmasks the interrupt once the caller has found the ring
 * empty; origin() is the record index the next record lands at, after waiting
 * for the deferred arm (process context; -EAGAIN while still not armed). */
int crossbow_vrq_consume(int vrq_id, int n_records);
int crossbow_vrq_rearm(int vrq_id);
int crossbow_vrq_origin(int vrq_id);

/* Push mode: a dedicated kernel thread runs the wait/read_inplace loop and calls
 * fn per record, batch_size at a time. delete() stops the thread automatically. */
/* Called once per non-empty batch, after fn has run for each record -- the place
 * for a notification that's expensive per-call (e.g. waking a poller). Optional. */
typedef void (*crossbow_vrq_batch_fn)(void *ctx);

int crossbow_vrq_handler_register(int vrq_id, crossbow_vrq_rec_fn fn,
                                  crossbow_vrq_batch_fn batch_fn, void *ctx,
                                  int batch_size);
int crossbow_vrq_handler_unregister(int vrq_id);

/* Blocks until every deferred create/delete/register/unregister action queued so
 * far has completed. Process-context only. Call before freeing memory a handler
 * could still write to, or before reading DTCM state that expects teardown done. */
void crossbow_vrq_work_flush(void);

/* Called from the VRQ ISR when records arrive, with the VRQ interrupt masked.
 * Wake a queue and return: this runs in interrupt context and must not touch
 * records or sleep. An external consumer may also read crossbow_vrq_avail()
 * (one register read) and publish that count to its own consumer from here. */
typedef void (*crossbow_vrq_notify_fn)(int vrq_id, void *ctx);

/* Interrupt-only notification for a consumer running its own thread; mutually
 * exclusive with push mode on the same VRQ. ctx must outlive the registration. */
int crossbow_vrq_notify_register(int vrq_id, crossbow_vrq_notify_fn fn, void *ctx);
int crossbow_vrq_notify_unregister(int vrq_id);

/* Called by the ISR; not for consumers. */
void crossbow_vrq_notify(int vrq_id);

int crossbow_vrq_get_stats(int vrq_id, crossbow_vrq_stats_t *stats);
int crossbow_vrq_stats_reset(int vrq_id);
int crossbow_vrq_get_ring_info(int vrq_id, crossbow_vrq_ring_info_t *info);
int crossbow_vrq_dtcm_get_info(crossbow_vrq_dtcm_info_t *info);

/* Data Collection Profiles are a client of the VRQ transport above, not part of
 * it: a profile names a VRQ and a set of fields to collect on a match. */
int crossbow_dcp_construct(void);
void crossbow_dcp_destruct(void);

int crossbow_dcp_create(int dcp_id, const struct crossbow_dcp_config *config);
int crossbow_dcp_delete(int dcp_id);
int crossbow_dcp_get(int dcp_id, struct crossbow_dcp_config *config);
int crossbow_dcp_get_stats(int dcp_id, crossbow_dcp_stats_t *stats);
int crossbow_dcp_get_suppress(crossbow_dcp_suppress_t *out);
int crossbow_dcp_stats_reset(int dcp_id);


#endif /* __CROSSBOW_VRQ_H__ */
