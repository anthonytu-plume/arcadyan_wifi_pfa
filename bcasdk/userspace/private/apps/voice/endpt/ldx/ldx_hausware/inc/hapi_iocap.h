/***************************************************************************
*
* <:copyright-BRCM:2003:proprietary:voice
* 
*    Copyright (c) 2003 Broadcom 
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
****************************************************************************
*
*    Description:
*
*      HAL Capture API
*
****************************************************************************/

#ifndef HAPI_IOCAP_H
#define HAPI_IOCAP_H

/* ---- Include Files ---------------------------------------------------- */

#ifndef HAPI_TYPES_H
#include <hapi_types.h>                /* HAPI environment definitions     */
#endif

#ifndef HAPIIDS_H
#include <hapiids.h>                   /* Hausware API object ids          */
#endif

#ifndef HAPI_OPCODE_H
#include <hapi_opcode.h>               /* Hausware generic cmds/events     */
#endif

/* ---- Constants and Types ---------------------------------------------- */
#define HAL_CAPTURE_ENABLED      1

#define HAL_CAP_MAX_CHAN 10

/* Its important that the buffer size is in multiples of the largest possible samples per interrupt */
#define HAL_CAP_MAX_SAMP_RATE_KHZ    16
#define HAL_CAP_MIN_PCMINT_RATE_MS   10
#define HAL_CAP_MAX_SAMP_PER_INT     (HAL_CAP_MAX_SAMP_RATE_KHZ * HAL_CAP_MIN_PCMINT_RATE_MS)        
#define HAL_CAP_NUM_SAMPLES          ((HAL_CAP_MAX_SAMP_PER_INT) * 50)  // 8,000 samples total = 0.5sec WB, 1sec NB capture

typedef struct {
   int enabled;
   int chan;
   void *  ingressCircBufHdl;
   void *  egressCircBufHdl;
} HAL_CAP_INFO;

typedef enum HAL_CAPTURE_DIRECTION
{
   HAL_CAPTURE_DIRECTION_INGRESS = 0, /* Don't change the numbering since it's used as array index */
   HAL_CAPTURE_DIRECTION_EGRESS,
   HAL_CAPTURE_DIRECTION_MAX
} HAL_CAPTURE_DIRECTION;


// /***************************************************************************
// **        HAL SHIM COMMANDS
// ****************************************************************************/

// /* Enable/disable a HAL Shim Device */
// #define HAPI_IOCAP_ENABLE_CMD          (HSF_MKHDR(HAPI_IOCAP_SRV, HAPI_OPC_ENABLE_CMD))
// #define HAPI_IOCAP_ENABLE_RSP          (HSF_MKRSP_STD(HAPI_IOCAP_ENABLE_CMD))
//       /* OP1: TRUE to enable; FALSE to disable                          */
//       /* OP2: Reserved                                                  */

// /* Flush IBD Queue */
// #define HAPI_IOCAP_FLUSH_CMD           (HSF_MKCMD_STD(HAPI_IOCAP_SRV, 1))
// #define HAPI_IOCAP_FLUSH_RSP           (HSF_MKRSP_STD(HAPI_IOCAP_FLUSH_CMD))
//       /* OP1: Reserved                                                  */
//       /* OP2: Reserved                                                  */

// /* Configure the HAL device */
// #define HAPI_IOCAP_CONFIG_CMD          (HSF_MKCMD_STD(HAPI_IOCAP_SRV, 4))
// #define HAPI_IOCAP_CONFIG_RSP          (HSF_MKRSP_STD(HAPI_IOCAP_CONFIG_CMD))
//       /* OP1: IBD mask              */
//       /* OP2: Samples per HAL tick  */



#endif      /* HAPI_IOCAP_H */
