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

/**
 * This describes the structure of the target-print buffer which is passed
 * from the target to the host to perform one of the following operations
 * there:
 *
 * The stream of data passed to the host consists of a stream of packets,
 * each packet starts with a length byte indicating the length of the packet
 * in bytes excluding the length byte itself. This byte may be zero, indicating
 * an empty packet which is to be simply skipped over. If it is non zero however
 * it is immediately followed by a single byte which is the file descriptor of
 * the file to which the operation is to be applied and then a tp_buffer_t
 * element defining the operation to be performed. The length of the
 * tp_buffer_t item is one byte less than the length file.
 *
 * The following operations are supported:
 *
 * PRINT      printf-processing of a format string and its arguments
 * LOST_MSGS  signal that some target print messages have been dropped
 * OPEN       open a file on the host specifying the path in the nugget
 * OPEN_TP    open a file on the host specifying the path as a TP_STRING
 * CLOSE      close a file on the host
 * WRITE      write data to the host file
 */
#pragma once
#include <stdint.h>

/* Values to go in the _tp_buffer.type field */
typedef enum
{
    TP_BUFFER_TYPE_PRINT          = 1,
    TP_BUFFER_TYPE_LOST_MSGS      = 2,
    TP_BUFFER_TYPE_FILE_OPEN      = 3, /* string provided in the buffer */
    TP_BUFFER_TYPE_FILE_CLOSE     = 4,
    TP_BUFFER_TYPE_FILE_WRITE     = 5,
    TP_BUFFER_TYPE_FILE_OPEN_TP   = 6, /* buffer holds .printStrings address and hash */
    TP_BUFFER_TYPE_PRINT_FMT_PACK = 7, /* buffer packing determined by format string */
} tp_buffer_type_t;

typedef struct tp_buffer
{
    tp_buffer_type_t type : 8;
    union
    {
        struct
        {
            const char * format __attribute__((packed));
            uint8_t num_args;
            char buf[248];
        } print;

        struct
        {
            uint64_t format __attribute__((packed));
            uint8_t num_args;
            char buf[244];
        } print_hash;

        struct
        {
            uint8_t lost_count;
        } lost;

        struct
        {
            int32_t flags __attribute__((packed));
            int32_t mode  __attribute__((packed));
            union
            {
                char filename[245];
                struct {uint32_t address; uint32_t hash;} tp_string __attribute__((packed));
            } path;
        } file_open;

        struct
        {
            /* nothing to put here - only argument to close() is the file
             * descriptor, and that gets passed as a separate field.
             */
        } file_close;

        struct {
            int32_t count __attribute__((packed));
            char buf[249];
        } file_write;
    } u;
} __attribute__((packed)) tp_buffer_t;
