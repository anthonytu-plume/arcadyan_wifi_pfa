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
 * \file vendor.c
 *
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <fcntl.h>
#include <sys/un.h>
#include <unistd.h>
#include <errno.h>
#include <pthread.h>
#include <time.h>
#include "os_utils.h"
#include "usp_err_codes.h"
#include "vendor_defs.h"
#include "vendor_api.h"
#include "usp_api.h"
#include "common_defs.h"
#include "kv_vector.h"
#include "data_model.h"
#include "uptime.h"
#include "vendor_controller.h"
#include "vendor_op.h"

/* Portions of the code in this file may have been refactored with the help of AI */

/* The full path database file is initialized with -f option when this obuspa instance is started.
 * Otherwise the file default to DEFAULT_DATABASE_FILE defined in /src/vendor/vendor_defs.h
 * This file is open very early on at startup before vendor_init is called.  So usp_service
 * developer will need to patch vendor_defs.h or simply pass it in with -f
 */

/* this is the request that the controller thread will send to the controller */
vendorController_req_t vendorRequest = {0};
char brokerVersion[24]={0};
char usp_robot_version[64]={0};
char usp_robot_description[128]={0};
static int agentFd = INVALID;
static unsigned usp_robot_start_time = 0;

int maxMem=-1;
int maxFlash=-1;
int maxCpu=-1;
int memInUse=-1;

// Forward declarations
int Send_BootEvent(void);

#define USP_ROBOT_LASTCOMMAND_FILE  "/etc/lastCmd"

/* In the usprobot.manifest, one can specify the usp-service configuration as follow:
 *   "user": "Super User",
 *   "usp-service":
 *   {
 *      "endpointID": "proto::usp_robot",
 *      "uspDmRegisterPath": "Device.X_BROADCOM_COM_USP_ROBOT.",
 *      "uspServiceAssignedRoleName": "USPService_Privileged",
 *   },
 *   "process":
 *
 *   By default, nothing is specified to allow CDrouter script to run successfully when installing
 *   this USP DU because the current version of operate command() would not pass in the new parameters.
 */

/* default usp service configuration */
static const kv_pair_t uspservice_default_parameters[] =
{
    { "Device.UnixDomainSockets.UnixDomainSocket.1.Alias", "cpe-broker-controller-path" },
    { "Device.UnixDomainSockets.UnixDomainSocket.1.Mode",  "Connect" },
    { "Device.UnixDomainSockets.UnixDomainSocket.1.Path",  "/var/run/usp/broker_controller_path" },
    /* assuming this USP service talks to the cpe broker agent */
    { "Device.UnixDomainSockets.UnixDomainSocket.2.Alias", "cpe-broker-agent-path" },
    { "Device.UnixDomainSockets.UnixDomainSocket.2.Mode",  "Connect" },
    { "Device.UnixDomainSockets.UnixDomainSocket.2.Path",  "/var/run/usp/broker_agent_path" },
    /* obuspa 11.0.6 classifies a UnixDomainSocket's path type (Controller vs Agent) by looking up a
     * Device.LocalAgent.MTP entry referencing it (DEVICE_MTP_CalcUdsPathType()), unlike 10.0.7's literal
     * path-string matching - without this entry, both sockets above default to the same path type and
     * self-collide with a "Duplicate EndpointID connecting on same UDS path" error. */
    { "Device.LocalAgent.MTP.1.Alias",                    "cpe-1" },
    { "Device.LocalAgent.MTP.1.Protocol",                 "UDS" },
    { "Device.LocalAgent.MTP.1.UDS.UnixDomainSocketRef",  "Device.UnixDomainSockets.UnixDomainSocket.1" },
    { "Device.LocalAgent.MTP.1.Enable",                   "true" },
};

int setupUspServiceDefaults()
{
    int i = 0;
    kv_pair_t *kv;
    int err = USP_ERR_OK;
    kv_vector_t params;

    KV_VECTOR_Init(&params);
    
    // Add all fixed parameter values to the returned vector
    #define NUM_ELEM(x) (sizeof((x)) / sizeof((x)[0]))

    for (i=0; i<NUM_ELEM(uspservice_default_parameters); i++)
    {
        kv = (kv_pair_t *) &uspservice_default_parameters[i];
        USP_ARG_Add(&params, kv->key, kv->value);
    }

    for (i=0; i<params.num_entries; i++)
    {
        kv = &params.vector[i];

        // Exit if a parameter was not in the data model or failed to set
        err = DATA_MODEL_SetParameterInDatabase(kv->key, kv->value);
        if (err != USP_ERR_OK)
        {
            break;
        }
    }

    KV_VECTOR_Destroy(&params);
    return err;
}

void assignDMtoRegister2Broker()
{
    /* this needs to be initialized, obuspa core code would do registration 
     * of usp_service_objects to the broker once handshake completes.
     */
    usp_service_objects = USP_ROBOT_DM_ROOT_OBJ;
}

void serviceNotifyCb(char *subscription_id, char *path, kv_vector_t *args, char *cmd_key,
                     int err_code, char *err_msg)
{
    printf("robotNotifyCb is called\n");
    if (subscription_id != NULL)
    {
        printf("subscription_id %s\n",subscription_id);
    }
    if (path != NULL)
    {
        printf("path %s\n",path);
    }
    return;
}

int vendor_getLocalAgentEndptId(char *buf, int len)
{
   if (buf == NULL)
   {
      return USP_ERR_INVALID_ARGUMENTS;
   }
   strlcpy(buf,USP_ROBOT_ENDPOINTID,len);

   return USP_ERR_OK;
}

