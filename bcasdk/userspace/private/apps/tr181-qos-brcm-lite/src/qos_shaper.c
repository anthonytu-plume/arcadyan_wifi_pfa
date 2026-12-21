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

/**
 * @file qos_shaper.c
 * @brief QoS Shaper object ODL callbacks implementation
 *
 * This module implements callback functions for QoS.Shaper.{i}. objects.
 *
 * Note: Shaper is ODL-defined but not actively used by WiFi in BDK 1.5.
 *       Will be fully implemented in BDK 2.0.
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_types.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>

#include <debug/sahtrace.h>

#include "qos_common.h"
#include "qos_shaper.h"

#define ME "qos-shaper"

/* Module-local data model pointer */
static amxd_dm_t* s_dm = NULL;

/*
 * ============================================================================
 * Module Init/Cleanup
 * ============================================================================
 */

void qos_shaper_init(amxd_dm_t* dm) {
    s_dm = dm;
    SAH_TRACEZ_INFO(ME, "Shaper module initialized");
}

void qos_shaper_cleanup(void) {
    s_dm = NULL;
    SAH_TRACEZ_INFO(ME, "Shaper module cleanup");
}

/*
 * ============================================================================
 * Shaper Action Callbacks (registered in ODL %define)
 * ============================================================================
 */

amxd_status_t _shaper_action_del_inst(amxd_object_t* object,
                                      UNUSED amxd_param_t* param,
                                      UNUSED amxd_action_t reason,
                                      UNUSED const amxc_var_t* const args,
                                      UNUSED amxc_var_t* const retval,
                                      UNUSED void* priv) {
    const char* path = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);
    SAH_TRACEZ_INFO(ME, "_shaper_action_del_inst called: path=%s", path ? path : "NULL");

    return amxd_status_ok;
}

amxd_status_t _shaper_action_destroy(amxd_object_t* object,
                                     UNUSED amxd_param_t* param,
                                     UNUSED amxd_action_t reason,
                                     UNUSED const amxc_var_t* const args,
                                     UNUSED amxc_var_t* const retval,
                                     UNUSED void* priv) {
    const char* path = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);
    SAH_TRACEZ_INFO(ME, "_shaper_action_destroy called: path=%s", path ? path : "NULL");

    return amxd_status_ok;
}

/*
 * ============================================================================
 * Shaper Event Callbacks (registered in ODL %populate)
 * ============================================================================
 */

void _shaper_evt_instance_added(UNUSED const char* const sig_name,
                                const amxc_var_t* const data,
                                UNUSED void* const priv) {
    const char* path = GETP_CHAR(data, "path");
    uint32_t index = GET_UINT32(data, "index");

    SAH_TRACEZ_INFO(ME, "_shaper_evt_instance_added called: path=%s, index=%u",
                    path ? path : "NULL", index);
}

void _shaper_evt_instance_changed(UNUSED const char* const sig_name,
                                  const amxc_var_t* const data,
                                  UNUSED void* const priv) {
    const char* path = GETP_CHAR(data, "path");
    SAH_TRACEZ_INFO(ME, "_shaper_evt_instance_changed called: path=%s", path ? path : "NULL");

    /* Check if Enable parameter was changed */
    const amxc_var_t* params = GETP_ARG(data, "parameters");
    if (params == NULL) {
        return;
    }

    const amxc_var_t* enable_var = GETP_ARG(params, "Enable");
    if (enable_var == NULL) {
        return;  /* Enable not changed */
    }

    /* Update Status based on Enable value */
    if (s_dm != NULL && path != NULL) {
        amxd_object_t* object = amxd_dm_findf(s_dm, "%s", path);
        if (object != NULL) {
            bool enable = amxd_object_get_value(bool, object, "Enable", NULL);
            amxd_object_set_value(cstring_t, object, "Status",
                                  enable ? "Enabled" : "Disabled");
            SAH_TRACEZ_INFO(ME, "Enable=%s -> Status=%s",
                            enable ? "true" : "false",
                            enable ? "Enabled" : "Disabled");
        }
    }
}
