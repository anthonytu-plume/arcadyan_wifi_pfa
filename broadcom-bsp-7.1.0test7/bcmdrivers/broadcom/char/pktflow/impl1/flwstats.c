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
 *****************************************************************************
 * File Name  : flwstats.c
 *
 * Description: This file contains the Flow Cache Stats related functions.
 *****************************************************************************
 */

/*----- Includes -----*/

#include <linux/kthread.h>
#include <linux/vmalloc.h>
#include <linux/bcm_realtime.h>
#include "flwstats.h"
#include "fcache.h"
#include <linux/jiffies.h>
#include <linux/bitmap.h>

/*----- Defines -----*/

int nfFlwStatsUpdateSlowStats(void *ctxt);
int getFlwStatsFnStub(uint32_t param1, unsigned long param2, unsigned long param3);
int getFlwBlogFnStub(uint32_t param1, unsigned long param2, unsigned long param3);
int flwStatsPushCallbk(uint32_t flwIdx, unsigned long ublog_p, unsigned long stats_p, unsigned long nReset);
int flwStatsInit(void);
int flwStatsGetQueryNum(void);
int flwStatsDumpToStruct(FlwStatsDumpInfo_t *flwStDumpInfo_p, FlwStatsDumpEntryInfo_t *flwStDumpEntry_p);
int flwStatsGetPollParams(FlwStatsPollParams_t *pollParams);
int flwStatsSetPollParams(FlwStatsPollParams_t *pollParams);
int nfFlwStatsGetQueryNum(void);
int nfFlwStatsDumpToStruct(NfFlwStatsDumpInfo_t *flwStDumpInfo_p, NfFlwStatsDumpEntryInfo_t *flwStDumpEntry_p);

#if !defined(FLWSTAT_NONE)
static spinlock_t flwstats_lock;

#define FLW_STATS_NODE_IN_USE  0x1
#define FLW_STATS_NODE_ACTIVE  0x2

#define FLW_STATS_END_IDX	MAX_FLW_STATS_QUERIES

#if defined(FLWSTAT_LEGACY)
typedef struct {
    FlwStatsQueryTuple_t  queryTuple;
    FlwStats_t            flwSt;
    uint8_t               nodeFlag;
    uint16_t              prevIdx;
    uint16_t              nextIdx;
    uint32_t              size;
    FlwStats_t           *flwSts;
}FlwStatsNode_t;

static FlwStatsNode_t  flwStTbl[MAX_FLW_STATS_QUERIES];
#endif // FLWSTAT_LEGACY

#if defined(FLWSTAT_FSMARK)

#include <linux/netfilter/xt_FSMARK.h>
#include <linux/bcm_log.h>

typedef struct {
    FlwStats_t            flwSt;
    FlwStats_t            flwStSlow;
    uint8_t               nodeFlag;
}NfFlwStatsNode_t;

#if defined(FLWSTAT_LEGACY)
#define HAS_NO_QUERY()          (flwTblHeadIdx == FLW_STATS_END_IDX && flowSt_g.nfFlwStActiveCnt <= 0) 
#else
#define HAS_NO_QUERY()          ( flowSt_g.nfFlwStActiveCnt <= 0) 
#endif
#define NF_FLWSTAT_TBL_INIT()   bcmFun_reg(BCM_FUN_ID_FLOW_STAT_NF_UPDATE_SLOW ,nfFlwStatsUpdateSlowStats)

int flwStatsAddCallbk(uint32_t flwIdx, unsigned long uskb_p, unsigned long ublog_p);

#else   //!BCM_NF_FSMARK

#define HAS_NO_QUERY()          (flwTblHeadIdx == FLW_STATS_END_IDX) 
#define NF_FLWSTAT_TBL_INIT()

#define flwStatsAddCallbk NULL

#endif //!BCM_NF_FSMARK

#define DBG_PRINT(fmt, ...)
//#define DBG_PRINT(fmt, ...) printk(KERN_ERR "%s:L%d "fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)

#if defined(FLWSTAT_LEGACY)
/* Head index for used node linked list*/
static uint16_t flwTblHeadIdx=FLW_STATS_END_IDX;

/* Head index for free node linked list*/
static uint16_t flwTblFreeHeadIdx=FLW_STATS_END_IDX;	

inline void FREE_LIST_PUSH(uint16_t node)
{
    // return node to the head end of the free list
    if (flwTblFreeHeadIdx != FLW_STATS_END_IDX)
        flwStTbl[flwTblFreeHeadIdx].prevIdx = node;
    flwStTbl[node].nextIdx = flwTblFreeHeadIdx;
    flwStTbl[node].prevIdx = FLW_STATS_END_IDX;
    flwTblFreeHeadIdx = node;
}

inline uint16_t FREE_LIST_POP(void)
{
    // assumption free list is not empty
    uint16_t newIdx = flwTblFreeHeadIdx;
    flwTblFreeHeadIdx = flwStTbl[flwTblFreeHeadIdx].nextIdx;
    if (flwTblFreeHeadIdx != FLW_STATS_END_IDX)
        flwStTbl[flwTblFreeHeadIdx].prevIdx = FLW_STATS_END_IDX;
    return newIdx;
}
#endif

/* Array to hold previous iteration flw stats so that
   Delta Stats can be calculated*/
typedef struct {
    BlogFcStats_t   prevBlogStats;
#if defined(FLWSTAT_LEGACY)
    unsigned long   queryMap[BITS_TO_LONGS(MAX_FLW_STATS_QUERIES)];
    unsigned long   queryMap_chk[BITS_TO_LONGS(MAX_FLW_STATS_QUERIES)];
#endif
#if defined(FLWSTAT_FSMARK)
    fsmark_conds_t  nf_matches;
#endif
    struct {
        __u32       all_idx_txtos : 8;    // for FLWSTATS_QUERYMASK_ALL storing matched idx
        __u32       all_idx_rxtos : 8;    // for FLWSTATS_QUERYMASK_ALL storing matched idx
        __u32       all_idx_txdscp: 6;    // for FLWSTATS_QUERYMASK_ALL storing matched idx
        __u32       all_idx_rxdscp: 6;    // for FLWSTATS_QUERYMASK_ALL storing matched idx
        __u32       hasQuery      : 1;
        __u32       nf_hasQuery   : 1;
        __u32       mcast_master  : 1;
        __u32       reserved      : 1;
    };
}FlowStInfo_t;

static struct {
#if defined(FLWSTAT_LEGACY)
    unsigned long queryMap_active[BITS_TO_LONGS(MAX_FLW_STATS_QUERIES)];
    int ruleAddedChk;
#endif

    int flowStInfoSz;
    struct kmem_cache *perFlowStCache;
    FlowStInfo_t **perFlowStInfoArray;
    int perFlowNodeCnt;
    
#if defined(FLWSTAT_FSMARK)
    struct kmem_cache *nfFlwStCache;
    NfFlwStatsNode_t **nfFlwStArray;
    int nfFlwStActiveCnt;
#endif
} flowSt_g;

/* Stub to initialize the fc_getStats pointer */
int getFlwStatsFnStub(uint32_t param1, 
                      unsigned long param2, 
                      unsigned long param3)
{
    return -1;
}
int getFlwBlogFnStub(uint32_t param1, 
                      unsigned long param2, 
                      unsigned long param3)
{
    return -1;
}

HOOK3PARM getFlwStatsFn = (HOOK3PARM) getFlwStatsFnStub;
HOOK3PARM getFlwBlogFn  = (HOOK3PARM) getFlwBlogFnStub;

#define FLWSTATS_LOCK()     spin_lock_bh(&flwstats_lock)
#define FLWSTATS_UNLOCK()   spin_unlock_bh(&flwstats_lock)

extern int  fcache_max_ent(void);

#define USER_TASKSET_CMD  "/usr/bin/chrt"

/* Default priority is 0 for all low priority tasks. Exercise 
 * caution while changing this value as it can impact throughput
 */
#define BCM_FLWSTATS_RT_THREAD_PRIO 0 

#define BCM_FLWSTATS_DEFAULT_POLL_INTERVAL_IN_MSEC 1000
#define BCM_FLWSTATS_DEFAULT_GRANULARITY 30

static int flwPollInterval = BCM_FLWSTATS_DEFAULT_POLL_INTERVAL_IN_MSEC;

/* (fcache_max_ent/flwPollGranularity) flows will be checked on every poll */
static int flwPollGranularity = BCM_FLWSTATS_DEFAULT_GRANULARITY;

static inline int
call_usermodehelper_chrt(int pid, 
                         int threadprio)
{
    int rc;
    char pidbuf[16]={0};
    char priobuf[16]={0};
    char *argv[] = { USER_TASKSET_CMD, "-p", priobuf, pidbuf, NULL };
    char *envp[] = { NULL };
    sprintf(pidbuf, "%d", pid);
    sprintf(priobuf, "%d", threadprio);
    rc = call_usermodehelper(USER_TASKSET_CMD, argv, envp, UMH_WAIT_PROC);
    return rc;
}