int wakeupControllerThread()
{
    char msg = 'W';
    int txCount = 0;

    // Send the message
    txCount = send(agentFd, &msg, sizeof(msg), 0);
    if (txCount != sizeof(msg))
    {
        char buf[USP_ERR_MAXLEN];
        USP_LOG_Error("%s(%d): send failed : (err=%d) %s", __FUNCTION__, __LINE__, errno, USP_ERR_ToString(errno, buf, sizeof(buf)) );
    }
    return txCount;
}

// Send a GET request to the controller thread
int sendGetRequestToController(kv_vector_t *params)
{
    if (agentFd == INVALID || params == NULL)
    {
        USP_LOG_Error("%s: Invalid parameters (agentFd=%d, params=%p)", __FUNCTION__, agentFd, params);
        return USP_ERR_INVALID_ARGUMENTS;
    }

    // Set up the vendor request structure
    memset(&vendorRequest, 0, sizeof(vendorRequest));
    vendorRequest.type = USP__HEADER__MSG_TYPE__GET;
    vendorRequest.get.params = params;

    printf("Data thread: Sending GET request to controller thread\n");
    
    // Send wake-up message to controller thread
    return wakeupControllerThread();
}

// Send a SET request to the controller thread
int sendSetRequestToController(kv_vector_t *params)
{
    if (agentFd == INVALID || params == NULL)
    {
        USP_LOG_Error("%s: Invalid parameters (agentFd=%d, params=%p)", __FUNCTION__, agentFd, params);
        return USP_ERR_INVALID_ARGUMENTS;
    }

    // Set up the vendor request structure
    memset(&vendorRequest, 0, sizeof(vendorRequest));
    vendorRequest.type = USP__HEADER__MSG_TYPE__SET;
    vendorRequest.get.params = params; // Note: using get.params for SET too

    printf("Data thread: Sending SET request to controller thread\n");
    
    // Send wake-up message to controller thread
    return wakeupControllerThread();
}

// Send an OPERATE request to the controller thread
int sendOperateRequestToController(char *operate_path, kv_vector_t *args)
{
    if (agentFd == INVALID || operate_path == NULL || args == NULL)
    {
        USP_LOG_Error("%s: Invalid parameters (agentFd=%d, operate_path=%p, args=%p)", 
                     __FUNCTION__, agentFd, operate_path, args);
        return USP_ERR_INVALID_ARGUMENTS;
    }

    // Set up the vendor request structure
    memset(&vendorRequest, 0, sizeof(vendorRequest));
    vendorRequest.type = USP__HEADER__MSG_TYPE__OPERATE;
    vendorRequest.operate.operate_path = USP_STRDUP(operate_path);
    vendorRequest.operate.args = args;

    printf("Data thread: Sending OPERATE request to controller thread (path: %s)\n", operate_path);
    
    // Send wake-up message to controller thread
    return wakeupControllerThread();
}

// Send a DELETE request to the controller thread
int sendDeleteRequestToController(char *obj_path)
{
    if (agentFd == INVALID || obj_path == NULL)
    {
        USP_LOG_Error("%s: Invalid parameters (agentFd=%d, obj_path=%p)", __FUNCTION__, agentFd, obj_path);
        return USP_ERR_INVALID_ARGUMENTS;
    }

    // Set up the vendor request structure
    memset(&vendorRequest, 0, sizeof(vendorRequest));
    vendorRequest.type = USP__HEADER__MSG_TYPE__DELETE;
    vendorRequest.del.obj_path = USP_STRDUP(obj_path);

    printf("Data thread: Sending DELETE request to controller thread (path: %s)\n", obj_path);
    
    // Send wake-up message to controller thread
    return wakeupControllerThread();
}

// Send a GET_SUPPORTED_DM request to the controller thread
int sendGetSupportedDMRequestToController(kv_vector_t *obj_paths)
{
    if (agentFd == INVALID || obj_paths == NULL)
    {
        USP_LOG_Error("%s: Invalid parameters (agentFd=%d, obj_paths=%p)", __FUNCTION__, agentFd, obj_paths);
        return USP_ERR_INVALID_ARGUMENTS;
    }

    // Set up the vendor request structure
    memset(&vendorRequest, 0, sizeof(vendorRequest));
    vendorRequest.type = USP__HEADER__MSG_TYPE__GET_SUPPORTED_DM;
    vendorRequest.gsdm.obj_paths = obj_paths;

    printf("Data thread: Sending GET_SUPPORTED_DM request to controller thread\n");
    
    // Send wake-up message to controller thread
    return wakeupControllerThread();
}

