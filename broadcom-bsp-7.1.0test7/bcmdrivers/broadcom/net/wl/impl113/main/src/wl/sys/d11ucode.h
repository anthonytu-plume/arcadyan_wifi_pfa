/*
 * Microcode declarations for Broadcom 802.11abg
 * Networking Adapter Device Driver.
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
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: d11ucode.h 876604 2026-07-28 10:41:41Z $
 */

#ifndef _D11UCODE_H_
#define _D11UCODE_H_
#define CHARS_TO_INT(a, b, c, d)		(d << 24) | (c << 16) | (b << 8) | a

/* ucode and inits structure */
typedef struct d11init {
	uint16	addr;
	uint16	size;
	uint32	value;
} d11init_t;

/* Rev 134 = 6726 */
extern CONST uint32 d11ucode134[];
extern CONST uint d11ucode134sz;
extern CONST uint32 d11ucode_mu134[];
extern CONST uint d11ucode_mu134sz;
extern CONST uint32 d11psmr_label_mu134sz;
extern CONST uint32 d11psmr_label_mu134[];
extern CONST uint32 d11ucode_btcxmu134[];
extern CONST uint d11ucode_btcxmu134sz;
extern CONST uint32 d11psmr_label_btcxmu134sz;
extern CONST uint32 d11psmr_label_btcxmu134[];
extern CONST uint32 d11ucode_btcxeci134[];
extern CONST uint d11ucode_btcxeci134sz;
extern CONST uint32 d11psmr_label_btcxeci134sz;
extern CONST uint32 d11psmr_label_btcxeci134[];
extern CONST uint32 d11ucode_btcxecieap134[];
extern CONST uint d11ucode_btcxecieap134sz;
extern CONST uint32 d11psmr_label_btcxecieap134sz;
extern CONST uint32 d11psmr_label_btcxecieap134[];

/* Rev 134.1 */
extern CONST uint32 d11ucode134_1[];
extern CONST uint d11ucode134_1sz;
extern CONST uint32 d11ucode_mu134_1[];
extern CONST uint d11ucode_mu134_1sz;
extern CONST uint32 d11psmr_label_mu134_1sz;
extern CONST uint32 d11psmr_label_mu134_1[];
extern CONST uint32 d11ucode_btcxmu134_1[];
extern CONST uint d11ucode_btcxmu134_1sz;
extern CONST uint32 d11psmr_label_btcxmu134_1sz;
extern CONST uint32 d11psmr_label_btcxmu134_1[];
extern CONST uint32 d11ucode_btcxeci134_1[];
extern CONST uint d11ucode_btcxeci134_1sz;
extern CONST uint32 d11psmr_label_btcxeci134_1sz;
extern CONST uint32 d11psmr_label_btcxeci134_1[];
extern CONST uint32 d11ucode_btcxecieap134_1[];
extern CONST uint d11ucode_btcxecieap134_1sz;
extern CONST uint32 d11psmr_label_btcxecieap134_1sz;
extern CONST uint32 d11psmr_label_btcxecieap134_1[];

/* Rev 135 = 6765 */
extern CONST uint32 d11ucode135[];
extern CONST uint d11ucode135sz;
extern CONST uint32 d11ucode_mu135[];
extern CONST uint d11ucode_mu135sz;
extern CONST uint32 d11psmr_label_mu135sz;
extern CONST uint32 d11psmr_label_mu135[];
extern CONST uint32 d11ucode_btcxmu135[];
extern CONST uint d11ucode_btcxmu135sz;
extern CONST uint32 d11psmr_label_btcxmu135sz;
extern CONST uint32 d11psmr_label_btcxmu135[];
extern CONST uint32 d11ucode_btcxeci135[];
extern CONST uint d11ucode_btcxeci135sz;
extern CONST uint32 d11psmr_label_btcxeci135sz;
extern CONST uint32 d11psmr_label_btcxeci135[];
extern CONST uint32 d11ucode_btcxecieap135[];
extern CONST uint d11ucode_btcxecieap135sz;
extern CONST uint32 d11psmr_label_btcxecieap135sz;
extern CONST uint32 d11psmr_label_btcxecieap135[];
extern CONST uint32 d11ucode_btcx135[];
extern CONST uint d11ucode_btcx135sz;

