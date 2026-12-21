/***********************************************************************
 *
 *  Copyright (c) 2018 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:omcid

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

/*****************************************************************************
*    Description:
*
*      OMCI Developer Debug Interface functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omcicust_defs.h"
#include "omciversion.h"
#include "me_handlers.h"
#include "rut_mib_insight.h"
#include "omci_pm_api.h"
#include "omcipal_ifutil.h"
#include "omcipal_tcutil.h"
#include "omci_pm.h"
#include "rut_mib_tbl.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define getEthPortTypeName(_pt) \
  (((_pt) == OMCI_ETH_PORT_TYPE_ONT)?  "ONT" : \
  (((_pt) == OMCI_ETH_PORT_TYPE_RG) ? "RG" : "RGONT"))

#define getEthPhyTypeName(_pt) \
  (((_pt) == OMCI_PHY_UNI_ETH) ? "ETH" : "NA")


/* ---- Private Function Prototypes --------------------------------------- */

static void dumpOneEthPort(UINT32 portIdx, OmciInvEthPortInfo *portInfoP);
static void dumpEthPortInfo(void);
static void debugDumpMeSchema(UINT16 meClass, omciMeInfo_t *meInfoP);
static SINT32 dumpSingleMeSchemaCallback(UINT32 meClass, omciMeInfo_t *meInfoP,
  void *contextP);
static void omciDebug_dumpBridgeTable(UINT16 bpcdMeId);


/* ---- Private Variables ------------------------------------------------- */

static const OmciDebugCmd OmciSdkDebugCmdTable[] =
{
   {
     "omciDebug_dumpMcastInfo",
     (OmciDebugFunc)omciDebug_dumpMcastInfo
   },
   {
     "rutGpon_mcastDebugIgmp",
     (OmciDebugFunc)rutGpon_mcastDebugIgmp
   },
   {
     "omci_alarm_debug_setFlag",
     (OmciDebugFunc)omci_alarm_debug_setFlag
   },
   {
     "omci_alarm_debug_setPonEvent",
     (OmciDebugFunc)omci_alarm_debug_setPonEvent
   },
   {
     "omci_alarm_debug_setPonAlarm",
     (OmciDebugFunc)omci_alarm_debug_setPonAlarm
   },
   {
     "omci_alarm_debug_setEthUniState",
     (OmciDebugFunc)omci_alarm_debug_setEthUniState
   },
   {
     "omci_alarm_debug_setGemEncryptInfo",
     (OmciDebugFunc)omci_alarm_debug_setGemEncryptInfo
   },
   {
     "omciDebug_dumpL2DataServiceInfo",
     (OmciDebugFunc)omciDebug_dumpL2DataServiceInfo
   },
   {
     "bcm_omcipmdebug_setStat",
     (OmciDebugFunc)bcm_omcipmdebug_setStat
   },
   {
     "bcm_omcipmdebug_setEthStat",
     (OmciDebugFunc)bcm_omcipmdebug_setEthStat
   },
   {
     "omciDebug_dumpLinkedExtVlan",
     (OmciDebugFunc)omciDebug_dumpLinkedExtVlan
   },
   {
     "tcUtil_setCmdPrintMode",
     (OmciDebugFunc)tcUtl_setCmdPrintMode
   },
   {
     "osapi_debugDumpMeSchema",
     (OmciDebugFunc)osapi_debugDumpMeSchema
   },
#if defined(OMCI_DEBUG_MIB_SET_SUPPORT)
   {
     "osapi_debugSetAttrValueBool",
     (OmciDebugFunc)osapi_debugSetAttrValueBool
   },
   {
     "osapi_debugSetAttrValueInt",
     (OmciDebugFunc)osapi_debugSetAttrValueInt
   },
   {
     "osapi_debugSetAttrValueOctetStr",
     (OmciDebugFunc)osapi_debugSetAttrValueOctetStr
   },
   {
     "osapi_debugSetSchemaAttrDefaultValue",
     (OmciDebugFunc)osapi_debugSetSchemaAttrDefaultValue
   },
#endif /* OMCI_DEBUG_MIB_SET_SUPPORT */
   {
     "omciDebug_dumpMcastInfoAll",
     (OmciDebugFunc)omciDebug_dumpMcastInfoAll
   },
   {
     "omciDebug_dumpBridgeTable",
     (OmciDebugFunc)omciDebug_dumpBridgeTable
   },
#ifdef OMCI_UNITTEST_SUPPORT
   {
     "osapi_debugRunUnitTest",
     (OmciDebugFunc)osapi_debugRunUnitTest
   },
#endif /* OMCI_UNITTEST_SUPPORT */
};

