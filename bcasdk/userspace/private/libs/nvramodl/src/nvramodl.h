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
 * nvramodl.h - Internal header for nvramodl library
 *
 * This header provides internal types and constants for the nvramodl
 * ODL backend. The staged commit flow is handled by nvxlate.
 */
#ifndef __NVRAMODL_H__
#define __NVRAMODL_H__

#include <nvxlate/nvxlate_ret.h>

/* Maximum number of radios supported */
#define NVRAMODL_MAX_RADIOS 4

/* Maximum number of wifi bridges supported */
#define NVRAMODL_MAX_WIFI_BRIDGES 16

/* Sizing cap for discovered SSID/AccessPoint instances per radio (see
 * nvramodl_instance_resolver_ssid.c) - a generous ceiling for fixed-size arrays,
 * not a provisioning assumption. */
#define NVRAMODL_MAX_VIFS_PER_RADIO 16

/* Maximum length of interface name */
#define NVRAMODL_MAX_IFNAME_LEN 16

/* Staged file path (used by nvram_api.c when initializing nvxlate) */
#define NVRAMODL_STAGED_FILE "/tmp/nvm_staged"

/*
 * Vendor-schema paths that differ by WiFi datamodel owner: tr181-wifi
 * (X_BROADCOM_COM_* vendor params directly on the TR-181 object; Neo BDK
 * and prplOS+SmartMesh) vs pwhm + mod-whm-brcm (vendor params under a
 * Vendor.Brcm. sub-object; prplOS without SmartMesh). Exactly one
 * NVRAMODL_DATAMODEL_OWNER_* is defined by Makefile.fullsrc, so this is
 * resolved at compile time, not runtime.
 */
#if defined(NVRAMODL_DATAMODEL_OWNER_PWHM) == defined(NVRAMODL_DATAMODEL_OWNER_TR181WIFI)
#error "Exactly one NVRAMODL_DATAMODEL_OWNER_* must be defined (see nvramodl_owner.mk)"
#endif

#if defined(NVRAMODL_DATAMODEL_OWNER_PWHM)

/* TR-181 paths for unmapped and unset storage */
#define NVRAMODL_UNMAPPED_OBJECT "Device.WiFi.Vendor.Brcm."
#define NVRAMODL_UNMAPPED_PARAM  "WlNvram"
#define NVRAMODL_UNSET_OBJECT    "Device.WiFi.Vendor.Brcm."
#define NVRAMODL_UNSET_PARAM     "WlUnsetNvram"

/* AccessPoint.{i}.<subobj><param> for the WPS config-state handler */
#define NVRAMODL_AP_WPS_VENDOR_SUBOBJ   "Vendor.Brcm."
#define NVRAMODL_AP_WPS_CONFIG_PARAM    "Wsc_config_state"

/* Radio.{i}.<subobj><param> for BandScheme / SupportedChannelBandwidth */
#define NVRAMODL_RADIO_VENDOR_SUBOBJ    "Vendor.Brcm."
#define NVRAMODL_RADIO_BANDSCHEME_PARAM "BandScheme"

/* Radio.{i}.<param> read back for wl%d_channel. pwhm has no race-free
 * ChannelConfigured mirror, so Channel is read directly. */
#define NVRAMODL_RADIO_CHANNEL_READ_PARAM "Channel"

/* Device.WiFi.<subobj><ObjectName>... prefix for the WiFi-level vendor
 * objects (WbdCfg, AFC) used by nvramodl_special_mbss.c and
 * nvramodl_special_mobappd.c. Concatenates directly onto the object name:
 * "Vendor.Brcm." "WbdCfg" -> "Vendor.Brcm.WbdCfg". */
#define NVRAMODL_WIFI_VENDOR_SUBOBJ "Vendor.Brcm."

#else /* NVRAMODL_DATAMODEL_OWNER_TR181WIFI */

/* TR-181 paths for unmapped and unset storage */
#define NVRAMODL_UNMAPPED_OBJECT "Device.WiFi."
#define NVRAMODL_UNMAPPED_PARAM  "X_BROADCOM_COM_WlNvram"
#define NVRAMODL_UNSET_OBJECT    "Device.WiFi."
#define NVRAMODL_UNSET_PARAM     "X_BROADCOM_COM_WlUnsetNvram"

/* AccessPoint.{i}.<subobj><param> for the WPS config-state handler */
#define NVRAMODL_AP_WPS_VENDOR_SUBOBJ   "WPS."
#define NVRAMODL_AP_WPS_CONFIG_PARAM    "X_BROADCOM_COM_Wsc_config_state"

/* Radio.{i}.<subobj><param> for BandScheme / SupportedChannelBandwidth */
#define NVRAMODL_RADIO_VENDOR_SUBOBJ    ""
#define NVRAMODL_RADIO_BANDSCHEME_PARAM "X_BROADCOM_COM_BandScheme"

/* Radio.{i}.<param> read back for wl%d_channel: tr181-wifi's mirror of the
 * configured channel, since Channel's read action live-queries the driver. */
#define NVRAMODL_RADIO_CHANNEL_READ_PARAM "X_BROADCOM_COM_ChannelConfigured"

/* Device.WiFi.<subobj><ObjectName>... prefix for the WiFi-level vendor
 * objects (WbdCfg, AFC). tr181-wifi bakes the vendor prefix directly into
 * the object name: "X_BROADCOM_COM_" "WbdCfg" -> "X_BROADCOM_COM_WbdCfg". */
#define NVRAMODL_WIFI_VENDOR_SUBOBJ "X_BROADCOM_COM_"

#endif

#endif /* __NVRAMODL_H__ */
