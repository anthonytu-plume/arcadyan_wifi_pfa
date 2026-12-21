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
*      Linux interface utility functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omcicust_defs.h"
#include "omcipal_api.h"
#include "omcipal_util.h"
#include "bcm_boardctl.h"


/* ---- Private Constants and Types --------------------------------------- */

#define SIMVLANIF_FILE_NAME    "/tmp/fakevlanintf"
#define SIMVLANIF_TEMP_NAME    "/tmp/tempvlanintf"


/* ---- Macro API definitions --------------------------------------------- */

/* Trace. */
#define palIfTrace(fmt, arg...) \
  omciPalTrace(OMCI_DEBUG_MODULE_PAL, "palif", __FUNCTION__, fmt, ##arg)


/* ---- Private Function Prototypes --------------------------------------- */

static UINT32 getOmciDomainDevNum(UBOOL8 *hasVeipP);
static void initOmciManagedDevNames(UINT32 devIfNum, UBOOL8 hasVeip);


/* ---- Private Variables ------------------------------------------------- */

/*
 * Array of pointers to the names of OMCI-managed network devices.
 * Access serialized by top-level OMCI MIB lock (see omcimib_wrap.h).
 */
static OmciIfOwnerInfo *omciDomainIfNames = NULL;
static UINT32 omciDomainIfNum = 0;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  palUtil_addInterfaceToBridge
*  PURPOSE:   Add the given interface to the given bridge.
*  PARAMETERS:
*      ifcName - interface name.
*      toBridge - bridge name.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet palUtil_addInterfaceToBridge(const char *ifcName, const char *toBridge)
{
    char cmd[BUFLEN_1024] = {0};
    BcmRet ret = BCMRET_SUCCESS;

    if ((ifcName == NULL) || (toBridge == NULL))
    {
        omciLog_error("Invalid input, ifcName=%p, toBridge=%p",
          ifcName, toBridge);
        return BCMRET_INVALID_ARGUMENTS;
    }

    if (!omciUtl_isValidIfName(ifcName) || !omciUtl_isValidIfName(toBridge))
    {
        omciLog_error("Invalid interface or bridge name detected");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Add ifcName to bridge. */
    snprintf(cmd, sizeof(cmd), "brctl addif %s %s >/dev/null 2>&1",
      toBridge, ifcName);
    palSystemAction("omci_pal", cmd);

    palIfTrace("ifName=%s, toBridge=%s, ret=%d\n", ifcName, toBridge, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  palUtil_isInterfaceUp
*  PURPOSE:   Check whether the given interface is up.
*  PARAMETERS:
*      ifName - interface name.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 palUtil_isInterfaceUp(const char *ifName)
{
    int skfd = -1;
    UBOOL8 isUp = FALSE;
    struct ifreq ifr;

    if (ifName == NULL)
    {
        omciLog_error("ifName is NULL");
        return isUp;
    }

    if ((skfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        omciLog_error("socket() failed, skfd=%d", skfd);
        return isUp;
    }

    snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "%s", ifName);

    /* if interface is brname:0 and
     * there is no binding IP address then return down
     */

    if (strchr(ifName, ':') != NULL)
    {
        if (ioctl(skfd, SIOCGIFADDR, &ifr) < 0)
        {
            goto out;
        }
    }

    if (ioctl(skfd, SIOCGIFFLAGS, &ifr) >= 0)
    {
        if ((ifr.ifr_flags & IFF_UP) != 0)
        {
            isUp = TRUE;
        }
    }

out:
    if (skfd >= 0)
    {
        close(skfd);
    }

    return isUp;
}

/*****************************************************************************
*  FUNCTION:  palUtil_getInterfaceIndex
*  PURPOSE:   Retrieve index of the given interface.
*  PARAMETERS:
*      ifName - interface name.
*  RETURNS:
*      Interface index.
*  NOTES:
*      None.
*****************************************************************************/
SINT32 palUtil_getInterfaceIndex(const char *ifName)
{
    int skfd = 0;
    SINT32 ifindex = -1;
    struct ifreq ifr;

    if (ifName == NULL)
    {
        omciLog_error("ifName is NULL");
        return ifindex;
    }

    if ((skfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        omciLog_error("socket() failed, skfd=%d", skfd);
        return ifindex;
    }

    snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "%s", ifName);
    if (ioctl(skfd, SIOCGIFINDEX, &ifr) < 0)
    {
        omciLog_debug("ifName=%s not exist", ifName);
        ifindex = 0;
    }
    else
    {
        ifindex = ifr.ifr_ifindex;
    }

    close(skfd);

    return ifindex;
}

/*****************************************************************************
*  FUNCTION:  getOmciDomainDevNum
*  PURPOSE:   Get the number of OMCI-managed network devices.
*  PARAMETERS:
*      hasVeipP - TRUE if OMCI manages VEIP, FALSE otherwise.
*  RETURNS:
*      Number of OMCI-managed network devices.
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 getOmciDomainDevNum(UBOOL8 *hasVeipP)
{
    UINT32 portIdx;
    UINT32 devIfNum = 1;  /* Always include GPON_DEV_IFNAME. */
    UBOOL8 hasVeip = FALSE;
    OmciInvEthPortInfo *portInfoP = palGetEthUniPortInfo();

    for (portIdx = 0; portIdx < palGetEthUniNum(); portIdx++, portInfoP++)
    {
        if (portInfoP->exist != FALSE)
        {
            if ((portInfoP->portType == OMCI_ETH_PORT_TYPE_RG) ||
              (portInfoP->portType == OMCI_ETH_PORT_TYPE_RG_ONT))
            {
                hasVeip = TRUE;
            }
            else if (portInfoP->portType == OMCI_ETH_PORT_TYPE_ONT)
            {
#ifdef OMCI_FLOW_DEBUG
                /* Skip the Ethernet port used as GPON interface. */
                if (strcmp(portInfoP->ifName, GPON_DEV_IFNAME) != 0)
#endif /* OMCI_FLOW_DEBUG */
                {
                    devIfNum++;
                }
            }
        }
    }

    if (hasVeip == TRUE)
    {
        devIfNum++;
    }

    *hasVeipP = hasVeip;

    return devIfNum;
}

/*****************************************************************************
*  FUNCTION:  initOmciManagedDevNames
*  PURPOSE:   Initialize the list of OMCI-managed network devices.
*  PARAMETERS:
*      devIfNum - Number of OMCI-managed network devices.
*      hasVeip - TRUE if OMCI manages VEIP, FALSE otherwise.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initOmciManagedDevNames(UINT32 devIfNum, UBOOL8 hasVeip)
{
    UINT32 portIdx;
    OmciInvEthPortInfo *portInfoP = palGetEthUniPortInfo();
    OmciIfOwnerInfo *ifInfoP = NULL;

    if (devIfNum == 0)
    {
        omciLog_error("Invalid devIfNum=%u", devIfNum);
        return;
    }

    omciMem_freeAndNullPtr(omciDomainIfNames);

    omciDomainIfNames = omciMem_alloc(devIfNum * sizeof(OmciIfOwnerInfo));
    if (omciDomainIfNames == NULL)
    {
        omciLog_error("omciMem_alloc() failed, devIfNum=%u", devIfNum);
        omciDomainIfNum = 0;
        return;
    }

    ifInfoP = omciDomainIfNames;

    /*
     * Always add GPON_DEV_IFNAME. Mark it shared because startup scripts
     * or other applications may install TC rules on reserved chains that
     * omcid does not own; omcid must not wipe the qdisc (which would
     * destroy those rules).
     */
    ifInfoP->ifNameP = GPON_DEV_IFNAME;
    ifInfoP->isShared = TRUE;
    ifInfoP++;

    if (hasVeip == TRUE)
    {
        /*
         * VEIP is owned by OMCI, but it is visible (sometimes
         * configurable) by Gateway.
         */
        ifInfoP->ifNameP = OMCI_VEIP_IF_NAME;
        ifInfoP->isShared = TRUE;
        ifInfoP++;
    }

    /* Add OMCI-managed network devices. */
    portInfoP = palGetEthUniPortInfo();
    for (portIdx = 0; portIdx < palGetEthUniNum(); portIdx++, portInfoP++)
    {
        if ((portInfoP->exist != FALSE) && (portInfoP->portType ==
          OMCI_ETH_PORT_TYPE_ONT))
        {
#ifdef OMCI_FLOW_DEBUG
            /* Skip the Ethernet port used as GPON interface. */
            if (strcmp(portInfoP->ifName, GPON_DEV_IFNAME) != 0)
#endif /* OMCI_FLOW_DEBUG */
            {
                ifInfoP->ifNameP = portInfoP->ifName;
                ifInfoP->isShared = FALSE;
                ifInfoP++;
            }
        }
    }
}

/*****************************************************************************
*  FUNCTION:  palUtil_initOmciManagedDevNames
*  PURPOSE:   Initialize the list of OMCI-managed network devices.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void palUtil_initOmciManagedDevNames(void)
{
    UBOOL8 hasVeip = FALSE;

    /* First obtain the number of OMCI-managed network devices. */
    omciDomainIfNum = getOmciDomainDevNum(&hasVeip);

    initOmciManagedDevNames(omciDomainIfNum, hasVeip);
}

/*****************************************************************************
*  FUNCTION:  palUtil_getOmciDomainDevNum
*  PURPOSE:   Get number of OMCI-managed network devices.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Number of OMCI-managed network devices.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 palUtil_getOmciDomainDevNum(void)
{
    return omciDomainIfNum;
}

/*****************************************************************************
*  FUNCTION:  palUtil_getOmciDomainDevNames
*  PURPOSE:   Get list of OMCI-managed network device names.
*  PARAMETERS:
*      None.
*  RETURNS:
*      List of interface names.
*  NOTES:
*      None.
*****************************************************************************/
OmciIfOwnerInfo *palUtil_getOmciDomainDevNames(void)
{
    return omciDomainIfNames;
}

/*****************************************************************************
*  FUNCTION:  palUtil_getEthUniIfName
*  PURPOSE:   Get Ethernet port interface name by OAM index.
*  PARAMETERS:
*      portIdx - 0-based ETH port oamIdx.
*      ifNameP - pointer to the interface name.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet palUtil_getEthUniIfName(UINT32 portIdx, OmciIfName *ifNameP)
{
    OmciInvEthPortInfo *portInfoP = palGetEthUniPortInfo();
    BcmRet ret = BCMRET_SUCCESS;

    if (portIdx >= palGetEthUniNum())
    {
        omciLog_error("Invalid portIdx=%u, max=%u", portIdx, palGetEthUniNum());
        return BCMRET_INVALID_ARGUMENTS;
    }

    memset(ifNameP, 0, sizeof(OmciIfName));

    portInfoP += portIdx;
    if (portInfoP->exist != FALSE)
    {
        snprintf(ifNameP->name, sizeof(ifNameP->name), "%s", portInfoP->ifName);
        ret = BCMRET_SUCCESS;
    }
    else
    {
        ret = BCMRET_INTERNAL_ERROR;
    }

    palIfTrace("portIdx=%u, ifName=%s, ret=%d\n",
      portIdx, getOmciIfNameStr(ifNameP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  palUtil_traverseOmciManagedEthPorts
*  PURPOSE:   Traverse OMCI-managed ETH UNI ports.
*  PARAMETERS:
*      cbFuncP - user supplied callback function.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void palUtil_traverseOmciManagedEthPorts(PAL_ETHUNICB cbFuncP)
{
    UINT32 portIdx;
    OmciUniTp_t uniPort = {0};
    OmciInvEthPortInfo *portInfoP = palGetEthUniPortInfo();

    for (portIdx = 0; portIdx < palGetEthUniNum(); portIdx++, portInfoP++)
    {
        if ((portInfoP->exist != FALSE) && (portInfoP->portType ==
          OMCI_ETH_PORT_TYPE_ONT))
        {
            if (cbFuncP != NULL)
            {
                uniPort.phyType = OMCI_PHY_ETHERNET;
                uniPort.phyId = portIdx;
                cbFuncP(&uniPort, portInfoP->ifName);
            }
        }
    }
}

/*****************************************************************************
*  FUNCTION:  palUtil_debugDumpOmciManagedDevNames
*  PURPOSE:   Debug function to dump OMCI managed network devices.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void palUtil_debugDumpOmciManagedDevNames(void)
{
    UINT32 devIfNum = omciDomainIfNum;
    OmciIfOwnerInfo *devIfNames = omciDomainIfNames;
    UINT16 offset = 0, wrote = 0, max = BUFLEN_512;
    char cmd[BUFLEN_512] = {0};
    UINT32 i;

    omciPrintf("-----------------------------------------------------\n");
    omciPrintf("OMCI managed network devices: total=%u\n", devIfNum);

    for (i = 0; i < devIfNum; i++)
    {
        wrote = snprintf(&cmd[offset], max - offset, "%s",
          devIfNames[i].ifNameP);
        offset += wrote;

        wrote = snprintf(&cmd[offset], max - offset,
          ((devIfNames[i].isShared == TRUE) ? "(shared) " : " "));
        offset += wrote;

        if (offset >= OMCI_PRINT_CHAR_PER_LINE)
        {
            omciPrintf("%s\n", cmd);
            offset = 0;
            wrote = 0;
        }
    }

    if (offset > 0)
    {
        omciPrintf("%s\n", cmd);
    }
}
