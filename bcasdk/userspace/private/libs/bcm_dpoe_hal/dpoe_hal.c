/***********************************************************************
 *
 *
<:copyright-BRCM:2021:proprietary:standard

   Copyright (c) 2021 Broadcom 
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

/*!\file dpoe_hal.c
 * \brief Implementation of the DPOE HAL.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "bcm_ulog.h"
#include "bcm_retcodes.h"
#include "dpoe_hal.h"
#include "bcm_generic_hal.h" 
#include "bcm_generic_epon_hal.h"
#include "cms_eid.h"  // for EID_EPON_MD
#include "cms_msg_pubsub.h"
#include "cms_util.h"
#include "cms_mgm.h"
#include "bridgeutil.h"

/*#include <linux/if.h>*/
/* if.h has conflict with types.h, manually define IFF_UP/RUNNING/IFF_DORMANT */
#define PON_IFF_UP          0x1             /* interface is up              */
#define PON_IFF_RUNNING     0x40            /* interface RFC2863 OPER_UP    */
#define PON_IFF_DORMANT     0x20000         /* driver signals dormant       */

#define MAX_NUM_UNI_PORTS       8
#define MAX_MAC_ENTRIES_NUM     1024

#define DpoeBridgeName                  "eponbr"  //RDKB only has DPOE HGU mode
#define MAX_DPOE_DATA_ENTRY             32       //RDKB defined it as 32

typedef enum
{
    EntryTypeDynamic,
    EntryTypeStatic
} EntryType;

static dpoe_mac_address_t macTable[MAX_MAC_ENTRIES_NUM];


static INT getInterfaceName(USHORT num, char *ifName)
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_S1Interfaces.NameList"};
    UINT32 numFullpaths = sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    int i = 0;
    BcmRet ret = BCMRET_SUCCESS;
    
    char nameList[1024] = {0};
    int ifIndex = 1;
    char *namePtr[MAX_NUM_UNI_PORTS + 1];
    char *buff = NULL;
    char *saveptr = NULL;
    
    bcmuLog_debug("%s", __FUNCTION__);

    if (num > MAX_NUM_UNI_PORTS)
    {
        return RETURN_ERR;
    }
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }
    
    bcmuLog_debug("%d params found\n", numParamInfos);
    for (i = 0; i < numParamInfos; i++)
    {
        bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[i].fullpath, paramInfoArray[i].type, paramInfoArray[i].value);
    }
    
    memcpy(nameList, paramInfoArray[0].value, sizeof(nameList));
    
    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);

    if (!strlen(nameList))
    {
        bcmuLog_error("no nameList got\n");
        return RETURN_ERR;
    }
    
    buff = nameList;
    while((namePtr[ifIndex] = strtok_r(buff,"-", &saveptr)) != NULL)
    {
        ifIndex++;
        buff = NULL;
    }

    if ((ifIndex >= num) && (namePtr[num] != NULL))
    {
        sprintf(ifName,"%s", namePtr[num]);
    }
    else 
    {
        return RETURN_ERR;
    }
    
    return RETURN_OK;
}


