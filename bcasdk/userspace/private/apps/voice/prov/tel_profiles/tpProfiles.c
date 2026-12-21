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
*    Filename: tpProfiles.c
*
****************************************************************************
*    Description:
*
*     This file contains functions process telephony configuration parameters.
*
****************************************************************************/

/* ---- Include Files ---------------------------------------- */
#include <tpProfiles.h>
#include <tpNanoxml.h>
#include "tpPrivate.h"
#include <stdlib.h>
#include <string.h>
#include <voiceLog.h>
#include <stdio.h>
#include <ctype.h>
#include <assert.h>

#include <endpoint_api.h>
#include <hdspTone.h>
#include <vrgRing.h>

/* ---- Private Function Prototypes -------------------------- */

/* ---- Private Constants -------------------------- */
#define BUFLEN_1024 1024

extern const TAG_MAP rootTagMap[];
extern const COUNTRY_MAP countryMap[];

#define PROFILE_FILE_DIR "/etc/telephonyProfiles.d/"
#define PROFILE_FILE_SUFFIX "_profile.xml"

/* ---- Private Types -------------------------- */

/* ---- Private Variables ------------------------------------ */
extern PARSER_CONTEXT parserCtx;

extern HDSP_TONE_PROV_PATTERN curTone;
extern VRG_RING_PROFILE curRing;
extern int curIntValue;
extern VRG_CLASS_FSK curCIDFskParms;
extern VRG_CLASS_DTMF curCIDDtmfParms;

extern int toneInstance;
extern int freqInstance;
extern int ringPatternInstance;
extern int privateCodeInstance;
extern int unavailCodeInstance;
extern int errorCodeInstance;


/* ---- Private Function Prototypes -------------------------- */
static TP_RET tp_ParseConfigBuf(const char *buf, unsigned len);
static void resetValues(void);

/* config write related functions */
static void tp_tagBeginCallbackFunc(nxml_t handle, const char *tagName, unsigned int len);
static void tp_attrBeginCallbackFunc(nxml_t handle, const char *attrName, unsigned int len);
static void tp_attrValueCallbackFunc(nxml_t handle, const char *attrValue, unsigned int len, int more);
static void tp_dataCallbackFunc(nxml_t handle, const char *data, unsigned int len, int more);
static void tp_tagEndCallbackFunc(nxml_t handle, const char *tagName, unsigned int len);

/******************************************************************************
* FUNCTION:   tpGetProfiles
*
* PURPOSE:   processes a CMS message
*
* PARAMETERS: *msgHdr - Pointer to message header
*
* RETURNS:    None
*
* NOTE:
*****************************************************************************/
void tpUpdateLocaleProfile(VRG_COUNTRY country)
{
   int endpt;
   int endptNum;

   char *buf = NULL;
   int len;
   TP_RET ret;
   char *fileDir = PROFILE_FILE_DIR;
   char *fileSuffix = PROFILE_FILE_SUFFIX;

   char filename[BUFLEN_1024];

   const COUNTRY_MAP *countryMapPtr = countryMap;   /* pointer to current tag prov map */

   memset(filename, 0, BUFLEN_1024);

   /*
    * get the country string
    */

   /* try to find the tagName in tag map. */
   while (countryMapPtr->country != VRG_COUNTRY_MAX)
   {
      if (countryMapPtr->country == country)
      {  /* match found */
         break;
      }  /* if */
      /* advance to next event */
      countryMapPtr++;
   }  /* while */

   /* was match found? */
   if (countryMapPtr->country == VRG_COUNTRY_MAX)
   {  /* match is not found */
      provLogErr("%s: Country (%d) is not supported!!!  Program exit\n", __FUNCTION__, country);
      assert(0);
   }
   else
   {
      snprintf(filename, sizeof(filename), "%s%s%s", fileDir, countryMapPtr->countryName, fileSuffix);
      provLogDebug("%s: Opening file %s ...\n", __FUNCTION__, filename );
   }

   len = tpFile_getSize(filename);

   if (len <= 0)
   {
      provLogErr("%s: %s is an empty file or not found!!!\n", __FUNCTION__, filename);
      return;
   }
   else
   {
      provLogInfo("%s: the size of file %s is %d\n", __FUNCTION__, filename, len );
   }

   /* malloc a buffer for holding the config. (add 1 for ending NULL character) */
   if ((buf = malloc(len+1)) == NULL)
   {
      provLogErr("%s: malloc of %d bytes failed\n", __FUNCTION__, len);
      return;
   }
   memset(buf, 0, len+1);

   /*
    * read locale file to memory, and parse it.
    */
   if (((ret = tpFile_copyToBuffer(filename, (unsigned char *)buf, &len)) == TP_SUCCESS) &&
       (len > 0))
   {
      provLogInfo("Got config file from %s (len=%d), validating....\n", filename, len);
      /* parse the file */
      if ((ret = tp_ParseConfigBuf(buf, len+1)) != TP_SUCCESS)
      {
         provLogErr("%s: config file from %s is invalid\n", __FUNCTION__, filename);
      }
      else
      {
         endptNum = vrgEndptGetNumEndpoints();
         for ( endpt = 0; endpt < endptNum ; endpt++ )
        {
           vrgEndptProvSet( endpt, EPPROV_LastLocale, &country, sizeof(VRG_COUNTRY) );
        }
        provLogInfo("%s: config file from %s is OK for country %d\n", __FUNCTION__, filename, country);
      }
   }
   else
   {
      provLogErr("%s: Failed to read file %s: len %d, ret %d\n", __FUNCTION__, filename, len, ret);
   }

   free(buf);
}

