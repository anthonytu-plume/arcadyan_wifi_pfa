/***************************************************************************
*
* <:copyright-BRCM:2014:DUAL/GPL:voice
* 
*    Copyright (c) 2014 Broadcom 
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
****************************************************************************/
#ifndef ENV_H
#define ENV_H

#include <stdint.h>

#undef SINT32
#define SINT32 int

#undef SINT16
#define SINT16 short

#undef SINT8
#define SINT8 char

#undef SINT64
#define SINT64 int64_t

#undef UINT64
#define UINT64 uint64_t

#undef UINT32
#define UINT32 unsigned int

#undef UINT16
#define UINT16 unsigned short

#undef UINT8
#define UINT8  unsigned char

#undef BOOL
#define BOOL   int

#undef UCHAR
#define UCHAR  unsigned char

#define NUMBER_TYPES_ALREADY_DEFINED

#undef FALSE
#define FALSE  0

#undef TRUE
#define TRUE   1

/***********************************
** Minimum and maximum macros      *
***********************************/
#undef MAX
#define MAX(a,b)            (((a) > (b)) ? (a) : (b))

#undef MIN
#define MIN(a,b)            (((a) < (b)) ? (a) : (b))

#undef OFFSETOF
#define OFFSETOF( structName, memberName )  ( (size_t)&((structName *)0)->memberName )

#undef ARRAY_SIZE
#define ARRAY_SIZE(x)       (sizeof(x)/sizeof(*(x)))

#endif /* ENV_H */
