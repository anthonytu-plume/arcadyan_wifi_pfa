/*
* <:copyright-BRCM:2014:proprietary:standard
*
*    Copyright (c) 2014 Broadcom
*    All Rights Reserved
*
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*
*  Except as expressly set forth in the Authorized License,
*
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
*
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
*
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
* :>
*/


#include "bdmf_errno.h"
#include "rdd.h"
#include "rdd_data_structures_auto.h"
#include "XRDP_AG.h"
#include "rdd_spdsvc.h"
#include "rdp_drv_rnr.h"
#include "rdp_drv_xpm.h"
#include "rdd_cpu_tx.h"
#include "rdd_ag_cpu_rx.h"
#include "rdd_ag_spdsvc_gen.h"
#ifndef RDP_SIM
#include <linux/math64.h>
#endif
#include "rdp_drv_dhd.h"

#ifdef CONFIG_BCM_SPDSVC_SUPPORT

/*
 * rdd_spdsvc.c
 */


#define SPDSVC_ETH_IFG                                                  20 /* bytes */
#define SPDSVC_ETH_CRC_LEN                                              4  /* bytes */
#define SPDSVC_ETH_OVERHEAD                                             (SPDSVC_ETH_CRC_LEN + SPDSVC_ETH_IFG) /* bytes */
                                                                        /* Ethernet packet + 2 VLAN Tags + PPPoE + Overhead */
#define SPDSVC_BUCKET_SIZE_MIN                                          (1514 + 8 + 8 + SPDSVC_ETH_OVERHEAD) /* bytes */

#if defined(BCM_PON_XRDP)
#define SPDSVC_TIMEOUT_MS_BEFORE_RELEASE                                 200
#else
#define SPDSVC_TIMEOUT_MS_BEFORE_RELEASE                                 2000
#endif
#define SPDSVC_TIMEOUT_MS_AFTER_TX                                       20 /* number of timer iterations left after TX task queued PD to BBH_TX */

#define SPDSVC_CLEANUP_TIMER_DURATION_MS                                10
#if defined(BCM_DSL_XRDP)
#define SPDSVC_ITERS_AFTER_TX                                           (SPDSVC_TIMEOUT_MS_AFTER_TX/SPDSVC_CLEANUP_TIMER_DURATION_MS)
#endif

#define SPDSVC_ITERS_BEFORE_RELEASE                                     (SPDSVC_TIMEOUT_MS_BEFORE_RELEASE/SPDSVC_CLEANUP_TIMER_DURATION_MS)

#if (CHIP_VER < RDP_GEN_100) 
#define SPDSVC_DHD_GEN_ENABLE                                           1
#else
#define SPDSVC_DHD_GEN_ENABLE                                           0
#endif


/* Uncomment the following line to enable debug prints */
/* #define SPDSVC_DEBUG */
#ifdef SPDSVC_DEBUG
#define SPDSVC_DBG(fmt, args...)   bdmf_print("%s#%d " fmt, __FUNCTION__, __LINE__, ## args)
#else
#define SPDSVC_DBG(fmt, args...)
#endif

#define CMD_STREAM                   "STREAM........."
#define CMD_STREAM_LENGTH            15

/* Speed service control block */
static struct spdsvc_control_block
{
    uint32_t kbps;
    uint32_t mbs;
    uint32_t copies;
    uint32_t total_length;      /* Total stream packet length including overhead */
    bdmf_timer_t timer;         /* Timer used to release sysb when generation is finished */
    pbuf_t pbuf;
    int iters_before_release;   /* Number of timer iterations left before sysb release after copies becomes 0 (queued to QM) */
    int gen_initialized;
    int radio_idx;
#if (CHIP_VER < RDP_GEN_100)
    DHD_SPDSVC_QM_DESCRIPTOR_STRUCT dhd_pd;
#endif

#if defined(BCM63158)
    /* abs tx counters of each interface */
    uint8_t  ae2p5_tx_abs;
    uint8_t  ae10_tx_abs;
    uint32_t dsl_tx_abs;
    uint32_t pon_tx_abs;
    uint32_t ds_tx_abs;
#endif

} gen_control_block;

static inline uint32_t _rdd_spdsvc_kbps_to_tokens(uint32_t kbps)
{
    uint64_t tmp_bps = 1000 * (uint64_t)((kbps + 7) / 8);

    do_div(tmp_bps, SPDSVC_TIMER_HZ);
    return (uint32_t)tmp_bps;
}

/* The generator refills the bucket by "tokens" every timer period and clamps the
 * result to the returned bucket size -- spdsvc_gen_streams_bucket_send() for the
 * C firmware, PUSH_BUCKET_BUDGET in fw/asm/spdsvc_macros.h for 4GEN assembly.
 * To be lossless the bucket must hold one refill *plus* one whole packet:
 *
 *     bucket_size >= tokens + packet_size
 *
 * Otherwise credit is discarded every period and the achieved rate saturates at
 * floor(bucket_size / packet_size) packets per period, below the requested kbps.
 * Callers may pass an mbs that is too small for the packet size in use -- e.g.
 * RDPA_UDPSPDTEST_DEF_MBS (2000) only ever covered a 1514-byte frame, which
 * locked a 1Gbps jumbo request to 1 packet/100us = ~640Mbps -- so enforce the
 * invariant here rather than trusting each caller. */
