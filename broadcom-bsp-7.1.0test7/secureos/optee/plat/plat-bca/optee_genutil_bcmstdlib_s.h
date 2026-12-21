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


#ifndef __OPTEE_GENUTIL_BCMSTDLIB_S_H__
#define __OPTEE_GENUTIL_BCMSTDLIB_S_H__


/*!\file optee_genutil_bcmstdlib_s.h
 * \brief Header file for various safe versions of libc functions, which are sometimes missing from older libc.
 *
 */

#include <stdlib.h>
#include <string.h>


// If you include this header file, you are choosing to use the implementation
// in Broadcom *based on* packages/common/base/gen_util/bcmstdlib_s.c
#undef memcpy_s
#define memcpy_s(d, dsz, s, count) optee_genutil_memcpy_s(d, dsz, s, count)


#ifdef __cplusplus
extern "C" {
#endif

// Somewhat arbitrary max copy length 500MB
#define GENUTIL_COPY_MAX (500*1024*1024)

/** Copy src to dest.
 *
 *  The behavior of this function should comform to the C11 standard Annex K.
 *  See https://en.cppreference.com/w/c/string/byte/memcpy
 *
 * The main points are dest buf and src buf MUST NOT overlap and
 * count <= destsz.
 * If there is an error, dest buffer is zeroized.
 *
 * @param dest    (OUT) destination buffer.
 * @param destsz  (IN)  size of destination buffer.
 * @param src     (IN)  source buffer.
 * @param count   (IN)  number of bytes to copy from source buffer
 *
 *
 * @return 0 on success, or errno
 */
extern int optee_genutil_memcpy_s(void *dest, size_t destsz,
                            const void *src, size_t count);


#ifdef __cplusplus
} /* end of extern "C" */
#endif

#endif  /* __OPTEE_GENUTIL_BCMSTDLIB_S_H__ */