static inline FlowStInfo_t *getPerFlowInfo(int flwIdx)
{
    return flowSt_g.perFlowStInfoArray[flwIdx];
}
static inline BlogFcStats_t *getPrevBlogStats(int flwIdx)
{
    FlowStInfo_t *info = getPerFlowInfo(flwIdx);
    return ((info)? &(info->prevBlogStats) : NULL);
}
static inline FlowStInfo_t *addPerFlowInfo(int flwIdx)
{
    FlowStInfo_t *info;
    if ((info = kmem_cache_zalloc(flowSt_g.perFlowStCache, GFP_ATOMIC)) == NULL)
    {
        printk("ERROR %s Low memory.\n", __FUNCTION__);
        return NULL;
    }
    flowSt_g.perFlowStInfoArray[flwIdx] = info;
    flowSt_g.perFlowNodeCnt++;
    return info;
}
static inline void delPerFlowInfo(int flwIdx)
{
    FlowStInfo_t *info = getPerFlowInfo(flwIdx);
    if (info)
    {
        flowSt_g.perFlowStInfoArray[flwIdx] = NULL;
        kmem_cache_free(flowSt_g.perFlowStCache, info);
        flowSt_g.perFlowNodeCnt--;
    }
}
static inline int initPerFlowInfoHead(void)
{
    flowSt_g.flowStInfoSz = fcache_max_ent() * sizeof(void *);
    if( (flowSt_g.perFlowStInfoArray = vmalloc(flowSt_g.flowStInfoSz)) == NULL )
    {
        printk("ERROR %s Low memory: can't allocate perFlow pointer array\n", __FUNCTION__);
        return -ENOMEM;
    }

    /* Initialize the flowStInfo array*/
    memset(flowSt_g.perFlowStInfoArray, 0, flowSt_g.flowStInfoSz);

    flowSt_g.perFlowStCache = kmem_cache_create("perflow_flwstat", sizeof(FlowStInfo_t), 0 /*align*/, 0 /*flag*/, NULL /*ctor*/);
    if (flowSt_g.perFlowStCache == NULL)
    {
        vfree(flowSt_g.perFlowStInfoArray);
        flowSt_g.perFlowStInfoArray = NULL;
        printk("ERROR %s Low memory: can't allocate perFlow struct cache\n", __FUNCTION__);
        return -ENOMEM;
    }
    return 0;
}
static inline void delPerFlowInfoHead(void)
{
    vfree(flowSt_g.perFlowStInfoArray);
    flowSt_g.perFlowStInfoArray = NULL;
    
    kmem_cache_destroy(flowSt_g.perFlowStCache);
    flowSt_g.perFlowStCache = NULL;
}

#if defined(FLWSTAT_FSMARK)

static inline NfFlwStatsNode_t *getNfFlwStNode(int query)
{
    return flowSt_g.nfFlwStArray[query];
}
static inline NfFlwStatsNode_t *addNfFlwStNode(int query)
{
    NfFlwStatsNode_t *node;
    if ((node = kmem_cache_zalloc(flowSt_g.nfFlwStCache, GFP_ATOMIC)) == NULL)
    {
        printk("ERROR %s Low memory.\n", __FUNCTION__);
        return NULL;
    }
    flowSt_g.nfFlwStArray[query] = node;
    return node;
}
static inline void delNfFlwStNode(int query)
{
    NfFlwStatsNode_t *node = getNfFlwStNode(query);
    if (node)
    {
        flowSt_g.nfFlwStArray[query] = NULL;
        kmem_cache_free(flowSt_g.nfFlwStCache, node);
    }
}
static inline int initNfFlwStHead(void)
{
    int alloc_size = sizeof(void*)*MAX_NF_FSMARK_QUERIES;
    if ( (flowSt_g.nfFlwStArray = vmalloc(alloc_size)) == NULL )
    {
        printk("ERROR %s Low memory: can't allocate nfFlwSt pointer array\n", __FUNCTION__);
        return -ENOMEM;
    }

    memset(flowSt_g.nfFlwStArray, 0, alloc_size);
    
    flowSt_g.nfFlwStCache = kmem_cache_create("nf_flwstat", sizeof(NfFlwStatsNode_t), 0 /*align*/, 0 /*flag*/, NULL /*ctor*/);
    if (flowSt_g.nfFlwStCache == NULL)
    {
        vfree(flowSt_g.nfFlwStArray);
        flowSt_g.nfFlwStArray = NULL;
        printk("ERROR %s Low memory: can't allocate nfFlwSt struct cache\n", __FUNCTION__);
        return -ENOMEM;
    }
    return 0;
}
static inline void delNfFlwStHead(void)
{
    vfree(flowSt_g.nfFlwStArray);
    flowSt_g.nfFlwStArray = NULL;
    
    kmem_cache_destroy(flowSt_g.nfFlwStCache);
    flowSt_g.nfFlwStCache = NULL;
}
#else
#define initNfFlwStHead()   0
#define delNfFlwStHead()
#endif // !defined(FLWSTAT_FSMARK)

#define GET_DELTA_CNT(cntr) do {                                                \
    if (flwStFc_p->cntr != flowStInfo_p->cntr) {                                \
        diff++;                                                                 \
        deltaSt_p->cntr = flwStFc_p->cntr - flowStInfo_p->cntr;                \
    }                                                                           \
} while (0)

static int getDeltaFlwStats(uint32_t flwIdx, 
                            BlogFcStats_t *flwStFc_p, 
                            FlwStats_t *deltaSt_p)
{
    int diff = 0;
    BlogFcStats_t *flowStInfo_p = getPrevBlogStats(flwIdx);

    /* Initialize Delta */
    deltaSt_p->rx_packets       = 0;
    deltaSt_p->rx_mcast_packets = 0;
    deltaSt_p->rx_bytes         = 0;
    deltaSt_p->rx_mcast_bytes   = 0;
    deltaSt_p->rx_rtp_packets_lost = 0;

    if (!flowStInfo_p)
        return 0;
    /* Note that if the last poll was too long ago or there has been heavy 
     * traffic since the last poll, the stats can roll over multiple times 
     * and the delta cannot be calculated. 
     */
    GET_DELTA_CNT(rx_packets);
    GET_DELTA_CNT(rx_mcast_packets);
    GET_DELTA_CNT(rx_bytes);
    GET_DELTA_CNT(rx_mcast_bytes);

    /* CAUTION: Cannot take care of roll over scenario. 
     * RTP packets lost counter can have negative value due to duplicates
     * (refer to RFC 3550 section 6.4.1)
     */
    deltaSt_p->rx_rtp_packets_lost = flwStFc_p->rx_rtp_packets_lost - 
                            flowStInfo_p->rx_rtp_packets_lost;
    if (deltaSt_p->rx_rtp_packets_lost)
        diff++;

    /* Update the previous iteration flow stats entry as the Delta 
     * has been calculated
     */
    if (diff) {
        flowStInfo_p->rx_packets       = flwStFc_p->rx_packets;
        flowStInfo_p->rx_mcast_packets = flwStFc_p->rx_mcast_packets;
        flowStInfo_p->rx_bytes         = flwStFc_p->rx_bytes;
        flowStInfo_p->rx_mcast_bytes   = flwStFc_p->rx_mcast_bytes;
        flowStInfo_p->rx_rtp_packets_lost = flwStFc_p->rx_rtp_packets_lost;
    }
    flowStInfo_p->pollTS_ms  = flwStFc_p->pollTS_ms;

    return diff;
}

#if defined(FLWSTAT_LEGACY)
static inline bool matchMACAddr(uint8_t *macAddr1, 
                                uint8_t *macAddr2)
{
    int i = 0;
    for (i=0; i < ETH_ALEN; i++)
    {
        if (macAddr1[i] != macAddr2[i])
        {
            return false;
        }
    }
    return true;
}

static inline bool matchV6Addr(uint32_t *V6Addr1, 
                               uint32_t *V6Addr2)
{
    int i = 0;
    for (i=0; i < 4; i++)
    {
        if (V6Addr1[i] != V6Addr2[i])
        {
            return false;
        }
    }
    return true;
}

static inline bool matchPHY(uint8_t *phy1, uint8_t dir, 
                            Blog_t    *blog_p)
{
    uint8_t i;
    uint8_t *devName=NULL;
    blog_virt_dev_info_t *virt_dev_info = NULL;

    if (dir == DIR_RX)
        devName = BLOG_RX_DEV_NAME(blog_p);
    else
        devName = BLOG_TX_DEV_NAME(blog_p);

    if (devName && strcasecmp(phy1, devName) == 0 )
        return true;

    //check for virtual devices match in blog
    for (i=0;i<MAX_VIRT_DEV;i++)
    {
        virt_dev_info = &blog_p->virt_dev_info[i];
        if (!bcm_is_devid_valid(virt_dev_info->devid))
            break;

        if ( virt_dev_info->flags.dir == dir &&
             BLOG_VIRT_INFO_DEV_NAME(virt_dev_info) &&
             strcasecmp(phy1, BLOG_VIRT_INFO_DEV_NAME(virt_dev_info)) == 0 )
            return true;
    }

    return false;
}

static inline bool is_valid_mcastflw_forquery(Blog_t *blog_p, uint8_t dir)
{
   /* 
    * This check is only for multicast flows and for unicast just return true.
    * - If any RX side param in the query then reject client flows.
    * - If any TX side param in the query then reject master flow.
    */
   if (blog_p->rx.multicast)
   {
       if ((dir == DIR_RX) && (blog_p->client_id != BLOG_MCAST_MASTER_CLIENT_ID))
           return false;
       else if((dir == DIR_TX) && (blog_p->client_id == BLOG_MCAST_MASTER_CLIENT_ID))
           return false;
   }
   return true;
}

static inline bool is_vlantpid(uint16_t tpid)
{
    return ((tpid == BLOG_ETH_P_8021Q) ||
            (tpid == BLOG_ETH_P_8021AD) ||
            (tpid == BLOG_ETH_QINQ1) ||
            (tpid == BLOG_ETH_QINQ2));
}

