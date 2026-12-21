#ifndef __BCM_PKT_LENGTHS_H__
#define __BCM_PKT_LENGTHS_H__

/*TODO: makesure this file compiles when not for linux kernel also */


/* this file is used to define the packet length for All platforms and
   features at a common place */

#define BCM_DCACHE_LINE_LEN     64ul
#define BCM_DCACHE_ALIGN_LEN    63ul

#if defined(__KERNEL__)
#define BCM_DCACHE_ALIGN(len)   ((len + BCM_DCACHE_ALIGN_LEN) & ~BCM_DCACHE_ALIGN_LEN)
#endif /* __KERNEL__ */

#define GREATER(x, y)           (((x) > (y)) ? (x) : (y))

#if defined(L1_CACHE_BYTES)
#if (BCM_DCACHE_LINE_LEN != L1_CACHE_BYTES)
#error "BCM_DCACHE_LINE_LEN != L1_CACHE_BYTES"
#endif
#endif /* L1_CACHE_BYTES */

 /* ############ MAX Packet payload size ############ */

/* define chip dependent jumbo mtu payload max */
#if defined(CONFIG_BCM963158)
#define MAX_JUMBO_MTU_PAYLOAD_SIZE  (4000)  /* restrict by FPM_buf_size 512*8=4k, set to 1k for 8k MTU or 2k for 9k MTU*/
#elif defined(CONFIG_BCM96813)
#define MAX_JUMBO_MTU_PAYLOAD_SIZE  (10240) /* set rdp1 token size from 40 to 320 */
#elif defined(CONFIG_BCM96764) || defined(CONFIG_BCM94918)
#define MAX_JUMBO_MTU_PAYLOAD_SIZE  (9216)
#elif defined(CONFIG_BCM963146)
/* 63146 Runner FW flows don't support 2048 MTU */
#define MAX_JUMBO_MTU_PAYLOAD_SIZE  (2044)
#elif defined(CONFIG_BCM96765) || defined(CONFIG_BCM96766)
#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
#define MAX_JUMBO_MTU_PAYLOAD_SIZE  (9216)
#else
#define MAX_JUMBO_MTU_PAYLOAD_SIZE  (4014)
#endif
#endif /* CONFIG_BCM963158 */

/* Ethernet */
/* Not chip specific but feature specific */
#if defined(CONFIG_BCM_JUMBO_FRAME) && defined(CONFIG_BCM_MAX_MTU_SIZE)
#if defined(MAX_JUMBO_MTU_PAYLOAD_SIZE)
    #if (CONFIG_BCM_MAX_MTU_SIZE > MAX_JUMBO_MTU_PAYLOAD_SIZE)
    #error "ERROR - CONFIG_BCM_MAX_MTU_SIZE > MAX_JUMBO_MTU_PAYLOAD_SIZE"
    #endif
#endif
#define ENET_MAX_MTU_PAYLOAD_SIZE  CONFIG_BCM_MAX_MTU_SIZE
#define ENET_NON_JUMBO_MAX_MTU_PAYLOAD_SIZE  (1500)
#else
#define ENET_MAX_MTU_PAYLOAD_SIZE  (1500)  /* Ethernet Max Payload Size */
#endif

/* XTM */
#if defined(CONFIG_BCM_PON_XRDP)

#define XTM_MAX_MTU_PAYLOAD_SIZE    0

#else /* ! CONFIG_BCM_PON_XRDP */

#if defined(CONFIG_BCM_JUMBO_FRAME)
#if defined(CONFIG_BCM963158)
/* 63158 Runner FW flows don't support 2048 MTU */
#define XTM_MAX_MTU_PAYLOAD_SIZE    2044  /* Ethernet Max Payload Size - mini jumbo */
#else
#define XTM_MAX_MTU_PAYLOAD_SIZE    2048  /* Ethernet Max Payload Size - mini jumbo */
#endif /* 63158 */
#else
#define XTM_MAX_MTU_PAYLOAD_SIZE    1500
#endif
#endif /* ! CONFIG_BCM_PON_XRDP */


