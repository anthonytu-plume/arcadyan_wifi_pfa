/****************************************************************************
*     <:copyright-BRCM:2001:proprietary:voice
*     
*        Copyright (c) 2001 Broadcom 
*        All Rights Reserved
*     
*      This program is the proprietary software of Broadcom and/or its
*      licensors, and may only be used, duplicated, modified or distributed pursuant
*      to the terms and conditions of a separate, written license agreement executed
*      between you and Broadcom (an "Authorized License").  Except as set forth in
*      an Authorized License, Broadcom grants no license (express or implied), right
*      to use, or waiver of any kind with respect to the Software, and Broadcom
*      expressly reserves all rights in and to the Software and all intellectual
*      property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*      NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*      BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*     
*      Except as expressly set forth in the Authorized License,
*     
*      1. This program, including its structure, sequence and organization,
*         constitutes the valuable trade secrets of Broadcom, and you shall use
*         all reasonable efforts to protect the confidentiality thereof, and to
*         use this information only in connection with your use of Broadcom
*         integrated circuit products.
*     
*      2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*         AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*         WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*         RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*         ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*         FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*         COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*         TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*         PERFORMANCE OF THE SOFTWARE.
*     
*      3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*         ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*         INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*         WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*         IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*         OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*         SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*         SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*         LIMITED REMEDY.
*     :>
****************************************************************************/
#ifndef ATTRIBUTE_LDX_H
#define ATTRIBUTE_LDX_H

#ifndef XCFG_ATTRIBUTE_H
#  include <xcfg_attribute.h>
#endif

/*
** Globally disable attribute usage
*/
#if (XCFG_ATTRIBUTE_SUPPORT == 0)

/* empty macros to disable attribute support */

#define ATTR_SECT_PROG(name)
#define ATTR_SECT_GENERIC(name)
#define ATTR_ALIGN32
#define ATTR_SECT_INIT(name)

#else

#include <haus_cpu.h>

/*
** To keep the status quo the default to these attributes
** will be derived from the cpu type.  Doing this is not totally correct
** but it will do for now
**
** ARM builds for Linux Kernel are built as partially linked executables.
** I am not totally sure if such objects can handle program/data section
** other than .text, .data, .bss, etc. Theoretically it should be possible.
** For for simplicity, custom sections will be disabled.
*/
#if defined(HAUS_CPU_MIPS) || defined(HAUS_CPU_ARM)

#if !defined(ATTR_SECT_PROG)
#define ATTR_SECT_PROG(name)
#endif

#if !defined(ATTR_SECT_INIT)
#define ATTR_SECT_INIT(name)     __attribute__ ((section ("INITDATA")))
#endif

#if !defined(ATTR_SECT_GENERIC)
#define ATTR_SECT_GENERIC(name)
#endif

#if !defined(ATTR_ALIGN32)
#define ATTR_ALIGN32             __attribute__((aligned (4)))
#endif

/* Deprecated definition */
#if !defined(ATTRIBUTE_SECTION)
#define ATTRIBUTE_SECTION(name)
#endif

#endif

/*
**
*/
#if defined(HAUS_CPU_ZSP) && HAUS_CPU_ZSP

#if !defined(ATTR_SECT_PROG)
#define ATTR_SECT_PROG(name)     __attribute__((section(name)))
#endif

#if !defined(ATTR_SECT_GENERIC)
#define ATTR_SECT_GENERIC(name)  __attribute__((section(name)))
#endif

#if !defined(ATTR_SECT_INIT)
#define ATTR_SECT_INIT(name)     __attribute__ ((section (name)))
#endif

#if !defined(ATTR_ALIGN32)
#define ATTR_ALIGN32
#endif
#endif

#if defined(HAUS_CPU_X86) && HAUS_CPU_X86

#if !defined(ATTR_SECT_PROG)
#define ATTR_SECT_PROG(name)
#endif

#if !defined(ATTR_SECT_GENERIC)
#define ATTR_SECT_GENERIC(name)
#endif

#if !defined(ATTR_SECT_INIT)
#define ATTR_SECT_INIT(name)
#endif

#if !defined(ATTR_ALIGN32)
#define ATTR_ALIGN32
#endif
#endif

#endif /* XCFG_ATTRIBUTE_SUPPORT == 0 */

#endif /* ATTRIBUTE_LDX_H */
