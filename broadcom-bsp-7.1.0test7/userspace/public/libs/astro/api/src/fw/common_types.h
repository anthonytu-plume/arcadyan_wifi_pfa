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

/*
 * common_types.h
 *
 *  Created on: Apr 28, 2025
 *      Author: mp904354
 */

#pragma once
#include <stdint.h>
#include "defines_fw.h"
#include "host_msg_def.h"

typedef volatile uint32_t* reg_ptr_t;
typedef int16_t tap_t;

// Those values are limited by the max step size of the PHS (6)
// FIXME: Should we not limit the sum to 6
static const uint8_t ROAM_STEP_SIZE = 4; // Step to move the roam
static const uint8_t CDR_STEP_SIZE = 4;
static const uint16_t NR_PI_PER_SAMPLE = 128;

typedef union{
    uint16_t all;
    struct{
        uint16_t pi:7;
        uint16_t sample:5;
        uint16_t word:4;
    };
} roam_pos_t;

// it can take up to 300ns to settle (32*128/ROAM_STEP_SIZE*32/(50GHz) = 2621/ROAM_STEP_SIZE ns)
static const uint32_t   MAX_ROAM_SETTLE_TIME_NS=2621/ROAM_STEP_SIZE;

static const roam_pos_t ROAM_ONE_SAMPLE={.pi=0,.sample=1,.word=0};
static const roam_pos_t ROAM_POS_ZERO = {.all=0};
static const roam_pos_t ROAM_POS_REF = {.pi=0,.sample=0,.word=0}; // FIXME: Could we use ROAM_POS_CENTER_REF ?
static const roam_pos_t ROAM_POS_INVALID = {.all=~0};

static const uint8_t LAMBDA_ONE = 0x10;

static const uint8_t LOG2_NR_ROAMS_PER_STAT_BLOCK = 5; // 32 samples per block of 1024 samples in OS1 and OS2

static const SerdesMode_t PAM4_100G_MM = {.symbol_type=PAM4, .os_type=OS1, .pd_type=MPD};
static const SerdesMode_t PAM4_50G     = {.symbol_type=PAM4, .os_type=OS2, .pd_type=APD};
static const SerdesMode_t PAM4_50G_MM  = {.symbol_type=PAM4, .os_type=OS2, .pd_type=MPD};
static const SerdesMode_t NRZ_50G_MM   = {.symbol_type=NRZ,  .os_type=OS1, .pd_type=MPD};
static const SerdesMode_t NRZ_25G      = {.symbol_type=NRZ,  .os_type=OS2, .pd_type=APD};
static const SerdesMode_t NRZ_25G_MM   = {.symbol_type=NRZ,  .os_type=OS2, .pd_type=MPD};
static const SerdesMode_t NRZ_10G      = {.symbol_type=NRZ,  .os_type=OS5, .pd_type=APD};
static const SerdesMode_t NRZ_10G_MM   = {.symbol_type=NRZ,  .os_type=OS5, .pd_type=MPD};

typedef enum {
    FfeTapNum_FFED = 32,
    FfeTapNum_FFET = 8,
    FfeTapNum_FFER = 32,
    FfeTapNum_MLSE = 6,
} ffe_tap_num_t;


static const int FFED_FFET_OFFSET_OS1_OS2 = 5; // Offset between main tap of FFED and FFET for OS1 and OS2
static const uint32_t FFET_TAP_MASK = MASK_N_BITS(FfeTapNum_FFET);
static const uint32_t FFED_TAP_MASK = MASK_N_BITS(FfeTapNum_FFED);
static const uint32_t FFET_TAP_MASK_OS5 = MASK_N_BITS(5);
static const uint32_t FFED_TAP_MASK_OS5 = (0x7) | (0x7<<5) | (0x7<<10) | (0x7<<15) | (0x7<<20); // pattern [1 1 1 0 0] repeated 5 times
static const uint32_t MLSE_TAP_MASK = (0x6<<3) | (0x6); // Main tap is not updated

typedef enum {
    SampleType_All  = 0,
    SampleType_Data = 1,
    SampleType_Edge = 2,
} sample_type_t;

typedef enum {
    Prbs9  = 1,
    Prbs31 = 5,
    Prbs13 = 10,
} prbs_t;

// Distance between constellation point +1 and -1 (note that in NRZ +3/-3 are used
static const uint16_t DEC_LEV_ONE_NRZ  = 384>>1;  // Reduced to avoid clipping of FFE
static const uint16_t DEC_LEV_ONE_PAM4 = 512>>1;
static const uint32_t POWER_CONST_NRZ  = 9*DEC_LEV_ONE_NRZ*DEC_LEV_ONE_NRZ;
static const uint32_t POWER_CONST_PAM4 = (10*DEC_LEV_ONE_PAM4*DEC_LEV_ONE_PAM4)>>1;

static const uint16_t LMS_ACC_CYCLES_UNLIMITED = ~0;

static const uint8_t AGC_INTERP_GAIN_ONE = 0x10; // Interpolator gain

typedef host_msg_serdes_enable_req_t serdes_cfg_t;
