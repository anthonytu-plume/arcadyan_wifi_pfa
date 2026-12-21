/***********************************************************************
 *
 *  Copyright (c) 2023 Broadcom
 *  All Rights Reserved
 *
 <:label-BRCM:2023:proprietary:standard

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <err.h>
#include <tee_client_api.h>


#define TEEC_OPERATION_INITIALIZER { 0 }

/* This UUID is generated with the ITU-T UUID generator at
   http://www.itu.int/ITU-T/asn1/uuid.html */
#define TA_SOTP_SERVICE_UUID \
		{ 0xd3df7b18, 0x4c02, 0x4051,  \
		{ 0xb8, 0x65, 0xe3, 0x19, 0x34, 0x35, 0x3e, 0xfd } }
#define TA_NAME					"SOTP-SERVICE"
#define SOTP_SERVICE_LOCK_COMMAND 		0x1
#define SOTP_SERVICE_WRITE_COMMAND 		0x2
#define SOTP_SERVICE_READ_COMMAND 		0x3

#define SOTP_SER_FLAGS_GENERATE			0x00000001
#define SOTP_SER_FLAGS_WRITE_LOCK		0x00000002
#define SOTP_SER_FLAGS_READ_LOCK		0x00000004
#define SOTP_SER_FLAGS_SKIP_ECC			0x00000008

#define SOTP_SERVICE_DATA_BUF_SIZE		512

#define FILE_NAME_LEN				256

#define MAX_NUM_CHARS        			64
#define MAX_NUM_CHARS_INDEX  			(MAX_NUM_CHARS - 1)
#define MAX_DEC_VAL          			127
#define PUBLIC_KEY_MAX_SIZE  			294

#define BRCM_ASN1_INTEGER			0x02
#define BRCM_ASN1_BIT_STRING			0x03
#define BRCM_ASN1_OCTET_STRING			0x04
#define BRCM_ASN1_OID				0x06
#define SOTP_PROG_PARSE_FAIL  			-10

#define CUSTOMER_ID_ABDEV			0x90000001
#define CUSTOMER_ID_ABPROD			0x60000001
#define MODE_STRING_LEN				8

typedef enum {
	TA_CMD_SOTP_SERVICE_INIT = 0,
	TA_CMD_SOTP_SERVICE_READ,
	TA_CMD_SOTP_SERVICE_WRITE,
	TA_CMD_SOTP_SERVICE_LOCK,
} ta_cmd_sotp_service;

typedef enum {
  SOTP_SER_OK,
  SOTP_SER_ROW_EMPTY,
  SOTP_SER_ROW_VALID,
  SOTP_SER_NOT_SUPPORTED = 11,
  SOTP_SER_ACCESS_ERROR,
  SOTP_SER_INVALID_COMMAND,
  SOTP_SER_INVALID_ROW_ADDR,
  SOTP_SER_INVALID_NUM_OF_ROWS,
  SOTP_SER_INVALID_FLAGS,
  SOTP_SER_INIT_ERROR,
  SOTP_SER_VERIFY_DATA_ERROR = 120,
  SOTP_SER_VERIFY_CRC_ERROR,
  SOTP_SER_VERIFY_ECC_ERROR,
  SOTP_SER_WRITE_DATA_ERROR = 130,
  SOTP_SER_WRITE_ECC_ERROR,
  SOTP_SER_WRITE_CRC_ERROR,
  SOTP_SER_WRITE_GEN_ERROR,
  SOTP_SER_LOCK_ERROR = 140,
  SOTP_SER_INVALID_RET_VAL_ADDR,
  SOTP_SER_ROW_READ_ERROR,
  SOTP_SER_KEY_READ_ERROR,
  SOTP_SER_KEY_WRITE_ERROR,
  SOTP_SER_DAUTH_CREATE_ERROR,
  SOTP_SER_DAUTH_UPDATE_ERROR,
  SOTP_SER_CUST_ID_UPDATE_ERROR,
  SOTP_SER_DEV_STATUS_UPDATE_ERROR,
  SOTP_SER_SBL_CONFIG_UPDATE_ERROR,
  SOTP_SER_INVALID_ARGS,
  SOTP_SER_CUST_CONFIG_UPDATE_ERROR,
} SOTP_SER_STATUS;

typedef enum {
  SOTP_CRC_STATUS_OK,
  SOTP_CRC_STATUS_INVALID_ROW,
  SOTP_CRC_STATUS_ERROR
} SOTP_CRC_STATUS;

typedef struct {
  TEEC_Session *session;
  uint32_t command;
  uint32_t row_addr;
  uint32_t num_of_rows;
  uint32_t flags;
  uint32_t sbl_config;
  uint32_t cust_config;
  uint32_t cust_id;
  uint8_t *pub_key_mod;
  uint32_t pub_key_mod_len;
  TEEC_SharedMemory *in_shm;
  int ret_val;
} sotp_ser_args_t;

