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

#ifndef __BCM_ETHSW_PRIVATE_H__
#define __BCM_ETHSW_PRIVATE_H__

/*!\file ethsw_private.h
 * \brief Header file for private/local functions of ethsw HAL.  Code outside
 *  of this HAL should not call these functions.
 *
 */
#include "ccsp_hal_ethsw.h"  // from RDK
#include "genutil_rbtree.h"

// Linux IFNAMZS is 16, but we use a bigger buffer to be safe.
#define ETHSW_IFNAME_LEN  64

#define ETHSW_MAX_IF_NUM CCSP_HAL_ETHSW_PortMax

#define isPortIdValid(port) ((port >= CCSP_HAL_ETHSW_EthPort1) && (port <= CCSP_HAL_ETHSW_EthPort8))


// States for the ethWan callback state machine.
// To be more precise, this should be the "notification" link state.
// We only update the link state if we successfully notified the app of
// any state change.
typedef enum {
   ETHWAN_STATE_UNKNOWN = 0,
   ETHWAN_STATE_LINK_DOWN = 1,
   ETHWAN_STATE_LINK_UP = 55,
} EthLinkState;

extern EthLinkState ethWanLinkState;
extern EthLinkState ethLinkState[ETHSW_MAX_IF_NUM];


// Functions we need to call if eth wan link goes up or down.
extern appCallBack ethWanCallbacks;
extern ethsw_ethLinkEventCallback linkEventCallback;

// Stuff needed to spport associated device callbacks.
#define ASSOCIATED_DEVICE_CHECK_INTERVAL   20
#define ASSOCIATED_DEVICE_KEY_LEN          64
extern CcspHalExtSw_ethAssociatedDevice_callback associatedEthCbFunc;
extern rbtree_t rbtAssocDevices;

typedef struct
{
   rbnode_t rbnode;  // This must be the first field in the struct.
   char key[ASSOCIATED_DEVICE_KEY_LEN];  // a string of portId:macaddr
   eth_device_t eth_dev_info;  // the real data, send to callback func
} AssocEthDevNode;

// Ethsw thread
void *ethsw_thread_main(void *context);

/** Get currently configured WAN interface name from the kernel. */
extern int _get_wan_port(char *ifName, unsigned int len);
extern CCSP_HAL_ETHSW_PORT ethsw_hal_name_to_port_id(char *name);

#endif /* __BCM_ETHSW_PRIVATE_H__ */
