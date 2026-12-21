/*
* <:copyright-BRCM:2025:DUAL/GPL:standard
* 
*    Copyright (c) 2025 Broadcom 
*    All Rights Reserved
* 
* Unless you and Broadcom execute a separate written software license
* agreement governing use of this software, this software is licensed
* to you under the terms of the GNU General Public License version 2
* (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
* with the following added to such license:
* 
*    As a special exception, the copyright holders of this software give
*    you permission to link this software with independent modules, and
*    to copy and distribute the resulting executable under terms of your
*    choice, provided that you also meet, for each linked independent
*    module, the terms and conditions of the license of that module.
*    An independent module is a module which is not derived from this
*    software.  The special exception does not apply to any modifications
*    of the software.
* 
* Not withstanding the above, under no circumstances may you combine
* this software in any way with any other Broadcom software provided
* under a license other than the GPL, without Broadcom's express prior
* written consent.
* 
* :>
*/

#ifndef __DATA_PATH_INIT_COMMON_CRDP__
#define __DATA_PATH_INIT_COMMON_CRDP__

/* DQM cannot host exactly 64K PDs, b/c some of the space is used for it's internal logic ('next-pointers').
 * So actual max size PDs is 65024. In addition, 192 PD entries required by QM copy machine before they are actually
 * pushed to DQM, leave us with max PDs = 64000. To avoid some corner cases, we also reserve few more. */
#define DEF_QM_PD_CONGESTION_CONTROL_THRESHOLD 64000

#define QM_COPY_DEC_PROFILE_LOW                0
#define QM_COPY_DEC_PROFILE_HIGH               1
#define QM_COPY_DEC_PROFILE_COPY_TO_DDR        7

/* log2 of CRDP_TM_DEFS_CSO_PDFIFO_QUEUE_SIZE (pds per CSO queue) */
#define CSO_PDFIFO_QUEUE_LOG2_SIZE             3

int32_t qm_cpu_rx_queues_init(void);
int32_t qm_dhd_queues_init(void);
#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
int32_t qm_spdsvc_queues_init(void);
#endif
#if defined(CONFIG_RUNNER_SPU_OFFLOAD)
int32_t qm_spu_queue_init(void);
#endif

#if defined(SCORE_SUPPORT)
int32_t qm_data_trace_queue_init(void);
#endif

int data_path_rdd_data_struct_init(dpi_params_t *p_dpi_cfg);
#endif

