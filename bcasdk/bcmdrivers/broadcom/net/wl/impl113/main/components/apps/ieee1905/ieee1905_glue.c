/***********************************************************************
 *
 *  Portions from GENAI: <Claude-Sonnet-4.5, Cursor>
 *
 * <:copyright-BRCM:2013:proprietary:standard
 *
 *    Copyright (c) 2013 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 * $Change: 116460 $
 ***********************************************************************/

/*
 * IEEE1905 Glue
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/sockios.h>
#include <linux/if.h>
#include "ieee1905_glue.h"
#include "ieee1905_plc.h"
#include "ieee1905_wlcfg.h"
#include "ieee1905_ethstat.h"
#include "ieee1905_trace.h"
#include "ieee1905_datamodel_priv.h"
#include "i5api.h"
#include "ieee1905_brutil.h"
#include "ieee1905_tlv.h"
#include "ieee1905_interface.h"
#if defined(SUPPORT_ETHSWCTL)
#include "ethswctl_api.h"
#endif
#if defined(BRCM_CMS_BUILD)
#include "ieee1905_cmsutil.h"
#include "ieee1905_cmsmdm.h"
#endif
#ifdef MULTIAP
#include <bcmnvram.h>
#include "shutils.h"
#include "wlutils.h"
#include "wlif_utils.h"
#endif /* MULTIAP */

#define I5_TRACE_MODULE i5TraceGlue

/* Timeout in Milliseconds to process netlink event */
#define I5_PROCESS_NETLINK_EVENT_TMEOUT_MS 500

typedef unsigned short i5GlueInterfaceGetMediaType(const char *ifname, unsigned char *pMediaInfo,
  int *pMediaLen, unsigned char *netTechOui, unsigned char *netTechVariant,
  unsigned char *netTechName, unsigned char *url, int sizeUrl);

static int i5GlueRead6GBandLockConfig(void);
static void i5GlueDisableHWSTP(char *ifname);
static void i5GlueEnableHWSTP(char *ifname);

#define I5_GLUE_PRIM_VLAN_IFR_ADD_TIMEOUT_MSEC	5000
static void i5GlueDelPrimVlanIfrAddTimer(i5_vlan_ifr_node *ifr_node);
static void i5GluePrimVlanIfrAddTimeout(void *arg);

#define I5_GLUE_INTERFACE_EXACT_MATCH   (1 << 0)

/* I5_GLUE_INTERFACE_EXACT_MATCH can be set in the flags field to require exact name match
 * anything requiring an exact match should be at the start of the list.
 * For ethernet interface(eth) use lan_ifnames in case of MULTIAP. For WDS and vlan interafces
 * use this list. Moved eth interfaces to non MULTIAP because in CMS build, the virtual interfaces
 * getting created for each eth interface. So, it creates socket for both and starts recieveing
 * packet on both interfaces.
 */

#define I5_NFT_TABLE      "bridge br_nat"
#define I5_NFT_CHAIN      "Prerouting"

static int i5GlueAssign1905AlMac(unsigned int multiapMode)
{
#if defined(CMS_BOARD_UTIL_SUPPORT)
#if defined(SUPPORT_HOMEPLUG)
  unsigned char tmpMacAddr[MAC_ADDR_LEN];
  /* TDB: 1905 daemon and homeplugd start at roughly the same time and
     both request a MAC address. MAC addresses are reassigned every time
     the board boots. This can result in 1905 and homeplugd
     swapping MAC addresses after a reboot. To avoid this,
     1905 will request the PLC MAC before requesting its own MAC */
  i5CmsutilGet1901MacAddress(tmpMacAddr);
#endif
  if ( i5CmsutilGet1905MacAddress(i5_config.i5_mac_address) < 0 ) {
    return -1;
  }
#elif defined(WIRELESS)
  if ( i5WlCfgGet1905MacAddress(multiapMode, i5_config.i5_mac_address) < 0 ) {
    return -1;
  }
#else
  /* assign a random MAC */
  srand((unsigned)time(NULL));
  i5_config.i5_mac_address[0] = 0x02;
  i5_config.i5_mac_address[1] = 0x10;
  i5_config.i5_mac_address[2] = 0x18;
  i5_config.i5_mac_address[3] = rand() & 0xFF;
  i5_config.i5_mac_address[4] = rand() & 0xFF;
  i5_config.i5_mac_address[5] = rand() & 0xFF;
#endif

  printf("1905 MAC: %02x:%02x:%02x:%02x:%02x:%02x\n",
           i5_config.i5_mac_address[0], i5_config.i5_mac_address[1], i5_config.i5_mac_address[2],
           i5_config.i5_mac_address[3], i5_config.i5_mac_address[4], i5_config.i5_mac_address[5]);
  return 0;
}

/* Check if the interface is WDS or not */
int i5GlueIsIfnameWDS(const char *ifname)
{
  return (!strncmp(ifname, I5_GLUE_WLCFG_WDS_NAME_STRING, strlen(I5_GLUE_WLCFG_WDS_NAME_STRING)));
}

/* Check if the operational status UP or Down */
int i5GlueIsOperStateUP(const char *ifname)
{
  char path[MAX_PATH_NAME];
  char operStatus[32];
  FILE *f;

  snprintf(path, MAX_PATH_NAME, "/sys/class/net/%s/operstate", ifname);
  f = fopen(path, "r");
  if ( f ) {
    if ((fscanf(f, "%31s", &operStatus[0]) == 1) &&
        ((0 == strcmp("up", &operStatus[0])) || (0 == strcmp("unknown", &operStatus[0])) )
       ) {
      fclose(f);
      return 1;
    }
    fclose(f);
  }
  else {
    i5TraceError("cannot read operstate for interface %s\n", ifname);
  }

  return 0;
}

/* Once a data model entry is created for an interface 1905 will create a socket
 * to send and receive packets. This interface can be used to prevent a socket
 * from being created. Right now,
 * 1. If the interface is not oeprational it is excluded
 * 2. If the interface is only fronthaul in case of WiFi interface, it is excluded
 * 3. If the multiap_backhaultype NVRAM is set to WiFi, exclude ethernet interfaces
 */
int i5GlueInterfaceIsSocketRequired(char const *ifname, unsigned short media_type,
  char *real_ifname)
{
#ifdef MULTIAP
  char *nvval;
  unsigned int backhaul_type, mapFlags;
  char prefix[I5_MAX_IFNAME], tmpifname[I5_MAX_IFNAME];

  /* Special case for MultiAP certification on 47189 ACDBMR board where there is only one ethernet
   * port. We should not create socket on ethernet interface if the onboarding type is WiFi
   */
  if (i5DmIsInterfaceEthernet(media_type)) {
    nvval = nvram_get(I5_WLCFG_NVRAM_BACKHAUL_TYPE);
    /* Process only if the backhaul type is set. This is set from Sigma agent */
    if (nvval) {
      backhaul_type = strtoul(nvval, NULL, 0);
      /* If the backhaul type is WiFi, dont create socket for ethernet interface */
      if (backhaul_type == I5_WLCFG_BACKHAUL_WIFI) {
        i5TraceInfo("ifname[%s] MediaType[%d] BackhaulType[%d]. Its WiFi. So socket not "
          "required on ethernet interface\n", ifname, media_type, backhaul_type);
        return 0;
      }
    }
    nvval = nvram_get(I5_GLUE_NVRAM_ETH_FILTER_IFNAMES);
    if (nvval && ifname && find_in_list(nvval, ifname)) {
      i5TraceInfo("Do NOT create socket on filtered ifname[%s]\n", ifname);
      return 0;
    }
  } else if (i5DmIsInterfaceWireless(media_type)) {
    /* In case of wireless interfaces, no need to open sockets on non backhaul interfaces. In case
     * of backhaul AP, create only on WDS interface.
     * So, check the wlxy_map NVRAM before creating the sockets. If this interface is Virtual VLAN
     * interface then use the real ifname
     */
    if (real_ifname && strlen(real_ifname) > 0) {
      I5STRNCPY(tmpifname, real_ifname, sizeof(tmpifname));
    } else {
      I5STRNCPY(tmpifname, ifname, sizeof(tmpifname));
    }

    if (i5WlCfgGetPrefix(tmpifname, prefix, sizeof(prefix)) == 0) {
      mapFlags = strtoul(i5WlCfgGetNvVal(prefix, "map"), NULL, 0);
      i5TraceInfo("ifname[%s] tmpifname[%s] Prefix[%s] MediaType[%d] mapFlags[0x%x]\n",
        ifname, tmpifname, prefix, media_type, mapFlags);
      if (!(mapFlags & (IEEE1905_MAP_FLAG_STA | IEEE1905_MAP_FLAG_BACKHAUL))) {
        i5TraceInfo("ifname[%s] tmpifname[%s] Prefix[%s] MediaType[%d] mapFlags[0x%x]. Its not "
          "backhaul or STA interface\n", ifname, tmpifname, prefix, media_type, mapFlags);
        return 0;
      }
      if ((mapFlags & IEEE1905_MAP_FLAG_BACKHAUL) && !i5GlueIsIfnameWDS(tmpifname)) {
        i5TraceInfo("ifname[%s] tmpifname[%s] Prefix[%s] MediaType[%d] mapFlags[0x%x]. Its non "
          "WDS backhaul\n", ifname, tmpifname, prefix, media_type, mapFlags);
        return 0;
      }
    }
  }
#endif /* MULTIAP */

  /* don't create socket if interface is not operational */
  if (i5GlueIsOperStateUP(ifname)) {
    return 1;
  }

  i5TraceInfo("ifname[%s] Do not create socket\n", ifname);
  return 0;
}

/* This function is used to exclude interfaces prior to creating a data model entry.
 *  - excludes interfaces flagged as WAN
 *  - if a bridge exists, exclude interfaces that are not members of a bridge
 *
 * NOTE: This function assumes the bridge interfaces are learned before all other interfaces
 */
