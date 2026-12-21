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
#include <string.h>

#include <tee_client_api.h>
#include "pqc_lib.h"

/*****************************************************************************
*  FUNCTION:   PQC_KemGenKey
*****************************************************************************/
TEEC_Result PQC_KemGenKey(TEEC_Session *sess, uint32_t variant,
		       const void *key_id, size_t key_id_len,
		       void *pubkey_out, size_t *pubkey_out_len)
{
   TEEC_Operation op;
   uint32_t err_origin;
   TEEC_Result result;

   if (!(sess && key_id && pubkey_out && pubkey_out_len) ||
       !key_id_len || key_id_len > TA_PQC_KEY_ID_MAX_LEN)
      return TEEC_ERROR_BAD_PARAMETERS;

   memset(&op, 0, sizeof(op));
   op.paramTypes = TEEC_PARAM_TYPES(TEEC_MEMREF_TEMP_INPUT,
				    TEEC_MEMREF_TEMP_OUTPUT,
				    TEEC_VALUE_INPUT, TEEC_NONE);

   op.params[0].tmpref.buffer = (void *)key_id;
   op.params[0].tmpref.size = key_id_len;
   op.params[1].tmpref.buffer = pubkey_out;
   op.params[1].tmpref.size = *pubkey_out_len;
   op.params[2].value.a = variant;

   result = TEEC_InvokeCommand(sess, TA_PQC_CMD_ML_KEM_GENKEY, &op,
			       &err_origin);
   *pubkey_out_len = op.params[1].tmpref.size;
   return result;
}

/*****************************************************************************
*  FUNCTION:   PQC_KemEncap
*****************************************************************************/
TEEC_Result PQC_KemEncap(TEEC_Session *sess, uint32_t variant,
		      const void *pubkey_in, size_t pubkey_in_len,
		      void *ctext_out, size_t *ctext_out_len,
		      void *secret_id_out, size_t *secret_id_out_len)
{
   TEEC_Operation op;
   uint32_t err_origin;
   TEEC_Result result;

   if (!(sess && pubkey_in && ctext_out && ctext_out_len &&
	 secret_id_out && secret_id_out_len))
      return TEEC_ERROR_BAD_PARAMETERS;

   memset(&op, 0, sizeof(op));
   op.paramTypes = TEEC_PARAM_TYPES(TEEC_MEMREF_TEMP_INPUT,
				    TEEC_MEMREF_TEMP_OUTPUT,
				    TEEC_MEMREF_TEMP_OUTPUT,
				    TEEC_VALUE_INPUT);

   op.params[0].tmpref.buffer = (void *)pubkey_in;
   op.params[0].tmpref.size = pubkey_in_len;
   op.params[1].tmpref.buffer = ctext_out;
   op.params[1].tmpref.size = *ctext_out_len;
   op.params[2].tmpref.buffer = secret_id_out;
   op.params[2].tmpref.size = *secret_id_out_len;
   op.params[3].value.a = variant;

   result = TEEC_InvokeCommand(sess, TA_PQC_CMD_ML_KEM_ENCAP, &op,
			       &err_origin);
   *ctext_out_len = op.params[1].tmpref.size;
   *secret_id_out_len = op.params[2].tmpref.size;
   return result;
}

/*****************************************************************************
*  FUNCTION:   PQC_KemDecap
*****************************************************************************/
TEEC_Result PQC_KemDecap(TEEC_Session *sess, const void *key_id,
		      size_t key_id_len, const void *ctext_in,
		      size_t ctext_in_len, void *secret_id_out,
		      size_t *secret_id_out_len)
{
   TEEC_Operation op;
   uint32_t err_origin;
   TEEC_Result result;

   if (!(sess && key_id && ctext_in && secret_id_out && secret_id_out_len) ||
       !key_id_len || key_id_len > TA_PQC_KEY_ID_MAX_LEN)
      return TEEC_ERROR_BAD_PARAMETERS;

   memset(&op, 0, sizeof(op));
   op.paramTypes = TEEC_PARAM_TYPES(TEEC_MEMREF_TEMP_INPUT,
				    TEEC_MEMREF_TEMP_INPUT,
				    TEEC_MEMREF_TEMP_OUTPUT, TEEC_NONE);

   op.params[0].tmpref.buffer = (void *)key_id;
   op.params[0].tmpref.size = key_id_len;
   op.params[1].tmpref.buffer = (void *)ctext_in;
   op.params[1].tmpref.size = ctext_in_len;
   op.params[2].tmpref.buffer = secret_id_out;
   op.params[2].tmpref.size = *secret_id_out_len;

   result = TEEC_InvokeCommand(sess, TA_PQC_CMD_ML_KEM_DECAP, &op,
			       &err_origin);
   *secret_id_out_len = op.params[2].tmpref.size;
   return result;
}

