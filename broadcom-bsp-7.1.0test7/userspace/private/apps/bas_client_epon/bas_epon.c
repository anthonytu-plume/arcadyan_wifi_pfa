/*****************************************************************************
 *
 *  Copyright (c) 2025  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2025:proprietary:standard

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

#include <math.h>

#include "bas_epon.h"
#include "epon_telemetry.h"
#include "sysutil_fs.h"
#include "genutil_crc.h"
#include "eponctl_api.h"

extern BAS_ClientHandle eponClient;

static BAS_ScheduleHandle eponStatsSchedule = NULL;
static initData_t g_initData = {.isInited = false}; /* initData cache, to avoid reading from FLASH every time */

void epon_csHandler_help(BAS_MessageHandle req, BAS_MessageHandle resp, void *context);
void epon_csHandler_initData(BAS_MessageHandle req, BAS_MessageHandle resp, void *context);

eponCsMethodTable_t g_eponCsMethod[] =
{
    [CS_METHOD_INIT_DATA]      = {.method = "initData",   .callback = epon_csHandler_initData}
};


double precisionLimit(double x, int8_t weightLen)
{
    double weight = pow(10, weightLen);
    return (x == -HUGE_VAL) ? x : (((int64_t)(x * weight))/ weight);
}


void epon_schedule_start(void)
{
    BAS_ObjectHandle objEponStatsCfg = NULL;
    BAS_ObjectHandle objConfig = NULL;
    BAS_ObjectHandle eponStats = NULL;
    char *statsSchedule = NULL;

    if (eponStatsSchedule != NULL)
        return;

    objEponStatsCfg = BAS_Client_GetConfiguration(eponClient, "services:epon");
    if (objEponStatsCfg == NULL)
    {
        BAS_LOG_TRACE(("Unable to retrieve epon stats services configuration\n"));
        return;
    }

    statsSchedule = BAS_Object_GetString(objEponStatsCfg, "statsSchedule");

    if (!statsSchedule)
    {
        BAS_LOG_ERROR(("Get statsSchedule failed!\n"));
        goto exit;
    }

    objConfig = BAS_Object_Create();
    eponStats = BAS_Object_AddObject(objConfig, EPON_STATS_NAME);
    BAS_Object_AddString(eponStats, "include", "");
    BAS_Object_AddString(eponStats, "exclude", "");
    BAS_Object_AddString(eponStats, "schedule", statsSchedule);

    eponStatsSchedule = BAS_Telemetry_AddSchedule(eponClient, objConfig);
    BAS_Object_Destroy(objConfig);

exit:
    BAS_Object_Destroy(objEponStatsCfg);
}


void epon_schedule_stop(void)
{
    if (eponStatsSchedule == NULL)
        return;

    BAS_Telemetry_RemoveSchedule(eponClient, eponStatsSchedule);
    eponStatsSchedule = NULL;
}


void epon_schedule_update(void)
{
    epon_schedule_stop();
    epon_schedule_start();
}


void epon_status_handler(BAS_MessageHandle req, BAS_MessageHandle resp)
{
    BAS_ObjectHandle root = NULL;
    char* filter = NULL;
    int rc;

    root = BAS_TelemetryObject_Create(req);
    filter = BAS_Message_GetFilter(req);

    /* check for help */
    if (filter && strstr( filter, "help" ))
    {
        char * helpStr = "BCA Epon Status Query";
        BAS_Object_AddString( root, "help", helpStr );
        goto out;
    }


    rc = epon_status_telemetry_get_data(root);

    if ((rc != TELEMETRY_RET_SUCCESS) && (rc != TELEMETRY_RET_WARNING))
    {
        BAS_Message_SetError(resp, rc, "telemetry", "internal error");
        BAS_LOG_ERROR(("Get data failed!\n"));
    }

out:
    BAS_Message_SetVersion(resp, EPON_TELEMETRY_VERSION);
    BAS_Message_SetData(resp, root);
}


void epon_stats_handler(BAS_MessageHandle req, BAS_MessageHandle resp)
{
    BAS_ObjectHandle root = NULL;
    char* filter = NULL;
    int rc;

    root = BAS_TelemetryObject_Create(req);
    filter = BAS_Message_GetFilter(req);

    /* check for help */
    if (filter && strstr( filter, "help" ))
    {
        char * helpStr = "BCA Epon Stats Query";
        BAS_Object_AddString( root, "help", helpStr );
        goto out;
    }

    rc = epon_stats_telemetry_get_data(root);

    if ((rc != TELEMETRY_RET_SUCCESS) && (rc != TELEMETRY_RET_WARNING))
    {
        BAS_Message_SetError(resp, rc, "telemetry", "internal error");
        BAS_LOG_ERROR(("Get data failed!\n"));
    }

out:
    BAS_Message_SetVersion(resp, EPON_TELEMETRY_VERSION);
    BAS_Message_SetData(resp, root);
}


