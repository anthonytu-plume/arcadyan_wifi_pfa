/***********************************************************************
 *
 *  Copyright (c) 2026  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2026:proprietary:standard

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
************************************************************************/

/*
 * Linux tc (traffic control) platform backend for tmctl.
 *
 * Provides the _plat entry points for the traffic management operations that
 * tc takes over from the runner backend; the remaining ones keep the runner
 * implementation in tmctl_api_runner.c. Selected at build time by
 * BUILD_TMCTL_TC, which replaces tmctl_api_runner_tm.o with this file.
 *
 * The tree is built out of offloaded qdiscs: an htb root class carries the port
 * shaper, an ets qdisc below it carries the strict-priority / WRR bands, and a
 * red or gred qdisc under a band carries that queue's drop algorithm. Commands
 * are accumulated into a batch and pushed to the kernel over rtnetlink by
 * tmctl_tc_netlink.c; queue sizes and the commit of a tree go through the
 * driver's /sys/kernel/tc_egress interface.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <inttypes.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <linux/pkt_sched.h>
#include "os_defs.h"
#include "tmctl_api.h"
#include "tmctl_plat.h"
#include "rdpactl_api.h"
#include "bcm_ethswutils.h"
#include "tmctl_tc_commands.h"
#include "tmctl_tc_netlink.h"
#include "user_api.h"
#if defined(SUPPORT_US_SQ) && defined(TM_C_CODE)
#include <linux/kqoe.h>
#include <us_sq.h>
_Static_assert(TC_US_SQ_QUEUES == EG_PRIO_MAX + 1,
               "upstream service queue count must match DPI");
_Static_assert(TC_US_SQ_OFFSET == XRDP_US_SQ_OFFSET,
               "upstream service queue IDs must match DPI");
#endif

/* =========================================================================
 * Constants
 * ========================================================================= */


#define TC_GPON_IFNAME       "gpondef"
#define TC_EPON_IFNAME       "epon0"
#define TC_GPON_ROOT_HANDLE  "1:"

#define TC_SYSFS_ROOT        "/sys/kernel/tc_egress"
#define TC_SYSFS_QSIZE       TC_SYSFS_ROOT "/queue_config/size"
#define TC_SYSFS_QSIZE_DEF   TC_SYSFS_ROOT "/queue_config/get_def_size"
#define TC_SYSFS_QSIZE_GET   TC_SYSFS_ROOT "/queue_config/get_size"

#define IF_TYPE_ETH   0
#define IF_TYPE_GPON  2
#define IF_TYPE_EPON  3

/* =========================================================================
 * Internal data structures
 * ========================================================================= */


/* A batch of tc commands under construction.
 *
 * The adders do not report failure individually. The one thing that can go
 * wrong while a tree is being described - the batch filling up and its
 * mid-tree flush failing - raises b->err, after which every further add is a
 * no-op and tc_batch_run() discards the batch and returns -1. Builders can
 * therefore read as a straight-line declaration of the qdisc tree with a
 * single error check at the run, rather than one per command.
 *
 * Lives in the starting function's frame, not in static storage: a helper that
 * opens its own batch - tc_gpon_ensure_root() called from
 * tmctl_setPortShaper_plat() - then cannot disturb its caller's half-built
 * one, which the single shared batch this replaced relied on luck to avoid.
 *
 * About 20 KB each. Three can be live at once, on
 * tmctl_setPortShaper_plat -> tc_gpon_teardown_and_rebuild ->
 * tc_rebuild_port -> tc_gpon_ensure_root. */
struct tc_batch {
   struct tc_command cmds[MAX_TC_BATCH_CMDS];
   int count;
   int err;
};

/* Map a tmctl queue id onto the ETS band that carries it.
 *
 * EPON DPoE: the LLID's egress_tm keeps the MPCP control queue on slot 0, so the
 * enet driver derives the RDPA queue id of every other band as band - 1
 * (runner_pon_tc_fix_queue_id()). A data queue qid therefore lives on band
 * qid + 1, and that is the band we have to address: what the DPoE datapath looks
 * up is the RDPA queue id, not the slot - the pbit-to-queue table resolves it
 * through rdpa_egress_tm_queue_info_get() and the CPU tx path passes the packet
 * mark's q_prio straight through as x.wan.queue_id. Writing band qid instead
 * would land the size/drop/shaper on the queue one slot below the one carrying
 * the traffic, and band qid + 8 would land it on an idle slot altogether. */
static int tc_get_band_idx(tmctl_devType_e devType, int qid)
{
   if (devType == TMCTL_DEV_EPON)
   {
      rdpa_epon_mode eponMode = rdpa_epon_none;
      if (rdpaCtl_get_epon_mode(&eponMode) == 0 && eponMode == rdpa_epon_dpoe)
      {
         return qid + 1;
      }
   }
   return qid;
}

static void tc_batch_reset(struct tc_batch *b)
{
   b->count = 0;
   b->err = 0;
}

static int tc_batch_run(struct tc_batch *b);

static struct tc_command *tc_batch_get_cmd(struct tc_batch *b)
{
   if (b->err)
       return NULL;

   if (b->count >= MAX_TC_BATCH_CMDS) {
       if (tc_batch_run(b) != 0) {
           /* tc_batch_run() has already reset, so raise the flag after it. */
           tmctl_error("tc batch full and the mid-tree flush failed");
           b->err = 1;
           return NULL;
       }
   }
   return &b->cmds[b->count++];
}

/* Claim the next batch slot and fill the header every tc command shares.
 * Returns NULL when the batch is full, which each caller turns into -1.
 *
 * The payload union cmd->u is deliberately not cleared: a slot can be reused
 * after a mid-tree flush, and each adder writes exactly the members its type
 * implies, as they all did when they open-coded this. */
static struct tc_command *tc_batch_new(struct tc_batch *b, int is_qdisc,
                                       tc_cmd_act_e act, const char *dev,
                                       tc_handle_t parent, tc_handle_t handle,
                                       tc_cmd_type_e type)
{
   struct tc_command *cmd = tc_batch_get_cmd(b);

   if (!cmd)
      return NULL;

   cmd->is_qdisc = is_qdisc;
   cmd->act = act;
   snprintf(cmd->dev, sizeof(cmd->dev), "%s", dev ? dev : "");
   cmd->parent = parent;
   cmd->handle = handle;
   cmd->type = type;

   return cmd;
}

static void tc_batch_add_htb_qdisc(struct tc_batch *b, const char *dev, tc_handle_t parent, tc_handle_t handle)
{
   struct tc_command *cmd = tc_batch_new(b, 1, TC_ACT_ADD, dev, parent, handle, TC_TYPE_HTB);

   if (!cmd) return;
   cmd->u.htb.is_offload = 1;
}

static void tc_batch_add_htb_class(struct tc_batch *b, tc_cmd_act_e act, const char *dev, tc_handle_t parent, tc_handle_t classid, int rate_kbit, int ceil_kbit, int burst_bytes, int cburst_bytes)
{
   struct tc_command *cmd = tc_batch_new(b, 0, act, dev, parent, classid, TC_TYPE_HTB);

   if (!cmd) return;
   cmd->u.htb.is_offload = 0;
   cmd->u.htb.rate_kbit = rate_kbit;
   cmd->u.htb.ceil_kbit = ceil_kbit;
   cmd->u.htb.burst_bytes = burst_bytes;
   cmd->u.htb.cburst_bytes = cburst_bytes;
}

static void tc_batch_add_ets(struct tc_batch *b, tc_cmd_act_e act, const char *dev, tc_handle_t parent, tc_handle_t handle, int strict_q_num, int quanta_len, const int *quanta, int priomap_len, const int *priomap)
{
   struct tc_command *cmd = tc_batch_new(b, 1, act, dev, parent, handle, TC_TYPE_ETS);
   int i;

   if (!cmd) return;
   cmd->u.ets.strict_q_num = strict_q_num;
   cmd->u.ets.quanta_len = quanta_len > 8 ? 8 : quanta_len;
   for (i = 0; i < cmd->u.ets.quanta_len; i++) cmd->u.ets.quanta[i] = quanta[i];
   cmd->u.ets.priomap_len = priomap_len > 16 ? 16 : priomap_len;
   for (i = 0; i < cmd->u.ets.priomap_len; i++) cmd->u.ets.priomap[i] = priomap[i];
}

static void tc_batch_add_red(struct tc_batch *b, tc_cmd_act_e act, const char *dev, tc_handle_t parent, tc_handle_t handle, int limit, unsigned int min, unsigned int max, int avpkt)
{
   struct tc_command *cmd = tc_batch_new(b, 1, act, dev, parent, handle, TC_TYPE_RED);

   if (!cmd) return;
   cmd->u.red.limit = limit;
   cmd->u.red.min = min;
   cmd->u.red.max = max;
   cmd->u.red.avpkt = avpkt;
}

static void tc_batch_add_gred_setup(struct tc_batch *b, tc_cmd_act_e act, const char *dev, tc_handle_t parent, tc_handle_t handle, int vqs, int default_vq)
{
   struct tc_command *cmd = tc_batch_new(b, 1, act, dev, parent, handle, TC_TYPE_GRED);

   if (!cmd) return;
   cmd->u.gred.is_setup = 1;
   cmd->u.gred.vqs = vqs;
   cmd->u.gred.default_vq = default_vq;
}

static void tc_batch_add_gred_vq(struct tc_batch *b, tc_cmd_act_e act, const char *dev, tc_handle_t parent, tc_handle_t handle, int vq, int limit, unsigned int min, unsigned int max, int avpkt)
{
   struct tc_command *cmd = tc_batch_new(b, 1, act, dev, parent, handle, TC_TYPE_GRED);

   if (!cmd) return;
   cmd->u.gred.is_setup = 0;
   cmd->u.gred.vq = vq;
   cmd->u.gred.limit = limit;
   cmd->u.gred.min = min;
   cmd->u.gred.max = max;
   cmd->u.gred.avpkt = avpkt;
}

static void tc_batch_add_pie(struct tc_batch *b, tc_cmd_act_e act, const char *dev, tc_handle_t parent, tc_handle_t handle)
{
   tc_batch_new(b, 1, act, dev, parent, handle, TC_TYPE_PIE);
}

static void tc_batch_add_pon(struct tc_batch *b, int is_qdisc, const char *dev, tc_handle_t parent, tc_handle_t handle)
{
   tc_batch_new(b, is_qdisc, TC_ACT_ADD, dev, parent, handle, TC_TYPE_PON);
}

static void tc_batch_del(struct tc_batch *b, int is_qdisc, const char *dev, tc_handle_t parent, tc_handle_t handle)
{
   tc_batch_new(b, is_qdisc, TC_ACT_DEL, dev, parent, handle, TC_TYPE_UNSPEC);
}

/* Batch the drop qdisc for one queue as `handle` under `parent`. RED is a single
 * qdisc; WRED is a 2-VQ GRED, vq0 taking the low thresholds and vq1 the high
 * ones. PI2 is a single PIE qdisc with the kernel defaults: the driver offloads
 * it as rdpa_tm_drop_alg_pi2 and takes none of its parameters (enet_setup_pie()).
 * Any other algorithm needs no qdisc - the band's own tail-drop applies, and
 * nothing is batched.
 *
 * `act` applies to the qdisc-creating command (the RED or PIE qdisc, or the GRED
 * setup). TC_ACT_ADD maps to NLM_F_EXCL|NLM_F_CREATE, so it fails with -EEXIST
 * on a queue that already has a drop qdisc; TC_ACT_CHANGE maps to
 * NLM_F_REPLACE, which fails with -ENOENT when there is nothing to replace.
 * A caller building a fresh queue passes ADD; one updating a live queue tries
 * CHANGE and falls back to ADD - see tc_gpon_set_drop_alg().
 *
 * The GRED vq updates are always CHANGE: they replace virtual queues inside the
 * qdisc the setup command has just created or replaced, so ADD there would
 * collide with that same handle.
 *
 * The thresholds are in buffers, like the queue size, and go to the kernel in
 * bytes: the driver hands them to RDPA unchanged and compares them with the
 * queue size, which tc_qsize_set() writes in bytes. The netlink loader scales
 * them back.
 *
 * See tc_drop_handles() for how callers pick the (parent, handle) pair. */
static void tc_batch_add_drop(struct tc_batch *b, tc_cmd_act_e act, const char *dev, tc_handle_t parent,
                              tc_handle_t handle, const tc_dropCfg_t *drop)
{
   if (drop->alg == TC_DROP_RED)
   {
      tc_batch_add_red(b, act, dev, parent, handle, TC_DFT_LIMIT,
                       drop->loMin * TC_QSIZE_FACTOR, drop->loMax * TC_QSIZE_FACTOR,
                       TC_DFT_AVPKT);
   }
   else if (drop->alg == TC_DROP_WRED)
   {
      tc_batch_add_gred_setup(b, act, dev, parent, handle, 2, 0);

      tc_batch_add_gred_vq(b, TC_ACT_CHANGE, dev, parent, handle, 0, TC_DFT_LIMIT,
                           drop->loMin * TC_QSIZE_FACTOR, drop->loMax * TC_QSIZE_FACTOR,
                           TC_DFT_AVPKT);

      tc_batch_add_gred_vq(b, TC_ACT_CHANGE, dev, parent, handle, 1, TC_DFT_LIMIT,
                           drop->hiMin * TC_QSIZE_FACTOR, drop->hiMax * TC_QSIZE_FACTOR,
                           TC_DFT_AVPKT);
   }
   else if (drop->alg == TC_DROP_PI2)
   {
      tc_batch_add_pie(b, act, dev, parent, handle);
   }
}

static int tc_batch_run(struct tc_batch *b)
{
   int ret;

   /* Something failed while the tree was being described, so what is queued is
    * a partial hierarchy. Throw it away rather than apply half of it. */
   if (b->err)
   {
       tc_batch_reset(b);
       return -1;
   }

   if (b->count == 0)
       return 0;

   ret = tc_netlink_batch_run(b->cmds, b->count);

   tc_batch_reset(b);
   return ret;
}

/* Write `in` to a tc_egress sysfs node. When `out` is non-NULL, also read the
 * node's answer back into it, NUL-terminated and at most outsz - 1 bytes.
 *
 * The read variant opens O_RDWR and rewinds between the write and the read:
 * these nodes answer the request just written rather than holding static
 * content. `in` is fully consumed before `out` is touched, so callers may pass
 * the same buffer for both. */