static TEEC_SharedMemory in_shm = {
	.flags = TEEC_MEM_INPUT | TEEC_MEM_OUTPUT
};

//static TEEC_SharedMemory out_shm = {
//	.flags = TEEC_MEM_INPUT | TEEC_MEM_OUTPUT
//};

const TEEC_UUID sotp_ser_ta_uuid = TA_SOTP_SERVICE_UUID;

//static void dump_val(uint8_t *buf, int size)
//{
//	int i = 0;
//	do {
//		printf("%02X", buf[i]);
//		if ((i%32) == 0)
//			printf("\n");
//	} while (++i < size);
//	printf("\n");
//}

static int read_key_file(char *key_file, int key_len, uint32_t *key_read,
			int start_row)
{
	FILE *key_fd;
	int rows = 0;
	char c;
	int i = 0;
	int key_size = 0;

	printf("Attempting to open key file:%s\n", key_file);
	key_fd = fopen(key_file, "rb");
	if (key_fd == NULL)
	{
		printf("opening key file (%s) failed!", key_file);
		goto end_read;
	}

	rows = key_len >> 2;

	for (i = rows - 1; i >= 0; i--)
	{
		/* First row stores the 32 LSB */
		key_size = fscanf(key_fd, "%08X", &(key_read[i]));
		if (key_size != 1)
		{
			printf("Read Key file failed! (row %d)\n", rows - i - 1);
			rows = 0;
			goto end_read;
		}
		printf("%08X", key_read[i]);
	}
	printf("\n");

	printf("key size:%d\n", key_size);
	for (i = 0; i < rows; i++)
		printf("Read_Key[%d]:0x%x\n", i, key_read[i]);


	printf("program key (%d bits) starting from row %d\n",
							key_len * 8, start_row);
	printf("Are you sure to WRITE to OTP (CANNOT be undone!) (N/y) ?\n");
	c = getchar();
	if ((c != 'Y') && (c != 'y'))
	{
		printf("Abort writing to OTP!\n");
		rows = 0;
	}

end_read:
	if (key_fd)
		fclose(key_fd);
	return rows;
}

static TEEC_Result alloc_shm(TEEC_Context *ctx, TEEC_SharedMemory *shm,
			     size_t sz)
{
	TEEC_Result res;

	shm->buffer = NULL;
	shm->size = sz;

	res = TEEC_AllocateSharedMemory(ctx, shm);
	if (res != TEEC_SUCCESS) {
		fprintf(stderr, "TEEC_AllocateSharedMemory API failed\n");
		return res;
	}
/*
	if (!in_place) {
		out_shm.buffer = NULL;
		out_shm.size = sz;
		res = TEEC_AllocateSharedMemory(&ctx, &out_shm);
	}
*/
	return res;
}

static void free_shm(TEEC_SharedMemory *shm)
{
	TEEC_ReleaseSharedMemory(shm);
}

static TEEC_Result sotp_ser_func(sotp_ser_args_t *args)
{
	TEEC_Result res;
	TEEC_Operation op = TEEC_OPERATION_INITIALIZER;
	uint32_t ret_orig;
	TEEC_Session *session = args->session;
	int i=0;

	switch(args->command) {
	case	TA_CMD_SOTP_SERVICE_INIT:
		res = TEEC_InvokeCommand(session, TA_CMD_SOTP_SERVICE_INIT,
						NULL, &ret_orig);
		break;
	case	TA_CMD_SOTP_SERVICE_READ:
		op.params[0].value.a = args->row_addr;
		op.params[0].value.b = args->num_of_rows;
		op.params[1].memref.parent = args->in_shm;
		op.params[1].memref.offset = 0;
		op.params[1].memref.size = args->in_shm->size;
		op.params[2].value.a = args->flags;
		printf("SOTP_READ mem size %zu\n", args->in_shm->size);
		op.paramTypes = TEEC_PARAM_TYPES(TEEC_VALUE_INPUT,
					TEEC_MEMREF_PARTIAL_INOUT,
					TEEC_VALUE_INPUT,
					TEEC_VALUE_OUTPUT);
		res = TEEC_InvokeCommand(session, TA_CMD_SOTP_SERVICE_READ,
						&op, &ret_orig);
		printf("SOTP Service (Read) ret:%x\n", op.params[2].value.a);
		for( i=0; i< args->num_of_rows; i++ )
		{
			printf("	Row[%d]: 0x%08x\n", 
				args->row_addr + i,
	                        (unsigned int)*((uint32_t*)(args->in_shm->buffer) + i));
		}
		break;
	case 	TA_CMD_SOTP_SERVICE_WRITE:
		op.params[0].value.a = args->row_addr;
		op.params[0].value.b = args->num_of_rows;
		op.params[1].memref.parent = args->in_shm;
		op.params[1].memref.offset = 0;
		op.params[1].memref.size = args->in_shm->size;
		op.params[2].value.a = args->flags;
		op.paramTypes = TEEC_PARAM_TYPES(TEEC_VALUE_INPUT,
					TEEC_MEMREF_PARTIAL_INOUT,
					TEEC_VALUE_INPUT,
					TEEC_VALUE_OUTPUT);
		res = TEEC_InvokeCommand(session, TA_CMD_SOTP_SERVICE_WRITE,
						&op, &ret_orig);
		printf("SOTP Service (Write) ret:%x\n", op.params[3].value.a);
		break;

	case 	TA_CMD_SOTP_SERVICE_LOCK:
		op.params[0].value.a = args->row_addr;
		op.params[0].value.b = args->num_of_rows;
		op.params[1].value.a = args->flags;
		op.paramTypes = TEEC_PARAM_TYPES(TEEC_VALUE_INPUT,
						TEEC_VALUE_INPUT,
						TEEC_VALUE_OUTPUT,
						TEEC_NONE);
		res = TEEC_InvokeCommand(session, TA_CMD_SOTP_SERVICE_LOCK,
						&op, &ret_orig);
		printf("SOTP Service (LOCK) ret:%x\n", op.params[2].value.a);
		break;
	default:
		errx(1, "Invalid SOTP SERVICE command\n");
		res = TEEC_ERROR_NOT_SUPPORTED;
	}

	if (res != TEEC_SUCCESS)
		errx(1, "SOTP SERVICE operation failed\n");

	return (res);

}

