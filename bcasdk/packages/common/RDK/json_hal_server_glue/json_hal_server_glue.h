/***********************************************************************
 *
 *
<:copyright-BRCM:2020:proprietary:standard

   Copyright (c) 2020 Broadcom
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

#ifndef __JSON_HAL_SERVER_GLUE_H__
#define __JSON_HAL_SERVER_GLUE_H__

/*!\file json_hal_server_glue.h
 * \brief Header file for libjson_hal_server_glue.so, which contains common
 *        callback functions for the json_hal_server_xxx and other util 
 *        functions.
 *
 */

#include "bcm_retcodes.h"
#include "number_defs.h"

#define BUF_1024 1024


// From json_server_callbacks.c (executed in the context of the json server thread)
// These are "southbound" or "inbound" function calls.

int json_hal_server_glue_init(void *serverMsgHandle);

int json_hal_server_glue_getSchemaCb(const json_object *jmsg, int param_count, json_object *jreply);

int json_hal_server_glue_getParametersCb(const json_object *jmsg, int param_count, json_object *jreply);

int json_hal_server_glue_setParametersCb(const json_object *jmsg, int param_count, json_object *jreply);

int json_hal_server_glue_deleteObjectCb(const json_object *jmsg, int param_count, json_object *jreply);

int json_hal_server_glue_subscribeEventCb(const json_object *jmsg, int param_count, json_object *jreply);



// From generic_hal_callbacks.c (executed in the context of the generic hal thread)
// These are "northbound" or "outbound" function calls.

int json_hal_server_glue_publishKeyValueCb(int pub,
                                           const char *key, const char *value);

#endif /* __JSON_HAL_SERVER_GLUE__ */
