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

/**
 * \file
 * Provide a primitive circular buffer
 */

#include <string.h>

typedef int (*read_bytes_fptr)(uint32_t, uint8_t*, uint32_t);
typedef int (*write_bytes_fptr)(uint32_t, uint8_t*, uint32_t);

/**

 * Defines a circular buffer structure.
 *
 * The position of the next byte to be written to can be deduced from \a
 * read_offset + \a enqueued_bytes.
 *
 * The memory of the buffer \a buf, and of the struct itself, is not managed by
 * the circular buffer and should be performed exernally.
 */
typedef struct TX_CIRC_BUFFER_HOST_STRUCT
{
    /** Pointer to the astro memory used for the circular buffer. */
    uint8_t *astro_buf_addr;
    /** Size of the region pointed to by buf. */
    uint32_t capacity;
    /** Position of the next byte to be read within the circular buffer. */
    /** Local copy of astro field */
    uint32_t read_offset;
    /** Address of astro field */
    uint64_t astro_read_offset_addr;
    /** Number of bytes enqueued into the circular buffer. */
    /** Local copy of astro field */
    uint32_t enqueued_bytes;
    /** Address of astro field */
    uint64_t astro_enqueued_bytes_addr;
    /* Function that can read bytes */
    read_bytes_fptr  read_bytes;
    /* Function that can write bytes */
    write_bytes_fptr write_bytes;
} TX_CIRC_BUFFER_HOST;

/**
 * Initialise a circular buffer with the given buffer and capacity.
 */
static inline void
tx_circ_buffer_init(TX_CIRC_BUFFER_HOST *cb, uint8_t *buf, uint32_t capacity,
                    uint64_t read_offset_addr, uint64_t enqueued_bytes_addr,
                    read_bytes_fptr read_bytes, write_bytes_fptr write_bytes)
{
    cb->astro_buf_addr = buf;
    cb->capacity = capacity;
    cb->enqueued_bytes = 0;
    cb->astro_enqueued_bytes_addr = enqueued_bytes_addr;
    cb->read_offset = 0;
    cb->astro_read_offset_addr = read_offset_addr;
    cb->read_bytes = read_bytes;
    cb->write_bytes = write_bytes;
}

/**
# * Update circular buffer fields on host.
# */
static inline int
tx_circ_buffer_update_host(TX_CIRC_BUFFER_HOST *cb)
{
    int rv;
    rv = cb->read_bytes(cb->astro_enqueued_bytes_addr, (uint8_t *)&cb->enqueued_bytes, 4);
    if(!rv) rv = cb->read_bytes(cb->astro_read_offset_addr, (uint8_t *)&cb->read_offset, 4);
    return rv;
}

/**
# * Update circular buffer fields on astro.
# */
static inline int
tx_circ_buffer_update_astro(TX_CIRC_BUFFER_HOST *cb)
{
    int rv;
    rv = cb->write_bytes(cb->astro_enqueued_bytes_addr, (uint8_t *)&cb->enqueued_bytes, 4);
    if(!rv) rv = cb->write_bytes(cb->astro_read_offset_addr, (uint8_t *)&cb->read_offset, 4);
    return rv;
}

/**
 * Returns the number of bytes that can be inserted into the circular buffer
 * before it is full.
 */
static inline uint32_t
tx_circ_buffer_bytes_available(TX_CIRC_BUFFER_HOST *cb)
{
    return cb->capacity - cb->enqueued_bytes;
}

/**
 * Returns the number of bytes currently in the circular buffer.
 */
static inline uint32_t
tx_circ_buffer_bytes_enqueued(TX_CIRC_BUFFER_HOST *cb)
{
    return cb->enqueued_bytes;
}

/**
 * Returns the number of bytes currently in the circular buffer which can be
 * read in a contiguous block.
 */
static inline uint32_t
tx_circ_buffer_bytes_enqueued_contig(TX_CIRC_BUFFER_HOST *cb)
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
tx_circ_buffer_get_buffer(TX_CIRC_BUFFER_HOST *cb)
{
    return cb->astro_buf_addr;
}

/**
 * Returns the total capacity of the circular buffer.
 */
static inline uint32_t
tx_circ_buffer_get_capacity(TX_CIRC_BUFFER_HOST *cb)
{
    return cb->capacity;
}


/**
 * Rewind a buffer to reclaim bytes which have just been read.
 */
static inline int
tx_circ_buffer_unread(TX_CIRC_BUFFER_HOST *cb, uint32_t length)
{
    if(tx_circ_buffer_bytes_available(cb) < length) { return 1; }

    cb->enqueued_bytes += length;

    if (cb->read_offset >= length)
        cb->read_offset -= length;
    else
        cb->read_offset += (cb->capacity - length);

    return 0;
}

/**
 * Rewind a buffer to discard bytes which have just been written.
 */
static inline int
tx_circ_buffer_unwrite(TX_CIRC_BUFFER_HOST *cb, uint32_t length)
{
    if(tx_circ_buffer_bytes_enqueued(cb) < length) { return 1; }
    cb->enqueued_bytes -= length;
    return 0;
}

/**
 * Copy the data from the circular buffer into \a buf without removing it.
 *
 * The caller must ensure that there is sufficient data in the circular buffer
 * before calling this function.
 */
static inline int
tx_circ_buffer_peek(TX_CIRC_BUFFER_HOST *cb, void *buf, uint32_t length)
{
    int rv = 0;
    uint8_t *p = (uint8_t *)buf;

    if(tx_circ_buffer_bytes_enqueued(cb) < length) { return 1; }

    /* Copy to the block between the read offset and the end of the buffer. */
    uint32_t chunk_before_wrap = cb->capacity - cb->read_offset;
    if (chunk_before_wrap > length)
        chunk_before_wrap = length;

    rv = cb->read_bytes((uint64_t)(cb->astro_buf_addr + cb->read_offset), p, chunk_before_wrap);

    if(!rv)
    {
        /* Copy any remainder if it wrapped in the buffer. */
        if (chunk_before_wrap < length)
            rv = cb->read_bytes((uint64_t)cb->astro_buf_addr, p + chunk_before_wrap, length - chunk_before_wrap);
    }

    return rv;
}

/**
 * Copy the data from the circular buffer into \a buf.
 *
 * The caller must ensure that there is sufficient data in the circular buffer
 * before calling this function.
 */
static inline int
tx_circ_buffer_read(TX_CIRC_BUFFER_HOST *cb, void *buf, uint32_t length)
{
#if DEBUG==1
    printf("INFO: tx_circ_buffer_read: a read_offset: %d\n", cb->read_offset);
#endif
    /* Read is the same as peek, but then we take it out of the buffer. */
    if(tx_circ_buffer_peek(cb, buf, length)) { return 1; }

    /* Account for the new bytes we have just read. */
    cb->enqueued_bytes -= length;
    cb->read_offset += length;

    if (cb->read_offset >= cb->capacity)
        cb->read_offset -= cb->capacity;

#if DEBUG==1
    printf("INFO: tx_circ_buffer_read: b read_offset: %d\n", cb->read_offset);
#endif
    return 0;
}


/**
 * Discard bytes from the buffer without reading them.
 */
static inline int
tx_circ_buffer_discard(TX_CIRC_BUFFER_HOST *cb, uint32_t length)
{
    if(tx_circ_buffer_bytes_enqueued(cb) < length) { return 1; }

    cb->enqueued_bytes -= length;
    cb->read_offset += length;
    if (cb->read_offset >= cb->capacity)
        cb->read_offset -= cb->capacity;

    return 0;
}
