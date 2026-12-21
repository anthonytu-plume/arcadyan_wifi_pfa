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
*      RUT handlers for Layer3 related OMCI MEs.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"


/* ---- Private Constants and Types --------------------------------------- */

typedef struct
{
    UINT16 entrySize;
    void **tablePP;
} Ipv6TableScratchPad;

/* Scratchpad used to find the related ME instance. */
typedef struct
{
    UINT32 ipHostMeId;
    UINT32 tcpUdpMeId;
    UINT32 veipMeId;
} L3RelatedMeScratchPad;


/* ---- Macro API definitions --------------------------------------------- */

#define updateCurrentAddressTable(meId, np, cp, len) \
{ \
    if (omciUtl_strncmp(np, cp, len) != 0) \
    { \
        mibWrapper_clearAllTableAttrEntriesByOidMeId( \
          MDMOID_IPV6_HOST_CONFIG_DATA, meId, \
          MDMOID_IPV6_CURRENT_ADDRESS_TABLE); \
 \
        if (paramLenHexStr(np) == len) \
        { \
            addIpv6AddressToCurrentAddressTable(meId, np); \
        } \
    } \
}

#define updateCurrentRouterTable(meId, np, cp, len) \
{ \
    if (omciUtl_strncmp(np, cp, len) != 0) \
    { \
        mibWrapper_clearAllTableAttrEntriesByOidMeId(\
          MDMOID_IPV6_HOST_CONFIG_DATA, meId, \
          MDMOID_IPV6_CURRENT_DEFAULT_ROUTER_TABLE); \
 \
        if (paramLenHexStr(np) == len) \
        { \
           mibWrapper_setSingleTableEntryByOidMeId(\
             MDMOID_IPV6_HOST_CONFIG_DATA, meId, \
             MDMOID_IPV6_CURRENT_DEFAULT_ROUTER_TABLE, \
             OMCI_ENTRY_ACTION_ADD, np, \
             len, 0, len); \
        } \
    } \
}

#define updateCurrentDnsTable(meId, np1, cp1, np2, cp2, len) \
{ \
    if ((omciUtl_strncmp(np1, cp1, len) != 0)  || \
      (omciUtl_strncmp(np2, cp2, len) != 0)) \
    { \
        mibWrapper_clearAllTableAttrEntriesByOidMeId( \
          MDMOID_IPV6_HOST_CONFIG_DATA, meId, \
          MDMOID_IPV6_CURRENT_DNS_TABLE); \
 \
        if (paramLenHexStr(np1) == len) \
        { \
            mibWrapper_setSingleTableEntryByOidMeId( \
              MDMOID_IPV6_HOST_CONFIG_DATA, meId, \
              MDMOID_IPV6_CURRENT_DNS_TABLE, \
              OMCI_ENTRY_ACTION_ADD, np1, \
              len, 0, len); \
        } \
        if (paramLenHexStr(np2) == len) \
        { \
            mibWrapper_setSingleTableEntryByOidMeId( \
              MDMOID_IPV6_HOST_CONFIG_DATA, meId, \
              MDMOID_IPV6_CURRENT_DNS_TABLE, \
              OMCI_ENTRY_ACTION_ADD, np2, \
              len, 0, len); \
        } \
    } \
}

/*
 * 5 possible cases:
 * RS=1 & DHCP=0, M=1           ==> DHCP for all
 * RS=1 & DHCP=0, M=0 & O=1     ==> DHCP for info_only
 * RS=1 & DHCP=0, M=0 & O=0     ==> no DHCP
 * RS=0 & DHCP=1                ==> DHCP for all
 * RS=1 & DHCP=1                ==> DHCP for all
 */
#define toRunDhcp6(r, opt, m, o) \
{ \
    (r) = ((!isIpv6RsDisbled(opt)) && isIpv6DhcpDisabled(opt) && \
      (m == 0) && (o == 1)) ? FALSE : TRUE; \
}


/* ---- Private Function Prototypes --------------------------------------- */

static UBOOL8 cmpIpHostPtr(void *objP, void *ctxP);
static UBOOL8 configTcpUdpTosRules(void *objP, void *ctxP);
static void addIpv6AddressToCurrentAddressTable(UINT32 meId, char *addrHexStrP);
static UBOOL8 copyTableEntryFunc(void *objP, void *ctxP);
static void updateIPv6HostCurrentTablePtr(UINT16 oidMe, UINT32 meInst,
  UINT16 oidTa, UINT32 entrySize, void **tablePP);