static inline uint32_t _rdd_spdsvc_mbs_to_bucket_size(uint32_t mbs, uint32_t tokens, uint32_t packet_size)
{
    uint32_t bucket_size = mbs + tokens;

    if (bucket_size < tokens + packet_size)
        bucket_size = tokens + packet_size;

    if (bucket_size < SPDSVC_BUCKET_SIZE_MIN)
        bucket_size = SPDSVC_BUCKET_SIZE_MIN;

    return bucket_size;
}

static inline int _rdd_spdsvc_is_running(void)
{
    return (gen_control_block.gen_initialized && ((gen_control_block.pbuf.length != 0) || gen_control_block.radio_idx >= 0));
}


/* Timer that checks whether generation has finished and
 * releases sysb when yes.
 */
#if (CHIP_VER < RDP_GEN_100) /* Not supported for CRDP */
static void _rdd_spdsvc_gen_timer_cb(bdmf_timer_t *timer, unsigned long priv)
{
    uint32_t copies = 0, contd = 1;
#if SPDSVC_DHD_GEN_ENABLE
    uint32_t tx_complete = 0, post_drop;
#endif
#if defined(BCM63158)
    uint8_t  us_tm_core = get_runner_idx(us_tm_runner_image);
    uint8_t  ds_tm_core = get_runner_idx(ds_tm_runner_image);
#endif

    if (gen_control_block.radio_idx < 0 && !gen_control_block.pbuf.length)
        return;

    RDD_SPDSVC_GEN_PARAMS_TOTAL_COPIES_READ_CORE(copies, RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0, get_runner_idx(spdsvc_gen_runner_image));

    /* Generation still running ? */
    if (copies)
    {
        bdmf_timer_start(timer, bdmf_ms_to_ticks(SPDSVC_CLEANUP_TIMER_DURATION_MS));
        return;
    }

    /* all packets generation has been queued to TM, now track when the transmission is done */
    /* transmission tracking is only for non WIFI DHD interfaces and is tracked on BCM63158 */
#if defined(BCM63158)
    if (gen_control_block.pbuf.length)
    {
        uint32_t tx_packets, us_tx, ds_tx;
        uint32_t tx_dropped;

        uint32_t i, tx_abs, bbh_id;

        US_TM_DSL_BBH_TX_ABS_COUNTER_TABLE_STRUCT *dsl_tx_abs = RDD_US_TM_DSL_BBH_TX_ABS_COUNTER_TABLE_PTR(us_tm_core);
        US_TM_PON_BBH_TX_ABS_COUNTER_TABLE_STRUCT *pon_tx_abs = RDD_US_TM_PON_BBH_TX_ABS_COUNTER_TABLE_PTR(us_tm_core);
        US_TM_AE10_BBH_TX_ABS_COUNTER_TABLE_STRUCT *ae10_tx_abs = RDD_US_TM_AE10_BBH_TX_ABS_COUNTER_TABLE_PTR(us_tm_core);
        US_TM_AE2P5_BBH_TX_ABS_COUNTER_TABLE_STRUCT *ae2p5_tx_abs = RDD_US_TM_AE2P5_BBH_TX_ABS_COUNTER_TABLE_PTR(us_tm_core);
        DS_TM_BBH_TX_ABS_COUNTER_TABLE_STRUCT *ds_tx_abs = RDD_DS_TM_BBH_TX_ABS_COUNTER_TABLE_PTR(ds_tm_core);
        SPDSVC_BBH_TX_PARAMS_STRUCT *us_params;
        SPDSVC_BBH_TX_PARAMS_STRUCT *ds_params;

        RDD_SPDSVC_GEN_PARAMS_TX_PACKETS_READ_G(tx_packets, RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);
        RDD_SPDSVC_GEN_PARAMS_TX_DROPPED_READ_G(tx_dropped, RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);

        /* BBH ABS TX counters is only 6 bit */
        tx_packets = tx_packets - tx_dropped;
        us_params = &(RDD_SPDSVC_BBH_TX_PARAMS_TABLE_PTR(us_tm_core))->entry;
        RDD_SPDSVC_BBH_TX_PARAMS_SPDSVC_SENT_READ(us_tx, us_params);

        ds_params = &(RDD_SPDSVC_BBH_TX_PARAMS_TABLE_PTR(ds_tm_core))->entry;
        RDD_SPDSVC_BBH_TX_PARAMS_SPDSVC_SENT_READ(ds_tx, ds_params);

        if ((us_tx == tx_packets) || (ds_tx == tx_packets))
        {
            RDD_SPDSVC_BBH_TX_PARAMS_PROCESSING_TX_PD_3_WRITE_G(0, RDD_SPDSVC_BBH_TX_PARAMS_TABLE_ADDRESS_ARR, 0);

            if ((SPDSVC_ITERS_BEFORE_RELEASE - gen_control_block.iters_before_release) > SPDSVC_ITERS_AFTER_TX)
            {
                /* in case of the wrong tracking (abs host buffers being used other than spdsvc, make sure we release soon */
                gen_control_block.iters_before_release = (SPDSVC_ITERS_BEFORE_RELEASE - SPDSVC_ITERS_AFTER_TX);
            }
        }

        /* the following counters will only work IF speed service is the only sender of absolute host buffers */
        if (us_tx == tx_packets)
        {
            /* check which interface speed service was sent out */
            RDD_SPDSVC_BBH_TX_PARAMS_SPDSVC_BBH_ID_READ(bbh_id, us_params);
            if (bbh_id == BB_ID_TX_2P5)
            {
                bdmf_trace("AE2P5 counter 0x%x\n", ae2p5_tx_abs->entry.bits);
                tx_abs = gen_control_block.ae2p5_tx_abs + us_tx;
                if ((tx_abs & 0x3F) == (ae2p5_tx_abs->entry.bits & 0x3F))
                {
                    contd = 0;
                }
            }
            else if (bbh_id == BB_ID_TX_10G)
            {
                bdmf_trace("AE10 counter 0x%x\n", ae10_tx_abs->entry.bits);
                tx_abs = gen_control_block.ae10_tx_abs + us_tx;
                if ((tx_abs & 0x3F) == (ae10_tx_abs->entry.bits & 0x3F))
                {
                    contd = 0;
                }
            }
            else if (bbh_id == BB_ID_TX_DSL)
            {
                tx_abs = gen_control_block.dsl_tx_abs + us_tx;
                us_tx = 0;
                for (i = 0; i < RDD_US_TM_DSL_BBH_TX_ABS_COUNTER_TABLE_SIZE; i++)
                {
                    us_tx += dsl_tx_abs->entry[i].bits;
                }

                bdmf_trace("DSL counter 0x%x\n", dsl_tx_abs->entry[0].bits);
                if ((tx_abs & 0x3F) == (us_tx & 0x3F))
                {
                    contd = 0;
                }
            }
            else if (bbh_id == BB_ID_TX_PON)
            {
                tx_abs = gen_control_block.pon_tx_abs + us_tx;
                us_tx = 0;
                for (i = 0; i < RDD_US_TM_PON_BBH_TX_ABS_COUNTER_TABLE_SIZE; i++)
                {
                    us_tx += pon_tx_abs->entry[i].bits;
                }
                if ((tx_abs & 0x3F) == (us_tx & 0x3F))
                {
                    contd = 0;
                }
            }
            else
            {
                BDMF_TRACE_ERR("unknown BB_ID 0x%x\n", bbh_id);
            }
        }
        else if (ds_tx == tx_packets)
        {
            bdmf_trace("ds 0x%x + 0x%x\n", ds_tx_abs->entry[0].bits, ds_tx_abs->entry[1].bits);

            tx_abs = gen_control_block.ds_tx_abs + ds_tx;
            ds_tx = 0;
            for (i = 0; i < RDD_DS_TM_BBH_TX_ABS_COUNTER_TABLE_SIZE; i++)
            {
                ds_tx += ds_tx_abs->entry[i].bits;
            }
            if ((tx_abs & 0x3F) == (ds_tx & 0x3F))
            {
                contd = 0;
            }
        }
    }
#endif

    /* Finished transmitting. Wait a bit to let queued packets exit */
    if ((contd == 1) && (gen_control_block.iters_before_release++ < SPDSVC_ITERS_BEFORE_RELEASE))
    {
        bdmf_timer_start(timer, bdmf_ms_to_ticks(SPDSVC_CLEANUP_TIMER_DURATION_MS));
        return;
    }

#if SPDSVC_DHD_GEN_ENABLE
    if (gen_control_block.radio_idx >= 0)
    {
        uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};

        drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_SPDSVC_TX_DROPS_0 + gen_control_block.radio_idx, cntr_arr);
        post_drop = (uint32_t)cntr_arr[0];

        gen_control_block.radio_idx = -1;

        RDD_SPDSVC_WLAN_GEN_PARAMS_COMPLETE_TRACKED_READ_CORE(tx_complete, RDD_SPDSVC_WLAN_GEN_PARAMS_TABLE_ADDRESS_ARR, 0, get_runner_idx(dhd_complete_runner_image));

        bdmf_trace("copies %d tx_complete %d post_drop %d\n", gen_control_block.copies, tx_complete, post_drop);

        if (gen_control_block.copies != (tx_complete + post_drop))
        {
            BDMF_TRACE_ERR("WLAN spdsvc generation packet lost? copies %d complete %d dropped %d\n", gen_control_block.copies, tx_complete, post_drop);
        }
    }
