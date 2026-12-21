/***********************************************************************
 *
 *  Copyright (c) 2020 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:omcid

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
*      This file implements helper functions that are OMCI ME specific. Note
*      in general, the omcid process is supposed to be agnostic to the OMCI
*      ME and data model specifics. Use omcisdk API whenever possible, and put
*      exceptions here.
*      A function in this file may use MIB lock/unlock and MIB related
*      operations, it does not handle OMCI protocol or message format details.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <errno.h>
#include <time.h>
#include "owsvc_api.h"
#include "owrut_api.h"
#include "omciutl_cmn.h"
#include "omcimib_wrap.h"
#include "omcid_priv.h"
#include "omcisdk_api.h"
#include "omci_dm_res.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static void salUpdateSwImgInfo(SoftwareImageObject *objP);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/* Functions for particular MEs. */

/*****************************************************************************
*  FUNCTION:  mibHelper_getSoftwareImageAttribute
*  PURPOSE:   Get software image attribute flags from the OMCI MIB.
*  PARAMETERS:
*      meId - software image instance.
*      field - attribute to look up.
*  RETURNS:
*      Attribute value.
*  NOTES:
*      OMCIMIB_LOCK() is required for OMCI MIB operation.
*****************************************************************************/
UBOOL8 mibHelper_getSoftwareImageAttribute(UINT16 meId,
  OmciSwImgField_e field)
{
    UBOOL8 retVal = FALSE;

    OMCIMIB_LOCK();

    switch (field)
    {
        case OMCI_SOFTWARE_IMAGE_VALID:
            mibWrapper_getAttrValueBool(MDMOID_SOFTWARE_IMAGE, meId,
              "isValid", &retVal);
            break;
        case OMCI_SOFTWARE_IMAGE_ACTIVE:
            mibWrapper_getAttrValueBool(MDMOID_SOFTWARE_IMAGE, meId,
              "isActive", &retVal);
            break;
        case OMCI_SOFTWARE_IMAGE_COMMIT:
            mibWrapper_getAttrValueBool(MDMOID_SOFTWARE_IMAGE, meId,
              "isCommitted", &retVal);
            break;
        default:
            break;
    }

    OMCIMIB_UNLOCK();

    return retVal;
}

/*****************************************************************************
*  FUNCTION:  mibHelper_setIpHostDhcpInfo
*  PURPOSE:   Set IPv4 host information assigned by the DHCP client or RA.
*  PARAMETERS:
*      dhcpInfoP - pointer to omciIpv4DhcpInfo.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      OMCIMIB_LOCK() is required for OMCI MIB operation.
*****************************************************************************/
CmsRet mibHelper_setIpHostDhcpInfo(omciIpv4DhcpInfo *dhcpInfoP)
{
    IpHostConfigDataObject *ipHostP = NULL;
    OmciDmIpHostPrivateData *bcmIpHostP = NULL;
    UBOOL8 foundIpHost = FALSE;
    char *hexStr = NULL;
    UINT32 meInst;
    InstanceInfo iiIpHost;
    omciIpv4HostInfo *hostInfoP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    OMCIMIB_LOCK();

    bcmIpHostP = omciDm_findIpHostByDhcpPid(dhcpInfoP->dhcpcPid);
    if (bcmIpHostP == NULL)
    {
        omciLog_error("Failed to find IP host private data, dhcp pid=%d",
          dhcpInfoP->dhcpcPid);
        ret = CMSRET_OBJECT_NOT_FOUND;
        goto out1;
    }

    meInst = bcmIpHostP->meId;

    if ((foundIpHost = mibWrapper_getObjByOidMeId(
      MDMOID_IP_HOST_CONFIG_DATA, meInst,
      (void**)&ipHostP, &iiIpHost)) != TRUE)
    {
        omciLog_error("Failed to get IP_HOST, meId=%d", meInst);
        ret = CMSRET_OBJECT_NOT_FOUND;
        goto out1;
    }

    hostInfoP = &dhcpInfoP->dhcpData;
    ipHostP->currentAddress = hostInfoP->currentAddress;
    ipHostP->currentMask = hostInfoP->currentMask;
    ipHostP->currentGateway = hostInfoP->currentGateway;
    ipHostP->currentPrimaryDns = hostInfoP->currentPrimaryDns;
    ipHostP->currentSecondaryDns = hostInfoP->currentSecondaryDns;

    if (cmsUtl_binaryBufToHexString((UINT8*)hostInfoP->hostName,
      OMCI_IPHOST_HOSTNAME_LEN, &hexStr) == CMSRET_SUCCESS)
    {
        omciMem_strrep(ipHostP->hostName, hexStr);
        omciMem_freeAndNullPtr(hexStr);
    }

    if (cmsUtl_binaryBufToHexString((UINT8*)hostInfoP->domainName,
      OMCI_IPHOST_DOMAINNAME_LEN, &hexStr) == CMSRET_SUCCESS)
    {
        omciMem_strrep(ipHostP->domainName, hexStr);
        omciMem_freeAndNullPtr(hexStr);
    }

    /* Update private data. Must be done before ipHostP. */
    bcmIpHostP->connectionStatus = (dhcpInfoP->assigned == TRUE) ?
      OMCI_CONN_CONNECTED : OMCI_CONN_DISCONNECTED;

    /* Update ipHost with the DHCP results. */
    ret = mibWrapper_setObj(&iiIpHost, ipHostP);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("mibWrapper_setObj() failed, ME(ipHost,%u), ret=%d",
          meInst, ret);
    }

