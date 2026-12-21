/***********************************************************************
 *
 *
<:copyright-BRCM:2025:proprietary:standard

   Copyright (c) 2025 Broadcom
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
 * \file vendor_controller.h
 *
 * Header file containing defines controlling the build of USP Agent,
 * which may be modified by the vendor
 *
 */
#ifndef VENDOR_CONTROLLER_H
#define VENDOR_CONTROLLER_H

#include <pthread.h>

/* Portions of the code in this file may have been refactored with the help of AI */

#define USP_CNTRL_AGENT_COMM_PATH      "/var/usp/robotcommpath"
typedef struct
{
    kv_vector_t *params; // key-value vector containing the full path to all params returned and their associated values
} usp_service_get_request_t;

typedef struct
{
    int *instance;            // Pointer to variable in which to return the instance number of the object that was created
    kv_vector_t *unique_keys; // Pointer to KV vector in which to return the names of the unique keys (and associated values) of the object that was created
} usp_service_add_request_t;

typedef struct
{
    char *obj_path;
} usp_service_delete_request_t;

typedef struct
{
    kv_vector_t *obj_paths; // Pointer to key/value vector in which to return the full path of all supported data model parameters/events/operations
} usp_service_get_supported_dm_request_t;

typedef struct
{
    str_vector_t *instances; // Pointer to string vector in which to return the full path of all object instances discovered (all paths end in '.')
} usp_service_get_instances_request_t;

typedef struct
{
    char *operate_path;
    kv_vector_t *args;          // Pointer to key-value vector in which to return the output arguments and associated values (only used if invoking a synchronous USP command)
} usp_service_operate_request_t;

//------------------------------------------------------------------------------
// The usp service initialze the vendorController_req_t structure, set new_request to true
// After the controller thread sends the request, it clears this flag.
// The async op is taken care of in the Request.{i} instance; the rest of the op is instantenous
typedef struct
{
    int new_request;                     // if 1, controller thread needs to process it
    int need_processing;                 // if 1, agent needs to process it; otherwise, new request cannot be executed
    Usp__Header__MsgType type;
    union
    {
        usp_service_get_request_t get;
        usp_service_get_supported_dm_request_t gsdm;
        usp_service_get_instances_request_t get_inst;
        usp_service_add_request_t add;
        usp_service_delete_request_t del;
        usp_service_operate_request_t operate;
    };
    
    // Fields for synchronous operations
    int request_completed;               // if 1, synchronous request has completed
    int request_error;                   // error code for synchronous request
    kv_vector_t *response_params;        // response parameters for synchronous request
    pthread_mutex_t request_mutex;       // mutex for synchronous request synchronization
    pthread_cond_t request_cond;         // condition variable for synchronous request synchronization
} vendorController_req_t;

#define VENDOR_REQ_TIMEOUT_SEC        5

void *controllerThreadMain(void *args);

#endif /* VENDOR_CONTROLLER_H */
