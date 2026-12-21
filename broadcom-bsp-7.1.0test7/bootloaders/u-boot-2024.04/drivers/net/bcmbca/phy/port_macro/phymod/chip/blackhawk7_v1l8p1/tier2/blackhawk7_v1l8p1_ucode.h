/*
 * Broadcom SDK
 * Copyright (c) 2026 Broadcom Limited
 * Broadcom Proprietary and Confidential. All rights reserved
 */

#ifndef blackhawk_v1l8p1_ucode_H_
#define blackhawk_v1l8p1_ucode_H_ 

#include <phymod/phymod.h>

#define BLACKHAWK7_V1L8P1_UCODE_IMAGE_VERSION "D005_18"  /* matches the version number from microcode */
#define BLACKHAWK7_V1L8P1_UCODE_IMAGE_SIZE    122256
#define BLACKHAWK7_V1L8P1_UCODE_STACK_SIZE    0x9F2
#define BLACKHAWK7_V1L8P1_UCODE_IMAGE_CRC     0xDB0D

#define BLACKHAWK7_V1L8P1_FLR_UCODE_IMAGE_VERSION "D005_18"  /* matches the version number from microcode */
#define BLACKHAWK7_V1L8P1_FLR_UCODE_IMAGE_SIZE    119200
#define BLACKHAWK7_V1L8P1_FLR_UCODE_STACK_SIZE    0x9F2
#define BLACKHAWK7_V1L8P1_FLR_UCODE_IMAGE_CRC     0xAD73

extern unsigned char*  blackhawk7_v1l8p1_ucode_get(void);
extern unsigned char*  blackhawk7_v1l8p1_flr_ucode_get(void);

#endif


