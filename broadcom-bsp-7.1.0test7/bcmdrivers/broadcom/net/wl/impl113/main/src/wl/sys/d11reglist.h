/*
 * D11reglist for Broadcom 802.11abgn
 * Networking Adapter Device Drivers.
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
 * $Id: d11reglist.h 873282 2026-05-28 01:14:26Z $
 */
#ifndef _d11reglist_h_
#define _d11reglist_h_

#include "d11reglist_proto.h"

#ifndef WLC_MINMACLIST
extern CONST d11regs_list_t d11regs134[];
extern CONST d11regs_list_t lmacregs134[];
extern CONST d11regs_list_t d11regsx134[];
extern CONST d11regs_list_t phydtcms134[];
extern CONST d11regs_list_t d11regs141[];
extern CONST d11regs_list_t lmacregs141[];
extern CONST d11regs_list_t d11regsx141[];
extern CONST d11regs_list_t d11regs155[];
extern CONST d11regs_list_t d11regsx155[];
extern CONST d11regs_list_t lmacregs142[];
extern CONST uint d11regs134sz;
extern CONST uint d11regsx134sz;
extern CONST uint lmacregs134sz;
extern CONST uint d11regs141sz;
extern CONST uint d11regsx141sz;
extern CONST uint lmacregs141sz;
extern CONST uint d11regs155sz;
extern CONST uint d11regsx155sz;
extern CONST uint phydtcms134sz;
extern CONST uint lmacregs142sz;
extern CONST d11regs_list_t lmacregs147[];
extern CONST uint lmacregs147sz;
#endif /* !WLC_MINMACLIST */

#endif /* _d11reglist_h_ */
