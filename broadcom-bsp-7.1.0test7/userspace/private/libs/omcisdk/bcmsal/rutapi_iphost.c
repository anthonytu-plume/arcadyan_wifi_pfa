/***********************************************************************
 *
 *  Copyright (c) 2024 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:omcid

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
*      OMCI Wrapper (OW) System Configuration/Adaptation Layer (SAL)
*      implementation - functions related to IP host.
*
*****************************************************************************/

#if defined(OMCISAL_IPHOST_1)

/* ---- Include Files ----------------------------------------------------- */

#include <pthread.h>
#include <fcntl.h>
#include "owsvc_api.h"
#include "owrut_proc.h"
#include "omcicfg_defs.h"
#include "owrut_cmsdefs.h"
#include "ponsys_api.h"
#include "bcm_ethswutils.h"
#include "bcm_retcodes.h"
#include "bcm_boarddriverctl.h"
#include "bcm_boardutils.h"

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "rut_util.h"
#include "owrut_cmsapi.h"
#include "owrut_bdkapi.h"
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */

#include "omci_objectid.h"
#include "owrut_l3.h"
#include "owrut_bcmapi.h"
#include "owrut_util.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static void notifyL3InterfaceStatus(char *ifNameP, UBOOL8 isLinkUp,
  UBOOL8 isIpv4, void *cfgP);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  notifyL3InterfaceStatus
*  PURPOSE:   Notify the system about status change of OMCI-managed L3
*             interface.
*  PARAMETERS:
*      ifNameP - interface associated with the message.
*      isLinkUp - interface up/down status.
*      isIpv4 - TRUE: ipv4, FALSE: ipv6.
*      cfgP - pointer to additional configuration data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void notifyL3InterfaceStatus(
  char *ifNameP __attribute__((unused)),
  UBOOL8 isLinkUp __attribute__((unused)),
  UBOOL8 isIpv4 __attribute__((unused)),
  void *cfgP __attribute__((unused)))
{
#if defined(BRCM_CMS_BUILD)
    cms_notifyL3InterfaceStatus(ifNameP, isLinkUp, isIpv4, cfgP);
#elif defined(BRCM_BDK_BUILD)
    bdk_notifyL3InterfaceStatus(ifNameP, isLinkUp, isIpv4, cfgP);
#else
    omciLog_notice("Placeholder");
#endif /* BRCM_CMS_BUILD */
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_startPing
*  PURPOSE:   Start ping command with command line options.
*  PARAMETERS:
*      cmdLine - pointer to command line options.
*  RETURNS:
*      PID of the started process.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 owapi_rut_startPing(char *cmdLine __attribute__((unused)))
{
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)

    const char *prefix = "/bin";
    char cmd[BUFLEN_512] = {0};
    SINT32 pid = 0;
    CmsRet ret = CMSRET_SUCCESS;

    /* Add platform specific options. */
#if defined(BRCM_CMS_BUILD)
    snprintf(cmd, sizeof(cmd), "-m -d %d %s", EID_OMCID, cmdLine);
#else
    snprintf(cmd, sizeof(cmd), "-n -m -d %d %s", EID_OMCID, cmdLine);
#endif /* BRCM_CMS_BUILD */

    ret = owrut_launchApp(prefix, "bcm_ping", cmd, &pid);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("owrut_launchApp() failed, cmd=%s", cmd);
    }

    omciLog_debug("cmd=%s, pid=%d, ret=%d", cmd, pid, ret);

    return pid;

#else /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */

    omciLog_notice("Placeholder");

    return 0;

#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_startTraceroute
*  PURPOSE:   Start traceroute command with command line options.
*  PARAMETERS:
*      cmdLine - pointer to command line options.
*  RETURNS:
*      PID of the started process.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 owapi_rut_startTraceroute(char *cmdLine __attribute__((unused)))
{
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)

    const char *prefix = "/usr/bin";
    char cmd[BUFLEN_512] = {0};
    SINT32 pid = 0;
    CmsRet ret = CMSRET_SUCCESS;

    /* Add platform specific options. */
#if defined(BRCM_CMS_BUILD)
    snprintf(cmd, sizeof(cmd), "-M -R %d %s", EID_OMCID, cmdLine);
#else
    snprintf(cmd, sizeof(cmd), "-N -M -R %d %s", EID_OMCID, cmdLine);
#endif /* BRCM_CMS_BUILD */

    ret = owrut_launchApp(prefix, "bcm_traceroute", cmd, &pid);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("owrut_launchApp() failed, cmd=%s", cmd);
    }

    omciLog_debug("cmd=%s, pid=%d, ret=%d", cmd, pid, ret);

    return pid;

#else /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */

    omciLog_notice("Placeholder");

    return 0;

