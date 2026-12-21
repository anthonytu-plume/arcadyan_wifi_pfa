/*****************************************************************************
 *
 *  Copyright (c) 2024  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:standard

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
*********************************************************************/

#include <sys/un.h>
#include <net/if.h>

#include "bas_syslog.h"
#include "sysutil_fs.h"
#include "bas_base64.h"
#include "bas_defines.h"


/* define _TYPEDEFS_H_ to protect against re-definition 'bool' in bcmtypes.h */
#define _TYPEDEFS_H_


extern BAS_ClientHandle g_client;
extern BAS_ServiceHandle g_syslogService;
extern int g_syslog_connected;


const char  * syslogCounterKey[SYSLOG_F_MAX] = 
    {
    "kernel",
    "user",
    "mail",
    "system",
    "security4",
    "syslogd",
    "line",
    "network",
    "UUCP",
    "clock9",
    "security10",
    "ftp",
    "ntp",
    "log13",
    "log14",
    "clock15",
    "local0",
    "local1",
    "local2",
    "local3",
    "local4",
    "local5",
    "local6",
    "local7"
    };


static int syslogCounter[SYSLOG_F_MAX][SYSLOG_L_MAX];
static syslog_entry_t syslogEntryArr[MAX_SYSLOG_ENTRY_NUMBER];
static int syslogEntryArrHead = 0;
static int syslogEntryArrTail = 0;
static int syslogEntryTotalSize = 0;
static BAS_Mutex syslogDataMutex = NULL;


void syslog_csHandler_dataGet(BAS_MessageHandle req, BAS_MessageHandle resp, void *context);
void syslog_csHandler_metricsGet(BAS_MessageHandle req, BAS_MessageHandle resp, void *context);


syslogCsMethodTable_t g_syslogCsMethod[] =
{
    [CS_METHOD_SYSLOG_DATA_GET]        = {.method = "dataGet",        .callback = syslog_csHandler_dataGet},
    [CS_METHOD_SYSLOG_METRICS_GET]     = {.method = "metricsGet",     .callback = syslog_csHandler_metricsGet}
};


static SINT32 syslogServerFd = SYSLOG_INVALID_FD;


static void initLogServerSocket(void)
{
    struct sockaddr_un serverAddr;
    SINT32 rc = 0;
    SINT32 fd = SYSLOG_INVALID_FD;

    unlink(SYSLOG_ADDR);

    if ((fd = socket(AF_LOCAL, SOCK_DGRAM, 0)) < 0)
    {
        BAS_LOG_ERROR(("Could not create socket \n"));
        return;
    }

    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sun_family = AF_UNIX;
    strncpy(serverAddr.sun_path, SYSLOG_ADDR, sizeof(serverAddr.sun_path));
    unlink(SYSLOG_ADDR);

    rc = bind(fd, (struct sockaddr *) &serverAddr, sizeof(serverAddr));
    if (rc != 0)
    {
        BAS_LOG_ERROR(("bind to %s failed, rc=%d ", SYSLOG_ADDR, rc));
        close(fd);
        return;
    }

    syslogServerFd = fd;
}


static void removeLogServerSocket(void)
{
    unlink(SYSLOG_ADDR);
}


#if defined(SUPPORT_SYSLOGNG)
static void syslogng_init(void)
{
    char cmdBuf[64] = {};

    sprintf(cmdBuf, "syslog-ng --cfgfile %s", SYSLOGNG_CONF);
    system(cmdBuf);
}


static void syslogng_uninit(void)
{
    char cmdBuf[64] = {};

    sprintf(cmdBuf, "syslog-ng-ctl stop");
    system(cmdBuf);
}

#endif


static
void syslog_local_clean(void)
{
    int i;

    BAS_Mutex_Lock(syslogDataMutex);

    for (i = 0; i < MAX_SYSLOG_ENTRY_NUMBER; i++)
    {
        if (syslogEntryArr[i].occupied)
        {
            free(syslogEntryArr[i].dataBuf);
            syslogEntryArr[i].occupied = false;
        }
    }

    BAS_Mutex_Unlock(syslogDataMutex);
}