static UINT32 OmciSdkDebugCmdTableSize =
  sizeof(OmciSdkDebugCmdTable)/sizeof(OmciDebugCmd);


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  dumpOneEthPort
*  PURPOSE:   Dump one Ethernet port information.
*  PARAMETERS:
*      portIdx - 0-based ETH port oamIdx.
*      portInfoP - pointer to ETH port info.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void dumpOneEthPort(UINT32 portIdx, OmciInvEthPortInfo *portInfoP)
{
    OmciInvEthPortInfo portInfo = {0};
    OwPalResourceId rcId = {0};
    OwPalGetEthParams palParams = {0};

    if ((portInfoP->exist != FALSE) &&
      (omciInv_getEthPortInfo(portIdx, &portInfo) == TRUE))
    {
        setEthRcId(rcId, portIdx);
        (void)_owpal_getEth(OWPAL_GETETH_STATUS, &rcId, &palParams);

        omciPrintf("%8d %4d %3s %5s %6d 0x%04x %4d %6d (%5d,%1d,0x%08x) %s\n",
          portIdx,
          portInfoP->slotId,
          getEthPhyTypeName(portInfoP->phyType),
          getEthPortTypeName(portInfoP->portType),
          portInfoP->oid, portInfoP->meId, portInfoP->unitType,
          palParams.uniStatus.omci.portState, palParams.uniStatus.raw.speed,
          palParams.uniStatus.raw.duplex, palParams.uniStatus.raw.phycfg,
          portInfo.ifName);
    }
}

/*****************************************************************************
*  FUNCTION:  dumpEthPortInfo
*  PURPOSE:   Dump Ethernet port information.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void dumpEthPortInfo(void)
{
    omciPrintf("-----------------------------------------------------\n");
    omciPrintf("ETH port info table:\n\n");
    omciPrintf("OAM IDX  SLOT PHY  TYPE    OID   MEID TYPE "
      "STATUS (  SPD,D,    PHYCFG) IFNAME\n");
    omciPrintf("-------- ---- --- ----- ------ ------ ---- "
      "------ -------------------- ------\n");
    omciInv_traverseEthPorts(dumpOneEthPort);

    omciPrintf("\n");
}

/*****************************************************************************
*  FUNCTION:  debugDumpMeSchema
*  PURPOSE:   Dump OMCI ME schema.
*  PARAMETERS:
*      meClass - ME class.
*      meInfoP - pointer to ME info.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void debugDumpMeSchema(UINT16 meClass, omciMeInfo_t *meInfoP)
{
    char *attrType[] = OMCI_ATTR_TYPE_STR;
    char flags[BUFLEN_32] = {0};
    UINT16 flagOffset = 0;
    UINT16 attrBit = 0;
    OmciParamInfo_t *attrInfoListP = NULL;
    OmciParamInfo_t *attrInfoP = NULL;
    SINT32 paramNum = 0;
    SINT32 i;

    /* Find number of attributes. */
    if (omciUtl_getOmciSchemaParamsInfo(meInfoP->mdmOid, &attrInfoListP,
      &paramNum) == BCMRET_SUCCESS)
    {
        omciPrintf("\n%s ME (%d) schema:\n", meInfoP->name, meClass);
        attrInfoP = attrInfoListP;
        for (i = 0; i < paramNum; i++, attrInfoP++, flagOffset = 0)
        {
            flagOffset += snprintf(&flags[flagOffset],
              BUFLEN_32 - flagOffset, "(");

            /* ME id is not defined in setByCreateMask, tableAttrMask, etc. */
            if (i > 0)
            {
                attrBit = OMCI_ATTR_BIT(i - 1);
                if (attrBit & meInfoP->setByCreateMask)
                {
                    flagOffset += snprintf(&flags[flagOffset],
                      BUFLEN_32 - flagOffset, "SBC,");
                }

                if (attrBit & meInfoP->tableAttrMask)
                {
                    flagOffset += snprintf(&flags[flagOffset],
                      BUFLEN_32 - flagOffset, "T,");
                }

                if (attrBit & meInfoP->roAttrMask)
                {
                    flagOffset += snprintf(&flags[flagOffset],
                      BUFLEN_32 - flagOffset, "R");
                }
                else
                {
                    flagOffset += snprintf(&flags[flagOffset],
                      BUFLEN_32 - flagOffset, "RW");
                }
            }
            else
            {
                flagOffset += snprintf(&flags[flagOffset],
                  BUFLEN_32 - flagOffset, "R");
            }

            snprintf(&flags[flagOffset], BUFLEN_32 - flagOffset, ")");

            omciPrintf("  %-6.6s  %2d  %-9.9s %s(%s)\n",
              attrType[attrInfoP->type], attrInfoP->attrSize,
              flags, attrInfoP->paramName, attrInfoP->defaultValue);
        }
    }
    else
    {
        omciLog_error("omciUtl_getOmciSchemaParamsInfo() failed, oid=%u",
          meInfoP->mdmOid);
    }
}

