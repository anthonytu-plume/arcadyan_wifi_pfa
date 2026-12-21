/*
 * Broadcom SDK
 * Copyright (c) 2026 Broadcom Limited
 * Broadcom Proprietary and Confidential. All rights reserved
 */

#ifndef BLACKHAWK7_L8P2_UCODE_H
#define BLACKHAWK7_L8P2_UCODE_H

#include <phymod/phymod.h>

#define BLACKHAWK7_V1L8P2_UCODE_IMAGE_VERSION "D005_02"  /* matches the version number from microcode */
#define BLACKHAWK7_V1L8P2_UCODE_IMAGE_SIZE    119552
#define BLACKHAWK7_V1L8P2_UCODE_STACK_SIZE    0x9F2
#define BLACKHAWK7_V1L8P2_UCODE_IMAGE_CRC     0xBCA4

#define BLACKHAWK7_V2L8P2_UCODE_IMAGE_VERSION "D005_24"  /* matches the version number from microcode */
#define BLACKHAWK7_V2L8P2_UCODE_IMAGE_SIZE    122080
#define BLACKHAWK7_V2L8P2_UCODE_STACK_SIZE    0x9F2
#define BLACKHAWK7_V2L8P2_UCODE_IMAGE_CRC     0x0F0D

#define BLACKHAWK7_V2L8P2_FLR_UCODE_IMAGE_VERSION "D005_24"  /* matches the version number from microcode */
#define BLACKHAWK7_V2L8P2_FLR_UCODE_IMAGE_SIZE    118992
#define BLACKHAWK7_V2L8P2_FLR_UCODE_STACK_SIZE    0x9F2
#define BLACKHAWK7_V2L8P2_FLR_UCODE_IMAGE_CRC     0x3CC1

extern unsigned char*  blackhawk7_l8p2_ucode_get(uint8_t afe_rev_a0, uint8_t flr_ucode);

#endif