/* rev136 = .11be 4x4 160MHz 5G/6G core (e.g. as used in bcm6766) */
extern CONST uint32 d11ucode_mu136[];
extern CONST uint d11ucode_mu136sz;
extern CONST uint32 d11psmr_label_mu136sz;
extern CONST uint32 d11psmr_label_mu136[];
extern CONST uint32 d11psmr_label_btcxmu136sz;
extern CONST uint32 d11psmr_label_btcxmu136[];
extern CONST uint32 d11ucode_btcxmu136[];
extern CONST uint d11ucode_btcxmu136sz;
extern CONST uint32 d11ucode_btcxeci136[];
extern CONST uint d11ucode_btcxeci136sz;
extern CONST uint32 d11psmr_label_btcxeci136sz;
extern CONST uint32 d11psmr_label_btcxeci136[];
extern CONST uint32 d11ucode_btcxecieap136[];
extern CONST uint d11ucode_btcxecieap136sz;
extern CONST uint32 d11psmr_label_btcxecieap136sz;
extern CONST uint32 d11psmr_label_btcxecieap136[];

/* rev137 = .11be 2x2 2G-only 40MHz core (e.g. as used in bcm6766) */
extern CONST uint32 d11ucode_mu137[];
extern CONST uint d11ucode_mu137sz;
extern CONST uint32 d11psmr_label_mu137sz;
extern CONST uint32 d11psmr_label_mu137[];
extern CONST uint32 d11psmr_label_btcxmu137sz;
extern CONST uint32 d11psmr_label_btcxmu137[];
extern CONST uint32 d11ucode_btcxmu137[];
extern CONST uint d11ucode_btcxmu137sz;
extern CONST uint32 d11ucode_btcxeci137[];
extern CONST uint d11ucode_btcxeci137sz;
extern CONST uint32 d11psmr_label_btcxeci137sz;
extern CONST uint32 d11psmr_label_btcxeci137[];
extern CONST uint32 d11ucode_btcxecieap137[];
extern CONST uint d11ucode_btcxecieap137sz;
extern CONST uint32 d11psmr_label_btcxecieap137sz;
extern CONST uint32 d11psmr_label_btcxecieap137[];

/* Rev 138 = 6711 */
extern CONST uint32 d11ucode138[];
extern CONST uint d11ucode138sz;
extern CONST uint32 d11ucode_mu138[];
extern CONST uint d11ucode_mu138sz;
extern CONST uint32 d11psmr_label_mu138sz;
extern CONST uint32 d11psmr_label_mu138[];
extern CONST uint32 d11ucode_btcxmu138[];
extern CONST uint d11ucode_btcxmu138sz;
extern CONST uint32 d11psmr_label_btcxmu138sz;
extern CONST uint32 d11psmr_label_btcxmu138[];
extern CONST uint32 d11ucode_btcxeci138[];
extern CONST uint d11ucode_btcxeci138sz;
extern CONST uint32 d11psmr_label_btcxeci138sz;
extern CONST uint32 d11psmr_label_btcxeci138[];
extern CONST uint32 d11ucode_btcxecieap138[];
extern CONST uint d11ucode_btcxecieap138sz;
extern CONST uint32 d11psmr_label_btcxecieap138sz;
extern CONST uint32 d11psmr_label_btcxecieap138[];

/* Rev 139 = .11be 2x2 160MHz 5G/6G core (e.g. as used in bcm6764) */
extern CONST uint32 d11ucode139[];
extern CONST uint d11ucode139sz;
extern CONST uint32 d11ucode_mu139[];
extern CONST uint d11ucode_mu139sz;
extern CONST uint32 d11psmr_label_mu139sz;
extern CONST uint32 d11psmr_label_mu139[];
extern CONST uint32 d11ucode_btcxmu139[];
extern CONST uint d11ucode_btcxmu139sz;
extern CONST uint32 d11psmr_label_btcxmu139sz;
extern CONST uint32 d11psmr_label_btcxmu139[];
extern CONST uint32 d11ucode_btcxeci139[];
extern CONST uint d11ucode_btcxeci139sz;
extern CONST uint32 d11psmr_label_btcxeci139sz;
extern CONST uint32 d11psmr_label_btcxeci139[];
extern CONST uint32 d11ucode_btcxecieap139[];
extern CONST uint d11ucode_btcxecieap139sz;
extern CONST uint32 d11psmr_label_btcxecieap139sz;
extern CONST uint32 d11psmr_label_btcxecieap139[];

