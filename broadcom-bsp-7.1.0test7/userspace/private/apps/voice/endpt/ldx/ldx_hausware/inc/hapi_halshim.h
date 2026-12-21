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
*      HAL Shim API
*
****************************************************************************/

#ifndef HAPI_HALSHIM_H
#define HAPI_HALSHIM_H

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
/* The following are statitics kept for each HAL Shim device
 */
typedef struct
{
   HAPI_UINT16 currIbdPackets;  /* Current number of IBD packets in queue  */
   HAPI_UINT16 maxIbdPackets;   /* Maximum bumber of IBD packets in queue  */
   HAPI_UINT16 underrunCount;   /* Underrun count in ms                    */

} HAPI_HALSHIMSTATS;

/* Mode of the HAL device */
typedef enum 
{
   HALSHIM_MODE_START,
   HALSHIM_NARROWBAND_MODE,
   HALSHIM_WIDEBAND_MODE,
   HALSHIM_MODE_MAX
   
} HALSHIM_MODE;

/* PCM Compression Modes */
typedef enum 
{
   HALSHIM_PCM_COMP_START = -1,
   HALSHIM_PCM_COMP_ULAW,
   HALSHIM_PCM_COMP_ALAW,
   HALSHIM_PCM_COMP_NONE,
   HALSHIM_PCM_COMP_MAX,
   
} HALSHIM_PCM_COMP_MODE;

typedef enum
{
   HAL_SHIM_CONFIG_IDLE = 0,
   HAL_SHIM_CONFIG_AUDIO = 1,
   HAL_SHIM_CONFIG_VIDEO = 2,
   HAL_SHIM_CONFIG_AUDIO_SPECIAL = 3,
   HAL_SHIM_CONFIG_AUDIO_IDECT = 4,
   HAL_SHIM_CONFIG_MAX

} HALSHIM_CONFIG_FLAG;

/* Sample size in bits */
typedef enum
{
   HALSHIM_SAMPLE_SIZE_START = -1,
   HALSHIM_SAMPLE_SIZE_8BITS = 1,   /* Do not change the values!! */
   HALSHIM_SAMPLE_SIZE_16BITS,
   HALSHIM_SAMPLE_SIZE_MAX   
   
} HALSHIM_SAMPLE_SIZE;

/* Number of DMA channels per HAL device */
typedef enum
{
   HALSHIM_PCM_CHANNELS_START = 0,
   HALSHIM_PCM_CHANNELS_ONE,        /* Do not change the values!! */
   HALSHIM_PCM_CHANNELS_TWO,
   HALSHIM_PCM_CHANNELS_NONE,
   HALSHIM_PCM_CHANNELS_MAX
   
} HALSHIM_PCM_CHANNELS; 

/* Channel mute options */
typedef enum
{
   HALSHIM_PCM_CHANNEL_MUTE_START = -1,
   HALSHIM_PCM_CHANNEL_MUTE_OFF,
   HALSHIM_PCM_CHANNEL_MUTE_ON,
   HALSHIM_PCM_CHANNEL_MUTE_MAX
   
} HALSHIM_PCM_CHANNEL_MUTE;

typedef enum
{
   HALSHIM_BYTE_ORDER_START = -1,
   HALSHIM_BYTE_ORDER_BIG_ENDIAN,   
   HALSHIM_BYTE_ORDER_LITTLE_ENDIAN,   
   HALSHIM_BYTE_ORDER_MAX
   
} HALSHIM_BYTE_ORDER;

/***************************************************************************
**        HAL SHIM COMMANDS
****************************************************************************/

/* Enable/disable a HAL Shim Device */
#define HAPI_HALSHIM_ENABLE_CMD          (HSF_MKHDR(HAPI_HALSHIM_SRV, HAPI_OPC_ENABLE_CMD))
#define HAPI_HALSHIM_ENABLE_RSP          (HSF_MKRSP_STD(HAPI_HALSHIM_ENABLE_CMD))
      /* OP1: TRUE to enable; FALSE to disable                          */
      /* OP2: Reserved                                                  */

/* Flush IBD Queue */
#define HAPI_HALSHIM_FLUSH_CMD           (HSF_MKCMD_STD(HAPI_HALSHIM_SRV, 1))
#define HAPI_HALSHIM_FLUSH_RSP           (HSF_MKRSP_STD(HAPI_HALSHIM_FLUSH_CMD))
      /* OP1: Reserved                                                  */
      /* OP2: Reserved                                                  */

/* Get Statistics */
#define HAPI_HALSHIM_GETSTATS_CMD        (HSF_MKCMD_EXT(HAPI_HALSHIM_SRV, 2))
#define HAPI_HALSHIM_GETSTATS_RSP        (HSF_MKRSP_EXT(HAPI_HALSHIM_GETSTATS_CMD))
      /* OP1: Length in bytes of HAPI_HALSHIMSTATS                               */
      /* OP2: Pointer to a buffer of size HAPI_HALSHIMSTATS                      */

/* Reset statistics */
#define HAPI_HALSHIM_RESET_STATS_CMD     (HSF_MKHDR(HAPI_HALSHIM_SRV, HAPI_OPC_RESET_STATS_CMD))
#define HAPI_HALSHIM_RESET_STATS_RSP     (HSF_MKRSP_STD(HAPI_HALSHIM_RESET_STATS_CMD))
      /* OP1: Reserved                                                  */
      /* OP2: Reserved                                                  */

/* Flush IBD Queue */
#define HAPI_HALSHIM_BUILDOUT_CMD        (HSF_MKCMD_STD(HAPI_HALSHIM_SRV, 3))
#define HAPI_HALSHIM_BUILDOUT_RSP        (HSF_MKRSP_STD(HAPI_HALSHIM_BUILDOUT_CMD))
      /* OP1: build out in number of samples (8Khz)                     */
      /* OP2: Reserved                                                  */
/* Configure the HAL device */
#define HAPI_HALSHIM_CONFIG_CMD          (HSF_MKCMD_STD(HAPI_HALSHIM_SRV, 4))
#define HAPI_HALSHIM_CONFIG_RSP          (HSF_MKRSP_STD(HAPI_HALSHIM_CONFIG_CMD))
      /* OP1: IBD mask              */
      /* OP2: Samples per HAL tick  */



#endif      /* HAPI_HALSHIM_H */
