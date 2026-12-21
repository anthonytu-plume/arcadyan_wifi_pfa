/***********************************************************************
 *
 *  Copyright (c) 2019  Broadcom Ltd
 *  All Rights Reserved
 *
 * <:label-BRCM:2019:DUAL/GPL:standard
 *
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 *
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
:>
 *
************************************************************************/

#ifndef __SYSUTIL_NET_H__
#define __SYSUTIL_NET_H__

/*!\file sysutil_net.h
 * \brief Header file for various utility functions dealing with networking.
 *
 */

#include <stdint.h>


/** System networking constants, similar to what is defined in cms.h.  But
  * These constants have nothing to do with CMS or BDK or Broadcom.  They
  * might be defined in some linux header file somewhere, but it is convenient
  * to have them here.
  */

#ifndef MAC_ADDR_LEN
// Mac addr len when it is in an array of 6 bytes.
#define MAC_ADDR_LEN    6
#endif

// Mac addr len when it is in string form separated by : eg: 12:34:56:78:9A:BC
// including the null termination character.
#define SYSUTIL_MAC_ADDR_STR_LEN     18

// Linux IFNAMSIZ is usually 16, but CMS has traditionally used 32.  So keep
// using the longer length, which should be ok.
#define SYSUTL_IFNAME_LEN  32

// IP address length to hold IPv6 in CIDR notation (match INET6_ADDRSTRLEN)
#define SYSUTL_IPV6_ADDR_LEN   46

// IP address length to hold IPv6 prefix plus null termination (from TR181)
#define SYSUTL_IPV6_PREFIX_LEN   50

// IP address buffer to hold IPv4 in CIDR notation (e.g. 192.168.100.201) plus
// null terminating character.
#define SYSUTL_IPV4_ADDR_LEN   16

// This buffer can hold any IP address related string, so use the longest one.
#define SYSUTL_IPVX_ADDR_LEN   SYSUTL_IPV6_PREFIX_LEN

// Invalid ifindex
// On success, if_nametoindex() returns the index number of the network interface;
// on error, 0 is returned
#define INVALID_IFINDEX 0

// Invalid vlan id
#define INVALID_VLANID 4096

/** Open a netlink socket.
 *
 * @param protocol (IN) NETLINK_ROUTE, NETLINK_FIREWALL, NETLINK_ARPD, etc.
 * @param pid (IN) the pid or thread id of the caller.
 * @param groups (IN) the groups to listen to.
 *
 * @return fd on success, -1 on error.
 */
int sysUtl_openNetlinkSocket(int protocol, unsigned int pid, unsigned int groups);


/** Get the kernel interface index for the given interface name.
 *
 * @param ifname (IN) interface name.
 *
 * @return the kernel interface index, or -1 on error.
 */
int sysUtl_getIfindexByIfname(const char *ifname);


/** Get interface name by kernel interface index.
 *
 * @param index (IN) Kernel interface index.
 * @param intfName (OUT) buffer to hold result.  Should be at least
 *        IFNAMESZ (16) bytes but does not hurt to make it bigger.
 *
 * @return 0 on success, -1 on failure.
 */
int sysUtl_getIfnameByIndex(int index, char *intfName);


/** Return 1 if the given interface has Link up.
 */
int sysUtl_isInterfaceLinkUp(const char *ifname);


/** Return 1 if the given interface has been configured up.  Note this does
  * not mean the interface has link up.
 */
int sysUtl_isInterfaceConfigedUp(const char *ifname);


/** Get interface statistics.
 *
 * @return 0 on success, non-zero on error.
 */
 /* IntfStats_s was originally defined in private/include/ethswctl_api.h, moved here and add SysUtl prefix */
struct SysUtl_IntfStats_s {
    unsigned long long byteRx, packetRx, packetErrRx, packetDropRx, packetFifoRx, packetFrameRx, packetCompRx,
        packetMultiRx, byteTx, packetTx, packetErrTx, packetDropTx, packetFifoTx, packetCollTx, packetCarrTx,
        packetCompTx, packetMultiTx, byteMultiRx, byteMultiTx, packetUniRx, packetUniTx, packetBcastRx,
        packetBcastTx, packetUnknownerrRx;
};

int sysUtl_getIntfStats(const char *devName, struct SysUtl_IntfStats_s *s);


/** Return TRUE if the given interface name is under the specified bridge.
 *
 * @param brName   (IN) bridge interface name, e.g. br0
 * @param intfName (IN) interface name, e.g. eth2.0
 *
 * @return 1 if TRUE, 0 if false or error.
 */
int sysUtl_isInterfaceUnderBridge(const char *brName, const char *intfName);


/** Return TRUE if the given interface name exists.
 *
 * @param ifname   (IN) given interface name
 *
 * @return 1 if the interface exists, 0 if it does not exist.
 */
int sysUtl_interfaceExists(const char *ifname);