#define FLWSTATS_TPID_MASK   0xFFFF0000
#define FLWSTATS_TPID_SHIFT  16
#define FLWSTATS_VLAN_MASK   0xFFF
#define FLWSTATS_PBITS_MASK  0xE000
#define FLWSTATS_PBITS_SHIFT 13
#define FLWSTATS_PBITS_INVALID   0xFF
#define FLWSTATS_VLAN_INVALID    0xFFF
static inline void extractPbitsVlanFromBlog(Blog_t *blog_p, uint8_t *pbits, uint16_t *vlanid, uint32_t querymask)
{
    uint8_t *vlan_offset = blog_p->tx.l2hdr + 2 * ETH_ALEN;
    int i = 0;
    uint32_t *tpid_vlan;
    uint16_t tpid;
    bool dir_rx = 1;
    bool is_outer = 1;
    int tag_num = 0;
    uint8_t vlan_count = 0;

    if (!(querymask & 
          (FLWSTATS_QUERYMASK_TXOUTPBITS | FLWSTATS_QUERYMASK_TXOUTVID |
           FLWSTATS_QUERYMASK_TXINPBITS | FLWSTATS_QUERYMASK_TXINVID |
           FLWSTATS_QUERYMASK_RXINPBITS | FLWSTATS_QUERYMASK_RXINVID |
           FLWSTATS_QUERYMASK_RXOUTPBITS | FLWSTATS_QUERYMASK_RXOUTVID)))
    {
        return;
    }

    if (querymask & 
        (FLWSTATS_QUERYMASK_TXINPBITS | FLWSTATS_QUERYMASK_TXINVID |
         FLWSTATS_QUERYMASK_TXOUTPBITS | FLWSTATS_QUERYMASK_TXOUTVID))
    {
        dir_rx = 0;
    }

    if (querymask & 
        (FLWSTATS_QUERYMASK_TXINPBITS | FLWSTATS_QUERYMASK_TXINVID |
         FLWSTATS_QUERYMASK_RXINPBITS | FLWSTATS_QUERYMASK_RXINVID))
    {
        is_outer = 0;
        tag_num = 1;
    }

    if (dir_rx)
    {
        if ((is_outer && blog_p->vtag_num == 0) || /* outer and no tags*/
            (!is_outer && blog_p->vtag_num < 2)) /* inner and only 1 tag or no tags*/
        {
            /* Not enough tags */
            return;
        }
    }

    if (dir_rx)
    {
        vlan_offset = blog_p->rx.l2hdr + 2 * ETH_ALEN;
        vlan_count = blog_p->rx.count;
    }
    else
    {
        vlan_offset = blog_p->tx.l2hdr + 2 * ETH_ALEN;
        vlan_count = blog_p->tx.count;
    }

    for (i = 0; i < vlan_count; i++)
    {
        tpid_vlan = (uint32_t *)vlan_offset;
        tpid = ((ntohl(*tpid_vlan)) & FLWSTATS_TPID_MASK) >> FLWSTATS_TPID_SHIFT;
        if (is_vlantpid(tpid))
        {
            if (tag_num == 0)
            {
                *vlanid = (ntohl(*tpid_vlan) & FLWSTATS_VLAN_MASK);
                *pbits  = ((ntohl(*tpid_vlan) & FLWSTATS_PBITS_MASK) >> FLWSTATS_PBITS_SHIFT);
                break;
            }
            tag_num--;
        }
        vlan_offset += 4;
    }
}

static bool matchQueryAgainstFlow(FlwStatsNode_t *queryNode_p, 
                                  Blog_t *blog_p, FlowStInfo_t *info)
{
    FlwStatsQueryTuple_t *queryTuple = &(queryNode_p->queryTuple);
    uint8_t pbits = FLWSTATS_PBITS_INVALID;
    uint16_t vlanid = FLWSTATS_VLAN_INVALID;

    if (!queryTuple->mask && !queryTuple->mask2)
    {
        return false;
    }

    extractPbitsVlanFromBlog(blog_p, &pbits, &vlanid, queryTuple->mask);

    if (   ((queryTuple->mask & FLWSTATS_QUERYMASK_SRCIPVER) &&
            ((RX_IPV4(blog_p) && queryTuple->srcipver != FLWSTATS_IPVER_V4)
            || (RX_IPV6(blog_p) && queryTuple->srcipver != FLWSTATS_IPVER_V6) 
            || (!is_valid_mcastflw_forquery(blog_p, DIR_RX))) )
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_DSTIPVER) &&
            ((TX_IPV4(blog_p) && queryTuple->dstipver != FLWSTATS_IPVER_V4)
            || (TX_IPV6(blog_p) && queryTuple->dstipver != FLWSTATS_IPVER_V6) 
            || (!is_valid_mcastflw_forquery(blog_p, DIR_TX))) )
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_V4SRC) && 
            (!RX_IPV4(blog_p) ||
             (RX_IPV4(blog_p) &&
              queryTuple->v4srcaddr != blog_p->rx.tuple.saddr) ||
             (!is_valid_mcastflw_forquery(blog_p, DIR_RX))))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_V4RXDST) && 
            (!RX_IPV4(blog_p) ||
             (RX_IPV4(blog_p) &&
              queryTuple->v4rxdstaddr != blog_p->rx.tuple.daddr) ||
             (!is_valid_mcastflw_forquery(blog_p, DIR_RX))))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_V4DST) && 
            (!TX_IPV4(blog_p) ||
             (TX_IPV4(blog_p) &&
              queryTuple->v4dstaddr != blog_p->tx.tuple.daddr) ||
             (!is_valid_mcastflw_forquery(blog_p, DIR_TX))))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_V6SRC) && 
            (!RX_IPV6(blog_p) ||
             (RX_IPV6(blog_p) &&
              !(matchV6Addr(queryTuple->v6srcaddr, blog_p->tupleV6.saddr.p32))) ||
             (!is_valid_mcastflw_forquery(blog_p, DIR_RX))))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_V6DST) && 
            (!TX_IPV6(blog_p) ||
             (TX_IPV6(blog_p) &&
              !(matchV6Addr(queryTuple->v6dstaddr, blog_p->tupleV6.daddr.p32))) ||
             (!is_valid_mcastflw_forquery(blog_p, DIR_TX))))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_TXDSCP) &&
            (!(queryTuple->mask & FLWSTATS_QUERYMASK_ALL)  && queryTuple->tos != (blog_p->tx.tuple.tos>>FLWSTATS_TOS_DSCP_RSHIFT)))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_RXDSCP) &&
            (!(queryTuple->mask & FLWSTATS_QUERYMASK_ALL)  && queryTuple->tos != (blog_p->rx.tuple.tos>>FLWSTATS_TOS_DSCP_RSHIFT)))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_TXTOS) &&
            (!(queryTuple->mask & FLWSTATS_QUERYMASK_ALL) && queryTuple->tos != blog_p->tx.tuple.tos))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_RXTOS) &&
            (!(queryTuple->mask & FLWSTATS_QUERYMASK_ALL) && queryTuple->tos != blog_p->rx.tuple.tos))
           /* Src Port and dst port are not populated by fcache for all 
            * multicast flows. Hence it is not reliable to filter by layer 4 
            * src or dst port for multicast flows. flwstats users are 
            * recommended to filter by Multicast Group address.
            */
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_L4SRCPRT) &&   
             ((RX_IPV4(blog_p) && 
               queryTuple->l4srcport != blog_p->rx.tuple.port.source) || 
              (RX_IPV6(blog_p) &&
               queryTuple->l4srcport != blog_p->tupleV6.port.source) ||
              (!is_valid_mcastflw_forquery(blog_p, DIR_RX))))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_L4DSTPRT) && 
            ((TX_IPV4(blog_p) && 
              queryTuple->l4dstport != blog_p->tx.tuple.port.dest) ||
             (TX_IPV6(blog_p) &&
              queryTuple->l4dstport != blog_p->tupleV6.port.dest) ||
             (!is_valid_mcastflw_forquery(blog_p, DIR_TX))))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_IPPROTO)  &&
            (queryTuple->ipproto   != blog_p->key.protocol ||
             !is_valid_mcastflw_forquery(blog_p, DIR_RX)))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_RXINVID)    && 
             (queryTuple->rxinnervid != vlanid || 
             (!is_valid_mcastflw_forquery(blog_p, DIR_RX))))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_RXINPBITS)  &&
            (queryTuple->rxinnerpbits != pbits ||
             (!is_valid_mcastflw_forquery(blog_p, DIR_RX))))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_RXOUTVID)   && 
            (queryTuple->rxoutervid != vlanid ||
             (!is_valid_mcastflw_forquery(blog_p, DIR_RX))))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_RXOUTPBITS)  &&
            (queryTuple->rxouterpbits != pbits ||
             (!is_valid_mcastflw_forquery(blog_p, DIR_RX))))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_TXINVID)    && 
             (queryTuple->txinnervid != vlanid ||
             (!is_valid_mcastflw_forquery(blog_p, DIR_TX))))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_TXINPBITS)  &&
            (queryTuple->txinnerpbits != pbits ||
             (!is_valid_mcastflw_forquery(blog_p, DIR_TX))))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_TXOUTVID)   && 
             (queryTuple->txoutervid != vlanid ||
             (!is_valid_mcastflw_forquery(blog_p, DIR_TX))))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_TXOUTPBITS)  &&
            (queryTuple->txouterpbits != pbits ||
             (!is_valid_mcastflw_forquery(blog_p, DIR_TX))))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_RXCHANNEL)  &&
            (queryTuple->rxchannel != blog_p->rx.info.channel ||
             (!is_valid_mcastflw_forquery(blog_p, DIR_RX))))
        || ((queryTuple->mask2 & FLWSTATS_QUERYMASK_TXCHANNEL)  &&
            (queryTuple->txchannel != blog_p->tx.info.channel ||
             (!is_valid_mcastflw_forquery(blog_p, DIR_TX)))) 
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_MACSRC) && 
            (!(matchMACAddr(queryTuple->macSA, 
                           &blog_p->rx.l2hdr[ETH_ALEN])) ||
             !is_valid_mcastflw_forquery(blog_p, DIR_RX)))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_MACDST) && 
            (!(matchMACAddr(queryTuple->macDA, 
                           blog_p->tx.l2hdr)) ||
             !is_valid_mcastflw_forquery(blog_p, DIR_TX)))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_SRCPHY) && 
            (!(matchPHY(queryTuple->srcphy, DIR_RX,
                       blog_p)) ||
             !is_valid_mcastflw_forquery(blog_p, DIR_RX)))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_DSTPHY) && 
            (!(matchPHY(queryTuple->dstphy, DIR_TX,
                       blog_p)) ||
             !is_valid_mcastflw_forquery(blog_p, DIR_TX)))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_INRXMACSRC) && 
            (!(matchMACAddr(queryTuple->inRxMacSA, &blog_p->grerx.l2hdr[ETH_ALEN])) ||
             !is_valid_mcastflw_forquery(blog_p, DIR_RX)))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_INRXMACDST) && 
            (!(matchMACAddr(queryTuple->inRxMacDA, blog_p->grerx.l2hdr)) ||
             !is_valid_mcastflw_forquery(blog_p, DIR_RX)))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_INTXMACSRC) && 
            (!(matchMACAddr(queryTuple->inTxMacSA, &blog_p->gretx.l2hdr[ETH_ALEN])) ||
             !is_valid_mcastflw_forquery(blog_p, DIR_TX)))
        || ((queryTuple->mask & FLWSTATS_QUERYMASK_INTXMACDST) && 
            (!(matchMACAddr(queryTuple->inTxMacDA, blog_p->gretx.l2hdr)) ||
             !is_valid_mcastflw_forquery(blog_p, DIR_TX)))
       )
    {
        return false;
    }

    if (queryTuple->mask & FLWSTATS_QUERYMASK_ALL)
    {
        if (queryTuple->mask & FLWSTATS_QUERYMASK_TXDSCP)
            info->all_idx_txdscp = blog_p->tx.tuple.tos>>FLWSTATS_TOS_DSCP_RSHIFT;
        else if (queryTuple->mask & FLWSTATS_QUERYMASK_RXDSCP)
            info->all_idx_rxdscp = blog_p->rx.tuple.tos>>FLWSTATS_TOS_DSCP_RSHIFT;
        else if (queryTuple->mask & FLWSTATS_QUERYMASK_TXTOS)
            info->all_idx_txtos = blog_p->tx.tuple.tos;
        else if (queryTuple->mask & FLWSTATS_QUERYMASK_RXTOS)
            info->all_idx_rxtos = blog_p->rx.tuple.tos;
    }
    return true;
}