// Send a synchronous OPERATE request to the controller thread and wait for response
int sendOperateRequestToControllerSync(char *operate_path, kv_vector_t *args, kv_vector_t **response_params)
{
    int err = USP_ERR_OK;
    struct timespec timeout;
    
    if (agentFd == INVALID || operate_path == NULL || args == NULL)
    {
        USP_LOG_Error("%s: Invalid parameters (agentFd=%d, operate_path=%p, args=%p)", 
                     __FUNCTION__, agentFd, operate_path, args);
        return USP_ERR_INVALID_ARGUMENTS;
    }

    // Set up the vendor request structure
    memset(&vendorRequest, 0, sizeof(vendorRequest));
    vendorRequest.type = USP__HEADER__MSG_TYPE__OPERATE;
    vendorRequest.operate.operate_path = USP_STRDUP(operate_path);
    vendorRequest.operate.args = args;
    vendorRequest.request_completed = 0;
    vendorRequest.request_error = USP_ERR_OK;
    vendorRequest.response_params = NULL;

    // Initialize the mutex and condition variable for synchronization
    pthread_mutex_init(&vendorRequest.request_mutex, NULL);
    pthread_cond_init(&vendorRequest.request_cond, NULL);

    printf("Data thread: Sending synchronous OPERATE request to controller thread (path: %s)\n", operate_path);
    
    // Send wake-up message to controller thread
    err = wakeupControllerThread();
    if (err <= 0)
    {
        USP_LOG_Error("%s: Failed to send wake-up message to controller thread", __FUNCTION__);
        pthread_mutex_destroy(&vendorRequest.request_mutex);
        pthread_cond_destroy(&vendorRequest.request_cond);
        return USP_ERR_INTERNAL_ERROR;
    }

    // Wait for the controller thread to complete the request (with timeout)
    pthread_mutex_lock(&vendorRequest.request_mutex);
    
    // Set timeout to 10 seconds from now
    clock_gettime(CLOCK_REALTIME, &timeout);
    timeout.tv_sec += 10;
    
    while (!vendorRequest.request_completed)
    {
        int wait_result = pthread_cond_timedwait(&vendorRequest.request_cond, 
                                               &vendorRequest.request_mutex, 
                                               &timeout);
        if (wait_result == ETIMEDOUT)
        {
            USP_LOG_Error("%s: Timeout waiting for controller thread response", __FUNCTION__);
            err = USP_ERR_GENERAL_FAILURE;
            break;
        }
        else if (wait_result != 0)
        {
            USP_LOG_Error("%s: Error waiting for controller thread response: %d", __FUNCTION__, wait_result);
            err = USP_ERR_INTERNAL_ERROR;
            break;
        }
    }
    
    if (err == USP_ERR_OK)
    {
        err = vendorRequest.request_error;
        if (response_params != NULL)
        {
            *response_params = vendorRequest.response_params;
        }
        printf("Data thread: Received synchronous response from controller thread (error: %d)\n", err);
    }
    
    pthread_mutex_unlock(&vendorRequest.request_mutex);
    
    // Cleanup synchronization primitives
    pthread_mutex_destroy(&vendorRequest.request_mutex);
    pthread_cond_destroy(&vendorRequest.request_cond);
    
    return err;
}

// Send a synchronous GET request to the controller thread and wait for response
int sendGetRequestToControllerSync(kv_vector_t *params, kv_vector_t **response_params)
{
    int err = USP_ERR_OK;
    struct timespec timeout;
    
    if (agentFd == INVALID || params == NULL)
    {
        USP_LOG_Error("%s: Invalid parameters (agentFd=%d, params=%p)", __FUNCTION__, agentFd, params);
        return USP_ERR_INVALID_ARGUMENTS;
    }

    // Set up the vendor request structure
    memset(&vendorRequest, 0, sizeof(vendorRequest));
    vendorRequest.type = USP__HEADER__MSG_TYPE__GET;
    vendorRequest.get.params = params;
    vendorRequest.request_completed = 0;
    vendorRequest.request_error = USP_ERR_OK;
    vendorRequest.response_params = NULL;

    // Initialize the mutex and condition variable for synchronization
    pthread_mutex_init(&vendorRequest.request_mutex, NULL);
    pthread_cond_init(&vendorRequest.request_cond, NULL);

    printf("Data thread: Sending synchronous GET request to controller thread\n");
    
    // Send wake-up message to controller thread
    err = wakeupControllerThread();
    if (err <= 0)
    {
        USP_LOG_Error("%s: Failed to send wake-up message to controller thread", __FUNCTION__);
        pthread_mutex_destroy(&vendorRequest.request_mutex);
        pthread_cond_destroy(&vendorRequest.request_cond);
        return USP_ERR_INTERNAL_ERROR;
    }

    // Wait for the controller thread to complete the request (with timeout)
    pthread_mutex_lock(&vendorRequest.request_mutex);
    
    // Set timeout to 10 seconds from now
    clock_gettime(CLOCK_REALTIME, &timeout);
    timeout.tv_sec += 10;
    
    while (!vendorRequest.request_completed)
    {
        int wait_result = pthread_cond_timedwait(&vendorRequest.request_cond, 
                                               &vendorRequest.request_mutex, 
                                               &timeout);
        if (wait_result == ETIMEDOUT)
        {
            USP_LOG_Error("%s: Timeout waiting for controller thread response", __FUNCTION__);
            err = USP_ERR_GENERAL_FAILURE;
            break;
        }
        else if (wait_result != 0)
        {
            USP_LOG_Error("%s: Error waiting for controller thread response: %d", __FUNCTION__, wait_result);
            err = USP_ERR_INTERNAL_ERROR;
            break;
        }
    }
    
    if (err == USP_ERR_OK)
    {
        err = vendorRequest.request_error;
        if (response_params != NULL)
        {
            *response_params = vendorRequest.response_params;
        }
        printf("Data thread: Received synchronous GET response from controller thread (error: %d)\n", err);
    }
    
    pthread_mutex_unlock(&vendorRequest.request_mutex);
    
    // Cleanup synchronization primitives
    pthread_mutex_destroy(&vendorRequest.request_mutex);
    pthread_cond_destroy(&vendorRequest.request_cond);
    
    return err;
}

