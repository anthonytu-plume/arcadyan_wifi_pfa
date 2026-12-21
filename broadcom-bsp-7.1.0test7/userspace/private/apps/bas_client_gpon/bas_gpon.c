/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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

#include "bas_gpon.h"
#include "bas_omci.h"
#include "gpon_telemetry.h"
#include "gpon_ubm.h"
#include "sysutil_fs.h"
#include "genutil_crc.h"

/* define _TYPEDEFS_H_ to protect against re-definition 'bool' in bcmtypes.h */
#define _TYPEDEFS_H_
#include "gponctl_api.h"


static initData_t g_initData = {.isInited = false}; /* initData cache, to avoid reading from FLASH every time */

void gpon_csHandler_help(BAS_MessageHandle req, BAS_MessageHandle resp, void *context);
void gpon_csHandler_initData(BAS_MessageHandle req, BAS_MessageHandle resp, void *context);

gponCsMethodTable_t g_gponCsMethod[] =
{
    [CS_METHOD_UBM_HELP]       = {.method = "help",       .callback = gpon_csHandler_help},
    [CS_METHOD_UBM_GET]        = {.method = "ubmGet",     .callback = gpon_csHandler_ubmGet},
    [CS_METHOD_UBM_SET]        = {.method = "ubmSet",     .callback = gpon_csHandler_ubmSet},
    [CS_METHOD_ALLOC_ID_GET]   = {.method = "getAllocId", .callback = gpon_csHandler_getAllocId},
    [CS_METHOD_INIT_DATA]      = {.method = "initData",   .callback = gpon_csHandler_initData}
};


double precisionLimit(double x, int8_t weightLen)
{
    double weight = pow(10, weightLen);
    return (x == -HUGE_VAL) ? x : (((int64_t)(x * weight))/ weight);
}

bool gpon_isDriverLoaded(void)
{
    return gponCtl_isDriverLoaded();
}

void gpon_telemetry_handler(BAS_MessageHandle req, BAS_MessageHandle resp)
{
    BAS_ObjectHandle objReq = NULL;
    BAS_ObjectHandle root = NULL;
    char* filter = NULL;
    char* source = NULL;
    telPrivParams_t privParams = {0};
    int rc;

    objReq = BAS_Message_GetData(req);
    root = BAS_TelemetryObject_Create(req);
    filter = BAS_Message_GetFilter(req);

    /* check for help */
    if (filter && strstr( filter, "help" ))
    {
        char * helpStr = "BCA Gpon Query";
        BAS_Object_AddString( root, "help", helpStr );
        goto out;
    }

    source = BAS_Object_GetString(objReq, "source");
    if (source && (!strcmp(source, "scheduler")))
    {
        privParams.telSrc = TEL_SRC_SCHEDULER;
    }

    rc = gpon_telemetry_get_data(root, filter, &privParams);

    if ((rc != TELEMETRY_RET_SUCCESS) && (rc != TELEMETRY_RET_WARNING))
    {
        BAS_Message_SetError(resp, rc, "telemetry", "internal error");
        BAS_LOG_ERROR(("Get data failed!\n"));
    }

out:
    BAS_Message_SetVersion(resp, GPON_TELEMETRY_VERSION);
    BAS_Message_SetData(resp, root);
}

void gpon_evtProc_start(BAS_EventLoop loop)
{
    start_evtProc_trxStatus(loop);
    start_evtProc_gponStatus(loop);
    start_evtProc_gponUbm(loop);
    start_evtProc_omci(loop);
}

void gpon_evtProc_stop(BAS_EventLoop loop)
{
    stop_evtProc_trxStatus(loop);
    stop_evtProc_gponStatus(loop);
    stop_evtProc_gponUbm(loop);
    stop_evtProc_omci(loop);
}

void gpon_evtProc_update(BAS_EventLoop loop)
{
    BAS_LOG_MSG(("Update gpon evtProc\n"));
    update_evtProc_trxStatus(loop);
    update_evtProc_gponStatus(loop);
    update_evtProc_gponUbm(loop);
    update_evtProc_omci(loop);
}

/*
 * Custom service: get help info, e.g.
 * bas-s> request gpon help
 */
