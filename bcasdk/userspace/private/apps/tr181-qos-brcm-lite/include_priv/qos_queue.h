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

#ifndef __QOS_QUEUE_H__
#define __QOS_QUEUE_H__

#include <amxc/amxc.h>
#include <amxd/amxd_types.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>

/**
 * @file qos_queue.h
 * @brief QoS Queue object ODL callbacks
 *
 * This module provides callback functions for QoS.Queue.{i}. objects:
 *   - Action callbacks (del-inst, destroy): synchronous, can reject operation
 *   - Event callbacks (instance-added, object-changed): asynchronous notification
 *
 * ODL callback functions are exported with underscore prefix for Ambiorix auto-resolver.
 */

/**
 * @brief Initialize Queue module
 *
 * @param dm Pointer to data model (stored for later use)
 */
void qos_queue_init(amxd_dm_t* dm);

/**
 * @brief Cleanup Queue module
 */
void qos_queue_cleanup(void);

/*
 * ============================================================================
 * Queue Action Callbacks (registered in ODL %define)
 * ============================================================================
 * Called SYNCHRONOUSLY during the operation. Can return error to reject.
 */

/**
 * @brief Action callback when Queue instance deletion is requested
 *
 * Called BEFORE the instance is deleted. Can return error to reject deletion.
 * Use case: Check if queue is in use before allowing deletion.
 *
 * @return amxd_status_ok to allow deletion, error code to reject
 */
amxd_status_t _queue_action_del_inst(amxd_object_t* object,
                                     amxd_param_t* param,
                                     amxd_action_t reason,
                                     const amxc_var_t* const args,
                                     amxc_var_t* const retval,
                                     void* priv);

/**
 * @brief Action callback when Queue instance is being destroyed
 *
 * Called AFTER the instance is marked for deletion (cleanup phase).
 * Cannot reject at this point - use for resource cleanup.
 *
 * @return amxd_status_ok
 */
amxd_status_t _queue_action_destroy(amxd_object_t* object,
                                    amxd_param_t* param,
                                    amxd_action_t reason,
                                    const amxc_var_t* const args,
                                    amxc_var_t* const retval,
                                    void* priv);

/*
 * ============================================================================
 * Queue Event Callbacks (registered in ODL %populate)
 * ============================================================================
 * Called ASYNCHRONOUSLY after the operation completes. Cannot reject.
 */

/**
 * @brief Event callback when Queue instance is added
 *
 * Called AFTER a new Queue instance is created.
 * Use case: Initialize hardware queue, notify other modules.
 */
void _queue_evt_instance_added(const char* const sig_name,
                               const amxc_var_t* const data,
                               void* const priv);

/**
 * @brief Event callback when Queue instance parameters changed
 *
 * Called AFTER Queue parameter write completes.
 * Updates Status based on Enable value.
 */
void _queue_evt_instance_changed(const char* const sig_name,
                                 const amxc_var_t* const data,
                                 void* const priv);

#endif /* __QOS_QUEUE_H__ */
