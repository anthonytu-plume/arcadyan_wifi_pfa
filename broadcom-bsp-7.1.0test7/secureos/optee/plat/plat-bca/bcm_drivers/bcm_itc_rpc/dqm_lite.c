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
#include <initcall.h>
#include <io.h>
#include <kernel/delay.h>
#include <kernel/spinlock.h>
#include <mm/core_memprot.h>
#include <platform_config.h>
#include <stdlib.h>
#include <string.h>
#include <trace.h>
#include <types_ext.h>
#include <util.h>
#include "dqm_lite.h"
#include <ba_svc.h>
#include "itc_rpc.h"
#include "itc_channel_defs.h"

struct dqm {
	uint64_t status;
	uint64_t data;
	uint16_t tkn_size;
};

struct dqm_device {
	int (*open)(int q_idx);
	uint32_t (*avl_tkn_space)(struct dqm *q);
	int num_q;
	struct dqm *q;
};

#define MAKE_Q_ID(d, q)	((((d) & 0xff) << 8) | ((q) & 0xff))
#define DEV_IDX(id)	(((id) >> 8) & 0xff)
#define Q_IDX(id)	((id) & 0xff)

/* SMC specific */
static uint32_t q_status_off = DQM_Q_STATUS_BASE_OFFSET;
static uint32_t q_data_off = DQM_Q_DATA_BASE_OFFSET;
static vaddr_t reg_base;
static unsigned int dqm_lock = SPINLOCK_UNLOCK;

static uint32_t smc_avl_tkn_space(struct dqm *q);
static int smc_dqm_open(int q_idx);

#define SMC_DQM_IRQ_NOT_EMPTY_STATUS			0x1D00

#define SMC_QUEUE_STATUS_STSi_Q_AVL_TKN_SPACE_MASK 	0x00003fff
#define SMC_QUEUE_STATUS_STSi_Q_AVL_TKN_SPACE_SHIFT	0

#define SMC_Q_DATA(qid) (q_data_off + ((qid) * 16))

#define SMC_Q_STATUS(qid) (q_status_off + ((qid) * 4))
	
#define SMC_Q_NE_STATUS(qid) (io_read32(reg_base + SMC_DQM_IRQ_NOT_EMPTY_STATUS) & (1 << qid))


/* These must match enum dqm_dev_idx DQM_DEV_xxx #defines in dqm_lite.h */
static struct dqm_device device[NUM_DQM_DEVS] =
{
	{ /* SMC */
		.open = smc_dqm_open,
		.avl_tkn_space = smc_avl_tkn_space,
		.num_q = 0,
		.q = NULL
	},
};

static uint32_t smc_avl_tkn_space(struct dqm *q)
{
	uint32_t qsts = io_read32(reg_base + q->status);
	qsts = (qsts & SMC_QUEUE_STATUS_STSi_Q_AVL_TKN_SPACE_MASK) >> SMC_QUEUE_STATUS_STSi_Q_AVL_TKN_SPACE_SHIFT;
	return qsts;
}

static int smc_dqm_open(int q_idx)
{
	struct dqm_device *dev = &device[DQM_DEV_SMC];
	struct dqm *q = dev->q + q_idx;

	q->status = SMC_Q_STATUS(q_idx);
	q->data = SMC_Q_DATA(q_idx);
	q->tkn_size = SMC_WORDS_PER_TOKEN;
	return MAKE_Q_ID(DQM_DEV_SMC, q_idx);
}




/* API for any DQM device */
int dqm_open(enum dqm_dev_idx dev_idx, int q_idx)
{
	if (dev_idx < 0 || dev_idx >= NUM_DQM_DEVS ||
	    q_idx < 0 || q_idx >= device[dev_idx].num_q)
		return -1;
	return device[dev_idx].open(q_idx);
}

/* TMP WA for ISR mask update */
volatile uint32_t tmp;