int i5GlueInterfaceFilter(char const *ifname)
{
#if defined(WANDEV_SUPPORT)
  /* WAN device identification comes from  bcmnet_ioctl_iswandev() of bcmnet.h.
   * Because of typedef confliction, bcmnet.h can not be included.
   */
  struct info_extflags {
    char if_name[IFNAMSIZ];
    struct extflags {
      unsigned int unused : 25;
      unsigned int is_bcm_dev : 1;
      unsigned int is_wlan : 1;
      unsigned int is_hw_switch : 1;
      unsigned int is_hw_fdb : 1;
      unsigned int is_ppp : 1;
      unsigned int is_vlan : 1;
      unsigned int is_wan : 1;
    } ret_val;
  } info;

  char bcmnet_dev[] = "/dev/bcmnet";
  int fd, err;

  if (!strcmp(ifname, ".") || !strcmp(ifname, ".."))
    return 1;

  fd = open(bcmnet_dev, O_RDWR);
  if (fd < 0) {
    i5Trace("Unable to open %s\n", bcmnet_dev);
    return 1;
  }

  strncpy(info.if_name, ifname, sizeof(info.if_name) - 1);
  info.if_name[sizeof(info.if_name) - 1] = '\0';
  *((unsigned int *)&info.ret_val) = 0;

  /* BCMNET_IOCTL_GET_EXT_FLAGS 0 */
  err = ioctl(fd, 0, &info);
  close(fd);
  if (err == -1) {
      i5Trace("ifname %s fails to get ext flags\n", ifname);
      return 1;
  }

  if (info.ret_val.is_wan) {
    i5Trace("ifname %s is WAN\n", ifname);
    return 0;
  }
#endif

  /* If MULTIAP is defined, interfaces are filtered based on lan_ifnames.
   * So no need to check if the device is on bridge or not
   */
#ifndef MULTIAP
  if ( !i5BrUtilDevIsBridge (ifname) ) {
    i5_dm_device_type *selfDevice = i5DmGetSelfDevice();

    if (NULL == selfDevice) {
      i5TraceInfo("No device yet\n");
      return 0;
    }
    else if ( selfDevice->bridging_tuple_list.ll.next != NULL ) {
      char path[MAX_PATH_NAME];
      struct stat s;
      snprintf(path, MAX_PATH_NAME, "/sys/class/net/%s/brport", ifname);

      i5TraceInfo("Bridge Detected, checking for %s\n",path);

      if ( (stat(path, &s) != 0) || (!S_ISDIR(s.st_mode)) ) {
#if defined(WIRELESS)
        /* For boards 4709 DHDAP-ATLAS some interfaces will be
	 * on forwarder. Check if it is in forwarder before ignoring it
         */
        if (i5WlCfgIsInterfaceInFwder(ifname) == 1) {
          return 1;
        }
#endif
        i5TraceInfo("Not in bridge: %s\n",ifname);
        return 0;
      }
    }
  }
#endif /* !MULTIAP */

  return 1;
}

unsigned short i5GlueInterfaceGetMediaInfoFromName( char const *ifname, unsigned char *pMediaInfo,
                                                    int *pMediaLen, unsigned char *pNetTechOui,
                                                    unsigned char *pNetTechVariant,
                                                    unsigned char *pNetTechName, unsigned char *url,
                                                    int sizeUrl, char *real_ifname,
                                                    bool from_netlink)
{
  i5GlueInterfaceGetMediaType *getMediaType = NULL;
  int mediaType = I5_MEDIA_TYPE_UNKNOWN;
  char tmpifname[I5_MAX_IFNAME];
#ifdef MULTIAP
  int unit = -1, found = 0, isSecondary = 0;
  char os_name[I5_MAX_IFNAME];
#endif

  i5TraceInfo("\n");

  I5STRNCPY(tmpifname, ifname, sizeof(tmpifname));

  if ( 0 == i5GlueInterfaceFilter(tmpifname) ) {
    return I5_MEDIA_TYPE_UNKNOWN;
  }

  if ( i5BrUtilDevIsBridge(tmpifname) ) {
    return I5_MEDIA_TYPE_BRIDGE;
  }

#ifdef MULTIAP
  found = ieee1905_find_in_all_lanifnames_list(ifname);
  /* Now without restart, the ifnames list in wbd_master and wbd_slave can be different because
   * wbd_slave will create the BSS on the fly. So, in controller, if this function gets called
   * as part of interface add from netlink and if the non WDS ifnames is not
   * found in ifnames list,free the ifnames list and find it again. While finding it again, if the
   * ifnames list is empty it will read the NVRAM and fill it
   * Skipping WDS bcoz for every backahul STA association this event will come
   */
  if (!found && from_netlink && I5_IS_MULTIAP_CONTROLLER(i5_config.flags) &&
    !i5GlueIsIfnameWDS(ifname)) {
    ieee1905_free_lanifnames_list();
    found = ieee1905_find_in_all_lanifnames_list(ifname);
  }

  /* If the ifname is virtual VLAN ifname, then start using the real ifname */
  if (!found && I5_IS_TS_ACTIVE(i5_config.flags) &&
    i5GlueIsIfnameVLAN(ifname, tmpifname, &isSecondary)) {
    found = 1;
    if (real_ifname) {
      I5STRNCPY(real_ifname, tmpifname, IFNAMSIZ);
    }
    if (isSecondary) {
      i5Trace("ifname[%s] tmpifname[%s] is Secondary, no need to use it\n", ifname, tmpifname);
      return I5_MEDIA_TYPE_UNKNOWN;
    }
    i5Trace("ifname[%s] is VLAN tmpifname[%s]\n", ifname, tmpifname);
  }

  if (found) {
    /* call nvifname_osifname() to guarantee that the interface name is in the  os native format */
    if (nvifname_to_osifname(tmpifname, os_name, sizeof(os_name)) < 0) {
      i5Trace("Failed nvifname_to_osifname ifname %s name %s\n", ifname, tmpifname);
    } else {
      if (wl_probe(os_name) || wl_ioctl(os_name, WLC_GET_INSTANCE, &unit, sizeof(unit))) {
        /* Its a Ethernet interface */
        getMediaType = i5EthStatFetchIfInfo;
        i5Trace("ifname %s tmpifname %s os_name %s Ethernet Interface\n", ifname, tmpifname,
          os_name);
      } else {
        /* Its a wireless interface */
        getMediaType = i5WlCfgFetchWirelessIfInfo;
        i5Trace("ifname %s tmpifname %s os_name %s Wireless Interface\n", ifname, tmpifname,
          os_name);
      }
    }
  }

  if (!found && i5GlueIsIfnameWDS(ifname)) {
    getMediaType = i5WlCfgFetchWirelessIfInfo;
  }

  if (getMediaType) {
    mediaType = getMediaType(tmpifname, pMediaInfo, pMediaLen, pNetTechOui, pNetTechVariant,
      pNetTechName, url, sizeUrl);
    i5Trace("ifname %s tmpifname %s mediaType %x\n", ifname, tmpifname, mediaType);
    return mediaType;
  }

#endif /* MULTIAP */

  return mediaType;
}

int i5GlueMainInit(unsigned int multiapMode)
{
  if ( i5GlueAssign1905AlMac(multiapMode) < 0 ) {
    return -1;
  }

#if defined(SUPPORT_ETHSWCTL)
  /* Program the integrated switch to not flood the 1905 MAC address on all ports */
  bcm_multiport_set(0, I5_MULTICAST_MAC);
#endif

  ieee1905_glist_init(&i5_config.vlan_ifr_list);

  return 0;
}

void i5GlueSaveConfig()
{
#if defined(DMP_DEVICE2_IEEE1905BASELINE_1)
  t_I5_API_CONFIG_BASE cfg;
  t_I5_API_CONFIG_SET_NETWORK_TOPOLOGY cfgNT;

  i5TraceInfo("\n");

  cfg.isEnabled = i5_config.running;
  strncpy(cfg.deviceFriendlyName, i5_config.friendlyName, I5_DEVICE_FRIENDLY_NAME_LEN-1);
  if (I5_IS_REGISTRAR(i5_config.flags)) {
    cfg.isRegistrar = 1;
  } else {
    cfg.isRegistrar = 0;
  }
  cfg.apFreqBand24En = i5_config.freqBandEnable[i5MessageFreqBand_802_11_2_4Ghz];
  cfg.apFreqBand5En = i5_config.freqBandEnable[i5MessageFreqBand_802_11_5Ghz];
  i5CmsMdmSaveConfig(&cfg);

  cfgNT.isEnabled = i5_config.networkTopEnabled;
  i5CmsMdmSaveNetTopConfig(&cfgNT);
#endif
}

#ifdef MULTIAP
/* Remove the socket created for interface */
static void i5GlueRemoveInterfaceSocket(char *ifname)
{
  i5_socket_type *pif;

  pif = i5SocketFindDevSocketByName(ifname);
  if (pif) {
    if (pif->u.sll.notify) {
      pif->u.sll.notify(pif, IF_OPER_DOWN);
    }
    i5MessageCancel(pif);
    /* Free Ethernet statistics context before closing socket to prevent memory leak */
    if (pif->u.sll.pInterfaceCtx != NULL) {
      i5EthStatFreeCtx(pif->u.sll.pInterfaceCtx);
      pif->u.sll.pInterfaceCtx = NULL;
    }
    i5SocketClose(pif);
    pif = NULL;
    i5TraceInfo("ifname[%s] closing\n", ifname);
  } else {
    i5TraceInfo("ifname[%s] not found\n", ifname);
  }
}

#ifdef CMWIFI
/* i5CMWIFIBridgeOpAdd() CMWIFI bridge util function
 * On CM platform, a hotplug hook is used to manage MBSS and DWDS ifs for bridges
 * For VLAN based bridges, it is BCM SmartMesh which makes vlan related bridge operations
 * return: none
 */
static void i5CMWIFIBridgeOpAdd(char *ifr, char *prim_bridge, char *bridge, char *vlan)
{
  char cmd[512];

  if (prim_bridge) {
    snprintf(cmd, sizeof(cmd), "brctl delif %s %s", prim_bridge, vlan);
    system(cmd);
    i5Trace("%s\n", cmd);
  }

  snprintf(cmd, sizeof(cmd), "brctl addif %s %s", bridge, vlan);
  system(cmd);
  i5Trace("%s\n", cmd);

  snprintf(cmd, sizeof(cmd), "ip link set %s up", vlan);
  system(cmd);
  i5Trace("%s\n", cmd);

  /* add flowring */
  snprintf(cmd, sizeof(cmd), "echo 1 > /sys/class/net/%s/netdev_group", vlan);
  system(cmd);
  i5Trace("%s\n", cmd);

  snprintf(cmd, sizeof(cmd), "echo inf add %s > /proc/driver/flowmgr/cmd", vlan);
  system(cmd);
  i5Trace("%s\n", cmd);
}

/* i5CMWIFIBridgeOpDel() CMWIFI bridge util function
 * return: none
 */
static void i5CMWIFIBridgeOpDel(char *ifr, char *prim_bridge, char *bridge, char *vlan)
{
  char cmd[512];

  /* bridge related clean up */
  i5Trace("ifname=%s, prim_bridge=%s, bridge=%s vlan=%s\n",
    ifr, prim_bridge, bridge, vlan);

  /* CM platform remove flowring */
  snprintf(cmd, sizeof(cmd), "echo 0 > /sys/class/net/%s/netdev_group", vlan);
  system(cmd);
  i5Trace("%s\n", cmd);

  snprintf(cmd, sizeof(cmd), "echo inf del %s > /proc/driver/flowmgr/cmd", vlan);
  system(cmd);
  i5Trace("%s\n", cmd);
}
#endif /* CMWIFI */

