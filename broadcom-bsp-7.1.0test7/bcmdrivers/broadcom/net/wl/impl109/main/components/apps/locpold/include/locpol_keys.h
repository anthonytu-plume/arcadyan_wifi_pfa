/*
 * LOCPOL config tags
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
 * $Id$
 */

#ifndef _LOCPOL_KEYS_H
#define _LOCPOL_KEYS_H

/**
 * @file
 * @brief Nvram keys shared between locpold, afcd, afcmd.
 *
 * This contains the various configuration parameters for locpold
 * related IPC info, debug info, rssi to distance parameters, and
 * various values for nvram keys.
 */

/* location policy daemon related keys in nvram */
static const char key_lp_locpold_mode[] = "locpold_mode";
static const char key_lp_ipc_type[]     = "locpold_ipc_type";
static const char key_lp_cmd_path[]     = "locpold_cmd_path";
static const char key_lp_timeout[]      = "locpold_timeout";
static const char key_lp_debug_level[]  = "locpold_debug_level";
static const char key_lp_gnss[]         = "locpol_gnss";
static const char key_lp_ap_indoor[]    = "locpol_ap_indoor";
#ifdef LOCPOLD_LOCATION_DATA_SURVEY
static const char key_lp_survey_url[]   = "locpol_survey_url";
static const char key_lp_survey_email[] = "locpol_survey_email";
#endif // LOCPOLD_LOCATION_DATA_SURVEY

#ifdef LOCPOL_MESH
static const char key_lp_mesh_status[]  = "multiap_mode";
#endif /* LOCPOL_MESH */

static const char key_mad_notif_timeout[]      = "locpol_mad_notif_timeout";
static const char key_mad_notif_duration[]     = "locpol_mad_notif_duration";
static const char key_gnss_notif_timeout[]     = "locpol_gnss_notif_timeout";
static const char key_gnss_notif_duration[]    = "locpol_gnss_notif_duration";

// TODO: Should be moved into mobappd app when available
static const char key_md_ipc_type[] = "mobappd_ipc_type";
static const char key_md_cmd_path[] = "mobappd_cmd_path";
static const char key_md_timeout[]  = "mobappd_timeout";

/* string literals found in nvram for locpold */
static const char val_lp_unix_socket[] = "unix_socket";

static const char val_lp_debug_level_err[]  = "Error";
static const char val_lp_debug_level_warn[] = "Notice";
static const char val_lp_debug_level_info[] = "Debug";

static const char val_lp_operating_mode_dis[]  = "Disabled";
static const char val_lp_operating_mode_en[]   = "Enabled";
static const char val_lp_operating_mode_test[] = "Test";

#endif /* _LOCPOL_KEYS_H */