#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_startStopIpv4DhcpClient
*  PURPOSE:   Start/stop IPv4 DHCP client.
*  PARAMETERS:
*      dhcpv4CfgP - pointer to IP host DHCP client configuration.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_startStopIpv4DhcpClient(
  omciIpv4DhcpCfg *dhcpv4CfgP __attribute__((unused)))
{
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)

    char cmd[BUFLEN_1024] = {0};
    CmsRet ret = CMSRET_SUCCESS;

    if (dhcpv4CfgP->stopFlag != TRUE)
    {
        /* Start DHCP client. Kill old DHCP client if any. */
        if (dhcpv4CfgP->oldPid != CMS_INVALID_PID)
        {
            terminateApp("dhcpc", dhcpv4CfgP->oldPid, ret);
        }

        /* Reject argument injection via the OLT-supplied ONU identifier.
         *
         * onuIdStr originates from the G.988 IP Host Config Data ME
         * attribute "ONU identifier" (25-byte string), written by the
         * OLT over the OMCI channel (OMCC).  Below, onuIdStr is
         * interpolated verbatim into cmd with snprintf (e.g.
         * "-i %s -c %s -e %u"), and cmd is later space-tokenised by
         * prctl_spawnProcess() when launching dhcpc.
         *
         * If onuIdStr contains whitespace (space, tab, CR, LF), those
         * bytes become token boundaries, turning the single intended
         * "-c <id>" argument into additional discrete argv elements
         * (e.g. "-s /path" or "-i <iface>") that dhcpc/udhcpc would
         * silently accept.
         *
         * Whitespace is the only injection vector because it is the
         * sole tokenisation delimiter used by prctl_spawnProcess().
         * G.988 already caps the field at 25 bytes, so a charset gate
         * on whitespace is sufficient to keep the value confined to a
         * single argv slot.
         */
        if (dhcpv4CfgP->onuIdStr &&
          strpbrk(dhcpv4CfgP->onuIdStr, " \t\r\n") != NULL)
        {
            omciLog_error("Invalid onuIdStr (whitespace)");
            return CMSRET_INVALID_ARGUMENTS;
        }

        /* Generate dhcpc command line. */
        if (dhcpv4CfgP->onuIdStr)
        {
#if defined(BRCM_CMS_BUILD)
            snprintf(cmd, sizeof(cmd), "-i %s -c %s -e %u",
              dhcpv4CfgP->ifNameP, dhcpv4CfgP->onuIdStr, EID_OMCID);
#else
            snprintf(cmd, sizeof(cmd), "-i %s -c %s -e %u -B",
              dhcpv4CfgP->ifNameP, dhcpv4CfgP->onuIdStr, EID_OMCID);
#endif /* BRCM_CMS_BUILD */
        }
        else
        {
#if defined(BRCM_CMS_BUILD)
            snprintf(cmd, sizeof(cmd), "-i %s -e %u",
              dhcpv4CfgP->ifNameP, EID_OMCID);
#else
            snprintf(cmd, sizeof(cmd), "-i %s -e %u -B",
              dhcpv4CfgP->ifNameP, EID_OMCID);
#endif /* BRCM_CMS_BUILD */
        }

        launchApp("dhcpc", dhcpv4CfgP->ifNameP, cmd, dhcpv4CfgP->newPid, ret);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("Failed to launch dhcpc on %s, ret=%d",
              dhcpv4CfgP->ifNameP, ret);
            return ret;
        }
    }
    else
    {
        terminateApp("dhcpc", dhcpv4CfgP->oldPid, ret);
    }

    omciLog_debug("dhcpv4CfgP(stopFlag=%d, oldPid=%d, newPid=%d, "
      "onuIdStr=%s, ifNameP=%s, ret=%d",
      dhcpv4CfgP->stopFlag, dhcpv4CfgP->oldPid, dhcpv4CfgP->newPid,
      dhcpv4CfgP->onuIdStr, dhcpv4CfgP->ifNameP, ret);

    return ret;

#else /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */

    omciLog_notice("Placeholder");

    return CMSRET_SUCCESS;