/* rev140 = .11be 2x2 2G-only 40MHz core (e.g. as used in bcm6764) */
extern CONST uint32 d11ucode_mu140[];
extern CONST uint d11ucode_mu140sz;
extern CONST uint32 d11psmr_label_mu140sz;
extern CONST uint32 d11psmr_label_mu140[];
extern CONST uint32 d11psmr_label_btcxmu140sz;
extern CONST uint32 d11psmr_label_btcxmu140[];
extern CONST uint32 d11ucode_btcxmu140[];
extern CONST uint d11ucode_btcxmu140sz;
extern CONST uint32 d11ucode_btcxeci140[];
extern CONST uint d11ucode_btcxeci140sz;
extern CONST uint32 d11psmr_label_btcxeci140sz;
extern CONST uint32 d11psmr_label_btcxeci140[];
extern CONST uint32 d11ucode_btcxecieap140[];
extern CONST uint d11ucode_btcxecieap140sz;
extern CONST uint32 d11psmr_label_btcxecieap140sz;
extern CONST uint32 d11psmr_label_btcxecieap140[];

/* Rev 141 = 6718A0 */
extern CONST uint32 d11ucode141[];
extern CONST uint d11ucode141sz;
extern CONST uint32 d11ucode_mu141[];
extern CONST uint d11ucode_mu141sz;
extern CONST uint32 d11psmr_label_mu141sz;
extern CONST uint32 d11psmr_label_mu141[];
extern CONST uint32 d11ucode_btcxmu141[];
extern CONST uint d11ucode_btcxmu141sz;
extern CONST uint32 d11psmr_label_btcxmu141sz;
extern CONST uint32 d11psmr_label_btcxmu141[];
extern CONST uint32 d11ucode_btcxeci141[];
extern CONST uint d11ucode_btcxeci141sz;
extern CONST uint32 d11psmr_label_btcxeci141sz;
extern CONST uint32 d11psmr_label_btcxeci141[];
extern CONST uint32 d11ucode_btcxecieap141[];
extern CONST uint d11ucode_btcxecieap141sz;
extern CONST uint32 d11psmr_label_btcxecieap141sz;
extern CONST uint32 d11psmr_label_btcxecieap141[];

/* Rev 142 = 6719A0/6719B0 BW40 */
extern CONST uint32 d11ucode142[];
extern CONST uint d11ucode142sz;
extern CONST uint32 d11ucode_mu142[];
extern CONST uint d11ucode_mu142sz;
extern CONST uint32 d11psmr_label_mu142sz;
extern CONST uint32 d11psmr_label_mu142[];
extern CONST uint32 d11ucode_btcxmu142[];
extern CONST uint d11ucode_btcxmu142sz;
extern CONST uint32 d11psmr_label_btcxmu142sz;
extern CONST uint32 d11psmr_label_btcxmu142[];
extern CONST uint32 d11ucode_btcxeci142[];
extern CONST uint d11ucode_btcxeci142sz;
extern CONST uint32 d11psmr_label_btcxeci142sz;
extern CONST uint32 d11psmr_label_btcxeci142[];
extern CONST uint32 d11ucode_btcxecieap142[];
extern CONST uint d11ucode_btcxecieap142sz;
extern CONST uint32 d11psmr_label_btcxecieap142sz;
extern CONST uint32 d11psmr_label_btcxecieap142[];

/* Rev 143 = 6719A0/6719B0 BW160 */
extern CONST uint32 d11ucode143[];
extern CONST uint d11ucode143sz;
extern CONST uint32 d11ucode_mu143[];
extern CONST uint d11ucode_mu143sz;
extern CONST uint32 d11psmr_label_mu143sz;
extern CONST uint32 d11psmr_label_mu143[];
extern CONST uint32 d11ucode_btcxmu143[];
extern CONST uint d11ucode_btcxmu143sz;
extern CONST uint32 d11psmr_label_btcxmu143sz;
extern CONST uint32 d11psmr_label_btcxmu143[];
extern CONST uint32 d11ucode_btcxeci143[];
extern CONST uint d11ucode_btcxeci143sz;
extern CONST uint32 d11psmr_label_btcxeci143sz;
extern CONST uint32 d11psmr_label_btcxeci143[];
extern CONST uint32 d11ucode_btcxecieap143[];
extern CONST uint d11ucode_btcxecieap143sz;
extern CONST uint32 d11psmr_label_btcxecieap143sz;
extern CONST uint32 d11psmr_label_btcxecieap143[];