#endif
    /* RDD_SPDSVC_GEN_PARAMS_PROCESSING_TX_PD_3_WRITE_G(0, RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0); */

    if (gen_control_block.pbuf.sysb)
    {
        /* Clear buffer address word in PD. This is the address TX_ABS_RECYCLE task
         * compares with to identify speed service PDs dropped by QM
         */
        bdmf_sysb_free(gen_control_block.pbuf.sysb);
        gen_control_block.pbuf.sysb = NULL;
    }
    gen_control_block.pbuf.length = 0;
    gen_control_block.pbuf.fpm_bn = 0;
}
#endif

bdmf_error_t rdd_spdsvc_gen_config(uint32_t kbps,
                                 uint32_t mbs,
                                 uint32_t copies,
                                 uint32_t total_length,
                                 uint32_t test_time_ms)
{
    gen_control_block.radio_idx = -1;
    if (_rdd_spdsvc_is_running())
    {
        BDMF_TRACE_RET(BDMF_ERR_ALREADY, "Can't reconfigure speed service while running.\n");
    }
    gen_control_block.copies = copies;
    gen_control_block.kbps = kbps;
    gen_control_block.mbs = mbs;
    gen_control_block.total_length = total_length;

    return BDMF_ERR_OK;
}

bdmf_error_t rdd_spdsvc_get_tx_result(uint8_t *running_p,
                                      uint32_t *tx_packets_p,
                                      uint32_t *tx_discards_p)
{
    uint32_t tx_packets = 0;
    uint32_t tx_dropped = 0;
    uint8_t core_index = get_runner_idx(spdsvc_gen_runner_image);

    RDD_SPDSVC_GEN_PARAMS_TX_PACKETS_READ_CORE(tx_packets, RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0, core_index);
    RDD_SPDSVC_GEN_PARAMS_TX_DROPPED_READ_CORE(tx_dropped, RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0, core_index);

    *running_p = _rdd_spdsvc_is_running();
    *tx_discards_p = tx_dropped;
    *tx_packets_p = tx_packets - tx_dropped;

    return BDMF_ERR_OK;
}

