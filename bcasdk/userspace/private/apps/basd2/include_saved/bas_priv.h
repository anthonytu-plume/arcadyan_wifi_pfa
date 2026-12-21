/**************************************************************************
*  Copyright (C) 2022 Broadcom.
*  The term "Broadcom" refers to Broadcom Inc. and/or its subsidiaries.
*
*  This program is the proprietary software of Broadcom and/or its licensors,
*  and may only be used, duplicated, modified or distributed pursuant to
*  the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied),
*  right to use, or waiver of any kind with respect to the Software, and
*  Broadcom expressly reserves all rights in and to the Software and all
*  intellectual property rights therein. IF YOU HAVE NO AUTHORIZED LICENSE,
*  THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD
*  IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*
*  Except as expressly set forth in the Authorized License,
*
*  1.     This program, including its structure, sequence and organization,
*  constitutes the valuable trade secrets of Broadcom, and you shall use all
*  reasonable efforts to protect the confidentiality thereof, and to use this
*  information only in connection with your use of Broadcom integrated circuit
*  products.
*
*  2.     TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
*  "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS
*  OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*  RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND ALL
*  IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT, FITNESS FOR
*  A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR COMPLETENESS, QUIET
*  ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE TO DESCRIPTION. YOU ASSUME
*  THE ENTIRE RISK ARISING OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
*
*  3.     TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM
*  OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*  INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY WAY
*  RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN IF BROADCOM
*  HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii) ANY AMOUNT IN
*  EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF OR U.S. $1,
*  WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY NOTWITHSTANDING ANY
*  FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
**************************************************************************/
#ifndef __BAS_PRIV_H_
#define __BAS_PRIV_H_

#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "blst_slist.h"

#if defined(WIN32)
#define BCC_ENTRY extern "C" __declspec(dllexport)
#else
#define BCC_ENTRY __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define DEFAULT_THREAD_COUNT 4
#define DEFAULT_CACHE_SIZE "500"
#define DEFAULT_SCHEDULE "* * * * * *"

#define DEFAULT_CACHE_FILE "bas.cache"
#define DEFAULT_CA_FILE "ca.crt"

#if !defined(MAX_CHUNK_SIZE)
#define MAX_CHUNK_SIZE (512 * 1024)
#endif

#define DEFAULT_IPC_URL "file:///tmp/basIPC.sock"

#define DEVICE_ID_MAX 64
#define DEVICE_TYPE_MAX 16
#define ENABLED_NO "no"
#define ENABLED_YES "yes"
#define METHOD_SET "SET"
#define REQUEST_TYPE "request"
#define RESPONSE_TYPE "response"
#define REQUEST_GATEWAY_TYPE "gateway_request"
#define RESPONSE_GATEWAY_TYPE "gateway_response"
#define EVENT_TYPE "event"
#define DATA_TYPE "data"
#define MAX_TOPIC 1024
#define OPTIONAL_LEN 16
#define TELEMETRY_SERVICE "telemetry"
#define BAS_SYSTEM_SERVICE "system"
#define BAS_SYSTEM_CONNECT "connect"
#define BAS_EVENT_STATUS_TOPIC "system/event/status"
#define BAS_FILE_SERVICE_TOPIC "file/action"
#define BAS_STATE_CONNECTED "connected"
#define BAS_STATE_DISCONNECTED "disconnected"

// Telemetry request source types (push vs pull mode)
#define BAS_SOURCE_PUSH "push"
#define BAS_SOURCE_PULL "pull"
#define BAS_SOURCE_FIELD "_source"

#define MAX_DELAY 60 * 10  // 10 minutes

#define CONNECT_EVENT "onConnect"
#define DISCONNECT_EVENT "onDisconnect"
#define PROFILECHANGED_EVENT "onProfileChanged"