// Send a synchronous SET request to the controller thread and wait for response
int sendSetRequestToControllerSync(kv_vector_t *params)
{
    int err = USP_ERR_OK;
    struct timespec timeout;
    
    if (agentFd == INVALID || params == NULL)
    {
        USP_LOG_Error("%s: Invalid parameters (agentFd=%d, params=%p)", __FUNCTION__, agentFd, params);
        return USP_ERR_INVALID_ARGUMENTS;
    }

    // Set up the vendor request structure
    memset(&vendorRequest, 0, sizeof(vendorRequest));
    vendorRequest.type = USP__HEADER__MSG_TYPE__SET;
    vendorRequest.get.params = params; // Note: using get.params for SET too
    vendorRequest.request_completed = 0;
    vendorRequest.request_error = USP_ERR_OK;
    vendorRequest.response_params = NULL;

    // Initialize the mutex and condition variable for synchronization
    pthread_mutex_init(&vendorRequest.request_mutex, NULL);
    pthread_cond_init(&vendorRequest.request_cond, NULL);

    printf("Data thread: Sending synchronous SET request to controller thread\n");
    
    // Send wake-up message to controller thread
    err = wakeupControllerThread();
    if (err <= 0)
    {
        USP_LOG_Error("%s: Failed to send wake-up message to controller thread", __FUNCTION__);
        pthread_mutex_destroy(&vendorRequest.request_mutex);
        pthread_cond_destroy(&vendorRequest.request_cond);
        return USP_ERR_INTERNAL_ERROR;
    }

    // Wait for the controller thread to complete the request (with timeout)
    pthread_mutex_lock(&vendorRequest.request_mutex);
    
    // Set timeout to 10 seconds from now
    clock_gettime(CLOCK_REALTIME, &timeout);
    timeout.tv_sec += 10;
    
    while (!vendorRequest.request_completed)
    {
        int wait_result = pthread_cond_timedwait(&vendorRequest.request_cond, 
                                               &vendorRequest.request_mutex, 
                                               &timeout);
        if (wait_result == ETIMEDOUT)
        {
            USP_LOG_Error("%s: Timeout waiting for controller thread response", __FUNCTION__);
            err = USP_ERR_GENERAL_FAILURE;
            break;
        }
        else if (wait_result != 0)
        {
            USP_LOG_Error("%s: Error waiting for controller thread response: %d", __FUNCTION__, wait_result);
            err = USP_ERR_INTERNAL_ERROR;
            break;
        }
    }
    
    if (err == USP_ERR_OK)
    {
        err = vendorRequest.request_error;
        printf("Data thread: Received synchronous SET response from controller thread (error: %d)\n", err);
    }
    
    pthread_mutex_unlock(&vendorRequest.request_mutex);
    
    // Cleanup synchronization primitives
    pthread_mutex_destroy(&vendorRequest.request_mutex);
    pthread_cond_destroy(&vendorRequest.request_cond);
    
    return err;
}

int GetUspRobotUpTime(dm_req_t *req, char *buf __attribute__((unused)), int len __attribute__((unused)))
{
    /* #define val_uint  req->val_union.value_uint */
    val_uint = (unsigned)tu_uptime_secs() - usp_robot_start_time;

    return USP_ERR_OK;
}

int GetFlashStatsAllocated(dm_req_t *req, char *buf __attribute__((unused)), int len __attribute__((unused)))
{
    unsigned allocated = 0;
    unsigned dontcare = 0;
    int err = USP_ERR_OK;    
    
    err = getFlashStats(&allocated,&dontcare,&dontcare,&dontcare);
    /* #define val_uint  req->val_union.value_uint */    
    val_uint = allocated;

    return err;
}

int GetFlashStatsUsed(dm_req_t *req, char *buf __attribute__((unused)), int len __attribute__((unused)))
{
    unsigned used = 0;
    unsigned dontcare = 0;
    int err = USP_ERR_OK;
    
    err = getFlashStats(&dontcare,&used,&dontcare,&dontcare);
    /* #define val_uint  req->val_union.value_uint */    
    val_uint = used;

    return err;
}
int GetFlashStatsPercentUsed(dm_req_t *req, char *buf __attribute__((unused)), int len __attribute__((unused)))
{
    unsigned percent = 0;
    unsigned dontcare = 0;
    int err = USP_ERR_OK;
    
    err = getFlashStats(&dontcare,&dontcare,&percent,&dontcare);
    /* #define val_uint  req->val_union.value_uint */    
    val_uint = percent;

    return err;
}
int GetFlashStatsAvailable(dm_req_t *req, char *buf __attribute__((unused)), int len __attribute__((unused)))
{
    unsigned available = 0;
    unsigned dontcare = 0;
    int err = USP_ERR_OK;
    
    err = getFlashStats(&dontcare,&dontcare,&dontcare,&available);
    /* #define val_uint  req->val_union.value_uint */
    val_uint = available;

    return err;
}
int getFlashDemoAvailable(int *maxAvailable)
{
    unsigned allocated = 0;
    unsigned used = 0;
    int maxForDemo = 0; 
    unsigned dontcare = 0;
    int err = USP_ERR_OK;
    
    err = getFlashStats(&allocated,&used,&dontcare,&dontcare);
    if (err != USP_ERR_OK)
    {
        *maxAvailable = 0;
    }
    else
    {
        /* we always use max of 98% of the available flash; otherwise the usp service cannot be restarted.
         * The obuspa code needs some flash for sqlite operation 
         */
        maxForDemo = (int)(allocated*0.98);
        maxForDemo = (int)(maxForDemo - used);
        
        if (maxForDemo < 0)
        {
            maxForDemo = 0;
        }
        *maxAvailable = maxForDemo;
    }
    return err;
}
int GetFlashStatsDemoAvailable(dm_req_t *req, char *buf __attribute__((unused)), int len __attribute__((unused)))
{
    int maxForDemo = 0;
    int err;
    
    err = getFlashDemoAvailable(&maxForDemo);
    
    /* #define val_uint  req->val_union.value_uint */    
    val_uint = (unsigned)maxForDemo;

    return err;
}

