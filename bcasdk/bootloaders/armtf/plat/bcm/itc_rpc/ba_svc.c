/* SPDX-License-Identifier: GPL-2.0+
 *
 * Copyright 2019 Broadcom Ltd.
 */
#include <debug.h>
#include <stdio.h>
#include <string.h>
#include <arch_helpers.h>
#include <plat/common/platform.h>
#include "itc_rpc.h"
#include "ba_svc.h"

#define BA_SVC_RPC_REQUEST_TIMEOUT	1 /* sec */

extern char *strncpy(char *dest, const char *src, size_t n);

/* BA service helpers */
static inline int ba_svc_request(rpc_msg *msg)
{
	int rc = 0;
	rc = rpc_send_request_timeout(RPC_TUNNEL_ARMTF_SMC_SEC,
		msg, BA_SVC_RPC_REQUEST_TIMEOUT);
	if (rc) {
		printf("ba_svc: rpc_send_request failure (%d)\n", rc);
		rpc_dump_msg(msg);
		goto done;
	}
	rc = ba_svc_msg_get_retcode(msg);
done:
	return rc;
}

static inline int ba_svc_message(rpc_msg *msg)
{
	int rc = 0;
	rc = rpc_send_message(RPC_TUNNEL_ARMTF_SMC_SEC, msg);
	if (rc) {
		printf("ba_svc: rpc_send_message failure (%d)\n", rc);
		rpc_dump_msg(msg);
	}
	return rc;
}

int ba_svc_boot_secondary(uint32_t cpu_mask, uint32_t vector)
{
	int rc = 0;
	rpc_msg msg;

	rpc_msg_init(&msg, RPC_SERVICE_BA, BA_SVC_BOOT_FROM_ADDR, 0, 0, 0, 0);
	msg.data[0] = 0;
	msg.data[1] = vector;
	msg.data[2] = cpu_mask;
	rc = ba_svc_message(&msg);
	return rc;
}

int ba_svc_core_shutdown(uint32_t core_id)
{
	int rc = 0;
	rpc_msg msg;

	rpc_msg_init(&msg, RPC_SERVICE_BA, BA_SVC_CORE_SHUT_DOWN, 0, 0, 0, 0);
	msg.data[0] = 0;
	msg.data[1] = 0;
	msg.data[2] = core_id;
	rc = ba_svc_message(&msg);
	return rc;
}

int ba_svc_enable_ddr_range_sec(uint64_t addr, uint32_t size)
{
	int rc = 0;
	rpc_msg msg;

	rpc_msg_init(&msg, RPC_SERVICE_BA, BA_SVC_DDR_RANGE_SEC, 0, 0, 0, 0);
	msg.data[0] = (uint32_t)(addr & 0xffffffff);
	msg.data[1] = (uint32_t)((addr >> 32) & 0xffffffff);
	msg.data[2] = size;
	rc = ba_svc_message(&msg);
	return rc;
}

int ba_svc_write_ctmr_reg(uint64_t addr, uint32_t val)
{
    int rc = 0;
    rpc_msg msg;

    rpc_msg_init(&msg, RPC_SERVICE_BA, BA_SVC_SET_CTMR_REG, 0, (uint32_t)addr, val, 0);
    rc = ba_svc_message(&msg);

    return rc;
}

uint32_t ba_svc_read_ctmr_reg(uint64_t addr)
{
    rpc_msg msg;

    rpc_msg_init(&msg, RPC_SERVICE_BA, BA_SVC_GET_CTMR_REG, 0, (uint32_t)addr, 0, 0);
    ba_svc_request(&msg);

	return msg.data[0];
}

#if defined (PLATFORM_FLAVOR_68375) || defined (PLATFORM_FLAVOR_68565) || defined (PLATFORM_FLAVOR_68565B0) || defined (PLATFORM_FLAVOR_68850)

#define MAX_SIZE 64 // 16 words

int ba_rng_get_rand(void* data, int size)
{
    int ret = 0;
    rpc_msg msg;
 	int cpu_idx = plat_my_core_pos();
    unsigned long buf_addr = SOTP_EXCHANGE_AREA_ADDR_START + (cpu_idx*MAX_SIZE);

    if(size > MAX_SIZE)
    {
        printf("%s:%d : ERROR: size exceed max\n",__FUNCTION__, __LINE__);
        return -1;
    }
	
    rpc_msg_init(&msg, RPC_SERVICE_BA, BA_SVC_RNG_GET_RAND, 0, 0, 0, 0);

    msg.data[0] = size;
    msg.data[1] = buf_addr;

    inv_dcache_range((uintptr_t)buf_addr, size);

    ret = ba_svc_request(&msg);
    if (ret)
    {
        printf("%s:%d : ERROR: ba_svc_request\n",__FUNCTION__, __LINE__);
        return -1;
    }
    memcpy(data, (void*)buf_addr, size);

    return 0;
}

#endif

/* BA service handlers */

