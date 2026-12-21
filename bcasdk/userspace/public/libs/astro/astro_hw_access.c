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
 * Astro Hardware Access Functions
 * 
 * Provides hardware register and memory access for Astro API
 * using board device driver ioctl interface.
 */

#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <time.h>
#include "board.h"

#define BOARD_DEVICE_NAME "/dev/brcmboard"

/**
 * Read 32-bit register value
 */
int astro_redwood_a0_reg_read32(uint32_t address, uint32_t *value)
{
    BOARD_MEMACCESS_IOCTL_PARMS parms;
    int fd;
    char buf[16];
    
    if ((fd = open(BOARD_DEVICE_NAME, O_RDWR)) < 0)
    {
        fprintf(stderr, "astro: Can't open %s\n", BOARD_DEVICE_NAME);
        return -1;
    }
    
    parms.address = address;
    parms.size = 4;
    parms.space = BOARD_MEMACCESS_IOCTL_SPACE_REG;
    parms.count = 1;
    parms.buf = buf;
    parms.op = BOARD_MEMACCESS_IOCTL_OP_READ;
    
    if (ioctl(fd, BOARD_IOCTL_MEM_ACCESS, &parms) < 0)
    {
        close(fd);
        return -1;
    }
    
    *value = *(uint32_t *)buf;
    close(fd);
    
    return 0;
}

/**
 * Write 32-bit register value
 */
int astro_redwood_a0_reg_write32(uint32_t address, uint32_t value)
{
    BOARD_MEMACCESS_IOCTL_PARMS parms;
    int fd;
    char buf[16];
    
    if ((fd = open(BOARD_DEVICE_NAME, O_RDWR)) < 0)
    {
        fprintf(stderr, "astro: Can't open %s\n", BOARD_DEVICE_NAME);
        return -1;
    }
    
    parms.address = address;
    parms.size = 4;
    parms.space = BOARD_MEMACCESS_IOCTL_SPACE_REG;
    parms.count = 1;
    *(uint32_t *)buf = value;
    parms.buf = buf;
    parms.op = BOARD_MEMACCESS_IOCTL_OP_WRITE;
    
    if (ioctl(fd, BOARD_IOCTL_MEM_ACCESS, &parms) < 0)
    {
        close(fd);
        return -1;
    }
    
    close(fd);
    return 0;
}

/**
 * Read memory bytes
 */
int astro_redwood_a0_mem_read8(uint32_t address, uint8_t *buff, uint32_t len)
{
    BOARD_MEMACCESS_IOCTL_PARMS parms;
    int fd;
    uint32_t offset = 0;
    uint32_t chunk = (uint32_t)getpagesize();

    if ((fd = open(BOARD_DEVICE_NAME, O_RDWR)) < 0)
    {
        fprintf(stderr, "astro: Can't open %s\n", BOARD_DEVICE_NAME);
        return -1;
    }

    while (offset < len)
    {
        uint32_t n = len - offset;
        if (n > chunk)
            n = chunk;

        parms.address = address + offset;
        parms.size = 1;
        parms.space = BOARD_MEMACCESS_IOCTL_SPACE_REG;
        parms.count = n;
        parms.buf = (char *)(buff + offset);
        parms.op = BOARD_MEMACCESS_IOCTL_OP_READ;

        if (ioctl(fd, BOARD_IOCTL_MEM_ACCESS, &parms) < 0)
        {
            close(fd);
            return -1;
        }
        offset += n;
    }

    close(fd);
    return 0;
}

/**
 * Write memory bytes
 */
int astro_redwood_a0_mem_write8(uint32_t address, uint8_t *buff, uint32_t len)
{
    BOARD_MEMACCESS_IOCTL_PARMS parms;
    int fd;
    uint32_t offset = 0;
    uint32_t chunk = (uint32_t)getpagesize();

    if ((fd = open(BOARD_DEVICE_NAME, O_RDWR)) < 0)
    {
        fprintf(stderr, "astro: Can't open %s\n", BOARD_DEVICE_NAME);
        return -1;
    }

    while (offset < len)
    {
        uint32_t n = len - offset;
        if (n > chunk)
            n = chunk;

        parms.address = address + offset;
        parms.size = 1;
        parms.space = BOARD_MEMACCESS_IOCTL_SPACE_REG;
        parms.count = n;
        parms.buf = (char *)(buff + offset);
        parms.op = BOARD_MEMACCESS_IOCTL_OP_WRITE;

        if (ioctl(fd, BOARD_IOCTL_MEM_ACCESS, &parms) < 0)
        {
            close(fd);
            return -1;
        }
        offset += n;
    }

    close(fd);
    return 0;
}

/**
 * Delay for specified milliseconds
 */
void astro_redwood_a0_delay_ms(uint32_t ms)
{
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000;
    nanosleep(&ts, NULL);
}
