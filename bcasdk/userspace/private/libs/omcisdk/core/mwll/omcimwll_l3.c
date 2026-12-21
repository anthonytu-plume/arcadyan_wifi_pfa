/***********************************************************************
 *
 *  Copyright (c) 2022 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:omcid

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
*      OMCI MiddleWare implementation.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omcimwll_util.h"
#include "omci_dm_res.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static SINT32 startIpv4DhcpClient(char *ifNameP, char *ontIdHexP,
  SINT32 oldPid);
static void stopIpv4DhcpClient(SINT32 pid);
static void configIpv4Interface(OmciDmIpHostPrivateData *bcmIpHostP,
  IpHostConfigDataObject *ipHostP);
static void deactivateIpv4Interface(OmciDmIpHostPrivateData *bcmIpHostP);
static SINT32 startIpv6DhcpClient(char *ifNameP, SINT32 oldPid);
static void stopIpv6DhcpClient(SINT32 pid);
static void configIpv6Interface(OmciDmIpv6HostPrivateData *bcmIpv6HostP,
  Ipv6HostConfigDataObject *ipv6HostP);
static void deactivateIpv6Interface(OmciDmIpv6HostPrivateData *bcmIpHostP);
static BcmRet ipHostConfigDataAction(OmciIpv4HostUpdateContext *ctxP);
static BcmRet ipv6HostConfigDataAction(OmciIpv6HostUpdateContext *ctxP);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  startIpv4DhcpClient
*  PURPOSE:   Start DHCPv4 client action.
*  PARAMETERS:
*      ifNameP - Linux interface associated with IP host.
*      onuIdHexP - ONU ID in hexstring format.
*      oldPid - existing DHCP client pid if applicable.
*  RETURNS:
*      New DHCP client pid if success, OMCI_INVALID_PID otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static SINT32 startIpv4DhcpClient(char *ifNameP, char *ontIdHexP,
  SINT32 oldPid)
{
    char onuIdStr[BUFLEN_32] = {0};
    UINT32 onuIdSize = 0;
    char *bin = NULL;
    UINT32 binSize = 0;
    OwSalUpdateIpHostParams salParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    if ((ontIdHexP) && strlen(ontIdHexP))
    {
        if ((omciUtl_hexStringToBinaryBuf(ontIdHexP, (UINT8**)&bin, &binSize)
          == CMSRET_SUCCESS) && (binSize < sizeof(onuIdStr)))
        {
            (void)memcpy_s(onuIdStr, sizeof(onuIdStr), bin, binSize);
            omciMem_free(bin);
            onuIdSize = strlen(onuIdStr);
        }
        else
        {
            omciLog_error("Invalid ontId data %s, binSize %u",
              ontIdHexP, binSize);
            omciMem_free(bin);
        }
    }

    salParams.dhcpv4Cfg.stopFlag = FALSE;
    salParams.dhcpv4Cfg.oldPid = oldPid;
    salParams.dhcpv4Cfg.onuIdStr = (onuIdSize == 0) ? NULL : onuIdStr;
    salParams.dhcpv4Cfg.ifNameP = ifNameP;
    if ((ret = _owsal_updateIpHost(OWSAL_UPDTIPHOST_DHCPV4, NULL,
      &salParams)) != BCMRET_SUCCESS)
    {
        omciLog_error("_owsal_updateIpHost(DHCPV4) failed, "
          "oidPid=%d, onuIdStr=%s, ifNameP=%s, ret=%d",
          salParams.dhcpv4Cfg.oldPid, salParams.dhcpv4Cfg.onuIdStr,
          salParams.dhcpv4Cfg.ifNameP, ret);
    }

    return salParams.dhcpv4Cfg.newPid;
}

/*****************************************************************************
*  FUNCTION:  stopIpv4DhcpClient
*  PURPOSE:   Stop DHCPv4 client action.
*  PARAMETERS:
*      pid - existing DHCP client pid.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void stopIpv4DhcpClient(SINT32 pid)
{
    if (pid)
    {
        OwSalUpdateIpHostParams salParams = {0};

        salParams.dhcpv4Cfg.stopFlag = TRUE;
        salParams.dhcpv4Cfg.oldPid = pid;
        (void)_owsal_updateIpHost(OWSAL_UPDTIPHOST_DHCPV4, NULL, &salParams);
    }
}

/*****************************************************************************
*  FUNCTION:  configIpv4Interface
*  PURPOSE:   Trigger the IP host configuration action on the OS. This
*             function is invoked if OmciDmIpHostPrivateData is changed,
*             or if IpHostConfigDataObject is changed with new IP information,
*             either by DHCP or static configuration.
*  PARAMETERS:
*      bcmIpHostP - pointer to OmciDmIpHostPrivateData.
*      ipHostP - pointer to IpHostConfigDataObject.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void configIpv4Interface(OmciDmIpHostPrivateData *bcmIpHostP,
  IpHostConfigDataObject *ipHostP)
{
    OwSalUpdateIpHostParams salParams = {0};

    omciLog_debug("Enter, meId=%u, ifNameP=%s",
      bcmIpHostP->meId, bcmIpHostP->ifName);

    /* Do nothing if the interface does not exist yet. */
    if (bcmIpHostP->ifName[0] == '\0')
    {
        omciLog_error("IP host interface not created yet, meId=%u",
          bcmIpHostP->meId);
        return;
    }

    salParams.hostv4Cfg.delFlag = FALSE;
    salParams.hostv4Cfg.ifNameP = bcmIpHostP->ifName;
    salParams.hostv4Cfg.connectionStatus = bcmIpHostP->connectionStatus;
    salParams.hostv4Cfg.meId = MEID(ipHostP);
    salParams.hostv4Cfg.ipOptions = ipHostP->ipOptions;

    /* Use "current" address updated by either DHCP or static configuration. */
    salParams.hostv4Cfg.cfgData.ipAddress = ipHostP->currentAddress;
    salParams.hostv4Cfg.cfgData.mask = ipHostP->currentMask;
    salParams.hostv4Cfg.cfgData.gateway = ipHostP->currentGateway;
    salParams.hostv4Cfg.cfgData.primaryDns = ipHostP->currentPrimaryDns;
    salParams.hostv4Cfg.cfgData.secondaryDns = ipHostP->currentSecondaryDns;

    if (_owsal_updateIpHost(OWSAL_UPDTIPHOST_HOSTV4, NULL,
      &salParams) != BCMRET_SUCCESS)
    {
        omciLog_error("_owsal_updateIpHost(HOSTV4) failed, meId=%u, ifNameP=%s",
          bcmIpHostP->meId, bcmIpHostP->ifName);
    }
}

