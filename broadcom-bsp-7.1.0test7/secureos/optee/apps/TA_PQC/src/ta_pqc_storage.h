/*
 * <:copyright-BRCM:2026:DUAL/GPL:standard
 *
 *    Copyright (c) 2026 Broadcom
 *    All Rights Reserved
 *
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 *
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 */
#ifndef TA_PQC_STORAGE_H
#define TA_PQC_STORAGE_H

#include <tee_internal_api.h>

/*
 * Returns TEE_SUCCESS if a TEE_STORAGE_PRIVATE persistent object named
 * obj_id already exists, or the underlying TEE_OpenPersistentObject()
 * error (typically TEE_ERROR_ITEM_NOT_FOUND) otherwise.
 *
 * Shared by ML-KEM and ML-DSA: both persist keys/secrets under a
 * caller-chosen or TA-generated id in the same flat TEE_STORAGE_PRIVATE
 * namespace.
 */
TEE_Result ta_pqc_object_exists(const void *obj_id, size_t obj_id_len);

/*
 * Deletes the TEE_STORAGE_PRIVATE persistent object named obj_id. Returns
 * TEE_ERROR_ITEM_NOT_FOUND if it doesn't exist, TEE_SUCCESS otherwise.
 *
 * Shared by ML-KEM and ML-DSA, same as ta_pqc_object_exists() - obj_id is a
 * flat namespace, so this deletes whatever is stored there regardless of
 * which algorithm's GENKEY created it.
 */
TEE_Result ta_pqc_delete_object(const void *obj_id, size_t obj_id_len);

#endif /* TA_PQC_STORAGE_H */
