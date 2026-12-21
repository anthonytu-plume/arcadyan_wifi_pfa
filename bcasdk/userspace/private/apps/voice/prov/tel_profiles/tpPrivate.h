/****************************************************************************
*
* <:copyright-BRCM:2013:proprietary:voice 
* 
*    Copyright (c) 2013 Broadcom 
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
*
 ************************************************************************/

#ifndef __TP_PRIVATE_H__
#define __TP_PRIVATE_H__

/***********************************************************************
 * file tp_private.h
 *       This header file contains functions used by various files
 *        for telephony profiles.
 *
 *  The functions in this file are not intended for use by other layers.
 *
 ***********************************************************************/
#include <tpNanoxml.h>
#include <endpoint_api.h>
#include <bcm_slicslac.h>
#include <hdspClass.h>
#include <hapi_pte.h>

#define TAG_MAX_LEVEL 10

#define provLog(fmt, ...)         voiceLog(VOICE_MODULE_PROV, VOICE_LOGLEVEL_ALWAYS,  __FUNCTION__, fmt, ##__VA_ARGS__)
#define provLogEmerg(fmt, ...)    voiceLog(VOICE_MODULE_PROV, VOICE_LOGLEVEL_EMERG,   __FUNCTION__, fmt, ##__VA_ARGS__)
#define provLogCrit(fmt, ...)     voiceLog(VOICE_MODULE_PROV, VOICE_LOGLEVEL_CRIT,    __FUNCTION__, fmt, ##__VA_ARGS__)
#define provLogAlert(fmt, ...)    voiceLog(VOICE_MODULE_PROV, VOICE_LOGLEVEL_ALERT,   __FUNCTION__, fmt, ##__VA_ARGS__)
#define provLogErr(fmt, ...)      voiceLog(VOICE_MODULE_PROV, VOICE_LOGLEVEL_ERROR,   __FUNCTION__, fmt, ##__VA_ARGS__)
#define provLogWarning(fmt, ...)  voiceLog(VOICE_MODULE_PROV, VOICE_LOGLEVEL_WARNING, __FUNCTION__, fmt, ##__VA_ARGS__)
#define provLogNotice(fmt, ...)   voiceLog(VOICE_MODULE_PROV, VOICE_LOGLEVEL_NOTICE,  __FUNCTION__, fmt, ##__VA_ARGS__)
#define provLogInfo(fmt, ...)     voiceLog(VOICE_MODULE_PROV, VOICE_LOGLEVEL_INFO,    __FUNCTION__, fmt, ##__VA_ARGS__)
#define provLogDebug(fmt, ...)    voiceLog(VOICE_MODULE_PROV, VOICE_LOGLEVEL_DEBUG,   __FUNCTION__, fmt, ##__VA_ARGS__)


/* Class state-machine types from classStm.h. Please sync it up. 
Just can not include the classStm.h here because it has too many dependencies*/
typedef enum  CLASSSTM_TYPE
{
   /* Class I, onhook, during ringing caller-id. */
   CLASSSTM_TYPE_ONHOOK_RING_CLID,

   /* Class I, onhook, line-reversal CAR/IR (Japan style) caller-id. */
   CLASSSTM_TYPE_ONHOOK_LRCARIR_CLID,

   /* Class I, onhook, dual-tone alerting signal (DTAS) caller-id. */
   CLASSSTM_TYPE_ONHOOK_DTAS_CLID,

   /* Class I, onhook, ring-pulse alerting signal (RPAS) caller-id. */
   CLASSSTM_TYPE_ONHOOK_RPAS_CLID,

   /* Class I, onhook, line-reversal alerting signal (LRAS) caller-id. */
   CLASSSTM_TYPE_ONHOOK_LRAS_CLID,

   /* Class I, onhook, no alering signal (NOAS) caller-id. Caller-id is sent before first ring. */
   CLASSSTM_TYPE_ONHOOK_NOAS_CLID,

   /* Class I, onhook, line-reversal DTMF  caller-id. Caller-id is sent before first ring. */
   CLASSSTM_TYPE_ONHOOK_LRDTMF_CLID,

   /* Class II, offhook, caller-id (provisioned tones). */
   CLASSSTM_TYPE_OFFHOOK_CLID,

   /* Class II, offhook, caller-id Japanese. */
   CLASSSTM_TYPE_OFFHOOK_CLID_JPN,

   /* Visual Message Waiting Indicator (VMWI) with open switch interval (OSI). */
   CLASSSTM_TYPE_OSI_VMWI,

   /* Visual Message Waiting Indicator (VMWI) with dual-tone alerting signal (DTAS). */
   CLASSSTM_TYPE_DTAS_VMWI,

   /* Visual Message Waiting Indicator (VMWI) with ring-pulse alerting signal (RPAS). */
   CLASSSTM_TYPE_RPAS_VMWI,

   /* Visual Message Waiting Indicator (VMWI) with line-reversal alerting signal (LRAS). */
   CLASSSTM_TYPE_LRAS_VMWI

} CLASSSTM_TYPE;


