/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
*********************************************************************/

#ifndef __XDSLDRV_H__
#define __XDSLDRV_H__

#include "DslCommonDef.h"
#include "devctl_adsl.h"
#include "AdslMibDef.h"

///////////////////////////////////////////////
//////// SOME FUNCTIONS FROM ADSLCTL //////////
// Note: probably need ot move them to some lib
// for now just copying them over from adslctl
extern char * GetModulationStr(int modType);
extern char * GetModulationStr2(int modType, int xdslType);
extern char * GetSelectedProfileStr(unsigned int vdsl2Profile);
extern char *GetConnectionTypeStr(unsigned char tmType);
extern unsigned int GetActiveVectoringState(unsigned int lineId, int modType);
extern char * GetVendorIdStr_(char *id, char* buf, unsigned int bufsz);
extern void PrintAFEIDLDToBuf(unsigned int id, char * buf, unsigned int bufsz);
extern void PrintAFEIDVerboseToBuf(unsigned int id, char * buf, unsigned int bufsz);

extern void *GetInventoryObject(int lineId, int objId, char *dst, long dstLen, char *defaultValue);

#ifdef SUPPORT_DSL_GFAST
static inline __attribute__((always_inline)) unsigned char IsGfastConnection(int modType)
{
	return ((kXdslModGfast == modType)
#ifdef CONFIG_MGFAST_SUPPORT
			|| (kXdslModMgfast == modType)
#endif
			);
}
#else
#define IsGfastConnection(modType) 0
#endif

#ifndef CONFIG_BCM963146
#define DSL_SWAP16(x) __builtin_bswap16(x)
#define DSL_SWAP32(x) __builtin_bswap32(x)
#define DSL_SWAP64(x) __builtin_bswap64(x)
#else
#define DSL_SWAP16(x) (x)
#define DSL_SWAP32(x) (x)
#define DSL_SWAP64(x) (x)
#endif

#endif
