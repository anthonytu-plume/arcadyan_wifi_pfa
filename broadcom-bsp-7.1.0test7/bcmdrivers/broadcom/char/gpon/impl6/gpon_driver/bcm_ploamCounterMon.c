/* 
 * <:copyright-BRCM:2007:proprietary:gpon
 * 
 *    Copyright (c) 2007 Broadcom 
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

#include "bcm_gponBasicDefs.h"
#include "bcm_OS_Deps.h"
#include <linux/bcm_log.h>
#include "bcm_ploamCounterMon.h"
#include "bcm_ploamUsr.h"
#include <rdpa_gpon.h>
#include <rdpa_ag_gpon.h>
#include <linux/time.h>

typedef struct CounterId {
    const char* name;
    uint32_t id;
#define MACDS_COUNTER 0
#define MACUS_COUNTER 1
#define GTCUS_COUNTER 2
#define GTCDS_COUNTER 3
    int block;
} CounterId;

typedef struct gemRxPortCounter{  
    OUT UINT32 rxBytes;
    OUT UINT32 rxFragments;
    OUT UINT32 rxFrames;
    OUT UINT32 rxDroppedFrames;
    OUT UINT32 rxMcastAcceptedFrames;
    OUT UINT32 rxMcastDroppedFrames;
} GemPortRxCounter;

typedef struct gemPortTxCounter{  
    OUT UINT32 txBytes;
    OUT UINT32 txFragments;
    OUT UINT32 txFrames;
    OUT UINT32 txDroppedFrames;
} GemPortTxCounter;

typedef struct CounterMonState {
    uint32_t       macDsMibAcc[BCM_GPON_MACDS_COUNTER_MAX]; 
    GemPortRxCounter gtcDsGemAcc[RDPA_DS_GEM_FLOW_RANGE_HIGH];
    GemPortTxCounter gtcUsGemAcc[RDPA_US_GEM_FLOW_RANGE_HIGH];
    uint32_t       macDsMibLatch[BCM_GPON_MACDS_COUNTER_MAX];
    GemPortRxCounter gtcDsGem[RDPA_DS_GEM_FLOW_RANGE_HIGH];
    GemPortTxCounter gtcUsGem[RDPA_US_GEM_FLOW_RANGE_HIGH];
    time64_t fecReadTimeSec;
    time64_t constCntReadTimeSec;
    bool           initialized;
} CounterMonState;

static CounterMonState counterMonState;
static CounterMonState* statep = &counterMonState;

extern bdmf_object_handle gponObj;

/* Number of FEC codewords in each downstream PHY frame. */
#define GPON_DS_FRAME_CW_GPON  153
#define GPON_DS_FRAME_CW_XGPON 627
#define XGPON_FEC_ON_DS_FRAME_SZ        135432
#define XGPON_FEC_OFF_DS_FRAME_SZ       155496
#define GPON_FEC_ON_DS_FRAME_SZ         36344
#define GPON_FEC_OFF_DS_FRAME_SZ        38856
#define GPON_FRAME_SEC                  8000 

void bcm_ploamCounterMonInit(void) 
{
    memset(statep, 0, sizeof(CounterMonState));
    statep->initialized = true;
}

void bcm_ploamGetDsFramesCounters(BCM_Ploam_ds_const_counters *frame_counters)
{
    bdmf_boolean   fec_state;
    struct timespec64 time;
    bdmf_boolean   xgpon_flag = is_xgpon();
    uint64_t delta;

    rdpa_gpon_ds_fec_state_get(gponObj, &fec_state);
    ktime_get_coarse_ts64(&time);

    if ((statep->constCntReadTimeSec != 0) && (time.tv_sec >= statep->constCntReadTimeSec))
    {
        delta = (time.tv_sec - statep->constCntReadTimeSec);
        if (fec_state)
        {
            if (xgpon_flag)
            {
                frame_counters->ds_FS_bytes = delta * GPON_FRAME_SEC *
                    XGPON_FEC_ON_DS_FRAME_SZ;
            }
            else
            {
                frame_counters->ds_FS_bytes = delta * GPON_FRAME_SEC *
                    GPON_FEC_ON_DS_FRAME_SZ;
            }
        }
        else
        {
            if (xgpon_flag)
            {
                frame_counters->ds_FS_bytes = delta *GPON_FRAME_SEC *
                    XGPON_FEC_OFF_DS_FRAME_SZ;
            }
            else
            {
                frame_counters->ds_FS_bytes = delta * GPON_FRAME_SEC *
                    GPON_FEC_OFF_DS_FRAME_SZ;
            }
        }
    /*
     *   PBBd and GTC frame duration is 125 us, that is 8000 frames/sec
     */
        frame_counters->ds_PSBd_frames = (xgpon_flag)? delta * GPON_FRAME_SEC : 0;
        frame_counters->ds_gtc_frames = delta * GPON_FRAME_SEC;

    }
    else
    {
        memset(frame_counters, 0, sizeof(BCM_Ploam_ds_const_counters));
    }
    statep->constCntReadTimeSec = time.tv_sec;
}

