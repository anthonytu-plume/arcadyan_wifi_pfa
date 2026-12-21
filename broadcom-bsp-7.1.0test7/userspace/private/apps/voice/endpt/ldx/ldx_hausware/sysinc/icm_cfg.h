/****************************************************************************
*
*     <:copyright-BRCM:2002:proprietary:voice
*     
*        Copyright (c) 2002 Broadcom 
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
*  ICM_Cfg.h - Configuration file for Idle CPU Monitor
*
*  PURPOSE:
*
*     This file contains configuration information for the Idle CPU
*     Monitor.
*
*  NOTES:
*
****************************************************************************/

#ifndef ICM_CFG_H
#define ICM_CFG_H

/* ---- Include Files ---------------------------------------------------- */

#ifndef XCFG_RM_H
#include <xcfg_rm.h>
#endif

/* ---- Constants and Types ---------------------------------------------- */

/***************************************************************************
 * Calibration Phase Timer Constants
 */
#define ICM_ZSP_CLK_RATE        108000000UL    /* VPM Clock Rate                       */
#define ICM_BLOCK_INTERVAL      30UL          /*  time for estimate idle cpu in ms  */
#define ICM_BLOCK_SIZE          (ICM_BLOCK_INTERVAL * 8)
/* if the idle cpu only has 8% of the whole cpu, turn on low complexity flag */                                              
#define ICM_LOWCOMPLEXITY_THRESHOLD     (((ICM_ZSP_CLK_RATE/1000) *  ICM_BLOCK_INTERVAL) * 8/100)
/* if the idle cpu has 18% of the whole cpu, turn off low complexity flag */      
#define ICM_HIGHCOMPLEXITY_THRESHOLD    (((ICM_ZSP_CLK_RATE/1000) *  ICM_BLOCK_INTERVAL) * 18/100)

/* ---- Variable Externs ------------------------------------------------- */
/* ---- Function Prototypes ---------------------------------------------- */

#endif /* ICM_CFG_H */