static INT getMacTablebyType(EntryType tableType, dpoe_link_mac_address_t linkDynamicMacTable[], USHORT num)
{
    UINT32 fdbCnt = 0;
    int  macCnt = 0;
    char ifName[IFNAMSIZ]={0};
    int  port_no = 0;
    UINT32  index;
    struct __fdb_entry *fdb = NULL;

    bcmuLog_debug("Enter");        

    if (num < 1) 
    {
        bcmuLog_error("interface num error\n");
        return RETURN_ERR;
    }
    
    if (getInterfaceName(num, ifName) != RETURN_OK)
    {  
        bcmuLog_debug("no this S1 interface num:%d\n",num);
        return RETURN_OK;
    }

    bcmuLog_notice("bridge:%s, fdbCnt=%d, interface:%s", DpoeBridgeName, fdbCnt, ifName);

    port_no = br_util_get_port_number(ifName);
    if (port_no < 0)
    {
        bcmuLog_debug("%s may be not in the bridge\n", ifName);
        return RETURN_OK;
    }
    
    fdb = (struct __fdb_entry *)calloc(MAX_MAC_ENTRIES_NUM, sizeof(struct __fdb_entry));
    if (!fdb)
    {
        bcmuLog_error("calloc fdb error\n");
        return RETURN_ERR;
    }
    
    memset(fdb, 0, MAX_MAC_ENTRIES_NUM * sizeof(struct __fdb_entry));
    fdbCnt = br_util_read_fdb(DpoeBridgeName, fdb, 0, MAX_MAC_ENTRIES_NUM);
    if (fdbCnt == 0) //no fdb
    {
        free(fdb);
        return RETURN_OK;
    }

    macCnt = 0;
    memset(macTable, 0, MAX_MAC_ENTRIES_NUM*sizeof(dpoe_mac_address_t));
    
    if (tableType == EntryTypeDynamic)
    {
        for (index = 0; index < fdbCnt; index++ )
        {
            if ((fdb[index].port_no == port_no) &&
                (fdb[index].is_local == 0) &&
                (fdb[index].ageing_timer_value != 0))
            {
                 
                memcpy(macTable[macCnt].macAddress, 
                    fdb[index].mac_addr, sizeof(dpoe_mac_address_t));

                bcmuLog_debug("%s tableType[%d]"
                "MAC[%d]=%02x:%02x:%02x:%02x:%02x:%02x ",
                ifName, tableType, macCnt,
                macTable[macCnt].macAddress[0],
                macTable[macCnt].macAddress[1],
                macTable[macCnt].macAddress[2],
                macTable[macCnt].macAddress[3],
                macTable[macCnt].macAddress[4],
                macTable[macCnt].macAddress[5]);

                macCnt ++;
            }
        }
    }
    else if(tableType == EntryTypeStatic)
    {
        for (index = 0; index < fdbCnt; index++ )
        {
            if ((fdb[index].port_no == port_no) &&
                     (fdb[index].is_local == 0) &&
                     (fdb[index].ageing_timer_value == 0))
            {
                memcpy(macTable[macCnt].macAddress,
                    fdb[index].mac_addr,sizeof(dpoe_mac_address_t));

                bcmuLog_debug("%s tableType[%d]"
                "MAC[%d]=%02x:%02x:%02x:%02x:%02x:%02x ",
                ifName, tableType, macCnt,
                macTable[macCnt].macAddress[0],
                macTable[macCnt].macAddress[1],
                macTable[macCnt].macAddress[2],
                macTable[macCnt].macAddress[3],
                macTable[macCnt].macAddress[4],
                macTable[macCnt].macAddress[5]);

                macCnt ++;
            }
        }
    }
    else 
    {
        bcmuLog_error("Wrong mac table type.");
        free(fdb);
        return RETURN_ERR;
    }

    if (macCnt > MAX_DPOE_DATA_ENTRY)
    {
        macCnt = MAX_DPOE_DATA_ENTRY;  // the max vaule is 32 in rdkb           
    }
    
    linkDynamicMacTable->numEntries  = macCnt;

    linkDynamicMacTable->pMacAddress = (dpoe_mac_address_t *)malloc(macCnt*(sizeof (dpoe_mac_address_t)));
    memcpy(linkDynamicMacTable->pMacAddress, macTable, macCnt*(sizeof (dpoe_mac_address_t)));

    bcmuLog_debug("%s tableType[%d] macCnt=%d\n", ifName, tableType, macCnt);
    
    free(fdb);
    return RETURN_OK;
}

