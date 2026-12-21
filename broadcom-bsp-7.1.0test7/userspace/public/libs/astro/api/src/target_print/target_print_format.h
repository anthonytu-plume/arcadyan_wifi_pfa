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
#include "target_print_common.h"
#include <inttypes.h>
#include <stdbool.h>
#include <stddef.h>

/* -----------------------------------------------------------------------------
 * Types shared with Firepath platform
 * ----------------------------------------------------------------------------- */

/* Enum representing types we know about */
enum _Target_Print_Types_Enum
{
    _Target_Print_type_signed_char,   /* enum represents types */
    _Target_Print_type_unsigned_char,
    _Target_Print_type_short,
    _Target_Print_type_unsigned_short,
    _Target_Print_type_int,
    _Target_Print_type_unsigned_int,
    _Target_Print_type_ptr,
    _Target_Print_type_char_star,     /* all types <= are vararg'd to int */
    _Target_Print_type_long_long,
    _Target_Print_type_unsigned_long_long,
    _Target_Print_type_float,
    _Target_Print_type_double,
    _Target_Print_type_printStrings,
};

#define TP_MAX_4_BYTE_TYPES _Target_Print_type_char_star
#define TP_MAX_8_BYTE_TYPES _Target_Print_type_unsigned_long_long

/* Sizes of types (on Firepath) */
enum _Target_Print_Sizes_Enum
{
    _Target_Print_size_char      = 1,
    _Target_Print_size_short     = 2,
    _Target_Print_size_int       = 4,
    _Target_Print_size_ptr       = _Target_Print_size_int,
    _Target_Print_size_long_long = 8,
    _Target_Print_size_float     = 4,
    _Target_Print_size_double    = 8,
};

/* Array of sizes to match the _Target_Print_Types_Enum */
static const int _Target_Print_Sizes[] =
{
    _Target_Print_size_char,
    _Target_Print_size_char,
    _Target_Print_size_short,
    _Target_Print_size_short,
    _Target_Print_type_int,
    _Target_Print_type_int,
    _Target_Print_type_int,
    _Target_Print_type_int,
    _Target_Print_size_long_long,
    _Target_Print_size_long_long,
    _Target_Print_size_float,
    _Target_Print_size_double,
    _Target_Print_size_ptr
};

struct target_print_cb;

/**
 * Call-back data structure
 */
struct target_print_cb
{
    // Function to perform stdio
    void (* puts) (struct target_print_cb *cb_data,
                   unsigned int            FILENO,
                   const char *            buf,
                   unsigned int            size);

    // Function to read a string from the target or the executable
    // free() will be called on the returned pointer
    char *(* read_string) (struct target_print_cb* cb_data,
                           unsigned int            address);

    // Call-back specific data item
    void* data1;

    // Call-back specific data item2
    void* data2;

    // String table handle.
    STR_TABLE_ID table_id;
};


/* -----------------------------------------------------------------------------
 * Function Prototypes
 * ----------------------------------------------------------------------------- */

/**
 * Create a string table object to collect ELF .printStrings data.
 *
 * @return a string table handle, or NULL on error.
 */
STR_TABLE_ID target_print_create_string_table(void);

/**
 * Remove a previously-created string table object.
 *
 * @param id   a string table handle returned by create_string_table()
 */
void target_print_delete_string_table(STR_TABLE_ID id);

/**
 * Actually decode the contents of buffer and print the results to fileno in
 * callback
 *
 * @param cb callback for reading strings and performing prints. Not NULL
 * @param fileno fileno to write to
 * @param buffer  buffer of encoded data
 * @param buf_len length of the buffer
 * @return zero on success, one on failure
 */
int target_print_print(struct target_print_cb *cb,
                       unsigned         fileno,
                       const char      *buffer,
                       unsigned         buf_len);

/**
 * Given a buffer assumed to start with a target print buffer, parse the
 * contents of the buffer (without formatting) to work out how long it is.
 *
 * The function will fail and return -1 if:
 * a) The buffer is empty (and so doesn't contain a version byte)
 * b) The target print version is not supported
 * c) The buffer is below the minimum length for this target print version
 * d) The function reaches the end of the buffer with arguments unprocessed
 *
 * @param callback  callback structure containing read_string method
 * @param buffer    buffer of encoded data
 * @param buf_len   length of the buffer
 * @return length of the target print buffer in bytes or -1.
 */
int target_print_size(struct target_print_cb* callback, const char *buffer, unsigned buf_len);

/** Add the details for an elf object but do not load the strings yet
 *
 * The details are recorded in the string map but the file is not opened.
 * If there is already an entry in the map with this hash and the paths are
 * the same, the details for the existing entry are simply updated silently.
 * If the path is different however, an error message is printed and no
 * further action is taken.
 *
 * @param table_id  string table object
 * @param hash      hash for this elf object
 * @param path      file system path to be used to access the elf object
 * @param offset    offset of the .printStrings section in the file
 * @param size      the size of the .printStrings section in bytes
 * @return zero for success, non-zero otherwise
 */
int target_print_add_elf(STR_TABLE_ID table_id,
                          uint32_t     hash,
                          char const* path,
                          size_t       offset,
                          size_t       size);

/** Add the details for strings corresponding to an ELF object
 *
 * The details are recorded in the string map. If there is already an entry in
 * the map with this hash, an error message is printed.  The data is copied.
 *
 * @param table_id  string table object
 * @param hash      hash for the ELF object from which the strings came
 * @param data      pointer to buffer containing strings data
 * @param size      the size of the strings data in bytes
 * @return for success, non-zero otherwise
 */
int target_print_add_strings(STR_TABLE_ID table_id,
                              uint32_t     hash,
                              const char * data,
                              size_t       size);

/** Return the string for the given hash and address
 *
 * Given a hash identifying an elf object in our map and an address of a
 * target print string expected to be in the printStrings section, return
 * the address of the first byte in the string.
 *
 * If this is the first access to this elf object, the printStrings section
 * for the object will be read into memory.
 *
 * If there is no elf object in our map with the given hash, a warning will
 * be printed and NULL will be returned.
 *
 * If we have a printStrings section matching the hash but the address lies
 * past the end of the section, a warning will be printed and NULL will be
 * returned.
 *
 * @param table_id  string table object
 * @param hash      the hash for the elf file containing the printStrings
 * @param address   the address of the string in the printStrings section
 * @return the address of the start of the string in memory or NULL
 */
char const* target_print_get_string(STR_TABLE_ID table_id,
                                    uint32_t     hash,
                                    uint32_t     address);