static int tc_sysfs_rw(const char *path, const char *in, char *out, size_t outsz)
{
   int fd, n;

   fd = open(path, out ? O_RDWR : O_WRONLY);
   if (fd < 0)
   {
      tmctl_error("open %s failed", path);
      return -1;
   }

   n = write(fd, in, strlen(in));
   if (n < 0)
   {
      tmctl_error("write %s failed", path);
      close(fd);
      return -1;
   }

   if (out)
   {
      lseek(fd, 0, SEEK_SET);
      memset(out, 0, outsz);
      n = read(fd, out, outsz - 1);
      if (n < 0)
      {
         tmctl_error("read %s failed", path);
         close(fd);
         return -1;
      }
   }

   close(fd);
   return 0;
}

static int tc_sysfs_write(const char *path, const char *data)
{
   return tc_sysfs_rw(path, data, NULL, 0);
}

#define TC_CMD_BUF_SZ        512

/* Shell out one /sbin/tc command. printf-style, so pass built strings as
 * run_cmd("%s", cmd) rather than as the format. */
static int run_cmd(const char *fmt, ...)
{
   char buf[TC_CMD_BUF_SZ];
   va_list ap;
   int rc;

   va_start(ap, fmt);
   vsnprintf(buf, sizeof(buf), fmt, ap);
   va_end(ap);

   tmctl_debug("TC run: %s", buf);
   rc = system(buf);
   if (rc)
      tmctl_error("system() failed rc=%d: %s", rc, buf);

   return rc;
}

/* Drop the port's root qdisc and everything under it, tolerating "there is no
 * root qdisc" - the callers use this both to clear a port before rebuilding and
 * to roll back a half-built tree.
 *
 * Still shells out to /sbin/tc while the rest of the file speaks netlink. Not
 * converted to tc_batch_del() because the two are not equivalent: this matches
 * on the parent alone and so removes whatever qdisc is at the root, whereas
 * tc_batch_del(&batch, 1, ifname, TC_H_ROOT, tc_handle_get_root()) also pins the
 * handle, and would silently do nothing to a root qdisc some other component
 * installed under a different one. */
static int tc_root_teardown(const char *ifname)
{
   return run_cmd("tc qdisc del dev %s parent root 2>/dev/null || true", ifname);
}

static int tc_ifname_is_dpoe(const char *ifname)
{
   rdpa_epon_mode eponMode = rdpa_epon_none;

   return ifname && !strcmp(ifname, TC_EPON_IFNAME) &&
          (rdpaCtl_get_epon_mode(&eponMode) == 0) && (eponMode == rdpa_epon_dpoe);
}

/* "init" tells the driver to create the RDPA scheduler this tree describes and bind
 * it, replacing whatever the owner had; "modify" tells it to reconfigure the one
 * already bound.
 *
 * A DPoE LLID is no different. Its scheduler is created with the LLID by
 * rdpa_cmd_llid_tm_set(), and rdpa_cmd_llid_control_queue_set() puts the MPCP control
 * queue in slot 0 of it - the queue this link's OAM upstream runs on - but the tc tree
 * describes that queue too (band 0, see tc_dpoe_ctrl_qsize_set()), so a replacement
 * scheduler carries it. Rebinding re-applies the per-queue enables in
 * llid_attr_egress_tm_write(), so the control channel survives the swap. */
static int tc_config_apply(const char *ifname, int init)
{
   tmctl_debug("Apply %s qconf on %s", init ? "init" : "modify", ifname);
   return tc_sysfs_write(init ? TC_SYSFS_ROOT "/init" : TC_SYSFS_ROOT "/modify",
                         ifname);
}

/* Bound a DPoE queue's size.
 *
 * The queue-size profile resolves EPON to 2728 buffers (~4.19 MB) for every queue -
 * tmctl_getIfacePriorityQueueSize() keys the table by priority and the EPON entry has
 * a single element, so all eight data queues get the same value - and a DPoE link
 * puts all of them on one upstream scheduler. Measured on 968880O_EPON with all eight
 * provisioned and loaded: the five lowest sit pinned at their own 4.19 MB threshold,
 * ~23 MB in flight, and admission stops being priority-aware - the top-priority queue
 * discarded 250389 packets while holding 28 of them. Bounding a queue to 1 MB keeps
 * the worst case at 8 MB and strict priority holds.
 *
 * Enforced in the one place every queue-size write passes through, because there are
 * several writers and they do not share a path: the rebuild and in-place-change paths
 * write the whole band array, while the OAM enables and disables an individual queue
 * by setting its size directly (OamDpoeBridge.c -> tmctl_setQueueSize ->
 * tmctl_setQueueSize_plat). Bounding the array alone left that writer unbounded,
 * and it runs last.
 *
 * qsize -1 means "use the driver's default" and is passed through - the driver
 * resolves it, and a DPoE band that reaches that state is one nobody provisioned. */
#define TC_DPOE_MAX_QSIZE    ((1024 * 1024) / TC_QSIZE_FACTOR)  /* 682 buffers, 1047552 bytes */

static int tc_qsize_set(const char *ifname, int qid, int qsize,
                           int gpon_idx)
{
   tc_handle_t handle;
   char buf[128];
   int ret;

   if (qsize > TC_DPOE_MAX_QSIZE && tc_ifname_is_dpoe(ifname))
      qsize = TC_DPOE_MAX_QSIZE;

   handle = tc_handle_get_ets_band(qid, gpon_idx);
   snprintf(buf, sizeof(buf), "%s %x:%x %d", ifname, TC_H_MAJ(handle) >> 16, TC_H_MIN(handle), qsize == -1 ? -1 : qsize * TC_QSIZE_FACTOR);
   ret = tc_sysfs_write(TC_SYSFS_QSIZE, buf);
   return ret;
}

/* Read one queue's size back, in 1536-byte buffers. Not static: the netlink
 * config loader fills qinfo[].qsize with it. */
int tc_qsize_get(const char *ifname, int qid, int *qsize, int gpon_idx)
{
   tc_handle_t handle = tc_handle_get_ets_band(qid, gpon_idx);
   char buf[128];

   snprintf(buf, sizeof(buf), "%s %x:%x -s", ifname, TC_H_MAJ(handle) >> 16,
            TC_H_MIN(handle));

   if (tc_sysfs_rw(TC_SYSFS_QSIZE_GET, buf, buf, sizeof(buf)))
      return -1;

   if (sscanf(buf, "%d", qsize) != 1)
   {
      tmctl_error("no queue size in reply from %s", TC_SYSFS_QSIZE_GET);
      return -1;
   }

   if (*qsize != -1)
      *qsize /= TC_QSIZE_FACTOR;

   return 0;
}

/* Band 0 of a DPoE ETS is the MPCP control queue, and it is not ours.
 *
 * The driver prunes: tc_rdpa_egress_tm_queues_modify() deletes every queue slot the
 * tree does not claim, so band 0 has to be in the tree or the control queue is
 * deleted out from under a live link. But the tree also has to describe it with the
 * values rdpa_cmd_llid_control_queue_set() programmed, or the modify path rewrites
 * the queue it was meant to leave alone. tc_rdpa_egress_queue_changed() compares
 * before writing, so re-stating the same drop threshold makes the whole band a
 * no-op. Everything else already lines up: runner_pon_tc_fix_queue_id() maps band 0
 * to RDPA_EPON_CONTROL_QUEUE_ID, and with no shaper or drop qdisc under the band the
 * weight, drop algorithm and thresholds all come out as the PON stack left them.
 *
 * Written in bytes, unscaled, and past the per-queue clamp: this is not a data queue
 * whose size we get to pick. 16384 is not a whole number of 1536-byte buffers, so
 * going through tc_qsize_set() could not reproduce it exactly. */
#define TC_DPOE_CTRL_BAND        0
#define TC_DPOE_CTRL_QSIZE_BYTES 16384   /* rdpa_cmd_llid_control_queue_set() */

static int tc_dpoe_ctrl_qsize_set(const char *ifname, int gpon_idx)
{
   tc_handle_t handle = tc_handle_get_ets_band(TC_DPOE_CTRL_BAND, gpon_idx);
   char buf[128];

   snprintf(buf, sizeof(buf), "%s %x:%x %d", ifname, TC_H_MAJ(handle) >> 16,
            TC_H_MIN(handle), TC_DPOE_CTRL_QSIZE_BYTES);
   return tc_sysfs_write(TC_SYSFS_QSIZE, buf);
}



static int tc_qsize_def_get(const char *ifname, int prio, int *qsize,
                               int if_type)
{
   char buf[128];
   uint32_t speed = 0;

   if (if_type == IF_TYPE_ETH)
   {
      if (bcm_phy_speed_get(ifname, 1, &speed))
      {
         tmctl_error("bcm_phy_speed_get failed for %s", ifname);
         return -1;
      }
   }

   snprintf(buf, sizeof(buf), "%d %u %d", if_type, speed, prio);

   if (tc_sysfs_rw(TC_SYSFS_QSIZE_DEF, buf, buf, sizeof(buf)))
      return -1;

   if (sscanf(buf, "%d", qsize) != 1)
   {
      tmctl_error("no default qsize in reply from %s", TC_SYSFS_QSIZE_DEF);
      return -1;
   }

   if (*qsize != -1)
      *qsize /= TC_QSIZE_FACTOR;

   return 0;
}

/* Split qinfo[0..qnum-1] into the leading strict-priority band region and the
 * WRR band region that follows it. Only queues with a non-zero qsize count as
 * configured.
 *
 * First WRR wins: as soon as one configured WRR queue exists it ends the SP
 * region (sp_num becomes that queue's index) and the WRR region runs from it
 * to the last configured WRR queue, so any SP queue at a higher index is
 * folded into the WRR region rather than extending sp_num. With no WRR queue
 * at all, sp_num is the highest configured SP index + 1 and wrr_num is 0. */
static void tc_count_sched(const tc_queueInfo_t *qinfo, int qnum,
                           int *sp_num, int *wrr_num)
{
   int first_wrr = -1, last_wrr = -1;
   int i;

   *sp_num = 0;
   *wrr_num = 0;

   for (i = 0; i < qnum; i++)
   {
      if (qinfo[i].schedMode == TMCTL_SCHED_SP && qinfo[i].qsize != 0)
         *sp_num = i + 1;
      if (qinfo[i].schedMode == TMCTL_SCHED_WRR && qinfo[i].qsize != 0)
      {
         if (first_wrr < 0) first_wrr = i;
         last_wrr = i;
      }
   }

   if (first_wrr >= 0)
   {
      *sp_num = first_wrr;
      *wrr_num = last_wrr - first_wrr + 1;
   }
}

/* Build the ETS parameters for the sp_num + wrr_num bands of qinfo: the strict
 * band count, one quantum per WRR band (weight <= 0 normalised to 1), and an
 * identity priomap - band i at pbit slot i - of length equal to the band count.
 * Shared by the create and the in-place change path, so an ETS change cannot
 * move a queue to a slot other than the one the create put it in.
 *
 * Never reorder the priomap by qinfo priority, and never pad it to a fixed 16
 * entries: tc_netlink_gpon_config_load() reads a queue's priority back as the
 * position that queue occupies in the priomap, so either one feeds a bogus
 * priority back in on the next round and can map a queue to band 15, which RDPA
 * rejects (queue index >= num_queues), leaving the egress_tm uncreated - the
 * null-egress_tm / unmapped-DS-queue failure of SWBCACPE-71906.
 *
 * The enet driver derives the egress_tm from the priomap, so under an identity
 * map queue i is scheduled at slot i; on DPoE the control queue takes slot 0
 * and q0..q7 slots 1..8, per tc_get_band_idx(). */
static void tc_build_ets_params(const tc_queueInfo_t *qinfo, int sp_num,
                                int wrr_num, struct tc_cmd_ets *out)
{
   int band_num = sp_num + wrr_num;
   int i;

   memset(out, 0, sizeof(*out));

   if (band_num > 16)
      band_num = 16;

   out->strict_q_num = sp_num;

   for (i = sp_num; i < sp_num + wrr_num && out->quanta_len < 8; i++)
   {
      int w = qinfo[i].weight;
      if (w <= 0) w = 1;
      out->quanta[out->quanta_len++] = w;
   }

   out->priomap_len = band_num;
   for (i = 0; i < band_num; i++)
      out->priomap[i] = i;

   for (i = 0; i < band_num; i++)
   {
      if (!qinfo[i].bestEffort)
         continue;
      /* A subsidiary replaces its attachment queue. Give it a spare band
       * instead of removing the ordinary best-effort queue. */
      if (wrr_num)
         out->quanta[out->quanta_len++] = qinfo[i].weight > 0 ? qinfo[i].weight : 1;
      else
         out->strict_q_num++;
      out->priomap[out->priomap_len++] = band_num;
      break;
   }
}

/* Where a queue's drop qdisc sits. With a per-queue shaper the HTB layer owns
 * the lv2 handle, so the drop qdisc hangs below it as lv3; without one there is
 * no HTB layer and the drop qdisc hangs straight off the ETS band, itself
 * taking the lv2 handle. Both the rebuild path and the single-queue
 * tc_gpon_set_drop_alg() must agree on this or the latter addresses a qdisc
 * that is not there. */
static void tc_drop_handles(int qid, int gpon_idx, int has_shaper,
                            tc_handle_t *parent, tc_handle_t *handle)
{
   if (has_shaper)
   {
      *parent = tc_handle_get_lv2(qid, gpon_idx);
      *handle = tc_handle_get_lv3(qid, gpon_idx);
   }
   else
   {
      *parent = tc_handle_get_ets_band(qid, gpon_idx);
      *handle = tc_handle_get_lv2(qid, gpon_idx);
   }
}

/* Emit the per-queue shaper and drop qdiscs for the first band_num bands of
 * qinfo. See tc_drop_handles() for where each queue's drop qdisc lands.
 *
 * gpon_idx picks the handle block: TC_GPON_IDX_NONE for a plain ETH port, the
 * tcont/LLID index otherwise. That is the only difference between the ETH and
 * per-tcont paths - the handle getters take the index and treat
 * TC_GPON_IDX_NONE as "no PON block".
 *
 * Commands are batched only; the caller runs tc_batch_run(). */
