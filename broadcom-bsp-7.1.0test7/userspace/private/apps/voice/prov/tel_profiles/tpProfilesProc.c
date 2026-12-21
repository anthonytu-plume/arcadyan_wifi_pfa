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
****************************************************************************
*    Filename: tpProfilesProc.c
*
****************************************************************************
*    Description:
*
*     This file contains functions parses each locale parameters.
*
****************************************************************************/

/* ---- Include Files ---------------------------------------- */
#include "tpPrivate.h"
#include <stdlib.h>
#include <string.h>
#include <voiceLog.h>
#include <stdio.h>
#include <ctype.h>

#include <endpoint_api.h>
#include <hdspTone.h>
#include <vrgRing.h>

/* ---- Private Function Prototypes -------------------------- */
void  provIntValueProc(char *tagName, const void *datap);
void  HighVringSupportProc(char *tagName, const void *datap);
void  countryTagProc(char *tagName, const void *datap);
void  noSteadyToneProc(char *tagName, const void *datap);
void  tonesProc(char *tagName, const void *datap);
void  profileRepetProc(char *tagName, const void *datap);
void  toneNameProc(char *tagName, const void *datap);

void  frequenciesProc(char *tagName, const void *datap);
void  modulatePercentProc(char *tagName, const void *datap);
void  modulateToneProc(char *tagName, const void *datap);
void  silenceDurationProc(char *tagName, const void *datap);
void  soundDurationProc(char *tagName, const void *datap);
void  toneRepetProc(char *tagName, const void *datap);

void  levelProc(char *tagName, const void *datap);
void  hertzProc(char *tagName, const void *datap);

void  ringNameProc(char *tagName, const void *datap);
void  patternTypeProc(char *tagName, const void *datap);
void  patternProc(char *tagName, const void *datap);

void  cidModeProc(char *tagName, const void *datap);
void  cidSigProtProc(char *tagName, const void *datap);
void  vmwiModeProc(char *tagName, const void *datap);
void  vmwiSigProtProc(char *tagName, const void *datap);
void  vmwiMsgFormatProc(char *tagName, const void *datap);
void  ringWaveformProc(char *tagName, const void *datap);
void  pteAdmProc(char *tagName, const void *datap);

void  CIDFskParmsNameProc(char *tagName, const void *datap);
void  amplitudeProc(char *tagName, const void *datap);
void  markFrequencyProc(char *tagName, const void *datap);
void  spaceFrequencyProc(char *tagName, const void *datap);
void  startNumSeizesProc(char *tagName, const void *datap);
void  startNumMarksProc(char *tagName, const void *datap);

void  CIDDtmfParmsNameProc(char *tagName, const void *datap);
void  dbLevelProc(char *tagName, const void *datap);
void  pulseTimeProc(char *tagName, const void *datap);
void  startCodeProc(char *tagName, const void *datap);
void  endCodeProc(char *tagName, const void *datap);
void  privateCodeProc(char *tagName, const void *datap);
void  unavailCodeProc(char *tagName, const void *datap);
void  errorCodeProc(char *tagName, const void *datap);
void  redirectingCodeProc(char *tagName, const void *datap);
void  informationCodeProc(char *tagName, const void *datap);
void  DTMFpauseTimeoutProc(char *tagName, const void *datap);
void  DTMFsessionTimeoutProc(char *tagName, const void *datap);
void  ringAfterClidTimeoutProc(char *tagName, const void *datap);

/* ---- Private Constants -------------------------- */
extern const TAG_PROV_MAP tagProvItemMap[];
extern const TAG_MAP ringProfileTagMap[];
extern const TAG_MAP frequencyTagMap[];
extern const TAG_MAP toneTagMap[];
extern const TAG_MAP toneProfileTagMap[];
extern const TAG_MAP rootTagMap[];
extern const CLASSSTM_MAP clidModeMap[];
extern const CLASSSTM_MAP vmwiModeMap[];
extern const CLASSSIG_MAP clidSigTypeMap[];
extern const CLASSSIG_MAP vmwiSigTypeMap[];
extern const VMWIDMF_MAP vmwiDMFMap[];
extern const RINGWAVE_MAP ringWaveMap[];
extern const PTEADM_MAP pteAdmMap[];
extern const PTE_DTMFDDGT_MAP pteDTMFDDGTMap[];


/* ---- Private Types -------------------------- */

/* ---- Private Variables ------------------------------------ */
PARSER_CONTEXT parserCtx;

VRG_CLASS_FSK curCIDFskParms;
VRG_CLASS_DTMF curCIDDtmfParms;
HDSP_TONE_PROV_PATTERN curTone;
VRG_RING_PROFILE curRing;
int curIntValue;

int toneInstance;
int freqInstance;
int ringPatternInstance;
int privateCodeInstance;
int unavailCodeInstance;
int errorCodeInstance;

/* ---- Private Function Prototypes -------------------------- */
static EPPROV mapNameToProvItem(const char *tagName)
{
   const TAG_PROV_MAP *curTagProvMapPtr = tagProvItemMap;   /* pointer to current tag prov map */

   if (tagName)
   {
      /* try to find the tagName in tag map. */
      while (curTagProvMapPtr->tagName != NULL)
      {
         if (strcasecmp(curTagProvMapPtr->tagName, tagName) == 0)
         {  /* match found */
            break;
         }  /* if */
         /* advance to next event */
         curTagProvMapPtr++;
      }  /* while */

      /* was match found? */
      if (curTagProvMapPtr->tagName != NULL)
      {  /* match found */
         return (curTagProvMapPtr->provItem);
      }
   }

   /* no match found */
   provLogWarning("%s: no match is found for tagName %s!\n", __FUNCTION__, tagName);
   return (EPPROV_LastItem);
}