// when flowSt Query is being deleted, clear query ID bit for all active flows with this query set.
// already hold FLWSTATS_LOCK
static  void updateflowStInfoQMapDel(uint32_t qid)
{
    int flwIdx;

    for (flwIdx = 0; flwIdx < fcache_max_ent(); flwIdx++)
    {
        FlowStInfo_t *info = getPerFlowInfo(flwIdx);
        if (info) {
            if (test_bit(qid, info->queryMap))
            {
                clear_bit(qid, info->queryMap);
                if (bitmap_empty(info->queryMap, MAX_FLW_STATS_QUERIES))
                    info->hasQuery = 0;
                DBG_PRINT("flowStInfo[%d] qid[%d] del map[%lx-%lx]\n", flwIdx, qid, info->queryMap[0], info->queryMap[1]);
            }
            clear_bit(qid, info->queryMap_chk);
        }
    }
}

// when a flow is just created, init flwstat query bitmap
// already hold FLWSTATS_LOCK
static void initflowStInfoQMap(uint32_t flwIdx, Blog_t *blog_p)
{
    uint16_t tempIdx = 0;
    FlowStInfo_t *info = getPerFlowInfo(flwIdx);

    if (!info)
    {
        info = addPerFlowInfo(flwIdx);
        if (!info)
            return;
    }
    /* Traverse the Query nodes and apply the Delta stats on matching nodes */
    for (tempIdx = flwTblHeadIdx; tempIdx != FLW_STATS_END_IDX; tempIdx = flwStTbl[tempIdx].nextIdx)
    {
        if (test_bit(tempIdx, info->queryMap_chk))
            continue;

        if (flwStTbl[tempIdx].nodeFlag & FLW_STATS_NODE_ACTIVE)
        {
            if (matchQueryAgainstFlow(&flwStTbl[tempIdx], blog_p, info))
            {
                info->hasQuery = 1;
                set_bit(tempIdx, info->queryMap);
                DBG_PRINT("flowStInfo[%d] qid[%d] add map[%lx-%lx]\n", flwIdx, tempIdx, info->queryMap[0], info->queryMap[1]);
            }
            set_bit(tempIdx, info->queryMap_chk);  // indicate specified query num is checked
        }
    }
}
#endif //FLWSTAT_LEGACY

static inline int all_idx_get(uint32_t mask, FlowStInfo_t *info)
{
    if (mask & FLWSTATS_QUERYMASK_TXDSCP)   return info->all_idx_txdscp;
    if (mask & FLWSTATS_QUERYMASK_RXDSCP)   return info->all_idx_rxdscp;
    if (mask & FLWSTATS_QUERYMASK_TXTOS)    return info->all_idx_txtos;
    if (mask & FLWSTATS_QUERYMASK_RXTOS)    return info->all_idx_rxtos;
    return 0;
}

static int updateStatsTable(uint32_t flwIdx,
                            Blog_t *blog_p,
                            BlogFcStats_t *flwStFc_p)
{
    int do_fs = 0, do_nffs = 0;
    FlowStInfo_t *info;
    FlwStats_t deltaStats;


    /* Protect against userspace call to get stats */
    FLWSTATS_LOCK();

    /* Must be read under lock: flwStatsPushCallbk may free it concurrently */
    info = getPerFlowInfo(flwIdx);

#if defined(FLWSTAT_LEGACY)
    if (flwTblHeadIdx != FLW_STATS_END_IDX)
    {
        if (!info || 
            (flowSt_g.ruleAddedChk && memcmp(info->queryMap_chk, flowSt_g.queryMap_active, sizeof(flowSt_g.queryMap_active))))
        {
            if (blog_p)
                initflowStInfoQMap(flwIdx, blog_p);
            else
            {
                Blog_t *tmp_p;
                if (getFlwBlogFn(flwIdx, (unsigned long)&tmp_p, 0) == 0)
                    initflowStInfoQMap(flwIdx, tmp_p);
                else
                {
                    FLWSTATS_UNLOCK();
                    return -1;
                }
            }
            info = getPerFlowInfo(flwIdx);
            if (!info)
            {
                FLWSTATS_UNLOCK();
                return -1;
            }
        }
        do_fs = (info->hasQuery) ? 1 : 0;
    }
#endif //FLWSTAT_LEGACY

#if defined(FLWSTAT_FSMARK)  
    do_nffs = (flowSt_g.nfFlwStActiveCnt && info && info->nf_hasQuery);
#endif

    if (!do_fs && !do_nffs)
    {
        /* No Query Nodes in table. No updates needed */
        FLWSTATS_UNLOCK();
        return 0;
    }

    // when calling from eviction (flwStatsPushCallbk) (blog_p is valid) where flwStFc_p already is latest 
    // blog_p is set to null if call from update thread, so only get latest stats when blog_p is null 
    if (!blog_p)
    {
        if (getFlwStatsFn(flwIdx, (unsigned long)flwStFc_p, 0) != 0)
        {
            FLWSTATS_UNLOCK();
            return -1;
        }
    }
        
    /* Get Delta stats and apply Delta on Query Nodes */
    if (getDeltaFlwStats(flwIdx, flwStFc_p, &deltaStats) == 0)
    {
        /* no difference, skip this flow */
        FLWSTATS_UNLOCK();
        return 0;
    }

#if defined(FLWSTAT_LEGACY)
    /* Traverse the Query nodes and apply the Delta stats on matching nodes */
    if (do_fs) {
        unsigned long qid;
        DBG_PRINT("flow[%d] fs[%lx-%lx] pkt=%d byte=%lld\n", flwIdx, info->queryMap[0], info->queryMap[1], deltaStats.rx_packets, deltaStats.rx_bytes);

        for (qid = find_first_bit(info->queryMap, MAX_FLW_STATS_QUERIES);
             qid < MAX_FLW_STATS_QUERIES;
             qid = find_next_bit(info->queryMap, MAX_FLW_STATS_QUERIES, qid+1)) {
                
            FlwStatsNode_t          *queryNode_p = &flwStTbl[qid];
            FlwStatsQueryTuple_t    *queryTuple = &(queryNode_p->queryTuple);
            FlwStats_t              *flwSts_p = &(queryNode_p->flwSt);

            if (queryTuple->mask & FLWSTATS_QUERYMASK_ALL)
                flwSts_p = &(queryNode_p->flwSts[all_idx_get(queryTuple->mask, info)]);

            flwSts_p->rx_packets          += deltaStats.rx_packets;
            flwSts_p->rx_mcast_packets    += deltaStats.rx_mcast_packets;
            flwSts_p->rx_bytes            += deltaStats.rx_bytes;
            flwSts_p->rx_mcast_bytes      += deltaStats.rx_mcast_bytes;
            flwSts_p->rx_rtp_packets_lost += deltaStats.rx_rtp_packets_lost;
        }
    }
#endif // FLWSTAT_LEGACY

#if defined(FLWSTAT_FSMARK)
    if (do_nffs) {
        int ndx;
        //DEBUG_FSMARK("blog[%llx] nffs[%llx-%llx] pkt=%d byte=%lld activeCnt[%d]\n", (__u64)blog_p&0xffffffff, blog_p->fsmark[1], blog_p->fsmark[0], deltaStats.rx_packets, deltaStats.rx_bytes, flowSt_g.nfFlwStActiveCnt);
        if (!info->mcast_master) {  // skip mcast master flow
            for (ndx = 0; ndx < MAX_NF_FSMARK_QUERY_PER_PKT; ndx++) {
                if (info->nf_matches.a[ndx].conds && info->nf_matches.a[ndx].id < MAX_NF_FSMARK_QUERIES) {
                    NfFlwStatsNode_t    *queryNode_p = getNfFlwStNode(info->nf_matches.a[ndx].id);

                    if (queryNode_p) {
                        FlwStats_t              *flwSts_p = &(queryNode_p->flwSt);

                        flwSts_p->rx_packets          += deltaStats.rx_packets;
                        flwSts_p->rx_mcast_packets    += deltaStats.rx_mcast_packets;
                        flwSts_p->rx_bytes            += deltaStats.rx_bytes;
                        flwSts_p->rx_mcast_bytes      += deltaStats.rx_mcast_bytes;
                        flwSts_p->rx_rtp_packets_lost += deltaStats.rx_rtp_packets_lost;
                    }
                }
                else
                    break;
            }
        }
    }
#endif //BCM_NF_FSMARK

    FLWSTATS_UNLOCK();

    return 0;
}