/* WLAN */

#define WLAN_MAX_MTU_PAYLOAD_SIZE   (1500)

#if defined(CONFIG_BCM_USER_DEFINED_DEFAULT_MTU)
    #if (CONFIG_BCM_USER_DEFINED_DEFAULT_MTU_SIZE > ENET_MAX_MTU_PAYLOAD_SIZE)
    #error "ERROR - CONFIG_BCM_USER_DEFINED_DEFAULT_MTU_SIZE > ENET_MAX_MTU_PAYLOAD_SIZE"
    #endif
    #if (CONFIG_BCM_USER_DEFINED_DEFAULT_MTU_SIZE > XTM_MAX_MTU_PAYLOAD_SIZE)
    #error "ERROR - CONFIG_BCM_USER_DEFINED_DEFAULT_MTU_SIZE > XTM_MAX_MTU_PAYLOAD_SIZE"
    #endif

    #define BCM_ENET_DEFAULT_MTU_SIZE CONFIG_BCM_USER_DEFINED_DEFAULT_MTU_SIZE
    #define BCM_XTM_DEFAULT_MTU_SIZE  CONFIG_BCM_USER_DEFINED_DEFAULT_MTU_SIZE

#else /* !CONFIG_BCM_USER_DEFINED_DEFAULT_MTU */

    #define BCM_ENET_DEFAULT_MTU_SIZE ENET_MAX_MTU_PAYLOAD_SIZE
    #define BCM_XTM_DEFAULT_MTU_SIZE  XTM_MAX_MTU_PAYLOAD_SIZE

#endif /* !CONFIG_BCM_USER_DEFINED_DEFAULT_MTU */

/* select greater of XTM, WLAN, ENET and use it as MAX payload in system
 * for buffer allocation purpose
 */

/*TODO check if compiler is replacing these checks with a final value, if not
 select the MAX payload manually */

#define BCM_MAX_MTU_PAYLOAD_SIZE    \
    GREATER(GREATER(ENET_MAX_MTU_PAYLOAD_SIZE, XTM_MAX_MTU_PAYLOAD_SIZE), WLAN_MAX_MTU_PAYLOAD_SIZE)


/* ############ space needed for L2 header ############ */
#ifndef ENET_MAX_MTU_EXTRA_SIZE
#define ENET_MAX_MTU_EXTRA_SIZE     (32)
/* L2 header can include DA(6), SA(6), ethtype(2), multiple tags(n*4) (vlan, broadcom), FCS(4),
   or PPP header,  reserve 32 bytes */
#endif

/*select greater value*/
#define BCM_MAX_MTU_EXTRA_SIZE    ENET_MAX_MTU_EXTRA_SIZE

/* ############ Total length used for packets ############ */
/* Align this to 64 bytes as Iudma may overwite, some bytes if not 64 byte aligned , bug in iudma */
/* Payload ignores the headroom in the BPM buffer otherwise it could be reduced.
 * It could be set to 1856 so that the headroom in the BPM buffer would be used.
 * But to keep things simple and safe, max pkt len is assigned to PKTBUFSZ from
 * linux_osl.h
 */
 #if defined(CONFIG_BCM_WKB)
 #define BCM_PKT_WLAN_DHD_RX_PYLD_BYTES  (1792) /* 1536+256=1792, As per swarm review 603573 discussion */
 #else
 #define BCM_PKT_WLAN_DHD_RX_PYLD_BYTES  (1728) /* 2048-320=1728, As per swarm review 603573 discussion */
 #endif
 #define BCM_PKT_WLAN_NIC_RX_PYLD_BYTES  (2048)
 #define BCM_PKT_WLAN_RX_PYLD_BYTES  (GREATER(BCM_PKT_WLAN_DHD_RX_PYLD_BYTES, BCM_PKT_WLAN_NIC_RX_PYLD_BYTES))

