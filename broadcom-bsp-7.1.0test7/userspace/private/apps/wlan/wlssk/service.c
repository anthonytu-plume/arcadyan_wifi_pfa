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

#include "service.h"
#include "wlssk_ops.h"
#include "debug.h"


void wlssk_start_services()
{
	wlssk_op_start_eapd();
	wlssk_op_start_ceventd();
	wlssk_op_start_nas();
	wlssk_op_start_wsc();
	wlssk_op_start_bsd();
	wlssk_op_start_ssd();
	wlssk_op_start_toad();
	wlssk_op_start_acsd();
	wlssk_op_start_vis();
	wlssk_op_start_appeventd();
	wlssk_op_start_airiq();
	wlssk_op_start_wbd_slave();
	wlssk_op_start_hostapd_wpasupp();
	wlssk_op_start_fips();
	wlssk_op_start_wbd_master();
	wlssk_op_start_afcd();
	wlssk_op_start_qosmgmtd();

#ifdef BUILD_RDKWIFI
	wlssk_op_start_ecbd();
#endif

	wlssk_op_start_wldataeld();
	wlssk_op_start_hspotap();

}


void wlssk_stop_services()
{
	wlssk_op_stop_debug_monitor();

#ifdef BUILD_RDKWIFI
	wlssk_op_stop_ecbd();
#endif

#ifndef RDK_BUILD
	wlssk_op_stop_wsc();
	wlssk_op_stop_hostapd_wpasupp();
	wlssk_op_stop_nas();
	wlssk_op_stop_acsd();
	wlssk_op_stop_hspotap();

	wlssk_op_stop_bsd();
	wlssk_op_stop_ssd();
	wlssk_op_stop_toad();
	wlssk_op_stop_vis();
	wlssk_op_stop_wbd_slave();
	wlssk_op_stop_wbd_master();
	wlssk_op_stop_afcd();
	wlssk_op_stop_qosmgmtd();
	wlssk_op_stop_appeventd();
	wlssk_op_stop_airiq();
	wlssk_op_stop_ceventd();
	wlssk_op_stop_eapd();
#endif /* RDK_BUILD */
}
