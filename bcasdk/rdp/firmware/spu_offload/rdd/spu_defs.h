/*
* <:copyright-BRCM:2020:proprietary:standard
* 
*    Copyright (c) 2020 Broadcom 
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


#ifndef _SPU_DEFS_H_
#define _SPU_DEFS_H_

/* flexrm doorbell mode, limit to 512 PD per ring */
#define SPU_RING_SIZE           0x200

#define SPU_RING_SIZE_MASK       (SPU_RING_SIZE-1)
#define SPU_RING_ALIGN_ORDER    (12-3)
#define SPU_RING_ALIGN_MASK     ((1<<SPU_RING_ALIGN_ORDER)-1)
#define SPU_RING_DESC_SIZE      8
#define SPU_NUM_DESC_PER_REQ    7

/* matching flexrm definitions */
#define SPU_CMPL_RING_SIZE      1024*SPU_RING_DESC_SIZE
#define SPU_CMPL_RING_SIZE_MASK (SPU_CMPL_RING_SIZE-1)

#define ESP_SPI_LEN             4
#define ESP_SEQNO_LEN           4
#define ESP_SEQHI_LEN           4

/* SPU2 HW specific */
#define SPU2_FMD_SIZE           32
#define SPU2_DEC_STATUS_SIZE    2
#define SPU2_INVALID_ICV        1

/* crypto algorithm specific */
#define GCM_IV_SIZE             8

/* ESP mode specific */
#define ESP_MODE_TUNNEL         0
#define ESP_MODE_TRANSPORT      1

#define SPU_FIXED_FIELD_SIZE(_ip_hdr_size, _spu_hi_offset) (SPU2_FMD_SIZE + _ip_hdr_size + _spu_hi_offset)

#define SRC_TYPE      2
#define DEST_TYPE     3
#define HEADER_TYPE   1
#define NULL_TYPE     0

#define DME_STATUS_ERROR_MASK   0x3F  /* SPU has 5 error bits */
#define AE_TIMEOUT              0xFFC00000

#define CRYPTO_SESSION_SEQ_INFO_SIZE    128
#define SPU_PAD_INFO_LENGTH  2

/* flow specific information size */
#define FLOW_PREPEND_INFO_SIZE  8
#define FLOW_PREPEND_INFO_WORDS (FLOW_PREPEND_INFO_SIZE / 4)

/* largest replay window supported in offload mode */
#define MAX_REPLAY_WINDOW_SIZE  512

/* storing session and fpm info in one of the 32 bit SPU PD */
#define SPU_FPM_INFO_BUFID_SHIFT     0
#if (CHIP_VER >= RDP_GEN_100)
#define SPU_FPM_INFO_BUFID_WIDTH     PD_EGR_DDR_SBN_OR_FPM_F_WIDTH
#else
#define SPU_FPM_INFO_BUFID_WIDTH     PROCESSING_CPU_RX_DESCRIPTOR_FPM_NUM_F_WIDTH
#endif
#define SPU_FPM_INFO_BUFID_MASK     (1 << SPU_FPM_INFO_BUFID_WIDTH)-1
#define SPU_FPM_INFO_POOL_SHIFT     (SPU_FPM_INFO_BUFID_SHIFT + SPU_FPM_INFO_BUFID_WIDTH)
#if (CHIP_VER >= RDP_GEN_100)
#define SPU_FPM_INFO_POOL_WIDTH      PD_EGR_DDR_FPM_POOL_ID_F_WIDTH
#else
#define SPU_FPM_INFO_POOL_WIDTH      PROCESSING_CPU_RX_DESCRIPTOR_FPM_POOL_F_WIDTH
#endif
#define SPU_FPM_INFO_POOL_MASK      (1 << SPU_FPM_INFO_POOL_WIDTH)-1
#define SPU_SESSION_INFO_SHIFT      (SPU_FPM_INFO_POOL_SHIFT + SPU_FPM_INFO_POOL_WIDTH)
#define SPU_SESSION_INFO_WIDTH       6
#define SPU_SESSION_INFO_MASK       (1 << SPU_SESSION_INFO_WIDTH)-1
#define SPU_ESP_O_UDP_SHIFT         (SPU_SESSION_INFO_SHIFT + SPU_SESSION_INFO_WIDTH)
#define SPU_ESP_O_UDP_WIDTH         1
#define SPU_SESSION_IV_SIZE_SHIFT   (SPU_ESP_O_UDP_SHIFT + SPU_ESP_O_UDP_WIDTH)
#define SPU_SESSION_IV_SIZE_WIDTH   2
#define SPU_SESSION_IV_SIZE_MASK    (1 << SPU_SESSION_IV_SIZE_WIDTH)-1
#define SPU_OUTER_HDR_IPV6_SHIFT    (SPU_SESSION_IV_SIZE_SHIFT + SPU_SESSION_IV_SIZE_WIDTH)
#define SPU_OUTER_HDR_IPV6_WIDTH    1

#endif