#define BCM_MAX_PKT_LEN             \
    GREATER(BCM_PKT_WLAN_RX_PYLD_BYTES, BCM_DCACHE_ALIGN(BCM_MAX_MTU_EXTRA_SIZE + BCM_MAX_MTU_PAYLOAD_SIZE))

#if defined(CONFIG_BCM963158)
#define BCM_MAX_PKT_LEN_MTU_BASED   \
    (BCM_MAX_MTU_EXTRA_SIZE + BCM_MAX_MTU_PAYLOAD_SIZE + 4)  // runner + SF2 has 4 byte BRCM Tag
#else
#define BCM_MAX_PKT_LEN_MTU_BASED   \
    (BCM_MAX_MTU_EXTRA_SIZE + BCM_MAX_MTU_PAYLOAD_SIZE)
#endif


#if defined(__KERNEL__)
/**
 * ----------------------------------------------------------------------------
 *  SECTION: BPM Layout buffer offsets and lengths
 *
 *  BPM/MPM buffer Layout:
 *
 *  |BCM_PKT_CTXT_BYTES|BCM_PKT_HEADROOM|BCM_PKT_PYLD_BYTES|BCM_SKB_TAILROOM|BCM_SKB_SHAREDINFO
 *             |<-FKB->|<-TLM->|        | BCM_MAX_PKT_LEN  |
 *  |<---     WKB  --->|
 *
 *  |<---  64/256  --->|<---    256  -->|<---    2048  --->|<---   64   --->|<---  256/384 --->
 *
 *  |<-------------------------- NO_WKB: 2688/2816 WKB: 2880/3008 ---------------------------->
 *
 *  ^                  ^                ^                  ^                ^
 *  |                  |                |                  |                |
 *  |                  |                |                  |                |
 * pFkb         ^     pHead            pData              pTail            pShinfo
 *  |           |      |                |                  |                |
 * pWkb        pFkb    |                |                  |                |
 *  |                  |                |                  |                |
 *  |               skb:head         skb:data           skb:tail         skb:end
 *  |                  |                |                                   |
 *  |                  |                |                                   |
 * pStart             pTlm            "pBuf"                               pEnd
 *
 * Note:
 * - BPM (SW) pools maintains pBuf (pData) pointers and not pStart.
 * - Packet Context Bytes:
 *    64 Bytes: For FKB when WKB is disabled
 *   256 Bytes: For WKB when WKB is enabled and FKB overlap WKB region
 * - SKB Sharedinfo size is dependent on platform type (32bit vs 64bit)
 * ----------------------------------------------------------------------------
 */

/* ############ space needed for Packet Context ############ */

/* ------------- space needed for FKB/WKB -----------------  */
#if defined(CONFIG_BCM_WKB)
#define BCM_PKT_WKB_OFFSET          0
#define BCM_PKT_WKB_BYTES           256

/* FKB region overlap WKB region */
#define BCM_PKT_FKB_BYTES           64
#define BCM_PKT_FKB_OFFSET          (BCM_PKT_WKB_BYTES - BCM_PKT_FKB_BYTES)

#else /* ! CONFIG_BCM_WKB */

#define BCM_PKT_WKB_OFFSET          0
#define BCM_PKT_WKB_BYTES           0

#define BCM_PKT_FKB_BYTES           64
#define BCM_PKT_FKB_OFFSET          0
#endif /* ! CONFIG_BCM_WKB */

#define BCM_PKT_CTXT_OFFSET         BCM_PKT_WKB_OFFSET
#define BCM_PKT_CTXT_BYTES          GREATER(BCM_PKT_WKB_BYTES, BCM_PKT_FKB_BYTES)


/* ############ space needed for headroom in the packet ############ */

/**
 * Headroom is needed for WLAN header for ENET,XTM,XPON,WLAN <==> WLAN traffic
 *
 * NOTE:
 * - The numbers provided are only for reference and may vary based on platform/configuration.
 * - Lot of contiguous regions are present in the Headroom,
 *   developers should make sure to avoid overlapping (like WLAN Headers, RCH, PCAP and Telemetry).
 * - Headroom can be optimized based on platform (e.g., reduce if RCH not needed)
 */

