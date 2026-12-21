/*
* <:copyright-BRCM:2014-2015:proprietary:standard
*
*    Copyright (c) 2014-2015 Broadcom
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
 :>
*/

#include <bdmf_dev.h>
#include "rdpa_api.h"
#include "rdpa_int.h"
#include "rdpa_tcpspdtest.h"
#include "rdd_tcpspdtest.h"
#include "rdp_drv_sbpm.h"
#include "rdpa_tcpspdtest_ex.h"
#include "rdd_ag_pktgen_tx.h"
#include "rdd_ag_tcpspdtest.h"
#include "xrdp_autogens.h"
#include "xrdp_drv_qm_ag.h"
#include "rdpa_cpu_ex.h"
#include "rdpa_spdtest_common_ex.h"

#if defined(RDP_UFC)
#include "rdpa_egress_tm_inline.h"
#include "rdpa_egress_tm_ex.h"
#include "rdp_drv_qm.h"

static const uint16_t speedtest_qm_queues[] = {
    QM_QUEUE_TCPSPDTEST_DOWNLOAD, QM_QUEUE_TCPSPDTEST_UPLOAD, QM_QUEUE_SPDSVC_ANALYZER
};
static uint32_t speedtest_wred_refcnt;
static rdd_queue_profile_id_t speedtest_wred_profile = QM_WRED_PROFILE_CPU_RX;

static void speedtest_queue_set_wred_profile(uint16_t q_idx, uint8_t wred_profile_idx)
{
#if (CHIP_VER >= RDP_GEN_100)
    drv_qm_set_wred_profile(q_idx, wred_profile_idx);
#else
    qm_q_context q_ctx;

    if (drv_qm_queue_get_config(q_idx, &q_ctx))
        return;
    q_ctx.wred_profile = wred_profile_idx;
    drv_qm_queue_config(q_idx, &q_ctx);
#endif
}

static bdmf_error_t rdpa_egress_tm_speedtest_wred_alloc(void)
{
    bdmf_error_t rc;
    unsigned int i;
    uint8_t profile_idx;
    rdpa_tm_queue_cfg_t raw_cfg = {};

    if (speedtest_wred_refcnt++ > 0)
        return BDMF_ERR_OK; /* another session already holds it */

    raw_cfg.drop_alg = rdpa_tm_drop_alg_dt;
    /* QM_WRED_PROFILE_SPDSVC_TEST_THR is a raw register value (64-byte units); drop_threshold is
     * consumed in bytes and the profile-cfg helpers divide by WRED_THRESHOLD_RESOLUTION before
     * programming the register, so pre-multiply here to reproduce the original boot-time value. */
    raw_cfg.drop_threshold = QM_WRED_PROFILE_SPDSVC_TEST_THR * WRED_THRESHOLD_RESOLUTION;
    rc = rdpa_egress_tm_custom_wred_alloc(&raw_cfg, &profile_idx);
    if (rc)
    {
        bdmf_session_print(NULL, "No free WRED profile available for speed-test queues (rc=%d); "
            "staying on QM_WRED_PROFILE_CPU_RX for the duration of this test\n", rc);
        speedtest_wred_profile = QM_WRED_PROFILE_CPU_RX;
        return BDMF_ERR_OK; /* never fail the test for lack of a free profile */
    }

    speedtest_wred_profile = profile_idx;
    for (i = 0; i < ARRAY_SIZE(speedtest_qm_queues); i++)
        speedtest_queue_set_wred_profile(speedtest_qm_queues[i], speedtest_wred_profile);

    return BDMF_ERR_OK;
}

static void rdpa_egress_tm_speedtest_wred_free(void)
{
    unsigned int i;

    if (!speedtest_wred_refcnt || --speedtest_wred_refcnt > 0)
        return; /* still in use elsewhere, or unmatched free */

    if (speedtest_wred_profile == QM_WRED_PROFILE_CPU_RX)
        return; /* was in the "no free profile" fallback; queues never left CPU_RX */

    for (i = 0; i < ARRAY_SIZE(speedtest_qm_queues); i++)
        speedtest_queue_set_wred_profile(speedtest_qm_queues[i], QM_WRED_PROFILE_CPU_RX);

    rdpa_rdd_tm_queue_profile_free_by_index((bdmf_index)speedtest_wred_profile);
    speedtest_wred_profile = QM_WRED_PROFILE_CPU_RX;
}
#else
static void rdpa_egress_tm_speedtest_wred_free(void)
{
    ;
}

static bdmf_error_t rdpa_egress_tm_speedtest_wred_alloc(void)
{
    return BDMF_ERR_OK;
}
#endif
int tcpspdtest_pre_init_ex(struct bdmf_object *mo)
{
    tcpspdtest_drv_priv_t *tcpspdtest = (tcpspdtest_drv_priv_t *)bdmf_obj_data(mo);
    
    spdt_tx_sbpm_bn_reset(&tcpspdtest->engine_ref_pkt);
    return 0;
}

int tcpspdtest_post_init_ex(struct bdmf_object *mo)
{
    return 0;
}