static void tc_emit_queue_shaper_drop(struct tc_batch *b, const char *ifname,
                                      const tc_queueInfo_t *qinfo,
                                      int band_num, int gpon_idx)
{
   int i;

   for (i = 0; i < band_num; i++)
   {
      const tc_queueInfo_t *q = &qinfo[i];
      int has_shaper = (q->shaper.minRate > 0 || q->shaper.shapingRate > 0);
      tc_handle_t drop_parent, drop_handle;

      tmctl_debug("tc queue %d gpon_idx=%d shaper minRate=%d shapingRate=%d burstSize=%d",
                  i, gpon_idx, q->shaper.minRate, q->shaper.shapingRate,
                  q->shaper.burstSize);

      if (has_shaper)
      {
         tc_handle_t ets_q_handle = tc_handle_get_ets_band(i, gpon_idx);
         tc_handle_t lv2_handle = tc_handle_get_lv2(i, gpon_idx);

         tc_batch_add_htb_qdisc(b, ifname, ets_q_handle, lv2_handle);

         tc_batch_add_htb_class(b, TC_ACT_ADD, ifname, lv2_handle, lv2_handle,
                                q->shaper.minRate < 0 ? 0 : q->shaper.minRate,
                                q->shaper.shapingRate < 0 ? 0 : q->shaper.shapingRate,
                                q->shaper.burstSize,
                                q->shaper.burstSize);
      }

      tc_drop_handles(i, gpon_idx, has_shaper, &drop_parent, &drop_handle);
      tc_batch_add_drop(b, TC_ACT_ADD, ifname, drop_parent, drop_handle, &q->drop);
   }

   for (i = 0; i < band_num; i++)
   {
      const tc_queueInfo_t *q = &qinfo[i];
      tc_handle_t svc = tc_handle_get_us_sq(gpon_idx);
      tc_handle_t marker = tc_handle_get_us_sq_parent(i, gpon_idx);
      int priomap[TC_US_SQ_QUEUES] = {0, 1, 2, 3};
      int has_shaper = q->shaper.minRate > 0 || q->shaper.shapingRate > 0;
      int j;

      if (!q->bestEffort)
         continue;
      /* The class handle preserves the API parent for netlink readback.
       * Mirror its shaper; otherwise >= 100 Gbit disables the limiter. */
      tc_batch_add_htb_qdisc(b, ifname,
                             tc_handle_get_ets_band(band_num, gpon_idx), marker);
      tc_batch_add_htb_class(b, TC_ACT_ADD, ifname, marker, marker | 1,
                             has_shaper ? (q->shaper.minRate > 0 ? q->shaper.minRate : 0) : 100000000,
                             has_shaper ? (q->shaper.shapingRate > 0 ? q->shaper.shapingRate : 0) : 200000000,
                             q->shaper.burstSize, q->shaper.burstSize);
      tc_batch_add_ets(b, TC_ACT_ADD, ifname, marker | 1, svc,
                       TC_US_SQ_QUEUES, 0, NULL, TC_US_SQ_QUEUES, priomap);
      for (j = 0; j < TC_US_SQ_QUEUES; j++)
         tc_batch_add_drop(b, TC_ACT_ADD, ifname, svc | j,
                           svc + ((j + 1) << 16), &q->drop);
      break;
   }
}

static int tc_us_sq_sizes(const char *ifname, int gpon_idx,
                           const tc_queueInfo_t *qinfo, int qnum)
{
   int i, j;
   char buf[128];

   for (i = 0; i < qnum; i++)
   {
      if (!qinfo[i].bestEffort)
         continue;
      for (j = 0; j < TC_US_SQ_QUEUES; j++)
      {
         snprintf(buf, sizeof(buf), "%s %x:%x %d", ifname,
                  tc_handle_get_us_sq(gpon_idx) >> 16, j,
                  qinfo[i].qsize == -1 ? -1 : qinfo[i].qsize * TC_QSIZE_FACTOR);
         if (tc_sysfs_write(TC_SYSFS_QSIZE, buf))
            return -1;
      }
   }
   return 0;
}

/* Resolve virtual Ethernet interfaces to the netdev owning their TM. GPON can
 * offload an Ethernet tree at port level; EPON needs the explicit port-policy
 * translation in tc_ctx_get(), rather than an HTB root on epon0. Never reinterpret
 * ethIf as eponIf/gponIf: those union members hold LLID/T-CONT IDs, not a name. */
static const char *tc_get_eth_ifname(const char *ifname)
{
   tmctl_devType_e devType = TMCTL_DEV_ETH;
   char *oifname = NULL;

   if (!ifname)
      return NULL;

   rdpactl_get_dev_type_by_ifname(&devType, &oifname, ifname);
   return oifname;
}

static const char *tc_get_ifname(tmctl_devType_e devType, tmctl_if_t *if_p)
{
   if (devType == TMCTL_DEV_ETH && if_p)
      return tc_get_eth_ifname(if_p->ethIf.ifname);
   if (devType == TMCTL_DEV_EPON)
      return TC_EPON_IFNAME;
   if (devType == TMCTL_DEV_GPON)
      return TC_GPON_IFNAME;
   return NULL;
}

static int tc_get_pon_idx(tmctl_devType_e devType, tmctl_if_t *if_p)
{
   int idx = TC_GPON_IDX_NONE;
   if (devType == TMCTL_DEV_GPON && if_p)
      idx = if_p->gponIf.tcontid + 1;
   else if (devType == TMCTL_DEV_EPON && if_p)
      idx = if_p->eponIf.llid + 1;
   
   if (idx != TC_GPON_IDX_NONE) {
      tmctl_debug("tc_get_pon_idx: devType=%d base_id=%d mapped_idx=%d", 
                  devType, 
                  (devType == TMCTL_DEV_GPON) ? if_p->gponIf.tcontid : if_p->eponIf.llid,
                  idx);
   }
   return idx;
}

static int tc_gpon_ensure_root(const char *ifname)
{
   struct tc_batch batch;
   int found = tc_netlink_has_root(ifname, TC_GPON_ROOT_HANDLE, "pon");
   tmctl_debug("tc_gpon_ensure_root: ifname=%s found=%d", ifname, found);

   if (found < 0 && found != -EEXIST)
      return -1;

   if (found == 1)
   {
      return 0;
   }

   /* GPON HGU port configuration legitimately uses an HTB root in CAR
    * mode. Explicit T-CONT configuration switches to a PON tree. Both
    * roots use handle 1:, so checking the handle alone would submit PON
    * classes to HTB, which rejects them for missing TCA_HTB_PARMS.
    * Replace the old port tree before creating the per-T-CONT hierarchy. */
   if (found == -EEXIST && tc_root_teardown(ifname))
      return -1;

   tc_batch_reset(&batch);
   tc_batch_add_pon(&batch, 1, ifname, TC_H_ROOT, tc_handle_get_root());
   if (tc_batch_run(&batch))
      return -1;

   /* This is the port's own root node with no PON children under it yet, so
    * runner_pon_tc_config_egress_tm() finds nothing to configure and no scheduler is
    * touched - the apply exists to move the new root out of EGRESS_NODE_NEW, which is
    * what lets every later round be a modify. */
   if (tc_config_apply(ifname, 1))
   {
      tc_root_teardown(ifname);
      return -1;
   }
   return 0;
}

/* Build a port's whole qdisc tree: root attachment, the port or tcont shaper,
 * the ETS scheduler, then the per-queue shapers and drop qdiscs, and finally
 * the queue sizes and the offload.
 *
 * gpon_idx is TC_GPON_IDX_NONE for a plain ETH port and the tcont/LLID index
 * otherwise. Everything from the ETS down is identical on both; only the root
 * attachment and the port-shaper defaults differ, in the one branch below.
 *
 * Those defaults are deliberately left different rather than reconciled: ETH
 * falls back to 100/200 gbit for "no shaper", a PON to 1 gbit, and picking one
 * would change how an unshaped port is rate-limited. */
static int tc_rebuild_port(const char *ifname, int gpon_idx,
                           tc_queueInfo_t *qinfo, int qnum,
                           tc_portShaper_t *port_shaper)
{
   struct tc_batch batch;
   int is_pon = (gpon_idx != TC_GPON_IDX_NONE);
   tc_handle_t phandle;
   tc_handle_t ets_handle = tc_handle_get_ets_qdisc(gpon_idx);
   tc_handle_t ets_parent;
   int ret;
   int i;
   int sp_num, wrr_num;
   int rate = 0;
   int ceil = 0;
   int burst = 0;

   if (qnum <= 0)
      return 0;

   tc_count_sched(qinfo, qnum, &sp_num, &wrr_num);

   if ((sp_num + wrr_num) == 0)
      return 0;

   if (port_shaper) {
      rate = port_shaper->rate;
      ceil = port_shaper->ceil;
      burst = port_shaper->burst;
   }

   tmctl_debug("tc_rebuild_port ifname=%s idx=%d qnum=%d sp_num=%d wrr_num=%d port_rate=%d port_ceil=%d port_burst=%d", ifname, gpon_idx, qnum, sp_num, wrr_num, rate, ceil, burst);

   /* The port's own root has to exist, and to have been applied once, before a
    * tcont can hang off it - see tc_gpon_ensure_root(). */
   if (is_pon && tc_gpon_ensure_root(ifname))
      return -1;

   tc_batch_reset(&batch);

   if (is_pon)
   {
      phandle = tc_handle_get_root_gpon(gpon_idx);
      ets_parent = phandle;

      /* Per-tcont pon class under root: e.g. classid 1:<idx> */
      tc_batch_add_pon(&batch, 0, ifname, tc_handle_get_root(), phandle);

      /* EPON always gets the HTB layer, with a default rate when no caller set
       * one; GPON only when there is a shaper to express. */
      if (rate > 0 || ceil > 0 ||
          (ifname && strcmp(ifname, TC_EPON_IFNAME) == 0))
      {
         tc_handle_t htb_q_handle = tc_handle_get_htb_qdisc_gpon(gpon_idx);
         tc_handle_t htb_c_handle = tc_handle_get_htb_class_gpon(gpon_idx);

         if (ceil <= rate) ceil = rate > 0 ? rate : 1000000;
         if (rate == 0) rate = 1000000;

         tc_batch_add_htb_qdisc(&batch, ifname, phandle, htb_q_handle);
         tc_batch_add_htb_class(&batch, TC_ACT_ADD, ifname, htb_q_handle,
                                htb_c_handle, rate, ceil, burst, burst);

         ets_parent = htb_c_handle;
      }
   }
   else
   {
      /* ETH: the root HTB qdisc is the tree, and its class is the port shaper,
       * so the HTB layer is unconditional and the ETS hangs off it. */
      phandle = tc_handle_get_root();
      ets_parent = phandle;

      tc_batch_add_htb_qdisc(&batch, ifname, TC_H_ROOT, phandle);

      if (rate == 0 && ceil == 0) {
         rate = 100000000; /* 100gbit */
         ceil = 200000000; /* 200gbit */
      } else if (ceil <= rate) {
         ceil = 200000000; /* 200gbit */
      }

      tc_batch_add_htb_class(&batch, TC_ACT_ADD, ifname, phandle, phandle,
                             rate, ceil, burst, burst);
   }

   {
      struct tc_cmd_ets ets;

      tc_build_ets_params(qinfo, sp_num, wrr_num, &ets);

      tc_batch_add_ets(&batch, TC_ACT_ADD, ifname, ets_parent, ets_handle,
                       ets.strict_q_num, ets.quanta_len, ets.quanta,
                       ets.priomap_len, ets.priomap);
   }

   /* Per-queue shaper and drop */
   tc_emit_queue_shaper_drop(&batch, ifname, qinfo, sp_num + wrr_num, gpon_idx);

   ret = tc_batch_run(&batch);
   if (ret)
      return ret;

   /* Band 0 carries the control queue on DPoE and no caller provisions it, so state
    * it here - see tc_dpoe_ctrl_qsize_set(). Never true for an ETH ifname. */
   if (tc_ifname_is_dpoe(ifname) && tc_dpoe_ctrl_qsize_set(ifname, gpon_idx))
      return -1;

   /* Queue sizes go through sysfs, and only after the queues exist. */
   for (i = 0; i < sp_num + wrr_num; i++)
   {
      if (qinfo[i].qsize > 0)
      {
         ret = tc_qsize_set(ifname, i, qinfo[i].qsize, gpon_idx);
         if (ret)
            return ret;
      }
   }

   /* Offload to hardware */
   if (tc_us_sq_sizes(ifname, gpon_idx, qinfo, qnum))
      return -1;
   return tc_config_apply(ifname, 1);
}

static int tc_gpon_teardown_tcont(const char *ifname, int gpon_idx,
                                     int apply)
{
   struct tc_batch batch;
   tc_handle_t phandle = tc_handle_get_root_gpon(gpon_idx);
   tc_handle_t htb_q_handle = tc_handle_get_htb_qdisc_gpon(gpon_idx);
   tc_handle_t htb_c_handle = tc_handle_get_htb_class_gpon(gpon_idx);
   tc_handle_t ets_handle = tc_handle_get_ets_qdisc(gpon_idx);

   tc_batch_reset(&batch);

   /* Delete the per-tcont ETS qdisc from both possible parents */
   tc_batch_del(&batch, 1, ifname, htb_c_handle, ets_handle);
   tc_batch_del(&batch, 1, ifname, phandle, ets_handle);
   /* Delete the HTB class */
   tc_batch_del(&batch, 0, ifname, htb_q_handle, htb_c_handle);
   /* Delete the HTB qdisc */
   tc_batch_del(&batch, 1, ifname, phandle, htb_q_handle);
   /* Delete the per-tcont pon class */
   tc_batch_del(&batch, 0, ifname, tc_handle_get_root(), phandle);

   tc_batch_run(&batch);

   if (apply)
      tc_config_apply(ifname, 0);

   return 0;
}

/* In-place ETS update: uses "tc qdisc change" on the existing ETS qdisc
 * instead of deleting and recreating it. This preserves the RDPA TM object
 * and avoids the destroy/recreate churn that corrupts SP scheduling.
 *
 * Returns 0 on success, -1 on failure (caller should fall back to full
 * teardown+rebuild).
 */
