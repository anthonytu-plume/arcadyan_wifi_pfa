/****************************************************************************
*
*  <:copyright-BRCM:2015:proprietary:voice
*  
*     Copyright (c) 2015 Broadcom 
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
****************************************************************************/
#if !defined( LDX_VHD_MEMUTILS_H )
#define LDX_VHD_MEMUTILS_H

#if 0
#define  SIZEOF_LDX_HALFSOCKET  LDX_HALFSOCKET_SIZE
#define  SIZEOF_LDX_SOCKET      LDX_SOCKET_SIZE
#define  SIZEOF_KNL_THREAD      LDX_KNLTHREAD_SIZE
#define  SIZEOF_LDX_SERVICE     LDX_SERVICE_SIZE
#else
#define  SIZEOF_LDX_HALFSOCKET  sizeof( LDX_HalfSocket )
#define  SIZEOF_LDX_SOCKET      sizeof( LDX_Socket     )
#define  SIZEOF_KNL_THREAD      sizeof( KNL_Thread  )
#define  SIZEOF_LDX_SERVICE     sizeof( LDX_Service    )
#endif

/**
* Estimates the system heap memory requirement based on the type of VHD.
*
* A heavyweight heap is required for a full featured VHD.
* A lightweight heap is required for a conference VHD.
* A half VHD heap is required for a tone/endpoint VHD.
*
* A ligthweight heap can be used to accomodate a system that use either
* a conference VHD or tone VHD.
*/

/*
 * LDX_MEMCFG_FULL_VHD_STRUCT_HEAPMEM_REQ and LDX_MEMCFG_HALF_VHD_STRUCT_HEAPMEM_REQ
 * defines the memory needed to allocate LDX Socket and VHD structures. VHDs need to
 * allocate enough memory for LDX_Socket and 1 set of (KNL_Thread + LDX_HalfSocket)
 * per thread.
 */
#define  LDX_MEMCFG_FULL_VHD_STRUCT_HEAPMEM_REQ \
   ( MEM_BLOCK_SIZE( SIZEOF_LDX_SOCKET     ) + \
     MEM_BLOCK_SIZE( SIZEOF_LDX_HALFSOCKET ) + \
     MEM_BLOCK_SIZE( SIZEOF_LDX_HALFSOCKET ))


#define LDX_MEMCFG_FULL_VHD_MEM_REQ( maxNumSrv, maxInstMem, mqInSize, mqEgSize ) \
   ( MEM_TOTAL_BLOCK_SIZE( LDX_MEMCFG_FULL_VHD_STRUCT_HEAPMEM_REQ + \
                           MEM_BLOCK_SIZE( (maxNumSrv ) * SIZEOF_LDX_SERVICE ) + \
                           MEM_BLOCK_SIZE( (maxInstMem)                      ) + \
                           MEM_BLOCK_SIZE( (mqInSize + LDX_MEDQ_MAGIC_SIZE)  ) + \
                           MEM_BLOCK_SIZE( (mqEgSize + LDX_MEDQ_MAGIC_SIZE)  ) \
                         ) + \
     MEM_TOTAL_BLOCK_SIZE( SIZEOF_KNL_THREAD ) + \
     MEM_TOTAL_BLOCK_SIZE( SIZEOF_KNL_THREAD ) \
   )


#define  LDX_MEMCFG_HALF_VHD_STRUCT_HEAPMEM_REQ   \
   ( MEM_BLOCK_SIZE( SIZEOF_LDX_SOCKET ) + \
     MEM_BLOCK_SIZE( SIZEOF_LDX_HALFSOCKET ))


#define LDX_MEMCFG_HALF_VHD_MEM_REQ( maxNumSrv, maxInstMem, mqInSize, mqEgSize ) \
   ( MEM_TOTAL_BLOCK_SIZE( LDX_MEMCFG_HALF_VHD_STRUCT_HEAPMEM_REQ + \
                           MEM_BLOCK_SIZE( (maxNumSrv ) * SIZEOF_LDX_SERVICE ) + \
                           MEM_BLOCK_SIZE( (maxInstMem)                      ) + \
                           MEM_BLOCK_SIZE( (mqInSize + LDX_MEDQ_MAGIC_SIZE)                      ) + \
                           MEM_BLOCK_SIZE( (mqEgSize + LDX_MEDQ_MAGIC_SIZE)                      ) \
                         ) + \
     MEM_TOTAL_BLOCK_SIZE( SIZEOF_KNL_THREAD ) \
   )
#endif /* LDX_VHD_MEMUTILS_H */
