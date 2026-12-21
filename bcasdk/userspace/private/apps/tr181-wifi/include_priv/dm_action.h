/***********************************************************************
 *
 *
<:copyright-BRCM:2026:proprietary:standard

   Copyright (c) 2026 Broadcom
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
 *
 ************************************************************************/

#ifndef DM_ACTION_H
#define DM_ACTION_H

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>

typedef amxd_status_t (*wifi_get_handler_fn)(const amxd_object_t* object, const char* name, amxc_var_t* const action_retval);

typedef struct _wifi_get_handler_t {
    const char* parameter;
    wifi_get_handler_fn handler;
} wifi_get_handler_t;

amxd_status_t _ssid_instance_add(amxd_object_t* template_object,
	amxd_param_t* param,
	amxd_action_t reason,
	const amxc_var_t* const args,
	amxc_var_t* const retval,
	void* priv);

amxd_status_t _ssid_instance_destroy(amxd_object_t* instance_object,
	amxd_param_t* param,
	amxd_action_t reason,
	const amxc_var_t* const args,
	amxc_var_t* const retval,
	void* priv);

amxd_status_t _radio_instance_add(amxd_object_t* template_object,
	amxd_param_t* param,
	amxd_action_t reason,
	const amxc_var_t* const args,
	amxc_var_t* const retval,
	void* priv);

amxd_status_t _radio_instance_destroy(amxd_object_t* instance_object,
	amxd_param_t* param,
	amxd_action_t reason,
	const amxc_var_t* const args,
	amxc_var_t* const retval,
	void* priv);
                                
amxd_status_t _radio_set_operating_standards(amxd_object_t* object,
	amxd_param_t* param,
	amxd_action_t reason,
	const amxc_var_t* const args,
	amxc_var_t* const retval,
	void* priv);

amxd_status_t _radio_get_parameter(amxd_object_t* const object,
	amxd_param_t* const param,
	amxd_action_t reason,
	const amxc_var_t* const args,
	amxc_var_t* const action_retval,
	void* priv);

amxd_status_t _radio_get_stats(amxd_object_t* const object,
	amxd_param_t* const param,
	amxd_action_t reason,
	const amxc_var_t* const args,
	amxc_var_t* const action_retval,
	void* priv);

amxd_status_t _ssid_get_stats(amxd_object_t* const object,
	amxd_param_t* const param,
	amxd_action_t reason,
	const amxc_var_t* const args,
	amxc_var_t* const action_retval,
	void* priv);

amxd_status_t _ssid_get_parameter(amxd_object_t* ssid_object,
	amxd_param_t* param,
	amxd_action_t reason,
	const amxc_var_t* const args,
	amxc_var_t* const retval,
	void* priv);

amxd_status_t _associated_device_instance_add(amxd_object_t* object,
	amxd_param_t* param,
	amxd_action_t reason,
	const amxc_var_t* const args,
	amxc_var_t* const retval,
	void* priv);

amxd_status_t _associated_device_get_params(amxd_object_t* const object,
	amxd_param_t* const param,
	amxd_action_t reason,
	const amxc_var_t* const args,
	amxc_var_t* const action_retval,
	void* priv);

amxd_status_t _associated_device_get_stats(amxd_object_t* const object,
	amxd_param_t* const param,
	amxd_action_t reason,
	const amxc_var_t* const args,
	amxc_var_t* const ret_val,
	void* priv);

#endif