static void print_usage()
{
	printf("\nUsage:\n");
	printf("=======\n");
	printf("Read cmd:: \n");
	printf("    teec_sotp read -n <num of rows> -s <row start address> <flags>\n");
	printf("       flags: -f -> ignore ecc\n");
	printf("\n");
	printf("Write cmd(using key file) :: \n");
	printf("    teec_sotp write -k <key file> -s <row start address> <flags>\n");
	printf("       flags: -p -> apply writelock, -r -> apply readlock\n");
	printf("       Note : -Key file must contain ascii hex representation of 256bit key\n");
	printf("              -For smaller keys pad MSB with '0' till 256bit size is reached. \n");
	printf("              -First 4 bytes of keyfile represent the 32 LSB\n");
	printf("\n");
	printf("Write cmd(single row value) :: \n");
	printf("    teec_sotp write -d <32-bit data> -s <row start address> <flags>\n");
	printf("       flags: -p -> apply writelock, -r -> apply readlock, -f -> ignore ecc\n");
	printf("\n");
	printf("Lock cmd:: \n");
	printf("    teec_sotp lock -n <num of rows> -s <row address> <flags>\n");
	printf("       flags: -p -> apply writelock, -r -> apply readlock\n");
	printf("       Note : -Locks are aligned to region boundaries. There are 4 rows in a region\n");
	printf("\n");
}