uint64_t bcm_ploamCounterDsFecCodewords(void)
{
    int rc;
    uint64_t result = 0;
    uint32_t ds_frame_cw;
    struct timespec64 time;
    bdmf_boolean fec_state;

    rc = rdpa_gpon_ds_fec_state_get(gponObj, &fec_state);
    if (rc < 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "Failed to get FEC state: rc=%d", rc);
        return 0;
    }

    /* Calculate Total code words: = 1,224,000 X time interval since last read of the corrected/uncorrected code-words [in seconds] */
    ktime_get_coarse_ts64(&time);

    if ((statep->fecReadTimeSec != 0) && (time.tv_sec >= statep->fecReadTimeSec))
    {
        ds_frame_cw = is_xgpon() ? GPON_DS_FRAME_CW_XGPON : GPON_DS_FRAME_CW_GPON;
        result = fec_state ? (uint64_t)(time.tv_sec - statep->fecReadTimeSec) * ds_frame_cw * GPON_FRAME_SEC : 0;
    }
    else
    {
        result = 0;
    }
    statep->fecReadTimeSec = time.tv_sec;

    return result;
}

/* return BCM_GPON_MACDS_COUNTER_BIP_ERROR, BCM_GPON_MACDS_COUNTER_UERR_PLOAM */
uint32_t bcm_ploamCounterMonGetLinkCounter(BCM_GponMacDsCounterIds counterId, int reset) 
{
    int rc;
    uint32_t result;
    rdpa_gpon_stat_t link_stat;

    rc = rdpa_gpon_link_stat_get(gponObj, &link_stat);
    if (rc < 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "Failed to get GPON Link statistics: rc=%d", rc);
        return -EINVAL_PLOAM_INTERNAL_ERR;
    }

    statep->macDsMibLatch[BCM_GPON_MACDS_COUNTER_BIP_ERROR] = link_stat.bip_errors;
    statep->macDsMibLatch[BCM_GPON_MACDS_COUNTER_UERR_PLOAM] = link_stat.crc_errors;
    
    statep->macDsMibAcc[BCM_GPON_MACDS_COUNTER_BIP_ERROR] += statep->macDsMibLatch[BCM_GPON_MACDS_COUNTER_BIP_ERROR];
    statep->macDsMibAcc[BCM_GPON_MACDS_COUNTER_UERR_PLOAM] += statep->macDsMibLatch[BCM_GPON_MACDS_COUNTER_UERR_PLOAM];
    
    result = statep->macDsMibAcc[counterId];
    if (reset)
        statep->macDsMibAcc[counterId] = 0;

    return result;
}


/* accumulate_stat - Identity if accumulation is done in PLOAM or RDPA level */
uint32_t bcm_ploamIOCgetGemCounters(uint32_t reset, uint32_t counterId, 
    BCM_Ploam_GemPortCounters *gemCounters)
{
    int rc, error = 0;
    rdpa_gem_flow_ds_cfg_t ds_cfg;
    rdpa_gem_stat_t stat;
    bdmf_object_handle gem = NULL;

    memset (gemCounters, 0, sizeof(BCM_Ploam_GemPortCounters));

    rc = rdpa_gem_get(counterId, &gem);
    rc = rc ? rc : rdpa_gem_ds_cfg_get(gem, &ds_cfg);
    if (rc < 0)
    {
        /* Unconfigured GEM flow - silently return zeroed counter */
        if (rc == BDMF_ERR_NODEV) 
            return 0;

        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "Failed to get DS GEM configuration: rc=%d", rc);
        error = -EINVAL_PLOAM_GEM_PORT;
        goto exit;
    }

    rc = rdpa_gem_stat_get(gem, &stat);
    if (rc < 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "Failed to get GEM statistic: rc=%d", rc);
        error = -EINVAL_PLOAM_INTERNAL_ERR;
        goto exit;
    }
    
    gemCounters->rxBytes = stat.rx_bytes;
    gemCounters->rxFrames = stat.rx_packets;
    gemCounters->rxDroppedFrames = stat.rx_packets_discard;
    if (ds_cfg.destination == rdpa_flow_dest_iptv)
    {
        gemCounters->rxMcastAcceptedFrames = stat.rx_packets;
        gemCounters->rxMcastDroppedFrames = stat.rx_packets_discard;       
    }
    gemCounters->txBytes = stat.tx_bytes;
    gemCounters->txFrames = stat.tx_packets;
    gemCounters->txDroppedFrames = stat.tx_packets_discard;
     
    if (reset) 
    {
        rc = rdpa_gem_stat_set(gem, &stat);
        if (rc < 0)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "Failed to reset GEM statistic: rc=%d", rc);
            error = -EINVAL_PLOAM_INTERNAL_ERR;
            goto exit;
        }
    }

exit:
    if (gem)
        bdmf_put(gem);            
          
    return error;
}