/* Rev 145 = 6775 BW320 */
extern CONST uint32 d11ucode145[];
extern CONST uint d11ucode145sz;
extern CONST uint32 d11ucode_mu145[];
extern CONST uint d11ucode_mu145sz;
extern CONST uint32 d11psmr_label_mu145sz;
extern CONST uint32 d11psmr_label_mu145[];
extern CONST uint32 d11psmr_label_btcxmu145sz;
extern CONST uint32 d11psmr_label_btcxmu145[];
extern CONST uint32 d11ucode_btcxmu145[];
extern CONST uint d11ucode_btcxmu145sz;
extern CONST uint32 d11ucode_btcxeci145[];
extern CONST uint d11ucode_btcxeci145sz;
extern CONST uint32 d11psmr_label_btcxeci145sz;
extern CONST uint32 d11psmr_label_btcxeci145[];
extern CONST uint32 d11ucode_btcxecieap145[];
extern CONST uint d11ucode_btcxecieap145sz;
extern CONST uint32 d11psmr_label_btcxecieap145sz;
extern CONST uint32 d11psmr_label_btcxecieap145[];

/* Rev 146 = 6775 BW160 */
extern CONST uint32 d11ucode146[];
extern CONST uint d11ucode146sz;
extern CONST uint32 d11ucode_mu146[];
extern CONST uint d11ucode_mu146sz;
extern CONST uint32 d11psmr_label_mu146sz;
extern CONST uint32 d11psmr_label_mu146[];
extern CONST uint32 d11psmr_label_btcxmu146sz;
extern CONST uint32 d11psmr_label_btcxmu146[];
extern CONST uint32 d11ucode_btcxmu146[];
extern CONST uint d11ucode_btcxmu146sz;
extern CONST uint32 d11ucode_btcxeci146[];
extern CONST uint d11ucode_btcxeci146sz;
extern CONST uint32 d11psmr_label_btcxeci146sz;
extern CONST uint32 d11psmr_label_btcxeci146[];
extern CONST uint32 d11ucode_btcxecieap146[];
extern CONST uint d11ucode_btcxecieap146sz;
extern CONST uint32 d11psmr_label_btcxecieap146sz;
extern CONST uint32 d11psmr_label_btcxecieap146[];

/* Rev 147 = 6776 BW160 */
extern CONST uint32 d11ucode147[];
extern CONST uint d11ucode147sz;
extern CONST uint32 d11ucode_mu147[];
extern CONST uint d11ucode_mu147sz;
extern CONST uint32 d11psmr_label_mu147sz;
extern CONST uint32 d11psmr_label_mu147[];
extern CONST uint32 d11psmr_label_btcxmu147sz;
extern CONST uint32 d11psmr_label_btcxmu147[];
extern CONST uint32 d11ucode_btcxmu147[];
extern CONST uint d11ucode_btcxmu147sz;
extern CONST uint32 d11ucode_btcxeci147[];
extern CONST uint d11ucode_btcxeci147sz;
extern CONST uint32 d11psmr_label_btcxeci147sz;
extern CONST uint32 d11psmr_label_btcxeci147[];
extern CONST uint32 d11ucode_btcxecieap147[];
extern CONST uint d11ucode_btcxecieap147sz;
extern CONST uint32 d11psmr_label_btcxecieap147sz;
extern CONST uint32 d11psmr_label_btcxecieap147[];