/** Return 1 if interface is a USB network device.
 * Note that the USB device must be plugged in for this function to return 1.
 */
int sysUtl_isInterfaceUsbNet(const char *ifName);


/** Return ifindex of the parent device of the given interface.
 *
 * @param ifname   (IN) given interface name
 *
 * @return ifindex.
 */
int sysUtl_getLowerDeviceIfindex(const char *ifname);


/** Return TRUE if the given interface has upper device.
 *
 * @param ifname   (IN) given interface name
 *
 * @return 1 if upper device exists, 0 if it does not exist.
 */
int sysUtl_upperDeviceExists(const char *ifname);

/** Return vlanid of the the given interface.
 *
 * @param ifname   (IN) given interface name
 *
 * @return vlanid.
 */
int sysUtl_getVlanId(const char *ifname);


/** Get interface type using Netlink.
 *
 * @param ifName   (IN) Interface name
 * @param kind     (OUT) Output buffer for interface kind (e.g., "macvlan", "vlan", "vfrwd")
 * @param kind_len (IN) Size of kind buffer
 *
 * @return 0 on success, negative errno on failure:
 *         -EINVAL: invalid parameters
 *         -ENODEV: interface not found
 *         -ENODATA: not a virtual interface or no LINKINFO
 */
int sysUtl_getInterfaceKind(const char *ifName, char *kind, size_t kind_len);


/** Get MAC address of interface.
 *
 * @param ifName  (IN) Interface name
 * @param macAddr (OUT) Buffer to store MAC address (must be at least 6 bytes)
 *
 * @return 0 on success, -1 on failure
 *
 * Example:
 *   uint8_t mac[6];
 *   if (sysUtl_getInterfaceMacAddr("eth0", mac) == 0) {
 *       printf("MAC: %02x:%02x:%02x:%02x:%02x:%02x\n",
 *              mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
 *   }
 */
int sysUtl_getInterfaceMacAddr(const char *ifName, uint8_t *macAddr);


/** Set MAC address on interface.
 *
 * @param ifName  (IN) Interface name
 * @param macAddr (IN) MAC address (6 bytes)
 *
 * @return 0 on success, -1 on failure
 *
 * Note: Interface must be down before changing MAC address.
 *
 * Example:
 *   uint8_t mac[6] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55};
 *   sysUtl_setInterfaceMacAddr("eth0", mac);
 */
int sysUtl_setInterfaceMacAddr(const char *ifName, const uint8_t *macAddr);


/** Set or clear interface flags (up/down, multicast, promisc, etc.).
 *
 * This function modifies network interface flags using ioctl. It first reads
 * the current flags, then applies the requested changes atomically.
 *
 * Common flags (from <net/if.h>):
 *   IFF_UP          - Interface is up
 *   IFF_BROADCAST   - Broadcast address valid
 *   IFF_DEBUG       - Turn on debugging
 *   IFF_LOOPBACK    - Is a loopback net
 *   IFF_POINTOPOINT - Interface is point-to-point link
 *   IFF_RUNNING     - Resources allocated
 *   IFF_NOARP       - No address resolution protocol
 *   IFF_PROMISC     - Receive all packets
 *   IFF_NOTRAILERS  - Avoid use of trailers
 *   IFF_ALLMULTI    - Receive all multicast packets
 *   IFF_MULTICAST   - Supports multicast
 *
 * @param ifName   (IN) Interface name (e.g., "eth0", "eth0.100")
 * @param setFlags (IN) Flags to set (bitwise OR of IFF_* flags)
 * @param clrFlags (IN) Flags to clear (bitwise OR of IFF_* flags)
 *
 * @return 0 on success, negative errno on failure:
 *         -EINVAL: invalid parameters
 *         -ENODEV: interface not found
 *         -EPERM:  operation not permitted (need root/CAP_NET_ADMIN)
 *
 * Examples:
 *   // Bring interface up
 *   sysUtl_setInterfaceFlags("eth0", IFF_UP, 0);
 *
 *   // Bring interface down
 *   sysUtl_setInterfaceFlags("eth0", 0, IFF_UP);
 *
 *   // Enable multicast
 *   sysUtl_setInterfaceFlags("eth0", IFF_MULTICAST, 0);
 *
 *   // Disable allmulticast
 *   sysUtl_setInterfaceFlags("eth0", 0, IFF_ALLMULTI);
 *
 *   // Bring up and enable promiscuous mode
 *   sysUtl_setInterfaceFlags("eth0", IFF_UP | IFF_PROMISC, 0);
 *
 *   // Bring up but disable multicast
 *   sysUtl_setInterfaceFlags("eth0", IFF_UP, IFF_MULTICAST);
 *
 * Note: This function requires appropriate privileges (root or CAP_NET_ADMIN).
 */
int sysUtl_setInterfaceFlags(const char *ifName, unsigned int setFlags, unsigned int clrFlags);

#endif /* __SYSUTIL_NET_H__ */