int main(int argc, char *argv[])
{

	int c;
	int otp_row, read_rows, rows = 1;
	int flags = 0;
	char *p;
	int options = 0;
	sotp_ser_args_t sotp_ser_args;
	TEEC_Result res;
	TEEC_Context ctx;
	TEEC_Session session = {0};
	TEEC_Operation op = TEEC_OPERATION_INITIALIZER;
	uint32_t ret_orig;
	uint32_t write_data;
	uint32_t *data_ptr;
	size_t key_len = 32;
	char key_file[FILE_NAME_LEN];
	bool data_file = false;
	bool read_lock = false;
	bool prog_lock = false;
	bool skip_ecc = false;

	if(argc < 2)
	{
		printf("%s: too few parameters!\n", TA_NAME);
		print_usage();
		return 0;
	}

	p = argv[1];

	if (strcmp(p, "read") == 0)
		options = SOTP_SERVICE_READ_COMMAND;
	else if (strcmp(p, "write") == 0)
		options = SOTP_SERVICE_WRITE_COMMAND;
	else if (strcmp(p, "lock") == 0)
		options = SOTP_SERVICE_LOCK_COMMAND;
	else
		print_usage();

	while((c = getopt(argc, argv, "d:h:k:s:n:l:fcgrp")) != -1) {
		switch (c) {

		case 'n':
			sscanf(optarg, "%d", &rows);
			break;

		case 's':
			sscanf(optarg, "%d", &otp_row);
			break;

		case 'd':
			sscanf(optarg, "%x", &write_data);
			printf("Input data:%x\n", write_data);
			break;

		case 'r':
			read_lock = true;
			break;

		case 'p':
			prog_lock = true;
			break;

		case 'f':
			skip_ecc = true;
			break;

		case 'k':
			if(argc < 2)
			{
				printf("write key too few parameters!\n");
				print_usage();
				return -1;
			}
			strncpy(key_file, optarg, FILE_NAME_LEN);
			key_file[FILE_NAME_LEN-1] = '\0';
			data_file = true;
			break;

		case 'h':
			print_usage();
			break;
		}
	}

	res = TEEC_InitializeContext(NULL, &ctx);
	if (res != TEEC_SUCCESS) {
		errx(1, "TEEC_InitializeContext failed with code 0x%x", res);
		goto end_ctx;
	}

	res = TEEC_OpenSession(&ctx, &session, &sotp_ser_ta_uuid,
				TEEC_LOGIN_PUBLIC, NULL, &op, &ret_orig);
	if (res != TEEC_SUCCESS) {
		errx(1, "SOTP SERVICE open session failed\n");
		goto end_ses;
	}

	res = alloc_shm(&ctx, &in_shm, SOTP_SERVICE_DATA_BUF_SIZE);
	if (res != TEEC_SUCCESS) {
		printf("Shared memory alloc failed\n");
		return 0;
	}

	memset(in_shm.buffer, 0, SOTP_SERVICE_DATA_BUF_SIZE);
	data_ptr = (uint32_t *)in_shm.buffer;
	sotp_ser_args.in_shm = &in_shm;

	sotp_ser_args.session = &session;
	sotp_ser_args.command = TA_CMD_SOTP_SERVICE_INIT;
	res = sotp_ser_func(&sotp_ser_args);
	if (res != TEEC_SUCCESS) {
		printf("SOTP_SERVICE Init command failed\n");
		goto end_ses;
	}

	switch (options) {
	case SOTP_SERVICE_READ_COMMAND:
		sotp_ser_args.command = TA_CMD_SOTP_SERVICE_READ;
		sotp_ser_args.row_addr = otp_row;
		sotp_ser_args.num_of_rows = rows;
		if (skip_ecc)
			flags = SOTP_SER_FLAGS_SKIP_ECC;
		sotp_ser_args.flags = flags;
		res = sotp_ser_func(&sotp_ser_args);
		if (res != TEEC_SUCCESS) {
			printf("SOTP_SERVICE Read command failed\n");
		}
		break;
	case SOTP_SERVICE_WRITE_COMMAND:
		if (data_file) {
			/* Writing a key, hardcode rows to 8 and skip ecc to 0 */
			rows = 8;
			skip_ecc = 0;
			read_rows = read_key_file(key_file, key_len, data_ptr, otp_row);
			if (read_rows != rows) {
				printf("Err::Exp and Read Rows do not \
						match. Abort write\n");
				goto end_ses;
			}
		} else {
			*data_ptr = write_data;
			rows = 1;
		}

		if (read_lock)
			flags = SOTP_SER_FLAGS_READ_LOCK;
		if (prog_lock)
			flags |= SOTP_SER_FLAGS_WRITE_LOCK;
		if (skip_ecc)
			flags |= SOTP_SER_FLAGS_SKIP_ECC;

		sotp_ser_args.command = TA_CMD_SOTP_SERVICE_WRITE;
		sotp_ser_args.row_addr = otp_row;
		sotp_ser_args.num_of_rows = rows;
		sotp_ser_args.flags = flags;
		res = sotp_ser_func(&sotp_ser_args);
		if (res != TEEC_SUCCESS) {
			printf("SOTP_SERVICE Write command failed\n");
		}
		break;

	case SOTP_SERVICE_LOCK_COMMAND:
		printf("Lock rows (%d-%d)\n", otp_row, (otp_row + rows));
		printf("Lock cannot be undone. continue (n/y) ?\n");
		c = getchar();
		if ((c != 'Y') && (c != 'y')) {
			printf("Setting Lock bits aborted\n");
		} else {
			if (read_lock)
				flags = SOTP_SER_FLAGS_READ_LOCK;
			if (prog_lock)
				flags |= SOTP_SER_FLAGS_WRITE_LOCK;

			if ((!read_lock) && (!prog_lock)) {
				printf("Invalid Lock flag specified. Error\n");
				goto end_ses;
			}
			sotp_ser_args.row_addr = otp_row;
			sotp_ser_args.num_of_rows = rows;
			sotp_ser_args.flags = flags;
			sotp_ser_args.command = TA_CMD_SOTP_SERVICE_LOCK;
			res = sotp_ser_func(&sotp_ser_args);
			printf("SOTP-PROG:: Lock Return:%d\n", res);
		}
		break;

		default:
			printf("Unknown SOTP prog command. Exit!!!\n");
	}
end_ses:
	TEEC_CloseSession(&session);
end_ctx:
	free_shm(&in_shm);
	TEEC_FinalizeContext(&ctx);
	printf("\n Exit SOTP SERVICE FUNC\n");
	return 0;
}