#ifdef OMCI_TR69_DUAL_STACK
#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
static UBOOL8 cmpIpHostPtr2(void *objP, void *ctxP);
static UBOOL8 cmpTcpUdpPtr(void *objP, void *ctxP);
static UBOOL8 checkSingleVeip(void *objP, void *ctxP);
static UBOOL8 checkSingleTcpudpConfigData(void *objP, void *ctxP);
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
static UBOOL8 checkAcsNetworkAddr(void *objP, void *ctxP);
#endif /* OMCI_TR69_DUAL_STACK */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  rutGpon_updateIpHostObjByInterface
*  PURPOSE:   Update bcmIpHost and start/stop DHCP client.
*  PARAMETERS:
*      ipHostMeId - IP host ME id.
*      ifNameP - VLAN interface name related to IP host.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutGpon_updateIpHostObjByInterface(UINT32 ipHostMeId, char *ifNameP)
{
    IpHostConfigDataObject *ipHostP = NULL;
    OmciDmIpHostPrivateData *bcmIpHostP = NULL;
    UBOOL8 found = FALSE;
    UBOOL8 enableDhcp = FALSE;
    UBOOL8 ifNameChanged = FALSE;
    OmciObjKey rObjKey = {0};
    OmciIpv4HostUpdateContext ctx = {0};
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_debug("Enter, ipHostMeId=%u, ifNameP=%s", ipHostMeId, ifNameP);

    /* Get IP host object. */
    if ((found = mibWrapper_getObjByOidMeId(MDMOID_IP_HOST_CONFIG_DATA,
      ipHostMeId, (void**)&ipHostP, NULL)) == FALSE)
    {
        omciLog_error("oidMeId(%u,%u) not found",
          MDMOID_IP_HOST_CONFIG_DATA, ipHostMeId);
        goto out1;
    }

    bcmIpHostP = omciDm_getIpHostPrivateData((UINT16)ipHostMeId);
    if (bcmIpHostP == NULL)
    {
        omciLog_error("IP host private data meId=%u not found", ipHostMeId);
        ret = CMSRET_OBJECT_NOT_FOUND;
        goto out1;
    }

    if ((bcmIpHostP->ifName[0] == '\0') ||
      (strcmp(bcmIpHostP->ifName, ifNameP) != 0))
    {
        ifNameChanged = TRUE;
        (void)omciDm_setIpHostPrivateData((UINT16)ipHostMeId,
          bcmIpHostP->connectionStatus, bcmIpHostP->dhcpcPid, ifNameP);
        bcmIpHostP = omciDm_getIpHostPrivateData((UINT16)ipHostMeId);
        if (bcmIpHostP == NULL)
        {
            ret = CMSRET_OBJECT_NOT_FOUND;
            goto out1;
        }
    }

    /* Initialize key and context. */
    setOidMeIdKey(rObjKey, OID(ipHostP), MEID(ipHostP));
    ctx.ipHostP = ipHostP;
    ctx.bcmIpHostP = bcmIpHostP;
    ctx.newDhcpcPid = OMCI_INVALID_PID;
    ctx.currDhcpcPid = OMCI_INVALID_PID;

    enableDhcp = isStaticIp(ipHostP->ipOptions) ? FALSE : TRUE;
    ctx.currDhcpcPid = bcmIpHostP->dhcpcPid;

    if ((enableDhcp == TRUE) && ((ifNameChanged == TRUE) ||
      (ctx.currDhcpcPid == OMCI_INVALID_PID)))
    {
        /*
         * Condition: OMCI configuration is changing from static to DHCP.
         * Action: to start DHCP client.
         */
        ctx.action = IPHCACT_STARTDHCPV4;
        ret = (CmsRet)mwLL_startStopIpHostConfigDataDhcpClient(&rObjKey, &ctx);
        if ((ret == CMSRET_SUCCESS) && (ctx.newDhcpcPid != OMCI_INVALID_PID))
        {
            bcmIpHostP->connectionStatus = OMCI_CONN_CONNECTING;
            bcmIpHostP->dhcpcPid = ctx.newDhcpcPid;
        }
        else
        {
            omciLog_error("startDhcpClient() failed, "
              "oidPid=%d, ifNameP=%s, ret=%d",
              ctx.currDhcpcPid, ifNameP, ret);
        }
    }
    else if ((enableDhcp == FALSE) && (ctx.currDhcpcPid != OMCI_INVALID_PID))
    {
        /*
         * Condition: OMCI configuration is changing from DHCP to static;
         * DHCP client is still running.
         */
        bcmIpHostP->connectionStatus = OMCI_CONN_UNCONFIGURE;
        bcmIpHostP->dhcpcPid = 0;

        /* Action: stop DHCP client. */
        ctx.action = IPHCACT_STOPDHCPV4;
        (void)mwLL_startStopIpHostConfigDataDhcpClient(&rObjKey, &ctx);
    }
    else
    {
        omciLog_debug("Do nothing, enableDhcp=%d, ifNameChanged=%d, oldPid=%d",
          enableDhcp, ifNameChanged, ctx.currDhcpcPid);
    }

    if ((ifNameChanged == TRUE) || (ctx.currDhcpcPid != ctx.newDhcpcPid))
    {
        (void)omciDm_setIpHostPrivateData((UINT16)ipHostMeId,
          bcmIpHostP->connectionStatus, bcmIpHostP->dhcpcPid,
          bcmIpHostP->ifName);
    }

    /*
     * Activate the interface and apply TCP/UDP rules via the mwLL set path.
     * Invoke it explicitly after updating private data.
     */
    if (((ifNameChanged == TRUE) || (ctx.currDhcpcPid != ctx.newDhcpcPid)) &&
      (bcmIpHostP->ifName[0] != '\0'))
    {
        OmciMwObjInfo iObjInfo = {0};

        initIObjInfo(iObjInfo, ipHostP, NULL, NULL, NULL);
        ctx.action = IPHCACT_ACTHOSTV4;
        ret = (CmsRet)mwLL_ipHostConfigDataObj_set(&iObjInfo, &ctx);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("mwLL_ipHostConfigDataObj_set() failed, "
              "meId=%u, ret=%d", ipHostMeId, ret);
        }
        else
        {
            rutGpon_configTcpUdpTosRulesByIpHostObj(ipHostP,
              bcmIpHostP, FALSE);
            rutGpon_configTcpUdpTosRulesByIpHostObj(ipHostP,
              bcmIpHostP, TRUE);
        }
    }

