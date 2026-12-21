/***********************************************************************
 *
 *  Copyright (c) 2026  Broadcom
 *  All Rights Reserved
 *
 * <:label-BRCM:2026:proprietary:standard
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
 * :>
 *
 ************************************************************************/

#ifndef __NVXLATE_RET_H__
#define __NVXLATE_RET_H__

/**
 * @file nvxlate_ret.h
 * @brief Unified return codes for NVRAM translation libraries
 *
 * This header defines the common return codes used by nvxlate and all
 * backend implementations (wlmdm, nvramuci, nvramodl). It replaces the
 * separate WlmdmRet and NvramuciRet enums with a single unified type.
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Unified return codes for nvxlate operations
 */
typedef enum nvxlate_ret
{
    NVXLATE_OK = 0,              /**< Operation successful */
    NVXLATE_NULL_ENTRY,          /**< Entry exists but value is NULL */
    NVXLATE_NOT_FOUND,           /**< Entry not found */
    NVXLATE_INVALID_PARAM,       /**< Invalid parameter passed */
    NVXLATE_BUFFER_TOO_SMALL,    /**< Output buffer too small */
    NVXLATE_PARSE_ERROR,         /**< Failed to parse input */
    NVXLATE_NOT_IMPLEMENTED,     /**< Feature not implemented */
    NVXLATE_GENERIC_ERROR = 99   /**< Generic/unknown error */
} NvxlateRet;

/**
 * @brief Get human-readable string for return code
 * @param ret Return code
 * @return Static string describing the error
 */
const char *nvxlate_ret_str(NvxlateRet ret);

#ifdef __cplusplus
}
#endif

#endif /* __NVXLATE_RET_H__ */