/* Delete primary VLAN interface */
static void i5GlueDeletePrimaryVlan(char *br_name, char *ifname, char *vlan_ifname)
{
  char cmd[512];

  /* Delete primary VLAN ifr from primary bridge */
  eval("brctl", "delif", br_name, vlan_ifname);
  i5Trace("brctl delif %s %s\n", br_name, vlan_ifname);
  eval("ip", "link", "set", vlan_ifname, "down");
  i5Trace("ip link set %s down\n", vlan_ifname);

  /* Remove VLAN interface created */
  snprintf(cmd, sizeof(cmd), "ip link set dev %s down", vlan_ifname);
  system(cmd);
  i5Trace("%s\n", cmd);
  snprintf(cmd, sizeof(cmd), "ip link delete %s", vlan_ifname);
  system(cmd);
  i5Trace("%s\n", cmd);
#ifdef CMWIFI
  i5CMWIFIBridgeOpDel(ifname, br_name, br_name, vlan_ifname);
#endif /* CMWIFI */

  i5TraceInfo("ifname[%s] Deleted VLAN interface. Prim[%s]\n", ifname, vlan_ifname);
}
/* Delete secondary VLAN interface */
static void i5GlueDeleteSecondaryVlan(char *br_name, char *primary_br_name, char *ifname,
  char *vlan_ifname)
{
  char cmd[512];

  /* Remove seconbdary VLAN ifr from secondary bridge */
  eval("brctl", "delif", br_name, vlan_ifname);
  i5Trace("brctl delif %s %s\n", br_name, vlan_ifname);

  /* Remove VLAN interface created */
  snprintf(cmd, sizeof(cmd), "ip link set dev %s down", vlan_ifname);
  system(cmd);
  i5Trace("%s\n", cmd);
  snprintf(cmd, sizeof(cmd), "ip link delete %s", vlan_ifname);
  system(cmd);
  i5Trace("%s\n", cmd);
#ifdef CMWIFI
  i5CMWIFIBridgeOpDel(ifname, primary_br_name, br_name, vlan_ifname);
#endif /* CMWIFI */

  i5TraceInfo("ifname[%s] Deleted VLAN interface. Sec[%s]\n", ifname, vlan_ifname);
}

/* Delete the VLAN interface created and add the primary interface to the bridge again */
static void i5GlueDeleteVLANInterface(i5_vlan_ifr_node *ifr_node,
  bool close_socket, bool skip_primary)
{
  char *ifname;
  char vprim[I5_MAX_VLAN_IFNAME], vsec[I5_MAX_VLAN_IFNAME];
  i5_vlan_id_node *vlan_id_node, *next_p;
  i5_socket_type *pif;

  if (!ifr_node) {
    i5TraceDirPrint("ifr_node NULL\n");
    return;
  }

  /* If the VLAN interface is deleting, do not delete again. This is to prevent deletion twice
   * from signal handler
   */
  if (ifr_node->flags & I5_VLAN_IFR_FLAGS_DELETING) {
    i5TraceInfo("Deletion of VLAN interface %s already in progress. Skipping second request\n",
      ifr_node->ifname);
    return;
  }

  /* Update the flag to Deleting */
  ifr_node->flags |= I5_VLAN_IFR_FLAGS_DELETING;

  ifname = ifr_node->ifname;

  /* Get the primary bridge */
  if (strlen(ifr_node->br_name) <= 0) {
    i5TraceError("Primary Bridge Name Not Known\n");
    return;
  }
  snprintf(vprim, sizeof(vprim), "%s.%d", ifname, (ifr_node->prim_vlan_id + i5_config.vid_offset));

  /* For ethernet interface if the VLAN is created using IP command, then primary VLAN will not
   * be there.
   */
  if ((ifr_node->flags & I5_VLAN_IFR_FLAGS_PRIM_VLAN_CREATED) && !skip_primary) {
    i5GlueDeletePrimaryVlan(ifr_node->br_name, ifname, vprim);
  } else {
    i5Trace("Primary VLAN %s is %s for %s\n", vprim,
      skip_primary ? "skipped" : "not created", ifname);
  }

  i5Trace("Delete secondary VLANs Total Policy[%d]\n", ifr_node->vlan_id_list.count);

  /* For All secondary vlan id's remove the VLAN interfaces created */
  foreach_safe_iglist_item(vlan_id_node, i5_vlan_id_node, ifr_node->vlan_id_list, next_p) {

    next_p = ((i5_vlan_id_node *)dll_next_p((dll_t*)(vlan_id_node)));

    if (strlen(vlan_id_node->br_name) <= 0) {
      i5TraceError("Secondary Bridge Name Not Known\n");
      continue;
    }

    snprintf(vsec, sizeof(vsec), "%s.%d", ifname, (vlan_id_node->vlan_id + i5_config.vid_offset));

    i5GlueDeleteSecondaryVlan(vlan_id_node->br_name, ifr_node->br_name, ifname, vsec);

    ieee1905_glist_delete(&ifr_node->vlan_id_list, (dll_t*)vlan_id_node);
    /* Do not free if the signal handler is issued the exit */
    if (!I5_IS_SELF_FLAG_SIGNAL(i5_config.self_flags)) {
      free(vlan_id_node);
    }
  }

  /* Add back the main interface to primary bridge */
  if ((ifr_node->flags & I5_VLAN_IFR_FLAGS_PRIM_VLAN_CREATED) && !skip_primary) {
    eval("brctl", "addif", ifr_node->br_name, ifname);
    i5Trace("brctl addif %s %s\n", ifr_node->br_name, ifname);
    eval("ip", "link", "set", ifname, "up");
    i5Trace("ip link set %s up\n", ifname);

    /* We create socket for the primary VLAN interface, so just mark the socket that VLAN interface
     * is deleted and do not delete again when socket close is getting called from netlink events.
     * This is to prevent deleting VLAN interface if the netlink event is received very late(after
     * another new VLAN interface got created).
     */
    pif = i5SocketFindDevSocketByName(vprim);
    if (pif) {
      pif->flags |= I5_SOCKET_FLAG_VLAN_DELETED;
      if (close_socket) {
        i5_socket_type *psock = NULL;
        unsigned char netTechOui[I5_PHY_INTERFACE_NETTECHOUI_SIZE];
        unsigned short mediaType;
        /* Free Ethernet statistics context before closing socket to prevent memory leak */
        if (pif->u.sll.pInterfaceCtx != NULL) {
          i5EthStatFreeCtx(pif->u.sll.pInterfaceCtx);
          pif->u.sll.pInterfaceCtx = NULL;
        }
        i5SocketClose(pif);
        /* Get the mediatype info and netTechOui info */
        mediaType = i5GlueInterfaceGetMediaInfoFromName(ifname, NULL, NULL, netTechOui, NULL, NULL,
          NULL, 0, NULL, FALSE);
        /* create socket for primary interface */
        psock = i5InterfaceSocketSet(ifname, mediaType, netTechOui);
        if (psock == NULL) {
          i5TraceError("Unable to create sockets for %s\n", ifname);
          return;
        }
      }
    }
  }
}

/* Find Seconday VLANs on the vlan_ifr_list */
static i5_vlan_id_node *i5GlueFindSecondaryVlanIfr(i5_vlan_ifr_node *ifr_node,
  unsigned short vlan_id)
{
  i5_vlan_id_node *vlan_id_node;

  foreach_iglist_item(vlan_id_node, i5_vlan_id_node, ifr_node->vlan_id_list) {

    if (vlan_id_node->vlan_id == vlan_id) {
      i5Trace("ifname[%s] VLAN ID[%d] found in list\n", ifr_node->ifname, vlan_id);
      return vlan_id_node;
    }
  }

  return NULL;
}

/* Find Real VLAN ifname in the VLAN interface list */
void *i5GlueFindRealVlanIfr(char *ifname)
{
  i5_vlan_ifr_node *ifr_node;
  dll_t *item_p;

  for (item_p = dll_head_p(&i5_config.vlan_ifr_list.head);
    !dll_end(&i5_config.vlan_ifr_list.head, item_p);
    item_p = dll_next_p(item_p)) {

    ifr_node = (i5_vlan_ifr_node*)item_p;

    if (strcmp(ifr_node->ifname, ifname) == 0) {
      i5TraceInfo("ifname[%s] found in list\n", ifname);
      return (void*)ifr_node;
    }
  }

  return NULL;
}

/* Find VLAN ifname in the VLAN interface list which are already created */
void *i5GlueFindVlanIfr(char *vlan_ifname, char *real_ifname)
{
  i5_vlan_ifr_node *ifr_node;
  char tmp_vlan_ifname[I5_MAX_VLAN_IFNAME];

  foreach_iglist_item(ifr_node, i5_vlan_ifr_node, i5_config.vlan_ifr_list) {

    snprintf(tmp_vlan_ifname, sizeof(tmp_vlan_ifname), "%s.%d",
      ifr_node->ifname, (ifr_node->prim_vlan_id + i5_config.vid_offset));
    if (strcmp(tmp_vlan_ifname, vlan_ifname) == 0) {
      if (real_ifname) {
        I5STRNCPY(real_ifname, ifr_node->ifname, IFNAMSIZ);
      }
      i5Trace("ifname[%s] found in list\n", vlan_ifname);
      return (void*)ifr_node;
    }
  }

  return NULL;
}

/* Check if the VLAN interface created or not */
int i5GlueIsVLANIfrCreated(char *ifname)
{
  return i5GlueFindRealVlanIfr(ifname) ? 1 : 0;
}

/* Add Secondary VLAN interface to the list */
static i5_vlan_id_node *i5GlueAddSecondaryVlanIfr(char *ifname, unsigned short vlan_id, char *bridge)
{
  i5_vlan_id_node *vlan_id_node;
  i5_vlan_ifr_node *ifr_node;

  if ((ifr_node = i5GlueFindRealVlanIfr(ifname)) == NULL) {
    return NULL;
  }

  if ((vlan_id_node = i5GlueFindSecondaryVlanIfr(ifr_node, vlan_id)) != NULL) {
    return vlan_id_node;
  }

  vlan_id_node = (i5_vlan_id_node *)malloc(sizeof(*vlan_id_node));
  if (!vlan_id_node) {
    i5TraceDirPrint("Malloc Failed\n");
    return NULL;
  }

  bzero(vlan_id_node, sizeof(*vlan_id_node));
  vlan_id_node->vlan_id = vlan_id;
  I5STRNCPY(vlan_id_node->br_name, bridge, sizeof(vlan_id_node->br_name));
  ieee1905_glist_append(&ifr_node->vlan_id_list, (dll_t*)vlan_id_node);
  i5TraceInfo("ifname[%s] Secondary VLANID[%d] Added to list\n", ifname, vlan_id);

  return vlan_id_node;
}

