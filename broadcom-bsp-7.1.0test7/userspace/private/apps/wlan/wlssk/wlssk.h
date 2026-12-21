/***********************************************************************
 *
 *  Copyright (c) 2018  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:standard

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

#ifndef __WLSSK_H__
#define __WLSSK_H__

#include <stdlib.h>
#include "bcmconfig.h"
#include "wlsyscall.h"
#include "wldpd.h"

#ifndef CONFIG_BRCM_OPENWRT
#ifndef RDK_BUILD
#define DFT_LAN_BRNAME  "br0"
#else
#define DFT_LAN_BRNAME  "brlan0"
#endif
#else
#define DFT_LAN_BRNAME  "br-lan"
#endif /* CONFIG_BRCM_OPENWRT */

#define DFT_SDN_BRNAME  "brsdn"

#define WLSSK_DELAY_TIMEOUT 3000  // MS
#define WLSSK_CHECK_TIMEOUT 20    // Seconds
#define SOCK_RCV_BUF_LEN (4096)

#define RESTART_MASK_1  0X1
#define RESTART_MASK_2  0X2
#define RESTART_MASK_3  0X4
#define RESTART_ALL     0XF

#define STA_DISCONNECTED (0)
#define STA_CONNECTED (1)
#define UPDATE_STA_ALL (2)
#define UPDATE_STA_REMOVE_ALL (3)

#define bcmSystem(cmd)		({ int __ret = system(cmd); __ret; })

#define BUF_SIZE_8     8
#define BUF_SIZE_32    32
#define BUF_SIZE_256   256
#define MAX_BUF_SIZE   1024
#define CMD_BUF_SIZE   MAX_BUF_SIZE
#define NVNAME_SIZE    64           //keep consistent with nvc.h
#define IFNAME_LENGTH  16
#define MAX_BR_NUM     16

struct nvrams {
    char *name;
    char *value;
    int  flag;
};

#define NVRAM_FLAG_NORMAL      0
#define NVRAM_FLAG_PER_RADIO   1
#define NVRAM_FLAG_PER_SSID    2

/**
 *
 *
 */
void wlssk_init(void);

extern void *tmrHandle;

void wlssk_cleanup(void);

#ifdef CONFIG_BDK_OPENWRT
/**
 * OWA sync state and functions.
 * owa_sync_done: 1 when OWA UCI->MDM sync is complete
 * owa_sync_ignore_restart: 1 to ignore restart requests from OWA sync
 *                          (set in owa_sync_init, cleared after wlssk_init drains queue)
 * owa_sync_init(): Non-blocking, called from wlssk_init()
 */
extern int owa_sync_done;
extern int owa_sync_ignore_restart;
void owa_sync_init(void);
#endif /* CONFIG_BDK_OPENWRT */

void wlssk_restart(unsigned long targets);

void wlssk_hotplug_handler(char *ifname, char *action);
#endif /* __WLSSK_H__ */
