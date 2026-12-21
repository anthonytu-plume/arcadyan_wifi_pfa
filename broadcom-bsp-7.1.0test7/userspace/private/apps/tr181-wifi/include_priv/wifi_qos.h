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
#ifndef __WIFI_QOS_H__
#define __WIFI_QOS_H__

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_object_event.h>
#include <amxd/amxd_object_expression.h>
#include <amxd/amxd_transaction.h>
#include <amxd/amxd_action.h>
#include <amxd/amxd_object_parameter.h>
#include <amxd/amxd_path.h>

#define LEN_QUEUE_INTERFACE 32
#define LEN_QUEUE_NAME 32

#define SSID_MAX_QUEUES 8

typedef void (*qos_queue_callback)(const amxd_object_t* object, int rc);

#ifdef BUILD_NEO_BDK

int wifi_qos_init(void);
int wifi_qos_cleanup(void);

bool wifi_qos_queues_exist(const amxd_object_t* owner, uint32_t* count, bool* enabled);

int wifi_qos_queue_add(bool enable, uint32_t precedence,
    uint32_t queue_id,
    const char* interface,
    const char* name,
    const amxd_object_t* owner,
    qos_queue_callback callback);

int wifi_qos_queue_remove(const amxd_object_t* owner, qos_queue_callback callback);
int wifi_qos_queue_activate(const amxd_object_t* owner, qos_queue_callback callback);
int wifi_qos_queue_deactivate(const amxd_object_t* owner, qos_queue_callback callback);

#else

static inline int wifi_qos_init(void)
{
    return 0;
}

static inline int wifi_qos_cleanup(void)
{
    return 0;
}

static inline bool wifi_qos_queues_exist(const amxd_object_t* owner, uint32_t* count, bool* enabled)
{
    (void)owner;
    if (count) {
        *count = 0;
    }
    if (enabled) {
        *enabled = false;
    }
    return false;
}

static inline int wifi_qos_queue_add(bool enable, uint32_t precedence,
    uint32_t queue_id,
    const char* interface,
    const char* name,
    const amxd_object_t* owner,
    qos_queue_callback callback)
{
    (void)enable;
    (void)precedence;
    (void)queue_id;
    (void)interface;
    (void)name;
    (void)owner;
    (void)callback;
    return 0;
}

static inline int wifi_qos_queue_remove(const amxd_object_t* owner, qos_queue_callback callback)
{
    (void)owner;
    (void)callback;
    return 0;
}

static inline int wifi_qos_queue_activate(const amxd_object_t* owner, qos_queue_callback callback)
{
    (void)owner;
    (void)callback;
    return 0;
}

static inline int wifi_qos_queue_deactivate(const amxd_object_t* owner, qos_queue_callback callback)
{
    (void)owner;
    (void)callback;
    return 0;
}

#endif // BUILD_NEO_BDK

#endif // __WIFI_QOS_H__