/* Following is the tunable to control Headroom region size */
/* We can increase this if more space needed for datapath protocol headers
 * but it directly affects some NP hardware configuration
 * So, review HW profiles and buffer configuration before changing it
 */
#define BCM_PKT_HEADROOM_OFFSET     (BCM_PKT_CTXT_OFFSET + BCM_PKT_CTXT_BYTES)
#define BCM_PKT_HEADROOM            BCM_DCACHE_ALIGN(256)

/* ------------- WLAN Headroom --------------
 * WLAN needs Headroom to carry Statuses and 802.11 Headers
 *
 * DHD:
 * - Downlink: Total < 160 Bytes
 *   - Variable < 16 Bytes: Misc (LLC, GTK); Begins at Payload start and moves towards Headroom
 *   - 128 Bytes: For PCAP; Begins at Misc start and moves towards Headroom
 *   - Accelerated path (DoR) allocates 320 Bytes
 *
 * - Uplink: Total 200 Bytes
 *   -  72 Bytes: RCH; Begins at Payload start and moves towards Headroom
 *   - 128 Bytes: For PCAP; Begins at RCH start and moves towards Headroom
 *
 * NIC:
 * - Downlink: Total 128 Bytes
 *   - 96 Bytes: PSM TxD + WLAN headers; Begins at Payload start and moves towards Headroom
 *   - 32 Bytes: Future-use
 *
 * - Uplink: Total 216 Bytes
 *   - 132 Bytes: WLAN Headers and Statuses; Begins at Headroom offset and moves towards Payload
 *   -  72 Bytes: RCH; Begins at Payload start and moves towards Headroom
 *   -  12 Bytes: Future-use
 */

/* Following Macros are applicable only for NIC mode */
#define BCM_PKT_WLAN_HDRM_TX        128
#define BCM_PKT_WLAN_HDRM_RX        216
#define BCM_PKT_WLAN_HDRM           GREATER(BCM_PKT_WLAN_HDRM_RX, BCM_PKT_WLAN_HDRM_TX)
static_assert(BCM_PKT_WLAN_HDRM <= BCM_PKT_HEADROOM);

/* ------------- Datapath Protocol Headers -------------- */
#define XTM_BONDING_HEADROOM        48
#define GRE_HDR_LEN                 16
/* WLAN_RX is not considered for datapath protocol */
#define BCM_PKT_DP_PROTO_HDRM       (BCM_PKT_HEADROOM - BCM_PKT_WLAN_HDRM_TX)
static_assert(GRE_HDR_LEN <= BCM_PKT_DP_PROTO_HDRM);

/* -------------  Telemetry --------------
 * Telemetry is placed at start of Headroom and doesn't hava a separate region.
 * WLAN driver and Telemetry might use the Headroom region simultaneously
 * Developer has to make sure the WLAN D11 headers and Telemtry doesn't overlap
 */
#define BCM_PKT_TLM_OFFSET          BCM_PKT_HEADROOM_OFFSET
#define BCM_PKT_TLM_BYTES           64
static_assert(BCM_PKT_TLM_BYTES <= BCM_PKT_DP_PROTO_HDRM);


/* ############ space needed for Packet Payload ############ */
#define BCM_PKT_PYLD_OFFSET         (BCM_PKT_HEADROOM_OFFSET + BCM_PKT_HEADROOM)
#define BCM_PKT_PYLD_BYTES          BCM_MAX_PKT_LEN


/* ############ space needed for Tailroom in the packet ############ */
#define BCM_PKT_TAILROOM_OFFSET     (BCM_PKT_PYLD_OFFSET + BCM_PKT_PYLD_BYTES)
/* ----------- space needed for skb tailroom ---------- */
#define BCM_SKB_TAILROOM            BCM_DCACHE_ALIGN(32)