void epon_evtProc_start(BAS_EventLoop loop)
{
    start_evtProc_trxStatus(loop);
    start_evtProc_eponStatus(loop);
}

void epon_evtProc_stop(BAS_EventLoop loop)
{
    stop_evtProc_trxStatus(loop);
    stop_evtProc_eponStatus(loop);
}

void epon_evtProc_update(BAS_EventLoop loop)
{
    BAS_LOG_MSG(("Update epon evtProc\n"));
    update_evtProc_trxStatus(loop);
    update_evtProc_eponStatus(loop);
}

/*
 * Custom service: get help info, e.g.
 * bas-s> request epon help
 */
void epon_csHandler_help(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    // MetadataHandle is the actual data that goes up to portal
    BAS_ObjectHandle root = BAS_Object_Create();
    BAS_Object_AddString(root, "Methods", "Descripton");
    BAS_Object_AddString(root, "help", "Get help info");
    BAS_Object_AddString(root, "initData", "Add/Del initData. Params example: act=add item1=[\"optTrxRxPower\",\"foo\"]. act=add|del|delAll");

    // passes ownership to caller so no need to close
    BAS_Message_SetData(resp, root);
}

static cJSON* read_initDataFile(void)
{
    char *buff = NULL;
    UINT32 buffLen = 0;
    UINT32 crcOld, crcNew;
    cJSON *jsonObj = NULL;

    if (!sysUtil_isFilePresent(EPON_INIT_DATA_FILE))
    {
        BAS_LOG_ERROR(("File not present: %s\n", EPON_INIT_DATA_FILE));
        return NULL;
    }

    if (sysUtil_readFileToDynamicBuf(EPON_INIT_DATA_FILE, (UINT8 **) &buff, &buffLen) != BCMRET_SUCCESS)
    {
        BAS_LOG_ERROR(("Failed to read file: %s\n", EPON_INIT_DATA_FILE));
        return NULL;
    }

    if (buffLen < CRC_CODE_LEN)
    {
        BAS_LOG_ERROR(("Invalid file: %s\n", EPON_INIT_DATA_FILE));
        goto exit;
    }

    /* crc check */
    crcOld = *((UINT32 *)&buff[buffLen - CRC_CODE_LEN]);
    crcNew = genUtl_getCrc32((UINT8 *)buff, buffLen - CRC_CODE_LEN, CRC_INITIAL_VALUE);
    if (crcOld != crcNew)
    {
        BAS_LOG_ERROR(("Crc check failed! file: %s, crcOld=%x, crcNew=%x\n", EPON_INIT_DATA_FILE, crcOld, crcNew));
        goto exit;
    }

    memset(&buff[buffLen - CRC_CODE_LEN], 0, CRC_CODE_LEN);
    jsonObj = cJSON_Parse(buff);
    if (jsonObj == NULL)
    {
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL)
        {
            BAS_LOG_ERROR(("cJSON_Parse failed! %s\n", error_ptr));
        }
        goto exit;
    }

exit:
    if (buff != NULL)
    {
        free(buff);
        buff = NULL;
    }

    return jsonObj;
}

static int save_initDataFile(cJSON *jsonObj)
{
    char *buff = NULL;
    UINT32 buffLen;
    UINT32 crc;
    int ret = 0;

    buff = cJSON_Print(jsonObj);
    if (buff == NULL)
    {
        BAS_LOG_ERROR(("Failed to cJSON_Print!\n"));
        return -1;
    }

    buffLen = strlen(buff) + 1; /* + 1 for '\0' */
    crc = genUtl_getCrc32((UINT8 *)buff, buffLen, CRC_INITIAL_VALUE);

    if (sysUtil_writeBufferToFile(EPON_INIT_DATA_FILE, (UINT8 *)buff, buffLen) != BCMRET_SUCCESS)
    {
        BAS_LOG_ERROR(("Failed to write buff to file: %s\n", EPON_INIT_DATA_FILE));
        ret = -1;
        goto exit;
    }

    /* append crc code */
    if (sysUtil_appendBufferToFile(EPON_INIT_DATA_FILE, (UINT8 *)&crc, CRC_CODE_LEN) != BCMRET_SUCCESS)
    {
        BAS_LOG_ERROR(("Failed to write crc to file: %s\n", EPON_INIT_DATA_FILE));
        ret = -1;
        goto exit;
    }

exit:
    if (buff != NULL)
    {
        cJSON_free(buff);
        buff = NULL;
    }

    return ret;
}

