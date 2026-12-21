/**************************************************************************
*  Copyright (C) 2023 Broadcom.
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
#ifndef __BAS_H_
#define __BAS_H_

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include "blst_slist.h"
#ifdef EXTERNAL_CJSON
#include <cjson/cJSON.h>
#else
#include <cJSON.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifndef UNUSED
#define UNUSED(x)         ((void)x)
#endif

#define MAX_PAYLOAD 1024
#define MAX_JSON 1024
#define MAX_NAME 256
#define MAX_NAME_2 512
#define MAX_ATTACMENT_ID_LEN 25

#define MINUTE_PER_HOUR 60

#define LIBSENTINEL "libsentinel.so"

typedef int BCC_RESULT;

typedef enum BccErrorCodeTag {
    Bcc_Success = 0,
    Bcc_No_Connect = 1,
    Bcc_ConfigFile_Missing = 2,
    Bcc_ConfigFile_Misformed = 3,
    Bcc_OutofMemory = 4,
    Bcc_TimeOut = 5,
    Bcc_No_Data = 6,
    Bcc_No_Service = 7,
    Bcc_DuplicateItem = 8,
    Bcc_Bp3_Error = 9,
    Bcc_Contact_Loss = 10,
    Bcc_ItemNotFound = 11,
    Bcc_InvalidParam = 12,
    Bcc_BufferTooSmall = 13,
    Bcc_Disconnected = 14,
    Bcc_ParseFailed = 15,
    Bcc_Okay = 200,
} BccErrorCode;

typedef struct BAS_ConnectionSettings {
    const char *brokerUrl;
    const char *userName;
    const char *password;
} BAS_ConnectionSettings;

typedef enum BccDebugLevel {
    Bcc_Info = 0,
    Bcc_Debug = 1,
    Bcc_Trace = 2,
} BccDebugLevel;

typedef struct BAS_RouteInfo{
    const char* serviceName;
    const char* action;
    const char* methodName;
    const char* uid;
    const char* optional;
    const char* requesterId;
} BAS_RouteInfo;

typedef struct BAS_ClientContext* BasClient;

typedef struct BAS_SchedulerContext* BAS_SchedulerHandle;

typedef void(*eventCallback)(const char* data);

typedef void(*sendFunc)(const BAS_RouteInfo* routeInfo, const char* data, size_t len);

typedef void(*ServiceManagerCallback)(void* context);

typedef void(*ProfileChangedCallback)(const char* field, void* context);

typedef void(*BAS_UpdateConnectionCallback)(const BAS_ConnectionSettings* settings);

typedef void(*BAS_DebugLevelChangeCallback)(uint32_t level);

typedef enum BccProxyMode {
    Bcc_No_Proxy = 0,
    Bcc_Proxy_Server = 1,
    Bcc_Proxy_Client = 2,
} BccProxyMode;

BLST_S_HEAD(CallbackList, ConnectCallbackInfo);
BLST_S_HEAD(ProfileChangedList, ProfileCallbackInfo);

typedef struct bcc_library_t {
    sendFunc send;
    char* configPayload;  // used by Android
    struct CallbackList connectList;
    struct CallbackList disconnectList;
    struct ProfileChangedList profileChangedList;
    cJSON* param;
    bool serviceStarted;
    BAS_SchedulerHandle scheduler;
    BAS_UpdateConnectionCallback updateConnection;
    BAS_DebugLevelChangeCallback updateDebugLevel;
} bcc_library_t;

typedef void(*load_plugin_function)(struct bcc_library_t* bccLib,
        char* routeName, size_t routeNameSize);
typedef void(*unload_plugin_function)(void);
typedef int(*receive_plugin_function)(const char* uid, const char* route, const char* methodName,
        const char* payload, size_t size,
        unsigned char** response, size_t* respSize);

typedef struct ConnectCallbackInfo {
    ServiceManagerCallback func;
    void* context;
    BLST_S_ENTRY(ConnectCallbackInfo) link;
} ConnectCallbackInfo;

typedef struct ProfileCallbackInfo {
    ProfileChangedCallback func;
    void* context;
    BLST_S_ENTRY(ProfileCallbackInfo) link;
} ProfileCallbackInfo;

typedef struct ServicesDefinition {
    const char* name;
    load_plugin_function loadFunc;
    unload_plugin_function unloadFunc;
    receive_plugin_function receiveFunc;
} ServicesDefinition;

extern const ServicesDefinition BAS_vendor_services[];

typedef struct {
    char sysname[256];
    char release[256];
    char version[256];
    char machine[256];
} BAS_Utsname;

#define BAS_UUID_LEN 16
#define BAS_UUID_ENC 25
typedef unsigned char BAS_UuidType[BAS_UUID_LEN];

#define BAS_FS_ACCESS         0x00000001        /* File was accessed.  */
#define BAS_FS_MODIFY         0x00000002        /* File was modified.  */
#define BAS_FS_ATTRIB         0x00000004        /* Metadata changed.  */
#define BAS_FS_CLOSE_WRITE    0x00000008        /* Writtable file was closed.  */
#define BAS_FS_CLOSE_NOWRITE  0x00000010        /* Unwrittable file closed.  */
#define BAS_FS_CLOSE          (BAS_FS_CLOSE_WRITE | BAS_FS_CLOSE_NOWRITE) /* Close.  */
#define BAS_FS_OPEN           0x00000020        /* File was opened.  */
#define BAS_FS_MOVED_FROM     0x00000040        /* File was moved from X.  */
#define BAS_FS_MOVED_TO       0x00000080        /* File was moved to Y.  */
#define BAS_FS_MOVE           (BAS_FS_MOVED_FROM | BAS_FS_MOVED_TO) /* Moves.  */
#define BAS_FS_CREATE         0x00000100        /* Subfile was created.  */
#define BAS_FS_DELETE         0x00000200        /* Subfile was deleted.  */
#define BAS_FS_DELETE_SELF    0x00000400        /* Self was deleted.  */
#define BAS_FS_MOVE_SELF      0x00000800        /* Self was moved.  */

