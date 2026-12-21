/***********************************************************************
 *
 * Copyright (c) 2026 Broadcom
 * All Rights Reserved
 *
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
 *
 ************************************************************************/

#pragma once

#include <stdint.h>

#ifdef BCM_BIG_ENDIAN
/* Big Endian Platform */

typedef struct typeLayout ;

struct typeLayout
{
  int occurence;
  int size;
};

int bigEndianByteSwap (uint8_t *, typeLayout *);

/* Dont't use these directly... */

uint16_t bswap16 (uint16_t);
uint32_t bswap32 (uint32_t);
uint64_t bswap64 (uint64_t);

/* ...Use these instead */

# define fptoh16(i) bswap16(i)
# define htofp16(i) bswap16(i)
# define fptoh32(i) bswap32(i)
# define htofp32(i) bswap32(i)
# define fptoh64(i) bswap64(i)
# define htofp64(i) bswap64(i)

#else /* Little Endian: Do nothing */

/* avoid the call to an empty function, just define an empty macro */
# define bigEndianByteSwap(a,b) BCM_UNUSED_PARAMETER(b->size)

# define fptoh16(i) (i)
# define htofp16(i) (i)
# define fptoh32(i) (i)
# define htofp32(i) (i)
# define fptoh64(i) (i)
# define htofp64(i) (i)
#endif
