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
 * \file vendor_op.h
 *
 */
#ifndef __VENDOR_OP_H__
#define __VENDOR_OP_H__

/* Portions of the code in this file may have been refactored with the help of AI */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "usp_err_codes.h"
#include "vendor_defs.h"
#include "vendor_api.h"
#include "usp_api.h"
#include "usp_log.h"
#include "data_model.h"
#include "msg_handler.h"

#ifdef BUILD_USP_ROBOT
#define USP_ROBOT_NAME "usp_robot"
#define USP_ROBOT_ENDPOINTID "proto::usp_robot"
#define USP_ROBOT_CFG_FILE "/etc/usprobot.conf"
#define USP_ROBOT_DM_ROOT_OBJ "Device.X_BROADCOM_COM_USP_ROBOT."
#else
#ifdef BUILD_USP_SUPERROBOT
#define USP_ROBOT_NAME "usp_superRobot"
#define USP_ROBOT_ENDPOINTID "proto::usp_superRobot"
#define USP_ROBOT_CFG_FILE "/etc/uspSuperRobot.conf"
#define USP_ROBOT_DM_ROOT_OBJ "Device.X_BROADCOM_COM_USP_SUPERROBOT."
#endif
#endif

#define USP_ROBOT_PING_COMMAND_PATH    USP_ROBOT_DM_ROOT_OBJ"Ping()"
#define USP_ROBOT_CRASH_COMMAND_PATH USP_ROBOT_DM_ROOT_OBJ"Crash()"
#define USP_ROBOT_SWITCHOFF_COMMAND_PATH USP_ROBOT_DM_ROOT_OBJ"SwitchOff()"
#define USP_ROBOT_STEALMEMORY_COMMAND_PATH USP_ROBOT_DM_ROOT_OBJ"StealMemory()"
#define USP_ROBOT_STEALFLASH_COMMAND_PATH USP_ROBOT_DM_ROOT_OBJ"StealFlash()"
#define USP_ROBOT_FREERESOURCES_COMMAND_PATH USP_ROBOT_DM_ROOT_OBJ"FreeResources()"
#define USP_ROBOT_DOMATH_COMMAND_PATH USP_ROBOT_DM_ROOT_OBJ"DoMath()"
#define USP_ROBOT_BLOCKIOTEST_COMMAND_PATH USP_ROBOT_DM_ROOT_OBJ"BlockIOTest()"
#define USP_ROBOT_DO_DEVICE_READ_COMMAND_PATH USP_ROBOT_DM_ROOT_OBJ"DoDeviceRead()"
#define USP_ROBOT_DO_DEVICE_WRITE_COMMAND_PATH USP_ROBOT_DM_ROOT_OBJ"DoDeviceWrite()"
#define USP_ROBOT_RESET_COMMAND_PATH USP_ROBOT_DM_ROOT_OBJ"Reset()"

#define USP_ROBOT_NO_CONSTRAINT_SIZE "-1"
#define USP_ROBOT_ZERO_SIZE "0"
#define USP_ROBOT_DESCRIPTON_PARAM_PATH USP_ROBOT_DM_ROOT_OBJ"Description"
#define USP_ROBOT_MEM_USED_SIZE_PARAM_PATH USP_ROBOT_DM_ROOT_OBJ"MemoryUsedSize"
#define USP_ROBOT_FLASH_USED_SIZE_PARAM_PATH USP_ROBOT_DM_ROOT_OBJ"FlashUsedSize"
#define USP_ROBOT_MAX_MEM_SIZE_PARAM_PATH USP_ROBOT_DM_ROOT_OBJ"MaximumMemorySize"
#define USP_ROBOT_MAX_FLASH_SIZE_PARAM_PATH USP_ROBOT_DM_ROOT_OBJ"MaximumFlashSize"
#define USP_ROBOT_MAX_CPU_UTILIZATION_PARAM_PATH USP_ROBOT_DM_ROOT_OBJ"MaximumCpuUtilization"

#define USP_ROBOT_GET_SERVICE_INFO_COMMAND_PATH "Device.SoftwareModules.X_BROADCOM_COM_GetServiceInfo()"

#define USP_ROBOT_RESET_EVENT USP_ROBOT_DM_ROOT_OBJ"Reset!"
#define USP_ROBOT_BOOT_EVENT USP_ROBOT_DM_ROOT_OBJ"Boot!"

#define USP_ROBOT_MAX_STOLEN_SIZE      5000

#define _CONSOLE_PRINT_ 1
#ifdef _CONSOLE_PRINT_
#undef printf
#define printf(fmt, args ...) do { \
    FILE *fp = fopen("/dev/console", "w"); \
    if (fp) { \
        fprintf(fp, fmt, ## args); \
        fclose(fp); \
    } \
} while (0)
#undef USP_LOG_Error
#define USP_LOG_Error(fmt, args ...) do { \
    FILE *fp = fopen("/dev/console", "w"); \
    if (fp) { \
        fprintf(fp, fmt, ## args); \
        fprintf(fp, "\n"); \
        fclose(fp); \
    } \
} while (0)
#endif   /*  _CONSOLE_PRINT_ */

int getUspRobotAgentFd(void);
int setUspRobotLastCmd(char *cmd);
int getFlashStats(unsigned *allocated, unsigned *used, unsigned *percentUsed, unsigned *available);
void getServiceInfo(void);

// Functions for sending requests to controller thread via Unix domain socket
int sendGetRequestToController(kv_vector_t *params);
int sendSetRequestToController(kv_vector_t *params);
int sendOperateRequestToController(char *operate_path, kv_vector_t *args);
int sendDeleteRequestToController(char *obj_path);
int sendGetSupportedDMRequestToController(kv_vector_t *obj_paths);

// Synchronous versions that wait for response
int sendGetRequestToControllerSync(kv_vector_t *params, kv_vector_t **response_params);
int sendSetRequestToControllerSync(kv_vector_t *params);
int sendOperateRequestToControllerSync(char *operate_path, kv_vector_t *args, kv_vector_t **response_params);

// Function to get service info asynchronously via controller thread
int getServiceInfoViaControllerAsync(void);

// Function to get service info synchronously via controller thread
int getServiceInfoViaController(void);

int vendorRegisterAsyncCommand(void);
int vendorRegisterSyncCommand(void);

int doPing(dm_req_t *req, kv_vector_t *input_args, int instance);

int doMath(dm_req_t *req, kv_vector_t *input_args, int instance);

int doBlockIOTest(dm_req_t *req, kv_vector_t *input_args, int instance);

int doCrash(dm_req_t *req, char *command_key,
            kv_vector_t *input_args, kv_vector_t *output_args);

int doSwitchOff(dm_req_t *req, char *command_key,
                kv_vector_t *input_args, kv_vector_t *output_args);

int doStealMemory(dm_req_t *req, char *command_key,
                    kv_vector_t *input_args, kv_vector_t *output_args);

int doStealFlash(dm_req_t *req, char *command_key,
                   kv_vector_t *input_args, kv_vector_t *output_args);

int doFreeResources(dm_req_t *req, char *command_key,
                    kv_vector_t *input_args, kv_vector_t *output_args);

int doReset(dm_req_t *req, char *command_key,
            kv_vector_t *input_args, kv_vector_t *output_args);

int doDeviceRead(dm_req_t *req, char *command_key,
                           kv_vector_t *input_args, kv_vector_t *output_args);

int doDeviceWrite(dm_req_t *req, char *command_key,
                           kv_vector_t *input_args, kv_vector_t *output_args);
#endif /* __VENDOR_OP_H__ */