/* Add VLAN interface to the list */
static i5_vlan_ifr_node *i5GlueAddVlanIfr(char *ifname, unsigned short prim_vlan_id,
  char *bridge, char *vlan_ifname, int timer_requied)
{
  i5_vlan_ifr_node *ifr_node;

  if ((ifr_node = i5GlueFindRealVlanIfr(ifname)) != NULL) {
    return ifr_node;
  }

  ifr_node = (i5_vlan_ifr_node *)malloc(sizeof(*ifr_node));
  if (!ifr_node) {
    i5TraceDirPrint("Malloc Failed\n");
    return NULL;
  }
  bzero(ifr_node, sizeof(*ifr_node));

  snprintf(ifr_node->ifname, sizeof(ifr_node->ifname), "%s", ifname);
  I5STRNCPY(ifr_node->br_name, bridge, sizeof(ifr_node->br_name));
  I5STRNCPY(ifr_node->vlan_ifname, vlan_ifname, sizeof(ifr_node->vlan_ifname));
  ifr_node->prim_vlan_id = prim_vlan_id;
  if (timer_requied) {
    ifr_node->ptmrAddPrimVlanIfr = i5TimerNew(I5_GLUE_PRIM_VLAN_IFR_ADD_TIMEOUT_MSEC,
      i5GluePrimVlanIfrAddTimeout, ifr_node);
    if (!ifr_node->ptmrAddPrimVlanIfr) {
      i5TraceError("Failed to create timer to add vlan ifname %s bridge %s\n", vlan_ifname, bridge);
    } else {
      i5TraceInfo("Created timer to add vlan ifname %s bridge %s \n", vlan_ifname, bridge);
    }
  }
  ieee1905_glist_init(&ifr_node->vlan_id_list);
  ieee1905_glist_append(&i5_config.vlan_ifr_list, (dll_t*)ifr_node);
  i5TraceInfo("ifname[%s] prim_vlan_id[%d] Added to list\n", ifname, prim_vlan_id);

  return ifr_node;
}

/* Delete VLAN interface from the list */
void i5GlueDeleteVlanIfr(char *ifname, bool close_socket, bool skip_primary)
{
  dll_t *item_p, *next_p;
  i5_vlan_ifr_node *ifr_node;

  /* Travese List */
  for (item_p = dll_head_p(&i5_config.vlan_ifr_list.head);
    !dll_end(&i5_config.vlan_ifr_list.head, item_p);
    item_p = next_p) {

    /* need to keep next item incase we remove node in between */
    next_p = dll_next_p(item_p);
    ifr_node = (i5_vlan_ifr_node*)item_p;

    if (ifname && (strcmp(ifr_node->ifname, ifname) != 0)) {
      continue;
    } else {
      i5GlueDeleteVLANInterface(ifr_node, close_socket, skip_primary);
      if (ifr_node->hwStpDisabled) {
        i5GlueEnableHWSTP(ifname);
      }
      if (!skip_primary) {
        /* Delete vlan interface add timer if any */
        i5GlueDelPrimVlanIfrAddTimer(ifr_node);
        /* Remove item itself from list */
        ieee1905_glist_delete(&i5_config.vlan_ifr_list, item_p);
        /* Do not free if the signal handler is issued the exit */
        if (!I5_IS_SELF_FLAG_SIGNAL(i5_config.self_flags)) {
          free(item_p);
        }
      }
      i5TraceInfo("ifname[%s] Deleted from list\n", ifname);
      if (ifname) {
        break;
      }
    }
  }
}

/* Delete all the VLANs created */
void i5GlueDeleteAllVlanInterfaces(bool skip_primary)
{
  i5_dm_device_type *pdevice;
  i5_dm_interface_type *pdmif;
  i5_dm_bss_type *pbss;

  /* Unset guest enabled flag, or else after deleting the VLAN interface, the socket creation
   * might again create the VLAN interfaces
   */
  i5_config.flags &= ~I5_CONFIG_FLAG_TS_ACTIVE;

  i5GlueDeleteVlanIfr(NULL, TRUE, skip_primary);

  /* Remove the fronthaul BSS rules if created */
  pdevice = i5DmGetSelfDevice();
  if (!pdevice) {
    return;
  }

  foreach_i5glist_item(pdmif, i5_dm_interface_type, pdevice->interface_list) {
    foreach_i5glist_item(pbss, i5_dm_bss_type, pdmif->bss_list) {
      if (pbss->flags & I5_BSS_FLAG_EBTABLE_RULE) {
        i5GlueRemoveTSBSSRules(pbss->ifname);
        pbss->flags &= ~I5_BSS_FLAG_EBTABLE_RULE;
      }
    }
  }
}

/* Delete all the old VLAN interfaces which may not have got deleted when wbd_slave is going down.
 * Delete all of them now before any init
 */
void i5GlueDeleteAllOldVlanIfr()
{
  DIR *dp;
  struct dirent *ep;
  char brif_path[MAX_PATH_NAME], tmpifname[I5_MAX_IFNAME], bridgeIfnameBuf[IFNAMSIZ], *brifname;
  char *dotLocation, prim_bridge[I5_MAX_IFNAME];
  int vlan_id;
  char *eth_filter;

  I5STRNCPY(prim_bridge, nvram_safe_get("lan_ifname"), sizeof(prim_bridge));
  if (strlen(prim_bridge) <= 0) {
    i5TraceError("Primary Bridge Name Not Known\n");
    return;
  }

  eth_filter = nvram_get(I5_GLUE_NVRAM_ETH_FILTER_IFNAMES);

  snprintf(brif_path, sizeof(brif_path), "/sys/class/net");
  dp = opendir (brif_path);
  if (!dp) {
    printf("Warning can't read interface list\n");
    return;
  }

  while ((ep = readdir(dp)) != NULL) {
    if (!i5GlueIsIfnameVLAN(ep->d_name, tmpifname, NULL)) {
      continue;
    }

    /* Same NVRAM as Ethernet 1905 socket filter: do not scrub user VLANs on these ports. */
    if (eth_filter && eth_filter[0] &&
        (find_in_list(eth_filter, ep->d_name) || find_in_list(eth_filter, tmpifname))) {
      i5TraceInfo("Skip old VLAN cleanup for %s (parent %s); eth_filter=[%s]\n",
        ep->d_name, tmpifname, eth_filter);
      continue;
    }

    /* Get the real ifname that is primary ifname by removing the VLAN ID from the ifname that is
     * all characters after the last dot
     */
    dotLocation = strrchr(ep->d_name, '.');
    if (dotLocation == NULL) {
      i5TraceError("Ifname[%s] No string after dot\n", ep->d_name);
      continue;
    }

    vlan_id = (atoi(dotLocation+1) - i5_config.vid_offset);
    brifname = i5BrUtilGetBridgeName(ep->d_name, bridgeIfnameBuf);
    i5TraceError("VLAN ifname %s brname %s vlan_id %d\n", ep->d_name, brifname, vlan_id);

    if (vlan_id == i5_config.policyConfig.prim_vlan_id) {
      i5GlueDeletePrimaryVlan(brifname, tmpifname, ep->d_name);
    } else {
      i5GlueDeleteSecondaryVlan(brifname, prim_bridge, tmpifname, ep->d_name);
    }

    /* Add back the main interface to primary bridge */
    eval("brctl", "addif", prim_bridge, tmpifname);
    i5Trace("brctl addif %s %s\n", prim_bridge, tmpifname);

    eval("ip", "link", "set", tmpifname, "up");
    i5Trace("ip link set %s up\n", tmpifname);
  }
  closedir (dp);
}

/* Create traffic separation rule for BSS. Basically to drop vlan tagged packets from stations */
void i5GlueCreateTSBSSRules(char *ifr)
{
  char cmd[512];

  if (I5_IS_USE_NFTABLES(i5_config.flags)) {
    snprintf(cmd, sizeof(cmd),
      "nft add rule %s %s iifname %s ether type {vlan, 0x88a8} %s %s drop comment %s",
      I5_NFT_TABLE, I5_NFT_CHAIN, ifr, (i5TraceGet(i5TraceGlue) ? "counter" : ""),
      (i5TraceGet(i5TraceGlue) ? "meta nftrace set 1" : ""), ifr);
  } else {
    int  use_concurrent;

    use_concurrent = i5GlueIsEbtConcurrent();
    snprintf(cmd, sizeof(cmd), "ebtables %s -t broute -A BROUTING -i %s -p 0x8100 -j DROP;",
       use_concurrent ? "--concurrent" : "", ifr);
  }
  i5Trace("%s\n", cmd);
  system(cmd);
}

/* Remove traffic separation rule from BSS */
void i5GlueRemoveTSBSSRules(char *ifr)
{
  if (I5_IS_USE_NFTABLES(i5_config.flags)) {
    i5GlueRemoveNFTablesRulesByComment(I5_NFT_TABLE, I5_NFT_CHAIN, ifr);
  } else {
    char cmd[512];
    int  use_concurrent;

    use_concurrent = i5GlueIsEbtConcurrent();
    snprintf(cmd, sizeof(cmd), "ebtables %s -t broute -D BROUTING -i %s -p 0x8100 -j DROP;",
        use_concurrent ? "--concurrent" : "", ifr);
    i5Trace("%s\n", cmd);
    system(cmd);
  }
}

/* Standard 802.1p PCP-to-Linux-priority (UP) map: PCP N -> skb->priority N*2.
 * Applied as the kernel ingress-qos-map on every VLAN interface so that HW
 * flow-accelerators on RPT devices honour the QoS class set by the root AP.
 * Overridden per VLAN ID via NVRAM "map_ingress_qos_<vlanid>".
 */
#define I5_INGRESS_QOS_MAP_NUM_PRIO 8

/* Maximum length of an ingress-qos-map string.
 * Valid UP (skb->priority) values are 0-TC_PRIO_MAX (15), so worst case is
 * "0:15 1:15 2:15 3:15 4:15 5:15 6:15 7:15" = 39 chars + NUL.
 * Sized generously at 128 to safely accommodate any future expansion and
 * to prevent silent truncation if an out-of-range NVRAM value is supplied.
 */
#define I5_MAX_INGRESS_QOS_MAP_LEN 128

/* Linux TC priority range: 0-15 (TC_PRIO_MAX).  UP values above this are
 * meaningless to the kernel and indicate a misconfigured NVRAM entry.
 */
#define I5_INGRESS_QOS_MAX_UP 15

/* Default per-PCP UP values: index is PCP (0-7), value is Linux skb->priority.
 */
static const unsigned int i5_ingress_qos_map_default[I5_INGRESS_QOS_MAP_NUM_PRIO] =
#ifdef CMWIFI
  /* PCP N maps to UP = N */
  {0, 1, 2, 3, 4, 5, 6, 7};
#else
  /* PCP N maps to UP = N*2 (max 14) */
  {0, 2, 4, 6, 8, 10, 12, 14};
#endif /* CMWIFI */

