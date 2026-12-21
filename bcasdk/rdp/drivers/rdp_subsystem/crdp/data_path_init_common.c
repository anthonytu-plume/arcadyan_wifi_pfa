/*
* <:copyright-BRCM:2025:proprietary:standard
*
*    Copyright (c) 2025 Broadcom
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


#include "data_path_init.h"
#include "data_path_init_common.h"
#include "rdp_drv_cnpl.h"
#include "rdp_drv_cntr.h"
#include "rdp_drv_rnr.h"
#include "rdp_drv_dis_reor.h"
#include "rdp_drv_bbh_rx.h"
#include "rdp_drv_bbh_tx.h"
#include "rdp_drv_natc.h"
#include "rdp_drv_sbpm.h"
#include "rdp_drv_tcam.h"
#include "rdd_dhd_helper_basic.h"
#include "rdd_natc.h"
#include "rdp_drv_qm.h"
#include "rdp_drv_fpm.h"
#include "rdp_drv_gsu.h"
#include "rdp_drv_bkpt.h"
#include "xrdp_autogens.h"

#include "rdp_drv_hash.h"
#include "rdp_drv_pfb.h"



#include "rdd_runner_proj_defs.h"
#include "rdd_data_structures_auto.h"
#include "drv_tm_global.h"
#include "hw_defs.h"
#include "rdd_image_macros.h"

#if !defined(PFKBUFF_PHEAD_OFFSET)
#define PFKBUFF_PHEAD_OFFSET 64
#endif

static void qm_cpu_rx_space_room_get(int16_t *headroom, int16_t *tailroom);

int data_path_rdd_data_struct_init(dpi_params_t *p_dpi_cfg)
{
    rdd_init_params_t rdd_init_params = {0};
    uint16_t ddr_sop_offset0 = 0, ddr_sop_offset1 = 0;
    HW_IPTV_CONFIGURATION_STRUCT iptv_hw_config = {};
    int rc;

    rc = ag_drv_qm_ddr_sop_offset_get(&ddr_sop_offset0, &ddr_sop_offset1);
    if (rc)
    {
        BDMF_TRACE_ERR("ddr_sop_offset not set\n");
        return rc;
    }
    iptv_hw_config.ddr_sop_offset0 = ddr_sop_offset0;
    iptv_hw_config.ddr_sop_offset1 = ddr_sop_offset1;
    iptv_hw_config.fpm_base_token_size = p_dpi_cfg->fpm_buf_size;

    return rdd_data_structures_init(&rdd_init_params, &iptv_hw_config);
}

static void qm_cpu_rx_space_room_get(int16_t *headroom, int16_t *tailroom)
{
     /* this possition to write proprietary tag ,afer it data starts */
    *headroom = BCM_DCACHE_ALIGN(BCM_PKT_HEADROOM
                                 + PFKBUFF_PHEAD_OFFSET
#if defined(CONFIG_RUNNER_SPU_OFFLOAD)
                                 + SPU_OUTER_HDR_SIZE
#endif
                                 )
                - (sizeof(CPU_RX_PROPRIETARY_TAG_DATA_STRUCT) + sizeof(EH_EGR_STRUCT));
    *tailroom = BCM_PKT_TAILROOM;
}
 
