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

#ifndef _HW_DEFS_
#define _HW_DEFS_

typedef enum
{
	HASH_TABLE_CFG_FIRST = 0,
	HASH_TABLE_CFG_0    = 0,
	HASH_TABLE_CFG_1    = 1,
	HASH_TABLE_CFG_2    = 2,
	HASH_TABLE_CFG_3    = 3,
	HASH_TABLE_CFG_4    = 4,
	HASH_TABLE_CFG_5    = 5,
	HASH_TABLE_CFG_6    = 6,
	HASH_TABLE_CFG_7    = 7,
	HASH_TABLE_CFG_LAST = 7
} rdd_hash_table_cfg;

typedef enum
{
    PSRAM_FIRST = 0,
    PSRAM_IPSRAM_0 = 0,
    PSRAM_IPSRAM_1 = 1,
    PSRAM_EPSRAM = 2,
    PSRAM_LAST = 2,
} rdd_psram;

#define HASH_ENGINE_CAM  7
extern int32_t __bb_id_pm_rnr(int32_t rnr_idx);

/* GSU */
/* 8 GSUs on 2 TM runners: global gsu 0-4 = LAN ports on TM runner 0; gsu 5 = WAN, 6 = CPU_RX, 7 = service queues on TM runner 1
 * (relative slots 0, 1, 2; the no-GSU reprocessing slots follow behind them).
 * TODO(HW): confirm the BB ids of the egress GSUs - the table was inherited from the 6885 layout */
#define BB_ID_GSU(gsu_idx)                          ((gsu_idx) < 5 ? BB_ID_GSU0_EGRNNI0_EGRESS0_HALF0_ID + (gsu_idx) : BB_ID_GSU0_EGRPON0_EGRESS0_HALF0_ID + ((gsu_idx)-5))
#define NUM_GSU_AT_TM_RNR_IDX(tm_rnr_idx)           (((tm_rnr_idx) == 0) ? 5 : 3)
#define TM_RNR_IDX_FROM_GSU_IDX(gsu_idx)            (((gsu_idx) > 4) ? 1 : 0)
#define TM_RNR_RELATIVE_IDX_FROM_GSU_IDX(gsu_idx)   (((gsu_idx) > 4) ? ((gsu_idx) - 5) : (gsu_idx))
#define GSU_IDX_IS_LAN(gsu_idx)                     ((gsu_idx) < 5)
#define GSU_IDX_IS_WAN(gsu_idx)                     ((gsu_idx) == 5)
#define SERVICE_Q_GSU_IDX                           7
#define CPU_RX_GSU_IDX                              6

/* BBH_TX */
/* single egress BBH_TX: all TM runners use instance 0 */
#define BBHTX_IDX_FROM_TM_RNR_IDX(tm_rnr_idx)       (0)
#define BB_ID_BBHTX(idx)                            BB_ID_BBHTX0_EGRNNI0_EGRESS0_HALF0_ID /* TODO: confirm BB id with HW */
#define BBHTX_CHANNEL_WAN0                          5
#define PORT_IDX_BBHTX(relative_gsu_idx)            (relative_gsu_idx)
#define BBHTX_2_CHANNEL_IPTV                        6
#define BBHTX_2_CHANNEL_TX_MIRROR                   7
/* TODO: ABS/CSO_0/CSO_1 have no channel on the single BBH_TX yet (collide with LAN2-4) */
#define BBHTX_2_CHANNEL_ABS                         2
#define BBHTX_2_CHANNEL_CSO_0                       3
#define BBHTX_2_CHANNEL_CSO_1                       4
#define BBHTX_2_CHANNEL_CPU0                        48
#define BBHRX_2_LINKED_BBHTX_TOTAL                  3 /* IPTV, MIRROR, CPU_TX_FORWARD */

/* RNR */
#define BB_ID_TM_RNR(tm_rnr_idx)                    (BB_ID_TM0_EGRNNI0_EGRESS0_HALF0_ID+(tm_rnr_idx))
#define BB_ID_RNR(rnr_idx)                          ((rnr_idx >= NUM_OF_PROCESSING_RUNNERS) ? BB_ID_TM_RNR(rnr_idx-NUM_OF_PROCESSING_RUNNERS) : __bb_id_pm_rnr(rnr_idx))
#define BB_ID_IMG(img_idx)                          BB_ID_RNR(get_runner_idx(img_idx))

/* GSU_MEM */
#define BB_ID_PDFIFO(idx)                           (BB_ID_PDFIFO0_EGRNNI0_EGRESS0_HALF0_ID+(idx))

/* MIRRNR */
#define MIRRNR_IDX                    				0 /* TM idx: mirror tasks run on the LAN TM runner */
#define BB_ID_MIRRNR       							BB_ID_TM_RNR(MIRRNR_IDX)
#define IS_MIRRNR(tm_rnr_idx)           			((tm_rnr_idx) == MIRRNR_IDX)

/* SERVICE_Q */
#define SQRNR_IDX									1 /* TM idx: service queues run on the WAN/CPU_RX/SQ TM runner */

#endif