#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_startStopIpv6DhcpClient
*  PURPOSE:   Start/stop DHCPv6 client.
*  PARAMETERS:
*      dhcpv6CfgP - pointer to DHCPv6 client configuration.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_startStopIpv6DhcpClient(
  omciIpv6DhcpCfg *dhcpv6CfgP __attribute__((unused)))
{
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)

    char dhcp6cConfFile[BUFLEN_64] = {0};
    char cmd[BUFLEN_1024] = {0};
    UINT16 offset = 0, wrote = 0, max = BUFLEN_1024;
    UBOOL8 dynamicIpEnabled = FALSE;
    CmsRet ret = CMSRET_SUCCESS;

    if (dhcpv6CfgP->stopFlag != TRUE)
    {
        /* Start DHCP client. Kill old DHCP client if any. */
        if (dhcpv6CfgP->oldPid != CMS_INVALID_PID)
        {
            terminateApp("dhcp6c", dhcpv6CfgP->oldPid, ret);
        }

        l3_createDhcp6cConfigFile(dhcpv6CfgP->ifNameP, dynamicIpEnabled);

        /* Generate dhcp6c command line. */
        snprintf(dhcp6cConfFile, sizeof(dhcp6cConfFile),
          "/var/dhcp6c_%s.conf", dhcpv6CfgP->ifNameP);

#if defined(BRCM_CMS_BUILD)
        wrote = snprintf(&cmd[offset], max - offset, "-c %s -r %u",
          dhcp6cConfFile, EID_OMCID);
#else
        wrote = snprintf(&cmd[offset], max - offset, "-n -c %s -r %u",
          dhcp6cConfFile, EID_OMCID);
#endif /* BRCM_CMS_BUILD */

        offset += wrote;
        wrote = snprintf(&cmd[offset], max - offset, " %s",
          dhcpv6CfgP->ifNameP);

        launchApp("dhcp6c", dhcpv6CfgP->ifNameP, cmd, dhcpv6CfgP->newPid, ret);
    }
    else
    {
        terminateApp("dhcp6c", dhcpv6CfgP->oldPid, ret);
    }

    omciLog_debug("dhcpv6CfgP(stopFlag=%d, oldPid=%d, newPid=%d, "
      "onuIdStr=%s, ifNameP=%s, ret=%d",
      dhcpv6CfgP->stopFlag, dhcpv6CfgP->oldPid, dhcpv6CfgP->newPid,
      dhcpv6CfgP->onuIdStr, dhcpv6CfgP->ifNameP, ret);

    return ret;

#else /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */

    omciLog_notice("Placeholder");

    return CMSRET_SUCCESS;