void  provIntValueProc(char *tagName, const void *datap)
{
   provLogDebug("%s:\n", __FUNCTION__);
   if (tagName && !datap)  /* called by the tagBeginCallback */
   {
      parserCtx.provItemId = mapNameToProvItem(tagName);
      parserCtx.provItemValuePtr = (int *)(&curIntValue);
      parserCtx.provItemSize = sizeof(curIntValue);
      if (parserCtx.provItemId == EPPROV_LastItem)
      {
         /* ignore the value if the provItem is not found */
         parserCtx.provItemValuePtr = NULL;
      }
    }
    else if (!tagName && datap && (parserCtx.provItemValuePtr)) /* called by dataCallback */
    {
       /* convert the data to int value */
       curIntValue = atoi(datap);
       provLogInfo("%s: provItem %d, value %d\n", __FUNCTION__, parserCtx.provItemId, *((int *)parserCtx.provItemValuePtr) );
    }
    else
    {
       provLogErr("%s: Caller is unknown\n", __FUNCTION__ );
       parserCtx.ret = TP_ERROR;
    }
}



void  HighVringSupportProc(char *tagName, const void *datap)
{
   provLogDebug("%s:\n", __FUNCTION__);

   if (tagName && !datap)  /* called by the tagBeginCallback */
   {
      parserCtx.provItemId = mapNameToProvItem(tagName);
      parserCtx.provItemValuePtr = (int *)(&curIntValue);
      parserCtx.provItemSize = sizeof(curIntValue);
      if (parserCtx.provItemId == EPPROV_LastItem)
      {
         /* ignore the value if the provItem is not found */
         parserCtx.provItemValuePtr = NULL;
      }
   }
   else if (!tagName && datap && (parserCtx.provItemValuePtr)) /* called by dataCallback */
   {
      /* convert the data to int value */
      if (strcasecmp(datap, "false")== 0)
      {
         curIntValue = FALSE;
      }
      else
      {
         curIntValue = TRUE;
      }
      provLogInfo("%s: provItem %d, value %d\n", __FUNCTION__, parserCtx.provItemId, *((int *)parserCtx.provItemValuePtr) );
   }
   else
   {
      provLogErr("%s: Caller is unknown\n", __FUNCTION__ );
      parserCtx.ret = TP_ERROR;
   }
}

void  countryTagProc(char *tagName, const void *datap)
{
   if (tagName) {};
   if (datap) {};
   provLogDebug("%s: Do nothing for the country tag at the moment\n", __FUNCTION__);
}

void  CIDFskParmsNameProc(char *tagName, const void *datap)
{
   provLogDebug("%s:\n", __FUNCTION__);

   /* only handle the call from data callback */
   if (!tagName && datap)
   {
      /* convert the data to int value */
      parserCtx.provItemId = mapNameToProvItem(datap);
      if (parserCtx.provItemId == EPPROV_LastItem)
      {
         /* ignore the value if the provItem is not found */
         parserCtx.provItemValuePtr = NULL;
      }
      else
      {
         parserCtx.provItemValuePtr = (VRG_CLASS_FSK *)(&curCIDFskParms);
         parserCtx.provItemSize = sizeof(VRG_CLASS_FSK);
         provLogInfo("%s: provItem %d\n", __FUNCTION__, parserCtx.provItemId );
      }
   }
}

void  amplitudeProc(char *tagName, const void *datap)
{
   int value;
   VRG_CLASS_FSK *CIDFskParmsProfile;

   CIDFskParmsProfile = (VRG_CLASS_FSK *)(parserCtx.provItemValuePtr);

   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && CIDFskParmsProfile)
   {
      value = atoi(datap);
      CIDFskParmsProfile->amplitude = value;
      provLogInfo("%s: amplitude = %d\n", __FUNCTION__, value );
   }
}

void  markFrequencyProc(char *tagName, const void *datap)
{
   int value;
   VRG_CLASS_FSK *CIDFskParmsProfile;

   CIDFskParmsProfile = (VRG_CLASS_FSK *)(parserCtx.provItemValuePtr);

   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && CIDFskParmsProfile)
   {
      value = atoi(datap);
      CIDFskParmsProfile->markFrequency = value;
      provLogInfo("%s: markFrequency = %d\n", __FUNCTION__, value );
   }
}

void  spaceFrequencyProc(char *tagName, const void *datap)
{
   int value;
   VRG_CLASS_FSK *CIDFskParmsProfile;

   CIDFskParmsProfile = (VRG_CLASS_FSK *)(parserCtx.provItemValuePtr);

   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && CIDFskParmsProfile)
   {
      value = atoi(datap);
      CIDFskParmsProfile->spaceFrequency = value;
      provLogInfo("%s: spaceFrequency = %d\n", __FUNCTION__, value );
   }
}

void  startNumSeizesProc(char *tagName, const void *datap)
{
   int value;
   VRG_CLASS_FSK *CIDFskParmsProfile;

   CIDFskParmsProfile = (VRG_CLASS_FSK *)(parserCtx.provItemValuePtr);

   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && CIDFskParmsProfile)
   {
      value = atoi(datap);
      CIDFskParmsProfile->startNumSeizes = value;
      provLogInfo("%s: startNumSeizes = %d\n", __FUNCTION__, value );
   }
}

void  startNumMarksProc(char *tagName, const void *datap)
{
   int value;
   VRG_CLASS_FSK *CIDFskParmsProfile;

   CIDFskParmsProfile = (VRG_CLASS_FSK *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && CIDFskParmsProfile)
   {
      value = atoi(datap);
      CIDFskParmsProfile->startNumMarks = value;
      provLogInfo("%s: startNumMarks = %d\n", __FUNCTION__, value );
   }
}