#if defined(FLWSTAT_LEGACY)
static inline int flwStatsActivateQueries(void)
{
    uint16_t tempIdx = 0;

    FLWSTATS_LOCK();
    tempIdx = flwTblHeadIdx;
    while (tempIdx != FLW_STATS_END_IDX)
    {
        if ((flwStTbl[tempIdx].nodeFlag & FLW_STATS_NODE_IN_USE) && 
            !(flwStTbl[tempIdx].nodeFlag & FLW_STATS_NODE_ACTIVE))
        {
            flwStTbl[tempIdx].nodeFlag |= FLW_STATS_NODE_ACTIVE;
        }
        tempIdx = flwStTbl[tempIdx].nextIdx;
    }   
    FLWSTATS_UNLOCK();
    return 0;
}
#endif // FLWSTAT_LEGACY

static int flwStatsThread(void *thread_data)
{
    int flwIdx;
    BlogFcStats_t flwStatsFc;   
    int flwIdxStart=1; /*Flow 0 is invalid in fcache*/
    int flwIdxEnd=0; 
    int numFlwsPerPoll=0;
    int maxFlwIdx = 0;

    maxFlwIdx = fcache_max_ent() - 1;
    numFlwsPerPoll = maxFlwIdx / flwPollGranularity;

    flwIdxEnd = numFlwsPerPoll;
    printk("flwStatsThread created. numFlwsPerPoll %d maxFlwIdx %d\n",
            numFlwsPerPoll, maxFlwIdx);

    while(!kthread_should_stop())
    {
        FLWSTATS_LOCK();
        if (HAS_NO_QUERY())
        {
            /* No Query nodes in the list. Go to sleep */
            FLWSTATS_UNLOCK();
            goto poll_delay;
        }
        FLWSTATS_UNLOCK();

        if (flwIdxEnd < flwIdxStart)
        {
            printk("Critical Error flwIdxEnd %d < flwIdxStart %d\n", 
                    flwIdxEnd, flwIdxStart);
            break;
        }

        for (flwIdx = flwIdxStart; flwIdx <= flwIdxEnd; flwIdx++)
        {
            BLOG_LOCK_BH();
            updateStatsTable(flwIdx, NULL /*blog_p*/, &flwStatsFc);
            BLOG_UNLOCK_BH();
        }

        numFlwsPerPoll = maxFlwIdx / flwPollGranularity;
        if (flwIdxEnd != maxFlwIdx)
        {
            flwIdxStart = flwIdxEnd + 1;
            if ((flwIdxStart + numFlwsPerPoll) <= maxFlwIdx)
            {
                flwIdxEnd = flwIdxStart + numFlwsPerPoll;
            }
            else
            {
                flwIdxEnd = maxFlwIdx;
            }
        }
        else
        {
            flwIdxStart = 1; /*Flow 0 is invalid in fcache */
            flwIdxEnd   = numFlwsPerPoll;

#if defined(FLWSTAT_LEGACY)
            /* One iteration completed. Make all inactive queries active
             * This is done to normalize the query stats so that all
             * Query nodes start counting the stats from the time the
             * queries got created
             */
            flwStatsActivateQueries();
            
            if (flowSt_g.ruleAddedChk)
                flowSt_g.ruleAddedChk--;
#endif // FLWSTAT_LEGACY
        }

poll_delay:
        set_current_state(TASK_INTERRUPTIBLE);
        schedule_timeout(msecs_to_jiffies(flwPollInterval));
    }
    return 0;
}

int flwStatsPushCallbk(uint32_t flwIdx, unsigned long ublog_p,
         unsigned long stats_p, unsigned long nReset)
{
    Blog_t *blog_p = (Blog_t *)ublog_p;
    BlogFcStats_t *flwStFc_p = (BlogFcStats_t *)stats_p; 

    /*No BLOG_LOCK needed as this function is called from fcache context*/

    flwStFc_p->pollTS_ms = jiffies_to_msecs(jiffies);
    updateStatsTable(flwIdx, blog_p, flwStFc_p);

    FLWSTATS_LOCK();
    delPerFlowInfo(flwIdx);
    FLWSTATS_UNLOCK();

    return 0;
}

#if defined(FLWSTAT_LEGACY)
/*
 *----------------------------------------------------------------------------
 * Function Name: flwStatsInitTbl
 * Description  : Initialize Flow Stats Table.  Put all entries on free list
 *----------------------------------------------------------------------------
 */
static void flwStatsInitTbl(void)
{
    int i=0;

    /* Protect against flowstats thread call to get stats */
    FLWSTATS_LOCK();	

    for (i = 0; i < MAX_FLW_STATS_QUERIES; i++)
    {
        /* Zero out fields */
        memset(&(flwStTbl[i].queryTuple), 0, sizeof(flwStTbl[i].queryTuple));
        memset(&(flwStTbl[i].flwSt), 0, sizeof(flwStTbl[i].flwSt));

        /* Mark node as free.  Be sure to set first node's prevIdx
           and last node's nextIdx to invalid values. */
        flwStTbl[i].nodeFlag = 0;
        flwStTbl[i].nextIdx  = (i==(MAX_FLW_STATS_QUERIES-1)) ? 
                                FLW_STATS_END_IDX : i+1;
        flwStTbl[i].prevIdx  = (i==0) ? FLW_STATS_END_IDX : i-1;
    }

    /* Set head index for used list to invalid value; for free list,
       to first entry. */
    flwTblHeadIdx = FLW_STATS_END_IDX;
    flwTblFreeHeadIdx=0;

    /* Unlock flowstats table and variables */
    FLWSTATS_UNLOCK();	
}
#else
#define flwStatsInitTbl()
#endif // FLWSTAT_LEGACY

/*
 *----------------------------------------------------------------------------
 * Function Name: flwStatsInit
 * Description  : Initialize flow stats feature
 *----------------------------------------------------------------------------
 */
int flwStatsInit(void)
{
    struct task_struct *tsk;

    spin_lock_init(&flwstats_lock);

    if (initPerFlowInfoHead())
        return -ENOMEM;
    if (initNfFlwStHead())
    {
        delPerFlowInfoHead();
        return -ENOMEM;
    }

    tsk = kthread_create(flwStatsThread, NULL, "bcmFlwStatsTask");

    if (IS_ERR(tsk)) {
        printk("flwStatsThread creation failed\n");
        delPerFlowInfoHead();
        delNfFlwStHead();
        return -1;
    }
    wake_up_process(tsk);

    call_usermodehelper_chrt(tsk->pid, BCM_FLWSTATS_RT_THREAD_PRIO);

    /* Initialize Flow Stats Table */
    flwStatsInitTbl();

    fc_flwstats_bind(&getFlwStatsFn, &getFlwBlogFn, (HOOK4PARM)flwStatsPushCallbk, (HOOK3PARM)flwStatsAddCallbk);

    NF_FLWSTAT_TBL_INIT();
    return 0;
}

#if defined(FLWSTAT_LEGACY)
/*
 *-------------------------------------------------------------------------
 * Function Name: flwStatsGetQueryNum
 * Description  : Get all query entry number.
 * Returns      : active queries number
 *-------------------------------------------------------------------------
 */
int flwStatsGetQueryNum(void)
{
    int queryIdx;
    int query_number = 0;

    /* Protect against flowstats thread call to get stats */
    FLWSTATS_LOCK();

    queryIdx = flwTblHeadIdx;	

    /* Navigate the list for all valid values */
    while(queryIdx != FLW_STATS_END_IDX )
    {
        /* Go to next entry in list */
        queryIdx = flwStTbl[queryIdx].nextIdx;

        query_number++;
    }

    /* Unlock flowstats table and variables */
    FLWSTATS_UNLOCK();	

    return query_number;
}

/*
 *-------------------------------------------------------------------------
 * Function Name: flwStatsDumpToStruct
 * Description  : Dumps all active queries to structure, then copy to user space.
 * Returns      : None
 *-------------------------------------------------------------------------
 */
