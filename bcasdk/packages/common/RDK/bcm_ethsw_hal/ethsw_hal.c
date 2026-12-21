/***********************************************************************
 *
 *
<:copyright-BRCM:2019:proprietary:standard

   Copyright (c) 2019 Broadcom 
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

/*!\file ethsw_hal.c
 * \brief Implementation of the (RDK) ethsw HAL.
 */

#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>
#include <net/if.h>

#include "bcm_ulog.h"
#include "sysutil_net.h"
#include "ethswctl_api.h"
#include "ccsp_hal_ethsw.h"  // from RDK
#include "ethsw_private.h"
#include "bcmnet.h"
#include "bridgeutil.h"

// pthread identifer for the callback thread.
static pthread_t ethsw_tid;
static int hal_init_done=0;


// Functions we need to call if eth wan link goes up or down.
appCallBack ethWanCallbacks;
EthLinkState ethWanLinkState = ETHWAN_STATE_UNKNOWN;
EthLinkState ethLinkState[ETHSW_MAX_IF_NUM] = {0};
ethsw_ethLinkEventCallback linkEventCallback;


// For associated device detection and callback
CcspHalExtSw_ethAssociatedDevice_callback associatedEthCbFunc;
rbtree_t rbtAssocDevices;


INT CcspHalEthSwInit(void)
{
   int rc;

   if (hal_init_done)
   {
      bcmuLog_notice("already initialized");
      return RETURN_OK;
   }

   // Initilize port init status
   memset(ethLinkState, 0, sizeof(ethLinkState));
   // Initialize callback function pointers.
   ethWanCallbacks.pGWP_act_EthWanLinkUP = NULL;
   ethWanCallbacks.pGWP_act_EthWanLinkDown = NULL;
   associatedEthCbFunc = NULL;
   linkEventCallback = NULL;

   rbtree_initFlags(&rbtAssocDevices, RBT_FLAGS_STRCASECMP, NULL, NULL);

   // Create thread to handle async events and callbacks.
   rc = pthread_create(&ethsw_tid, NULL, ethsw_thread_main, NULL);
   if (rc != 0)
   {
      bcmuLog_error("pthread_create failed, errno=%d", errno);
      return RETURN_ERR;
   }

   hal_init_done = 1;
   bcmuLog_notice("initialized and created callback thread.");
   return RETURN_OK;
}


const char *ethsw_hal_port_id_to_name(CCSP_HAL_ETHSW_PORT portId)
{
   const char *name=NULL;
   // RDK has its own way of numbering the port numbers (ethernet is 1-8).
   // Need to map that to our hardware.
   // EthPort1 => eth0
   // EthPort2 =>eth1
   // The ethsw HAL also needs WLAN ports.  Don't know how that is wired into
   // our switch (if at all).
   // See also ethsw_hal_name_to_port_id 
   switch(portId)
   {
   case CCSP_HAL_ETHSW_EthPort1:
      name = "eth0";
      break;

   case CCSP_HAL_ETHSW_EthPort2:
      name = "eth1";
      break;

   case CCSP_HAL_ETHSW_EthPort3:
      name = "eth2";
      break;

   case CCSP_HAL_ETHSW_EthPort4:
      name = "eth3";
      break;

   case CCSP_HAL_ETHSW_EthPort5:
      name = "eth4";
      break;

   case CCSP_HAL_ETHSW_EthPort6:
      name = "eth5";
      break;

   case CCSP_HAL_ETHSW_EthPort7:
      name = "eth6";
      break;

   case CCSP_HAL_ETHSW_EthPort8:
      name = "eth7";
      break;

   default:
      name = NULL;
      break;
   }

   return name;
}


CCSP_HAL_ETHSW_PORT ethsw_hal_name_to_port_id(char *name)
{
    CCSP_HAL_ETHSW_PORT port;

    if(strcmp(name, "eth0") == 0)
        port = CCSP_HAL_ETHSW_EthPort1;
    else if(strcmp(name, "eth1") == 0)
        port = CCSP_HAL_ETHSW_EthPort2;
    else if(strcmp(name, "eth2") == 0)
        port = CCSP_HAL_ETHSW_EthPort3;
    else if(strcmp(name, "eth3") == 0)
        port = CCSP_HAL_ETHSW_EthPort4;
    else if(strcmp(name, "eth4") == 0)
        port = CCSP_HAL_ETHSW_EthPort5;
    else if(strcmp(name, "eth5") == 0)
        port = CCSP_HAL_ETHSW_EthPort6;
    else if(strcmp(name, "eth6") == 0)
        port = CCSP_HAL_ETHSW_EthPort7;
    else if(strcmp(name, "eth7") == 0)
        port = CCSP_HAL_ETHSW_EthPort8;
    else 
        port = CCSP_HAL_ETHSW_PortMax;

    return port;
}