void rdd_spdsvc_gen_params_init(uint32_t kbps, uint32_t mbs, uint32_t total_length,
    uint32_t copies)
{
    uint32_t tokens;
    uint32_t bucket_size;
#if defined(RDP_UFC)
    rdd_udpspdt_tx_params_t params = {};
#endif
    tokens = _rdd_spdsvc_kbps_to_tokens(kbps);
    bucket_size = _rdd_spdsvc_mbs_to_bucket_size(mbs, tokens, total_length);

    RDD_SPDSVC_GEN_PARAMS_BUCKET_SIZE_WRITE_G(bucket_size, RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPDSVC_GEN_PARAMS_BUCKET_WRITE_G(0, RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPDSVC_GEN_PARAMS_TOKENS_WRITE_G(tokens, RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPDSVC_GEN_PARAMS_TOTAL_LENGTH_WRITE_G(total_length, RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPDSVC_GEN_PARAMS_TIMER_PERIOD_WRITE_G(SPDSVC_TIMER_PERIOD_TICKS, RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPDSVC_GEN_PARAMS_TX_PACKETS_WRITE_G(0, RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPDSVC_GEN_PARAMS_TX_DROPPED_WRITE_G(0, RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPDSVC_GEN_PARAMS_TOTAL_COPIES_WRITE_G(copies, RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);

#if defined(RDP_UFC)
    /* Using same infrastructure as udpspdt */
    params.total_num_of_pkts = copies;
    params.packet_size = total_length;
    params.bucket_budget = tokens;
    params.max_bucket_size = bucket_size;
    rdd_ag_spdsvc_gen_udpspdt_tx_params_set(0, &params);
#endif

    SPDSVC_DBG("Speed Service Generator init: tokens=%u, bucket_size=%u, copies=%u --> %px\n",
        tokens, bucket_size, copies,
        DEVICE_ADDRESS(rdp_runner_core_addr[spdsvc_gen_runner_image] + RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR[spdsvc_gen_runner_image]));
}

bdmf_error_t rdd_spdsvc_gen_start(pbuf_t *pbuf,
                                  const rdpa_cpu_tx_info_t *info,
                                  CPU_TX_DESCRIPTOR_STRUCT *cpu_tx)
{
#if (CHIP_VER < RDP_GEN_100) /* Not supported for CRDP */
    uint32_t length = pbuf->length;
    PROCESSING_TX_DESCRIPTOR_STRUCT processing_tx_pd = {};
    uint32_t *p_processing_tx_pd = (uint32_t *)&processing_tx_pd;

#if defined(BCM63158)
    uint8_t  us_tm_core = get_runner_idx(us_tm_runner_image);
    uint8_t  ds_tm_core = get_runner_idx(ds_tm_runner_image);
    volatile US_TM_DSL_BBH_TX_ABS_COUNTER_TABLE_STRUCT *dsl_tx_abs = RDD_US_TM_DSL_BBH_TX_ABS_COUNTER_TABLE_PTR(us_tm_core);
    volatile US_TM_PON_BBH_TX_ABS_COUNTER_TABLE_STRUCT *pon_tx_abs = RDD_US_TM_PON_BBH_TX_ABS_COUNTER_TABLE_PTR(us_tm_core);
    volatile US_TM_AE10_BBH_TX_ABS_COUNTER_TABLE_STRUCT *ae10_tx_abs = RDD_US_TM_AE10_BBH_TX_ABS_COUNTER_TABLE_PTR(us_tm_core);
    volatile US_TM_AE2P5_BBH_TX_ABS_COUNTER_TABLE_STRUCT *ae2p5_tx_abs = RDD_US_TM_AE2P5_BBH_TX_ABS_COUNTER_TABLE_PTR(us_tm_core);
    volatile DS_TM_BBH_TX_ABS_COUNTER_TABLE_STRUCT *ds_tx_abs = RDD_DS_TM_BBH_TX_ABS_COUNTER_TABLE_PTR(ds_tm_core);
    uint32_t i, tx_abs;
#endif

    if (!gen_control_block.gen_initialized)
    {
        bdmf_timer_init(&gen_control_block.timer, _rdd_spdsvc_gen_timer_cb, 0);
        gen_control_block.gen_initialized = 1;
    }
    gen_control_block.radio_idx = -1;

    /* Make sure that it isn't running */
    if (_rdd_spdsvc_is_running())
    {
        if (pbuf->abs_flag)
            bdmf_sysb_free(pbuf->sysb);
        BDMF_TRACE_RET(BDMF_ERR_ALREADY, "Can't start speed service.\n");
    }

    if (!gen_control_block.total_length || !gen_control_block.copies)
    {
        if (pbuf->abs_flag)
            bdmf_sysb_free(pbuf->sysb);
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Can't start speed service. It is not configured.\n");
    }

    /* Fill in SPDSVC configuration record */
    rdd_spdsvc_gen_params_init(gen_control_block.kbps, gen_control_block.mbs, gen_control_block.total_length, gen_control_block.copies);

    if (pbuf->abs_flag)
    {
        uintptr_t data_phys_addr = RDD_VIRT_TO_PHYS(pbuf->data);
        processing_tx_pd.abs = 1;
#if CHIP_VER < RDP_GEN_60
        processing_tx_pd.buffer_number_0_or_abs_0 = data_phys_addr & 0x3ffff;
        processing_tx_pd.payload_offset_or_abs_1 = (data_phys_addr >> 18) & 0x7ff;
        processing_tx_pd.union3 = (data_phys_addr >> 29) & 0x7;
#else
        processing_tx_pd.abs_0 = data_phys_addr & 0x1fffffff;
        processing_tx_pd.abs_1 = (data_phys_addr >> 29) & 0x7ff;
#endif
    }
    else
    {
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Speed Service requires transmit from ABS address.\n");
        /* processing_tx_pd.buffer_number_0_or_abs_0 = pbuf->fpm_bn; */
        /* processing_tx_pd.payload_offset_or_abs_1 = pbuf->offset; */
    }
    processing_tx_pd.valid = 1;
    processing_tx_pd.first_level_q = cpu_tx->first_level_q;
    processing_tx_pd.packet_length = length;
    processing_tx_pd.is_spdsvc_abs = 1;

#if defined(RDP_UFC)
    processing_tx_pd.is_emac = cpu_tx->is_emac;
#else
    processing_tx_pd.lan = cpu_tx->lan;
#endif
    processing_tx_pd.source_port = cpu_tx->wan_flow_source_port;

    RDD_SPDSVC_GEN_PARAMS_PROCESSING_TX_PD_0_WRITE_G(
        p_processing_tx_pd[0], RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPDSVC_GEN_PARAMS_PROCESSING_TX_PD_1_WRITE_G(
        p_processing_tx_pd[1], RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPDSVC_GEN_PARAMS_PROCESSING_TX_PD_2_WRITE_G(
        p_processing_tx_pd[2], RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPDSVC_GEN_PARAMS_PROCESSING_TX_PD_3_WRITE_G(
        p_processing_tx_pd[3], RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);

    SPDSVC_DBG("   bn=%x  va=%px  pa=%llx length=%u  offset=%u pd=%08x %08x %08x %08x\n",
        pbuf->fpm_bn, pbuf->data, RDD_VIRT_TO_PHYS(pbuf->data),
        pbuf->length, info->data_offset, p_processing_tx_pd[0], p_processing_tx_pd[1], p_processing_tx_pd[2], p_processing_tx_pd[3]);

    RDD_SPDTEST_GEN_CFG_IS_ENDLESS_TX_WRITE_G(0, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, 0);
    RDD_SPDTEST_GEN_CFG_TEST_TYPE_WRITE_G(SPDTEST_BRCM_SPDSVC, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, 0);

    RDD_SPDTEST_GEN_CFG_IS_ON_WRITE_G(1, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, 0);

#if defined(BCM63158)
    /* save the TX ABS counter before the test start */
    gen_control_block.ae2p5_tx_abs = ae2p5_tx_abs->entry.bits;
    gen_control_block.ae10_tx_abs = ae10_tx_abs->entry.bits;

    tx_abs = 0;
    for (i = 0; i < RDD_US_TM_DSL_BBH_TX_ABS_COUNTER_TABLE_SIZE; i++)
    {
        tx_abs += dsl_tx_abs->entry[i].bits;
    }
    gen_control_block.dsl_tx_abs = tx_abs;

    tx_abs = 0;
    for (i = 0; i < RDD_US_TM_PON_BBH_TX_ABS_COUNTER_TABLE_SIZE; i++)
    {
        tx_abs += pon_tx_abs->entry[i].bits;
    }
    gen_control_block.pon_tx_abs = tx_abs;

    tx_abs = 0;
    for (i = 0; i < RDD_DS_TM_BBH_TX_ABS_COUNTER_TABLE_SIZE; i++)
    {
        tx_abs += ds_tx_abs->entry[i].bits;
    }
    gen_control_block.ds_tx_abs = tx_abs;

    RDD_SPDSVC_BBH_TX_PARAMS_SPDSVC_BBH_ID_WRITE_G(0, RDD_SPDSVC_BBH_TX_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPDSVC_BBH_TX_PARAMS_SPDSVC_SENT_WRITE_G(0, RDD_SPDSVC_BBH_TX_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPDSVC_BBH_TX_PARAMS_PROCESSING_TX_PD_3_WRITE_G(
        p_processing_tx_pd[3], RDD_SPDSVC_BBH_TX_PARAMS_TABLE_ADDRESS_ARR, 0);
#endif

    /* Kick speed service task */
    WMB();

    ag_drv_rnr_regs_cfg_cpu_wakeup_set(get_runner_idx(spdsvc_gen_runner_image), SPDSVC_GEN_THREAD_NUMBER);

    /* Start timer to release the buffer when test is done */
    gen_control_block.iters_before_release = 0;
    gen_control_block.pbuf = *pbuf;

    return bdmf_timer_start(&gen_control_block.timer, bdmf_ms_to_ticks(SPDSVC_CLEANUP_TIMER_DURATION_MS));
#else
    return 0;
#endif
}

#if SPDSVC_DHD_GEN_ENABLE
bdmf_error_t rdd_wlan_spdsvc_gen_start(pbuf_t *pbuf,
                                       const rdpa_dhd_tx_post_info_t *info,
                                       DHD_CPU_QM_DESCRIPTOR_STRUCT *cpu_tx)
{
    DHD_SPDSVC_QM_DESCRIPTOR_STRUCT spdsvc_pd = {};
    uint32_t *p_processing_tx_pd = (uint32_t *)(&spdsvc_pd);

    spdsvc_pd.valid = 1;
    spdsvc_pd.abs =  1;
    spdsvc_pd.flow_ring_id_low = cpu_tx->flow_ring_id;
    spdsvc_pd.flow_ring_id_high = cpu_tx->flow_ring_id >> DHD_SPDSVC_QM_DESCRIPTOR_FLOW_RING_ID_LOW_F_WIDTH;
    spdsvc_pd.packet_length = cpu_tx->packet_length;
    spdsvc_pd.pkt_id_low = cpu_tx->pkt_id;
    spdsvc_pd.pkt_id_high = cpu_tx->pkt_id >> DHD_SPDSVC_QM_DESCRIPTOR_PKT_ID_OR_READ_IDX_F_WIDTH;
    spdsvc_pd.abs_ptr2 = cpu_tx->abs_ptr2;
    spdsvc_pd.radio_idx = cpu_tx->radio_idx;
    spdsvc_pd.seqnum = cpu_tx->seqnum;
    spdsvc_pd.abs_ptr1 = cpu_tx->abs_ptr1;
    spdsvc_pd.wifi_priority = cpu_tx->wifi_priority;
    spdsvc_pd.spdsvc = 1;
    spdsvc_pd.first_level_q = QM_QUEUE_DHD_TX_POST_0 + info->radio_idx;

    RDD_SPDSVC_WLAN_GEN_PARAMS_SPDSVC_FREE_IDX_WRITE_G(cpu_tx->pkt_id, RDD_SPDSVC_WLAN_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);

    RDD_SPDSVC_WLAN_TXPOST_PARAMS_SPDSVC_FREE_IDX_WRITE_G(cpu_tx->pkt_id, RDD_SPDSVC_WLAN_TXPOST_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPDSVC_WLAN_GEN_PARAMS_COMPLETE_TRACKED_WRITE_G(0, RDD_SPDSVC_WLAN_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);

    gen_control_block.dhd_pd = spdsvc_pd;
    gen_control_block.radio_idx = info->radio_idx;

    if (!gen_control_block.gen_initialized)
    {
        bdmf_timer_init(&gen_control_block.timer, _rdd_spdsvc_gen_timer_cb, 0);
        gen_control_block.gen_initialized = 1;
    }
    /* Fill in SPDSVC configuration record */
    SPDSVC_DBG("Speed Service (WLAN) Generator started\n");
    rdd_spdsvc_gen_params_init(gen_control_block.kbps, gen_control_block.mbs, gen_control_block.total_length, gen_control_block.copies);

    drv_cntr_counter_clr(CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_SPDSVC_TX_DROPS_0 + gen_control_block.radio_idx);

    RDD_SPDSVC_GEN_PARAMS_PROCESSING_TX_PD_0_WRITE_G(
        p_processing_tx_pd[0], RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPDSVC_GEN_PARAMS_PROCESSING_TX_PD_1_WRITE_G(
        p_processing_tx_pd[1], RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPDSVC_GEN_PARAMS_PROCESSING_TX_PD_2_WRITE_G(
        p_processing_tx_pd[2], RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPDSVC_GEN_PARAMS_PROCESSING_TX_PD_3_WRITE_G(
        p_processing_tx_pd[3], RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);

    RDD_SPDTEST_GEN_CFG_IS_ENDLESS_TX_WRITE_G(0, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, 0);
    RDD_SPDTEST_GEN_CFG_TEST_TYPE_WRITE_G(SPDTEST_BRCM_SPDSVC, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, 0);
    RDD_SPDSVC_WLAN_GEN_PARAMS_TX_COPIES_WRITE_G(gen_control_block.copies, RDD_SPDSVC_WLAN_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);

    RDD_SPDTEST_GEN_CFG_IS_ON_WRITE_G(1, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, 0);

    /* Kick speed service task */
    WMB();

    ag_drv_rnr_regs_cfg_cpu_wakeup_set(get_runner_idx(spdsvc_gen_runner_image), SPDSVC_GEN_THREAD_NUMBER);


    gen_control_block.iters_before_release = 0;

    return bdmf_timer_start(&gen_control_block.timer, bdmf_ms_to_ticks(SPDSVC_CLEANUP_TIMER_DURATION_MS));
}

bdmf_error_t rdd_wlan_spdsvc_gen_complete(void)
{
    if (gen_control_block.radio_idx == -1)
    {
        BDMF_TRACE_RET(BDMF_ERR_PARM, "There is no WLAN spdsvc generator running.\n");
    }
    gen_control_block.iters_before_release = SPDSVC_ITERS_BEFORE_RELEASE;
    return BDMF_ERR_OK;
}
#endif

bdmf_error_t rdd_spdsvc_analyzer_config(void)
{
#if !defined(RDP_UFC)
    const char stream_prefix[] = CMD_STREAM;
    int i;

    /* Set up stream prefix */
    for (i = 0; i < sizeof(stream_prefix); i++)
    {
        GROUP_MWRITE_I_8(RDD_SPDSVC_ANALYZER_PARAMS_TABLE_ADDRESS_ARR, 0, i, stream_prefix[i]);
    }

    rdd_ag_spdsvc_gen_bcm_spdsvc_stream_rx_ts_table_set(0, 0, 0);
#else
    rdd_udpspdt_stream_rx_stat_table_reset(0);
    
#endif

    SPDSVC_DBG("   prefix at %px\n", RDD_SPDSVC_ANALYZER_PARAMS_TABLE_PTR(processing_runner_image));

    RDD_SPDTEST_GEN_CFG_TEST_TYPE_WRITE_G(SPDTEST_BRCM_SPDSVC, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, 0);
    RDD_SPDTEST_GEN_CFG_IS_ON_WRITE_G(1, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, 0);

    return BDMF_ERR_OK;
}

bdmf_error_t rdd_spdsvc_analyzer_delete(void)
{
    RDD_SPDTEST_GEN_CFG_IS_ON_WRITE_G(0, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, 0);

    return BDMF_ERR_OK;
}

bdmf_error_t rdd_spdsvc_analyzer_get_rx_time(uint32_t *rx_time_us)
{
#if defined(RDP_UFC)
    UDPSPDT_STREAM_RX_STAT_STRUCT rx_stat;

    rdd_udpspdt_stream_rx_stat_table_get(0, &rx_stat);
    *rx_time_us = (rx_stat.ts_last_0 - rx_stat.ts_first) / TIMER_TICKS_PER_USEC;
#else
    uint32_t ts_first;
    uint32_t ts_last;
    bdmf_boolean ts_first_set;

    rdd_ag_spdsvc_gen_bcm_spdsvc_stream_rx_ts_table_get(&ts_first, &ts_last, &ts_first_set);
    *rx_time_us = (ts_last - ts_first) / TIMER_TICKS_PER_USEC;
#endif

    return BDMF_ERR_OK;
}

int rdd_udpspdt_stream_rx_stat_table_reset(uint32_t _entry)
{
    if (_entry >= RDD_UDPSPDT_STREAM_RX_STAT_TABLE_SIZE)
          return BDMF_ERR_PARM;

    /* XXX: SWRDP-3779 */
    RDD_UDPSPDT_STREAM_RX_STAT_RX_BYTES_1_WRITE_G(0, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry);
    RDD_UDPSPDT_STREAM_RX_STAT_RX_BYTES_0_WRITE_G(0, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry);
    RDD_UDPSPDT_STREAM_RX_STAT_RX_PACKETS_1_WRITE_G(0, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry);
    RDD_UDPSPDT_STREAM_RX_STAT_RX_PACKETS_0_WRITE_G(0, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry);
    RDD_UDPSPDT_STREAM_RX_STAT_TS_FIRST_WRITE_G(0, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry);
    RDD_UDPSPDT_STREAM_RX_STAT_TS_LAST_1_WRITE_G(0, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry);
    RDD_UDPSPDT_STREAM_RX_STAT_TS_LAST_0_WRITE_G(0, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry);
    RDD_UDPSPDT_STREAM_RX_STAT_TS_FIRST_SET_WRITE_G(0, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry);
    RDD_UDPSPDT_STREAM_RX_STAT_BAD_PROTO_CNTR_WRITE_G(0, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry);
    RDD_UDPSPDT_STREAM_RX_STAT_IPERF3_RX_PACKET_LOST_1_WRITE_G(0, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry);
    RDD_UDPSPDT_STREAM_RX_STAT_IPERF3_RX_PACKET_LOST_0_WRITE_G(0, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry);
    RDD_UDPSPDT_STREAM_RX_STAT_IPERF3_RX_OUT_OF_ORDER_1_WRITE_G(0, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR,
        _entry);
    RDD_UDPSPDT_STREAM_RX_STAT_IPERF3_RX_OUT_OF_ORDER_0_WRITE_G(0, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR,
        _entry);

    return 0;
}

int rdd_udpspdt_stream_rx_stat_table_get(uint32_t _entry, UDPSPDT_STREAM_RX_STAT_STRUCT *rx_stat)
{
    uint8_t core_index;
    
#if CHIP_VER < RDP_GEN_60
    core_index = get_runner_idx(spdsvc_gen_runner_image);
#else
    core_index = get_runner_idx(spdsvc_analyzer_runner_image);
#endif

    if (_entry >= RDD_UDPSPDT_STREAM_RX_STAT_TABLE_SIZE)
          return BDMF_ERR_PARM;

    RDD_UDPSPDT_STREAM_RX_STAT_RX_BYTES_1_READ_CORE(rx_stat->rx_bytes_1, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry, core_index);
    RDD_UDPSPDT_STREAM_RX_STAT_RX_BYTES_0_READ_CORE(rx_stat->rx_bytes_0, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry, core_index);
    RDD_UDPSPDT_STREAM_RX_STAT_RX_PACKETS_1_READ_CORE(rx_stat->rx_packets_1, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry, core_index);
    RDD_UDPSPDT_STREAM_RX_STAT_RX_PACKETS_0_READ_CORE(rx_stat->rx_packets_0, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry, core_index);
    RDD_UDPSPDT_STREAM_RX_STAT_TS_FIRST_READ_CORE(rx_stat->ts_first, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry, core_index);
    RDD_UDPSPDT_STREAM_RX_STAT_TS_LAST_1_READ_CORE(rx_stat->ts_last_1, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry, core_index);
    RDD_UDPSPDT_STREAM_RX_STAT_TS_LAST_0_READ_CORE(rx_stat->ts_last_0, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry, core_index);
    RDD_UDPSPDT_STREAM_RX_STAT_TS_FIRST_SET_READ_CORE(rx_stat->ts_first_set, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry, core_index);
    RDD_UDPSPDT_STREAM_RX_STAT_BAD_PROTO_CNTR_READ_CORE(rx_stat->bad_proto_cntr, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry, core_index);
    RDD_UDPSPDT_STREAM_RX_STAT_IPERF3_RX_PACKET_LOST_1_READ_CORE(rx_stat->iperf3_rx_packet_lost_1, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry, core_index);
    RDD_UDPSPDT_STREAM_RX_STAT_IPERF3_RX_PACKET_LOST_0_READ_CORE(rx_stat->iperf3_rx_packet_lost_0, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry, core_index);
    RDD_UDPSPDT_STREAM_RX_STAT_IPERF3_RX_OUT_OF_ORDER_1_READ_CORE(rx_stat->iperf3_rx_out_of_order_1, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry, core_index);
    RDD_UDPSPDT_STREAM_RX_STAT_IPERF3_RX_OUT_OF_ORDER_0_READ_CORE(rx_stat->iperf3_rx_out_of_order_0, RDD_UDPSPDT_STREAM_RX_STAT_TABLE_ADDRESS_ARR, _entry, core_index);
    return 0;
}

void rdd_udpspdt_tx_params_set(uint32_t kbps, uint32_t mbs, uint32_t packet_size,
    uint32_t total_num_of_pkts, uint32_t last_packet_start_idx, uint32_t last_packet_size, uint32_t timer_period, int index)
{
    rdd_udpspdt_tx_params_t params = {};

    params.total_num_of_pkts = total_num_of_pkts;
    params.packet_size = packet_size;

    /* TR-471 speed service */
    params.last_packet_start_idx = last_packet_start_idx;
    params.last_packet_size = last_packet_size;

    params.bucket_budget = _rdd_spdsvc_kbps_to_tokens(kbps);
    params.max_bucket_size = _rdd_spdsvc_mbs_to_bucket_size(mbs, params.bucket_budget, packet_size);

#ifndef RDP_UFC
    /* We use the same timer value for all streams, so we reuse the SPDSVC_GEN table to hold it for 4G platforms */
    RDD_SPDSVC_GEN_PARAMS_TIMER_PERIOD_WRITE_G(timer_period, RDD_SPDSVC_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);
#endif

    rdd_ag_spdsvc_gen_udpspdt_tx_params_set(index, &params);
}

#endif /* #ifdef CONFIG_BCM_SPDSVC_SUPPORT */