static
void syslog_send_alarm_event(cJSON* log)
{
    BAS_MessageHandle event = NULL;
    BAS_ObjectHandle info = NULL;

    if (g_syslog_connected && BAS_Events_GetEnabled(g_client, SYSLOG_ALARM_NAME))
    {
        event = BAS_Message_Create();
        BAS_Message_SetVersion(event, SYSLOG_EVENT_VERSION);
        BAS_Message_SetName(event, SYSLOG_CRITICAL_EVENT);
        info = BAS_Object_Create();
        BAS_Object_AddJson(info, "rawData", log);
        BAS_Message_SetData(event, info);
        BAS_LOG_TRACE(("Send event: %s\n", SYSLOG_CRITICAL_EVENT));
        BAS_Service_SendEvent(g_client, g_syslogService, event);
    }
}


static
void syslog_process_log(char * buffer)
{
    cJSON* logJson = cJSON_Parse(buffer);
    cJSON* program = NULL;
    cJSON* faclity = NULL;
    cJSON* severity = NULL;
    cJSON* message = NULL;
    int faclityVal = 0;
    int severityVal = 0;
    char* programName = NULL;
    char* msg = NULL;
    int bufLen = 0;

    if (logJson == NULL)
    {

        BAS_LOG_ERROR(("parse syslog json message failed!\n"));
        goto exit;
    }

    /* send critical syslog message */
    syslog_send_alarm_event(logJson);

    severity = cJSON_GetObjectItem(logJson, SYSLOG_SEVERITY);
    if ((severity == NULL) || (!cJSON_IsNumber(severity)))
    {
        BAS_LOG_ERROR(("Object not found! obj=%s\n", SYSLOG_SEVERITY));
        goto exit;
    }

    faclity = cJSON_GetObjectItem(logJson, SYSLOG_FACILITY);
    if ((faclity == NULL) || (!cJSON_IsNumber(faclity)))
    {
        BAS_LOG_ERROR(("Object not found! obj=%s\n", SYSLOG_FACILITY));
        goto exit;
    }

    program = cJSON_GetObjectItem(logJson, SYSLOG_PROGRAM);
    if ((program == NULL) || (!cJSON_IsString(program)))
    {
        BAS_LOG_ERROR(("Object not found! obj=%s\n", SYSLOG_PROGRAM));
        goto exit;
    }

    message = cJSON_GetObjectItem(logJson, SYSLOG_MESSAGE);
    if ((message == NULL) || (!cJSON_IsString(message)))
    {
        BAS_LOG_ERROR(("Object not found! obj=%s\n", SYSLOG_MESSAGE));
        goto exit;
    }

    severityVal = severity->valueint;
    faclityVal = faclity->valueint;
    programName = program->valuestring;

    if (faclityVal < 0 || severityVal < 0 || 
        faclityVal >= SYSLOG_F_MAX || severityVal >= SYSLOG_L_MAX)
    {
        BAS_LOG_ERROR(("Invalid facility(%d) or severity(%d)\n", faclityVal, severityVal));
        goto exit;
    }

    /* syslog message counter accoring to faciltiy and severity */
    syslogCounter[faclityVal][severityVal]++;

    msg = message->valuestring;

    /* store syslog message to local buffer */
    BAS_Mutex_Lock(syslogDataMutex);

    if (syslogEntryArr[syslogEntryArrTail].occupied == true)
    {
        syslogEntryArrTail++;
        if (syslogEntryArrTail >= MAX_SYSLOG_ENTRY_NUMBER)
        {
            syslogEntryArrTail = 0;
        }

        if (syslogEntryArrTail == syslogEntryArrHead)
        {
            syslogEntryArrHead++;
            if (syslogEntryArrHead >= MAX_SYSLOG_ENTRY_NUMBER)
            {
                syslogEntryArrHead = 0;
            }

            syslogEntryTotalSize -= syslogEntryArr[syslogEntryArrTail].dataByteSize;
            free(syslogEntryArr[syslogEntryArrTail].dataBuf);
            memset(&syslogEntryArr[syslogEntryArrTail], 0, sizeof(syslog_entry_t));
        }
    }

    syslogEntryArr[syslogEntryArrTail].occupied = true;
    syslogEntryArr[syslogEntryArrTail].facility = faclityVal;
    syslogEntryArr[syslogEntryArrTail].severity = severityVal;
    if (programName)
    {
        strncpy(syslogEntryArr[syslogEntryArrTail].processName, programName, MAX_PROGRAM_NAME_LEN-1);
        syslogEntryArr[syslogEntryArrTail].processName[MAX_PROGRAM_NAME_LEN-1] = '\0';
    }

    bufLen = strlen(msg);
    if(NULL == (syslogEntryArr[syslogEntryArrTail].dataBuf = malloc(bufLen))){
        BAS_LOG_ERROR(("Failed malloc(%d)\n", (bufLen)));
        BAS_Mutex_Unlock(syslogDataMutex);
        goto exit;
    }

    syslogEntryArr[syslogEntryArrTail].dataByteSize = bufLen;
    memcpy(syslogEntryArr[syslogEntryArrTail].dataBuf, msg, bufLen);
    syslogEntryTotalSize += bufLen;

    BAS_Mutex_Unlock(syslogDataMutex);

exit:
    if (logJson != NULL)
    {
        cJSON_Delete(logJson);
    }
}


