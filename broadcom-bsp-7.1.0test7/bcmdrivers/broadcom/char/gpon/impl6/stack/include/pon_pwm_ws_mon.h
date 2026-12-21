/*
 * <:copyright-BRCM:2024:proprietary:gpon
 *
 *    Copyright (c) 2024 Broadcom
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
/**
 * @file pon_pwm_ws_mon.h
 * @brief Generic X/GPON PWM Sleep Monitoring Interspace Type Definitions & K-Space API
 * @date 2024-05-01
 */
#ifndef __PON_PWM_WS_MON__
#define __PON_PWM_WS_MON__

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */

/***** X / G P O N  D E F A U L T  P W M  M O N  P A R A M S ******/
#define PON_WS_MON_UNASSIGNED_VALUE (uint32_t)(~0)
#define PON_WS_MON_UNASSIGNED_U64_VALUE (uint64_t)(~0)
/* 50.4Mbps in MBps */
#define DFT_GPON_TX_WS_RATE_THRESHOLD_BPS (6300000)
#define DFT_GPON_TX_WS_RATE_MON_INTERVAL_USEC (100000)
#define DFT_WS_GPON_MAX_NUM_BURST_SAMPLES (10)

/* 320Mbps in MBps */
#define DFT_XGS_TX_WS_RATE_THRESHOLD_BPS (40000000)
#define DFT_XGS_TX_WS_RATE_MON_INTERVAL_USEC (100000)
#define DFT_WS_XGS_MAX_NUM_BURST_SAMPLES (20)

/* HSP  using XGS parameters */
#define DFT_HSP_TX_WS_RATE_THRESHOLD_BPS DFT_XGS_TX_WS_RATE_THRESHOLD_BPS
#define DFT_HSP_TX_WS_RATE_MON_INTERVAL_USEC DFT_XGS_TX_WS_RATE_MON_INTERVAL_USEC
#define DFT_WS_HSP_MAX_NUM_BURST_SAMPLES DFT_WS_XGS_MAX_NUM_BURST_SAMPLES


#define DFT_TX_WS_RATE_IDLE_STATE_MON_INT_USEC DFT_GPON_TX_WS_RATE_MON_INTERVAL_USEC
/**
 * @brief subtracts unsigned (a) from unsigned (b) taking into consideration overflow case
 * @note a & b should be of the same unsigned type, max_val should be max unsigned value of a & b type
 */
#define rolloverDiff(a, b, max_val) \
    (((a) >= (b)) ? ((a) - (b)) : ((max_val) - (b) + (a) + 1))
#define ROLL_OVER_DIFF_U64(a, b) rolloverDiff(a, b, (uint64_t)(~0))
#define ROLL_OVER_DIFF_U32(a, b) rolloverDiff(a, b, (uint32_t)(~0))

#ifdef __KERNEL__
    struct bdmf_timer_t;
/******************************** A P I ***************************/
    void ws_us_mon_params_set(const uint32_t rate_treshold_bps,
                              const uint32_t max_nb_samples,
                              const uint32_t sampling_interval_usec);
    void ws_us_mon_params_get(uint32_t *rate_treshold_bps,
                              uint32_t *max_nb_samples,
                              uint32_t *sampling_interval_usec);
    void ws_us_mon_timer_callback ( bdmf_timer_t *timer __attribute__ ((unused)), unsigned long xi_parameter  __attribute__ ((unused)) );
    int           ws_us_mon_netlink_register             (void);
    int ws_us_mon_netlink_register_notifier(bdmf_timer_t *timer_id);
    int ws_us_mon_netlink_unregister_notifier(void);

    PON_ERROR_DTE gpon_tx_dbr_cnt_get_wrapper(uint32_t tcont_id, uint64_t *val);
    void pon_mon_params_default_get(uint32_t *rate_treshold_bps,
                                    uint32_t *max_nb_samples,
                                    uint32_t *sampling_interval_usec);
#endif /* __KERNEL__ */

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* !__PON_PWM_WS_MON__ */
