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
*****************************************************************************
*  hapi_dpr.h - development profiler definitions
*
*  PURPOSE:
*
*     This file contains global definitions for using the development
*     profiler within the DSP application.
****************************************************************************/
#ifndef HAPI_DPR_H
#define HAPI_DPR_H

/* ---- Include Files ---------------------------------------------------- */

#include <hapi_types.h>                /* HausWare environment definitions    */
#include <hapi_opcode.h>               /* Opcode information                  */
#include <hapiids.h>                   /* Opcode information                  */

 
/* ---- Constants and Types ---------------------------------------------- */
#define HAPI_DPR_MAX_N_COUNTERS   32

typedef struct STATS_SET
{
   HAPI_UINT32 cycles;        /* Number of cycles       */
} STATS_SET;

/*
 * Development profiler commands
 */
#define HAPI_DPR_ENABLE_CMD      (HSF_MKHDR(HAPI_DPR_SRV, HAPI_OPC_ENABLE_CMD))
#define HAPI_DPR_SETREGS_CMD     (HSF_MKCMD_EXT(HAPI_DPR_SRV, 2))
#define HAPI_DPR_SETREG1_CMD     (HSF_MKCMD_EXT(HAPI_DPR_SRV, 4))
#define HAPI_DPR_RESET_STATS_CMD (HSF_MKHDR(HAPI_DPR_SRV, HAPI_OPC_RESET_STATS_CMD))
#define HAPI_DPR_GETREGS_CMD     (HSF_MKCMD_EXT(HAPI_DPR_SRV, 1))
#define HAPI_DPR_GETSTATS_CMD    (HSF_MKCMD_EXT(HAPI_DPR_SRV, 5))

/*
 * Development profiler responses
 */
#define HAPI_DPR_ENABLE_RSP      (HSF_MKRSP_STD(HAPI_DPR_ENABLE_CMD))
#define HAPI_DPR_SETREGS_RSP     (HSF_MKRSP_STD(HAPI_DPR_SETREGS_CMD))
#define HAPI_DPR_SETREG1_RSP     (HSF_MKRSP_STD(HAPI_DPR_SETREG1_CMD))
#define HAPI_DPR_RESET_STATS_RSP (HSF_MKRSP_STD(HAPI_DPR_RESET_STATS_CMD))
#define HAPI_DPR_GETSTATS_RSP    (HSF_MKRSP_EXT(HAPI_DPR_GETSTATS_CMD))
#define HAPI_DPR_GETREGS_RSP     (HSF_MKRSP_EXT(HAPI_DPR_GETREGS_CMD))

/*
 * Development profiler asynchronous events
 */
#define HAPI_DPR_STATS_EVT       (HSF_MKEVT_EXT(HAPI_DPR_SRV, 0))
   /* op1: Length of stats array structure
      op2: Pointer to stats array structure */

/*
 * Definitions of development blocks
 */

/* hlapmisr.c */
#define   HAPI_DPR_BLOCK_0          0   /* LHAPI Ingress Processing */
#define   HAPI_DPR_BLOCK_2          2   /* LHAPI Egress Processing */
#define   HAPI_DPR_BLOCK_3          3   /* KNL_FramSync */

#define   DPR_BLOCK_VHD_THREAD      0xF1  /* VHD thread    */
#define   DPR_BLOCK_HAL_SHIM        0xF2  /* HAL Shim      */
#define   DPR_BLOCK_VHD_OBD         0xF3  /* OBD processing */

typedef enum
{
   DPR_DIRECTION_EGRESS = 1,
   DPR_DIRECTION_INGRESS = 2,
   DPR_DIRECTION_BLOCK = 4
} HAPI_DPR_DIRECTION;

/*
 * Development profiler configuration registers
 */
typedef struct
{
   HAPI_UINT16 handle;      /* Handle Specific or Block number */
   HAPI_UINT16 srvId;       /* Service ID                      */
   HAPI_UINT16 direction;   /* Direction                       */
} HAPI_DPR_REG;

typedef struct
{
   HAPI_UINT16   maxRegs;
   HAPI_DPR_REG  regs[HAPI_DPR_MAX_N_COUNTERS];
} HAPI_DPR_REGS;
/*
 * Development profiler statistics (16-bit version)
 */
typedef struct
{
   HAPI_UINT16  iterationsLow;  /* Number of data points taken     */
   HAPI_UINT16  iterationsHigh; /* Number of data points taken     */
   HAPI_UINT16  currentLow;     /* Current value                   */
   HAPI_UINT16  currentHigh;    /* Current value                   */
   HAPI_UINT16  totalLowLow;    /* Total - Low 32 bits             */
   HAPI_UINT16  totalLowHigh;   /* Total - Low 32 bits             */
   HAPI_UINT16  totalHighLow;   /* Total - High 32 bits            */
   HAPI_UINT16  totalHighHigh;  /* Total - High 32 bits            */
   HAPI_UINT16  avgLow;         /* Running average                 */
   HAPI_UINT16  avgHigh;        /* Running average                 */
   HAPI_UINT16  maxLow;         /* Maximum value                   */
   HAPI_UINT16  maxHigh;        /* Maximum value                   */
   HAPI_UINT16  minLow;         /* Minimum value                   */
   HAPI_UINT16  minHigh;        /* Minimum value                   */
} HAPI_DPR_STATS;


#endif /* HAPI_DPR_H */
