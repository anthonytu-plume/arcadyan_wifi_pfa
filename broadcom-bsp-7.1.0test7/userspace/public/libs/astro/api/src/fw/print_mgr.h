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

#ifndef PRINT_MGR_H
#define PRINT_MGR_H

#include "defines_fw.h"
#include "tx_circ_buffer.h"

typedef struct print_mgr_t print_mgr_t;

typedef enum {
    PrintMgrNotConfigured = 0,
    PrintMgrConfigured    = 1,
} print_mgr_cfg_t;

#define HDR_BYTE 0xa5

typedef struct {
    TX_CIRC_BUFFER *cb;
    uint8_t    msg_num;
    uint8_t    blocking;
    uint8_t    overwrite;
    uint8_t    reserved;
} PACKED_ATTR print_circular_buff_t;

void print_mgr_init(print_mgr_t *print_mgr);
void print_mgr_config(print_mgr_t *print_mgr);
void print_mgr_start(print_mgr_t *print_mgr);
int print_mgr_add(print_mgr_t *print_mgr, uint8_t *data, int len);

static inline print_mgr_t* get_print_mgr(void){
    extern print_mgr_t print_mgr;
    return &print_mgr;
}

#endif /* PRINT_MGR_H */
