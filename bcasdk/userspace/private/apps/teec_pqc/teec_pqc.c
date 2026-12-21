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

#include <err.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include <tee_client_api.h>
#include "pqc_lib.h"

/*
 * Name of the key PQC_KemGetKey should ask the TA to encrypt shared
 * secrets under. Must match a key actually provisioned on the target.
 */
#define TEEC_PQC_KEK_NAME "test_key"

#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

struct kem_variant_info {
	uint32_t variant;
	const char *name;
	const char *key_id;
};

static const struct kem_variant_info kem_tests[] = {
	{ TA_PQC_ML_KEM_VARIANT_512,  "ML-KEM-512",  "teec_pqc-kem-512"  },
	{ TA_PQC_ML_KEM_VARIANT_768,  "ML-KEM-768",  "teec_pqc-kem-768"  },
	{ TA_PQC_ML_KEM_VARIANT_1024, "ML-KEM-1024", "teec_pqc-kem-1024" },
};

struct dsa_variant_info {
	uint32_t variant;
	const char *name;
	const char *key_id;
};

static const struct dsa_variant_info dsa_tests[] = {
	{ TA_PQC_ML_DSA_VARIANT_44, "ML-DSA-44", "teec_pqc-dsa-44" },
	{ TA_PQC_ML_DSA_VARIANT_65, "ML-DSA-65", "teec_pqc-dsa-65" },
	{ TA_PQC_ML_DSA_VARIANT_87, "ML-DSA-87", "teec_pqc-dsa-87" },
};

static void print_hex(const char *label, const uint8_t *buf, size_t len)
{
   size_t i;
   size_t show = len < 16 ? len : 16;

   printf("%s (%zu bytes): ", label, len);
   for (i = 0; i < show; i++)
      printf("%02x", buf[i]);
   if (len > show)
      printf("...");
   printf("\n");
}

/* Like print_hex() but never truncates - for small buffers worth eyeballing
 * in full, such as the key id and the shared secrets themselves. */
static void print_hex_full(const char *label, const uint8_t *buf, size_t len)
{
   size_t i;

   printf("%s (%zu bytes): ", label, len);
   for (i = 0; i < len; i++)
      printf("%02x", buf[i]);
   printf("\n");
}

/*
 * Full ML-KEM round trip (GenKey -> Encap -> Decap -> GetKey on both the
 * encap and decap secret ids) for one variant. GetKey never returns a raw
 * secret - the TA AES-ECB-NOPAD-encrypts it under TEEC_PQC_KEK_NAME first -
 * so this can't compare plaintexts directly. Instead it compares the two
 * *encrypted* blobs: since ECB is deterministic for a fixed key, equal
 * ciphertext implies equal plaintext, which is exactly what verifies ENCAP
 * and DECAP agree on the same shared secret. Buffers are sized for the
 * largest variant (ML-KEM-1024) and reused across all three, with the TA
 * telling us back the actual size for each.
 */
