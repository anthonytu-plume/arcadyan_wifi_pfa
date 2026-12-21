/*
 * <:copyright-BRCM:2026:proprietary:standard
 * 
 *    Copyright (c) 2026 Broadcom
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
#ifndef __RUT_QOS_BATCH_H__
#define __RUT_QOS_BATCH_H__


/*!\file rut_qos_batch.h
 * \brief System level interface functions for QoS batch for nftables functionality.
 *
 * The functions in this file should only be called by
 * RCL, STL, and other RUT functions.
 */
#include "rut_util.h"

typedef struct
{
    FILE *batchFile;
    UINT32 batchDepth;
    UINT32 commandCount;
} QosNftBatchContext;

#ifdef SUPPORT_NF_TABLES
#define QOS_NFT_BATCH_FILE     "/var/qos_batch.nft"
#define QOS_NFT_BATCH_FILE_BAK "/var/qos_batch.nft.bak"

extern __thread QosNftBatchContext g_qosBatchCtx;

void rutQos_startBatchMode(void);
void rutQos_endBatchMode(void);
UBOOL8 rutQos_inBatchMode(void);
void rutQos_addBatchCommand(const char *cmd);

/** 
 * Execute command - for nftables builds, adds to batch if in batch mode,
 * otherwise executes immediately. For iptables builds, executes immediately.
 * This wrapper eliminates repetitive batch mode checks throughout the code.
 * 
 * @param caller  (IN) Caller function name for logging
 * @param cmd     (IN) The command to execute (nft, ebtables, or iptables)
 */
static inline void rutQos_doCommand(const char *caller, char *cmd)
{
   if (rutQos_inBatchMode())
      rutQos_addBatchCommand(cmd);
   else
      rut_doSystemAction(caller, cmd);
}

#else
// No-op macros for iptables builds
#define rutQos_startBatchMode()
#define rutQos_endBatchMode()
#define rutQos_inBatchMode() (FALSE)
#define rutQos_addBatchCommand(cmd)
#define rutQos_doCommand(caller, cmd) rut_doSystemAction(caller, cmd)
#endif

#endif // __RUT_QOS_BATCH_H__