int32_t qm_cpu_rx_queues_init(void)
{
    int32_t rc;
    int16_t headroom = 0, tailroom = 0;

   /* Configure DROP_ALL WRED and CPU_RX profiles */
    {
        /* DROP_ALL WRED profile */
        qm_wred_profile_cfg wred_cfg = {};
        rc = ag_drv_qm_wred_profile_cfg_set(QM_WRED_PROFILE_DROP_ALL, &wred_cfg);

        /* CPU_RX WRED profile */
        wred_cfg.min_thr0 = QM_WRED_PROFILE_CPU_RX_THR_MIN;
        wred_cfg.min_thr1 = QM_WRED_PROFILE_CPU_RX_THR_MAX;
        wred_cfg.max_thr0 = QM_WRED_PROFILE_CPU_RX_THR_MIN;
        wred_cfg.max_thr1 = QM_WRED_PROFILE_CPU_RX_THR_MAX;
        rc = rc ? rc : ag_drv_qm_wred_profile_cfg_set(QM_WRED_PROFILE_CPU_RX, &wred_cfg);
    }
    qm_cpu_rx_space_room_get(&headroom, &tailroom);
    /* we add only EH before packet and proprietary tag will be part of the packet */
    rc = rc ? rc : ag_drv_qm_qm_ddr_spare_room_set(DDR_SPARE_ROOM_CPU_RX, headroom, 0, tailroom, 1);

    rc = rc ? rc : drv_qm_init_q_context(QM_QUEUE_CPU_RX_NORMAL, QM_WRED_PROFILE_CPU_RX, AQM_TYPE_NONE, QM_AGGR_PROF_DISABLED, QM_COPY_DEC_PROFILE_HIGH,
                                         0 /*res_profile*/, BUF_MNG_ALL_PASS_CNTR, 0 /*exclusive_priority*/, DDR_SPARE_ROOM_CPU_RX, DDR_SPARE_ROOM_CPU_RX, NULL);

    rc = rc ? rc : drv_qm_init_q_context(QM_QUEUE_CPU_RX_EXCLUSIVE, QM_WRED_PROFILE_CPU_RX, AQM_TYPE_NONE, QM_AGGR_PROF_DISABLED, QM_COPY_DEC_PROFILE_HIGH,
                                         0 /*res_profile*/, BUF_MNG_ALL_PASS_CNTR, 1 /*exclusive_priority*/, DDR_SPARE_ROOM_CPU_RX, DDR_SPARE_ROOM_CPU_RX, NULL);

    rc = rc ? rc : drv_qm_init_q_context(QM_QUEUE_CPU_RX_GDX, QM_WRED_PROFILE_CPU_RX, AQM_TYPE_NONE, QM_AGGR_PROF_DISABLED, QM_COPY_DEC_PROFILE_HIGH,
                                         0 /*res_profile*/, BUF_MNG_ALL_PASS_CNTR, 1 /*exclusive_priority*/, DDR_SPARE_ROOM_CPU_RX, DDR_SPARE_ROOM_CPU_RX, NULL);

    /* runner group 10 - covers normal, gdx (QM_QUEUE_CPU_RX_NORMAL+1) and exclusive (QM_QUEUE_CPU_RX_NORMAL+2), 4 pds per queue */
    rc = rc ? rc : drv_qm_init_rnr_group_cfg_nogsu(BB_ID_IMG(cpu_rx_runner_image) /*rnr_bb_id*/, CRDP_TM_REPROC_CPU_RX_THREAD_NUMBER /*rnr_task*/,                                             
                                         QM_QUEUE_CPU_RX_NORMAL /*first_queue_qm*/, QM_QUEUE_CPU_RX_EXCLUSIVE /*last_queue_qm*/,
                                         CRDP_CPU_RX_XPM_PD_FIFO_TABLE_ADDRESS /*pd_fifo_base*/, 2 /*pd_fifo_log2_size: 4 pds per queue, table size is 12 (not a power of 2)*/,
                                         CRDP_CPU_RX_XPM_UPDATE_FIFO_TABLE_ADDRESS /*upd_fifo_base*/, RDD_CPU_RX_XPM_UPDATE_FIFO_TABLE_SIZE /*upd_fifo_size*/,
                                         qm_rnr_group_10 /*rnr_group_idx*/, 0 /*reset*/);

    return rc;
}

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
int32_t qm_spdsvc_queues_init(void)
{
    int32_t rc;

    rc = drv_qm_init_q_context(QM_QUEUE_SPDSVC_ANALYZER, QM_WRED_PROFILE_CPU_RX, AQM_TYPE_NONE, QM_AGGR_PROF_DISABLED, QM_COPY_DEC_PROFILE_HIGH,
                               0 /*res_profile*/, BUF_MNG_ALL_PASS_CNTR, 0 /*exclusive_priority*/,
#ifdef CONFIG_BCM_QEMU_SIM
                               /* no epsram support in simulator, force ddr */
                               DDR_SPARE_ROOM_CPU_RX, DDR_SPARE_ROOM_CPU_RX,
#else
                               DDR_SPARE_ROOM_DEFAULT, DDR_SPARE_ROOM_DEFAULT,
#endif
                               NULL);

    rc = rc ? rc : drv_qm_set_ddr_copy_disable(QM_QUEUE_SPDSVC_ANALYZER, 1);

    rc = rc ? rc : drv_qm_init_rnr_group_cfg_nogsu(BB_ID_IMG(spdsvc_analyzer_runner_image) /*rnr_bb_id*/, CRDP_SPDSVC_ANALYZER_THREAD_NUMBER/*rnr_task*/,
                                         QM_QUEUE_SPDSVC_ANALYZER /*first_queue_qm*/, QM_QUEUE_SPDSVC_ANALYZER /*last_queue_qm*/,
                                         CRDP_SPDSVC_ANALYZER_PD_FIFO_TABLE_ADDRESS /*pd_fifo_base*/, CRDP_RDD_SPDSVC_ANALYZER_PD_FIFO_TABLE_LOG2_SIZE /*pd_fifo_log2_size*/,
                                         CRDP_SPDSVC_ANALYZER_UPDATE_FIFO_TABLE_ADDRESS/*upd_fifo_base*/, RDD_SPDSVC_ANALYZER_UPDATE_FIFO_TABLE_SIZE /*upd_fifo_size*/,
                                         qm_rnr_group_13 /*rnr_group_idx*/, 0 /*reset*/);
    if (rc)
        return rc;

    rc = drv_qm_init_q_context(QM_QUEUE_TCPSPDTEST_DOWNLOAD, QM_WRED_PROFILE_CPU_RX, AQM_TYPE_NONE, QM_AGGR_PROF_DISABLED, QM_COPY_DEC_PROFILE_HIGH,
                               0 /*res_profile*/, BUF_MNG_ALL_PASS_CNTR, 0 /*exclusive_priority*/,
#ifdef CONFIG_BCM_QEMU_SIM
                               /* no epsram support in simulator, force ddr */
                               DDR_SPARE_ROOM_CPU_RX, DDR_SPARE_ROOM_CPU_RX,
#else
                               DDR_SPARE_ROOM_DEFAULT, DDR_SPARE_ROOM_DEFAULT,
#endif
                               NULL);

    rc = rc ? rc : drv_qm_set_ddr_copy_disable(QM_QUEUE_TCPSPDTEST_DOWNLOAD, 1);

    rc = rc ? rc : drv_qm_init_rnr_group_cfg_nogsu(BB_ID_IMG(tcpspdtest_download_engine_runner_image) /*rnr_bb_id*/, CRDP_TCPSPDTEST_DOWNLOAD_THREAD_NUMBER/*rnr_task*/,
                                         QM_QUEUE_TCPSPDTEST_DOWNLOAD /*first_queue_qm*/, QM_QUEUE_TCPSPDTEST_DOWNLOAD /*last_queue_qm*/,
                                         CRDP_TCPSPDTEST_DOWNLOAD_PD_FIFO_TABLE_ADDRESS /*pd_fifo_base*/, CRDP_RDD_TCPSPDTEST_DOWNLOAD_PD_FIFO_TABLE_LOG2_SIZE /*pd_fifo_log2_size*/,
                                         CRDP_TCPSPDTEST_DOWNLOAD_UPDATE_FIFO_TABLE_ADDRESS/*upd_fifo_base*/, RDD_TCPSPDTEST_DOWNLOAD_UPDATE_FIFO_TABLE_SIZE /*upd_fifo_size*/,
                                         qm_rnr_group_14 /*rnr_group_idx*/, 0 /*reset*/);

    if (rc)
        return rc;

    rc = drv_qm_init_q_context(QM_QUEUE_TCPSPDTEST_UPLOAD, QM_WRED_PROFILE_CPU_RX, AQM_TYPE_NONE, QM_AGGR_PROF_DISABLED, QM_COPY_DEC_PROFILE_HIGH,
                               0 /*res_profile*/, BUF_MNG_ALL_PASS_CNTR, 0 /*exclusive_priority*/,
#ifdef CONFIG_BCM_QEMU_SIM
                               /* no epsram support in simulator, force ddr */
                               DDR_SPARE_ROOM_CPU_RX, DDR_SPARE_ROOM_CPU_RX,
#else
                               DDR_SPARE_ROOM_DEFAULT, DDR_SPARE_ROOM_DEFAULT,
#endif
                               NULL);

    rc = rc ? rc : drv_qm_set_ddr_copy_disable(QM_QUEUE_TCPSPDTEST_UPLOAD, 1);

    rc = rc ? rc : drv_qm_init_rnr_group_cfg_nogsu(BB_ID_IMG(tcpspdtest_upload_engine_runner_image) /*rnr_bb_id*/, CRDP_TCPSPDTEST_UPLOAD_THREAD_NUMBER/*rnr_task*/,                                             
                                         QM_QUEUE_TCPSPDTEST_UPLOAD /*first_queue_qm*/, QM_QUEUE_TCPSPDTEST_UPLOAD /*last_queue_qm*/,
                                         CRDP_TCPSPDTEST_UPLOAD_PD_FIFO_TABLE_ADDRESS /*pd_fifo_base*/, CRDP_RDD_TCPSPDTEST_UPLOAD_PD_FIFO_TABLE_LOG2_SIZE /*pd_fifo_log2_size*/,
                                         CRDP_TCPSPDTEST_UPLOAD_UPDATE_FIFO_TABLE_ADDRESS/*upd_fifo_base*/, RDD_TCPSPDTEST_UPLOAD_UPDATE_FIFO_TABLE_SIZE /*upd_fifo_size*/,
                                         qm_rnr_group_15 /*rnr_group_idx*/, 0 /*reset*/);

    return rc;
}
#endif

