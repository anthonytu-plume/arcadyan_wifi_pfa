/*
<:copyright-BRCM:2007:proprietary:standard

   Copyright (c) 2007 Broadcom 
   All Rights Reserved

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
*/
/*
 *******************************************************************************
 * File Name  : fcachedrv.c
 *
 * Description: This file contains Linux character device driver entry points
 *              for the Flow Cache Driver.
 *******************************************************************************
 */

/*----- Includes -----*/

#include <linux/version.h>
#include <linux/module.h>
#include <linux/jiffies.h>
#include <linux/fs.h>
#include <linux/notifier.h>
#include <linux/bcm_log.h>
#include <linux/vmalloc.h>
#include <linux/nbuff.h>
#include <linux/kthread.h>
#include <linux/hashtable.h>
#if IS_ENABLED(CONFIG_BCM_INGQOS)
#include <linux/iqos.h>
#endif
#include <net/xfrm.h>
#include <linux/bcm_version_compat.h>
#include "fcache.h"
#include "fcache_drv_api.h"
#include "fcache_api.h"
#include "flwstats.h"
#include "pathstats.h"
#if defined(CONFIG_BCM_FHW)
#include "fcachehw.h"
#endif
#include "fcachedrv_config.h"
#include <linux/bcm_br_fdbid.h>
#include <linux/bcm_skb_defines.h>
#include <linux/bcm_stack_protector.h>  /* BCM_KF: ABI verification */

/* BCM_KF: Stack canary offset from binary part */
extern const size_t fcache_expected_canary_offset;


/*----- Defines -----*/

#if defined(CONFIG_FCACHE_TX_THREAD)
static void fc_tx_enqueue(void *txdev, HardStartXmitArgsFuncP  xmit_fn, pNBuff_t nbuff_p, void *args, int enqueue);
static int fc_tx_thread_create(void);
static void fc_tx_thread_destroy(void);
static int fc_tx_proc_info_show(struct seq_file *sf, void *v);
static int fc_tx_proc_info_show_cor(struct seq_file *sf, void *v);
static inline void fc_tx_thread_use_set(int enable);
static inline int fc_tx_thread_use_get(void);
static inline void fc_tx_thread_idelay_set(int nsec);
static inline int fc_tx_thread_idelay_get(void);
#define _fc_dev_xmit                fc_tx_enqueue

#define ENQUEUE_CHK(blog_p, tx_devid)    (is_netdev_accel_fc_tx_thread(BLOG_RX_DEV_P(blog_p)) && \
                                          is_netdev_accel_fc_tx_thread(bcm_get_netdev_by_id_nohold(tx_devid)))
#define FC_DEV_PUT(dev)                       // dev_put handled in xmit task when xmit is done
#define FC_TX_DEV_PUT(dev)     bcm_dev_put(dev)
#else
#define _fc_dev_xmit                _fc_dev_xmit_real

#define ENQUEUE_CHK(blog_p, tx_devid)      0
#define FC_DEV_PUT(dev)        bcm_dev_put(dev)
#endif  /* CONFIG_FCACHE_TX_THREAD */

/* Override global debug and/or assert compilation for Driver layer */
#define CLRsys              CLRy
#define DBGsys              "FCACHE:DRV"
#if !defined(CC_CONFIG_FCACHE_DRV_DBGLVL)
#undef PKT_DBG_SUPPORTED
#endif
#if defined(PKT_DBG_SUPPORTED)
static int pktDbgLvl = CC_CONFIG_FCACHE_DRV_DBGLVL;
#endif
#if !defined(CC_FCACHE_DRV_ASSERT)
#undef PKT_ASSERT_SUPPORTED
#endif
#if defined(CC_CONFIG_FCACHE_COLOR)
#define PKT_DBG_COLOR_SUPPORTED
#endif
#include "pktDbg.h"
#if defined(CC_CONFIG_FCACHE_DEBUG)    /* Runtime debug level setting */
static int fcacheDrvDebug(int lvl) { dbg_config( lvl ); return lvl; }
#endif

#if defined(CONFIG_BCM_FHW)
extern uint32_t fhw_is_hw_cap_enabled(uint32_t cap_mask);
extern int fhw_get_hw_accel_avail(void);
extern uint32_t fhw_set_hw_accel(uint32_t enable);
extern uint32_t fhw_get_hw_accel(void);
extern int  fhw_construct(void);
extern void fhw_destruct(void);
extern int fhw_get_hw_host_mac_mgmt_avail(void);
extern int fhw_stats_print(struct seq_file *m);
extern void fhw_stats_clr_on_read_set(int enable);
#endif

/*----- Exported callbacks from fcache.c ONLY to be invoked by fcachedrv */
#if !defined(FLWSTAT_NONE)
extern int  flwStatsInit(void);
#else
int  flwStatsInit(void) {return 0;}
#endif

#if defined(FLWSTAT_LEGACY)
extern int flwStatsGetQueryNum(void);
extern int flwStatsDumpToStruct(FlwStatsDumpInfo_t *flwStDumpInfo_p, FlwStatsDumpEntryInfo_t *flwStDumpEntry_p);
extern int flwStatsCreateQuery(FlwStatsQueryInfo_t *newQuery);
extern int flwStatsGetQuery(FlwStatsQueryInfo_t *newQuery);
extern int flwStatsDeleteQuery(FlwStatsQueryInfo_t *newQuery);
extern int flwStatsClearQuery(FlwStatsQueryInfo_t *newQuery);
extern int flwStatsGetPollParams(FlwStatsPollParams_t *pollParams);
extern int flwStatsSetPollParams(FlwStatsPollParams_t *pollParams);
#else
int flwStatsGetQueryNum(void) {return -1;}
int flwStatsDumpToStruct(FlwStatsDumpInfo_t *flwStDumpInfo_p, FlwStatsDumpEntryInfo_t *flwStDumpEntry_p) {return -1;}
int flwStatsCreateQuery(FlwStatsQueryInfo_t *newQuery) {return -1;}
int flwStatsGetQuery(FlwStatsQueryInfo_t *newQuery) {return -1;}
int flwStatsDeleteQuery(FlwStatsQueryInfo_t *newQuery) {return -1;}
int flwStatsClearQuery(FlwStatsQueryInfo_t *newQuery) {return -1;}
int flwStatsGetPollParams(FlwStatsPollParams_t *pollParams) {return -1;}
int flwStatsSetPollParams(FlwStatsPollParams_t *pollParams) {return -1;}

#endif

extern int nfFlwStatsGetQueryNum(void);
extern int nfFlwStatsDumpToStruct(NfFlwStatsDumpInfo_t *flwStDumpInfo_p, NfFlwStatsDumpEntryInfo_t *flwStDumpEntry_p);
extern int nfFlwStatsReserveQuery(FlwStatsQueryInfo_t *newQuery);
extern int nfFlwStatsGetQuery(FlwStatsQueryInfo_t *newQuery);
extern int nfFlwStatsDeleteQuery(FlwStatsQueryInfo_t *newQuery);
extern int nfFlwStatsClearQuery(FlwStatsQueryInfo_t *newQuery);

#if !defined(FLWSTAT_FSMARK)
int nfFlwStatsGetQueryNum(void) {return -1;}
int nfFlwStatsDumpToStruct(NfFlwStatsDumpInfo_t *flwStDumpInfo_p, NfFlwStatsDumpEntryInfo_t *flwStDumpEntry_p)  {return -1;}
int nfFlwStatsReserveQuery(FlwStatsQueryInfo_t *newQuery) {return -1;}
int nfFlwStatsGetQuery(FlwStatsQueryInfo_t *newQuery) {return -1;}
int nfFlwStatsDeleteQuery(FlwStatsQueryInfo_t *newQuery) {return -1;}
int nfFlwStatsClearQuery(FlwStatsQueryInfo_t *newQuery) {return -1;}
#endif

extern int path_drv_construct(int procfs);
extern int path_drv_remove_proc_entries(void);
extern void pathstat_slice(uint32_t slice_ix);
extern void pathstat_calc_slice_step(uint32_t slice_period_jiffies);


extern void bcm_dev_put(void *dev);
extern void bcm_dev_hold(void *dev);
extern struct dst_entry *bcm_dst_clone(struct dst_entry *dst);

extern uint32_t iqos_enable_g;

/*----- Forward declarations -----*/
static long fcacheDrvIoctl(struct file *filep, unsigned int command, 
                           unsigned long arg);

static int  fcacheDrvOpen(struct inode *inode, struct file *filp);

int fcacheIntervalMsec(int interval_msec);
void fcacheDrvTimer(struct timer_list *timer_p);
uint32_t fcachedrv_extend_notify_evt_list( void );
int fcachedrv_notify_evt_enqueue(blog_notify_evt_type_t evt_type, void *net_p, 
        unsigned long param1, unsigned long param2,
        blog_notify_async_cb_fn_t notify_cb_fn, void *notify_cb_data_p);
int fc_blog_check_netdevs( Blog_t *blog_p );
int fc_isRootDevLagMaster(void *dev);
int fc_isDevInSlavePath(uint16_t devid, uint16_t *bond_devid);
int fc_isDevBonded(void *dev);
int fc_isDevTeam(void *dev);
int fc_isIcmpV6Supported(uint8_t icmpv6_type, Blog_t *blog_p);
void pktflow_destruct(void);
int fcacheDrvFlushAll( void );
void *fc_kmalloc(size_t size, unsigned int flags);
void fc_kfree(const void *p);
void *fc_vmalloc(size_t size);
void fc_vfree(const void *p);
uint32_t fc_get_hw_accel(void);
int fc_get_hw_accel_avail(void);
int fc_hwf(void *arg1, void *arg2, void *arg3);
uint32_t fc_get_use_tx_thread(void);
uint32_t fc_get_tx_thread_idelay(void);
int fc_get_hw_host_mac_mgmt_avail(void);
struct sk_buff *fc_skb_clone(struct sk_buff *skb, unsigned int flags);
struct sk_buff *fc_skb_unshare(struct sk_buff *skb, unsigned int flags);
struct sk_buff * fc_xlate_fkb_to_skb(struct fkbuff * fkb_p, uint8_t *dirty_p);
void fc_fill_args_from_blog(BlogFcArgs_t *args,
                            Blog_t *blog_p);
void fc_skb_frag_xmit4(struct sk_buff *origskb, Blog_t *blog_p, 
                       void *ipp, void *args);
void _fc_skb_frag_xmit4(struct sk_buff *origskb, HardStartXmitArgsFuncP xmit_fn, struct net_device *txdev,
                         uint32_t is_pppoe, uint32_t tx_max_pktlen, void *ipp, void *args, int enqueue);
void fc_skb_frag_xmit6(struct sk_buff *origskb, Blog_t *blog_p,
                       void *ipp, void *args);
void _fc_skb_frag_xmit6(struct sk_buff *origskb, HardStartXmitArgsFuncP xmit_fn, struct net_device *txdev,
                         uint32_t is_pppoe, uint32_t tx_max_pktlen, void *ipp, void *args, int enqueue);
int fc_check_update_chksum(void *ptr);
void fc_dev_xmit(Blog_t *blog_p, pNBuff_t nbuff_p, BlogFcArgs_t *args);
void fc_mc_queue_skb(Blog_t *blog_p, struct sk_buff *skb_p,
                     FcacheMcastXmitInfo_t *info, BlogFcArgs_t *args);
void fc_mc_queue_fkb(Blog_t *blog_p, FkBuff_t *fkb_p,
                     FcacheMcastXmitInfo_t *info, BlogFcArgs_t *args);
void fc_mc_queue_free(FcacheMcastXmitInfo_t *list, uint16_t mc_cnt);
void fc_mc_xmit(FcacheMcastXmitInfo_t *list, uint16_t mc_cnt);
void fc_queue_skb(Blog_t *blog_p, struct sk_buff *skb_p,
                  FcacheMcastXmitInfo_t *info, BlogFcArgs_t *args);
void fc_queue_fkb(Blog_t *blog_p, FkBuff_t *fkb_p,
                  FcacheMcastXmitInfo_t *info, BlogFcArgs_t *args);
int fc_get_host_dev_max_ent(void);
int fc_get_host_mac_max_ent(void);
int fc_get_num_slices(void);
void fc_blog_lock(void);
void fc_blog_unlock(void);
void fc_bh_disable(void);
void fc_bh_enable(void);
void *fc_dev_get_by_index(int ifindex);
uint32_t fcachedrv_iqos_prio(Blog_t *blog_p);
bool fcachedrv_match_sharedinfo_count(Blog_t *blog_p);
int fc_blog_check_fdbid(Blog_t *blog_p);


static int  fcacheDrvNetDevNotifier(struct notifier_block *this,
                                    unsigned long event, void *ptr);

/*----- Globals -----*/
typedef struct {
    uint32_t slice_ix;          /* slice number processed */
    uint32_t num_slices;        /* total number of slice timers */
    uint32_t slice_period_msec; /* timer period of each slice timer in msec */
    uint16_t num_slice_ent;     /* number of entries per slice */
    int16_t slice_drift_jiffies;/* Every refresh cycle causing +/- drift (in jiffies) */
    uint32_t slice_delay_cnt;   /* number of times slice processing is delayed */
    uint32_t slice_delay_max;   /* max delay slice processing is delayed in msec */

    struct timer_list timer;

    struct file_operations fops;
    struct notifier_block netdev_notifier;

    int     interval_msec;      /* Refresh cycle total interval in msec */
    int     proc_fs_created;    /* Singleton proc file system initialization */
    int     index;              /* Index */
    int     fdb_index;          /* Index into fdblist */
    uint32_t max_flow_ent;
    uint32_t fc_dump_flowid;    /* flowid to dump in /proc/fcache/dump/flow. This is only used for fc dump debug mode*/
    int      fc_evt_thread_running; 
    uint32_t notify_evt_count;   /* count of notify events received/processed */
    uint32_t notify_evt_list_extends;   /* #of times notify_evt_extend called */
    uint32_t notify_evt_list_extend_fail;  /* number of times notify_evt_extend failed */
    uint32_t notify_evt_list_extend_total; /* total #of notify_evt_extend entry allocated */
    wq_info_t fc_thread;        /* Timer Thread data */
    wq_info_t fc_evt_thread;    /* Event Thread data */
    uint8_t l3_mode_only;
#define     ACTIVE_BRIDGE_NETFILTER           (1<<0)
#define     ACTIVE_NF_CONNTRACK_BRIDGE        (1<<1)
    uint8_t restore_accel_mode; /* use only when br_netfilter is module */
} ____cacheline_aligned FcacheDrv_t;


static FcacheDrv_t fcacheDrv_g = {
    .fops = {
        .unlocked_ioctl = fcacheDrvIoctl,
#if defined(CONFIG_COMPAT)
        .compat_ioctl = fcacheDrvIoctl,
#endif
        .open           = fcacheDrvOpen
    },

    .netdev_notifier = {
        .notifier_call  = fcacheDrvNetDevNotifier,
    },

    .interval_msec      = FCACHE_REFRESH_MSEC,
    .proc_fs_created    = 0,
    .index              = 0,
    .fdb_index          = FDB_IX_INVALID,
    .max_flow_ent       = 0,
    .fc_dump_flowid     = 0,
    .fc_evt_thread_running = 0, 
    .notify_evt_count = 0,
    .notify_evt_list_extends = 0,
    .notify_evt_list_extend_fail = 0,
    .notify_evt_list_extend_total = 0,
};


#undef FCACHE_DECL
#define FCACHE_DECL(x) #x,

const char * fcacheDrvIoctlName[] =
{
    FCACHE_DECL(FCACHE_IOCTL_STATUS)
    FCACHE_DECL(FCACHE_IOCTL_ENABLE)
    FCACHE_DECL(FCACHE_IOCTL_UNUSED)
    FCACHE_DECL(FCACHE_IOCTL_DISABLE)
    FCACHE_DECL(FCACHE_IOCTL_FLUSH)
    FCACHE_DECL(FCACHE_IOCTL_DEFER)
    FCACHE_DECL(FCACHE_IOCTL_MCAST)
    FCACHE_DECL(FCACHE_IOCTL_IPV6)
    FCACHE_DECL(FCACHE_IOCTL_RESET_STATS)
    FCACHE_DECL(FCACHE_IOCTL_MONITOR)
    FCACHE_DECL(FCACHE_IOCTL_TIMER)
    FCACHE_DECL(FCACHE_IOCTL_CREATE_FLWSTATS)
    FCACHE_DECL(FCACHE_IOCTL_GET_FLWSTATS)
    FCACHE_DECL(FCACHE_IOCTL_DELETE_FLWSTATS)
    FCACHE_DECL(FCACHE_IOCTL_CLEAR_FLWSTATS)
    FCACHE_DECL(FCACHE_IOCTL_GET_FLWSTATS_NUM)
    FCACHE_DECL(FCACHE_IOCTL_DUMP_FLWSTATS)
    FCACHE_DECL(FCACHE_IOCTL_GET_FLOWSTATS_POLL_PARAMS)
    FCACHE_DECL(FCACHE_IOCTL_SET_FLOWSTATS_POLL_PARAMS)
    FCACHE_DECL(FCACHE_IOCTL_RESERVE_NFFLWSTATS)
    FCACHE_DECL(FCACHE_IOCTL_GET_NFFLWSTATS)
    FCACHE_DECL(FCACHE_IOCTL_DELETE_NFFLWSTATS)
    FCACHE_DECL(FCACHE_IOCTL_CLEAR_NFFLWSTATS)
    FCACHE_DECL(FCACHE_IOCTL_GET_NFFLWSTATS_NUM)
    FCACHE_DECL(FCACHE_IOCTL_DUMP_NFFLWSTATS)
    FCACHE_DECL(FCACHE_IOCTL_GRE)
    FCACHE_DECL(FCACHE_IOCTL_L2TP)
    FCACHE_DECL(FCACHE_IOCTL_DEBUG)
    FCACHE_DECL(FCACHE_IOCTL_ACCEL_MODE)
    FCACHE_DECL(FCACHE_IOCTL_DUMP_DEBUG_INFO)
    FCACHE_DECL(FCACHE_IOCTL_TCP_ACK_MFLOWS)
    FCACHE_DECL(FCACHE_IOCTL_TOS_MFLOWS)
    FCACHE_DECL(FCACHE_IOCTL_SET_HW_ACCEL)
    FCACHE_DECL(FCACHE_IOCTL_LOW_PKT_RATE)
    FCACHE_DECL(FCACHE_IOCTL_SET_NOTIFY_PROC_MODE)
    FCACHE_DECL(FCACHE_IOCTL_SW_DEFER)
    FCACHE_DECL(FCACHE_IOCTL_4O6_FRAG)
    FCACHE_DECL(FCACHE_IOCTL_UNKNOWN_UCAST)
    FCACHE_DECL(FCACHE_IOCTL_IDLE_TIMER_TCP)
    FCACHE_DECL(FCACHE_IOCTL_IDLE_TIMER_UDP)
    FCACHE_DECL(FCACHE_IOCTL_IDLE_TIMER_L2)
    FCACHE_DECL(FCACHE_IOCTL_IDLE_TIMER_MCAST)
    FCACHE_DECL(FCACHE_IOCTL_IDLE_TIMER_UNKNOWN_UCAST)
    FCACHE_DECL(FCACHE_IOCTL_IDLE_TIMER_OTHER)
    FCACHE_DECL(FCACHE_IOCTL_SET_TX_THREAD)
    FCACHE_DECL(FCACHE_IOCTL_SET_TX_THREAD_IDELAY)
    FCACHE_DECL(FCACHE_IOCTL_PURE_LLC)
    FCACHE_DECL(FCACHE_IOCTL_MCAST_LEARN_PKT_DROP)
    FCACHE_DECL(FCACHE_IOCTL_INVALID)
};

#define FCACHE_DRV_IOCTL_NAME(cmd) (fcacheDrvIoctlName[(cmd) - FCACHE_IOCTL_DUMMY - 1])

/* Validate the configured parameters */
#if ((FCACHE_CONFIG_MAX_UCAST_FLOW_ENTRIES < FCACHE_MIN_UCAST_FLOW_ENTRIES) || \
     (FCACHE_CONFIG_MAX_UCAST_FLOW_ENTRIES > FCACHE_MAX_UCAST_FLOW_ENTRIES))
#error "Invalid number of Flow Cache Ucast flow entries"
#endif

#if ((FCACHE_CONFIG_MAX_MCAST_GROUPS < FCACHE_MIN_MCAST_GROUPS) || \
     (FCACHE_CONFIG_MAX_MCAST_GROUPS > FCACHE_MAX_MCAST_GROUPS))
#error "Invalid number of Flow Cache Mcast Groups"
#endif

#if ((FCACHE_CONFIG_MAX_MCAST_CLIENTS_PER_GROUP < FCACHE_MIN_MCAST_CLIENTS_PER_GROUP) || \
     (FCACHE_CONFIG_MAX_MCAST_CLIENTS_PER_GROUP > FCACHE_MAX_MCAST_CLIENTS_PER_GROUP))
#error "Invalid number of Flow Cache Clients per Mcast Group"
#endif

/* Assumptions: 
 * (max_mcast_clients >= max_mcast_groups) &&
 * (max_mcast_clients >= max_mcast_clients_per_group) */
#if ((FCACHE_CONFIG_MAX_MCAST_CLIENTS < FCACHE_MIN_MCAST_CLIENTS) || \
     (FCACHE_CONFIG_MAX_MCAST_CLIENTS > FCACHE_MAX_MCAST_CLIENTS) || \
     (FCACHE_CONFIG_MAX_MCAST_CLIENTS < FCACHE_CONFIG_MAX_MCAST_GROUPS) || \
     (FCACHE_CONFIG_MAX_MCAST_CLIENTS < FCACHE_CONFIG_MAX_MCAST_CLIENTS_PER_GROUP))
#error "Invalid number of Flow Cache mcast Clients system wide"
#endif

#if ((FCACHE_CONFIG_MAX_MCAST_FLOW_ENTRIES < FCACHE_MIN_MCAST_FLOW_ENTRIES) || \
     (FCACHE_CONFIG_MAX_MCAST_FLOW_ENTRIES > FCACHE_MAX_MCAST_FLOW_ENTRIES))
#error "Invalid number of Flow Cache mcast flow entries"
#endif

#if defined(CONFIG_BCM_UNKNOWN_UCAST)
#if ((FCACHE_CONFIG_MAX_UNKNOWN_UCAST_GROUPS < FCACHE_MIN_UNKNOWN_UCAST_GROUPS) || \
     (FCACHE_CONFIG_MAX_UNKNOWN_UCAST_GROUPS > FCACHE_MAX_UNKNOWN_UCAST_GROUPS))
#error "Invalid number of Flow Cache Unknown Ucast Groups"
#endif

#if ((FCACHE_CONFIG_MAX_UNKNOWN_UCAST_CLIENTS_PER_GROUP < FCACHE_MIN_UNKNOWN_UCAST_CLIENTS_PER_GROUP) || \
     (FCACHE_CONFIG_MAX_UNKNOWN_UCAST_CLIENTS_PER_GROUP > FCACHE_MAX_UNKNOWN_UCAST_CLIENTS_PER_GROUP))
#error "Invalid number of Flow Cache Clients per Unknown Ucast Group"
#endif

/* Assumptions: 
 * (max_unknown_ucast_clients >= max_unknown_ucast_groups) &&
 * (max_unknown_ucast_clients >= max_unknown_ucast_clients_per_group) */
#if ((FCACHE_CONFIG_MAX_UNKNOWN_UCAST_CLIENTS < FCACHE_MIN_UNKNOWN_UCAST_CLIENTS) || \
     (FCACHE_CONFIG_MAX_UNKNOWN_UCAST_CLIENTS > FCACHE_MAX_UNKNOWN_UCAST_CLIENTS) || \
     (FCACHE_CONFIG_MAX_UNKNOWN_UCAST_CLIENTS < FCACHE_CONFIG_MAX_UNKNOWN_UCAST_GROUPS) || \
     (FCACHE_CONFIG_MAX_UNKNOWN_UCAST_CLIENTS < FCACHE_CONFIG_MAX_UNKNOWN_UCAST_CLIENTS_PER_GROUP))
#error "Invalid number of Flow Cache Unknown Ucast Clients system wide"
#endif

#if ((FCACHE_CONFIG_MAX_UNKNOWN_UCAST_FLOW_ENTRIES < FCACHE_MIN_UNKNOWN_UCAST_FLOW_ENTRIES) || \
     (FCACHE_CONFIG_MAX_UNKNOWN_UCAST_FLOW_ENTRIES > FCACHE_MAX_UNKNOWN_UCAST_FLOW_ENTRIES))
#error "Invalid number of Flow Cache Unknown Ucast flow entries"
#endif
#endif

#if ((FCACHE_CONFIG_MAX_FDB_ENTRIES < FCACHE_MIN_FDB_ENTRIES) || \
     (FCACHE_CONFIG_MAX_FDB_ENTRIES > FCACHE_MAX_FDB_ENTRIES))
#error "Invalid number of Flow Cache FDB entries"
#endif

#if ((FCACHE_CONFIG_MAX_HOST_DEV_ENTRIES < FCACHE_MIN_HOST_DEV_ENTRIES) || \
     (FCACHE_CONFIG_MAX_HOST_DEV_ENTRIES > FCACHE_MAX_HOST_DEV_ENTRIES))
#error "Invalid number of Flow Cache Host Dev entries"
#endif

#if ((FCACHE_CONFIG_MAX_HOST_MAC_ENTRIES < FCACHE_MIN_HOST_MAC_ENTRIES) || \
     (FCACHE_CONFIG_MAX_HOST_MAC_ENTRIES > FCACHE_MAX_HOST_MAC_ENTRIES))