int flwStatsDumpToStruct(FlwStatsDumpInfo_t *flwStDumpInfo_p, FlwStatsDumpEntryInfo_t *flwStDumpEntry_p)
{
    int queryIdx;
    int i, nRet=0;
    int query_number = 0;
    FlwStatsDumpEntryInfo_t *flwStDumpEntry = flwStDumpEntry_p;
    int32_t verbose = flwStDumpInfo_p->prevFlwStIDs[0];
 
    /* Protect against flowstats thread call to get stats */
    FLWSTATS_LOCK();

    queryIdx = flwTblHeadIdx;	

    /* Navigate the list for all valid values */
    while(queryIdx != FLW_STATS_END_IDX )
    {
        if(query_number == flwStDumpInfo_p->num_entries) 
        {
            nRet = -1;
            break;
        }

        /* Dump statistics */		
        flwStDumpEntry->queryIdx = queryIdx;
        flwStDumpEntry->flwSt.rx_packets          = flwStTbl[queryIdx].flwSt.rx_packets;
        flwStDumpEntry->flwSt.rx_mcast_packets    = flwStTbl[queryIdx].flwSt.rx_mcast_packets;
        flwStDumpEntry->flwSt.rx_bytes            = flwStTbl[queryIdx].flwSt.rx_bytes;
        flwStDumpEntry->flwSt.rx_mcast_bytes      = flwStTbl[queryIdx].flwSt.rx_mcast_bytes;
        flwStDumpEntry->flwSt.rx_rtp_packets_lost = flwStTbl[queryIdx].flwSt.rx_rtp_packets_lost;
        flwStDumpEntry->nodeFlag = flwStTbl[queryIdx].nodeFlag;

        /* Dump tuple data */
        memcpy(&(flwStDumpEntry->queryTuple), &(flwStTbl[queryIdx].queryTuple), 
           sizeof(FlwStatsQueryTuple_t));
                    
        /* Go to next entry in list */
        queryIdx = flwStTbl[queryIdx].nextIdx;

        query_number++;

        flwStDumpEntry++;
    }
        
    if(nRet)
    {
        /* Unlock flowstats table and variables */
       FLWSTATS_UNLOCK();	

       return nRet;
    }

    if (verbose)
    {
        int flwIdx;

        DBG_PRINT("        flows   i-%d x %d = %d\n", fcache_max_ent(), (int)sizeof(FlowStInfo_t), flowSt_g.flowStInfoSz);
        DBG_PRINT("       flwstats i-%d x %d = %d\n", MAX_FLW_STATS_QUERIES, (int)sizeof(FlwStatsNode_t), (int)sizeof(flwStTbl));
#if defined(FLWSTAT_FSMARK)
        DBG_PRINT("    nf-flwstats i-%d x %d = %d\n", MAX_NF_FSMARK_QUERIES, (int)sizeof(NfFlwStatsNode_t), (int)sizeof(void *)*MAX_NF_FSMARK_QUERIES );
#endif

        memset(flwStDumpInfo_p->prevFlwStEntries, 0, sizeof(flwStDumpInfo_p->prevFlwStEntries));
        memset(flwStDumpInfo_p->prevFlwStIDs, 0, sizeof(flwStDumpInfo_p->prevFlwStIDs));
        for (flwIdx = 1, i =0; flwIdx < fcache_max_ent(); flwIdx++)
        {
            BlogFcStats_t *flowStInfo_p = getPrevBlogStats(flwIdx);
            if (!flowStInfo_p) continue;
            if (flowStInfo_p->rx_packets || flowStInfo_p->rx_mcast_packets || flowStInfo_p->rx_rtp_packets_lost)
            {
                flwStDumpInfo_p->prevFlwStEntries[i].rx_packets = flowStInfo_p->rx_packets;
                flwStDumpInfo_p->prevFlwStEntries[i].rx_mcast_packets = flowStInfo_p->rx_mcast_packets;
                flwStDumpInfo_p->prevFlwStEntries[i].rx_bytes = flowStInfo_p->rx_bytes;
                flwStDumpInfo_p->prevFlwStEntries[i].rx_mcast_bytes = flowStInfo_p->rx_mcast_bytes;
                flwStDumpInfo_p->prevFlwStEntries[i].rx_rtp_packets_lost = flowStInfo_p->rx_rtp_packets_lost;
                flwStDumpInfo_p->prevFlwStIDs[i] = flwIdx;
                if (++i >= PREV_FLW_STATS_DUMP_ENTRIES)
                    break;
            }
        }
    }

    /* Unlock flowstats table and variables */
    FLWSTATS_UNLOCK();	

    return 0;
}

/*
 *---------------------------------------------------------------------------
 * Function Name: flwStatsAddNode
 * Description  : Insert a new node into the query table.
 * Returns      : None
 *---------------------------------------------------------------------------
 */
static int flwStatsAddNode(FlwStatsQueryInfo_t *newQuery)
{
    uint16_t newIdx, idx;

    /* Protect against flowstats thread call to get stats */
    FLWSTATS_LOCK();	

    /* Scan for duplicated query */
    for (idx = flwTblHeadIdx; idx != FLW_STATS_END_IDX; idx = flwStTbl[idx].nextIdx)
    {
        if (memcmp(&(flwStTbl[idx].queryTuple), &(newQuery->create.queryTuple), sizeof(FlwStatsQueryTuple_t)) == 0)
        {
            FLWSTATS_UNLOCK();	
            printk("ERROR %s duplicated query (Id=%d)\n",__FUNCTION__, idx);
            return FLWSTATS_ERR_QUERY_DUPLICATED;
        }
    }
    
    /* Are there free nodes available? */
    if(flwTblFreeHeadIdx==FLW_STATS_END_IDX)
    {
        FLWSTATS_UNLOCK();	
        return(FLWSTATS_ERR_QUERY_NOT_FOUND);
    }

    /* First, pull a free node off the front of the free list */
    newIdx = FREE_LIST_POP();
    
    if (newQuery->create.queryTuple.mask & FLWSTATS_QUERYMASK_ALL)
    {
        int size = (newQuery->create.queryTuple.mask & (FLWSTATS_QUERYMASK_TXDSCP|FLWSTATS_QUERYMASK_RXDSCP))? FLWSTATS_DSCP_ALL : FLWSTATS_TOS_ALL;
        if ((flwStTbl[newIdx].flwSts = kzalloc(sizeof(FlwStats_t)*size, GFP_ATOMIC)) == NULL)
        {
            // return node back to free list
            FREE_LIST_PUSH(newIdx);
            FLWSTATS_UNLOCK();	
            printk("ERROR %s Low memory.\n", __FUNCTION__);
            return FLWSTATS_ERR_NO_MEM;
        }
        flwStTbl[newIdx].size = size;
    }

    /* Now, insert the new node at the front of the used list */
    if(flwTblHeadIdx!=FLW_STATS_END_IDX)
       flwStTbl[flwTblHeadIdx].prevIdx = newIdx;
    flwStTbl[newIdx].prevIdx = FLW_STATS_END_IDX;
    flwStTbl[newIdx].nextIdx = flwTblHeadIdx;
    flwTblHeadIdx = newIdx;
    
    /* Now copy tuple to the new node in the list and initialize
       all other fields */
    memcpy(&(flwStTbl[newIdx].queryTuple), &(newQuery->create.queryTuple), 
           sizeof(FlwStatsQueryTuple_t));
    memset(&(flwStTbl[newIdx].flwSt), 0, sizeof(FlwStats_t));

    /* Node that the Node is not set to Active
     * Node will be active after 1 iteration of getting the flow stats
     */
    flwStTbl[newIdx].nodeFlag = FLW_STATS_NODE_IN_USE; 
    set_bit(newIdx, flowSt_g.queryMap_active);
    flowSt_g.ruleAddedChk = 2;

    /* Unlock flowstats table and variables */
    FLWSTATS_UNLOCK();	

    /* Set up return handle so user can use it later */
    newQuery->create.handle = newIdx;

    return 0;
}

/*
 *---------------------------------------------------------------------------
 * Function Name: flwStatsDeleteNode
 * Description  : Delete a node from the query table pointed by queryIdx.
 * Returns      : None
 *---------------------------------------------------------------------------
 */
static int flwStatsDeleteNode(uint16_t queryIdx)
{
    uint16_t prevIdx, nextIdx;

    /* Protect against flowstats thread call to get stats */
    FLWSTATS_LOCK();
        
    /* Does the handle point to a valid (i.e. initialized) query? */
    if(!(flwStTbl[queryIdx].nodeFlag & FLW_STATS_NODE_IN_USE))
    {
        /* Query not in use - return an error */
        FLWSTATS_UNLOCK();	
        return FLWSTATS_ERR_QUERY_NOT_FOUND;
    }		

    /* We have a valid query.  Get indices of previous and next
       nodes in list. */
    prevIdx = flwStTbl[queryIdx].prevIdx;
    nextIdx = flwStTbl[queryIdx].nextIdx;	
        
    /* Delete references to node from previous node. */
    if(prevIdx == FLW_STATS_END_IDX)
    {
        /* This is the head of the list, so there is no previous node.
           Just set head pointer */
        flwTblHeadIdx = nextIdx;
    }
    else
    {
        /* Not the head pointer - fix previous node's pointer */
        flwStTbl[prevIdx].nextIdx = nextIdx;
    }
        
    /* Now, clean up the next node's links. */
    if(nextIdx != FLW_STATS_END_IDX)
    {
        /* Not the tail node - fix the next node's pointer */
        flwStTbl[nextIdx].prevIdx = prevIdx;
    }
    
    updateflowStInfoQMapDel(queryIdx);

    if (flwStTbl[queryIdx].size)
    {
        kfree(flwStTbl[queryIdx].flwSts);
        flwStTbl[queryIdx].size = 0;
        flwStTbl[queryIdx].flwSts = NULL;
    }
    
    /* Node is out of the list now.  Erase the unused node's data
       and mark node as free.  */
    memset(&(flwStTbl[queryIdx].queryTuple), 0, sizeof(FlwStatsQueryTuple_t));
    memset(&(flwStTbl[queryIdx].flwSt), 0, sizeof(FlwStats_t));
    flwStTbl[queryIdx].nodeFlag = 0;	
        
    /* Return node to the head end of the free list */
    FREE_LIST_PUSH(queryIdx);
    clear_bit(queryIdx, flowSt_g.queryMap_active);

    /* Unlock flowstats table and variables */
    FLWSTATS_UNLOCK();	

    return 0;
}

