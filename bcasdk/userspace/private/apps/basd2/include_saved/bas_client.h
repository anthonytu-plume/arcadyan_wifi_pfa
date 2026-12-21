/***************************************************************************
*  Copyright (C) 2023 Broadcom. The term "Broadcom" refers to Broadcom Inc.
*     and/or its subsidiaries.
*  See 'License-BroadcomBvg-Software.txt' for terms and conditions.
***************************************************************************/
#ifndef BAS_CLIENT_H__
#define BAS_CLIENT_H__

#include "bas.h"

#ifdef __cplusplus
extern "C" {
#endif

// reason/source of the callback function
enum { eProxy, ePortal };

typedef void(*BAS_Callback)(void* context, void* param);

typedef struct BAS_ClientOptions {
    char ipcUrl[MAX_NAME];
    char name[MAX_NAME];
    char cachePath[MAX_NAME];
    int reconnectTimeoutMs;   // how long to wait to retry again in millisecond
    size_t inlineAttachmentThreshold; // attachments smaller than this are embedded in payload (0 = use default)
} BAS_ClientOptions;

typedef struct BAS_ClientSchedule_t {
    BAS_UuidType uuid;
} BAS_ClientSchedule;

typedef struct BAS_ServiceContext* BAS_ServiceHandle;
typedef struct BAS_ClientContext* BAS_ClientHandle;
typedef BAS_ClientSchedule* BAS_ScheduleHandle;
typedef struct BAS_ObjectStoreContext* BAS_ObjectStoreHandle;
typedef void(*BAS_TelemetryCallback)(BAS_MessageHandle request, BAS_MessageHandle response);
typedef void(*BAS_ServiceCallback)(BAS_MessageHandle request, BAS_MessageHandle response, void* context);
typedef void(*BAS_ResponseCallback)(BAS_ObjectHandle response, void* context);

/***************************************************************************
 * Summary:
 * BAS_ClientHandle
 ***************************************************************************/
// Get default ClientOptions use to Create a new client
void BAS_Client_GetDefaultOptions(BAS_ClientOptions* option);
// Create a BAS client object. This is the client handle that will be used
// to communicate wit the device agent
BAS_ClientHandle BAS_Client_Create(BAS_ClientOptions* option);
// Starts the internal event loop for the client that was created
void BAS_Client_Start(BAS_ClientHandle handle);
// Stops the internal event loop for the client that was created
void BAS_Client_Stop(BAS_ClientHandle handle);
// Given callback will be called on connect
void BAS_Client_AddConnectCallback(BAS_ClientHandle handle, BAS_Callback callback, void* context);
// Given callback will be called on disconnect
void BAS_Client_AddDisconnectCallback(BAS_ClientHandle handle, BAS_Callback callback, void* context);
// Given callback will be called on configuration change
void BAS_Client_AddConfigurationChangeCallback(BAS_ClientHandle handle, BAS_Callback callback, void* context);
// Create a new service and assoicate it with the client handle
void BAS_Client_AddService(BAS_ClientHandle clientHandle, BAS_ServiceHandle serviceHandle);
// Get a service created for client by name
BAS_ServiceHandle BAS_Client_GetService(BAS_ClientHandle clientHandle, const char *name);
// Set callbacks for methods within the service
void BAS_Service_AddMethod(BAS_ServiceHandle serviceHandle, const char* name, BAS_ServiceCallback callback, void* context);
// Create a service handle
BAS_ServiceHandle BAS_Service_Create(const char* serviceName);
// Helper function to create a special telemetry service
BAS_ServiceHandle BAS_TelemetryService_Create();
// Helper function that sets callback for telemetry methods
void BAS_TelemetryService_AddDataset(BAS_ServiceHandle serviceHandle, const char* name, BAS_TelemetryCallback callback);
// Sends a generic event that is not tied to a specific service
void BAS_Client_SendEvent(BAS_ClientHandle bc, BAS_MessageHandle message);
// Sends a event that that is associated with a service
void BAS_Service_SendEvent(BAS_ClientHandle clientHandle,
        BAS_ServiceHandle serviceHandle, BAS_MessageHandle message);
BAS_ScheduleHandle BAS_Service_AddSchedule(BAS_ClientHandle clientHandle,
        BAS_ServiceHandle serviceHandle, const char* methodName,
        const char* schedule, BAS_ServiceCallback callback, void* context);
void BAS_Service_RemoveSchedule(BAS_ClientHandle clientHandle,
        BAS_ServiceHandle serviceHandle, BAS_ScheduleHandle schedule);
// Destroy the client handle and its internal resources
void BAS_Client_Destroy(BAS_ClientHandle bc);

BCC_RESULT BAS_Events_GetParamNumber(BAS_ClientHandle handle, const char* alertName,
        const char* paramName, int32_t* number);
BCC_RESULT BAS_Events_GetParamDouble(BAS_ClientHandle handle, const char* alertName,
        const char* paramName, double* number);
BCC_RESULT BAS_Events_GetParamBool(BAS_ClientHandle handle, const char* alertName,
    const char* paramName, bool* boolean);
BCC_RESULT BAS_Events_GetParamString(BAS_ClientHandle handle, const char* alertName,
        const char* paramName, char* buffer, int size);
bool BAS_Events_GetEnabled(BAS_ClientHandle handle, const char* name);
bool BAS_Events_GetDisabled(BAS_ClientHandle handle, const char* name);
BCC_RESULT BAS_Events_GetParamNumberFromArray(BAS_ClientHandle handle, const char* name,
    const char* paramName, int32_t* number, const char* arrayField, int32_t arrayIdx);
BCC_RESULT BAS_Events_GetParamBoolFromArray(BAS_ClientHandle handle, const char* name,
    const char* paramName, bool* boolean, const char* arrayField, int32_t arrayIdx);


// API for testing - inject a command request, as if it is coming from the BAS-Portal
void BAS_Client_Command_Request(BAS_ClientHandle handle, const char* cmd_service,
        const char* cmd_name, const char* cmd_uid);

// API to send request to bas-d
void BAS_Client_Command_Request_Gateway(BAS_ClientHandle handle, const char* cmd_service,
            const char* cmd_name, BAS_ObjectHandle obj, BAS_ResponseCallback cb, void* ctx);

// API to send query to any bas service running on local device
void BAS_Client_SendRequest(BAS_ClientHandle handle, const char* service,
                                const char* method, BAS_ObjectHandle param,
                                BAS_ResponseCallback cb, void* ctx);

// API to send request to bas-p or another device
void BAS_Client_SendMessagePeer(BAS_ClientHandle handle, const char* deviceId, const char* service, const char* method,
                                BAS_ObjectHandle param, BAS_ResponseCallback cb, void* ctx);

BAS_ObjectHandle BAS_Client_GetConfiguration(BAS_ClientHandle client, const char* name);

BAS_ScheduleHandle BAS_Telemetry_AddSchedule(BAS_ClientHandle clientHandle, BAS_ObjectHandle object);
void BAS_Telemetry_RemoveSchedule(BAS_ClientHandle clientHandle, BAS_ScheduleHandle handle);

BAS_ObjectStoreHandle BAS_Client_GetObjectStore(BAS_ClientHandle client);

#ifdef __cplusplus
}
#endif

#endif  // BAS_CLIENT_H__
