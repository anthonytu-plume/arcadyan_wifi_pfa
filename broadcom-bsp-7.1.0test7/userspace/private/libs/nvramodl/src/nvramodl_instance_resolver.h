/*
 * Copyright (c) 2026 Broadcom Corporation
 * All Rights Reserved
 *
 *<:label-BRCM:2026:proprietary:standard
 *
 * This program is the proprietary software of Broadcom and/or its
 * licensors, and may only be used, duplicated, modified or distributed pursuant
 * to the terms and conditions of a separate, written license agreement executed
 * between you and Broadcom (an "Authorized License").  Except as set forth in
 * an Authorized License, Broadcom grants no license (express or implied), right
 * to use, or waiver of any kind with respect to the Software, and Broadcom
 * expressly reserves all rights in and to the Software and all intellectual
 * property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 * NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 * BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 *    constitutes the valuable trade secrets of Broadcom, and you shall use
 *    all reasonable efforts to protect the confidentiality thereof, and to
 *    use this information only in connection with your use of Broadcom
 *    integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *    PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *    LIMITED REMEDY.
 *:>
 *
 * nvramodl_instance_resolver.h - TR-181 instance resolution
 *
 * Resolves NVRAM radio/vif indices to TR-181 instance numbers.
 * - RADIO: radio_idx -> Radio.(radio_idx+1), dense/1:1 with BD.Radios.
 * - SSID / AccessPoint: (radio_idx, vif_idx) -> live-discovered instance,
 *   found by matching each instance's own back-reference parameter
 *   (SSID.{i}.LowerLayers / AccessPoint.{i}.RadioReference) against the
 *   target radio. This does not assume dense or capability-sized
 *   provisioning - see nvramodl_instance_resolver_ssid.c for why.
 *
 * Data is lazily initialized on first use and cached for the process
 * lifetime (topology doesn't change at runtime).
 */

#ifndef __NVRAMODL_INSTANCE_RESOLVER_H__
#define __NVRAMODL_INSTANCE_RESOLVER_H__

#include <nvxlate/nvxlate_ret.h>
#include "nvramodl_mapping.h"
#include "nvramodl.h"
#include "nvramodl_helper.h"

/**
 * Radio instance resolver (forward + reverse).
 *
 * Forward:  radio_idx -> Radio.(radio_idx+1)
 *           E.g., wl1_channel -> Device.WiFi.Radio.2.
 * Reverse:  Device.WiFi.Radio.2. -> radio_idx=1, vif_idx=-1
 */
extern const NvramodlInstanceResolver radio_instance_resolver;

/**
 * SSID instance resolver (forward + reverse).
 *
 * Forward:  (radio_idx, vif_idx) -> live-discovered SSID instance whose
 *           LowerLayers references Device.WiFi.Radio.(radio_idx+1).
 *           E.g., wl0.1_ssid -> Device.WiFi.SSID.2.
 * Reverse:  Device.WiFi.SSID.2. -> radio_idx=0, vif_idx=1
 */
extern const NvramodlInstanceResolver ssid_instance_resolver;

/**
 * AccessPoint instance resolver (forward + reverse).
 *
 * Same discovery strategy as ssid_instance_resolver, but AccessPoint
 * instances reference their radio via a different parameter
 * (RadioReference, not LowerLayers) and are numbered independently of
 * SSID instances, so this is a distinct resolver rather than an alias.
 */
extern const NvramodlInstanceResolver accesspoint_instance_resolver;

/**
 * Get the number of radios.
 *
 * @return Number of radios, or 0 if not initialized
 */
int nvramodl_instance_get_num_radios(void);

/**
 * Extract the instance number from a resolved TR-181 path using
 * the object template.
 *
 * E.g., template="Device.WiFi.Radio.{i}", path="Device.WiFi.Radio.2."
 *       -> returns 2.
 *       template="Device.WiFi.AccessPoint.{i}.Security",
 *       path="Device.WiFi.AccessPoint.3.Security."
 *       -> returns 3.
 *
 * @param tr181_object  Object template with {i} placeholder
 * @param instance_path Resolved path with actual instance number
 * @return Instance number (>0), or -1 on parse failure
 */
int nvramodl_instance_extract_number(const char *tr181_object,
                                      const char *instance_path);

#endif /* __NVRAMODL_INSTANCE_RESOLVER_H__ */
