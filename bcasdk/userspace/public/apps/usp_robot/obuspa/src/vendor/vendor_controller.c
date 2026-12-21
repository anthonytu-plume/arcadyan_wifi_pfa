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
 * \file vendor_controller.c
 *
 */
#include <errno.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/un.h>
#include <unistd.h>
#include "os_utils.h"
#include "usp_err_codes.h"
#include "usp_api.h"
#include "common_defs.h"
#include "kv_vector.h"
#include "text_utils.h"
#include "vendor_controller.h"
#include "usp-msg.pb-c.h"
#include "vendor_op.h"

/* Portions of the code in this file may have been refactored with the help of AI */

// The request that the controller thread needs to process
extern vendorController_req_t vendorRequest;
extern char brokerVersion[24];

/* the controller part of this robot reaches out to the Broker to get the value for 
 * Device.LocalAgent.SoftwareVersion
 */
int GetBrokerVersion(void)
{
    kv_vector_t kvv_params;
    kv_pair_t *kv;
    char errMsg[128] = {0};
    int err = USP_ERR_OK;

    /* free at the controller thread after handling the request */
    USP_ARG_Init(&kvv_params);
    USP_ARG_Add(&kvv_params,"Device.LocalAgent.SoftwareVersion",NULL);
    USP_SERVICE_Get(&kvv_params, VENDOR_REQ_TIMEOUT_SEC, errMsg, sizeof(errMsg));

    /* save the response to the data model, I only expect 1 parameter in the response */
    if (kvv_params.num_entries == 1)
    {
        kv = &kvv_params.vector[0];
        assert(kv->value != NULL);
        strlcpy(brokerVersion,kv->value,sizeof(brokerVersion));
    }
    else
    {
        printf("Get of Device.LocalAgent.SoftwareVersion returns more than 1 entry in the response.  Something is wrong!\n");
    }
    USP_ARG_Destroy(&kvv_params);
    return (err);
}

