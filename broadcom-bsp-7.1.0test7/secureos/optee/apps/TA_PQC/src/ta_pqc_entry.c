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
#include "ta_pqc_ml_kem.h"
#include "ta_pqc_ml_dsa.h"

TEE_Result TA_CreateEntryPoint(void)
{
	return TEE_SUCCESS;
}

void TA_DestroyEntryPoint(void)
{
}

TEE_Result TA_OpenSessionEntryPoint(uint32_t param_types,
				    TEE_Param params[4], void **sess_ctx)
{
	uint32_t exp_param_types = TEE_PARAM_TYPES(TEE_PARAM_TYPE_NONE,
						   TEE_PARAM_TYPE_NONE,
						   TEE_PARAM_TYPE_NONE,
						   TEE_PARAM_TYPE_NONE);

	if (param_types != exp_param_types)
		return TEE_ERROR_BAD_PARAMETERS;

	(void)params;
	(void)sess_ctx;

	return TEE_SUCCESS;
}

void TA_CloseSessionEntryPoint(void *sess_ctx)
{
	(void)sess_ctx;
}

static TEE_Result cmd_ml_kem_genkey(uint32_t param_types, TEE_Param params[4])
{
	uint32_t exp_pt = TEE_PARAM_TYPES(TEE_PARAM_TYPE_MEMREF_INPUT,
					  TEE_PARAM_TYPE_MEMREF_OUTPUT,
					  TEE_PARAM_TYPE_VALUE_INPUT,
					  TEE_PARAM_TYPE_NONE);

	if (param_types != exp_pt)
		return TEE_ERROR_BAD_PARAMETERS;

	return ta_pqc_ml_kem_genkey(params[2].value.a,
				   params[0].memref.buffer,
				   params[0].memref.size,
				   params[1].memref.buffer,
				   &params[1].memref.size);
}

static TEE_Result cmd_ml_kem_encap(uint32_t param_types, TEE_Param params[4])
{
	uint32_t exp_pt = TEE_PARAM_TYPES(TEE_PARAM_TYPE_MEMREF_INPUT,
					  TEE_PARAM_TYPE_MEMREF_OUTPUT,
					  TEE_PARAM_TYPE_MEMREF_OUTPUT,
					  TEE_PARAM_TYPE_VALUE_INPUT);

	if (param_types != exp_pt)
		return TEE_ERROR_BAD_PARAMETERS;

	return ta_pqc_ml_kem_encap(params[3].value.a,
				  params[0].memref.buffer,
				  params[0].memref.size,
				  params[1].memref.buffer,
				  &params[1].memref.size,
				  params[2].memref.buffer,
				  &params[2].memref.size);
}

static TEE_Result cmd_ml_kem_decap(uint32_t param_types, TEE_Param params[4])
{
	uint32_t exp_pt = TEE_PARAM_TYPES(TEE_PARAM_TYPE_MEMREF_INPUT,
					  TEE_PARAM_TYPE_MEMREF_INPUT,
					  TEE_PARAM_TYPE_MEMREF_OUTPUT,
					  TEE_PARAM_TYPE_NONE);

	if (param_types != exp_pt)
		return TEE_ERROR_BAD_PARAMETERS;

	return ta_pqc_ml_kem_decap(params[0].memref.buffer,
				  params[0].memref.size,
				  params[1].memref.buffer,
				  params[1].memref.size,
				  params[2].memref.buffer,
				  &params[2].memref.size);
}

static TEE_Result cmd_ml_kem_getkey(uint32_t param_types, TEE_Param params[4])
{
	uint32_t exp_pt = TEE_PARAM_TYPES(TEE_PARAM_TYPE_MEMREF_INPUT,
					  TEE_PARAM_TYPE_MEMREF_INPUT,
					  TEE_PARAM_TYPE_MEMREF_OUTPUT,
					  TEE_PARAM_TYPE_NONE);

	if (param_types != exp_pt)
		return TEE_ERROR_BAD_PARAMETERS;

	return ta_pqc_ml_kem_getkey(params[0].memref.buffer,
				    params[0].memref.size,
				    params[1].memref.buffer,
				    params[1].memref.size,
				    params[2].memref.buffer,
				    &params[2].memref.size);
}

static TEE_Result cmd_ml_kem_deletekey(uint32_t param_types, TEE_Param params[4])
{
	uint32_t exp_pt = TEE_PARAM_TYPES(TEE_PARAM_TYPE_MEMREF_INPUT,
					  TEE_PARAM_TYPE_NONE,
					  TEE_PARAM_TYPE_NONE,
					  TEE_PARAM_TYPE_NONE);

	if (param_types != exp_pt)
		return TEE_ERROR_BAD_PARAMETERS;

	return ta_pqc_ml_kem_deletekey(params[0].memref.buffer,
				       params[0].memref.size);
}