void gpon_csHandler_help(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    // MetadataHandle is the actual data that goes up to portal
    BAS_ObjectHandle root = BAS_Object_Create();
    BAS_Object_AddString(root, "Methods", "Descripton");
    BAS_Object_AddString(root, "help", "Get help info");
    BAS_Object_AddString(root, "getAllocId", "Get allocIds list. Get data allocIds by default. If get all, please with includeAll=1");
    BAS_Object_AddString(root, "ubmGet", "Get ubm configuration");
    BAS_Object_AddString(root, "ubmSet", "Set ubm configuration. Params example: enable=1 t2Ms=1000 t3Ms=10 recordSec=2 allocId=[{\"allocId\":1024,\"slaMinMbps\":10,\"slaMaxMbps\":100},{\"allocId\":1025,\"slaMinMbps\":10,\"slaMaxMbps\":100}]. A subset of params is supported");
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

    if (!sysUtil_isFilePresent(GPON_INIT_DATA_FILE))
    {
        BAS_LOG_ERROR(("File not present: %s\n", GPON_INIT_DATA_FILE));
        return NULL;
    }

    if (sysUtil_readFileToDynamicBuf(GPON_INIT_DATA_FILE, (UINT8 **) &buff, &buffLen) != BCMRET_SUCCESS)
    {
        BAS_LOG_ERROR(("Failed to read file: %s\n", GPON_INIT_DATA_FILE));
        return NULL;
    }

    if (buffLen < CRC_CODE_LEN)
    {
        BAS_LOG_ERROR(("Invalid file: %s\n", GPON_INIT_DATA_FILE));
        goto exit;
    }

    /* crc check */
    crcOld = *((UINT32 *)&buff[buffLen - CRC_CODE_LEN]);
    crcNew = genUtl_getCrc32((UINT8 *)buff, buffLen - CRC_CODE_LEN, CRC_INITIAL_VALUE);
    if (crcOld != crcNew)
    {
        BAS_LOG_ERROR(("Crc check failed! file: %s, crcOld=%x, crcNew=%x\n", GPON_INIT_DATA_FILE, crcOld, crcNew));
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

    if (sysUtil_writeBufferToFile(GPON_INIT_DATA_FILE, (UINT8 *)buff, buffLen) != BCMRET_SUCCESS)
    {
        BAS_LOG_ERROR(("Failed to write buff to file: %s\n", GPON_INIT_DATA_FILE));
        ret = -1;
        goto exit;
    }

    /* append crc code */
    if (sysUtil_appendBufferToFile(GPON_INIT_DATA_FILE, (UINT8 *)&crc, CRC_CODE_LEN) != BCMRET_SUCCESS)
    {
        BAS_LOG_ERROR(("Failed to write crc to file: %s\n", GPON_INIT_DATA_FILE));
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
    BCM_Ploam_StateInfo stateInfo;
    TrxStatus_t trxStatus;

    if ((gponCtl_getControlStates(&stateInfo) != 0) ||
        (stateInfo.operState != BCM_PLOAM_OSTATE_OPERATION_O5))
    {
        BAS_LOG_ERROR(("GPON stack not in operation state!\n"));
        return -1;
    }

    if (gpon_get_transceiver_status(&trxStatus) != 0)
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

    cJSON_AddNumberToObject(jsonObj, "version", GPON_INIT_DATA_VERSION);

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

int gpon_get_initData(initData_t *initData)
{
    cJSON *jsonObj = NULL;
    cJSON* optTrx_rxPwr = NULL;
    int ret = 0;

    if (g_initData.isInited)
    {
        goto done;
    }

    /* if no any initData, create a default one */
    if (!sysUtil_isFilePresent(GPON_INIT_DATA_FILE))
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

/* Append initData into rawData of the gponOnuMacErrors event.
** this workaround is just for BAS-P request, expects BAS-P to query them by itself in the future.
*/
void appendInitData(BAS_ObjectHandle rawData)
{
#define EVENT_INIT_DATA_RXPOWER         "initDataRxPowerdBm"

    initData_t initData;

    if (gpon_get_initData(&initData) != 0)
    {
        BAS_LOG_ERROR(("Get initData failed!\n"));
        return;
    }

    BAS_Object_AddDouble(rawData, EVENT_INIT_DATA_RXPOWER, initData.optTrx_rxPwr);
}

/*
 * Custom service: add/del initData, e.g.
 * bas-s> request gpon initData act=add item1=["optTrxRxPower","foo"] item2=["key1":val1,"key2":val2]
 * act=add|del|delAll
 */
void gpon_csHandler_initData(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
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

        if (sysUtil_isFilePresent(GPON_INIT_DATA_FILE))
        {
            jsonObj = read_initDataFile();
        }
        else if (!strcmp(act, "add"))
        {
            jsonObj = cJSON_CreateObject();
            if (jsonObj != NULL)
            {
                cJSON_AddNumberToObject(jsonObj, "version", GPON_INIT_DATA_VERSION);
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
        ret = unlink(GPON_INIT_DATA_FILE);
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