/* ----------- space needed for skb_shared_info ---------- */
#define BCM_SKB_END_OFFSET          (BCM_PKT_TAILROOM_OFFSET + BCM_SKB_TAILROOM)
#define BCM_SKB_SHAREDINFO          BCM_DCACHE_ALIGN(sizeof(struct skb_shared_info))

#define BCM_PKT_TAILROOM            (BCM_SKB_TAILROOM + BCM_SKB_SHAREDINFO)


/* ### Total buf size i.e BCM_PKT_PYLD_BYTES + metadata(fkb,skb_sharedinfo etc..) ### */
#define BCM_PKTBUF_SIZE             (BCM_PKT_CTXT_BYTES +       \
                                    BCM_PKT_HEADROOM +          \
                                    BCM_PKT_PYLD_BYTES +        \
                                    BCM_PKT_TAILROOM)

/* pStart to pXyz conversion */
#define BCM_PSTART_TO_PWKBUFF(start)    ((wkbuff_t *)((uint8_t *)(start) + BCM_PKT_WKB_OFFSET))
#define BCM_PWKBUFF_TO_PSTART(pWkb)     ((uint8_t *)(pWkb) - BCM_PKT_WKB_OFFSET)

#define BCM_PSTART_TO_PFKBUFF(start)    ((FkBuff_t *)((uint8_t *)(start) + BCM_PKT_FKB_OFFSET))
#define BCM_PFKBUFF_TO_PSTART(pFkb)     ((uint8_t *)(pFkb) - BCM_PKT_FKB_OFFSET)

#define BCM_PSTART_TO_PHEAD(start)      ((uint8_t *)(start) + BCM_PKT_HEADROOM_OFFSET)
#define BCM_PHEAD_TO_PSTART(head)       ((uint8_t *)(head) - BCM_PKT_HEADROOM_OFFSET)

#define BCM_PSTART_TO_PTLM(start)       ((uint8_t *)(start) + BCM_PKT_TLM_OFFSET)
#define BCM_PTLM_TO_PSTART(pTlm)        ((uint8_t *)(pTlm) - BCM_PKT_TLM_OFFSET)

#define BCM_PSTART_TO_PDATA(start)      ((uint8_t *)(start) + BCM_PKT_PYLD_OFFSET)
#define BCM_PDATA_TO_PSTART(data)       ((uint8_t *)(data) - BCM_PKT_PYLD_OFFSET)

/* SHINFO/skb::end offset is only valid for fixed size buffer allocated from SW BPM.
 * HW (MPM) or LCL (wkbuff.c) buffers can have variable payload
 */
#define BCM_PSTART_TO_PSHINFO(start)    \
        ((struct skb_shared_info *)((uint8_t *)(start) + BCM_SKB_END_OFFSET))
#define BCM_PSHINFO_TO_PSTART(shinfo)   ((uint8_t *)(shinfo) - BCM_SKB_END_OFFSET)

/* All other sub-regions offsets will be adjusted wrt pStart */
/* Eg. pHead to pData = pHead to pStart to pData */

#define BCM_PWKBUFF_TO_PHEAD(pWkb)      BCM_PSTART_TO_PHEAD(BCM_PWKBUFF_TO_PSTART(pWkb))
#define BCM_PHEAD_TO_PWKBUFF(head)      BCM_PSTART_TO_PWKBUFF(BCM_PHEAD_TO_PSTART(head))

#define BCM_PWKBUFF_TO_PDATA(pWkb)      BCM_PSTART_TO_PDATA(BCM_PWKBUFF_TO_PSTART(pWkb))
#define BCM_PDATA_TO_PWKBUFF(data)      BCM_PSTART_TO_PWKBUFF(BCM_PDATA_TO_PSTART(data))

#define BCM_PWKBUFF_TO_PSHINFO(pWkb)    BCM_PSTART_TO_PSHINFO(BCM_PWKBUFF_TO_PSTART(pWkb))
#define BCM_PSHINFO_TO_PWKBUFF(shinfo)  BCM_PSTART_TO_PWKBUFF(BCM_PSHINFO_TO_PSTART(shinfo))

