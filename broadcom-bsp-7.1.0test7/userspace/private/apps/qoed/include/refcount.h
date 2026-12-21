/******************************************************************************
 *
 * <:copyright-BRCM:2024:proprietary:standard
 *
 *    Copyright (c) 2024 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 *****************************************************************************/
#ifndef _REFCOUNT_H_
#define _REFCOUNT_H_

#include <util.h>

#define REFCOUNT_DEBUG	0

struct refcount {
	unsigned int counter;
};

#define get(name, ob)	__get_##name(ob, __FILE__, __func__, __LINE__)
#define put(name, ob)	__put_##name(ob, __FILE__, __func__, __LINE__)

#define DECLARE_OB_REFCOUNT(name, type) \
	int __get_##name(type *ob, const char *file, const char *fn, int line); \
	int __put_##name(type *ob, const char *file, const char *fn, int line)

#define DEFINE_OB_REFCOUNT(name, type, onfree) \
	int __get_##name(type *ob, const char *file, const char *fn, int line) \
	{ \
		int ret; \
		if (!ob) \
			return 0; \
		ret = atomic_inc(&ob->refcount.counter); \
		if (REFCOUNT_DEBUG) { \
			trace("%p (%d) -- called by %s [%s line %d]\n", ob, \
			      ret, fn, file, line); \
		} \
		return ret; \
	} \
	int __put_##name(type *ob, const char *file, const char *fn, int line) \
	{ \
		void (*freecb)(type *ob) = onfree; \
		int ret; \
		if (!ob) \
			return 0; \
		ret = atomic_dec(&ob->refcount.counter); \
		if (REFCOUNT_DEBUG) { \
			trace("%p (%d) -- called by %s [%s line %d]\n", ob, \
			      ret, fn, file, line); \
		} \
		if (ret) \
			return ret; \
		if (freecb) \
			freecb(ob); \
		else \
			free(ob); \
		return 0; \
	}

#endif /* _REFCOUNT_H */
