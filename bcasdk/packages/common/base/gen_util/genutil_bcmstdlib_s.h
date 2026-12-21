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


#ifndef __GENUTIL_BCMSTDLIB_S_H__
#define __GENUTIL_BCMSTDLIB_S_H__


/*!\file genutil_bcmstdlib_s.h
 * \brief Header file for various safe versions of libc functions, which are sometimes missing from older libc.
 *
 */

#include <stdlib.h>
#include <string.h>
#include <errno.h>


// If you include this header file, you are choosing to use the implementation
// in Broadcom packages/common/base/gen_util/bcmstdlib_s.c
#undef memcpy_s
#define memcpy_s(d, dsz, s, count) genutil_memcpy_s(d, dsz, s, count)

#undef strlcpy
#define strlcpy(d, s, dsz) genutil_strlcpy(d, s, dsz)

#undef strlcat
#define strlcat(d, s, dsz)   genutil_strlcat(d, s, dsz)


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
extern int genutil_memcpy_s(void *dest, size_t destsz,
                            const void *src, size_t count);


/** Copy a properly null terminated src string to dest.  src is truncated
 *  if necessary.  Dest is guaranteed to be null terminated.
 *
 * The most clear description I found of this function is here:
 * https://linux.die.net/man/3/strlcpy
 
 * strlcpy and strlcat was added to glibc in 2.38, and we have it in our
 * latest toolchain, but some other systems, e.g. RDK, still do not have it,
 * so we need to implement a local version here.
 *
 * @param dest    (OUT) destination buffer.
 * @param src     (IN)  a null terminated string.
 * @param destsz  (IN)  size of destination buffer.
 *
 * @return if src is not null, strlen(src) will be returned, even if
 *         truncation occured.  Therefore, truncation can be detected by rc >= destsz
 */
extern size_t genutil_strlcpy(char *dest, const char *src, size_t destsz);


/** Concat a properly null terminated src string to dest.  src is truncated
 *  if necessary.  Dest is guaranteed to be null terminated.
 *
 * The most clear description I found of this function is here:
 * https://linux.die.net/man/3/strlcat
 
 * strlcpy and strlcat was added to glibc in 2.38, and we have it in our
 * latest toolchain, but some other systems, e.g. RDK, still do not have it,
 * so we need to implement a local version here.
 *
 * @param dest    (OUT) destination buffer.
 * @param src     (IN)  a null terminated string.
 * @param destsz  (IN)  size of destination buffer.
 *
 * @return in normal successful cases, strlen(dest)+strlen(src) not including
 *         the null is returned.  Truncation can be detected by rc >= destsz.
 *         If no terminating null was found in the original dest buffer, destsz is returned.
 *         If no terminating null was found in the first destsz bytes of src, then
 *         then strlen(dest)+destsz is returned.
 */
extern size_t genutil_strlcat(char *dest, const char *src, size_t destsz);

#ifdef __cplusplus
} /* end of extern "C" */
#endif

#endif  /* __GENUTIL_BCMSTDLIB_S_H__ */
