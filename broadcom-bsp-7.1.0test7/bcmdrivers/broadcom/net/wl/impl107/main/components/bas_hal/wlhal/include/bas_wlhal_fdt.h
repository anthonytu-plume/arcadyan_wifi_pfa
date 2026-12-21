/*
 * bas_wlhal_fdt module internal interface.
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 */

#ifndef _bas_wlhal_fdt_h_
#define _bas_wlhal_fdt_h_

#define BAS_WLHAL_DEFAULT_BUFFER_SIZE_REQUEST             (1024 * 8u)
#define BAS_WLHAL_DEFAULT_BUFFER_SIZE_RESPONSE            (1024 * 64u)
#define BAS_WLHAL_DEFAULT_BUFFER_SIZE_NOTIFICATION        (1024 * 8u)
#define BAS_WLHAL_MAX_NLMSG_PAYLOAD                       (64 * 1024u)
#define BAS_WLHAL_PROCESS_GROUP                            21u

extern const char bas_wlhal_tag_request[];
extern const char bas_wlhal_tag_response[];
extern const char bas_wlhal_tag_return[];
extern const char bas_wlhal_tag_function[];
extern const char bas_wlhal_tag_group_id[];
extern const char bas_wlhal_tag_process_id[];
extern const char bas_wlhal_tag_request_id[];
extern const char bas_wlhal_tag_wlan_hwidx[];
extern const char bas_wlhal_tag_wlan_iface[];

uint32_t bas_wlhal_fdt_getprop32(void *dtb, int node, const char *name);
uint64_t bas_wlhal_fdt_getprop64(void *dtb, int node, const char *name);
void* bas_wlhal_fdt_response_alloc(void *hal_request, size_t len);
void bas_wlhal_fdt_response_free(void **buffer);
void bas_wlhal_fdt_dump(void *blob);

#define BAS_WLHAL_ALIGN(x, a) (((x) + ((a) - 1)) & ~((a) - 1))
#define BAS_WLHAL_PALIGN(p, a)    ((void *)(BAS_WLHAL_ALIGN((unsigned long)(p), (a))))
/* TODO convert below macro to a function */
#define BAS_WLHAL_GET_CELL(p) (p += 4, *((const uint32_t *)(p-4)))

#endif /* _bas_wlhal_fdt_h_ */