out1:
    mibWrapper_checkAndFreeObj(ipHostP);

    omciMwHLTrace("ipHostMeId=%u, ifNameP=%s, ret=%d\n",
      ipHostMeId, ifNameP, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  cmpIpHostPtr
*  PURPOSE:   Compare whether the TcpUdp object matches with an IP host.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 cmpIpHostPtr(void *objP, void *ctxP)
{
    UBOOL8 match = (((TcpUdpConfigDataObject*)objP)->ipHostPtr ==
      MEID(((OmciTcpUdpUpdateContext*)ctxP)->ipHostP));

    return match;
}

/*****************************************************************************
*  FUNCTION:  configTcpUdpTosRules
*  PURPOSE:   Add or remove ToS rules related to a single TCP/UDP object.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE to continue.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 configTcpUdpTosRules(void *objP, void *ctxP)
{
    OmciTcpUdpUpdateContext *uCtxP = (OmciTcpUdpUpdateContext*)ctxP;
    OmciObjKey rObjKey = {0};

    setOidMeIdKey(rObjKey, OID(uCtxP->ipHostP), MEID(uCtxP->ipHostP));
    uCtxP->tcpUdpObjP = objP;
    (void)mwLL_configIpHostConfigDataTcpUdpTosRules(&rObjKey, uCtxP);

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_configTcpUdpTosRulesByIpHost
*  PURPOSE:   Add or remove ToS rules related to TCP/UDP data for a given
*             IP host.
*  PARAMETERS:
*      ipHostMeId - IP host ME id.
*      add - add or remove flag.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutGpon_configTcpUdpTosRulesByIpHost(UINT32 ipHostMeId, UBOOL8 add)
{
    IpHostConfigDataObject *ipHostP = NULL;
    OmciDmIpHostPrivateData *bcmIpHostP = NULL;
    UBOOL8 found = FALSE;

    omciLog_debug("Enter, ipHostMeId=%u, add=%u", ipHostMeId, add);

    /* Get IP host object. */
    if ((found = mibWrapper_getObjByOidMeId(MDMOID_IP_HOST_CONFIG_DATA,
      ipHostMeId, (void**)&ipHostP, NULL)) == FALSE)
    {
        omciLog_error("oidMeId(%u,%u) not found",
          MDMOID_IP_HOST_CONFIG_DATA, ipHostMeId);
        goto out1;
    }

    bcmIpHostP = omciDm_getIpHostPrivateData((UINT16)ipHostMeId);
    if (bcmIpHostP == NULL)
    {
        omciLog_error("IP host private data meId=%u not found", ipHostMeId);
        goto out1;
    }

    rutGpon_configTcpUdpTosRulesByIpHostObj(ipHostP, bcmIpHostP, add);

out1:
    mibWrapper_checkAndFreeObj(ipHostP);

    omciMwHLTrace("ipHostMeId=%u, add=%d\n", ipHostMeId, add);
}

/*****************************************************************************
*  FUNCTION:  rutGpon_configTcpUdpTosRulesByIpHostObj
*  PURPOSE:   Traverse and find the linked TcpUdpConfigDataObject for IP host,
*             then apply the rules.
*  PARAMETERS:
*      ipHostP - pointer to IpHostConfigDataObject.
*      bcmIpHostP - pointer to OmciDmIpHostPrivateData.
*      add - add or remove flag.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutGpon_configTcpUdpTosRulesByIpHostObj(
  IpHostConfigDataObject *ipHostP,
  OmciDmIpHostPrivateData *bcmIpHostP,
  UBOOL8 add)
{
    OmciTcpUdpUpdateContext ctx = {0};

    ctx.ipHostP = ipHostP;
    ctx.bcmIpHostP = bcmIpHostP;
    ctx.isAdd = add;

    ctx.tcpUdpObjP = NULL;
    mibWrapper_traverseObj(MDMOID_TCP_UDP_CONFIG_DATA, cmpIpHostPtr,
      configTcpUdpTosRules, &ctx);

    omciMwHLTrace("ipHostP=%p, bcmIpHostP=%p, add=%d\n",
      ipHostP, bcmIpHostP, add);
}

/*****************************************************************************
*  FUNCTION:  configTcpUdpTosRulesByRelatedMes
*  PURPOSE:   Apply rules when all objects in the context are available.
*  PARAMETERS:
*      tcpUdpObjP - pointer to TCP/UDP obj.
*      ipHostP - pointer to IpHostConfigDataObject.
*      bcmIpHostP - pointer to OmciDmIpHostPrivateData.
*      add - add or remove flag.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void configTcpUdpTosRulesByRelatedMes(
  TcpUdpConfigDataObject *tcpUdpObjP,
  IpHostConfigDataObject *ipHostP,
  OmciDmIpHostPrivateData *bcmIpHostP,
  UBOOL8 add)
{
    OmciObjKey rObjKey = {0};
    OmciTcpUdpUpdateContext ctx = {0};

    setOidMeIdKey(rObjKey, OID(ipHostP), MEID(ipHostP));

    ctx.ipHostP = ipHostP;
    ctx.bcmIpHostP = bcmIpHostP;
    ctx.isAdd = add;
    ctx.tcpUdpObjP = tcpUdpObjP;
    (void)mwLL_configIpHostConfigDataTcpUdpTosRules(&rObjKey, &ctx);
}

/*****************************************************************************
*  FUNCTION:  rutGpon_configTcpUdpTosRules
*  PURPOSE:   Add or remove ToS rules related to TCP/UDP data.
*  PARAMETERS:
*      tcpUdpObjP - pointer to TCP/UDP obj.
*      add - add or remove flag.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutGpon_configTcpUdpTosRules(TcpUdpConfigDataObject *tcpUdpObjP,
  UBOOL8 add)
{
    IpHostConfigDataObject *ipHostP = NULL;
    OmciDmIpHostPrivateData *bcmIpHostP = NULL;
    UBOOL8 found = FALSE;

    omciLog_debug("Enter, ipHostMeId=%u, add=%u",
      tcpUdpObjP->ipHostPtr, add);

    /* Get IP host object. */
    if ((found = mibWrapper_getObjByOidMeId(MDMOID_IP_HOST_CONFIG_DATA,
      tcpUdpObjP->ipHostPtr, (void**)&ipHostP, NULL)) == FALSE)
    {
        omciLog_error("oidMeId(%u,%u) not found",
          MDMOID_IP_HOST_CONFIG_DATA, tcpUdpObjP->ipHostPtr);
        goto out1;
    }

    bcmIpHostP = omciDm_getIpHostPrivateData((UINT16)tcpUdpObjP->ipHostPtr);
    if (bcmIpHostP == NULL)
    {
        omciLog_error("IP host private data meId=%u not found",
          tcpUdpObjP->ipHostPtr);
        goto out1;
    }

    if (bcmIpHostP->ifName[0] != '\0')
    {
        configTcpUdpTosRulesByRelatedMes(tcpUdpObjP, ipHostP, bcmIpHostP, add);
    }
    else
    {
        /*
         * Silently skip, as this function may be invoked before
         * the IP interface is created.
         */
        omciLog_debug("meId=%u interfaceName is NULL", tcpUdpObjP->ipHostPtr);
    }