/* Function: dpoe_getFirmwareInfo */
/**
* @param dpoe_firmware_info_t *pFirmwareInfo - Info of Firmware, to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_getFirmwareInfo(dpoe_firmware_info_t *pFirmwareInfo)
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_FirmwareInfo"};
    UINT32 numFullpaths = sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    int i = 0;
    BcmRet ret;
    
    bcmuLog_debug("%s", __FUNCTION__);
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }
    
    bcmuLog_debug("%d params found\n", numParamInfos);
    for (i = 0; i < numParamInfos; i++)
    {
        bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[i].fullpath, paramInfoArray[i].type, paramInfoArray[i].value);
    }
    
    pFirmwareInfo->info_bootVersion = 0;
    pFirmwareInfo->info_bootCrc32 = 1;
    pFirmwareInfo->info_appVersion = 2;
    pFirmwareInfo->info_appCrc32 = 3;

    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
    
    return RETURN_OK;
}

/* Function: dpoe_getOnuId */
/**
* @param dpoe_mac_address_t *pOnuId - Info of OnuId, to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_getOnuId(dpoe_mac_address_t *pOnuId)
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_OnuId"};
    UINT32 numFullpaths = sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    int i = 0;
    BcmRet ret = BCMRET_SUCCESS;
    
    bcmuLog_debug("%s", __FUNCTION__);
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }
    
    bcmuLog_debug("%d params found\n", numParamInfos);
    for (i = 0; i < numParamInfos; i++)
    {
        bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[i].fullpath, paramInfoArray[i].type, paramInfoArray[i].value);
    }
    
    cmsUtl_macStrToNum(paramInfoArray[0].value, (UINT8*)pOnuId);
    bcmuLog_debug("\n");
    
    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
    
    return RETURN_OK;
}

/* Function: dpoe_getEponChipInfo */
/**
** @param dpoe_epon_chip_info_t *pEponChipInfo - Info of epon chip, to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_getEponChipInfo(dpoe_epon_chip_info_t *pEponChipInfo)
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_ChipInfo"};
    UINT32 numFullpaths = sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    int i = 0;
    BcmRet ret = BCMRET_SUCCESS;
    
    bcmuLog_debug("%s", __FUNCTION__);
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }
    
    bcmuLog_debug("%d params found\n", numParamInfos);
    for (i = 0; i < numParamInfos; i++)
    {
        bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[i].fullpath, paramInfoArray[i].type, paramInfoArray[i].value);
    }
    
    if (numParamInfos == 3)
    {
        pEponChipInfo->info_JedecId = atoi(paramInfoArray[0].value);
        pEponChipInfo->info_ChipModel = atoi(paramInfoArray[1].value);
        pEponChipInfo->info_ChipVersion = atoi(paramInfoArray[2].value);
        bcmuLog_debug("JedecId: 0x%x ChipModel: 0x%x ChipVersion: 0x%x\n",pEponChipInfo->info_JedecId, pEponChipInfo->info_ChipModel, pEponChipInfo->info_ChipVersion);
    }else
        ret = BCMRET_UNKNOWN_ERROR;
        

    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
    
    return RETURN_OK;
}

/* Function: dpoe_getManufacturerInfo */
/**
* @param dpoe_manufacturer_t *pManufacturerInfo - Info of manufacturer, to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_getManufacturerInfo(dpoe_manufacturer_t *pManufacturerInfo)
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_ManufacturerInfo"};
    UINT32 numFullpaths = sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    dpoe_manufacturer_date_t *date = &pManufacturerInfo->manufacturer_Date;
    int i = 0;
    BcmRet ret = BCMRET_SUCCESS;
    
    bcmuLog_debug("%s", __FUNCTION__);
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }
    
    bcmuLog_debug("%d params found\n", numParamInfos);
    for (i = 0; i < numParamInfos; i++)
    {
        bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[i].fullpath, paramInfoArray[i].type, paramInfoArray[i].value);
    }
    
    cmsUtl_strcpy((char *)pManufacturerInfo->manufacturer_Info, paramInfoArray[0].value);
    cmsUtl_strcpy((char *)pManufacturerInfo->manufacturer_OrganizationName, paramInfoArray[1].value);
    date->manufacturer_DateYear = atoi(paramInfoArray[2].value);
    date->manufacturer_DateMonth = atoi(paramInfoArray[3].value);
    date->manufacturer_DateDay = atoi(paramInfoArray[4].value);
    
    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
    
    return RETURN_OK;
}

/* Function: dpoe_getMaxLogicalLinks */
/**
* @param dpoe_onu_max_logical_links_t *pMaxLogicalLinks - Info of logical links, to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
USHORT dpoe_getMaxLogicalLinks(dpoe_onu_max_logical_links_t *pMaxLogicalLinks)
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_MaxLogicalLinks"};
    UINT32 numFullpaths = sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    int i = 0;
    BcmRet ret = BCMRET_SUCCESS;
    
    bcmuLog_debug("%s", __FUNCTION__);
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }
    
    bcmuLog_debug("%d params found\n", numParamInfos);
    for (i = 0; i < numParamInfos; i++)
    {
        bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[i].fullpath, paramInfoArray[i].type, paramInfoArray[i].value);
    }
    
    pMaxLogicalLinks->links_bidirectional = atoi(paramInfoArray[0].value);
    pMaxLogicalLinks->links_downstreamonly = atoi(paramInfoArray[1].value);
    
    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
    
    return RETURN_OK;
}

/* Function: dpoe_getNumberOfNetworkPorts */
/**
* @param ULONG *pNumPorts - Number of ports (TU interfaces), to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_getNumberOfNetworkPorts(ULONG *pNumPorts)
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_NetworkPorts"};
    UINT32 numFullpaths = sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    int i = 0;
    BcmRet ret = BCMRET_SUCCESS;
    
    bcmuLog_debug("%s", __FUNCTION__);
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }
    
    bcmuLog_debug("%d params found\n", numParamInfos);
    for (i = 0; i < numParamInfos; i++)
    {
        bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[i].fullpath, paramInfoArray[i].type, paramInfoArray[i].value);
    }
    
    *pNumPorts = atoi(paramInfoArray[0].value);
    
    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
    
    return RETURN_OK;
}

/* Function: dpoe_getNumberOfS1Interfaces */
/**
* @param ULONG *pNumS1Interfaces - Number of S1 interfaces, to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_getNumberOfS1Interfaces(ULONG *pNumS1Interfaces)
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_S1Interfaces.Total"};
    UINT32 numFullpaths = sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    int i = 0;
    BcmRet ret = BCMRET_SUCCESS;
    
    bcmuLog_debug("%s", __FUNCTION__);
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }
    
    bcmuLog_debug("%d params found\n", numParamInfos);
    for (i = 0; i < numParamInfos; i++)
    {
        bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[i].fullpath, paramInfoArray[i].type, paramInfoArray[i].value);
    }
    
    *pNumS1Interfaces = atoi(paramInfoArray[0].value);
    
    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
    
    return RETURN_OK;
}

/* Function: dpoe_getOnuPacketBufferCapabilities */
/**
* @param dpoe_onu_packet_buffer_capabilities_t *pCapabilities - info of packet buffer capabilities
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_getOnuPacketBufferCapabilities(dpoe_onu_packet_buffer_capabilities_t *pCapabilities)
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_OnuPacketBufferCapabilities"};
    UINT32 numFullpaths = sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    int i = 0;
    BcmRet ret = BCMRET_SUCCESS;
    
    bcmuLog_debug("%s", __FUNCTION__);
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }
    
    bcmuLog_debug("%d params found\n", numParamInfos);
    for (i = 0; i < numParamInfos; i++)
    {
        bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[i].fullpath, paramInfoArray[i].type, paramInfoArray[i].value);
    }
    
    pCapabilities->capabilities_UpstreamQueues = atoi(paramInfoArray[0].value);
    pCapabilities->capabilities_UpQueuesMaxPerLink = atoi(paramInfoArray[1].value);
    pCapabilities->capabilities_UpQueueIncrement = atoi(paramInfoArray[2].value);
    pCapabilities->capabilities_DownstreamQueues = atoi(paramInfoArray[3].value);
    pCapabilities->capabilities_DnQueuesMaxPerPort = atoi(paramInfoArray[4].value);
    pCapabilities->capabilities_DnQueueIncrement = atoi(paramInfoArray[5].value);
    pCapabilities->capabilities_TotalPacketBuffer = atoi(paramInfoArray[6].value);
    pCapabilities->capabilities_UpPacketBuffer = atoi(paramInfoArray[7].value);
    pCapabilities->capabilities_DnPacketBuffer = atoi(paramInfoArray[8].value);
    
    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
    
    return RETURN_OK;
}

/* Function: dpoe_getLlidForwardingState */
/**
* @param dpoe_link_forwarding_state_t linkForwardingState[] - Info of Link forwarding state, to be returned
* @param USHORT                       numEntries            - Number of entries
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_getLlidForwardingState(dpoe_link_forwarding_state_t linkForwardingState[], USHORT numEntries)
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_LlidForwardingState"};
    UINT32 numFullpaths = sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    int i = 0, num = 0;
    BcmRet ret = BCMRET_SUCCESS;
    
    bcmuLog_debug("%s", __FUNCTION__);
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }
    
    bcmuLog_debug("%d params found\n", numParamInfos);
    for (i = 0; i < numParamInfos; i++)
    {
        bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[i].fullpath, paramInfoArray[i].type, paramInfoArray[i].value);
    }
    
    /* two params per node */
    num = numParamInfos/2;
    for (i=0; (i<num)&&(i<numEntries); i++)
    {
        linkForwardingState[i].link_Id = atoi(paramInfoArray[i<<1].value);
        linkForwardingState[i].link_ForwardingState = atoi(paramInfoArray[(i<<1)+1].value);
    }
    
    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
    
    return RETURN_OK; 
}

