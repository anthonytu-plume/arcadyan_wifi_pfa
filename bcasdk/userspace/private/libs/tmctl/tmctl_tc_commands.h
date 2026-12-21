#ifndef _TMCTL_TC_COMMANDS_H_
#define _TMCTL_TC_COMMANDS_H_

#include <stdint.h>
#include <linux/pkt_sched.h>
#include "tmctl_api.h"

#define TC_GPON_IDX_NONE     (-1)

/* TC batch buffer */
#define MAX_TC_BATCH_CMDS 128

#define TC_MAX_QUEUES        16
#define TC_HANDLE_LEN        16

/* One batch has to hold a whole qdisc tree.
 *
 * Worst case is TC_MAX_QUEUES queues each costing five commands - an HTB qdisc
 * and class for the queue shaper, then a GRED setup and two vq updates for
 * WRED - plus four for the root: the pon class, the HTB qdisc and class, and
 * the ETS. DPI adds an HTB qdisc/class, a secondary ETS, and up to
 * three GRED commands per service queue: 16 * 5 + 4 + 3 + 4 * 3 = 99.
 *
 * This has to hold rather than merely happen to: tc_batch_get_cmd() reacts to
 * a full batch by flushing it mid-tree, which commits a half-built hierarchy
 * and breaks the caller's atomicity assumption. Raise MAX_TC_BATCH_CMDS with
 * TC_MAX_QUEUES, or fix that path, rather than deleting this. */
#define TC_MAX_CMDS_PER_QUEUE 5
#define TC_MAX_CMDS_PER_ROOT  4
_Static_assert(TC_MAX_QUEUES * TC_MAX_CMDS_PER_QUEUE + TC_MAX_CMDS_PER_ROOT + 3 + 4 * 3
               <= MAX_TC_BATCH_CMDS,
               "a whole qdisc tree must fit in one tc batch");

/*
 * TC Handle major number allocation bases and offsets.
 * The QoS tree hierarchy is divided into levels:
 * - Level 1 (Root): The port or physical interface aggregate.
 * - Level 2 (LV2): Scheduler nodes (e.g., Strict Priority or WRR groups).
 * - Level 3 (LV3): Leaf classes or individual QoS queues.
 *
 * Each GPON TCONT is allocated a block of major numbers (TC_HANDLE_TCONT_BLOCK_SIZE)
 * to avoid collisions across its QoS queues. The bases for Level 2 (LV2) and
 * Level 3 (LV3) classes are separated by large gaps (0x4000 and 0x8000)
 * to comfortably support up to 1024 TCONTs without overlapping handles.
 */
#define TC_HANDLE_TCONT_BLOCK_SIZE 0x10
#define TC_HANDLE_HTB_BASE         0x2000
#define TC_HANDLE_LV2_BASE         0x4000
#define TC_HANDLE_LV3_BASE         0x8000

/* The driver's secondary ETS queue IDs start at the low byte of its major. */
#define TC_US_SQ_QUEUES            4
#define TC_US_SQ_OFFSET            100

static inline uint32_t tc_handle_get_us_sq(int gpon_idx)
{
   return (uint32_t)(0xa000 + ((gpon_idx + 1) << 8) + TC_US_SQ_OFFSET) << 16;
}

/* An HTB class on the spare band records which API queue owns DPI's settings. */
static inline uint32_t tc_handle_get_us_sq_parent(int qid, int gpon_idx)
{
   return tc_handle_get_us_sq(gpon_idx) - ((uint32_t)(qid + 1) << 16);
}

/* tmctl sizes queues and their RED/WRED thresholds in buffers of this many bytes,
 * the unit OMCI and the runner backend use too; the driver takes both in bytes.
 * tc_queueInfo_t stays in buffers, and the conversion is made where a value
 * crosses into or out of the kernel. */
#define TC_QSIZE_FACTOR      1536

#define TC_DFT_LIMIT         400000
/* RED/GRED thresholds are sent in bytes, so a packet is one buffer for the
 * EWMA weight computation. */
#define TC_DFT_AVPKT         TC_QSIZE_FACTOR

#ifndef KBPS_TO_BPS
#define KBPS_TO_BPS(kbps) ((kbps) * 1000ULL)
#define BPS_TO_KBPS(bps)  ((bps) / 1000ULL)
#endif

typedef uint32_t tc_handle_t;

static inline tc_handle_t tc_handle_get_root(void)
{
   return TC_H_MAKE(1 << 16, 0);
}

static inline tc_handle_t tc_handle_get_root_gpon(int gpon_idx)
{
   if (gpon_idx == TC_GPON_IDX_NONE)
      return TC_H_MAKE(1 << 16, 0);
   else
      return TC_H_MAKE(1 << 16, gpon_idx);
}

