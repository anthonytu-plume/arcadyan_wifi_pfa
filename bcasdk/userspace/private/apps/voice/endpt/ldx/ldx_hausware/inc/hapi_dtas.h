/****************************************************************************
 *
 * <:copyright-BRCM:2015:proprietary:voice
 * 
 *    Copyright (c) 2015 Broadcom 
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
 *  HAUSWARE Definitions for Call Discriminator
 *
 *  PURPOSE:
 *     This file contains the API definitions for the Call Discriminator
 *
 ****************************************************************************/

#ifndef HAPI_DTAS_H                        /* support nested includes */
#define HAPI_DTAS_H

#ifndef HAPI_TYPES_H
#include <hapi_types.h>
#endif
#ifndef HAPIIDS_H
#include <hapiids.h>                   /* Hausware service ids */
#endif
#ifndef HAPI_OPCODE_H
#include <hapi_opcode.h>                  /* Hausware generic cmds/events */
#endif

#define HAPIDTASSRV                    HAPI_DTAS_SRV

/* status register mask */
#define DTAS_ENABLED         0x1     /* DTAS Enabled */

/***************************************************************************
**        DTAS SERVICE COMMANDS
****************************************************************************/

#define HAPI_DTAS_ENABLE_CMD            (HSF_MKHDR(HAPIDTASSRV, HAPI_OPC_ENABLE_CMD))  /* enable */
      /* OP1: 1=ENABLE, 0=DISABLE */
      /* OP2: reserved = 0        */

/***************************************************************************
**        DTAS SERVICE ASYNCHRONOUS EVENTS
****************************************************************************/

#define HAPI_DTAS_DETECT_EVT            (HSF_MKEVT_STD(HAPIDTASSRV, 0))  /* DTAS detected */
      /* OP1: DTAS Detector Mask */
      /* OP2: 1 = ON, 0 = OFF */

/* Mapping from new to old defines */
/* This is to minimize the code changes */

#define HAPI_DTAS_ENABLE              HAPI_DTAS_ENABLE_CMD

#define HAPI_DTAS_DETECT              HAPI_DTAS_DETECT_EVT


/* status register mask */
#define DTAS_ENABLED         0x1     /* CDIS Enabled */

#endif      /* HAPI_CDIS_H */