/* Function: dpoe_getOamFrameRate */
/**
* @param dpoe_link_oam_frame_rate_t linkOamFrameRate[] - Link OAM Frame Rate
* @param USHORT                     numEntries         - Number of entries
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_getOamFrameRate(dpoe_link_oam_frame_rate_t linkOamFrameRate[], USHORT numEntries)
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_OamFrameRate"};
    UINT32 numFullpaths = sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    int i = 0, num = 0;
    BcmRet ret = BCMRET_SUCCESS;
    
    bcmuLog_debug("%s", __FUNCTION__);
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }
    
    bcmuLog_debug("%d params found\n", numParamInfos);
    for (i = 0; i < numParamInfos; i++)
    {
        bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[i].fullpath, paramInfoArray[i].type, paramInfoArray[i].value);
    }
    
    /* three params per node */
    num = numParamInfos/3;
    for (i=0; (i<num)&&(i<numEntries); i++)
    {
        linkOamFrameRate[i].link_Id = atoi(paramInfoArray[3*i].value);
        linkOamFrameRate[i].link_MaxRate = atoi(paramInfoArray[(3*i)+1].value);
        linkOamFrameRate[i].link_MinRate = atoi(paramInfoArray[(3*i)+2].value);
    }
    
    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
    
    return RETURN_OK;
}