// The reasons in connected/disconnected status event
#define BAS_CONNECT_REASON_REBOOT           "reboot"
#define BAS_CONNECT_REASON_RECONNECT        "reconnect"
#define BAS_CONNECT_REASON_CRASH            "crash"
#define BAS_CONNECT_REASON_SHUTDOWN         "shutdown"
#define BAS_DISCONNECT_REASON_APPTERM       "app terminated"
#define BAS_DISCONNECT_REASON_UNGRACEDISC   "Ungracefully disconnected"

typedef enum {
    BAS_ReconnectReasonCategory_Unknown,            // Please keep this always 0 as default
    BAS_ReconnectReasonCategory_NetworkError,       // TCP/socket connection lost, transport failures
    BAS_ReconnectReasonCategory_ServerUnavailable,  // Server unavailable, busy, shutting down
    BAS_ReconnectReasonCategory_SessionTakenOver,   // Session taken over by another client
    BAS_ReconnectReasonCategory_KeepAliveTimeout,   // Keep alive timeout
    BAS_ReconnectReasonCategory_AuthenticationError,// Bad credentials, not authorized, banned
    BAS_ReconnectReasonCategory_ProtocolError,      // Malformed packet, protocol error, unsupported version
    BAS_ReconnectReasonCategory_QuotaExceeded,      // Quota exceeded, message rate too high, connection rate exceeded
    BAS_ReconnectReasonCategory_AdministrativeAction, // Administrative action from server
    BAS_ReconnectReasonCategory_Max
} BAS_ReconnectReasonCategory;

#define DEFAULT_MAX_CACHE 500
#define DEFAULT_CONNET_TIMEOUT 30  // seconds; Azure IoT Hub needs 20-30s under load
#define DEFAULT_MQTT_KEEP_ALIVE 300  // seconds
                                     //
#define BAS_BATCH_TELEMETRY_VERSION 1

typedef void* BCC_TRANSPORT_HANDLE;

struct ServiceLib {
    char path[1024];
    char name[MAX_NAME];
    load_plugin_function loadFunc;
    unload_plugin_function unloadFunc;
    receive_plugin_function receiveFunc;
    char **override;  // last element must be NULL, see @ServiceManager_Receive
    char **modify;  // last element must be NULL, see @ServiceManager_Receive
    BLST_S_ENTRY(ServiceLib) link;
};

typedef struct BAS_MessageContext {
    char name[MAX_NAME];
    uint32_t version;
    char timestamp[MAX_NAME];
    char optionalParam[OPTIONAL_LEN];
    cJSON* root;
    cJSON* object;
    BAS_ObjectHandle data;
    unsigned char* payload;
    unsigned len;
    double time;
    char* filter;
    int errorCode;
    char* errorMsg;
    char* errorSource;
    BAS_AttachmentHandle attachment;
    bool batched;  // Flag to indicate if this is a batched message
} BAS_MessageContext;

typedef void (* BAS_Server_Callback)(const char* reponse, size_t respSize,
        const  char* name, const char* serviceName, void * context);
typedef void (* BAS_ServerRequest_Callback)(const char* serviceName, const char* methodName,
        const char* requestId, void* data, size_t dataLen);

// Server functions
BCC_RESULT BAS_Server_Init(const char* ipcUrl, BAS_EventLoop loop, BAS_ServerRequest_Callback requestCallback);

bool BAS_Server_Request(const char* route, const char* methodName,
        const char* optional, const char* payload, size_t size,
        BAS_Server_Callback callback, void* callbackContext);
int BAS_Server_Send(const char* route, const char* methodName,
        const char* payload, size_t size);
int BAS_Server_Send_GatewayResponse(const char* reqId, const char* methodName,
                                const char* payload, size_t size);
void BAS_Server_Uninit(void);

void BAS_Server_RemoveClientSchedule(void* clientCtx, char* uuid);

BAS_MessageHandle BAS_Server_GetMethods(char* service);

BAS_MessageHandle BAS_Server_GetProcesses();

