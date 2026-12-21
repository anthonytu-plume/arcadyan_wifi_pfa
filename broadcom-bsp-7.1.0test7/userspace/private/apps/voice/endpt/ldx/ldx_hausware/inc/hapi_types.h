/****************************************************************************
*
*     <:copyright-BRCM:2003:proprietary:voice
*     
*        Copyright (c) 2003 Broadcom 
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
*****************************************************************************
*
*  hapi_types.h - HausWare type definitions
*
*  PURPOSE:
*     This file contains type and macro definitions for HAPI.
*
****************************************************************************/

#ifndef HAPI_TYPES_H
#define HAPI_TYPES_H

/*-------------------------------------------------------------------------
*  Standard variable types
*/
#if !defined( HAPI_UINT16_DEFINED )
#define HAPI_UINT16_DEFINED
typedef unsigned short  HAPI_UINT16;     /* UINT16 is platform independant */
#endif

#if !defined( HAPI_SINT16_DEFINED )
#define HAPI_SINT16_DEFINED
typedef signed short    HAPI_SINT16;     /* SINT16 is platform independant */
#endif

#if !defined( HAPI_UINT32_DEFINED )
#define HAPI_UINT32_DEFINED
#if defined( LDX_MODEL_ARMV8 ) || defined( __aarch64__ )
typedef unsigned int   HAPI_UINT32;
#else
typedef unsigned long  HAPI_UINT32;
#endif
#endif

#if !defined( HAPI_SINT32_DEFINED )
#define HAPI_SINT32_DEFINED
#if defined( LDX_MODEL_ARMV8 ) || defined( __aarch64__ )
typedef signed int     HAPI_SINT32;
#else
typedef signed long    HAPI_SINT32;
#endif
#endif


#define SIZE_IN_BYTES( size )     ((size) * ( 3 - sizeof( HAPI_UINT16 )))
#define BYTES_TO_WORDS( size )    (((size)+1) >> 1)

/*-------------------------------------------------------------------------
* SIZEOF_W is a macro that returns the size of a data object in UINT16's
* (which some people mistakenly refer to as words).
*/
#define SIZEOF_W( data_obj ) ( sizeof( data_obj ) / sizeof( HAPI_UINT16 ))

/*-------------------------------------------------------------------------
* SIZEOF_B is a macro which returns the size of a data object in bytes
* (read 8-bit octets).
*
* The expression 3 - sizeof( UINT16) will return 2 on platforms whose native
* unit is a 16-bit word, and will return 1 on platforms whose native
* unit is an 8-bit word.
*/
#define SIZEOF_B( data_obj ) SIZE_IN_BYTES( sizeof( data_obj ))

/*-------------------------------------------------------------------------
* OFFSETOF returns the offset (in units of sizeof) of a structure member
* from the beginning of a structure
*/

#define OFFSETOF( structName, memberName )   ( (size_t)&((structName *)0)->memberName )
#define OFFSETOF_IN_BYTES( structName, memberName )   SIZE_IN_BYTES( OFFSETOF( structName, memberName ))


#endif   /* HAPI_TYPES_H */