/*
 *---------------------------------------------------------------------------
 * Function Name: flwStatsCreateQuery
 * Description  : Insert a new query into the query table.
 * Returns      : None
 *---------------------------------------------------------------------------
 */
int flwStatsCreateQuery(FlwStatsQueryInfo_t *newQuery)
{
    int ret = 0;

    if (newQuery->create.queryTuple.mask & FLWSTATS_QUERYMASK_IPPROTO &&
        newQuery->create.queryTuple.ipproto != FLWSTATS_PROTO_TCP &&
        newQuery->create.queryTuple.ipproto != FLWSTATS_PROTO_UDP)
    {
        /* Only TCP and UDP protocols are supported */
        return(FLWSTATS_ERR_NO_PROTO_SUPPORT);
    }

    // Store L4 port and VID in network order as it is stored in nw order in the blog
    newQuery->create.queryTuple.l4srcport   = htons(newQuery->create.queryTuple.l4srcport);
    newQuery->create.queryTuple.l4dstport   = htons(newQuery->create.queryTuple.l4dstport);

    ret = flwStatsAddNode(newQuery);

    return ret;
}

EXPORT_SYMBOL(flwStatsCreateQuery);

/*
 *---------------------------------------------------------------------------
 * Function Name: flwStatsGetQuery
 * Description  : Return query results to the caller.
 * Returns      : None
 *---------------------------------------------------------------------------
 */
int flwStatsGetQuery(FlwStatsQueryInfo_t *pQueryInfo)
{
    uint16_t queryIdx = pQueryInfo->get.handle;

    /* Is the handle within valid range? */
    if(queryIdx >= MAX_FLW_STATS_QUERIES)
    {
       /* Too big - return an error */
       return FLWSTATS_ERR_BAD_PARAMS;
    }

    /* Protect against flowstats thread call to get stats */
    FLWSTATS_LOCK();

    /* Does the handle point to a valid (i.e. initialized) query? */
    if(!(flwStTbl[queryIdx].nodeFlag & FLW_STATS_NODE_IN_USE))
    {
       /* Query not in use - return an error */
        FLWSTATS_UNLOCK();	
        return FLWSTATS_ERR_QUERY_NOT_FOUND;
    }

    /* We have a valid query.  Copy query info to the return structure */
    pQueryInfo->get.flwSt.rx_packets          = flwStTbl[queryIdx].flwSt.rx_packets;
    pQueryInfo->get.flwSt.rx_mcast_packets    = flwStTbl[queryIdx].flwSt.rx_mcast_packets;
    pQueryInfo->get.flwSt.rx_bytes            = flwStTbl[queryIdx].flwSt.rx_bytes;
    pQueryInfo->get.flwSt.rx_mcast_bytes      = flwStTbl[queryIdx].flwSt.rx_mcast_bytes;
    pQueryInfo->get.flwSt.rx_rtp_packets_lost = flwStTbl[queryIdx].flwSt.rx_rtp_packets_lost;		

    pQueryInfo->get.size = flwStTbl[queryIdx].size;
    
    if (pQueryInfo->get.size)
    {
        BCM_IOC_PTR_ZERO_EXT(pQueryInfo->get.priv);
        if (copy_to_user(pQueryInfo->get.priv, (void*)flwStTbl[queryIdx].flwSts, 
                    sizeof(FlwStats_t)*pQueryInfo->get.size))
            printk("%s:%d: copy_to_user failed", __FUNCTION__, __LINE__ );
    }

    /* Unlock flowstats table and variables */
    FLWSTATS_UNLOCK();	

    /* Our work is done here - ride off into the sunset and return a
       valid error code. */	
    return 0;
}
EXPORT_SYMBOL(flwStatsGetQuery);

/*
 *----------------------------------------------------------------------------
 * Function Name: flwStatsDeleteQuery
 * Description  : Delete indicated query.
 * Returns      : None
 *----------------------------------------------------------------------------
 */
int flwStatsDeleteQuery(FlwStatsQueryInfo_t *pQueryInfo)
{
    uint16_t queryIdx = pQueryInfo->delete.handle;
    int ret = 0;

    /* Is the handle within valid range? */
    if(queryIdx != ALL_STATS_QUERIES_HANDLE &&
       queryIdx >= MAX_FLW_STATS_QUERIES)
    {
       /* Too big - return an error */
       return FLWSTATS_ERR_BAD_PARAMS;
    }

    if (queryIdx == ALL_STATS_QUERIES_HANDLE)
    {
        int i;
        for (i=0; i < MAX_FLW_STATS_QUERIES; i++)
            flwStatsDeleteNode(i);
    }
    else
    {
        ret = flwStatsDeleteNode(queryIdx);
    }

    /* Return a valid error code. */	
    return ret;
}
EXPORT_SYMBOL(flwStatsDeleteQuery);


/*
 *----------------------------------------------------------------------------
 * Function Name: flwStatsClearQuery
 * Description  : Clear the statistics counters of the indicated query.
 * Returns      : None
 *----------------------------------------------------------------------------
 */
int flwStatsClearQuery(FlwStatsQueryInfo_t *pQueryInfo)
{
    uint16_t queryIdx = pQueryInfo->clear.handle;
    int i=0;

    /* Is the handle within valid range? */
    if(queryIdx != ALL_STATS_QUERIES_HANDLE &&
       queryIdx >= MAX_FLW_STATS_QUERIES)
    {
        /* Too big - return an error */
        return FLWSTATS_ERR_BAD_PARAMS;
    }

    /* Protect against flowstats thread call to get stats */
    FLWSTATS_LOCK();		

    if (queryIdx == ALL_STATS_QUERIES_HANDLE)
    {
        for (i = 0; i < MAX_FLW_STATS_QUERIES; i++)
        {
            flwStTbl[i].flwSt.rx_packets          = 0;
            flwStTbl[i].flwSt.rx_mcast_packets    = 0;
            flwStTbl[i].flwSt.rx_bytes            = 0;	
            flwStTbl[i].flwSt.rx_mcast_bytes      = 0;	
            flwStTbl[i].flwSt.rx_rtp_packets_lost = 0;	
            
            if (flwStTbl[i].size)
                memset(flwStTbl[i].flwSts, 0, sizeof(FlwStats_t)*flwStTbl[i].size);
        }
    }
    else
    {
        /* Does the handle point to a valid (i.e. initialized) query? */
        if(!(flwStTbl[queryIdx].nodeFlag & FLW_STATS_NODE_IN_USE))
        {
            /* Query not in use - return an error */
            FLWSTATS_UNLOCK();	
            return FLWSTATS_ERR_QUERY_NOT_FOUND;
        }
        
        /* We have a valid query.  Clear the counters and return a
           valid error code. */
        flwStTbl[queryIdx].flwSt.rx_packets          = 0;
        flwStTbl[queryIdx].flwSt.rx_mcast_packets    = 0;
        flwStTbl[queryIdx].flwSt.rx_bytes            = 0;	
        flwStTbl[queryIdx].flwSt.rx_mcast_bytes      = 0;	
        flwStTbl[queryIdx].flwSt.rx_rtp_packets_lost = 0;	

        if (flwStTbl[queryIdx].size)
            memset(flwStTbl[queryIdx].flwSts, 0, sizeof(FlwStats_t)*flwStTbl[queryIdx].size);
    }

    /* Unlock flowstats table and variables */
    FLWSTATS_UNLOCK();	

    return 0;
}
EXPORT_SYMBOL(flwStatsClearQuery);

int flwStatsGetPollParams(FlwStatsPollParams_t *pollParams)
{
    pollParams->intval = flwPollInterval;
    pollParams->granularity = flwPollGranularity;

    return 0;
}

int flwStatsSetPollParams(FlwStatsPollParams_t *pollParams)
{
    flwPollInterval = pollParams->intval;
    flwPollGranularity = pollParams->granularity;

    return 0;
}
#endif // FLWSTAT_LEGACY

#if defined(FLWSTAT_FSMARK)  // Flow Stats NF ID Mark

int nfFlwStatsGetQueryNum(void)
{
    DBG_PRINT("PerFlowNodeCnt=%d nfFlwStActiveCnt=%d\n", flowSt_g.perFlowNodeCnt, flowSt_g.nfFlwStActiveCnt);
    return flowSt_g.nfFlwStActiveCnt;
}

int nfFlwStatsDumpToStruct(NfFlwStatsDumpInfo_t *flwStDumpInfo_p, NfFlwStatsDumpEntryInfo_t *flwStDumpEntry_p)
{
    int queryIdx;
    int nRet=0;
    int query_number = 0;
    NfFlwStatsDumpEntryInfo_t *flwStDumpEntry = flwStDumpEntry_p;

    /* Protect against flowstats thread call to get stats */
    FLWSTATS_LOCK();

    /* Navigate the list for all valid values */
    for (queryIdx = 0; queryIdx < MAX_NF_FSMARK_QUERIES; queryIdx++ )
    {
        NfFlwStatsNode_t        *queryNode_p = getNfFlwStNode(queryIdx);
        if (!queryNode_p)
            continue;

        if(query_number == flwStDumpInfo_p->num_entries) 
        {
            nRet = -1;
            break;
        }

        /* Dump statistics */		
        flwStDumpEntry->queryIdx = queryIdx;
        flwStDumpEntry->flwSt.rx_packets          = queryNode_p->flwSt.rx_packets;
        flwStDumpEntry->flwSt.rx_mcast_packets    = queryNode_p->flwSt.rx_mcast_packets;
        flwStDumpEntry->flwSt.rx_bytes            = queryNode_p->flwSt.rx_bytes;
        flwStDumpEntry->flwSt.rx_mcast_bytes      = queryNode_p->flwSt.rx_mcast_bytes;
        flwStDumpEntry->flwSt.rx_rtp_packets_lost = queryNode_p->flwSt.rx_rtp_packets_lost;
        flwStDumpEntry->nodeFlag = queryNode_p->nodeFlag;

        query_number++;
        flwStDumpEntry++;
    }

    /* Unlock flowstats table and variables */
    FLWSTATS_UNLOCK();	

    return nRet;
}

