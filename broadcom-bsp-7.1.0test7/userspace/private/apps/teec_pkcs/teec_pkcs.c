/******************************************************************************
 *
 * <:copyright-BRCM:2023:proprietary:standard
 * 
 *    Copyright (c) 2023 Broadcom 
 *    All Rights Reserved
 * 
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 * 
 *  Except as expressly set forth in the Authorized License,
 * 
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 * 
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 * 
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 *****************************************************************************/

#include <err.h>
#include <inttypes.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <tee_client_api.h>
#include <pkcs11.h>

char plain_text[32] = {1,2,3,4,5,6,7,8,9,0,1,2,3,4,5,6,7,8,9,0,1,2,3,4,5,6,7,8,9,0,1,2};
char cipher_text[64];
char decrypt_text[64];
char iv[16] = {0};

#define KEY_LABEL "my_aes_key"
int main(int argc, char *argv[])
{
	int len;
	CK_RV rv;
	CK_ULONG key_found;
	CK_ULONG p11_num_slots;
	CK_TOKEN_INFO tokenInfo;
	const char *tokenPin = "topsecret";
	const char *tokenLabel  = "TOKEN_1";
	CK_SESSION_HANDLE session;
	CK_OBJECT_HANDLE keyHandle;
	CK_ULONG cipher_len = sizeof(cipher_text);
	CK_ULONG decrypt_len = sizeof(decrypt_text);
	CK_ULONG final_len = 0;
	CK_MECHANISM crypto_mech = {CKM_AES_CBC, iv, sizeof(iv)};
	CK_ATTRIBUTE keyFind[] = {
	  {CKA_CLASS,	&(CK_OBJECT_CLASS){CKO_SECRET_KEY},	sizeof(CK_OBJECT_CLASS)},
	  {CKA_LABEL,	KEY_LABEL,				strlen(KEY_LABEL)}
	};

	if ((rv = C_Initialize(NULL))) {
		printf("Failed to initialize PKCS [%08lX]\n", rv);
		goto exit;
	}

	if ((rv = C_GetSlotList(CK_TRUE, NULL, &p11_num_slots))) {
		printf("Failed to obtain slot info [%08lX]\n", rv);
		goto exit;
	}

	if ((rv = C_GetTokenInfo(0, &tokenInfo))){
		printf("Failed to obtain token info [%08lX]\n", rv);
		goto exit;
	}

	len = sizeof(tokenLabel);
	if (memcmp(tokenInfo.label, tokenLabel, len)) {
		printf("Initializing token\n");
		if ((rv = C_InitToken(0, (CK_UTF8CHAR_PTR)tokenPin,
				      strlen(tokenPin),
				      (CK_UTF8CHAR_PTR)tokenLabel))){
		  printf("Failed to initialize token on slot [%08lX]\n", rv);
		  goto exit;
		}
	}

	if ((rv = C_OpenSession(0, CKF_SERIAL_SESSION| CKF_RW_SESSION,
				NULL, NULL, &session))) {
		printf("Failed to open a session [%08lX]\n", rv);
		goto exit;
	}

	/* Login to the token */
	if ((rv = C_Login(session, CKU_SO, (CK_UTF8CHAR_PTR)tokenPin, strlen(tokenPin)))){
		printf("Failed to access token [%08lX]\n", rv);
		goto out;
	}

	/* Look for stored token */
	C_FindObjectsInit(session, keyFind, sizeof(keyFind)/sizeof(CK_ATTRIBUTE));
	C_FindObjects(session, &keyHandle, 1, &key_found);
	C_FindObjectsFinal(session);

	if(key_found) {
		printf("Using stored key\n");
	} else {
		CK_MECHANISM mechanism = {CKM_AES_KEY_GEN, NULL, 0};
		CK_ATTRIBUTE keyTemplate[] = {
		  {CKA_LABEL,		KEY_LABEL,				strlen(KEY_LABEL)},
		  {CKA_CLASS,		&(CK_OBJECT_CLASS){CKO_SECRET_KEY},	sizeof(CK_OBJECT_CLASS)},
		  {CKA_KEY_TYPE,	&(CK_KEY_TYPE){CKK_AES},		sizeof(CK_KEY_TYPE)},
		  {CKA_VALUE_LEN,	&(CK_ULONG){16},			sizeof(CK_ULONG)},
		  {CKA_TOKEN,		&(CK_BBOOL){CK_TRUE},			sizeof(CK_BBOOL)},
		  {CKA_ENCRYPT,		&(CK_BBOOL){CK_TRUE},			sizeof(CK_BBOOL)},
		  {CKA_DECRYPT,		&(CK_BBOOL){CK_TRUE},			sizeof(CK_BBOOL)},
		  {CKA_WRAP,		&(CK_BBOOL){CK_TRUE},			sizeof(CK_BBOOL)},
		  {CKA_UNWRAP,		&(CK_BBOOL){CK_TRUE},			sizeof(CK_BBOOL)},
		  {CKA_SENSITIVE,	&(CK_BBOOL){CK_TRUE},			sizeof(CK_BBOOL)},
		};

		if ((rv = C_GenerateKey(session, &mechanism,
					keyTemplate, sizeof(keyTemplate)/sizeof(CK_ATTRIBUTE),
					&keyHandle))) {
			printf("Failed to generate key [%08lX]\n", rv);
			goto out;
		}
		printf("Generated new key\n");
	}

	/* Start encrypt */
	if ((rv = C_EncryptInit(session, &crypto_mech, keyHandle))) {
		printf("Failed to initialize crypto engine [%08lX]\n", rv);
		goto out;
	}

	if ((rv = C_EncryptUpdate(session,
				  (CK_BYTE_PTR)plain_text, sizeof(plain_text),
				  (CK_BYTE_PTR)cipher_text, &cipher_len))) {
		printf("Failed to encrypt [%08lX]\n", rv);
		goto out;
	}

	final_len = sizeof(cipher_text) - cipher_len;
	if ((rv = C_EncryptFinal(session, (CK_BYTE_PTR)&cipher_text[cipher_len], &final_len))) {
		printf("Failed to finalize encrypt [%08lX]\n", rv);
		goto out;
	}

	/* Start decrypt */
	if ((rv = C_DecryptInit(session, &crypto_mech, keyHandle))) {
		printf("Failed to initialize crypto engine [%08lX]\n", rv);
		goto out;
	}

	cipher_len = cipher_len + final_len;
	if ((rv = C_DecryptUpdate(session,
				  (CK_BYTE_PTR)cipher_text, cipher_len,
				  (CK_BYTE_PTR)decrypt_text, &decrypt_len))) {
		printf("Failed to decrypt [%08lX]\n", rv);
		goto out;
	}

	final_len = sizeof(decrypt_text) - decrypt_len;
	if ((rv = C_DecryptFinal(session, (CK_BYTE_PTR)&decrypt_text[decrypt_len], &final_len))){
		printf("Failed to finalize decrypt [%08lX]\n", rv);
		goto out;
	}

	if (memcmp(plain_text, decrypt_text, decrypt_len + final_len))
		printf("Failed to do symmetric crypto operation\n");

out:
	C_CloseSession(session);

exit:
	C_Finalize(NULL);
	return 0;
}