static int test_ml_kem_variant(TEEC_Session *sess,
			       const struct kem_variant_info *v)
{
   uint8_t pubkey[TA_PQC_ML_KEM_1024_PUBKEY_BYTES];
   size_t pubkey_len = sizeof(pubkey);
   uint8_t ctext[TA_PQC_ML_KEM_1024_CTEXT_BYTES];
   size_t ctext_len = sizeof(ctext);
   uint8_t encap_secret_id[TA_PQC_SECRET_ID_LEN];
   size_t encap_secret_id_len = sizeof(encap_secret_id);
   uint8_t decap_secret_id[TA_PQC_SECRET_ID_LEN];
   size_t decap_secret_id_len = sizeof(decap_secret_id);
   uint8_t encap_secret_enc[TA_PQC_ML_KEM_SHARED_SECRET_BYTES];
   size_t encap_secret_enc_len = sizeof(encap_secret_enc);
   uint8_t decap_secret_enc[TA_PQC_ML_KEM_SHARED_SECRET_BYTES];
   size_t decap_secret_enc_len = sizeof(decap_secret_enc);
   TEEC_Result res;
   int failures = 0;

   printf("---- %s (key_id=\"%s\") ----\n", v->name, v->key_id);

   printf("PQC_KemGenKey\n");
   res = PQC_KemGenKey(sess, v->variant, v->key_id, strlen(v->key_id),
		       pubkey, &pubkey_len);
   if (res != TEEC_SUCCESS) {
      printf("FAIL: PQC_KemGenKey returned 0x%x\n", res);
      return failures + 1;
   }
   print_hex("public key", pubkey, pubkey_len);

   printf("PQC_KemEncap\n");
   res = PQC_KemEncap(sess, v->variant, pubkey, pubkey_len, ctext,
		      &ctext_len, encap_secret_id, &encap_secret_id_len);
   if (res != TEEC_SUCCESS) {
      printf("FAIL: PQC_KemEncap returned 0x%x\n", res);
      return failures + 1;
   }
   print_hex("ciphertext", ctext, ctext_len);
   print_hex_full("secret id (encap side)", encap_secret_id,
		  encap_secret_id_len);

   printf("PQC_KemGetKey(encap secret id, kek=\"%s\")\n", TEEC_PQC_KEK_NAME);
   res = PQC_KemGetKey(sess, encap_secret_id, encap_secret_id_len,
		       TEEC_PQC_KEK_NAME, strlen(TEEC_PQC_KEK_NAME),
		       encap_secret_enc, &encap_secret_enc_len);
   if (res != TEEC_SUCCESS) {
      printf("FAIL: PQC_KemGetKey (encap side) returned 0x%x\n", res);
      return failures + 1;
   }
   print_hex_full("secret, encrypted (encap side)", encap_secret_enc,
		  encap_secret_enc_len);

   /*
    * The secret has been read - free it now rather than leaving it
    * persisted indefinitely. PQC_KemDeleteKey isn't limited to key_id:
    * secret_id lives in the same flat namespace, so the same call works.
    */
   printf("PQC_KemDeleteKey(encap secret id)\n");
   res = PQC_KemDeleteKey(sess, encap_secret_id, encap_secret_id_len);
   if (res != TEEC_SUCCESS) {
      printf("FAIL: PQC_KemDeleteKey (encap secret) returned 0x%x\n", res);
      failures++;
   }

   printf("PQC_KemDecap\n");
   res = PQC_KemDecap(sess, v->key_id, strlen(v->key_id), ctext, ctext_len,
		      decap_secret_id, &decap_secret_id_len);
   if (res != TEEC_SUCCESS) {
      printf("FAIL: PQC_KemDecap returned 0x%x\n", res);
      return failures + 1;
   }
   print_hex_full("secret id (decap side)", decap_secret_id,
		  decap_secret_id_len);

   printf("PQC_KemGetKey(decap secret id, kek=\"%s\")\n", TEEC_PQC_KEK_NAME);
   res = PQC_KemGetKey(sess, decap_secret_id, decap_secret_id_len,
		       TEEC_PQC_KEK_NAME, strlen(TEEC_PQC_KEK_NAME),
		       decap_secret_enc, &decap_secret_enc_len);
   if (res != TEEC_SUCCESS) {
      printf("FAIL: PQC_KemGetKey (decap side) returned 0x%x\n", res);
      return failures + 1;
   }
   print_hex_full("secret, encrypted (decap side)", decap_secret_enc,
		  decap_secret_enc_len);

   printf("PQC_KemDeleteKey(decap secret id)\n");
   res = PQC_KemDeleteKey(sess, decap_secret_id, decap_secret_id_len);
   if (res != TEEC_SUCCESS) {
      printf("FAIL: PQC_KemDeleteKey (decap secret) returned 0x%x\n", res);
      failures++;
   }

   printf("Compare encrypted secrets (encap side vs decap side)\n");
   if (encap_secret_enc_len == decap_secret_enc_len &&
       memcmp(encap_secret_enc, decap_secret_enc, encap_secret_enc_len) == 0) {
      printf("PASS: secrets MATCH\n");
   } else {
      printf("FAIL: secrets DO NOT MATCH - ENCAP/DECAP round trip is "
	     "broken\n");
      failures++;
   }

   printf("PQC_KemDeleteKey\n");
   res = PQC_KemDeleteKey(sess, v->key_id, strlen(v->key_id));
   if (res != TEEC_SUCCESS) {
      printf("FAIL: PQC_KemDeleteKey returned 0x%x\n", res);
      failures++;
   } else {
      /*
       * Re-run GenKey with the same key_id: GENKEY fails with
       * TEE_ERROR_BAD_STATE ("key ID already in use") if an object is
       * still there, so this only succeeds if DeleteKey actually freed
       * the persisted object.
       */
      printf("PQC_KemGenKey (post-delete, expect success)\n");
      pubkey_len = sizeof(pubkey);
      res = PQC_KemGenKey(sess, v->variant, v->key_id, strlen(v->key_id),
			  pubkey, &pubkey_len);
      if (res == TEEC_SUCCESS) {
	 printf("PASS: key_id reusable after delete\n");

	 /*
	  * Clean up this second key too, so a later re-run of this test
	  * program doesn't fail GenKey on "key ID already in use".
	  */
	 res = PQC_KemDeleteKey(sess, v->key_id, strlen(v->key_id));
	 if (res != TEEC_SUCCESS) {
	    printf("FAIL: cleanup PQC_KemDeleteKey returned 0x%x\n", res);
	    failures++;
	 }
      } else {
	 printf("FAIL: PQC_KemGenKey after delete returned 0x%x (expected "
		"success - DeleteKey may not have freed the object)\n", res);
	 failures++;
      }
   }

   printf("%s: %s\n\n", v->name, failures ? "FAILED" : "PASSED");
   return failures;
}