void processVendorRequest()
{
    char errMsg[128] = {0};
    int i;
    int err = USP_ERR_OK;
    
    printf("Controller thread processing vendor request type: %d\n", vendorRequest.type);
    
    if (vendorRequest.type == USP__HEADER__MSG_TYPE__GET)
    {
        kv_vector_t *kvv_params;
        kv_pair_t *kv;
        
        kvv_params = vendorRequest.get.params;
        if (kvv_params != NULL)
        {
            err = USP_SERVICE_Get(kvv_params, VENDOR_REQ_TIMEOUT_SEC, errMsg, sizeof(errMsg));
            if (err != USP_ERR_OK)
            {
                printf("Controller thread: GET request failed with error %d: %s\n", err, errMsg);
            }
            else
            {
                printf("Controller thread: GET request completed successfully\n");
                
                // Store response parameters for synchronous requests
                if (kvv_params->num_entries > 0)
                {
                    vendorRequest.response_params = USP_MALLOC(sizeof(kv_vector_t));
                    if (vendorRequest.response_params != NULL)
                    {
                        // Copy the response parameters
                        USP_ARG_Init(vendorRequest.response_params);
                        for (i=0; i<(kvv_params->num_entries); i++)
                        {
                            kv = &kvv_params->vector[i];
                            if (kv->value != NULL)
                            {
                                printf("  GET result: %s = %s\n", kv->key, kv->value);
                                USP_ARG_Add(vendorRequest.response_params, kv->key, kv->value);
                            }
                        }
                    }
                }
            }
            
            // Signal completion for synchronous requests
            pthread_mutex_lock(&vendorRequest.request_mutex);
            vendorRequest.request_completed = 1;
            vendorRequest.request_error = err;
            pthread_cond_signal(&vendorRequest.request_cond);
            pthread_mutex_unlock(&vendorRequest.request_mutex);
            
            USP_ARG_Destroy(kvv_params);
            USP_FREE(kvv_params);
        }
    }
    else if (vendorRequest.type == USP__HEADER__MSG_TYPE__SET)
    {
        kv_vector_t *kvv_params = vendorRequest.get.params; // Note: using get.params for SET too
        if (kvv_params != NULL)
        {
            err = USP_SERVICE_Set(kvv_params, VENDOR_REQ_TIMEOUT_SEC, errMsg, sizeof(errMsg));
            if (err != USP_ERR_OK)
            {
                printf("Controller thread: SET request failed with error %d: %s\n", err, errMsg);
            }
            else
            {
                printf("Controller thread: SET request completed successfully\n");
            }
            
            // Signal completion for synchronous requests
            pthread_mutex_lock(&vendorRequest.request_mutex);
            vendorRequest.request_completed = 1;
            vendorRequest.request_error = err;
            pthread_cond_signal(&vendorRequest.request_cond);
            pthread_mutex_unlock(&vendorRequest.request_mutex);
            
            USP_ARG_Destroy(kvv_params);
            USP_FREE(kvv_params);
        }
    }
    else if (vendorRequest.type == USP__HEADER__MSG_TYPE__OPERATE)
    {
        if (vendorRequest.operate.operate_path != NULL && vendorRequest.operate.args != NULL)
        {
            char *cmd_key = NULL;
            err = USP_SERVICE_Operate(vendorRequest.operate.operate_path, 
                                    vendorRequest.operate.args, 
                                    VENDOR_REQ_TIMEOUT_SEC, 
                                    &cmd_key, errMsg, sizeof(errMsg));
            if (err != USP_ERR_OK)
            {
                printf("Controller thread: OPERATE request failed with error %d: %s\n", err, errMsg);
            }
            else
            {
                printf("Controller thread: OPERATE request completed successfully, cmd_key: %s\n", 
                       cmd_key ? cmd_key : "NULL");
                
                // Store response parameters if this was a synchronous request
                if (vendorRequest.operate.args != NULL && vendorRequest.operate.args->num_entries > 0)
                {
                    vendorRequest.response_params = USP_MALLOC(sizeof(kv_vector_t));
                    if (vendorRequest.response_params != NULL)
                    {
                        // Copy the response parameters
                        USP_ARG_Init(vendorRequest.response_params);
                        for (int j = 0; j < vendorRequest.operate.args->num_entries; j++)
                        {
                            kv_pair_t *kv = &vendorRequest.operate.args->vector[j];
                            USP_ARG_Add(vendorRequest.response_params, kv->key, kv->value);
                        }
                    }
                }
            }
            
            if (cmd_key != NULL)
            {
                USP_FREE(cmd_key);
            }
            
            // Signal completion for synchronous requests
            pthread_mutex_lock(&vendorRequest.request_mutex);
            vendorRequest.request_completed = 1;
            vendorRequest.request_error = err;
            pthread_cond_signal(&vendorRequest.request_cond);
            pthread_mutex_unlock(&vendorRequest.request_mutex);
            
            USP_ARG_Destroy(vendorRequest.operate.args);
            USP_FREE(vendorRequest.operate.operate_path);
        }
    }
    else if (vendorRequest.type == USP__HEADER__MSG_TYPE__ADD)
    {
        // TODO: Implement ADD operation if needed
        printf("Controller thread: ADD operation not yet implemented\n");
        err = USP_ERR_MESSAGE_NOT_UNDERSTOOD;
        
        // Signal completion for synchronous requests
        pthread_mutex_lock(&vendorRequest.request_mutex);
        vendorRequest.request_completed = 1;
        vendorRequest.request_error = err;
        pthread_cond_signal(&vendorRequest.request_cond);
        pthread_mutex_unlock(&vendorRequest.request_mutex);
    }
    else if (vendorRequest.type == USP__HEADER__MSG_TYPE__DELETE)
    {
        if (vendorRequest.del.obj_path != NULL)
        {
            err = USP_SERVICE_Delete(vendorRequest.del.obj_path, VENDOR_REQ_TIMEOUT_SEC, errMsg, sizeof(errMsg));
            if (err != USP_ERR_OK)
            {
                printf("Controller thread: DELETE request failed with error %d: %s\n", err, errMsg);
            }
            else
            {
                printf("Controller thread: DELETE request completed successfully\n");
            }
            
            // Signal completion for synchronous requests
            pthread_mutex_lock(&vendorRequest.request_mutex);
            vendorRequest.request_completed = 1;
            vendorRequest.request_error = err;
            pthread_cond_signal(&vendorRequest.request_cond);
            pthread_mutex_unlock(&vendorRequest.request_mutex);
            
            USP_FREE(vendorRequest.del.obj_path);
        }
    }
    else if (vendorRequest.type == USP__HEADER__MSG_TYPE__GET_SUPPORTED_DM)
    {
        if (vendorRequest.gsdm.obj_paths != NULL)
        {
            err = USP_SERVICE_GetSupportedDM("Device.", VENDOR_REQ_TIMEOUT_SEC, vendorRequest.gsdm.obj_paths, errMsg, sizeof(errMsg));
            if (err != USP_ERR_OK)
            {
                printf("Controller thread: GET_SUPPORTED_DM request failed with error %d: %s\n", err, errMsg);
            }
            else
            {
                printf("Controller thread: GET_SUPPORTED_DM request completed successfully\n");
                
                // Store response parameters for synchronous requests
                if (vendorRequest.gsdm.obj_paths->num_entries > 0)
                {
                    vendorRequest.response_params = USP_MALLOC(sizeof(kv_vector_t));
                    if (vendorRequest.response_params != NULL)
                    {
                        // Copy the response parameters
                        USP_ARG_Init(vendorRequest.response_params);
                        for (int j = 0; j < vendorRequest.gsdm.obj_paths->num_entries; j++)
                        {
                            kv_pair_t *kv = &vendorRequest.gsdm.obj_paths->vector[j];
                            USP_ARG_Add(vendorRequest.response_params, kv->key, kv->value);
                        }
                    }
                }
            }
            
            // Signal completion for synchronous requests
            pthread_mutex_lock(&vendorRequest.request_mutex);
            vendorRequest.request_completed = 1;
            vendorRequest.request_error = err;
            pthread_cond_signal(&vendorRequest.request_cond);
            pthread_mutex_unlock(&vendorRequest.request_mutex);
            
            USP_ARG_Destroy(vendorRequest.gsdm.obj_paths);
        }
    }
    else
    {
        printf("Controller thread: Unknown request type: %d\n", vendorRequest.type);
        err = USP_ERR_GENERAL_FAILURE;
        
        // Signal completion for synchronous requests
        pthread_mutex_lock(&vendorRequest.request_mutex);
        vendorRequest.request_completed = 1;
        vendorRequest.request_error = err;
        pthread_cond_signal(&vendorRequest.request_cond);
        pthread_mutex_unlock(&vendorRequest.request_mutex);
    }
    
    // Clear the request after processing
    memset(&vendorRequest, 0, sizeof(vendorRequest));
    printf("Controller thread: Request processing completed\n");
} /* processVendorRequest */       