/*****************************************************************************
*  FUNCTION:  deactivateIpv4Interface
*  PURPOSE:   Trigger the IP host deactivation action on the OS.
*  PARAMETERS:
*      bcmIpHostP - pointer to OmciDmIpHostPrivateData.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void deactivateIpv4Interface(OmciDmIpHostPrivateData *bcmIpHostP)
{
    OwSalUpdateIpHostParams salParams = {0};

    salParams.hostv4Cfg.delFlag = TRUE;
    salParams.hostv4Cfg.connectionStatus = OMCI_CONN_UNCONFIGURE;
    salParams.hostv4Cfg.ifNameP = bcmIpHostP->ifName;
    salParams.hostv4Cfg.meId = bcmIpHostP->meId;
    if (_owsal_updateIpHost(OWSAL_UPDTIPHOST_HOSTV4, NULL, &salParams)
      != BCMRET_SUCCESS)
    {
        omciLog_error("_owsal_updateIpHost(HOSTV4) failed, "
          "meId=%d, ifNameP=%s",
          bcmIpHostP->meId, bcmIpHostP->ifName);
    }
}

/*****************************************************************************
*  FUNCTION:  startIpv6DhcpClient
*  PURPOSE:   Start DHCPv4 client action.
*  PARAMETERS:
*      ifNameP - Linux interface associated with IP host.
*      oldPid - existing DHCP client pid if applicable.
*  RETURNS:
*      New DHCP client pid if success, OMCI_INVALID_PID otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static SINT32 startIpv6DhcpClient(char *ifNameP, SINT32 oldPid)
{
    OwSalUpdateIpHostParams salParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    salParams.dhcpv6Cfg.stopFlag = FALSE;
    salParams.dhcpv6Cfg.oldPid = oldPid;
    salParams.dhcpv6Cfg.ifNameP = ifNameP;
    if ((ret = _owsal_updateIpHost(OWSAL_UPDTIPHOST_DHCPV6, NULL,
      &salParams)) != BCMRET_SUCCESS)
    {
        omciLog_error("_owsal_updateIpHost(DHCPV6) failed, "
          "oidPid=%d, ifNameP=%s, ret=%d",
          salParams.dhcpv6Cfg.oldPid, salParams.dhcpv6Cfg.ifNameP, ret);
    }

    return salParams.dhcpv6Cfg.newPid;
}

/*****************************************************************************
*  FUNCTION:  stopIpv4DhcpClient
*  PURPOSE:   Stop DHCPv6 client action.
*  PARAMETERS:
*      pid - existing DHCP client pid.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void stopIpv6DhcpClient(SINT32 pid)
{
    if (pid)
    {
        OwSalUpdateIpHostParams salParams = {0};

        salParams.dhcpv6Cfg.stopFlag = TRUE;
        salParams.dhcpv6Cfg.oldPid = pid;
        (void)_owsal_updateIpHost(OWSAL_UPDTIPHOST_DHCPV6, NULL, &salParams);
    }
}

/*****************************************************************************
*  FUNCTION:  configIpv6Interface
*  PURPOSE:   Trigger the IPv6 host configuration action on the OS. This
*             function is invoked if OmciDmIpv6HostPrivateData is changed,
*             or if Ipv6HostConfigDataObject is changed with new IP
*             information, either by DHCP or static configuration.
*  PARAMETERS:
*      bcmIpv6HostP - pointer to OmciDmIpv6HostPrivateData.
*      ipv6HostP - pointer to Ipv6HostConfigDataObject.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void configIpv6Interface(OmciDmIpv6HostPrivateData *bcmIpv6HostP,
  Ipv6HostConfigDataObject *ipv6HostP)
{
    OwSalUpdateIpHostParams salParams = {0};

    omciLog_debug("Enter, meId=%u, ifNameP=%s",
      bcmIpv6HostP->meId, bcmIpv6HostP->ifName);

    /* Do nothing if the interface does not exist yet. */
    if (bcmIpv6HostP->ifName[0] == '\0')
    {
        omciLog_error("IP host interface not created yet, meId=%u",
          bcmIpv6HostP->meId);
        return;
    }

    salParams.hostv6Cfg.delFlag = FALSE;
    salParams.hostv6Cfg.ifNameP = bcmIpv6HostP->ifName;
    salParams.hostv6Cfg.connectionStatus = bcmIpv6HostP->connectionStatus;
    salParams.hostv6Cfg.meId = MEID(ipv6HostP);
    salParams.hostv6Cfg.ipOptions = ipv6HostP->ipOptions;

    /* Use "current" address updated by either DHCP or static configuration. */
    getIpv6AddrFromHexStr(&(salParams.hostv6Cfg.cfgData.ipAddr),
      ipv6HostP->currentAddressTable);
    getIpv6AddrFromHexStr(&(salParams.hostv6Cfg.cfgData.defaultRouter),
      ipv6HostP->currentDefaultRouterTable);

    if (_owsal_updateIpHost(OWSAL_UPDTIPHOST_HOSTV6, NULL,
      &salParams) != BCMRET_SUCCESS)
    {
        omciLog_error("_owsal_updateIpHost(HOSTV6) failed, "
          "meId=%u, ifNameP=%s",
          bcmIpv6HostP->meId, bcmIpv6HostP->ifName);
    }
}

