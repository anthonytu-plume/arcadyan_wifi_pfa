/******************************************************************************
 *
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
 * :>
 *
 *****************************************************************************/

/*
 * ethoam_1731.h -- ITU-T Y.1731 (G.8013) performance monitoring: two-way
 * frame delay, frame loss, synthetic loss, and AIS / LCK reception.
 */
#ifndef _ETHOAM_1731_H_
#define _ETHOAM_1731_H_

#include <stdint.h>
#include "ethoam_common.h"
#include "ethoam_wire.h"
#include "ethoam_1ag.h"
#include "ethoam_ipc.h"

/*
 * Y.1731 performance measurements are transactions: the CLI blocks, but the
 * daemon does not.  Each request becomes a pending transaction with its own
 * timer so the event loop keeps servicing every other instance; a daemon that
 * waited inline for a reply would stall the CCM timers of other instances and
 * produce false LOC alarms.
 */
int  ethoam_1731_send_dmm(const ethoam_ipc_req_t *req, int client,
                          char *err, size_t errlen);
int  ethoam_1731_send_lmm(const ethoam_ipc_req_t *req, int client,
                          char *err, size_t errlen);
int  ethoam_1731_send_slm(const ethoam_ipc_req_t *req, int client,
                          char *err, size_t errlen);

/* Responder and initiator receive paths for the 0x8902 PM opcodes. */
int  ethoam_1731_rx(ethoam_cfm_t *c, ethoam_mep_t *m,
                    const ethoam_rxpkt_t *pkt, const uint8_t *pdu, int len);

/* Cancel every transaction owned by an instance (called from stop). */
void __maybe_unused ethoam_1731_cancel_inst(int inst);

/* Drop the reply path of a client that disconnected mid-transaction. */
void ethoam_txn_client_gone(int client);

#endif /* _ETHOAM_1731_H_ */