INT
CcspHalEthSwGetPortCfg(
        CCSP_HAL_ETHSW_PORT         PortId,
        PCCSP_HAL_ETHSW_LINK_RATE   pLinkRate,
        PCCSP_HAL_ETHSW_DUPLEX_MODE pDuplexMode)
{
    const char *intfName=NULL;
    int unit;
    bcm_port_t port;
    uint8   autoneg;
    uint16  local_cap, ad_cap;

    if (pLinkRate == NULL || pDuplexMode == NULL)
    {
        bcmuLog_error("One or more null parameters");
        return RETURN_ERR;
    }

    if (!isPortIdValid(PortId))
    {
        bcmuLog_error("Error: Invalid port id %d!", PortId);
        return RETURN_ERR;
    }

    intfName = ethsw_hal_port_id_to_name(PortId);

    if(bcm_enet_map_ifname_to_unit_port((char *)intfName, &unit, &port) != 0) {
        bcmuLog_error("Error: Map_ifname_to_unit_port fail %s !", intfName);
        return RETURN_ERR;
    }

    if (bcm_phy_autoneg_info_get(unit, port, &autoneg, &local_cap, &ad_cap) == 0) {
        bcmuLog_debug("%s : local_cap = 0x%x, ad_cap = 0x%x", intfName, local_cap, ad_cap);

        // get max speed
        if (ad_cap & AN_10000) {
            *pLinkRate = CCSP_HAL_ETHSW_LINK_10Gbps;
            *pDuplexMode = CCSP_HAL_ETHSW_DUPLEX_Full;
        }
        else if (ad_cap & AN_1000M_FULL) {
            *pLinkRate = CCSP_HAL_ETHSW_LINK_1Gbps;
            *pDuplexMode = CCSP_HAL_ETHSW_DUPLEX_Full;
        }
        else if (ad_cap & AN_1000M_HALF) {
            *pLinkRate = CCSP_HAL_ETHSW_LINK_1Gbps;
            *pDuplexMode = CCSP_HAL_ETHSW_DUPLEX_Half;
        }
        else if (ad_cap & AN_100M_FULL) {
            *pLinkRate = CCSP_HAL_ETHSW_LINK_100Mbps;
            *pDuplexMode = CCSP_HAL_ETHSW_DUPLEX_Full;
        }
        else if (ad_cap & AN_100M_HALF) {
            *pLinkRate = CCSP_HAL_ETHSW_LINK_100Mbps;
            *pDuplexMode = CCSP_HAL_ETHSW_DUPLEX_Half;
        }
        else if (ad_cap & AN_10M_FULL) {
            *pLinkRate = CCSP_HAL_ETHSW_LINK_10Mbps;
            *pDuplexMode = CCSP_HAL_ETHSW_DUPLEX_Full;
        }
        else if (ad_cap & AN_10M_HALF) {
            *pLinkRate = CCSP_HAL_ETHSW_LINK_10Mbps;
            *pDuplexMode = CCSP_HAL_ETHSW_DUPLEX_Half;
        }
        else {
            *pLinkRate = CCSP_HAL_ETHSW_LINK_Auto;
            *pDuplexMode = CCSP_HAL_ETHSW_DUPLEX_Auto;
        }

        return RETURN_OK;
    }
    else {
        bcmuLog_error("Error: %s getPortCfg fail!", intfName);
        return RETURN_ERR;
    }
}

INT
CcspHalEthSwSetPortCfg(
        CCSP_HAL_ETHSW_PORT         PortId,
        CCSP_HAL_ETHSW_LINK_RATE    LinkRate,
        CCSP_HAL_ETHSW_DUPLEX_MODE  DuplexMode)
{
    const char *intfName=NULL;
    int speed, duplex;

    if (!isPortIdValid(PortId))
    {
        bcmuLog_error("Error: Invalid port id %d!", PortId);
        return RETURN_ERR;
    }

    bcmuLog_notice("Set %d speed = %d, duplex = %d", PortId, LinkRate, DuplexMode);

    switch(LinkRate) {
        case CCSP_HAL_ETHSW_LINK_1Gbps : 
            speed = 1000;
            break;
        case CCSP_HAL_ETHSW_LINK_100Mbps : 
            speed = 100;
            break;
        case CCSP_HAL_ETHSW_LINK_10Mbps : 
            speed = 10;
            break;
        case CCSP_HAL_ETHSW_LINK_Auto :
            speed = 0;
            break;
        default :
            bcmuLog_error("Error: Invalid LinkRate %d!", LinkRate);
            return RETURN_ERR;
    }

    switch(DuplexMode) {
        case CCSP_HAL_ETHSW_DUPLEX_Full : 
            duplex = 1;
            break;
        case CCSP_HAL_ETHSW_DUPLEX_Half : 
            duplex = 0;
            break;
        case CCSP_HAL_ETHSW_DUPLEX_Auto: 
            duplex = 1;
            break;
        default :
            bcmuLog_error("Error: Invalid DuplexMode %d!", DuplexMode);
            return RETURN_ERR;
    }

    intfName = ethsw_hal_port_id_to_name(PortId);
    bcmuLog_debug("Set %s speed = %d, duplex = %d", intfName, speed, duplex);
    if (bcm_phy_mode_setV((char *)intfName, speed, duplex) == 0)
        return RETURN_OK;
    else
        return RETURN_ERR;
}