/* Function: dpoe_getDeviceSysDescrInfo */
/**
* @param dpoe_device_sys_descr_info_t *pDeviceSysDescrInfo - Multiple pieces of device system information
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_getDeviceSysDescrInfo(dpoe_device_sys_descr_info_t *pDeviceSysDescrInfo)
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_DeviceSysDescrInfo"};
    UINT32 numFullpaths = sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    int i = 0;
    BcmRet ret = BCMRET_SUCCESS;
    
    bcmuLog_debug("%s", __FUNCTION__);
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }
    
    bcmuLog_debug("%d params found\n", numParamInfos);
    for (i = 0; i < numParamInfos; i++)
    {
        bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[i].fullpath, paramInfoArray[i].type, paramInfoArray[i].value);
    }
    
    cmsUtl_strcpy((char *)pDeviceSysDescrInfo->info_VendorName, paramInfoArray[0].value);
    cmsUtl_strcpy((char *)pDeviceSysDescrInfo->info_ModelNumber, paramInfoArray[1].value);
    cmsUtl_strcpy((char *)pDeviceSysDescrInfo->info_HardwareVersion, paramInfoArray[2].value);
    
    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
    
    return RETURN_OK;
}

/* Function: dpoe_getMaxLlidNum */
/**
* @output param USHORT *pMaxLlidNum
*        when dpoe_getMaxLogicalLinks return ok, return max llid number 
*        else return MAX_DPOE_DATA_ENTRY 
*
* @return The status of the operation.
* @retval RETURN_OK
*/
static INT dpoe_getMaxLlidNum(USHORT *pMaxLlidNum)
{
    dpoe_onu_max_logical_links_t maxLogicalLinks;

    if (dpoe_getMaxLogicalLinks(&maxLogicalLinks) == RETURN_OK)
    {
        *pMaxLlidNum = maxLogicalLinks.links_bidirectional;
    }
    else
    {
        *pMaxLlidNum = MAX_DPOE_DATA_ENTRY;
    }

    return RETURN_OK;
}


/* Function:  dpoe_LlidForwardingStateGetEntryCount */
/**
* @description Retrieve the count of max logical links
*
* @param ULONG *pNumEntry - Count to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*/
INT dpoe_LlidForwardingStateGetEntryCount( USHORT *pNumEntry )
{
    return dpoe_getMaxLlidNum(pNumEntry);
}


/* Function:  dpoe_OamFrameRateGetEntryCount */
/**
* @description Retrieve the count of max logical links.
*
* @param ULONG *pNumEntry - Count to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*/
INT dpoe_OamFrameRateGetEntryCount( USHORT *pNumEntry )
{
    return dpoe_getMaxLlidNum(pNumEntry);
}


/* Function:  dpoe_OnuLinkStatisticsGetEntryCount */
/**
* @description Retrieve the count of max logical links
*
* @param ULONG *pNumEntry - Count to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*/
INT dpoe_OnuLinkStatisticsGetEntryCount( USHORT *pNumEntry )
{
    return dpoe_getMaxLlidNum(pNumEntry);
}