#define BAS_ASSERT(expr) assert(expr)

#define CRON_INVALID_INSTANT ((time_t) -1)

/***************************************************************************
 * Summary:
 * Forward declations
 ***************************************************************************/
typedef struct BAS_MessageContext* BAS_MessageHandle;
typedef struct BAS_EventLoopContext* BAS_EventLoop;
typedef struct BAS_IPCContext* BAS_IPCHandle;
typedef struct BAS_TelemetryContext* BAS_TelemetryHandle;
typedef void* BAS_Mutex;
typedef void* BAS_Cond;
typedef void* BAS_Timer;
typedef void* BAS_Poll;
typedef void* BAS_FsEvent;
typedef void* BAS_Async;
typedef void* BAS_Idle;
typedef void* BAS_StringMap;
typedef void* BAS_EventHandle;
typedef struct BAS_ObjectContext* BAS_ObjectHandle;
typedef struct BAS_AttachmentContext* BAS_AttachmentHandle;
typedef struct BAS_ArrayContext* BAS_ArrayHandle;
typedef void(*EventLoop_CloseCallback)(BAS_EventHandle);
typedef void(*EventLoop_TimerCallback)(BAS_Timer);
typedef void (*EventLoop_PollCallback)(BAS_Poll, int status, int events);
typedef void (*EventLoop_AsyncCallback)(BAS_Async);
typedef void (*EventLoop_IdleCallback)(BAS_Idle);
typedef void (*EventLoop_FsCallback)(BAS_FsEvent handle, const char* filename, int events);
typedef void (*BAS_IPCConnect_callback)(void* data);
typedef void (*BAS_IPCMessage_callback)(unsigned char* buf, size_t bufSize, void* data, void* clientCtx);
typedef void (*BAS_IPCDisconnect_callback)(void* data);
typedef void (*BAS_IPCClientDisconnect_callback)(void* clientCtx, void* data);
typedef void (*BAS_IPCClientConnect_callback)(void* clientCtx, void* data);