void rdpa_tcpspdtest_ut_pktgen_tx_wakeup_ex(void)
{
    int core_id = get_tcpspdtest_runner_idx(rdpa_spdtest_upload, SPDTEST_TCP);
    int thread_num = GEN_TCPSPDTEST_THREAD_NUMBER;

#ifdef CONFIG_PKTGEN_UT

#if defined(BCM6858)
    /* 4 comes for LAN3 */
    RDD_PKTGEN_TX_STREAM_ENTRY_WAN_FLOW_WRITE_G(0x84, RDD_PKTGEN_TX_STREAM_TABLE_ADDRESS_ARR, 2);
#endif

#if defined(BCM6837)
    spdt_tx_defs_init(thread_num, QM_QUEUE_PKTGEN_REPROCESSING_TCP, SPDTEST_TCP);
#else
    spdt_tx_defs_init(thread_num, QM_QUEUE_PKTGEN_REPROCESSING, SPDTEST_TCP);
#endif

#if !defined(BUFMNG_HW_QM_SUPPORT)
    spdt_tx_fpm_ug_budget_set(1); /* We transmit to LAN, UG = DS */
#endif
    /* For TCP, the ON indication is for debug purpose only, start/stop pend on TCP handshake */
    RDD_SPDTEST_GEN_CFG_IS_ON_WRITE_G(1, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, 0); /* Tell NATC that test is running */

#endif /* CONFIG_PKTGEN_UT */
 
    rdp_runner_cpu_task_wakeup(core_id, thread_num);
}

int rdpa_tcpspdtest_attr_engine_conn_info_write_ex(struct bdmf_object *mo, bdmf_index index,
    rdpa_tcpspdtest_engine_conn_info_t *conn_info)
{
    TCPSPDTEST_ENGINE_CONN_INFO_STRUCT rdd_conn_info;
    PKTGEN_TX_STREAM_ENTRY_STRUCT rdd_pktgen_tx_stream = {};
    int tx_hdr_len;

#if defined(BCM6837)
    spdt_tx_defs_init(GEN_TCPSPDTEST_THREAD_NUMBER, QM_QUEUE_PKTGEN_REPROCESSING_TCP, SPDTEST_TCP);
#else
    spdt_tx_defs_init(GEN_TCPSPDTEST_THREAD_NUMBER, QM_QUEUE_PKTGEN_REPROCESSING, SPDTEST_TCP);
#endif

#if !defined(BUFMNG_HW_QM_SUPPORT)
    {
        uint32_t fpm_ug = 1; /* by default we assume upstream, unless conn_info has port set explicitly */

        if (conn_info->port)
        {
            port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(conn_info->port);
            if (!PORT_IS_WAN(port))
                fpm_ug = 0;
        }
        spdt_tx_fpm_ug_budget_set(fpm_ug);
    }
#endif

    rdd_pktgen_tx_stream.entry_parms.wan_flow = spdt_tx_get_wan_flow();
    rdd_pktgen_tx_stream.entry_parms.l2_hdr_len = conn_info->l2_hdr_len;
    rdd_pktgen_tx_stream.entry_parms.l3_hdr_len = conn_info->l3_hdr_len;
    rdd_pktgen_tx_stream.entry_parms.l3_protocol = conn_info->l3_protocol;
    tx_hdr_len = rdd_pktgen_tx_stream.entry_parms.l2_hdr_len + rdd_pktgen_tx_stream.entry_parms.l3_hdr_len + conn_info->l4_hdr_len;
    rdd_pktgen_tx_stream.entry_parms.tx_hdr_len = (RDPA_TCPSPDTEST_MIN_TX_PD_LEN <= tx_hdr_len ? tx_hdr_len :
        RDPA_TCPSPDTEST_MIN_TX_PD_LEN);
    rdd_conn_info.cpu_rx_rdd_queue = conn_info->cpu_rx_rdd_queue;

    rdd_conn_info.up_tx_mss = conn_info->up_tx_mss;
    rdd_conn_info.up_tx_max_pd_len = conn_info->up_tx_max_pd_len;
    rdd_conn_info.up_peer_rx_scale = conn_info->up_peer_rx_scale;
    rdd_conn_info.sack_permitted = conn_info->sack_permitted;

    return rdd_tcpspdtest_engine_conn_info_set(&rdd_conn_info, &rdd_pktgen_tx_stream, (uint8_t)index);
}

int tcpspdtest_attr_is_on_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    bdmf_boolean is_on = *(bdmf_boolean *)val;
    tcpspdtest_drv_priv_t *tcpspdtest = (tcpspdtest_drv_priv_t *)bdmf_obj_data(mo);

    /* For TCP, the ON indication is for debug purpose only, start/stop pend on TCP handshake */
    RDD_SPDTEST_GEN_CFG_IS_ON_WRITE_G(is_on, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, 0);
    tcpspdtest->is_on = is_on;

    rdd_ag_processing_spdtest_num_of_rx_flows_set(is_on);

    if (is_on)
        rdpa_egress_tm_speedtest_wred_alloc();
    else
        rdpa_egress_tm_speedtest_wred_free();

    return 0;
}