/* Function: dpoe_getEponMode */
/**
* @description This attribute represents the EPON mode(s) supported by this ONU.
*
* @param USHORT *pMode - Return the EPON mode(s) supported by this ONU
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_getEponMode(USHORT *pMode)
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_EponMode.EponMode"};
    UINT32 numFullpaths=sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    BcmRet ret;
    
    bcmuLog_debug("Starting...");
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }

    bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[0].fullpath, paramInfoArray[0].type, paramInfoArray[0].value);

    *pMode = (USHORT) atoi(paramInfoArray[0].value);

    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);

    return RETURN_OK;
}


/* Function: dpoe_setResetOnu */
/**
@description This attribute resets the ONU, as if from power on. 
* 
* @param None.
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_setResetOnu(void)
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_ResetCount.LocalResetCount"};
    UINT32 numFullpaths=sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    BcmRet ret;
    UINT32 resetCnt = 0;
    char resetCntStr[10] = {0};
 
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }

    printf(" %s (%s) %s\n",paramInfoArray[0].fullpath, paramInfoArray[0].type, paramInfoArray[0].value);

    resetCnt = atoi(paramInfoArray[0].value);
    
    resetCnt++;

    sprintf(resetCntStr, "%d", resetCnt);

    strcpy(paramInfoArray[0].value, resetCntStr);
    
    ret = bcm_generic_setParameterValues(paramInfoArray, numParamInfos, 0);
    if (ret != BCMRET_SUCCESS)
    {
       bcmuLog_error("SetparameterValues failed, ret=%d", ret);
    }

    cmsMgm_saveConfigToFlash();

    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);

    system("reboot");
    return RETURN_OK;
}


/* Function: dpoe_getDynamicMacAddressAgeLimit */
/**
* @description This attribute represents Dynamic MAC learning table age limit.  
*
* @param USHORT *pAgeLimit - Return the age limit
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_getDynamicMacAddressAgeLimit(USHORT *pAgeLimit)
{
    FILE* f = NULL;
    char path[BUFLEN_64];
    UINT32 ageLimit = 0;
    int  rc = -1;
    
    bcmuLog_debug("enter\n");

    snprintf(path, BUFLEN_64, "/sys/class/net/%s/bridge/ageing_time", DpoeBridgeName);
        
    f = fopen(path, "r");
    if (f == NULL)
        {
        return RETURN_ERR;
        }

    rc  = fscanf(f, "%u", &ageLimit);
    fclose(f);
    if (rc != 1)
        {
        ageLimit = 0;
        }
    
    *pAgeLimit = (USHORT)ageLimit;
    return RETURN_OK;
}


/* Function: dpoe_getDynamicMacLearningTableSize */
/**
* @description This attribute is a capability attribute that represents 
* the maximum size of the DPoE ONU MAC address learning table for the 
* entire DPoE ONU. 
*
* @param USHORT *pNumEntries - Number of entries, to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_getDynamicMacLearningTableSize(USHORT *pNumEntries)
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_DynamicMacTableSetting.DynamicMacLearningTableMaxSize"};
    UINT32 numFullpaths=sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    BcmRet ret;
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }

    bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[0].fullpath, paramInfoArray[0].type, paramInfoArray[0].value);

    *pNumEntries = (USHORT) atoi(paramInfoArray[0].value);

    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);

    return RETURN_OK;
}


/* Function: dpoe_getDynamicMacTable */
/**
* @description This attribute represents the dynamically learned MAC address rules. 
*
* @param dpoe_link_mac_address_t linkDynamicMacTable[] - Dynamically learned MAC address, to be returned
* @param USHORT                  numEntries            - Number of entries
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_getDynamicMacTable(dpoe_link_mac_address_t linkDynamicMacTable[], USHORT numEntries)
{
    return getMacTablebyType(EntryTypeDynamic, linkDynamicMacTable, numEntries);
}


/* Function: dpoe_getStaticMacTable */
/**
* @description This attribute represents the statically provisioned MAC address table.
* 
* @param dpoe_link_mac_address_t linkStaticMacTable[] - Statically provisioned MAC address tabl, to be returned
* @param USHORT                  numEntries           - Number of entries
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_getStaticMacTable(dpoe_link_mac_address_t linkStaticMacTable[], USHORT numEntries)
{
    return getMacTablebyType(EntryTypeStatic, linkStaticMacTable, numEntries);
}


/* Function: dpoe_getMacLearningAggregateLimit */
/**
* @description This message represents the aggregate dynamic MAC address limit
* for the DPoE ONU as a whole. This is the maximum number of addresses
* that can be learned by all ports combined.
*
* @param USHORT *pAggregrateLimit - Aggregate dynamic MAC address limit, to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/

INT dpoe_getMacLearningAggregateLimit(USHORT *pAggregrateLimit)
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_DynamicMacTableSetting.DynamicMacLearningAggregateLimit"};
    UINT32 numFullpaths=sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    BcmRet ret;
    
    bcmuLog_debug("Starting...");
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }

    bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[0].fullpath, paramInfoArray[0].type, paramInfoArray[0].value);

    *pAggregrateLimit = (USHORT) atoi(paramInfoArray[0].value);

    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);

    return RETURN_OK;
}


/* Function: dpoe_getOnuLinkStatistics */
/**
* @description This function will return a list of all LLID port traffic statistics
* for this ONU. 
*
* @param dpoe_link_traffic_stats_t pOnuTrafficStats - This pointer should allocate 'numEntries' times of dpoe_llid_traffic_stats_t size memory
* @param USHORT                    numEntries       - Which is determined by dpoe_getMaxLogicalLinks().
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_getOnuLinkStatistics(dpoe_link_traffic_stats_t onuLinkTrafficStats[], USHORT numEntries)
{
    char fullpath[1024] = {0};
    char *fullpathArray[1] = {};
    BcmGenericParamInfo *paramInfoArray = NULL;
    char *dotPtr = NULL;
    UINT32 numParamInfos = 0;
    UINT32 i,num;
    BcmRet ret = BCMRET_INVALID_ARGUMENTS;

    bcmuLog_debug("Starting...");

    for (num = 0; num < numEntries; num++) 
    {
        snprintf(fullpath, 1024, "Device.X_BROADCOM_COM_DPoE.DPoE_OnuLinkStatistics.%d.", num + 1);
        fullpathArray[0] = fullpath;

        ret = bcm_generic_getParameterValues((const char**)fullpathArray, 1,
                                    FALSE, 0, &paramInfoArray, &numParamInfos);
        if (ret != BCMRET_SUCCESS)
        {
            bcmuLog_debug("getParameterValues(%s,true), ret=%d", fullpath, ret);
            break;
        }

        bcmuLog_debug("getParameterValues('%s',true), ret=%d", fullpath, ret);
        for (i = 0; i < numParamInfos; i++)
        {
            if (strcmp(paramInfoArray[i].type, "OBJECT") != 0)
            {
                bcmuLog_debug("i=%d,%s=%s\n", i, paramInfoArray[i].fullpath,paramInfoArray[i].value);

                if ((paramInfoArray[i].fullpath == NULL) || (paramInfoArray[i].value == NULL))
                {
                    continue;
                }

                if ((dotPtr = strrchr(paramInfoArray[i].fullpath, '.')) == NULL)
                {
                    continue;
                }
                
                if (strcmp(dotPtr, ".link") == 0)
                {
                    onuLinkTrafficStats[num].link_Id = atoi(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".RxUnicastFrames") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_RxUnicastFrames = atol(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".RxFrameTooShort") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_RxFrameTooShort = atol(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".RxFrame64") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_RxFrame64 = atol(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".RxFrame65_127") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_RxFrame65_127 = atol(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".RxFrame128_255") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_RxFrame128_255 = atol(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".RxFrame256_511") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_RxFrame256_511 = atol(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".RxFrame512_1023") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_RxFrame512_1023 = atol(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".RxFrame1024_1518") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_RxFrame1024_1518 = atol(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".RxFrame1519_Plus") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_RxFrame1519_Plus = atol(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".TxFrame64") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_TxFrame64 = atol(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".TxFrame65_127") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_RxFrame128_255 = atol(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".TxFrame128_255") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_TxFrame128_255 = atol(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".TxFrame256_511") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_TxFrame256_511 = atol(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".TxFrame512_1023") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_TxFrame512_1023 = atol(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".TxFrame1024_1518") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_TxFrame_1024_1518 = atol(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".TxFrame1519_Plus") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_TxFrame_1519_Plus = atol(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".FramesDropped") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_FramesDropped = atol(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".BytesDropped") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_BytesDropped = atol(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".OpticalMonVcc") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_OpticalMonVcc = atoi(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".OpticalMonTxBiasCurrent") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_OpticalMonTxBiasCurrent = atoi(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".OpticalMonTxPower") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_OpticalMonTxPower = atoi(paramInfoArray[i].value);
                }
                else if (strcmp(dotPtr, ".OpticalMonRxPower") == 0)
                {
                    onuLinkTrafficStats[num].link_TrafficStats.port_OpticalMonRxPower = atoi(paramInfoArray[i].value);
                }                
            }
        }
        
        bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
    }
    
    return RETURN_OK;
}	


/* Function: dpoe_setClearOnuLinkStatistics */
/**
* @description This function will clear all statistics for the DPoE ONU.
*
* @param None.
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_setClearOnuLinkStatistics(void)
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_ClearOnuLinkStatistics.SetClearOnuLinkStats"};
    UINT32 numFullpaths=sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    BcmRet ret;
    
    bcmuLog_debug("Starting...");

    //Trigger data model to clear the stats
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }

    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);

    return RETURN_OK;
}


/* Function: dpoe_hal_Reboot_Ready */
/**
* @description Get the Reboot Ready Status
*
* @param ULONG *pValue - Values of 1 for Ready, 2 for Not Ready
*
* @return the status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_hal_Reboot_Ready(ULONG *pValue)
    {
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_OnuRebootReady.Status"};
    UINT32 numFullpaths=sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    BcmRet ret;
    
    bcmuLog_debug("Starting...");
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }

    bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[0].fullpath, paramInfoArray[0].type, paramInfoArray[0].value);

    *pValue = (ULONG) atoi(paramInfoArray[0].value);

    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);

    return RETURN_OK;
}


/* Function: dpoe_hal_ReinitMac */
/**
* @description Reinit DPoE.  Performs reinit MAC only to same DS/US.
*
* @param None.
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*/
INT dpoe_hal_ReinitMac()
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_ReinitMac.ReinitDPoE"};
    UINT32 numFullpaths=sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    BcmRet ret;
    
    bcmuLog_debug("Starting...");

    //Trigger data model to Reinit Dpoe 
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }

    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);

    return RETURN_OK;
}