out1:
    mibWrapper_checkAndFreeObj(ipHostP);

    omciMwHLTrace("ipHostMeId=%u, add=%u\n", tcpUdpObjP->ipHostPtr, add);
}

/*****************************************************************************
*  FUNCTION:  rutGpon_setIpv6HostObjAttrExecFlag
*  PURPOSE:   Check whether the ipv6 host object is updated.
*  PARAMETERS:
*      newObjP - updated object.
*      currObjP - current object.
*      attrExecFlagsP - pointer to the attribute execution flag.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      This function checks the current table so that it can be used for both
*      static configuration and dhcp cases.
*****************************************************************************/
UBOOL8 rutGpon_setIpv6HostObjAttrExecFlag(Ipv6HostConfigDataObject *newObjP,
  Ipv6HostConfigDataObject *currObjP,
  Ipv6HostConfigDataObjectAttr *attrExecFlagsP)
{
    OmciIpv6Addr newAddr = {0};
    OmciIpv6Addr currAddr = {0};
    UBOOL8 updated = FALSE;

    if (newObjP->ipOptions != currObjP->ipOptions)
    {
        attrExecFlagsP->ipOptions = 1;
        updated = TRUE;
    }

    getIpv6AddrFromHexStr(&newAddr, newObjP->currentAddressTable);
    getIpv6AddrFromHexStr(&currAddr, currObjP->currentAddressTable);
    if (memcmp(&newAddr, &currAddr, OMCI_IPV6_ADDR_LEN) != 0)
    {
        attrExecFlagsP->currentAddressTable = 1;
        updated = TRUE;
    }

    getIpv6AddrFromHexStr(&newAddr, newObjP->currentDefaultRouterTable);
    getIpv6AddrFromHexStr(&currAddr, currObjP->currentDefaultRouterTable);
    if (memcmp(&newAddr, &currAddr, OMCI_IPV6_ADDR_LEN) != 0)
    {
        attrExecFlagsP->currentDefaultRouterTable = 1;
        updated = TRUE;
    }

    /* To compare dns table and prefix table if necessary. */

    omciMwHLTrace("oidMeId(%u,%u), updated=%d\n",
      OID(newObjP), MEID(newObjP), updated);

    return updated;
}

/*****************************************************************************
*  FUNCTION:  addIpv6AddressToCurrentAddressTable
*  PURPOSE:   Add an ipv6 address to the current address table.
*  PARAMETERS:
*      meId - IPv6 host ME id.
*      addrHexStrP - ipv6 address in hex string format.
*  RETURNS:
*      None.
*  NOTES:
       Refer to "Current address table" defined in Clause 9.4.5 of G.988.
*****************************************************************************/
static void addIpv6AddressToCurrentAddressTable(UINT32 meId, char *addrHexStrP)
{
    UINT8 addrInfo[24] = {0};
    UINT32 lifeTime = 0xFFFFFFFF;
    OmciIpv6Addr addr6 = {0};
    char *hexStrP = NULL;

    getIpv6AddrFromHexStr(&addr6, addrHexStrP);

    (void)memcpy_s(&addrInfo[0], sizeof(OmciIpv6Addr),
      (void*)&addr6, sizeof(OmciIpv6Addr));
    OMCI_HTONL(&addrInfo[16], lifeTime);
    OMCI_HTONL(&addrInfo[20], lifeTime);

    if (omciUtl_binaryBufToHexString(addrInfo, 24, &hexStrP) != CMSRET_SUCCESS)
    {
        omciLog_error("omciUtl_binaryBufToHexString() failed");
    }
    else
    {
        mibWrapper_setSingleTableEntryByOidMeId(
          MDMOID_IPV6_HOST_CONFIG_DATA, meId,
          MDMOID_IPV6_CURRENT_ADDRESS_TABLE,
          OMCI_ENTRY_ACTION_ADD, hexStrP,
          OMCI_ENTRY_SIZE_48, 0, OMCI_ENTRY_SIZE_32);
    }

    omciMem_freeAndNullPtr(hexStrP);
}