void bas_syslog_event_handler(BAS_Timer timer)
{
    char buffer[LOG_BUF_SIZE];

    BAS_ClientHandle client = BAS_EventLoop_GetTimerContext(timer);

    if (NULL==client) {
        BAS_LOG_ERROR(("Failed to get syslog event client \n"));
        return;
    }

    memset(buffer, 0, LOG_BUF_SIZE);        
    ssize_t bytes_received = recv(syslogServerFd, buffer, LOG_BUF_SIZE - 1, 0);        
    if (bytes_received > 0) {
        buffer[bytes_received] = '\0';
        syslog_process_log(buffer);
    } 
    else if (bytes_received < 0) { 
        BAS_LOG_ERROR(("receive no byte from syslog socket \n"));
    }

}


void syslog_csHandler_dataGet(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    char* srcLogBuf = NULL;
    char* destLogBuf = NULL;
    char* nextCpyPosition = NULL;
    BAS_ObjectHandle objReq = NULL;
    uint32_t facilityFilter = 0;
    uint32_t severityFilter = 0;
    char* processNameP = NULL;
    bool facilitySet = false;
    bool severitySet = false;
    bool processSet = false;
    int boundry = 0;
    int srcCpySize = 0;
    int i;
    unsigned int dstLen = 0;
    int offset;

    BAS_Mutex_Lock(syslogDataMutex);

    if (NULL == (srcLogBuf = malloc(syslogEntryTotalSize+1))){
        BAS_LOG_ERROR(("Failed malloc(%d)\n", (syslogEntryTotalSize+1)));
        BAS_Mutex_Unlock(syslogDataMutex);
        return;
    }

    nextCpyPosition = srcLogBuf;

    objReq = BAS_Message_GetData(req);
    if (BAS_Object_GetUint32(objReq, "facility", &facilityFilter) )
    {
        facilitySet = true;
    }

    if (BAS_Object_GetUint32(objReq, "severity", &severityFilter) )
    {
        severitySet = true;
    }

    processNameP = BAS_Object_GetString(objReq, "process");
    if (processNameP)
    {
        processSet = true;
    }

    boundry =  (syslogEntryArrTail >= syslogEntryArrHead)? syslogEntryArrTail : (MAX_SYSLOG_ENTRY_NUMBER-1);

    for(i = syslogEntryArrHead; i <= boundry; i++)
    {
        if (facilitySet && (facilityFilter != syslogEntryArr[i].facility))
            continue;

        if (severitySet && (severityFilter != syslogEntryArr[i].severity))
            continue;

        if (processSet && (syslogEntryArr[i].processName[0] != '\0'))
        {
            if (strcmp (processNameP, syslogEntryArr[i].processName) != 0)
                continue;
        }

        if ((srcCpySize + syslogEntryArr[i].dataByteSize) > syslogEntryTotalSize)
        {
            BAS_LOG_ERROR(("copy size beyond local buffer \n"));
            goto send_action ;
        }

        srcCpySize += syslogEntryArr[i].dataByteSize;
        memcpy(nextCpyPosition, syslogEntryArr[i].dataBuf, syslogEntryArr[i].dataByteSize);
        nextCpyPosition += syslogEntryArr[i].dataByteSize;
    }

    if (syslogEntryArrTail < syslogEntryArrHead)
    {
        for (i = 0; i <= syslogEntryArrTail; i++)
        {
            if (facilitySet && (facilityFilter != syslogEntryArr[i].facility))
                continue;

            if (severitySet && (severityFilter != syslogEntryArr[i].severity))
                continue;

            if (processSet && (syslogEntryArr[i].processName[0] != '\0'))
            {
                if (strcmp (processNameP, syslogEntryArr[i].processName) != 0)
                    continue;
            }

            if ((srcCpySize + syslogEntryArr[i].dataByteSize) > syslogEntryTotalSize)
            {
                goto send_action ;
            }

            srcCpySize += syslogEntryArr[i].dataByteSize;
            memcpy(nextCpyPosition, syslogEntryArr[i].dataBuf, syslogEntryArr[i].dataByteSize);
            nextCpyPosition += syslogEntryArr[i].dataByteSize;
        }
    }

send_action:

    BAS_Mutex_Unlock(syslogDataMutex);

    BAS_ObjectHandle root = BAS_Object_Create();

    srcLogBuf[srcCpySize] = '\0';
    dstLen = (((srcCpySize + 2) / 3) << 2) + 1;
    destLogBuf = malloc(sizeof(char) * dstLen);

    if (destLogBuf) {
        offset = bbase64_encode((uint8_t *)srcLogBuf, srcCpySize, destLogBuf, dstLen);
        destLogBuf[offset] = '\0';

        BAS_Object_AddString(root, "syslog_dump", destLogBuf);
        nextCpyPosition = NULL;
        free(destLogBuf);
    }

    free(srcLogBuf);

    BAS_Message_SetData(resp, root);
}