/***************************************************************************
 * Summary:
 * BAS_EventLoop:
 ***************************************************************************/
typedef void (*eventloop_work)(void *req);
// Create a eventloop to process multiple events. If useDefault is false, an
// internal thread will be create so taht BAS_EventLoop_Run does not block,
// otherwise it will block and use the thread of the caller
BAS_EventLoop BAS_EventLoop_Create(bool useDefault, const char* name);
void BAS_EventLoop_CloseHandle(BAS_EventLoop context, void* handle, EventLoop_CloseCallback cb);
// Starts the eventloop
void BAS_EventLoop_Run(BAS_EventLoop handle);
// Stops the eventloop
void BAS_EventLoop_Stop(BAS_EventLoop handle);
// Destroy the eventloop and free any internal context
void BAS_EventLoop_Destroy(BAS_EventLoop handle);
// Uses the internal threadpool to do any type of processing
void BAS_EventLoop_Work(BAS_EventLoop handle, eventloop_work work_cb,
        void* baton);
// Kick off a timer using a event loop
BAS_Timer BAS_EventLoop_StartTimer(BAS_EventLoop handle, EventLoop_TimerCallback func,
        uint64_t timeout, uint64_t repeat, void* context);
// Change the repeat time of a timer
void BAS_EventLoop_UpdateTimer(BAS_Timer handle, uint64_t repeat);
// Helper function to get the context that is passed to StartTimer
void* BAS_EventLoop_GetTimerContext(BAS_Timer);
// Stops the timer. Note if a scheduler timer event is already in flight, this
// call will not be able tl cancel it
void BAS_EventLoop_StopTimer(BAS_EventLoop handle, BAS_Timer timer);
// Wait for EventLoop thread to be stopped
void BAS_EventLoop_Join(BAS_EventLoop handle);

// Start an internall poll on file descriptor
BAS_Poll BAS_EventLoop_StartPoll(BAS_EventLoop handle, EventLoop_PollCallback func, int fd, void* context);
// Stop the poll
void BAS_EventLoop_StopPoll(BAS_EventLoop handle, BAS_Poll pollHandle);
// Helper function to get the context that is passed to StartPoll
void* BAS_EventLoop_GetPollContext(BAS_Poll);
// Initiates a async call that wake up the event loop
void BAS_EventLoop_AsyncInit(BAS_EventLoop handle, EventLoop_AsyncCallback func, void* context);
// Helper function to get the Aysnc context
void* BAS_EventLoop_GetAsyncContext(BAS_Async handle);
// Wake up the eventloop and make it call the AsyncCallback initiated by BAS_EventLoop_AsyncInit(). This function called from another thread
void BAS_EventLoop_AsyncSend(BAS_EventLoop handle);
// Initiates an idle call that is run in each loop of the event loop
void BAS_EventLoop_IdleInit(BAS_EventLoop handle, EventLoop_IdleCallback func, void* context);
// Helper function to get the Idle context
void* BAS_EventLoop_GetIdleContext(BAS_Idle handle);
// Function to monitor a file or directory
BAS_FsEvent BAS_EventLoop_StartFs(BAS_EventLoop handle, const char* path, int eventMask, EventLoop_FsCallback func);
void BAS_EventLoop_StopFs(BAS_EventLoop handle, BAS_FsEvent event);

/***************************************************************************
 * Summary:
 * BAS_Mutex: BAS wrapper for a mutex
 ***************************************************************************/
// Creates a BAS Mutex
BAS_Mutex BAS_Mutex_Create();
// Destroy the mutex
void BAS_Mutex_Destroy(BAS_Mutex mutex);
// Locks the mutex
void BAS_Mutex_Lock(BAS_Mutex mutex);
// Unlocks the mutex
void BAS_Mutex_Unlock(BAS_Mutex mutex);

