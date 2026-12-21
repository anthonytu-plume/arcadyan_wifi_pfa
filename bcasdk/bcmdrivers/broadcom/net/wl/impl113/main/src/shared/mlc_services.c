/*
 * +--------------------------------------------------------------------------+
 *  MLC Services over IPC using the mlc_sync() scheme. See mlc_export.h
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
 * $Id: mlc_services.c 872359 2026-05-13 10:00:24Z $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * +--------------------------------------------------------------------------+
 */
#include <typedefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <mlc_defs.h>
#include <mlc_lib.h>
#include <mlc_services.h>

/*
 * +--------------------------------------------------------------------------+
 *  MLC History Logging service using the mlc_sync() scheme.
 *  MLO participating APs (MAP and AAPs) may log into a circular log buffer on
 *  the MAP. Logs are tracked by the MLC unit number and are interleaved by the
 *  order in which they are received on the MAP, in ISR context. A maximum of
 *  two 32bit and one 16bit argument may be logged.
 * +--------------------------------------------------------------------------+
 */
#if defined(MLC_SVC_HIST_BUILD)
#if defined(BCMDBG) || defined(BCMMLCDBG)
#define MLC_SVC_HIST_DEPTH      (1024)
#else
#define MLC_SVC_HIST_DEPTH      (256)
#endif

void // HIST Service control: Enable, Disable Show, Dump
mlc_svc_hist(mlc_svc_hist_op_t op)
{
} // mlc_svc_hist

void // Exported API for logging from any MLO participating AP ito MAP's buffer
mlc_log(mlc_log_id_t log_id, uint16 arg0, uint32 arg1, uint32 arg2)
{
} // mlc_log

static int // HIST Service callback registered on MAP
_mlc_svc_hist_cb(uint8 rqst_unit, mlc_sync_svc_t svc_idx,
                 void * svc_hist, mlc_sync_msg_t *sync_msg)
{
	return BCME_UNSUPPORTED;
} // _mlc_svc_hist_cb

#endif /* MLC_SVC_HIST_BUILD */

static int // HIST Service registration with MLC IPC driver
BCMATTACHFN(_mlc_svc_hist_attach)(mlc_ipc_t *ipc)
{
	int bcme = BCME_OK;
#if defined(MLC_SVC_HIST_BUILD)
	bcme = mlc_sync_svc_config(ipc->ev, mlc_sync_svc_hist_e, _mlc_svc_hist_cb, ipc);
	MLC_TRACE((MLC_FMT "ATTACH SVC %s %s\n", MLC_SVC_VAL,
		mlc_sync_svc_name(mlc_sync_svc_hist_e), bcme ? "KO" : "OK"));
#endif
	return bcme;
} // _mlc_svc_hist_attach

/*
 * +--------------------------------------------------------------------------+
 *  MLC IPC Service: Debug DUMP driver and registers mlc_sync_svc_dump_e
 * +--------------------------------------------------------------------------+
 */

static int // DUMP Service callback registered on MAP
_mlc_svc_dump_cb(uint8 rqst_unit, mlc_sync_svc_t svc_idx,
             void * svc_cbdata, mlc_sync_msg_t *sync_msg)
{
	mlc_ipc_t * ipc     = (mlc_ipc_t *)svc_cbdata;
#if defined(MLC_DUMP_BUILD)
	bool verbose        = TRUE;
	bool regs_dump      = TRUE;
	uint32 blk_bitmap   = MLC_BLK_ALL; // TOP, DMA, S2S, H2S, IPC
	uint32 dma_bitmap   = MLC_REG_ALL; // All DMA channels
	uint32 s2s_bitmap   = sync_msg->rqst[0];
	uint32 h2s_bitmap   = sync_msg->rqst[1];
	uint32 ipc_bitmap   = sync_msg->rqst[2];
	mlc_dump(ipc->dev, NULL, verbose, regs_dump, blk_bitmap, dma_bitmap,
	         s2s_bitmap, h2s_bitmap, ipc_bitmap);

	MLC_STATS_EXPR(ipc->svc[svc_idx].stats.exec_cnt++); // executed a svc rqst
	return BCME_OK;
#else  /* ! MLC_DUMP_BUILD */
	MLC_STATS_EXPR(ipc->svc[svc_idx].stats.fail_cnt++); // unsupported
	return BCME_UNSUPPORTED;
#endif /* ! MLC_DUMP_BUILD */
} // _mlc_svc_dump_cb

static int // DUMP Service registration with IPC driver
BCMATTACHFN(_mlc_svc_dump_attach)(mlc_ipc_t * ipc)
{
	int bcme = mlc_sync_svc_config(ipc->dev, mlc_sync_svc_dump_e, _mlc_svc_dump_cb, ipc);
	MLC_TRACE((MLC_FMT "ATTACH SVC %s %s\n", MLC_SVC_VAL,
		mlc_sync_svc_name(mlc_sync_svc_dump_e), bcme ? "KO" : "OK"));
	return bcme;
} // _mlc_svc_dump_attach

/*
 * +--------------------------------------------------------------------------+
 *  MLC IPC Service: Synchronize TIME mlc_sync_svc_time_e
 * +--------------------------------------------------------------------------+
 */

static int // TIME Service callback registered on MAP
_mlc_svc_time_cb(uint8 rqst_unit, mlc_sync_svc_t svc_idx,
             void * svc_cbdata, mlc_sync_msg_t *sync_msg)
{
	return BCME_UNSUPPORTED;
} // _mlc_svc_time_cb

static int // TIME Service registration with IPC driver
BCMATTACHFN(_mlc_svc_time_attach)(mlc_ipc_t * ipc)
{
	int bcme = mlc_sync_svc_config(ipc->dev, mlc_sync_svc_time_e, _mlc_svc_time_cb, ipc);
	MLC_TRACE((MLC_FMT "ATTACH SVC %s %s\n", MLC_SVC_VAL,
		mlc_sync_svc_name(mlc_sync_svc_time_e), bcme ? "KO" : "OK"));
	return bcme;
} // _mlc_svc_time_attach

int // Attach MLC over PCIE Services
BCMATTACHFN(mlc_svc_attach)(mlc_ipc_t * ipc)
{
	int bcme = BCME_OK;
	MLC_TRACE((MLC_FMT "ATTACH BGN\n", MLC_SVC_VAL));

	bcme += _mlc_svc_hist_attach(ipc);
	bcme += _mlc_svc_dump_attach(ipc);
	bcme += _mlc_svc_time_attach(ipc);

	MLC_TRACE((MLC_FMT "ATTACH END %s\n", MLC_SVC_VAL, bcme ? "KO" : "OK"));

	return bcme;
} // mlc_svc_attach
