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
 * nvramodl_unset.h - Unset NVRAM list management
 *
 * Tracks NVRAM variables that have been explicitly unset via nvram_unset().
 * Stores the unset list as a JSON object ({"nvname1": null, "nvname2": null})
 * in Device.WiFi.X_BROADCOM_COM_UnsetList on tr181-wifi via UBUS.
 */

#ifndef __NVRAMODL_UNSET_H__
#define __NVRAMODL_UNSET_H__

#include <stdbool.h>
#include <json-c/json_object.h>
#include <nvxlate/nvxlate_ret.h>

/**
 * Load unset list from tr181-wifi via UBUS.
 *
 * @param p_list  Pointer to store loaded, parsed JSON object (caller must json_object_put())
 * @return NVXLATE_OK on success
 */
NvxlateRet nvramodl_unset_load(json_object **p_list);

/**
 * Save unset list to tr181-wifi via UBUS.
 *
 * @param list  Parsed JSON object to save
 * @return NVXLATE_OK on success
 */
NvxlateRet nvramodl_unset_save(json_object *list);

/**
 * Check if NVRAM variable is in unset list.
 *
 * @param list    Parsed JSON object containing unset variable names
 * @param nvname  NVRAM variable name to check
 * @return NVXLATE_OK if found in unset list, NVXLATE_NOT_FOUND otherwise
 */
NvxlateRet nvramodl_unset_get(json_object *list, const char *nvname);

/**
 * Add NVRAM variable to unset list.
 *
 * @param list    Parsed JSON object (mutated in place; never NULL)
 * @param nvname  NVRAM variable name to add
 * @return NVXLATE_OK on success
 */
NvxlateRet nvramodl_unset_add(json_object *list, const char *nvname);

/**
 * Remove NVRAM variable from unset list.
 *
 * @param list    Parsed JSON object (mutated in place; never NULL)
 * @param nvname  NVRAM variable name to remove
 * @return NVXLATE_OK on success
 */
NvxlateRet nvramodl_unset_del(json_object *list, const char *nvname);

#endif /* __NVRAMODL_UNSET_H__ */