#if defined(CONFIG_RUNNER_SPU_OFFLOAD)
static void qm_spu_space_room_get(int16_t *headroom, int16_t *tailroom)
{
    *headroom = BCM_DCACHE_ALIGN(BCM_PKT_HEADROOM + PFKBUFF_PHEAD_OFFSET + SPU_OUTER_HDR_SIZE) - 
        sizeof(CPU_RX_PROPRIETARY_TAG_DATA_STRUCT); /* this possition to write proprietary tag ,afer it data starts */
    *tailroom = BCM_PKT_TAILROOM;
}

int32_t qm_spu_queue_init(void)
{
    int32_t rc;

    int16_t headroom = 0, tailroom = 0;

    qm_spu_space_room_get(&headroom, &tailroom);

    rc = ag_drv_qm_qm_ddr_spare_room_set(DDR_SPARE_ROOM_SPU, headroom, 0, tailroom, 1);

    rc = drv_qm_init_q_context(QM_QUEUE_SPU_REQUEST, QM_WRED_PROFILE_CPU_RX, AQM_TYPE_NONE, QM_AGGR_PROF_DISABLED, QM_COPY_DEC_PROFILE_COPY_TO_DDR, 
                               0 /*res_profile*/, BUF_MNG_ALL_PASS_CNTR, 0 /*exclusive_priority*/,
                               DDR_SPARE_ROOM_SPU, DDR_SPARE_ROOM_SPU,
                               NULL);

    rc = rc ? rc : drv_qm_init_rnr_group_cfg_nogsu(BB_ID_IMG(spu_request_runner_image) /*rnr_bb_id*/, IMAGE_1_IMAGE_1_SPU_REQUEST_THREAD_NUMBER/*rnr_task*/,                                             
                                         QM_QUEUE_SPU_REQUEST /*first_queue_qm*/, QM_QUEUE_SPU_REQUEST /*last_queue_qm*/,
                                         IMAGE_1_SPU_REQUEST_PD_FIFO_TABLE_ADDRESS /*pd_fifo_base*/, RDD_IMAGE_1_SPU_REQUEST_PD_FIFO_TABLE_LOG2_SIZE /*pd_fifo_log2_size*/,
                                         IMAGE_1_SPU_REQUEST_UPDATE_FIFO_TABLE_ADDRESS/*upd_fifo_base*/, RDD_SPU_REQUEST_UPDATE_FIFO_TABLE_SIZE /*upd_fifo_size*/,
                                         qm_rnr_group_16 /*rnr_group_idx*/, 0 /*reset*/);

    return rc;
}
#endif