/*****************************************************************************
*  FUNCTION:  dumpSingleMeSchemaCallback
*  PURPOSE:   Callback function on a single oid.
*  PARAMETERS:
*      meClass - ME class.
*      meInfoP - pointer to ME info.
*      contextP - pointer to callback context.
*  RETURNS:
*      0 - success, < 0 failure.
*  NOTES:
*      None.
*****************************************************************************/
static SINT32 dumpSingleMeSchemaCallback(UINT32 meClass, omciMeInfo_t *meInfoP,
  void *contextP __attribute__((unused)))
{
    /* A valid OMCI ME class. */
    if ((meClass != 0) && (meInfoP != NULL))
    {
        debugDumpMeSchema(meClass, meInfoP);
    }

    return 0;
}

/*****************************************************************************
*  FUNCTION:  osapi_debugDumpInfo
*  PURPOSE:   OMCISDK debug function to dump internal data.
*  PARAMETERS:
*      flag - input flag.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void osapi_debugDumpInfo(UINT32 flag)
{
    omcimib_lock();

    if (flag == OMCI_DUMP_MIB_ALL)
    {
        mibWrapper_dumpMib();
    }
    else if (flag == OMCI_DUMP_DM)
    {
        omciPrintf("\n=========================================================\n");
        omciPrintf("OMCI internal data (OMCISDK version %s):\n\n", OMCISDK_VERSION);
        owpal_rule_printSummary();
#if DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
        omci_service_print_summary();
#endif
        omciDm_dumpAll();
        omciDebug_dumpExtVlanInfoAll();
        omciDebug_dumpL2DataServiceInfo();
        omciDebug_dumpL2McastVlanInfo();
        dumpEthPortInfo();
        palUtil_debugDumpOmciManagedDevNames();
        omciPrintf("=========================================================\n\n");

        /* OMCI Insight. */
        omciInsight_issueScanner();
    }
    else if (flag == OMCI_DUMP_PAL_TC)
    {
        owpal_tcrule_printDetails();
    }
    else if (flag == OMCI_DUMP_PAL_CONF)
    {
        owpal_conf_print();
    }
    else
    {
        OmciMdmOidClassId_t info = {0};
        UINT32 instCount = 0;

        info.classId = flag;
        omciUtl_classIdToOid(&info);
        if (info.mdmOid != 0)
        {
            mibWrapper_dumpObjectId(info.mdmOid);
            if (mibWrapper_getMeInstNumbyOid(info.mdmOid, &instCount)
              == CMSRET_SUCCESS)
            {
                omciPrintf("Number of instances: %d\n", instCount);
            }
        }
        else
        {
            omciPrintf("ME Class %d is not supported\n", info.classId);
        }
    }

    omcimib_unlock();
}