static int add_initData_optTrxRxPower(cJSON *jsonObj)
{
    BasTrxStatus_t trxStatus;

    if (bas_epon_get_transceiver_status(&trxStatus) != 0)
    {
        BAS_LOG_ERROR(("Failed to get transceiver status!\n"));
        return -1;
    }

    if (cJSON_HasObjectItem(jsonObj, INIT_DATA_OPTTRX_RXPOWER) == 1)
    {
        cJSON_DeleteItemFromObject(jsonObj, INIT_DATA_OPTTRX_RXPOWER);
    }

    cJSON_AddNumberToObject(jsonObj, INIT_DATA_OPTTRX_RXPOWER, trxStatus.rxPwr);

    return 0;
}

static int del_initData_optTrxRxPower(cJSON *jsonObj)
{
    cJSON_DeleteItemFromObject(jsonObj, INIT_DATA_OPTTRX_RXPOWER);

    return 0;
}

static int create_default_initData(void)
{
    cJSON *jsonObj = NULL;
    int ret = 0;

    jsonObj = cJSON_CreateObject();
    if (jsonObj == NULL)
    {
        BAS_LOG_ERROR(("Failed to create jsonObj!\n"));
        return -1;
    }

    cJSON_AddNumberToObject(jsonObj, "version", EPON_INIT_DATA_VERSION);

    ret = add_initData_optTrxRxPower(jsonObj);
    ret = ret ? ret : save_initDataFile(jsonObj);
    if (ret != 0)
    {
        BAS_LOG_ERROR(("Failed to create default initData!\n"));
        goto exit;
    }

    sync(); /* flush file to media */

    BAS_LOG_MSG(("Create default initData SUCC!\n"));

exit:
    if (jsonObj != NULL)
    {
        cJSON_Delete(jsonObj);
    }

    return ret;
}


int epon_get_initData(initData_t *initData)
{
    cJSON *jsonObj = NULL;
    cJSON* optTrx_rxPwr = NULL;
    int ret = 0;

    if (g_initData.isInited)
    {
        goto done;
    }

    /* if no any initData, create a default one */
    if (!sysUtil_isFilePresent(EPON_INIT_DATA_FILE))
    {
        if (create_default_initData() != 0)
        {
            return -1;
        }
    }

    /* initData cache not initialized, go ahead to read from FLASH */
    BAS_LOG_MSG(("Read initData from FLASH\n"));

    jsonObj = read_initDataFile();
    if (jsonObj == NULL)
    {
        BAS_LOG_ERROR(("Failed to read initDataFile!\n"));
        return -1;
    }

    optTrx_rxPwr = cJSON_GetObjectItemCaseSensitive(jsonObj, INIT_DATA_OPTTRX_RXPOWER);
    if ((optTrx_rxPwr == NULL) || (!cJSON_IsNumber(optTrx_rxPwr)))
    {
        BAS_LOG_ERROR(("Object not found! obj=%s\n", INIT_DATA_OPTTRX_RXPOWER));
        ret = -1;
        goto exit;
    }

    g_initData.optTrx_rxPwr = optTrx_rxPwr->valuedouble;
    g_initData.isInited = true;

exit:
    if (jsonObj != NULL)
    {
        cJSON_Delete(jsonObj);
    }

done:
    if (ret == 0)
    {
        memcpy(initData, &g_initData, sizeof(initData_t));
    }

    return ret;
}


/* Append initData into rawData of the eponOnuMacErrors event.
** this workaround is just for BAS-P request, expects BAS-P to query them by itself in the future.
*/
void appendInitData(BAS_ObjectHandle rawData)
{
#define EVENT_INIT_DATA_RXPOWER         "initTrxRxPowerdBm"

    initData_t     initData;
    char           dnSpeed[4];
    EponCfgParam   eponCfgValue;
    FecPara        fec_config;
    char           dnFecMode[4];

    /* append init rx power data */
    if (epon_get_initData(&initData) != 0)
    {
        BAS_LOG_ERROR(("Get initData failed!\n"));
        return;
    }

    BAS_Object_AddDouble(rawData, EVENT_INIT_DATA_RXPOWER, initData.optTrx_rxPwr);

    /* append downstream rate data */
    memset(&eponCfgValue, 0, sizeof(eponCfgValue));
    eponCfgValue.index = EponCfgItemPortDnRate;
    if (eponStack_CtlCfgEponCfg(EponGetOpe, &eponCfgValue) != 0)
    {
        BAS_LOG_ERROR(("Get epon dn rate cfg failed!"));
        return;
    }

    memset(&dnSpeed, 0, sizeof(dnSpeed));
    if (eponCfgValue.eponparm.dnRate == LaserRate10G)
    {
        snprintf(dnSpeed, sizeof(dnSpeed), "%s", "10G");
    }
    else
    {
        snprintf(dnSpeed, sizeof(dnSpeed), "%s", "01G");
    }

    BAS_Object_AddString(rawData, "dnSpeed", dnSpeed);

    /* append downstream fec mode data */
    memset(&fec_config, 0, sizeof(fec_config));
    fec_config.link = 0; // use base link always for fec mode check

    if(eponStack_CtlCfgFec(EponGetOpe, &fec_config) != 0)
    {
        BAS_LOG_ERROR(("Get epon fec cfg failed!"));
        return;
    }

    if (fec_config.rx != 0)
    {
        snprintf(dnFecMode, sizeof(dnFecMode), "%s", "on");
    }
    else
    {
        snprintf(dnFecMode, sizeof(dnFecMode), "%s", "off");
    }

    BAS_Object_AddString(rawData, "dnFecMode", dnFecMode);
}