static int tc_gpon_change_ets(const char *ifname, int gpon_idx,
                              tc_queueInfo_t *qinfo, int qnum)
{
   struct tc_batch batch;
   int ret;
   int i;
   int sp_num, wrr_num;

   tmctl_debug("tc_gpon_change_ets ifname=%s gpon_idx=%d qnum=%d", ifname, gpon_idx, qnum);

   if (qnum <= 0)
      return -1;

   tc_count_sched(qinfo, qnum, &sp_num, &wrr_num);

   if ((sp_num + wrr_num) == 0)
      return -1;

   tc_handle_t htb_c_handle = tc_handle_get_htb_class_gpon(gpon_idx);
   tc_handle_t phandle = tc_handle_get_root_gpon(gpon_idx);
   tc_handle_t ets_handle = tc_handle_get_ets_qdisc(gpon_idx);
   tc_handle_t ets_parent = phandle;
   
   /* If HTB class exists, use it as parent */
   tc_queueInfo_t dummy_qinfo[TC_MAX_QUEUES];
   int dummy_qnum;
   tc_portShaper_t dummy_ps;
   memset(&dummy_ps, 0, sizeof(dummy_ps));
   if (tc_netlink_gpon_config_load(ifname, gpon_idx, dummy_qinfo, &dummy_qnum, &dummy_ps) == 0) {
       int is_epon = 0;
       if (ifname && strcmp(ifname, TC_EPON_IFNAME) == 0)
           is_epon = 1;
       if (dummy_ps.rate > 0 || dummy_ps.ceil > 0 || is_epon) {
           ets_parent = htb_c_handle;
       }
   }

   tc_batch_reset(&batch);

   {
      struct tc_cmd_ets ets;

      tc_build_ets_params(qinfo, sp_num, wrr_num, &ets);

      /* "change" the existing ETS in-place — no class delete, no RDPA TM destruction */
      tc_batch_add_ets(&batch, TC_ACT_CHANGE, ifname, ets_parent, ets_handle,
                       ets.strict_q_num, ets.quanta_len, ets.quanta,
                       ets.priomap_len, ets.priomap);
   }

   ret = tc_batch_run(&batch);
   if (ret)
   {
      return -1;
   }

   /* As in tc_rebuild_port(): band 0 is the DPoE control queue. */
   if (tc_ifname_is_dpoe(ifname) && tc_dpoe_ctrl_qsize_set(ifname, gpon_idx))
      return -1;

   for (i = 0; i < sp_num + wrr_num; i++)
   {
      if (qinfo[i].qsize > 0)
      {
         ret = tc_qsize_set(ifname, i, qinfo[i].qsize, gpon_idx);
         if (ret)
         {
            return -1;
         }
      }
   }

   if (tc_us_sq_sizes(ifname, gpon_idx, qinfo, qnum))
      return -1;
   ret = tc_config_apply(ifname, 0);
   if (ret)
      return -1;

   return 0;
}

/* Reduce a DPoE LLID to its control queue, in place: an ETS of one band, which is
 * band 0. The driver's modify path deletes every queue slot the tree stops claiming
 * (tc_rdpa_egress_tm_queues_modify()), so this clears the data queues and leaves
 * slot 0 alone - the same end state as reset_shared_root() in tmctl_bdmf_rdpa.c,
 * which is what the RDPA backend does here and describes as "remove all queues
 * except the control queue".
 *
 * This is what portTmInit and portTmUninit mean for DPoE. The OAM calls both of them
 * on a live link - OamDpoeUpQueueConfig() inits every link before provisioning it, and
 * DpoeUpQueueClean() uninits every link on the way in - so both are kept to a modify:
 * the control queue is all that is left either way, and there is nothing to gain from
 * replacing the scheduler to say so.
 *
 * Returns 0 also when there is no ETS to change: nothing has been provisioned, so
 * there is nothing to clear. */
static int tc_dpoe_reset_to_control(const char *ifname, int gpon_idx)
{
   struct tc_batch batch;
   tc_handle_t htb_c_handle = tc_handle_get_htb_class_gpon(gpon_idx);
   tc_handle_t ets_handle = tc_handle_get_ets_qdisc(gpon_idx);
   int priomap_arr[1] = {0};
   tc_queueInfo_t qinfo[TC_MAX_QUEUES];
   tc_portShaper_t ps;
   int qnum;

   memset(&ps, 0, sizeof(ps));
   if (tc_netlink_gpon_config_load(ifname, gpon_idx, qinfo, &qnum, &ps) || qnum <= 0)
   {
      tmctl_debug("DPoE: llid idx=%d has no ETS to reset", gpon_idx);
      return 0;
   }

   tc_batch_reset(&batch);

   /* The HTB class is always the ETS parent on EPON - tc_rebuild_port() adds
    * that layer unconditionally there, with a default rate when no shaper is set. */
   tc_batch_add_ets(&batch, TC_ACT_CHANGE, ifname, htb_c_handle, ets_handle,
                    1, 0, NULL, 1, priomap_arr);

   if (tc_batch_run(&batch))
      return -1;

   if (tc_dpoe_ctrl_qsize_set(ifname, gpon_idx))
      return -1;

   return tc_config_apply(ifname, 0);
}

static int tc_gpon_teardown_and_rebuild(const char *ifname, int gpon_idx,
                                        tc_queueInfo_t *qinfo, int qnum,
                                        tc_portShaper_t *port_shaper)
{
   int ret;
   int i;
   int old_qnum = 0;
   tc_queueInfo_t old_qinfo[TC_MAX_QUEUES];
   tc_portShaper_t old_ps;
   int old_sp_num, old_wrr_num;
   int new_sp_num, new_wrr_num;

   memset(&old_ps, 0, sizeof(old_ps));

   /* Try in-place ETS update first — avoids destroying the RDPA TM */
   if (qnum > 0 && tc_netlink_gpon_config_load(ifname, gpon_idx, old_qinfo, &old_qnum, &old_ps) == 0)
   {
      tc_count_sched(old_qinfo, old_qnum, &old_sp_num, &old_wrr_num);
      tc_count_sched(qinfo, qnum, &new_sp_num, &new_wrr_num);

      if (old_qnum == qnum && old_sp_num == new_sp_num && old_wrr_num == new_wrr_num)
      {
         int need_rebuild = 0;
         
         if (port_shaper) {
            if (old_ps.rate != port_shaper->rate || old_ps.ceil != port_shaper->ceil) {
               need_rebuild = 1;
            }
         }

         /* priority is not comparable on DPoE, so it is not compared there. The two
          * sides come from different places: old_qinfo's priority is the position the
          * band occupies in the read-back priomap (tmctl_tc_netlink.c), while
          * qinfo's is the caller's own priority as tc_qinfo_from_tmctl() stored it -
          * for DPoE, MAX_DPOE_PORT_Q_NUM-1-qid. They never agree, so comparing them
          * forces need_rebuild on every round and turns each provisioning step into
          * a full teardown. That was latent while a DPoE ETS was padded to 16 bands:
          * old_qnum was always 16 and never matched qnum, so this block was
          * unreachable. With the band count now tracking the queues it is reachable.
          *
          * Left in place for GPON, which has no test coverage here to justify a
          * behaviour change - the same mismatch is arguably latent there too. */
         int cmp_priority = !tc_ifname_is_dpoe(ifname);

         for (i = 0; i < qnum && !need_rebuild; i++)
         {
            if (old_qinfo[i].weight != qinfo[i].weight ||
                old_qinfo[i].bestEffort != qinfo[i].bestEffort ||
                (cmp_priority && old_qinfo[i].priority != qinfo[i].priority) ||
                old_qinfo[i].shaper.shapingRate != qinfo[i].shaper.shapingRate ||
                old_qinfo[i].shaper.minRate != qinfo[i].shaper.minRate ||
                old_qinfo[i].shaper.burstSize != qinfo[i].shaper.burstSize ||
                old_qinfo[i].drop.alg != qinfo[i].drop.alg ||
                old_qinfo[i].drop.loMin != qinfo[i].drop.loMin ||
                old_qinfo[i].drop.loMax != qinfo[i].drop.loMax ||
                old_qinfo[i].drop.hiMin != qinfo[i].drop.hiMin ||
                old_qinfo[i].drop.hiMax != qinfo[i].drop.hiMax)
            {
               need_rebuild = 1;
               break;
            }
         }

         if (!need_rebuild)
         {
            if (tc_gpon_change_ets(ifname, gpon_idx, qinfo, qnum) == 0)
            {
               return 0;
            }
         }
      }
      else if (old_qnum > 0 && ifname && strcmp(ifname, TC_EPON_IFNAME) == 0)
      {
         /* EPON(LLID)-ONLY in-place band-count change.
          * Band count changed but ETS exists.  Use in-place TC_ACT_CHANGE to
          * avoid teardown+rebuild: that path creates EGRESS_NODE_NEW nodes
          * while the RDPA scheduler is still associated with the LLID (the
          * LLID holds a bdmf reference so bdmf_destroy() doesn't clear it),
          * causing runner_tc_modify_egress_tm() to reject the subsequent
          * modify with EGRESS_NODE_NEW.  In-place change keeps the ETS
          * parent in CONF state so the runner modify path succeeds.
          * Skip when the port-shaper presence changes — that requires
          * adding/removing the HTB layer (tc_gpon_change_ets can't do it).
          *
          * GPON is intentionally EXCLUDED from this branch: its driver's
          * modify path always rejects a num_queues change
          * (port_runner_validate_modify_egress_tm -> rc=-22), so the in-place
          * attempt here can only fail and add teardown/rebuild churn.  For
          * GPON we fall straight through to teardown+rebuild (pre-patch
          * behavior). */
         int ps_changed = 0;

         if (port_shaper) {
            if (old_ps.rate != port_shaper->rate || old_ps.ceil != port_shaper->ceil) {
               ps_changed = 1;
            }
         } else if (old_ps.rate > 0 || old_ps.ceil > 0) {
            /* This branch is EPON-only, so the EPON default shaper that
             * tc_rebuild_port() installs when no caller set one does not
             * count as a change. */
            if (!(old_ps.rate == 1000000 && old_ps.ceil == 1000000))
               ps_changed = 1;
         }

         if (!ps_changed)
         {
            if (tc_gpon_change_ets(ifname, gpon_idx, qinfo, qnum) == 0)
            {
               return 0;
            }
         }
      }
   }

   /* Fall back to full teardown + rebuild when in-place change fails
    * (e.g. first time creation when no ETS exists yet).
    */
   /* "No queues" is not a teardown on DPoE - it is the control-only state, reached in
    * place. Everything about the LLID's ETS that a teardown would remove has to
    * survive: it is the tree the driver modifies the LLID's own scheduler against.
    *
    * A rebuild still tears the tree down first, because tc_rebuild_port() adds
    * the ETS rather than replacing it. That gap is survivable - the driver preserves
    * the scheduler across it (runner_tc_remove_egress_tm_node()) and the rebuild ends
    * in a modify, not a create - and it is not announced to the driver until then,
    * since the teardown runs with apply off. */
   if (tc_ifname_is_dpoe(ifname) && qnum <= 0)
   {
      if (tc_dpoe_reset_to_control(ifname, gpon_idx))
      {
         tmctl_error("DPoE: llid idx=%d reset to control failed", gpon_idx);
         return -1;
      }
      return 0;
   }

   tc_gpon_teardown_tcont(ifname, gpon_idx, (qnum <= 0) ? 1 : 0);

   if (qnum <= 0)
   {
      return 0;
   }

   ret = tc_rebuild_port(ifname, gpon_idx, qinfo, qnum, port_shaper);

   /* If rebuild fails halfway through, clean up the half-created T-CONT to prevent null egress_tm */
   if (ret != 0)
   {
      /* On DPoE that cleanup is the control-only state, not an empty tree: applying
       * an empty one would tell the driver nothing, leaving the scheduler holding
       * whatever half-built configuration the failed rebuild wrote. */
      if (tc_ifname_is_dpoe(ifname))
         tc_dpoe_reset_to_control(ifname, gpon_idx);
      else
         tc_gpon_teardown_tcont(ifname, gpon_idx, 1);
   }
   return ret;
}

/* Convert one queue between the tc view (tc_queueInfo_t) and the tmctl API view
 * (tmctl_queueCfg_t). Between them these cover every tc_queueInfo_t member
 * except drop, which has its own converters below.
 *
 * Only the _to_tmctl direction memsets its destination, and that asymmetry is
 * deliberate. tmctl_setQueueCfg_plat() loads the port's live configuration into
 * qinfo[] and then calls _from_tmctl() to overlay the caller's queue onto one
 * slot, so drop - the single member not written here - has to survive as the
 * loader read it back. Adding a memset would clear the queue's drop algorithm
 * on every set-queue-config call. */
static void tc_qinfo_to_tmctl(const tc_queueInfo_t *src,
                              tmctl_queueCfg_t *dst)
{
   memset(dst, 0, sizeof(*dst));
   dst->qid                     = src->qid;
   dst->priority                = src->priority;
   dst->bestEffort              = src->bestEffort;
   dst->qsize                   = src->qsize;
   dst->weight                  = src->weight;
   dst->schedMode               = src->schedMode;
   dst->shaper.shapingRate      = src->shaper.shapingRate;
   dst->shaper.minRate          = src->shaper.minRate;
   dst->shaper.shapingBurstSize = src->shaper.burstSize;
}

static void tc_qinfo_from_tmctl(const tmctl_queueCfg_t *src,
                                tc_queueInfo_t *dst)
{
   dst->qid                = src->qid;
   dst->priority           = src->priority;
   dst->bestEffort         = src->bestEffort;
   dst->qsize              = src->qsize;
   dst->weight             = src->weight;
   dst->schedMode          = src->schedMode;
   dst->shaper.shapingRate = src->shaper.shapingRate;
   dst->shaper.minRate     = src->shaper.minRate;
   dst->shaper.burstSize   = src->shaper.shapingBurstSize;
}

/* Convert a queue's drop configuration between the tc view (tc_dropCfg_t) and
 * the tmctl API view (tmctl_queueDropAlg_t). Only RED, WRED and PI2 survive the
 * round trip; every other tmctl algorithm maps to TC_DROP_NONE going in and
 * comes back out as TMCTL_DROP_DT. PI2 carries no thresholds.
 *
 * Neither direction needs to preserve anything, unlike the queue pair above:
 * _from_tmctl assigns all five tc_dropCfg_t members on every branch, so
 * it has no need of a memset, and _to_tmctl memsets because tmctl_queueDropAlg_t
 * carries per-algorithm fields it does not otherwise touch. */