typedef enum
{
   TP_SUCCESS = 0,
   TP_ERROR = -1,
   TP_ERROR_NOREESOURCE = -2,
} TP_RET;

typedef void (*TAG_PROCESS_FUNC) (char *tagName, const void *datap);

typedef struct TAG_MAP
{
   char                 *tagName;                     /* tag name string */
   const struct TAG_MAP *tagMap;                      /* pointer to next level tagMap */
   TAG_PROCESS_FUNC      processFunc;                 /* pointer to the process function */
} TAG_MAP;

typedef struct 
{
   char                 *tagName;                     /* tag name string */
   EPPROV                provItem;                    /* endpoint provision item id */
} TAG_PROV_MAP;


/** this is a context structure for use during nanoxml callback. */
typedef struct
{
   const TAG_MAP     *tagMap[TAG_MAX_LEVEL];             /* tagMap pointer stack*/
   TAG_PROCESS_FUNC   procFunc;                          /* process function pointer */
   int                tagLevel;                          /* tracking the tag level */
   int                ignoreTag;                         /* 1 = Tag is ignored, 0 = Tag should be processed*/
   int                countryFound;                      /* Have we found the country name? 1 = yes, 0 = No */
   EPPROV             provItemId;                        /* endpoint provision item id */
   void              *provItemValuePtr;                  /* pointer to endpoint provision value */
   int                provItemSize;                      /* size of the provision value */
   char               curTagName[NXML_MAX_NAME_SIZE+1];  /* the current tagName */
   char               instAttrValid;                     /* 1 = instance attribute is found, 0 = invalid */
   TP_RET             ret;                               /* Any errors detected during callback. */
} PARSER_CONTEXT;

typedef struct
{
   char             *valueStr;    /* value string */
   CLASSSTM_TYPE     stmType;     /* class statemachine type */
} CLASSSTM_MAP;

typedef struct
{
   char             *valueStr;   /* value string */
   CLASS_SIG_TYPE   sigType;     /* class signal type */
} CLASSSIG_MAP;

typedef struct
{
   char   *valueStr;   /* value string */
   int    type;        /* sdmf or mdmf */
} VMWIDMF_MAP;

typedef struct
{
   char                  *valueStr;  /* value string */ 
   enum ss_ring_waveform  wave;      /* wave type */
} RINGWAVE_MAP;

typedef struct
{
   char                  *valueStr;    /* value string   */ 
   HAPI_PTE_ADM          admType;      /* PTE Admin Type */
} PTEADM_MAP;

typedef struct
{
   char                  *valueStr;  /* value string */ 
   HAPI_PTE_DTMFDDGT      DTMFDDGT;      /* DTMFDDGT type */
} PTE_DTMFDDGT_MAP;

typedef struct
{
   VRG_COUNTRY    country;
   char          *countryName;
} COUNTRY_MAP;

/* Get file size */
int tpFile_getSize(const char *filename);

/** Load the config file from file system to memory.
 */
TP_RET tpFile_copyToBuffer(const char *filename, unsigned char *buf, int *bufSize);


#endif /* __TP_PRIVATE_H__ */