#define BCM_PFKBUFF_TO_PHEAD(pFkb)      BCM_PSTART_TO_PHEAD(BCM_PFKBUFF_TO_PSTART(pFkb))
#define BCM_PHEAD_TO_PFKBUFF(data)      BCM_PSTART_TO_PFKBUFF(BCM_PHEAD_TO_PSTART(data))

#define BCM_PFKBUFF_TO_PDATA(pFkb)      BCM_PSTART_TO_PDATA(BCM_PFKBUFF_TO_PSTART(pFkb))
#define BCM_PDATA_TO_PFKBUFF(data)      BCM_PSTART_TO_PFKBUFF(BCM_PDATA_TO_PSTART(data))

#define BCM_PHEAD_TO_PDATA(head)        BCM_PSTART_TO_PDATA(BCM_PHEAD_TO_PSTART(head))
#define BCM_PDATA_TO_PHEAD(data)        BCM_PSTART_TO_PHEAD(BCM_PDATA_TO_PSTART(data))

#define BCM_PDATA_TO_PSHINFO(data)      BCM_PSTART_TO_PSHINFO(BCM_PDATA_TO_PSTART(data))
#define BCM_PSHINFO_TO_PDATA(shinfo)    BCM_PSTART_TO_PDATA(BCM_PSHINFO_TO_PSTART(shinfo))

#define BCM_PKTBUF_OVERHEAD            ((BCM_PKTBUF_SIZE) - (BCM_PKT_PYLD_BYTES))
#if defined(CONFIG_BCM_JUMBO_FRAME)
#define BCM_TYPICAL_PKT_SIZE            (ENET_NON_JUMBO_MAX_MTU_PAYLOAD_SIZE + ENET_MAX_MTU_EXTRA_SIZE)
#else
#define BCM_TYPICAL_PKT_SIZE            (ENET_MAX_MTU_PAYLOAD_SIZE + ENET_MAX_MTU_EXTRA_SIZE)
#endif
#define BCM_TYPICAL_PKT_SIZE_WITH_OVERHEAD            (BCM_TYPICAL_PKT_SIZE + BCM_PKTBUF_OVERHEAD)
#define BCM_ENET_MIN_PKT_LEN ENET_MIN_MTU_SIZE
#define BCM_ENET_MIN_PKT_LEN_WITH_OVERHEAD (BCM_ENET_MIN_PKT_LEN + BCM_PKTBUF_OVERHEAD)
#define BCM_1024_OVERHEAD_PKT_LEN (1024 + BCM_PKTBUF_OVERHEAD)
#define BCM_512_OVERHEAD_PKT_LEN (512 + BCM_PKTBUF_OVERHEAD)
#endif /* __KERNEL__ */

/* Constant offset of skb_shared_info from pData in a BPM managed buffer */
#define BCM_PDATA_TO_PEND_OFFSET        \
    BCM_DCACHE_ALIGN(BCM_MAX_PKT_LEN + BCM_SKB_TAILROOM)


/* ############ other common defines ############ */

#define ENET_MIN_MTU_SIZE               60            /* Without FCS */
#define ENET_MIN_MTU_SIZE_EXT_SWITCH    64            /* Without FCS */
#define ENET_MAX_MTU_SIZE               (ENET_MAX_MTU_PAYLOAD_SIZE + ENET_MAX_MTU_EXTRA_SIZE)

#if defined(__KERNEL__)
#define BCM_SKB_ALIGNED_SIZE            ((sizeof(struct sk_buff) + 0x0f) & ~0x0f)
#endif

#if defined(CONFIG_CPU_RX_FROM_XPM) || defined(CONFIG_BCM_MPM_MULTIPLE_POOL)
/* Here pktbuf doesnt follow BPM/MPM buffer layout and it will be of variable
 * length based on recieved packet length */
