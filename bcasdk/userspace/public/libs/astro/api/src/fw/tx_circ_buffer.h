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

#include "defines_fw.h"

#pragma once

/**
 * \file
 * Provide a primitive circular buffer
 */

/**
 * Defines header structure for target prints.
 *
 * The header is 3 bytes in size, however, if we aligned the tp_hdr_t struct
 * to 4 bytes it's size would be 4 bytes hence the requirement for 2 struct
 * definitions.
 */
typedef struct {
    uint8_t hdr_byte;
    uint8_t msg_num;
    uint8_t size;
} PACKED_ATTR tp_hdr_t;

typedef struct {
    tp_hdr_t hdr;
} PACKED_ATTR __attribute__((aligned(4))) aligned_tp_hdr_t;

/**
 * Defines a circular buffer structure.
 *
 * The position of the next byte to be written to can be deduced from \a
 * read_offset + \a enqueued_bytes.
 *
 * The memory of the buffer \a buf, and of the struct itself, is not managed by
 * the circular buffer and should be performed exernally.
 */
typedef struct TX_CIRC_BUFFER_STRUCT
{
    /** Pointer to the memory used for the circular buffer. */
    uint8_t *buf;
    /** Size of the region pointed to by buf. */
    uint32_t capacity;
    /** Position of the next byte to be read within the circular buffer. */
    uint32_t read_offset;
    /** Number of bytes enqueued into the circular buffer. */
    uint32_t enqueued_bytes;
} PACKED_ATTR TX_CIRC_BUFFER;

#ifndef PARSE_MODE
#include <string.h>
#include "db_print.h"
/**
 * Initialise a circular buffer with the given buffer and capacity.
 */
static inline void
tx_circ_buffer_init(TX_CIRC_BUFFER *cb, uint8_t *buf, uint32_t capacity)
{
    cb->buf = buf;
    cb->capacity = capacity;
    cb->enqueued_bytes = 0;
    cb->read_offset = 0;
}

/**
 * Returns the number of bytes that can be inserted into the circular buffer
 * before it is full.
 */
static inline uint32_t
tx_circ_buffer_bytes_available(TX_CIRC_BUFFER *cb)
{
    return cb->capacity - cb->enqueued_bytes;
}

/**
 * Returns the number of bytes currently in the circular buffer.
 */
static inline uint32_t
tx_circ_buffer_bytes_enqueued(TX_CIRC_BUFFER *cb)
{
    return cb->enqueued_bytes;
}

/**
 * Returns the number of bytes currently in the circular buffer which can be
 * read in a contiguous block.
 */
static inline uint32_t
tx_circ_buffer_bytes_enqueued_contig(TX_CIRC_BUFFER *cb)
{
    uint32_t bytes_enqueued = cb->enqueued_bytes;
    uint32_t bytes_to_end = cb->capacity - cb->read_offset;
    if (bytes_enqueued > bytes_to_end)
        return bytes_to_end;
    else
        return bytes_enqueued;
}

/**
 * Returns a pointer to the buffer which was given in \a tx_circ_buffer_init().
 */
static inline void *
tx_circ_buffer_get_buffer(TX_CIRC_BUFFER *cb)
{
    return cb->buf;
}

/**
 * Returns the total capacity of the circular buffer.
 */
static inline uint32_t
tx_circ_buffer_get_capacity(TX_CIRC_BUFFER *cb)
{
    return cb->capacity;
}

/**
 * Copy the data from \a buf into the circular buffer.
 *
 * The caller must ensure that there is sufficient space in the circular buffer
 * before calling this function.
 */
static inline void
tx_circ_buffer_write(TX_CIRC_BUFFER *cb, const void *buf, uint32_t length)
{
    const uint8_t *p = buf;

    /* Assert that there is sufficient space. */
    ASSERT(tx_circ_buffer_bytes_available(cb) >= length);

    /* Compute the position of where we should write to. */
    uint32_t write_offset = cb->read_offset + cb->enqueued_bytes;
    if (write_offset >= cb->capacity)
        write_offset -= cb->capacity;

    /* Copy to the block between the write offset and the end of the buffer. */
    uint32_t chunk_before_wrap = cb->capacity - write_offset;
    if (chunk_before_wrap > length)
        chunk_before_wrap = length;

    memcpy(cb->buf + write_offset, p, chunk_before_wrap);

    /* Copy any remainder if it wrapped in the buffer. */
    if (chunk_before_wrap < length)
        memcpy(cb->buf, p + chunk_before_wrap, length - chunk_before_wrap);

    /* Account for the new bytes we have just written. */
    cb->enqueued_bytes += length;
}