/***************************************************************************
 * Summary:
 * BAS_Mutex: BAS wrapper for a conditional object.
 ***************************************************************************/
BAS_Cond BAS_Cond_Create();
void BAS_Cond_Signal(BAS_Cond handle);
int BAS_Cond_Wait(BAS_Cond handle, uint64_t timeout);
void BAS_Cond_Destroy(BAS_Cond handle);

/***************************************************************************
 * Summary:
 * BAS_MessageHandle: This is the container for all messages that gets send
 * up and down from the server and to the apps. It almost must have a name
 * and can have a version associated with it. There is also an internal
 * timestamp field that will be generated automatically. Finally this message
 * can also be used to transport raw binary data as well as BAS Objects
 ***************************************************************************/
// Create a BAS_MessageHandle. The caller is responsible for the freeing the allocated handles
BAS_MessageHandle BAS_Message_Create();
// Delete the object handle and frees all internal contexts
void BAS_Message_Destroy(BAS_MessageHandle);
// Helper function to get/set the name of the message
void BAS_Message_SetName(BAS_MessageHandle handle, const char* name);
const char* BAS_Message_GetName(BAS_MessageHandle handle);
// Helper function to set the version of the message
void BAS_Message_SetVersion(BAS_MessageHandle handle, uint16_t version);
// Helper function to set the batched flag (for batched telemetry)
void BAS_Message_SetBatched(BAS_MessageHandle handle, bool batched);
// This is used when a error object is returned as errors have a preset format
void BAS_Message_SetError(BAS_MessageHandle handle, int code,
        const char* source, const char* errorMsg);
char* BAS_Message_DumpOutput(BAS_MessageHandle handle);
// This is used to assoicate a BAS_Object to this BAS_MessageHandle. Once done,
// the ownership of the BAS_ObjectHandle is passed to the message and it will
// free the resources when appropriate
void BAS_Message_SetData(BAS_MessageHandle handle, BAS_ObjectHandle data);;
// Returns the BAS_ObjectHandle assoicated with this message. The returned
// handle is a reference and does not need to be freed
BAS_ObjectHandle BAS_Message_GetData(BAS_MessageHandle handle);
// Helper function to get the internal filter of the Message
char* BAS_Message_GetFilter(BAS_MessageHandle handle);
// Helper function to get/set raw binary data to the Message
void BAS_Message_SetPayload(BAS_MessageHandle, const unsigned char*, unsigned len);
void BAS_Message_GetPayload(BAS_MessageHandle handle, unsigned char** buf, unsigned* len);
// Optional param is a string that will be passed to bas-d as part of the MQTT
// topic rather than as a payload. This allow clients to send messages to only
// endpoints that subscribed to it
void BAS_Message_SetOptionalParam(BAS_MessageHandle handle, const char* param);
const char* BAS_Message_GetOptionalParam(BAS_MessageHandle handle);
void BAS_Message_SetEncryptedData(BAS_MessageHandle msg, BAS_ObjectHandle encdata);
BAS_AttachmentHandle BAS_Message_GetAttachment(BAS_MessageHandle handle);
void BAS_Message_AddAttachment(BAS_MessageHandle handle, BAS_AttachmentHandle attachment);
BAS_AttachmentHandle BAS_Message_RemoveAttachment(BAS_MessageHandle handle);
/***************************************************************************
 * Summary:
 * BAS_ObjectHandle
 ***************************************************************************/