out1:
    OMCIMIB_UNLOCK();

    mibWrapper_checkAndFreeObj(ipHostP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibHelper_setIpHostDhcp6RAInfo
*  PURPOSE:   Set IPv6 host information assigned by the DHCP6 client.
*  PARAMETERS:
*      dhcpRAInfoP - pointer to omciIpv4DhcpInfo.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      OMCIMIB_LOCK() is required for OMCI MIB operation.
*****************************************************************************/
CmsRet mibHelper_setIpHostDhcp6RAInfo(omciIpv6DhcpRAInfo *dhcpRAInfoP)
{
    Ipv6HostConfigDataObject *ipHostP = NULL;
    OmciDmIpv6HostPrivateData *bcmIpHostP = NULL;
    UBOOL8 foundIpHost = FALSE;
    UINT32 meInst;
    InstanceInfo iiIpHost;
    omciIpv6DhcpRAData *hostInfoP = NULL;
    UBOOL8 toUpdate = FALSE;
    UINT16 newTableEntryNum;
    CmsRet ret = CMSRET_SUCCESS;

    OMCIMIB_LOCK();
    bcmIpHostP = omciDm_findIpv6HostByDhcpPid(dhcpRAInfoP->dhcpcPid);
    if (bcmIpHostP == NULL)
    {
        omciLog_error("Failed to find IPv6 host private data, dhcp pid=%d",
          dhcpRAInfoP->dhcpcPid);
        ret = CMSRET_OBJECT_NOT_FOUND;
        goto out1;
    }

    meInst = bcmIpHostP->meId;

    if ((foundIpHost = mibWrapper_getObjByOidMeId(
      MDMOID_IPV6_HOST_CONFIG_DATA, meInst,
      (void**)&ipHostP, &iiIpHost)) != TRUE)
    {
        omciLog_error("Failed to get IP_HOST, meId=%d", meInst);
        ret = CMSRET_OBJECT_NOT_FOUND;
        goto out1;
    }

    hostInfoP = &dhcpRAInfoP->dhcpRAData;

    /* Update CURRENT_ADDRESS_TABLE if DHCP, or if RS enabled.  */
    if (((dhcpRAInfoP->isSrcRA == TRUE) && (ipHostP->ipOptions & 0x02)) ||
      (dhcpRAInfoP->isSrcRA == FALSE))
    {
        toUpdate = TRUE;
    }

    if ((dhcpRAInfoP->ipAddrAction != OMCI_ENTRY_ACTION_NONE) &&
      (toUpdate == TRUE))
    {
        UINT8 addrInfo[24] = {0};

        (void)memcpy_s(&addrInfo[0], sizeof(OmciIpv6Addr),
          (void*)&hostInfoP->curAddr.ipAddr, sizeof(OmciIpv6Addr));
        OMCI_HTONL(&addrInfo[16], hostInfoP->curAddr.addrPltime);
        OMCI_HTONL(&addrInfo[20], hostInfoP->curAddr.addrVltime);

        osapi_updateMeTableAttrLocked(MDMOID_IPV6_HOST_CONFIG_DATA, meInst,
          MDMOID_IPV6_CURRENT_ADDRESS_TABLE, dhcpRAInfoP->ipAddrAction,
          addrInfo, 24, 0, 16);
    }

    if (dhcpRAInfoP->dnsAction != OMCI_ENTRY_ACTION_NONE)
    {
        osapi_updateMeTableAttrLocked(MDMOID_IPV6_HOST_CONFIG_DATA, meInst,
          MDMOID_IPV6_CURRENT_DNS_TABLE, dhcpRAInfoP->dnsAction,
          (UINT8*)&(hostInfoP->curPrimaryDns), 16, 0, 16);
        osapi_updateMeTableAttrLocked(MDMOID_IPV6_HOST_CONFIG_DATA, meInst,
          MDMOID_IPV6_CURRENT_DNS_TABLE, dhcpRAInfoP->dnsAction,
          (UINT8*)&(hostInfoP->curSecondaryDns), 16, 0, 16);
    }

    if (dhcpRAInfoP->defaultRouterAction != OMCI_ENTRY_ACTION_NONE)
    {
        osapi_updateMeTableAttrLocked(MDMOID_IPV6_HOST_CONFIG_DATA, meInst,
          MDMOID_IPV6_CURRENT_DEFAULT_ROUTER_TABLE,
          dhcpRAInfoP->defaultRouterAction,
          (UINT8*)&(hostInfoP->curDefaultRouter), 16, 0, 16);
    }

    if (dhcpRAInfoP->prefixAction != OMCI_ENTRY_ACTION_NONE)
    {
        UINT8 addrInfo[26] = {0};

        addrInfo[0] = hostInfoP->curPrefix.prefixLen;
        addrInfo[1] = hostInfoP->curPrefix.prefixFlag;
        (void)memcpy_s(&addrInfo[2], sizeof(OmciIpv6Addr),
          (void*)&hostInfoP->curPrefix.prefix, sizeof(OmciIpv6Addr));
        OMCI_HTONL(&addrInfo[18], hostInfoP->curPrefix.prefixPltime);
        OMCI_HTONL(&addrInfo[22], hostInfoP->curPrefix.prefixVltime);

        osapi_updateMeTableAttrLocked(MDMOID_IPV6_HOST_CONFIG_DATA, meInst,
          MDMOID_IPV6_CURRENT_ONLINK_PREFIX_TABLE, dhcpRAInfoP->prefixAction,
          addrInfo, 26, 2, 16);
    }

    newTableEntryNum = mibWrapper_getTableEntryNumByOidMeId(
      OID(ipHostP), MEID(ipHostP), MDMOID_IPV6_CURRENT_ADDRESS_TABLE);

    omciLog_debug("newTableEntryNum=%u for oid %u",
      newTableEntryNum, MDMOID_IPV6_CURRENT_ADDRESS_TABLE);

    /* Update private data. Must be done before ipHostP. */
    bcmIpHostP->connectionStatus = (newTableEntryNum > 0) ?
      OMCI_CONN_CONNECTED : OMCI_CONN_DISCONNECTED;

    if (dhcpRAInfoP->isSrcRA == TRUE)
    {
        bcmIpHostP->MFlag = dhcpRAInfoP->MFlag;
        bcmIpHostP->OFlag = dhcpRAInfoP->OFlag;
    }

    ret = mibWrapper_setObj(&iiIpHost, ipHostP);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("mibWrapper_setObj() failed, ME(ipv6Host,%u), ret=%d",
          meInst, ret);
    }

out1:
    OMCIMIB_UNLOCK();

    mibWrapper_checkAndFreeObj(ipHostP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  salUpdateSwImgInfo
*  PURPOSE:   Update software image info in OMCI SAL.
*  PARAMETERS:
*      objP - pointer to SoftwareImageObject.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void salUpdateSwImgInfo(SoftwareImageObject *objP)
{
    OwSalResourceId rcId = {0};
    OwSalUpdateParams salParams = {0};
    UINT8 *versionP = NULL;
    UINT32 size = 0;

    memset(salParams.swImgInfo.imgVersion, 0x0,
      sizeof(salParams.swImgInfo.imgVersion));

    if ((omciUtl_hexStringToBinaryBuf(objP->version,
      &versionP, &size) == CMSRET_SUCCESS) && (size != 0))
    {
        UINT32 copyLen = (size < OMCI_SWIMAGE_VER_LEN) ?
          size : OMCI_SWIMAGE_VER_LEN;

        /*
         * versionP is a raw binary buffer of exactly 'size' bytes and is
         * not guaranteed to be NUL-terminated; bound the copy instead of
         * relying on %s to find a terminator.
         */
        memcpy(salParams.swImgInfo.imgVersion, versionP, copyLen);
    }

    omciMem_freeAndNullPtr(versionP);

    setOidMeIdKey(rcId.oidMeId, OID(objP), MEID(objP));
    salParams.swImgInfo.isCommitted = objP->isCommitted;
    salParams.swImgInfo.isActive = objP->isActive;
    salParams.swImgInfo.isValid = objP->isValid;
    (void)_owsal_updateGen(OWSAL_UPDT_OMCICFG, &rcId, &salParams);
}

/*****************************************************************************
*  FUNCTION:  mibHelper_modifySoftwareImageObject
*  PURPOSE:   Modify software image attribute flags in the OMCI MIB.
*  PARAMETERS:
*      meId - software image instance.
*      field - attribute to update.
*      pNewState - pointer to the new attribute.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      OMCIMIB_LOCK() is required for OMCI MIB operation.
*****************************************************************************/
CmsRet mibHelper_modifySoftwareImageObject(UINT16 meId,
  OmciSwImgField_e field, char *pNewState)
{
    InstanceInfo ii;
    UBOOL8 found;
    SoftwareImageObject *objP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    OMCIMIB_LOCK();

    if ((found = mibWrapper_getObjByOidMeId(MDMOID_SOFTWARE_IMAGE, meId,
      (void**)&objP, &ii)) != TRUE)
    {
        omciLog_error("Failed to get SoftwareImageObject, meId=%d", meId);
        ret = CMSRET_OBJECT_NOT_FOUND;
    }
    else
    {
        switch (field)
        {
            case OMCI_SOFTWARE_IMAGE_VERSION:
                CMSMEM_REPLACE_STRING(objP->version, pNewState);
                break;
            case OMCI_SOFTWARE_IMAGE_VALID:
            {
                OmciSwImgId swId = {.slotNo = 0, .id = meId};
                OwSalActionSwdlParams actionParams = {0};

                objP->isValid = *(UBOOL8*)pNewState;

                /* Save the valid flag in non-volatile memory. */
                actionParams.imgInfoParams.isValid = objP->isValid;
                ret = (CmsRet)_owsal_actionSwdl(OWSAL_ACTSWDL_SETVALID,
                  swId, &actionParams);
                break;
            }
            case OMCI_SOFTWARE_IMAGE_ACTIVE:
                objP->isActive = *(UBOOL8*)pNewState;
                break;
            case OMCI_SOFTWARE_IMAGE_COMMIT:
                objP->isCommitted = *(UBOOL8*)pNewState;
                break;
            default:
                break;
        }

        salUpdateSwImgInfo(objP);

        mibWrapper_setAndFreeObj(&ii, objP);
    }

    OMCIMIB_UNLOCK();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibHelper_getCurrentIpAddress
*  PURPOSE:   Get current IP address from the given IP host ME.
*  PARAMETERS:
*      meOid - ME oid.
*      meId - ME id.
*      ipStr - IP address string buffer.
*      maxLen - maximum ipStr buffer length including terminating null byte.
*  RETURNS:
*     UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 mibHelper_getCurrentIpAddress(UINT16 meOid, UINT16 meId, char *ipStr,
  int maxLen)
{
    struct in_addr inAddr;
    UINT32 val;
    UBOOL8 found = FALSE;

    if (meOid == MDMOID_IP_HOST_CONFIG_DATA)
    {
        OMCIMIB_LOCK();

        if (mibWrapper_getAttrValueInt(meOid, meId, "currentAddress", &val) == TRUE)
        {
            char ipBuf[INET_ADDRSTRLEN] = {0};

            found = TRUE;
            OMCI_HTONL(&inAddr.s_addr, val);
            inet_ntop(AF_INET, &inAddr, ipBuf, sizeof(ipBuf));
            snprintf(ipStr, maxLen, "%s", ipBuf);
        }

        OMCIMIB_UNLOCK();
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  mibHelper_setOmciMeObject
*  PURPOSE:   Modify the OMCI ME (class 287) attributes in the OMCI MIB.
*  PARAMETERS:
*      meTypesHexStrP - pointer to ME type list in hex string.
*      msgTypesHexStrP - pointer to message type list in hex string.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      OMCIMIB_LOCK() is required for OMCI MIB operation.
*****************************************************************************/
CmsRet mibHelper_setOmciMeObject(char *meTypesHexStrP, char *msgTypesHexStrP)
{
    InstanceInfo ii;
    UBOOL8 found;
    OmciObject *objP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    OMCIMIB_LOCK();

    if ((found = mibWrapper_getObjByOidMeId(MDMOID_OMCI, 0,
      (void**)&objP, &ii)) != TRUE)
    {
        omciLog_error("Failed to get OmciObject");
        ret = CMSRET_OBJECT_NOT_FOUND;
    }
    else
    {
        cmsMem_free(objP->meTypeTable);
        objP->meTypeTable = meTypesHexStrP;

        cmsMem_free(objP->messageTypeTable);
        objP->messageTypeTable = msgTypesHexStrP;

        mibWrapper_setAndFreeObj(&ii, objP);
    }

    OMCIMIB_UNLOCK();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibHelper_updateDataSync
*  PURPOSE:   Update OMCI MIB data sync in both MIB and in OMCID.
*  PARAMETERS:
*      op - OMCI MIB data sync operation.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      OMCIMIB_LOCK() is required for OMCI MIB operation.
*****************************************************************************/
CmsRet mibHelper_updateDataSync(mibDataSyncOp_enum op)
{
    UBOOL8 found;
    OnuDataObject *objP = NULL;
    InstanceInfo ii;
    CmsRet ret = CMSRET_SUCCESS;

    OMCIMIB_LOCK();

    if ((found = mibWrapper_getObjByOidMeId(MDMOID_ONU_DATA, 0,
      (void**)&objP, &ii)) != TRUE)
    {
        omciLog_error("Failed to get MDMOID_ONU_DATA");
        ret = CMSRET_OBJECT_NOT_FOUND;
    }
    else
    {
        updateMibDataSync(op, objP->mibDataSync);
        ret = mibWrapper_setObj(&ii, objP);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("mibWrapper_setObj() failed, "
              "ME(onuData,0), ret=%d", ret);
        }
        else
        {
            /* Update the OMCID-maintained MIB data sync counter. */
            setOmcidMibDataSync(objP->mibDataSync);
        }
    }

    mibWrapper_checkAndFreeObj(objP);

    OMCIMIB_UNLOCK();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibHelper_readSyncTimeQualBlock
*  PURPOSE:   Read the Time qualification block from ME 457 (ONU Time
*             Configuration, instance 0) and decode it into OmciTimeQualBlock_t.
*  PARAMETERS:
*      qualP - output structure; safe defaults (isUtc=FALSE) applied on entry
*        so any MIB read failure leaves the caller assuming local time.
*  RETURNS:
*      None.
*  NOTES:
*      Bit layout per G.988 Clause 9.1.17 (1-based notation to 0-based C shifts):
*        bit 16 (shift 15) = time qualification: 1=UTC, 0=local (default)
*        bit 15 (shift 14) = timezone offset present
*        bit 14            = reserved
*        bit 13 (shift 12) = offset sign: 1=negative
*        bits 12-2 (shift 1, 11 bits) = minutes offset
*        bit 1             = reserved
*****************************************************************************/
void mibHelper_readSyncTimeQualBlock(OmciTimeQualBlock_t *qualP)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 rawVal = 0;

    qualP->isUtc = FALSE;
    qualP->tzOffsetValid = FALSE;
    qualP->tzOffsetNeg = FALSE;
    qualP->tzOffsetMin = 0;

    OMCIMIB_LOCK();
    ret = mibWrapper_getAttrValueInt(MDMOID_ONU_TIME_CONFIGURATION,
      0, "timeQualificationBlock", &rawVal);
    OMCIMIB_UNLOCK();

    if (ret != CMSRET_SUCCESS)
    {
        omciLog_notice("ME 457 timeQualificationBlock read failed (ret=%d),"
          " assuming local time", ret);
        return;
    }

    qualP->isUtc = (rawVal >> TQBLOCK_UTC_BIT) & 0x1u;
    qualP->tzOffsetValid = (rawVal >> TQBLOCK_TZVALID_BIT) & 0x1u;
    qualP->tzOffsetNeg = (rawVal >> TQBLOCK_TZNEG_BIT) & 0x1u;
    qualP->tzOffsetMin = (rawVal >> TQBLOCK_TZMIN_SHIFT) & TQBLOCK_TZMIN_MASK;
}

/*****************************************************************************
*  FUNCTION:  mibHelper_syncTimeSetClock
*  PURPOSE:   Convert an OLT-provided date/time to UTC epoch and set
*             CLOCK_REALTIME.  The TimeQualificationBlock from ME 457 is used
*             to determine whether a local-to-UTC offset must be applied.
*  PARAMETERS:
*      year, month, day, hour, minute, second - date/time fields from the
*        SynchronizeTime packet (year is 4-digit Gregorian).
*      qualP - decoded ME 457 Time qualification block.
*  RETURNS:
*      0x01 if clock_settime() succeeded; 0x00 otherwise.
*  NOTES:
*      timegm() interprets the struct tm fields as UTC regardless of the local
*      timezone, which is what we want when isUtc=TRUE.  When isUtc=FALSE and
*      a timezone offset is present the epoch is adjusted before the call.
*****************************************************************************/
UINT8 mibHelper_syncTimeSetClock(UINT16 year, UINT8 month, UINT8 day,
  UINT8 hour, UINT8 minute, UINT8 second,
  const OmciTimeQualBlock_t *qualP)
{
    struct tm localTm = {0};
    time_t epochUtc = 0;
    struct timespec ts = {0};

    localTm.tm_year = year - 1900;
    localTm.tm_mon = month - 1;   /* 0-indexed. */
    localTm.tm_mday = day;
    localTm.tm_hour = hour;
    localTm.tm_min = minute;
    localTm.tm_sec = second;
    localTm.tm_isdst = 0;

    epochUtc = timegm(&localTm);

    if (!qualP->isUtc)
    {
        if (qualP->tzOffsetValid)
        {
            time_t offsetSec = (time_t)qualP->tzOffsetMin * 60;
            /*
             * local = UTC + offset -> UTC = local - offset.
             * If offset is negative (tzOffsetNeg=1): UTC = local + |offset|.
             */
            epochUtc += qualP->tzOffsetNeg ? offsetSec : -offsetSec;
        }
        else
        {
            omciLog_notice("OLT time is locally timed with no UTC offset;"
              " storing as-is (UTC alignment not possible)");
        }
    }

    omciLog_notice("SynchronizeTime: setting CLOCK_REALTIME epochUtc=%ld",
      (long)epochUtc);

    ts.tv_sec = epochUtc;
    ts.tv_nsec = 0;
    if (clock_settime(CLOCK_REALTIME, &ts) != 0)
    {
        omciLog_error("clock_settime() failed: errno=%d", errno);
        return 0x00;
    }

    return 0x01;
}
