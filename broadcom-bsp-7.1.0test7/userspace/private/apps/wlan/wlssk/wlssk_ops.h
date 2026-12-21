/***********************************************************************
 *
 *  Copyright (c) 2024 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:standard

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
 *
 ************************************************************************/

#ifndef __WLSSK_OPS_H__
#define __WLSSK_OPS_H__

#include <stdbool.h>
#include "cms.h"

typedef enum wlssk_op_code {
	WLSSK_OP_STOP_DEBUG_MONITOR = 1,
	WLSSK_OP_STOP_ECBD,
	WLSSK_OP_STOP_WSC,
	WLSSK_OP_STOP_HOSTAPD_WPASUPP,
	WLSSK_OP_STOP_NAS,
	WLSSK_OP_STOP_ACSD,
	WLSSK_OP_STOP_HSPOTAP,
	WLSSK_OP_STOP_BSD,
	WLSSK_OP_STOP_SSD,
	WLSSK_OP_STOP_TOAD,
	WLSSK_OP_STOP_VIS,
	WLSSK_OP_STOP_WBD_SLAVE,
	WLSSK_OP_STOP_WBD_MASTER,
	WLSSK_OP_STOP_AFCD,
	WLSSK_OP_STOP_QOSMGMTD,
	WLSSK_OP_STOP_APPEVENTD,
	WLSSK_OP_STOP_AIRIQ,
	WLSSK_OP_STOP_CEVENTD,
	WLSSK_OP_STOP_EAPD,
	WLSSK_OP_START_DEBUG_MONITOR,
	WLSSK_OP_RECONF_INTERFACE,
	WLSSK_OP_FORCEUP_INTERFACE,
	WLSSK_OP_START_EAPD,
	WLSSK_OP_START_CEVENTD,
	WLSSK_OP_START_NAS,
	WLSSK_OP_START_WSC,
	WLSSK_OP_START_BSD,
	WLSSK_OP_START_SSD,
	WLSSK_OP_START_TOAD,
	WLSSK_OP_START_ACSD,
	WLSSK_OP_RESTART_ACSD_PER_RADIO,
	WLSSK_OP_START_VIS,
	WLSSK_OP_START_APPEVENTD,
	WLSSK_OP_START_AIRIQ,
	WLSSK_OP_START_WBD_SLAVE,
	WLSSK_OP_START_HOSTAPD_WPASUPP,
	WLSSK_OP_START_FIPS,
	WLSSK_OP_START_WBD_MASTER,
	WLSSK_OP_START_AFCD,
	WLSSK_OP_START_QOSMGMTD,
	WLSSK_OP_START_ECBD,
	WLSSK_OP_START_WLDATAELD,
	WLSSK_OP_START_HSPOTAP,
	WLSSK_OP_MAX
} WLSSK_OP_CODE;

struct wlssk_opcode_func_mapping {
	void *func;
	bool per_radio;
	const char *op_name;
};

/* run wlconf to configure the specified wlX interface */
void wlssk_op_reconf_interface(unsigned int radio_index);
void wlssk_op_setup_interface(unsigned int radio_index);
void wlssk_op_start_interface(unsigned int radio_index);
void wlssk_op_forceup_interface(unsigned int radio_index);

/* run acs_cli2 to run restart on the specified radio, without restartind acsd2. */
void wlssk_op_restart_acsd2_per_radio(unsigned int radio_index);

/* Start acsd2. This means restarting auto channel selection on all wlan radios. */
void wlssk_op_start_acsd();
void wlssk_op_start_afcd();
void wlssk_op_start_airiq();
void wlssk_op_start_appeventd();
void wlssk_op_start_bsd();
void wlssk_op_start_ceventd();
void wlssk_op_start_debug_monitor();
void wlssk_op_start_eapd();
void wlssk_op_start_ecbd();
void wlssk_op_start_hostapd_wpasupp();
void wlssk_op_start_hspotap();
void wlssk_op_start_nas();
void wlssk_op_start_qosmgmtd();
void wlssk_op_start_ssd();
void wlssk_op_start_toad();
void wlssk_op_start_vis();
void wlssk_op_start_wbd_master();
void wlssk_op_start_wbd_slave();
void wlssk_op_start_wldataeld();
void wlssk_op_start_wsc();
void wlssk_op_stop_acsd();
void wlssk_op_stop_afcd();
void wlssk_op_stop_airiq();
void wlssk_op_stop_appeventd();
void wlssk_op_stop_bsd();
void wlssk_op_stop_ceventd();
int wlssk_op_stop_debug_monitor(void);
void wlssk_op_stop_eapd();
void wlssk_op_stop_ecbd();
void wlssk_op_stop_hostapd_wpasupp();
void wlssk_op_start_fips();
void wlssk_op_stop_hspotap();
void wlssk_op_stop_nas();
void wlssk_op_stop_qosmgmtd();
void wlssk_op_stop_ssd();
void wlssk_op_stop_toad();
void wlssk_op_stop_vis();
void wlssk_op_stop_wbd_master();
void wlssk_op_stop_wbd_slave();
void wlssk_op_stop_wldataeld();
void wlssk_op_stop_wsc();

const char *wlssk_op_to_string(WLSSK_OP_CODE opcode);

extern struct wlssk_opcode_func_mapping op_mapping_table[];

/* Forward declaration for operation list */
struct wlssk_op_list;

/* Operation execution engine */
void wlssk_op_list_execute(const struct wlssk_op_list *oplist);
UBOOL8 wlssk_op_list_validate(const struct wlssk_op_list *oplist);

/* Operation list management */
void wlssk_op_list_merge(struct wlssk_op_list *context, const struct wlssk_op_list *oplist);
void wlssk_op_list_dump(const struct wlssk_op_list *oplist);

#endif /* __WLSSK_OPS_H__ */