/* Rev 148 = 6776 BW40 */
extern CONST uint32 d11ucode148[];
extern CONST uint d11ucode148sz;
extern CONST uint32 d11ucode_mu148[];
extern CONST uint d11ucode_mu148sz;
extern CONST uint32 d11psmr_label_mu148sz;
extern CONST uint32 d11psmr_label_mu148[];
extern CONST uint32 d11psmr_label_btcxmu148sz;
extern CONST uint32 d11psmr_label_btcxmu148[];
extern CONST uint32 d11ucode_btcxmu148[];
extern CONST uint d11ucode_btcxmu148sz;
extern CONST uint32 d11ucode_btcxeci148[];
extern CONST uint d11ucode_btcxeci148sz;
extern CONST uint32 d11psmr_label_btcxeci148sz;
extern CONST uint32 d11psmr_label_btcxeci148[];
extern CONST uint32 d11ucode_btcxecieap148[];
extern CONST uint d11ucode_btcxecieap148sz;
extern CONST uint32 d11psmr_label_btcxecieap148sz;
extern CONST uint32 d11psmr_label_btcxecieap148[];

/* Rev 150 = 6718B0 */
extern CONST uint32 d11ucode150[];
extern CONST uint d11ucode150sz;
extern CONST uint32 d11ucode_mu150[];
extern CONST uint d11ucode_mu150sz;
extern CONST uint32 d11psmr_label_mu150sz;
extern CONST uint32 d11psmr_label_mu150[];
extern CONST uint32 d11ucode_btcxmu150[];
extern CONST uint d11ucode_btcxmu150sz;
extern CONST uint32 d11psmr_label_btcxmu150sz;
extern CONST uint32 d11psmr_label_btcxmu150[];
extern CONST uint32 d11ucode_btcxeci150[];
extern CONST uint d11ucode_btcxeci150sz;
extern CONST uint32 d11psmr_label_btcxeci150sz;
extern CONST uint32 d11psmr_label_btcxeci150[];
extern CONST uint32 d11ucode_btcxecieap150[];
extern CONST uint d11ucode_btcxecieap150sz;
extern CONST uint32 d11psmr_label_btcxecieap150sz;
extern CONST uint32 d11psmr_label_btcxecieap150[];

/* Rev 151 = 6719C0 BW40 */
extern CONST uint32 d11ucode151[];
extern CONST uint d11ucode151sz;
extern CONST uint32 d11ucode_mu151[];
extern CONST uint d11ucode_mu151sz;
extern CONST uint32 d11psmr_label_mu151sz;
extern CONST uint32 d11psmr_label_mu151[];
extern CONST uint32 d11ucode_btcxmu151[];
extern CONST uint d11ucode_btcxmu151sz;
extern CONST uint32 d11psmr_label_btcxmu151sz;
extern CONST uint32 d11psmr_label_btcxmu151[];
extern CONST uint32 d11ucode_btcxeci151[];
extern CONST uint d11ucode_btcxeci151sz;
extern CONST uint32 d11psmr_label_btcxeci151sz;
extern CONST uint32 d11psmr_label_btcxeci151[];
#if defined(NOT_YET)
extern CONST uint32 d11ucode_btcxecieap151[];
extern CONST uint d11ucode_btcxecieap151sz;
#endif
extern CONST uint32 d11psmr_label_btcxecieap151sz;
extern CONST uint32 d11psmr_label_btcxecieap151[];

/* Rev 152 = 6719C0 BW160 */
extern CONST uint32 d11ucode152[];
extern CONST uint d11ucode152sz;
extern CONST uint32 d11ucode_mu152[];
extern CONST uint d11ucode_mu152sz;
extern CONST uint32 d11psmr_label_mu152sz;
extern CONST uint32 d11psmr_label_mu152[];
extern CONST uint32 d11ucode_btcxmu152[];
extern CONST uint d11ucode_btcxmu152sz;
extern CONST uint32 d11psmr_label_btcxmu152sz;
extern CONST uint32 d11psmr_label_btcxmu152[];
extern CONST uint32 d11ucode_btcxeci152[];
extern CONST uint d11ucode_btcxeci152sz;
extern CONST uint32 d11psmr_label_btcxeci152sz;
extern CONST uint32 d11psmr_label_btcxeci152[];
#if defined(NOT_YET)
extern CONST uint32 d11ucode_btcxecieap152[];
extern CONST uint d11ucode_btcxecieap152sz;
#endif
extern CONST uint32 d11psmr_label_btcxecieap152sz;
extern CONST uint32 d11psmr_label_btcxecieap152[];

