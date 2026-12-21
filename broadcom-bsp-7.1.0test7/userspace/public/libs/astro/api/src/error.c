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

#include <stdarg.h>
#include "error.h"

typedef struct
{
    int id;
    int line;
    char func_name[64];
    char message[256];
} ErrorContext;

// Global or Thread-Local error storage
static ErrorContext _astro_error = { 0, 0, "Not set", "no error" };

void _astro_set_error( int id, const char *func_name, int line, const char *fmt, ... )
{
    va_list args;
    va_start(args, fmt);
    _astro_error.id = id;
    _astro_error.line = line;
    strncpy(_astro_error.func_name, func_name, sizeof(_astro_error.func_name) - 1);
    vsnprintf(_astro_error.message, sizeof(_astro_error.message), fmt, args);
    va_end(args);
}

const char *astro_redwood_a0_get_error_str(void)
{
    /* 64 + 256 + at least 30 */
    static char _err_str[360];
    snprintf(_err_str, sizeof(_err_str), "Function: %s Line: %d Message: %s\n",
             _astro_error.func_name, _astro_error.line, _astro_error.message);
    return _err_str;
}

void astro_redwood_a0_clear_error(void)
{
    _astro_error.id = 0;
    _astro_error.line = 0;
    strncpy(_astro_error.func_name, "Not set", sizeof(_astro_error.func_name) - 1);
    strncpy(_astro_error.message, "no error", sizeof(_astro_error.message) - 1);
}