#error "Invalid number of Flow Cache Host MAC entries"
#endif

/* default value for flow idle timers */
#define FCACHE_TCP_FLOW_IDLE_SEC            60
#define FCACHE_UDP_FLOW_IDLE_SEC            120
#define FCACHE_MCAST_FLOW_IDLE_SEC          120
#define FCACHE_L2_FLOW_IDLE_SEC             120
#define FCACHE_OTHER_FLOW_IDLE_SEC          120
#if defined(CONFIG_BCM_UNKNOWN_UCAST)
#define FCACHE_UNKNOWN_UCAST_FLOW_IDLE_SEC  10
#endif

/*
 *------------------------------------------------------------------------------
 * Function Name: fcachedrv_update_slice_drift
 * Description  : Update the slice_drift based on the current interval & slices
 *------------------------------------------------------------------------------
 */
static void fcachedrv_update_slice_drift(void)
{
    int drift_msec;
    drift_msec = fcacheDrv_g.interval_msec - 
                    (fcacheDrv_g.slice_period_msec * fcacheDrv_g.num_slices);

    if (drift_msec >= 0) /* +ive drift */
    {
        fcacheDrv_g.slice_drift_jiffies = msecs_to_jiffies(drift_msec); /* +ve drift */
    }
    else
    {
        fcacheDrv_g.slice_drift_jiffies = -msecs_to_jiffies(-drift_msec); /* -ive drift */
    }
    return;
}
/*
 *------------------------------------------------------------------------------
 * Function Name: fcachedrv_get_slice_period
 * Description  : Calculate the slice period given the interval & num_slices
 *------------------------------------------------------------------------------
 */
static int fcachedrv_get_slice_period(uint32_t intvl_msec, const uint32_t num_slices, uint32_t *period_msec_p)
{
    uint32_t granularity_msec = jiffies_to_msecs(1);
    uint32_t start_msec = FCACHE_SLICE_PERIOD_MIN_MSEC;
    uint32_t period_msec = 0;
    uint32_t found = 0;
    uint32_t drift_msec;
    uint32_t last_drift_msec = ~0;

    /* Make sure start period is not less than granularity */
    if (start_msec < granularity_msec)
    {
        start_msec = granularity_msec;
    }

    /* Find the lowest possible slice period that can fit the num_slices */
    for (period_msec = start_msec; period_msec < intvl_msec; period_msec += granularity_msec)
    {   
        /* Stay below total interval and have some waste/drift if we can fit */     
        if (intvl_msec >= (period_msec*num_slices))
        {
            drift_msec = intvl_msec - (period_msec*num_slices);
        }
        else
        {
            drift_msec = (period_msec*num_slices) - intvl_msec;
            /* Don't overshoot more than one period - can't accomodate in drift adjustment */
            if (drift_msec > period_msec)
            {
                break;
            }
        }
        /* Also try to keep minimum drift for better distribution */
        if (last_drift_msec > drift_msec )
        {
            found = 1;
            last_drift_msec = drift_msec;
            *period_msec_p = period_msec;
        }
    }
    if (found) return 0;

    /* Find min intvl_msec */
    for (intvl_msec = FCACHE_REFRESH_MAX_MSEC; period_msec < intvl_msec; period_msec += granularity_msec)
    {   
        /* Stay below total interval and have some waste/drift if we can fit */     
        if (intvl_msec >= (period_msec*num_slices))
        {
            drift_msec = intvl_msec - (period_msec*num_slices);
        }
        else
        {
            drift_msec = (period_msec*num_slices) - intvl_msec;
            /* Don't overshoot more than one period - can't accomodate in drift adjustment */
            if (drift_msec > period_msec)
            {
                break;
            }
        }
        /* Also try to keep minimum drift for better distribution */
        if (last_drift_msec > drift_msec )
        {
            return period_msec*num_slices;
        }
    }

    return !found;
}
/*
 *------------------------------------------------------------------------------
 * Function Name: fcachedrv_get_slice_data
 * Description  : Called at boot time to get slice data (period, slices, entries)
 *------------------------------------------------------------------------------
 */
