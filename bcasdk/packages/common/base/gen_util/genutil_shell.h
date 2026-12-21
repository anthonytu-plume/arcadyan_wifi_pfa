/***********************************************************************
 *
 *  Copyright (c) 2026  Broadcom Corporation
 *  All Rights Reserved
 *
 * <:label-BRCM:2026:DUAL/GPL:standard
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

#ifndef __GENUTIL_SHELL_H__
#define __GENUTIL_SHELL_H__

#include <stddef.h>
#include <stdbool.h>

/**
 * Wraps src in POSIX single quotes and writes the result to dst, so that
 * the string is treated as a single literal argument by the shell even when
 * it contains metacharacters. Any embedded single quote is escaped as '\''.
 *
 * @param dst      (OUT) Destination buffer for the quoted string.
 * @param dst_size (IN)  Size of dst in bytes.
 * @param src      (IN)  The string to quote.
 *
 * @return true on success, false if dst is too small to hold the result.
 */
bool genutil_shellQuoteStr(char *dst, size_t dst_size, const char *src);

#endif /* __GENUTIL_SHELL_H__ */
