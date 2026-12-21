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

#ifndef USERDATA_H
# define USERDATA_H

#include <stdint.h>
#include "defines_fw.h"
#include "print_mgr_imp.h"
#include "buildinfo.h"

typedef struct {
    uint32_t lane_ctxt_addr;
    uint16_t lane_ctxt_size;
    uint16_t lane_ctrl_offset;
    uint16_t serdes_cfg_offset;
    uint16_t bootstrap_result_offset;
    uint8_t  nr_lanes_imp;
    uint8_t  reserved;
} PACKED_ATTR LayoutInfo_t;

/* The following is needed to ensure the UserReadConsts_t
structure is the correct size when not being compiled for
firepath/astro, i.e. that pointer sizes are fixed to 32 bit */
#ifdef __FIREPATH__
typedef const BuildInfo_t*   const_BuildInfo_t_ptr;
typedef const LayoutInfo_t*  const_LayoutInfo_t;
typedef const print_mgr_t*   const_print_mgr_t;
#else
typedef const uint32_t       const_BuildInfo_t_ptr;
typedef const uint32_t       const_LayoutInfo_t;
typedef const uint32_t       const_print_mgr_t;
#endif

typedef struct {
    const uint32_t          user_consts_ver;
    const_BuildInfo_t_ptr   build_info;
    const_LayoutInfo_t      layout_info;
    const_print_mgr_t       print_mgr;
} PACKED_ATTR UserReadConsts_t;

void userData_publish(void);

#endif