/*****************************************************************************
*  FUNCTION:  copyTableEntryFunc
*  PURPOSE:   Copy a table entry in hex string format to a buffer,
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on continue, FALSE on stop.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 copyTableEntryFunc(void *objP, void *ctxP)
{
    char *hexStrP = ((CommonTableObject*)objP)->entry;
    Ipv6TableScratchPad *padP = (Ipv6TableScratchPad*)ctxP;
    char *tableParamP = (void*)*(padP->tablePP);

    if ((hexStrP != NULL) && (strlen(hexStrP) != 0))
    {
        omciLog_debug("\ntableParamP %p, hexStrP %s %x:%x\n",
          tableParamP, hexStrP, hexStrP[0], hexStrP[1]);

        if (tableParamP != NULL) omciMem_free(tableParamP);

        tableParamP = omciMem_strdup(hexStrP);

        *(padP->tablePP) = (void*)tableParamP;
    }

    return FALSE;
}

/*****************************************************************************
*  FUNCTION:  updateIPv6HostCurrentTablePtr
*  PURPOSE:   Copy the entries in a "current table" as defined by oidTa to a
*             ipv6 host "current xyz table" buffer as defined by tablePP.
*             The reason of doing this is that an external application (such
*             as TR-069 client) accesses the "current xyz table" buffer, not
*             the actual "current table". Note the existing implementation
*             copies only one table entry to the "current xyz table" buffer.
*             The implementation may need an update in the future.
*  PARAMETERS:
*      oidMe - object id for the ME.
*      meInst - OMCI ME id.
*      oidTa - object id for the table attribute.
*      entrySize - size of the table entry in hex string format.
*      tablePP - pointer to the table buffer.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateIPv6HostCurrentTablePtr(UINT16 oidMe, UINT32 meInst,
  UINT16 oidTa, UINT32 entrySize, void **tablePP)
{
    Ipv6TableScratchPad pad = {0};

    if (*tablePP != NULL)
    {
        omciMem_free(*tablePP);
        *tablePP = NULL;
    }

    pad.tablePP = tablePP;
    pad.entrySize = entrySize;

    mibWrapper_traverseTableAttrEntryByOidMeId(oidMe, meInst, oidTa, NULL,
      copyTableEntryFunc, &pad);

    /* Update table buffer as it may get changed in copyTableEntryFunc(). */
    *tablePP = *(pad.tablePP);
}

/*****************************************************************************
*  FUNCTION:  rutGpon_updateIpv6HostObjByIpOptions
*  PURPOSE:   Update the ipv6 host object triggered by ipOptions settings.
*  PARAMETERS:
*      newObjP - updated object.
*      currObjP - current object.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutGpon_updateIpv6HostObjByIpOptions(Ipv6HostConfigDataObject *newObjP,
  Ipv6HostConfigDataObject *currObjP)
{
    if (isSwitchedToDhcp6(newObjP->ipOptions, currObjP->ipOptions))
    {
        /* Change to dynamic, clear all current settings. */
        mibWrapper_clearAllTableAttrEntriesByOidMeId(
          OID(newObjP), MEID(newObjP),
          MDMOID_IPV6_CURRENT_ADDRESS_TABLE);
        mibWrapper_clearAllTableAttrEntriesByOidMeId(
          OID(newObjP), MEID(newObjP),
          MDMOID_IPV6_CURRENT_DEFAULT_ROUTER_TABLE);
        mibWrapper_clearAllTableAttrEntriesByOidMeId(
          OID(newObjP), MEID(newObjP),
          MDMOID_IPV6_CURRENT_DNS_TABLE);
    }

    if (isStaticIp6(newObjP->ipOptions))
    {
        updateCurrentAddressTable(MEID(newObjP),
          newObjP->ipv6Address, currObjP->ipv6Address,
          OMCI_ENTRY_SIZE_32);

        updateCurrentRouterTable(MEID(newObjP),
          newObjP->defaultRouter, currObjP->defaultRouter,
          OMCI_ENTRY_SIZE_32);

        updateCurrentDnsTable(MEID(newObjP),
          newObjP->primaryDns, currObjP->primaryDns,
          newObjP->secondaryDns, currObjP->secondaryDns,
          OMCI_ENTRY_SIZE_32);
    }

    /* Special processing, refer to notes in updateIPv6HostCurrentTablePtr(). */
    {
        updateIPv6HostCurrentTablePtr(OID(newObjP), MEID(newObjP),
          MDMOID_IPV6_CURRENT_ADDRESS_TABLE,
          OMCI_ENTRY_SIZE_48,
          (void**)&(newObjP->currentAddressTable));
        updateIPv6HostCurrentTablePtr(OID(newObjP), MEID(newObjP),
          MDMOID_IPV6_CURRENT_DEFAULT_ROUTER_TABLE,
          OMCI_ENTRY_SIZE_32,
          (void**)&(newObjP->currentDefaultRouterTable));
        updateIPv6HostCurrentTablePtr(OID(newObjP), MEID(newObjP),
          MDMOID_IPV6_CURRENT_DNS_TABLE,
          OMCI_ENTRY_SIZE_32,
          (void**)&(newObjP->currentDnsTable));
        updateIPv6HostCurrentTablePtr(OID(newObjP), MEID(newObjP),
          MDMOID_IPV6_CURRENT_ONLINK_PREFIX_TABLE,
          OMCI_ENTRY_SIZE_32,
          (void**)&(newObjP->currentOnlinkPrefixTable));
    }

    omciMwHLTrace("oidMeId(%u,%u)\n", OID(newObjP), MEID(newObjP));
}

