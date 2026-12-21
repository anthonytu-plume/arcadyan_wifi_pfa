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

#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>

#include "error.h"
#include "elfparser.h"

#include "astro_target_print.h"

/****************************************************************
 * Types and defines
 ****************************************************************/

/****************************************************************
 * Static data
 ****************************************************************/
static STR_TABLE_ID _string_table = 0;
static ElfSectionInfo _print_strings_section_info = { 0, NULL, 0, 0 };
struct target_print_cb _print_cb =
{
    0, /* .puts */
    0, /* .read_string */
    0, /* .data1 */
    0, /* .data2 */
    0, /* .table_id */
};

/****************************************************************
 * Internal declarations
 ****************************************************************/
static void _astro_target_print_cb(__attribute__((unused)) struct target_print_cb *cb, unsigned int FILENO, const char * buf, unsigned int size);

/****************************************************************
 * Functions callde from astro_print_mgr.c
 ****************************************************************/
void astro_target_print_cleanup(void)
{
    if (_string_table != 0)
    {
        target_print_delete_string_table(_string_table);
        _string_table = 0;
    }

    free(_print_strings_section_info.buffer);
    _print_strings_section_info.buffer = NULL;
}

int astro_target_print_init(const char *elf_file, const uint8_t *elf_data, int *strings_available)
{
    int rv = 0;

    rv = elfparser_init(elf_file, elf_data);
    if(rv) { return rv; }

    _print_strings_section_info.found = 0;
    _print_strings_section_info.buffer = NULL;
    _print_strings_section_info.offset = 0;
    _print_strings_section_info.size = 0;

    *strings_available = 0;

    _string_table = target_print_create_string_table();

    if (_string_table)
    {
        rv = elfparser_extract_named_elf_section(".printStrings", &_print_strings_section_info);

        if(!rv)
        {
            if(_print_strings_section_info.found)
            {
                *strings_available = 1;
                if(target_print_add_strings(_string_table, 0,
                                            _print_strings_section_info.buffer,
                                            _print_strings_section_info.size))
                {
                    rv = ASTRO_ERROR(ERR_TARGET_PRINT_ADD_STRINGS_FAILURE, "Unable to add target print strings");
                }
                _print_cb.puts = &_astro_target_print_cb;
                _print_cb.table_id = _string_table;
            }
        }
    }
    else
    {
        rv = ASTRO_ERROR(ERR_TARGET_PRINT_FAILURE, "Unable to create target print string table");
    }

    elfparser_destroy();

    if(rv)
    {
        astro_target_print_cleanup();
    }

    return rv;
}

int astro_target_print_it(int const fileno, tp_buffer_t const* tp_buffer, uint32_t payload_size)
{
    if (payload_size == 0) return 0;

    switch (tp_buffer->type)
    {
        case TP_BUFFER_TYPE_PRINT:
        case TP_BUFFER_TYPE_PRINT_FMT_PACK:
        case TP_BUFFER_TYPE_LOST_MSGS:
            return target_print_print(&_print_cb, fileno, (char const*)tp_buffer, payload_size);
            break;
        default:
            break;
    }

    return 1;
}

/****************************************************************
 * Static functions
 ****************************************************************/
static void _astro_target_print_cb(__attribute__((unused)) struct target_print_cb *cb,
                                   unsigned int FILENO, const char * buf, unsigned int size)
{
    // Handle the newline logic manually
    unsigned int print_len = size;
    if (size > 0 && buf[size - 1] == '\n')
    {
        print_len = size - 1;
    }

    if(FILENO==STDOUT_FILENO)
    {
        fprintf(stdout, "astro: %.*s\n", (int)print_len, buf);
        fflush(stdout);
    }
    else
    {
        dprintf(FILENO, "astro: %.*s\n", (int)print_len, buf);
    }
}