/*
 * Build the ingress-qos-map argument string for "ip link add/set ... type vlan".
 * Reads NVRAM "map_ingress_qos_<vlanid>" which must contain exactly 8
 * space-separated UP (Linux priority) values, one per PCP 0..7,
 * e.g. "0 2 4 6 8 10 12 14".
 * Falls back to i5_ingress_qos_map_default[] if the NVRAM variable is not set
 * or cannot be parsed.
 *
 * buf receives the ready-to-use "K:V ..." string, e.g.
 * "0:0 1:2 2:4 3:6 4:8 5:10 6:12 7:14".
 *
 * NOTE: The kernel stores ingress_priority_map[8] zero-initialised.  Any PCP
 * value NOT listed in the map will produce skb->priority = 0 (AC_BE), so
 * a partial map is NOT supported.  The NVRAM value (or the default) must
 * always cover all 8 PCP values (0-7).
 */
static void i5GlueBuildIngressQosMap(unsigned short vlan_id, char *buf, size_t buf_len)
{
  char nvname[32];
  const char *nvval;
  unsigned int up[I5_INGRESS_QOS_MAP_NUM_PRIO];
  int n;

  snprintf(nvname, sizeof(nvname), "%s_%u", I5_WLCFG_NVRAM_MAP_INGRESS_QOS, (unsigned int)vlan_id);
  nvval = nvram_get(nvname);

  if (nvval && nvval[0] != '\0') {
    n = sscanf(nvval, "%u %u %u %u %u %u %u %u",
      &up[0], &up[1], &up[2], &up[3], &up[4], &up[5], &up[6], &up[7]);
    if (n == I5_INGRESS_QOS_MAP_NUM_PRIO) {
      int i, valid = 1;
      for (i = 0; i < I5_INGRESS_QOS_MAP_NUM_PRIO; i++) {
        if (up[i] > I5_INGRESS_QOS_MAX_UP) {
          i5TraceError("NVRAM %s: PCP %d UP value %u exceeds max %d, using default\n",
            nvname, i, up[i], I5_INGRESS_QOS_MAX_UP);
          valid = 0;
          break;
        }
      }
      if (valid) {
        snprintf(buf, buf_len, "0:%u 1:%u 2:%u 3:%u 4:%u 5:%u 6:%u 7:%u",
          up[0], up[1], up[2], up[3], up[4], up[5], up[6], up[7]);
        i5TraceInfo("VLAN %u ingress-qos-map (nvram %s): %s\n", vlan_id, nvname, buf);
        return;
      }
    } else {
      i5TraceError("NVRAM %s needs 8 space-separated values, got %d: \"%s\"\n",
        nvname, n, nvval);
    }
  }

  /* Default: standard 802.1p PCP -> UP*2 mapping */
  snprintf(buf, buf_len, "0:%u 1:%u 2:%u 3:%u 4:%u 5:%u 6:%u 7:%u",
    i5_ingress_qos_map_default[0], i5_ingress_qos_map_default[1],
    i5_ingress_qos_map_default[2], i5_ingress_qos_map_default[3],
    i5_ingress_qos_map_default[4], i5_ingress_qos_map_default[5],
    i5_ingress_qos_map_default[6], i5_ingress_qos_map_default[7]);
  i5TraceInfo("VLAN %u ingress-qos-map (default): %s\n", vlan_id, buf);
}

/* Create Primary VLAN interface for an interface */
static bool i5CreatePrimaryVLAN(char *ifr, unsigned short vlanid, char *bridge, int wireless)
{
  char vprim[I5_MAX_VLAN_IFNAME], strvlanid[I5_MAX_VLANID_LEN], strether_type[I5_MAX_STR_ETHERTYPE_LEN];
  char cmd[512], str_eapol_ether[I5_MAX_STR_ETHERTYPE_LEN];
  char str_brcm_ether[I5_MAX_STR_ETHERTYPE_LEN];
  char ingress_qos_map[I5_MAX_INGRESS_QOS_MAP_LEN];
  unsigned char isVirtualCreated = 0;
  char bridgeIfnameBuf[I5_MAX_IFNAME], *brName = NULL;
  int count = 0;
  /* In R2, primary is untagged for ethernet and its tagged for wireless */
  int noTag = wireless ? 0 : 1;
  i5_dm_interface_type *pdmif;
  i5_vlan_ifr_node *ifr_node;

  snprintf(vprim, sizeof(vprim), "%s.%d", ifr, (vlanid + i5_config.vid_offset));
  snprintf(strvlanid, sizeof(strvlanid), "%d", vlanid);
  snprintf(strether_type, sizeof(strether_type), "%d", i5_config.vlan_ether_type);
  snprintf(str_eapol_ether, sizeof(str_eapol_ether), "%d", ETHER_TYPE_802_1X);
  snprintf(str_brcm_ether, sizeof(str_brcm_ether), "%d", ETHER_TYPE_BRCM);
  i5TraceInfo("For ifname[%s] vlanid[%d] bridge[%s] virtual[%s] noTag[%d] strether_type[%s]\n",
    ifr, vlanid, bridge, vprim, noTag, strether_type);

  /* Do not try to create VLAN on AUX links, because the interfaces will not be there on the bridge.
   * This is to prevent the while loop to check whether the interface is added to the bridge or not.
   * So, find the interface based on ifname and check whether it is main link or not.
   * Check for pdmif, because at this stage interface structure may not have got created also.
   * If it is not created, then it will move further and exit bcoz interface will not be there in
   * bridge.
   */
  pdmif = i5DmFindInterfaceFromIfname(i5DmGetSelfDevice(), ifr, strlen(ifr));
  if (pdmif && I5_IS_IFR_MLO_ENAB(pdmif->flags) && !I5_IFR_IS_MAIN_LINK(pdmif) &&
    !ETHER_ISNULLADDR(pdmif->bssid) && !ETHER_ISNULLADDR(pdmif->bsta_peer_mld)) {
    i5TraceInfo("Interface %s is not main link. Skip vlan creation. flags[0x%x] link id %d\n",
      ifr, pdmif->flags, pdmif->link_id);
    return 0;
  }

  /* Sometimes it is observed that vlan creation starts before interface gets added to the bridge.
   * So before creating vlan interfaces, Check for every 500 msecs for 10 times to make sure that
   * the interface is added to the bridge.
   */
  while (count++ <= 10) {
    brName = i5BrUtilGetBridgeName(ifr, bridgeIfnameBuf);
    if (brName != NULL) {
      break;
    }
    usleep(5000 * 100);
  }

  if (!brName) {
    i5TraceDirPrint("Interface %s is not added to any bridge. Skip vlan creation\n", ifr);
    return 0;
  } else {
    i5TraceInfo("Interface %s is part of bridge %s\n", ifr, brName);
  }

  /* We are not creating any virtual VLAN for primary in case we have to
   * send and recieve data without TAG. The primary itself will be used for that.
   */
  if (!noTag || I5_IS_TS_ENABLE_ETH_VTAG(i5_config.flags)) {
#ifdef CMWIFI
     unsigned short mediaType;
     mediaType = i5GlueInterfaceGetMediaInfoFromName(ifr, NULL, NULL, NULL, NULL, NULL, NULL, 0,
      NULL, FALSE);
     if (!i5DmIsInterfaceEthernet(mediaType))
#endif
     {
        eval("brctl", "delif", bridge, ifr);
        i5Trace("brctl delif %s %s\n", bridge, ifr);
     }

     i5GlueBuildIngressQosMap(vlanid, ingress_qos_map, sizeof(ingress_qos_map));
     snprintf(cmd, sizeof(cmd), "ip link add link %s name %s type vlan id %d ingress-qos-map %s",
       ifr, vprim, vlanid, ingress_qos_map);
     system(cmd);
     i5Trace("%s\n", cmd);
     isVirtualCreated = 1;
  }

  /* Do brige and interface operation if the virtual VLAN interface is created */
  if (isVirtualCreated) {
    usleep(1000);
#ifndef CMWIFI
    eval("brctl", "addif", bridge, vprim);
    i5Trace("brctl addif %s %s\n", bridge, vprim);

    eval("ip", "link", "set", vprim, "up");
    i5Trace("ip link set %s up\n", vprim);
#else
    i5CMWIFIBridgeOpAdd(ifr, NULL, bridge, vprim);
#endif /* CMWIFI */
  }

  ifr_node = i5GlueAddVlanIfr(ifr, vlanid, bridge, vprim, (isVirtualCreated && wireless));
  if (ifr_node && isVirtualCreated) {
    ifr_node->flags |= I5_VLAN_IFR_FLAGS_PRIM_VLAN_CREATED;
  }

  return 1;
}

/* Create Secondary VLAN interface for an interface */
static void i5CreateSecondaryVLAN(char *ifr, unsigned short vlanid, char *bridge, char *prim_bridge)
{
  char vprim[I5_MAX_IFNAME], strvlanid[I5_MAX_VLANID_LEN], strether_type[I5_MAX_VLANID_LEN];
  char cmd[512];
  char ingress_qos_map[I5_MAX_INGRESS_QOS_MAP_LEN];

  snprintf(strvlanid, sizeof(strvlanid), "%d", vlanid);
  snprintf(vprim, sizeof(vprim), "%s.%d", ifr, (vlanid + i5_config.vid_offset));
  snprintf(strether_type, sizeof(strether_type), "%d", i5_config.vlan_ether_type);
  i5TraceInfo("For ifname[%s] vlanid[%s] bridge[%s] virtual[%s] primary bridge[%s]\n",
    ifr, strvlanid, bridge, vprim, prim_bridge);

  if (bridge[0] == '\0') {
    i5TraceError("No target bridge is specified\n");
    return;
  }

  i5GlueBuildIngressQosMap(vlanid, ingress_qos_map, sizeof(ingress_qos_map));
  snprintf(cmd, sizeof(cmd), "ip link add link %s name %s type vlan id %d ingress-qos-map %s",
    ifr, vprim, vlanid, ingress_qos_map);
  system(cmd);
  i5Trace("%s\n", cmd);

  /* TODO: Sometimes WDS interface created for secondary interface gets struck in primary bridge.
   * As a temporary measure added a sleep. We are going to remove this once it is fixed.
   */
  usleep(1000);
#ifndef CMWIFI
   /* Do brige and interface operation */
  eval("brctl", "delif", prim_bridge, vprim);
  i5Trace("brctl delif %s %s\n", prim_bridge, vprim);

  eval("brctl", "addif", bridge, vprim);
  i5Trace("brctl addif %s %s\n", bridge, vprim);

  eval("ip", "link", "set", vprim, "up");
  i5Trace("ip link set %s up\n", vprim);
#else
  i5CMWIFIBridgeOpAdd(ifr, prim_bridge, bridge, vprim);
#endif /* CMWIFI */

  i5GlueAddSecondaryVlanIfr(ifr, vlanid, bridge);

  return;
}

/* Check whether a directory exists or not. 1 if given path is directory and exists else 0 */
int i5GlueIsDirectoryExists(const char *path)
{
  struct stat stats;

  if (stat(path, &stats) != 0) {
    i5TraceInfo("Cannot access path %s\n", path);
    return 0;
  }

  if (S_ISDIR(stats.st_mode)) {
    return 1;
  }

  return 0;
}