/*****************************************************************************
*  FUNCTION:  deactivateIpv4Interface
*  PURPOSE:   Trigger the IP host deactivation action on the OS.
*  PARAMETERS:
*      bcmIpHostP - pointer to OmciDmIpv6HostPrivateData.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void deactivateIpv6Interface(OmciDmIpv6HostPrivateData *bcmIpHostP)
{
    OwSalUpdateIpHostParams salParams = {0};

    salParams.hostv6Cfg.delFlag = TRUE;
    salParams.hostv6Cfg.connectionStatus = OMCI_CONN_UNCONFIGURE;
    salParams.hostv6Cfg.ifNameP = bcmIpHostP->ifName;
    salParams.hostv6Cfg.meId = bcmIpHostP->meId;
    if (_owsal_updateIpHost(OWSAL_UPDTIPHOST_HOSTV6, NULL, &salParams)
      != BCMRET_SUCCESS)
    {
        omciLog_error("_owsal_updateIpHost(HOSTV6) failed, "
          "meId=%d, ifNameP=%s",
          bcmIpHostP->meId, bcmIpHostP->ifName);
    }
}

/*****************************************************************************
*  FUNCTION:  ipHostConfigDataAction
*  PURPOSE:   IP host actions.
*  PARAMETERS:
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet ipHostConfigDataAction(OmciIpv4HostUpdateContext *ctxP)
{
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);
    omciMwRetOnInvalidArg(ctxP->ipHostP);
    omciMwRetOnInvalidArg(ctxP->bcmIpHostP);

    switch (ctxP->action)
    {
        case IPHCACT_STARTDHCPV4:
        {
             ctxP->newDhcpcPid = startIpv4DhcpClient(
               ctxP->bcmIpHostP->ifName,
               ctxP->ipHostP->ontId, ctxP->bcmIpHostP->dhcpcPid);
            break;
        }
        case IPHCACT_STOPDHCPV4:
        {
            stopIpv4DhcpClient(ctxP->currDhcpcPid);
            break;
        }
        case IPHCACT_ACTHOSTV4:
        {
            configIpv4Interface(ctxP->bcmIpHostP, ctxP->ipHostP);
            break;
        }
        case IPHCACT_DEACTHOSTV4:
        {
            deactivateIpv4Interface(ctxP->bcmIpHostP);
            break;
        }
        case IPHCACT_NONE:
        {
            break;
        }
        default:
        {
            ret = BCMRET_INVALID_ARGUMENTS;
            omciLog_error("Unexpected action %d", ctxP->action);
            break;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  ipv6HostConfigDataAction
*  PURPOSE:   IP host actions.
*  PARAMETERS:
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet ipv6HostConfigDataAction(OmciIpv6HostUpdateContext *ctxP)
{
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);
    omciMwRetOnInvalidArg(ctxP->ipv6HostP);
    omciMwRetOnInvalidArg(ctxP->bcmIpv6HostP);

    switch (ctxP->action)
    {
        case IPHCACT_STARTDHCPV6:
        {
            ctxP->newDhcpcPid = startIpv6DhcpClient(
              ctxP->bcmIpv6HostP->ifName,
              ctxP->bcmIpv6HostP->dhcpcPid);
            break;
        }
        case IPHCACT_STOPDHCPV6:
        {
            stopIpv6DhcpClient(ctxP->currDhcpcPid);
            break;
        }
        case IPHCACT_ACTHOSTV6:
        {
            configIpv6Interface(ctxP->bcmIpv6HostP, ctxP->ipv6HostP);
            break;
        }
        case IPHCACT_DEACTHOSTV6:
        {
            deactivateIpv6Interface(ctxP->bcmIpv6HostP);
            break;
        }
        case IPHCACT_NONE:
        {
            break;
        }
        default:
        {
            ret = BCMRET_INVALID_ARGUMENTS;
            omciLog_error("Unexpected action %d", ctxP->action);
            break;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_startStopIpHostConfigDataDhcpClient
*  PURPOSE:   Start or stop the DHCP client.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_startStopIpHostConfigDataDhcpClient(OmciObjKey *rObjKeyP,
  OmciIpv4HostUpdateContext *ctxP)
{
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(rObjKeyP);
    omciMwRetOnInvalidArg(ctxP);

    ret = ipHostConfigDataAction(ctxP);

    omciMwLLTrace("oidMeId(%u,%u), action=%d, ret=%d\n",
      rObjKeyP->oid, rObjKeyP->meId, ctxP->action, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_startStopIpv6HostConfigDataDhcpClient
*  PURPOSE:   Start or stop the DHCP client.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_startStopIpv6HostConfigDataDhcpClient(OmciObjKey *rObjKeyP,
  OmciIpv6HostUpdateContext *ctxP)
{
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(rObjKeyP);
    omciMwRetOnInvalidArg(ctxP);

    ret = ipv6HostConfigDataAction(ctxP);

    omciMwLLTrace("oidMeId(%u,%u), action=%d, ret=%d\n",
      rObjKeyP->oid, rObjKeyP->meId, ctxP->action, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_configIpHostConfigDataTcpUdpTosRules
*  PURPOSE:   Configure TCP/UDP rules on IP host ME.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_configIpHostConfigDataTcpUdpTosRules(OmciObjKey *rObjKeyP,
  OmciTcpUdpUpdateContext *ctxP)
{
    OwSalUpdateIpHostParams salParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(rObjKeyP);
    omciMwRetOnInvalidArg(ctxP);
    omciMwRetOnInvalidArg(ctxP->ipHostP);
    omciMwRetOnInvalidArg(ctxP->bcmIpHostP);
    omciMwRetOnInvalidArg(ctxP->tcpUdpObjP);

    salParams.tcpUdpCfg.addFlag = ctxP->isAdd;
    salParams.tcpUdpCfg.ipHostMeId = MEID(ctxP->ipHostP);
    salParams.tcpUdpCfg.ipHostOptions = ctxP->ipHostP->ipOptions;
    salParams.tcpUdpCfg.ifNameP = ctxP->bcmIpHostP->ifName;

    salParams.tcpUdpCfg.cfgData.meId = MEID(ctxP->tcpUdpObjP);
    salParams.tcpUdpCfg.cfgData.portId = ctxP->tcpUdpObjP->portId;
    salParams.tcpUdpCfg.cfgData.protocol = ctxP->tcpUdpObjP->protocol;
    salParams.tcpUdpCfg.cfgData.tos = ctxP->tcpUdpObjP->tos;

    ret = _owsal_updateIpHost(OWSAL_UPDTIPHOST_TCPUDPTOSRULES, NULL,
      &salParams);

    omciMwLLTrace("oidMeId(%u,%u), isAdd=%d, ret=%d\n",
      rObjKeyP->oid, rObjKeyP->meId, ctxP->isAdd, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_configTr069MgmtServerAcsNetAddr
*  PURPOSE:   Configure ACS nework address related to TR-069 Management
*             Server ME.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_configTr069MgmtServerAcsNetAddr(OmciObjKey *rObjKeyP,
  OmciAcsNetAddrUpdateContext *ctxP)
{
    UINT8 *usernameP = NULL;
    UINT8 *passwordP = NULL;
    UINT32 usernameSize = 0;
    UINT32 passwordSize = 0;
    OwSalResourceId rcId = {0};
    OwSalUpdateParams salParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(rObjKeyP);
    omciMwRetOnInvalidArg(ctxP);
    omciMwRetOnInvalidArg(ctxP->tr069ObjP);

    if (ctxP->authObjP != NULL)
    {
        (void)omciUtl_hexStringToBinaryBuf(ctxP->authObjP->username1,
          &usernameP, &usernameSize);
        (void)omciUtl_hexStringToBinaryBuf(ctxP->authObjP->password,
          &passwordP, &passwordSize);

        /*
         * usernameP/passwordP are raw binary buffers of exactly their
         * decoded size with no NUL terminator, but the debug log below and
         * the downstream CMSMEM_REPLACE_STRING_FLAGS() consumer of
         * salParams.acsCfg.usernameP/passwordP require a NUL-terminated
         * C string. Terminate them in place, bounded by their decoded size.
         */
        omciMem_binBufTerminate(usernameP, usernameSize);
        omciMem_binBufTerminate(passwordP, passwordSize);