/* rev153 = 6776B0 BW160 */
extern CONST uint32 d11ucode_mu153[];
extern CONST uint d11ucode_mu153sz;
extern CONST uint32 d11psmr_label_mu153sz;
extern CONST uint32 d11psmr_label_mu153[];
extern CONST uint32 d11ucode_btcxeci153[];
extern CONST uint d11ucode_btcxeci153sz;
extern CONST uint32 d11psmr_label_btcxeci153sz;
extern CONST uint32 d11psmr_label_btcxeci153[];
extern CONST uint32 d11ucode_btcxecieap153[];
extern CONST uint d11ucode_btcxecieap153sz;
extern CONST uint32 d11ucode_btcxmu153[];
extern CONST uint d11ucode_btcxmu153sz;
extern CONST uint32 d11psmr_label_btcxmu153sz;
extern CONST uint32 d11psmr_label_btcxmu153[];
extern CONST uint32 d11ucode_maindiag153[];
extern CONST uint d11ucode_maindiag153sz;
extern CONST uint32 d11psmr_label_btcxecieap153sz;
extern CONST uint32 d11psmr_label_btcxecieap153[];

/* rev154 = 6776B0 BW40 */
extern CONST uint32 d11ucode_mu154[];
extern CONST uint d11ucode_mu154sz;
extern CONST uint32 d11psmr_label_mu154sz;
extern CONST uint32 d11psmr_label_mu154[];
extern CONST uint32 d11ucode_btcxeci154[];
extern CONST uint d11ucode_btcxeci154sz;
extern CONST uint32 d11psmr_label_btcxeci154sz;
extern CONST uint32 d11psmr_label_btcxeci154[];
extern CONST uint32 d11ucode_btcxecieap154[];
extern CONST uint d11ucode_btcxecieap154sz;
extern CONST uint32 d11ucode_btcxmu154[];
extern CONST uint d11ucode_btcxmu154sz;
extern CONST uint32 d11psmr_label_btcxmu154sz;
extern CONST uint32 d11psmr_label_btcxmu154[];
extern CONST uint32 d11ucode_maindiag154[];
extern CONST uint d11ucode_maindiag154sz;
extern CONST uint32 d11psmr_label_btcxecieap154sz;
extern CONST uint32 d11psmr_label_btcxecieap154[];

/* Rev 155 = 6712A0 BW40 */
extern CONST uint32 d11ucode155[];
extern CONST uint d11ucode155sz;
extern CONST uint32 d11ucode_mu155[];
extern CONST uint d11ucode_mu155sz;
extern CONST uint32 d11psmr_label_mu155sz;
extern CONST uint32 d11psmr_label_mu155[];
extern CONST uint32 d11ucode_btcxmu155[];
extern CONST uint d11ucode_btcxmu155sz;
extern CONST uint32 d11psmr_label_btcxmu155sz;
extern CONST uint32 d11psmr_label_btcxmu155[];
extern CONST uint32 d11ucode_btcxeci155[];
extern CONST uint d11ucode_btcxeci155sz;
extern CONST uint32 d11psmr_label_btcxeci155sz;
extern CONST uint32 d11psmr_label_btcxeci155[];
#if defined(NOT_YET)
extern CONST uint32 d11ucode_btcxecieap155[];
extern CONST uint d11ucode_btcxecieap155sz;
#endif
extern CONST uint32 d11psmr_label_btcxecieap155sz;
extern CONST uint32 d11psmr_label_btcxecieap155[];
extern CONST uint32 d11ucode_maindiag155[];
extern CONST uint d11ucode_maindiag155sz;

/* Rev 156 = 6712A0 BW160 */
extern CONST uint32 d11ucode156[];
extern CONST uint d11ucode156sz;
extern CONST uint32 d11ucode_mu156[];
extern CONST uint d11ucode_mu156sz;
extern CONST uint32 d11psmr_label_mu156sz;
extern CONST uint32 d11psmr_label_mu156[];
extern CONST uint32 d11ucode_btcxmu156[];
extern CONST uint d11ucode_btcxmu156sz;
extern CONST uint32 d11psmr_label_btcxmu156sz;
extern CONST uint32 d11psmr_label_btcxmu156[];
extern CONST uint32 d11ucode_btcxeci156[];
extern CONST uint d11ucode_btcxeci156sz;
extern CONST uint32 d11psmr_label_btcxeci156sz;
extern CONST uint32 d11psmr_label_btcxeci156[];
#if defined(NOT_YET)
extern CONST uint32 d11ucode_btcxecieap156[];
extern CONST uint d11ucode_btcxecieap156sz;
#endif
extern CONST uint32 d11psmr_label_btcxecieap156sz;
extern CONST uint32 d11psmr_label_btcxecieap156[];
extern CONST uint32 d11ucode_maindiag156[];
extern CONST uint d11ucode_maindiag156sz;

