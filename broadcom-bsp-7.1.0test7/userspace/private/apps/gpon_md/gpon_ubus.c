/***********************************************************************
 *
 *  Copyright (c) 2020  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:gpon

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

#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "bcm_zbus_intf.h"
#include "bcm_ubus_intf.h"
#include "bcm_generic_hal.h"
#include <libubox/blobmsg_json.h>
#include "gpon_md_private.h"


/*!\file gpon_ubus.c
 * \brief gpon specific U-Bus methods.
 *
 */

static const struct blobmsg_policy policy_wanConf[] =
{
    [0] = { .name = "cmd", .type = BLOBMSG_TYPE_STRING },
    [1] = { .name = "arg", .type = BLOBMSG_TYPE_STRING },
};

void ubus_in_wanConf(const void *ctx, const void *req, void *method, void *msg)
{
    char *arg;
    struct blob_attr *blogMsg = (struct blob_attr*)msg;
    struct blob_attr *argsTable[ARRAY_SIZE(policy_wanConf)] = {};

    bcmuLog_notice("%p, %p, %p, %p", ctx, req, method, msg);

    if (0 != blobmsg_parse(policy_wanConf, ARRAY_SIZE(policy_wanConf),
            argsTable,
            blob_data(blogMsg),
            blob_len(blogMsg)))
    {
        bcmuLog_error("Failed to parse paramList");
        return;
    }

    arg = blobmsg_get_string(argsTable[1]);

    /*
     * Call Z-Bus generic method to do the real work.
     */
    zbus_in_wanConf("GPON", arg);
}

void bus_addCustomMethod(ZbusMethodInfo *customMethodP)
{
    snprintf(customMethodP->name, sizeof(customMethodP->name), "wanConf");
    customMethodP->intfHandler = ubus_in_wanConf;
    customMethodP->policy = policy_wanConf;
    customMethodP->policyEntries = ARRAY_SIZE(policy_wanConf);
}

void bus_out_reloadMcastCtrl(const ZbusAddr *dest, const char *cmd,
                             GponMcastParams *mcastDataP)
{
    UbusOutboundHandle *handle;
    int ret;

    if ((NULL == dest) || (NULL == cmd))
    {
        bcmuLog_error("one or more NULL input args");
          return;
    }

    bcmuLog_notice("Entered: ");

    handle = ubusIntf_getOutboundHandle(dest);
    if (NULL == handle)
    {
        bcmuLog_error("%s offline", dest->busName);
        return;
    }

    blobmsg_add_string(handle->buf, "cmd", cmd);
    blobmsg_add_u8(handle->buf, "igmpadmission", mcastDataP->igmpAdmission);
    blobmsg_add_u8(handle->buf, "joinforceforward", mcastDataP->joinForceForward);
    blobmsg_add_string(handle->buf, "igmpmcastifnames", mcastDataP->igmpMcastIfNames);
    blobmsg_add_string(handle->buf, "mcastbridgeifnames", mcastDataP->mcastBridgeIfNames);

    ret = ubus_invoke(handle->ctx, handle->id, "reloadMcastCtrl",
                      handle->buf->head,
                      NULL, NULL,
                      TIMEOUT_DEFAULT_METHOD_CALL);
    if (UBUS_STATUS_OK == ret)
    {
        bcmuLog_notice("reloadMcastCtrl ok");
    }
    else
    {
        bcmuLog_error("reloadMcastCtrl invoked [%s] (timeout=%d)",
                       ubus_strerror(ret), TIMEOUT_DEFAULT_METHOD_CALL);
    }

    ubusIntf_freeOutboundHandle(handle);
}