static void tc_drop_from_tmctl(const tmctl_queueDropAlg_t *src,
                               tc_dropCfg_t *dst)
{
   switch (src->dropAlgorithm)
   {
   case TMCTL_DROP_RED:
      dst->alg   = TC_DROP_RED;
      dst->loMin = src->dropAlgLo.redMinThreshold;
      dst->loMax = src->dropAlgLo.redMaxThreshold;
      dst->hiMin = 0;
      dst->hiMax = 0;
      break;
   case TMCTL_DROP_WRED:
      dst->alg   = TC_DROP_WRED;
      dst->loMin = src->dropAlgLo.redMinThreshold;
      dst->loMax = src->dropAlgLo.redMaxThreshold;
      dst->hiMin = src->dropAlgHi.redMinThreshold;
      dst->hiMax = src->dropAlgHi.redMaxThreshold;
      break;
   case TMCTL_DROP_PI2:
      dst->alg   = TC_DROP_PI2;
      dst->loMin = 0;
      dst->loMax = 0;
      dst->hiMin = 0;
      dst->hiMax = 0;
      break;
   default:
      dst->alg   = TC_DROP_NONE;
      dst->loMin = 0;
      dst->loMax = 0;
      dst->hiMin = 0;
      dst->hiMax = 0;
      break;
   }
}

static void tc_drop_to_tmctl(const tc_dropCfg_t *src,
                             tmctl_queueDropAlg_t *dst)
{
   memset(dst, 0, sizeof(*dst));
   switch (src->alg)
   {
   case TC_DROP_RED:
      dst->dropAlgorithm = TMCTL_DROP_RED;
      dst->dropAlgLo.redMinThreshold = src->loMin;
      dst->dropAlgLo.redMaxThreshold = src->loMax;
      break;
   case TC_DROP_WRED:
      dst->dropAlgorithm = TMCTL_DROP_WRED;
      dst->dropAlgLo.redMinThreshold = src->loMin;
      dst->dropAlgLo.redMaxThreshold = src->loMax;
      dst->dropAlgHi.redMinThreshold = src->hiMin;
      dst->dropAlgHi.redMaxThreshold = src->hiMax;
      break;
   case TC_DROP_PI2:
      dst->dropAlgorithm = TMCTL_DROP_PI2;
      break;
   default:
      dst->dropAlgorithm = TMCTL_DROP_DT;
      break;
   }
}

/* =========================================================================
 * Teardown + rebuild wrapper
 * ========================================================================= */

static int tc_teardown_and_rebuild(const char *ifname,
                                   tc_queueInfo_t *qinfo, int qnum,
                                   tc_portShaper_t *port_shaper)
{
   /* Teardown (ignore error if no root qdisc) */
   tc_root_teardown(ifname);

   if (qnum <= 0)
      return 0;

   return tc_rebuild_port(ifname, TC_GPON_IDX_NONE, qinfo, qnum, port_shaper);
}

/* =========================================================================
 * Entry-point context
 * ========================================================================= */

/* Everything the _plat entry points need to recover from (devType, if_p): the
 * interface name, whether this is a PON tcont/LLID, and the handle-block index
 * to address it by - TC_GPON_IDX_NONE for a plain ETH port, which is what lets
 * the load and rebuild paths below take one shape for both.
 *
 * epon_port distinguishes an ETH/VEIP port policy translated into
 * CTC/CUC data LLIDs from an explicit per-LLID API call. */
typedef struct {
   tmctl_devType_e devType;
   const char     *ifname;
   int             pon_idx;
   int             is_pon;
   int             epon_port;
   int             epon_dynamic;
} tc_ctx_t;

#define TC_CTC_DATA_QUEUES 8
#define TC_CTC_LAST_LLID   7

/* Dynamic CTC/CUC uses data LLID 1 for all eight queues, with identity band/QID
 * mapping. Static CTC/CUC: LLIDs 1..6 have one data queue each. LLID 7 has q7 on
 * band 0 and q6 on band 1 (runner_pon_tc_fix_queue_id()). Class minor equals
 * the RDPA LLID index; unlike the explicit LLID API, no +1 belongs here. */
static int tc_ctc_llid(int qid, int dynamic)
{
   return dynamic ? 1 : (qid < 6 ? qid + 1 : TC_CTC_LAST_LLID);
}

static int tc_ctc_band(int qid, int dynamic)
{
   return dynamic ? qid : (qid == 6 ? 1 : 0);
}

static int tc_ctc_qid(int llid, int band, int dynamic)
{
   return dynamic ? band : (llid == TC_CTC_LAST_LLID ? 7 - band : llid - 1);
}

static int tc_ctc_bands(int llid, int dynamic)
{
   return dynamic ? TC_CTC_DATA_QUEUES : (llid == TC_CTC_LAST_LLID ? 2 : 1);
}

static int tc_ctc_data_enable(int llid, int enable)
{
#ifdef LLID_OBJECT
   bdmf_object_handle obj = 0;
   rdpa_llid_type type;
   int rc = rdpa_llid_get(llid, &obj);

   if (rc)
   {
      tmctl_error("Failed to get CTC/CUC data LLID %d, rc=%d", llid, rc);
      return rc;
   }
   rc = rdpa_llid_type_get(obj, &type);
   if (!rc && type != rdpa_llid_data_only)
      rc = -1;
   if (!rc)
      rc = rdpa_llid_data_enable_set(obj, enable);
   bdmf_put(obj);
   if (rc)
      tmctl_error("Failed to %s CTC/CUC data LLID %d, rc=%d",
                  enable ? "enable" : "disable", llid, rc);
   return rc;
#else
   (void)llid;
   (void)enable;
   return -1;
#endif
}

/* Refuse incompatible trees rather than overwrite another client's policy.
 * The generic netlink loader tolerates failed sysfs size reads, so repeat the
 * reads here and propagate failure before reconstructing the port policy. */
static int tc_ctc_load_llid(const char *ifname, int llid,
                            tc_queueInfo_t *queues, int *count, int dynamic)
{
   tc_portShaper_t ps;
   int band;

   if (tc_netlink_gpon_config_load(ifname, llid, queues, count, &ps))
      return -1;
   if (*count && (*count != tc_ctc_bands(llid, dynamic) ||
                  ps.rate > 0 || ps.ceil > 0))
      goto incompatible;
   for (band = 0; band < *count; band++)
   {
      if (queues[band].schedMode != TMCTL_SCHED_SP ||
          queues[band].shaper.minRate > 0 || queues[band].shaper.shapingRate > 0 ||
          queues[band].drop.alg != TC_DROP_NONE)
         goto incompatible;
      if (tc_qsize_get(ifname, band, &queues[band].qsize, llid))
         return -1;
   }
   return 0;

incompatible:
   tmctl_error("%s LLID %d has an incompatible %s CTC/CUC tree",
               ifname, llid, dynamic ? "dynamic" : "static");
   return -1;
}

/* Reconstruct the logical port policy from TC, so different TMCTL processes
 * and later calls see the same configuration without a process-local cache. */
static int tc_ctc_port_load(const char *ifname, tc_queueInfo_t *qinfo, int *qnum,
                             tc_portShaper_t *ps, int dynamic)
{
   tc_queueInfo_t queues[TC_MAX_QUEUES];
   int llid, band, count;

   memset(qinfo, 0, sizeof(*qinfo) * TC_MAX_QUEUES);
   memset(ps, 0, sizeof(*ps));
   *qnum = 0;
   for (llid = 1; llid <= (dynamic ? 1 : TC_CTC_LAST_LLID); llid++)
   {
      if (tc_ctc_load_llid(ifname, llid, queues, &count, dynamic))
         return -1;
      for (band = 0; band < count; band++)
      {
         int qid = tc_ctc_qid(llid, band, dynamic);
         if (queues[band].qsize == 0)
            continue; /* disabled partner of q6/q7, or a deleted queue */
         qinfo[qid] = queues[band];
         qinfo[qid].qid = qid;
         qinfo[qid].priority = TC_CTC_DATA_QUEUES - 1 - qid;
         if (*qnum <= qid)
            *qnum = qid + 1;
      }
   }
   return 0;
}

static int tc_ctc_port_reset(const char *ifname, int dynamic)
{
   struct tc_batch batch;
   tc_queueInfo_t queues[TC_MAX_QUEUES];
   int llid, count;

   /* Remove only represented data subtrees. In particular, never touch LLID 0
    * or delete the PON root that another EPON client may also be using. */
   for (llid = 1; llid <= (dynamic ? 1 : TC_CTC_LAST_LLID); llid++)
   {
      if (tc_ctc_load_llid(ifname, llid, queues, &count, dynamic))
         return -1;
      if (!count)
         continue;
      if (tc_ctc_data_enable(llid, 0))
         return -1;
      tc_batch_reset(&batch);
      tc_batch_del(&batch, 1, ifname, tc_handle_get_root_gpon(llid), tc_handle_get_ets_qdisc(llid));
      tc_batch_del(&batch, 0, ifname, tc_handle_get_root(), tc_handle_get_root_gpon(llid));
      if (tc_batch_run(&batch))
         return -1;
   }
   return 0;
}

/* Use ETS directly below each data LLID, with a fixed band count. Dynamic
 * CTC/CUC gets all eight bands on LLID 1 from the first queue addition, so
 * later additions need only update sizes, preserving the RDPA scheduler.
 * Static CTC/CUC gets both bands of LLID 7 even when only q6 or q7 exists.
 * Unconfigured bands have size zero. This port-policy implementation supports
 * SP/tail drop without shaping; the static kernel validator requires it. */
static int tc_ctc_port_apply(const char *ifname, const tc_queueInfo_t *qinfo,
                              const tc_portShaper_t *ps, int dynamic)
{
   struct tc_batch batch;
   tc_queueInfo_t old[TC_MAX_QUEUES];
   unsigned int created = 0;
   unsigned int represented = 0;
   int llid, band, count, qid, ret = -1;
   int last_llid = dynamic ? 1 : TC_CTC_LAST_LLID;

   /* Per-LLID limits cannot express one aggregate port shaper. Do not silently
    * multiply a requested port rate by the number of data LLIDs. */
   if (ps->rate > 0 || ps->ceil > 0)
   {
      tmctl_error("CTC/CUC port-policy shaping is not supported");
      return -1;
   }
   for (qid = 0; qid < TC_MAX_QUEUES; qid++)
   {
      if (qinfo[qid].qsize == 0)
         continue;
      if (qid >= TC_CTC_DATA_QUEUES || qinfo[qid].schedMode != TMCTL_SCHED_SP ||
          qinfo[qid].shaper.minRate > 0 || qinfo[qid].shaper.shapingRate > 0 ||
          qinfo[qid].drop.alg != TC_DROP_NONE)
      {
         tmctl_error("CTC/CUC port policy requires qid 0..7, SP and tail drop without shaping (qid=%d)", qid);
         return -1;
      }
   }
   if (tc_gpon_ensure_root(ifname))
      return -1;

   for (llid = 1; llid <= last_llid; llid++)
   {
      int bands = tc_ctc_bands(llid, dynamic);
      int active = 0;
      int priomap[TC_CTC_DATA_QUEUES];

      for (band = 0; band < bands; band++)
      {
         priomap[band] = band;
         active |= qinfo[tc_ctc_qid(llid, band, dynamic)].qsize != 0;
      }
      if (tc_ctc_load_llid(ifname, llid, old, &count, dynamic))
         goto out;
      if (!active && !count)
         continue;
      represented |= 1U << llid;
      if (!count)
      {
         tc_batch_reset(&batch);
         tc_batch_add_pon(&batch, 0, ifname, tc_handle_get_root(), tc_handle_get_root_gpon(llid));
         /* Track partial construction too, so a failed ETS add is cleaned up. */
         created |= 1U << llid;
         tc_batch_add_ets(&batch, TC_ACT_ADD, ifname, tc_handle_get_root_gpon(llid),
                          tc_handle_get_ets_qdisc(llid), bands, 0, NULL, bands, priomap);
         if (tc_batch_run(&batch))
            goto out;
      }
      for (band = 0; band < bands; band++)
      {
         const tc_queueInfo_t *q = &qinfo[tc_ctc_qid(llid, band, dynamic)];

         /* Write zero too: newly created ETS bands otherwise have default size. */
         if (tc_qsize_set(ifname, band, q->qsize, llid))
            goto out;
      }
   }
   ret = tc_config_apply(ifname, created != 0);
   if (!ret)
   {
      /* The Runner port attach enables all data LLIDs. A per-LLID TC attach
       * only preserves their previous enable state, initially disabled. */
      for (llid = 1; llid <= last_llid; llid++)
      {
         int active = 0;
         if (!(represented & (1U << llid)))
            continue;
         for (band = 0; band < tc_ctc_bands(llid, dynamic); band++)
            active |= qinfo[tc_ctc_qid(llid, band, dynamic)].qsize != 0;
         /* The TC tree has been committed. Keep it on an enable failure so
          * retrying does not destroy a successfully configured scheduler. */
         if (tc_ctc_data_enable(llid, active))
            return -1;
      }
   }
out:
   if (ret)
   {
      /* Do not leave NEW/incomplete children to poison subsequent applies. */
      for (llid = 1; llid <= last_llid; llid++)
      {
         if (!(created & (1U << llid)))
            continue;
         tc_batch_reset(&batch);
         tc_batch_del(&batch, 1, ifname, tc_handle_get_root_gpon(llid), tc_handle_get_ets_qdisc(llid));
         tc_batch_del(&batch, 0, ifname, tc_handle_get_root(), tc_handle_get_root_gpon(llid));
         tc_batch_run(&batch);
      }
   }
   return ret;
}

/* TMCTL_UNSUPPORTED for a device this backend does not drive, TMCTL_ERROR when
 * the interface name cannot be resolved, TMCTL_SUCCESS with ctx filled in. */