/*****************************************************************************
*  FUNCTION:  osapi_debugProcReq
*  PURPOSE:   Process the debug data request.
*  PARAMETERS:
*      debugDataP - pointer to the debug data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_debugProcReq(OmciDebugData *debugDataP)
{
    if (debugDataP == NULL)
    {
        return CMSRET_INVALID_ARGUMENTS;
    }

    omcimib_lock();

    if (debugDataP->msgType == OMCI_DEBUG_DATA_DDI)
    {
        omciUtl_ddi(debugDataP->dataLen, debugDataP->data,
          (OmciDebugCmd*)OmciSdkDebugCmdTable, OmciSdkDebugCmdTableSize);
    }
#if defined(OMCI_DEBUG_MSK_SUPPORT)
    else if (debugDataP->msgType == OMCI_DEBUG_DATA_GET_MSK)
    {
        rutMib_printMasterSessionKey();
    }
    else if (debugDataP->msgType == OMCI_DEBUG_DATA_CLR_MSK)
    {
        rutMib_clearMasterSessionKey();
    }
#endif /* OMCI_DEBUG_MSK_SUPPORT */

    omcimib_unlock();

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  osapi_debugGetPsk
*  PURPOSE:   Get the pre-shared secret.
*  PARAMETERS:
*      pskBufP - buffer to keep the PSK.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_debugGetPsk(UINT8 *pskBufP)
{
    CmsRet ret = CMSRET_SUCCESS;

    omcimib_lock();
    ret = omciCfg_getPsk(pskBufP);
    omcimib_unlock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  osapi_debugDumpMeSchema
*  PURPOSE:   Dump the schema for the given ME class.
*  PARAMETERS:
*      meClass - ME class.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void osapi_debugDumpMeSchema(UINT16 meClass)
{
    omciMeInfo_t *meInfoP = omciUtl_getOmciMeInfo(meClass);

    if (meInfoP != NULL)
    {
        /* Dump the schema of a specific ME. */
        debugDumpMeSchema(meClass, meInfoP);
    }
    else if (meClass == 0)
    {
        /* Dump the schema of all supported MEs. */
        omciUtl_dumpSupportedMsgTypes();
        omciUtl_dumpSupportedMes();
        (void)omciUtl_traverseSupportedMeInfo(dumpSingleMeSchemaCallback, NULL);
    }
    else
    {
        omciPrintf("ME Class %d is not supported\n", meClass);
    }
}

/*****************************************************************************
*  FUNCTION:  osapi_debugSetAttrValueBool
*  PURPOSE:   Set value of the given attribute, identified by meClass, meInst,
*             and attrNameP.
*  PARAMETERS:
*      meClass - ME class.
*      meInst - OMCI ME id.
*      attrNameP - attribute name.
*      value - value to be set.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_debugSetAttrValueBool(UINT16 meClass, UINT16 meInst,
  char *attrNameP, UBOOL8 value)
{
    OmciMdmOidClassId_t info = {0};
    CmsRet ret = CMSRET_INVALID_ARGUMENTS;

    info.classId = meClass;
    omciUtl_classIdToOid(&info);
    if (info.mdmOid != 0)
    {
        ret = mibWrapper_setAttrValueBool(info.mdmOid, meInst,
          attrNameP, value);
    }
    else
    {
        omciPrintf("ME Class %d is not supported\n", meClass);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  osapi_debugSetAttrValueInt
*  PURPOSE:   Set value of the given attribute, identified by meClass, meInst,
*             and attrNameP.
*  PARAMETERS:
*      meClass - ME class.
*      meInst - OMCI ME id.
*      attrNameP - attribute name.
*      value - value to be set.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_debugSetAttrValueInt(UINT16 meClass, UINT16 meInst,
  char *attrNameP, UINT32 value)
{
    OmciMdmOidClassId_t info = {0};
    CmsRet ret = CMSRET_INVALID_ARGUMENTS;

    info.classId = meClass;
    omciUtl_classIdToOid(&info);
    if (info.mdmOid != 0)
    {
        ret = mibWrapper_setAttrValueInt(info.mdmOid, meInst,
          attrNameP, value);
    }
    else
    {
        omciPrintf("ME Class %d is not supported\n", meClass);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  osapi_debugSetAttrValueOctetStr
*  PURPOSE:   Set value of the given attribute, identified by meClass, meInst,
*             and attrNameP.
*  PARAMETERS:
*      meClass - ME class.
*      meInst - OMCI ME id.
*      attrNameP - attribute name.
*      value - value to be set.
*      len - attribute len.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_debugSetAttrValueOctetStr(UINT16 meClass, UINT16 meInst,
  char *attrNameP, char *valueP, UINT32 len)
{
    OmciMdmOidClassId_t info = {0};
    CmsRet ret = CMSRET_INVALID_ARGUMENTS;

    info.classId = meClass;
    omciUtl_classIdToOid(&info);
    if (info.mdmOid != 0)
    {
        ret = mibWrapper_setAttrValueOctetStr(info.mdmOid, meInst,
          attrNameP, valueP, len);
    }
    else
    {
        omciPrintf("ME Class %d is not supported\n", meClass);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  osapi_debugSetSchemaAttrDefaultValue
*  PURPOSE:   Set the default value in the schema for the given attribute,
*             identified by meClass and attrNameP.
*  PARAMETERS:
*      meClass - ME class.
*      attrNameP - attribute name.
*      strValP - value to be set.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_debugSetSchemaAttrDefaultValue(UINT16 meClass, char *attrNameP,
  char *strValP)
{
    OmciMdmOidClassId_t info = {0};
    CmsRet ret = CMSRET_SUCCESS;

    info.classId = meClass;
    omciUtl_classIdToOid(&info);
    if (info.mdmOid != 0)
    {
        ret = (CmsRet)omciUtl_setOmciSchemaParamDefaultValue(info.mdmOid,
          attrNameP, strValP);
    }
    else
    {
        omciPrintf("ME Class %d is not supported\n", meClass);
        ret = CMSRET_INVALID_ARGUMENTS;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciDebug_dumpBridgeTable
*  PURPOSE:   Dump bridge table for a specific MAC Bridge Port Config Data ME.
*  PARAMETERS:
*      bpcdMeId - MAC Bridge Port Configuration Data ME instance ID.
*  RETURNS:
*      None.
*  NOTES:
*      This function retrieves and displays the bridge table in human-readable
*      format, showing filter/forward, dynamic/static, age, and MAC address.
*****************************************************************************/
static void omciDebug_dumpBridgeTable(UINT16 bpcdMeId)
{
    UINT8 *bufP = NULL;
    UINT32 tableSize = 0;
    UINT32 i = 0;
    UINT32 numEntries = 0;
    OMCI_CUSTOM_FNC_GET getFunc = NULL;

    omciPrintf("\n=========================================================\n");
    omciPrintf("Bridge Table for MBPCD ME ID: %u\n\n", bpcdMeId);

    /* Get the custom Get function for bridge table. */
    getFunc = (OMCI_CUSTOM_FNC_GET)rutMib_getMeCustomFunc(
      MDMOID_BRIDGE_TABLE, TRUE);
    if (getFunc == NULL)
    {
        omciPrintf("No custom Get function registered for bridge table\n");
        return;
    }

    /* Call the custom Get function to retrieve the table. */
    if (getFunc(MDMOID_MAC_BRIDGE_PORT_BRIDGE_TABLE_DATA, bpcdMeId,
      MDMOID_BRIDGE_TABLE, OMCI_ENTRY_SIZE_8, (void**)&bufP,
      &tableSize) != CMSRET_SUCCESS)
    {
        omciPrintf("Failed to get bridge table data\n");
        return;
    }

    if (bufP == NULL || tableSize == 0)
    {
        omciPrintf("Bridge table is empty (no MAC entries learned on this port)\n");
        omciPrintf("=========================================================\n\n");
        return;
    }

    numEntries = tableSize / OMCI_ENTRY_SIZE_8;

    omciPrintf("Total entries: %u\n\n", numEntries);

    /* Print table header */
    omciPrintf("%-15s %-15s %-10s %-20s\n",
      "Filter/Forward", "Dynamic/Static", "Age (sec)", "MAC Address");
    omciPrintf("%-15s %-15s %-10s %-20s\n",
      "---------------", "---------------", "----------", "-----------------");

    /* Parse and display each entry. */
    for (i = 0; i < numEntries; i++)
    {
        UINT16 info = 0;
        UINT8 macAddr[6];
        UINT32 age = 0;
        const char *filterForward = NULL;
        const char *dynamicStatic = NULL;
        UINT32 offset = i * OMCI_ENTRY_SIZE_8;

        /* Explicit bounds check for defense-in-depth. */
        if (offset + OMCI_ENTRY_SIZE_8 > tableSize)
        {
            omciLog_error("Buffer overrun: offset=%u, tableSize=%u",
              offset, tableSize);
            break;
        }

        /* Extract info field (2 bytes, network byte order). */
        info = (bufP[offset] << 8) | bufP[offset + 1];

        /* Extract MAC address (6 bytes). */
        (void)memcpy_s(macAddr, sizeof(macAddr), &bufP[offset + 2], 6);

        /*
         * Parse info field per G.988 format:
         * Bits 16-5: Age (12 bits)
         * Bit 3: Dynamic/static (1=dynamic, 0=static)
         * Bit 1: Filter/forward (0=forward, 1=filter)
         */
        age = (info >> 4) & 0x0FFF;  /* Bits 16-5 */
        dynamicStatic = (info & 0x0004) ? "Dynamic" : "Static";
        filterForward = (info & 0x0001) ? "Filter" : "Forward";

        /* Display entry. */
        omciPrintf("%-15s %-15s %-10u %02x:%02x:%02x:%02x:%02x:%02x\n",
          filterForward, dynamicStatic, age,
          macAddr[0], macAddr[1], macAddr[2],
          macAddr[3], macAddr[4], macAddr[5]);
    }

    omciPrintf("\n=========================================================\n\n");

    /* Free the allocated buffer. */
    if (bufP != NULL)
    {
        omciMem_free(bufP);
    }
}

#ifdef DMP_X_BROADCOM_COM_GPON_ETHFLOW_1
/*****************************************************************************
*  FUNCTION:  runUnitTestL2EthFlows
*  PURPOSE:   Unit Test function to parse Ethernet flows from the OMCI MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void runUnitTestL2EthFlows(void)
{
    omcimib_lock();

    /* Untagged. */
    omciDebug_getOmciL2EthFlows(MDMOID_PPTP_ETHERNET_UNI, 257,
      OMCI_ETHFLOW_INGRESS, OMCI_DONT_CARE, OMCI_DONT_CARE, 0,
      OMCI_DONT_CARE, OMCI_DONT_CARE, OMCI_DONT_CARE,
      OMCI_DONT_CARE, OMCI_DONT_CARE, OMCI_DONT_CARE);

    /* Priority tagged, match on etherType. */
    omciDebug_getOmciL2EthFlows(MDMOID_PPTP_ETHERNET_UNI, 257,
      OMCI_ETHFLOW_INGRESS, 0x0800, OMCI_DONT_CARE, 1,
      OMCI_DONT_CARE, OMCI_DONT_CARE, 0,
      OMCI_DONT_CARE, OMCI_DONT_CARE, OMCI_DONT_CARE);

    omciDebug_getOmciL2EthFlows(MDMOID_PPTP_ETHERNET_UNI, 257,
      OMCI_ETHFLOW_INGRESS, 0x8864, OMCI_DONT_CARE, 1,
      OMCI_DONT_CARE, OMCI_DONT_CARE, 0,
      OMCI_DONT_CARE, OMCI_DONT_CARE, OMCI_DONT_CARE);

    /* Single tagged, match on VID or pbit. */
    omciDebug_getOmciL2EthFlows(MDMOID_PPTP_ETHERNET_UNI, 257,
      OMCI_ETHFLOW_INGRESS, OMCI_DONT_CARE, OMCI_DONT_CARE, 1,
      0, 0, 200,
      OMCI_DONT_CARE, OMCI_DONT_CARE, OMCI_DONT_CARE);

    omciDebug_getOmciL2EthFlows(MDMOID_PPTP_ETHERNET_UNI, 257,
      OMCI_ETHFLOW_INGRESS, OMCI_DONT_CARE, OMCI_DONT_CARE, 1,
      1, 0, 400,
      OMCI_DONT_CARE, OMCI_DONT_CARE, OMCI_DONT_CARE);

    omciDebug_getOmciL2EthFlows(MDMOID_PPTP_ETHERNET_UNI, 257,
      OMCI_ETHFLOW_INGRESS, OMCI_DONT_CARE, OMCI_DONT_CARE, 1,
      0, 0, 836,
      OMCI_DONT_CARE, OMCI_DONT_CARE, OMCI_DONT_CARE);

    omciDebug_getOmciL2EthFlows(MDMOID_PPTP_ETHERNET_UNI, 257,
      OMCI_ETHFLOW_INGRESS, OMCI_DONT_CARE, OMCI_DONT_CARE, 1,
      OMCI_DONT_CARE, 0, 836,
      OMCI_DONT_CARE, OMCI_DONT_CARE, OMCI_DONT_CARE);

    omciDebug_getOmciL2EthFlows(MDMOID_PPTP_ETHERNET_UNI, 257,
      OMCI_ETHFLOW_INGRESS, OMCI_DONT_CARE, OMCI_DONT_CARE, 1,
      OMCI_DONT_CARE, 0, 32,
      OMCI_DONT_CARE, OMCI_DONT_CARE, OMCI_DONT_CARE);

    omcimib_unlock();
}
#endif /* DMP_X_BROADCOM_COM_GPON_ETHFLOW_1 */

