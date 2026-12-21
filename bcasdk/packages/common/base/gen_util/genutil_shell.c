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

#include <stddef.h>
#include <stdbool.h>
#include "genutil_shell.h"

bool genutil_shellQuoteStr(char *dst, size_t dst_size, const char *src)
{
    size_t pos = 0;

    if (dst == NULL || src == NULL) { return false; }
    if (dst_size == 0) { return false; }
    dst[pos++] = '\'';

    for (; *src != '\0'; src++)
    {
        if (*src == '\'')
        {
            if (pos + 4 >= dst_size) { return false; }
            dst[pos++] = '\'';   /* end current quoted section  */
            dst[pos++] = '\\';   /* literal backslash            */
            dst[pos++] = '\'';   /* literal single quote         */
            dst[pos++] = '\'';   /* reopen quoted section        */
        }
        else
        {
            if (pos + 1 >= dst_size) { return false; }
            dst[pos++] = *src;
        }
    }

    if (pos + 2 > dst_size) { return false; }
    dst[pos++] = '\'';
    dst[pos]   = '\0';
    return true;
}