/*****************************************************************************
*  FUNCTION:  rutGpon_updateIpv6HostObjByInterface
*  PURPOSE:   Update bcmIpHost and start/stop DHCP client.
*  PARAMETERS:
*      ipHostMeId - IP host ME id.
*      ifNameP - VLAN interface name related to IP host.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutGpon_updateIpv6HostObjByInterface(UINT32 ipv6HostMeId, char *ifNameP)
{
    Ipv6HostConfigDataObject *ipv6HostP = NULL;
    OmciDmIpv6HostPrivateData *bcmIpv6HostP = NULL;
    UBOOL8 found = FALSE;
    UBOOL8 enableDhcp = FALSE;
    UBOOL8 ifNameChanged = FALSE;
    OmciObjKey rObjKey = {0};
    OmciIpv6HostUpdateContext ctx = {0};
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_debug("Enter, ipHostMeId=%u, ifNameP=%s", ipv6HostMeId, ifNameP);

    /* Get IP host object. */
    if ((found = mibWrapper_getObjByOidMeId(MDMOID_IPV6_HOST_CONFIG_DATA,
      ipv6HostMeId, (void**)&ipv6HostP, NULL)) == FALSE)
    {
        omciLog_error("oidMeId(%u,%u) not found",
          MDMOID_IPV6_HOST_CONFIG_DATA, ipv6HostMeId);
        goto out1;
    }

    bcmIpv6HostP = omciDm_getIpv6HostPrivateData((UINT16)ipv6HostMeId);
    if (bcmIpv6HostP == NULL)
    {
        omciLog_error("IPv6 host private data meId=%u not found",
          ipv6HostMeId);
        ret = CMSRET_OBJECT_NOT_FOUND;
        goto out1;
    }

    /* Initialize key and context. */
    setOidMeIdKey(rObjKey, OID(ipv6HostP), MEID(ipv6HostP));
    ctx.ipv6HostP = ipv6HostP;
    ctx.bcmIpv6HostP = bcmIpv6HostP;
    ctx.newDhcpcPid = OMCI_INVALID_PID;
    ctx.currDhcpcPid = OMCI_INVALID_PID;

    if ((bcmIpv6HostP->ifName[0] == '\0') ||
      (strcmp(bcmIpv6HostP->ifName, ifNameP) != 0))
    {
        ifNameChanged = TRUE;
        (void)omciDm_setIpv6HostPrivateData((UINT16)ipv6HostMeId,
          bcmIpv6HostP->connectionStatus, bcmIpv6HostP->dhcpcPid, ifNameP,
          bcmIpv6HostP->MFlag, bcmIpv6HostP->OFlag);
        bcmIpv6HostP = omciDm_getIpv6HostPrivateData((UINT16)ipv6HostMeId);
        if (bcmIpv6HostP == NULL)
        {
            ret = CMSRET_OBJECT_NOT_FOUND;
            goto out1;
        }
    }

    toRunDhcp6(enableDhcp, ipv6HostP->ipOptions, bcmIpv6HostP->MFlag,
      bcmIpv6HostP->OFlag);
    ctx.currDhcpcPid = bcmIpv6HostP->dhcpcPid;

    omciLog_debug("ipOptions=%u, MFlag=%u, OFlag=%u, enableDhcp=%u",
      ipv6HostP->ipOptions, bcmIpv6HostP->MFlag,
      bcmIpv6HostP->OFlag, enableDhcp);

    if ((enableDhcp == TRUE) && ((ifNameChanged == TRUE) ||
      (ctx.currDhcpcPid == OMCI_INVALID_PID)))
    {
        /*
         * Condition: OMCI configuration is changing from static to DHCP.
         * Action: to start DHCP client.
         */
        ctx.action = IPHCACT_STARTDHCPV6;
        ret = (CmsRet)mwLL_startStopIpv6HostConfigDataDhcpClient(&rObjKey, &ctx);
        if ((ret == CMSRET_SUCCESS) && (ctx.newDhcpcPid != OMCI_INVALID_PID))
        {
            bcmIpv6HostP->connectionStatus = OMCI_CONN_CONNECTING;
            bcmIpv6HostP->dhcpcPid = ctx.newDhcpcPid;
        }
        else
        {
            omciLog_error("startDhcpClient() failed, "
              "oidPid=%d, ifNameP=%s, ret=%d",
              ctx.currDhcpcPid,  ifNameP, ret);
        }
    }
    else if ((enableDhcp == FALSE) && (ctx.currDhcpcPid != OMCI_INVALID_PID))
    {
        /*
         * Condition: OMCI configuration is changing from DHCP to static;
         * DHCP client is still running.
         */
        bcmIpv6HostP->connectionStatus = OMCI_CONN_UNCONFIGURE;
        bcmIpv6HostP->dhcpcPid = 0;

        /* Action: stop DHCP client. */
        ctx.action = IPHCACT_STOPDHCPV6;
        (void)mwLL_startStopIpv6HostConfigDataDhcpClient(&rObjKey, &ctx);
    }
    else
    {
        omciLog_debug("Do nothing, enableDhcp=%d, ifNameChanged=%d, oldPid=%d",
          enableDhcp, ifNameChanged, ctx.currDhcpcPid);
    }

    if ((ifNameChanged == TRUE) || (ctx.currDhcpcPid != ctx.newDhcpcPid))
    {
        (void)omciDm_setIpv6HostPrivateData((UINT16)ipv6HostMeId,
          bcmIpv6HostP->connectionStatus, bcmIpv6HostP->dhcpcPid,
          bcmIpv6HostP->ifName, bcmIpv6HostP->MFlag, bcmIpv6HostP->OFlag);
    }

    /*
     * Activate the interface via the mwLL set path.
     * Invoke it explicitly after updating private data.
     */
    if (((ifNameChanged == TRUE) || (ctx.currDhcpcPid != ctx.newDhcpcPid)) &&
      (bcmIpv6HostP->ifName[0] != '\0'))
    {
        OmciMwObjInfo iObjInfo = {0};

        initIObjInfo(iObjInfo, ipv6HostP, NULL, NULL, NULL);
        ctx.action = IPHCACT_ACTHOSTV6;
        ret = (CmsRet)mwLL_ipv6HostConfigDataObj_set(&iObjInfo, &ctx);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("mwLL_ipv6HostConfigDataObj_set() failed, "
              "meId=%u, ret=%d", ipv6HostMeId, ret);
        }
    }