static tmctl_ret_e tc_ctx_get(tmctl_devType_e devType, tmctl_if_t *if_p,
                              tc_ctx_t *ctx)
{
   if (devType != TMCTL_DEV_ETH && devType != TMCTL_DEV_GPON &&
       devType != TMCTL_DEV_EPON)
      return TMCTL_UNSUPPORTED;

   memset(ctx, 0, sizeof(*ctx));
   ctx->devType = devType;
   ctx->is_pon  = (devType == TMCTL_DEV_GPON || devType == TMCTL_DEV_EPON);
   ctx->ifname  = tc_get_ifname(devType, if_p);
   ctx->pon_idx = tc_get_pon_idx(devType, if_p);

   if (!ctx->ifname)
      return TMCTL_ERROR;

   if (devType == TMCTL_DEV_ETH && !strcmp(ctx->ifname, TC_EPON_IFNAME))
   {
      rdpa_epon_mode mode = rdpa_epon_none;
      if (rdpaCtl_get_epon_mode(&mode))
         return TMCTL_ERROR;
      if (mode != rdpa_epon_ctc && mode != rdpa_epon_cuc &&
          mode != rdpa_epon_ctc_dyn && mode != rdpa_epon_cuc_dyn)
      {
         tmctl_error("EPON port policy requires CTC/CUC, mode=%d", mode);
         return TMCTL_ERROR;
      }
      ctx->epon_port = 1;
      ctx->epon_dynamic = (mode == rdpa_epon_ctc_dyn || mode == rdpa_epon_cuc_dyn);
      tmctl_debug("EPON port policy on %s: mode=%d (%s CTC/CUC)",
                  ctx->ifname, mode, ctx->epon_dynamic ? "dynamic" : "static");
   }

   return TMCTL_SUCCESS;
}

/* Read the port's current tree. One call for both paths: the loader keys off
 * pon_idx, which is TC_GPON_IDX_NONE on ETH. */
static int tc_ctx_load(const tc_ctx_t *c, tc_queueInfo_t *qinfo, int *qnum,
                       tc_portShaper_t *ps)
{
   if (c->epon_port)
      return tc_ctc_port_load(c->ifname, qinfo, qnum, ps, c->epon_dynamic);
   if (tc_netlink_gpon_config_load(c->ifname, c->pon_idx, qinfo, qnum, ps))
   {
      tmctl_error("netlink config load failed for %s idx=%d", c->ifname,
                  c->pon_idx);
      return -1;
   }
   return 0;
}

static int tc_ctx_band_idx(const tc_ctx_t *c, int qid)
{
   if (c->epon_port && (qid < 0 || qid >= TC_CTC_DATA_QUEUES))
      return -1;
   return tc_get_band_idx(c->devType, qid);
}

static int tc_ctx_supports_us_sq(const tc_ctx_t *c)
{
#if defined(SUPPORT_US_SQ) && defined(TM_C_CODE)
   bdmf_object_handle port = 0;
   bdmf_boolean is_wan = 0;
   int ret;

   if (c->epon_port || c->pon_idx > 94)
      return 0;
   if (c->is_pon)
      return 1;
   if (rdpactl_get_port_by_name(c->ifname, &port))
      return 0;
   ret = rdpa_port_is_wan_get(port, &is_wan);
   bdmf_put(port);
   return !ret && is_wan;
#else
   (void)c;
   return 0;
#endif
}

/* Drop the port's whole tree - the tcont/LLID subtree on a PON, the root qdisc
 * on ETH. Used when the last queue goes away. */
static int tc_ctx_teardown(const tc_ctx_t *c)
{
   if (c->epon_port)
      return tc_ctc_port_reset(c->ifname, c->epon_dynamic);
   else if (c->is_pon)
      return tc_gpon_teardown_tcont(c->ifname, c->pon_idx, 1);
   else
      return tc_root_teardown(c->ifname);
}

/* Apply qinfo/ps to the port. The two builders still differ in how the root is
 * attached, so this stays a dispatch rather than one call. */
static int tc_ctx_apply(const tc_ctx_t *c, tc_queueInfo_t *qinfo, int qnum,
                        tc_portShaper_t *ps)
{
   int i, parents = 0, sp_num, wrr_num, supports_us_sq;

   if (c->epon_port)
      return tc_ctc_port_apply(c->ifname, qinfo, ps, c->epon_dynamic);

   supports_us_sq = tc_ctx_supports_us_sq(c);
   for (i = 0; i < qnum; i++)
   {
      if (!supports_us_sq)
         qinfo[i].bestEffort = 0;
      parents += !!qinfo[i].bestEffort;
   }
   tc_count_sched(qinfo, qnum, &sp_num, &wrr_num);
   if (parents > 1 || (parents &&
       (sp_num + wrr_num >= TC_MAX_QUEUES || wrr_num >= 8)))
      return -1;

   if (c->is_pon)
      return tc_gpon_teardown_and_rebuild(c->ifname, c->pon_idx, qinfo, qnum, ps);

   return tc_teardown_and_rebuild(c->ifname, qinfo, qnum, ps);
}

tmctl_ret_e tmctl_portTmInit_plat(tmctl_devType_e devType,
                                     tmctl_if_t*     if_p,
                                     uint32_t        cfgFlags,
                                     int             numQueues)
{
   tc_ctx_t c;
   tmctl_ret_e ret = tc_ctx_get(devType, if_p, &c);

   if (ret != TMCTL_SUCCESS)
      return ret;

   if (c.epon_port)
      return tc_ctc_port_reset(c.ifname, c.epon_dynamic) ? TMCTL_ERROR : TMCTL_SUCCESS;

   if (c.is_pon)
   {
      /* DPoE clears its data queues in place; it must not lose the ETS. */
      if (tc_ifname_is_dpoe(c.ifname))
      {
         if (tc_dpoe_reset_to_control(c.ifname, c.pon_idx))
         {
            tmctl_error("DPoE: llid idx=%d init reset failed", c.pon_idx);
            return TMCTL_ERROR;
         }
         return TMCTL_SUCCESS;
      }

      tc_gpon_teardown_tcont(c.ifname, c.pon_idx, 1);
      return TMCTL_SUCCESS;
   }

   /* ETH default queues must be described by TC as well as committed to RDPA.
    * Previously init only removed the tree, even when default queues were
    * requested, so uninit followed by init --flag 1 left the port without TM. */
   if (cfgFlags & TMCTL_INIT_DEFAULT_QUEUES)
   {
      tc_queueInfo_t qinfo[TC_MAX_QUEUES];
      tc_portShaper_t ps = {0};
      uint32_t sched = cfgFlags & TMCTL_SCHED_TYPE_MASK;
      int qnum = numQueues == TMCTL_INVALID_KEY ? 8 : numQueues;
      int i;

      if (qnum <= 0 || qnum > TC_MAX_QUEUES)
         return TMCTL_ERROR;
      if (sched != TMCTL_SCHED_TYPE_SP_WRR && sched != TMCTL_SCHED_TYPE_SP &&
          sched != TMCTL_SCHED_TYPE_WRR)
         return TMCTL_UNSUPPORTED;
      /* ETS supports at most eight weighted bands. */
      if (sched == TMCTL_SCHED_TYPE_WRR && qnum > 8)
         return TMCTL_UNSUPPORTED;

      memset(qinfo, 0, sizeof(qinfo));
      for (i = 0; i < qnum; i++)
      {
         qinfo[i].qid = i;
         qinfo[i].priority = i;
         qinfo[i].qsize = TMCTL_DEFAULT_QUEUE_SIZE;
         qinfo[i].schedMode = sched == TMCTL_SCHED_TYPE_WRR ?
                                TMCTL_SCHED_WRR : TMCTL_SCHED_SP;
         qinfo[i].weight = sched == TMCTL_SCHED_TYPE_WRR ? 1 : 0;
      }

      return tc_teardown_and_rebuild(c.ifname, qinfo, qnum, &ps) ?
                TMCTL_ERROR : TMCTL_SUCCESS;
   }

   /* ETH: Teardown any existing config (ignore error) */
   tc_root_teardown(c.ifname);

   return TMCTL_SUCCESS;
}

tmctl_ret_e tmctl_portTmUninit_plat(tmctl_devType_e devType,
                                       tmctl_if_t*     if_p)
{
   tc_ctx_t c;
   tmctl_ret_e ret = tc_ctx_get(devType, if_p, &c);

   if (ret != TMCTL_SUCCESS)
      return ret;

   if (c.epon_port)
      return tc_ctc_port_reset(c.ifname, c.epon_dynamic) ? TMCTL_ERROR : TMCTL_SUCCESS;

   if (c.is_pon)
   {
      /* Same rule as init: DPoE keeps its ETS and its control queue. The LLID's
       * scheduler is not this backend's to remove - it goes away with the LLID. */
      if (tc_ifname_is_dpoe(c.ifname))
      {
         if (tc_dpoe_reset_to_control(c.ifname, c.pon_idx))
         {
            tmctl_error("DPoE: llid idx=%d uninit reset failed", c.pon_idx);
            return TMCTL_ERROR;
         }
         return TMCTL_SUCCESS;
      }

      tc_gpon_teardown_tcont(c.ifname, c.pon_idx, 1);
      return TMCTL_SUCCESS;
   }

   tc_root_teardown(c.ifname);

   return TMCTL_SUCCESS;
}

tmctl_ret_e tmctl_getQueueCfg_plat(tmctl_devType_e   devType,
                                      tmctl_if_t*       if_p,
                                      int               queueId,
                                      tmctl_queueCfg_t* qcfg_p)
{
   tc_ctx_t c;
   tc_queueInfo_t qinfo[TC_MAX_QUEUES];
   tc_portShaper_t ps;
   int qnum;
   tmctl_ret_e ret = tc_ctx_get(devType, if_p, &c);

   if (ret != TMCTL_SUCCESS)
      return ret;

   if (!qcfg_p)
      return TMCTL_ERROR;

   if (tc_ctx_load(&c, qinfo, &qnum, &ps))
      return TMCTL_ERROR;

   int qid = tc_ctx_band_idx(&c, queueId);

   if (qid < 0 || qid >= TC_MAX_QUEUES ||
       qinfo[qid].schedMode == TMCTL_SCHED_INVALID) {
      return TMCTL_NOT_FOUND;
   }

   tc_qinfo_to_tmctl(&qinfo[qid], qcfg_p);
   /* Restore the original qid back for the caller */
   qcfg_p->qid = queueId;
   return TMCTL_SUCCESS;
}

tmctl_ret_e tmctl_setQueueCfg_plat(tmctl_devType_e   devType,
                                      tmctl_if_t*       if_p,
                                      tmctl_queueCfg_t* qcfg_p)
{
   tc_ctx_t c;
   tc_queueInfo_t qinfo[TC_MAX_QUEUES];
   tc_portShaper_t ps;
   int qnum;
   tmctl_ret_e ret = tc_ctx_get(devType, if_p, &c);

   if (ret != TMCTL_SUCCESS) {
      if (ret == TMCTL_UNSUPPORTED)
         tmctl_error("setQueueCfg devType=%d not supported", devType);
      return ret;
   }

   tmctl_debug("tmctl_setQueueCfg_plat devType=%d ifname=%s qid=%d priority=%d schedMode=%d weight=%d", devType, c.ifname, qcfg_p ? qcfg_p->qid : -1, qcfg_p ? qcfg_p->priority : -1, qcfg_p ? qcfg_p->schedMode : -1, qcfg_p ? qcfg_p->weight : -1);

   if (!qcfg_p) {
      return TMCTL_ERROR;
   }

   if (tc_ctx_load(&c, qinfo, &qnum, &ps))
      return TMCTL_ERROR;

   int band_idx = tc_ctx_band_idx(&c, qcfg_p->qid);
   if (band_idx < 0 || band_idx >= TC_MAX_QUEUES) {
      tmctl_error("SQ BADBAND gidx=%d qid=%d band=%d", c.pon_idx, qcfg_p->qid, band_idx);
      return TMCTL_ERROR;
   }

   /* Merge new queue config into the array */
   tc_qinfo_from_tmctl(qcfg_p, &qinfo[band_idx]);
   qinfo[band_idx].qid = band_idx;

   /* Handle default queue size */
   if (qcfg_p->qsize == TMCTL_DEFAULT_QUEUE_SIZE)
   {
      int defSize;
      int if_type = (devType == TMCTL_DEV_GPON) ? IF_TYPE_GPON :
                    ((devType == TMCTL_DEV_EPON || c.epon_port) ? IF_TYPE_EPON : IF_TYPE_ETH);
      if (tc_qsize_def_get(c.ifname, qcfg_p->priority, &defSize, if_type) == 0)
         qinfo[band_idx].qsize = defSize;
      else if (c.epon_port)
         return TMCTL_ERROR;
      else
         qinfo[band_idx].qsize = 0;
   }

   /* Recalculate total active queues */
   {
      int new_qnum = 0;
      int i;
      for (i = 0; i < TC_MAX_QUEUES; i++)
      {
         if (qinfo[i].schedMode != TMCTL_SCHED_INVALID && qinfo[i].qsize != 0)
         {
            if (i + 1 > new_qnum)
               new_qnum = i + 1;
         }
      }
      qnum = new_qnum;
   }

   if (tc_ctx_apply(&c, qinfo, qnum, &ps))
      return TMCTL_ERROR;

   if (c.epon_port)
      qcfg_p->qsize = qinfo[band_idx].qsize;

   return TMCTL_SUCCESS;
}

tmctl_ret_e tmctl_delQueueCfg_plat(tmctl_devType_e devType,
                                      tmctl_if_t*     if_p,
                                      int             queueId)
{
   tc_ctx_t c;
   tc_queueInfo_t qinfo[TC_MAX_QUEUES];
   tc_portShaper_t ps;
   int qnum;
   tmctl_ret_e ret = tc_ctx_get(devType, if_p, &c);

   if (ret != TMCTL_SUCCESS)
      return ret;

   if (tc_ctx_load(&c, qinfo, &qnum, &ps))
      return TMCTL_ERROR;

   int qid = tc_ctx_band_idx(&c, queueId);

   if (qid < 0 || qid >= TC_MAX_QUEUES)
      return TMCTL_ERROR;

   /* Zero out the deleted queue */
   memset(&qinfo[qid], 0, sizeof(tc_queueInfo_t));
   qinfo[qid].qid = queueId;

   /* Recalculate total active queues */
   {
      int new_qnum = 0;
      int i;
      for (i = 0; i < TC_MAX_QUEUES; i++)
      {
         if (qinfo[i].schedMode != TMCTL_SCHED_INVALID && qinfo[i].qsize != 0)
         {
            if (i + 1 > new_qnum)
               new_qnum = i + 1;
         }
      }
      qnum = new_qnum;
   }

   if (qnum == 0)
   {
      return tc_ctx_teardown(&c) ? TMCTL_ERROR : TMCTL_SUCCESS;
   }

   if (tc_ctx_apply(&c, qinfo, qnum, &ps))
      return TMCTL_ERROR;

   return TMCTL_SUCCESS;
}