#ifdef OMCI_SECDATA_DEBUG
        omciLog_debug("foundAuth, username=%s, password=%s",
          usernameP, passwordP);
#else
        omciLog_debug("foundAuth, username=<redacted>, password=<redacted>");
#endif /* OMCI_SECDATA_DEBUG */
    }

    setOidMeIdKey(rcId.oidMeId, rObjKeyP->oid, rObjKeyP->meId);

    salParams.acsCfg.action = OMCI_ACTION_EDIT;
    setOidMeIdKey(salParams.acsCfg.linkedMe,
      ctxP->linkedMe.oid, ctxP->linkedMe.meId);
    salParams.acsCfg.enable = (ctxP->tr069ObjP->adminState ==
          ME_ADMIN_STATE_UNLOCKED) ? TRUE : FALSE;
    salParams.acsCfg.associatedTag = ctxP->tr069ObjP->associatedTag;
    salParams.acsCfg.acsP = ctxP->acsP;
    salParams.acsCfg.usernameP = usernameP;
    salParams.acsCfg.passwordP = passwordP;
    (void)_owsal_updateGen(OWSAL_UPDT_OMCICFG, &rcId, &salParams);

    omciMem_free(usernameP);
    omciMem_free(passwordP);

    omciMwLLTrace("oidMeId(%u,%u), acsP=%s, ret=%d\n",
      rObjKeyP->oid, rObjKeyP->meId, ctxP->acsP, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_ipHostConfigDataObj_create
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_ipHostConfigDataObj_create(OmciMwObjInfo *iObjInfoP,
  OmciIpv4HostUpdateContext *ctxP __attribute__((unused)))
{
    IpHostConfigDataObject *objP =
      (IpHostConfigDataObject*)iObjInfoP->objP;
    OwSalResourceId rcId = {0};
    BcmRet ret = BCMRET_SUCCESS;

    /* Create corresponding GPON DB object. */
    setOidMeIdKey(rcId.oidMeId, OID(objP), MEID(objP));
    ret = _owsal_updateGen(OWSAL_UPDT_ADDOBJ, &rcId, NULL);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_ipHostConfigDataObj_set
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_ipHostConfigDataObj_set(OmciMwObjInfo *iObjInfoP,
  OmciIpv4HostUpdateContext *ctxP)
{
    IpHostConfigDataObject *objP =
      (IpHostConfigDataObject*)iObjInfoP->objP;
    OwSalResourceId rcId = {0};
    OwSalUpdateParams salParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);

    /* Update corresponding GPON DB object. */
    setOidMeIdKey(rcId.oidMeId, OID(objP), MEID(objP));
    salParams.autoObj.omciObjP = objP;
    salParams.autoObj.bcmPrivDataP = omciDm_getIpHostPrivateData(MEID(objP));
    ret = _owsal_updateGen(OWSAL_UPDT_SETOBJ, &rcId, &salParams);
    omciLogMeIdMsgOnErr("_owsal_updateGen(SETOBJ) failed", MEID(objP), ret);

    ret = ipHostConfigDataAction(ctxP);
    omciLogMeIdMsgOnErr("ipHostConfigDataAction() failed", MEID(objP), ret);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_ipHostConfigDataObj_delete
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_ipHostConfigDataObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciIpv4HostUpdateContext *ctxP __attribute__((unused)))
{
    IpHostConfigDataObject *objP =
      (IpHostConfigDataObject*)iObjInfoP->objP;
    OwSalResourceId rcId = {0};
    BcmRet ret = BCMRET_SUCCESS;

    /* Delete corresponding GPON DB object. */
    setOidMeIdKey(rcId.oidMeId, OID(objP), MEID(objP));
    ret = _owsal_updateGen(OWSAL_UPDT_DELOBJ, &rcId, NULL);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_ipv6HostConfigDataObj_create
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_ipv6HostConfigDataObj_create(OmciMwObjInfo *iObjInfoP,
  OmciIpv6HostUpdateContext *ctxP __attribute__((unused)))
{
    Ipv6HostConfigDataObject *objP =
      (Ipv6HostConfigDataObject*)iObjInfoP->objP;
    OwSalResourceId rcId = {0};
    BcmRet ret = BCMRET_SUCCESS;

    /* Create corresponding GPON DB object. */
    setOidMeIdKey(rcId.oidMeId, OID(objP), MEID(objP));
    ret = _owsal_updateGen(OWSAL_UPDT_ADDOBJ, &rcId, NULL);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_ipv6HostConfigDataObj_set
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_ipv6HostConfigDataObj_set(OmciMwObjInfo *iObjInfoP,
  OmciIpv6HostUpdateContext *ctxP)
{
    Ipv6HostConfigDataObject *objP =
      (Ipv6HostConfigDataObject*)iObjInfoP->objP;
    OwSalResourceId rcId = {0};
    OwSalUpdateParams salParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);

    /* Update corresponding GPON DB object. */
    setOidMeIdKey(rcId.oidMeId, OID(objP), MEID(objP));
    salParams.autoObj.omciObjP = objP;
    salParams.autoObj.bcmPrivDataP = omciDm_getIpv6HostPrivateData(MEID(objP));
    ret = _owsal_updateGen(OWSAL_UPDT_SETOBJ, &rcId, &salParams);
    omciLogMeIdMsgOnErr("_owsal_updateGen(SETOBJ) failed", MEID(objP), ret);

    ret = ipv6HostConfigDataAction(ctxP);
    omciLogMeIdMsgOnErr("ipv6HostConfigDataAction() failed", MEID(objP), ret);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_ipv6HostConfigDataObj_delete
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_ipv6HostConfigDataObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciIpv6HostUpdateContext *ctxP __attribute__((unused)))
{
    Ipv6HostConfigDataObject *objP =
      (Ipv6HostConfigDataObject*)iObjInfoP->objP;
    OwSalResourceId rcId = {0};
    BcmRet ret = BCMRET_SUCCESS;

    /* Delete corresponding GPON DB object. */
    setOidMeIdKey(rcId.oidMeId, OID(objP), MEID(objP));
    ret = _owsal_updateGen(OWSAL_UPDT_DELOBJ, &rcId, NULL);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

