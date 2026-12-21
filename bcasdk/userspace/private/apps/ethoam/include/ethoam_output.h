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
 * ethoam_output.h -- the single home for the normative console format
 * (specification section 4.4) and for outputVersion.
 *
 *   <timestamp> [ethoam] <instance>: <event> [<key>=<value> ...]
 *
 * outputVersion starts at 1.  Within a major version changes are additive
 * only: new events and new trailing keys may appear, but existing event
 * names, key names, semantics and value encodings never change.
 */
#ifndef _ETHOAM_OUTPUT_H_
#define _ETHOAM_OUTPUT_H_

#include <stdarg.h>
#include <stddef.h>
#include "ethoam_common.h"

#define ETHOAM_OUTPUT_VERSION   1
#define ETHOAM_DAEMON_VERSION   ETHOAM_VERSION

#define ETHOAM_TS_MODE_REALTIME  0
#define ETHOAM_TS_MODE_MONO      1

extern int ethoam_ts_mode;

/* Render one complete line (no trailing newline) into buf. */
int ethoam_format_line(char *buf, size_t len, int inst, const char *fmt, ...);
int ethoam_vformat_line(char *buf, size_t len, int inst, const char *fmt,
                        va_list ap);

/*
 * Daemon-side event sink.  Formats the line and hands it to every CLI
 * connection subscribed to <inst>.  Implemented in ethoam_output.c and wired
 * to the IPC server by ethoam_output_set_sink().
 */
typedef void (*ethoam_sink_fn)(int inst, const char *line, void *arg);

void ethoam_output_set_sink(ethoam_sink_fn fn, void *arg);
void ethoam_emit(int inst, const char *fmt, ...);

#endif /* _ETHOAM_OUTPUT_H_ */
