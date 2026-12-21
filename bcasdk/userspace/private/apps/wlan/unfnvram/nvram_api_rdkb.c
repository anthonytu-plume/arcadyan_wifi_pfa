/***********************************************************************
 *
 *  Copyright (c) 2024  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:standard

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

/*
 * NVRAM variable manipulation (rdkb)
 *
 * Copyright Open Broadcom Corporation
 *
 * NVRAM emulation interface
 *
 * $Id:$
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#include <string.h>
#include <bcmnvram.h>
#include "nvram_api.h"
#ifndef UNUSED
#define UNUSED(x) (void)((x))
#endif

#ifndef WLAN_CM_NVRAM_EXT
unsigned int  g_nvram_set_count = 0;
unsigned int  nvram_get_count(void)
{
	return g_nvram_set_count;
}
#else
extern int nvram_commit_reqd(void);
unsigned int  nvram_get_count(void)
{
	return nvram_commit_reqd();
}

extern int nvram_set_validate(const char *name, const char *value);

/* return 0 if value is unchanged (set is skipped), non-zero to proceed */
int __attribute__ ((weak))
nvram_set_validate(const char *name, const char *value)
{
	UNUSED(name);
	UNUSED(value);
	return 1;
}

int nvram_set_novalidation(const char *name, const char *value)
{
	return _nvram_set(name, value);
}

int nvram_set(const char *name, const char *value)
{
	if (nvram_set_validate(name, value) == 0)
		return 0;
	return _nvram_set(name, value);
}

static unsigned int rdkb_hash_name(const char *str)
{
	unsigned int hash = 5381;
	while (*str)
		hash = ((hash << 5) + hash) + (unsigned char)(*str++);
	return hash;
}

static int rdkb_ht_insert(const char **ht, int ht_size, const char *name)
{
	unsigned int mask = ht_size - 1;
	unsigned int idx = rdkb_hash_name(name) & mask;

	while (ht[idx] != NULL) {
		if (strcmp(ht[idx], name) == 0)
			return 1; /* Already seen */
		idx = (idx + 1) & mask;
	}
	ht[idx] = name;
	return 0; /* Newly inserted */
}

int nvram_set_multi(const nvram_tuple_t *tuples, int count)
{
	int i, ret = 0;
	int valid_count = 0;
	nvram_tuple_t *valid_tuples = NULL;
	char *is_superseded = NULL;
	const char **ht = NULL;
	int ht_size = 16;

	if (tuples == NULL || count <= 0)
		return -1;

	valid_tuples = malloc(count * sizeof(nvram_tuple_t));
	if (!valid_tuples)
		return -1;

	/* Find power-of-2 hash table size with load factor <= 0.5 */
	while (ht_size < count * 2) {
		ht_size <<= 1;
	}

	ht = calloc(ht_size, sizeof(const char *));
	is_superseded = calloc(count, sizeof(char));
	if (!ht || !is_superseded) {
		if (ht)
			free(ht);
		if (is_superseded)
			free(is_superseded);
		free(valid_tuples);
		return -1;
	}

	/* Resolve repeated keys (Last-Write-Wins):
	 * Scan backwards so only the final tuple for each key is preserved.
	 */
	for (i = count - 1; i >= 0; i--) {
		if (tuples[i].name == NULL) {
			is_superseded[i] = 1;
			continue;
		}
		if (rdkb_ht_insert(ht, ht_size, tuples[i].name)) {
			is_superseded[i] = 1;
		}
	}

	/* Run RDK-B specific validation only on the final tuple of each key.
	 * Only pass down variables that have actually changed (returns non-zero).
	 */
	for (i = 0; i < count; i++) {
		if (is_superseded[i])
			continue;

		if (nvram_set_validate(tuples[i].name, tuples[i].value) != 0) {
			valid_tuples[valid_count].name = tuples[i].name;
			valid_tuples[valid_count].value = tuples[i].value;
			valid_count++;
		}
	}

	free(ht);
	free(is_superseded);

	if (valid_count > 0) {
		/* Delegate the actual multi-set storage to the underlying backend */
		ret = _nvram_set_multi(valid_tuples, valid_count);
	}

	free(valid_tuples);
	return ret;
}
#endif /* WLAN_CM_NVRAM_EXT */