/* For an interface create VLAN interfaces */
void i5GlueCreateVLAN(char *ifname, int isWireless, bool skip_primary)
{
  unsigned char profile = 0;
  char prim_bridge[I5_MAX_IFNAME], nvname[125];
  char *hwstp = NULL;
  dll_t *item_p;
  ieee1905_ts_policy_t *ts_policy;
  int idx = 0;
#ifdef CMWIFI
  unsigned short mediaType;
  mediaType = i5GlueInterfaceGetMediaInfoFromName(ifname, NULL, NULL, NULL, NULL, NULL, NULL, 0,
    NULL, FALSE);
  if (I5_MEDIA_TYPE_MOCA_V11 == mediaType) {
    /* OpenBFC Gen, moca0 is added to primary bridge br0, skip */
    i5Trace("i5GlueCreateVLAN ifname[%s] is MOCA, skip ..\n", ifname);
    return;
  }
#endif /* CMWIFI */

  BCM_REFERENCE(profile);

  /* Do not create VLAN interface if it is already created. If it is already created, do not try to
   * create it again. As this is just a check in the list which gets created while creating VLAN
   * and gets deleted when we get down event. So, Just to double confirm also check
   * whether directory with VLAN ifname exists or not.
   */
  if (!skip_primary && i5GlueIsVLANIfrCreated(ifname)) {
    /* For ethernet we should not TAG it. So, in case of IP command we don't create primary VLAN
     * interface unless config is set. So, check for directory only if primart VLAN is created
     */
    if (isWireless || I5_IS_TS_ENABLE_ETH_VTAG(i5_config.flags)) {
      char path[MAX_PATH_NAME];

      snprintf(path, sizeof(path), "/sys/class/net/%s.%d", ifname,
        (i5_config.policyConfig.prim_vlan_id + i5_config.vid_offset));
      if (i5GlueIsDirectoryExists(path)) {
        i5TraceInfo("Already VLAN interface is created for %s\n", ifname);
        return;
      }
    } else {
      i5TraceInfo("Already VLAN interface is created for %s\n", ifname);
      return;
    }
  }

  /* If the backhaul STA joined to the current AP is of profile1(i.e. R1) or the backhaul STA
   * is connected to R1's backhaul BSS, then do not create VLANs.
   */
  if (isWireless) {
    if (i5_config.cbs.get_bh_sta_profile) {
       profile = i5_config.cbs.get_bh_sta_profile(ifname);
       if (profile < ieee1905_map_profile1) {
        i5Trace("Device Joined to ifname[%s] with profile[%d]. Do not create VLANs\n",
          ifname, profile);
        return;
      }
    }
  }

  /* Get the primary bridge */
  I5STRNCPY(prim_bridge, nvram_safe_get("lan_ifname"), sizeof(prim_bridge));
  if (strlen(prim_bridge) <= 0) {
    i5TraceError("Primary Bridge Name Not Known\n");
    return;
  }

  /* Disable HW STP for ehternet interface */
  if (!isWireless) {
    hwstp = nvram_get("map_disable_hwstp");
    if (!hwstp || strtoul(hwstp, NULL, 0)) {
      /* If map_disable_hwstp is set to 0 then dont disable HW STP */
      i5GlueDisableHWSTP(ifname);
    }
  }

  if (!skip_primary) {
    /* Create primary VLAN interface */
    if(!i5CreatePrimaryVLAN(ifname, i5_config.policyConfig.prim_vlan_id, prim_bridge, isWireless)) {
      return;
    }
  }
  idx++; /* Primary bridge index done */

  /* For All secondary vlan id's */
  for (item_p = dll_head_p(&i5_config.policyConfig.ts_policy_list.head);
    !dll_end(&i5_config.policyConfig.ts_policy_list.head, item_p);
    item_p = dll_next_p(item_p)) {
    ts_policy = (ieee1905_ts_policy_t *)item_p;

    if (ts_policy->vlan_id == i5_config.policyConfig.prim_vlan_id) {
      continue;
    }

    /* Get the Secondary bridge */
    snprintf(nvname, sizeof(nvname), "lan%d_ifname", idx);
    idx++;
    /* Create secondary vlan interface for guest network */
    i5CreateSecondaryVLAN(ifname, ts_policy->vlan_id, nvram_safe_get(nvname), prim_bridge);
  }

  return;
}

/* Checks whether VLANs can be created or not */
int i5GlueIsCreateVLANS()
{
  if (!I5_IS_TS_SUPPORTED(i5_config.flags)) {
    i5TraceInfo("Traffic Separation is not supported. Flags[%x]\n", i5_config.flags);
    return 0;
  }

  if (!I5_IS_TS_ACTIVE(i5_config.flags)) {
    i5TraceInfo("Traffic Separation policy is not present. Flags[%x]\n", i5_config.flags);
    return 0;
  }

#ifdef MULTIAP_PLUGFEST
  /* For plugfest do not create VLANs for controller. As it always uses ethernet */
  if (I5_IS_MULTIAP_CONTROLLER(i5_config.flags)) {
    return 0;
  }
#endif /* MULTIAP_PLUGFEST */

  /* Create VLANs only from one process(i.e from agent) if both controller and agent is running
   * on same device
   */
  if ((I5_IS_MULTIAP_CONTROLLER(i5_config.device_mode) &&
      I5_IS_MULTIAP_AGENT(i5_config.device_mode))) {
      if (I5_IS_MULTIAP_CONTROLLER(i5_config.flags)) {
        return 0;
      }
  }

  i5TraceInfo("Allowed to Create VLANS. Flags[%x]\n", i5_config.flags);
  return 1;
}

/* Checks whether the ifname is Virtual VLAN interface or not. If yes, then it stores the
 * real_ifname argument with the primary ifname from which the VLAN interface is created
 */
int i5GlueIsIfnameVLAN(const char *ifname, char *real_ifname, int *isSecondary)
{
  char dev_type[50], tmpifname[I5_MAX_IFNAME];
  char *dotLocation;
  int vlan_id, tmpiSSecondary = 0, searchLanIfnames = 1;
  ieee1905_ts_policy_t *ts_policy;
  char *ifnames_list = NULL;
  int ret = 0;

  I5STRNCPY(tmpifname, ifname, sizeof(tmpifname));

  /* If the ifname is WDS, then it will not be there in lan_ifnames. So do not search there */
  if (i5GlueIsIfnameWDS(ifname)) {
    searchLanIfnames = 0;
  }

  /* Virtual VLAN interfaces gives device type as "Broadcom VLAN Interface" */
  if (i5WlCfgGetDevType(tmpifname, dev_type, sizeof(dev_type)) < 0) {
    i5TraceError("Ifname[%s] Get Dev Type Failed\n", ifname);
    goto end;
  }

  /* Device types are different when the VLAN is created */
  if (!strstr(dev_type, I5_GLUE_IPTABLE_VLAN_IFR_DEV_TYPE)) {
	  i5TraceInfo("Ifname[%s] DevType[%s] is non VLAN\n", ifname, dev_type);
	  goto end;
  }

  if (searchLanIfnames) {
    ifnames_list = ieee1905_get_all_lanifnames_list();
    /* If the ifname is not in ifnames list, it can be a VLAN interface. So use VLAN's
     * real_ifname to check in the lan_ifnames
     */
    if (find_in_list(ifnames_list, ifname)) {
      goto end;
    }
  }

  /* Get the real ifname that is primary ifname by removing the VLAN ID from the ifname that is
   * all characters after the last dot
   */
  dotLocation = strrchr(tmpifname, '.');
  if (dotLocation == NULL) {
    i5TraceError("Ifname[%s] DevType[%s] No string after dot\n", ifname, dev_type);
    goto end;
  }

  if (isSecondary) {
    vlan_id = (atoi(dotLocation+1) - i5_config.vid_offset);
    i5TraceInfo("Ifname[%s] VLANID[%d] PrimaryVLANID[%d]\n", ifname, vlan_id,
      i5_config.policyConfig.prim_vlan_id);
    /* if the VLAN ID is not primary VLAN ID, then find the VLAN ID from policy */
    if (vlan_id != i5_config.policyConfig.prim_vlan_id) {
      ts_policy = i5DmTSPolicyFindVlanId(&i5_config.policyConfig.ts_policy_list, vlan_id);
      if (ts_policy && (vlan_id != i5_config.policyConfig.prim_vlan_id) &&
        (vlan_id == ts_policy->vlan_id)) {
        i5Trace("vlan_id[%d] is secondary\n", vlan_id);
        tmpiSSecondary = 1;
      }
    }
  }
  /* Remove all characters from dot location to get real_ifname */
  dotLocation[0] = '\0';

  /* If the real_ifname which is primary is in lan_ifnames, then the ifname is Virtual VLAN */
  if (searchLanIfnames && !find_in_list(ifnames_list, tmpifname)) {
    i5TraceInfo("Ifname[%s] DevType[%s] RealIfname[%s] not found in  all lan ifnames[%s]\n",
      ifname, dev_type, tmpifname, ifnames_list);
    goto end;
  }

  if (real_ifname) {
    I5STRNCPY(real_ifname, tmpifname, IFNAMSIZ);
  }
  if (isSecondary) {
    *isSecondary = tmpiSSecondary;
  }

  i5TraceInfo("Ifname[%s] DevType[%s] is VLAN RealIfname[%s] iSSecondary[%d] "
    "searchLanIfnames[%d]\n", ifname, dev_type, tmpifname, tmpiSSecondary, searchLanIfnames);
  ret = 1;

end:
  return ret;
}

/* Remove the socket created for primary interface if the virtual VLAN interface is created. */
void i5GlueRemovePrimarySocketOnVirtualSocketCreate(const char *ifname)
{
  char real_ifname[I5_MAX_IFNAME];

  /* If the ifname is virtual VLAN ifname, then delete the socket created for real ifname */
  if (i5GlueIsIfnameVLAN(ifname, real_ifname, NULL)) {
    i5TraceInfo("Remove socket for Primary[%s] of Virtual[%s]\n", real_ifname, ifname);
    i5GlueRemoveInterfaceSocket(real_ifname);
  }
}

/* Print the traffic separation policy */
void i5GluePrintTSPolicy()
{
  ieee1905_ts_policy_t *iter_policy;
  ieee1905_ssid_list_type *iter_ssid;

  i5TraceDirPrint("Primary VLAN ID[%d] Default PCP[%d]\n", i5_config.policyConfig.prim_vlan_id,
    i5_config.policyConfig.default_pcp);

  /* For All VLANID's */
  foreach_iglist_item(iter_policy, ieee1905_ts_policy_t, i5_config.policyConfig.ts_policy_list) {

    i5TraceDirPrint("For VLANID[%d]\n", iter_policy->vlan_id);

    /* For all the SSID's in the VLAN ID */
    foreach_iglist_item(iter_ssid, ieee1905_ssid_list_type, iter_policy->ssid_list) {

      i5TraceDirPrint("SSID[%s] Len[%d]\n", iter_ssid->ssid.SSID, iter_ssid->ssid.SSID_len);
    }
  }
}
#endif /* MULTIAP */