void getServiceInfo(void)
{
    kv_vector_t kvv_params;
    char *cmd_key=NULL;
    char errMsg[128] = {0};
    int err = USP_ERR_OK;

    USP_ARG_Init(&kvv_params);
    USP_ARG_Add(&kvv_params, "EndpointId", USP_ROBOT_ENDPOINTID);
    err = USP_SERVICE_Operate(USP_ROBOT_GET_SERVICE_INFO_COMMAND_PATH,
                              &kvv_params, VENDOR_REQ_TIMEOUT_SEC, &cmd_key, 
                              errMsg, sizeof(errMsg));

    if (err != USP_ERR_OK)
    {
       USP_LOG_Error("%s: USP_SERVICE_Operate fail, err<%d>\n",
               __FUNCTION__,err);

       goto out;
    }

    if (kvv_params.num_entries > 0)
    {
        USP_ARG_GetInt(&kvv_params, "MemoryInUse", -1, &memInUse);

        /* These parameters should not change when usprobot is alive.
         * Update once during bootup
         */
        if (usp_robot_version[0] == '\0')
        {
            USP_ARG_GetInt(&kvv_params, "MaxMemorizeSize", -1, &maxMem);
            USP_ARG_GetInt(&kvv_params, "MaxFlashSize", -1, &maxFlash);
            USP_ARG_GetInt(&kvv_params, "MaxCpu", -1, &maxCpu);
            strlcpy(usp_robot_description,
                    USP_ARG_Get(&kvv_params, "Description", ""),
                                sizeof(usp_robot_description)-1);
            strlcpy(usp_robot_version, USP_ARG_Get(&kvv_params, "Version", ""),
                    sizeof(usp_robot_version)-1);
        }
    }
    else
    {
        USP_LOG_Error("Device.SoftwareModules.X_BROADCOM_COM_GetServiceInfo() does not return any entry\n");
    }

out:
    if (cmd_key != NULL)
    {
       USP_FREE(cmd_key);
    }

    USP_ARG_Destroy(&kvv_params);
}

// Function to get service info asynchronously via controller thread  
int getServiceInfoViaControllerAsync(void)
{
    kv_vector_t *kvv_params;
    int err = USP_ERR_OK;

    // Create parameters for the operation
    kvv_params = USP_MALLOC(sizeof(kv_vector_t));
    if (kvv_params == NULL)
    {
        USP_LOG_Error("%s: Failed to allocate memory for parameters", __FUNCTION__);
        return USP_ERR_RESOURCES_EXCEEDED;
    }

    USP_ARG_Init(kvv_params);
    USP_ARG_Add(kvv_params, "EndpointId", USP_ROBOT_ENDPOINTID);

    // Send the operation request to the controller thread (async)
    printf("Data thread: Sending async service info request to controller thread\n");
    err = sendOperateRequestToController(USP_ROBOT_GET_SERVICE_INFO_COMMAND_PATH, kvv_params);
    
    if (err <= 0)
    {
        USP_LOG_Error("%s: Failed to send request to controller thread", __FUNCTION__);
        USP_ARG_Destroy(kvv_params);
        USP_FREE(kvv_params);
        return USP_ERR_INTERNAL_ERROR;
    }

    printf("Data thread: Successfully queued async service info request to controller thread\n");
    
    // Note: The controller thread will process this asynchronously
    // The results will be handled in the controller thread's processVendorRequest() function
    
    return USP_ERR_OK;
}

