/***********************************************************************
 *
 *  Copyright (c) 2025 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2025:DUAL/GPL:standard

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
 *
 ************************************************************************/

/*
 * This file implements various "safe" versions of libc functions, which
 * are sometimes missing from older versions of libc.
 * This file is similar to the Wifi group's bcmstdlib_s, but this is an
 * independent implementation.
 */

#include <stdio.h>
#include <string.h>
#include "genutil_bcmstdlib_s.h"


// According to https://en.cppreference.com/w/c/string/byte/memcpy
// on error, the dest buffer should be zeroized.
static void zero_dest_on_error(void *dest, size_t destsz,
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

int genutil_memcpy_s(void *dest, size_t destsz,
                     const void *src, size_t count)
{
    char *dest_c = (char *)dest;
    const char *src_c = (const char *) src;

    if (dest == NULL || src == NULL)
    {
        zero_dest_on_error(dest, destsz, src, count);
        return EINVAL;
    }

    if ((destsz > GENUTIL_COPY_MAX) || (count > GENUTIL_COPY_MAX))
    {
        zero_dest_on_error(dest, destsz, src, count);
        return EINVAL;
    }

    // Check for overflow (count > destsz) 
    if (count > destsz)
    {
        zero_dest_on_error(dest, destsz, src, count);
        return ERANGE;
    }

    // check for overlapping buffers
    if (src_c < dest_c)
    {
        if (src_c+count > dest_c)
        {
            zero_dest_on_error(dest, destsz, src, count);
            return ERANGE;
        }
    }
    else
    {
        // Technically, no overwrite will happen as long as dest_c+count <= src_c
        // But cppreference.com says src and dest are not allowed to overlap
        if (dest_c+destsz > src_c)
        {
            zero_dest_on_error(dest, destsz, src, count);
            return ERANGE;
        }
    }

    // All checks passed, now can copy
    /* coverity[dont_call] */
    (void)memcpy(dest, src, count);
    return 0;
}


size_t genutil_strlcpy(char *dest, const char *src, size_t destsz)
{
    size_t copysz, srcsz;

    if (src == NULL)
    {
        if ((dest != NULL) && (destsz > 0))
        {
            dest[0] = '\0';
        }
        return 0;
    }
    // src must be a properly terminated string, otherwise we crash here.
    srcsz = strlen(src);

    if ((dest == NULL) || (destsz == 0))
    {
        // Our glibc returns the length of src, but our wifi version of this
        // function returns 0.
        return srcsz;
    }

    copysz = srcsz < destsz ? srcsz : destsz - 1;
    // All checks passed, now can copy
    /* coverity[dont_call] */
    (void)strncpy(dest, src, copysz);
    dest[copysz] = '\0';
    return srcsz;
}


size_t genutil_strlcat(char *dest, const char *src, size_t destsz)
{
    char *d = dest;
    size_t dlen = 0;
    size_t slen = 0;

    // we cannot do anything in dest, just return.
    if ((dest == NULL) || (destsz == 0))
    {
        return 0;
    }

    /* set d to point to the end of dest string (up to destsz) */
    /* calculate dest len but only up to destsz in case it's not null-terminated */
    while ((dlen < destsz) && *d != '\0')
    {
        dlen++;
        d++;
    }
    if (dlen >= destsz)
    {
        /* dest is not a null terminated string! According to linux.die.net, return destsz */
        return destsz;
    }

    if ((src == NULL) || (src[0] == '\0'))
    {
        /* src has nothing to add, just return dlen now */
        return dlen;
    }

    /* calculate src len but only up to destsz in case it's not null-terminated */
    while ((slen < destsz) && *(src + slen) != '\0')
    {
        slen++;
    }

    if (destsz - dlen > 1)  // we need more than 1 byte available in dest because 1 byte is reserved for null
    {
        size_t n = destsz - dlen - 1;  // n is the bytes available to copy
        if (n > 0)
        {
            /* copy relevant chars (until end of src buf or given size is reached) */
            size_t bytes_to_copy = (slen < n) ? slen : n;
            (void)memcpy_s(d, n, src, bytes_to_copy);
            d += bytes_to_copy;
            *d = '\0';  /* NUL-terminate dest */
        }
    }

    // the return value is always dlen + slen (not including null termination).
    // We will return this value regardless of whether these 2 strings actually fit in dest.
    return (dlen + slen);
}