int nfFlwStatsGetQuery(FlwStatsQueryInfo_t *pQueryInfo)
{
    uint16_t queryIdx = pQueryInfo->get.handle;
    NfFlwStatsNode_t  *queryNode_p;
    
    /* Is the handle within valid range? */
    if(queryIdx >= MAX_NF_FSMARK_QUERIES)
    {
       /* Too big - return an error */
       return FLWSTATS_ERR_BAD_PARAMS;
    }

    /* Protect against flowstats thread call to get stats */
    FLWSTATS_LOCK();
    queryNode_p = getNfFlwStNode(queryIdx);
    if(!queryNode_p)
    {
        /* Query not in use - return an error */
        FLWSTATS_UNLOCK();	
        return FLWSTATS_ERR_QUERY_NOT_FOUND;
    }

    /* We have a valid query.  Copy query info to the return structure */
    pQueryInfo->get.flwSt = queryNode_p->flwSt;

    if (pQueryInfo->get.size)
    {
        pQueryInfo->get.size = 1;
        
        BCM_IOC_PTR_ZERO_EXT(pQueryInfo->get.priv);
        if (copy_to_user(pQueryInfo->get.priv, &(queryNode_p->flwStSlow), sizeof(FlwStats_t)))
            printk("%s:%d: copy_to_user failed", __FUNCTION__, __LINE__ );
    }

    /* Unlock flowstats table and variables */
    FLWSTATS_UNLOCK();	

    return 0;
}
EXPORT_SYMBOL(nfFlwStatsGetQuery);

int nfFlwStatsReserveQuery(FlwStatsQueryInfo_t *pQueryInfo)
{
    uint16_t queryIdx = pQueryInfo->reserve.handle;

    /* Is the handle within valid range? */
    if(queryIdx > MAX_NF_FSMARK_QUERIES)
    {
        /* Too big - return an error */
        return FLWSTATS_ERR_BAD_PARAMS;
    }

    /* Protect against flowstats thread call to get stats */
    FLWSTATS_LOCK();		

    if (queryIdx == MAX_NF_FSMARK_QUERIES)
    {
        // dynamically allocated, find 1st free one
        for (queryIdx = 0; queryIdx < MAX_NF_FSMARK_QUERIES; queryIdx++)
            if (!(getNfFlwStNode(queryIdx)))
                break;
        if (queryIdx == MAX_NF_FSMARK_QUERIES)
        {
            FLWSTATS_UNLOCK();	
            return FLWSTATS_ERR_NO_QUERIES_LEFT;
        }
        pQueryInfo->reserve.handle = queryIdx;
    }
    {
        NfFlwStatsNode_t        *queryNode_p = getNfFlwStNode(queryIdx);
        /* Does the handle point to a valid (i.e. initialized) query? */
        if(queryNode_p)
        {
            /* Query not in use - return an error */
            FLWSTATS_UNLOCK();	
            return FLWSTATS_ERR_NO_QUERIES_LEFT;
        }
        queryNode_p = addNfFlwStNode(queryIdx);
        memset(&queryNode_p->flwSt, 0, sizeof(FlwStats_t));
        memset(&queryNode_p->flwStSlow,0, sizeof(FlwStats_t));

        queryNode_p->nodeFlag |= FLW_STATS_NODE_ACTIVE;
        flowSt_g.nfFlwStActiveCnt++;
    }

    /* Unlock flowstats table and variables */
    FLWSTATS_UNLOCK();	

    return 0;
}
EXPORT_SYMBOL(nfFlwStatsReserveQuery);

int nfFlwStatsDeleteQuery(FlwStatsQueryInfo_t *pQueryInfo)
{
    uint16_t queryIdx = pQueryInfo->delete.handle;
    int i=0;

    /* Is the handle within valid range? */
    if(queryIdx != MAX_NF_FSMARK_QUERIES &&
       queryIdx >= MAX_NF_FSMARK_QUERIES)
    {
        /* Too big - return an error */
        return FLWSTATS_ERR_BAD_PARAMS;
    }

    /* Protect against flowstats thread call to get stats */
    FLWSTATS_LOCK();		

    if (queryIdx == MAX_NF_FSMARK_QUERIES)
    {
        for (i = 0; i < MAX_NF_FSMARK_QUERIES; i++)
            if (getNfFlwStNode(i))
                delNfFlwStNode(i);
        flowSt_g.nfFlwStActiveCnt = 0;
    }
    else
    {
        NfFlwStatsNode_t        *queryNode_p = getNfFlwStNode(queryIdx);
        /* Does the handle point to a valid (i.e. initialized) query? */
        if(!queryNode_p)
        {
            /* Query not in use - return an error */
            FLWSTATS_UNLOCK();	
            return FLWSTATS_ERR_QUERY_NOT_FOUND;
        }
        delNfFlwStNode(queryIdx);
        flowSt_g.nfFlwStActiveCnt--;
    }

    /* Unlock flowstats table and variables */
    FLWSTATS_UNLOCK();	

    return 0;
}
EXPORT_SYMBOL(nfFlwStatsDeleteQuery);

int nfFlwStatsClearQuery(FlwStatsQueryInfo_t *pQueryInfo)
{
    uint16_t queryIdx = pQueryInfo->clear.handle;
    int i=0;

    /* Is the handle within valid range? */
    if(queryIdx != MAX_NF_FSMARK_QUERIES &&
       queryIdx >= MAX_NF_FSMARK_QUERIES)
    {
        /* Too big - return an error */
        return FLWSTATS_ERR_BAD_PARAMS;
    }

    /* Protect against flowstats thread call to get stats */
    FLWSTATS_LOCK();		

    if (queryIdx == MAX_NF_FSMARK_QUERIES)
    {
        for (i = 0; i < MAX_NF_FSMARK_QUERIES; i++)
        {
            NfFlwStatsNode_t        *queryNode_p = getNfFlwStNode(i);
            if (!queryNode_p) continue;
            memset(&queryNode_p->flwSt, 0, sizeof(FlwStats_t));
            memset(&queryNode_p->flwStSlow,0, sizeof(FlwStats_t));
        }
    }
    else
    {
        NfFlwStatsNode_t        *queryNode_p = getNfFlwStNode(queryIdx);
        /* Does the handle point to a valid (i.e. initialized) query? */
        if(!queryNode_p)
        {
            /* Query not in use - return an error */
            FLWSTATS_UNLOCK();	
            return FLWSTATS_ERR_QUERY_NOT_FOUND;
        }
        
        /* We have a valid query.  Clear the counters and return a
           valid error code. */
        memset(&queryNode_p->flwSt, 0, sizeof(FlwStats_t));
        memset(&queryNode_p->flwStSlow,0, sizeof(FlwStats_t));
    }

    /* Unlock flowstats table and variables */
    FLWSTATS_UNLOCK();	

    return 0;
}
EXPORT_SYMBOL(nfFlwStatsClearQuery);

int nfFlwStatsUpdateSlowStats(void *ctxt)
{
    fsmark_slow_stat_ctxt *ctx_p = ctxt;
    NfFlwStatsNode_t        *queryNode_p;
    FlwStats_t              *flwSt_p;

    if (ctx_p->id >= MAX_NF_FSMARK_QUERIES) {
        printk("%s(): Error id %d out of bound\n", __FUNCTION__, ctx_p->id);
        return -1;
    }

    /* Protect against flowstats thread call to get stats */
    FLWSTATS_LOCK();		

    queryNode_p = getNfFlwStNode(ctx_p->id);
    if (queryNode_p) {
        flwSt_p = &queryNode_p->flwStSlow;
        flwSt_p->rx_packets++;
        flwSt_p->rx_bytes += ctx_p->len;
        if (ctx_p->is_mcast) {
            flwSt_p->rx_mcast_packets++;
            flwSt_p->rx_mcast_bytes += ctx_p->len;
        }

        flwSt_p = &queryNode_p->flwSt;
        flwSt_p->rx_packets++;
        flwSt_p->rx_bytes += ctx_p->len;
        if (ctx_p->is_mcast) {
            flwSt_p->rx_mcast_packets++;
            flwSt_p->rx_mcast_bytes += ctx_p->len;
        }
    }

    /* Unlock flowstats table and variables */
    FLWSTATS_UNLOCK();	

    return 0;
}

int flwStatsAddCallbk(uint32_t flwIdx, unsigned long uskb_p, unsigned long ublog_p)
{
    FlowStInfo_t *info;
    struct sk_buff * skb_p = (struct sk_buff *)uskb_p;
    Blog_t * blog_p = (Blog_t *)ublog_p;
    if (!flowSt_g.nfFlwStActiveCnt)
        return 0;

    if (!(skb_p->bcm_ext.fsmark_conds.a[0].conds))
        return 0;

    FLWSTATS_LOCK();
    info = getPerFlowInfo(flwIdx);
    if (!info)
    {
        info = addPerFlowInfo(flwIdx);
        if (!info)
        {
            FLWSTATS_UNLOCK();
            return -1;
        }
    }

    memcpy(info->nf_matches.a, skb_p->bcm_ext.fsmark_conds.a, sizeof(info->nf_matches.a));
    info->nf_hasQuery = 1;

    if (BLOG_RX_MCAST_MASTER(blog_p))
        info->mcast_master = 1;
    
    DBG_PRINT("flwIdx=%d\n", flwIdx);
    FLWSTATS_UNLOCK();

    return 0;
}
#endif //BCM_NF_FSMARK

#endif // !FLWSTAT_NONE
