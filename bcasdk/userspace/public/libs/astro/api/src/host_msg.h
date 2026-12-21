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

typedef struct PACKED_ATTR
{
    uint16_t length;
    uint8_t  ec;
    uint8_t  msg_id;
} host_msg_hdr_t;

int host_mgr_capture_eye_diagram( host_msg_eye_req_t req, uint16_t mask, uint16_t div,
                                  uint32_t timeout_msecs );

OSType_t get_os_mode(astro_serdes_mode_t serdes_mode);
SymbolType_t get_symbol_type(astro_serdes_mode_t serdes_mode);
PDType_t get_pd_type(astro_serdes_mode_t serdes_mode);
astro_serdes_mode_t get_cached_serdes_mode(void);

int get_userdata(void* out_userdata);
int read_fw_struct(uint32_t addr, void* out_struct, uint32_t struct_size);