// Function to get service info synchronously via controller thread
int getServiceInfoViaController(void)
{
    kv_vector_t *kvv_params;
    kv_vector_t *response_params = NULL;
    int err = USP_ERR_OK;

    // Create parameters for the operation
    kvv_params = USP_MALLOC(sizeof(kv_vector_t));
    if (kvv_params == NULL)
    {
        USP_LOG_Error("%s: Failed to allocate memory for parameters", __FUNCTION__);
        return USP_ERR_RESOURCES_EXCEEDED;
    }

    USP_ARG_Init(kvv_params);
    USP_ARG_Add(kvv_params, "EndpointId", USP_ROBOT_ENDPOINTID);

    // Send the synchronous operation request to the controller thread
    printf("Data thread: Sending synchronous service info request to controller thread\n");
    err = sendOperateRequestToControllerSync(USP_ROBOT_GET_SERVICE_INFO_COMMAND_PATH, kvv_params, &response_params);
    
    if (err != USP_ERR_OK)
    {
        USP_LOG_Error("%s: Failed to get service info from controller thread, err=%d", __FUNCTION__, err);
        USP_ARG_Destroy(kvv_params);
        USP_FREE(kvv_params);
        return err;
    }

    // Parse the response to extract service information
    if (response_params != NULL && response_params->num_entries > 0)
    {
        // Update memory usage (this can change dynamically)
        USP_ARG_GetInt(response_params, "MemoryInUse", -1, &memInUse);

        // Update maxMem, maxFlash, and maxCpu values (these should be consistent)
        // Only update if they haven't been set yet or if we get valid values
        int temp_maxMem, temp_maxFlash, temp_maxCpu;
        
        if (USP_ARG_GetInt(response_params, "MaxMemorizeSize", -1, &temp_maxMem) == USP_ERR_OK && temp_maxMem > 0)
        {
            maxMem = temp_maxMem;
        }
        
        if (USP_ARG_GetInt(response_params, "MaxFlashSize", -1, &temp_maxFlash) == USP_ERR_OK && temp_maxFlash > 0)
        {
            maxFlash = temp_maxFlash;
        }
        
        if (USP_ARG_GetInt(response_params, "MaxCpu", -1, &temp_maxCpu) == USP_ERR_OK && temp_maxCpu > 0)
        {
            maxCpu = temp_maxCpu;
        }

        // Update version and description if they haven't been set yet
        if (usp_robot_version[0] == '\0')
        {
            const char *version = USP_ARG_Get(response_params, "Version", "");
            if (version != NULL && strlen(version) > 0)
            {
                strlcpy(usp_robot_version, version, sizeof(usp_robot_version)-1);
            }
        }

        if (usp_robot_description[0] == '\0')
        {
            const char *description = USP_ARG_Get(response_params, "Description", "");
            if (description != NULL && strlen(description) > 0)
            {
                strlcpy(usp_robot_description, description, sizeof(usp_robot_description)-1);
            }
        }

        printf("Data thread: Successfully retrieved service info - maxMem=%d, maxFlash=%d, maxCpu=%d, memInUse=%d\n", 
               maxMem, maxFlash, maxCpu, memInUse);
    }
    else
    {
        USP_LOG_Error("%s: No response parameters received from controller thread", __FUNCTION__);
        err = USP_ERR_INTERNAL_ERROR;
    }

    // Cleanup
    USP_ARG_Destroy(kvv_params);
    USP_FREE(kvv_params);
    
    if (response_params != NULL)
    {
        USP_ARG_Destroy(response_params);
        USP_FREE(response_params);
    }
    
    return err;
}

void *getServiceInfoThreadMain(void *input __attribute__((unused)))
{
    getServiceInfo();
    return NULL;
}

void *SendBootEventDelayed(void *input __attribute__((unused)))
{
    int ret = USP_ERR_OK;
    int attempts = 0;
    int max_attempts = 5;
    
    // Wait for all startup transactions and registrations to complete
    sleep(3);
    
    // Try sending boot event with retries if data model isn't ready    
    while (attempts < max_attempts)
    {
        attempts++;
        ret = Send_BootEvent();
        if (ret == USP_ERR_OK)
        {
            // If we get here without the error message, the event was sent successfully
            break; // Exit on first successful attempt
        }
        else
        {
            sleep(1);
        }
    }
    
    return NULL;
}

int GetMemoryAllocated(dm_req_t *req, char *buf __attribute__((unused)),
                       int len __attribute__((unused)))
{
    int err = USP_ERR_OK;    

    /* #define val_int  req->val_union.value_int */    
    val_int = maxMem;

    return err;
}

int GetMemoryUsed(dm_req_t *req, char *buf __attribute__((unused)),
                       int len __attribute__((unused)))
{
    int err = USP_ERR_OK;

    // Use the most recent memInUse value from external service
    // This represents the total memory used by the entire application
    val_int = memInUse;

    return err;
}

int GetMemoryAvailable(dm_req_t *req, char *buf __attribute__((unused)),
                       int len __attribute__((unused)))
{
    int err = USP_ERR_OK;    

    if (maxMem == -1 || memInUse == -1)
    {
       val_int = -1;
    }
    else
    {
       int available = maxMem - memInUse;
       val_int = (available > 0) ? available : 0;
    }

    return err;
}

int GetMaxCpuUtilization(dm_req_t *req, char *buf __attribute__((unused)),
                       int len __attribute__((unused)))
{
    int err = USP_ERR_OK;    

    val_int = maxCpu;

    return err;
}

int GetUspRobotVersion(dm_req_t *req, char *buf, int len)
{
    strlcpy(buf, usp_robot_version, len);
    return (USP_ERR_OK);
}

int GetUspRobotDescription(dm_req_t *req, char *buf, int len)
{
    strlcpy(buf, usp_robot_description, len);
    return (USP_ERR_OK);
}

static void getLastCmdFromFile(char *cmd, int len)
{
    FILE *fp;

    fp = fopen(USP_ROBOT_LASTCOMMAND_FILE, "r");

    if (fp != NULL)
    {
        fgets(cmd, len, fp);
        fclose(fp);
    }
}

int getUspRobotAgentFd(void)
{
   return agentFd;
}

int setUspRobotLastCmd(char *cmd)
{
    int err=USP_ERR_OK;
    FILE *fp;

    fp = fopen(USP_ROBOT_LASTCOMMAND_FILE, "w");

    if (fp != NULL)
    {
        fputs(cmd, fp);
        fclose(fp);
    }
    else
    {
        err = USP_ERR_INTERNAL_ERROR;
    }
    return err;
}