static inline tc_handle_t tc_handle_get_htb_qdisc_gpon(int gpon_idx)
{
   return TC_H_MAKE((TC_HANDLE_HTB_BASE + gpon_idx) << 16, 0);
}

static inline tc_handle_t tc_handle_get_htb_class_gpon(int gpon_idx)
{
   return TC_H_MAKE((TC_HANDLE_HTB_BASE + gpon_idx) << 16, 1);
}

static inline tc_handle_t tc_handle_get_ets_qdisc(int gpon_idx)
{
   if (gpon_idx == TC_GPON_IDX_NONE)
      return TC_H_MAKE(0x10 << 16, 0);
   else
      return TC_H_MAKE((0x10 + gpon_idx) << 16, 0);
}

static inline tc_handle_t tc_handle_get_ets_band(int qid, int gpon_idx)
{
   if (gpon_idx == TC_GPON_IDX_NONE)
      return TC_H_MAKE(0x10 << 16, qid);
   else
      return TC_H_MAKE((0x10 + gpon_idx) << 16, qid);
}

static inline tc_handle_t tc_handle_get_lv2(int qid, int gpon_idx)
{
   if (gpon_idx == TC_GPON_IDX_NONE)
      return TC_H_MAKE((TC_HANDLE_LV2_BASE + TC_HANDLE_TCONT_BLOCK_SIZE + qid) << 16, 0);
   else
      return TC_H_MAKE((TC_HANDLE_LV2_BASE + (TC_HANDLE_TCONT_BLOCK_SIZE * gpon_idx) + qid) << 16, 0);
}

static inline tc_handle_t tc_handle_get_lv3(int qid, int gpon_idx)
{
   if (gpon_idx == TC_GPON_IDX_NONE)
      return TC_H_MAKE((TC_HANDLE_LV3_BASE + TC_HANDLE_TCONT_BLOCK_SIZE + qid) << 16, 0);
   else
      return TC_H_MAKE((TC_HANDLE_LV3_BASE + (TC_HANDLE_TCONT_BLOCK_SIZE * gpon_idx) + qid) << 16, 0);
}

int tc_qsize_get(const char *ifname, int qid, int *qsize, int gpon_idx);

typedef enum { TC_ACT_ADD, TC_ACT_CHANGE, TC_ACT_DEL } tc_cmd_act_e;
typedef enum { TC_TYPE_HTB, TC_TYPE_ETS, TC_TYPE_RED, TC_TYPE_GRED, TC_TYPE_PIE, TC_TYPE_PON, TC_TYPE_UNSPEC } tc_cmd_type_e;

struct tc_cmd_htb { int is_offload; int rate_kbit; int ceil_kbit; int burst_bytes; int cburst_bytes; };
struct tc_cmd_ets { int strict_q_num; int quanta_len; int quanta[8]; int priomap_len; int priomap[16]; };
struct tc_cmd_red { int limit; unsigned int min; unsigned int max; int avpkt; };
struct tc_cmd_gred { int is_setup; int vqs; int default_vq; int vq; int limit; unsigned int min; unsigned int max; int avpkt; };

struct tc_command {
   int is_qdisc;
   tc_cmd_act_e act;
   char dev[32];
   tc_handle_t parent;
   tc_handle_t handle;
   tc_cmd_type_e type;
   union {
       struct tc_cmd_htb htb;
       struct tc_cmd_ets ets;
       struct tc_cmd_red red;
       struct tc_cmd_gred gred;
   } u;
};

typedef enum
{
   TC_DROP_NONE = 0,
   TC_DROP_RED,
   TC_DROP_WRED,
   TC_DROP_PI2
} tc_dropAlg_e;

typedef struct
{
   tc_dropAlg_e alg;
   uint32_t     loMin;
   uint32_t     loMax;
   uint32_t     hiMin;
   uint32_t     hiMax;
} tc_dropCfg_t;

typedef struct
{
   int          minRate;       /* kbps, 0 = no shaper */
   int          shapingRate;   /* kbps (ceil), 0 = no shaper */
   int          burstSize;     /* bytes, 0 = RDPA default */
} tc_shaperCfg_t;

typedef struct
{
   int             qid;
   tmctl_sched_e   schedMode;
   int             weight;
   int             qsize;
   int             priority;
   int             bestEffort;
   tc_shaperCfg_t  shaper;
   tc_dropCfg_t    drop;
} tc_queueInfo_t;

typedef struct
{
   int  rate;   /* kbps, 0 = unlimited */
   int  ceil;   /* kbps, 0 = unlimited */
   int  burst;  /* bytes, 0 = default */
} tc_portShaper_t;


#endif /* _TMCTL_TC_COMMANDS_H_ */