/*****************************************************************************
*  FUNCTION:   PQC_KemGetKey
*****************************************************************************/
TEEC_Result PQC_KemGetKey(TEEC_Session *sess, const void *secret_id,
		       size_t secret_id_len, const void *kek_name,
		       size_t kek_name_len, void *secret_out,
		       size_t *secret_out_len)
{
   TEEC_Operation op;
   uint32_t err_origin;
   TEEC_Result result;

   if (!(sess && secret_id && kek_name && secret_out && secret_out_len) ||
       secret_id_len != TA_PQC_SECRET_ID_LEN ||
       !kek_name_len || kek_name_len > TA_PQC_KEK_NAME_MAX_LEN)
      return TEEC_ERROR_BAD_PARAMETERS;

   memset(&op, 0, sizeof(op));
   op.paramTypes = TEEC_PARAM_TYPES(TEEC_MEMREF_TEMP_INPUT,
				    TEEC_MEMREF_TEMP_INPUT,
				    TEEC_MEMREF_TEMP_OUTPUT, TEEC_NONE);

   op.params[0].tmpref.buffer = (void *)secret_id;
   op.params[0].tmpref.size = secret_id_len;
   op.params[1].tmpref.buffer = (void *)kek_name;
   op.params[1].tmpref.size = kek_name_len;
   op.params[2].tmpref.buffer = secret_out;
   op.params[2].tmpref.size = *secret_out_len;

   result = TEEC_InvokeCommand(sess, TA_PQC_CMD_ML_KEM_GETKEY, &op,
			       &err_origin);
   *secret_out_len = op.params[2].tmpref.size;
   return result;
}

/*****************************************************************************
*  FUNCTION:   PQC_DsaGenKey
*****************************************************************************/
TEEC_Result PQC_DsaGenKey(TEEC_Session *sess, uint32_t variant,
			  const void *key_id, size_t key_id_len,
			  void *pubkey_out, size_t *pubkey_out_len)
{
   TEEC_Operation op;
   uint32_t err_origin;
   TEEC_Result result;

   if (!(sess && key_id && pubkey_out && pubkey_out_len) ||
       !key_id_len || key_id_len > TA_PQC_KEY_ID_MAX_LEN)
      return TEEC_ERROR_BAD_PARAMETERS;

   memset(&op, 0, sizeof(op));
   op.paramTypes = TEEC_PARAM_TYPES(TEEC_MEMREF_TEMP_INPUT,
				    TEEC_MEMREF_TEMP_OUTPUT,
				    TEEC_VALUE_INPUT, TEEC_NONE);

   op.params[0].tmpref.buffer = (void *)key_id;
   op.params[0].tmpref.size = key_id_len;
   op.params[1].tmpref.buffer = pubkey_out;
   op.params[1].tmpref.size = *pubkey_out_len;
   op.params[2].value.a = variant;

   result = TEEC_InvokeCommand(sess, TA_PQC_CMD_ML_DSA_GENKEY, &op,
			       &err_origin);
   *pubkey_out_len = op.params[1].tmpref.size;
   return result;
}

/*****************************************************************************
*  FUNCTION:   PQC_DsaSign
*****************************************************************************/
TEEC_Result PQC_DsaSign(TEEC_Session *sess, const void *key_id,
			size_t key_id_len, const void *msg, size_t msg_len,
			void *sig_out, size_t *sig_out_len)
{
   TEEC_Operation op;
   uint32_t err_origin;
   TEEC_Result result;

   if (!(sess && key_id && sig_out && sig_out_len) ||
       !key_id_len || key_id_len > TA_PQC_KEY_ID_MAX_LEN ||
       msg_len > TA_PQC_ML_DSA_MSG_MAX_LEN)
      return TEEC_ERROR_BAD_PARAMETERS;

   memset(&op, 0, sizeof(op));
   op.paramTypes = TEEC_PARAM_TYPES(TEEC_MEMREF_TEMP_INPUT,
				    TEEC_MEMREF_TEMP_INPUT,
				    TEEC_MEMREF_TEMP_OUTPUT, TEEC_NONE);

   op.params[0].tmpref.buffer = (void *)key_id;
   op.params[0].tmpref.size = key_id_len;
   op.params[1].tmpref.buffer = (void *)msg;
   op.params[1].tmpref.size = msg_len;
   op.params[2].tmpref.buffer = sig_out;
   op.params[2].tmpref.size = *sig_out_len;

   result = TEEC_InvokeCommand(sess, TA_PQC_CMD_ML_DSA_SIGN, &op,
			       &err_origin);
   *sig_out_len = op.params[2].tmpref.size;
   return result;
}