int dqm_read(int q_id, unsigned char *buffer, int count)
{
	uint32_t *words = (uint32_t *)(void *)buffer;
	int i, j, words_per_msg;
	struct dqm_device *dev;
	struct dqm *q;
	int dev_idx, q_idx;
	uint32_t exceptions;

	/* TMP WA for ISR mask update */
	tmp = io_read32(reg_base + 0x1d08);

	dev_idx = DEV_IDX(q_id);
	q_idx = Q_IDX(q_id);
	if (dev_idx < 0 || dev_idx >= NUM_DQM_DEVS ||
	    q_idx < 0 || q_idx >= device[dev_idx].num_q)
		return 0;
	dev = &device[dev_idx];
	q = dev->q + q_idx;
	words_per_msg = q->tkn_size;

	i=0;
	exceptions = cpu_spin_lock_xsave(&dqm_lock);
	while(i < count) {
		if (SMC_Q_NE_STATUS(q_idx))	{
			for (j = 0; j < words_per_msg; j++)
				words[i * words_per_msg + j] = io_read32(reg_base + q->data + (j * 4));
			i++;
		} else
			break;
	}
	cpu_spin_unlock_xrestore(&dqm_lock, exceptions);
	return i;
}

int dqm_write(int q_id, unsigned char *buffer, int count)
{
	uint32_t i, j, qsts, words_per_msg, *words = (uint32_t *)(void *)buffer;
	struct dqm_device *dev;
	struct dqm *q;
	int dev_idx, q_idx;
	uint32_t cnt = (uint32_t)count;
	uint32_t exceptions;

	dev_idx = DEV_IDX(q_id);
	q_idx = Q_IDX(q_id);
	if (dev_idx < 0 || dev_idx >= NUM_DQM_DEVS ||
	    q_idx < 0 || q_idx >= device[dev_idx].num_q)
		return 0;
	dev = &device[dev_idx];
	q = dev->q + q_idx;
	qsts = dev->avl_tkn_space(q);
	qsts = qsts < cnt ? qsts : cnt;
	words_per_msg = q->tkn_size;
	exceptions = cpu_spin_lock_xsave(&dqm_lock);
	for (i = 0; i < qsts; i++) {
		for (j = 0; j < words_per_msg; j++) {
			io_write32(reg_base + q->data + (j * 4), words[i * words_per_msg + j]);
		}
	}
	cpu_spin_unlock_xrestore(&dqm_lock, exceptions);

	return qsts;
}

static int dqm_init_device(void)
{
	struct dqm *smc_q;
	uint32_t q_count = DQM_QUEUE_COUNT;
	paddr_t dqm_pbase = DQM_BASE;
	size_t dqm_size = DQM_SIZE;

	/* Map DQM registers */
	reg_base = (vaddr_t)phys_to_virt(dqm_pbase, MEM_AREA_IO_SEC, dqm_size);
	if (!reg_base) {
		EMSG("Failed to map DQM registers at 0x%" PRIxPA, dqm_pbase);
		return -1;
	}

	EMSG("DQM mapped at vaddr 0x%" PRIxVA " (paddr 0x%" PRIxPA ")", reg_base, dqm_pbase);

	smc_q = malloc(sizeof(struct dqm) * q_count);
	if (!smc_q) {
		EMSG("Failed to allocate memory for DQM queues");
		return -1;
	}

	memset(smc_q, 0, sizeof(struct dqm) * q_count);
	device[DQM_DEV_SMC].num_q = q_count;
	device[DQM_DEV_SMC].q = smc_q;

	EMSG("DQM initialized with %u queues", q_count);
	return 0;
}

void bcm_dqm_init(void)
{
	if (dqm_init_device() < 0)
		EMSG("DQM initialization failed");
}

/* Platform initialization function - call this from platform code */
TEE_Result bcm_itc_rpc_init(void)
{
	TEE_Result ret;
	
	EMSG("Initializing BCM ITC/RPC driver");
	
	/* Initialize DQM subsystem */
	bcm_dqm_init();
	
	/* Initialize RPC core */
	ret = rpc_init();
	if (ret) {
		EMSG("RPC initialization failed");
		return ret;
	}
	
	/* Initialize tunnel to SMC */
	ret = rpc_tunnel_init(RPC_TUNNEL_OPTEE_SMC_SEC, true);
	if (ret) {
		EMSG("RPC tunnel initialization failed");
		return ret;
	}
	
	EMSG("BCM ITC/RPC driver initialization complete");

	return TEE_SUCCESS;
}