void i5GlueLoadConfig(unsigned int supServiceFlag, int isRegistrar)
{
  i5_dm_device_type *pdevice = i5DmGetSelfDevice();
#if defined(DMP_DEVICE2_IEEE1905BASELINE_1)
  t_I5_API_CONFIG_BASE cfg;
  t_I5_API_CONFIG_SET_NETWORK_TOPOLOGY cfgNT;
#endif
  char *str;
  int num = 0;
  unsigned int max_agent_count = 0;
  unsigned int max_agent_cap = MAP_MAX_AGENT_COUNT;

  i5TraceInfo("\n");

#if defined(DMP_DEVICE2_IEEE1905BASELINE_1)
  i5CmsMdmLoadConfig(&cfg);
  i5_config.running = cfg.isEnabled;
  /* cfg.deviceFriendlyName is NULL terminated */
  strncpy(i5_config.friendlyName, cfg.deviceFriendlyName, I5_DEVICE_FRIENDLY_NAME_LEN-1);
  if (cfg.isRegistrar) {
    i5_config.flags |= I5_CONFIG_FLAG_REGISTRAR;
  }
  i5_config.freqBandEnable[i5MessageFreqBand_802_11_2_4Ghz] = cfg.apFreqBand24En;
  i5_config.freqBandEnable[i5MessageFreqBand_802_11_5Ghz] = cfg.apFreqBand5En;

  i5CmsMdmLoadNetTopConfig(&cfgNT);
  i5_config.networkTopEnabled = cfgNT.isEnabled;
#else
  i5_config.running = 1;
  snprintf(i5_config.friendlyName, sizeof(i5_config.friendlyName), "%02X%02X%02X%02X%02X%02X",
           i5_config.i5_mac_address[0], i5_config.i5_mac_address[1], i5_config.i5_mac_address[2],
           i5_config.i5_mac_address[3], i5_config.i5_mac_address[4], i5_config.i5_mac_address[5]);
  if (isRegistrar) {
    i5_config.flags |= I5_CONFIG_FLAG_REGISTRAR;
  }

#ifdef MULTIAP
  /* Supported Service Flag */
  if (I5_IS_MULTIAP_CONTROLLER(supServiceFlag)) {
    i5_config.flags |= I5_CONFIG_FLAG_CONTROLLER;
    i5GlueRead6GBandLockConfig();
  }
  if (I5_IS_MULTIAP_AGENT(supServiceFlag)) {
    i5_config.flags |= I5_CONFIG_FLAG_AGENT;
  }
  ieee1905_glist_init(&(i5_config.policyConfig.no_steer_sta_list));
  ieee1905_glist_init(&i5_config.policyConfig.no_btm_steer_sta_list);
  ieee1905_glist_init(&i5_config.policyConfig.steercfg_bss_list);
  ieee1905_glist_init(&i5_config.policyConfig.metricrpt_config.ifr_list);

  /* In controller this will have all the details filled. In Agent it will have only SSID,
   * fronthaul and backhaul details
   */
  ieee1905_glist_init(&i5_config.client_bssinfo_list);
  ieee1905_glist_init(&i5_config.dpp_config_resp_str_list);
  ieee1905_glist_init(&i5_config.dpp_config_objs_list);
  ieee1905_glist_init(&i5_config.rsn_params_obj_list);
  i5_config.discovery_timeout = strtoul(nvram_safe_get("map_discovery_timeout"), NULL, 0);
  i5_config.m1_max_timeout = (unsigned char)strtoul(nvram_safe_get("map_m1_max_timeout"), NULL, 0);
  i5_config.device_mode = (unsigned char)strtoul(nvram_safe_get("multiap_mode"), NULL, 0);
  i5_config.vid_offset = (unsigned short)strtoul(nvram_safe_get("map_vid_offset"), NULL, 0);
  i5_config.n_wsc_m1_timeout_thld = (unsigned int)strtoul(nvram_safe_get("map_wsc_m1_timeout_thld"), NULL, 0);
  str = nvram_safe_get("map_process_nl_event_timeout");
  if (str[0] == '\0') {
    i5_config.process_netlink_event_timeout = I5_PROCESS_NETLINK_EVENT_TMEOUT_MS;
  } else {
    i5_config.process_netlink_event_timeout = (unsigned char)strtoul(str, NULL, 0);
  }
  if (!i5_config.vid_offset) {
    i5_config.vid_offset = I5_VLAN_IFNAME_OFFSET;
  }
  if (strtoul(nvram_safe_get(I5_WLCFG_NVRAM_MAP_ONBOARDED), NULL, 0)) {
    i5_config.flags |= I5_CONFIG_FLAG_MAP_ONBOARDED;
  }
  if (strtoul(nvram_safe_get(I5_WLCFG_NVRAM_MAP_CERT), NULL, 0)) {
    i5_config.flags |= I5_CONFIG_FLAG_MAP_CERT;
  }
  if (strtoul(nvram_safe_get(I5_WLCFG_NVRAM_MAP_TS_ADD_FH_RULE), NULL, 0)) {
    i5_config.flags |= I5_CONFIG_FLAG_TS_ADD_FH_RULE;
  }
  if (strtoul(nvram_safe_get(I5_WLCFG_NVRAM_MAP_TS_ENABLE_ETH_VTAG), NULL, 0)) {
    i5_config.flags |= I5_CONFIG_FLAG_TS_ENABLE_ETH_VTAG;
  }
  i5_config.nv_flags = strtoul(nvram_safe_get(I5_WLCFG_NVRAM_MAP_CONFIG_FLAGS), NULL, 0);
  i5_config.selfLinkMetricTimeout = (unsigned char)
    (strtoul(nvram_safe_get("map_tm_link_metric"), NULL, 0));
#endif /* MULTIAP */

  /* Get NVRAM : Topology query retry */
  str = nvram_safe_get("map_topo_query_retry");
  if (str) {
    num = sscanf(str, "%d %d", &i5_config.topologyQueryTimeoutMsec,
      &i5_config.topologyQueryRetries);
  }
  if (!str || num != 2) {
    i5_config.topologyQueryTimeoutMsec = I5_MESSAGE_TOPOLOGY_QUERY_TIMEOUT_MSEC;
    i5_config.topologyQueryRetries = I5_MESSAGE_TOPOLOGY_QUERY_RETRY_COUNT;
  }
  i5Trace("map_topo_query_retry(%d %d)\n", i5_config.topologyQueryTimeoutMsec,
    i5_config.topologyQueryRetries);

  /* Get NVRAM : Multi-AP control messaging reliability retry */
  str = nvram_safe_get("map_msg_retry");
  if (str) {
    num = sscanf(str, "%d %d", &i5_config.msgRtryTimeoutMsec, &i5_config.msgRtryCnt);
  }
  if (!str || num != 2) {
    i5_config.msgRtryTimeoutMsec = I5_MESSAGE_RELIABILITY_RETRY_TIMEOUT_MSEC;
    i5_config.msgRtryCnt = I5_MESSAGE_RELIABILITY_RETRY_COUNT;
  }
  i5Trace("map_msg_retry(%d %d)\n", i5_config.msgRtryTimeoutMsec, i5_config.msgRtryCnt);

  if (!i5_config.selfLinkMetricTimeout) {
    i5_config.selfLinkMetricTimeout = I5_DM_LINK_METRICS_GET_INTERVAL_SEC;
  }

  i5_config.freqBandEnable[i5MessageFreqBand_802_11_2_4Ghz] = 1;
  i5_config.freqBandEnable[i5MessageFreqBand_802_11_5Ghz] = 1;
  i5_config.networkTopEnabled = 0;
#endif
  if ( pdevice )
  {
     /* cfg.deviceFriendlyName is NULL terminated */
     strncpy(pdevice->friendlyName, i5_config.friendlyName, I5_DEVICE_FRIENDLY_NAME_LEN);
  }

  /* Get NVRAM : MAP AGENT COUNT */
  str = nvram_safe_get("map_max_agent_count");
  max_agent_count = (unsigned int) strtoul(str, NULL, 0);
  if (!isRegistrar && I5_IS_MAP_CERT(i5_config.flags)) {
    max_agent_cap = MAP_CERT_MAX_AGENT_COUNT;
  }
  if (str[0] != '\0' && max_agent_count > 0) {
    i5_config.map_max_agent_count = (max_agent_count < max_agent_cap) ?
      max_agent_count : max_agent_cap;
  } else {
    i5_config.map_max_agent_count = MAP_MAX_AGENT_COUNT;
  }
  i5Trace("max agent count(%u)\n", i5_config.map_max_agent_count);

  str = nvram_safe_get("map_stp_bridge_prio");
  i5_config.map_stp_bridge_prio = (unsigned int)strtoul(str, NULL, 0);
  if (str[0] == '\0' || i5_config.map_stp_bridge_prio > MAP_MAX_STP_BRIDGE_PRIO) {
    i5_config.map_stp_bridge_prio = MAP_DEF_STP_BRIDGE_PRIO;
  }
  i5Trace("map_stp_bridge_prio(0x%04x)\n", i5_config.map_stp_bridge_prio);

  /* This is to support forward compatibility with the old testbeds. Some of the newly added
   * fields in the spec are failing with the old testbeds. Here defining a certification level.
   * Whenever the certification test is running, the sigma will set the certitification level
   * NVRAM to the version they are testing. If any field is not working with the old version,
   * then that field will be under a condition that the field will execute only if the NVRAM's
   * version is greater than or equal to the field's version
   */
  if (I5_IS_MAP_CERT(i5_config.flags)) {
    i5_config.map_cert_level = (unsigned char)strtoul(nvram_safe_get(I5_WLCFG_NVRAM_MAP_CERT_LEVEL),
      NULL, 0);
    i5Trace("map cert level %u\n", i5_config.map_cert_level);
  }

  /* to export timeout config for searching controller. Some customer would like to reach controller
   * as soon as backhaul is available, default set to 500 ms
   */
  str = nvram_safe_get(I5_WLCFG_NVRAM_MAP_AGENT_SEARCH_CTL_TIMEOUT);
  if (str[0] == '\0') {
    i5_config.searchControllerTimeoutMsec = I5_MESSAGE_AP_SEARCH_START_INTERVAL_MSEC;
  }
  else {
    i5_config.searchControllerTimeoutMsec = (unsigned int)strtoul(str, NULL, 0);
    if (i5_config.searchControllerTimeoutMsec < I5_MESSAGE_AP_SEARCH_START_INTERVAL_MSEC_MIN) {
      i5Trace("searchControllerTimeoutMsec %d is too aggressive, set to minmum %u\n",
        i5_config.searchControllerTimeoutMsec, I5_MESSAGE_AP_SEARCH_START_INTERVAL_MSEC_MIN);
      i5_config.searchControllerTimeoutMsec = I5_MESSAGE_AP_SEARCH_START_INTERVAL_MSEC_MIN;
    }
  }
}