/* Function: dpoe_hal_Get_eponResetCount */
/**
* @description Retrieve the count of epon resets
*
* @param ULONG *resetcnt - Count to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*/
INT dpoe_hal_Get_eponResetCount(ULONG *resetcnt)
{
    const char *paramValuesPath[] =
    {
        "Device.X_BROADCOM_COM_DPoE.DPoE_ResetCount.OamResetCount",
        "Device.X_BROADCOM_COM_DPoE.DPoE_ResetCount.LocalResetCount",
    };
    UINT32 numFullpaths=sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    BcmRet ret;
    UINT32 i;
    UINT32 count = 0;
    
    bcmuLog_debug("Starting...");
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }

    for (i = 0; i < numParamInfos; i++)
    {
        bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[i].fullpath, paramInfoArray[i].type, paramInfoArray[i].value);

        count += (ULONG) atoi(paramInfoArray[i].value);
    }

    *resetcnt = count;

    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
    
    return RETURN_OK;
}


/* Function: dpoe_hal_LocalResetCount */
/**
* @description Retrieve the count of local reset
*
* @param ULONG *resetcnt - Count to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*/
INT dpoe_hal_LocalResetCount(ULONG *resetcnt)
{
    const char *paramValuesPath[1] = {"Device.X_BROADCOM_COM_DPoE.DPoE_ResetCount.LocalResetCount"};
    UINT32 numFullpaths=sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    BcmRet ret;
    
    bcmuLog_debug("Starting...");
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }

    bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[0].fullpath, paramInfoArray[0].type, paramInfoArray[0].value);

    *resetcnt = (ULONG) atoi(paramInfoArray[0].value);

    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
    
    return RETURN_OK;
}


