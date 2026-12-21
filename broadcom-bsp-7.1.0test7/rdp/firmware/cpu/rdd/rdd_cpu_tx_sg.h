/*
* <:copyright-BRCM:2022:proprietary:standard
* 
*    Copyright (c) 2022 Broadcom 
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

#ifndef _RDD_CPU_TX_SG_H_
#define _RDD_CPU_TX_SG_H_

#ifdef CONFIG_RUNNER_CPU_TX_FRAG_GATHER
#define RUNNER_CPU_TX_MAX_SG_FRAGS    4

extern uint32_t  g_cpu_tx_abs_skb_counter;
extern uint32_t  g_cpu_tx_abs_frag_skb_counter;
extern uint32_t  g_cpu_tx_abs_non_frag_skb_counter;
extern uint32_t  g_cpu_tx_abs_frag_skb_error_counter;

void rdd_sg_context_get(SG_CONTEXT_ENTRY_STRUCT *sg_context_ptr, uint8_t task_index);
void rdd_sg_desc_get(SG_DESC_ENTRY_STRUCT *sg_desc_ptr, uint8_t task_index);
int rdd_sg_debug_info_disp(bdmf_session_handle session);
#endif

#ifdef CONFIG_CPU_TX_MCORE
void rdd_rnr_cntr_get(RNR_COUNTER_REPLY_ENTRY_STRUCT *rnr_cntr_ptr, uint8_t task_index);
int rdd_sync_cntr_display(bdmf_session_handle session);
int rdd_sync_cntr_clear(bdmf_session_handle session);
int rdd_cpu_tx_mcore_cfg(bdmf_session_handle session, uint32_t enable);

#define CPU_TX_TASK_NUMBER    3
#else
#define CPU_TX_TASK_NUMBER    2
#endif

#endif /* _RDD_CPU_TX_SG_H_ */