void  CIDDtmfParmsNameProc(char *tagName, const void *datap)
{
   provLogDebug("%s:\n", __FUNCTION__);

   /* only handle the call from data callback */
   if (!tagName && datap)
   {
      /* convert the data to int value */
      parserCtx.provItemId = mapNameToProvItem(datap);
      if (parserCtx.provItemId == EPPROV_LastItem)
      {
         /* ignore the value if the provItem is not found */
         parserCtx.provItemValuePtr = NULL;
      }
      else
      {
         parserCtx.provItemValuePtr = (VRG_CLASS_DTMF *)(&curCIDDtmfParms);
         parserCtx.provItemSize = sizeof(VRG_CLASS_DTMF);
         provLogInfo("%s: provItem %d\n", __FUNCTION__, parserCtx.provItemId );
      }
   }
}


void  dbLevelProc(char *tagName, const void *datap)
{
   UINT16 value;
   VRG_CLASS_DTMF *CIDDtmfParmsProfile;

   CIDDtmfParmsProfile = (VRG_CLASS_DTMF *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && CIDDtmfParmsProfile)
   {
      value = atoi(datap);
      CIDDtmfParmsProfile->dbLevel = value;
      provLogInfo("%s: dbLevel = %d\n", __FUNCTION__, value );
   }
}

void  pulseTimeProc(char *tagName, const void *datap)
{
   UINT16 value;
   VRG_CLASS_DTMF *CIDDtmfParmsProfile;

   CIDDtmfParmsProfile = (VRG_CLASS_DTMF *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && CIDDtmfParmsProfile)
   {
      value = atoi(datap);
      CIDDtmfParmsProfile->pulseTime = value;
      provLogInfo("%s: pulseTime = %d\n", __FUNCTION__, value );
   }
}

void  startCodeProc(char *tagName, const void *datap)
{
   VRG_CLASS_DTMF *CIDDtmfParmsProfile;

   CIDDtmfParmsProfile = (VRG_CLASS_DTMF *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && CIDDtmfParmsProfile)
   {
    const PTE_DTMFDDGT_MAP *mapPtr = pteDTMFDDGTMap;   /* pointer to current tag prov map */
      while (mapPtr->valueStr != NULL)
      {
         if (strcasecmp(mapPtr->valueStr, datap) == 0)
         {  /* match found */
            break;
         }  /* if */
         /* advance to next event */
         mapPtr++;
      }  /* while */

      /* was match found? */
      if (mapPtr->valueStr != NULL)
      {  /* match found */
         CIDDtmfParmsProfile->startCode = (char) (mapPtr->DTMFDDGT);
         provLogInfo("%s: provItem %d, value %d\n", __FUNCTION__, parserCtx.provItemId, *((int *)parserCtx.provItemValuePtr) );
      }

      else
      {
         /* ignore the value if the value string does not match to the right value */
         CIDDtmfParmsProfile->startCode = 0;
      }
   }
}

void  endCodeProc(char *tagName, const void *datap)
{
   VRG_CLASS_DTMF *CIDDtmfParmsProfile;

   CIDDtmfParmsProfile = (VRG_CLASS_DTMF *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && CIDDtmfParmsProfile)
   {
      const PTE_DTMFDDGT_MAP *mapPtr = pteDTMFDDGTMap;   /* pointer to current tag prov map */
      while (mapPtr->valueStr != NULL)
      {
         if (strcasecmp(mapPtr->valueStr, datap) == 0)
         {  /* match found */
            break;
         }  /* if */
         /* advance to next event */
         mapPtr++;
      }  /* while */

      /* was match found? */
      if (mapPtr->valueStr != NULL)
      {  /* match found */
         CIDDtmfParmsProfile->endCode = (char) (mapPtr->DTMFDDGT);
         provLogInfo("%s: provItem %d, value %d\n", __FUNCTION__, parserCtx.provItemId, *((int *)parserCtx.provItemValuePtr) );
      }

      else
      {
         /* ignore the value if the value string does not match to the right value */
         CIDDtmfParmsProfile->endCode = 0;
      }
   }
}

void  privateCodeProc(char *tagName, const void *datap)
{
   VRG_CLASS_DTMF *CIDDtmfParmsProfile;

   CIDDtmfParmsProfile = (VRG_CLASS_DTMF *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && CIDDtmfParmsProfile
        && (privateCodeInstance < VRG_CLASS_MAX_PRIVATECODE_COMPONENTS))
   {
       const PTE_DTMFDDGT_MAP *mapPtr = pteDTMFDDGTMap;   /* pointer to current tag prov map */
      while (mapPtr->valueStr != NULL)
      {
         if (strcasecmp(mapPtr->valueStr, datap) == 0)
         {  /* match found */
            break;
         }  /* if */
         /* advance to next event */
         mapPtr++;
      }  /* while */

      /* was match found? */
      if (mapPtr->valueStr != NULL)
      {  /* match found */
         CIDDtmfParmsProfile->privateCode[privateCodeInstance] = (char) (mapPtr->DTMFDDGT);
         provLogInfo("%s: CIDDtmfParms.privateCode[%d] = %c\n", __FUNCTION__, privateCodeInstance, (char) (mapPtr->DTMFDDGT) );
      }

      else
      {
         /* ignore the value if the value string does not match to the right value */
         CIDDtmfParmsProfile->privateCode[privateCodeInstance] = 0;
      }
   }
}

void  unavailCodeProc(char *tagName, const void *datap)
{
   VRG_CLASS_DTMF *CIDDtmfParmsProfile;

   CIDDtmfParmsProfile = (VRG_CLASS_DTMF *)(parserCtx.provItemValuePtr);

   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && CIDDtmfParmsProfile
        && (unavailCodeInstance < VRG_CLASS_MAX_UNAVAILCODE_COMPONENTS))
   {
      const PTE_DTMFDDGT_MAP *mapPtr = pteDTMFDDGTMap;   /* pointer to current tag prov map */
      while (mapPtr->valueStr != NULL)
      {
         if (strcasecmp(mapPtr->valueStr, datap) == 0)
         {  /* match found */
            break;
         }  /* if */
         /* advance to next event */
         mapPtr++;
      }  /* while */

      /* was match found? */
      if (mapPtr->valueStr != NULL)
      {  /* match found */
         CIDDtmfParmsProfile->unavailCode[unavailCodeInstance] = (char) (mapPtr->DTMFDDGT);
         provLogInfo("%s: CIDDtmfParms.unavailCode[%d] = %c\n", __FUNCTION__, unavailCodeInstance, (char) (mapPtr->DTMFDDGT) );
      }

      else
      {
         /* ignore the value if the value string does not match to the right value */
         CIDDtmfParmsProfile->unavailCode[unavailCodeInstance] = 0;
      }
   }
}