#ifdef OMCI_UNITTEST_SUPPORT

/*****************************************************************************
*  FUNCTION:  runUnitTestSendAvc
*  PURPOSE:   Unit Test function to send OMCI AVC.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void runUnitTestSendAvc(void)
{
    char valBuf[BUFLEN_16] = {0};
    char valBuf2[BUFLEN_16] = {0};

    omcimib_lock();

    snprintf(valBuf, sizeof(valBuf), "%u", 1);
    rutMib_sendAvc(MDMOID_PPTP_ETHERNET_UNI, 257, 1, "SensedType", valBuf);

    snprintf(valBuf, sizeof(valBuf), "%u", 4);
    rutMib_sendAvc(MDMOID_PPTP_ETHERNET_UNI, 257, 1, "SensedType", valBuf);

    snprintf(valBuf, sizeof(valBuf), "%u", 1);
    rutMib_sendAvc(MDMOID_PPTP_ETHERNET_UNI, 257, 1, "OperState", valBuf);

    snprintf(valBuf, sizeof(valBuf), "%u", 3);
    snprintf(valBuf2, sizeof(valBuf2), "%u", 1);
    rutMib_sendAvc(MDMOID_PPTP_ETHERNET_UNI, 257, 2, "SensedType",
      valBuf, "OperState", valBuf2);

    rutMib_sendAvc(MDMOID_ESC, 0, 1, "ONURandomChallengeTable", "");

    rutMib_sendAvc(MDMOID_ESC, 0, 1, "ONUAuthResultTable", "");

    rutMib_sendAvc(MDMOID_ANI_G, OMCI_FIRST_ANIG_MEID, 1, "Arc", "0");

    rutMib_sendAvc(MDMOID_PPTP_ETHERNET_UNI, 258, 1, "Arc", "1");

    omcimib_unlock();
}

/*****************************************************************************
*  FUNCTION:  runUnitTestOmciInsight
*  PURPOSE:   Unit Test function on OMCI insight.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void runUnitTestOmciInsight(void)
{
    /* Test insight configuration. */
    {
        UINT32 entryNum = 0;
        IssueSetting *settingP = NULL;
        IssueSetting *entryP = NULL;
        UINT32 idx;

        (void)omciInsight_setIssueAdminMode(OMCI_ISSUE_UNLINKEDME, FALSE);
        (void)omciInsight_setIssueAdminMode(OMCI_ISSUE_XMVLAN, FALSE);
        (void)omciInsight_setIssueAdminMode(OMCI_ISSUE_NOFLOW, FALSE);
        (void)omciInsight_setIssueAdminMode(OMCI_ISSUE_GEMUNENCRYPTED, FALSE);

        (void)omciInsight_getIssueSettings(&entryNum, &settingP);

        entryP = (IssueSetting*)settingP;
        for (idx = 0; idx < entryNum; idx++)
        {
            omciPrintf("idx=%d, name=%s, adminMode=%d\n",
              idx, entryP->name, entryP->adminMode);
            entryP++;
        }

        omciMem_free(settingP);
    }

    /* Test insight content. */
    {
        char *bufP = NULL;
        UINT32 len;

        omciInsight_start();

        len = omciInsight_getInsights(&bufP);
        if ((len > 0) && (bufP != NULL))
        {
            omciPrintf("Insights (len=%u) =\n%s\n\n", len, bufP);
            omciMem_free(bufP);
        }
        else
        {
            omciPrintf("Insight is empty\n");
        }
    }
}