out1:
    mibWrapper_checkAndFreeObj(ipv6HostP);

    omciMwHLTrace("ipv6HostMeId=%u, ifNameP=%s, ret=%d",
      ipv6HostMeId, ifNameP, ret);

    return ret;
}

#ifdef OMCI_TR69_DUAL_STACK

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1

/*****************************************************************************
*  FUNCTION:  cmpIpHostPtr2
*  PURPOSE:   Compare whether the TcpUdp instance matches with an IP host.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 cmpIpHostPtr2(void *objP, void *ctxP)
{
    UINT32 ipHostMeId = ((L3RelatedMeScratchPad*)ctxP)->ipHostMeId;
    UBOOL8 match = (((TcpUdpConfigDataObject*)objP)->ipHostPtr == ipHostMeId) ?
      TRUE : FALSE;

    return match;
}

/*****************************************************************************
*  FUNCTION:  cmpTcpUdpPtr
*  PURPOSE:   Compare whether the VEIP instance matches with a TcpUdp instance.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 cmpTcpUdpPtr(void *objP, void *ctxP)
{
    UINT32 tcpUdpMeId = ((L3RelatedMeScratchPad*)ctxP)->tcpUdpMeId;
    UBOOL8 match = (((VirtualEthernetInterfacePointObject*)objP)->tcpUdpPtr
      == tcpUdpMeId) ? TRUE : FALSE;

    return match;
}

/*****************************************************************************
*  FUNCTION:  checkSingleVeip
*  PURPOSE:   Action on a matched VEIP instance.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE to continue, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 checkSingleVeip(void *objP, void *ctxP)
{
    VirtualEthernetInterfacePointObject *veipObjP =
      (VirtualEthernetInterfacePointObject*)objP;
    L3RelatedMeScratchPad *padP = (L3RelatedMeScratchPad*)ctxP;

    /* On a match, update veipMeId in scratchpad, and stop traversing. */
    padP->veipMeId = MEID(veipObjP);

    return FALSE;
}

/*****************************************************************************
*  FUNCTION:  checkSingleTcpudpConfigData
*  PURPOSE:   Action on a matched TcpudpConfigData instance.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE to continue, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 checkSingleTcpudpConfigData(void *objP, void *ctxP)
{
    TcpUdpConfigDataObject *tcpUdpObjP = objP;
    L3RelatedMeScratchPad *padP = (L3RelatedMeScratchPad*)ctxP;

    /* Find the matching VEIP instance. */
    padP->tcpUdpMeId = MEID(tcpUdpObjP);
    mibWrapper_traverseObj(MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT,
      cmpTcpUdpPtr, checkSingleVeip, ctxP);

    return FALSE;
}

#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

