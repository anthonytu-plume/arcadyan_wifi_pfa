/*
  <:copyright-BRCM:2022:proprietary:standard

  Copyright (c) 2022 Broadcom 
  All Rights Reserved

  This program is the proprietary software of Broadcom and/or its
  licensors, and may only be used, duplicated, modified or distributed pursuant
  to the terms and conditions of a separate, written license agreement executed
  between you and Broadcom (an "Authorized License").  Except as set forth in
  an Authorized License, Broadcom grants no license (express or implied), right
  to use, or waiver of any kind with respect to the Software, and Broadcom
  expressly reserves all rights in and to the Software and all intellectual
  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

  Except as expressly set forth in the Authorized License,

  1. This program, including its structure, sequence and organization,
  constitutes the valuable trade secrets of Broadcom, and you shall use
  all reasonable efforts to protect the confidentiality thereof, and to
  use this information only in connection with your use of Broadcom
  integrated circuit products.

  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
  AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
  WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
  RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
  ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
  FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
  COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
  TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
  PERFORMANCE OF THE SOFTWARE.

  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
  ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
  INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
  WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
  IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
  OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
  SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
  SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
  LIMITED REMEDY.
  :> 
*/

#ifndef __CROSSBOW_SPDSVC_H_INCLUDED__
#define __CROSSBOW_SPDSVC_H_INCLUDED__

#include "bcm_crossbow_spdsvc.h"

#define CROSSBOW_SPDSVC_DEF_STREAM     0

/* Maximum number of hardware streams for TR471 */
#define CROSSBOW_TR471_MAX_NUM_OF_HW_STREAMS    8

typedef enum {
    CROSSBOW_SPDSVC_STATE_IDLE,
    CROSSBOW_SPDSVC_STATE_TRANSMIT,
    CROSSBOW_SPDSVC_STATE_MAX
} crossbow_spdsvc_state_t;

typedef enum  {
    CROSSBOW_SPDSVC_THREAD_MODE_INVALID,
    CROSSBOW_SPDSVC_THREAD_MODE_HW_GEN
}_crossbow_spdsvc_thread_mode_t;

#define CROSSBOW_SOCKET_ID_SPDSVC    CROSSBOW_SOCKET_ID_TELEMETRY
#define PKT_DONE                     0
#define PKT_NOT_DONE                -1

typedef struct {
    unsigned char   *data;       /* data pointer */
    unsigned int    len;         /* packet length */
    int             l4_offset;   /* L4 header offset from data */
    int             lHdr_offset; /* Load Hdr offset from data */
} crossbow_spdsvc_ref_pkt_info_t;

typedef struct {
    uint32_t                           index;
    volatile   crossbow_spdsvc_state_t state;
    crossbow_spdsvc_tx_start_t         tx_start_params;
    crossbow_spdsvc_ref_pkt_info_t     ref_pkt;
    int                                tx_count;
} crossbow_spdsvc_hw_stream_t ;


typedef struct {
    int                                active_hw_stream_idx;
    spdsvc_tr471_burst_cmpl_func_t     tx_complete_cb;
    spdsvc_tr471_buff_alloc_func_t     buff_alloc_cb;
    spdsvc_tr471_buff_release_func_t   buff_release_cb;
    crossbow_spdsvc_hw_stream_t        cb_spdsvc_hw_stream[CROSSBOW_TR471_MAX_NUM_OF_HW_STREAMS];
} crossbow_spdsvc_hw_t ;

extern int crossbow_spdsvc_tr471_send_tx_pkts(int hw_stream_idx, crossbow_spdsvc_hw_t *cb_spdsvc_hw_p);

#define CROSSBOW_SPDSVC_PROCFS_INC(context,id)

#endif  /* defined(__CROSSBOW_SPDSVC_H_INCLUDED__) */