#define CC_VARIABLE_LENGTH_PKTBUF
#endif /* CONFIG_CPU_RX_FROM_XPM */

#if defined(__KERNEL__)
/* -- Helper macros for DHD/NIC offload to Network Process (Runner/Crossbow) ------
 *
 * Buffer size requirement for RxPost Buffers for DHD/NIC 
 * Type of platforms to consider
 * (1) Network Processor sends the packets to host in hardware (MPM/FPM) buffers
 *     --- XRDP  w/o CONFIG_BCM_RUNNER_FEED_RING_SUPPORT and 
 *     --- Crossbow (676x/677x)
 * (2) Network Processor copies the packets to host/BPM buffers
 *     --- GEN4/GEN6/XRDP w/ CONFIG_BCM_RUNNER_FEED_RING_SUPPORT
 * (3) Platforms that always works on BPM buffers
 *     --- Archer
 *
 * Rules:
 * - RxPost buffers are sent to host for flow-miss => follow the full packet layout
 * - RxPost buffers are copied to host/BPM buffer for flow-miss => Reduced packet layout
 *          - DHD : No FKB/WKB, TLRM, SHINFO (Only headroom and payload=1536)
 *          - NIC : No TLRM, SHINF (Only Context, headroom and payload=WLAN_RX_PYLD_BYTES)
 * - RxPost buffers are BPM buffers => Same layout as BPM
 */

#if (defined(CONFIG_BCM_XRDP) && !defined(CONFIG_BCM_RUNNER_FEED_RING_SUPPORT)) \
    || defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
#define BCM_WLAN_RX_BUF_SIZE_DHD    (BCM_PKT_CTXT_BYTES +           \
                                    BCM_PKT_HEADROOM +              \
                                    BCM_PKT_WLAN_DHD_RX_PYLD_BYTES +    \
                                    BCM_PKT_TAILROOM)
#define BCM_WLAN_RX_BUF_SIZE_NIC    (BCM_PKT_CTXT_BYTES +           \
                                    BCM_PKT_HEADROOM +              \
                                    BCM_PKT_WLAN_NIC_RX_PYLD_BYTES +    \
                                    BCM_PKT_TAILROOM)
#elif defined(CONFIG_BCM_XRDP) && defined(CONFIG_BCM_RUNNER_FEED_RING_SUPPORT) 
#define BCM_WLAN_RX_BUF_SIZE_DHD    (BCM_PKT_HEADROOM +             \
                                    BCM_PKT_WLAN_DHD_RX_PYLD_BYTES) 
#define BCM_WLAN_RX_BUF_SIZE_NIC    (BCM_PKT_CTXT_BYTES +           \
                                    BCM_PKT_HEADROOM +              \
                                    BCM_PKT_WLAN_NIC_RX_PYLD_BYTES)
#elif defined(CONFIG_BCM_ARCHER) || defined(CONFIG_BCM_ARCHER_MODULE)
#define BCM_WLAN_RX_BUF_SIZE_DHD    BCM_PKTBUF_SIZE
#define BCM_WLAN_RX_BUF_SIZE_NIC    BCM_PKTBUF_SIZE
#elif defined(CONFIG_BRCM_IKOS) /* Added to avoid compilation errors for IKOS builds */
#define BCM_WLAN_RX_BUF_SIZE_DHD    BCM_PKTBUF_SIZE
#define BCM_WLAN_RX_BUF_SIZE_NIC    BCM_PKTBUF_SIZE
#elif defined(CONFIG_BCM96775) /* Added to avoid compilation errors for 6775 without Crossbow builds */
#define BCM_WLAN_RX_BUF_SIZE_DHD    BCM_PKTBUF_SIZE
#define BCM_WLAN_RX_BUF_SIZE_NIC    BCM_PKTBUF_SIZE
#elif !(BCM_WKB_LITE)
#error "Invalid platform, neither XPM, Crossbow, Archer or XRDP defined"
#endif
#endif /* __KERNEL__ */
#endif /* __BCM_PKT_LENGTHS_H__ */