/*****************************************************************************
*  FUNCTION:  checkAcsNetworkAddr
*  PURPOSE:   Action on a matched Tr069ManagementServer instance - find ACS
*             configuration parameters, and pass the data to the Gateway
*             domain.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE to continue, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 checkAcsNetworkAddr(void *objP, void *ctxP)
{
    Tr069ManagementServerObject *tr069ObjP = (Tr069ManagementServerObject*)objP;
    NetworkAddressObject *netAddrObjP = NULL;
    AuthenticationSecurityMethodObject *authObjP = NULL;
    char *acsP = NULL;

    if (tr069ObjP->acsNetworkAddress == INVALID_MEID)
    {
        return TRUE;
    }

    if (mibWrapper_getObjByOidMeId(MDMOID_NETWORK_ADDRESS,
      tr069ObjP->acsNetworkAddress, (void**)&netAddrObjP,
      NULL) == TRUE)
    {
        /* Find the associated netAddr instance. */
        acsP = rutMib_getLargeString(netAddrObjP->addressPointer);

        /* authObjP is optional for mwLL. */
        (void)mibWrapper_getObjByOidMeId(MDMOID_AUTHENTICATION_SECURITY_METHOD,
          netAddrObjP->securityPointer, (void**)&authObjP, NULL);

        if (acsP && strlen(acsP))
        {
            OmciObjKey rObjKey = {0};
            OmciAcsNetAddrUpdateContext ctx = {0};
            BcmRet ret = BCMRET_SUCCESS;

            setOidMeIdKey(rObjKey, OID(tr069ObjP), MEID(tr069ObjP));

            if (ctxP != NULL)
            {
                OmciObjKey *inKeyP = (OmciObjKey*)ctxP;

                /* Linked with VEIP or IP host. */
                setOidMeIdKey(ctx.linkedMe, inKeyP->oid, inKeyP->meId);
            }
            else
            {
                /* Linked with VEIP by default. */
                setOidMeIdKey(ctx.linkedMe,
                  MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT, MEID(tr069ObjP));
            }

            ctx.tr069ObjP = tr069ObjP;
            ctx.netAddrObjP = netAddrObjP;
            ctx.authObjP = authObjP;
            ctx.acsP = acsP;
            ret = mwLL_configTr069MgmtServerAcsNetAddr(&rObjKey, &ctx);
            omciLogMeIdMsgOnErr("mwLL failed", MEID(tr069ObjP), ret);
        }

        omciMem_free(acsP);

        mibWrapper_checkAndFreeObj(netAddrObjP);
        mibWrapper_checkAndFreeObj(authObjP);
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_checkTr069MgmtServerIpHost
*  PURPOSE:   This function is used when OMCI manages TR-069 management
*             domain's IP connectivity. It supports two models:
*             - (HGU mode) TR-069 management server ME instance is implicitly
*               linked with VEIP ME, and the TCP/UDP pointer in the VEIP ME
*               is valid.
*             - (SFU mode) TR-069 management server ME instance is implicitly
*               linked with IP host ME.
*  PARAMETERS:
*      ipHostOid -  IP host oid.
*      ipHostMeId - IP host ME id.
*  RETURNS:
*      None.
*  NOTES:
*      This function is based on the legacy OMCI code, refer to notes in
*      rutGpon_checkTr069MgmtServer().
*****************************************************************************/
void rutGpon_checkTr069MgmtServerIpHost(UINT16 ipHostOid __attribute__((unused)),
  UINT32 ipHostMeId __attribute__((unused)))
{
    Tr069ManagementServerObject *tr069ObjP = NULL;
    UBOOL8 found = FALSE;
    UINT32 tr069MeId = INVALID_MEID;
    OmciObjKey linkedMe = {0};

    omciLog_debug("Enter, ipHost oidMeId(%u,%u)", ipHostOid, ipHostMeId);

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    /* Find the veip instance and set tr069MeId = veipMeId. */
    {
        L3RelatedMeScratchPad pad = {ipHostMeId, INVALID_MEID, INVALID_MEID};

        mibWrapper_traverseObj(MDMOID_TCP_UDP_CONFIG_DATA, cmpIpHostPtr2,
          checkSingleTcpudpConfigData, &pad);

        if (pad.veipMeId == INVALID_MEID)
        {
            /* Not found. */
            omciLog_debug("No matching veip");
            return;
        }

        /* Linked with VEIP. Set tr069MeId = veipMeId. */
        tr069MeId = pad.veipMeId;
        setOidMeIdKey(linkedMe, MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT,
          pad.veipMeId);
    }
#else /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
    /* Linked with IP host. Set tr069MeId = ipHostMeId. */
    tr069MeId = ipHostMeId;
    setOidMeIdKey(linkedMe, ipHostOid, tr069MeId);
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

    /* Find the tr069 instance. */
    found = mibWrapper_getObjByOidMeId(MDMOID_TR069_MANAGEMENT_SERVER,
      tr069MeId, (void**)&tr069ObjP, NULL);
    if (found == TRUE)
    {
        (void)checkAcsNetworkAddr(tr069ObjP, &linkedMe);
    }

    omciMwHLTrace("ipHost oidMeId(%u,%u)", ipHostOid, ipHostMeId);
    mibWrapper_checkAndFreeObj(tr069ObjP);
}

/*****************************************************************************
*  FUNCTION:  rutGpon_checkTr069MgmtServer
*  PURPOSE:   This function is used when OMCI manages TR-069 management
*             domain's IP connectivity.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      This function is more generic than rutGpon_checkTr069MgmtServerIpHost(),
*      it also covers a valid case that TR-069 management server ME instance is
*      implicitly linked with VEIP ME, and the TCP/UDP pointer in the VEIP ME
*      is set to NULL.
*****************************************************************************/
void rutGpon_checkTr069MgmtServer(void)
{
    mibWrapper_traverseObj(MDMOID_TR069_MANAGEMENT_SERVER, NULL,
      checkAcsNetworkAddr, NULL);
}

#endif /* OMCI_TR69_DUAL_STACK */
