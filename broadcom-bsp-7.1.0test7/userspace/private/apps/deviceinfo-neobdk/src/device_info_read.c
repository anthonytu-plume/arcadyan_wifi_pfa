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

/****************************************************************************
 * Ambiorix parameter read actions 
 ****************************************************************************/
#include <string.h>

/* amxp_signal.h uses amxc_lqueue_t; include queue types before amxp. */
#include <amxc/amxc_lqueue.h>
#include <amxp/amxp_signal.h>

#include <amxc/amxc_variant.h>
#include <amxd/amxd_action.h>
#include <amxd/amxd_parameter.h>

#include "devinfo_probe.h"

/*
 * Single read handler referenced from device-info.odl for volatile parameters.
 * ODL uses "deviceinfo_param_read"; libamxo import resolver resolves _deviceinfo_param_read.
 * Dispatches on TR-181 / Broadcom parameter name.
 */
amxd_status_t _deviceinfo_param_read(amxd_object_t *object,
				    amxd_param_t *param,
				    amxd_action_t reason,
				    const amxc_var_t *const args,
				    amxc_var_t *const retval,
				    void *priv);

amxd_status_t _deviceinfo_param_read(amxd_object_t *object,
				    amxd_param_t *param,
				    amxd_action_t reason,
				    const amxc_var_t *const args,
				    amxc_var_t *const retval,
				    void *priv)
{
	char buf[512];
	const char *name;

	(void)object;
	(void)args;
	(void)priv;

	if (reason != action_param_read && reason != action_any)
		return amxd_status_function_not_implemented;

	if (param == NULL || retval == NULL)
		return amxd_status_unknown_error;

	name = amxd_param_get_name(param);
	if (name == NULL)
		return amxd_status_unknown_error;

	if (!strcmp(name, "additionalHardwareVersion")) {
		devinfo_probe_additional_hardware_version(buf, sizeof(buf));
		amxc_var_set_cstring_t(retval, buf);
		return amxd_status_ok;
	}
	if (!strcmp(name, "softwareVersion")) {
		devinfo_probe_software_version(buf, sizeof(buf));
		amxc_var_set_cstring_t(retval, buf);
		return amxd_status_ok;
	}
	if (!strcmp(name, "additionalSoftwareVersion")) {
		devinfo_probe_additional_software_version(buf, sizeof(buf));
		amxc_var_set_cstring_t(retval, buf);
		return amxd_status_ok;
	}
	if (!strcmp(name, "X_BROADCOM_COM_SwBuildTimestamp")) {
		devinfo_probe_sw_build_timestamp(buf, sizeof(buf));
		amxc_var_set_cstring_t(retval, buf);
		return amxd_status_ok;
	}
	if (!strcmp(name, "hardwareVersion")) {
		devinfo_probe_hardware_version(buf, sizeof(buf));
		amxc_var_set_cstring_t(retval, buf);
		return amxd_status_ok;
	}
	if (!strcmp(name, "X_BROADCOM_COM_DslPhyDrvVersion")) {
		devinfo_probe_dsl_phy_version(buf, sizeof(buf));
		amxc_var_set_cstring_t(retval, buf);
		return amxd_status_ok;
	}
	if (!strcmp(name, "X_BROADCOM_COM_VoiceServiceVersion")) {
		devinfo_probe_voice_service_version(buf, sizeof(buf));
		amxc_var_set_cstring_t(retval, buf);
		return amxd_status_ok;
	}

	return amxd_status_function_not_implemented;
}