static TP_RET tp_ParseConfigBuf(const char *buf, unsigned int len)
{
   nxml_t nxmlHandle;
   nxml_settings nxmlSettings;
   char *endp = NULL;
   int rc;

   if (buf == NULL || len <= 1)
   {
      provLogErr("%s: empty buff\n", __FUNCTION__);
      return (TP_ERROR);
   }

   /* initialize our callback context*/
   resetValues();

   /* set callback function handlers */
   nxmlSettings.tag_begin = tp_tagBeginCallbackFunc;
   nxmlSettings.attribute_begin = tp_attrBeginCallbackFunc;
   nxmlSettings.attribute_value = tp_attrValueCallbackFunc;
   nxmlSettings.data = tp_dataCallbackFunc;
   nxmlSettings.tag_end = tp_tagEndCallbackFunc;

   if ((rc = xmlOpen(&nxmlHandle, &nxmlSettings)) == 0)
   {
      provLogErr("xmlOpen failed\n");
      return (TP_ERROR);
   }

   /* push our data into the nanoxml parser, it will then call our callback funcs. */
   rc = xmlWrite(nxmlHandle, (char *)buf, len, &endp);

   /* check for error conditions. */
   /* TBD */

   xmlClose(nxmlHandle);

   return (parserCtx.ret);
}


void tp_tagBeginCallbackFunc(nxml_t handle __attribute__((unused)),
                              const char *tagName,
                              unsigned int len)
{
   const TAG_MAP *curTagMapPtr;   /* pointer to current tag map */

   char buf[NXML_MAX_NAME_SIZE+1];

   snprintf(buf, sizeof(buf), "%.*s", (int)len, tagName);
   snprintf(parserCtx.curTagName, sizeof(parserCtx.curTagName), "%.*s", (int)len, tagName);
   provLogDebug("%s: tagName %s, len %d\n", __FUNCTION__, buf, len);
   /* get the tag map from the parser context */
   curTagMapPtr = parserCtx.tagMap[parserCtx.tagLevel];

   /* try to find the tagName in tag map. */
   while (curTagMapPtr->tagName != NULL)
   {
      if (strcasecmp(curTagMapPtr->tagName, buf) == 0)
      {  /* match found */
         break;
      }  /* if */
      /* advance to next event */
      curTagMapPtr++;
   }  /* while */

   /* was match found? */
   if (curTagMapPtr->tagName != NULL)
   {  /* match found */

      /* perform actions, get local event, and advance state */
      if (curTagMapPtr->processFunc)
      {
         (curTagMapPtr->processFunc)(buf, NULL);
      }

      parserCtx.tagLevel++;
      parserCtx.procFunc = curTagMapPtr->processFunc;
      parserCtx.tagMap[parserCtx.tagLevel] = curTagMapPtr->tagMap;
      parserCtx.ignoreTag = 0;
   }  /* if */
   else
   {  /* no match was found */
      provLogDebug("%s: tagName %s is ignored!\n", __FUNCTION__, buf);
      parserCtx.ignoreTag = 1;  /* tag is ignored */
   }  /* else */
}

static void tp_attrBeginCallbackFunc(nxml_t handle __attribute__((unused)),
                                      const char *attrName,
                                      unsigned int len)
{
   char buf[NXML_MAX_NAME_SIZE+1];
   snprintf(buf, sizeof(buf), "%.*s", (int)len, attrName);
   provLogDebug("%s: attrName %s, len %d\n", __FUNCTION__, buf, len);

   if ( strcasecmp(buf, "instance") == 0 )
   {
      /* the attribute is "instance". */
      parserCtx.instAttrValid = 1;
   }
}