int i5GlueAssignFriendlyName(unsigned char *deviceId, char *pFriendlyName, int maxLen)
{
  if ( (NULL == deviceId) || (NULL == pFriendlyName) ) {
    i5TraceError("Invalid input\n");
    return -1;
  }

#if defined(BRCM_CMS_BUILD)
  if ( i5DmDeviceIsSelf(deviceId) )
  {
     i5CmsUtilGetFriendlyName(deviceId, pFriendlyName, maxLen);
     return 0;
  }
#endif
  snprintf(pFriendlyName, I5_DEVICE_FRIENDLY_NAME_LEN, "%02X%02X%02X%02X%02X%02X", deviceId[0], deviceId[1], deviceId[2], deviceId[3], deviceId[4], deviceId[5]);
  return 0;
}

void i5GlueMainDeinit()
{
#if defined(MULTIAP)
  i5DmConfigListFree(&i5_config.policyConfig);
  i5DmBSSInfoListCleanup(&i5_config.client_bssinfo_list);
  i5DmGlistCleanup(&i5_config.err_code_list);
  i5DmDPPConfigRespListFree();
  i5DmDppConfigObjsListFree();
  ieee1905_cleanup_rsn_params_obj_list();
#endif	/* MULTIAP */
}

#if defined(MULTIAP) && defined(CONFIG_HOSTAPD)
int i5GlueWpsPbc(char *fhIfname, char *bhIfname)
{
   return wl_wlif_wps_pbc_hdlr(fhIfname, bhIfname);
}

int i5GlueIsHapdEnabled()
{
   return nvram_match("hapd_enable", "1");
}
#endif	/* MULTIAP && CONFIG_HOSTAPD */

static unsigned int i5GlueGetHWSTPDisablePortMap()
{
  char cmd[512];
  FILE *fp = NULL;
  unsigned int portmap = 0;

  /* Pipe from ethswctl to fetch the portmap */
  fp = popen("ethswctl -c hwstp", "r");
  if (!fp) {
    i5TraceError("Failed to execute ethswctl -c hwstp Error: %s\n", strerror(errno));
    goto end;
  }

  /* Format of the output of ethswctl -c hwstp is as below
   * ===================================
   * HW STP disabled port map: <portmap>
   * Success.
   * ===================================
  */

  /* Read the first line of the output only and last word is portmap */
  if (fgets(cmd, sizeof(cmd), fp) != NULL) {
    sscanf(cmd, "HW STP disabled port map: %x", &portmap);
  }

  pclose(fp);

end:
  return portmap;
}

static void i5GlueDisableHWSTP(char *ifname)
{
  char cmd[512];
  i5_vlan_ifr_node *ifr_node;
  unsigned int portmap;

  i5Trace("Disabling HW STP for %s\n", ifname);

  portmap = i5GlueGetHWSTPDisablePortMap();
  /* Disable HW STP state for the interface */
  snprintf(cmd, sizeof(cmd), "ethswctl -c hwstp -i %s -o disable", ifname);
  system(cmd);

  /* Enable Softswitch for the interface */
  snprintf(cmd, sizeof(cmd), "ethswctl -c softswitch -i %s -o enable", ifname);
  system(cmd);

  if ((portmap != i5GlueGetHWSTPDisablePortMap()) &&
    ((ifr_node = i5GlueFindRealVlanIfr(ifname)) != NULL)) {
    ifr_node->hwStpDisabled = TRUE;
  }
}

static void i5GlueEnableHWSTP(char *ifname)
{
  char cmd[512];

  i5TraceInfo("Enabling HW STP for %s\n", ifname);

  /* Enable HW STP state for the interface */
  snprintf(cmd, sizeof(cmd), "ethswctl -c hwstp -i %s -o enable", ifname);
  system(cmd);

  /* Disable Softswitch for the interface */
  snprintf(cmd, sizeof(cmd), "ethswctl -c softswitch -i %s -o disable", ifname);
  system(cmd);
}

/* Check whether ebtables supports concurrent opt */
int i5GlueIsEbtConcurrent()
{
  static int support = -1;

  if (support >= 0) {
    return support;
  } else {
    int ret = system("ebtables -L --concurrent");

    if (ret == 0) {
      support = 1;
    } else {
      support = 0;
    }
  }

  i5TraceInfo("ebtables %s --concurrent opt\n", support ? "support" : "not support");

  return support;
}

/* Timer callback function for adding primary vlan interface */
static void i5GluePrimVlanIfrAddTimeout(void *arg)
{
  i5_vlan_ifr_node *ifr_node = (i5_vlan_ifr_node *)arg;

  if (!i5GlueIsOperStateUP(ifr_node->vlan_ifname)) {
    i5TraceInfo("Vlan Interface %s is not yet up so skip adding it\n", ifr_node->vlan_ifname);
    return;
  }

  if (i5SocketFindDevSocketByName(ifr_node->vlan_ifname) != NULL) {
    i5TraceInfo("Socket for vlan interface %s is already present so skip adding it again\n",
      ifr_node->vlan_ifname);
    goto del_timer_and_exit;
  }

  i5TraceInfo("Could not find socket entry for the vlan interface %s primary ifname[%s] bridge[%s] "
    "hence creating it.\n", ifr_node->vlan_ifname, ifr_node->ifname, ifr_node->br_name);

  i5InterfaceAdd(ifr_node->vlan_ifname, I5_MATCH_MEDIA_TYPE_ANY, FALSE);

del_timer_and_exit:
  i5GlueDelPrimVlanIfrAddTimer(ifr_node);
}

/* Delete the timer created for adding the primary vlan interface */
static void i5GlueDelPrimVlanIfrAddTimer(i5_vlan_ifr_node *ifr_node)
{
  if (ifr_node->ptmrAddPrimVlanIfr) {
    i5TraceInfo("Deleted interface add timer for vlan interface %s \n", ifr_node->vlan_ifname);
    i5TimerFree(ifr_node->ptmrAddPrimVlanIfr);
    ifr_node->ptmrAddPrimVlanIfr = NULL;
  }
}

/* Removes the timer created to add the primary vlan interface */
int i5GlueRemovePrimVlanIfrAddTimer(char *vlan_ifname)
{
  i5_vlan_ifr_node *ifr_node = NULL;

  foreach_iglist_item(ifr_node, i5_vlan_ifr_node, i5_config.vlan_ifr_list) {
    if (!strcmp(ifr_node->vlan_ifname, vlan_ifname)) {
      i5GlueDelPrimVlanIfrAddTimer(ifr_node);
      return 0;
    }
  }

  i5TraceInfo("Could not find timer entry for %s\n", vlan_ifname);

  return -1;
}

/* Check whether NFTABLES exists or not */
int i5GlueIsNFTablesExists()
{
  /* It will find the "nft" executable file in the system */
  if (system("which nft") != 0) {
    i5Trace("nft does not exists.\n");
    return 0;
  }
  return 1;
}

/* delete rule by comment
 * Ex : "nft 'insert rule bridge br_nat Prerouting ether daddr 01:80:c2:00:00:13 ether type 0x893a
 * counter meta broute set 1 accept comment ieee1905mac'
 * remove_nft_rules_by_comment("bridge br_nat", "Prerouting", "ieee1905mac");
*/
void i5GlueRemoveNFTablesRulesByComment(const char *family_tableName, const char *chainName,
  const char *comment)
{
  FILE *fp;
  char cmd[512], line_buff[512] = { 0 };
  char *ch_ptr;
  int handle;

  /* ex: nft -a list chain bridge br_nat Prerouting */
  snprintf(cmd, sizeof(cmd), " nft -a list chain %s %s 2>/dev/null", family_tableName, chainName);

  fp = popen(cmd, "r");
  if (!fp) {
    i5TraceError("Failed to execute command %s\n", cmd);
    return;
  }

  /* Go through each nft rules */
  while (fgets(line_buff, sizeof(line_buff), fp) != NULL) {

    /* check if the rule has required comment */
    if (!strstr(line_buff, comment)) {
      continue;
    }

    ch_ptr = strstr(line_buff, "#");
    if (!ch_ptr) {
      continue;
    }
    sscanf(ch_ptr, "# handle %d", &handle);

    /* nft delete rule by handle
     * ex: nft delete rule bridge br_nat Prerouting handle 13
     */
    snprintf(cmd, sizeof(cmd), "nft 'delete rule %s %s handle %d' 2>/dev/null",
      family_tableName, chainName, handle);
    system(cmd);
    i5Trace("%s\n", cmd);
  }
  pclose(fp);
}

/* Insert NF Tables rules to route the IEEEE1905 packets to the interface instead of bridging */
void i5GlueInsertNFTablesRules(unsigned char *mac, char *comment)
{
  char cmd[256];

  /* First remove the rule if it exists */
  i5GlueRemoveNFTablesRulesByComment(I5_NFT_TABLE, I5_NFT_CHAIN, comment);

  snprintf(cmd, sizeof(cmd), "nft insert rule %s %s ether daddr " I5_MAC_DELIM_FMT " ether "
    "type 0x%x %s meta broute set 1 %s accept comment %s",
    I5_NFT_TABLE, I5_NFT_CHAIN, I5_MAC_PRM(mac), I5_PROTO,
    (i5TraceGet(i5TraceGlue) ? "counter" : ""),
    (i5TraceGet(i5TraceGlue) ? "meta nftrace set 1" : ""), comment);
  i5Trace("%s\n", cmd);
  system(cmd);
}

/* Read 6G band lock configuration and store boundary values in config structure */
static int i5GlueRead6GBandLockConfig(void)
{
  char *nvval;
  int enable = 0;
  int low_boundary = 0;
  int high_boundary = 0;
  int parsed_count = 0;

  /* Read the 6g_band_lock_cfg NVRAM value */
  nvval = nvram_safe_get("map_6g_band_lock_cfg");
  if (nvval == NULL || nvval[0] == '\0') {
    i5TraceInfo("6g_band_lock_cfg not configured, using default values\n");
    return 0;
  }

  /* Parse the configuration string: "enable low_boundary high_boundary" */
  parsed_count = sscanf(nvval, "%d %d %d", &enable, &low_boundary, &high_boundary);

  /* Validate that we got all three values */
  if (parsed_count != 3) {
    i5TraceError("Invalid 6g_band_lock_cfg format. Expected: 'enable low_boundary high_boundary',"
      "got %d values\n", parsed_count);
    return -1;
  }

  /* Store the boundary values in the config structure */
  if (enable) {
    i5_config.chan_6gl_boundry = (uint8)low_boundary;
    i5_config.chan_6gh_boundry = (uint8)high_boundary;
    i5TraceInfo("6G band lock enabled: low_boundary=%d, high_boundary=%d\n",
      low_boundary, high_boundary);
  } else {
    i5TraceInfo("6G band lock disabled\n");
  }

  return 0;
}