INT
CcspHalEthSwGetPortStatus(
        CCSP_HAL_ETHSW_PORT         PortId,
        PCCSP_HAL_ETHSW_LINK_RATE   pLinkRate,
        PCCSP_HAL_ETHSW_DUPLEX_MODE pDuplexMode,
        PCCSP_HAL_ETHSW_LINK_STATUS pStatus)
{
    const char *intfName=NULL;
    int speed, duplex;

    if (pLinkRate == NULL || pDuplexMode == NULL || pStatus == NULL)
    {
        bcmuLog_error("One or more null parameters");
        return RETURN_ERR;
    }

    if (!isPortIdValid(PortId))
    {
        bcmuLog_error("Error: Invalid port id %d!", PortId);
        return RETURN_ERR;
    }

    intfName = ethsw_hal_port_id_to_name(PortId);
    if (bcm_phy_mode_getV((char *)intfName, &speed, &duplex) == 0) {
        bcmuLog_debug("Get %s speed = %d, duplex = %d", intfName, speed, duplex);
        switch(speed) {
            case 1000 : 
                *pLinkRate = CCSP_HAL_ETHSW_LINK_1Gbps;
                break;
            case 100 : 
                *pLinkRate = CCSP_HAL_ETHSW_LINK_100Mbps;
                break;
            case 10 : 
                *pLinkRate = CCSP_HAL_ETHSW_LINK_10Mbps;
                break;
            default : 
                *pLinkRate = CCSP_HAL_ETHSW_LINK_Auto;
                break;
        }
        if (speed == 0) {
            *pDuplexMode = CCSP_HAL_ETHSW_DUPLEX_Auto;
            *pStatus = CCSP_HAL_ETHSW_LINK_Down;
            *pLinkRate = CCSP_HAL_ETHSW_LINK_NULL;
        }
        else { 
            *pStatus = CCSP_HAL_ETHSW_LINK_Up;
            if (duplex == 1)
                *pDuplexMode = CCSP_HAL_ETHSW_DUPLEX_Full;
            else
                *pDuplexMode = CCSP_HAL_ETHSW_DUPLEX_Half;
        }

        return RETURN_OK;
    }
    else {
        bcmuLog_error("Error: %s getPortStatus fail!", intfName);
        return RETURN_ERR;
    }
}


void GWP_RegisterEthWan_Callback(appCallBack *obj)
{
   int rc;

   if (obj == NULL)
   {
      bcmuLog_error("NULL input args!");
      rc = RETURN_ERR;
   }
   else
   {
      ethWanCallbacks.pGWP_act_EthWanLinkUP = obj->pGWP_act_EthWanLinkUP;
      ethWanCallbacks.pGWP_act_EthWanLinkDown = obj->pGWP_act_EthWanLinkDown;
      rc = RETURN_OK;
      bcmuLog_notice("ethwan link status callbacks registered, rc=%d", rc);
   }

   return;
}

#define MAX_PERSISTENT_WAN_PORT     39
#define EMPTY_IF_NAME(n) (n[0] == '\0')

int _get_wan_port(char *ifName, unsigned int len)
{
    char if_names[MAX_PERSISTENT_WAN_PORT * (IFNAMSIZ+1) + 2]={0};

    if (ifName == NULL || len == 0)
    {
        bcmuLog_error("null ifName or 0 len");
        return -1;
    }

    if (bcm_enet_driver_wan_interface_get(if_names, sizeof(if_names)) == 0)
    {
        bcmuLog_notice("wan capable interface(s)=%s", if_names);
        // if_names might contain eth and gpon interfaces, scan the list and
        // return the first eth intf.
        const char *delim = ",";
        char *saveptr = NULL;
        char *tok = strtok_r(if_names, delim, &saveptr);
        while (tok != NULL)
        {
           if (!strncmp(tok, "eth", 3))
           {
              // found an eth intf.
              // make sure it fits in buffer.
              if (strlen(tok) < len)
              {
                 strcpy(ifName, tok);
                 bcmuLog_debug("success: ifName=%s", ifName);
                 return 0;
              }
              else
              {
                 bcmuLog_error("buf too small (%d) for %s", len, tok);
                 return -1;
              }
           }
           tok = strtok_r(NULL, delim, &saveptr);
        }
        // Note: this is still considered a "success", return 0.
        // Caller is responsible for checking whether ifName is an empty string
        // using the EMPTY_IF_NAME macro.
        bcmuLog_debug("could not find eth intf in if_names");
        return 0;
    }
    else
    {
        bcmuLog_error("_get_wan_port fail");
        return -1;
    }
}

// op 0 means delete specified wan ifName from kernel
// op 1 means set specified wan IfName to kernel
int _set_wan_port(const char *ifName, int op)
{
    if (bcm_enet_driver_wan_interface_set((char *) ifName, op) == 0)
    {
        if (op == 1)
        {
            bcmuLog_debug("set WAN intf %s", ifName);
        }
        else
        {
            bcmuLog_debug("cleared WAN intf %s", ifName);
        }
        return 0;
    }
    else
    {
        bcmuLog_error("wan_interface_set on %s op %d failed", ifName, op);
        return -1;
    }
}

INT
GWP_GetEthWanInterfaceName(unsigned char * Interface, ULONG maxSize)
{
    int rc;
    char ifName[ETHWAN_INTERFACE_NAME_MAX_LENGTH]={0};

    if (Interface == NULL)
    {
        bcmuLog_error("NULL input arg");
        return RETURN_ERR;
    }

    rc = _get_wan_port(ifName, sizeof(ifName));
    if (rc == 0 && !EMPTY_IF_NAME(ifName))
    {
        strncpy((char *) Interface, ifName, maxSize);
        return RETURN_OK;
    }

    return RETURN_ERR;
}

/* Note: ethernet wan port starts from 0 */