// Create a BAS_Object. The caller is responsible for the freeing the allocated handles
BAS_ObjectHandle BAS_Object_Create();
// Helper function that creates a BAS object from an existing JSON string.
// Caller is still responsible to free the memory using BAS_Object_Destroy
BAS_ObjectHandle BAS_Object_CreateFromJson(const char* input, size_t len);
// Helper function that creates a BAS object from an existing cJSON object.
// Caller is still responsible to free the memory using BAS_Object_Destroy
BAS_ObjectHandle BAS_Object_CreateFromcJSON(cJSON* obj);
// Helper function to create a BAS_Object when used to populate for telemetry
// service
BAS_ObjectHandle BAS_TelemetryObject_Create(BAS_MessageHandle);
// Delete a object handle and frees all internal contexts
void BAS_Object_Destroy(BAS_ObjectHandle handle);
// Helper functions that inserts a number/string to the object
void BAS_Object_AddBool(BAS_ObjectHandle handle, const char* key, bool value);
void BAS_Object_AddString(BAS_ObjectHandle handle, const char* key, const char* value);
void BAS_Object_AddInt32(BAS_ObjectHandle handle, const char* key, int32_t value);
void BAS_Object_AddUint32(BAS_ObjectHandle handle, const char* key, uint32_t value);
void BAS_Object_AddUint64(BAS_ObjectHandle handle, const char* key, uint64_t value);
void BAS_Object_AddInt64(BAS_ObjectHandle handle, const char* key, int64_t value);
void BAS_Object_AddDouble(BAS_ObjectHandle handle, const char* key, double value);
void BAS_Object_AddNull(BAS_ObjectHandle handle, const char* key);
void BAS_Object_AddJson(BAS_ObjectHandle handle, const char* key, cJSON* json);
void BAS_Object_AddDoubleArray(BAS_ObjectHandle handle, const char* key, double* value, size_t count);
void BAS_Object_AddInt32Array(BAS_ObjectHandle handle, const char* key, int32_t* value, size_t count);
void BAS_Object_AddUint32Array(BAS_ObjectHandle handle, const char* key, uint32_t* value, size_t count);
void BAS_Object_AddBlob(BAS_ObjectHandle handle, const char* key, const uint8_t* value, size_t len);
void BAS_Object_AddSecureBlob(BAS_ObjectHandle handle, const char* key, uint8_t* value, size_t len);
// Helper function to verify that the key passes the filter
bool BAS_Object_CheckFilter(BAS_ObjectHandle handle, const char *key, bool strict);

// This function will create a BAS_Object and add it as a child object. A reference of the object is returned for use and does not need to be freed
BAS_ObjectHandle BAS_Object_AddObject(BAS_ObjectHandle handle, const char* key);
// This function will copy the given BAS_Object and add it as a child object.
void BAS_Object_AppendObject(BAS_ObjectHandle handle, const char * key, const BAS_ObjectHandle object);
// This function will create a BAS Array object and add it as a child array. A reference of the object is returned for use and does not need to be freed
BAS_ArrayHandle BAS_Object_AddArray(BAS_ObjectHandle handle, const char* key);
bool BAS_Object_IsArray(BAS_ObjectHandle handle);
void BAS_Object_MergeObject(BAS_ObjectHandle handle, const BAS_ObjectHandle object);

// This will extract the internal of the object and print it out in cjson format
char* BAS_Object_DumpOutput(BAS_ObjectHandle handle);
// Helper functions to get number/string from the array
bool BAS_Object_GetUint32(BAS_ObjectHandle handle, const char* key, uint32_t* value);
bool BAS_Object_GetInt32(BAS_ObjectHandle handle, const char* key, int32_t* value);
bool BAS_Object_GetUint64(BAS_ObjectHandle handle, const char* key, uint64_t* value);
bool BAS_Object_GetInt64(BAS_ObjectHandle handle, const char* key, int64_t* value);
bool BAS_Object_GetBool(BAS_ObjectHandle handle, const char* key, bool* value);
bool BAS_Object_GetDouble(BAS_ObjectHandle handle, const char* key, double* value);
char* BAS_Object_GetString(BAS_ObjectHandle handle, const char* key);
// This will return a BAS_Array handle and caller must free the handle returned
BAS_ArrayHandle BAS_Object_GetArray(BAS_ObjectHandle handle, const char* key);
// This will return a BAS_Object handle and caller must free the handle returned
BAS_ObjectHandle BAS_Object_GetObject(BAS_ObjectHandle handle, const char* key);
BAS_ObjectHandle BAS_Object_Clone(BAS_ObjectHandle handle);