void *controllerThreadMain(void *args)
{
    int controllerFd;
    int agentFd;
    struct sockaddr_un controllerAddr;
    socklen_t sa_len;
    char wakeMsg;
    int rxCount = 0;
    int err = USP_ERR_OK;
    
    controllerFd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (controllerFd == INVALID)
    {
        USP_ERR_ERRNO("socket",errno);
        return NULL;
    }

    unlink(USP_CNTRL_AGENT_COMM_PATH);
    err = OS_UTILS_CreateDirFromFilename(USP_CNTRL_AGENT_COMM_PATH);
    if (err != USP_ERR_OK)
    {
        goto exit;
    }
    memset(&controllerAddr, 0, sizeof(struct sockaddr_un));
    controllerAddr.sun_family = AF_UNIX;
    USP_STRNCPY(controllerAddr.sun_path,USP_CNTRL_AGENT_COMM_PATH, sizeof(controllerAddr.sun_path)-1);
    err = bind(controllerFd, (struct sockaddr *) &controllerAddr, sizeof(struct sockaddr_un));
    if (err == -1)
    {
        USP_ERR_ERRNO("bind", errno);
        err = USP_ERR_INTERNAL_ERROR;
        goto exit;
    }
    err = listen(controllerFd, 1);
    if (err == -1)
    {
        USP_ERR_ERRNO("bind", errno);
        err = USP_ERR_INTERNAL_ERROR;
        goto exit;
    }
    err = USP_ERR_OK;

    /* get the broker version */
    GetBrokerVersion();

    /* get the service info */
    getServiceInfo();

    for (;;)
    {
        /* waiting for the agent to connect */
        sa_len = sizeof(struct sockaddr_un);
        agentFd = accept(controllerFd, (struct sockaddr *) &controllerAddr, &sa_len);
        if (agentFd < 0)
        {
            USP_ERR_ERRNO("accept",errno);
            goto exit;
        }
        printf("Agent connected to controller thread\n");
        break;
    }
    for (;;)
    {
        /* agentFd sent a knudge over */
        rxCount = recv(agentFd,&wakeMsg,1,0);
        if (rxCount > 0)
        {
            /* the agent's request to the controller thread is in a global structure */
            processVendorRequest();
        }
        else if (rxCount < 0)
        {
            printf("fails to rx, closing client\n");
            close(agentFd);
            agentFd = 0;
        }
    } /* forever loop */

 exit:
    if (controllerFd > 0)
    {
        close(controllerFd);
    }
    if (agentFd > 0)
    {
        close(agentFd);
    }
    printf("Controller thread exits\n");
    return NULL;
} /* controller thread */

