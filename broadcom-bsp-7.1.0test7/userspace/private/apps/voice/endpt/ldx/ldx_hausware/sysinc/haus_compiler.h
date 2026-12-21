/****************************************************************************
*
*  <:copyright-BRCM:2000:proprietary:voice
*  
*     Copyright (c) 2000 Broadcom 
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
*  haus_compiler.h - Figures out which compiler we're running under
*
*  PURPOSE:
*     This file uses macros from the compiler to determine which compiler
*     we're running under and generate an appropriate HAUS_COMPILER_xxx
*     macro.
*
*  NOTE:
*
****************************************************************************/

#if !defined( HAUS_COMPILER_H )
#define  HAUS_COMPILER_H

/*----- DCC (used on pSOS) ------------------------------------------------*/

#if defined( __DCC__ )
 
#define  HAUS_COMPILER_DCC    1
#define  HAUS_COMPILER_STRING "DCC"

/*----- GCC and variants --------------------------------------------------*/

#elif defined( __GNUC__ )
 
#define  HAUS_COMPILER_GNU    1
#define  HAUS_COMPILER_STRING "GNU"

/*----- Visual Studio C/C++ -----------------------------------------------*/

#elif defined( __arm__ )

#define  HAUS_COMPILER_ARM    1
#define  HAUS_COMPILER_STRING "ARM"

/*----- SPICE -------------------------------------------------------------*/

#elif defined( __SPICE_C__ )

#define  HAUS_COMPILER_SPICE  1
#define  HAUS_COMPILER_STRING "SPICE"

/*----- TI ----------------------------------------------------------------*/

#elif defined( _TMS320C5XX )

#error C54x no longer supported

/*----- Visual Studio C/C++ -----------------------------------------------*/

#elif defined( _MSC_VER )

#define  HAUS_COMPILER_VC     1
#define  HAUS_COMPILER_STRING "VC"
#define  LITTLE_ENDIAN        1

/*----- Something we don't recognize --------------------------------------*/

#elif defined( __DSP563C__ )
#define HAUS_COMPILER_MT 1
#define  HAUS_COMPILER_STRING "Mot56311"

#else

/*
 * This no longer causes an error, since our clients host application may
 * not be running on a platform that we build for.
 */

#define  HAUS_COMPILER_UNKNOWN   1
#define  HAUS_COMPILER_STRING    "Unknown"

#endif

/****************************************************************************
*
*/

#endif   /* HAUS_COMPILER_H   */