/***************************************************************************
 * Summary:
 * BAS_ArrayHandle
 ***************************************************************************/
// Create an Array object. The caller is responsible for the freeing the allocated handles
BAS_ArrayHandle BAS_Array_Create();
// Delete a Array handle and frees all internal contexts
void BAS_Array_Destroy(BAS_ArrayHandle handle);
// Helper functions to add Number/Strings to the array
void BAS_Array_AddString(BAS_ArrayHandle handle, const char* value);
void BAS_Array_AddInt32(BAS_ArrayHandle handle, int32_t value);
void BAS_Array_AddUint32(BAS_ArrayHandle handle, uint32_t value);
void BAS_Array_AddUint64(BAS_ArrayHandle handle, uint64_t value);
void BAS_Array_AddInt64(BAS_ArrayHandle handle, int64_t value);
void BAS_Array_AddDouble(BAS_ArrayHandle handle, double value);
void BAS_Array_AddBool(BAS_ArrayHandle handle, bool value);
void BAS_Array_AddJson(BAS_ArrayHandle handle, cJSON* json);
void BAS_Array_AddBlob(BAS_ArrayHandle handle, const uint8_t* value, size_t len);
// This function will create a BAS_Object and add it to the array. The returned
// object is a reference and thus does not need to freed
BAS_ObjectHandle BAS_Array_AddObject(BAS_ArrayHandle handle);
// This function will create a BAS_Array and add it to the array. The returned
// array is a reference and thus does not need to freed
BAS_ArrayHandle BAS_Array_AddArray(BAS_ArrayHandle handle);
// Helper functions to get Number/Strings from the array
bool BAS_Array_GetInt32(BAS_ArrayHandle handle, int index, int32_t* value);
bool BAS_Array_GetString(BAS_ArrayHandle handle, int index, char* value, size_t len);
bool BAS_Array_GetBool(BAS_ArrayHandle handle, int index, bool* val);
bool BAS_Array_GetDouble(BAS_ArrayHandle handle, int index, double* val);
// Returns the size of the array
bool BAS_Array_GetSize(BAS_ArrayHandle array, int* size);
BAS_ArrayHandle BAS_Array_GetArray(BAS_ArrayHandle handle, int index);
BAS_ObjectHandle BAS_Array_GetObject(BAS_ArrayHandle handle, int index);
// Helper function to create a BAS_Array when used to populate for telemetry
BAS_ArrayHandle BAS_TelemetryArray_Create(BAS_MessageHandle);
// Prunes the array down to size "numElements" starting from "startIndex"
// ex: startIndex = 2, numElements 5. Prunes down array to include 5 elements starting from 3rd
// ex: startIndex = 4, numElements -1. Prunes down array to include all elements from 5th
// ex: startIndex = -1, numElements 4. Prunes down array to include last 4 elements
bool BAS_Array_Prune(BAS_ArrayHandle handle, int startIndex, int numElements);
// creates a new subarray having size "numElements" starting from "startIndex"
BAS_ArrayHandle BAS_Array_GetSubArray(BAS_ArrayHandle handle,
                                      int startIndex, int numElements);
char* BAS_Array_DumpOutput(BAS_ArrayHandle handle);
/***************************************************************************
 * Summary:
 * BAS_AttachmentHandle
 ****************************************************************************/
BAS_AttachmentHandle BAS_Attachment_Create();
bool BAS_Attachment_AddFile(BAS_AttachmentHandle attachment, const char* fileName,
                                const char* fileType, BAS_ObjectHandle metaData);
bool BAS_Attachment_AddBuffer(BAS_AttachmentHandle attachment, const char* bufferName, const uint8_t* buffer,
                                unsigned bufferSize, BAS_ObjectHandle metaData);
