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
*      The implementation of Platform Adaptation Layer (PAL) for
*      OMCI-managed Linux interfaces.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "ctlutils_api.h"
#include "omcicust_defs.h"
#include "omcipal_api.h"
#include "omcipal_util.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

/* Trace. */
#define palIfTrace(fmt, arg...) \
  omciPalTrace(OMCI_DEBUG_MODULE_PAL, "palif", __FUNCTION__, fmt, ##arg)


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  owpal_if_initModule
*  PURPOSE:   PAL Interface module initialization.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_if_initModule(void)
{
    palIfTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_if_reinit
*  PURPOSE:   PAL Interface module re-initialization after the OMCI process
*             obtains settings.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_if_reinit(void)
{
    palUtil_initOmciManagedDevNames();

    palIfTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_if_reset
*  PURPOSE:   Additional actions when OMCI is restored to default.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      In most cases, the underlying configurations are removed/restored
*      by the OMCI CRUD handlers. Only handle exceptions here.
*****************************************************************************/
void owpal_if_reset(void)
{
    palIfTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_if_exit
*  PURPOSE:   Additional actions when the OMCI process exits.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      In most cases, the underlying configurations are removed/restored
*      by the OMCI CRUD handlers. Only handle exceptions here.
*****************************************************************************/
void owpal_if_exit(void)
{
    palIfTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_if_getInterfaceName
*  PURPOSE:   Get interface name based on physical port type and id.
*  PARAMETERS:
*      phyType - physical port type.
*      phyId - physical port id.
*      ifNameP - Returned interface name.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Caller should free ifNameP when it is not used anymore.
*****************************************************************************/
BcmRet owpal_if_getInterfaceName(OmciPhyType phyType, UINT32 phyId,
  char **ifNameP)
{
    char ifName[OMCI_IFNAME_LEN] = {0};
    BcmRet ret = BCMRET_SUCCESS;

    if (ifNameP == NULL)
    {
        omciLog_error("ifNameP=NULL, ret=%d", BCMRET_INVALID_ARGUMENTS);
        return BCMRET_INVALID_ARGUMENTS;
    }

    switch (phyType)
    {
        case OMCI_PHY_ETHERNET:
            if (owpal_eth_getUniIfName(phyId, ifName, OMCI_IFNAME_LEN) != 0)
            {
                ret = BCMRET_INTERNAL_ERROR;
            }
            break;
        case OMCI_PHY_MOCA:
            snprintf(ifName, sizeof(ifName), "moca%d", phyId);
            break;
        case OMCI_PHY_VEIP:
            snprintf(ifName, sizeof(ifName), "%s", VEIP_DEV_INTERFACE);
            break;
        case OMCI_PHY_POTS:
            snprintf(ifName, sizeof(ifName), "voip%d", phyId);
            break;
        case OMCI_PHY_GPON:
            snprintf(ifName, sizeof(ifName), "gpon%d", phyId);
            break;
        default:
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
    }

    if (ret == BCMRET_SUCCESS)
    {
        omciMem_strrep(*ifNameP, ifName);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_if_getVirtualInterfaceName
*  PURPOSE:   Construct VLAN interface name based on physical port termination
*             id and device Id.
*  PARAMETERS:
*      phyType - physical port type.
*      phyId - physical port id.
*      devId - device id.
*      virtualNameP - virtual interface name.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Caller should free virtualName when it is not used anymore.
*****************************************************************************/
BcmRet owpal_if_getVirtualInterfaceName(OmciPhyType phyType, UINT32 phyId,
  UINT32 devId, char **virtualNameP)
{
    char ifName[OMCI_IFNAME_LEN] = {0};
    BcmRet ret = BCMRET_SUCCESS;

    if (virtualNameP == NULL)
    {
        omciLog_error("virtualNameP=NULL, ret=%d", BCMRET_INVALID_ARGUMENTS);
        return BCMRET_INVALID_ARGUMENTS;
    }

    switch (phyType)
    {
        case OMCI_PHY_ETHERNET:
            owpal_eth_getVirtualIfName(phyId, devId, ifName,
              sizeof(ifName));
            break;
        case OMCI_PHY_MOCA:
            snprintf(ifName, sizeof(ifName), "moca%d.%d", phyId, devId);
            break;
        case OMCI_PHY_POTS:
            snprintf(ifName, sizeof(ifName), "voip%d.%d", phyId, devId);
            break;
        case OMCI_PHY_GPON:
            snprintf(ifName, sizeof(ifName), "gpon%d.%d", phyId, devId);
            break;
        default:
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
    }

    if (ret == BCMRET_SUCCESS)
    {
        omciMem_strrep(*virtualNameP, ifName);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_if_getUniVlanInterfaces
*  PURPOSE:   Get VLAN interface names for the given UNI.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      brgIdP - pointer to the OMCI bridge associated with the UNI.
*      ifNamesP - pointer to the resulting interface names.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_if_getUniVlanInterfaces(OmciUniTp_t *uniPortP, OwPalBrgId *brgIdP,
  OmciDmVlanIfNames *ifNamesP)
{
    char *devIfName = NULL, *vlanIfName = NULL;
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc(((uniPortP == NULL) || (brgIdP == NULL) ||
      (ifNamesP == NULL)), "Invalid input", BCMRET_INVALID_ARGUMENTS);

    /* Get VLAN interfaces associated with the UNI. */
    if (isPhyUniIpHost(uniPortP->phyType) == TRUE)
    {
        /*
         * For IP host, devInterface is the name of the bridge it is
         * linked with, vlanInterface is bridge name + phyId.
         */
        snprintf(ifNamesP->devInterface, sizeof(ifNamesP->devInterface),
          "%s", brgIdP->name);
        snprintf(ifNamesP->vlanInterface, sizeof(ifNamesP->vlanInterface),
          "%s.%d", brgIdP->name, (UINT16)uniPortP->phyId);
    }
    else if (isPhyUniRealDev(uniPortP->phyType) == TRUE)
    {
        /*
         * For "real" UNI such as Ethernet and Moca, devInterface is the
         * name of the physical interface, vlanInterface is the physical
         * interface name + devId (bridge ID).
         */
        ret = owpal_if_getInterfaceName(uniPortP->phyType,
          uniPortP->phyId, &devIfName);
        ret = (ret != BCMRET_SUCCESS) ? ret :
          owpal_if_getVirtualInterfaceName(uniPortP->phyType,
            uniPortP->phyId, brgIdP->id, &vlanIfName);
        if (ret == BCMRET_SUCCESS)
        {
            snprintf(ifNamesP->devInterface, sizeof(ifNamesP->devInterface),
              "%s", devIfName);
            snprintf(ifNamesP->vlanInterface, sizeof(ifNamesP->vlanInterface),
              "%s", vlanIfName);
        }
        else
        {
            omciLog_error("owpal_if_getVirtualInterfaceName() failed, "
              "uniPort(%d,%u)", uniPortP->phyType, uniPortP->phyId);
        }

        omciMem_freeAndNullPtr(devIfName);
        omciMem_freeAndNullPtr(vlanIfName);
    }
    else if (isPhyUniVeip(uniPortP->phyType) == TRUE)
    {
        /*
         * For VEIP, devInterface is VEIP_DEV_INTERFACE,
         * vlanInterface is OMCI_VEIP_IF_NAME.
         */
        snprintf(ifNamesP->devInterface, sizeof(ifNamesP->devInterface),
          "%s", VEIP_DEV_INTERFACE);
        snprintf(ifNamesP->vlanInterface, sizeof(ifNamesP->vlanInterface),
          "%s", OMCI_VEIP_IF_NAME);
    }
    else
    {
        omciLog_error("uniPort(%d,%u) not supported ",
          uniPortP->phyType, uniPortP->phyId);
        ret = BCMRET_INVALID_ARGUMENTS;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_if_isInterfaceExisted
*  PURPOSE:   Check whether the given interface exists.
*  PARAMETERS:
*      ifName - interface name.
*  RETURNS:
*      TRUE - exist, FALSE - otherwise.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 owpal_if_isInterfaceExisted(const char *ifName)
{
    SINT32 ret = 0;

    ret = palUtil_getInterfaceIndex(ifName);
    return (ret > 0);
}

/*****************************************************************************
*  FUNCTION:  owpal_if_addBridgeInterface
*  PURPOSE:   Add interface for the given bridge.
*  PARAMETERS:
*      ifcName - bridge interface name.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_if_addBridgeInterface(const char *ifcName)
{
    char cmd[BUFLEN_256] = {0};
    BcmRet ret = BCMRET_SUCCESS;

    if (ifcName == NULL)
    {
        omciLog_error("Invalid input, ifcName is NULL");
        return BCMRET_INVALID_ARGUMENTS;
    }

    snprintf(cmd, sizeof(cmd), "brctl addbr %s", ifcName);
    palSystemAction("omci_pal", cmd);

    snprintf(cmd, sizeof(cmd),
      " echo %d > /sys/class/net/%s/bridge/group_fwd_mask",
      palGetBrgFwdMask(), ifcName);
    palSystemAction("omci_pal", cmd);

    snprintf(cmd, sizeof(cmd), "brctl stp %s off", ifcName);
    palSystemAction("omci_pal", cmd);
    snprintf(cmd, sizeof(cmd), "brctl setfd %s 0", ifcName);
    palSystemAction("omci_pal", cmd);

    palIfTrace("ifName=%s, ret=%d\n", ifcName, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_if_deleteBridgeInterface
*  PURPOSE:   Delete the given bridge interface.
*  PARAMETERS:
*      ifcName - bridge interface name.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_if_deleteBridgeInterface(const char *ifcName)
{
    char cmd[BUFLEN_256] = {0};
    BcmRet ret = BCMRET_SUCCESS;

    if (ifcName == NULL)
    {
        omciLog_error("Invalid ifcName");
        return BCMRET_INVALID_ARGUMENTS;
    }

    owpal_ifDown(ifcName);
    snprintf(cmd, sizeof(cmd), "brctl delbr %s", ifcName);
    palSystemAction("omci_pal", cmd);

    palIfTrace("ifName=%s, ret=%d\n", ifcName, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_if_setInterfaceState
*  PURPOSE:   Set the interface up/down.
*  PARAMETERS:
*      ifName - interface name.
*      up - TRUE: up, FALSE: down.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_if_setInterfaceState(const char *ifName, UBOOL8 up)
{
    int sockfd = 0;
    struct ifreq ifr;
    BcmRet ret = BCMRET_SUCCESS;

    if (ifName == NULL)
    {
        omciLog_error("Invalid input, ifName is NULL");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Create a channel to the NET kernel. */
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        omciLog_error("Cannot create socket to the NET kernel");
        ret = BCMRET_INTERNAL_ERROR;
    }
    else
    {
        snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "%s", ifName);
        if (ioctl(sockfd, SIOCGIFFLAGS, &ifr) != -1)
        {
            if (up == TRUE)
            {
                ifr.ifr_flags = (IFF_UP | IFF_RUNNING | IFF_MULTICAST);
            }
            else
            {
                ifr.ifr_flags &= (~IFF_UP);
            }

            if (ioctl(sockfd, SIOCSIFFLAGS, &ifr) < 0)
            {
                omciLog_error("ioctl SIOCSIFFLAGS failed on %s", ifName);
                ret = BCMRET_INTERNAL_ERROR;
            }
        }
        else
        {
            omciLog_error("ioctl SIOCGIFFLAGS failed on %s", ifName);
            ret = BCMRET_INTERNAL_ERROR;
        }

        close(sockfd);
    }

    palIfTrace("ifName=%s, up=%d, ret=%d\n", ifName, up, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  _owpal_updateIf
*  PURPOSE:   OMCI PAL update operations.
*  PARAMETERS:
*      updateType - update type.
*      rcIdP - pointer to resource id.
*      paramsP - pointer to update parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet _owpal_updateIf(eOwPalUpdateIfType updateType,
  OwPalResourceId *rcIdP, OwPalUpdateIfParams *paramsP)
{
    BcmRet ret = BCMRET_SUCCESS;
    OMCIPAL_PERF_START();

    retOnInvalidArg(rcIdP);
    retOnInvalidArg(paramsP);

    switch (updateType)
    {
        case OWPAL_UPDTIF_BRGIF:
        {
            if (paramsP->action == OMCI_ACTION_CREATE)
            {
                owpal_if_addBridgeInterface(rcIdP->ifNameP);
            }
            else if (paramsP->action == OMCI_ACTION_DELETE)
            {
                owpal_if_deleteBridgeInterface(rcIdP->ifNameP);
            }
            else
            {
                omciLog_error("Invalid action=%d", paramsP->action);
                ret = BCMRET_INVALID_ARGUMENTS;
            }
            break;
        }
        case OWPAL_UPDTIF_ADMINMODE:
        {
            ret = owpal_if_setInterfaceState(rcIdP->ifNameP,
              paramsP->adminMode);
            break;
        }
        default:
        {
            omciLog_error("Unknown updateType=%d", updateType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    OMCIPAL_PERF_END(OMCIPAL_MOD_IF);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  _owpal_getIf
*  PURPOSE:   OMCI PAL get operations.
*  PARAMETERS:
*      getType - get type.
*      rcIdP - pointer to resource id.
*      paramsP - pointer to get parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet _owpal_getIf(eOwPalGetIfType getType,
  OwPalResourceId *rcIdP __attribute__((unused)),
  OwPalGetIfParams *paramsP)
{
    BcmRet ret = BCMRET_SUCCESS;
    OMCIPAL_PERF_START();

    retOnInvalidArg(rcIdP);
    retOnInvalidArg(paramsP);

    switch (getType)
    {
        case OWPAL_GETIF_IFNAME:
        {
            ret = owpal_if_getInterfaceName(rcIdP->phyPort.phyType,
              rcIdP->phyPort.phyId, &(paramsP->ifNameP));
            break;
        }
        case OWPAL_GETIF_VIFNAME:
        {
            ret = owpal_if_getVirtualInterfaceName(rcIdP->phyPort.phyType,
              rcIdP->phyPort.phyId, paramsP->devId, &(paramsP->ifNameP));
            break;
        }
        case OWPAL_GETIF_UNIVIFNAMES:
        {
            ret = owpal_if_getUniVlanInterfaces(&(rcIdP->phyPort),
              &(paramsP->brgId), &(paramsP->portIfNames));
            break;
        }
        case OWPAL_GETIF_STATUS:
        {
            paramsP->isExisted = owpal_if_isInterfaceExisted(rcIdP->ifNameP);
            break;
        }
        default:
        {
            omciLog_error("Unknown getType=%d", getType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    OMCIPAL_PERF_END(OMCIPAL_MOD_IF);
    return ret;
}
