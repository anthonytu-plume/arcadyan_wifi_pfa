/*
 * +--------------------------------------------------------------------------+
 *  MLC Services (over IPC) exported interface.
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: mlc_services.h 821234 2023-02-06 14:16:52Z $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * +--------------------------------------------------------------------------+
 */

#ifndef __mlc_services_h_included__
#define __mlc_services_h_included__

#if defined(DONGLEBUILD)
#include <mlc_export.h>

// #define MLC_SVC_HIST_BUILD

/*
 * +--------------------------------------------------------------------------+
 *  MLC History Logging Service.
 * +--------------------------------------------------------------------------+
 *  AAP and MAP may log events into a single history log maintained in MAP.
 *  A maximum of three arguments may be logged.
 *
 *  History Logging Service uses the MLC IPC ISR Sync Mode.
 * +--------------------------------------------------------------------------+
 */

typedef enum mlc_log_id
{
	mlc_log_halt_e              =   0,
	mlc_log_s2s_e               =   1,  // S2S event
	mlc_log_h2s_e               =   2,  // H2S event
	mlc_log_assoc_e             =   3,  // Station associated
	mlc_log_reassoc_e           =   4,  // Station Reassociated
	mlc_log_deassoc_e           =   5,  // Station disassociated
	mlc_log_mld_add_e           =   6,  // Add entry into AMT MLD
	mlc_log_mld_del_e           =   7,  // Del entry from AMT MLD
	mlc_log_mac_suspend_e       =   8,  // Suspend MAC/PSMr
	mlc_log_mac_flush_e         =   9,  // Flush FIFOs
	mlc_log_max_e               =  10,  // Maximum is 252

	mlc_svc_hist_op_e           = 252 // Control History Logging service
} mlc_log_id_t;

//  Prefix: [mlo_unit] [time]
#define _MLC_PREF_                "%u %8u "
#define MLC_LOG_FMT_TABLE                                                     \
{                                                                             \
	_MLC_PREF_ "HALT",                                                        \
	_MLC_PREF_ "S2S prio %u RD %u WR %u",                                     \
	_MLC_PREF_ "H2S ring %u RD %u WR %u",                                     \
	_MLC_PREF_ "  ASSOC idx %u 0x%08x 0x%08x",                                \
	_MLC_PREF_ "REASSOC idx %u 0x%08x 0x%08x",                                \
	_MLC_PREF_ "DEASSOC idx %u 0x%08x 0x%08x",                                \
	_MLC_PREF_ "MLD ADD idx %u 0x%08x 0x%08x",                                \
	_MLC_PREF_ "MLD DEL idx %u 0x%08x 0x%08x",                                \
	_MLC_PREF_ "MAC SUSPEND",                                                 \
	_MLC_PREF_ "MAC FLUSH"                                                    \
}                                                                             \

typedef union mlc_log
{
	uint32      u32[3];
	struct {
		uint8   log_id;                 // mlc_log_id_t
		uint8   unit : 4;               // mlo unit
		uint8   args : 4;               // number of arguments
		uint16  arg0;                   // 16bit arg0
		uint32  arg1;                   // 32bit arg1
		uint32  arg2;                   // 32bit arg2
	};
} mlc_log_t;

typedef enum mlc_svc_hist_op            // Control History service
{
	mlc_svc_hist_show_e         = 0,    // mlc_log_id 252
	mlc_svc_hist_dump_e         = 1,    // mlc_log_id 253
	mlc_svc_hist_enable_e       = 2,    // mlc_log_id 254
	mlc_svc_hist_disable_e      = 3     // mlc_log_id 255
} mlc_svc_hist_op_t;

#if  defined(MLC_SVC_HIST_BUILD)
// Run time control of the MLC history logging service
void mlc_svc_hist(mlc_svc_hist_op_t op);
// History Logging API exported
void mlc_log(mlc_log_id_t log_id, uint16 arg0, uint32 arg1, uint32 arg2);
#else
#define mlc_svc_hist(op)                       do { /* no-op */ } while(0)
#define mlc_log(_id_, _arg0_, _arg1_, _arg2_)  do { /* no-op */ } while(0)
#endif

#endif /* DONGLEBUILD */

#endif /* __mlc_services_h_included__ */