void  errorCodeProc(char *tagName, const void *datap)
{
   VRG_CLASS_DTMF *CIDDtmfParmsProfile;

   CIDDtmfParmsProfile = (VRG_CLASS_DTMF *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && CIDDtmfParmsProfile
        && (errorCodeInstance < VRG_CLASS_MAX_ERRORCODE_COMPONENTS))
   {
      const PTE_DTMFDDGT_MAP *mapPtr = pteDTMFDDGTMap;   /* pointer to current tag prov map */
      while (mapPtr->valueStr != NULL)
      {
         if (strcasecmp(mapPtr->valueStr, datap) == 0)
         {  /* match found */
            break;
         }  /* if */
         /* advance to next event */
         mapPtr++;
      }  /* while */

      /* was match found? */
      if (mapPtr->valueStr != NULL)
      {  /* match found */
         CIDDtmfParmsProfile->errorCode[errorCodeInstance] = (char) (mapPtr->DTMFDDGT);
      }

      else
      {
         /* ignore the value if the value string does not match to the right value */
         CIDDtmfParmsProfile->errorCode[errorCodeInstance] = 0;
      }
   }
}

void  redirectingCodeProc(char *tagName, const void *datap)
{
   VRG_CLASS_DTMF *CIDDtmfParmsProfile;

   CIDDtmfParmsProfile = (VRG_CLASS_DTMF *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && CIDDtmfParmsProfile)
   {
    const PTE_DTMFDDGT_MAP *mapPtr = pteDTMFDDGTMap;   /* pointer to current tag prov map */
      while (mapPtr->valueStr != NULL)
      {
         if (strcasecmp(mapPtr->valueStr, datap) == 0)
         {  /* match found */
            break;
         }  /* if */
         /* advance to next event */
         mapPtr++;
      }  /* while */

      /* was match found? */
      if (mapPtr->valueStr != NULL)
      {  /* match found */
         CIDDtmfParmsProfile->redirectingCode = (char) (mapPtr->DTMFDDGT);
         provLogInfo("%s: provItem %d, value %d\n", __FUNCTION__, parserCtx.provItemId, *((int *)parserCtx.provItemValuePtr) );
      }

      else
      {
         /* ignore the value if the value string does not match to the right value */
         CIDDtmfParmsProfile->redirectingCode = 0;
      }
   }
}

void  informationCodeProc(char *tagName, const void *datap)
{
   VRG_CLASS_DTMF *CIDDtmfParmsProfile;

   CIDDtmfParmsProfile = (VRG_CLASS_DTMF *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && CIDDtmfParmsProfile)
   {
    const PTE_DTMFDDGT_MAP *mapPtr = pteDTMFDDGTMap;   /* pointer to current tag prov map */
      while (mapPtr->valueStr != NULL)
      {
         if (strcasecmp(mapPtr->valueStr, datap) == 0)
         {  /* match found */
            break;
         }  /* if */
         /* advance to next event */
         mapPtr++;
      }  /* while */

      /* was match found? */
      if (mapPtr->valueStr != NULL)
      {  /* match found */
         CIDDtmfParmsProfile->informationCode = (char) (mapPtr->DTMFDDGT);
         provLogInfo("%s: provItem %d, value %d\n", __FUNCTION__, parserCtx.provItemId, *((int *)parserCtx.provItemValuePtr) );
      }

      else
      {
         /* ignore the value if the value string does not match to the right value */
         CIDDtmfParmsProfile->informationCode = 0;
      }
   }
}

void  DTMFpauseTimeoutProc(char *tagName, const void *datap)
{
   int value;
   VRG_CLASS_DTMF *CIDDtmfParmsProfile;

   CIDDtmfParmsProfile = (VRG_CLASS_DTMF *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && CIDDtmfParmsProfile)
   {
      value = atoi(datap);
      CIDDtmfParmsProfile->DTMFpauseTimeout = value;
      provLogInfo("%s: DTMFpauseTimeout = %d\n", __FUNCTION__, value );
   }
}

void  DTMFsessionTimeoutProc(char *tagName, const void *datap)
{
   int value;
   VRG_CLASS_DTMF *CIDDtmfParmsProfile;

   CIDDtmfParmsProfile = (VRG_CLASS_DTMF *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && CIDDtmfParmsProfile)
   {
      value = atoi(datap);
      CIDDtmfParmsProfile->DTMFsessionTimeout = value;
      provLogInfo("%s: DTMFsessionTimeout = %d\n", __FUNCTION__, value );
   }
}

void  ringAfterClidTimeoutProc(char *tagName, const void *datap)
{
   int value;
   VRG_CLASS_DTMF *CIDDtmfParmsProfile;

   CIDDtmfParmsProfile = (VRG_CLASS_DTMF *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && CIDDtmfParmsProfile)
   {
      value = atoi(datap);
      CIDDtmfParmsProfile->ringAfterClidTimeout = value;
      provLogInfo("%s: ringAfterClidTimeout = %d\n", __FUNCTION__, value );
   }
}

