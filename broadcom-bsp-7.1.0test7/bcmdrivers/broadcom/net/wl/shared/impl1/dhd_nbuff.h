/*
    Copyright (c) 2017 Broadcom
    All Rights Reserved

    <:label-BRCM:2017:DUAL/GPL:standard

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

#ifndef __DHD_NBUFF_H__
#define __DHD_NBUFF_H__

#if defined(BCM_NBUFF)
#ifdef mips
#undef ABS
#endif

#include <linux/nbuff.h>
#if !defined(BCM_WKB)
#include <dhd_fkbpool.h>
#else /* BCM_WKB */
#include <bcm_pktfwd.h>
#endif /* BCM_WKB */

/**
 * ------------------------------------------------------------------------------------------------
 *  SECTION: PKTLIST
 * ------------------------------------------------------------------------------------------------
 */

/*
 *  NBUFF (fkb) type packet does not have prev or next pointers,
 *  and can't be made into double linked list.
 *  We add prev and next pointers in the dhd_pkttag_fd
 *  to help make double linked list for packets
 */
typedef struct dll DHD_PKT_LIST;

void dhd_pkt_queue_purge(osl_t *osh, DHD_PKT_LIST *list);
void *dhd_pkt_dequeue(DHD_PKT_LIST *list);
void dhd_pkt_unlink(DHD_PKT_LIST *list, void *pkt);
void dhd_pkt_queue_head(DHD_PKT_LIST *list,	void *newpkt);
void dhd_pkt_queue_head_init(DHD_PKT_LIST *list);

#ifdef PKTLIST_INIT
#undef PKTLIST_INIT
#endif
#define PKTLIST_INIT(x)		dhd_pkt_queue_head_init((DHD_PKT_LIST *)(x))
#ifdef PKTLIST_ENQ
#undef PKTLIST_ENQ
#endif
#define PKTLIST_ENQ(x, y)	dhd_pkt_queue_head((DHD_PKT_LIST *)(x), (void *)(y))
#ifdef PKTLIST_DEQ
#undef PKTLIST_DEQ
#endif
#define PKTLIST_DEQ(x)		dhd_pkt_dequeue((DHD_PKT_LIST *)(x))
#ifdef PKTLIST_UNLINK
#undef PKTLIST_UNLINK
#endif
#define PKTLIST_UNLINK(x, y)	dhd_pkt_unlink((DHD_PKT_LIST *)(x), (void *)(y))
#ifdef PKTLIST_FINI
#undef PKTLIST_FINI
#endif
#define PKTLIST_FINI(osh, x)	dhd_pkt_queue_purge((osl_t *)(osh), (DHD_PKT_LIST *)(x))

/**
 * ------------------------------------------------------------------------------------------------
 *  SECTION: PKTTAG POOL
 * ------------------------------------------------------------------------------------------------
 */
#if !defined(BCM_WKB)

#define IS_CLONED_FKB(pkt) (IS_FKBUFF_PTR(pkt) && (_is_fkb_cloned_pool_(PNBUFF_2_FKBUFF(pkt))))
#define IS_MASTER_FKB(pkt) (IS_FKBUFF_PTR(pkt) && !(_is_fkb_cloned_pool_(PNBUFF_2_FKBUFF(pkt))))
#define FKB_IS_MASTER(pkt) (!(_is_fkb_cloned_pool_(PNBUFF_2_FKBUFF(pkt))))
#define FKB_IS_CLONED(pkt) ((_is_fkb_cloned_pool_(PNBUFF_2_FKBUFF(pkt))))


int dhd_pkttag_pool_init(void);
void dhd_pkttag_pool_free(void);
/* dhd pkttags pool size.
	Check FKBC clone pool(2080) to have more that this when you change it to bigger num.
*/
void *dhd_pkttags_pool_get(void);
void dhd_pkttags_pool_put(void *tag);
#define DHD_PKTTAGS_POOL_GET() dhd_pkttags_pool_get()
#define DHD_PKTTAGS_POOL_PUT(t) dhd_pkttags_pool_put(t)

#endif /* ! BCM_WKB */

/**
 * ------------------------------------------------------------------------------------------------
 *  SECTION: PKTTAG flags (dhd_pkttag_fd_t::flags) bits
 *	XXX: Note: Some bits are used in dhd.h. Check dhd.h before defining new bits
 * ------------------------------------------------------------------------------------------------
 */
#define DHD_PKTTAG_WMF_FKB_UCAST	0x0004  /* tag as wmf handled fkb unicast pkt */
#define DHD_PKTTAG_FKBPOOL		0x0020  /* FKBPOOL in TX; DHD_PKTTAG_SKB_SKIP_BLOG in RX */
#define DHD_PKTTAG_DATA_DHDHDR		0x0040	/* tag as DHDHDR MOVED */