INT 
CcspHalExtSw_getEthWanPort(UINT * pPort)
{
    char ifName[ETHSW_IFNAME_LEN]={0};

    if (pPort == NULL)
    {
        bcmuLog_error("NULL input arg");
        return RETURN_ERR;
    }

    *pPort = CCSP_HAL_ETHSW_PortMax;
    if(_get_wan_port(ifName, sizeof(ifName)) != 0)
        return RETURN_ERR;

    if (EMPTY_IF_NAME(ifName))
    {
        // ethWan port has not been configured yet.
        return RETURN_ERR;
    }

    *pPort = ethsw_hal_name_to_port_id(ifName);
    *pPort = *pPort-CCSP_HAL_ETHSW_EthPort1;
    return RETURN_OK;
}

INT 
CcspHalExtSw_setEthWanPort(UINT Port)
{
    const char *wan_name=NULL;
    char ifName[ETHSW_IFNAME_LEN]={0};
    UINT wanPort = Port+CCSP_HAL_ETHSW_EthPort1;
    if (!isPortIdValid(wanPort))
    {
        bcmuLog_error("Error: Unsupported port id %d!", wanPort);
        return RETURN_ERR;
    }

    if(_get_wan_port(ifName, sizeof(ifName)) != 0)
        return RETURN_ERR;

    wan_name = ethsw_hal_port_id_to_name(wanPort);
    if (!strcmp(wan_name, ifName))
    {
        // already configured as ethWan, just return.
        return RETURN_OK;
    }

    // Remove current ethWan
    if (!EMPTY_IF_NAME(ifName))
    { 
        if (_set_wan_port(ifName, 0) == 0) {
            bcmuLog_debug("Removed WAN intf %s", ifName);
        }
        else
            return RETURN_ERR;
    }

    // Configure new ethWan intf
    if (_set_wan_port(wan_name, 1) == 0) {
        bcmuLog_debug("Interface %s set as WAN", wan_name);
    }
    else
        return RETURN_ERR;

    return RETURN_OK;
}

INT
CcspHalExtSw_getEthWanEnable(BOOLEAN *pFlag)
{
    char ifName[ETHSW_IFNAME_LEN]={0};

    if (pFlag == NULL)
    {
        bcmuLog_error("null input arg");
        return RETURN_ERR;
    }

    if(_get_wan_port(ifName, sizeof(ifName)) != 0)
        return RETURN_ERR;

    if (EMPTY_IF_NAME(ifName))
    {
        bcmuLog_error("no ethWan interface configured, cannot determine ethWanEnable");
        return RETURN_ERR;
    }

    *pFlag = (sysUtl_isInterfaceConfigedUp(ifName)) ? TRUE : FALSE;
    return RETURN_OK;
}

INT
CcspHalExtSw_setEthWanEnable(BOOLEAN Flag)
{
    char cmd[512]={0};
    char ifName[ETHSW_IFNAME_LEN]={0};
    int rc;

    if(_get_wan_port(ifName, sizeof(ifName)) != 0)
        return RETURN_ERR;

    // Note that enable is not the same as configure.  First you must
    // configure some port as the ethWan port, and then you must enable it.
    if (EMPTY_IF_NAME(ifName))
    {
        bcmuLog_error("No ethWan port has been configured yet.  Cannot enable/disable.");
        return RETURN_ERR;
    }

    if (Flag == TRUE)
    {
        // Enable
        snprintf(cmd, sizeof(cmd), "ifconfig %s up", ifName);
        rc = system(cmd);
        if (rc != 0)
        {
            bcmuLog_error("enable cmd %s failed", cmd);
            return RETURN_ERR;
        }
        return RETURN_OK;
    }
    else
    {
        // Disable 
        snprintf(cmd, sizeof(cmd), "ifconfig %s down", ifName);
        rc = system(cmd);
        if (rc != 0)
        {
            bcmuLog_error("disable cmd %s failed", cmd);
            return RETURN_ERR;
        }
        return RETURN_OK;
    }
}

INT
CcspHalEthSwGetEthPortStats(CCSP_HAL_ETHSW_PORT PortId, PCCSP_HAL_ETH_STATS pStats)
{
    struct SysUtl_IntfStats_s s;
    const char *intfName = NULL;

    if (pStats == NULL)
    {
        bcmuLog_error("null input arg");
        return RETURN_ERR;
    }

    if (!isPortIdValid(PortId))
    {
        bcmuLog_error("Error: Invalid port id %d!", PortId);
        return RETURN_ERR;
    }

    intfName = ethsw_hal_port_id_to_name(PortId);

    memset(&s, 0, sizeof(s));
    if (sysUtl_getIntfStats(intfName, &s) != 0)
    {
        bcmuLog_error("Error: getIntfStats %s!", intfName);
        return RETURN_ERR;
    }

    pStats->BytesSent = (ULONG)s.byteTx;
    pStats->BytesReceived = (ULONG)s.byteRx;
    pStats->PacketsSent = (ULONG)s.packetTx;
    pStats->PacketsReceived = (ULONG)s.packetRx;
    pStats->ErrorsSent = (ULONG)s.packetErrTx;
    pStats->ErrorsReceived = (ULONG)s.packetErrRx;
    pStats->UnicastPacketsSent = (ULONG)s.packetUniTx;
    pStats->UnicastPacketsReceived = (ULONG)s.packetUniRx;
    pStats->DiscardPacketsSent = (ULONG)s.packetDropTx;
    pStats->DiscardPacketsReceived = (ULONG)s.packetDropRx;
    pStats->MulticastPacketsSent = (ULONG)s.packetMultiTx;
    pStats->MulticastPacketsReceived = (ULONG)s.packetMultiRx;
    pStats->BroadcastPacketsSent = (ULONG)s.packetBcastTx;
    pStats->BroadcastPacketsReceived = (ULONG)s.packetBcastRx;
    pStats->UnknownProtoPacketsReceived = (ULONG)s.packetUnknownerrRx;
    return RETURN_OK;
}