void  toneNameProc(char *tagName, const void *datap)
{
   provLogDebug("%s:\n", __FUNCTION__);

   /* only handle the call from data callback */
   if (!tagName && datap)
   {
      /* convert the data to int value */
      parserCtx.provItemId = mapNameToProvItem(datap);
      if (parserCtx.provItemId == EPPROV_LastItem)
      {
         /* ignore the value if the provItem is not found */
         parserCtx.provItemValuePtr = NULL;
      }
      else
      {
         parserCtx.provItemValuePtr = (HDSP_TONE_PROV_PATTERN *)(&curTone);
         parserCtx.provItemSize = sizeof(HDSP_TONE_PROV_PATTERN);
         provLogInfo("%s: provItem %d\n", __FUNCTION__, parserCtx.provItemId );
      }
   }
}

void  noSteadyToneProc(char *tagName, const void *datap)
{
   int value;
   HDSP_TONE_PROV_PATTERN *toneProfile;

   toneProfile = (HDSP_TONE_PROV_PATTERN *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && toneProfile)
   {
      /* convert the data to int value */
      if (strcasecmp(datap, "false")== 0)
      {
         value = FALSE;
      }
      else
      {
         value = TRUE;
      }
      toneProfile->noSteadyTone = value;
      provLogInfo("%s: noSteadyTone = %d\n", __FUNCTION__, value );
   }
}

void  tonesProc(char *tagName, const void *datap)
{
   int value;
   HDSP_TONE_PROV_PATTERN *toneProfile;

   toneProfile = (HDSP_TONE_PROV_PATTERN *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && toneProfile)
   {
      value = atoi(datap);
      if( value > MAX_TONE_COMPONENTS )
      {
          toneProfile->tones = MAX_TONE_COMPONENTS;
          provLogErr("%s: Invalid tones = %d, set to %d\n", __FUNCTION__, value, toneProfile->tones );
      }
      else
      {
          toneProfile->tones = value;
          provLogInfo("%s: tones = %d\n", __FUNCTION__, value );
      }

   }
}

void  profileRepetProc(char *tagName, const void *datap)
{
   int value;
   HDSP_TONE_PROV_PATTERN *toneProfile;

   toneProfile = (HDSP_TONE_PROV_PATTERN *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && toneProfile)
   {
      value = atoi(datap);
      toneProfile->repetitions = value;
      provLogInfo("%s: repetitions = %d\n", __FUNCTION__, value );
   }
}

void  frequenciesProc(char *tagName, const void *datap)
{
   int value;
   HDSP_TONE_PROV_PATTERN *toneProfile;

   toneProfile = (HDSP_TONE_PROV_PATTERN *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && toneProfile && (toneInstance < MAX_TONE_COMPONENTS))
   {
      value = atoi(datap);
      toneProfile->tone[toneInstance].frequencies = value;
      provLogInfo("%s: tone[%d].frequencies = %d\n", __FUNCTION__, toneInstance, value );
   }
}

void  modulatePercentProc(char *tagName, const void *datap)
{
   int value;
   HDSP_TONE_PROV_PATTERN *toneProfile;

   toneProfile = (HDSP_TONE_PROV_PATTERN *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && toneProfile && (toneInstance < MAX_TONE_COMPONENTS))
   {
      value = atoi(datap);
      toneProfile->tone[toneInstance].modulatePercent = value;
      provLogInfo("%s: tone[%d].modulatePercent = %d\n", __FUNCTION__, toneInstance, value );
   }
}

void  modulateToneProc(char *tagName, const void *datap)
{
   int value;
   HDSP_TONE_PROV_PATTERN *toneProfile;

   toneProfile = (HDSP_TONE_PROV_PATTERN *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && toneProfile && (toneInstance < MAX_TONE_COMPONENTS))
   {
      /* convert the data to int value */
      if (strcasecmp(datap, "false")== 0)
      {
         value = FALSE;
      }
      else
      {
         value = TRUE;
      }
      toneProfile->tone[toneInstance].modulateTone = value;
      provLogInfo("%s: tone[%d].modulateTone = %d\n", __FUNCTION__, toneInstance, value );
   }
}

void  silenceDurationProc(char *tagName, const void *datap)
{
   int value;
   HDSP_TONE_PROV_PATTERN *toneProfile;

   toneProfile = (HDSP_TONE_PROV_PATTERN *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && toneProfile && (toneInstance < MAX_TONE_COMPONENTS))
   {
      value = atoi(datap);
      toneProfile->tone[toneInstance].silenceDuration = value;
      provLogInfo("%s: tone[%d].silenceDuration = %d\n", __FUNCTION__, toneInstance, value );
   }
}

void  soundDurationProc(char *tagName, const void *datap)
{
   int value;
   HDSP_TONE_PROV_PATTERN *toneProfile;

   toneProfile = (HDSP_TONE_PROV_PATTERN *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && toneProfile && (toneInstance < MAX_TONE_COMPONENTS))
   {
      value = atoi(datap);
      toneProfile->tone[toneInstance].soundDuration = value;
      provLogInfo("%s: tone[%d].soundDuration = %d\n", __FUNCTION__, toneInstance, value );
   }
}

void  toneRepetProc(char *tagName, const void *datap)
{
   int value;
   HDSP_TONE_PROV_PATTERN *toneProfile;

   toneProfile = (HDSP_TONE_PROV_PATTERN *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && toneProfile && (toneInstance < MAX_TONE_COMPONENTS))
   {
      value = atoi(datap);
      toneProfile->tone[toneInstance].repetitions = value;
      provLogInfo("%s: tone[%d].repetitions = %d\n", __FUNCTION__, toneInstance, value );
   }
}

void  levelProc(char *tagName, const void *datap)
{
   int value;
   HDSP_TONE_PROV_PATTERN *toneProfile;

   toneProfile = (HDSP_TONE_PROV_PATTERN *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && toneProfile
        && (toneInstance < MAX_TONE_COMPONENTS)
        && (freqInstance < MAX_FREQUENCY_COMPONENTS))
   {
      value = atoi(datap);
      toneProfile->tone[toneInstance].frequency[freqInstance].level = value;
      provLogInfo("%s: tone[%d].frequency[%d].level = %d\n", __FUNCTION__, toneInstance, freqInstance, value );
   }
}