/*****************************************************************************
*  FUNCTION:  runUnitTestOmciObj
*  PURPOSE:   Unit Test function on OMCI object operations.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void runUnitTestOmciObj(void)
{
    UINT16 oid = MDMOID_ONU_G;
    UINT32 meId = 1;
    void *objP = NULL;
    UINT32 paramIdx;
    OmciParamInfo_t paramInfo = {0};
    BcmRet ret = BCMRET_SUCCESS;

    ret = omciObj_initObj(oid, &objP);
    ret = (ret != BCMRET_SUCCESS) ? ret :
      omciObj_setParamValByName(objP, "ManagedEntityId", &meId);
    ret = (ret != BCMRET_SUCCESS) ? ret :
      omciObj_setParamValByName(objP, "Version", "ABCD");
    ret = (ret != BCMRET_SUCCESS) ? ret :
      omciObj_setParamValByName(objP, "LogicalOnuId", "BRCM00667788");
    if (ret != BCMRET_SUCCESS)
    {
        goto out1;
    }

    omciObj_dumpObj(objP);

    {
        void *dupObjP = omciObj_dupObj(objP);

        omciObj_dumpObj(dupObjP);
        omciObj_freeObj(&dupObjP);
    }

    {
        char *valueP = "SOFTWAREIMAGE5";
        char *valP0 = NULL;

        /* 2: Version. */
        ret = BCMRET_SUCCESS;
        paramIdx = 2;
        ret = omciObj_setNthParamVal(objP, paramIdx, valueP);
        ret = (ret != BCMRET_SUCCESS) ? ret :
          omciObj_getParamValByName(objP, "Version", NULL, (void**)&valP0);
        if (ret == BCMRET_SUCCESS)
        {
            omciPrintf("Pass, %s, %s\n", valP0, valueP);
        }
        else
        {
            omciPrintf("ret=%d\n", ret);
        }
    }

    {
        UINT32 val;
        UINT32 *valP0 = NULL, *valP1 = NULL;

        /* 4: TrafficMgmtOption. */
        ret = BCMRET_SUCCESS;
        paramIdx = 4;
        val = 3;
        ret = omciObj_setParamValByName(objP, "TrafficMgmtOption", &val);
        val = 4;
        ret = (ret != BCMRET_SUCCESS) ? ret :
          omciObj_setNthParamVal(objP, paramIdx, &val);

        ret = omciObj_getNthParam(objP, paramIdx, &paramInfo, (void**)&valP0);
        val = 5;
        ret = (ret != BCMRET_SUCCESS) ? ret :
          omciObj_setParamVal(objP, &paramInfo, &val);
        ret = (ret != BCMRET_SUCCESS) ? ret :
          omciObj_getNthParam(objP, paramIdx, &paramInfo, (void**)&valP0);
        ret = (ret != BCMRET_SUCCESS) ? ret :
          omciObj_getParamVal(objP, &paramInfo, (void**)&valP1);
        if ((ret == BCMRET_SUCCESS) && (*valP0 == *valP1))
        {
            omciPrintf("Pass, %s, %u, %u\n",
              paramInfo.paramName, *valP0, *valP1);
        }
    }

    {
        UINT32 val;
        UINT32 *valP0 = NULL, *valP1 = NULL;

        /* 7: AdminState. */
        ret = BCMRET_SUCCESS;
        paramIdx = 7;
        ret = (ret != BCMRET_SUCCESS) ? ret :
          omciObj_getNthParam(objP, paramIdx, &paramInfo, (void**)&valP0);

        /* Test an out-of-range value can not be set. */
        val = 6;
        ret = (ret != BCMRET_SUCCESS) ? ret :
          omciUtl_validateParamVal(&paramInfo, &val);
        ret = (ret != BCMRET_SUCCESS) ? ret :
          omciObj_setNthParamVal(objP, paramIdx, &val);

        ret = omciObj_getParamValByName(objP, "AdminState", NULL, (void**)&valP1);

        if ((ret == BCMRET_SUCCESS) && (*valP0 == *valP1))
        {
            omciPrintf("Pass, %s, %u, %u\n",
              paramInfo.paramName, *valP0, *valP1);
        }
    }

    omciObj_dumpObj(objP);

    ret = (BcmRet)mibWrapper_addObjEx(oid, objP, 0, NULL);
    ret = (ret != BCMRET_SUCCESS) ? ret :
      mibWrapper_deleteObjByOidMeId(oid, MEID(objP));
    if (ret != BCMRET_SUCCESS)
    {
        omciPrintf("ret=%d\n", ret);
    }

