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

#include <tee_internal_api.h>
#include <tee_internal_api_extensions.h>

#include "ta_pqc.h"
#include "ta_pqc_storage.h"

TEE_Result ta_pqc_object_exists(const void *obj_id, size_t obj_id_len)
{
	TEE_ObjectHandle obj = TEE_HANDLE_NULL;
	TEE_Result res = TEE_OpenPersistentObject(TEE_STORAGE_PRIVATE,
						  obj_id, obj_id_len,
						  TEE_DATA_FLAG_ACCESS_READ,
						  &obj);

	if (res == TEE_SUCCESS)
		TEE_CloseObject(obj);

	return res;
}

TEE_Result ta_pqc_delete_object(const void *obj_id, size_t obj_id_len)
{
	TEE_ObjectHandle obj = TEE_HANDLE_NULL;
	TEE_Result res;
	/* See ta_pqc_ml_kem.c: objectID must be TA-owned, not a raw param. */
	uint8_t local_obj_id[TA_PQC_KEY_ID_MAX_LEN];

	if (!obj_id_len || obj_id_len > sizeof(local_obj_id))
		return TEE_ERROR_BAD_PARAMETERS;

	TEE_MemMove(local_obj_id, obj_id, obj_id_len);

	/*
	 * TEE_DATA_FLAG_ACCESS_WRITE_META is required for delete - without
	 * it, the core syscall returns TEE_ERROR_ACCESS_CONFLICT, which is
	 * outside TEE_CloseAndDeletePersistentObject1()'s allow-list
	 * (TEE_SUCCESS/TEE_ERROR_STORAGE_NOT_AVAILABLE) and would panic the
	 * TA, same class of bug as the objectID-must-be-TA-private one.
	 */
	res = TEE_OpenPersistentObject(TEE_STORAGE_PRIVATE, local_obj_id,
				       obj_id_len,
				       TEE_DATA_FLAG_ACCESS_WRITE_META, &obj);
	if (res != TEE_SUCCESS)
		return TEE_ERROR_ITEM_NOT_FOUND;

	return TEE_CloseAndDeletePersistentObject1(obj);
}
