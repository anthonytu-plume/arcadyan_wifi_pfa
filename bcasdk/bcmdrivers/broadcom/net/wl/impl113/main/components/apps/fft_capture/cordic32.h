/*
 * Broadcom AirIQ
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: cordic32.h 729449 2017-10-31 22:40:50Z $
 */

#ifndef __CORDIC32_H___
#define __CORDIC32_H___

/* Cordic in 30 bit signed fixed point math */
/* Function is valid for arguments in range -pi/2 -- pi/2 */
/* for values pi/2--pi: value = half_pi-(theta-half_pi) and similarly for values -pi---pi/2 */
/*  */
/* 1.0 = 268435456 */
/* 1/k = 0.6072529350088812561694 */
/* pi = 3.1415926536897932384626 */
/* Constants */
#define cordic_1K   0x09B74EDA
#define half_pi     0x1921FB54
#define CORDIC_MUL  268435455
#define CORDIC_NTAB 30
static int cordic_ctab [] = { 0x0C90FDAA, 0x076B19C1, 0x03EB6EBF, 0x01FD5BA9, 0x00FFAADD,
	0x007FF556, 0x003FFEAA, 0x001FFFD5, 0x000FFFFA, 0x0007FFFF, 0x0003FFFF, 0x0001FFFF,
	0x0000FFFF, 0x00007FFF, 0x00003FFF, 0x00001FFF, 0x00000FFF, 0x000007FF, 0x000003FF,
	0x000001FF, 0x000000FF, 0x0000007F, 0x0000003F, 0x0000001F, 0x0000000F, 0x00000007,
	0x00000003, 0x00000001, 0x00000000, 0x00000000, };

static void cordic32(int theta, int *s, int *c, int n)
{
	int k, d, tx, ty, tz;
	int x    = cordic_1K, y = 0, z;
	int cmul = 1, smul = 1;

	while (1) {
		if (theta > (2 * half_pi)) {
			theta -= 4 * half_pi;
			continue;
		}
		if (theta < (-2 * half_pi)) {
			theta += 4 * half_pi;
			continue;
		}
		if (theta > half_pi) {
			theta = theta - 2 * half_pi;
			cmul  = -1;
			smul  = -1;
		}
		if (theta < -half_pi) {
			theta = theta + 2 * half_pi;
			cmul  = -1;
			smul  = -1;
		}
		break;
	}

	z = theta;

	n = (n > CORDIC_NTAB) ? CORDIC_NTAB : n;
	for (k = 0; k < n; ++k) {
		d = z >> 29;
		/* get sign. for other architectures, you might want to
		 * use the more portable version */
		/* d = z>=0 ? 0 : -1; */
		tx = x - (((y >> k) ^ d) - d);
		ty = y + (((x >> k) ^ d) - d);
		tz = z - ((cordic_ctab[k] ^ d) - d);
		x  = tx; y = ty; z = tz;
	}
#ifndef MIN
#define MAX(X, Y) ((X) > (Y) ? (X) : (Y))
#define MIN(X, Y) ((X) > (Y) ? (Y) : (X))
#endif
	/* x and y should never exceed +/-1. */
	x  = MIN( MAX(x, -CORDIC_MUL), CORDIC_MUL);
	y  = MIN( MAX(y, -CORDIC_MUL), CORDIC_MUL);
	*c = cmul * x; *s = smul * y;
}

#endif /* CORDIC32_H */