static TEE_Result cmd_ml_dsa_genkey(uint32_t param_types, TEE_Param params[4])
{
	uint32_t exp_pt = TEE_PARAM_TYPES(TEE_PARAM_TYPE_MEMREF_INPUT,
					  TEE_PARAM_TYPE_MEMREF_OUTPUT,
					  TEE_PARAM_TYPE_VALUE_INPUT,
					  TEE_PARAM_TYPE_NONE);

	if (param_types != exp_pt)
		return TEE_ERROR_BAD_PARAMETERS;

	return ta_pqc_ml_dsa_genkey(params[2].value.a,
				   params[0].memref.buffer,
				   params[0].memref.size,
				   params[1].memref.buffer,
				   &params[1].memref.size);
}

static TEE_Result cmd_ml_dsa_sign(uint32_t param_types, TEE_Param params[4])
{
	uint32_t exp_pt = TEE_PARAM_TYPES(TEE_PARAM_TYPE_MEMREF_INPUT,
					  TEE_PARAM_TYPE_MEMREF_INPUT,
					  TEE_PARAM_TYPE_MEMREF_OUTPUT,
					  TEE_PARAM_TYPE_NONE);

	if (param_types != exp_pt)
		return TEE_ERROR_BAD_PARAMETERS;

	return ta_pqc_ml_dsa_sign(params[0].memref.buffer,
				 params[0].memref.size,
				 params[1].memref.buffer,
				 params[1].memref.size,
				 params[2].memref.buffer,
				 &params[2].memref.size);
}

static TEE_Result cmd_ml_dsa_verify(uint32_t param_types, TEE_Param params[4])
{
	uint32_t exp_pt = TEE_PARAM_TYPES(TEE_PARAM_TYPE_MEMREF_INPUT,
					  TEE_PARAM_TYPE_MEMREF_INPUT,
					  TEE_PARAM_TYPE_MEMREF_INPUT,
					  TEE_PARAM_TYPE_VALUE_INOUT);
	uint32_t valid = 0;
	TEE_Result res;

	if (param_types != exp_pt)
		return TEE_ERROR_BAD_PARAMETERS;

	res = ta_pqc_ml_dsa_verify(params[3].value.a,
				  params[0].memref.buffer,
				  params[0].memref.size,
				  params[1].memref.buffer,
				  params[1].memref.size,
				  params[2].memref.buffer,
				  params[2].memref.size,
				  &valid);
	params[3].value.b = valid;

	return res;
}

static TEE_Result cmd_ml_dsa_deletekey(uint32_t param_types, TEE_Param params[4])
{
	uint32_t exp_pt = TEE_PARAM_TYPES(TEE_PARAM_TYPE_MEMREF_INPUT,
					  TEE_PARAM_TYPE_NONE,
					  TEE_PARAM_TYPE_NONE,
					  TEE_PARAM_TYPE_NONE);

	if (param_types != exp_pt)
		return TEE_ERROR_BAD_PARAMETERS;

	return ta_pqc_ml_dsa_deletekey(params[0].memref.buffer,
				       params[0].memref.size);
}

TEE_Result TA_InvokeCommandEntryPoint(void *sess_ctx, uint32_t cmd_id,
				      uint32_t param_types,
				      TEE_Param params[4])
{
	(void)sess_ctx;

	switch (cmd_id) {
	case TA_PQC_CMD_ML_KEM_GENKEY:
		return cmd_ml_kem_genkey(param_types, params);
	case TA_PQC_CMD_ML_KEM_ENCAP:
		return cmd_ml_kem_encap(param_types, params);
	case TA_PQC_CMD_ML_KEM_DECAP:
		return cmd_ml_kem_decap(param_types, params);
	case TA_PQC_CMD_ML_KEM_GETKEY:
		return cmd_ml_kem_getkey(param_types, params);
	case TA_PQC_CMD_ML_DSA_GENKEY:
		return cmd_ml_dsa_genkey(param_types, params);
	case TA_PQC_CMD_ML_DSA_SIGN:
		return cmd_ml_dsa_sign(param_types, params);
	case TA_PQC_CMD_ML_DSA_VERIFY:
		return cmd_ml_dsa_verify(param_types, params);
	case TA_PQC_CMD_ML_KEM_DELETEKEY:
		return cmd_ml_kem_deletekey(param_types, params);
	case TA_PQC_CMD_ML_DSA_DELETEKEY:
		return cmd_ml_dsa_deletekey(param_types, params);
	default:
		EMSG("PQC TA: unsupported command %#"PRIx32, cmd_id);
		return TEE_ERROR_NOT_SUPPORTED;
	}
}
