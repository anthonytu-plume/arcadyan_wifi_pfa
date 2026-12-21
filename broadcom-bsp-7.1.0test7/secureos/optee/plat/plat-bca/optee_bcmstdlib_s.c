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

/*
 * This file implements various "safe" versions of libc functions, which
 * are sometimes missing from older versions of libc.
 * This file is similar to the Wifi group's bcmstdlib_s, but this is an
 * independent implementation.
 */

#include <stdio.h>
#include <string.h>
#include "optee_genutil_bcmstdlib_s.h"

#define EINVAL  1
#define ERANGE  2

// According to https://en.cppreference.com/w/c/string/byte/memcpy
// on error, the dest buffer should be zeroized.
static void optee_zero_dest_on_error(void *dest, size_t destsz,
                               const void *src, size_t count)
{
    char *dest_c = (char *)dest;
    const char *src_c = (const char *) src;

    if ((dest != NULL) && (destsz <= GENUTIL_COPY_MAX))
    {
        if (src_c < dest_c)
        {
            // zero dest only if src_c+count does not overlap it.
            // Some implementations will overwrite src even if dest overlaps
            // with [src, src+count] but I think that is crazy!  So don't do it.
            if (src_c+count <= dest_c)
            {
                memset(dest, 0, destsz);
            }
        }
        else
        {
            // in case of overlap, protect against dest+destsz overwriting src.
            // Some implementations will overwrite src even if [dest, dest+destsz]
            // overlaps with src but I think that is crazy.  In case there is
            // overlap, only zeroize dest up to src.
            memset(dest, 0, (destsz < (size_t)(src_c-dest_c)) ? destsz : (size_t)(src_c-dest_c));
        }
    }
    return;
}

int optee_genutil_memcpy_s(void *dest, size_t destsz,
                     const void *src, size_t count)
{
    char *dest_c = (char *)dest;
    const char *src_c = (const char *) src;

    if (dest == NULL || src == NULL)
    {
        optee_zero_dest_on_error(dest, destsz, src, count);
        return EINVAL;
    }

    if ((destsz > GENUTIL_COPY_MAX) || (count > GENUTIL_COPY_MAX))
    {
        optee_zero_dest_on_error(dest, destsz, src, count);
        return EINVAL;
    }

    // Check for overflow (count > destsz) 
    if (count > destsz)
    {
        optee_zero_dest_on_error(dest, destsz, src, count);
        return ERANGE;
    }

    // check for overlapping buffers
    if (src_c < dest_c)
    {
        if (src_c+count > dest_c)
        {
            optee_zero_dest_on_error(dest, destsz, src, count);
            return ERANGE;
        }
    }
    else
    {
        // Technically, no overwrite will happen as long as dest_c+count <= src_c
        // But cppreference.com says src and dest are not allowed to overlap
        if (dest_c+destsz > src_c)
        {
            optee_zero_dest_on_error(dest, destsz, src, count);
            return ERANGE;
        }
    }

    // All checks passed, now can copy
    /* coverity[dont_call] */
    (void)memcpy(dest, src, count);
    return 0;
}