/*
 * Custom service: add/del initData, e.g.
 * bas-s> request epon initData act=add item1=["optTrxRxPower","foo"] item2=["key1":val1,"key2":val2]
 * act=add|del|delAll
 */
void epon_csHandler_initData(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    BAS_ObjectHandle root = NULL;
    BAS_ObjectHandle objReq = NULL;
    BAS_ArrayHandle arrItem1 = NULL;
    int numItem1 = 0;
    cJSON *jsonObj = NULL;
    char* act = NULL;
    int i, ret = 0;

    objReq = BAS_Message_GetData(req);

    act = BAS_Object_GetString(objReq, "act");
    if (act == NULL)
    {
        BAS_LOG_ERROR(("Missing act!\n"));
        ret = -1;
        goto exit;
    }

    BAS_LOG_MSG(("initData: act=%s\n", act));
    if ((!strcmp(act, "add")) || (!strcmp(act, "del")))
    {
        arrItem1 = BAS_Object_GetArray(objReq, "item1");
        if (arrItem1 == NULL)
        {
            BAS_LOG_ERROR(("Failed to get item1!\n"));
            ret = -1;
            goto exit;
        }

        if (!BAS_Array_GetSize(arrItem1, &numItem1) || (numItem1 == 0))
        {
            BAS_LOG_ERROR(("Failed to get numItem1!\n"));
            ret = -1;
            goto exit;
        }

        if (sysUtil_isFilePresent(EPON_INIT_DATA_FILE))
        {
            jsonObj = read_initDataFile();
        }
        else if (!strcmp(act, "add"))
        {
            jsonObj = cJSON_CreateObject();
            if (jsonObj != NULL)
            {
                cJSON_AddNumberToObject(jsonObj, "version", EPON_INIT_DATA_VERSION);
            }
        }

        if (jsonObj == NULL)
        {
            BAS_LOG_ERROR(("Failed to create jsonObj!\n"));
            ret = -1;
            goto exit;
        }

        for (i = 0; i < numItem1; i++)
        {
            char item1[BUFFER_LEN_64];

            memset(item1, 0, sizeof(item1));
            if (!BAS_Array_GetString(arrItem1, i, item1, sizeof(item1)))
            {
                BAS_LOG_ERROR(("Failed to get item1[%d]!\n", i));
                ret = -1;
                goto exit;
            }

            BAS_LOG_MSG(("initData: item1[%d]=%s\n", i, item1));

            if (!strcmp(item1, "optTrxRxPower"))
            {
                if (!strcmp(act, "add"))
                {
                    ret = add_initData_optTrxRxPower(jsonObj);
                }
                else
                {
                    ret = del_initData_optTrxRxPower(jsonObj);
                }

                if (ret != 0)
                {
                    BAS_LOG_ERROR(("Failed to %s item1[%d]=%s\n", act, i, item1));
                    goto exit;
                }
            }
            else
            {
                BAS_LOG_WARNING(("Unsupported! item1[%d]=%s\n", i, item1));
            }
        }

        ret = save_initDataFile(jsonObj);
        if (ret != 0)
        {
            BAS_LOG_ERROR(("Failed to save initDataFile\n"));
            goto exit;
        }

        /*TODO: handle item2 if needed */

    }
    else if (!strcmp(act, "delAll"))
    {
        ret = unlink(EPON_INIT_DATA_FILE);
    }
    else
    {
        BAS_LOG_ERROR(("Unsupported act=%s!\n", act));
        ret = -1;
        goto exit;
    }

    if (ret == 0)
    {
       sync(); /* flush file to media */
       g_initData.isInited = false; /* to trigger refreshing g_initData cache from FLASH in next read */
    }

exit:
    if (jsonObj != NULL)
    {
        cJSON_Delete(jsonObj);
    }

    if (arrItem1 != NULL)
    {
        BAS_Array_Destroy(arrItem1);
    }

    // MetadataHandle is the actual data that goes up to portal
    root = BAS_Object_Create();
    BAS_Object_AddString(root, "ret", (ret == 0) ? "SUCC" : "FAIL");

    // passes ownership to caller so no need to close
    BAS_Message_SetData(resp, root);
}