CCSP_HAL_ETHSW_LINK_STATUS
CcspHalExtSw_GetLinkStatus(char *pMacAddr)
{
    CCSP_HAL_ETHSW_LINK_STATUS status = CCSP_HAL_ETHSW_LINK_Disconnected;

    if (pMacAddr == NULL)
    {
        bcmuLog_error("null input arg");
    }
/* To do */
    return status;
}

static int _sock_init(char *ifname, int *skfd, struct ifreq *ifr)
{
    int ret = -1;

    if ((*skfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
        goto Exit;

    strncpy(ifr->ifr_name, ifname, sizeof(ifr->ifr_name)-1);
    ifr->ifr_name[sizeof(ifr->ifr_name)-1] = '\0';

    if (ioctl(*skfd, SIOCGIFINDEX, ifr) < 0)
        goto Exit;

    ret = 0;

Exit:

    return ret;
}

static int _port_eee_get(char *ifname, int *enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethctl_data ethctl;

    memset((void *) &ifr, 0, sizeof(ifr));
    memset((void *) &ethctl, 0, sizeof(ethctl));
    if (_sock_init(ifname, &skfd, &ifr) < 0)
        goto Exit;

    ethctl.op = ETHGETPHYEEE;
    ethctl.sub_port = -1;
    ethctl.phy_addr = 0;
    ifr.ifr_data = (void *)&ethctl;

    ret = ioctl(skfd, SIOCETHCTLOPS, &ifr);
    *enable = ethctl.ret_val ? 1 : 0;

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

static int _port_eee_set(char *ifname, int enable)
{
    int ret = -1;
    int skfd;
    struct ifreq ifr;
    struct ethctl_data ethctl;

    memset((void *) &ifr, 0, sizeof(ifr));
    memset((void *) &ethctl, 0, sizeof(ethctl));
    if (_sock_init(ifname, &skfd, &ifr) < 0)
        goto Exit;

    ethctl.op = enable ? ETHSETPHYEEEON : ETHSETPHYEEEOFF;
    ethctl.sub_port = -1;
    ethctl.phy_addr = 0;
    ifr.ifr_data = (void *)&ethctl;

    ret = ioctl(skfd, SIOCETHCTLOPS, &ifr);

Exit:
    if (skfd >= 0)
        close(skfd);

    return ret;
}

INT
CcspHalEthSwGetEEEPortEnable(CCSP_HAL_ETHSW_PORT PortId, BOOLEAN *enable)
{
    const char *intfName = NULL;
    int en;

    if (enable == NULL)
    {
        bcmuLog_error("null input arg");
        return RETURN_ERR;
    }

    if (!isPortIdValid(PortId))
    {
        bcmuLog_error("Error: Invalid port id %d!", PortId);
        return RETURN_ERR;
    }

    intfName = ethsw_hal_port_id_to_name(PortId);

    if (_port_eee_get((char *)intfName, &en) == 0)
    {
        bcmuLog_debug("Get port:%s EEE = %d", intfName, en);
        *enable = en;
        return RETURN_OK;
    }
    else
    {
        bcmuLog_error("Error: Get port:%s EEE fail!", intfName);
        return RETURN_ERR;
    }
}

INT
CcspHalEthSwSetEEEPortEnable(CCSP_HAL_ETHSW_PORT PortId, BOOLEAN enable)
{
    const char *intfName = NULL;

    if (!isPortIdValid(PortId))
    {
        bcmuLog_error("Error: Invalid port id %d!", PortId);
        return RETURN_ERR;
    }

    intfName = ethsw_hal_port_id_to_name(PortId);

    if (_port_eee_set((char *)intfName, enable) == 0)
    {
        bcmuLog_debug("Set port:%s EEE = %d", intfName, enable);
        return RETURN_OK;
    }
    else
    {
        bcmuLog_error("Error: Set port:%s EEE fail!", intfName);
        return RETURN_ERR;
    }
}

INT
CcspHalEthSwGetPortEntry(CCSP_HAL_ETHSW_PORT PortId, PCCSP_HAL_ETH_FULL_CFG pEthCfg)
{
    CCSP_HAL_ETHSW_ADMIN_STATUS adminStatus;
    CCSP_HAL_ETHSW_DUPLEX_MODE duplexModeCfg, duplexMode;
    CCSP_HAL_ETHSW_LINK_RATE maxBitRate;
    CCSP_HAL_ETHSW_LINK_STATUS linkStatus;
    CCSP_HAL_ETHSW_LINK_RATE currLinkRate;
    int EEEPortEnable;
    const char *intfName = NULL;

    if (pEthCfg == NULL)
    {
        bcmuLog_error("null input arg");
        return RETURN_ERR;
    }

    if (!isPortIdValid(PortId))
    {
        bcmuLog_error("Error: Invalid port id %d!", PortId);
        return RETURN_ERR;
    }

    intfName = ethsw_hal_port_id_to_name(PortId);
    if (_port_eee_get((char *)intfName, &EEEPortEnable) != 0)
    {
        bcmuLog_error("Error: pwr_api_phy_eee_get ifname:%s!", intfName);
        return RETURN_ERR;
    }

    if (CcspHalEthSwGetPortCfg(PortId, &maxBitRate, &duplexModeCfg) != 0)
    {
        bcmuLog_error("Error: CcspHalEthSwGetPortStatus port:%d!", PortId);
        return RETURN_ERR;
    }

    if (CcspHalEthSwGetPortStatus(PortId, &currLinkRate, &duplexMode, &linkStatus) != 0)
    {
        bcmuLog_error("Error: CcspHalEthSwGetPortStatus port:%d!", PortId);
        return RETURN_ERR;
    }

    if (sysUtl_isInterfaceConfigedUp(intfName) == TRUE)
    {
        adminStatus = CCSP_HAL_ETHSW_AdminUp;
    }
    else
    {
        adminStatus = CCSP_HAL_ETHSW_AdminDown;
    }

    pEthCfg->adminStatus = adminStatus;
    pEthCfg->duplexMode = duplexModeCfg;
    pEthCfg->maxBitRate = maxBitRate;
    pEthCfg->linkStatus = linkStatus;
    pEthCfg->currLinkRate = currLinkRate;
    pEthCfg->bEEEPortEnable = EEEPortEnable;

    return RETURN_OK;
}

#define MAX_FDB_READ 1024
#if defined(HAS_SF2)
#else
static int _set_system_aging_time(int age)
{
    int brindices[MAX_BRIDGES] = {0};
    unsigned int numbridges = MAX_BRIDGES;
    unsigned int brindex;
    
    if (br_util_get_bridges(brindices, &numbridges) < 0)
    {
        bcmuLog_error("could not get bridge interfaces");
        return RETURN_ERR;
    }
    if (numbridges == 0)
    {
        bcmuLog_error("0 bridges!?!");
        return RETURN_ERR;
    }
    bcmuLog_notice("%d bridges found", numbridges);
    
    // for each bridge, check fdb entry and fill Eth device array
    for (brindex = 0; brindex < numbridges; brindex++)
    {
        char brname[IFNAMSIZ] = {0};

        if_indextoname(brindices[brindex], brname);
        if (br_util_set_aging(brname, age))
            return RETURN_ERR;
    }
    return RETURN_OK;
}
static int _locate_port_by_mac(
    unsigned char * mac, 
    INT * port)
{
    unsigned int numbridges = MAX_BRIDGES;
    int brindices[MAX_BRIDGES] = {0};
    unsigned int brindex;
    unsigned int found = 0;

    if (br_util_get_bridges(brindices, &numbridges) < 0)
    {
        bcmuLog_error("could not get bridge interfaces");
        return RETURN_ERR;
    }
    if (numbridges == 0)
    {
        bcmuLog_error("0 bridges!?!");
        return RETURN_ERR;
    }
    bcmuLog_notice("%d bridges found", numbridges);

    // for each bridge, check fdb entry and fill Eth device array
    for (brindex = 0; (brindex < numbridges) && !found; brindex++)
    {
        struct __fdb_entry *fdb;
        char brname[IFNAMSIZ] = {0};
        int cnt;

        fdb = (struct __fdb_entry *) calloc(MAX_FDB_READ, sizeof(struct __fdb_entry));
        if_indextoname(brindices[brindex], brname);
        cnt = br_util_read_fdb(brname, fdb, 0, MAX_FDB_READ);
        bcmuLog_notice("bridge ifindex[%d]=%d : %s cnt=%d",
            brindex, brindices[brindex], brname, cnt);

        if (cnt > 0) 
        {
            int index;

            for ( index = 0; (index < cnt) && !found; index++ )
            {
                char portName[IFNAMSIZ]={0};

                bcmuLog_notice("index %d "
                    "MAC=%02x:%02x:%02x:%02x:%02x:%02x ",
                    index,
                    fdb[index].mac_addr[0],
                    fdb[index].mac_addr[1],
                    fdb[index].mac_addr[2],
                    fdb[index].mac_addr[3],
                    fdb[index].mac_addr[4],
                    fdb[index].mac_addr[5]);

                if (memcmp(fdb[index].mac_addr, mac, 6) == 0)
                {
                    br_util_get_port_name(brname, fdb[index].port_no,
                        portName, sizeof(portName));

                    // only process entries on eth port
                    if (strstr(portName, "eth"))
                    {
                        char *pch;
                        if ((pch = strstr(portName, ".")))
                        {
                            *pch = '\0';
                        }
                        *port = ethsw_hal_name_to_port_id(portName);
                        found = 1;
                    }
                }
           }
       }  // process single bridge fdb (if cnt > 0)
       free(fdb);
    } // loop over all bridges

    if (!found)
    {
        return RETURN_ERR;
    }
    return RETURN_OK;
}
#endif

INT
CcspHalEthSwSetAgingSpeed(
        CCSP_HAL_ETHSW_PORT         PortId,
        INT                         AgingSpeed)
{
    INT aging_time; // aging_time is per switch. 1st parameter PortId is unsued.

    if (!isPortIdValid(PortId))    {
        bcmuLog_error("Error: Unsupported port id %d!", PortId);
        return RETURN_ERR;
    }

    if ((AgingSpeed < 0) || (AgingSpeed > 3600)){
        bcmuLog_error("Error: Unsupported AgingSpeed %d!", AgingSpeed);
        return RETURN_ERR;
    }

    bcmuLog_notice("AgingSpeed %d", AgingSpeed);

#if defined(HAS_SF2)
    // SF2 Aging Time Control register is at Page 02, Offset 06
    // bit20 : Age_change_enable, bit19-0 : Age_time
    aging_time = (AgingSpeed & 0xfffff) | 0x100000;
    if(bcm_reg_write_X(SF2_ETHSWCTL_UNIT, 0x0206, (char *)&aging_time, 4) != 0) {
        bcmuLog_error("set aging time fail");
        return RETURN_ERR;
    }
#else
    //Transform s to 10ms
    aging_time = AgingSpeed * 100;
    if(_set_system_aging_time(aging_time)){
        bcmuLog_error("set aging time fail");
        return RETURN_ERR;
    }
#endif
    return RETURN_OK;
}

/*
 * The input macaddr of CcspHalEthSwLocatePortByMacAddress 
 * can be char[6] or string with hex with : seperated.
 * So format the macaddr to char[6] first.
 */

#define MAC_STR_LEN 17 //strlen("00:10:18:00:00:00")
static void _format_mac_addr(unsigned char * macaddr, unsigned char * mac)
{
    char macstr[MAC_STR_LEN+1]={0};
    int values[6]={0};
    int i;

    snprintf(macstr, MAC_STR_LEN+1, "%s", macaddr);
    bcmuLog_notice("macstr %s", macstr);

    if (6 == sscanf(macstr, "%02x:%02x:%02x:%02x:%02x:%02x",
        &values[0],&values[1],&values[2],
        &values[3],&values[4],&values[5])) {
            for (i=0; i < 6; i++)
                mac[i] = (unsigned char) values[i];
    }
    else {
            for (i=0; i < 6; i++)
                mac[i] = macaddr[i];
    }
}

INT 
CcspHalEthSwLocatePortByMacAddress(
		unsigned char * macaddr, 
		INT * port)
{
    unsigned char mac[6]={0};

    // Check parameter availability
    if (macaddr == NULL || port == NULL) {
        bcmuLog_error("NULL input args!\n");
        return RETURN_ERR;
    }

    _format_mac_addr(macaddr, mac);
    bcmuLog_notice("MAC: %02x:%02x:%02x:%02x:%02x:%02x",
        mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

#if defined(HAS_SF2)
    int n = SF2_ETHSWCTL_UNIT;
    bcm_vlan_t vid = 0;
    char if_name[IFNAMSIZ];
    unsigned short v16 = 0;

    if(bcm_arl_read2(&n, (char *)mac, &vid, &v16) != 0) {
        bcmuLog_error("MAC: %02x:%02x:%02x:%02x:%02x:%02x was not found !",
                            mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
        return RETURN_ERR;
    }
    else {
        // switch ARL DATA format (bit15:Valid,14:Static,13:Age,12-10:Pri,8-0:Port/Pmap)
        *port = ((INT) v16 & 0x1ff);

        // switch port# to interface name
        if(bcm_ifname_get(n, *port, if_name) < 0) {
            bcmuLog_error("No such port, unit %d, port %d\n", n, *port);
            return RETURN_ERR;
        }

        // interface name to CCSP_HAL_ETHSW_EthPortx
        *port = ethsw_hal_name_to_port_id(if_name);

        bcmuLog_debug("MAC: %02x:%02x:%02x:%02x:%02x:%02x is on port=%d",
                      mac[0], mac[1], mac[2], mac[3], mac[4], mac[5], *port);
        return RETURN_OK;
    }
#else
    return _locate_port_by_mac(mac, port);
#endif
}

INT GWP_GetEthWanLinkStatus()
{
    UINT port;
    CCSP_HAL_ETHSW_LINK_RATE   speed;
    CCSP_HAL_ETHSW_DUPLEX_MODE duplex;
    CCSP_HAL_ETHSW_LINK_STATUS link_status;

    if(CcspHalExtSw_getEthWanPort(&port) != RETURN_OK) {
        bcmuLog_error("fail to get WAN port !\n");
        return RETURN_ERR;
    }

    if(CcspHalEthSwGetPortStatus(port+CCSP_HAL_ETHSW_EthPort1, &speed, &duplex, &link_status) != RETURN_OK) {
        bcmuLog_error("fail to get WAN (port %d) status !\n", port);
        return RETURN_ERR;
    }
    else {
        if (link_status == CCSP_HAL_ETHSW_LINK_Up)
            return 1;
        else
            return 0;
    }
}

INT
CcspHalEthSwSetPortAdminStatus
    (
        CCSP_HAL_ETHSW_PORT         PortId,
        CCSP_HAL_ETHSW_ADMIN_STATUS AdminStatus
    )
{
    const char *intfName=NULL;
    char cmd[64] = {0};

    if (!isPortIdValid(PortId))
    {
        bcmuLog_error("Error: Invalid port id %d!", PortId);
        return RETURN_ERR;
    }

    intfName = ethsw_hal_port_id_to_name(PortId);

    if (AdminStatus == CCSP_HAL_ETHSW_AdminUp)
    {
        sprintf(cmd,"ifconfig %s up",intfName);
    }
    else if (AdminStatus == CCSP_HAL_ETHSW_AdminDown)
    {
        sprintf(cmd,"ifconfig %s down",intfName);        
    }
    else
    {
        bcmuLog_error("Unsupported AdminStatus %d\n", AdminStatus);
        return RETURN_ERR;
    }

    bcmuLog_debug("cmd = %s", cmd);
    if (system(cmd) != 0)
    {
        bcmuLog_error("exec of %s failed", cmd);
        return RETURN_ERR;
    }

    return RETURN_OK;
}


INT
CcspHalEthSwGetPortAdminStatus
    (
        CCSP_HAL_ETHSW_PORT           PortId,
        PCCSP_HAL_ETHSW_ADMIN_STATUS  pAdminStatus
    )
{
    const char *intfName=NULL;

    if (pAdminStatus == NULL)
    {
        bcmuLog_error("Error: pAdminStatus is NULL!");
        return RETURN_ERR;
    }

    if (!isPortIdValid(PortId))
    {
        bcmuLog_error("Error: Invalid port id %d!", PortId);
        return RETURN_ERR;
    }

    intfName = ethsw_hal_port_id_to_name(PortId);

    if (sysUtl_isInterfaceConfigedUp(intfName) == TRUE) 
    {
        *pAdminStatus = CCSP_HAL_ETHSW_AdminUp;
    }
    else
    {
        *pAdminStatus = CCSP_HAL_ETHSW_AdminDown;
    }

    return RETURN_OK;
}

INT 
CcspHalExtSw_getAssociatedDevice
    (
        ULONG *output_array_size,
        eth_device_t **output_struct
    )
{
    eth_device_t *localArray=NULL;
    ULONG localCount=0;
    unsigned int numbridges = MAX_BRIDGES;
    int brindices[MAX_BRIDGES] = {0};
    unsigned int brindex;

    if ((output_array_size == NULL) || (output_struct == NULL))
    {
        bcmuLog_error("NULL input args %p/%p",
                      output_array_size, output_struct);
        return RETURN_ERR;
    }
    // We assume output_array_size is an "out" variable.  On entry, value is
    // ignored, and on successful exit, it indicates number of valid entries in
    // output_struct.
    *output_array_size = 0;
    *output_struct = NULL;

    if (br_util_get_bridges(brindices, &numbridges) < 0)
    {
        bcmuLog_error("could not get bridge interfaces");
        return RETURN_ERR;
    }
    if (numbridges == 0)
    {
        bcmuLog_error("0 bridges!?!");
        return RETURN_ERR;
    }
    bcmuLog_notice("%d bridges found", numbridges);

    // allocate Eth device array.  Allocate max possible entries.
    localArray = (eth_device_t *) calloc(numbridges * MAX_FDB_READ,
                                         sizeof(eth_device_t));
    if (localArray == NULL)
    {
        bcmuLog_error("calloc failed of %d bytes failed",
                      numbridges * MAX_FDB_READ * sizeof(eth_device_t));
        return RETURN_ERR;
    }

    // for each bridge, check fdb entry and fill Eth device array
    for (brindex = 0; brindex < numbridges; brindex++)
    {
        struct __fdb_entry *fdb = NULL;
        char brname[IFNAMSIZ] = {0};
        int cnt;

        fdb = (struct __fdb_entry *) calloc(MAX_FDB_READ, sizeof(struct __fdb_entry));
        if_indextoname(brindices[brindex], brname);
        cnt = br_util_read_fdb(brname, fdb, 0, MAX_FDB_READ);
        bcmuLog_notice("bridge ifindex[%d]=%d : %s cnt=%d",
                       brindex, brindices[brindex], brname, cnt);
        if (cnt > 0) 
        {
            int index;

            for ( index = 0; index < cnt; index++ )
            {
                char portName[IFNAMSIZ]={0};
                // only process fdb entries which is not local
                if (fdb[index].is_local)
                {
                    continue;
                }

                br_util_get_port_name(brname, fdb[index].port_no,
                                      portName, sizeof(portName));

                // only process entries on eth port
                if (strstr(portName, "eth"))
                {
                    eth_device_t *pDev=NULL;
                    char *pch;
                    if ((pch = strstr(portName, ".")))
                    {
                        *pch = '\0';
                    }

                    // copy data to current free slot
                    pDev = &(localArray[localCount]);
                    memcpy((void *)pDev->eth_devMacAddress, fdb[index].mac_addr, 6);
                    pDev->eth_port = ethsw_hal_name_to_port_id(portName);
                    pDev->eth_Active = TRUE;
                    pDev->eth_vlanid = 0;

                    bcmuLog_notice("Eth Assoc Device[%d] port %d (%s) "
                                  "MAC=%02x:%02x:%02x:%02x:%02x:%02x ",
                                  index, pDev->eth_port, portName,
                                  pDev->eth_devMacAddress[0],
                                  pDev->eth_devMacAddress[1],
                                  pDev->eth_devMacAddress[2],
                                  pDev->eth_devMacAddress[3],
                                  pDev->eth_devMacAddress[4],
                                  pDev->eth_devMacAddress[5]);

                    localCount++;
                }
            }
        }  // process single bridge fdb (if cnt > 0)
        free(fdb);
    } // loop over all bridges


    *output_struct = localArray;  // caller is responsible for free
    *output_array_size = localCount;

    bcmuLog_notice("Total %d Eth Associated Device(s)", *output_array_size);
    return RETURN_OK;
}

void CcspHalExtSw_ethAssociatedDevice_callback_register(CcspHalExtSw_ethAssociatedDevice_callback callback_proc)
{
    associatedEthCbFunc = callback_proc;
}

void CcspHalEthSw_RegisterLinkEventCallback(ethsw_ethLinkEventCallback callback_proc)
{
    linkEventCallback = callback_proc;
}