/* rev157 = 6775B0 BW320 */
extern CONST uint32 d11ucode_mu157[];
extern CONST uint d11ucode_mu157sz;
extern CONST uint32 d11psmr_label_mu157sz;
extern CONST uint32 d11psmr_label_mu157[];
extern CONST uint32 d11ucode_btcxeci157[];
extern CONST uint d11ucode_btcxeci157sz;
extern CONST uint32 d11psmr_label_btcxeci157sz;
extern CONST uint32 d11psmr_label_btcxeci157[];
extern CONST uint32 d11ucode_btcxecieap157[];
extern CONST uint d11ucode_btcxecieap157sz;
extern CONST uint32 d11ucode_btcxmu157[];
extern CONST uint d11ucode_btcxmu157sz;
extern CONST uint32 d11psmr_label_btcxmu157sz;
extern CONST uint32 d11psmr_label_btcxmu157[];
extern CONST uint32 d11ucode_maindiag157[];
extern CONST uint d11ucode_maindiag157sz;
extern CONST uint32 d11psmr_label_btcxecieap157sz;
extern CONST uint32 d11psmr_label_btcxecieap157[];

/* rev158 = 6775B0 BW160 */
extern CONST uint32 d11ucode_mu158[];
extern CONST uint d11ucode_mu158sz;
extern CONST uint32 d11psmr_label_mu158sz;
extern CONST uint32 d11psmr_label_mu158[];
extern CONST uint32 d11ucode_btcxeci158[];
extern CONST uint d11ucode_btcxeci158sz;
extern CONST uint32 d11psmr_label_btcxeci158sz;
extern CONST uint32 d11psmr_label_btcxeci158[];
extern CONST uint32 d11ucode_btcxecieap158[];
extern CONST uint d11ucode_btcxecieap158sz;
extern CONST uint32 d11ucode_btcxmu158[];
extern CONST uint d11ucode_btcxmu158sz;
extern CONST uint32 d11psmr_label_btcxmu158sz;
extern CONST uint32 d11psmr_label_btcxmu158[];
extern CONST uint32 d11ucode_maindiag158[];
extern CONST uint d11ucode_maindiag158sz;
extern CONST uint32 d11psmr_label_btcxecieap158sz;
extern CONST uint32 d11psmr_label_btcxecieap158[];

/* rev134 = 6726 */
extern CONST d11init_t d11ax133initvals134[];
extern CONST d11init_t d11ax133initvalsx134[];
extern CONST d11init_t d11ax133bsinitvals134[];

extern CONST d11init_t d11ax133initvals134_1[];
extern CONST d11init_t d11ax133initvalsx134_1[];
extern CONST d11init_t d11ax133bsinitvals134_1[];

/* rev135 = 6765 */
extern CONST d11init_t d11ax134initvals135[];
extern CONST d11init_t d11ax134initvalsx135[];
extern CONST d11init_t d11ax134bsinitvals135[];

/* rev136 = .11be 4x4 160MHz core (e.g. as used in bcm6766) */
extern CONST d11init_t d11ax135initvals136[];
extern CONST d11init_t d11ax135initvalsx136[];
extern CONST d11init_t d11ax135bsinitvals136[];

/* rev137 = .11be 2x2 40MHz core (e.g. as used in bcm6766) */
extern CONST d11init_t d11ax136initvals137[];
extern CONST d11init_t d11ax136initvalsx137[];
extern CONST d11init_t d11ax136bsinitvals137[];

/* rev138 = 6711 */
extern CONST d11init_t d11ax137initvals138[];
extern CONST d11init_t d11ax137initvalsx138[];
extern CONST d11init_t d11ax137bsinitvals138[];

