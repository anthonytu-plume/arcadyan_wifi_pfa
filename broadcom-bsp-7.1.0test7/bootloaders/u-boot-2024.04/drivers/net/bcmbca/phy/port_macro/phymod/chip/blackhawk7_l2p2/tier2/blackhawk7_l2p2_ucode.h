/*
 * Broadcom SDK
 * Copyright (c) 2026 Broadcom Limited
 * Broadcom Proprietary and Confidential. All rights reserved
 */

#ifndef BLACKHAWK7_L2P2_UCODE_H
#define BLACKHAWK7_L2P2_UCODE_H

#include <phymod/phymod.h>

#define BLACKHAWK7_L2P2_UCODE_IMAGE_VERSION "D005_21"  /* matches the version number from microcode */
#define BLACKHAWK7_L2P2_UCODE_IMAGE_SIZE    125392
#define BLACKHAWK7_L2P2_UCODE_STACK_SIZE    0x10C8
#define BLACKHAWK7_L2P2_UCODE_DR_CODE_SIZE_KB    0x3
#define BLACKHAWK7_L2P2_UCODE_IMAGE_CRC     0xD188

#define BLACKHAWK7_L2P2_FLR_UCODE_IMAGE_VERSION "D005_21"  /* matches the version number from microcode */
#define BLACKHAWK7_L2P2_FLR_UCODE_IMAGE_SIZE    122336
#define BLACKHAWK7_L2P2_FLR_UCODE_STACK_SIZE    0x10C8
#define BLACKHAWK7_L2P2_FLR_UCODE_DR_CODE_SIZE_KB    0x3
#define BLACKHAWK7_L2P2_FLR_UCODE_IMAGE_CRC     0x2FDE

extern unsigned char* blackhawk7_l2p2_ucode_get(uint8_t flr_ucode);

#endif
