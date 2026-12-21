// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2013 Broadcom
 */
/* SPDX-License-Identifier: GPL-2.0+
 *
 * Copyright 2019 Broadcom Ltd.
 */
/*
 * 
 */
// BCMFORMAT: notabs reindent:uncrustify:bcm_minimal_i4.cfg

#include <string.h>
#include <linux/types.h>
#include "linux/printk.h"
#include <asm/arch/rng.h>
#include <asm/arch/misc.h>
#include "bcm_rng.h"
#include <linux/bitops.h>
#include <linux/delay.h>
#include <errno.h>


#define RNG_FIFO_DATA_BIT_MAX		(16 * 32)
#define RNG_FIFO_DATA_MAX		(RNG_FIFO_DATA_BIT_MAX / 8)
#define RNG_FIFO_CNT_EMPTY_SHIFT	31
#define RNG_FIFO_CNT_FULL_SHIFT		30

#ifndef RNG_INT_STATUS_MASTER_FAIL_LOCKOUT
#define RNG_INT_STATUS_MASTER_FAIL_LOCKOUT	BIT(31)
#endif
#ifndef RNG_INT_STATUS_NIST_FAIL
#define RNG_INT_STATUS_NIST_FAIL		BIT(5)
#endif
#define RNG_INT_STATUS_FAIL_MASK \
	(RNG_INT_STATUS_MASTER_FAIL_LOCKOUT | RNG_INT_STATUS_NIST_FAIL)


static void rng_enable(void)
{
    RNG->ctrl0 |= 0x1;
}

static void rng_reset(void)
{
    RNG->rngSoftReset |= 0x1;
    RNG->rngSoftReset &= ~0x1;
    RNG->rbgSoftReset |= 0x1;
    RNG->rbgSoftReset &= ~0x1;
}

static void rng_restart(void)
{
	RNG->ctrl0 &= ~0x1;
	RNG->intStatus = 0xFFFFFFFF;
	RNG->rbgSoftReset |= 0x1;
	RNG->rngSoftReset |= 0x1;
	RNG->rngSoftReset &= ~0x1;
	RNG->rbgSoftReset &= ~0x1;
	RNG->ctrl0 |= 0x1;
}

void rng_init(void)
{
    rng_enable();
    rng_reset();
}


int rng_get_rand(u8* data, int len)
{
	u8 *buf = data;
	u32 num_remaining;
	int num_resets = 0;
#define MAX_RESETS_PER_READ	2

	if (len > RNG_FIFO_DATA_MAX)
		len = RNG_FIFO_DATA_MAX;

	num_remaining = len;

	while (num_remaining > 0) {
		/* Is RNG sane? If not, reset it. */
		if (RNG->intStatus & RNG_INT_STATUS_FAIL_MASK) {
			if (num_resets >= MAX_RESETS_PER_READ)
				return -EFAULT;

			rng_restart();
			num_resets++;
		}

		/* Are there any random numbers available? */
		if ((RNG->fifoCnt & 0xff) > 0) {
			if (num_remaining >= sizeof(u32)) {
				/* Buffer has room to store entire word */
				*(u32 *)buf = RNG->rngFifoData;
				buf += sizeof(u32);
				num_remaining -= sizeof(u32);
			} else {
				/* Buffer can only store partial word */
				u32 rnd_number = RNG->rngFifoData;

				memcpy(buf, &rnd_number, num_remaining);
				buf += num_remaining;
				num_remaining = 0;
			}

		} else {
			/* Can wait, give others chance to run */
			udelay(500);
		}
	}

	return 0;
}

#ifndef CONFIG_SMC_BASED
int rng_pac_lock(uint32_t perm)
{
    switch(perm)
    {
        case RNG_PERM_NSEC_ACCESS_ENABLE:
            RNG->perm |= RNG_PERM_NSEC_ENABLE;
#if ENABLE_DUAL_NONSEC_RNG
#include <asm/arch/trng.h>
            TRNG->perm |= TRNG_PERM_NSEC_ENABLE;
#endif	    
        break;

        case RNG_PERM_SEC_ACCESS_ENABLE:
            RNG->perm |= RNG_PERM_SEC_ENABLE;
        break;

        case RNG_PERM_ALL_ACCESS_DISABLE:
            RNG->perm = RNG_PERM_DISABLE_ALL; 
        break;

        default:
        break;
    }
    return 0;
}
#endif
