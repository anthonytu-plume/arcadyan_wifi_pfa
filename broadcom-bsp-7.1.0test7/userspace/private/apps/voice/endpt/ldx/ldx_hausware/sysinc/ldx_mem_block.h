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
*  MEM_Block.h
*
*  PURPOSE:
*     Has some macros for determining memory alignment for memory blocks.
*
***************************************************************************/

#if !defined( LDX_MEM_BLOCK_H )
#define  LDX_MEM_BLOCK_H

#include <stddef.h>            /* Needed for size_t */
#include <xcfg_mem.h>
#include <haus_cpu.h>
#include <hapi_types.h>

/*---------------------------------------------------------------------------
* The DSP processors, (ZSP) currently have 16 bit words and can have
* 32 bit words, so we'd like to return 32 bit aligned data in these situations.
*
* For other processors, we typically want to return 64 bit aligned data
* (since this is how big doubles are).
*
* Because of this, our header is big enough to store two pointers (or
* two size_t's), so we store our block size and link pointer in the header
* rather than introduce the complexity of only linking together free blocks.
*
* The macro MEM_BLOCK_BOUNDARY must be equal to a power of 2 minus 1, and
* it forms a mask on addresses that can be returned.
*/

#if defined(HAUS_CPU_ZSP) && HAUS_CPU_ZSP

#define  MEM_BLOCK_BOUNDARY   1u /* Two 16-bit words                       */

#else

#if defined(__aarch64__)
#define  MEM_BLOCK_BOUNDARY   7ul
#else
#define  MEM_BLOCK_BOUNDARY   7u /* Eight 8-bit bytes                      */
#endif

#endif   /* HAUS_CPU_ZSP */


/*---------------------------------------------------------------------------
*
* MEM_BlockHdr
*
* The MEM_BlockHdr sits in front of each user allocated block.
*
* For simplicity, the size that we record is the size including the header.
*/

typedef struct MEM_BlockHdr_s
{
#if XCFG_MEM_DEBUG

   /*
    * We store the EndTag in this block to help ease alignment. Otherwise
    * it's highly likely that we'll waste memory by padding the start out to
    * the alignment, and then padding the end out as well.
    */

   HAPI_UINT16             debugEndTag;   /* For the previous block        */
   HAPI_UINT16             debugStartTag; /* For this block                */

#endif /* XCFG_MEM_DEBUG */

#if XCFG_MEM_DEBUG_LOCATION

   const char *            fileName;
   int                     lineNum;

#endif   /* XCFG_MEM_DEBUG_LOCATION */


   struct MEM_BlockHdr_s  *nextp; /* Ptr to next block                     */
   size_t                  blockSize;  /* Size of the block (units = sizeof)    */

} MEM_BlockHdr;

/*---------------------------------------------------------------------------
*
* MEM_BLOCK_SIZE calculates the "aligned" size of an entity
*/

#define  MEM_BLOCK_SIZE( size )  (( (size) + MEM_BLOCK_BOUNDARY ) & ~MEM_BLOCK_BOUNDARY )


#define  MEM_BLOCK_HDR_SIZE  MEM_BLOCK_SIZE( sizeof( MEM_BlockHdr ))

#define  MEM_TOTAL_BLOCK_SIZE( size )  ( MEM_BLOCK_SIZE( size ) + MEM_BLOCK_HDR_SIZE )

/* An extra block of memory is required to store the end tag (HAPI_UINT16) */

#if XCFG_MEM_DEBUG
#  define MEM_BLOCK_EXTRA_DBG_MEM_SIZE MEM_BLOCK_SIZE( sizeof( HAPI_UINT16 ))
#else
#  define MEM_BLOCK_EXTRA_DBG_MEM_SIZE 0
#endif

#endif   /* LDX_MEM_BLOCK_H */

