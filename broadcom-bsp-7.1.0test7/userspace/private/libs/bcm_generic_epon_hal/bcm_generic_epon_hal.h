/***********************************************************************
 *
 *
<:copyright-BRCM:2020:proprietary:epon

   Copyright (c) 2020 Broadcom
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

#ifndef __BCM_GENERIC_EPON_HAL_H__
#define __BCM_GENERIC_EPON_HAL_H__


#ifndef BOOL
#define BOOL  unsigned char
#endif

#ifndef TRUE
#define TRUE     1
#endif

#ifndef FALSE
#define FALSE    0
#endif

#ifndef RETURN_OK
#define RETURN_OK   0
#endif

#ifndef RETURN_ERR
#define RETURN_ERR   -1
#endif

#ifndef RETURN_NO_MORE
#define RETURN_NO_MORE 1
#endif

#ifndef HAL_IFNAME_LEN
#define HAL_IFNAME_LEN          32
#endif

#ifndef HAL_IPV4_ADDR_STR_LEN
#define HAL_IPV4_ADDR_STR_LEN   16
#endif

#ifndef HAL_IPV6_ADDR_STR_LEN
#define HAL_IPV6_ADDR_STR_LEN   46
#endif

#ifndef HAL_IPVX_ADDR_STR_LEN
#define HAL_IPVX_ADDR_STR_LEN   50
#endif

#ifndef HAL_IF_FULLPATH_LEN
#define HAL_IF_FULLPATH_LEN     256
#endif

#ifndef EPON_LINK_MAX_ADD_DATA_LEN
#define EPON_LINK_MAX_ADD_DATA_LEN     128
#endif

/** Interface status and info used in publishInterfaceStatusFp.
 */
typedef struct
{
   char intfName[HAL_IFNAME_LEN];  /**< interface name */
   BOOL isLayer3;    /**< is this a layer 3 interface. */
   BOOL isLayer2;    /**< is this a layer 2 interface. */
   BOOL isIpv4Up;    /**< 1 for UP, 0 for down. */
   BOOL isIpv6Up;    /**< 1 for UP, 0 for down. */
   BOOL isLinkUp;    /**< for layer 2 interface: 1 for UP, 0 for down. */
   char ipv4Addr[HAL_IPV4_ADDR_STR_LEN]; /**< CIDR notation, e.g. 192.168.100.201 */
   char ipv4Netmask[HAL_IPV4_ADDR_STR_LEN]; /**< CIDR notation, e.g. 255.255.255.0 */
   char ipv4Gateway[HAL_IPV4_ADDR_STR_LEN]; /**< CIDR notation, e.g. 192.168.100.1 */
   char ipv6GlobalAddr[HAL_IPV6_ADDR_STR_LEN]; /**< DCIDR notation, e.g. 2002::5/64 */
   char ipv6NextHop[HAL_IPV6_ADDR_STR_LEN];  /**< next-hop or default route in IPv6 */
   char dnsServers[HAL_IPVX_ADDR_STR_LEN*4]; /**< Up to 4 DNS servers received on this connection separated by commas. Servers could have come from ipv4 or v6 connection. */
   char fullpath[HAL_IF_FULLPATH_LEN]; /**< TR181 fullpath of this interface. */
   char additionalData[EPON_LINK_MAX_ADD_DATA_LEN]; /**< Additional data, must be in string format, must include null terminator. */
} BcmEponHalInterfaceStatus;

/** EPON HAL config struct, to be passed into bcm_epon_hal_init.
 *  For now, this contains only callback functions, but we could add other
 *  config params later.
 *
 * startApp defines whether or not to start the application from HAL.
 *
 * publishInterfaceStatus allows the EPON HAL to notify the upper layer agent
 * of changes to interface status. pub=1 means publish the interface data.
 * pub=0 means unpublish the data (used when interface is deleted, note the
 * the interface deletion case does not exist in EPON). This callback is
 * optional as the upper layer agent may choose to poll the interface status
 * from Linux.
 *
 * publishKeyValue allows the EPON HAL to publish various key value pairs to
 * the upper layer agent. It can be used for alarm/event notifications.
 * This callback is optional. (pub=0 means unpublish)
 *
 * subscribeKey allows the EPON HAL to subscribe to changes to any key/value
 * pair from the upper layer agent. This callback is optional, so if this
 * function pointer is NULL, all subscribe requests will fail. sub=1 means
 * subscribe, sub=0 means unsubscribe.
 * Optional: on successful subscribe, and value is non-null, the current value
 * will be returned.  On entry, valueLen indicates number of bytes pointed
 * to by value, on return, the actual number of bytes copied (including
 * null termination) is returned.
 */
typedef struct {
   int startApp;
   int (*publishInterfaceStatusFp)(int pub, const BcmEponHalInterfaceStatus *status);
   int (*publishKeyValueFp)(int pub, const char *key, const char *value);
   int (*subscribeKeyFp)(int sub, const char *key, char *value, int *valueLen);
   int (*configMessageFp)(void *msg);
   unsigned int serverEid;  // EID of the upper layer agent (epon_md or json_hal_server), must be filled in by caller
   void *serverMsgHandle;   // Created and returned by gpon_hal_init.
} BcmEponHalConfig;


/* Function: bcm_epon_hal_init */
/**
* @description Initialize the EPON HAL. It can be used to initialize the
*  underlying software.
*
*  @param config (IN/OUT) Config info, including callbacks, for EPON HAL.
*           On successful return serverMsgHandle will point to a valid
*           CMS msgHandle, which the upper layer agent may use.
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected.
*
* @execution Synchronous.
* @sideeffect None.
*
*/
int bcm_epon_hal_init(BcmEponHalConfig *config);


/* Function: bcm_epon_hal_deinit */
/**
* @description Deinitialize the EPON HAL and cleanup resources.
*  This function will stop the HAL thread and release all resources.
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected.
*
* @execution Synchronous.
* @sideeffect Stops the HAL thread and cleans up resources.
*
*/
int bcm_epon_hal_deinit(void);


#endif /* __BCM_GENERIC_EPON_HAL_H__ */