tmctl_ret_e tmctl_getPortShaper_plat(tmctl_devType_e devType,
                                        tmctl_if_t*     if_p,
                                        tmctl_shaper_t* shaper_p)
{
   tc_ctx_t c;
   tc_queueInfo_t qinfo[TC_MAX_QUEUES];
   tc_portShaper_t ps;
   int qnum;

   tmctl_ret_e cret = tc_ctx_get(devType, if_p, &c);

   if (cret != TMCTL_SUCCESS)
      return cret;

   if (!shaper_p)
      return TMCTL_ERROR;

   memset(&ps, 0, sizeof(ps));

   if (tc_ctx_load(&c, qinfo, &qnum, &ps))
      return TMCTL_ERROR;

   memset(shaper_p, 0, sizeof(*shaper_p));
   shaper_p->shapingRate     = ps.ceil;
   shaper_p->minRate         = ps.rate;
   shaper_p->shapingBurstSize = -1;
   shaper_p->overhead        = 0;
   return TMCTL_SUCCESS;
}

tmctl_ret_e tmctl_setPortShaper_plat(tmctl_devType_e devType,
                                        tmctl_if_t*     if_p,
                                        tmctl_shaper_t* shaper_p)
{
   struct tc_batch batch;
   tc_ctx_t c;
   tc_queueInfo_t qinfo[TC_MAX_QUEUES];
   tc_portShaper_t ps;
   int qnum;
   int rate, ceil, burst;

   tmctl_ret_e cret = tc_ctx_get(devType, if_p, &c);

   if (cret != TMCTL_SUCCESS)
      return cret;

   if (!shaper_p)
      return TMCTL_ERROR;

   if (c.epon_port)
      return (shaper_p->shapingRate > 0 || shaper_p->minRate > 0) ?
             TMCTL_UNSUPPORTED : TMCTL_SUCCESS;

   memset(&ps, 0, sizeof(ps));

   if (tc_ctx_load(&c, qinfo, &qnum, &ps))
      return TMCTL_ERROR;

   rate = shaper_p->minRate < 0 ? 0 : shaper_p->minRate;
   ceil = shaper_p->shapingRate < 0 ? 0 : shaper_p->shapingRate;
   burst = shaper_p->shapingBurstSize < 0 ? 0 : shaper_p->shapingBurstSize;

   /* No burst given leaves the current one alone while the rates stay the same */
   if (rate == ps.rate && ceil == ps.ceil && (burst == 0 || burst == ps.burst))
      return TMCTL_SUCCESS;

   tc_batch_reset(&batch);

   if (devType != TMCTL_DEV_GPON && devType != TMCTL_DEV_EPON) {
      if (rate == 0 && ceil == 0) {
         rate = 100000000; /* 100gbit */
         ceil = 200000000; /* 200gbit */
      } else if (ceil <= rate) {
         ceil = 200000000; /* 200gbit */
      }
   } else {
      if (rate > 0 || ceil > 0) {
         if (ceil <= rate) ceil = rate > 0 ? rate : 200000000;
      }
   }

   if (devType == TMCTL_DEV_GPON || devType == TMCTL_DEV_EPON)
   {
      tc_handle_t htb_q_handle = tc_handle_get_htb_qdisc_gpon(c.pon_idx);
      tc_handle_t htb_c_handle = tc_handle_get_htb_class_gpon(c.pon_idx);

      if (qnum == 0) {
         if (tc_gpon_ensure_root(c.ifname))
            return TMCTL_ERROR;
         tc_handle_t root_handle = tc_handle_get_root();
         tc_handle_t phandle = tc_handle_get_root_gpon(c.pon_idx);
         tc_batch_add_pon(&batch, 0, c.ifname, root_handle, phandle);
         if (rate > 0 || ceil > 0) {
            tc_handle_t ets_handle = tc_handle_get_ets_qdisc(c.pon_idx);
            int quanta_arr[1] = {1};
            int priomap_arr[1] = {0};

            tc_batch_add_htb_qdisc(&batch, c.ifname, phandle, htb_q_handle);
            tc_batch_add_htb_class(&batch, TC_ACT_ADD, c.ifname, htb_q_handle, htb_c_handle, rate, ceil, burst, burst);
            /* Create skeleton ETS node to satisfy driver validation */
            tc_batch_add_ets(&batch, TC_ACT_ADD, c.ifname, htb_c_handle, ets_handle, 1, 1, quanta_arr, 1, priomap_arr);
         }
      } else {
         int old_has_htb = (ps.rate > 0 || ps.ceil > 0);
         int new_has_htb = (rate > 0 || ceil > 0);
         if (old_has_htb != new_has_htb) {
            tc_portShaper_t new_ps;
            new_ps.rate = rate;
            new_ps.ceil = ceil;
            new_ps.burst = burst;
            if (tc_gpon_teardown_and_rebuild(c.ifname, c.pon_idx, qinfo, qnum, &new_ps))
               return TMCTL_ERROR;
            return TMCTL_SUCCESS; /* Rebuild handles everything */
         } else if (new_has_htb) {
            tc_batch_add_htb_class(&batch, TC_ACT_CHANGE, c.ifname, htb_q_handle, htb_c_handle, rate, ceil, burst, burst);
         }
      }
   }
   else
   {
      if (qnum == 0) {
         tc_batch_add_htb_qdisc(&batch, c.ifname, TC_H_ROOT, tc_handle_get_root());
         tc_batch_add_htb_class(&batch, TC_ACT_ADD, c.ifname, tc_handle_get_root(), tc_handle_get_root(), rate, ceil, burst, burst);
      } else {
         tc_batch_add_htb_class(&batch, TC_ACT_CHANGE, c.ifname, tc_handle_get_root(), tc_handle_get_root(), rate, ceil, burst, burst);
      }
   }

   if (tc_batch_run(&batch))
      return TMCTL_ERROR;

   if (tc_config_apply(c.ifname, 0))
      return TMCTL_ERROR;

   return TMCTL_SUCCESS;
}

tmctl_ret_e tmctl_getQueueDropAlg_plat(tmctl_devType_e       devType,
                                          tmctl_if_t*           if_p,
                                          int                   queueId,
                                          tmctl_queueDropAlg_t* dropAlg_p)
{
   tc_ctx_t c;
   tc_queueInfo_t qinfo[TC_MAX_QUEUES];
   tc_portShaper_t ps;
   int qnum;

   tmctl_ret_e cret = tc_ctx_get(devType, if_p, &c);

   if (cret != TMCTL_SUCCESS)
      return cret;

   if (!dropAlg_p)
      return TMCTL_ERROR;

   if (tc_ctx_load(&c, qinfo, &qnum, &ps))
      return TMCTL_ERROR;

   int qid = tc_ctx_band_idx(&c, queueId);

   if (qid < 0 || qid >= TC_MAX_QUEUES)
      return TMCTL_NOT_FOUND;

   tc_drop_to_tmctl(&qinfo[qid].drop, dropAlg_p);
   return TMCTL_SUCCESS;
}

/* Configure drop algorithm on a single GPON queue without rebuilding the ETS.
 * This avoids destroying/recreating the RDPA TM.
 */
static int tc_gpon_set_drop_alg(const char *ifname, int gpon_idx,
                                int queueId, const tc_dropCfg_t *drop,
                                int has_shaper)
{
   struct tc_batch batch;
   tc_handle_t parent_handle;
   tc_handle_t drop_handle;

   tc_drop_handles(queueId, gpon_idx, has_shaper, &parent_handle, &drop_handle);

   /* Replace the drop qdisc if the queue already has one, otherwise create it.
    * CHANGE is NLM_F_REPLACE and reports -ENOENT (quietly - see
    * tc_netlink_batch_run()) when there is nothing there yet, which is the
    * signal to retry the whole thing as a create. */
   tc_batch_reset(&batch);
   tc_batch_add_drop(&batch, TC_ACT_CHANGE, ifname, parent_handle, drop_handle, drop);
   if (tc_batch_run(&batch))
   {
      tc_batch_reset(&batch);
      tc_batch_add_drop(&batch, TC_ACT_ADD, ifname, parent_handle, drop_handle, drop);
      if (tc_batch_run(&batch))
         return -1;
   }

   return tc_config_apply(ifname, 0);
}

tmctl_ret_e tmctl_setQueueDropAlg_plat(tmctl_devType_e       devType,
                                          tmctl_if_t*           if_p,
                                          int                   queueId,
                                          tmctl_queueDropAlg_t* dropAlg_p)
{
   tc_ctx_t c;
   tc_queueInfo_t qinfo[TC_MAX_QUEUES];
   tc_portShaper_t ps;
   int qnum;

   tmctl_ret_e cret = tc_ctx_get(devType, if_p, &c);

   if (cret != TMCTL_SUCCESS)
      return cret;

   if (!dropAlg_p)
      return TMCTL_ERROR;

   if (c.epon_port && dropAlg_p->dropAlgorithm != TMCTL_DROP_DT)
      return TMCTL_UNSUPPORTED;

   if (devType == TMCTL_DEV_GPON || devType == TMCTL_DEV_EPON)
   {
      tc_dropCfg_t drop;
      int has_shaper;
      int qid = tc_ctx_band_idx(&c, queueId);

      if (tc_netlink_gpon_config_load(c.ifname, c.pon_idx, qinfo, &qnum, &ps))
         return TMCTL_ERROR;

      if (qid < 0 || qid >= TC_MAX_QUEUES)
         return TMCTL_ERROR;

      tc_drop_from_tmctl(dropAlg_p, &drop);
      if (qinfo[qid].bestEffort)
      {
         qinfo[qid].drop = drop;
         return tc_ctx_apply(&c, qinfo, qnum, &ps) ?
                TMCTL_ERROR : TMCTL_SUCCESS;
      }
      has_shaper = (qinfo[qid].shaper.minRate > 0 ||
                    qinfo[qid].shaper.shapingRate > 0);

      if (tc_gpon_set_drop_alg(c.ifname, c.pon_idx, qid, &drop, has_shaper))
         return TMCTL_ERROR;

      return TMCTL_SUCCESS;
   }

   int qid = tc_ctx_band_idx(&c, queueId);

   if (tc_ctx_load(&c, qinfo, &qnum, &ps))
      return TMCTL_ERROR;

   if (qid < 0 || qid >= TC_MAX_QUEUES)
      return TMCTL_ERROR;

   tc_drop_from_tmctl(dropAlg_p, &qinfo[qid].drop);

   if (tc_ctx_apply(&c, qinfo, qnum, &ps))
      return TMCTL_ERROR;

   return TMCTL_SUCCESS;
}

tmctl_ret_e tmctl_getQueueStats_plat(tmctl_devType_e     devType,
                                        tmctl_if_t*         if_p,
                                        int                 queueId,
                                        tmctl_queueStats_t* stats_p)
{
   tc_ctx_t c;
   tc_handle_t classid_h;
   int ret;

   tmctl_ret_e cret = tc_ctx_get(devType, if_p, &c);

   if (cret != TMCTL_SUCCESS)
      return cret;

   if (!stats_p)
      return TMCTL_ERROR;

   int qid = tc_ctx_band_idx(&c, queueId);

   if (c.epon_port)
   {
      if (qid < 0 || qid >= TC_CTC_DATA_QUEUES)
         return TMCTL_ERROR;
      c.pon_idx = tc_ctc_llid(qid, c.epon_dynamic);
      qid = tc_ctc_band(qid, c.epon_dynamic);
   }

   classid_h = tc_handle_get_ets_band(qid, c.pon_idx);

   ret = tc_netlink_get_stats(c.ifname, TC_H_MAJ(classid_h) >> 16, TC_H_MIN(classid_h), stats_p);

   return ret ? TMCTL_ERROR : TMCTL_SUCCESS;
}

tmctl_ret_e tmctl_getPortTmParms_plat(tmctl_devType_e      devType,
                                         tmctl_if_t*          if_p,
                                         tmctl_portTmParms_t* tmParms_p)
{
   tc_ctx_t c;
   tmctl_ret_e cret = tc_ctx_get(devType, if_p, &c);

   if (cret != TMCTL_SUCCESS)
      return cret;

   if (!tmParms_p)
      return TMCTL_ERROR;

   memset(tmParms_p, 0, sizeof(*tmParms_p));
   tmParms_p->schedCaps   = TMCTL_SP_CAPABLE | TMCTL_WRR_CAPABLE |
                             TMCTL_SP_WRR_CAPABLE;
   tmParms_p->maxQueues   = TC_MAX_QUEUES;
   tmParms_p->maxSpQueues = TC_MAX_QUEUES;
   tmParms_p->queueShaper = TRUE;
   tmParms_p->dualRate    = TRUE;
   tmParms_p->portShaper  = TRUE;
   tmParms_p->usSQExt     = tc_ctx_supports_us_sq(&c);

   if (c.epon_port)
   {
      tmParms_p->schedCaps = TMCTL_SP_CAPABLE;
      tmParms_p->maxQueues = TC_CTC_DATA_QUEUES;
      tmParms_p->maxSpQueues = TC_CTC_DATA_QUEUES;
      tmParms_p->queueShaper = FALSE;
      tmParms_p->dualRate = FALSE;
      tmParms_p->portShaper = FALSE;
   }

   return TMCTL_SUCCESS;
}