/* create a unix socket for communication between the agent and controller of the usp service */
int initCommFd(void)
{
    int err;
    struct sockaddr_un sa;
    int retryMax = 3;
    int i;
    
    agentFd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (agentFd == INVALID)
    {
        USP_ERR_ERRNO("socket",errno);
        err = USP_ERR_INTERNAL_ERROR;
        return err;
    }
    memset(&sa, 0, sizeof(struct sockaddr_un));
    sa.sun_family = AF_UNIX;
    USP_STRNCPY(sa.sun_path,USP_CNTRL_AGENT_COMM_PATH, sizeof(sa.sun_path)-1);

    for (i=0; i < retryMax; i++)
    {
        /* the controller socket may not be ready yet, retry a few times */
        err = connect(agentFd, (struct sockaddr *) &sa, sizeof(struct sockaddr_un));
        if (err == -1)
        {
            sleep(1);
        }
        else
        {
            break;
        }
    }
    if (err == -1)
    {
        printf("Not able to connect to the robot controller\n");
        USP_ERR_ERRNO("connect", errno);
        err = USP_ERR_INTERNAL_ERROR;
        goto exit;
    }
    err = USP_ERR_OK;
    return err;
    
 exit:
    close(agentFd);
    agentFd = INVALID;
    return err;
}
int GetUspBrokerVersion(dm_req_t *req, char *buf, int len)
{
    strlcpy(buf,brokerVersion,len);
    return (USP_ERR_OK);
}

/* return USP_ERR_OK if successful */
int Send_BootEvent()
{
    char buf[64]={0};
    kv_vector_t *event_args;
    
    getLastCmdFromFile(buf, sizeof(buf));
    
    /*
     * case 1: SwitchOff -> controller stops the service
     * case 2: StealMemory_start -> OOM
     * case 3: Crash -> crash
     * case 4: Others -> local admin stops the service
     */
    if (strncmp(buf, "SwitchOff", sizeof(buf)) == 0)
    {
        strncpy(buf, "RemoteSwitchOff", sizeof(buf));
    }
    else if (strncmp(buf, "StealMemory_start", sizeof(buf)) == 0)
    {
        strncpy(buf, "AbnormalShutdownDueToOom", sizeof(buf));
    }
    else if (strncmp(buf, "Crash", sizeof(buf)) == 0)
    {
        strncpy(buf, "AbnormalShutdownDueToCrash", sizeof(buf));
    }
    else if (strncmp(buf, "FlashStats_start", sizeof(buf)) == 0)
    {
        strncpy(buf, "AbnormalShutdownDueToOom", sizeof(buf));
    }
    else
    {
        strncpy(buf, "LocalSwitchOff", sizeof(buf));
    }

    event_args = USP_ARG_Create();
    USP_ARG_Add(event_args, "Reason", buf);
    
    // Send the event and check for errors
    int event_err = USP_SIGNAL_DataModelEvent(USP_ROBOT_BOOT_EVENT, event_args);
    if (event_err != USP_ERR_OK)
    {
        printf("%s: ERROR: Failed to queue boot event (error=%d) - data model may not be ready\n", 
               USP_ROBOT_NAME, event_err);
        // Don't destroy event_args on error - USP_SIGNAL_DataModelEvent handles cleanup
        return(event_err);
    }

    unlink(USP_ROBOT_LASTCOMMAND_FILE);
    return USP_ERR_OK;
}

/* this routine is called when USP service register response is processed */
int vendor_registerCompleteCb(void)
{
    int err = USP_ERR_OK;

    /* when this is called, a register response is processed - 
     * some request path to register may have error, but we do not care.
     * We are creating a controller thread to do work now
     */
    /* Note: the first parameter should be less than 16 bytes */
    err = OS_UTILS_CreateThread("robotCntrl", controllerThreadMain, (void*)NULL);
    if (err == USP_ERR_OK)
    {
        /* agent connects to the controller thread */
        err = initCommFd();
        if (err != USP_ERR_OK)
        {
            USP_LOG_Error("agentFd not valid, err %d",err);
        }
        else
        {
            /* Send boot event asynchronously after startup transactions complete */
            
            // Create a thread to send boot event after a short delay
            // This ensures all startup transactions (GetServiceInfo, etc.) complete first
            int thread_err = OS_UTILS_CreateThread("bootEvent", SendBootEventDelayed, NULL);
            if (thread_err != USP_ERR_OK)
            {
                Send_BootEvent();
            }
        }
    }
    else
    {
        USP_LOG_Error("error creating the robot controller thread, err %d",err);
        /* Send boot event even if controller thread fails - for fallback notification */
        printf("%s: Controller thread failed, sending boot event anyway\n", USP_ROBOT_NAME);
        Send_BootEvent();
    }

    return err;
}

int ValidateChange_Param(dm_req_t *req, char *value)
{
    if ((value != NULL) && (strlen(value) < 32))
    {
        return (USP_ERR_OK);
    }
    return USP_ERR_INVALID_VALUE;
}