void syslog_csHandler_metricsGet(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    int i, j;

    BAS_ObjectHandle root = BAS_Object_Create();

    for (i = 0; i < SYSLOG_F_MAX; i++)
    {
        BAS_ArrayHandle arrCounter = NULL;
        arrCounter = BAS_Object_AddArray(root, syslogCounterKey[i]);

        CHECK_PTR_GOTO(arrCounter, exit);

        for (j = 0; j < SYSLOG_L_MAX; j++)
        {
            BAS_Array_AddInt32(arrCounter, syslogCounter[i][j]);
        }
    }

exit:
    BAS_Message_SetData(resp, root);
}


void bas_syslog_init(void)
{
    if (syslogDataMutex == NULL)
    {
        syslogDataMutex = BAS_Mutex_Create();
    }

    BAS_Mutex_Lock(syslogDataMutex);
    memset(syslogCounter, 0, sizeof(syslogCounter));
    memset(syslogEntryArr, 0, sizeof(syslog_entry_t) * MAX_SYSLOG_ENTRY_NUMBER);
    syslogEntryArrHead = 0;
    syslogEntryArrTail = 0;
    syslogEntryTotalSize = 0;
    BAS_Mutex_Unlock(syslogDataMutex);

    initLogServerSocket();
#if defined(SUPPORT_SYSLOGNG)
    syslogng_init();
#endif
}


void bas_syslog_uninit(void)
{
#if defined(SUPPORT_SYSLOGNG)
    syslogng_uninit();
#endif

    removeLogServerSocket();
    syslog_local_clean();
}


