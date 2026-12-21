/***********************************************************************
 *
 *  Copyright (c) 2019 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2019:proprietary:omcid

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
*      The implementation of Platform Adaptation Layer (PAL) for Ethernet
*      UNI configurations. Reference: G.988, clause 9.5.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "ctlutils_api.h"
#include "omcicust_defs.h"
#include "omcipal_api.h"
#include "omcipal_util.h"
#include <linux/ethtool.h>
#include "bcm_pkt_lengths.h" /* for ENET_MAX_MTU_PAYLOAD_SIZE */
#include "ethswctl_api.h"

extern int bcm_get_linkspeed(char *ifname, int *speed, int *duplex,
  int *phycfg, int *subport);


/* ---- Private Constants and Types --------------------------------------- */

typedef struct
{
    SINT32 flags;    /* -1: to be initialized, 0: port not exist. 1: exist. */
    char ifName[OMCI_IFNAME_LEN];
} OmciPalEthPortName_t;


/* ---- Macro API definitions --------------------------------------------- */

#define palEthTrace(fmt, arg...) \
  omciPalTrace(OMCI_DEBUG_MODULE_PAL, "paleth", __FUNCTION__, fmt, ##arg)

#define IFNAME_DECL(_ifName, _portIdx, _err) \
  char *(_ifName) = bcm_enet_util_get_lan_port_name((_portIdx)); \
  if ((_ifName) == NULL) \
  { \
    return (_err); \
  }


/* ---- Private Function Prototypes --------------------------------------- */

BcmRet convertEthAutoDetectCp(UINT32 omciAdc, UINT32 *speedP,
  UINT32 *duplexP);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  owpal_eth_initModule
*  PURPOSE:   PAL ETH module initialization.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_eth_initModule(void)
{
    palEthTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_eth_reset
*  PURPOSE:   Additional actions when OMCI is restored to default.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      In most cases, the underlying configurations are removed/restored
*      by the OMCI CRUD handlers. Only handle exceptions here.
*****************************************************************************/
void owpal_eth_reset(void)
{
    palEthTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_eth_exit
*  PURPOSE:   Additional actions when the OMCI process exits.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      In most cases, the underlying configurations are removed/restored
*      by the OMCI CRUD handlers. Only handle exceptions here.
*****************************************************************************/
void owpal_eth_exit(void)
{
    palEthTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  convertEthAutoDetectCp
*  PURPOSE:   Convert OMCI auto detection config codepoints to BCM units.
*  PARAMETERS:
*      adc - OMCI ETH UNI auto detection configuration codepoints.
*      speedP - speed in BCM unit.
*      duplexP - duplex in BCM unit.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet convertEthAutoDetectCp(UINT32 omciAdc, UINT32 *speedP,
  UINT32 *duplexP)
{
    BcmRet ret = BCMRET_SUCCESS;
    UINT32 val = omciAdc & 0xFF;

    *duplexP = ((omciAdc < 0x20) && (omciAdc & 0x10)) ? 0 : 1;

    switch (val)
    {
        case 0x0:
        case 0x04:
        case 0x14:
            *speedP = 0;
            break;
        case 0x01:
        case 0x10:
        case 0x11:
            *speedP = 10;
            break;
        case 0x02:
        case 0x12:
        case 0x30:
            *speedP = 100;
            break;
        case 0x03:
        case 0x13:
        case 0x20:
            *speedP = 1000;
            break;
        case 0x05:
            *speedP = 10000;
            break;
        case 0x06:
            *speedP = 2500;
            break;
        case 0x07:
            *speedP = 5000;
            break;
        default:
            omciLog_error("Invalid/unsupported autoDetectCfg codepoint 0x%x",
              omciAdc);
            ret = BCMRET_INVALID_ARGUMENTS;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  convertEthUniStatus
*  PURPOSE:   Convert ETH UNI status from raw format to OMCI code point.
*  PARAMETERS:
*      statusP - pointer to the port status.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void convertEthUniStatus(EthUniStatus *statusP)
{
    omciLog_debug("Raw linkState=%d, speed=%d, duplex=%d",
      statusP->raw.linkState, statusP->raw.speed, statusP->raw.duplex);

    switch (statusP->raw.speed)
    {
        case SPEED_10:
            statusP->omci.speed = OMCI_LINE_SENSE_10;
            break;
        case SPEED_100:
            statusP->omci.speed = OMCI_LINE_SENSE_100;
            break;
        case SPEED_1000:
            statusP->omci.speed = OMCI_LINE_SENSE_1000;
            break;
        case SPEED_2500:
            statusP->omci.speed = OMCI_LINE_SENSE_2500;
            break;
        case SPEED_5000:
            statusP->omci.speed = OMCI_LINE_SENSE_5000;
            break;
        case SPEED_10000:
            statusP->omci.speed = OMCI_LINE_SENSE_10000;
            break;
        default:
            statusP->omci.speed = OMCI_LINE_SENSE_UNK;
            break;
    }

    statusP->omci.duplex = (statusP->raw.duplex == 0) ?
      OMCI_LINE_HALF_DUPLEX : OMCI_LINE_FULL_DUPLEX;

    if ((statusP->raw.phycfg & PHY_CAP_10000) != 0)
    {
        statusP->omci.unitType = OMCI_CPTYPE_10G_ETH;
    }
    else if ((statusP->raw.phycfg & PHY_CAP_2500) != 0)
    {
        statusP->omci.unitType = OMCI_CPTYPE_2P5G_ETH;
    }
    else if ((statusP->raw.phycfg & PHY_CAP_5000) != 0)
    {
        statusP->omci.unitType = OMCI_CPTYPE_5G_ETH;
    }
    else if ((statusP->raw.phycfg & PHY_CAP_1000_FULL) == 0)
    {
        statusP->omci.unitType = OMCI_CPTYPE_10_100_BT;
    }
    else
    {
        statusP->omci.unitType = OMCI_CPTYPE_10_100_1000_BT;
    }

    if (statusP->raw.linkState != 0)
    {
        statusP->omci.portState = statusP->omci.speed | statusP->omci.duplex;
    }
    else
    {
        statusP->omci.portState = 0;
    }

    omciLog_debug("OMCI portState=%d, speed=%d, duplex=%d",
      statusP->omci.portState, statusP->omci.speed, statusP->omci.duplex);
}

/*****************************************************************************
*  FUNCTION:  owpal_eth_getStatus
*  PURPOSE:   Get ETH UNI status by interface name.
*  PARAMETERS:
*      portIdx - 0-based ETH port oamIdx.
*      statusP - pointer to the port status.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      SIOCMIBINFO also provides the speed/duplex info, however it does not
*      provide the PHY capablity info.
*****************************************************************************/
BcmRet owpal_eth_getStatus(UINT32 portIdx, EthUniStatus *statusP)
{
    retOnCondLogErrMsgNameValRc((portIdx >= OMCI_PHY_ETH_PORT_MAX),
      "Invalid input", "portIdx", portIdx, BCMRET_INVALID_ARGUMENTS);

    {
        int speed, duplex;
        int phycfg;

        IFNAME_DECL(ifName, portIdx, BCMRET_INVALID_ARGUMENTS);

        speed = duplex = phycfg = 0;
        if (bcm_get_linkspeed(ifName, &speed, &duplex, &phycfg, NULL) != 0)
        {
            omciLog_error("bcm_get_linkspeed() failed, portIdx=%u", portIdx);
        }

        statusP->raw.linkState = (speed == 0) ? 0 : 1;
        statusP->raw.speed = speed;
        statusP->raw.duplex = duplex;
        statusP->raw.phycfg = phycfg;

        convertEthUniStatus(statusP);
    }

    palEthTrace("portIdx=%u, phycfg=%u, unitType=%u\n",
      portIdx, statusP->raw.phycfg, statusP->omci.unitType);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owpal_eth_setAdminState
*  PURPOSE:   Configure Administrative state.
*  PARAMETERS:
*      portIdx - 0-based ETH port oamIdx.
*      adminState - administrative state.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_eth_setAdminState(UINT32 portIdx, UINT32 adminState)
{
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgNameValRc((portIdx >= OMCI_PHY_ETH_PORT_MAX),
      "Invalid input", "portIdx", portIdx, BCMRET_INVALID_ARGUMENTS);

  {
    int enableMode = 0;
    int ethRet = 0;
    IFNAME_DECL(ifName, portIdx, BCMRET_INVALID_ARGUMENTS);

    enableMode = (adminState == ME_ADMIN_STATE_LOCKED) ? FALSE : TRUE;
    ethRet = bcm_port_traffic_enable(ifName, enableMode);
    if (ethRet != BCM_E_NONE)
    {
        omciLog_error("bcm_port_traffic_control_set failed, port=%d", portIdx);
    }

    ret = (ethRet == BCM_E_NONE) ? BCMRET_SUCCESS : BCMRET_INTERNAL_ERROR;
  }

    palEthTrace("portIdx=%u, adminState=%u, ret=%u\n", portIdx, adminState, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_eth_setAutoDetectCode
*  PURPOSE:   Configure Auto detection configuration.
*  PARAMETERS:
*      portIdx - 0-based ETH port oamIdx.
*      omciAdc - Auto detection configuration code point.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_eth_setAutoDetectCode(UINT32 portIdx, UINT32 omciAdc)
{
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgNameValRc((portIdx >= OMCI_PHY_ETH_PORT_MAX),
      "Invalid input", "portIdx", portIdx, BCMRET_INVALID_ARGUMENTS);

  {
    int ethRet = 0;
    UINT32 speed = 0, duplex = 0;
    IFNAME_DECL(ifName, portIdx, BCMRET_INVALID_ARGUMENTS);

    ret = convertEthAutoDetectCp(omciAdc, &speed, &duplex);
    if (ret != BCMRET_SUCCESS)
    {
        ret = BCMRET_INVALID_PARAM_VALUE;
    }
    else
    {
        ethRet = bcm_phy_mode_set_by_name(ifName, speed, duplex, FALSE);
    }

    if (ethRet != 0)
    {
        ret = BCMRET_INVALID_PARAM_VALUE;
    }
  }

    palEthTrace("portIdx=%u, omciAdc=%u, ret=%u\n", portIdx, omciAdc, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_eth_setLoopback
*  PURPOSE:   Configure loopback.
*  PARAMETERS:
*      portIdx - 0-based ETH port oamIdx.
*      lpbkCfg - loopback code point.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_eth_setLoopback(UINT32 portIdx, UINT32 lpbkCfg)
{
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgNameValRc((portIdx >= OMCI_PHY_ETH_PORT_MAX),
      "Invalid input", "portIdx", portIdx, BCMRET_INVALID_ARGUMENTS);

  {
    int ethRet = 0;
    UINT32 loopback = 0;
    IFNAME_DECL(ifName, portIdx, BCMRET_INVALID_ARGUMENTS);

    switch (lpbkCfg)
    {
        case 0:
            break;

        case 3:
            loopback = 1;
            break;

        default:
            ret = BCMRET_INVALID_PARAM_VALUE;
            break;
    }

    if (ret == BCMRET_SUCCESS)
    {
        ethRet = bcm_port_loopback_set_by_name(ifName, loopback);
        if (ethRet != 0)
        {
            ret = BCMRET_INVALID_PARAM_VALUE;
        }
    }
  }

    palEthTrace("portIdx=%u, lpbkCfg=%u, ret=%u\n", portIdx, lpbkCfg, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_eth_setMtu
*  PURPOSE:   Configure MTU.
*  PARAMETERS:
*      portIdx - 0-based ETH port oamIdx.
*      mtu - max frame size.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_eth_setMtu(UINT32 portIdx, UINT32 mtu)
{
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgNameValRc((portIdx >= OMCI_PHY_ETH_PORT_MAX),
      "Invalid input", "portIdx", portIdx, BCMRET_INVALID_ARGUMENTS);

    retOnCondLogErrMsgNameValRc((mtu > ENET_MAX_MTU_PAYLOAD_SIZE),
      "Invalid input", "mtu", mtu, BCMRET_INVALID_PARAM_VALUE);

    {
      char cmd[BUFLEN_512] = {0};
      IFNAME_DECL(nameP, portIdx, BCMRET_INVALID_ARGUMENTS);

      snprintf(cmd, sizeof(cmd), "ifconfig %s mtu %d up",
        nameP, mtu);
      palSystemAction("omci_pal", cmd);
    }

    palEthTrace("portIdx=%u, mtu=%u, ret=%u\n", portIdx, mtu, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_eth_getUniIfName
*  PURPOSE:   Get ETH UNI interface name by OAM index.
*  PARAMETERS:
*      portIdx - 0-based ETH port oamIdx.
*      ifName - pointer to the interface name string.
*      ifNameLen - size of ifName.
*  RETURNS:
*      integer - 0 is success.
*  NOTES:
*      None.
*****************************************************************************/
int owpal_eth_getUniIfName(UINT32 portIdx, char *ifName, UINT32 ifNameLen)
{
    int rc = -1;

    retOnCondLogErrMsgNameValRc(((portIdx >= OMCI_PHY_ETH_PORT_MAX) ||
      (ifName == NULL)), "Invalid input", "portIdx", portIdx, -1);

    {
        char *nameP = NULL;

        if ((nameP = bcm_enet_util_get_lan_port_name(portIdx)) != NULL)
        {
            memset(ifName, 0, ifNameLen);
            snprintf(ifName, ifNameLen, "%s", nameP);
            rc = 0;
        }
        else
        {
            rc = -1;
        }
    }

    palEthTrace("portIdx=%u, ifName=%s, ifNameLen=%d, rc=%d\n",
      portIdx, ifName, ifNameLen, rc);

    return rc;
}

/*****************************************************************************
*  FUNCTION:  owpal_eth_getVirtualIfName
*  PURPOSE:   Get ETH virtual interface name by OAM index.
*  PARAMETERS:
*      portIdx - 0-based ETH port oamIdx.
*      devIdx - device id for the virtual interface.
*      ifName - pointer to the interface name string.
*      ifNameLen - size of ifName.
*  RETURNS:
*      integer - 0 is success.
*  NOTES:
*      This function is used by OMCI PAL internally.
*****************************************************************************/
int owpal_eth_getVirtualIfName(UINT32 portIdx, UINT32 devIdx, char *ifName,
  UINT32 ifNameLen)
{
    int rc = -1;

    retOnCondLogErrMsgNameValRc(((portIdx >= OMCI_PHY_ETH_PORT_MAX) ||
      (ifName == NULL)), "Invalid input", "portIdx", portIdx, -1);

    {
        char *nameP;

        if ((nameP = bcm_enet_util_get_lan_port_name(portIdx)) != NULL)
        {
            memset(ifName, 0, ifNameLen);
            snprintf(ifName, ifNameLen, "%s.%d", nameP, devIdx);
            rc = 0;
        }
        else
        {
            rc = -1;
        }
    }

    palEthTrace("portIdx=%u, devIdx=%u, ifName=%s, ifNameLen=%d, rc=%d\n",
      portIdx, devIdx, ifName, ifNameLen, rc);

    return rc;
}

/*****************************************************************************
*  FUNCTION:  owpal_eth_getUniQueueMap
*  PURPOSE:   Get UNI queue map.
*  PARAMETERS:
*      altQueueMapP - pointer to the global queue map. Bit 1 means the queue
*      ID is for the downstream WAN-LAN traffic.
*  RETURNS:
*      None.
*  NOTES:
*      On some devices, a UNI port queue can be configured either for the
*      LAN-LAN traffic (not represented in the OMCI MIB), or for the
*      downstream WAN-LAN traffic (represented in the OMCI MIB). This API is
*      to retrieve the queue map when creating the default OMCI MIB.
*
*      In the G.988 OMCI data model, it is expected that any UNI queue
*      can be used for the WAN-LAN traffic. What this means is if the UNI
*      port is configured with 4 queues for the WAN->LAN traffic and 4
*      queues for the LAN->LAN traffic, only the 4 queues for the WAN->LAN
*      traffic should be reported for this UNI in the default OMCI MIB.
*
*      Additional notes as reference:
*      - In case a user case requires a different queue mapping, use
*        ethswctl_quemap_call() or "ethswctl -c quemap" to modify the queue
*        mapping during the CPE initialization, before the OMCI stack is
*        started. A general guidance is to give higher priority to the
*        WAN/CPU traffic over LAN->LAN.
*      - An OMCI stack implementation may call ethswctl_quemap_call() to
*        find the queue map when creating the default OMCI MIB.
*      - OMCI interoperability issue may occur if queue ids of a UNI port
*        in the OMCI MIB are not consecutive. Use ethswctl_quemap_call() to
*        configure continuous queues for the WAN traffic.
*
*      Examples:
*      - To create 8 WAN-LAN queues.
*        ethswctl -c quemap -v 0xff -q 0x76543210
*      - To create 4 WAN-LAN queues with high priorities.
*        ethswctl -c quemap -v 0xf0 -q 0x77665544
*      - To create 4 WAN-LAN queues with qid 1, 3, 5, and 7.
*        ethswctl -c quemap -v 0xaa -q 0x77553311
*****************************************************************************/
void owpal_eth_getUniQueueMap(UINT32 *altQueueMapP)
{
    if (altQueueMapP == NULL)
    {
        omciLog_error("altQueueMapP is NULL");
        return;
    }

#if defined(CHIP_63158)
    {
        int qWan, qMap;

        if (ethswctl_quemap_call(0, &qWan, &qMap, 0) == 0)
        {
            *altQueueMapP = (UINT32)qWan;
        }
    }
#else

    /* Classic PON cases. */
    *altQueueMapP = 0;

#endif /* CHIP_63158 */

    palEthTrace("altQueueMap=0x%08x\n", *altQueueMapP);
}

/*****************************************************************************
*  FUNCTION:  _owpal_updateEth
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
BcmRet _owpal_updateEth(eOwPalUpdateEthType updateType,
  OwPalResourceId *rcIdP, OwPalUpdateEthParams *paramsP)
{
    UINT32 portIdx;
    BcmRet ret = BCMRET_SUCCESS;
    OMCIPAL_PERF_START();

    retOnInvalidArg(rcIdP);
    retOnInvalidArg(paramsP);
    portIdx = rcIdP->phyPort.phyId;

    switch (updateType)
    {
        case OWPAL_UPDTETH_ADMINMODE:
        {
            ret = owpal_eth_setAdminState(portIdx, paramsP->adminState);
            break;
        }
        case OWPAL_UPDTETH_ADC:
        {
            ret = owpal_eth_setAutoDetectCode(portIdx, paramsP->adc);
            break;
        }
        case OWPAL_UPDTETH_LOOPBACK:
        {
            ret = owpal_eth_setLoopback(portIdx, paramsP->lpbkCfg);
            break;
        }
        case OWPAL_UPDTETH_MTU:
        {
            ret = owpal_eth_setMtu(portIdx, paramsP->mtu);
            break;
        }
        default:
        {
            omciLog_error("Unknown updateType=%d", updateType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    OMCIPAL_PERF_END(OMCIPAL_MOD_ETH);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  _owpal_getEth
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
BcmRet _owpal_getEth(eOwPalGetEthType getType,
  OwPalResourceId *rcIdP, OwPalGetEthParams *paramsP)
{
    UINT32 portIdx;
    BcmRet ret = BCMRET_SUCCESS;
    OMCIPAL_PERF_START();

    retOnInvalidArg(paramsP);

    switch (getType)
    {
        case OWPAL_GETETH_STATUS:
        {
            retOnInvalidArg(rcIdP);
            portIdx = rcIdP->phyPort.phyId;
            ret = owpal_eth_getStatus(portIdx, &(paramsP->uniStatus));
            break;
        }
        case OWPAL_GETETH_UNIQMAP:
        {
            owpal_eth_getUniQueueMap(&paramsP->altQueueMap);
            break;
        }
        case OWPAL_GETETH_IFNAME:
        {
            OmciIfNameData *vifNameP = &(paramsP->vifName);

            retOnInvalidArg(rcIdP);
            portIdx = rcIdP->phyPort.phyId;
            ret = (owpal_eth_getUniIfName(portIdx, vifNameP->ifNameP,
              vifNameP->ifNameLen) == 0) ?
              BCMRET_SUCCESS : BCMRET_INTERNAL_ERROR;
            break;
        }
        case OWPAL_GETETH_VIFNAME:
        {
            OmciIfNameData *vifNameP = &(paramsP->vifName);

            retOnInvalidArg(rcIdP);
            portIdx = rcIdP->phyPort.phyId;
            ret = (owpal_eth_getVirtualIfName(portIdx, vifNameP->devIdx,
              vifNameP->ifNameP, vifNameP->ifNameLen) == 0) ?
              BCMRET_SUCCESS : BCMRET_INTERNAL_ERROR;
            break;
        }
        default:
        {
            omciLog_error("Unknown getType=%d", getType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    OMCIPAL_PERF_END(OMCIPAL_MOD_ETH);
    return ret;
}