void  hertzProc(char *tagName, const void *datap)
{
   int value;
   HDSP_TONE_PROV_PATTERN *toneProfile;

   toneProfile = (HDSP_TONE_PROV_PATTERN *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && toneProfile
        && (toneInstance < MAX_TONE_COMPONENTS)
        && (freqInstance < MAX_FREQUENCY_COMPONENTS))
   {
      value = atoi(datap);
      toneProfile->tone[toneInstance].frequency[freqInstance].hertz = value;
      provLogInfo("%s: tone[%d].frequency[%d].hertz = %d\n", __FUNCTION__, toneInstance, freqInstance, value );
   }
}

void  ringNameProc(char *tagName, const void *datap)
{
   provLogDebug("%s:\n", __FUNCTION__);

   /* handle the data call back only */
   if (!tagName && datap)
   {
      parserCtx.provItemId = mapNameToProvItem(datap);
      if (parserCtx.provItemId == EPPROV_LastItem)
      {
         /* ignore the value if the provItem is not found */
         parserCtx.provItemValuePtr = NULL;
      }
      else
      {
         parserCtx.provItemValuePtr = (VRG_RING_PROFILE *)(&curRing);
         parserCtx.provItemSize = sizeof(VRG_RING_PROFILE);
         provLogInfo("%s: provItem %d\n", __FUNCTION__, parserCtx.provItemId );
      }
   }
}

void  patternTypeProc(char *tagName, const void *datap)
{
   VRG_RING_TYPE type;
   VRG_RING_PROFILE *ringProfile;

   ringProfile = (VRG_RING_PROFILE *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && ringProfile )
   {
      /* convert the data to int value */
      if (strcasecmp(datap, "false")== 0)
      {
         type = VRG_RING_SHORT;
      }
      else
      {
         type = VRG_RING_LONG;
      }
      ringProfile->type = type;
      provLogInfo("%s: ring.type = %d\n", __FUNCTION__, type );
   }
}

void  patternProc(char *tagName, const void *datap)
{
   UINT32 value;
   VRG_RING_TYPE type;
   VRG_RING_PROFILE *ringProfile;

   ringProfile = (VRG_RING_PROFILE *)(parserCtx.provItemValuePtr);
   provLogDebug("%s:\n", __FUNCTION__);

   if (!tagName && datap && ringProfile)
   {
      type = ringProfile->type;

      char hexcheck[3];
      hexcheck[0] = *((char *)datap + 0);
      hexcheck[1] = tolower(*((char *)datap + 1));
      hexcheck[2] = '\0';
      if(strcasecmp("0x",hexcheck)== 0)
      {
         value = strtoll(datap, (char **)NULL, 16);
      }
      else
      {
         provLogErr("%s: Wrong data format!  Expecting 0x00112233 e.g.\n", __FUNCTION__ );
         parserCtx.ret = TP_ERROR;
         parserCtx.provItemValuePtr = NULL;
         return;
      }

      if ((type == VRG_RING_LONG) && (ringPatternInstance < 10 )) /* 10 patterns for long pattern */
      {
         switch (ringPatternInstance)
         {
            case 0:
               ringProfile->pattern.longRingPattern.pattern1 = value;
               break;
            case 1:
               ringProfile->pattern.longRingPattern.pattern2 = value;
               break;
            case 2:
               ringProfile->pattern.longRingPattern.pattern3 = value;
               break;
            case 3:
               ringProfile->pattern.longRingPattern.pattern4 = value;
               break;
            case 4:
               ringProfile->pattern.longRingPattern.pattern5 = value;
               break;
            case 5:
               ringProfile->pattern.longRingPattern.pattern6 = value;
               break;
            case 6:
               ringProfile->pattern.longRingPattern.pattern7 = value;
               break;
            case 7:
               ringProfile->pattern.longRingPattern.pattern8 = value;
               break;
            case 8:
               ringProfile->pattern.longRingPattern.pattern9 = value;
               break;
            case 9:
               ringProfile->pattern.longRingPattern.pattern10 = value;
               break;
            default:
               break;
         }
         provLogInfo("%s: ring.pattern.longRingPattern.pattern%d, value %d\n", __FUNCTION__, ringPatternInstance, value );
      }
      else if ((type == VRG_RING_SHORT) && (ringPatternInstance < 2 )) /* 2 patterns for short pattern */
      {
         switch (ringPatternInstance)
         {
            case 0:
               ringProfile->pattern.shortRingPattern.pattern1 = value;
               break;
            case 1:
               ringProfile->pattern.shortRingPattern.pattern2 = value;
               break;
            default:
               break;
         }
         provLogInfo("%s: ring.pattern.shortRingPattern.pattern%d, value %d\n", __FUNCTION__, ringPatternInstance, value );
      }
      else
      {
         parserCtx.ret = TP_ERROR;
      }
   }
}