/*
 * Full ML-DSA round trip (GenKey -> Sign -> Verify genuine -> Verify
 * tampered) for one variant. Buffers are sized for the largest variant
 * (ML-DSA-87) and reused across all three.
 */
static int test_ml_dsa_variant(TEEC_Session *sess,
			       const struct dsa_variant_info *v)
{
   static const char msg[] = "ML-DSA test message";
   uint8_t pubkey[TA_PQC_ML_DSA_87_PUBKEY_BYTES];
   size_t pubkey_len = sizeof(pubkey);
   uint8_t sig[TA_PQC_ML_DSA_87_SIG_BYTES];
   size_t sig_len = sizeof(sig);
   uint8_t msg_tampered[sizeof(msg)];
   uint32_t valid = 0;
   TEEC_Result res;
   int failures = 0;

   printf("---- %s (key_id=\"%s\") ----\n", v->name, v->key_id);

   printf("PQC_DsaGenKey\n");
   res = PQC_DsaGenKey(sess, v->variant, v->key_id, strlen(v->key_id),
		       pubkey, &pubkey_len);
   if (res != TEEC_SUCCESS) {
      printf("FAIL: PQC_DsaGenKey returned 0x%x\n", res);
      return failures + 1;
   }
   print_hex("public key", pubkey, pubkey_len);

   printf("PQC_DsaSign(\"%s\")\n", msg);
   res = PQC_DsaSign(sess, v->key_id, strlen(v->key_id), msg, strlen(msg),
		     sig, &sig_len);
   if (res != TEEC_SUCCESS) {
      printf("FAIL: PQC_DsaSign returned 0x%x\n", res);
      return failures + 1;
   }
   print_hex("signature", sig, sig_len);

   printf("PQC_DsaVerify (genuine message/signature, expect valid)\n");
   res = PQC_DsaVerify(sess, v->variant, pubkey, pubkey_len, msg,
		       strlen(msg), sig, sig_len, &valid);
   if (res != TEEC_SUCCESS) {
      printf("FAIL: PQC_DsaVerify returned 0x%x\n", res);
      return failures + 1;
   }
   if (valid) {
      printf("PASS: signature verified valid, as expected\n");
   } else {
      printf("FAIL: genuine signature reported INVALID\n");
      failures++;
   }

   printf("PQC_DsaVerify (tampered message, expect invalid)\n");
   memcpy(msg_tampered, msg, sizeof(msg));
   msg_tampered[0] ^= 0xff;
   res = PQC_DsaVerify(sess, v->variant, pubkey, pubkey_len, msg_tampered,
		       strlen(msg), sig, sig_len, &valid);
   if (res != TEEC_SUCCESS) {
      printf("FAIL: PQC_DsaVerify returned 0x%x\n", res);
      return failures + 1;
   }
   if (!valid) {
      printf("PASS: tampered message correctly reported invalid\n");
   } else {
      printf("FAIL: tampered message reported VALID - verify is broken\n");
      failures++;
   }

   printf("PQC_DsaDeleteKey\n");
   res = PQC_DsaDeleteKey(sess, v->key_id, strlen(v->key_id));
   if (res != TEEC_SUCCESS) {
      printf("FAIL: PQC_DsaDeleteKey returned 0x%x\n", res);
      failures++;
   } else {
      /*
       * Re-run GenKey with the same key_id: GENKEY fails with
       * TEE_ERROR_BAD_STATE ("key ID already in use") if an object is
       * still there, so this only succeeds if DeleteKey actually freed
       * the persisted object.
       */
      printf("PQC_DsaGenKey (post-delete, expect success)\n");
      pubkey_len = sizeof(pubkey);
      res = PQC_DsaGenKey(sess, v->variant, v->key_id, strlen(v->key_id),
			  pubkey, &pubkey_len);
      if (res == TEEC_SUCCESS) {
	 printf("PASS: key_id reusable after delete\n");

	 /*
	  * Clean up this second key too, so a later re-run of this test
	  * program doesn't fail GenKey on "key ID already in use".
	  */
	 res = PQC_DsaDeleteKey(sess, v->key_id, strlen(v->key_id));
	 if (res != TEEC_SUCCESS) {
	    printf("FAIL: cleanup PQC_DsaDeleteKey returned 0x%x\n", res);
	    failures++;
	 }
      } else {
	 printf("FAIL: PQC_DsaGenKey after delete returned 0x%x (expected "
		"success - DeleteKey may not have freed the object)\n", res);
	 failures++;
      }
   }

   printf("%s: %s\n\n", v->name, failures ? "FAILED" : "PASSED");
   return failures;
}

