/****************************************************************************
*
*  <:copyright-BRCM:2004:proprietary:voice
*  
*     Copyright (c) 2004 Broadcom 
*     All Rights Reserved
*  
*   This program is the proprietary software of Broadcom and/or its
*   licensors, and may only be used, duplicated, modified or distributed pursuant
*   to the terms and conditions of a separate, written license agreement executed
*   between you and Broadcom (an "Authorized License").  Except as set forth in
*   an Authorized License, Broadcom grants no license (express or implied), right
*   to use, or waiver of any kind with respect to the Software, and Broadcom
*   expressly reserves all rights in and to the Software and all intellectual
*   property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*   NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*   BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*  
*   Except as expressly set forth in the Authorized License,
*  
*   1. This program, including its structure, sequence and organization,
*      constitutes the valuable trade secrets of Broadcom, and you shall use
*      all reasonable efforts to protect the confidentiality thereof, and to
*      use this information only in connection with your use of Broadcom
*      integrated circuit products.
*  
*   2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*      AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*      WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*      RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*      ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*      FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*      COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*      TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*      PERFORMANCE OF THE SOFTWARE.
*  
*   3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*      ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*      INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*      WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*      IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*      OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*      SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*      SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*      LIMITED REMEDY.
*  :>
*****************************************************************************
*
*  haus_cpu.h - Figures out which processor is being targeted
*
*  PURPOSE:
*     This file uses macros from the compiler to determine which CPU
*     we're running under and generate an appropriate HAUS_CPU_xxx
*     macro.
*
****************************************************************************/

#if !defined( HAUS_CPU_H )
#define  HAUS_CPU_H

/*----- MIPS --------------------------------------------------------------*/

#if defined( __mips__ )

#define  HAUS_CPU_MIPS     1
#define  HAUS_CPU_RISC         1

#elif defined( _M_IX86 ) || defined( _X86 )

#define  HAUS_CPU_X86      1

/*----- ZSP ----------------------------------------------------------------*/

#elif defined( __sdsp__ )

#define  HAUS_CPU_ZSP         1

/*----- ARM ----------------------------------------------------------------*/

#elif defined( __arm__ )

#define  HAUS_CPU_ARM         1
#define  HAUS_CPU_RISC         1

/*----- AARCH64 --------------------------------------------------------------*/

#elif defined( __aarch64__ )
/* change HAUS_CPU_ARM to HAUS_CPU_AARCH64 */
#define  HAUS_CPU_ARM         1
#define  HAUS_CPU_RISC         1
/*----- Something we don't recognize ---------------------------------------*/

#else

/*
 * This no longer causes an error, since our clients host application may
 * not be running on a platform that we build for.
 */
#define  HAUS_CPU_UNKNOWN  1

#endif

#endif   /* HAUS_CPU_H  */

