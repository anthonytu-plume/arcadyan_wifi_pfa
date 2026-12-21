/*
   Copyright (c) 2026 Broadcom Limited
   All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:

       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.

    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.

:>
*/

#include <linux/delay.h>
#include "linux/slab.h"
#include "linux/string.h"

void bcmos_usleep(uint32_t u)
{
    if (u >= 10000)
        msleep((u + 999) / 1000);
    else
        udelay(u);
}

uint32_t bcmos_timestamp(void)
{
	return (uint32_t)jiffies_to_usecs(jiffies);
}

void *bcmos_malloc(size_t size, char *descr)
{
	return kmalloc(size, GFP_KERNEL);
}

void bcmos_free(void *ptr)
{
	return kfree(ptr);
}

int bcmos_spl(int level)
{
	return 0; 
}

int bcmos_splhi(int level)
{
	return 0; 
}

uint32_t bcmos_popcount(uint32_t n)
{
    n = (n & 0x55555555) + ((n >> 1) & 0x55555555);
    n = (n & 0x33333333) + ((n >> 2) & 0x33333333);
    n = (n + (n >> 4)) & 0x0f0f0f0f;
    n = n + (n >> 8);

    return (n + (n >> 16)) & 0xff;
}

void *bcmos_memset(void *dst_void, int val, size_t len)
{
	return memset(dst_void, val, len);
}

void *bcmos_memcpy(void *dst, const void *src, size_t n)
{
	return memcpy(dst, src, n);
}