BAS_ObjectHandle BAS_Server_Inspect(void);

// Internal Metadata function
void* BAS_Object_GetInternal(BAS_ObjectHandle handle);
bool BAS_Object_IsArray(BAS_ObjectHandle handle);
bool BAS_Object_CheckFilter(BAS_ObjectHandle handle, const char *key, bool strict);

bool BAS_CheckForSpecialTag(const char* string);

bool queryTestInclude(const char * queryInclude, const char * path,
        const char * id, const bool bStrict);

bool queryTestExclude(const char * queryExclude, const char * path,
        const char * id);

typedef enum AttachmentSegmentType {
    ATTACHMENT_NONE,
    ATTACHMENT_INTRO,
    ATTACHMENT_BODY,
    ATTACHMENT_CONCLUDE
} AttachmentSegmentType;

char* BAS_Attachment_GetId(BAS_AttachmentHandle attachment);
AttachmentSegmentType BAS_Attachment_ReadNextSegment(BAS_AttachmentHandle attachment,
                                                void** data, unsigned int* dataLen);
BAS_ObjectHandle BAS_Attachment_GetInternal(BAS_AttachmentHandle attachment);
// Internal helper functions for inline attachment optimization
size_t BAS_Attachment_GetTotalSize(BAS_AttachmentHandle attachment);
size_t BAS_Attachment_GetFileCount(BAS_AttachmentHandle attachment);
bool BAS_Attachment_GetInlineData(BAS_AttachmentHandle attachment, BAS_ObjectHandle* outObject);
bool BAS_Attachment_GetSelectiveInlineData(BAS_AttachmentHandle attachment,
                                           BAS_ObjectHandle* outInlineObject,
                                           BAS_ObjectHandle* outSegmentedMetadata,
                                           size_t threshold);
bool BAS_Attachment_AddInlinePayloads(BAS_AttachmentHandle attachment, size_t threshold);
void BAS_Attachment_SetServiceName(BAS_AttachmentHandle attachment, const char* serviceName);

int BAS_GetRandomDelay(const char* scheduleString, int pos);

typedef enum CronFieldHType {
        CRONFIELD_NONE,
        CRONFIELD_H_ONLY,
        CRONFIELD_H_RANGE,
        CRONFIELD_H_RANGE_INCREMENT,
        CRONFIELD_H_INCREMENT
} CronFieldHType;

CronFieldHType BAS_GetCronFieldHType(const char* scheduleString, int pos);
char* BAS_GetCronField(const char* scheduleString, int pos);
char* BAS_GetCronStr(const char* hStr);

int BAS_GetRand(int min, int max); // returns either min or max or any number in between

void BAS_InvokeUnifiedClients(const char* url);
void BAS_ShutdownUnifiedClients(void);

bool BAS_IsRebootReasonReported(void);

void BAS_MarkRebootReasonReported(void);

bool BAS_ValidateUrl(const char* url);

typedef struct BAS_StartupParams {
    char brokerUrl[MAX_NAME];
    char deviceId[MAX_NAME];
    char deviceType[MAX_NAME];
    char model[MAX_NAME];
    char ipcUrl[MAX_NAME];
    char caFile[MAX_NAME];
    char cacheFile[MAX_NAME];
    char userName[MAX_NAME];
    char privateKey[MAX_NAME];
    char keystore[MAX_NAME];
    char coordinates[MAX_NAME];
    uint16_t keepAlive;
    uint16_t timeout;
    uint16_t retries;
    uint16_t reboot;
    int maxCacheRecord;
    int debugLevel;
    bool disableCache;
    bool enableServerCertAuth;
    bool fastReconnect;
} BAS_StartupParams;

const BAS_StartupParams* BAS_GetStartupParams(void);
void BAS_SetStartupParams(const BAS_StartupParams* params);

#ifdef __cplusplus
}
#endif

#endif  // __BAS_PRIV_H_