/* rev139 = .11be 2x2 160MHz core (e.g. as used in bcm6764) */
extern CONST d11init_t d11ax138initvals139[];
extern CONST d11init_t d11ax138initvalsx139[];
extern CONST d11init_t d11ax138bsinitvals139[];

/* rev140 = .11be 2x2 40MHz core (e.g. as used in bcm6764) */
extern CONST d11init_t d11ax136initvals140[];
extern CONST d11init_t d11ax136initvalsx140[];
extern CONST d11init_t d11ax136bsinitvals140[];

/* rev141 = 6718A0 */
extern CONST d11init_t d11ax139initvals141[];
extern CONST d11init_t d11ax139initvalsx141[];
extern CONST d11init_t d11ax139bsinitvals141[];

/* rev142 = 6719A0/6719B0 BW40 */
extern CONST d11init_t d11ax141initvals142[];
extern CONST d11init_t d11ax141initvalsx142[];
extern CONST d11init_t d11ax141bsinitvals142[];

/* rev143 = 6719A0/6719B0 BW160 */
extern CONST d11init_t d11ax140initvals143[];
extern CONST d11init_t d11ax140initvalsx143[];
extern CONST d11init_t d11ax140bsinitvals143[];

/* rev145 = 6775 BW320 */
extern CONST d11init_t d11ax145initvals145[];
extern CONST d11init_t d11ax145initvalsx145[];
extern CONST d11init_t d11ax145bsinitvals145[];

/* rev146 = 6775 BW160 */
extern CONST d11init_t d11ax146initvals146[];
extern CONST d11init_t d11ax146initvalsx146[];
extern CONST d11init_t d11ax146bsinitvals146[];

/* rev147 = 6776 BW160 */
extern CONST d11init_t d11ax140initvals147[];
extern CONST d11init_t d11ax140initvalsx147[];
extern CONST d11init_t d11ax140bsinitvals147[];

/* rev148 = 6776 BW40 */
extern CONST d11init_t d11ax144initvals148[];
extern CONST d11init_t d11ax144initvalsx148[];
extern CONST d11init_t d11ax144bsinitvals148[];

/* rev150 = 6718B0 */
extern CONST d11init_t d11ax149initvals150[];
extern CONST d11init_t d11ax149initvalsx150[];
extern CONST d11init_t d11ax149bsinitvals150[];

/* rev151 = 6719C0 BW40 */
extern CONST d11init_t d11ax143initvals151[];
extern CONST d11init_t d11ax143initvalsx151[];
extern CONST d11init_t d11ax143bsinitvals151[];

/* rev152 = 6719C0 BW160 */
extern CONST d11init_t d11ax142initvals152[];
extern CONST d11init_t d11ax142initvalsx152[];
extern CONST d11init_t d11ax142bsinitvals152[];

/* rev153 = 6776B0 BW160 */
extern CONST d11init_t d11ax140initvals153[];
extern CONST d11init_t d11ax140initvalsx153[];
extern CONST d11init_t d11ax140bsinitvals153[];

/* rev154 = 6776B0 BW40 */
extern CONST d11init_t d11ax144initvals154[];
extern CONST d11init_t d11ax144initvalsx154[];
extern CONST d11init_t d11ax144bsinitvals154[];

/* Rev 155 = 6712A0 BW40 */
extern CONST d11init_t d11ax148initvals155[];
extern CONST d11init_t d11ax148initvalsx155[];
extern CONST d11init_t d11ax148bsinitvals155[];

/* Rev 156 = 6712A0 BW160 */
extern CONST d11init_t d11ax147initvals156[];
extern CONST d11init_t d11ax147initvalsx156[];
extern CONST d11init_t d11ax147bsinitvals156[];

/* rev157 = 6775B0 BW320 */
extern CONST d11init_t d11ax145initvals157[];
extern CONST d11init_t d11ax145initvalsx157[];
extern CONST d11init_t d11ax145bsinitvals157[];

/* rev158 = 6775B0 BW160 */
extern CONST d11init_t d11ax146initvals158[];
extern CONST d11init_t d11ax146initvalsx158[];
extern CONST d11init_t d11ax146bsinitvals158[];

#endif /* _D11UCODE_H_ */