/*****************************************************************************
*  FUNCTION:   PQC_DsaVerify
*****************************************************************************/
TEEC_Result PQC_DsaVerify(TEEC_Session *sess, uint32_t variant,
			  const void *pubkey, size_t pubkey_len,
			  const void *msg, size_t msg_len,
			  const void *sig, size_t sig_len,
			  uint32_t *valid)
{
   TEEC_Operation op;
   uint32_t err_origin;
   TEEC_Result result;

   if (!(sess && pubkey && sig && valid) ||
       msg_len > TA_PQC_ML_DSA_MSG_MAX_LEN)
      return TEEC_ERROR_BAD_PARAMETERS;

   memset(&op, 0, sizeof(op));
   op.paramTypes = TEEC_PARAM_TYPES(TEEC_MEMREF_TEMP_INPUT,
				    TEEC_MEMREF_TEMP_INPUT,
				    TEEC_MEMREF_TEMP_INPUT,
				    TEEC_VALUE_INOUT);

   op.params[0].tmpref.buffer = (void *)pubkey;
   op.params[0].tmpref.size = pubkey_len;
   op.params[1].tmpref.buffer = (void *)msg;
   op.params[1].tmpref.size = msg_len;
   op.params[2].tmpref.buffer = (void *)sig;
   op.params[2].tmpref.size = sig_len;
   op.params[3].value.a = variant;

   result = TEEC_InvokeCommand(sess, TA_PQC_CMD_ML_DSA_VERIFY, &op,
			       &err_origin);
   *valid = op.params[3].value.b;
   return result;
}

/*****************************************************************************
*  FUNCTION:   PQC_KemDeleteKey
*****************************************************************************/
TEEC_Result PQC_KemDeleteKey(TEEC_Session *sess, const void *key_id,
			     size_t key_id_len)
{
   TEEC_Operation op;
   uint32_t err_origin;

   if (!(sess && key_id) ||
       !key_id_len || key_id_len > TA_PQC_KEY_ID_MAX_LEN)
      return TEEC_ERROR_BAD_PARAMETERS;

   memset(&op, 0, sizeof(op));
   op.paramTypes = TEEC_PARAM_TYPES(TEEC_MEMREF_TEMP_INPUT, TEEC_NONE,
				    TEEC_NONE, TEEC_NONE);

   op.params[0].tmpref.buffer = (void *)key_id;
   op.params[0].tmpref.size = key_id_len;

   return TEEC_InvokeCommand(sess, TA_PQC_CMD_ML_KEM_DELETEKEY, &op,
			     &err_origin);
}

/*****************************************************************************
*  FUNCTION:   PQC_DsaDeleteKey
*****************************************************************************/
TEEC_Result PQC_DsaDeleteKey(TEEC_Session *sess, const void *key_id,
			     size_t key_id_len)
{
   TEEC_Operation op;
   uint32_t err_origin;

   if (!(sess && key_id) ||
       !key_id_len || key_id_len > TA_PQC_KEY_ID_MAX_LEN)
      return TEEC_ERROR_BAD_PARAMETERS;

   memset(&op, 0, sizeof(op));
   op.paramTypes = TEEC_PARAM_TYPES(TEEC_MEMREF_TEMP_INPUT, TEEC_NONE,
				    TEEC_NONE, TEEC_NONE);

   op.params[0].tmpref.buffer = (void *)key_id;
   op.params[0].tmpref.size = key_id_len;

   return TEEC_InvokeCommand(sess, TA_PQC_CMD_ML_DSA_DELETEKEY, &op,
			     &err_origin);
}
