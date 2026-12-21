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
 * SCORE backend for Crossbow.
 *
 * BNL/SDR ride Crossbow VRQs (CM7-filled, PFR-DMA'd to DDR). WLAN QSTAT has
 * no firmware hook so it stays host-side, sharing Archer's DHD/NIC code; wired
 * QSTAT comes from the TDMA FHQ. No message ring: score_msg_ring_info_get()
 * synthesises the pending bitmask per source. Reaches crossbow.ko only via the
 * crossbow_gpl_vrq.h and crossbow_gpl_fhq.h hook tables.
 */

#include <linux/types.h>
#include <linux/log2.h>
#include <linux/kernel.h>
#include <linux/nbuff.h>
#include "score_crossbow.h"
#include "bcm_score.h"
#include "score_qstat.h"
#include "score_int.h"
#include "bcm_async_queue.h"

#include "crossbow_vrq.h"
#include "crossbow_gpl_vrq.h"
#include "crossbow_gpl_fhq.h"

/* Defined in score_main.c; declared here (not a header) since score_main.c
 * and bnl_main.c are its only other users and both declare it identically. */
extern __rcu int (*bcm_score_bnl_wakeup)(uint8_t dcp_id);

/* VRQ assignment, sized against the 8 KB/core DTCM pool (a WQ VRQ costs
 * rec_size x16, a GP VRQ rec_size x1): BNL 512, QSTAT 16, SDR 4x1024 = 4624
 * of 8192. /proc/crossbow/vrq/dtcm reports what is left. */
#define SCORE_VRQ_ID_BNL        0
#define SCORE_VRQ_ID_QSTAT      1
#define SCORE_VRQ_ID_SDR_FIRST  2

/* Each SDR VRQ is sized from its own profile's report_size (rounded up),
 * capped at 128 B; SCORE_VRQ_SDR_MAX stays 3 regardless of profile size --
 * raising it is a separate capacity decision. A profile whose layout exceeds
 * the cap is refused here and again by crossbow_dcp_create(). */
#define SCORE_VRQ_SDR_MAX           3

#define SCORE_VRQ_BNL_REC_SIZE      32   /* crossbow_score_bnl_record_t */
#define SCORE_VRQ_QSTAT_REC_SIZE    16
#define SCORE_VRQ_SDR_REC_SIZE_MAX  128
#define SCORE_VRQ_SDR_REC_SIZE_MIN  16   /* the VRQ API's own floor */

/* Records the host takes per wake-up before yielding, matching the batches the
 * SCORE thread already uses elsewhere. */
#define SCORE_VRQ_READ_BATCH        64

/* A record's timestamp is the 16-bit PTM tick stamped at ingress, zero-
 * extended by firmware; one tick = 100us, the unit BNL keeps time in. */

static bool score_vrq_bnl_created_g;

/**********************************************************************************
 *
 * BNL
 *
 **********************************************************************************/

/* Widens the 16-bit arrival tick into BNL's monotonic 64-bit count by
 * accumulating the signed 16-bit step between records -- correct across both
 * counter rollover and out-of-order DMA landings. Valid while consecutive
 * records are within half the counter's range (3.2768s); beyond that a
 * sample is dropped via BNL's own timeout, never misreported. Single
 * consumer (bnl_event, via the ISR notify) -- no lock needed. */

/* Epoch starts here, not at zero, so a reordered early record can't take the
 * accumulator negative; BNL only ever takes differences, so the offset is
 * invisible to it. */
#define SCORE_VRQ_TS_EPOCH_BASE     (1ULL << 16)

static uint64_t score_crossbow_ts_g;
static uint16_t score_crossbow_ts_last_g;
static bool     score_crossbow_ts_valid_g;

static uint64_t score_crossbow_ts_extend(uint32_t tick16)
{
    uint16_t tick = (uint16_t)tick16;

    if (!score_crossbow_ts_valid_g)
    {
        score_crossbow_ts_valid_g = true;
        score_crossbow_ts_g = SCORE_VRQ_TS_EPOCH_BASE + tick;
    }
    else
    {
        score_crossbow_ts_g += (int16_t)(tick - score_crossbow_ts_last_g);
    }

    score_crossbow_ts_last_g = tick;

    return score_crossbow_ts_g;
}

/* Resets the epoch; called on ring create/teardown, since the gap across
 * either is unbounded and must not be accumulated into a latency. */
static void score_crossbow_ts_reset(void)
{
    score_crossbow_ts_g = 0;
    score_crossbow_ts_last_g = 0;
    score_crossbow_ts_valid_g = false;
}

/* Translates one VRQ record into BNL's layout. Not Runner's unpacking: CM7
 * writes native-endian, so Runner's byte-swapping accessors would double it. */
static int score_crossbow_bnl_copy(const void *rec, uint32_t rec_size, void *ctx)
{
    const crossbow_score_bnl_record_t *src = rec;
    score_bnl_data_t *dst = ctx;
    score_stream_key_t key;

    if (rec_size < sizeof(*src))
        return -1;

    memset(dst, 0, sizeof(*dst));

    /* The key arrived unchanged from blog_score_key_t, so SCORE's own decoder
     * splits it rather than open-coded shifts. */
    key.val = src->header.stream_key;

    dst->score_stream_idx    = key.idx;
    dst->score_stream_incarn = key.incarn;
    dst->score_stream_dir    = key.direction;

    dst->timestamp     = score_crossbow_ts_extend(src->header.timestamp);
    dst->protocol_is_tcp = !!(src->data.flags & CROSSBOW_SCORE_BNL_PROTOCOL_IS_TCP);
    dst->tcp_pure_ack    = !!(src->data.flags & CROSSBOW_SCORE_BNL_TCP_PURE_ACK);
    dst->udp_spin_bit    = !!(src->data.flags & CROSSBOW_SCORE_BNL_UDP_SPIN_BIT);
    dst->tcp_seq       = src->data.tcp_seq;
    dst->tcp_ack       = src->data.tcp_ack;
    dst->tcp_tsval     = src->data.tcp_tsval;
    dst->tcp_tsecr     = src->data.tcp_tsecr;

    return 0;
}

/* Records taken per read_inplace() call: batches the MMIO producer/consumer
 * index access over the whole batch instead of once per record. */
#define SCORE_VRQ_BNL_BATCH     SCORE_VRQ_READ_BATCH

/* Filled by one read_inplace() call, drained by the calls after. No lock
 * needed: score_hw_bnl_ring_info_get() has exactly one caller (bnl_event). */
static struct {
    score_bnl_data_t rec[SCORE_VRQ_BNL_BATCH];
    int count;
    int next;
} score_crossbow_bnl_batch_g;

static int score_crossbow_bnl_copy_batch(const void *rec, uint32_t rec_size,
                                         void *ctx)
{
    if (score_crossbow_bnl_batch_g.count >= SCORE_VRQ_BNL_BATCH)
        return -1;

    if (score_crossbow_bnl_copy(rec, rec_size,
                                &score_crossbow_bnl_batch_g.rec[
                                    score_crossbow_bnl_batch_g.count]))
        return -1;

    score_crossbow_bnl_batch_g.count++;

    return 0;
}

/* Runs in the VRQ ISR; wakes bnl_event directly. Going through
 * score_hw_msg_callback() would need a synthesised bitmask bit that
 * crossbow_vrq_avail() (observe-only) can never clear, spinning score_msg_th
 * forever under SCORE_DRV_LOCK. */
static void score_crossbow_bnl_notify(int vrq_id, void *ctx)
{
    int (*wakeup)(uint8_t dcp_id) = bcm_score_bnl_wakeup;

    if (wakeup)
        wakeup(0);
}

int score_hw_bnl_ring_info_get(score_bnl_data_t *bnl_pkt_info)
{
    if (!score_vrq_bnl_created_g)
        return -1;

    if (score_crossbow_bnl_batch_g.next == score_crossbow_bnl_batch_g.count)
    {
        score_crossbow_bnl_batch_g.next = 0;
        score_crossbow_bnl_batch_g.count = 0;

        if (crossbow_gpl_vrq_read_inplace(SCORE_VRQ_ID_BNL,
                                          SCORE_VRQ_BNL_BATCH,
                                          score_crossbow_bnl_copy_batch,
                                          NULL) <= 0)
            return -1;
    }

    *bnl_pkt_info =
        score_crossbow_bnl_batch_g.rec[score_crossbow_bnl_batch_g.next++];

    return 0;
}
EXPORT_SYMBOL(score_hw_bnl_ring_info_get);

int score_hw_bnl_ring_create(uint32_t ring_size)
{
    /* threshold=1 is not "interrupt per record": the ISR masks this VRQ until
     * drained, so a burst costs exactly one interrupt regardless of size. */
    crossbow_vrq_cfg_t cfg = {
        .rec_size       = SCORE_VRQ_BNL_REC_SIZE,
        .num_entries    = ring_size,
        .intr_threshold = 1,
        .push_timeout   = 0,
        .vrq_type       = CROSSBOW_VRQ_TYPE_WQ,
    };
    int ret;

    /* No load-order link to crossbow.ko (calls go through bcm_crossbow_gpl.ko's
     * table) -- distinguish "driver absent" from "driver refused" below. */
    if (!crossbow_gpl_vrq_is_bound()) {
        __logError("Crossbow VRQ API not bound; crossbow driver not loaded");
        return -ENODEV;
    }

    score_crossbow_ts_reset();

    ret = crossbow_gpl_vrq_create(SCORE_VRQ_ID_BNL, &cfg);
    if (ret) {
        __logError("BNL VRQ create failed: %d", ret);
        return ret;
    }

    ret = crossbow_gpl_vrq_notify_register(SCORE_VRQ_ID_BNL,
                                           score_crossbow_bnl_notify, NULL);
    if (ret) {
        __logError("BNL VRQ notify register failed: %d", ret);
        crossbow_gpl_vrq_delete(SCORE_VRQ_ID_BNL);
        return ret;
    }

    score_vrq_bnl_created_g = true;

    bcm_print("SCORE BNL VRQ %d created: %u x %u bytes\n",
              SCORE_VRQ_ID_BNL, ring_size, SCORE_VRQ_BNL_REC_SIZE);

    return 0;
}
EXPORT_SYMBOL(score_hw_bnl_ring_create);

int score_hw_bnl_ring_destroy(uint32_t ring_size)
{
    if (!score_vrq_bnl_created_g)
        return 0;

    /* Before the delete: the ISR must stop reaching a consumer that is going
     * away, and delete tears the ring down underneath it. */
    score_vrq_bnl_created_g = false;
    crossbow_gpl_vrq_notify_unregister(SCORE_VRQ_ID_BNL);
    crossbow_gpl_vrq_delete(SCORE_VRQ_ID_BNL);
    score_crossbow_ts_reset();

    return 0;
}
EXPORT_SYMBOL(score_hw_bnl_ring_destroy);

/**********************************************************************************
 *
 * QSTAT
 *
 * WLAN: host-side, same code Archer runs (DHD/NIC completion records via
 * BCM_FUN_ID_ARCHER_SCORE_QSTAT_DHD_*). The QSTAT VRQ exists only to
 * exercise the GP allocation path -- no CM7 producer targets it yet.
 * Wired: the TDMA FHQ, one record per packet of a flow with TFLOW_ID set.
 *
 **********************************************************************************/

#define SCORE_CROSSBOW_MAX_DHD_RADIO_IDX  4 /* Radio Idx, NOT max supported DHD radios */
static bcm_async_queue_t *score_qstat_wlan_dhd_queue[SCORE_CROSSBOW_MAX_DHD_RADIO_IDX];
static bool score_vrq_qstat_created_g;

static bool score_fhq_registered_g;
static bcm_async_queue_stats_t score_fhq_stats_g;
/* TDMA_FHQ_DROP_CNT at registration, so discards cover the same window as reads. */
static uint32_t score_fhq_drops_base_g;
/* Set by the FHQ ISR, cleared before each drain; drives bit 8 like the DHD queues. */
static int score_fhq_pending_g;

static int score_crossbow_fhq_record_cb(const crossbow_fhq_record_t *rec, void *ctx)
{
    score_qstat_data_t info = {};
    score_stream_key_t key;
    uint16_t latency = rec->ts_departure - rec->ts_arrival;

    /* flow_id is the blog_score_key_t; QSTAT keys by id and dir only. */
    key.val = rec->flow_id;
    key.to_wan = 0;
    key.reserved = 0;

    /* Looked up by stream key, so no qm_queue; FHQ carries no length or AQM flags. */
    info.type = QSTAT_TYPE_WIRED_INFO;
    info.score_stream_key = key.val;
    info.timestamp = rec->ts_departure;
    info.ts_ingress = rec->ts_arrival;
    info.ts_egress = rec->ts_departure;
    info.wired.pkt_count = 1;
    info.wired.pkt_latency = latency;

    qstat_process_data(&info);
    qstat_procfs_entry_queue(&info);

    return 0;
}

static void score_crossbow_fhq_notify(void *ctx)
{
    WRITE_ONCE(score_fhq_pending_g, 1);
    score_hw_msg_callback(0);
}

static int score_crossbow_fhq_process(int bound)
{
    int max_records = bound ? bound : INT_MAX;
    int count;

    if (!score_fhq_registered_g)
    {
        return 1;
    }

    /* Cleared first: a record landing during the drain re-sets it from the ISR. */
    WRITE_ONCE(score_fhq_pending_g, 0);

    count = crossbow_gpl_fhq_read_inplace(max_records, score_crossbow_fhq_record_cb, NULL);
    if (count <= 0)
    {
        return 1;
    }

    score_fhq_stats_g.reads += count;

    if (count < max_records)
    {
        return 1;
    }

    WRITE_ONCE(score_fhq_pending_g, 1);

    return 0;
}

/* Callback function to push DHD latency record to async queue */
static int score_qstat_wlan_dhd_write(void *dhd_rec)
{
    score_hw_archer_qstat_data_dhd_t *rec_p;  /* Input Record in hardware layout */
    struct wlan_dhd_tlm_info *info_p;         /* Output record in SCORE layout */
    uint16_t radio_idx;

    rec_p = (score_hw_archer_qstat_data_dhd_t *)dhd_rec;
    radio_idx = rec_p->radio_idx;

    if (radio_idx >= SCORE_CROSSBOW_MAX_DHD_RADIO_IDX ||
        score_qstat_wlan_dhd_queue[radio_idx] == NULL)
    {
        return 0;
    }

    if (bcm_async_queue_not_full(score_qstat_wlan_dhd_queue[radio_idx]))
    {
        score_qstat_data_t *entry_p = (score_qstat_data_t *)
            bcm_async_queue_entry_write(score_qstat_wlan_dhd_queue[radio_idx]);
        uint16_t latency;

        entry_p->type = QSTAT_TYPE_WLAN_DHD_INFO;
        entry_p->score_stream_key = rec_p->score_stream_id;

        info_p = &entry_p->wlan_dhd;
        info_p->radio_idx = radio_idx;
        info_p->fr_idx = rec_p->flow_ring_id;
        /* Timestamps are uint16_t; subtract in that width before widening. */
        latency = rec_p->egress_ts - rec_p->ingress_ts;
        info_p->pkt_latency = latency;
        WLAN_JITTER_INFO_SETUP(entry_p, rec_p);
        latency = rec_p->flow_ring_ts - rec_p->backup_queue_ts;
        info_p->bq_latency = latency;
        info_p->bq_amount = rec_p->backup_queue_level;

        bcm_async_queue_entry_enqueue(score_qstat_wlan_dhd_queue[radio_idx]);
        score_qstat_wlan_dhd_queue[radio_idx]->stats.writes++;

        /* Producer wakes its own consumer: bit 8 (QSTAT) of the synthesised
         * bitmask is only checked once score_msg_th runs. */
        score_hw_msg_callback(0);
    }
    else
    {
        score_qstat_wlan_dhd_queue[radio_idx]->stats.discards++;
        WLAN_JITTER_INVALIDATE_PREV(rec_p->score_stream_id);
    }

    return 0;
}

static int score_qstat_wlan_dhd_notify(void *arg_p)
{
    score_notify_async_q_data();

    return 0;
}

static int qstat_init_wlan_dhd_queue(uint32_t radio_idx, uint32_t ring_size)
{
    int queue_entry_size = sizeof(score_qstat_data_t);
    int ret;

    queue_entry_size = (queue_entry_size + 0x3) & ~3; /* 4-byte multiple */

    score_qstat_wlan_dhd_queue[radio_idx] =
        (bcm_async_queue_t *)kmalloc(sizeof(bcm_async_queue_t), GFP_KERNEL);

    if (score_qstat_wlan_dhd_queue[radio_idx] == NULL)
    {
        __logError("WLAN DHD Queue mem alloc failed - %d\n", ring_size);
        return -1;
    }

    ret = bcm_async_queue_init(score_qstat_wlan_dhd_queue[radio_idx], ring_size,
                               queue_entry_size);
    if (ret)
    {
        __logError("WLAN DHD Queue Init Failed Q Size- %d\n", ring_size);
        return ret;
    }

    return 0;
}

static int qstat_uninit_wlan_dhd_queue(uint32_t radio_idx)
{
    if (score_qstat_wlan_dhd_queue[radio_idx] == NULL)
    {
        return 0;
    }

    bcm_async_queue_uninit(score_qstat_wlan_dhd_queue[radio_idx]);
    kfree(score_qstat_wlan_dhd_queue[radio_idx]);
    score_qstat_wlan_dhd_queue[radio_idx] = NULL;

    return 0;
}

int score_qstat_ring_create(uint32_t ring_size)
{
    crossbow_vrq_cfg_t cfg = {
        .rec_size       = SCORE_VRQ_QSTAT_REC_SIZE,
        .num_entries    = ring_size,
        .intr_threshold = 1,
        .push_timeout   = 0,
        .vrq_type       = CROSSBOW_VRQ_TYPE_GP,
    };
    uint32_t radio_idx;

    for (radio_idx = 0; radio_idx < SCORE_CROSSBOW_MAX_DHD_RADIO_IDX; radio_idx++)
    {
        qstat_init_wlan_dhd_queue(radio_idx, ring_size);
    }

    bcmFun_reg(BCM_FUN_ID_ARCHER_SCORE_QSTAT_DHD_WRITE, score_qstat_wlan_dhd_write);
    bcmFun_reg(BCM_FUN_ID_ARCHER_SCORE_QSTAT_DHD_NOTIFY, score_qstat_wlan_dhd_notify);

    /* No firmware producer yet, so a failed VRQ create costs nothing the
     * DHD/NIC path needs -- log and continue rather than fail bring-up. */
    if (crossbow_gpl_vrq_create(SCORE_VRQ_ID_QSTAT, &cfg) == 0)
    {
        score_vrq_qstat_created_g = true;
    }
    else
    {
        __logInfo("QSTAT VRQ not created; DHD and NIC paths are unaffected");
    }

    memset(&score_fhq_stats_g, 0, sizeof(score_fhq_stats_g));
    score_fhq_drops_base_g = crossbow_gpl_fhq_drops();

    if (crossbow_gpl_fhq_notify_register(score_crossbow_fhq_notify, NULL) == 0)
    {
        score_fhq_registered_g = true;
    }
    else
    {
        __logInfo("FHQ not registered; wired QSTAT unavailable");
    }

    return 0;
}

int score_qstat_ring_destroy(uint32_t ring_size)
{
    uint32_t radio_idx;

    if (score_fhq_registered_g)
    {
        score_fhq_registered_g = false;
        crossbow_gpl_fhq_notify_unregister();
    }

    if (score_vrq_qstat_created_g)
    {
        score_vrq_qstat_created_g = false;
        crossbow_gpl_vrq_delete(SCORE_VRQ_ID_QSTAT);
    }

    for (radio_idx = 0; radio_idx < SCORE_CROSSBOW_MAX_DHD_RADIO_IDX; radio_idx++)
    {
        qstat_uninit_wlan_dhd_queue(radio_idx);
    }

    bcmFun_dereg(BCM_FUN_ID_ARCHER_SCORE_QSTAT_DHD_WRITE);
    bcmFun_dereg(BCM_FUN_ID_ARCHER_SCORE_QSTAT_DHD_NOTIFY);

    return 0;
}

int score_qstat_ring_info_get(score_qstat_data_t *score_qstat_info)
{
    return -1; /* No firmware producer yet; DHD and NIC come from the async queues */
}

/* Wired stats are keyed by stream key (FHQ flow_id), so the queue is not needed. */
int score_get_wired_queue_info(blog_score_flow_info_t *score_flow_info,
                               qstat_queue_info_t *queue_info)
{
    if (!score_fhq_registered_g)
    {
        return -1;
    }

    queue_info->if_type = IF_WIRED;
    queue_info->if_id = QSTAT_IF_WIRED_INDEX;
    queue_info->queue_id = 0;

    return 0;
}

/* Process DHD rings and the FHQ */
int process_qstat_ring(int bound)
{
    uint32_t radio_idx;
    int done = 1; /* Assume no records to process */

    for (radio_idx = 0; radio_idx < SCORE_CROSSBOW_MAX_DHD_RADIO_IDX; radio_idx++)
    {
        done &= process_qstat_async_q(score_qstat_wlan_dhd_queue[radio_idx], bound);
    }

    done &= score_crossbow_fhq_process(bound);

    return done;
}

int score_qstats_asyncq_stats_get(int *idx_p, bcm_async_queue_stats_t *stats_p,
                                  char *disp_str_p, int str_sz)
{
    /* Returns the valid rec index or the last index tried */
    int valid_rec = 0;
    if (*idx_p == 0) /* NIC */
    {
        valid_rec = 1;
        snprintf(disp_str_p, str_sz,"%s", "NIC  ");
        disp_str_p[str_sz-1] = '\0';
        qstat_get_nic_asyncq_stats(stats_p);
    }
    else if (*idx_p <= SCORE_CROSSBOW_MAX_DHD_RADIO_IDX) /* DHD */
    {
        int radio_idx = (*idx_p) - 1; /* offset for nic & start with zero */
        for (; radio_idx >= 0 && radio_idx < SCORE_CROSSBOW_MAX_DHD_RADIO_IDX; radio_idx++)
        {
            if (score_qstat_wlan_dhd_queue[radio_idx]) /* DHD registered */
            {
                valid_rec = 1;
                qstat_get_asyncq_stats(score_qstat_wlan_dhd_queue[radio_idx], stats_p);
                snprintf(disp_str_p, str_sz,"%s#%d", "DHD",radio_idx);
                disp_str_p[str_sz-1] = '\0';
                break;
            }
        }
        (*idx_p) = radio_idx + 1; /* adjust for nic */
    }

    /* FHQ follows the DHD slots: writes are what TDMA got into the ring, so
     * the records still in it count as written but not yet read. */
    if (!valid_rec && *idx_p == SCORE_CROSSBOW_MAX_DHD_RADIO_IDX + 1 && score_fhq_registered_g)
    {
        valid_rec = 1;
        *stats_p = score_fhq_stats_g;
        stats_p->discards = crossbow_gpl_fhq_drops() - score_fhq_drops_base_g;
        stats_p->writes = stats_p->reads + crossbow_gpl_fhq_level();
        snprintf(disp_str_p, str_sz, "%s", "FHQ  ");
        disp_str_p[str_sz-1] = '\0';
    }

    return valid_rec;
}

/**********************************************************************************
 *
 * Profiles
 *
 * A SCORE profile maps to a Crossbow DCP: which VRQ its records go to and
 * which fields they carry. Which flows it applies to is set per-flow, via
 * the DCP bitmap the flow cache writes into the NATC telemetry context.
 *
 **********************************************************************************/

/* Each SDR profile gets its own VRQ (a WQ VRQ holds one record per packet,
 * so sharing would drop extra matches); BNL is the exception, sharing VRQ 0
 * since one record per packet is already the correct behavior there. */
static int score_crossbow_sdr_vrq[SCORE_VRQ_SDR_MAX];
static bool score_crossbow_sdr_vrq_used[SCORE_VRQ_SDR_MAX];
/* The mmapped ring for this slot's DCP; set once in score_sdr_add() from the
 * score_sdr_cfg_t handed to it. */
static bcm_async_queue_t *score_crossbow_sdr_queue[SCORE_VRQ_SDR_MAX];

static int score_crossbow_sdr_slot_find(uint32_t dcp_id);

/* Smallest legal record holding this report: rec_size must be a power of
 * two >=16, which is already a multiple of 16, so rounding up is the rule. */
static uint32_t score_crossbow_sdr_rec_size(uint32_t report_size)
{
    if (report_size < SCORE_VRQ_SDR_REC_SIZE_MIN)
        report_size = SCORE_VRQ_SDR_REC_SIZE_MIN;

    return roundup_pow_of_two(report_size);
}

static int score_crossbow_sdr_vrq_alloc(uint32_t dcp_id, uint32_t rec_size)
{
    crossbow_vrq_cfg_t cfg = {
        .rec_size       = rec_size,
        .num_entries    = SCORE_MSG_QUEUE_SIZE,
        .intr_threshold = 1,
        .push_timeout   = 0,
        .vrq_type       = CROSSBOW_VRQ_TYPE_WQ,
    };
    int slot;
    int ret;

    /* A profile re-added without deleting keeps the VRQ it already owns --
     * nothing maps a slot back to a dcp_id except this table, so a second
     * one would strand the first. A bigger re-add layout is refused by
     * crossbow_dcp_create()'s layout check rather than silently truncated. */
    slot = score_crossbow_sdr_slot_find(dcp_id);
    if (slot >= 0)
        return SCORE_VRQ_ID_SDR_FIRST + slot;

    for (slot = 0; slot < SCORE_VRQ_SDR_MAX; slot++)
    {
        if (!score_crossbow_sdr_vrq_used[slot])
            break;
    }

    if (slot == SCORE_VRQ_SDR_MAX)
    {
        __logError("No SDR VRQ left for DCP %u; %d in use", dcp_id, SCORE_VRQ_SDR_MAX);
        return -1;
    }

    ret = crossbow_gpl_vrq_create(SCORE_VRQ_ID_SDR_FIRST + slot, &cfg);
    if (ret)
    {
        __logError("SDR VRQ create for DCP %u at %u bytes failed: %d",
                   dcp_id, rec_size, ret);
        return -1;
    }

    score_crossbow_sdr_vrq_used[slot] = true;
    score_crossbow_sdr_vrq[slot] = dcp_id;

    return SCORE_VRQ_ID_SDR_FIRST + slot;
}

/* -1 if this DCP has no SDR VRQ (never allocated, or already freed). */
static int score_crossbow_sdr_slot_find(uint32_t dcp_id)
{
    int slot;

    for (slot = 0; slot < SCORE_VRQ_SDR_MAX; slot++)
    {
        if (score_crossbow_sdr_vrq_used[slot] && score_crossbow_sdr_vrq[slot] == dcp_id)
            return slot;
    }

    return -1;
}

static void score_crossbow_sdr_vrq_free(uint32_t dcp_id)
{
    int slot = score_crossbow_sdr_slot_find(dcp_id);

    if (slot < 0)
        return;

    /* Stops the push-mode handler registered by score_sdr_add(), if any,
     * before tearing down the ring underneath it. */
    crossbow_gpl_vrq_delete(SCORE_VRQ_ID_SDR_FIRST + slot);
    score_crossbow_sdr_vrq_used[slot] = false;
}

/* Copies one SDR record into the mmapped ring from score_sdr_create() --
 * Crossbow has no HW path to write CM7's DTCM record there directly, unlike
 * Runner's SDR. ctx is the SDR slot; queue_p is set once by score_sdr_add(),
 * so no lock needed. */
static int score_crossbow_sdr_record_cb(const void *rec, uint32_t rec_size, void *ctx)
{
    int slot = (int)(uintptr_t)ctx;
    bcm_async_queue_t *queue_p = score_crossbow_sdr_queue[slot];
    volatile uint8_t *dst;
    uint32_t copy_size;

    if (!queue_p)
        return 0;

    if (!bcm_async_queue_not_full(queue_p))
    {
        queue_p->stats.discards++;
        queue_p->stats.discard_bytes += rec_size;
        return 0;
    }

    copy_size = min_t(uint32_t, rec_size, (uint32_t)queue_p->entry_size);
    dst = bcm_async_queue_entry_write(queue_p);
    memcpy((void *)dst, rec, copy_size);
    bcm_async_queue_entry_enqueue(queue_p);

    queue_p->stats.writes++;
    queue_p->stats.write_bytes += copy_size;

    return 0;
}

/* Wakes once per drain rather than per record, since score_signal_dcp() takes
 * a lock; the ring is empty when this runs, so the wake can't be lost. */
static void score_crossbow_sdr_batch_done(void *ctx)
{
    int slot = (int)(uintptr_t)ctx;

    score_signal_dcp(score_crossbow_sdr_vrq[slot]);
}

/* SCORE regions are 16-bit but the DCP config holds them in a byte; refuse
 * anything out of range rather than truncate into the wrong region. */
static int score_crossbow_region_set(struct crossbow_dcp_config *dcp, int index,
                                     const score_region_t *region)
{
    if (region->offset > CROSSBOW_SCORE_REGION_OFFSET_MAX ||
        region->length > CROSSBOW_SCORE_REGION_LENGTH_MAX)
    {
        __logError("Region %d is %u bytes at offset %u, max %u at %u", index,
                   region->length, region->offset,
                   CROSSBOW_SCORE_REGION_LENGTH_MAX,
                   CROSSBOW_SCORE_REGION_OFFSET_MAX);
        return -1;
    }

    dcp->region_offset[index] = (uint8_t)region->offset;
    dcp->region_length[index] = (uint8_t)region->length;

    return 0;
}

int score_profile_add(uint32_t *dcp_id, const score_profile_cfg_t *dcp_cfg)
{
    const score_dcp_data_collection_t *collect = &dcp_cfg->collection;
    struct crossbow_dcp_config dcp;
    int target_vrq = -1;
    int ret;

    if (dcp_db[*dcp_id].info.dcp_type == DCP_TYPE_WMT)
        return 0;

    memset(&dcp, 0, sizeof(dcp));

    dcp.dcp_id = (uint8_t)*dcp_id;
    dcp.match_flags = DCP_MATCH_FLOW_HIT;

    switch (dcp_db[*dcp_id].info.dcp_type)
    {
    case DCP_TYPE_BNL:
        target_vrq = SCORE_VRQ_ID_BNL;
        dcp.collect_mask = COLLECT_BNL;
        dcp.report_size = SCORE_VRQ_BNL_REC_SIZE;
        dcp.dcp_type = CROSSBOW_DCP_TYPE_BNL;
        break;

    case DCP_TYPE_QSTAT:
        /* No CM7 producer -- match_flags=0 keeps firmware from ever touching
         * this DCP. It exists only so crossbow_score_is_qstat_enabled() can
         * see the profile's type; real QSTAT records come from the GP VRQ
         * (unwired), host DHD/NIC queues, or a future ENET HW queue. */
        target_vrq = SCORE_VRQ_ID_QSTAT;
        dcp.match_flags = 0;
        dcp.collect_mask = 0;
        dcp.report_size = 0;
        dcp.dcp_type = CROSSBOW_DCP_TYPE_QSTAT;
        break;

    case DCP_TYPE_SCORE:
        /* Checked before the VRQ is placed since the record is sized from
         * it, and refused rather than clamped -- crossbow_dcp_create() then
         * rejects on the real request, not a silently-shrunk one. */
        if (dcp_cfg->common.report_size > SCORE_VRQ_SDR_REC_SIZE_MAX)
        {
            __logError("DCP %u asks for a %u byte report, SDR records hold "
                       "at most %u", *dcp_id, dcp_cfg->common.report_size,
                       SCORE_VRQ_SDR_REC_SIZE_MAX);
            return -1;
        }

        target_vrq = score_crossbow_sdr_vrq_alloc(
            *dcp_id,
            score_crossbow_sdr_rec_size(dcp_cfg->common.report_size));
        if (target_vrq < 0)
            return -1;

        dcp.collect_mask = COLLECT_SDR;
        dcp.dcp_type = CROSSBOW_DCP_TYPE_SCORE;

        if (collect->include_data1 &&
            score_crossbow_region_set(&dcp, 0, &collect->data1))
            goto fail;
        if (collect->include_data2 &&
            score_crossbow_region_set(&dcp, 1, &collect->data2))
            goto fail;
        if (collect->include_data3 &&
            score_crossbow_region_set(&dcp, 2, &collect->data3))
            goto fail;

        if (collect->include_tcp_fields)
            dcp.collect_mask |= COLLECT_SDR_TCP;

        /* One flag covers both: the record carries the pair or neither. */
        if (collect->include_tos || collect->include_ttl)
            dcp.collect_mask |= COLLECT_SDR_TOS_TTL;

        dcp.report_size = (uint8_t)dcp_cfg->common.report_size;
        break;

    default:
        __logError("DCP %u has unsupported type %d", *dcp_id,
                   dcp_db[*dcp_id].info.dcp_type);
        return -1;
    }

    dcp.target_vrq_id = (uint8_t)target_vrq;

    /* crossbow_dcp_create() re-checks the layout against the VRQ's record
     * size, so a bad translation here fails loudly, not by truncating. */
    ret = crossbow_gpl_dcp_create(*dcp_id, &dcp);
    if (ret)
    {
        __logError("DCP %u create failed: %d", *dcp_id, ret);
        goto fail;
    }

    return 0;

fail:
    if (dcp_db[*dcp_id].info.dcp_type == DCP_TYPE_SCORE)
        score_crossbow_sdr_vrq_free(*dcp_id);

    return -1;
}

int score_profile_get(uint32_t dcp_id, score_profile_cfg_t *dcp_cfg)
{
    /* The Crossbow DCP holds only what firmware needs, which is less than the
     * profile the caller supplied; SCORE keeps the full copy in dcp_db. */
    return 0;
}

int score_profile_delete(uint32_t dcp_id)
{
    if (dcp_db[dcp_id].info.dcp_type == DCP_TYPE_WMT)
        return 0;

    crossbow_gpl_dcp_delete(dcp_id);
    score_crossbow_sdr_vrq_free(dcp_id);

    return 0;
}

/* Registers the push-mode handler draining the VRQ into the ring
 * score_sdr_create() mapped. offset_to_read_write locates bcm_async_queue_t's
 * {write; read} pair, so subtracting that field's offset recovers the same
 * pointer score_queue.c built the ring around. */
int score_sdr_add(const score_sdr_info_t *sdr_)
{
    uint32_t dcp_id = sdr_->id;
    int slot;

    /* Only an SDR profile owns a VRQ; a QSTAT profile's ring stays unused. */
    if (dcp_db[dcp_id].info.dcp_type != DCP_TYPE_SCORE)
    {
        return 0;
    }

    slot = score_crossbow_sdr_slot_find(dcp_id);
    if (slot < 0)
    {
        __logError("score_sdr_add: no SDR VRQ for DCP %u", dcp_id);
        return -1;
    }

    score_crossbow_sdr_queue[slot] = (bcm_async_queue_t *)
        ((uint8_t *)sdr_->cfg.sdr_addr + sdr_->cfg.offset_to_read_write -
         offsetof(bcm_async_queue_t, write));

    if (crossbow_gpl_vrq_handler_register(SCORE_VRQ_ID_SDR_FIRST + slot,
                                          score_crossbow_sdr_record_cb,
                                          score_crossbow_sdr_batch_done,
                                          (void *)(uintptr_t)slot,
                                      SCORE_VRQ_READ_BATCH))
    {
        __logError("score_sdr_add: handler register failed for DCP %u", dcp_id);
        score_crossbow_sdr_queue[slot] = NULL;
        return -1;
    }

    return 0;
}

/* Reached only for an SDR-owning DCP (queue_info.alloc_size set). Clearing the
 * queue pointer and unregistering stop the handler; the flush retires its
 * thread before score_sdr_destroy() frees the ring -- so it must run unlocked. */
int score_sdr_delete(uint32_t dcp_id)
{
    int slot = score_crossbow_sdr_slot_find(dcp_id);

    if (slot >= 0)
    {
        might_sleep();
        score_crossbow_sdr_queue[slot] = NULL;
        crossbow_gpl_vrq_handler_unregister(SCORE_VRQ_ID_SDR_FIRST + slot);
        crossbow_gpl_vrq_work_flush();
    }

    return 0;
}

int score_stream_add(uint32_t *stream_id, score_stream_info_t *stream_)
{
    return 0;
}

int score_stream_delete(uint32_t stream_id, uint8_t dcp_id)
{
    return 0;
}

/**********************************************************************************
 *
 * Message ring
 *
 * There isn't one -- each VRQ raises its own interrupt. Only bit 8 (QSTAT)
 * is synthesised in the pending bitmask, since crossbow_vrq_avail() only
 * observes and can never clear a bit the way Runner's consuming
 * score_msg_ring_info_get() could. Every other source signals directly
 * instead: bits 0-7 via each SDR's push-mode handler, bit 9/BNL via its VRQ
 * notify calling bcm_score_bnl_wakeup().
 *
 **********************************************************************************/

int score_msg_ring_create(uint32_t ring_size)
{
    return 0;
}

int score_msg_ring_destroy(uint32_t ring_size)
{
    return 0;
}

int score_msg_ring_info_get(score_data_t *score_msg_info)
{
    uint32_t radio_idx;

    score_msg_info->pending_msg_bitmask = 0;
    score_msg_info->irq_cnt = 0;

    for (radio_idx = 0; radio_idx < SCORE_CROSSBOW_MAX_DHD_RADIO_IDX; radio_idx++)
    {
        bcm_async_queue_t *queue_p = score_qstat_wlan_dhd_queue[radio_idx];

        if (queue_p && bcm_async_queue_not_empty(queue_p))
        {
            score_msg_info->pending_msg_bitmask |= (1 << SCORE_MSG_QSTAT_ID);
        }
    }

    if (READ_ONCE(score_fhq_pending_g))
    {
        score_msg_info->pending_msg_bitmask |= (1 << SCORE_MSG_QSTAT_ID);
    }

    return (score_msg_info->pending_msg_bitmask) ? 0 : -1;
}

/**********************************************************************************
 *
 * Init
 *
 **********************************************************************************/

static bcmFun_t *get_hw_ts_g;

static inline uint32_t score_qstat_get_host_ts(void)
{
    if (!get_hw_ts_g)
        get_hw_ts_g = bcmFun_get(BCM_FUN_ID_PKT_TLM_HW_TS_GET);

    return (uint32_t)get_hw_ts_g(NULL);
}

static int score_qstat_wlan_nic_set_egress_ts(void *sob)
{
    score_hw_qstat_record_wlan_nic_t *rec_p = (score_hw_qstat_record_wlan_nic_t *)sob;

    rec_p->egress_ts = score_qstat_get_host_ts();

    return 0;
}

int score_hw_init(void)
{
    bcm_score_qstat_wlan_nic_set_egress_ts = score_qstat_wlan_nic_set_egress_ts;

    return 0;
}

extern int default_wlan_nic_set_egress_ts(void *sob);

void score_hw_destroy(void)
{
    bcm_score_qstat_wlan_nic_set_egress_ts = default_wlan_nic_set_egress_ts;

    /* VRQ deletes only queue teardown; module exit is process context, so
     * wait for it here rather than leave it running past its consumer. */
    crossbow_gpl_vrq_work_flush();
}