void  cidModeProc(char *tagName, const void *datap)
{
   provLogDebug("%s:\n", __FUNCTION__);

   if (tagName && !datap)  /* called by the tagBeginCallback  */
   {
      parserCtx.provItemId = mapNameToProvItem(tagName);
      parserCtx.provItemValuePtr = (int *)(&curIntValue);
      parserCtx.provItemSize = sizeof(curIntValue);
      if (parserCtx.provItemId == EPPROV_LastItem)
      {
         /* ignore the value if the provItem is not found */
         parserCtx.provItemValuePtr = NULL;
      }
   }
   else if (!tagName && datap && (parserCtx.provItemValuePtr)) /* called by dataCallback */
   {
      /* convert the data to int value */
      const CLASSSTM_MAP *mapPtr = clidModeMap;   /* pointer to current tag prov map */

      /* try to find the tagName in tag map. */
      while (mapPtr->valueStr != NULL)
      {
         if (strcasecmp(mapPtr->valueStr, datap) == 0)
         {  /* match found */
            break;
         }  /* if */
         /* advance to next event */
         mapPtr++;
      }  /* while */

      /* was match found? */
      if (mapPtr->valueStr != NULL)
      {  /* match found */
         curIntValue = (int) (mapPtr->stmType);
         provLogInfo("%s: provItem %d, value %d\n", __FUNCTION__, parserCtx.provItemId, *((int *)parserCtx.provItemValuePtr) );
      }
      else
      {
         /* ignore the value if the value string does not match to the right value */
         parserCtx.provItemValuePtr = NULL;
         parserCtx.ret = TP_ERROR;
      }
   }
   else
   {
      provLogErr("%s: Caller is unknown\n", __FUNCTION__ );
      parserCtx.ret = TP_ERROR;
   }
}

void  cidSigProtProc(char *tagName, const void *datap)
{
   provLogDebug("%s:\n", __FUNCTION__);

   if (tagName && !datap)  /* called by the tagBeginCallback   */
   {
      parserCtx.provItemId = mapNameToProvItem(tagName);
      parserCtx.provItemValuePtr = (int *)(&curIntValue);
      parserCtx.provItemSize = sizeof(curIntValue);
      if (parserCtx.provItemId == EPPROV_LastItem)
      {
         /* ignore the value if the provItem is not found */
         parserCtx.provItemValuePtr = NULL;
      }
   }
   else if (!tagName && datap && (parserCtx.provItemValuePtr)) /* called by dataCallback  */
   {
      /* convert the data to int value */
      const CLASSSIG_MAP *mapPtr = clidSigTypeMap;   /* pointer to current tag prov map */

      /* try to find the tagName in tag map. */
      while (mapPtr->valueStr != NULL)
      {
         if (strcasecmp(mapPtr->valueStr, datap) == 0)
         {  /* match found */
            break;
         }  /* if */
         /* advance to next event */
         mapPtr++;
      }  /* while */

      /* was match found? */
      if (mapPtr->valueStr != NULL)
      {  /* match found */
         curIntValue = (int) (mapPtr->sigType);
         provLogInfo("%s: provItem %d, value %d\n", __FUNCTION__, parserCtx.provItemId, *((int *)parserCtx.provItemValuePtr) );
      }
      else
      {
         /* ignore the value if the value string does not match to the right value */
         parserCtx.provItemValuePtr = NULL;
         parserCtx.ret = TP_ERROR;
      }
   }
   else
   {
      provLogErr("%s: Caller is unknown\n", __FUNCTION__ );
      parserCtx.ret = TP_ERROR;
   }
}

void  vmwiModeProc(char *tagName, const void *datap)
{
   provLogDebug("%s:\n", __FUNCTION__);

   if (tagName && !datap)  /* called by the tagBeginCallback  */
   {
      parserCtx.provItemId = mapNameToProvItem(tagName);
      parserCtx.provItemValuePtr = (int *)(&curIntValue);
      parserCtx.provItemSize = sizeof(curIntValue);
      if (parserCtx.provItemId == EPPROV_LastItem)
      {
         /* ignore the value if the provItem is not found */
         parserCtx.provItemValuePtr = NULL;
      }
   }
   else if (!tagName && datap && (parserCtx.provItemValuePtr)) /* called by dataCallback */
   {
      /* convert the data to int value */
      const CLASSSTM_MAP *mapPtr = vmwiModeMap;   /* pointer to current tag prov map */

      /* try to find the tagName in tag map. */
      while (mapPtr->valueStr != NULL)
      {
         if (strcasecmp(mapPtr->valueStr, datap) == 0)
         {  /* match found */
            break;
         }  /* if */
         /* advance to next event */
         mapPtr++;
      }  /* while */

      /* was match found? */
      if (mapPtr->valueStr != NULL)
      {  /* match found */
         curIntValue = (int) (mapPtr->stmType);
         provLogInfo("%s: provItem %d, value %d\n", __FUNCTION__, parserCtx.provItemId, *((int *)parserCtx.provItemValuePtr) );
      }
      else
      {
         /* ignore the value if the value string does not match to the right value */
         parserCtx.provItemValuePtr = NULL;
         parserCtx.ret = TP_ERROR;
      }
   }
   else
   {
      provLogErr("%s: Caller is unknown\n", __FUNCTION__ );
      parserCtx.ret = TP_ERROR;
   }
}

void  vmwiSigProtProc(char *tagName, const void *datap)
{
   provLogDebug("%s:\n", __FUNCTION__);

   if (tagName && !datap)  /* called by the tagBeginCallback  */
   {
      parserCtx.provItemId = mapNameToProvItem(tagName);
      parserCtx.provItemValuePtr = (int *)(&curIntValue);
      parserCtx.provItemSize = sizeof(curIntValue);
      if (parserCtx.provItemId == EPPROV_LastItem)
      {
         /* ignore the value if the provItem is not found */
         parserCtx.provItemValuePtr = NULL;
      }
   }
   else if (!tagName && datap && (parserCtx.provItemValuePtr)) /* called by dataCallback */
   {
      /* convert the data to int value */
      const CLASSSIG_MAP *mapPtr = vmwiSigTypeMap;   /* pointer to current tag prov map */

      /* try to find the tagName in tag map. */
      while (mapPtr->valueStr != NULL)
      {
         if (strcasecmp(mapPtr->valueStr, datap) == 0)
         {  /* match found */
            break;
         }  /* if */
         /* advance to next event */
         mapPtr++;
      }  /* while */

      /* was match found? */
      if (mapPtr->valueStr != NULL)
      {  /* match found */
         curIntValue = (int) (mapPtr->sigType);
         provLogInfo("%s: provItem %d, value %d\n", __FUNCTION__, parserCtx.provItemId, *((int *)parserCtx.provItemValuePtr) );
      }
      else
      {
         /* ignore the value if the value string does not match to the right value */
         parserCtx.provItemValuePtr = NULL;
         parserCtx.ret = TP_ERROR;
      }
   }
   else
   {
      provLogErr("%s: Caller is unknown\n", __FUNCTION__ );
      parserCtx.ret = TP_ERROR;
   }
}