static void qm_dhd_space_room_get(int16_t *headroom, int16_t *tailroom)
{
    *headroom = BCM_DCACHE_ALIGN(BCM_PKT_HEADROOM + PFKBUFF_PHEAD_OFFSET + SPU_OUTER_HDR_SIZE) -
        sizeof(DHD_QM_EXT_DATA_STRUCT); /* this possition to write proprietary tag ,afer it data starts */
    *tailroom = 0;
}

int32_t qm_dhd_queues_init(void)
{
    int32_t rc = 0, idx;
    int16_t headroom = 0, tailroom = 0;

    qm_dhd_space_room_get(&headroom, &tailroom);
    /* we add only EH before packet and proprietary tag will be part of the packet */
    rc = rc ? rc : ag_drv_qm_qm_ddr_spare_room_set(DDR_SPARE_ROOM_DHD_TX, headroom, 0, tailroom, 1);

    for (idx = 0; idx < RDPA_MAX_DHD_OFFL_RADIOS; idx++)
    {
        rc = rc ? rc : drv_qm_init_q_context(QM_QUEUE_DHD_TX_POST_0 + idx, QM_WRED_PROFILE_CPU_RX, AQM_TYPE_NONE, QM_AGGR_PROF_DISABLED, QM_COPY_DEC_PROFILE_COPY_TO_DDR, 
                                             0 /*res_profile*/, BUF_MNG_ALL_PASS_CNTR, 1 /*exclusive_priority*/,
                                             DDR_SPARE_ROOM_DHD_TX, DDR_SPARE_ROOM_DHD_TX, NULL);
    }

    /* runner group 11*/
    rc = rc ? rc : drv_qm_init_rnr_group_cfg_nogsu(BB_ID_IMG(dhd_tx_post_runner_image) /*rnr_bb_id*/, CRDP_TM_REPROC_DHD_TX_POST_UPDATE_FIFO_THREAD_NUMBER /*rnr_task*/,
                                         QM_QUEUE_DHD_TX_POST_0 /*first_queue_qm*/, QM_QUEUE_DHD_TX_POST_3 /*last_queue_qm*/,
                                         CRDP_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS /*pd_fifo_base*/, 2 /*pd_fifo_log2_size*/,
                                         CRDP_DHD_TX_POST_UPDATE_FIFO_TABLE_ADDRESS /*upd_fifo_base*/, CRDP_RDD_DHD_TX_POST_UPDATE_FIFO_TABLE_SIZE /*upd_fifo_size*/,
                                         qm_rnr_group_11 /*rnr_group_idx*/, 0 /*reset*/);

    return rc;
}


