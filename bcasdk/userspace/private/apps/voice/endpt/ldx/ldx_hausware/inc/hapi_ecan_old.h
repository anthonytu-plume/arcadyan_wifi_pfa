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
*  hapi_ecan_old.h
*
*  PURPOSE:
*
*     This file implements the ECAN API definitions.
*
*  NOTES:
*
****************************************************************************/
#ifndef HAPI_ECAN_OLD_H                          /* support nested includes */
#define HAPI_ECAN_OLD_H

#ifndef HAPI_TYPES_H
#include <hapi_types.h>                /* Hausware environment definitions */
#endif
#ifndef HAPIGDEF_H
#include <hapigdef.h>                  /* Hausware API Global definitions */
#endif
#ifndef HAPIIDS_H
#include <hapiids.h>                   /* Hausware service ids */
#endif
#ifndef HAPI_OPCODE_H
#include <hapi_opcode.h>                  /* Hausware generic cmds/events */
#endif

#ifdef __cplusplus
extern "C" {
#endif

/****************************************************************************
*  DEPENDENCIES
****************************************************************************/
/*
 * Generic commands:
 *    - have the STD/EXT bit set in the HAPI_OPC_xxx define
 *    - don't require descriptions of op1 and op2 - see hapi_opcode.h for these
 */
#define  HAPI_ECAN_ENABLE_CMD        (HSF_MKHDR(HAPI_ECAN_SRV, HAPI_OPC_ENABLE_CMD))

/*
 * Ecan service specific commands
 */

#define  HAPI_ECAN_DISABLE_CMD        (HSF_MKCMD_STD(HAPI_ECAN_SRV, 0))
#define  HAPI_ECAN_ADAPT_CMD          (HSF_MKCMD_STD(HAPI_ECAN_SRV, 2))
#define  HAPI_ECAN_NLP_CMD            (HSF_MKCMD_STD(HAPI_ECAN_SRV, 3))
#define  HAPI_ECAN_RESETCOEFF_CMD     (HSF_MKCMD_STD(HAPI_ECAN_SRV, 4))
#define  HAPI_ECAN_SETMINERL_CMD      (HSF_MKCMD_STD(HAPI_ECAN_SRV, 8))
#define  HAPI_ECAN_NOISEGEN_CMD       (HSF_MKCMD_STD(HAPI_ECAN_SRV, 9))
#define  HAPI_ECAN_SETMAXERL_CMD      (HSF_MKCMD_STD(HAPI_ECAN_SRV, 10))

/*
 * Ecan service specific events
 */
#define  HAPI_ECAN_STATE_EVT      (HSF_MKEVT_STD(HAPI_ECAN_SRV, 0))
   /* op1: no. of bits sent
      op2: reserved = 0 */


#define HAPI_ECAN_GETSTATS_EVT         (HSF_MKEVT_EXT(HAPI_ECAN_SRV, 5))
   /* op1: size of structure in bytes */
   /* op2:  hszecanstats structure */


typedef struct HSZECANSTATS
{
   HAPI_UINT16 ltRxPowerErlLo;                 /* rx power lo */
   HAPI_UINT16 ltRxPowerErlHi;                 /* rx power hi */
   HAPI_UINT16 ltTxPowerErlLo;                 /* tx power lo*/
   HAPI_UINT16 ltTxPowerErlHi;                 /* tx power hi */
   HAPI_UINT16 errorPowerpMinLo;               /* error power lo */
   HAPI_UINT16 errorPowerpMinHi;               /* error power hi */
   HAPI_UINT16 ecanClientOptions;              /* NLPEnable, AdaptEnable, Bypass, bit values */
   HAPI_UINT16 erl;                            /* Echo Return Loss */
   HAPI_UINT16 erle;                           /* Echo Return Loss Enhanced */
   HAPI_UINT16 minimumErl;                     /* Minimum ERL value */
   HAPI_UINT16 hangCountOn;                    /* the hang count before NLP is turned on */
   HAPI_UINT16 hangCountOff;                   /* the hang count before NLP is turned off */
   HAPI_UINT16 adaptStatus;                    /* Indicates whether ECAN is currently adapting */
   HAPI_UINT16 adaptCount;                     /* adaptation count */
   HAPI_UINT16 hangCountNear;                  /* hang counter when near end is detected */
   HAPI_UINT16 combinedLossNLP;                /* the combined loss before NLP is applied */
   HAPI_SINT16 nlpBurstCount;                  /* counter for NLP (increments when on, decrements when off) */
   HAPI_SINT16 noiseAdjust;                    /* adjustment applied to CNG power */
   HAPI_UINT16 maximumErl;                     /* Maximum ERL value */

} HSZECANSTATS;


/* GENERIC ECAN COMMANDS */
#define  HAPIECAN_ENABLE     HAPI_ECAN_ENABLE_CMD
#define  HAPIECAN_DISABLE    HAPI_ECAN_DISABLE_CMD


/* HOTHAUS ECAN SPECIFIC COMMANDS */
#define  HAPIECAN_ADAPT      HAPI_ECAN_ADAPT_CMD
#define  HAPIECAN_NLP        HAPI_ECAN_NLP_CMD
#define  HAPIECAN_RESETCOEFF HAPI_ECAN_RESETCOEFF_CMD
#define  HAPIECAN_SETMINERL  HAPI_ECAN_SETMINERL_CMD
/* ECAN EVENTS SENT TO RESOURCE MANAGER */
#define HAPIECAN_STATE       HAPI_ECAN_STATE_EVT   /* ECAN state of pxd */

#ifdef __cplusplus
}
#endif

#endif /* HAPI_ECAN_OLD_H */