static void tp_attrValueCallbackFunc(nxml_t handle __attribute__((unused)),
                                      const char *attrValue,
                                      unsigned int len,
                                      int more)
{
   char buf[NXML_MAX_NAME_SIZE+1];
   provLogDebug("%s:\n", __FUNCTION__);
   if (parserCtx.instAttrValid && attrValue)
   {
      snprintf(buf, sizeof(buf), "%.*s", (int)len, attrValue);
      if ( strcasecmp(parserCtx.curTagName, "tone") == 0 )
      {
         toneInstance = atoi(buf);
      }
      else if ( strcasecmp(parserCtx.curTagName, "frequency") == 0 )
      {
         freqInstance = atoi(buf);
      }
      else if ( strcasecmp(parserCtx.curTagName, "pattern") == 0 )
      {
         ringPatternInstance = atoi(buf);
      }
      else if ( strcasecmp(parserCtx.curTagName, "privateCode") == 0 )
      {
         privateCodeInstance = atoi(buf);
      }
      else if ( strcasecmp(parserCtx.curTagName, "unavailCode") == 0 )
      {
         unavailCodeInstance = atoi(buf);
      }
      else if ( strcasecmp(parserCtx.curTagName, "errorCode") == 0 )
      {
         errorCodeInstance = atoi(buf);
      }

      /* reset the attribute valid bit */
      parserCtx.instAttrValid = 0;
   }
}


static void tp_dataCallbackFunc(nxml_t handle __attribute__((unused)),
                                 const char *data,
                                 unsigned len,
                                 int more)
{
   char buf[NXML_MAX_NAME_SIZE+1];
   snprintf(buf, sizeof(buf), "%.*s", (int)len, data);
   provLogDebug("%s: data %s, len %d\n", __FUNCTION__, buf, len);

   if (!parserCtx.ignoreTag)
   {  /* match found */
      /* perform actions, get local event, and advance state */
      if (parserCtx.procFunc)
      {
         (parserCtx.procFunc)(NULL, buf);
      }
   }  /* if */
   else
   {  /* no match was found */
      provLogNotice("%s: data process function is empty!\n", __FUNCTION__);
   }  /* else */
}


void tp_tagEndCallbackFunc(nxml_t handle __attribute__((unused)),
                            const char *tagName,
                            unsigned len)
{
   int endpt;
   int endptNum;
   char buf[NXML_MAX_NAME_SIZE+1];
   snprintf(buf, sizeof(buf), "%.*s", (int)len, tagName);
   provLogDebug("%s: tagName %s end, len %d\n", __FUNCTION__, buf, len);

   if (!parserCtx.ignoreTag)
   {
      parserCtx.tagMap[parserCtx.tagLevel] = NULL;
      parserCtx.tagLevel--;
      memset(parserCtx.curTagName, 0, NXML_MAX_NAME_SIZE + 1);

      /* set the provision data to the endpoint driver */
      if ( parserCtx.tagLevel == 0 && parserCtx.provItemValuePtr )
      {
         if (parserCtx.ret == TP_SUCCESS)
         {
            /* We got all the parameters, and is ready to set the provisdata to endpoint driver */
            endptNum = vrgEndptGetNumEndpoints();
            for ( endpt = 0; endpt < endptNum ; endpt++ )
            {
               vrgEndptProvSet( endpt, parserCtx.provItemId, parserCtx.provItemValuePtr, parserCtx.provItemSize );
            }

            if ( parserCtx.provItemSize > sizeof(int) )
            {
               provLogInfo("set endpoint provItem %s (%d), value = 0x%08X 0x%08X 0x%08X\n", buf, parserCtx.provItemId,
                    *((int *)(parserCtx.provItemValuePtr)),
                    *((int *)(parserCtx.provItemValuePtr) + 1),
                    *((int *)(parserCtx.provItemValuePtr) + 2));
            }
            else
            {
               provLogInfo("set endpoint provItem %s (%d), value = %d\n", buf, parserCtx.provItemId,
                    *((int *)(parserCtx.provItemValuePtr)) );
            }
         }
         else
         {
            provLogErr("ERROR: There is an error when parsing tagName %s: \n", tagName);
         }
         resetValues();
      }
   }
   else
   {
      parserCtx.ignoreTag = 0;
   }
}

void resetValues(void)
{
   memset((void *)(&curTone), 0, sizeof(HDSP_TONE_PROV_PATTERN));
   memset((void *)(&curRing), 0, sizeof(VRG_RING_PROFILE));
   memset((void *)(&curCIDFskParms), 0, sizeof(VRG_CLASS_FSK));
   memset((void *)(&curCIDDtmfParms), 0, sizeof(VRG_CLASS_DTMF));
   curIntValue = 0;

   toneInstance = 0;
   freqInstance = 0;
   ringPatternInstance = 0;
   privateCodeInstance = 0;
   unavailCodeInstance = 0;
   errorCodeInstance = 0;

   parserCtx.tagLevel = 0;
   memset(&(parserCtx.tagMap), 0, sizeof(parserCtx.tagMap));
   parserCtx.tagMap[parserCtx.tagLevel] = rootTagMap;
   parserCtx.procFunc = NULL;
   parserCtx.countryFound = 0;
   parserCtx.ret = TP_SUCCESS;
   parserCtx.provItemId = EPPROV_LastItem;
   parserCtx.provItemValuePtr = NULL;
   parserCtx.provItemSize = 0;
   memset(parserCtx.curTagName, 0, NXML_MAX_NAME_SIZE);
   parserCtx.instAttrValid = 0;
}