#if defined(SCORE_SUPPORT)
static int32_t data_trace_queue_ctx_set(int32_t qm_queue)
{
    qm_q_context queue_cfg = {};

    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.fpm_ug_or_bufmng = BUF_MNG_ALL_PASS_CNTR;
    queue_cfg.exclusive_priority = 1;
    queue_cfg.ddr_copy_disable = 1;
    queue_cfg.aggregation_disable = 1;
    queue_cfg.spare_room_0 = DDR_SPARE_ROOM_DEFAULT;
    queue_cfg.spare_room_1 = DDR_SPARE_ROOM_DEFAULT;

    return ag_drv_qm_q_context_set(qm_queue, &queue_cfg);
}


int32_t qm_data_trace_queue_init(void)
{
    int32_t rc = 0;

    rc = rc ? rc : data_trace_queue_ctx_set(QM_QUEUE_DATA_TRACE);

    /* runner group 17*/
    rc = rc ? rc : drv_qm_init_rnr_group_cfg_nogsu(BB_ID_IMG(data_trace_runner_image) /*rnr_bb_id*/, CRDP_DATA_TRACE_THREAD_NUMBER /*rnr_task*/,
                                         QM_QUEUE_DATA_TRACE /*first_queue_qm*/, QM_QUEUE_DATA_TRACE /*last_queue_qm*/,
                                         CRDP_DATA_TRACE_PD_FIFO_TABLE_ADDRESS /*pd_fifo_base*/, 2 /*pd_fifo_log2_size*/,
                                         CRDP_DATA_TRACE_UPDATE_FIFO_TABLE_ADDRESS /*upd_fifo_base*/, CRDP_RDD_DATA_TRACE_UPDATE_FIFO_TABLE_SIZE /*upd_fifo_size*/,
                                         qm_rnr_group_17 /*rnr_group_idx*/, 0 /*reset*/);

    return rc;
}
#endif