#define DHD_PKT_GET_WMF_FKB_UCAST(pkt)	\
	((DHD_PKTTAG_FD(pkt))->flags & DHD_PKTTAG_WMF_FKB_UCAST) ? TRUE : FALSE
#define DHD_PKT_SET_WMF_FKB_UCAST(pkt)  \
	((DHD_PKTTAG_FD(pkt))->flags |= DHD_PKTTAG_WMF_FKB_UCAST)
#define DHD_PKT_CLR_WMF_FKB_UCAST(pkt)  \
	((DHD_PKTTAG_FD(pkt))->flags &= ~DHD_PKTTAG_WMF_FKB_UCAST)

#define DHD_PKT_SET_FKBPOOL(pkt)	\
	((DHD_PKTTAG_FD(pkt))->flags |= DHD_PKTTAG_FKBPOOL)
#define DHD_PKT_GET_FKBPOOL(pkt)	\
	(IS_MASTER_FKB(pkt) ? (((DHD_PKTTAG_FD(pkt))->flags & DHD_PKTTAG_FKBPOOL) ? TRUE : FALSE) \
		: FALSE)
#define DHD_PKT_CLR_FKBPOOL(pkt)	\
	((DHD_PKTTAG_FD(pkt))->flags &= ~DHD_PKTTAG_FKBPOOL)

#define FKB_IS_FKBPOOL(pkt)		DHD_PKT_GET_FKBPOOL(pkt)

void dhd_set_pkt_dhdhdr_flag(void *pkt);
bool dhd_get_pkt_dhdhdr_flag(void *pkt);
void dhd_clr_pkt_dhdhdr_flag(void *pkt);

#define DHD_PKT_SET_DATA_DHDHDR(pkt)		dhd_set_pkt_dhdhdr_flag(pkt)
#define DHD_PKT_GET_DATA_DHDHDR(pkt)		dhd_get_pkt_dhdhdr_flag(pkt)
#define DHD_PKT_CLR_DATA_DHDHDR(pkt)		dhd_clr_pkt_dhdhdr_flag(pkt)

#define FKB_HAS_DHDHDR(pkt)			DHD_PKT_GET_DATA_DHDHDR(pkt)


#ifndef BCM_NBUFF_WLMCAST
enum WLEMF_CMD {
    WLEMF_CMD_GETIGSC,         //get igsc instance
    WLEMF_CMD_SCBFIND,     //find scb by mac
    WLEMF_CMD_GETDEV,
    WLEMF_CMD_PKTDUP,
    WLEMF_CMD_ADD_STA_IP,
    WLEMF_CMD_STA_OFFLOAD_CHECK,   //to check if sta is using hw_ring for multicast
    WLEMF_CMD_PKTFREE
};
#endif

#define ETHER_ADD_LEN (6)

#define IS_FKBWMFUCAST_NONFKBCLONE(pkt) \
		((DHD_PKT_GET_WMF_FKB_UCAST(pkt)) && (!(DHD_PKT_GET_FKBPOOL(pkt))))
#define IS_FKB_WMF_UCAST(pkt) ((DHD_PKT_GET_WMF_FKB_UCAST(pkt)))

#define FKB_IS_WMF_UCAST(pkt) (DHD_PKT_GET_WMF_FKB_UCAST(pkt))
#include <dhd_nic_common.h>


/**
 * ------------------------------------------------------------------------------------------------
 *  SECTION: DHD specific NBUFF (SKB|FKB|WKB) Packet Primitives - PKTxyz
 * ------------------------------------------------------------------------------------------------
 */
extern int	nbuff_pkttag_attach(void * osh, void * pkt);
extern void *	nbuff_pkt_get_tag(void *pkt);

#define PKTATTACHTAG(osh, pkt)		nbuff_pkttag_attach((osh), (pkt))

#define DHD_PKT_GET_FLOWID(pkt)		PKTFLOWID(pkt)
#define DHD_PKT_SET_FLOWID(pkt, fid)	PKTSETFLOWID(pkt, fid)

#if !defined(BCM_WKB)
#define DHD_PKT_SET_MAC(pkt, mac)	\
	(bcopy((mac), DHD_PKTTAG_FD((pkt))->mac_address, ETHER_ADDR_LEN))
#define DHD_PKT_GET_MAC(pkt)		((DHD_PKTTAG_FD(pkt))->mac_address)

extern int	dhd_nbuff_attach(void);
extern void	dhd_nbuff_detach(void);
#if defined(DSLCPE) || defined(BCM_NBUFF_WLMCAST)
/* Add nbuff dump output to a buffer */
extern void	dhd_nbuff_dump(void *dhd, void *strb);
#endif /* DSLCPE || BCM_NBUFF_WLMCAST */