#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_configIpv4Host
*  PURPOSE:   Apply IPv4 host related configurations and actions.
*  PARAMETERS:
*      ipv4CfgP - pointer to IP host config data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      ipv4CfgP->delFlag is set to TRUE when DHCP is expired, or IP host
*      interface is to be removed.
*
*      OMCI-managed IP host is for the ONU-terminated IP services. An IP
*      application (such as Voice) may use the IP host interface; there is
*      also a possible (but less common) use case that the TR-69c may use the
*      IP host interface for its connectivity. The OMCI stack needs to make
*      the IP host information accessible to other components, and publish
*      the interface status.
*
*      Functions such as cms_resetAcsConfig() and cms_configDnsServers() were
*      copied from the CMS-based implementation. Note the implementation has
*      the risk of overwriting the valid parameters in the TR-98/TR-181
*      data model that may have been configured by other protocol sources.
*      Leave the implementation as is since the use cases are not common,
*      update if necessary.
*****************************************************************************/
CmsRet owapi_rut_configIpv4Host(omciIpv4HostCfg *ipv4CfgP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;
    UBOOL8 isIpv4 = TRUE;

    if (ipv4CfgP->delFlag != TRUE)
    {
        l3_configIpv4Interface(ipv4CfgP);
    }
    else
    {
        if (ipv4CfgP->ifNameP != NULL)
        {
#if defined(BRCM_CMS_BUILD)
            cms_resetAcsConfig(ipv4CfgP->ifNameP);
#endif /* BRCM_CMS_BUILD */
        }
    }

#if defined(BRCM_CMS_BUILD)
    cms_configDnsServers(ipv4CfgP->cfgData.primaryDns,
      ipv4CfgP->cfgData.secondaryDns);
#endif /* BRCM_CMS_BUILD */

    /* Send UP notification if static IP, or DHCP and connected. */
    if ((ipv4CfgP->delFlag == FALSE) &&
      ((!isStaticIp(ipv4CfgP->ipOptions) &&
      (ipv4CfgP->connectionStatus == OMCI_CONN_CONNECTED)) ||
      (isStaticIp(ipv4CfgP->ipOptions))))
    {
        notifyL3InterfaceStatus(ipv4CfgP->ifNameP, TRUE, isIpv4, ipv4CfgP);
    }
    /* Send DOWN notification if DHCP and connected. */
    else if ((ipv4CfgP->delFlag == TRUE) ||
     (!isStaticIp(ipv4CfgP->ipOptions) &&
     (ipv4CfgP->connectionStatus == OMCI_CONN_DISCONNECTED)))
    {
        notifyL3InterfaceStatus(ipv4CfgP->ifNameP, FALSE, isIpv4, ipv4CfgP);
    }

#ifdef DMP_X_ITU_ORG_VOICE_SIP_1
    /*
     * Note: this is not correct, OMCI should not blindly overwrite
     * the voice bound interface.
     */
    /* setVoipBoundIfNameAddress(ipv4CfgP->ifNameP, ipv4CfgP->cfgData.ipAddress); */
#endif

    omciLog_debug("ipv4DhcpCfg(delFlag=%d, meId=%d, ipOptions=0x%x, ifNameP=%s, "
      "cfgData(ipAddress=0x%08x, mask=0x%08x, gateway=0x%08x, "
      "primaryDns=0x%08x, secondaryDns=0x%08x), ret=%d",
      ipv4CfgP->delFlag, ipv4CfgP->meId, ipv4CfgP->ipOptions,
      ipv4CfgP->ifNameP, ipv4CfgP->cfgData.ipAddress,
      ipv4CfgP->cfgData.mask, ipv4CfgP->cfgData.gateway,
      ipv4CfgP->cfgData.primaryDns, ipv4CfgP->cfgData.secondaryDns, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_configIpv6Host
*  PURPOSE:   Apply IPv6 host related configurations and actions.
*  PARAMETERS:
*      ipv6CfgP - pointer to IP host config data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      ipv6CfgP->delFlag is set to TRUE when DHCP is expired, or IP host
*      interface is to be removed.
*****************************************************************************/
CmsRet owapi_rut_configIpv6Host(omciIpv6HostCfg *ipv6CfgP)
{
    UBOOL8 isIpv4 = FALSE;

    l3_configIpv6Interface(ipv6CfgP);

    /* Send UP notification if static IP, or DHCP and connected. */
    if ((ipv6CfgP->delFlag == FALSE) &&
      ((!isIpv6DhcpDisabled(ipv6CfgP->ipOptions) &&
      (ipv6CfgP->connectionStatus == OMCI_CONN_CONNECTED)) ||
      (isIpv6DhcpDisabled(ipv6CfgP->ipOptions))))
    {
        notifyL3InterfaceStatus(ipv6CfgP->ifNameP, TRUE, isIpv4,
          (void*)ipv6CfgP);
    }
    /* Send DOWN notification if DHCP and connected. */
    else if ((ipv6CfgP->delFlag == TRUE) ||
      (!isIpv6DhcpDisabled(ipv6CfgP->ipOptions) &&
     (ipv6CfgP->connectionStatus == OMCI_CONN_DISCONNECTED)))
    {
        notifyL3InterfaceStatus(ipv6CfgP->ifNameP, FALSE, isIpv4,
          (void*)ipv6CfgP);
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_updateIpv6Addr
*  PURPOSE:   Add/remove an IPv6 address on a given interface. An interface
*             may be configured with multiple IPv6 addresses.
*  PARAMETERS:
*      action - setctrl opcode (write, delete or clear all).
*      ipAddrP - IPv6 address in binary format.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Update the implementation when there is such use case.
*****************************************************************************/
CmsRet owapi_rut_updateIpv6Addr(OmciEntryAction action __attribute__((unused)),
  OmciIpv6Addr *ipAddrP __attribute__((unused)))
{
    omciLog_notice("Placeholder. Update when necessary, %u, %p", action, ipAddrP);
    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_updateIpv6DefaultRouter
*  PURPOSE:   Add/remove a default router on a given interface. An interface
*             may be configured with multiple default routers.
*  PARAMETERS:
*      action - setctrl opcode (write, delete or clear all).
*      ipAddrP - IPv6 address in binary format.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Update the implementation when there is such use case.
*****************************************************************************/
CmsRet owapi_rut_updateIpv6DefaultRouter(
  OmciEntryAction action __attribute__((unused)),
  OmciIpv6Addr *ipAddrP __attribute__((unused)))
{
    omciLog_notice("Placeholder. Update when necessary, %u, %p", action, ipAddrP);
    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_configTcpUdpTosRules
*  PURPOSE:   Trigger TCP/UDP config data related configuration.
*  PARAMETERS:
*      tcpUdpCfgP - pointer to the tcpUdp configuration.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owapi_rut_configTcpUdpTosRules(
  omciTcpUdpCfg *tcpUdpCfgP __attribute__((unused)))
{
    omciLog_debug("tcpUdpCfgP(addFlag=%d, ipHostMeId=%u, ipHostOptions=%u, "
      "ifNameP=%s, cfgData(meId=%u, protocol=%u, portId=%u, tos=%u)",
      tcpUdpCfgP->addFlag, tcpUdpCfgP->ipHostMeId,
      tcpUdpCfgP->ipHostOptions, tcpUdpCfgP->ifNameP,
      tcpUdpCfgP->cfgData.meId, tcpUdpCfgP->cfgData.protocol,
      tcpUdpCfgP->cfgData.portId, tcpUdpCfgP->cfgData.tos);

    l3_configTcpUdpTosRules(tcpUdpCfgP);
}

#endif /* OMCISAL_IPHOST_1 */
