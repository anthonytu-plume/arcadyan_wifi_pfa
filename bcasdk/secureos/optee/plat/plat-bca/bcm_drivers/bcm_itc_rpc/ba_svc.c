/*
 * <:copyright-BRCM:2025:DUAL/GPL:standard
 *
 *    Copyright (c) 2025 Broadcom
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

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <trace.h>
#include <util.h>
#include <mm/core_mmu.h>
#include <mm/core_memprot.h>
#include <kernel/cache_helpers.h>
#include <platform_config.h>
#include <kernel/user_access.h>

#include "itc_rpc.h"
#include "ba_svc.h"

/**
 * struct sec_export_secret_descriptor - Secure Key Store Export Request Descriptor
 *
 * @key_name_hint: Key Name Hint
 * @data_dst_addr: Address of the Destination Buffer
 * @data_size: Size of the Destination Buffer
 */
 struct sec_export_secret_descriptor {
    uint32_t key_name_hint;
    uint64_t data_dst_addr;
    uint32_t data_size;
} __attribute__ ((packed));

#define RPC_SERVICE_VER_BA_SVC_SEC_GET_SECRET   0

#define BA_SVC_RPC_REQUEST_TIMEOUT	3 /* sec */

typedef uint8_t(*get_retcode_t)(rpc_msg *);

/* BA service helpers */
static inline int ba_svc_request(rpc_msg *msg, get_retcode_t cb)
{
	int rc = 0;
	rc = rpc_send_request_timeout(RPC_TUNNEL_OPTEE_SMC_SEC,
		msg, BA_SVC_RPC_REQUEST_TIMEOUT);
	if (rc) 
	{
		EMSG("ba_svc: rpc_send_request failure (%d)", rc);
		rpc_dump_msg(msg);
		goto done;
	}
	if (cb)
    {
        rc = cb(msg);
        if (rc)
            EMSG("%s:%d : ERROR: rpc_send_request failure (%d)",__FUNCTION__,__LINE__, rc);
    }

done:
	return rc;
}

#define KS_KEY_NAME_HINT_BYTES 4

static int bcm_sec_smc_key_id_str_2_num(const char *str, uint32_t *num)
{
    if (KS_KEY_NAME_HINT_BYTES != strlen(str)) {
        return -1;
    }

    ((uint8_t *)num)[0] = str[3];
    ((uint8_t *)num)[1] = str[2];
    ((uint8_t *)num)[2] = str[1];
    ((uint8_t *)num)[3] = str[0];

    return 0;
}

int bcm_rpc_sec_get_secret(uint8_t *dst, size_t *size, const uint8_t *key)
{
    int ret = TEE_ERROR_GENERIC;
    struct sec_export_secret_descriptor __attribute__((aligned(8))) export_secret_desc = {0};
    uint32_t key_name_hint = 0;
    paddr_t paddr;
    rpc_msg msg;

    if (0 == dst || 0 == size || 0 == key) {
        EMSG("%s:%d : ERROR: Invalid parameters", __FUNCTION__, __LINE__);
        return TEE_ERROR_BAD_PARAMETERS;
    }

    if (bcm_sec_smc_key_id_str_2_num((const char *)key, &key_name_hint)) {
        EMSG("%s:%d : ERROR: bad key name hint", __FUNCTION__, __LINE__);
        return TEE_ERROR_BAD_PARAMETERS;
    }
    export_secret_desc.key_name_hint = key_name_hint;

    paddr = virt_to_phys(dst);
    if (!paddr) {
        EMSG("%s:%d : ERROR: Failed to get physical address", __FUNCTION__, __LINE__);
        return TEE_ERROR_GENERIC;
    }

    export_secret_desc.data_dst_addr = (uint64_t)paddr;
    export_secret_desc.data_size = *size;

    paddr = virt_to_phys(&export_secret_desc);
    if (!paddr) {
        EMSG("%s:%d : ERROR: Failed to get descriptor physical address",
             __FUNCTION__, __LINE__);
        return TEE_ERROR_GENERIC;
    }

    rpc_msg_init(&msg, RPC_SERVICE_BA, BA_SVC_SEC_GET_KEY, RPC_SERVICE_VER_BA_SVC_SEC_GET_SECRET, 0, 0, 0);
    msg.data[0] = 0;
    msg.data[1] = (uint32_t)paddr;
    msg.data[2] = sizeof(export_secret_desc);

    dcache_clean_range(&export_secret_desc, sizeof(export_secret_desc));
    dcache_clean_range(dst, *size);

    ret = ba_svc_request(&msg, NULL);
    if (ret) {
        EMSG("%s:%d : ERROR: ba_svc_request", __FUNCTION__, __LINE__);
        return ret;
    }

    dcache_inv_range(dst, *size);

    if (msg.data[0]) {
        EMSG("%s:%d : ERROR: Secure Service API return error 0x%X", __FUNCTION__, __LINE__, msg.data[0]);
        return msg.data[0];
    }

    if (msg.data[2] > *size) {
        EMSG("%s:%d : ERROR: Secure Service API return data size is greater than the destination buffer size", __FUNCTION__, __LINE__);
        return TEE_ERROR_BAD_PARAMETERS;
    }

    *size = msg.data[2];

    return TEE_SUCCESS;
}