void BAS_Attachment_Destroy(BAS_AttachmentHandle attachment);

// Returns information about the OS
int BAS_Uname(BAS_Utsname* uts);

// Sets the debug level
void BAS_Log_SetLevel(int level);
// Returns the current debug level
int BAS_Log_GetLevel();

// Helper function to read a content from a file. The return point must be freed by the caller
char* BAS_GetFileContent(const char * filename);
char * BAS_GetFileContentBinary(const char * filename, size_t *size);
// Helper function to read a content from a file proc. The return pointer must be freed by the caller
char* BAS_GetFileContentProc(const char* filename, int max_expected_file_size);
void BAS_TrimLine(char* line);
double timevalToDouble( struct timeval tv );

int BAS_GetUptimeFloat(float * puptime);

int BAS_GetUptime(unsigned long long int * puptime);
int BAS_GetIpFromIfName(const char * ifname, char *ipaddr, int ipaddr_len);

void BAS_Sleep(uint32_t ms);

void BAS_GetProcessName(char* procName, size_t len);

int32_t BAS_GetUtcOffsetMinutes(void);

// Util functions

double BAS_GetTimestamp();

uint64_t BAS_GetUnsignedTimestamp();

char* BAS_GetTempDir(void);

void BAS_PrependTempDir(char* filenamePath, int  filenamePathLen, const char* filename);

char * BAS_GetDateString(void);

bool BAS_IsRegularFile(const char * filename);

int BAS_GetFileSize(const char * filename);

char* BAS_GetFileId(const char* filename);

void BAS_GenerateUuid(BAS_UuidType out);

#define BAS_MAX_MD5_BUF 33
char * BAS_GetMd5HashFile(const char* fileName);

char* BAS_GetMd5HashBuffer(const uint8_t* buffer, unsigned size);

char * BAS_GetMd5HashStr(const char* buffer);

#ifdef ANDROID
void ServiceManager_SetupCallbacks();
#endif

#if HAVE_STRLCPY
#include <string.h>
#include <bsd/string.h>
#else
// safer string copy functions for toolchains that doesn't support it
size_t basstrlcpy(char *dest, const char *src, size_t size);

size_t basstrlcat(char *dst, const char *src, size_t siz);

#define strlcpy basstrlcpy
#define strlcat basstrlcat
#endif


#if BAS_BAN_UNSAFE_FUNCS

/*
 * This header lists functions that have been banned from our code base,
 * because they're too easy to misuse (and even if used correctly,
 * complicate audits). Including this header turns them into compile-time
 * errors.
 */

#define BANNED(func) sorry_##func##_is_a_banned_function

#undef strcpy
#define strcpy(x,y) BANNED(strcpy)
#undef strcat
#define strcat(x,y) BANNED(strcat)
#undef strncpy
#define strncpy(x,y,n) BANNED(strncpy)
#undef strncat
#define strncat(x,y,n) BANNED(strncat)

#undef sprintf
#undef vsprintf
#ifdef HAVE_VARIADIC_MACROS
#define sprintf(...) BANNED(sprintf)
#define vsprintf(...) BANNED(vsprintf)
#else
#define sprintf(buf, fmt, arg) BANNED(sprintf)
#define vsprintf(buf, fmt, arg) BANNED(vsprintf)
#endif

#undef gmtime
#define gmtime(t) BANNED(gmtime)
#undef localtime
#define localtime(t) BANNED(localtime)
#undef ctime
#define ctime(t) BANNED(ctime)
#undef ctime_r
#define ctime_r(t, buf) BANNED(ctime_r)
#undef asctime
#define asctime(t) BANNED(asctime)
#undef asctime_r
#define asctime_r(t, buf) BANNED(asctime_r)

#endif /* BAS_BAN_UNSAFE_FUNCS */

#ifdef __cplusplus
}
#endif

#endif  // __BAS_H_