static int __init fcachedrv_get_slice_data(const uint32_t max_ent, const uint32_t intvl_msec,
                                    uint32_t *slice_period_msec_p, uint32_t *num_slices_p, uint32_t *num_slice_ent_p)
{
    uint32_t granularity_msec = jiffies_to_msecs(1);
    uint32_t start_msec = FCACHE_SLICE_PERIOD_MIN_MSEC;
    uint32_t num_ent = 0;
    uint32_t num_slices = 0;
    uint32_t period_msec = 0;
    uint32_t found = 0;

    /* Make sure start period is not less than granularity */
    if (start_msec < granularity_msec)
    {
        start_msec = granularity_msec;
    }

    /* Find the lowest possible slice period that can keep num entries between min/max */
    for (period_msec = start_msec; period_msec < intvl_msec && !found; period_msec += granularity_msec)
    {
        /* Get the max possible slices */
        num_slices = intvl_msec / period_msec;
        /* Adjust slices if some interval is left over */
        if (intvl_msec % period_msec)
        {
            num_slices++;
        }
        /* Get the max possible entries per slice */
        num_ent = max_ent/num_slices;
        /* distribute the left over entries over max possible slices */
        if (max_ent % num_slices)
        {
            num_ent++;
        }
        /* Make sure we stay in range */
        if (num_ent >= FCACHE_SLICE_MIN_ENT && num_ent <= FCACHE_SLICE_MAX_ENT)
        {
            found = 1;
            break;
        }
    }

    if (found)
    {
        *slice_period_msec_p = period_msec;
        *num_slices_p = num_slices;
        *num_slice_ent_p = num_ent;
        print("max_ent = %u intvl_msec = %u num_slices = %u num_ent = %u period_msec = %u \n", 
              max_ent, intvl_msec, num_slices, num_ent, period_msec);
    }
    else
    {
        print("Invalid : max_ent = %u intvl_msec = %u \n", max_ent, intvl_msec);
        return FCACHE_ERROR;
    }
    return FCACHE_SUCCESS;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fcacheIntervalMsec
 * Description  : Exported fcache API to reset the timeout interval
 *------------------------------------------------------------------------------
 */
int fcacheIntervalMsec(int interval_msec)
{
    unsigned long newtime;
    uint32_t period_msec;
    int min_interval_msec;

    if ( interval_msec < FCACHE_REFRESH_MIN_MSEC || interval_msec > FCACHE_REFRESH_MAX_MSEC)
    {
       fc_error( "invalid timer value %d ; Range <%u:%u>", interval_msec, 
                 FCACHE_REFRESH_MIN_MSEC, FCACHE_REFRESH_MAX_MSEC);
       return FCACHE_ERROR;
    }

    /* Number of slices and entries per slice remain constant as set at boot-time */
    min_interval_msec = fcachedrv_get_slice_period(interval_msec, fcacheDrv_g.num_slices, &period_msec);
    if ( min_interval_msec )
    {
        fc_error( "invalid timer value minimum %d to fit num_slices %u ", min_interval_msec, fcacheDrv_g.num_slices);
        return FCACHE_ERROR;
    }
    /* Update the interval, slice period and notify fcache */
    fcacheDrv_g.interval_msec = interval_msec;
    fcacheDrv_g.slice_period_msec = period_msec;
    fcache_interval_sec( interval_msec / 1000, 1000/period_msec);
    /* Update the new drift value */
    fcachedrv_update_slice_drift();
    fcacheDrv_g.slice_delay_cnt = 0;
    fcacheDrv_g.slice_delay_max = 0;


    pathstat_calc_slice_step( msecs_to_jiffies(fcacheDrv_g.slice_period_msec) );

    /* restart the timer */
    newtime = jiffies + msecs_to_jiffies(fcacheDrv_g.slice_period_msec);
    mod_timer( &fcacheDrv_g.timer, newtime );        /* kick start timer */
    return FCACHE_SUCCESS;
}


/*
 *------------------------------------------------------------------------------
 * Function Name: fcachedrv_callback
 * Description  : Callback function for fcachedrv events.
 *------------------------------------------------------------------------------
 */
static void fcachedrv_callback(void *data)
{
    BLOG_WAKEUP_WORKER_THREAD_NO_PREEMPT((wq_info_t *)data, BLOG_WORK_AVAIL);
}


/*
 *------------------------------------------------------------------------------
 * Function Name: fcachedrv_flush_params
 * Description  : notify the event and wait for the event to complete
 *------------------------------------------------------------------------------
 */
static int fcachedrv_flush_params(BlogFlushParams_t *blogFlushParams_p)
{
    int count = 0;

    if (blog_preemptible_task() && fcacheDrv_g.fc_evt_thread_running && 
            blog_notify_proc_mode_g == BLOG_NOTIFY_PROC_MODE_HYBRID)
    {
        wq_info_t   *fcachedrv_thread; /* IOCTL calling thread */
        fcachedrv_thread = kmalloc(sizeof(wq_info_t), GFP_KERNEL);
        if (!fcachedrv_thread)
        {
            dbgl_print(DBG_CTLFL, "Failed to allocate fcachedrv_thread\n");
            return -ENOMEM;
        }
        fcachedrv_thread->work_avail = 0;
        fcachedrv_thread->wakeup_done = false;
        spin_lock_init(&fcachedrv_thread->wakeup_lock);
        init_waitqueue_head(&fcachedrv_thread->wqh);

        blog_lock();
        count = fc_flush_params(BLOG_NOTIFY_API_ASYNC, blogFlushParams_p, fcachedrv_callback, 
                fcachedrv_thread);
        blog_unlock();

        dbgl_print(DBG_CTLFL, "Waiting in blogFlushParams_p<%px>...\n", 
                blogFlushParams_p);
        do 
        {
            wait_event_interruptible(fcachedrv_thread->wqh, 
                fcachedrv_thread->work_avail);
        } while (!(fcachedrv_thread->work_avail & BLOG_WORK_AVAIL));

        /* here spinlock ensures no race condition on wait_event, 
         * in between setting work_avail and wakeup
         */
        spin_lock_bh(&fcachedrv_thread->wakeup_lock);
        if(fcachedrv_thread->wakeup_done == false)
            WARN(1, "fcachedrv_flush_params improrper wakeup\n");
        spin_unlock_bh(&fcachedrv_thread->wakeup_lock);

        kfree(fcachedrv_thread);
        dbgl_print(DBG_CTLFL, "Done. blogFlushParams ");
    } 
    else
    {
        blog_lock();
        count = fc_flush_params(BLOG_NOTIFY_API_SYNC, blogFlushParams_p, NULL, NULL);
        blog_unlock();
    }
    return count;
}


#define BLOG_LOCK_REQUIRED(cmd) \
((cmd != FCACHE_IOCTL_GET_FLWSTATS_NUM) && (cmd != FCACHE_IOCTL_GET_NFFLWSTATS_NUM) && \
 (cmd != FCACHE_IOCTL_DUMP_FLWSTATS) &&    (cmd != FCACHE_IOCTL_DUMP_NFFLWSTATS) && \
 (cmd != FCACHE_IOCTL_CREATE_FLWSTATS) && \
 (cmd != FCACHE_IOCTL_GET_FLWSTATS) &&     (cmd != FCACHE_IOCTL_GET_NFFLWSTATS) && \
 (cmd != FCACHE_IOCTL_DELETE_FLWSTATS) &&  (cmd != FCACHE_IOCTL_DELETE_FLWSTATS) && \
 (cmd != FCACHE_IOCTL_CLEAR_FLWSTATS) &&   (cmd != FCACHE_IOCTL_CLEAR_NFFLWSTATS))

/*
 *------------------------------------------------------------------------------
 * Function Name: fcacheDrvIoctl
 * Description  : Main entry point to handle user applications IOCTL requests
 *                Flow Cache Utility.
 * Returns      : 0 - success or error
 *------------------------------------------------------------------------------
 */
static long fcacheDrvIoctl(struct file *filep, unsigned int command, 
                           unsigned long arg)
{
    FcacheIoctl_t cmd;
    int ret = FCACHE_SUCCESS;

    if ( command > FCACHE_IOCTL_INVALID )
        cmd = FCACHE_IOCTL_INVALID;
    else
        cmd = (FcacheIoctl_t)command;

    dbgl_print( DBG_EXTIF, "cmd<%d> %s arg<%lu>",
                command, FCACHE_DRV_IOCTL_NAME(cmd), arg );

    /* protect the fc linked lists by disabling all interrupts */
    switch ( cmd )
    {
        case FCACHE_IOCTL_STATUS :
        {
            FcStatusInfo_t fcStatusInfo = {};

            /* Copy statusInfo structure from user space to kernel space */
            if(copy_from_user((void*) &fcStatusInfo, (void*) arg, sizeof(FcStatusInfo_t)))
            {
                printk("%s:%d: copy_from_user failed", __FUNCTION__, __LINE__ );
                ret = -EFAULT;
                break;
            }

            fcStatusInfo.interval = fcacheDrv_g.interval_msec;

            /* Get statusInfo from fc */
            blog_lock();
            fc_status_ioctl(&fcStatusInfo);
            blog_unlock();

            /* Copy structure back to user space */
            if(copy_to_user((void*) arg, (void*) &fcStatusInfo, sizeof(FcStatusInfo_t)))
            {
                printk("%s:%d: copy_to_user failed", __FUNCTION__, __LINE__ );
            }

            break;
        }

        case FCACHE_IOCTL_ENABLE :
        {
            pr_info("NOTE: Flow-cache acceleration is being enabled\n");
            blog_lock();
            fc_bind_blog( 1 );
            blog_unlock();
            break;
        }

        case FCACHE_IOCTL_DISABLE :
        {
            pr_info("NOTE: Flow-cache acceleration is being disabled\n");
            blog_lock();
            fc_bind_blog( 0 );
            blog_unlock();
            break;
        }

        case FCACHE_IOCTL_FLUSH:
        {
            FcFlushParams_t fcFlushParams = {};
            BlogFlushParams_t blogFlushParams = {};
            int count;

            /* Copy flushParams structure from user space to kernel space */
            if(copy_from_user((void*) &fcFlushParams, (void*) arg, sizeof(fcFlushParams)))
            {
                printk("%s:%d: copy_from_user failed", __FUNCTION__, __LINE__ );
            }

            /* Copy from fcFlush to blogFlush - no memcpy */
            blogFlushParams.flush_all = (fcFlushParams.flags & FCACHE_FLUSH_ALL) ? 1 : 0;
            blogFlushParams.flush_flow = (fcFlushParams.flags & FCACHE_FLUSH_FLOW) ? 1 : 0;
            blogFlushParams.flush_dev = (fcFlushParams.flags & FCACHE_FLUSH_DEV) ? 1 : 0;
            blogFlushParams.flush_dstmac = (fcFlushParams.flags & FCACHE_FLUSH_DSTMAC) ? 1 : 0;
            blogFlushParams.flush_srcmac = (fcFlushParams.flags & FCACHE_FLUSH_SRCMAC) ? 1 : 0;
            blogFlushParams.flush_hw = (fcFlushParams.flags & FCACHE_FLUSH_HW) ? 1 : 0;
            memcpy(blogFlushParams.mac, fcFlushParams.mac, sizeof(blogFlushParams.mac));
            blogFlushParams.devid = fcFlushParams.devid;
            blogFlushParams.flowid = fcFlushParams.flowid;
            if (blogFlushParams.flush_dev)
            {
                blogFlushParams.flush_chan = (fcFlushParams.flags & FCACHE_FLUSH_CHAN) ? 1 : 0;
                blogFlushParams.chan_id = fcFlushParams.chanid;
            }

            count = fcachedrv_flush_params(&blogFlushParams);

            dbgl_print( DBG_EXTIF, "Flow Cache flushed %d items\n", count );

            break;
        }

        case FCACHE_IOCTL_DEFER:
        {
            blog_lock();
            ret = fcacheDefer( (uint16_t) arg );
            blog_unlock();
            dbgl_print( DBG_EXTIF,
                 "Packet Hw flow activates after %d hits in Sw Fcache\n",
                 ret );
            break;
        }

        case FCACHE_IOCTL_SW_DEFER:
        {
            blog_lock();
            ret = fcache_set_sw_defer_count( (uint16_t) arg );
            blog_unlock();
            dbgl_print( DBG_EXTIF,
                 "Packet Sw flow activates after %d hits in Linux\n",
                 ret );
            break;
        }

        case FCACHE_IOCTL_LOW_PKT_RATE:
        {
            blog_lock();
            ret = fcache_set_low_pkt_rate( (int) arg );
            blog_unlock();
            dbgl_print( DBG_EXTIF,
                 "Flow low pkt rate %d hits\n",
                 ret );
            break;
        }
 
        case FCACHE_IOCTL_MCAST:
        {
            blog_lock();
            blog_support_mcast( arg );
            blog_unlock();
            break;
        }

        case FCACHE_IOCTL_MCAST_LEARN_PKT_DROP:
        {
            blog_lock();
            blog_mcast_learn_pkt_drop( arg );
            blog_unlock();
            break;
        }

        case FCACHE_IOCTL_ACCEL_MODE:
        {
#if defined(CONFIG_BCM_FHW)
            if (arg == BLOG_ACCEL_MODE_L23)
            {
                uint32_t cap_mask = (1<<HW_CAP_L2_UCAST);

                if (!fhw_is_hw_cap_enabled(cap_mask))
                {
                    printk( CLRbold2 "WARNING: No HW acceleration support for L2 flows" CLRnl );
                    ret = FCACHE_ERROR;
                    break;
                }
            }
#endif
            if (arg == BLOG_ACCEL_MODE_L23 && fcacheDrv_g.l3_mode_only)
            {
                printk( CLRbold2 "WARNING: L2 flows supported only when br_netfilter is unloaded or compiled out" CLRnl );
                ret = FCACHE_ERROR;
                break;
            }
            blog_lock();
            blog_support_accel_mode( arg );
            blog_unlock();
            break;
        }

        case FCACHE_IOCTL_SET_HW_ACCEL:
        {
#if defined(CONFIG_BCM_FHW)
            int hw_disable = arg ? 0 : 1;
            blog_lock();
            fhw_set_hw_accel( arg );
            blog_unlock();

            if (hw_disable) /* Disable HW accel */
            {
                BlogFlushParams_t blogFlushParams = {};
                blogFlushParams.flush_hw = 1;
                fcachedrv_flush_params(&blogFlushParams);
            }
            /* Update hw support for active flows if hw_accel is getting re-enabled 
             * During hw_disable, flush_hw process will update the hw_support for
             * for each flow as it deactivates the flow. */
            if (!hw_disable)
            {
                blog_lock();
                fc_update_hw_support();
                blog_unlock();
            }
#else
            printk( CLRbold2 "WARNING: No HW acceleration support builtin" CLRnl );
#endif
            break;
        }

        case FCACHE_IOCTL_SET_TX_THREAD:
        {
#if defined(CONFIG_FCACHE_TX_THREAD)
            fc_tx_thread_use_set(arg?1:0);
#else
            printk( CLRbold2 "WARNING: No tx thread support for this device" CLRnl );
            ret = FCACHE_ERROR;
#endif
            break;
        }

        case FCACHE_IOCTL_SET_TX_THREAD_IDELAY:
        {
#if defined(CONFIG_FCACHE_TX_THREAD)
            fc_tx_thread_idelay_set(arg);
#else
            printk( CLRbold2 "WARNING: No tx thread support for this device" CLRnl );
            ret = FCACHE_ERROR;
#endif
            break;
        }

        case FCACHE_IOCTL_IPV6:
        {
            blog_lock();
            blog_support_ipv6( arg );
            blog_unlock();
            break;
        }

        case FCACHE_IOCTL_RESET_STATS:
        {
            blog_lock();
            ret = fcache_reset_stats();
            blog_unlock();
            break;
        }

        case FCACHE_IOCTL_MONITOR:
        {
            blog_lock();
            ret = fcacheMonitor( (arg) ? 1 : 0 );
            blog_unlock();
            break;
        }

        case FCACHE_IOCTL_TIMER:
        {
            blog_lock();
            ret = fcacheIntervalMsec( (int) arg );
            blog_unlock();
            break;
        }

        case FCACHE_IOCTL_GET_FLWSTATS_NUM:
        {
            /* get queries entry number */
            ret = flwStatsGetQueryNum();

            break;
        }

        case FCACHE_IOCTL_GET_NFFLWSTATS_NUM:
        {
            /* get queries entry number */
            ret = nfFlwStatsGetQueryNum();
            break;
        }

        case FCACHE_IOCTL_DUMP_FLWSTATS:
        {
            FlwStatsDumpInfo_t flwStDumpInfo;
            FlwStatsDumpEntryInfo_t *flwStDumpEntry;
            int num_entries = flwStatsGetQueryNum();

            /* Copy dump structure from user space to kernel space */
            if(copy_from_user((void*) &flwStDumpInfo, (void *) arg, sizeof(FlwStatsDumpInfo_t)))
            {
                printk("%s:%d: copy_from_user failed", __FUNCTION__, __LINE__ );
                ret = FCACHE_ERROR;
                break;
            }

            if(is_compat_task())
            {
                BCM_IOC_PTR_ZERO_EXT(flwStDumpInfo.FlwStDumpEntry);
            }

            if(num_entries < 0)
                num_entries = 0;

            if(flwStDumpInfo.num_entries > num_entries)
                flwStDumpInfo.num_entries = num_entries;

            if (flwStDumpInfo.num_entries == 0)
            {
                // Handle the zero case gracefully without allocating
                ret = FCACHE_ERROR;
                break;
            }

            flwStDumpEntry = kcalloc(flwStDumpInfo.num_entries, sizeof(FlwStatsDumpEntryInfo_t), GFP_KERNEL);

            if(flwStDumpEntry)
            {
                /* fill dump info structure */
                ret = flwStatsDumpToStruct(&flwStDumpInfo, flwStDumpEntry);

                if(ret == 0)/* Copy structure back to user space */		
                {
                    if(copy_to_user((void*) arg, (void*) &flwStDumpInfo, sizeof(FlwStatsDumpInfo_t)))
                    {
                        printk("%s:%d: copy_to_user failed", __FUNCTION__, __LINE__ );
                    }
                    if(copy_to_user((void *)(flwStDumpInfo.FlwStDumpEntry), (void *)flwStDumpEntry,
                            (sizeof(FlwStatsDumpEntryInfo_t)*(flwStDumpInfo.num_entries))))
                    {
                        printk("%s:%d: copy_to_user failed", __FUNCTION__, __LINE__ );
                    }
                }
                kfree(flwStDumpEntry);
            }
            else
            {
                ret = -2;
            }
            break;
        }

        case FCACHE_IOCTL_DUMP_NFFLWSTATS:
        {
            NfFlwStatsDumpInfo_t flwStDumpInfo;
            NfFlwStatsDumpEntryInfo_t *flwStDumpEntry;
            int num_entries = nfFlwStatsGetQueryNum();

            /* Copy dump structure from user space to kernel space */
            if(copy_from_user((void*) &flwStDumpInfo, (void *) arg, sizeof(NfFlwStatsDumpInfo_t)))
            {
                printk("%s:%d: copy_from_user failed", __FUNCTION__, __LINE__ );
                ret = FCACHE_ERROR;
                break;
            }

            if(is_compat_task())
            {
                BCM_IOC_PTR_ZERO_EXT(flwStDumpInfo.FlwStDumpEntry);
            }

            if(num_entries < 0)
                num_entries = 0;

            if(flwStDumpInfo.num_entries > num_entries)
                flwStDumpInfo.num_entries = num_entries;

            if (flwStDumpInfo.num_entries == 0)
            {
                // Handle the zero case gracefully without allocating
                ret = FCACHE_ERROR;
                break;
            }

            flwStDumpEntry = kcalloc(flwStDumpInfo.num_entries, sizeof(NfFlwStatsDumpEntryInfo_t), GFP_KERNEL);

            if(flwStDumpEntry)
            {
                /* fill dump info structure */
                ret = nfFlwStatsDumpToStruct(&flwStDumpInfo, flwStDumpEntry);

                if(ret == 0)/* Copy structure back to user space */		
                {
                    if(copy_to_user((void*) arg, (void*) &flwStDumpInfo, sizeof(NfFlwStatsDumpInfo_t)))
                    {
                        printk("%s:%d: copy_to_user failed", __FUNCTION__, __LINE__ );
                    }
                    if(copy_to_user((void *)(flwStDumpInfo.FlwStDumpEntry), (void *)flwStDumpEntry,
                            (sizeof(NfFlwStatsDumpEntryInfo_t)*(flwStDumpInfo.num_entries))))
                    {
                        printk("%s:%d: copy_to_user failed", __FUNCTION__, __LINE__ );
                    }
                }
                kfree(flwStDumpEntry);
            }
            else
            {
                ret = -2;
            }
            break;
        }

        case FCACHE_IOCTL_CREATE_FLWSTATS:
        {
            FlwStatsQueryInfo_t query;

            /* Copy query structure from user space to kernel space */
            if(copy_from_user((void*) &query, (void*) arg,
                sizeof(FlwStatsQueryInfo_t)))

            {
                printk("%s:%d: copy_from_user failed", __FUNCTION__, __LINE__ );
            }

            /* Create query */
            ret = flwStatsCreateQuery(&query);

            /* Copy structure back to user space */
            if(copy_to_user((void*) arg, (void*) &query,
                sizeof(FlwStatsQueryInfo_t)))
            {
                printk("%s:%d: copy_to_user failed", __FUNCTION__, __LINE__ );
            }
            break;
        }

        case FCACHE_IOCTL_RESERVE_NFFLWSTATS:
        {
            FlwStatsQueryInfo_t queryinfo;

            /* Copy query structure from user space to kernel space */
            if(copy_from_user((void*) &queryinfo, (void*) arg,
                sizeof(FlwStatsQueryInfo_t)))

            {
                printk("%s:%d: copy_from_user failed", __FUNCTION__, __LINE__ );
            }

            /* Run query */
            ret = nfFlwStatsReserveQuery(&queryinfo);

            /* Copy structure back to user space */
            if(copy_to_user((void*) arg, (void*) &queryinfo,
                sizeof(FlwStatsQueryInfo_t)))
            {
                printk("%s:%d: copy_to_user failed", __FUNCTION__, __LINE__ );
            }
            break;
        }

        case FCACHE_IOCTL_GET_FLWSTATS:
        {
            FlwStatsQueryInfo_t queryinfo;

            /* Copy query structure from user space to kernel space */
            if(copy_from_user((void*) &queryinfo, (void*) arg,
                sizeof(FlwStatsQueryInfo_t)))

            {
                printk("%s:%d: copy_from_user failed", __FUNCTION__, __LINE__ );
            }

            /* Run query */
            ret = flwStatsGetQuery(&queryinfo);

            /* Copy structure back to user space */
            if(copy_to_user((void*) arg, (void*) &queryinfo,
                sizeof(FlwStatsQueryInfo_t)))
            {
                printk("%s:%d: copy_to_user failed", __FUNCTION__, __LINE__ );
            }
            break;
        }

        case FCACHE_IOCTL_GET_NFFLWSTATS:
        {
            FlwStatsQueryInfo_t queryinfo;

            /* Copy query structure from user space to kernel space */
            if(copy_from_user((void*) &queryinfo, (void*) arg,
                sizeof(FlwStatsQueryInfo_t)))

            {
                printk("%s:%d: copy_from_user failed", __FUNCTION__, __LINE__ );
            }

            /* Run query */
            ret = nfFlwStatsGetQuery(&queryinfo);

            /* Copy structure back to user space */
            if(copy_to_user((void*) arg, (void*) &queryinfo,
                sizeof(FlwStatsQueryInfo_t)))
            {
                printk("%s:%d: copy_to_user failed", __FUNCTION__, __LINE__ );
            }
            break;
        }

        case FCACHE_IOCTL_DELETE_FLWSTATS:
        {
            FlwStatsQueryInfo_t queryinfo;

            /* Copy query structure from user space to kernel space */
            if(copy_from_user((void*) &queryinfo, (void*) arg,
                sizeof(FlwStatsQueryInfo_t)))

            {
                printk("%s:%d: copy_from_user failed", __FUNCTION__, __LINE__ );
            }

            /* Run delete. No need to copy back structure - we only 
               return an error code */
            ret = flwStatsDeleteQuery(&queryinfo);
            break;
        }

        case FCACHE_IOCTL_CLEAR_FLWSTATS:
        {
            FlwStatsQueryInfo_t queryinfo;

            /* Copy query structure from user space to kernel space */
            if(copy_from_user((void*) &queryinfo, (void*) arg,
                sizeof(FlwStatsQueryInfo_t)))

            {
                printk("%s:%d: copy_from_user failed", __FUNCTION__, __LINE__ );
            }

            /* Clear counters. No need to copy back structure - we only 
               return an error code */
            ret = flwStatsClearQuery(&queryinfo);
            break;
        }

        case FCACHE_IOCTL_DELETE_NFFLWSTATS:
        {
            FlwStatsQueryInfo_t queryinfo;

            /* Copy query structure from user space to kernel space */
            if(copy_from_user((void*) &queryinfo, (void*) arg,
                sizeof(FlwStatsQueryInfo_t)))

            {
                printk("%s:%d: copy_from_user failed", __FUNCTION__, __LINE__ );
            }

            /* Run delete. No need to copy back structure - we only 
               return an error code */
            ret = nfFlwStatsDeleteQuery(&queryinfo);
            break;
        }

        case FCACHE_IOCTL_CLEAR_NFFLWSTATS:
        {
            FlwStatsQueryInfo_t queryinfo;

            /* Copy query structure from user space to kernel space */
            if(copy_from_user((void*) &queryinfo, (void*) arg,
                sizeof(FlwStatsQueryInfo_t)))

            {
                printk("%s:%d: copy_from_user failed", __FUNCTION__, __LINE__ );
            }

            /* Clear counters. No need to copy back structure - we only 
               return an error code */
            ret = nfFlwStatsClearQuery(&queryinfo);
            break;
        }

        case FCACHE_IOCTL_GET_FLOWSTATS_POLL_PARAMS:
        {
            FlwStatsPollParams_t pollparams = {};

            if (!(ret = flwStatsGetPollParams(&pollparams)))
            {
                if(copy_to_user((void *)arg, (void *)&pollparams,
                        sizeof(FlwStatsPollParams_t)))
                {
                    printk("%s:%d: copy_to_user failed", __FUNCTION__, __LINE__ );
                }
            }
            break;
        }

        case FCACHE_IOCTL_SET_FLOWSTATS_POLL_PARAMS:
        {
            FlwStatsPollParams_t pollparams;

            if(copy_from_user((void *)&pollparams, (void *)arg,
                    sizeof(FlwStatsPollParams_t)))

            {
                printk("%s:%d: copy_from_user failed", __FUNCTION__, __LINE__ );
            }

            ret = flwStatsSetPollParams(&pollparams);
            break;
        }

        case FCACHE_IOCTL_GRE:
        {
#if defined(CONFIG_BLOG_GRE)
            blog_lock();
            blog_support_gre( arg );
            blog_unlock();
#else
            printk( CLRbold2 "WARNING: GRE acceleration support disabled" CLRnl );
#endif
            break;
        }

        case FCACHE_IOCTL_L2TP:
        {
            blog_lock();
            blog_support_l2tp( arg );
            blog_unlock();
            break;
        }
	
        case FCACHE_IOCTL_DEBUG :
        {
#if defined(CC_CONFIG_FCACHE_DEBUG)
            int layer = (arg>>8) & 0xFF;
            int level = arg & 0xFF;

            blog_lock();
            switch ( layer )
            {
                case FCACHE_DBG_DRV_LAYER: 
                    ret = fcacheDrvDebug( level );
                    break;

                case FCACHE_DBG_FC_LAYER:  
                    ret = fcacheDebug( level );
                    break;
                    
                case FCACHE_DBG_PATHSTAT_LAYER:  
                    ret = fcachePathstatDebug( level );
                    break;                    
                    
#if defined(CONFIG_BCM_FHW)
                case FCACHE_DBG_FHW_LAYER:  
                    ret = fcacheFhwDebug( level );
                    break;
#endif                    

                default: 
                    ret = FCACHE_ERROR;
            }
            blog_unlock();
#else
            fc_error( "CC_CONFIG_FCACHE_DEBUG not defined");
            ret = FCACHE_ERROR;
#endif
            break;
        }

        case FCACHE_IOCTL_DUMP_DEBUG_INFO:
        {
            FcDumpInfoParams_t dumpParams;

            if(copy_from_user((void *)&dumpParams, (void *)arg,
                           sizeof(dumpParams)))

            {
                printk("%s:%d: copy_from_user failed", __FUNCTION__, __LINE__ );
            }
            switch (dumpParams.op)
            {
                case FCACHE_DUMP_OPT_BLOG_INFO:
                {
                    blog_lock();
                    fcache_dump_flow_blog_info( dumpParams.blog.arg );
                    blog_unlock();
                    break;
                }

                case FCACHE_DUMP_OPT_MCAST_BM_INFO:
                {
                    blog_lock();
                    fcache_dump_group_bitmap_info(group_type_mcast,
                                                  dumpParams.mcast_bm.num_of_bm,
                                                  dumpParams.mcast_bm.bm_start_idx,
                                                  dumpParams.mcast_bm.only_in_use_bm);
                    blog_unlock();
                    break;
                }

#if defined(CONFIG_BCM_UNKNOWN_UCAST)
                case FCACHE_DUMP_OPT_UNKNOWN_UCAST_BM_INFO:
                {
                    blog_lock();
                    fcache_dump_group_bitmap_info(group_type_unknown_ucast,
                                                  dumpParams.mcast_bm.num_of_bm,
                                                  dumpParams.mcast_bm.bm_start_idx,
                                                  dumpParams.mcast_bm.only_in_use_bm);
                    blog_unlock();
                    break;
                }
#endif

                default:
                {
                    fc_error( "Invalid Dump Opt [%u]", dumpParams.op );
                    ret = FCACHE_ERROR;
                    break;
                }
            }
            break;
        }

        case FCACHE_IOCTL_TCP_ACK_MFLOWS:
        {
            blog_lock();
            blog_support_set_tcp_ack_mflows( arg );
            blog_unlock();
            break;
        }

        case FCACHE_IOCTL_SET_NOTIFY_PROC_MODE:
        {
            blog_lock();
            blog_set_notify_proc_mode( arg );
            blog_unlock();
            break;
        }
 
        case FCACHE_IOCTL_4O6_FRAG:
        {
            blog_lock();
            blog_support_4o6_frag( arg );
            blog_unlock();
            break;
        }

        case FCACHE_IOCTL_TOS_MFLOWS:
        {
            blog_lock();
            blog_support_set_tos_mflows( arg );
            blog_unlock();
            break;
        }

#if defined(CONFIG_BCM_UNKNOWN_UCAST)
        case FCACHE_IOCTL_UNKNOWN_UCAST:
        {
            blog_lock();
            blog_support_set_unknown_ucast( arg );
            blog_unlock();
            break;
        }

        case FCACHE_IOCTL_IDLE_TIMER_UNKNOWN_UCAST:
        {
            blog_lock();
            ret = fcache_set_unknown_ucast_flow_idle_timer((uint16_t) arg);
            blog_unlock();
            break;
        }
#endif
        case FCACHE_IOCTL_IDLE_TIMER_TCP:
        {
            blog_lock();
            ret = fcache_set_tcp_flow_idle_timer((uint16_t) arg);
            blog_unlock();
            break;
        }

        case FCACHE_IOCTL_IDLE_TIMER_UDP:
        {
            blog_lock();
            ret = fcache_set_udp_flow_idle_timer((uint16_t) arg);
            blog_unlock();
            break;
        }

        case FCACHE_IOCTL_IDLE_TIMER_L2:
        {
            blog_lock();
            ret = fcache_set_l2_flow_idle_timer((uint16_t) arg);
            blog_unlock();
            break;
        }

        case FCACHE_IOCTL_IDLE_TIMER_MCAST:
        {
            blog_lock();
            ret = fcache_set_mcast_flow_idle_timer((uint16_t) arg);
            blog_unlock();
            break;
        }

        case FCACHE_IOCTL_IDLE_TIMER_OTHER:
        {
            blog_lock();
            ret = fcache_set_other_flow_idle_timer((uint16_t) arg);
            blog_unlock();
            break;
        }

        case FCACHE_IOCTL_PURE_LLC:
        {
            blog_lock();
            blog_support_set_pure_llc( arg );
            blog_unlock();
            break;
        }

        default:
        {
            fc_error( "Invalid cmd[%u]", command );
            ret = FCACHE_ERROR;
        }
    }

    return ret;

} /* fcacheDrvIoctl */

/*
 *------------------------------------------------------------------------------
 * Function Name: fcacheDrvOpen
 * Description  : Called when a user application opens this device.
 * Returns      : 0 - success
 *------------------------------------------------------------------------------
 */
int fcacheDrvOpen(struct inode *inode, struct file *filp)
{
    dbgl_print( DBG_EXTIF, "Access Flow Cache Char Device" );
    if ( !capable(CAP_NET_ADMIN) )
    {
        return -EPERM;
    }
    return FCACHE_SUCCESS;
} /* fcacheDrvOpen */

/*
 *------------------------------------------------------------------------------
 * Function Name: fcacheDrvTimer
 * Description  : Periodic slice timer callback. Passes timeout to fcache.o
 * Flow Cache timer interval is divided into a number of slice intervals.
 * The distribution of fcache entries to a slice interval is based on slice
 * mask, which is number of slices minus 1. The number of slices is max 
 * flow cache entries divided by number of entries served in one slice timer.
 *------------------------------------------------------------------------------
 */

#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
void fcacheDrvTimer(unsigned long data)
#else
void fcacheDrvTimer(struct timer_list *timer_p)
#endif
{
    BLOG_WAKEUP_WORKER_THREAD(&fcacheDrv_g.fc_thread, BLOG_WORK_AVAIL);
}

static void fcacheDrvHandleTimerSlice(void)
{
    unsigned long next_expiry;

    blog_lock();
    fcache_slice(fcacheDrv_g.slice_ix);
    blog_unlock();
    /* Idea is to not hold the blog_lock (& bh_disable) for too long;
       This will give other tasks execution window (Voice & packet processing);
       Hopefully - compiler does not optimize unlock/lock back-2-back */
    blog_lock();
    fc_timeout_slice(fcacheDrv_g.slice_ix);
    blog_unlock();

    blog_lock();
    fcache_timeout_uncached(fcacheDrv_g.slice_ix);
    blog_unlock();

    blog_lock();
    pathstat_slice(fcacheDrv_g.slice_ix);
    blog_unlock();

    fcacheDrv_g.slice_ix++;
    if (fcacheDrv_g.slice_ix >= fcacheDrv_g.num_slices)
    {
        fcacheDrv_g.slice_ix = 0;
        next_expiry += fcacheDrv_g.slice_drift_jiffies;
    }
	
    /* try to set  next expiry based on prev expiry + slice_period_msec
     *  to get a proper ticks close to abosulte time, as we need to account for
     *	time taken till this point from the previous timer expiry 
     *  couple of corner cases
     *   1. jiffies wrapped around, but prev_expiry + slice_period_msec is not wrapped around
     *		- this can happen as the completion time here depends on sceduling and cpu load
     *      - this may cause a very big timer.
     *      - mod_timer() handles internally, check calc_wheel_index() & trigger_dyntick_cpu()
     *         basically triggers the timer immediately
     *
     *   2. there could be burst of timer interrupts, if we fall back too much,
     *      - just reset to current jiffies
     */
	
    if(likely(time_is_after_jiffies(fcacheDrv_g.timer.expires + msecs_to_jiffies(2000))))
        next_expiry = fcacheDrv_g.timer.expires + msecs_to_jiffies(fcacheDrv_g.slice_period_msec);
    else
    {
        /* if we fall back by 2 seconds just reset */
        next_expiry = jiffies + msecs_to_jiffies(fcacheDrv_g.slice_period_msec);

        if(fcacheDrv_g.slice_delay_max < jiffies_to_msecs(jiffies-fcacheDrv_g.timer.expires))
            fcacheDrv_g.slice_delay_max = jiffies_to_msecs(jiffies-fcacheDrv_g.timer.expires);
        fcacheDrv_g.slice_delay_cnt++;
    }

    mod_timer( &fcacheDrv_g.timer, next_expiry );        /* kick start timer */
}
/*
 *------------------------------------------------------------------------------
 * Function Name: fcacheDrvThreadFunc
 * Description  : Flow-cache driver task to handle events.
 *------------------------------------------------------------------------------
 */
static int fcacheDrvThreadFunc(void *thread_data)
{
	while (1) {
        wait_event_interruptible(fcacheDrv_g.fc_thread.wqh,
                                 fcacheDrv_g.fc_thread.work_avail || 
                                 kthread_should_stop());
        if (kthread_should_stop())
        {
            printk(KERN_INFO "kthread_should_stop detected in FC timer thread\n");
            break;
        }
        /* Handle Slice Timeout */
        if (fcacheDrv_g.fc_thread.work_avail & BLOG_WORK_AVAIL)
        {
            fcacheDrv_g.fc_thread.work_avail &= (~BLOG_WORK_AVAIL);
            fcacheDrvHandleTimerSlice();
        }
        /* Handle other work this thread can do -- if any */
	}
	return 0;
}

/* max # of flows allowed to be checked for eviction in one scheduling.
 * BLOG_NOTIFY_EVT_FLOW_QUOTA is a tunable parameter and defines how long
 * the fc_evt_thread can hold the cpu when some event occurs.*/
#define BLOG_NOTIFY_EVT_FLOW_QUOTA              8
#define BLOG_NOTIFY_EVT_FLOW_QUOTA_NON_LISTS    16
#define BLOG_NOTIFY_EVT_QUEUE_SIZE              256

/* extend entries one PAGE_SIZE at a time */
#define BLOG_NOTIFY_EVT_QUEUE_EXTEND_SIZE   (PAGE_SIZE/sizeof(blog_notify_evt_t))

Dll_t           notify_evt_list;           /* List of all the queued events */
Dll_t           notify_evt_free_list;      /* List of free events */
blog_notify_evt_t    evt_table[BLOG_NOTIFY_EVT_QUEUE_SIZE];



extern void fcache_evt_flush_fdb(void *net_fdb_p,
        uint32_t flush_quota, uint32_t *done_p);
extern int fcache_evt_flush_npe(blog_npe_t *npe_p, uint32_t key_orig, 
        uint32_t key_reply, uint32_t flush_quota, uint32_t *done_p, Flow_t *flow_p);
extern void fc_lag_hash_stats_get(BlogStats_t *hash_stats_p, uint32_t hash);
extern void fc_update_lag_hash_port(void *dev_p, uint8_t hash);

/*
 *------------------------------------------------------------------------------
 * Function   : fcachedrv_extend_notify_evt_list
 * Description: When the notify_evt_free_list is empty this function may be 
 *              invoked to extend the notify_evt_free_list size.
 * Parameters :
 *   num      : Number of blog_notify_evt_t entries to be allocated.
 * Returns    : Number of blog_notify_evt_t entries allocated in pool.
 *------------------------------------------------------------------------------
 */
uint32_t fcachedrv_extend_notify_evt_list( void )
{
    int id;
    blog_notify_evt_t *evt_list_p;
    blog_notify_evt_t *evt_p; 
    int num = BLOG_NOTIFY_EVT_QUEUE_EXTEND_SIZE;

    if (fcacheDrv_g.notify_evt_list_extend_total < fcacheDrv_g.max_flow_ent)
    {
        evt_list_p = (blog_notify_evt_t *) kmalloc(num * 
                sizeof(blog_notify_evt_t), GFP_ATOMIC);
        if ( evt_list_p == NULL )
        {
            fcacheDrv_g.notify_evt_list_extend_fail++;
            printk( "%s: Fatal Error: Failure to allocate %d blog_notify_evt_t\n", 
                    __FUNCTION__, num );
            return 0;
        }

        /* Initialize each event entry and append to free list */
        for ( id=0; id < num; id++ )
        {
            evt_p = evt_list_p + id;
            dll_append( &notify_evt_free_list, &evt_p->node ); /* Append to free list */
        }

        fcacheDrv_g.notify_evt_list_extends++;
        fcacheDrv_g.notify_evt_list_extend_total += num;
    }
    else
    {
        printk( "%s: Fatal Error: Too many blog_notify_evt_t allocations: %d\n", 
                __FUNCTION__, fcacheDrv_g.notify_evt_list_extend_total );
        return 0;
    }

    return num;
}


/*
 *------------------------------------------------------------------------------
 * Function Name: fcachedrv_notify_evt_enqueue
 * Description  : Prepare and enqueue event work
 *------------------------------------------------------------------------------
 */
int fcachedrv_notify_evt_enqueue(blog_notify_evt_type_t evt_type, void *net_p, 
        unsigned long param1, unsigned long param2,
        blog_notify_async_cb_fn_t notify_cb_fn, void *notify_cb_data_p)
{
    blog_notify_evt_t *evt_p;

    /* if notify_evt_list is full dynamically allocate more entries */
    if (dll_empty(&notify_evt_free_list))
        if (!fcachedrv_extend_notify_evt_list())
        {
            return 0;
        }

    /* prepare the event */
    evt_p = (blog_notify_evt_t*)dll_head_p( &notify_evt_free_list );
    dll_delete( &evt_p->node );
    evt_p->evt_type = evt_type;
    evt_p->net_p = net_p;
    evt_p->param1 = param1;
    evt_p->param2 = param2;
    evt_p->notify_cb_fn = notify_cb_fn;
    evt_p->notify_cb_data_p = notify_cb_data_p;

    dbgl_print( DBG_CTLFL, "Adding evt_p<%px> evt_type<%d> net_p<%px> \n",
            evt_p, evt_p->evt_type, evt_p->net_p); 

    /* enqueue the event and wakeup the fc_evt_thread */
    dll_append( &notify_evt_list, &evt_p->node ); /* Append to evt list */
    BLOG_WAKEUP_WORKER_THREAD(&fcacheDrv_g.fc_evt_thread, BLOG_WORK_AVAIL);

    return 1;
}


/*
 *------------------------------------------------------------------------------
 * Function Name: fcachedrv_evt_fetch_netif_stats
 * Description  : Handle fetch stats for an interface
 *------------------------------------------------------------------------------
 */
static void fcachedrv_evt_fetch_netif_stats(blog_notify_evt_t *evt_p)
{
    uint32_t flow_ix;
    uint32_t done = 0;

    blog_lock();
    fcache_evt_fetch_netif_stats_path(evt_p->net_p, evt_p->param1, evt_p->param2, &done);
    blog_unlock();

    for (flow_ix = FLOW_IX_INVALID+1; !done && 
            flow_ix < fcacheDrv_g.max_flow_ent; )
    {
        blog_lock();
        fcache_evt_fetch_netif_stats_sw(evt_p->net_p, evt_p->param1, 
                evt_p->param2, &flow_ix, BLOG_NOTIFY_EVT_FLOW_QUOTA, &done);
        blog_unlock();
    }

    for (flow_ix = FLOW_IX_INVALID+1; !done && 
            flow_ix < fcacheDrv_g.max_flow_ent; )
    {
        blog_lock();
        fcache_evt_fetch_netif_stats_hw(evt_p->net_p, evt_p->param1, 
                evt_p->param2, &flow_ix, BLOG_NOTIFY_EVT_FLOW_QUOTA, &done);
        blog_unlock();
    }
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fcachedrv_evt_fetch_lag_hash_stats
 * Description  : Handle fetch stats for LAG hash
 *------------------------------------------------------------------------------
 */
static void fcachedrv_evt_fetch_lag_hash_stats(blog_notify_evt_t *evt_p)
{
    blog_lock();
    fc_lag_hash_stats_get((BlogStats_t *)evt_p->param1, evt_p->param2);
    blog_unlock();
    schedule();
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fcachedrv_evt_update_lag_hash_port
 * Description  : Handle egress port update for LAG hash
 *------------------------------------------------------------------------------
 */
static void fcachedrv_evt_update_lag_hash_port(blog_notify_evt_t *evt_p)
{
    blog_lock();
    fc_update_lag_hash_port(evt_p->net_p, evt_p->param1);
    blog_unlock();
    schedule();
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fcachedrv_evt_flush_lists
 * Description  : Handle flush fdb, npe event for which lists are maintained
 *------------------------------------------------------------------------------
 */
static void fcachedrv_evt_flush_lists(blog_notify_evt_t *evt_p)
{
    uint32_t done = 0;

    while (!done) {
        blog_lock();
        switch(evt_p->evt_type) {
        case BLOG_NOTIFY_EVT_FLUSH_FDB:
            fcache_evt_flush_fdb(evt_p->net_p, BLOG_NOTIFY_EVT_FLOW_QUOTA, &done);
            break;

        case BLOG_NOTIFY_EVT_FLUSH_NPE:
            fcache_evt_flush_npe(evt_p->net_p, evt_p->param1, evt_p->param2, 
                BLOG_NOTIFY_EVT_FLOW_QUOTA, &done, NULL);
            break;

        default:
            break;
        }
        blog_unlock();

        schedule();
    }
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fcachedrv_evt_flush_non_lists
 * Description  : Handle the events for which lists are not maintained
 *------------------------------------------------------------------------------
 */
static void fcachedrv_evt_flush_non_lists(blog_notify_evt_t *evt_p)
{
    uint32_t flow_ix = FLOW_IX_INVALID;
    uint32_t done = 0;

    while(!done)
    {
        blog_lock();
        switch(evt_p->evt_type) {
        case BLOG_NOTIFY_EVT_FLUSH:
            fcache_evt_flush_flows(&flow_ix, BLOG_NOTIFY_EVT_FLOW_QUOTA_NON_LISTS, &done);
            break;

        case BLOG_NOTIFY_EVT_FLUSH_HW:
            fcache_evt_flush_hw(&flow_ix, BLOG_NOTIFY_EVT_FLOW_QUOTA_NON_LISTS, &done);
            break;

        case BLOG_NOTIFY_EVT_FLUSH_DEV:
            fcache_evt_flush_flow_dev(evt_p->net_p, &flow_ix, BLOG_NOTIFY_EVT_FLOW_QUOTA_NON_LISTS, &done);
            break;

        case BLOG_NOTIFY_EVT_FLUSH_PARAMS:
            fcache_evt_flush_params(evt_p->net_p, &flow_ix, BLOG_NOTIFY_EVT_FLOW_QUOTA_NON_LISTS, &done);
            break;

        case BLOG_NOTIFY_EVT_FLUSH_ARP:
            fcache_evt_flush_arp(evt_p->param1, (char *)evt_p->param2, &flow_ix, 
                    BLOG_NOTIFY_EVT_FLOW_QUOTA_NON_LISTS, &done);
            break;

        case BLOG_NOTIFY_EVT_FLUSH_L2TPV3_SESSION:
            fcache_evt_flush_l2tpv3_session((uint32_t)evt_p->param1,
                    (uint32_t)evt_p->param2, &flow_ix,
                    BLOG_NOTIFY_EVT_FLOW_QUOTA_NON_LISTS, &done);
            break;

        case BLOG_NOTIFY_EVT_CLEAR_NETIF_STATS:
            fcache_evt_clear_netif_stats(evt_p->net_p, evt_p->param1, 
                    evt_p->param2, &flow_ix, BLOG_NOTIFY_EVT_FLOW_QUOTA_NON_LISTS, &done);
            break;

        default:
            break;
        }
        blog_unlock();
    }
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fcachedrv_evt_thread_func
 * Description  : Flow-cache driver task to handle notify events.
 *------------------------------------------------------------------------------
 */
static int fcachedrv_evt_thread_func(void *thread_data)
{
    blog_notify_evt_t *evt_p;

	while (1) {
        wait_event_interruptible(fcacheDrv_g.fc_evt_thread.wqh,
                                 fcacheDrv_g.fc_evt_thread.work_avail || 
                                 kthread_should_stop());
        if (kthread_should_stop())
        {
            printk(KERN_INFO "kthread_should_stop detected in fc_evt task\n");
            blog_lock();
            blog_bind_notify_evt_enqueue(NULL);
            blog_unlock();
            fcacheDrv_g.fc_evt_thread_running = 0; 
            break;
        }
    
        fcacheDrv_g.notify_evt_count++;
        blog_lock();
        fcacheDrv_g.fc_evt_thread.work_avail &= (~BLOG_WORK_AVAIL);
        while ( !dll_empty( &notify_evt_list ) )
        {
            evt_p = (blog_notify_evt_t*)dll_head_p( &notify_evt_list );
            dll_delete( &evt_p->node );
            blog_unlock();
            dbgl_print( DBG_CTLFL, "evt_p<%px> evt_type<%d> net_p<%px> processing... \n",
                    evt_p, evt_p->evt_type, evt_p->net_p); 

            switch(evt_p->evt_type) {
            case BLOG_NOTIFY_EVT_FLUSH_FDB:
            case BLOG_NOTIFY_EVT_FLUSH_NPE:
                fcachedrv_evt_flush_lists(evt_p);
                break;

            case BLOG_NOTIFY_EVT_FLUSH:
            case BLOG_NOTIFY_EVT_FLUSH_HW:
            case BLOG_NOTIFY_EVT_FLUSH_DEV:
            case BLOG_NOTIFY_EVT_FLUSH_PARAMS:
            case BLOG_NOTIFY_EVT_FLUSH_ARP:
            case BLOG_NOTIFY_EVT_FLUSH_L2TPV3_SESSION:
            case BLOG_NOTIFY_EVT_CLEAR_NETIF_STATS:
                fcachedrv_evt_flush_non_lists(evt_p);
                break;

            case BLOG_NOTIFY_EVT_FETCH_NETIF_STATS:
                fcachedrv_evt_fetch_netif_stats(evt_p);
                break;

            case BLOG_NOTIFY_EVT_FETCH_LAG_HASH_STATS:
                fcachedrv_evt_fetch_lag_hash_stats(evt_p);
                break;

            case BLOG_NOTIFY_EVT_UPDATE_LAG_HASH_PORT:
                fcachedrv_evt_update_lag_hash_port(evt_p);
                break;

            case BLOG_NOTIFY_EVT_NONE:
                break;

            default:
                break;
            }

            /* NOTE:- notify_cb_fn is invoked without taking blog_lock */
            if (evt_p->notify_cb_fn)
                evt_p->notify_cb_fn(evt_p->notify_cb_data_p);

            dbgl_print( DBG_CTLFL, 
                    "%s evt_p<%px> evt_type<%d> net_p<%px> freed \n",
                    evt_p, evt_p->evt_type, evt_p->net_p); 

            blog_lock();
            dll_append( &notify_evt_free_list, &evt_p->node );
        }
        blog_unlock();
    }
	return 0;
}

#if defined(PKT_DBG_SUPPORTED)
const char * strNetdevEvent[] = 
{ 
    "", 
    "NETDEV_UP", 
    "NETDEV_DOWN", 
    "NETDEV_REBOOT", 
    "NETDEV_CHANGE",            //0x04 
    "NETDEV_REGISTER",               
    "NETDEV_UNREG", 
    "NETDEV_CHANGEMTU", 
    "NETDEV_CHANGEADDR",        //0x08 
    "NETDEV_GOING_DOWN", 
    "NETDEV_CHANGENAME", 
    "NETDEV_FEAT_CHANGE", 
    "NETDEV_BONDING_FAILOVER",  //0x0C
    "NETDEV_PRE_UP", 
    "NETDEV_PRE_TYPE_CHANGE", 
    "NETDEV_POST_TYPE_CHANGE", 
    "NETDEV_POST_INIT",         //0x10 
    "NETDEV_UNREGISTER_FINAL", 
    "NETDEV_RELEASE", 
    "NETDEV_NOTIFY_PEERS", 
    "NETDEV_JOIN",              //0x14 
    "NETDEV_CHANGEUPPER",
    "NETDEV_RESEND_IGMP", 
    "NETDEV_PRECHANGEMTU", 
    "NETDEV_CHANGEINFODATA",    //0x18 
    "NETDEV_BONDING_INFO"
};
#endif

/*check if all netdevices in blog are valid */

int fc_blog_check_netdevs( Blog_t *blog_p )
{
	int i;
	blog_virt_dev_info_t *virt_dev_info;
	/*check RX device */
	if(blog_p->rx_devid)
		if(!bcm_is_devid_valid(blog_p->rx_devid))
			return 0;

	/*check TX device */
	if(blog_p->tx_devid)
		if(!bcm_is_devid_valid(blog_p->tx_devid))
			return 0;

	/*check Virtual device */
	for (i=0; i<MAX_VIRT_DEV; i++)
	{
		virt_dev_info = &blog_p->virt_dev_info[i];

		if(virt_dev_info->devid)
		{
			if(!bcm_is_devid_valid(virt_dev_info->devid)) 
				return 0;
		}
		else
			break; /*here the assumption of first NULL device is end of list*/
	}

		return 1;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fcacheDrvNetDevNotifier
 * Description  : Receive notifications of link state changes and device down
 *                and forward them to fcache.o via blog_notify()
 *------------------------------------------------------------------------------
 */
int fcacheDrvNetDevNotifier(struct notifier_block *this,
                            unsigned long event, void *dev_ptr)
{
    struct net_device *dev_p = NETDEV_NOTIFIER_GET_DEV(dev_ptr);
    char *dev_addr;
    int event_can_be_handled = 1; /* events handled by fcachedrv */
    BlogNotify_t blog_notify_event;

    dev_addr = (char *) blog_request( NETDEV_ADDR, dev_p, 0, 0 );
    dbgl_print( DBG_INTIF, "dev<%s> dev_p<%px> event<%u: %s> <%pM>\n", 
            ((struct net_device *) dev_p)->name, dev_p, 
            event, strNetdevEvent[event],
            ((struct net_device *) dev_p)->dev_addr); 

    /* dummy0 interface is created by Linux DUMMY driver, not used for datapath */
    if (strcmp(((struct net_device *) dev_p)->name, "dummy0") == 0)
    {
        return NOTIFY_DONE;
    }
    switch (event) {
        case NETDEV_UP:
            blog_notify_event = UP_NETDEVICE;
            break;

        case NETDEV_CHANGE:
            blog_lock();
            if ( blog_request( LINK_NOCARRIER, dev_p, 0, 0) )
                blog_notify_event = DN_NETDEVICE;
            else
                blog_notify_event = UP_NETDEVICE;
            blog_unlock();
            break;

        case NETDEV_GOING_DOWN:
            blog_notify_event = DESTROY_NETDEVICE;
            break;

        case NETDEV_DOWN:
            blog_notify_event = DN_NETDEVICE;
            break;

        case NETDEV_CHANGEMTU:
            blog_notify_event = UPDATE_NETDEVICE;
            break;

        case NETDEV_CHANGEADDR:
            blog_notify_event = CHANGE_ADDR;
            break;

        case NETDEV_REGISTER:
            /* Hold the devid reference in the bcm_netdevice framework */
            bcm_get_netdev_by_id(bcm_netdev_get_dev_id(dev_p));

            event_can_be_handled = 0;
            break;

        case NETDEV_UNREGISTER:
            blog_lock();
			/* perform a synchronous flush */
            blog_notify(DESTROY_NETDEVICE, (void*)dev_p, (unsigned long)dev_addr, 0);
            blog_unlock();

            /* Release the devid reference in the bcm_netdevice framework */
            bcm_put_netdev_by_id(bcm_netdev_get_dev_id(dev_p));

            event_can_be_handled = 0;
            break;

        default:
            event_can_be_handled = 0;
            break;
    }

    if (event_can_be_handled)
    {
        blog_notify_async_wait(blog_notify_event, (void*)dev_p, 
                (unsigned long) dev_addr, 0);
    }

    return NOTIFY_DONE;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_isRootDevLagdMaster
 * Description  : Check if dev is a bonding master device
 *------------------------------------------------------------------------------
 */
int fc_isRootDevLagMaster(void *dev)
{
    return netif_is_lag_master(netdev_path_get_root(dev));
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_isDevInSlavePath
 * Description  : Returns 1 if "dev" is in the slave path of bond_dev.
 *                0 Otherwise.
 *------------------------------------------------------------------------------
 */
int fc_isDevInSlavePath(uint16_t devid, uint16_t *bond_devid)
{
    bcmFun_t *bcmFun = bcmFun_get(BCM_FUN_ID_ENET_IS_DEV_IN_SLAVE_PATH);
    void *dev = bcm_get_netdev_by_id_nohold(devid);
    struct net_device *bond_dev;
    int ret = 0;

    bond_dev = bcm_is_devid_valid(*bond_devid) ? bcm_get_netdev_by_id_nohold(*bond_devid): NULL;

    if (bcmFun)
    {
        BCM_BondDevInfo params;
        params.slave_dev = dev;
        params.bond_dev  = &bond_dev;
        ret = bcmFun(&params);

        if(ret)
            *bond_devid = bcm_netdev_get_dev_id(bond_dev);
    }

    return ret;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_isDevBonded
 * Description  : Check if dev is part of bonding group(master/slave)
 *------------------------------------------------------------------------------
 */
int fc_isDevBonded(void *dev)
{
    uint16_t master_devid=0;
    return (fc_isRootDevLagMaster(dev) ||
            fc_isDevInSlavePath(bcm_netdev_get_dev_id(dev), &master_devid));
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_isDevTeam
 * Description  : Check if dev is part of group(master/port)
 *------------------------------------------------------------------------------
 */
int fc_isDevTeam(void *dev)
{
    return (netif_is_team_port((struct net_device *)dev) || netif_is_team_master((struct net_device *)dev));
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_isIcmpV6Supported
 * Description  : Check if ICMPV6 traffic should be accelerated
 *------------------------------------------------------------------------------
 */
int fc_isIcmpV6Supported(uint8_t icmpv6_type, Blog_t *blog_p)
{
/* Ideally - flow-cache behavior should be same for all platform
 * but :
 * Excluding non-PON platforms to keep old behavior 
 * this is a specific request from PON customers
 *  PON runner also supports 3-tuple flow acceleration
 *      which is required for ICMPv6
 *  Later for non-PON platforms, this check should be moved
 *      into fcachehw.c */ 
#if defined(CONFIG_BCM_PON_XRDP)  
    /*(1)only accelerate ICMPV6_ECHO_REQUEST and ICMPV6_ECHO_REPLY 
     **(2)do more checking for fc_transmit
     ***(3)don't accelerate When TX dev is same to RX dev
    */                   
    switch(icmpv6_type)
    {
        case 128:   //ICMPV6_ECHO_REQUEST
        case 129:   //ICMPV6_ECHO_REPLY
            {
                if ((blog_p == BLOG_NULL) || //for fc_receive, skip the checking
                    (blog_p->tx_devid != blog_p->rx_devid)) //for fc_transmit, TX dev is not same to RX dev
                {
                    return 1;
                }
                __attribute__((__fallthrough__));
            }
        default:
            return 0;
    }
#endif
    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fcacheDrvSlowPathStatsShow
 * Description  : Handler to print the slow path stats
 *------------------------------------------------------------------------------
 */
static int fcacheDrvSlowPathStatsShow(struct seq_file *m, void *v)
{
    blog_lock();

    // MOD_INC_USE_COUNT;

    fcache_slow_path_stats_print( m );

    // MOD_DEC_USE_COUNT;

    blog_unlock();

    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fcacheDrvFlwBitmapShow
 * Description  : Handler to print the flow bitmap 
 *------------------------------------------------------------------------------
 */
static int fcacheDrvFlwBitmapShow(struct seq_file *m, void *v)
{
    blog_lock();

    // MOD_INC_USE_COUNT;

    fcache_flw_bitmap_print( m );

    // MOD_DEC_USE_COUNT;

    blog_unlock();

    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fcacheDrvNotifyEvtStatsShow
 * Description  : Handler to print the notify event stats
 *------------------------------------------------------------------------------
 */
static int fcacheDrvNotifyEvtStatsShow(struct seq_file *m, void *v)
{
    blog_lock();

    // MOD_INC_USE_COUNT;

    fcache_notify_evt_stats_print( m );

    // MOD_DEC_USE_COUNT;

    blog_unlock();

    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fcacheDrvQueryEvtStatsShow
 * Description  : Handler to print the query event stats
 *------------------------------------------------------------------------------
 */
static int fcacheDrvQueryEvtStatsShow(struct seq_file *m, void *v)
{
    blog_lock();

    // MOD_INC_USE_COUNT;

    fcache_query_evt_stats_print( m );

    // MOD_DEC_USE_COUNT;

    blog_unlock();

    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fcacheDrvEvictStatsShow
 * Description  : Handler to print the flow evict stats
 *------------------------------------------------------------------------------
 */
static int fcacheDrvEvictStatsShow(struct seq_file *m, void *v)
{
    blog_lock();

    // MOD_INC_USE_COUNT;

    fcache_evict_stats_print( m );

    // MOD_DEC_USE_COUNT;

    blog_unlock();

    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fcacheDrvFpeStatsShow
 * Description  : Handler to print the flow FPE cmdlist stats
 *------------------------------------------------------------------------------
 */
static int fcacheDrvFpeStatsShow(struct seq_file *m, void *v)
{
    blog_lock();

    // MOD_INC_USE_COUNT;

    fcache_fpe_stats_print( m );

    // MOD_DEC_USE_COUNT;

    blog_unlock();

    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fcacheDrvErrorStatsShow
 * Description  : Handler to print the errors stats
 *------------------------------------------------------------------------------
 */
static int fcacheDrvErrorStatsShow(struct seq_file *m, void *v)
{
    blog_lock();

    // MOD_INC_USE_COUNT;

    fcache_error_stats_print( m );

    // MOD_DEC_USE_COUNT;

    blog_unlock();

    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function     : fcachedrv_evt_list_info_print
 * Description  : Dump the error counters to a proc fs file.
 * Design Note  : Invoked by fcacheDrvErrorStatsProcfs() in fcachedrv.c
 *------------------------------------------------------------------------------
 */
static inline int fcachedrv_evt_list_info_print(struct seq_file *m)
{
    blog_notify_evt_t *evt_p = (blog_notify_evt_t*)dll_head_p( &notify_evt_list );

    bcm_seq_printf( m, "\nFcache Notify Event List Info:\n" );
    bcm_seq_printf( m, 
            "\tevt_list_size=%u  evt_list_extends=%u  "
            "evt_list_extend_fail=%u  evt_list_extend_total=%u\n",
            BLOG_NOTIFY_EVT_QUEUE_SIZE, fcacheDrv_g.notify_evt_list_extends,
            fcacheDrv_g.notify_evt_list_extend_fail,
            fcacheDrv_g.notify_evt_list_extend_total );

    bcm_seq_printf( m, 
            "\tevt_count=%u evt_list_head_p=0x%px\n",
            fcacheDrv_g.notify_evt_count, evt_p );
    bcm_seq_printf( m, "\n" );

    return 0;
}


/*
 *------------------------------------------------------------------------------
 * Function Name: fcachedrv_evt_list_info_show
 * Description  : Handler to print the event list info
 *------------------------------------------------------------------------------
 */
static int fcachedrv_evt_list_info_show(struct seq_file *m, void *v)
{
    blog_lock();

    // MOD_INC_USE_COUNT;

    fcachedrv_evt_list_info_print( m );

    // MOD_DEC_USE_COUNT;

    blog_unlock();

    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fcachedrv_slice_info_show
 * Description  : Handler to print the slice info
 *------------------------------------------------------------------------------
 */
static int fcachedrv_slice_info_show(struct seq_file *sf, void *v)
{
    bcm_seq_printf(sf, "num_slices             : %u\n", fcacheDrv_g.num_slices);
    bcm_seq_printf(sf, "slice_period_msec      : %u\n", fcacheDrv_g.slice_period_msec);
    bcm_seq_printf(sf, "num_slice_ent          : %u\n", fcacheDrv_g.num_slice_ent);
    bcm_seq_printf(sf, "slice_drift_jiffies    : %d\n", fcacheDrv_g.slice_drift_jiffies);
    bcm_seq_printf(sf, "slice_delay_cnt        : %d\n", fcacheDrv_g.slice_delay_cnt);
    bcm_seq_printf(sf, "slice_delay_max_msec   : %d\n", fcacheDrv_g.slice_delay_max);
    bcm_seq_printf(sf, "slice_ix               : %u\n", fcacheDrv_g.slice_ix);
    return 0;
}

#if defined(CONFIG_BCM_FHW)
/*
 *------------------------------------------------------------------------------
 * Function Name: fcacheDrvFhwStatsShow
 * Description  : Handler to print the FHW stats
 *------------------------------------------------------------------------------
 */
static int fcacheDrvFhwStatsShow(struct seq_file *m, void *v)
{
    blog_lock();

    // MOD_INC_USE_COUNT;

    fhw_stats_print( m );

    // MOD_DEC_USE_COUNT;

    blog_unlock();

    return 0;
}
#endif

/*
 *------------------------------------------------------------------------------
 * Function Name: fcache_drv_npe_seq_xxx
 * Description  : Handler to print the npe in seq
 *------------------------------------------------------------------------------
 */
static void *fcache_drv_npe_seq_start(struct seq_file *s, loff_t *pos)
{
    return (*pos >= fcache_npe_max_ent()) ? NULL : pos;
}

static void *fcache_drv_npe_seq_next(struct seq_file *s, void *v, loff_t *pos)
{
    (*pos) = (loff_t) fcache_npe_print_get_next((int)(*pos));
    return (*pos >= fcache_npe_max_ent()) ? NULL : pos;
}

static void fcache_drv_npe_seq_stop(struct seq_file *s, void *v)
{
    return;
}

static int fcache_drv_npe_seq_show(struct seq_file *s, void *v)
{
    loff_t *pos = v;
    int ret = 0;

    blog_lock();

    ret = fcache_npe_print_by_idx(s, (int) *pos);

    blog_unlock();

    return ret;
}

static struct seq_operations fcache_drv_npe_seq_ops = {
    .start = fcache_drv_npe_seq_start,
    .next  = fcache_drv_npe_seq_next,
    .stop  = fcache_drv_npe_seq_stop,
    .show  = fcache_drv_npe_seq_show,
};

static int fcache_drv_npe_procfs_open(struct inode *inode, struct file *file)
{
    struct seq_file *s;
    int ret;

    if ((ret = seq_open(file, &fcache_drv_npe_seq_ops)) >= 0)
    {
        s = file->private_data;
        s->private = file;
    }
    return ret;
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,20,0))
static struct proc_ops fcache_drv_npe_procfs_proc = {
        .proc_open = fcache_drv_npe_procfs_open,
        .proc_read = seq_read,
        .proc_lseek = seq_lseek,
        .proc_release = seq_release,
};
#else
static struct file_operations fcache_drv_npe_procfs_proc = {
        .open = fcache_drv_npe_procfs_open,
        .read = seq_read,
        .llseek = seq_lseek,
        .release = seq_release,
};
#endif


/*
 *------------------------------------------------------------------------------
 * Function Name: fcacheDrv_seq_xxx
 * Description  : Handler to print the fcache in seq
 *------------------------------------------------------------------------------
 */
static void *fcacheDrv_seq_start(struct seq_file *s, loff_t *pos)
{
    return (*pos >= fcacheDrv_g.max_flow_ent) ? NULL : pos; 
}

static void *fcacheDrv_seq_next(struct seq_file *s, void *v, loff_t *pos)
{
    struct file *file = (struct file *)(s->private);
    enumFcacheDrvProcType eProcType = (enumFcacheDrvProcType)pde_data(file_inode(file));

    (*pos) = (loff_t) fcache_print_get_next(eProcType, (int)(*pos));
    return (*pos >= fcacheDrv_g.max_flow_ent) ? NULL : pos; 
}

static void fcacheDrv_seq_stop(struct seq_file *s, void *v)
{
    return;
}

static int fcacheDrv_seq_show(struct seq_file *s, void *v)
{
    struct file *file = (struct file *)(s->private);
    enumFcacheDrvProcType eProcType = (enumFcacheDrvProcType)pde_data(file_inode(file));
    loff_t *pos = v;
    int ret = 0;

    blog_lock();

    ret = fcache_print_by_idx(s, eProcType, (int)*pos);

    blog_unlock();

    return ret;
}


static struct seq_operations fcacheDrv_seq_ops = {
    .start = fcacheDrv_seq_start,
    .next  = fcacheDrv_seq_next,
    .stop  = fcacheDrv_seq_stop,
    .show  = fcacheDrv_seq_show,
};

static int fcacheDrv_procfs_open(struct inode *inode, struct file *file)
{
    struct seq_file *s;
    int ret;

    if ((ret = seq_open(file, &fcacheDrv_seq_ops)) >= 0)
    {
        s = file->private_data;
        s->private = file;
    }
    return ret;
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,20,0))
static struct proc_ops fcacheDrvProcfs_proc = {
        .proc_open = fcacheDrv_procfs_open,
        .proc_read = seq_read,
        .proc_lseek = seq_lseek,
        .proc_release = seq_release,
};
#else
static struct file_operations fcacheDrvProcfs_proc = {
        .open = fcacheDrv_procfs_open,
        .read = seq_read,
        .llseek = seq_lseek,
        .release = seq_release,
};
#endif

/*
 *------------------------------------------------------------------------------
 * Function Name: fcache_drv_mcast_seq_xxx
 * Description  : Handler to print the mcastlist in seq
 *------------------------------------------------------------------------------
 */
static void *fcache_drv_mcast_seq_start(struct seq_file *s, loff_t *pos)
{
    int flow = *pos;
    return (flow >= fcacheDrv_g.max_flow_ent) ? NULL : pos;    
}

static void *fcache_drv_mcast_seq_next(struct seq_file *s, void *v, loff_t *pos)
{
    int flow = *pos;
    int ret = 0;

    blog_lock();
    ret = fcache_mcast_print_get_next(&flow);
    blog_unlock();

    if(ret)
    {
        *pos = fcacheDrv_g.max_flow_ent;
        return NULL;
    }

    *pos = flow;
    return pos;
}

static void fcache_drv_mcast_seq_stop(struct seq_file *s, void *v)
{
    return;
}

static int fcache_drv_mcast_seq_show(struct seq_file *s, void *v)
{
    int flow = *(int *)v;
    int ret = 0;

    blog_lock();
    ret = fcache_mcast_print_by_idx(s, flow);
    blog_unlock();

    return ret;
}

static struct seq_operations fcache_drv_mcast_seq_ops = {
    .start = fcache_drv_mcast_seq_start,
    .next  = fcache_drv_mcast_seq_next,
    .stop  = fcache_drv_mcast_seq_stop,
    .show  = fcache_drv_mcast_seq_show,
};

static int fcache_drv_mcast_procfs_open(struct inode *inode, struct file *file)
{
    struct seq_file *s;
    int ret;

    if ((ret = seq_open(file, &fcache_drv_mcast_seq_ops)) >= 0)
    {
        s = file->private_data;
        s->private = file;
    }
    return ret;
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,20,0))
static struct proc_ops fcache_drv_mcast_procfs_proc = {
        .proc_open = fcache_drv_mcast_procfs_open,
        .proc_read = seq_read,
        .proc_lseek = seq_lseek,
        .proc_release = seq_release,
};
#else
static struct file_operations fcache_drv_mcast_procfs_proc = {
        .open = fcache_drv_mcast_procfs_open,
        .read = seq_read,
        .llseek = seq_lseek,
        .release = seq_release,
};
#endif

/*
   seq_file position encoding:
        bit31-21: multicast group index
        bit20   : is_client
        bit19- 0: client index  if is_client bit is set
                  master flow index  if is_client bit is clear 
*/
#define POS_MGRP_OFFSET         20
#define POS_MGRP_CLIENT_FLAG    (1<<(POS_MGRP_OFFSET-1))

#define POS2MGRP(p)         (int)((p) >> POS_MGRP_OFFSET)
#define POS2CM(p)           (int)((p) & ((1<<(POS_MGRP_OFFSET-1))-1))
#define MGRPCM2POS(g,cm)    (loff_t)(((g) << POS_MGRP_OFFSET)|(cm))

#if (((1<<POS_MGRP_OFFSET) < FCACHE_MAX_FLOW_ENTRIES) || ((1<<(31-POS_MGRP_OFFSET)) < FCACHE_MAX_MCAST_GROUPS))
#error "POS_MGRP_OFFSET needs to be changed"
#endif

#if ((1<<(31-POS_MGRP_OFFSET)) < FCACHE_MAX_MCAST_GROUPS)
#error "POS_MGRP_OFFSET needs to be changed"
#endif

/*
 *------------------------------------------------------------------------------
 * Function Name: fcache_drv_mcast_group_info_seq_xxx
 * Description  : Handler to print the mcastlist in seq
 *------------------------------------------------------------------------------
 */
static void *fcache_drv_mcast_group_info_seq_start(struct seq_file *s, loff_t *pos)
{
    int mcast_grp = POS2MGRP(*pos);
    int cm_idx = 0;
    int is_client = 1;

    *pos = MGRPCM2POS(mcast_grp, cm_idx | (is_client ? POS_MGRP_CLIENT_FLAG : 0));
    return (mcast_grp >= FCACHE_CONFIG_MAX_MCAST_GROUPS) ? NULL : pos;
}

static void *fcache_drv_mcast_group_info_seq_next(struct seq_file *s, void *v, loff_t *pos)
{
    int mcast_grp = POS2MGRP(*pos);
    int cm_idx = POS2CM(*pos);
    int is_client = (*pos & POS_MGRP_CLIENT_FLAG) ? 1 : 0;

    blog_lock();
    fcache_mcast_group_info_get_next(&mcast_grp, &cm_idx, &is_client);
    blog_unlock();

    *pos = MGRPCM2POS(mcast_grp, cm_idx | (is_client ? POS_MGRP_CLIENT_FLAG : 0));
    return (mcast_grp >= FCACHE_CONFIG_MAX_MCAST_GROUPS) ? NULL : pos;
}

static void fcache_drv_mcast_group_info_seq_stop(struct seq_file *s, void *v)
{
    return;
}

static int fcache_drv_mcast_group_info_seq_show(struct seq_file *s, void *v)
{
    loff_t *pos = v;
    int mcast_grp = POS2MGRP(*pos);
    int cm_idx = POS2CM(*pos);
    int is_client = (*pos & POS_MGRP_CLIENT_FLAG) ? 1 : 0;
    int ret = 0;

    blog_lock();
    ret = fcache_mcast_group_info_print(s, mcast_grp, cm_idx, is_client);
    blog_unlock();

    return ret;
}

static struct seq_operations fcache_drv_mcast_group_info_seq_ops = {
    .start = fcache_drv_mcast_group_info_seq_start,
    .next  = fcache_drv_mcast_group_info_seq_next,
    .stop  = fcache_drv_mcast_group_info_seq_stop,
    .show  = fcache_drv_mcast_group_info_seq_show,
};

static int fcache_drv_mcast_group_info_procfs_open(struct inode *inode, struct file *file)
{
    struct seq_file *s;
    int ret;

    if ((ret = seq_open(file, &fcache_drv_mcast_group_info_seq_ops)) >= 0)
    {
        s = file->private_data;
        s->private = file;
    }
    return ret;
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,20,0))
static struct proc_ops fcache_drv_mcast_group_info_procfs_proc = {
        .proc_open = fcache_drv_mcast_group_info_procfs_open,
        .proc_read = seq_read,
        .proc_lseek = seq_lseek,
        .proc_release = seq_release,
};
#else
static struct file_operations fcache_drv_mcast_group_info_procfs_proc = {
        .open = fcache_drv_mcast_group_info_procfs_open,
        .read = seq_read,
        .llseek = seq_lseek,
        .release = seq_release,
};
#endif

#if defined(CONFIG_BCM_UNKNOWN_UCAST)
/*
   seq_file position encoding:
        bit31-21: multicast group index
        bit20   : is_client
        bit19- 0: client index  if is_client bit is set
                  master flow index  if is_client bit is clear 
*/
#define POS_UGRP_OFFSET         20
#define POS_UGRP_CLIENT_FLAG    (1<<(POS_UGRP_OFFSET-1))

#define POS2UGRP(p)         (int)((p) >> POS_UGRP_OFFSET)
#define POS2UCM(p)           (int)((p) & ((1<<(POS_UGRP_OFFSET-1))-1))
#define UGRPCM2POS(g,cm)    (loff_t)(((g) << POS_UGRP_OFFSET)|(cm))

#if (((1<<POS_UGRP_OFFSET) < FCACHE_MAX_FLOW_ENTRIES) || ((1<<(31-POS_UGRP_OFFSET)) < FCACHE_MAX_UNKNOWN_UCAST_GROUPS))
#error "POS_UGRP_OFFSET needs to be changed"
#endif

#if ((1<<(31-POS_UGRP_OFFSET)) < FCACHE_MAX_UNKNOWN_UCAST_GROUPS)
#error "POS_UGRP_OFFSET needs to be changed"
#endif

/*
 *------------------------------------------------------------------------------
 * Function Name: fcache_drv_unknown_ucast_group_info_seq_xxx
 * Description  : Handler to print the list in seq
 *------------------------------------------------------------------------------
 */
static void *fcache_drv_unknown_ucast_group_info_seq_start(struct seq_file *s, loff_t *pos)
{
    int grp = POS2UGRP(*pos);
    int cm_idx = 0;
    int is_client = 1;

    *pos = UGRPCM2POS(grp, cm_idx | (is_client ? POS_UGRP_CLIENT_FLAG : 0));
    return (grp >= FCACHE_CONFIG_MAX_UNKNOWN_UCAST_GROUPS) ? NULL : pos;
}

static void *fcache_drv_unknown_ucast_group_info_seq_next(struct seq_file *s, void *v, loff_t *pos)
{
    int grp = POS2UGRP(*pos);
    int cm_idx = POS2UCM(*pos);
    int is_client = (*pos & POS_UGRP_CLIENT_FLAG) ? 1 : 0;

    blog_lock();
    fcache_unknown_ucast_group_info_get_next(&grp, &cm_idx, &is_client);
    blog_unlock();

    *pos = UGRPCM2POS(grp, cm_idx | (is_client ? POS_UGRP_CLIENT_FLAG : 0));
    return (grp >= FCACHE_CONFIG_MAX_UNKNOWN_UCAST_GROUPS) ? NULL : pos;
}

static void fcache_drv_unknown_ucast_group_info_seq_stop(struct seq_file *s, void *v)
{
    return;
}

static int fcache_drv_unknown_ucast_group_info_seq_show(struct seq_file *s, void *v)
{
    loff_t *pos = v;
    int grp = POS2UGRP(*pos);
    int cm_idx = POS2UCM(*pos);
    int is_client = (*pos & POS_UGRP_CLIENT_FLAG) ? 1 : 0;
    int ret = 0;

    blog_lock();
    ret = fcache_unknown_ucast_group_info_print(s, grp, cm_idx, is_client);
    blog_unlock();

    return ret;
}

static struct seq_operations fcache_drv_unknown_ucast_group_info_seq_ops = {
    .start = fcache_drv_unknown_ucast_group_info_seq_start,
    .next  = fcache_drv_unknown_ucast_group_info_seq_next,
    .stop  = fcache_drv_unknown_ucast_group_info_seq_stop,
    .show  = fcache_drv_unknown_ucast_group_info_seq_show,
};

static int fcache_drv_unknown_ucast_group_info_procfs_open(struct inode *inode, struct file *file)
{
    struct seq_file *s;
    int ret;

    if ((ret = seq_open(file, &fcache_drv_unknown_ucast_group_info_seq_ops)) >= 0)
    {
        s = file->private_data;
        s->private = file;
    }
    return ret;
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,20,0))
static struct proc_ops fcache_drv_unknown_ucast_group_info_procfs_proc = {
        .proc_open = fcache_drv_unknown_ucast_group_info_procfs_open,
        .proc_read = seq_read,
        .proc_lseek = seq_lseek,
        .proc_release = seq_release,
};
#else
static struct file_operations fcache_drv_unknown_ucast_group_info_procfs_proc = {
        .open = fcache_drv_unknown_ucast_group_info_procfs_open,
        .read = seq_read,
        .llseek = seq_lseek,
        .release = seq_release,
};
#endif
#endif

/*
 *------------------------------------------------------------------------------
 * Function Name: fcacheDrvFdbProcfs_seq_xxx
 * Description  : Handler to print the fdb in seq
 *------------------------------------------------------------------------------
 */
static void *fcacheDrvFdbProcfs_seq_start(struct seq_file *s, loff_t *pos)
{
    return (*pos >= fcache_fdb_max_ent()) ? NULL : pos;
}

static void *fcacheDrvFdbProcfs_seq_next(struct seq_file *s, void *v, loff_t *pos)
{
    (*pos)++;
    return (*pos >= fcache_fdb_max_ent()) ? NULL : pos;
}

static void fcacheDrvFdbProcfs_seq_stop(struct seq_file *s, void *v)
{
    return;
}

static int fcacheDrvFdbProcfs_seq_show(struct seq_file *s, void *v)
{
    loff_t *pos = v;
    int ret = 0;

    blog_lock();

    ret = fcache_fdb_print(s, (int) *pos);

    blog_unlock();

    return ret;
}

static struct seq_operations fcacheDrvFdbProcfs_seq_ops = {
    .start = fcacheDrvFdbProcfs_seq_start,
    .next  = fcacheDrvFdbProcfs_seq_next,
    .stop  = fcacheDrvFdbProcfs_seq_stop,
    .show  = fcacheDrvFdbProcfs_seq_show,
};

static int fcacheDrvFdbProcfs_open(struct inode *inode, struct file *file)
{
    struct seq_file *s;
    int ret;

    if ((ret = seq_open(file, &fcacheDrvFdbProcfs_seq_ops)) >= 0)
    {
        s = file->private_data;
        s->private = file;
    }
    return ret;
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,20,0))
static struct proc_ops fcacheDrvFdbprocfs_proc = {
        .proc_open = fcacheDrvFdbProcfs_open,
        .proc_read = seq_read,
        .proc_lseek = seq_lseek,
        .proc_release = seq_release,
};
#else
static struct file_operations fcacheDrvFdbprocfs_proc = {
        .open = fcacheDrvFdbProcfs_open,
        .read = seq_read,
        .llseek = seq_lseek,
        .release = seq_release,
};
#endif


/*
 *------------------------------------------------------------------------------
 * Function Name: fcacheDrvHostDevMacprocfs_seq_xxx
 * Description  : Handler to print host device mac in seq
 *------------------------------------------------------------------------------
 */
static void *fcacheDrvHostDevMacprocfs_seq_start(struct seq_file *s, loff_t *pos)
{
    return (*pos >= FCACHE_CONFIG_MAX_HOST_DEV_ENTRIES) ? NULL : pos;
}

static void *fcacheDrvHostDevMacprocfs_seq_next(struct seq_file *s, void *v, loff_t *pos)
{
    (*pos)++;
    return (*pos >= FCACHE_CONFIG_MAX_HOST_DEV_ENTRIES) ? NULL : pos;
}

static void fcacheDrvHostDevMacprocfs_seq_stop(struct seq_file *s, void *v)
{
    return;
}

static int fcacheDrvHostDevMacprocfs_seq_show(struct seq_file *s, void *v)
{
    loff_t *pos = v;
    int ret = 0;

    blog_lock();

    ret = fcache_host_dev_mac_print(s, (int) *pos);

    blog_unlock();

    return ret;
}

static struct seq_operations fcacheDrvHostDevMacprocfs_seq_ops = {
    .start = fcacheDrvHostDevMacprocfs_seq_start,
    .next  = fcacheDrvHostDevMacprocfs_seq_next,
    .stop  = fcacheDrvHostDevMacprocfs_seq_stop,
    .show  = fcacheDrvHostDevMacprocfs_seq_show,
};

static int fcacheDrvHostDevMacProcfs_open(struct inode *inode, struct file *file)
{
    struct seq_file *s;
    int ret;

    if ((ret = seq_open(file, &fcacheDrvHostDevMacprocfs_seq_ops)) >= 0)
    {
        s = file->private_data;
        s->private = file;
    }
    return ret;
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,20,0))
static struct proc_ops fcacheDrvHostDevMacprocfs_proc = {
        .proc_open = fcacheDrvHostDevMacProcfs_open,
        .proc_read = seq_read,
        .proc_lseek = seq_lseek,
        .proc_release = seq_release,
};
#else
static struct file_operations fcacheDrvHostDevMacprocfs_proc = {
        .open = fcacheDrvHostDevMacProcfs_open,
        .read = seq_read,
        .llseek = seq_lseek,
        .release = seq_release,
};
#endif

/*
 *------------------------------------------------------------------------------
 * Flow dump seq_file support - for /proc/fcache/dump/flow
 *------------------------------------------------------------------------------
 */

static void *fc_flowdump_seq_start(struct seq_file *s, loff_t *pos)
{
    Flow_t *flow_p = NULL;
    int i;
    uint32_t flowid;
    
    if(s->private)
        flowid = *((uint32_t *)s->private);
    else
        flowid = fcacheDrv_g.fc_dump_flowid;
 
    blog_lock();

    flow_p = fc_flow_get_entry(flowid, 0);
    if (!flow_p || !fc_flow_is_valid(flow_p))
            return NULL;

    if (*pos > 0)
    {
        /* Advance to next client to avoid duplicate output */
        /* Resume: traverse client chain to position *pos */
        for (i = 0; i < *pos && flow_p; i++)
            flow_p = flow_p->client_p;
    }

    return flow_p;
}
 
 static void *fc_flowdump_seq_next(struct seq_file *s, void *v, loff_t *pos)
 {
     Flow_t *flow_p = (Flow_t *)v;
 
     (*pos)++;
 
     /* Move to next client flow (NULL if no more clients) */
     flow_p = flow_p->client_p;

     return flow_p;
 }
 
 static void fc_flowdump_seq_stop(struct seq_file *s, void *v)
 {
     blog_unlock();
 }
 
 static int fc_flowdump_seq_show(struct seq_file *s, void *v)
 {
     fc_dump_flow_s(s, (Flow_t *)v);
     return 0;
 }
 
 static struct seq_operations fc_flowdump_seq_ops = {
     .start = fc_flowdump_seq_start,
     .next  = fc_flowdump_seq_next,
     .stop  = fc_flowdump_seq_stop,
     .show  = fc_flowdump_seq_show,
 };
 
 static int fc_flowdump_open(struct inode *inode, struct file *file)
 {
    int ret = seq_open(file, &fc_flowdump_seq_ops);
    
    if(!ret)
        ((struct seq_file *)(file->private_data))->private = NULL;

    return ret;
 }
 
static ssize_t fc_flowdump_write(struct file *file, const char __user *buf,
                                  size_t count, loff_t *ppos)
{
    char kbuf[16];
    int ret;
    struct seq_file *s = file->private_data;

    if (count >= sizeof(kbuf))
        return -EINVAL;

    if (copy_from_user(kbuf, buf, count))
        return -EFAULT;

    kbuf[count] = '\0';
    ret = kstrtou32(kbuf, 10, &fcacheDrv_g.fc_dump_flowid);
    if (ret)
        return ret;

    s->private = &fcacheDrv_g.fc_dump_flowid;

    return count;
}
 
 static int fc_flowdump_release(struct inode *inode, struct file *file)
 {
     return seq_release(inode, file);
 }
 
 #if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,20,0))
 static const struct proc_ops fc_flowdump_proc_ops = {
     .proc_open    = fc_flowdump_open,
     .proc_read    = seq_read,
     .proc_write   = fc_flowdump_write,
     .proc_lseek   = seq_lseek,
     .proc_release = fc_flowdump_release,
 };
 #else
 static const struct file_operations fc_flowdump_proc_ops = {
     .owner   = THIS_MODULE,
     .open    = fc_flowdump_open,
     .read    = seq_read,
     .write   = fc_flowdump_write,
     .llseek  = seq_lseek,
     .release = fc_flowdump_release,
 };
 #endif

static ssize_t fcacheDrvStatsClrOnReadShow(struct file *file, char *buff, size_t len, loff_t *offset)
{
    char kbuf[16];
    int copied;

	if (*offset)
        return 0;

	copied = sprintf(kbuf, "%d\n", fcache_stats_clr_on_read_get());
    if ((copied >= len) || copy_to_user(buff, kbuf, copied))
        return - EFAULT;

    *offset += copied;
    return *offset;
}

static ssize_t fcacheDrvStatsClrOnReadWrite(struct file *file, const char *buff, size_t len, loff_t *offset)
{
    char input[2];
    uint32_t enable;

    if (copy_from_user(input, buff, sizeof(input)) != 0)
        return -EFAULT;

    if (sscanf(input, "%u", &enable) < 1)
        return EFAULT;

    fcache_stats_clr_on_read_set(enable);
#if defined(CONFIG_BCM_FHW)
    fhw_stats_clr_on_read_set(enable);
#endif

    return len;
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,20,0))
static const struct proc_ops fcacheDrvStatsClearOnRead_fops = {
    .proc_read   = fcacheDrvStatsClrOnReadShow,
    .proc_write  = fcacheDrvStatsClrOnReadWrite,
};
#else
static const struct file_operations fcacheDrvStatsClearOnRead_fops = {
    .owner  = THIS_MODULE,
    .read   = fcacheDrvStatsClrOnReadShow,
    .write  = fcacheDrvStatsClrOnReadWrite,
};
#endif

static struct proc_dir_entry *fcacheDrvStatsClearOnRead_fd;   

static int fcacheDrvStatsClrOnReadInit(void)
{
    fcacheDrvStatsClearOnRead_fd = proc_create(FCACHE_STATS_PROCFS_DIR_PATH "/clr_on_read", 
                                                    S_IWUSR|S_IRUGO /* 0644 */, NULL, &fcacheDrvStatsClearOnRead_fops);
    if (!fcacheDrvStatsClearOnRead_fd)
    {
        return -1;
    }
    return 0;
}

#if !(defined(CONFIG_BCM_PON_XRDP) && !defined(RDP_UFC))
/* PON Gen4 platforms do not support FPE. Prevent initialization */
/* select cmdlist FPE vs legacy */
static ssize_t fcacheDrvStatsFpeEnableShow(struct file *file, char *buff, size_t len, loff_t *offset)
{
    char kbuf[16];
    int copied;

	if (*offset)
        return 0;

	copied = sprintf(kbuf, "%d\n", fcache_fpe_enable_get());
    if ((copied >= len) || copy_to_user(buff, kbuf, copied))
        return - EFAULT;

    *offset += copied;
    return *offset;
}

static ssize_t fcacheDrvStatsFpeEnableWrite(struct file *file, const char *buff, size_t len, loff_t *offset)
{
    char input[2];
    uint32_t enable;

    if (copy_from_user(input, buff, sizeof(input)) != 0)
        return -EFAULT;

    if (sscanf(input, "%u", &enable) < 1)
        return EFAULT;

    fcache_fpe_enable_set(enable);
#if defined(CONFIG_BCM_FHW)
    /* fhw_stats_fpe_enable_set(enable); */
#endif

    return len;
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,20,0))
static const struct proc_ops fcacheDrvStatsFpeEnable_fops = {
    .proc_read   = fcacheDrvStatsFpeEnableShow,
    .proc_write  = fcacheDrvStatsFpeEnableWrite,
};
#else
static const struct file_operations fcacheDrvStatsFpeEnable_fops = {
    .owner  = THIS_MODULE,
    .read   = fcacheDrvStatsFpeEnableShow,
    .write  = fcacheDrvStatsFpeEnableWrite,
};
#endif

static struct proc_dir_entry *fcacheDrvStatsFpeEnable_fd;   

static int fcacheDrvStatsFpeEnableInit(void)
{
    fcacheDrvStatsFpeEnable_fd = proc_create(FCACHE_MISC_PROCFS_DIR_PATH "/fpe_enable", 
                                                    S_IWUSR|S_IRUGO /* 0644 */, NULL, &fcacheDrvStatsFpeEnable_fops);
    if (!fcacheDrvStatsFpeEnable_fd)
    {
        return -1;
    }
    return 0;
}
#endif

#if IS_MODULE(CONFIG_BRIDGE_NETFILTER)  || IS_MODULE(CONFIG_NF_CONNTRACK_BRIDGE)
static int module_load_notify(struct notifier_block *self, unsigned long val, void *data)
{
    uint8_t module_mask = 0;

    if (!strcmp("br_netfilter", ((struct module *)data)->name))
        module_mask = ACTIVE_BRIDGE_NETFILTER;
    else
    if (!strcmp("nf_conntrack_bridge", ((struct module *)data)->name))
        module_mask = ACTIVE_NF_CONNTRACK_BRIDGE;
    
    if (module_mask)
    {
        uint8_t old_mode = fcacheDrv_g.l3_mode_only ? 1:0;

        switch (val) {
        case MODULE_STATE_LIVE:     fcacheDrv_g.l3_mode_only |= module_mask; break;
        case MODULE_STATE_GOING:    fcacheDrv_g.l3_mode_only &= ~module_mask; break;
        default:    return 0;
        }

        if (!old_mode && fcacheDrv_g.l3_mode_only)
            fcacheDrv_g.restore_accel_mode = (blog_support_get_accel_mode() == BLOG_ACCEL_MODE_L23);
        if (fcacheDrv_g.restore_accel_mode &&
            (!old_mode ^ (fcacheDrv_g.l3_mode_only? 0:1)))
        {
            blog_lock();
            blog_support_accel_mode( fcacheDrv_g.l3_mode_only? BLOG_ACCEL_MODE_L3 :  BLOG_ACCEL_MODE_L23);
            blog_unlock();
            printk(KERN_INFO "Change acceleration mode to <%s>\n", fcacheDrv_g.l3_mode_only? "L3":"L2/L3");
            fcacheDrvFlushAll();
        }
    }

	return 0;
}

static struct notifier_block module_load_nb = {
	.notifier_call = module_load_notify,
};
#endif

/*
 *------------------------------------------------------------------------------
 * Function Name: pktflow_construct
 * Description  : Initial function that is called at system startup that
 *                registers this device.
 * Returns      : Error or FCACHE_DRV_MAJOR
 *------------------------------------------------------------------------------
 */

static int __init pktflow_construct(void)
{
    uint16_t deferral;       /* HW activation deferral */
    int npe_max_entries;
    int hwFlowMonitor;  /* Monitor and age-out HW Accelerator flows */
    int low_pkt_rate;
    int id;
    int err;
    uint16_t sw_defer_count;  /* SW flow activation defer count, after learning */
    int ovs_enable = 0;
#if defined(CONFIG_BCM_OVS)
    ovs_enable = 1;
#endif

    dbg_config( CC_CONFIG_FCACHE_DRV_DBGLVL );

    dbgl_func( DBG_BASIC );

    /* Flow cache acceleration mode */
#if (IS_BUILTIN(CONFIG_BRIDGE_NETFILTER) || IS_BUILTIN(CONFIG_NF_CONNTRACK_BRIDGE))
    blog_support_accel_mode( BLOG_ACCEL_MODE_L3 );
#else
    blog_support_accel_mode( BLOG_ACCEL_MODE_L23 );
#endif


/* Sets how many SW FC flows are supported. Used to dynamically allocate SW FC
 * DDR according to the number of flows. 
 */  
    /* Enable HW flow monitoring only for low flow system */
#if defined(CC_FCACHE_HIGH_FLOW_SYS)
    hwFlowMonitor = 0;
#else
    hwFlowMonitor = 1;
#endif

    /* one nf_conntrack npe for each flow */
    npe_max_entries = FCACHE_CONFIG_MAX_FLOW_ENTRIES;

    printk( CLRbold PKTFLOW_MODNAME CLRnl );
    printk( "FCACHE_CONFIG_MAX_UCAST_FLOW_ENTRIES<%d>\n", FCACHE_CONFIG_MAX_UCAST_FLOW_ENTRIES);
    printk( "FCACHE_CONFIG_MAX_MCAST_GROUPS<%d>\n", FCACHE_CONFIG_MAX_MCAST_GROUPS);
    printk( "FCACHE_CONFIG_MAX_MCAST_CLIENTS_PER_GROUP<%d>\n", FCACHE_CONFIG_MAX_MCAST_CLIENTS_PER_GROUP);
    printk( "FCACHE_CONFIG_MAX_MCAST_CLIENTS<%d>\n", FCACHE_CONFIG_MAX_MCAST_CLIENTS);
#if defined(CONFIG_BCM_UNKNOWN_UCAST)
    printk( "FCACHE_CONFIG_MAX_UNKNOWN_UCAST_GROUPS<%d>\n", FCACHE_CONFIG_MAX_UNKNOWN_UCAST_GROUPS);
    printk( "FCACHE_CONFIG_MAX_UNKNOWN_UCAST_CLIENTS_PER_GROUP<%d>\n", FCACHE_CONFIG_MAX_UNKNOWN_UCAST_CLIENTS_PER_GROUP);
    printk( "FCACHE_CONFIG_MAX_UNKNOWN_UCAST_CLIENTS<%d>\n", FCACHE_CONFIG_MAX_UNKNOWN_UCAST_CLIENTS);
#endif
    printk( "FCACHE_CONFIG_MAX_FDB_ENTRIES<%d>\n", FCACHE_CONFIG_MAX_FDB_ENTRIES);
    printk( "FCACHE_CONFIG_MAX_HOST_DEV_ENTRIES<%d>\n", FCACHE_CONFIG_MAX_HOST_DEV_ENTRIES);
    printk( "FCACHE_CONFIG_MAX_HOST_MAC_ENTRIES<%d>\n", FCACHE_CONFIG_MAX_HOST_MAC_ENTRIES);
    printk( "FCACHE_CONFIG_MAX_FLOW_ENTRIES<%d>\n", FCACHE_CONFIG_MAX_FLOW_ENTRIES);
    printk( "npe_max_entries<%d>\n",npe_max_entries);

    if (npe_max_entries > FCACHE_MAX_NPE_ENTRIES)
    {
        print( CLRerr "Invalid values npe_max_entries<%d>" CLRnl,
                      npe_max_entries);
        return FCACHE_ERROR;
    }

    fcache_set_mcast_max_groups(FCACHE_CONFIG_MAX_MCAST_GROUPS);
    fcache_set_mcast_max_clients(FCACHE_CONFIG_MAX_MCAST_CLIENTS);
    fcache_set_mcast_max_clients_per_group(FCACHE_CONFIG_MAX_MCAST_CLIENTS_PER_GROUP);
    fcache_set_ucast_max_ent(FCACHE_CONFIG_MAX_UCAST_FLOW_ENTRIES);
    fcache_set_mcast_max_ent(FCACHE_CONFIG_MAX_MCAST_FLOW_ENTRIES);
#if defined(CONFIG_BCM_UNKNOWN_UCAST)
    fcache_set_unknown_ucast_max_groups(FCACHE_CONFIG_MAX_UNKNOWN_UCAST_GROUPS);
    fcache_set_unknown_ucast_max_clients(FCACHE_CONFIG_MAX_UNKNOWN_UCAST_CLIENTS);
    fcache_set_unknown_ucast_max_clients_per_group(FCACHE_CONFIG_MAX_UNKNOWN_UCAST_CLIENTS_PER_GROUP);
    fcache_set_unknown_ucast_max_ent(FCACHE_CONFIG_MAX_UNKNOWN_UCAST_FLOW_ENTRIES);
#endif
    fcache_set_npe_max_ent(npe_max_entries);
    fcache_set_fdb_max_ent(FCACHE_CONFIG_MAX_FDB_ENTRIES);

    /* Initialize flow idle timers */
    fcache_set_tcp_flow_idle_timer(FCACHE_TCP_FLOW_IDLE_SEC);
    fcache_set_udp_flow_idle_timer(FCACHE_UDP_FLOW_IDLE_SEC);
    fcache_set_l2_flow_idle_timer(FCACHE_L2_FLOW_IDLE_SEC);
    fcache_set_mcast_flow_idle_timer(FCACHE_MCAST_FLOW_IDLE_SEC);
    fcache_set_other_flow_idle_timer(FCACHE_OTHER_FLOW_IDLE_SEC);
#if defined(CONFIG_BCM_UNKNOWN_UCAST)
    fcache_set_unknown_ucast_flow_idle_timer(FCACHE_UNKNOWN_UCAST_FLOW_IDLE_SEC);
#endif

    fcache_set_tcpack_thresh(FCACHE_TCPACK_DEF_THRESHOLD);

    /* Init notify event free list */
    dll_init(&notify_evt_free_list);

    /* notify Initialize event list */
    dll_init(&notify_evt_list);

    /* Initialize each event entry and insert into free list */
    for ( id=0; id < BLOG_NOTIFY_EVT_QUEUE_SIZE; id++ )
    {
        blog_notify_evt_t *evt_p = &evt_table[id];
        evt_p->evt_type = BLOG_NOTIFY_EVT_NONE;
        evt_p->net_p = NULL;
        evt_p->param1 = 0;
        evt_p->param2 = 0;
        evt_p->notify_cb_fn = NULL;
        evt_p->notify_cb_data_p = NULL;
        dll_append( &notify_evt_free_list, &evt_p->node ); /* Append to free list */
    }

    /* Fcache Event Thread - Start */
    {
        struct task_struct *tsk;

        fcacheDrv_g.fc_evt_thread_running = 0; 
        fcacheDrv_g.fc_evt_thread.work_avail = 0;
        init_waitqueue_head(&fcacheDrv_g.fc_evt_thread.wqh);

        tsk = kthread_create(fcachedrv_evt_thread_func, NULL, "fc_evt");

        if (IS_ERR(tsk)) {
            printk("fc_evt task creation failed\n");
            return FCACHE_ERROR;
        }

        fcacheDrv_g.fc_evt_thread_running = 1; 
        blog_lock();
        blog_bind_notify_evt_enqueue(fcachedrv_notify_evt_enqueue);
        blog_unlock();

        wake_up_process(tsk);

        printk("fc_evt task created successfully\n");
    }
    /* Fcache Thread - End */

    /* Setup slice info before fcache_construct */
    fcacheDrv_g.max_flow_ent = FCACHE_CONFIG_MAX_FLOW_ENTRIES; /* used below */
    {
        uint32_t slice_period_msec;
        uint32_t num_slices;
        uint32_t num_slice_ent;
        err = fcachedrv_get_slice_data(fcacheDrv_g.max_flow_ent, fcacheDrv_g.interval_msec,
                                       &slice_period_msec, &num_slices, &num_slice_ent);

        if ( err )
        {
            return FCACHE_ERROR;
        }
        fcacheDrv_g.slice_period_msec = slice_period_msec;
        fcacheDrv_g.num_slices = num_slices;
        fcacheDrv_g.num_slice_ent = num_slice_ent;
        fcache_interval_sec(fcacheDrv_g.interval_msec / 1000, 1000/fcacheDrv_g.slice_period_msec);
        /* Update the new drift value */
        fcachedrv_update_slice_drift();
    }

    /*
     * ========================
     * Initialize fcache state
     * ========================
     */
    
    /* BCM_KF: Verify stack canary offset before calling binary fcache_construct() */
    if ( bcm_verify_stack_canary_offset("pktflow", fcache_expected_canary_offset) != 0 )
    {
        pr_err("pktflow: Stack canary offset mismatch - refusing to load\n");
        return FCACHE_ERROR;
    }
    
    if ( fcache_construct() == FCACHE_ERROR )
        return FCACHE_ERROR;

    if (fcache_options_construct(bcmLog_logIsEnabled(BCM_LOG_ID_LOG, BCM_LOG_LEVEL_ERROR), ovs_enable) == FCACHE_ERROR)
        return FCACHE_ERROR;

    fcacheMonitor(hwFlowMonitor);

    /* Register a character device for Ioctl handling */
    if ( register_chrdev(FCACHE_DRV_MAJOR, FCACHE_DRV_NAME, &fcacheDrv_g.fops) )
    {
        print( CLRerr "%s Unable to get major number <%d>" CLRnl,
                  __FUNCTION__, FCACHE_DRV_MAJOR);
        return FCACHE_ERROR;
    }

    print( CLRbold PKTFLOW_MODNAME " Char Driver " PKTFLOW_VER_STR
                   " Registered<%d>" CLRnl, FCACHE_DRV_MAJOR );
    /*
     * sw_defer_count = n means, after a flow has been learnt, send 
     * next n-1 packets belonging to this flow to Linux network stack
     * (instead of accelerating). n+1 packet onwards flow cache will 
     * start accelerating all the packets of the flow.
     */
    sw_defer_count = 0;
    fcache_set_sw_defer_count(sw_defer_count);

     /* Fcache Thread - Start */
    {
        struct task_struct *tsk;

        fcacheDrv_g.fc_thread.work_avail = 0;
        init_waitqueue_head(&fcacheDrv_g.fc_thread.wqh);

        tsk = kthread_create(fcacheDrvThreadFunc, NULL, "fc_timer");

        if (IS_ERR(tsk)) {
            printk("fc_task creation failed\n");
            return FCACHE_ERROR;
        }

        wake_up_process(tsk);

        printk("fc_timer_task created successfully\n");
    }
    /* Fcache Thread - End */

#if defined(CONFIG_FCACHE_TX_THREAD)
    if (fc_tx_thread_create() != FCACHE_SUCCESS )
       return FCACHE_ERROR;
#endif

    fcache_set_sw_defer_count(sw_defer_count);
#if defined(CONFIG_BCM_RDPA) || defined(CONFIG_BCM_RDPA_MODULE) || \
    defined(CONFIG_BCM_ARCHER) || defined(CONFIG_BCM_ARCHER_MODULE) || \
    IS_ENABLED(CONFIG_BCM_CROSSBOW)
    deferral = 1;

    /* low_pkt_rate (within the refresh interval) */
    low_pkt_rate = 10; /* 1 pps */
#else
    deferral = FCACHE_REACTIVATE;

    /* low_pkt_rate (within the refresh interval) */
    low_pkt_rate = 1; /* 1 pps */
#endif

    fcacheDefer(deferral);

    /* 
     *
     * A flow with packet rate <= low_pkt_rate (within the refresh time)
     * is candidate for eviction (after all idle flows for the new flow of 
     * that priority has been already evicted).
     *
     * The eviction of the flows to make an entry available for a new flow 
     * happens only when flow table is full.
     *
     * The idea behind low_pkt_rate is to make an entry of a flow with 
     * lower packet rate available to flow which has higher rate when the 
     * flow table becomes full.
     */
    fcache_set_low_pkt_rate(low_pkt_rate);


    /* Start a periodic OS refresh timer  */

#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
    init_timer( &fcacheDrv_g.timer );       /* initialize periodic timer */
    fcacheDrv_g.timer.function = fcacheDrvTimer;
#else
	timer_setup(&fcacheDrv_g.timer, fcacheDrvTimer, 0);
#endif

    fcacheDrv_g.slice_ix = 0;

    fcacheDrv_g.timer.expires = jiffies + msecs_to_jiffies(fcacheDrv_g.slice_period_msec);

    add_timer( &fcacheDrv_g.timer );        /* kick start timer */

#if defined(CC_CONFIG_FCACHE_PROCFS)
    /*
     * Save returned value of proc_mkdir() create_proc_read_entry() and set
     * owner field of struct proc_dir_entry, to support dynamic unloading of
     * module. See MOD_INC_USE_COUNT/MOD_DEC_USE_COUNT in each read_proc
     * handler function, to avoid unload while userspace is accessing proc file.
     */
    if ( fcacheDrv_g.proc_fs_created == 0 )
    {
        struct proc_dir_entry *entry;
        proc_mkdir( FCACHE_PROCFS_DIR_PATH, NULL );
        proc_mkdir( FCACHE_MISC_PROCFS_DIR_PATH, NULL );

        entry = proc_create_data(FCACHE_PROCFS_DIR_PATH "/nflist", 
            S_IRUGO, NULL, &fcacheDrvProcfs_proc, (void*)FCACHE_DRV_PROC_TYPE_NF);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for nflist" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

        entry = proc_create_data(FCACHE_PROCFS_DIR_PATH "/brlist", 
            S_IRUGO, NULL, &fcacheDrvProcfs_proc, (void*)FCACHE_DRV_PROC_TYPE_BR);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for brlist" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

        entry = proc_create_data(FCACHE_PROCFS_DIR_PATH "/l2list", 
            S_IRUGO, NULL, &fcacheDrvProcfs_proc, (void*)FCACHE_DRV_PROC_TYPE_L2);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for l2list" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

        /* Create the dump subdirectory */
        proc_mkdir(FCACHE_PROCFS_DIR_PATH "/dump", NULL);

        entry = proc_create(FCACHE_PROCFS_DIR_PATH "/dump/flow",
            S_IRUGO | S_IWUSR, NULL, &fc_flowdump_proc_ops);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for flowdump" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

        entry = proc_create_data(FCACHE_MISC_PROCFS_DIR_PATH "/mcastlist", 
            S_IRUGO, NULL, &fcache_drv_mcast_procfs_proc, (void*)FCACHE_DRV_PROC_TYPE_MCAST);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for mcastlist" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

        entry = proc_create_data(FCACHE_MISC_PROCFS_DIR_PATH "/mcast_group_info",
            S_IRUGO, NULL, &fcache_drv_mcast_group_info_procfs_proc,
            (void*)&fcacheDrv_g.index);

        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for mcast group" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

#if defined(CONFIG_BCM_UNKNOWN_UCAST)
        entry = proc_create_data(FCACHE_MISC_PROCFS_DIR_PATH "/unknown_ucast_info",
            S_IRUGO, NULL, &fcache_drv_unknown_ucast_group_info_procfs_proc,
            (void*)&fcacheDrv_g.index);

        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for unknown_ucast group" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }
#endif

        entry = proc_create_data(FCACHE_MISC_PROCFS_DIR_PATH "/mcastdnatlist", 
            S_IRUGO, NULL, &fcacheDrvProcfs_proc, (void*)FCACHE_DRV_PROC_TYPE_MDNAT);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for mcastdnatlist" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

        entry = proc_create_data(FCACHE_MISC_PROCFS_DIR_PATH "/rtpseqlist", S_IRUGO,
            NULL, &fcacheDrvProcfs_proc, (void*)FCACHE_DRV_PROC_TYPE_RTP_SEQ);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for rtpseqlist" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

        entry = proc_create_data(FCACHE_MISC_PROCFS_DIR_PATH "/host_dev_mac", S_IRUGO,
            NULL,&fcacheDrvHostDevMacprocfs_proc, NULL);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for host_dev_mac" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

        entry = proc_create_data(FCACHE_MISC_PROCFS_DIR_PATH "/fdblist", S_IRUGO,
            NULL, &fcacheDrvFdbprocfs_proc, NULL);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for fdblist" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

        entry = proc_create_data(FCACHE_MISC_PROCFS_DIR_PATH "/npelist", S_IRUGO,
            NULL, &fcache_drv_npe_procfs_proc, NULL);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for npelist" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

        entry = proc_create_single(FCACHE_MISC_PROCFS_DIR_PATH "/evt_list_info", S_IRUGO,
            NULL, fcachedrv_evt_list_info_show);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for event list info" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }


        entry = proc_create_single(FCACHE_MISC_PROCFS_DIR_PATH "/slice_info", S_IRUGO,
            NULL, fcachedrv_slice_info_show);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for slice info" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

#if defined(CONFIG_FCACHE_TX_THREAD)
        entry = proc_create_single(FCACHE_MISC_PROCFS_DIR_PATH "/fc_tx", S_IRUGO,
            NULL, fc_tx_proc_info_show);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for fc_tx" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

        entry = proc_create_single(FCACHE_MISC_PROCFS_DIR_PATH "/fc_tx_clr", S_IRUGO,
            NULL, fc_tx_proc_info_show_cor);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for fc_tx_clr" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }
#endif

        proc_mkdir( FCACHE_STATS_PROCFS_DIR_PATH, NULL );

        entry = proc_create_single(FCACHE_STATS_PROCFS_DIR_PATH "/errors",
            S_IRUGO, NULL, fcacheDrvErrorStatsShow);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for errors" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

        entry = proc_create_single(FCACHE_STATS_PROCFS_DIR_PATH "/evict",
            S_IRUGO, NULL, fcacheDrvEvictStatsShow);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for evict" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

        entry = proc_create_single(FCACHE_STATS_PROCFS_DIR_PATH "/notify",
            S_IRUGO, NULL, fcacheDrvNotifyEvtStatsShow);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for notify" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

        entry = proc_create_single(FCACHE_STATS_PROCFS_DIR_PATH "/query",
            S_IRUGO, NULL, fcacheDrvQueryEvtStatsShow);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for query" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

        entry = proc_create_single(FCACHE_STATS_PROCFS_DIR_PATH "/slow_path",
            S_IRUGO, NULL, fcacheDrvSlowPathStatsShow);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for slow path" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

        entry = proc_create_single(FCACHE_STATS_PROCFS_DIR_PATH "/flow_bmap",
            S_IRUGO, NULL, fcacheDrvFlwBitmapShow);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for flow bitmap" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

        if (fcacheDrvStatsClrOnReadInit())
        {
           print( CLRerr "%s Unable to create proc entry for clr_on_read" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

#if !(defined(CONFIG_BCM_PON_XRDP) && !defined(RDP_UFC))
        /* PON Gen4 platforms do not support FPE. Prevent initialization */
        if (fcacheDrvStatsFpeEnableInit())
        {
           print( CLRerr "%s Unable to create proc entry for fpe_enable" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }
#endif

#if defined(CONFIG_BCM_FHW)
        entry = proc_create_single(FCACHE_STATS_PROCFS_DIR_PATH "/fhw",
            S_IRUGO, NULL, fcacheDrvFhwStatsShow);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for fhw" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }

        entry = proc_create_single(FCACHE_STATS_PROCFS_DIR_PATH "/fpe",
            S_IRUGO, NULL, fcacheDrvFpeStatsShow);
        if (!entry)
        {
           print( CLRerr "%s Unable to create proc entry for fpe" CLRnl,
                 __FUNCTION__);
           return FCACHE_ERROR;
        }
#endif
        fcacheDrv_g.proc_fs_created = 1;
        printk( "Created Proc FS /procfs/" FCACHE_PROCFS_DIR_PATH "\n");
    }
#endif
    /* Register handler for network device notifications */
    register_netdevice_notifier( &fcacheDrv_g.netdev_notifier );
    printk( CLRbold PKTFLOW_MODNAME "registered with netdev chain" CLRnl );

    fc_bind_blog( 1 );              /* Blogging enabled on module loading */
    printk( CLRbold PKTFLOW_MODNAME "learning via BLOG enabled." CLRnl );

#if defined(CONFIG_BCM_FHW)
    fhw_construct();
#endif

    /* Create fcStatsThread and Initialize */
    flwStatsInit();

    if ( path_drv_construct(fcacheDrv_g.proc_fs_created) != FCACHE_SUCCESS )
    {
        printk( CLRbold "Construct Failed!! " PKTFLOW_MODNAME PKTFLOW_VER_STR CLRnl );
        return -1;
    }

    /* Start pathstat periodic refresh */
    pathstat_calc_slice_step( msecs_to_jiffies(fcacheDrv_g.slice_period_msec) );

    printk( CLRbold "Constructed " PKTFLOW_MODNAME PKTFLOW_VER_STR CLRnl );

    fcacheDrv_g.l3_mode_only = 
        ((IS_BUILTIN(CONFIG_BRIDGE_NETFILTER))    ? ACTIVE_BRIDGE_NETFILTER    : 0) |
        ((IS_BUILTIN(CONFIG_NF_CONNTRACK_BRIDGE)) ? ACTIVE_NF_CONNTRACK_BRIDGE : 0);
    fcacheDrv_g.restore_accel_mode = 0;
#if IS_MODULE(CONFIG_BRIDGE_NETFILTER) || IS_MODULE(CONFIG_NF_CONNTRACK_BRIDGE)
    if (fcacheDrv_g.l3_mode_only == 0)
        register_module_notifier(&module_load_nb);
#endif
    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: pktflow_destruct
 * Description  : Initial function that is called at system startup that
 *                registers this device.
 * Returns      : None
 *
 * CAUTION      : MODULE UNLOADING ONLY FOR LAB !!!
 *
 *------------------------------------------------------------------------------
 */
void pktflow_destruct(void)
{
    dbgl_func( DBG_BASIC );

    fc_bind_blog( 0 );              /* Blogging disabled on module unloading */
    printk( CLRbold PKTFLOW_MODNAME "learning via BLOG disabled." CLRnl );


#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6,15,0))
    timer_delete( &fcacheDrv_g.timer );/* Delete timer */
#else
    del_timer( &fcacheDrv_g.timer );/* Delete timer */
#endif

#if defined(CONFIG_BCM_FHW)
    fhw_destruct();
#endif

    fcache_destruct();              /* fcache.o: reset all flow state */

    /* Un register for network device notifications */
    unregister_netdevice_notifier( &fcacheDrv_g.netdev_notifier );
    printk( CLRbold2 PKTFLOW_MODNAME "unregistered with netdev chain" CLRnl );

#if defined(CC_CONFIG_FCACHE_PROCFS)
    /* Delete proc filesystem entries */
    if ( fcacheDrv_g.proc_fs_created == 1 )
    {
        remove_proc_entry( FCACHE_STATS_PROCFS_DIR_PATH "/slow_path", NULL );
        remove_proc_entry( FCACHE_STATS_PROCFS_DIR_PATH "/query", NULL );
        remove_proc_entry( FCACHE_STATS_PROCFS_DIR_PATH "/notify", NULL );
        remove_proc_entry( FCACHE_STATS_PROCFS_DIR_PATH "/evict", NULL );
        remove_proc_entry( FCACHE_STATS_PROCFS_DIR_PATH "/errors", NULL );
        remove_proc_entry( FCACHE_STATS_PROCFS_DIR_PATH "/flow_bmap", NULL );
        remove_proc_entry( FCACHE_STATS_PROCFS_DIR_PATH "/clr_on_read", NULL );
#if defined(CONFIG_BCM_FHW)
        remove_proc_entry( FCACHE_STATS_PROCFS_DIR_PATH "/fhw", NULL );
        remove_proc_entry( FCACHE_STATS_PROCFS_DIR_PATH "/fpe", NULL );
#endif
        path_drv_remove_proc_entries();

        remove_proc_entry( FCACHE_STATS_PROCFS_DIR_PATH, NULL );

        remove_proc_entry( FCACHE_MISC_PROCFS_DIR_PATH "/evt_list_info", NULL );
        remove_proc_entry( FCACHE_MISC_PROCFS_DIR_PATH "/npelist", NULL );
        remove_proc_entry( FCACHE_MISC_PROCFS_DIR_PATH "/fdblist", NULL );
        remove_proc_entry( FCACHE_MISC_PROCFS_DIR_PATH "/host_dev_mac", NULL );
        remove_proc_entry( FCACHE_MISC_PROCFS_DIR_PATH "/rtpseqlist", NULL );
        remove_proc_entry( FCACHE_MISC_PROCFS_DIR_PATH "/mcastdnatlist", NULL );
        remove_proc_entry( FCACHE_MISC_PROCFS_DIR_PATH "/mcastlist", NULL );
#if defined(CONFIG_BCM_UNKNOWN_UCAST)
        remove_proc_entry( FCACHE_MISC_PROCFS_DIR_PATH "/unknown_ucast_info", NULL );
#endif
        remove_proc_entry( FCACHE_MISC_PROCFS_DIR_PATH "/mcast_group_info", NULL );
        remove_proc_entry( FCACHE_MISC_PROCFS_DIR_PATH , NULL );

        remove_proc_entry( FCACHE_PROCFS_DIR_PATH "/l2list", NULL );
        remove_proc_entry( FCACHE_PROCFS_DIR_PATH "/nflist", NULL );
        remove_proc_entry( FCACHE_PROCFS_DIR_PATH "/brlist", NULL );
        remove_proc_entry( FCACHE_PROCFS_DIR_PATH "/dump/flow", NULL );
        remove_proc_entry( FCACHE_PROCFS_DIR_PATH "/dump", NULL );  /* Remove the dump directory */
        remove_proc_entry( FCACHE_PROCFS_DIR_PATH, NULL );
        printk( "Deleted Proc FS /procfs/" FCACHE_PROCFS_DIR_PATH "\n");
        fcacheDrv_g.proc_fs_created = 0;
    }
#endif

#if defined(CONFIG_FCACHE_TX_THREAD)
    fc_tx_thread_destroy();
#endif

    /* Un register character device */
    unregister_chrdev( FCACHE_DRV_MAJOR, FCACHE_DRV_NAME );

    printk( CLRbold2 PKTFLOW_MODNAME " Char Driver " PKTFLOW_VER_STR
                    " Unregistered<%d>" CLRnl, FCACHE_DRV_MAJOR );

    printk( CLRbold2 "Destructed " PKTFLOW_MODNAME PKTFLOW_VER_STR CLRnl );
    /*----- OK, Safe to unload now -----*/
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fcacheDrvFlushAll
 * Description  : flushes all the dynamic flows.
 * Returns      : 0 - success or error
 *------------------------------------------------------------------------------
 */
int fcacheDrvFlushAll( void )
{
    int count;
    BlogFlushParams_t blogFlushParams = {};

    blogFlushParams.flush_all = 1 ;
    count = fcachedrv_flush_params(&blogFlushParams);

    dbgl_print( DBG_EXTIF, "Flow Cache flushed %d items\n", count );
    return FCACHE_SUCCESS;
}



/*
 *------------------------------------------------------------------------------
 * Function Name: fc_kmalloc
 * Description  : wrapper function for kmalloc, when successfully allocating
 *                memory, the memory should be cache line aligned.
 *                There are configurations in the kernel that can provide
 *                cache aligned allocation.
 *------------------------------------------------------------------------------
 */
void *fc_kmalloc(size_t size, unsigned int flags)
{
    gfp_t kflags;

    if(flags == FCACHE_ALLOC_TYPE_ATOMIC)
    {
        kflags = GFP_ATOMIC;
    }
    else if(flags == FCACHE_ALLOC_TYPE_KERNEL)
    {
        kflags = GFP_KERNEL;
    }
    else
    {
        print( CLRerr "%s Unknown alloc flags <%u>" CLRnl,
                  __FUNCTION__, flags);
        return NULL;
    }

    return kmalloc(size, kflags);
}

void fc_kfree(const void *p)
{
    kfree(p);
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_vmalloc
 * Description  : wrapper function for vmalloc. Use it for memory allocations 
 *                larger than 4MB.
 *------------------------------------------------------------------------------
 */
void *fc_vmalloc(size_t size)
{
    return vmalloc(size);
}

void fc_vfree(const void *p)
{
    vfree(p);
}

uint32_t fc_get_hw_accel(void)
{
#if defined(CONFIG_BCM_FHW)
    return fhw_get_hw_accel();
#else
    return 0;
#endif
}

int fc_get_hw_accel_avail(void)
{
#if defined(CONFIG_BCM_FHW)
    return fhw_get_hw_accel_avail();
#else
    return 0;
#endif
}

extern int (*blog_hwf_fn)(void *arg1, void *arg2, void *arg3);

int fc_hwf(void *arg1, void *arg2, void *arg3)
{
	if(blog_hwf_fn)
		return blog_hwf_fn(arg1, arg2, arg3);

    return 0;
}

uint32_t fc_get_use_tx_thread(void)
{
#if defined(CONFIG_FCACHE_TX_THREAD)
    return fc_tx_thread_use_get();
#else
    return 0;
#endif
}

uint32_t fc_get_tx_thread_idelay(void)
{
#if defined(CONFIG_FCACHE_TX_THREAD)
    return fc_tx_thread_idelay_get();
#else
    return 0;
#endif
}

int fc_get_hw_host_mac_mgmt_avail(void)
{
#if defined(CONFIG_BCM_FHW)
    return fhw_get_hw_host_mac_mgmt_avail();
#else
    return 0;
#endif
}

#define fc_skb_check_flags(f, k)  \
    if(f == FCACHE_ALLOC_TYPE_ATOMIC) \
        k = GFP_ATOMIC; \
    else if(f == FCACHE_ALLOC_TYPE_KERNEL) \
        k = GFP_KERNEL; \
    else \
    { \
        print( CLRerr "%s Unknown alloc flags <%u>" CLRnl, \
                  __FUNCTION__, f); \
        return NULL; \
    }
 
/*
 *------------------------------------------------------------------------------
 * Function Name: fc_skb_clone
 * Description  : wrapper function for skb_clone
 *------------------------------------------------------------------------------
 */
struct sk_buff *fc_skb_clone(struct sk_buff *skb, unsigned int flags)
{
    gfp_t kflags;

    fc_skb_check_flags(flags, kflags);
    return skb_clone(skb, kflags);
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_skb_unshare
 * Description  : wrapper function for skb_unshare
 *------------------------------------------------------------------------------
 */
struct sk_buff *fc_skb_unshare(struct sk_buff *skb, unsigned int flags)
{
    gfp_t kflags;

    fc_skb_check_flags(flags, kflags);
    return skb_unshare(skb, kflags);
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_xlate_fkb_to_skb
 * Description  : wrapper function to translate fkb to skb 
 *------------------------------------------------------------------------------
 */
struct sk_buff * fc_xlate_fkb_to_skb(struct fkbuff * fkb_p, uint8_t *dirty_p)
{
    return (skb_xlate_dp(fkb_p, dirty_p));
}

void fc_skb_trim(struct sk_buff *skb, unsigned int len)
{
    skb_trim(skb, len);
}
/*
 *------------------------------------------------------------------------------
 * Function Name: fc_fill_args_from_blog
 * Description  : Fill args from the blog
 *------------------------------------------------------------------------------
 */
void fc_fill_args_from_blog(BlogFcArgs_t *args,
                            Blog_t *blog_p)
{
    args->local_rx_devid = blog_p->local_rx_devid;
    args->tx_l3_offset = blog_p->tx_l3_offset;
    args->tx_l4_offset = blog_p->tx_l4_offset;

#if 0
	/* not supported for now */
    args->tcp_discard = blog_p->tcp_discard;
    args->fro = blog_p->fro;
#endif
    if (blog_p->local_tcp)
    {
        if (blog_p->tx.info.bmap.PLD_IPv4)
        {
            args->tx_is_ipv4 = 1;
        }
        else if (blog_p->tx.info.bmap.PLD_IPv6)
        {
            args->tx_is_ipv4 = 0;
        }
        else
        {
            /* Local tcp must be either v4 or v6 */
            print( CLRerr "%s Unsupported ip proto neither v4 nor v6" CLRnl, 
                   __FUNCTION__, FCACHE_DRV_MAJOR);
        }
    }

    args->dst_entry_id = blog_p->dst_entry_id;

    args->esptx_dst_p = NULL;
    args->esprx_xfrm_st = NULL;
    if (TX_ESP(blog_p) && TX_PHY_TYPE(blog_p) == BLOG_SPU_US)
    {
        if (blog_p->esptx.dst_p)
        {
            args->esptx_dst_p = bcm_dst_clone(blog_p->esptx.dst_p);
        }
    }
    if (RX_ESP(blog_p) && TX_PHY_TYPE(blog_p) == BLOG_SPU_DS)
    {
#if (LINUX_VERSION_CODE < KERNEL_VERSION(5,15,0))
        if (blog_p->esprx.secPath_p)
            args->esprx_secPath_p = secpath_get(blog_p->esprx.secPath_p);
#else
        if(blog_p->esprx.xfrm_st)
        {
            int i;
            xfrm_state_hold(blog_p->esprx.xfrm_st);
            args->esprx_xfrm_st = blog_p->esprx.xfrm_st;
            args->esprx_dev_p = BLOG_RX_DEV_P(blog_p);
            for (i=0; i<MAX_VIRT_DEV; i++)
            {
                blog_virt_dev_info_t *virt_dev_info = &blog_p->virt_dev_info[i];
                if ( bcm_is_devid_valid(virt_dev_info->devid) &&
                     virt_dev_info->flags.dir == DIR_RX )
                    args->esprx_dev_p = BLOG_VIRT_INFO_DEV_P(virt_dev_info);
            }
        }
#endif
    }

    args->encrypt = blog_p->encrypt;

    return;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: _fc_dev_xmit
 * Description  : xmit nbuff and dev
 *------------------------------------------------------------------------------
 */
static inline void _fc_dev_xmit_real(void *txdev, 
                                HardStartXmitArgsFuncP  xmit_fn,
                                pNBuff_t nbuff_p,
                                void *args,
                                int enqueue)
{
    if (IS_SKBUFF_PTR(nbuff_p) )
        PNBUFF_2_SKBUFF(nbuff_p)->bcm_ext.skb_fc_accel = 1;

    if (args)
    {
        ((HardStartXmitArgsFuncP)xmit_fn)(nbuff_p, txdev, args);
    }
    else
    {
        ((HardStartXmitFuncP)(void*)xmit_fn)(nbuff_p, txdev);
    }
}

/*
 * This function fragments the skb into multiple skbs and xmits them
 * this function is a substitue for ip_fragment when Ip stack is skipped
 * for packet acceleartion(fcache,CMF)
 *
 * Currently only IPv4 is supported
 */
void _fc_skb_frag_xmit4(struct sk_buff *origskb, HardStartXmitArgsFuncP xmit_fn, struct net_device *txdev,
                         uint32_t is_pppoe, uint32_t tx_max_pktlen, void *ipp, void *args, int enqueue)
{

#define DEBUG_SKBFRAG(args)

#define IP_DF		0x4000		/* Flag: "Don't Fragment"	*/
#define IP_MF		0x2000		/* Flag: "More Fragments"	*/
#define IP_OFFSET	0x1FFF		/* "Fragment Offset" part	*/

    struct iphdr *iph;
    int datapos, offset;
    unsigned int max_dlen, hlen, hdrslen, left, len;
    uint16_t not_last_frag;
    struct sk_buff *fraglisthead;
    struct sk_buff *fraglisttail;
    struct sk_buff *skb2;

    DEBUG_SKBFRAG(("skb_frag_xmit4:enter origskb=%px,netdev=%px,is_pppoe=%d,\
                    tx_max_pktlen=%d ipp=%px\n",origskb, txdev, is_pppoe, tx_max_pktlen, ipp));

    if (likely(origskb->len <= tx_max_pktlen)) {
        /* xmit packet */
        _fc_dev_xmit(txdev, xmit_fn,
                     (void *)SKBUFF_2_PNBUFF(origskb), args, enqueue);
        return;
    }

    fraglisthead = NULL;
    fraglisttail = NULL;
    skb2 = NULL;

    DEBUG_SKBFRAG(("skb_frag_xmit4: checking for DF\n"));
    iph = (struct iphdr *)ipp;
    /* DROP the packet if DF flag is set */
    if (unlikely((iph->frag_off & htons(IP_DF)) && !(origskb->ignore_df))) {
        /*----TODO: update error stats, send icmp error message ?--- */
        kfree_skb(origskb);
#if defined(CONFIG_FCACHE_TX_THREAD)
        FC_TX_DEV_PUT(txdev);
#endif
        return;
    }

    hlen = iph->ihl * 4;

    DEBUG_SKBFRAG(("skb_frag_xmit4: calculating hdrs len\n"));
    /* calculate space for data,(ip payload) */
    hdrslen = ((uintptr_t)ipp - (uintptr_t)(origskb->data)) + hlen;

    left = origskb->len - hdrslen;	/* Size of ip payload */
    datapos = hdrslen;/* Where to start from */
    max_dlen = tx_max_pktlen - hdrslen;	/* ip payload per frame */

    DEBUG_SKBFRAG(("skb_frag_xmit4: computed hdrslen=%d, left=%d\n",
            hdrslen, left));

    /* frag_offset is represented in 8 byte blocks */
    offset = (ntohs(iph->frag_off) & IP_OFFSET) << 3;
    not_last_frag = iph->frag_off & htons(IP_MF);

    /* copy the excess data (>MTU size) from orig fkb to new fkb's */
    fraglisthead = origskb;

    while (left > 0) {
        DEBUG_SKBFRAG(("skb_frag_xmit4: making fragments\n"));
        len = left;
        /* IF: it doesn't fit, use 'max_dlen' - the data space left */
        if (len > max_dlen)
            len = max_dlen;
        /* IF: we are not sending upto and including the packet end
            then align the next start on an eight byte boundary */
        if (len < left)
            len &= ~7;

        if (datapos == hdrslen) {
            /*reuse the orig skb for 1st fragment */
            skb2 = origskb;
            DEBUG_SKBFRAG(("skb_frag_xmit4: reusing skb\n"));
            skb2->next = NULL;
            fraglisttail = skb2;
            skb2->len = hdrslen+len;
            skb_set_tail_pointer(skb2, hdrslen+len);
        } else {
            DEBUG_SKBFRAG(("skb_frag_xmit4: genrating new skb\n"));
            /* Allocate a new skb */
            if ((skb2 = alloc_skb(len+hdrslen, GFP_ATOMIC)) == NULL) {
                printk(KERN_INFO "no memory for new fragment!\n");
                goto fail;
            }

            /* copy skb metadata */
            skb2->queue = origskb->queue;
            skb2->priority = origskb->priority;
            skb2->dev = origskb->dev;

            dst_release(skb_dst(skb2));
            skb_dst_set(skb2, bcm_dst_clone(skb_dst(origskb)));
#ifdef CONFIG_NET_SCHED
            skb2->tc_index = origskb->tc_index;
#endif

            skb_put(skb2, len + hdrslen);

            DEBUG_SKBFRAG(("skb_frag_xmit4: copying headerto new skb\n"));

            /* copy the l2 header &l3 header to new fkb from orig fkb */
            memcpy(skb2->data, origskb->data, hdrslen);

            DEBUG_SKBFRAG(("skb_frag_xmit4: copying data to new skb\n"));
            /*
             *	Copy a block of the IP datagram.
             */
            memcpy(skb2->data + hdrslen, origskb->data + datapos,
                len);

            skb2->next = NULL;
            fraglisttail->next = skb2;
            fraglisttail = skb2;
        }

        /* Fill in the new header fields. */
        DEBUG_SKBFRAG(("skb_frag_xmit4: adjusting ipheader\n"));
        iph = (struct iphdr *)(skb2->data + (hdrslen- hlen));
        iph->frag_off = htons((offset >> 3));
        iph->tot_len = htons(len + hlen);

        /* fix pppoelen */
        if (is_pppoe)
            *((uint16_t*)iph - 2) = htons(len + hlen +
                sizeof(uint16_t));

        left -= len;
        datapos += len;
        offset += len;

        /* If we are fragmenting a fragment that's not the
         * last fragment then keep MF on each fragment */
        if (left > 0 || not_last_frag)
            iph->frag_off |= htons(IP_MF);
        //else
        //iph->frag_off &= ~htons(IP_MF);/*make sure MF is cleared */

        DEBUG_SKBFRAG(("skb_frag_xmit4: computing ipcsum\n"));
        /* fix ip checksum */
        iph->check = 0;
        /* TODO replace with our own csum_calc */
        iph->check = ip_fast_csum((unsigned char *)iph, iph->ihl);

        DEBUG_SKBFRAG(("skb_frag_xmit4: loop done\n"));
    }

    /* xmit skb's */
    while (fraglisthead) {
        DEBUG_SKBFRAG(("skb_frag_xmit4: sending skb fragment \n"));
        skb2 = fraglisthead;
        fraglisthead = fraglisthead->next;
        skb2->next = NULL;
#if defined(CONFIG_FCACHE_TX_THREAD)
        // caller already do one dev_hold, do dev_hold except last one
        if (fraglisthead)
            bcm_dev_hold(txdev);
#endif
        _fc_dev_xmit(txdev, xmit_fn, 
                      (void *)SKBUFF_2_PNBUFF(skb2), args, enqueue);
    }
    return;

fail:
    DEBUG_SKBFRAG(("skb_frag_xmit4: ENTERED FAIL CASE\n"));
    while (fraglisthead) {
        skb2 = fraglisthead;
        fraglisthead = fraglisthead->next;
        kfree_skb(skb2);
    }
#if defined(CONFIG_FCACHE_TX_THREAD)
    FC_TX_DEV_PUT(txdev);
#endif
    return;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_skb_frag_xmit4
 * Description  : fragment and xmit an ipv4 packet
 *------------------------------------------------------------------------------
 */
void fc_skb_frag_xmit4(struct sk_buff *origskb, Blog_t *blog_p, 
                       void *ipp, void *args)
{
    void *txdev = BLOG_TX_DEV_P(blog_p);
    uint32_t is_pppoe = blog_p->tx.info.bmap.PPPoE_2516;
    uint32_t tx_max_pktlen = blog_p->tx_max_pktlen;
    HardStartXmitArgsFuncP xmit_fn = (HardStartXmitArgsFuncP) blog_p->dev_xmit;
    int enqueue = ENQUEUE_CHK(blog_p, blog_p->tx_devid);

    if (args)
    {
        if (!blog_p->dev_xmit_args)
        {
            fc_error("ERROR: args NULL\n");
            kfree_skb(origskb);
            return;
        }
        fc_fill_args_from_blog(args, blog_p);
        xmit_fn = (HardStartXmitArgsFuncP) blog_p->dev_xmit_args;
    }
    bcm_dev_hold(txdev);
    blog_unlock();
    origskb->bcm_ext.skb_fc_accel = 1;
    _fc_skb_frag_xmit4(origskb, xmit_fn, txdev, is_pppoe, tx_max_pktlen, ipp, args, enqueue);
    FC_DEV_PUT(txdev);
}

#ifdef CONFIG_IPV6
static void fc_ipv6_generate_ident(struct frag_hdr *fhdr)
{
    static atomic_t ipv6_fragmentation_id;
    int old, new;

    do {
        old = atomic_read(&ipv6_fragmentation_id);
        new = old + 1;
        if (!new)
            new = 1;
    } while (atomic_cmpxchg(&ipv6_fragmentation_id, old, new) != old);
    fhdr->identification = htonl(new);
}
#endif

/*
 * This function fragments the skb into multiple skbs and xmits them
 * this function is a substitue for ip6_fragment when IPv6 stack is skipped
 * for packet acceleration
 *
 * Assumption: there should be no extension header in IPv6 header while
 *	       learning the tunnel traffic
 *
 * Currently only IPv6 is supported
 */
void _fc_skb_frag_xmit6(struct sk_buff *origskb, HardStartXmitArgsFuncP xmit_fn, struct net_device *txdev,
                         uint32_t is_pppoe, uint32_t tx_max_pktlen, void *ipp, void *args, int enqueue)
{
#ifdef CONFIG_IPV6
    struct ipv6hdr *iph;
    int datapos, offset;
    struct frag_hdr *fh;
    __be32 frag_id = 0;
    u8 nexthdr;
    unsigned int max_dlen, hlen, hdrslen, left, len, frag_hdrs_len;
    struct sk_buff *fraglisthead;
    struct sk_buff *fraglisttail;
    struct sk_buff *skb2;

    DEBUG_SKBFRAG(("skb_frag_xmit6:enter origskb=%px,netdev=%px,is_pppoe=%d,\
            tx_max_pktlen=%d ipp=%px\n",origskb, txdev, is_pppoe, tx_max_pktlen, ipp));

    if (likely(origskb->len <= tx_max_pktlen)) {
        /* xmit packet */
        _fc_dev_xmit(txdev, xmit_fn, 
                      (void *)SKBUFF_2_PNBUFF(origskb), args, enqueue);
        return;
    }

    fraglisthead = NULL;
    fraglisttail = NULL;
    skb2 = NULL;

    iph = (struct ipv6hdr *)ipp;
    hlen = sizeof(struct ipv6hdr);

    DEBUG_SKBFRAG(("skb_frag_xmit6: calculating hdrs len\n"));
    /* calculate space for data,(ip payload) */
    hdrslen = ((uintptr_t)ipp - (uintptr_t)(origskb->data)) + hlen;

    left = origskb->len - hdrslen;	/* Size of remaining ip payload */
    datapos = hdrslen;/* Where to start from */
    /* hdrlens including frag_hdr of packets after fragmented */
    frag_hdrs_len = hdrslen + sizeof(struct frag_hdr);
    /* calculate max ip payload len per frame */
    max_dlen =  tx_max_pktlen - frag_hdrs_len;
    nexthdr = iph->nexthdr;

    DEBUG_SKBFRAG(("skb_frag_xmit6: computed hdrslen=%d, left=%d, max=%d\n",
            hdrslen, left, max_dlen));

    offset = 0;
    /* copy the excess data (>MTU size) from orig fkb to new fkb's */
    fraglisthead = origskb;

    /* len represents length of payload! */
    while (left > 0) {
        DEBUG_SKBFRAG(("skb_frag_xmit6: making fragments\n"));
        len = left;
        /* IF: it doesn't fit, use 'max_dlen' - the data space left */
        if (len > max_dlen)
            len = max_dlen;
        /* IF: we are not sending upto and including the packet end
            then align the next start on an eight byte boundary */
        if (len < left)
            len &= ~7;

        /*
         * Create new skbs to fragment the packet. Instead of reusing the
         * orignal skb, a new skb is allocated to insert frag header
         */
        DEBUG_SKBFRAG(("skb_frag_xmit6: genrating new skb\n"));
        /* Allocate a new skb */
        if ((skb2 = alloc_skb(len+frag_hdrs_len, GFP_ATOMIC)) == NULL) {
                printk(KERN_INFO "no memory for new fragment!\n");
            goto fail;
        }

        /* copy skb metadata */
        skb2->queue = origskb->queue;
        skb2->priority = origskb->priority;
        skb2->dev = origskb->dev;

        dst_release(skb_dst(skb2));
        skb_dst_set(skb2, bcm_dst_clone(skb_dst(origskb)));
#ifdef CONFIG_NET_SCHED
        skb2->tc_index = origskb->tc_index;
#endif
        skb_put(skb2, len + frag_hdrs_len);

        DEBUG_SKBFRAG(("skb_frag_xmit6: copying headerto new skb\n"));

        /* copy the l2 header & l3 header to new fkb from orig fkb */
        memcpy(skb2->data, origskb->data, hdrslen);

        DEBUG_SKBFRAG(("skb_frag_xmit6: copying data to new skb\n"));
        /* Copy a block of the IP datagram. */
        memcpy(skb2->data+frag_hdrs_len, origskb->data+datapos, len);

        skb2->next = NULL;

        /* first fragment, setup fraglist */
        if (datapos == hdrslen) {
            fraglisthead = skb2;
            fraglisttail = skb2;
        } else {
            fraglisttail->next = skb2;
            fraglisttail = skb2;
        }

        /* Fill in the new header fields. */
        DEBUG_SKBFRAG(("skb_frag_xmit6: adjusting IPv6 header\n"));
        iph = (struct ipv6hdr *)(skb2->data + (hdrslen - hlen));
        iph->payload_len = htons(len + sizeof(struct frag_hdr));
        iph->nexthdr = NEXTHDR_FRAGMENT;

        /* insert fragmentation header */
        fh = (struct frag_hdr *)(iph + 1);
        fh->nexthdr = nexthdr;
        fh->reserved = 0;
        if (!frag_id) {
            fc_ipv6_generate_ident(fh);
            frag_id = fh->identification;
        } else
            fh->identification = frag_id;
        fh->frag_off = htons(offset);

        /* fix pppoelen */
        if (is_pppoe)
            *((uint16_t*)iph - 2) = htons(len +
                    sizeof(struct frag_hdr) +
                    sizeof(struct ipv6hdr) +
                    sizeof(uint16_t));
        left -= len;
        datapos += len;
        offset += len;

        /* If we are fragmenting a fragment that's not the
         * last fragment then keep MF on each fragment */
        if (left > 0)
            fh->frag_off |= htons(IP6_MF);

        DEBUG_SKBFRAG(("skb_frag_xmit6: loop done\n"));
    }

    /* xmit skb's */
    while (fraglisthead) {
        DEBUG_SKBFRAG(("skb_frag_xmit6: sending skb fragment \n"));
        skb2 = fraglisthead;
        fraglisthead = fraglisthead->next;
        skb2->next = NULL;
#if defined(CONFIG_FCACHE_TX_THREAD)
        // caller already do one dev_hold, do dev_hold except last one
        if (fraglisthead)
            bcm_dev_hold(txdev);
#endif
        _fc_dev_xmit(txdev, xmit_fn, 
                      (void *)SKBUFF_2_PNBUFF(skb2), args, enqueue);
    }

    /* free the orignal skb */
    kfree_skb(origskb);

    return;

fail:
    DEBUG_SKBFRAG(("skb_frag_xmit6: ENTERED FAIL CASE\n"));
    while (fraglisthead) {
        skb2 = fraglisthead;
        fraglisthead = fraglisthead->next;
        kfree_skb(skb2);
    }

    /* free the orignal skb */
    kfree_skb(origskb);
#if defined(CONFIG_FCACHE_TX_THREAD)
    FC_TX_DEV_PUT(txdev);
#endif

    return;

#else  /* !CONFIG_IPV6 */
    DEBUG_SKBFRAG(("skb_frag_xmit6: called while IPv6 is disabled in kernel?\n"));
    kfree_skb(origskb);
#if defined(CONFIG_FCACHE_TX_THREAD)
    FC_TX_DEV_PUT(txdev);
#endif
    return;
#endif
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_skb_frag_xmit6
 * Description  : fragment and xmit an ipv6 packet
 *------------------------------------------------------------------------------
 */
void fc_skb_frag_xmit6(struct sk_buff *origskb, Blog_t *blog_p,
                       void *ipp, void *args)
{
    void *txdev = BLOG_TX_DEV_P(blog_p);
    uint32_t is_pppoe = blog_p->tx.info.bmap.PPPoE_2516;
    uint32_t tx_max_pktlen = blog_p->tx_max_pktlen;
    HardStartXmitArgsFuncP xmit_fn = (HardStartXmitArgsFuncP)blog_p->dev_xmit;
    int enqueue = ENQUEUE_CHK(blog_p, blog_p->tx_devid);

    if (args)
    {
        if (!blog_p->dev_xmit_args)
        {
            fc_error("ERROR: args NULL\n");
            kfree_skb(origskb);
            return;
        }
        fc_fill_args_from_blog(args, blog_p);
        xmit_fn = (HardStartXmitArgsFuncP) blog_p->dev_xmit_args;
    }
    bcm_dev_hold(txdev);
    blog_unlock();
    origskb->bcm_ext.skb_fc_accel = 1;
    _fc_skb_frag_xmit6(origskb, xmit_fn, txdev, is_pppoe, tx_max_pktlen, ipp, args, enqueue);
    FC_DEV_PUT(txdev);
}

/*
 *----------------------------------------------------------------------------
 * Function Name: fc_check_update_chksum
 * Description  : Checks whether to update udp checksum for a given skb
 *----------------------------------------------------------------------------
 */
int fc_check_update_chksum(void *ptr)
{
    int ret = FCACHE_SUCCESS;
    struct sk_buff *skb_p = (struct sk_buff *)ptr;
    if((skb_p->ip_summed == CHECKSUM_PARTIAL))
    {
        if ( skb_checksum_help(skb_p) != 0 )
            ret = FCACHE_ERROR;
    }
    return ret;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_dev_xmit
 * Description  : invoke by fcache to transmit a packet via the device's
 *                HardStartXmit function
 *------------------------------------------------------------------------------
 */
void fc_dev_xmit(Blog_t *blog_p, pNBuff_t nbuff_p, BlogFcArgs_t *args)
{
    void *txdev =  BLOG_TX_DEV_P(blog_p);
    HardStartXmitArgsFuncP xmit_fn = (HardStartXmitArgsFuncP)blog_p->dev_xmit;
    int enqueue = ENQUEUE_CHK(blog_p, blog_p->tx_devid);

    if (args)
    {
        if (!blog_p->dev_xmit_args)
        {
            fc_error("ERROR: args NULL\n");
            nbuff_free(nbuff_p);
            return;
        }
        fc_fill_args_from_blog(args, blog_p);
        xmit_fn = (HardStartXmitArgsFuncP) blog_p->dev_xmit_args;
    }

    bcm_dev_hold(txdev);
    blog_unlock();

    _fc_dev_xmit(txdev, xmit_fn, nbuff_p,(void *)args, enqueue);

    FC_DEV_PUT(txdev);
}
/*
 *------------------------------------------------------------------------------
 * Function Name: fc_fill_svc_q_info_from_blog
 * Description  : Fill the service queue information from the blog
 *------------------------------------------------------------------------------
 */
void fc_fill_svc_q_info_from_blog(FkBuff_t *fkb_p, Blog_t *blog_p)
{
    fkb_p->svc_q_en = blog_bcmmark_get_sq_en_mark(blog_p);
    fkb_p->svc_q_id = blog_bcmmark_get_sq_id_mark(blog_p);
}

static inline void fc_mc_fill_xmitinfo(Blog_t *blog_p,
                                       FcacheMcastXmitInfo_t *info,
                                       BlogFcArgs_t *args)
{
    if (args)
    {
        /* Copy args field into the list for
           client specific changes if any */
        memcpy(&(info->args), args, sizeof(*args));

        /* Now copy any fields learnt during the flow learning phase
           from blog to args */
        fc_fill_args_from_blog(&(info->args), blog_p);

        info->xmit_fn_args = (HardStartXmitArgsFuncP)blog_p->dev_xmit_args;
    }
    else
    {
        info->xmit_fn_args = NULL;
    }

    info->xmit_fn = (HardStartXmitFuncP)blog_p->dev_xmit;
    info->txdev = BLOG_TX_DEV_P(blog_p);
    info->enqueue = ENQUEUE_CHK(blog_p, blog_p->tx_devid);
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_mc_queue_skb, fc_mc_queue_fkb
 * Description  : save the given cloned multicast skb/fkb and the required info
 *                for transmitting it at a later time into the given 
 *                FcacheMcastXmitInfo_t structure
 *------------------------------------------------------------------------------
 */
void fc_mc_queue_skb(Blog_t *blog_p,
                     struct sk_buff *skb_p,
                     FcacheMcastXmitInfo_t *info,
                     BlogFcArgs_t *args)
{
    if (args && !blog_p->dev_xmit_args)
    {
        fc_error("ERROR: args NULL");
        kfree_skb(skb_p);
        return;
    }

    fc_mc_fill_xmitinfo(blog_p, info, args);

    skb_p->priority = blog_p->priority;
    skb_p->bcm_ext.skb_fc_accel = 1;
    info->nbuff_p = (void*)SKBUFF_2_PNBUFF(skb_p);
    bcm_dev_hold(info->txdev);
}

void fc_mc_queue_fkb(Blog_t *blog_p,
                     FkBuff_t *fkb_p,
                     FcacheMcastXmitInfo_t *info,
                     BlogFcArgs_t *args)
{
    if (args && !blog_p->dev_xmit_args)
    {
        fc_error("ERROR: args NULL");
        fkb_free(fkb_p);
        return;
    }

    fc_mc_fill_xmitinfo(blog_p, info, args);

    fkb_p->priority = blog_p->priority;
    info->nbuff_p = (void*)FKBUFF_2_PNBUFF(fkb_p);
    bcm_dev_hold(info->txdev);
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_mc_queue_free
 * Description  : Free the multicast buffers that were put aside for trasmtting
 *                at a later time in the given FcacheMcastXmitInfo_t list.
 *------------------------------------------------------------------------------
 */
void fc_mc_queue_free(FcacheMcastXmitInfo_t *list, uint16_t mc_cnt)
{
    int mc_idx;

    if (list != NULL)
    {
        for (mc_idx = 0; mc_idx < mc_cnt; mc_idx++)
        {
            nbuff_free(list[mc_idx].nbuff_p);
            bcm_dev_put(list[mc_idx].txdev);
        }
        kfree(list);
    }
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_mc_xmit
 * Description  : Transmit all the cloned multicast packets that was saved in
 *                in the given FcacheMcastXmitInfo_t list.  The content in the
 *                list was previously populated vi fc_mc_queue_skb/fkb.
 *------------------------------------------------------------------------------
 */
void fc_mc_xmit(FcacheMcastXmitInfo_t *list, uint16_t mc_cnt)
{
    int mc_idx;

    blog_unlock();
    for (mc_idx = 0; mc_idx < mc_cnt; mc_idx++)
    {
        FcacheMcastXmitInfo_t *entry_p = &(list[mc_idx]);
        if (entry_p->xmit_fn_args)
        {
            _fc_dev_xmit(entry_p->txdev,
                         (HardStartXmitArgsFuncP)entry_p->xmit_fn_args,
                         entry_p->nbuff_p,
                         (void *)(&(entry_p->args)),
                         entry_p->enqueue);
        }
        else
        {
            _fc_dev_xmit(entry_p->txdev,
                         (HardStartXmitArgsFuncP)entry_p->xmit_fn,
                         entry_p->nbuff_p,
                         NULL,
                         entry_p->enqueue);
        }
        FC_DEV_PUT(entry_p->txdev);
    }
    kfree(list);
}

void fc_queue_skb(Blog_t *blog_p,
                  struct sk_buff *skb_p,
                  FcacheMcastXmitInfo_t *info,
                  BlogFcArgs_t *args)
{
    if (info)
        fc_mc_queue_skb(blog_p, skb_p, info, args);
    else
        fc_dev_xmit(blog_p, (void*)SKBUFF_2_PNBUFF(skb_p), args);
}

void fc_queue_fkb(Blog_t *blog_p,
                  FkBuff_t *fkb_p,
                  FcacheMcastXmitInfo_t *info,
                  BlogFcArgs_t *args)
{
    if (info)
        fc_mc_queue_fkb(blog_p, fkb_p, info, args);
    else
        fc_dev_xmit(blog_p, (void*)FKBUFF_2_PNBUFF(fkb_p), args);
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_get_host_dev_max_ent
 * Description  : returns max number of host device entries
 *------------------------------------------------------------------------------
 */
int fc_get_host_dev_max_ent(void)
{
    return FCACHE_CONFIG_MAX_HOST_DEV_ENTRIES;
}
/*
 *------------------------------------------------------------------------------
 * Function Name: fc_get_host_mac_max_ent
 * Description  : returns max number of host MAC entries
 *------------------------------------------------------------------------------
 */
int fc_get_host_mac_max_ent(void)
{
    return FCACHE_CONFIG_MAX_HOST_MAC_ENTRIES;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_get_num_slices
 * Description  : returns max number of slices
 *------------------------------------------------------------------------------
 */
int fc_get_num_slices(void)
{
    return fcacheDrv_g.num_slices;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_blog_lock/unlock
 * Description  : wrapper for blog_lock and blog_unlock
 *------------------------------------------------------------------------------
 */
void fc_blog_lock(void)
{
    blog_lock();
}
void fc_blog_unlock(void)
{
    blog_unlock();
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_bh_disable/enable
 * Description  : wrapper for local_bh_enable/disable
 *------------------------------------------------------------------------------
 */
void fc_bh_disable(void)
{
    local_bh_disable();
}
void fc_bh_enable(void)
{
    local_bh_enable();
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fc_dev_get_by_index
 * Description  : wrapper for dev_get_by_index
 *------------------------------------------------------------------------------
 */
void *fc_dev_get_by_index(int ifindex)
{
    return dev_get_by_index(&init_net, ifindex);
}

EXPORT_SYMBOL(fcacheDrvFlushAll);

/*
 *------------------------------------------------------------------------------
 * Function Name: fcachedrv_iqos_prio
 * Description  : wrapper for IQOS API call
 *------------------------------------------------------------------------------
 */
#define HOST_VTAG_TPID(vtag)   ((vtag & 0xFFFF0000) >> 16)
#define HOST_VTAG_PBITS(vtag)  ((vtag & 0x0000E000) >> 13)
#define HOST_VTAG_VID(vtag)    (vtag & 0x00000FFF)
uint32_t fcachedrv_iqos_prio(Blog_t *blog_p)
{
#if defined(CONFIG_BCM_PON)
    /* For PON, L2 flows should always be high priority */
    if (blog_p->rx.info.bmap.PLD_L2)
        return BLOG_IQ_PRIO_HIGH;
#endif

    /* Multicast flows should always be high priority */
    if (unlikely(blog_p->rx.multicast))
        return BLOG_IQ_PRIO_HIGH;

#if defined(FCACHE_TC_INGRESS_CONFIG)
    if (blog_p->skb_p)
        return skbuff_bcm_ext_iq_prio_get(blog_p->skb_p) ? BLOG_IQ_PRIO_HIGH : BLOG_IQ_PRIO_LOW;
    else
        return blog_p->iq_prio ? BLOG_IQ_PRIO_HIGH : BLOG_IQ_PRIO_LOW;
#endif

#if !defined(FCACHE_TC_INGRESS_CONFIG) && (defined(CONFIG_BCM_INGQOS) || defined(CONFIG_BCM_INGQOS_MODULE))
    {
        int rc;
        iqos_param_t param;
        uint8_t dscp;

        if (!iqos_enable_g)
            return BLOG_IQ_PRIO_LOW;

        iqos_key_param_start(&param);

        dscp = BLOG_IPTOS2DSCP(blog_p->rx.tuple.tos);
        iqos_key_param_field_set(&param, IQOS_FIELD_DSCP, &dscp, 1);

        if (blog_p->rx.info.bmap.PLD_L2)
        {
            uint16_t eth_type = ntohs(blog_p->eth_type);

            iqos_key_param_field_set(&param, IQOS_FIELD_SRC_MAC,
                                     &blog_p->rx.l2hdr[ETH_ALEN], ETH_ALEN);
            iqos_key_param_field_set(&param, IQOS_FIELD_DST_MAC,
                                     &blog_p->rx.l2hdr, ETH_ALEN);
            iqos_key_param_field_set(&param, IQOS_FIELD_ETHER_TYPE,
                                     &eth_type, 2);

            if ( blog_p->vtag_num )
            {
                uint32_t vtag = ntohl(blog_p->vtag[0]);
                uint16_t vid = HOST_VTAG_VID(vtag);
                uint8_t pbits = HOST_VTAG_PBITS(vtag);
                iqos_key_param_field_set(&param, IQOS_FIELD_OUTER_VID,
                                         &vid, 2);
                iqos_key_param_field_set(&param, IQOS_FIELD_OUTER_PBIT,
                                         &pbits, 1);
                if ( blog_p->vtag_num > 1 )
                {
                    vtag = ntohl(blog_p->vtag[1]);
                    vid = HOST_VTAG_VID(vtag);
                    pbits = HOST_VTAG_PBITS(vtag);
                    iqos_key_param_field_set(&param, IQOS_FIELD_INNER_VID,
                                             &vid, 2);
                    iqos_key_param_field_set(&param, IQOS_FIELD_INNER_PBIT,
                                             &pbits, 1);
                }
            }
        }
        else if (blog_p->rx.info.bmap.PLD_IPv4)
        {
            BlogTuple_t *tuple_p  = &blog_p->rx.tuple;
            uint16_t l3_proto = (blog_p->rx.info.bmap.PPP_1661) ?
                BLOG_PPP_IPV4 : BLOG_ETH_P_IPV4;
            uint16_t src_port = ntohs(tuple_p->port.source);
            uint16_t dst_port = ntohs(tuple_p->port.dest);
            uint32_t src_ip = ntohl(tuple_p->saddr);
            uint32_t dst_ip = ntohl(tuple_p->daddr);

            iqos_key_param_field_set(&param, IQOS_FIELD_L3_PROTO,
                                     &l3_proto, 2);
            iqos_key_param_field_set(&param, IQOS_FIELD_IP_PROTO,
                                     &blog_p->key.protocol, 1);
            iqos_key_param_field_set(&param, IQOS_FIELD_SRC_IP,
                                     &src_ip, 4);
            iqos_key_param_field_set(&param, IQOS_FIELD_DST_IP,
                                     &dst_ip, 4);
            iqos_key_param_field_set(&param, IQOS_FIELD_SRC_PORT,
                                     &src_port, 2);
            iqos_key_param_field_set(&param, IQOS_FIELD_DST_PORT,
                                     &dst_port, 2);
        }
        else if (blog_p->rx.info.bmap.PLD_IPv6)
        {
            int i;
            BlogTupleV6_t *tupleV6_p  = &blog_p->tupleV6;
            uint32_t flowLabel = ntohl(blog_p->tupleV6.word0) & 0x000FFFFF;
            uint16_t l3_proto = (blog_p->rx.info.bmap.PPP_1661) ?
                BLOG_PPP_IPV6 : BLOG_ETH_P_IPV6;
            uint16_t src_port = ntohs(tupleV6_p->port.source);
            uint16_t dst_port = ntohs(tupleV6_p->port.dest);
            uint32_t src_ip[4];
            uint32_t dst_ip[4];

            for (i = 0; i < 4; i++)
            {
                src_ip[i] = ntohl(tupleV6_p->saddr.p32[i]);
                dst_ip[i] = ntohl(tupleV6_p->daddr.p32[i]);
            }

            iqos_key_param_field_set(&param, IQOS_FIELD_L3_PROTO,
                                     &l3_proto, 2);
            iqos_key_param_field_set(&param, IQOS_FIELD_IP_PROTO,
                                     &blog_p->key.protocol, 1);
            iqos_key_param_field_set(&param, IQOS_FIELD_IPV6_FLOW_LABEL,
                                     &flowLabel, 4);
            iqos_key_param_field_set(&param, IQOS_FIELD_SRC_IP,
                                     &src_ip, 16);
            iqos_key_param_field_set(&param, IQOS_FIELD_DST_IP,
                                     &dst_ip, 16);
            iqos_key_param_field_set(&param, IQOS_FIELD_SRC_PORT,
                                     &src_port, 2);
            iqos_key_param_field_set(&param, IQOS_FIELD_DST_PORT,
                                     &dst_port, 2);
        }

        rc = iqos_key_commit_and_get(&param);

        if (rc == 0 && param.action == IQOS_ACTION_PRIO &&
            param.action_value == IQOS_PRIO_HIGH)
            return BLOG_IQ_PRIO_HIGH;
    }
#endif  /* CONFIG_BCM_INGQOS */

    return BLOG_IQ_PRIO_LOW;
}

bool fcachedrv_match_sharedinfo_count(Blog_t *blog_p)
{
    int expected_emit_count = 0;
    int effective_emit_count = 0;

    /* DBG_BASIC (level 0) so this prints regardless of the runtime debug
     * level of this module — the per-file pktDbgLvl starts at 0 and
     * DBG_BASIC always satisfies pktDbgLvl >= 0. */
    dbgl_print( DBG_BASIC,
                "shared_info_p<%px> join_id<%u> ref_count<%d> clone_count<%d>"
                " client_cnt<%d> wlan_intf_cnt<%d>"
                " emit_count<%d> pkt_drop_cnt<%d>\n",
                blog_p->shared_info_p,
                blog_p->join_id,
                atomic_read(&blog_p->shared_info_p->ref_count),
                atomic_read(&blog_p->shared_info_p->clone_count),
                atomic_read(&blog_p->shared_info_p->client_count),
                atomic_read(&blog_p->shared_info_p->wlan_mcast_intf_count),
                atomic_read(&blog_p->shared_info_p->emit_count),
                atomic_read(&blog_p->shared_info_p->pkt_drop_count));

    /* Have we learnt all group clients which have called blog_emit()?
     *
     * expected_emit_count: subtract WLAN interface-level double-counting.
     * When the bridge clones a packet to a WLAN interface, it increments
     * client_count once.  The WLAN driver then calls
     * blog_inc_wlan_mcast_client_count() for each station, which calls
     * blog_inc_client_count() again — one extra per WLAN interface.
     * wlan_mcast_intf_count tracks those bridge-originated WLAN clones.
     *
     * effective_emit_count: emit_count includes all blog_emit() calls,
     * including UNKNOWN_UCAST clients with pkt_drop set.  Subtract
     * pkt_drop_count to get the count of meaningful (flow-learning)
     * emit calls, which must equal expected_emit_count for completion. */
    expected_emit_count = atomic_read(&blog_p->shared_info_p->client_count) -
        atomic_read(&blog_p->shared_info_p->wlan_mcast_intf_count);

    effective_emit_count = atomic_read(&blog_p->shared_info_p->emit_count) -
        atomic_read(&blog_p->shared_info_p->pkt_drop_count);

    if (expected_emit_count == effective_emit_count)
    {
        return true;
    }
    return false;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: fcache_udp/tcp_port_no_accel
 * Description  : check if given tcp/udp src, dest port pair in the not accelerate list
 *------------------------------------------------------------------------------
 */
typedef enum {
    MATCH_NONE,
    MATCH_DEST,
    MATCH_SRC,
    MATCH_BOTH,
    MATCH_EITHER
} FcMatch_t;

typedef struct {
    uint16_t    dst;
    uint16_t    src;
    FcMatch_t   op;
} L4PortMatch_t;

L4PortMatch_t udp_port_array[] = 
    {
        {htons(BLOG_DHCP_SERVER_PORT), 0, MATCH_DEST},
        {htons(BLOG_DHCP_CLIENT_PORT), 0, MATCH_DEST},
        {htons(BLOG_DNS_SERVER_PORT), htons(BLOG_DNS_SERVER_PORT), MATCH_EITHER},
        {0, 0, MATCH_NONE},                                                             /* last NULL entry */
    };

L4PortMatch_t tcp_port_array[] = 
    {
        {htons(BLOG_DNS_SERVER_PORT), htons(BLOG_DNS_SERVER_PORT), MATCH_EITHER},
        {0, 0, MATCH_NONE},                                                             /* last NULL entry */
    };

static int _fcache_l4_port_match(uint16_t dport, uint16_t sport, L4PortMatch_t *entry)
{
    for (; entry->op != MATCH_NONE; entry++)
    {
        switch (entry->op) {
        case MATCH_DEST:    if (dport == entry->dst) return 1; break;
        case MATCH_SRC:     if (sport == entry->src) return 1; break;
        case MATCH_BOTH:    if ((dport == entry->dst) && (sport == entry->src)) return 1; break;
        case MATCH_EITHER:  if ((dport == entry->dst) || (sport == entry->src)) return 1; break;
        default:            break;
        }
    }
    return 0;
}

int fcache_udp_port_no_accel(uint16_t dport, uint16_t sport)
{
    return _fcache_l4_port_match(dport, sport, udp_port_array);
}

int fcache_tcp_port_no_accel(uint16_t dport, uint16_t sport)
{
    return _fcache_l4_port_match(dport, sport, tcp_port_array);
}

int fc_blog_check_fdbid(Blog_t *blog_p)
{
    FcMacType_t macType;

    for (macType = SRC_MAC; macType <= DST_MAC; macType++)
    {
        if ((blog_p->fdbid[macType] != BCM_FDBID_NULL_ID) &&
             !bcm_fdbid_is_fdbid_valid(blog_p->fdbid[macType]))
            return 0;
    }

    return 1;
}

/*
 *------------------------------------------------------------------------------
 * fcache Tx Thread implementation
 */
#if defined(CONFIG_FCACHE_TX_THREAD)

#define FC_TXRING_SIZE    256         // ring size need to be power of 2
#define FC_TXRING_THRES   ((FC_TXRING_SIZE>>2)*2)       // 1/2

#define DEFAULT_IDELAY_LOOP 16

typedef struct {
    void                    *txdev;
    HardStartXmitArgsFuncP  xmit_fn;
    pNBuff_t                nbuff_p;
    BlogFcArgs_t            args;
    union {
       uint32_t             tx_flags;
       struct
       {
            uint32_t has_args:1;
            uint32_t reserved:31;
       }; 
    };
} fc_tx_evt_t;

struct {
    fc_tx_evt_t ring[FC_TXRING_SIZE];
    volatile uint32_t    wr;
    volatile uint32_t    rd;
    atomic_t             cnt;
    struct task_struct *thread;
    int         use_tx_thread;
    int         idle_delay;

    uint32_t dbg_rd_cnt;
    uint32_t dbg_bypass_cnt;
    uint32_t dbg_ring_full_cnt;
    uint32_t dbg_enq_to_wake_cnt;
    uint32_t dbg_enq_thres_wake_cnt;
} fc_tx_g;

#define FC_TXRING_NDX(ndx)      ((ndx) & (FC_TXRING_SIZE-1))
#define IS_FC_TXRING_FULL(cnt)  ((cnt) == (FC_TXRING_SIZE-1))

DEFINE_SPINLOCK(fc_tx_lock);

#define FC_TX_WAKE_THREAD(counter)  { counter++; wake_up_process(fc_tx_g.thread);} // nsec

static void fc_tx_enqueue(void *txdev, HardStartXmitArgsFuncP xmit_fn, pNBuff_t nbuff_p, void *args, int enqueue)
{
    fc_tx_evt_t *evt_p;
    int count;

    if (!fc_tx_g.use_tx_thread || !enqueue)
    {
BYPASS:
        _fc_dev_xmit_real(txdev, xmit_fn, nbuff_p, args, 0);
        FC_TX_DEV_PUT(txdev);
        fc_tx_g.dbg_bypass_cnt++;
        return;
    }

    spin_lock_bh(&fc_tx_lock);
    count = atomic_read(&fc_tx_g.cnt);
    if (unlikely(IS_FC_TXRING_FULL(count)))    // ring full
    {
        int cnt_dn = fc_tx_g.idle_delay;

        FC_TX_WAKE_THREAD(fc_tx_g.dbg_ring_full_cnt)
        do {
            spin_unlock_bh(&fc_tx_lock);
            if (cnt_dn-- == 0) goto BYPASS;    // wait long enough, bypass
            udelay(10); // can't yield() scheduling while atomic, so busy wait
            spin_lock_bh(&fc_tx_lock);
            count = atomic_read(&fc_tx_g.cnt);
        } while (IS_FC_TXRING_FULL(count));
    }
    evt_p = &(fc_tx_g.ring[FC_TXRING_NDX(fc_tx_g.wr)]);
    evt_p->txdev = txdev;
    evt_p->xmit_fn = xmit_fn;
    evt_p->nbuff_p = nbuff_p;
    if (args) {
        evt_p->args = *((BlogFcArgs_t *)args);
        evt_p->has_args = 1;
    } else
        evt_p->has_args = 0;
    smp_wmb();
    fc_tx_g.wr++; 
    smp_wmb();
    count = atomic_inc_return(&fc_tx_g.cnt);
    spin_unlock_bh(&fc_tx_lock);

    if (fc_tx_g.thread->__state != TASK_RUNNING) {
        if (count & 1)
            FC_TX_WAKE_THREAD(fc_tx_g.dbg_enq_to_wake_cnt)
        else if (count >= FC_TXRING_THRES)
            FC_TX_WAKE_THREAD(fc_tx_g.dbg_enq_thres_wake_cnt)
    }
}


static int fc_tx_func(void *thread_data)
{
    while (!kthread_should_stop()) {
        if (atomic_read(&fc_tx_g.cnt)) {
PROC_PKT:
            do {
                fc_tx_evt_t *evt_p;

                evt_p = &(fc_tx_g.ring[FC_TXRING_NDX(fc_tx_g.rd)]);
                _fc_dev_xmit_real(evt_p->txdev, evt_p->xmit_fn, evt_p->nbuff_p, 
                        (void *)(evt_p->has_args ? &evt_p->args : NULL), 0);
                FC_TX_DEV_PUT(evt_p->txdev);

                fc_tx_g.rd++;
                smp_wmb();
            } while (atomic_dec_return(&fc_tx_g.cnt)); 
        }
        // idle delay X times yield and check ring again, with proper X can aggregate pkts per wake_up
        if (fc_tx_g.idle_delay) {
            int loop = fc_tx_g.idle_delay;
            for (;loop;loop--) {
                yield();
                if (atomic_read(&fc_tx_g.cnt))
                    goto PROC_PKT;
            }
        }
        set_current_state(TASK_INTERRUPTIBLE);
        schedule();
    }
    return 0;
}

static int fc_tx_thread_create(void)
{
    struct task_struct *tsk;

    tsk = kthread_create(fc_tx_func, NULL, "fc_tx");
    if (IS_ERR(tsk)) 
    {
        printk("fc_tx creation failed\n");
        return FCACHE_ERROR;
    }

    fc_tx_g.use_tx_thread = 1;
    fc_tx_g.idle_delay = DEFAULT_IDELAY_LOOP;
    fc_tx_g.wr = fc_tx_g.rd = 0;
    atomic_set(&fc_tx_g.cnt, 0);
    fc_tx_g.thread = tsk;

    wake_up_process(fc_tx_g.thread);
    printk("fc_tx created successfully\n");
    
    return FCACHE_SUCCESS;
}

static void fc_tx_thread_destroy(void)
{
    kthread_stop(fc_tx_g.thread);
}

static inline void fc_tx_thread_use_set(int enable)
{
    fc_tx_g.use_tx_thread = enable;
}

static inline int fc_tx_thread_use_get(void)
{
    return fc_tx_g.use_tx_thread;
}

static inline void fc_tx_thread_idelay_set(int delay)
{
    fc_tx_g.idle_delay = delay;
}

static inline int fc_tx_thread_idelay_get(void)
{
    return fc_tx_g.idle_delay;
}

// cat /proc/fcache/misc/fc_tx
#define RD_PKTS_PER_WAKE(x)     (fc_tx_g.rd-fc_tx_g.dbg_rd_cnt)/(x)
static int fc_tx_proc_info_show(struct seq_file *sf, void *v)
{
    bcm_seq_printf(sf, "info:  wrCnt=%u rdCnt=%u ringSz=%d filled=%d idelay=%d\n", 
                fc_tx_g.wr, fc_tx_g.rd, FC_TXRING_SIZE, atomic_read(&fc_tx_g.cnt), fc_tx_g.idle_delay);
    bcm_seq_printf(sf, "debug: full=%u bypass=%u enqToWake=%u(%u) enqThresWake(>=%d)=%u(%u)\n",
                fc_tx_g.dbg_ring_full_cnt,
                fc_tx_g. dbg_bypass_cnt,
                fc_tx_g.dbg_enq_to_wake_cnt, RD_PKTS_PER_WAKE(fc_tx_g.dbg_enq_to_wake_cnt),
                FC_TXRING_THRES, fc_tx_g.dbg_enq_thres_wake_cnt,  RD_PKTS_PER_WAKE(fc_tx_g.dbg_enq_thres_wake_cnt));
    return 0;
}

// clear on read
static int fc_tx_proc_info_show_cor(struct seq_file *sf, void *v)
{
    fc_tx_proc_info_show(sf, v);

    fc_tx_g.dbg_bypass_cnt=0;
    fc_tx_g.dbg_ring_full_cnt=0;
    fc_tx_g.dbg_enq_to_wake_cnt=0;
    fc_tx_g.dbg_enq_thres_wake_cnt=0;
    fc_tx_g.dbg_rd_cnt = fc_tx_g.rd;
    return 0;
}

#endif  /* CONFIG_FCACHE_TX_THREAD */

module_init(pktflow_construct);
module_exit(pktflow_destruct);

MODULE_DESCRIPTION(PKTFLOW_MODNAME);
MODULE_VERSION(PKTFLOW_VERSION);

MODULE_LICENSE("Proprietary");