tmctl_ret_e tmctl_setQueueSize_plat(tmctl_devType_e devType,
                                       tmctl_if_t* if_p,
                                       int queueId,
                                       int size)
{
   tc_ctx_t c;

   tmctl_ret_e cret = tc_ctx_get(devType, if_p, &c);

   if (cret != TMCTL_SUCCESS)
      return cret;

   int qid = tc_ctx_band_idx(&c, queueId);

   if (c.epon_port)
   {
      tc_queueInfo_t queues[TC_MAX_QUEUES];
      int count, band, active = 0;

      if (qid < 0 || qid >= TC_CTC_DATA_QUEUES)
         return TMCTL_ERROR;
      if (size < 0 && size != TMCTL_DEFAULT_QUEUE_SIZE)
         return TMCTL_ERROR;
      c.pon_idx = tc_ctc_llid(qid, c.epon_dynamic);
      qid = tc_ctc_band(qid, c.epon_dynamic);
      if (tc_ctc_load_llid(c.ifname, c.pon_idx, queues, &count, c.epon_dynamic))
         return TMCTL_ERROR;
      if (qid >= count)
         return TMCTL_NOT_FOUND;
      if (tc_qsize_set(c.ifname, qid, size, c.pon_idx) ||
          tc_config_apply(c.ifname, 0))
         return TMCTL_ERROR;
      queues[qid].qsize = size;
      for (band = 0; band < count; band++)
         active |= queues[band].qsize != 0;
      return tc_ctc_data_enable(c.pon_idx, active) ? TMCTL_ERROR : TMCTL_SUCCESS;
   }

   {
      tc_queueInfo_t queues[TC_MAX_QUEUES];
      tc_portShaper_t ps;
      int count;

      if (qid < 0 || qid >= TC_MAX_QUEUES ||
          (size < 0 && size != TMCTL_DEFAULT_QUEUE_SIZE))
         return TMCTL_ERROR;
      if (tc_ctx_load(&c, queues, &count, &ps))
         return TMCTL_ERROR;
      if (tc_qsize_set(c.ifname, qid, size, c.pon_idx))
         return TMCTL_ERROR;
      queues[qid].qsize = size;
      if (tc_us_sq_sizes(c.ifname, c.pon_idx, queues, count))
         return TMCTL_ERROR;
   }

   if (tc_config_apply(c.ifname, 0))
      return TMCTL_ERROR;

   return TMCTL_SUCCESS;
}

tmctl_ret_e tmctl_setQueueShaper_plat(tmctl_devType_e devType,
                                         tmctl_if_t*     if_p,
                                         int             queueId,
                                         tmctl_shaper_t* shaper_p)
{
   tc_ctx_t c;
   tc_queueInfo_t qinfo[TC_MAX_QUEUES];
   tc_portShaper_t ps;
   int qnum;

   tmctl_ret_e cret = tc_ctx_get(devType, if_p, &c);

   if (cret != TMCTL_SUCCESS)
      return cret;

   if (!shaper_p)
      return TMCTL_ERROR;

   if (c.epon_port && (shaper_p->shapingRate > 0 || shaper_p->minRate > 0))
      return TMCTL_UNSUPPORTED;

   if (tc_ctx_load(&c, qinfo, &qnum, &ps))
      return TMCTL_ERROR;

   int qid = tc_ctx_band_idx(&c, queueId);

   if (qid < 0 || qid >= TC_MAX_QUEUES)
      return TMCTL_ERROR;

   qinfo[qid].shaper.shapingRate = shaper_p->shapingRate;
   qinfo[qid].shaper.minRate     = shaper_p->minRate;
   qinfo[qid].shaper.burstSize   = shaper_p->shapingBurstSize;

   if (tc_ctx_apply(&c, qinfo, qnum, &ps))
      return TMCTL_ERROR;

   return TMCTL_SUCCESS;
}

tmctl_ret_e tmctl_CreateShaper_plat(tmctl_devType_e devType,
                                       tmctl_if_t*     if_p,
                                       tmctl_shaper_t* shaper_p,
                                       uint64_t*       shaper_obj)
{
   if (!shaper_p || !shaper_obj)
      return TMCTL_ERROR;

   *shaper_obj = ((uint64_t)(uint32_t)shaper_p->shapingRate << 32) |
                 (uint32_t)shaper_p->minRate;

   tmctl_debug("Created Shaper 0x%"PRIX64, *shaper_obj);
   return TMCTL_SUCCESS;
}

tmctl_ret_e tmctl_DeleteShaper_plat(uint64_t shaper_obj)
{
   return TMCTL_SUCCESS;
}

tmctl_ret_e tmctl_SetShaperQueue_plat(tmctl_devType_e devType,
                                         tmctl_if_t*     if_p,
                                         int             queueId,
                                         uint64_t        shaper_obj)
{
   tc_ctx_t c;
   tc_queueInfo_t qinfo[TC_MAX_QUEUES];
   tc_portShaper_t ps;
   int qnum;

   tmctl_ret_e cret = tc_ctx_get(devType, if_p, &c);

   if (cret != TMCTL_SUCCESS)
      return cret;

   memset(&ps, 0, sizeof(ps));

   if (tc_ctx_load(&c, qinfo, &qnum, &ps))
      return TMCTL_ERROR;

   int qid = tc_ctx_band_idx(&c, queueId);

   if (qid < 0 || qid >= TC_MAX_QUEUES)
      return TMCTL_ERROR;

   int shapingRate = 0;
   int minRate = 0;

   if (shaper_obj != 0) {
      shapingRate = (int)(shaper_obj >> 32);
      minRate = (int)(shaper_obj & 0xFFFFFFFF);
   }

   if (c.epon_port && (shapingRate > 0 || minRate > 0))
      return TMCTL_UNSUPPORTED;

   qinfo[qid].shaper.shapingRate = shapingRate;
   qinfo[qid].shaper.minRate     = minRate;

   if (tc_ctx_apply(&c, qinfo, qnum, &ps))
      return TMCTL_ERROR;

   return TMCTL_SUCCESS;
}

/* Append a formatted fragment to buf at *off, clamping instead of running past
 * the end.
 *
 * The bare `off += snprintf(buf + off, sizeof(buf) - off, ...)` idiom this
 * replaces is unsafe: snprintf returns the length it *would* have written, so
 * once the buffer fills, off passes sizeof(buf) and `sizeof(buf) - off`
 * underflows - it is size_t - handing the next call a huge size and a pointer
 * already past the end. Here *off saturates at the terminating NUL and every
 * later call is a no-op, so a command that does not fit is truncated rather
 * than written out of bounds. */
static void str_append(char *buf, size_t sz, size_t *off, const char *fmt, ...)
{
   va_list ap;
   int n;

   if (*off >= sz)
      return;

   va_start(ap, fmt);
   n = vsnprintf(buf + *off, sz - *off, fmt, ap);
   va_end(ap);

   if (n < 0)
      return;

   *off = ((size_t)n >= sz - *off) ? sz - 1 : *off + (size_t)n;
}

static int tc_get_next_policer_index(void)
{
   FILE *fp;
   char buf[256];
   int max_idx = 0;
   int idx;

   fp = popen("tc action show action police 2>/dev/null", "r");
   if (!fp) return 1;

   while (fgets(buf, sizeof(buf), fp)) {
      if (strstr(buf, "police 0x")) {
         char *p = strstr(buf, "police 0x");
         if (sscanf(p, "police 0x%x", &idx) == 1) {
            if (idx > max_idx) max_idx = idx;
         }
      }
   }
   pclose(fp);
   return max_idx + 1;
}

/* One policer's parameters as tc reports them, kept as the strings tc printed so
 * they can be handed straight back to a "tc action change". An empty field means
 * tc did not report it. */
typedef struct
{
   char rate[32];
   char burst[32];
   char mtu[32];
   char peakrate[32];
   char overhead[32];
} tc_policer_params_t;

/* Copy the whitespace-delimited value that follows `key` out of one line of
 * "tc action show" output. Returns 1 if the field was present, 0 if not; `out`
 * is NUL-terminated either way.
 *
 * `key` has to match at a word boundary. A plain strstr(line, "rate ") also
 * matches the "rate " inside "peakrate ", so on a policer that has a peak rate
 * but no committed rate the old code copied the peak rate into both fields. */
static int tc_scan_field(const char *line, const char *key, char *out, size_t outsz)
{
   size_t keylen = strlen(key);
   const char *p;
   size_t n = 0;

   if (outsz == 0)
      return 0;

   out[0] = '\0';

   for (p = strstr(line, key); p; p = strstr(p + 1, key))
   {
      if (p == line || p[-1] == ' ' || p[-1] == '\t')
         break;
   }
   if (!p)
      return 0;

   p += keylen;
   while (*p == ' ' || *p == '\t')
      p++;

   while (*p && *p != ' ' && *p != '\t' && *p != '\n' && n < outsz - 1)
      out[n++] = *p++;
   out[n] = '\0';

   return n > 0;
}

static int tc_get_policer_params(int index, tc_policer_params_t *out)
{
   FILE *fp;
   char buf[512];
   int found = 0;

   memset(out, 0, sizeof(*out));

   fp = popen("tc action show action police 2>/dev/null", "r");
   if (!fp) return -1;

   while (fgets(buf, sizeof(buf), fp)) {
      int idx;
      char *p = strstr(buf, "police 0x");
      if (p && sscanf(p, "police 0x%x", &idx) == 1 && idx == index) {
         tc_scan_field(buf, "rate ",     out->rate,     sizeof(out->rate));
         tc_scan_field(buf, "burst ",    out->burst,    sizeof(out->burst));
         tc_scan_field(buf, "mtu ",      out->mtu,      sizeof(out->mtu));
         tc_scan_field(buf, "peakrate ", out->peakrate, sizeof(out->peakrate));

         /* tc prints the overhead with a trailing 'b' that "tc action change
          * ... overhead" will not accept back. */
         if (tc_scan_field(buf, "overhead ", out->overhead, sizeof(out->overhead)))
         {
            size_t len = strlen(out->overhead);
            if (len > 0 && out->overhead[len - 1] == 'b')
               out->overhead[len - 1] = '\0';
         }

         found = 1;
         break;
      }
   }
   pclose(fp);
   return found ? 0 : -1;
}

/* Build the "tc action {add,change} action police ..." command line for one
 * policer.
 *
 * `old` is what tc currently reports for this policer, or NULL when creating.
 * Every field the caller left at its TMCTL_INVALID_KEY sentinel falls back to
 * the value already programmed, so a modify that names one parameter leaves the
 * rest as they were; with old == NULL there is nothing to fall back to and an
 * unset field is simply omitted. */
static void tc_build_policer_cmd(char *cmd, size_t sz,
                                 const tmctl_policer_t *p,
                                 const tc_policer_params_t *old)
{
   size_t offset = 0;

   str_append(cmd, sz, &offset, "tc action %s action police",
              old ? "change" : "add");

   if (p->cir != TMCTL_INVALID_KEY_U64)
      str_append(cmd, sz, &offset, " rate %llubit", (unsigned long long)p->cir);
   else if (old && old->rate[0])
      str_append(cmd, sz, &offset, " rate %s", old->rate);

   if (p->cbs != TMCTL_INVALID_KEY)
      str_append(cmd, sz, &offset, " burst %ub", p->cbs);
   else if (old && old->burst[0])
      str_append(cmd, sz, &offset, " burst %s", old->burst);
   else if (p->cir != TMCTL_INVALID_KEY_U64)
      str_append(cmd, sz, &offset, " burst %llub", (unsigned long long)(p->cir / 8));

   if (p->pir != TMCTL_INVALID_KEY_U64 && p->pir != 0)
      str_append(cmd, sz, &offset, " peakrate %llubit", (unsigned long long)p->pir);
   else if (old && old->peakrate[0])
      str_append(cmd, sz, &offset, " peakrate %s", old->peakrate);

   if (p->pbs != TMCTL_INVALID_KEY && p->pbs != 0)
      str_append(cmd, sz, &offset, " mtu %ub", p->pbs);
   else if (old && old->mtu[0])
      str_append(cmd, sz, &offset, " mtu %s", old->mtu);

   if (p->rl_overhead != TMCTL_INVALID_KEY)
      str_append(cmd, sz, &offset, " overhead %d", p->rl_overhead);
   else if (old && old->overhead[0])
      str_append(cmd, sz, &offset, " overhead %s", old->overhead);

   str_append(cmd, sz, &offset, " index %d drop", p->policerId);
}

tmctl_ret_e tmctl_createPolicer_plat(tmctl_policer_t *policer_p)
{
   char cmd[512];

   if (!policer_p)
      return TMCTL_ERROR;

   if (policer_p->policerId == TMCTL_INVALID_KEY) {
      policer_p->policerId = tc_get_next_policer_index();
   }

   tc_build_policer_cmd(cmd, sizeof(cmd), policer_p, NULL);

   if (run_cmd("%s", cmd) != 0)
      return TMCTL_ERROR;

   return TMCTL_SUCCESS;
}

tmctl_ret_e tmctl_modifyPolicer_plat(tmctl_policer_t *policer_p)
{
   char cmd[512];
   tc_policer_params_t old;

   if (!policer_p || policer_p->policerId == TMCTL_INVALID_KEY)
      return TMCTL_ERROR;

   if (tc_get_policer_params(policer_p->policerId, &old) != 0)
      return TMCTL_ERROR;

   tc_build_policer_cmd(cmd, sizeof(cmd), policer_p, &old);

   if (run_cmd("%s", cmd) != 0)
      return TMCTL_ERROR;

   return TMCTL_SUCCESS;
}

tmctl_ret_e tmctl_deletePolicer_plat(int policerId)
{
   char cmd[128];

   if (policerId == TMCTL_INVALID_KEY)
      return TMCTL_ERROR;

   snprintf(cmd, sizeof(cmd), "tc action delete action police index %d", policerId);

   if (run_cmd("%s", cmd) != 0)
      return TMCTL_ERROR;

   return TMCTL_SUCCESS;
}

void tmctl_getPortTmState_plat(tmctl_devType_e devType,
                                  tmctl_if_t*     if_p,
                                  BOOL*           state)
{
   tc_ctx_t c;
   tc_queueInfo_t qinfo[TC_MAX_QUEUES];
   tc_portShaper_t ps;
   int qnum = 0;

   *state = FALSE;

   if (tc_ctx_get(devType, if_p, &c) != TMCTL_SUCCESS)
      return;

   if (tc_ctx_load(&c, qinfo, &qnum, &ps) == 0 &&
       qnum > 0)
      *state = TRUE;
}

void tmctl_getDevTypeByIfName_plat(tmctl_devType_e *devType,
                                      char **oifname,
                                      const char *ifname)
{
    rdpactl_get_dev_type_by_ifname(devType, oifname, ifname);
}

/* vim: set et sw=3 ts=3 */