int VENDOR_Init(void)
{
    vendor_hook_cb_t hooks={NULL};
    int err = USP_ERR_OK;

    err |= USP_REGISTER_VendorParam_ReadOnly(USP_ROBOT_DM_ROOT_OBJ"Version", GetUspRobotVersion, DM_STRING);
    err |= USP_REGISTER_VendorParam_ReadOnly(USP_ROBOT_DESCRIPTON_PARAM_PATH, GetUspRobotDescription, DM_STRING);
    err |= USP_REGISTER_VendorParam_ReadOnly(USP_ROBOT_DM_ROOT_OBJ"UpTime", GetUspRobotUpTime, DM_UINT);
    err |= USP_REGISTER_VendorParam_ReadOnly(USP_ROBOT_DM_ROOT_OBJ"BrokerVersion", GetUspBrokerVersion, DM_STRING);
    err |= USP_REGISTER_VendorParam_ReadOnly(USP_ROBOT_DM_ROOT_OBJ"FlashAllocated",GetFlashStatsAllocated, DM_UINT);
    err |= USP_REGISTER_VendorParam_ReadOnly(USP_ROBOT_DM_ROOT_OBJ"FlashUsed",GetFlashStatsUsed, DM_UINT);
    err |= USP_REGISTER_VendorParam_ReadOnly(USP_ROBOT_DM_ROOT_OBJ"FlashPercentUsed",GetFlashStatsPercentUsed, DM_UINT);
    err |= USP_REGISTER_VendorParam_ReadOnly(USP_ROBOT_DM_ROOT_OBJ"FlashAvailable",GetFlashStatsAvailable, DM_UINT);
    err |= USP_REGISTER_VendorParam_ReadOnly(USP_ROBOT_DM_ROOT_OBJ"FlashDemoAvailable",GetFlashStatsDemoAvailable, DM_UINT);
    err |= USP_REGISTER_VendorParam_ReadOnly(USP_ROBOT_DM_ROOT_OBJ"MemoryAllocated",GetMemoryAllocated, DM_UINT);
    err |= USP_REGISTER_VendorParam_ReadOnly(USP_ROBOT_DM_ROOT_OBJ"MemoryUsed",GetMemoryUsed, DM_UINT);
    err |= USP_REGISTER_VendorParam_ReadOnly(USP_ROBOT_DM_ROOT_OBJ"MemoryAvailable",GetMemoryAvailable, DM_UINT);
    err |= USP_REGISTER_VendorParam_ReadOnly(USP_ROBOT_DM_ROOT_OBJ"MaximumCpuUtilization",GetMaxCpuUtilization, DM_UINT);
    err |= USP_REGISTER_DBParam_ReadWrite(USP_ROBOT_DM_ROOT_OBJ"WritableParamString", "", ValidateChange_Param,
                                          NULL, DM_STRING);

    if (err != USP_ERR_OK)
    {
        printf("%s could not register parameters, ret=%d", USP_ROBOT_ENDPOINTID, err);
        goto out;
    }

    err = USP_REGISTER_Event(USP_ROBOT_RESET_EVENT);
    if (err != USP_ERR_OK)
    {
        printf("%s could not register events, ret=%d", USP_ROBOT_ENDPOINTID, err);
        goto out;
    }

    err = USP_REGISTER_Event(USP_ROBOT_BOOT_EVENT);
    if (err != USP_ERR_OK)
    {
        printf("%s could not register boot events, ret=%d\n",
               USP_ROBOT_ENDPOINTID, err);
        goto out;
    }

    err = vendorRegisterAsyncCommand();
    err |= vendorRegisterSyncCommand();
    if (err != USP_ERR_OK)
    {
        printf("%s could not register commands, ret=%d", USP_ROBOT_ENDPOINTID, err);
        goto out;
    }

    hooks.get_agent_endpoint_id_cb = (dm_vendor_get_agent_endpoint_id_cb_t)vendor_getLocalAgentEndptId;
    hooks.usp_register_complete_cb = (usp_register_complete_cb_t)vendor_registerCompleteCb;
    err = USP_REGISTER_CoreVendorHooks(&hooks);
    if (err != USP_ERR_OK)
    {
        printf("%s could not register core hooks, ret=%d", USP_ROBOT_ENDPOINTID, err);
        goto out;
    }

    err = setupUspServiceDefaults();
    if (err != USP_ERR_OK)
    {
        printf("%s fail to set default configuration, ret=%d", USP_ROBOT_ENDPOINTID, err);
        goto out;
    }
    assignDMtoRegister2Broker();

    err = USP_SERVICE_RegisterNotificationCallback(serviceNotifyCb);
    if (err != USP_ERR_OK)
    {
        printf("%s could not register serviceNotifyCb, ret=%d", USP_ROBOT_ENDPOINTID, err);            
    }

out:

    return err;
}

int VENDOR_Start(void)
{
    return USP_ERR_OK;    
}

int VENDOR_Stop(void)
{
    return USP_ERR_OK;
}

/* The flashStats is only available when the container is running */
int getFlashStats(unsigned *allocated, unsigned *used, unsigned *percentUsed, unsigned *available)
{
   FILE *fp;
   int err = USP_ERR_OK;
   char cmd[128]={0};
   char lastCmd[64]={0};

   if ((allocated == NULL) || (used == NULL) || (percentUsed == NULL) || (available == NULL))
   {
       return USP_ERR_INTERNAL_ERROR;
   }

   getLastCmdFromFile(lastCmd, sizeof(lastCmd));
   err = setUspRobotLastCmd("FlashStats_start");
   if (err!= USP_ERR_OK)
   {
      printf("  %s: fail to set LastCmd, err %d\n", USP_ROBOT_NAME, err);
   }

   /* df -k in a container
    *
    * Filesystem           1024-blocks    Used Available Use% Mounted on
    * overlay                   1908      1908         0 100% /
    */
   snprintf(cmd, sizeof(cmd)-1, "df -k");
   fp = popen(cmd, "r");
   if (fp != NULL)
   {
       /* read pass header line */
       fgets(cmd, sizeof(cmd)-1, fp);
       fscanf(fp, "%*s %d %d %d %d %*s", allocated, used, available, percentUsed);
       pclose(fp);
   }
   else
   {
       *allocated = 0;
       *used = 0;
       *percentUsed = 0;
       *available = 0;
       err = USP_ERR_INTERNAL_ERROR;
   }

   err = setUspRobotLastCmd(lastCmd);
   if (err!= USP_ERR_OK)
   {
      printf("  %s: fail to set LastCmd, err %d\n", USP_ROBOT_NAME, err);
   }

   return err;
}