/* Function:  dpoe_hal_Get_ErouterResetCount */
/**
* @description Retrieve the count of erouter reset
*
* @param ULONG *resetcnt - Count to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*/
INT dpoe_hal_Get_ErouterResetCount(ULONG *resetcnt)
{
    const char *paramValuesPath[] =
    {
        "Device.X_BROADCOM_COM_DPoE.DPoE_ResetCount.OamResetCount",
        "Device.X_BROADCOM_COM_DPoE.DPoE_ResetCount.LocalResetCount",
    };
    UINT32 numFullpaths=sizeof(paramValuesPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    BcmRet ret;
    UINT32 i;
    UINT32 count = 0;
    
    bcmuLog_debug("Starting...");
    
    ret = bcm_generic_getParameterValues(paramValuesPath, numFullpaths, FALSE, 0, &paramInfoArray, &numParamInfos);
    if (ret != BCMRET_SUCCESS)
    {
        return RETURN_ERR;
    }

    for (i = 0; i < numParamInfos; i++)
    {
        bcmuLog_debug(" %s (%s) %s\n",paramInfoArray[i].fullpath, paramInfoArray[i].type, paramInfoArray[i].value);

        count += (ULONG) atoi(paramInfoArray[i].value);
    }

    *resetcnt = count;

    bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
    
    return RETURN_OK;
}
INT dpoe_hal_init(DpoeHalConfig *dpoeHalCfg)
{
    BcmEponHalConfig halConfig;
    BcmEponHalConfig *tmpHalConfig = (BcmEponHalConfig *)dpoeHalCfg;
    int rc;
    
    printf("\n+++++epon_hal_init===Starting hal_init===\n");
    memset(&halConfig, 0, sizeof(halConfig));
    halConfig.publishInterfaceStatusFp = tmpHalConfig->publishInterfaceStatusFp;
    halConfig.startApp = tmpHalConfig->startApp;
    rc = bcm_epon_hal_init(&halConfig);
    if (rc != RETURN_OK)
    {
        printf("bcm_epon_hal_init init failed ret=%d", rc);
    }
    return rc;
}