out1:
    omciObj_freeObj(&objP);
}

/*****************************************************************************
*  FUNCTION:  osapi_debugRunUnitTest
*  PURPOSE:   Add/update Unit Test function here.
*  PARAMETERS:
*      testNameP - Unit Test case name.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void osapi_debugRunUnitTest(char *testNameP)
{
    if (testNameP == NULL)
    {
        omciLog_error("Invalid argument");
    }
    else if (strncasecmp(testNameP, "avc", strlen("avc")) == 0)
    {
        runUnitTestSendAvc();
    }
#ifdef DMP_X_BROADCOM_COM_GPON_ETHFLOW_1
    else if (strncasecmp(testNameP, "ethflow", strlen("ethflow")) == 0)
    {
        runUnitTestL2EthFlows();
    }
#endif /* DMP_X_BROADCOM_COM_GPON_ETHFLOW_1 */
    else if (strncasecmp(testNameP, "insight", strlen("insight")) == 0)
    {
        runUnitTestOmciInsight();
    }
    else if (strncasecmp(testNameP, "omciobj", strlen("omciobj")) == 0)
    {
        runUnitTestOmciObj();
    }
    else
    {
        omciLog_error("Unknown test name %s", testNameP);
    }
}

#endif /* OMCI_UNITTEST_SUPPORT */
