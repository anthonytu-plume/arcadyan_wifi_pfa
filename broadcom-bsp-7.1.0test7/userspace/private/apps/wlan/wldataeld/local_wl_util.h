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

/*
 * Local Wifi Util
 */

#ifndef __LOCAL_WIFI_UTIL__
#define __LOCAL_WIFI_UTIL__


#include <wlioctl.h>

#include <stdbool.h>
#include <unistd.h>
#include <time.h>
#include <errno.h>
#include <assert.h>
#include "util.h"

#include <local_wl_access.h>

#define MAX_LOCAL_RADIO_NUM (4)
#define DIV_QUO(num, div) ((num)/div)  /* Return the quotient of division to avoid floats */
#define DIV_REM(num, div) (((num%div) * 100)/div) /* Return the remainder of division */

// copy from ACSD
/* Need 13, strlen("per_chan_info"), +4, sizeof(uint32). Rounded to 20. */
#define PER_CHAN_INFO_BUF_LEN 20
#define INACT_TIME_OFFSET	24 /* bit offset to inactivity time */
#define INACT_TIME_MASK		(0xffu<<INACT_TIME_OFFSET)
#define GET_INACT_TIME(status) ((status >> INACT_TIME_OFFSET) & 0xff) // in Minutes

struct band_info {
	uint max_channel;
	uint band;
};

#define CAC_METHOD_CONTINOUS_CAC 			0x0
#define CAC_METHOD_CONTINOUS_WITH_DEDICATED_RADIO	0x1
#define CAC_METHOD_MIMO_DIMENSION_REDUCED_CAC		0x2
#define CAC_METHOD_TIME_SLICED_CAC			0x3
#define CAC_METHOD_MAX					0x4

int lcwlu_get_radio_list(Local_wifi_context *lwifi_p);

int lcwl_get_ssid(unsigned char *ifname, void *buf, int len);
int lcwl_get_macAddrStr(char *ifname, void* outbuf);
int lcwl_macAddrStrToB64Encoded(char *macAddr, void** outbuf);
int lcwl_get_bssid(char *ifname, void *buf, int len);
int lcwl_is_up(char *ifname, uint8_t *up);
int lcwl_is_ap_checked_by_nvram(char *ifname, int *ap);
int lcwl_is_bss_up(char *ifname, uint8_t *up);
int lcwl_is_ap(unsigned char *ifname, uint8_t *ap);
int lcwl_radio_info(Local_wifi_context *lwifi_p, LCWL_INTF_ENTRY* intf);
int lcwl_bss_info(Local_wifi_context *lwifi_p, LCWL_INTF_ENTRY* intf);
int lcwl_get_country(char *ifname, char* out_buff, int out_buff_size);

int lcwl_get_sta_info(const char *ifname, const char *staMACAddress, LCWL_STA_INFO** intf);
int lcwl_update_sta_info(LCWL_STA_INFO* intf);

int lcwl_get_sta_list(Local_wifi_context *lwifi_p, LCWL_INTF_ENTRY* intf);
int lcwl_get_tx_bfr_cap(char *ifname, u_int32_t *tx_bfr_cap);
int lcwl_get_he_features(char *ifname, u_int32_t *he_features);
int lcwl_get_chipid(char *ifname, unsigned int *chipid);
int lcwl_get_dev_caps(char *ifname, LCWL_DEV_CAPS* caps);
int lcwl_exist_netdev(char *ifname);
int lcwlu_get_intf_list(Local_wifi_context *lwifi_p);
int lcwl_trigger_scan(char *ifname);


int lcwl_Set_Unassoc_list(char *intf_name, LCWL_UNASSOSTA_ENTRY *unassosta_list);
int lcwl_Get_Unassoc_list(char *intf_name, LCWL_UNASSOSTA_ENTRY **out_unassosta_list);

int lcwl_Set_Scan_result(char *intf_name, LCWL_SCANRESULT_ENTRY *input_scanresult);
int lcwl_Get_Scan_result(char *intf_name, LCWL_SCANRESULT_ENTRY **scanresult);
int lcwl_is_cac_status_init(char *intf_name);
int lcwl_get_cac_status_by_ifname(char *intf_name, LCWL_CACSTATUS_ENTRY **out_cac_status);
int lcwl_set_inactive_dfs_chan(char *ifname);
int lcwl_get_cac_capability(char *ifname, LCWL_CAC_CAP *cac_cap);
int lcwl_get_driver_capability(char *ifname, char* out_buff, int out_buff_size);
int lcwl_get_is_edcrs_eu(char *ifname, int *is_edcrs_eu);

int lcwl_is_wlintf(char *ifname);
int lcwl_drvsocket_init(char *ifname, int *out_socket);
int lcwl_drvsocket_recv(int fd, const char *sock_ifname);
void lcwl_event_subscribe(char *ifname);
int lcwl_get_manufacturer(char *buf, UINT32 bufLen);
int lcwl_get_manufacturer_model(char *buf, UINT32 bufLen);
int lcwl_get_serial_number(char *buf, UINT32 bufLen);
int lcwl_get_mld_info_per_intf(char *ifname, wl_mlo_info_v1_t **mlo_info);
bool lcwl_is_mlo_capable(char *ifname);
int dBm2rcpi(int rssi);

#endif /* __LOCAL_WIFI_UTIL__ */