int main(int argc, char *argv[])
{
   TEEC_Result res;
   TEEC_Context ctx;
   TEEC_Session sess;
   TEEC_UUID uuid = TA_PQC_UUID;
   uint32_t err_origin;
   int failures = 0;
   size_t i;

   (void)argc;
   (void)argv;

   res = TEEC_InitializeContext(NULL, &ctx);
   if (res != TEEC_SUCCESS)
      errx(1, "TEEC_InitializeContext failed with code 0x%x", res);

   res = TEEC_OpenSession(&ctx, &sess, &uuid, TEEC_LOGIN_PUBLIC, NULL, NULL,
			  &err_origin);
   if (res != TEEC_SUCCESS)
      errx(1, "TEEC_OpenSession failed with code 0x%x origin 0x%x",
	   res, err_origin);

   printf("==== ML-KEM: all variants ====\n\n");
   for (i = 0; i < ARRAY_SIZE(kem_tests); i++)
      failures += test_ml_kem_variant(&sess, &kem_tests[i]);

   printf("==== ML-DSA: all variants ====\n\n");
   for (i = 0; i < ARRAY_SIZE(dsa_tests); i++)
      failures += test_ml_dsa_variant(&sess, &dsa_tests[i]);

   TEEC_CloseSession(&sess);
   TEEC_FinalizeContext(&ctx);

   if (failures) {
      printf("RESULT: %d check(s) FAILED\n", failures);
      return 1;
   }

   printf("RESULT: all checks PASSED\n");
   return 0;
}