#else /* BCM_WKB */

#define DHD_PKT_SET_MAC(pkt, mac)	do { BCM_REFERENCE(pkt); BCM_REFERENCE(mac); } while (0)
#define DHD_PKT_GET_MAC(pkt)		NULL

#define dhd_nbuff_attach()		(0)
#define dhd_nbuff_detach()		do { } while (0)
#define dhd_nbuff_dump(_dhd, _strb)	do { BCM_REFERENCE(_strb); } while (0)

#endif /* BCM_WKB */

/**
 * ------------------------------------------------------------------------------------------------
 * Section: BPM based data buffers
 * ------------------------------------------------------------------------------------------------
 */
#if (defined(CONFIG_BCM_BPM) || defined(CONFIG_BCM_BPM_MODULE))
#if !(defined(BCM_AWL) || defined(DHD_SKB))
#define BCM_NBUFF_PKT_BPM /* Packet data buffers are from BPM pool and uses FKB/WKB */
#include <linux/gbpm.h>
#else /* (defined(BCM_AWL) || defined(DHD_SKB)) */
#include <bpm.h>

#if defined(CC_BPM_SKB_POOL_BUILD) && !defined(BCM_WKB)
#define BCM_NBUFF_PKT_BPM_SKB /* Packet buffers are from BPM pool and uses SKB */
#endif /* CC_BPM_SKB_POOL_BUILD && !BCM_WKB */
#endif /* !(defined(BCM_AWL) || defined(DHD_SKB)) */
#endif /* (CONFIG_BCM_BPM || CONFIG_BCM_BPM_MODULE) */

/* Forward declarations */
struct dhd_pub;
typedef struct dhd_pub dhd_pub_t;

#if defined(BCM_NBUFF_PKT_BPM)
#define DHD_DATABUF_CACHE_MAXBUFS       (128U) /* Multiple of RX_BUF_BURST */

extern int dhd_nbuff_bpm_init(dhd_pub_t * dhd_pub);
extern void dhd_nbuff_bpm_deinit(dhd_pub_t * dhd_pub);
extern void *dhd_databuf_alloc(dhd_pub_t * dhdp);
extern void dhd_databuf_cache_clear(dhd_pub_t * dhdp);
#endif /* BCM_NBUFF_PKT_BPM */

#if defined(BCM_NBUFF_PKT_BPM) || defined(BCM_WKB)
extern struct sk_buff * dhd_xlate_to_skb(dhd_pub_t * dhd_pub, pNBuff_t pNBuff);
#endif /* BCM_NBUFF_PKT_BPM || BCM_WKB */

#if defined(BCM_NBUFF_PKT_BPM_SKB)
extern struct sk_buff *dhd_nbuff_bpm_skb_get(dhd_pub_t *dhdp, int len);
#endif /* BCM_NBUFF_PKT_BPM_SKB */

extern struct dhd_pub *g_dhd_info[];
#if defined(BCM_NBUFF_PKT_BPM)
#define BCM_NBUFF_DHD_RECYCLE_HOOK	1
extern bcm_recycle_key_t g_dhd_nbuff_recycle_key;
#endif /* BCM_NBUFF_PKT_BPM */

#if defined(NBUFF_PKT_CTX)
extern void * dhd_attach_pkt_ctx(osl_t * osh, nbuff_pkt_ctx_t * pkt_ctx,
	NBuffPtrType_t NBuffPtrType);
#endif /* NBUFF_PKT_CTX */

/**
 * XXX: DHD might use different nbuff type in uplink and downlink
 * Eg., in xbow platforms (BCM_AWL), FKB in used in DL whereas SKB is used in UL
 *
 * DHD_NBUFF_PTR_TYPE is valid only for PKTFWD path
 */
#if defined(BCM_WKB)
#define DHD_NBUFF_PTR_TYPE      WKBUFF_PTR
#define PNBUFF_2_DHD_NBUFF      PNBUFF_2_WKBUFF
#elif defined(DHD_SKB)
#define DHD_NBUFF_PTR_TYPE      SKBUFF_PTR
#define PNBUFF_2_DHD_NBUFF      PNBUFF_2_SKBUFF
#else /* ! DHD_SKB */
#define DHD_NBUFF_PTR_TYPE      FKBUFF_PTR
#define PNBUFF_2_DHD_NBUFF      PNBUFF_2_FKBUFF
#endif /* ! DHD_SKB */

#ifdef DHD_DEBUG
void dhd_set_dconpoll(void);
#endif /* DHD_DEBUG */

#define dhd_nbuff_recycle gbpm_recycle_pNBuff

#endif /* BCM_NBUFF */

#endif /* __DHD_NBUFF_H__ */