static inline void
tx_circ_buffer_write_hdr_data(TX_CIRC_BUFFER *cb, aligned_tp_hdr_t *hdr, void *data, uint32_t length)
{
    const uint8_t *p = data;

    /* Assert that there is sufficient space. */
    ASSERT(tx_circ_buffer_bytes_available(cb) >= length);

    /* Compute the position of where we should write to. */
    uint32_t write_offset = cb->read_offset + cb->enqueued_bytes;
    if (write_offset >= cb->capacity)
        write_offset -= cb->capacity;

    /* Write header and first byte of payload (knowing that sizeof(tp_hdr_t)==3) */
    *(aligned_tp_hdr_t *)(cb->buf + write_offset)           = *hdr;
    *(uint8_t *)(cb->buf + write_offset + sizeof(tp_hdr_t)) = p[0];
    write_offset += (sizeof(tp_hdr_t) + 1);

    /* Copy to the block between the write offset and the end of the buffer. */
    uint32_t chunk_before_wrap = cb->capacity - write_offset;
    if (chunk_before_wrap > length)
        chunk_before_wrap = length;

    memcpy(cb->buf + write_offset, p + 1, chunk_before_wrap);

    /* Copy any remainder if it wrapped in the buffer. */
    if (chunk_before_wrap < length)
        memcpy(cb->buf, p + 1 + chunk_before_wrap, length - chunk_before_wrap);

    /* Account for the new bytes we have just written. */
    cb->enqueued_bytes += length;
}

/**
 * Rewind a buffer to reclaim bytes which have just been read.
 */
static inline void
tx_circ_buffer_unread(TX_CIRC_BUFFER *cb, uint32_t length)
{
    ASSERT(tx_circ_buffer_bytes_available(cb) >= length);

    cb->enqueued_bytes += length;

    if (cb->read_offset >= length)
        cb->read_offset -= length;
    else
        cb->read_offset += (cb->capacity - length);
}

/**
 * Rewind a buffer to discard bytes which have just been written.
 */
static inline void
tx_circ_buffer_unwrite(TX_CIRC_BUFFER *cb, uint32_t length)
{
    ASSERT(tx_circ_buffer_bytes_enqueued(cb) >= length);
    cb->enqueued_bytes -= length;
}

/**
 * Copy the data from the circular buffer into \a buf without removing it.
 *
 * The caller must ensure that there is sufficient data in the circular buffer
 * before calling this function.
 */
static inline void
tx_circ_buffer_peek(TX_CIRC_BUFFER *cb, void *buf, uint32_t length)
{
    uint8_t *p = buf;

    /* Assert that there is sufficient space. */
    ASSERT(tx_circ_buffer_bytes_enqueued(cb) >= length);

    /* Copy to the block between the read offset and the end of the buffer. */
    uint32_t chunk_before_wrap = cb->capacity - cb->read_offset;
    if (chunk_before_wrap > length)
        chunk_before_wrap = length;

    memcpy(p, cb->buf + cb->read_offset, chunk_before_wrap);

    /* Copy any remainder if it wrapped in the buffer. */
    if (chunk_before_wrap < length)
        memcpy(p + chunk_before_wrap, cb->buf, length - chunk_before_wrap);
}

/**
 * Copy the data from the circular buffer into \a buf.
 *
 * The caller must ensure that there is sufficient data in the circular buffer
 * before calling this function.
 */
static inline void
tx_circ_buffer_read(TX_CIRC_BUFFER *cb, void *buf, uint32_t length)
{
    /* Read is the same as peek, but then we take it out of the buffer. */
    tx_circ_buffer_peek(cb, buf, length);

    /* Account for the new bytes we have just read. */
    cb->enqueued_bytes -= length;
    cb->read_offset += length;
    if (cb->read_offset >= cb->capacity)
        cb->read_offset -= cb->capacity;
}

/**
 * Discard bytes from the buffer without reading them.
 */
static inline void
tx_circ_buffer_discard(TX_CIRC_BUFFER *cb, uint32_t length)
{
    ASSERT(tx_circ_buffer_bytes_enqueued(cb) >= length);

    cb->enqueued_bytes -= length;
    cb->read_offset += length;
    if (cb->read_offset >= cb->capacity)
        cb->read_offset -= cb->capacity;
}

/**
 * Locate byte in enqueued bytes, if found, return offset,
 * from read_offset, if not found, return enqueued bytes
 */
static inline int
tx_circ_buffer_locate(TX_CIRC_BUFFER *cb, uint8_t byte, int step)
{
    int count = 0;
    uint32_t tmp_offset = cb->read_offset;
    uint8_t  *p = cb->buf + tmp_offset;

    while(*p!=byte && (count < cb->enqueued_bytes))
    {
        p+=step;
        tmp_offset+=step;
        if (tmp_offset <= cb->capacity)
        {
            tmp_offset -= cb->capacity;
            p          -= cb->capacity;
        }
        count+=step;
    }
    return count;
}
#endif