void  vmwiMsgFormatProc(char *tagName, const void *datap)
{
   provLogDebug("%s:\n", __FUNCTION__);

   if (tagName && !datap)  /* called by the tagBeginCallback  */
   {
      parserCtx.provItemId = mapNameToProvItem(tagName);
      parserCtx.provItemValuePtr = (int *)(&curIntValue);
      parserCtx.provItemSize = sizeof(curIntValue);
      if (parserCtx.provItemId == EPPROV_LastItem)
      {
         /* ignore the value if the provItem is not found */
         parserCtx.provItemValuePtr = NULL;
      }
   }
   else if (!tagName && datap && (parserCtx.provItemValuePtr)) /* called by dataCallback  */
   {
      /* convert the data to int value */
      const VMWIDMF_MAP *mapPtr = vmwiDMFMap;   /* pointer to current tag prov map */

      /* try to find the tagName in tag map. */
      while (mapPtr->valueStr != NULL)
      {
         if (strcasecmp(mapPtr->valueStr, datap) == 0)
         {  /* match found */
            break;
         }  /* if */
         /* advance to next event */
         mapPtr++;
      }  /* while */

      /* was match found? */
      if (mapPtr->valueStr != NULL)
      {  /* match found */
         curIntValue = (int) (mapPtr->type);
         provLogInfo("%s: provItem %d, value %d\n", __FUNCTION__, parserCtx.provItemId, *((int *)parserCtx.provItemValuePtr) );
      }
      else
      {
         /* ignore the value if the value string does not match to the right value */
         parserCtx.provItemValuePtr = NULL;
         parserCtx.ret = TP_ERROR;
      }
   }
   else
   {
      provLogErr("%s: Caller is unknown\n", __FUNCTION__ );
      parserCtx.ret = TP_ERROR;
   }
}

void  ringWaveformProc(char *tagName, const void *datap)
{
   provLogDebug("%s:\n", __FUNCTION__);

   if (tagName && !datap)  /* called by the tagBeginCallback  */
   {
      parserCtx.provItemId = mapNameToProvItem(tagName);
      parserCtx.provItemValuePtr = (int *)(&curIntValue);
      parserCtx.provItemSize = sizeof(curIntValue);
      if (parserCtx.provItemId == EPPROV_LastItem)
      {
         /* ignore the value if the provItem is not found */
         parserCtx.provItemValuePtr = NULL;
      }
   }
   else if (!tagName && datap && (parserCtx.provItemValuePtr)) /* called by dataCallback  */
   {
      /* convert the data to int value */
      const RINGWAVE_MAP *mapPtr = ringWaveMap;   /* pointer to current tag prov map */

      /* try to find the tagName in tag map. */
      while (mapPtr->valueStr != NULL)
      {
         if (strcasecmp(mapPtr->valueStr, datap) == 0)
         {  /* match found */
            break;
         }  /* if */
         /* advance to next event */
         mapPtr++;
      }  /* while */

      /* was match found? */
      if (mapPtr->valueStr != NULL)
      {  /* match found */
         curIntValue = (int) (mapPtr->wave);
         provLogInfo("%s: provItem %d, value %d\n", __FUNCTION__, parserCtx.provItemId, *((int *)parserCtx.provItemValuePtr) );
      }
      else
      {
         /* ignore the value if the value string does not match to the right value */
         parserCtx.provItemValuePtr = NULL;
         parserCtx.ret = TP_ERROR;
      }
   }
   else
   {
      provLogErr("%s: Caller is unknown\n", __FUNCTION__ );
      parserCtx.ret = TP_ERROR;
   }
}

void  pteAdmProc(char *tagName, const void *datap)
{
   provLogDebug("%s:\n", __FUNCTION__);

   if (tagName && !datap)  /* called by the tagBeginCallback   */
   {
      parserCtx.provItemId = mapNameToProvItem(tagName);
      parserCtx.provItemValuePtr = (int *)(&curIntValue);
      parserCtx.provItemSize = sizeof(curIntValue);
      if (parserCtx.provItemId == EPPROV_LastItem)
      {
         /* ignore the value if the provItem is not found */
         parserCtx.provItemValuePtr = NULL;
      }
   }
   else if (!tagName && datap && (parserCtx.provItemValuePtr)) /* called by dataCallback  */
   {
      /* convert the data to int value */
      const PTEADM_MAP *mapPtr = pteAdmMap;   /* pointer to current tag prov map */

      /* try to find the tagName in tag map. */
      while (mapPtr->valueStr != NULL)
      {
         if (strcasecmp(mapPtr->valueStr, datap) == 0)
         {  /* match found */
            break;
         }  /* if */
         /* advance to next event */
         mapPtr++;
      }  /* while */

      /* was match found? */
      if (mapPtr->valueStr != NULL)
      {  /* match found */
         curIntValue = (int) (mapPtr->admType);
         provLogInfo("%s: provItem %d, value %d\n", __FUNCTION__, parserCtx.provItemId, *((int *)parserCtx.provItemValuePtr) );
      }
      else
      {
         /* ignore the value if the value string does not match to the right value */
         parserCtx.provItemValuePtr = NULL;
         parserCtx.ret = TP_ERROR;
      }
   }
   else
   {
      provLogErr("%s: Caller is unknown\n", __FUNCTION__ );
      parserCtx.ret = TP_ERROR;
   }
}


