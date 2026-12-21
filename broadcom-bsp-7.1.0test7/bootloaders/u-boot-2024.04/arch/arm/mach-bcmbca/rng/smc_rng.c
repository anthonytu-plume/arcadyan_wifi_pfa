// SPDX-License-Identifier: GPL-2.0+
#include "ba_svc.h"
/*
 * SMC based TPL has no local TRNG, get the random data from SMCOS over RPC.
 * Returns 0 on success, non-zero on failure.
 */
int rng_get_rand(u8 *data, int len)
{
	return ba_rng_get_rand(data, len);
}
