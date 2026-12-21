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

#ifndef __NVXLATE_DUMMY_BACKEND_H__
#define __NVXLATE_DUMMY_BACKEND_H__

/**
 * @file nvxlate_dummy_backend.h
 * @brief Dummy backend for nvxlate unit testing
 *
 * This backend provides a simple JSON file-based storage for testing
 * nvxlate without requiring a real backend like UCI or MDM.
 *
 * Storage files (all in JSON format):
 * - /tmp/nvxlate_dummy_mapped.json   - Mapped NVRAM values
 * - /tmp/nvxlate_dummy_special.json  - Special handler values
 * - /tmp/nvxlate_dummy_unmapped.json - Unmapped NVRAM values
 * - /tmp/nvxlate_dummy_unset.json    - Unset NVRAM list
 */

/**
 * @brief Register the dummy backend with nvxlate
 *
 * This function should be called before nvxlate_init() to register
 * the dummy backend operations for testing.
 */
void nvxlate_dummy_register_backend(void);

/**
 * @brief Set the base path for dummy backend storage files
 *
 * By default, files are stored in /tmp/. Call this before
 * nvxlate_dummy_register_backend() to use a different path.
 *
 * @param path  Base path for storage files (must end with /)
 */
void nvxlate_dummy_set_storage_path(const char *path);

/**
 * @brief Clear all dummy backend storage
 *
 * Removes all storage files. Useful for test cleanup.
 */
void nvxlate_dummy_clear_storage(void);

#endif /* __NVXLATE_DUMMY_BACKEND_H__ */
