/****************************************************************************
*
* <:copyright-BRCM:2013:proprietary:sip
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
*    Filename: voiceUtil.c
*
****************************************************************************
*    Description:
*
*     This file contains voice mains  utility functions
*
****************************************************************************/


/* ---- Include Files ---------------------------------------- */
#include <cms.h>
#include <cms_log.h>
#include <cms_mem.h>
#include <cms_util.h>
#include <cms_core.h>

#include <env.h>
#include <bosCritSect.h>
#include <dal_voice.h>
#include <rtp.h>

#include <voice.h>
#include <voiceUtil.h>
#include <voiceLog.h>
#include <voiceSysAccess.h>
#include <cmgrCfgCustom.h> /* For CMGRCFG_USER_MAX */

// For res_query and related items
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/nameser.h>
#include <resolv.h>

/* ---- Private Constants & Types ------------------ */
#define DAL_MAX_INT     12 /* Maximum length of an integer if represented as a string */
#define DAL_MAX_PHYREF  33 /* Maximum length of the phyreference list */

#define VOICEUTIL_CUSTPROF_PATH_FORMAT "/etc/voice/custom_profile/%s.prof"
#define VOICEUTIL_MAX_FILEPATH_LEN 256
#define VOICEUTIL_MAX_LINE_LEN 512
#define VOICEUTIL_MAX_STR 255
#define VOICEUTIL_MAX_NETWORKS 4

/* Local debug logs disabled by default
 *  - Produces too much logging but needed when debugging failures
 *  - this is needed in some cases because the function is
 *    called before the log levels are setup properly.
 *  - Replace with the following to enable the logs.
 *    #define VOICEUTIL_LOCAL_DEBUG 1
 */
#define VOICEUTIL_LOCAL_DEBUG 0

/* Common Codec Identifiers */
#define CODEC_PCMU_STR        "G.711MuLaw"
#define CODEC_PCMA_STR        "G.711ALaw"
#define CODEC_G729_STR        "G.729a"
#define CODEC_G7231_63_STR    "G.723.1"
#define CODEC_G726_STR        "G.726"
#define CODEC_G726_16_STR     "X_BROADCOM_COM_G.726_16"
#define CODEC_G726_24_STR     "X_BROADCOM_COM_G.726_24"
#define CODEC_G726_32_STR     "X_BROADCOM_COM_G.726_32"
#define CODEC_G726_40_STR     "X_BROADCOM_COM_G.726_40"
#define CODEC_G728_STR        "G.728"
#define CODEC_BV32_STR        "X_BROADCOM_COM_BV32"
#define CODEC_LINPCM128_STR   "X_BROADCOM_COM_LPCMNB"
#define CODEC_LINPCM256_STR   "X_BROADCOM_COM_PCMWIDEBAND"
#define CODEC_G722_MODE_1_STR "G.722"
#define CODEC_ILBC_STR        "iLBC"
#define CODEC_GSMAMR_STR      "AMR"
#define CODEC_AMRWB_STR       "AMRWB"
#define CODEC_GSMAMR_12K_STR  "X_BROADCOM_COM_GSM_AMR_12K"
#define CODEC_GSMAMR_10K_STR  "X_BROADCOM_COM_GSM_AMR_10K"
#define CODEC_GSMAMR_795_STR  "X_BROADCOM_COM_GSM_AMR_795"
#define CODEC_GSMAMR_740_STR  "X_BROADCOM_COM_GSM_AMR_740"
#define CODEC_GSMAMR_670_STR  "X_BROADCOM_COM_GSM_AMR_670"
#define CODEC_GSMAMR_590_STR  "X_BROADCOM_COM_GSM_AMR_590"
#define CODEC_GSMAMR_515_STR  "X_BROADCOM_COM_GSM_AMR_515"
#define CODEC_GSMAMR_475_STR  "X_BROADCOM_COM_GSM_AMR_475"
#define CODEC_GSMAMR_OA_12K_STR  "X_BROADCOM_COM_GSM_AMR_OA_12K"
#define CODEC_GSMAMR_OA_10K_STR  "X_BROADCOM_COM_GSM_AMR_OA_10K"
#define CODEC_GSMAMR_OA_795_STR  "X_BROADCOM_COM_GSM_AMR_OA_795"
#define CODEC_GSMAMR_OA_740_STR  "X_BROADCOM_COM_GSM_AMR_OA_740"
#define CODEC_GSMAMR_OA_670_STR  "X_BROADCOM_COM_GSM_AMR_OA_670"
#define CODEC_GSMAMR_OA_590_STR  "X_BROADCOM_COM_GSM_AMR_OA_590"
#define CODEC_GSMAMR_OA_515_STR  "X_BROADCOM_COM_GSM_AMR_OA_515"
#define CODEC_GSMAMR_OA_475_STR  "X_BROADCOM_COM_GSM_AMR_OA_475"
#define CODEC_GSMEFR_STR      "GSM-EFR"
#define CODEC_AMRWB_66_STR    "X_BROADCOM_COM_AMR_WB_66"
#define CODEC_AMRWB_885_STR   "X_BROADCOM_COM_AMR_WB_885"
#define CODEC_AMRWB_1265_STR  "X_BROADCOM_COM_AMR_WB_1265"
#define CODEC_AMRWB_1425_STR  "X_BROADCOM_COM_AMR_WB_1425"
#define CODEC_AMRWB_1585_STR  "X_BROADCOM_COM_AMR_WB_1585"
#define CODEC_AMRWB_1825_STR  "X_BROADCOM_COM_AMR_WB_1825"
#define CODEC_AMRWB_1985_STR  "X_BROADCOM_COM_AMR_WB_1985"
#define CODEC_AMRWB_2305_STR  "X_BROADCOM_COM_AMR_WB_2305"
#define CODEC_AMRWB_2385_STR  "X_BROADCOM_COM_AMR_WB_2385"
#define CODEC_AMRWB_OA_66_STR    "X_BROADCOM_COM_AMR_WB_OA_66"
#define CODEC_AMRWB_OA_885_STR   "X_BROADCOM_COM_AMR_WB_OA_885"
#define CODEC_AMRWB_OA_1265_STR  "X_BROADCOM_COM_AMR_WB_OA_1265"
#define CODEC_AMRWB_OA_1425_STR  "X_BROADCOM_COM_AMR_WB_OA_1425"
#define CODEC_AMRWB_OA_1585_STR  "X_BROADCOM_COM_AMR_WB_OA_1585"
#define CODEC_AMRWB_OA_1825_STR  "X_BROADCOM_COM_AMR_WB_OA_1825"
#define CODEC_AMRWB_OA_1985_STR  "X_BROADCOM_COM_AMR_WB_OA_1985"
#define CODEC_AMRWB_OA_2305_STR  "X_BROADCOM_COM_AMR_WB_OA_2305"
#define CODEC_AMRWB_OA_2385_STR  "X_BROADCOM_COM_AMR_WB_OA_2385"
#define CODEC_OPUS_NB_5_STR      "X_BROADCOM_COM_OPUS_NB_5"
#define CODEC_OPUS_NB_10_STR     "X_BROADCOM_COM_OPUS_NB_10"
#define CODEC_OPUS_NB_20_STR     "X_BROADCOM_COM_OPUS_NB_20"
#define CODEC_OPUS_NB_40_STR     "X_BROADCOM_COM_OPUS_NB_40"
#define CODEC_OPUS_NB_60_STR     "X_BROADCOM_COM_OPUS_NB_60"
#define CODEC_OPUS_WB_5_STR      "X_BROADCOM_COM_OPUS_WB_5"
#define CODEC_OPUS_WB_10_STR     "X_BROADCOM_COM_OPUS_WB_10"
#define CODEC_OPUS_WB_20_STR     "X_BROADCOM_COM_OPUS_WB_20"
#define CODEC_OPUS_WB_40_STR     "X_BROADCOM_COM_OPUS_WB_40"
#define CODEC_OPUS_WB_60_STR     "X_BROADCOM_COM_OPUS_WB_60"
#define CODEC_ISAC_30_STR        "X_BROADCOM_COM_ISAC_30"
#define CODEC_ISAC_60_STR        "X_BROADCOM_COM_ISAC_60"
#define CODEC_T38_STR         "X_BROADCOM_COM_T38"
#define CODEC_NTE_STR         "X_BROADCOM_COM_NTE"
#define CODEC_RED_STR         "X_BROADCOM_COM_RED"
#define CODEC_UNKNOWN_STR     "unknown"

#define ARRAY_SIZE(x)      (sizeof(x)/sizeof(*(x)))
#define VOIP_MAX_CODECS    ARRAY_SIZE(voipCodecTable)

typedef struct
{
   unsigned int   entryId;
   unsigned int   bitRate;
   char           pTime[64];
   unsigned int   silSup;
   unsigned int   priority;
   char           name[64];
} VOIP_CODEC_INIT;

/* ---- Private Variables -------------------------- */

static VOIP_CODEC_INIT voipCodecTable[] =
{  /* EntryId           BitRate  Ptime           Vad   Priority    Name */
#if XCFG_G711_SUPPORT
   { CODEC_PCMU,          64000, "10,20,30",     1,        1,      CODEC_PCMU_STR},
   { CODEC_PCMA,          64000, "10,20,30",     1,        2,      CODEC_PCMA_STR},
#endif
#if XCFG_G729_SUPPORT
   { CODEC_G729,          64000, "10,20,30",     1,        3,      CODEC_G729_STR},
#endif
#if XCFG_G7231_SUPPORT
   { CODEC_G7231_63,      64000, "10,20,30",     1,        4,      CODEC_G7231_63_STR},
#endif
#if XCFG_G726_SUPPORT
   { CODEC_G726_32,       64000, "10,20,30",     1,        7,      CODEC_G726_STR},
   { CODEC_G726_16,       64000, "10,20,30",     1,        5,      CODEC_G726_16_STR},
   { CODEC_G726_24,       64000, "10,20,30",     1,        6,      CODEC_G726_24_STR},
   { CODEC_G726_32,       64000, "10,20,30",     1,        7,      CODEC_G726_32_STR},
   { CODEC_G726_40,       64000, "10,20,30",     1,        8,      CODEC_G726_40_STR},
#endif
#if XCFG_G728_SUPPORT
   { CODEC_G728,          64000, "10,20,30",     1,        9,      CODEC_G728_STR},
#endif
#if XCFG_BV32_SUPPORT
   { CODEC_BV32,          64000, "10,20,30",     1,        11,     CODEC_BV32_STR},
#endif
#if XCFG_LPCMNB_SUPPORT
      { CODEC_LINPCM128,   64000,   "10,20,30",     1,       12,     CODEC_LINPCM128_STR},
#endif
#if XCFG_LPCMWB_SUPPORT
   { CODEC_LINPCM256,     64000, "10,20,30",     1,        12,     CODEC_LINPCM256_STR},
#endif
#if XCFG_G722_SUPPORT
   { CODEC_G722_MODE_1,   64000, "10,20,30",     1,        13,     CODEC_G722_MODE_1_STR},
#endif
#if XCFG_ILBC_SUPPORT
   { CODEC_ILBC_30,       64000, "10,20,30",     1,        14,     CODEC_ILBC_STR},
#endif
#if XCFG_GSMAMR_SUPPORT
#ifdef DMP_VOICE_SERVICE_2
   /* This is only defined in the TR104v2 spec */
   { CODEC_GSMAMR_12K,    64000, "10,20,30",     1,       100,     CODEC_GSMAMR_STR},
#endif /* DMP_VOICE_SERVICE_2 */
   { CODEC_GSMAMR_12K,    64000, "10,20,30",     1,       100,     CODEC_GSMAMR_12K_STR},
   { CODEC_GSMAMR_10K,    64000, "10,20,30",     1,       100,     CODEC_GSMAMR_10K_STR},
   { CODEC_GSMAMR_795,    64000, "10,20,30",     1,       100,     CODEC_GSMAMR_795_STR},
   { CODEC_GSMAMR_740,    64000, "10,20,30",     1,       100,     CODEC_GSMAMR_740_STR},
   { CODEC_GSMAMR_670,    64000, "10,20,30",     1,       100,     CODEC_GSMAMR_670_STR},
   { CODEC_GSMAMR_590,    64000, "10,20,30",     1,       100,     CODEC_GSMAMR_590_STR},
   { CODEC_GSMAMR_515,    64000, "10,20,30",     1,       100,     CODEC_GSMAMR_515_STR},
   { CODEC_GSMAMR_475,    64000, "10,20,30",     1,       100,     CODEC_GSMAMR_475_STR},
   { CODEC_GSMAMR_OA_12K, 64000, "10,20,30",     1,       100,     CODEC_GSMAMR_OA_12K_STR},
   { CODEC_GSMAMR_OA_10K, 64000, "10,20,30",     1,       100,     CODEC_GSMAMR_OA_10K_STR},
   { CODEC_GSMAMR_OA_795, 64000, "10,20,30",     1,       100,     CODEC_GSMAMR_OA_795_STR},
   { CODEC_GSMAMR_OA_740, 64000, "10,20,30",     1,       100,     CODEC_GSMAMR_OA_740_STR},
   { CODEC_GSMAMR_OA_670, 64000, "10,20,30",     1,       100,     CODEC_GSMAMR_OA_670_STR},
   { CODEC_GSMAMR_OA_590, 64000, "10,20,30",     1,       100,     CODEC_GSMAMR_OA_590_STR},
   { CODEC_GSMAMR_OA_515, 64000, "10,20,30",     1,       100,     CODEC_GSMAMR_OA_515_STR},
   { CODEC_GSMAMR_OA_475, 64000, "10,20,30",     1,       100,     CODEC_GSMAMR_OA_475_STR},
#endif
#if XCFG_GSMEFR_SUPPORT
   { CODEC_GSMEFR,        64000, "10,20,30",     1,       100,     CODEC_GSMEFR_STR},
#endif
#if XCFG_AMRWB_SUPPORT
#ifdef DMP_VOICE_SERVICE_2
   /* 
    * This is only defined in the TR104v2 spec, and can be used where AMRWB is supported
    */
   { CODEC_AMRWB_2385,    64000, "10,20,30",     1,       100,     CODEC_AMRWB_STR},
#endif /* DMP_VOICE_SERVICE_2 */
   { CODEC_AMRWB_66,      64000, "10,20,30",     1,       100,     CODEC_AMRWB_66_STR},
   { CODEC_AMRWB_885,     64000, "10,20,30",     1,       100,     CODEC_AMRWB_885_STR},
   { CODEC_AMRWB_1265,    64000, "10,20,30",     1,       100,     CODEC_AMRWB_1265_STR},
   { CODEC_AMRWB_1425,    64000, "10,20,30",     1,       100,     CODEC_AMRWB_1425_STR},
   { CODEC_AMRWB_1585,    64000, "10,20,30",     1,       100,     CODEC_AMRWB_1585_STR},
   { CODEC_AMRWB_1825,    64000, "10,20,30",     1,       100,     CODEC_AMRWB_1825_STR},
   { CODEC_AMRWB_1985,    64000, "10,20,30",     1,       100,     CODEC_AMRWB_1985_STR},
   { CODEC_AMRWB_2305,    64000, "10,20,30",     1,       100,     CODEC_AMRWB_2305_STR},
   { CODEC_AMRWB_2385,    64000, "10,20,30",     1,       100,     CODEC_AMRWB_2385_STR},
   { CODEC_AMRWB_OA_66,   64000, "10,20,30",     1,       100,     CODEC_AMRWB_OA_66_STR},
   { CODEC_AMRWB_OA_885,  64000, "10,20,30",     1,       100,     CODEC_AMRWB_OA_885_STR},
   { CODEC_AMRWB_OA_1265, 64000, "10,20,30",     1,       100,     CODEC_AMRWB_OA_1265_STR},
   { CODEC_AMRWB_OA_1425, 64000, "10,20,30",     1,       100,     CODEC_AMRWB_OA_1425_STR},
   { CODEC_AMRWB_OA_1585, 64000, "10,20,30",     1,       100,     CODEC_AMRWB_OA_1585_STR},
   { CODEC_AMRWB_OA_1825, 64000, "10,20,30",     1,       100,     CODEC_AMRWB_OA_1825_STR},
   { CODEC_AMRWB_OA_1985, 64000, "10,20,30",     1,       100,     CODEC_AMRWB_OA_1985_STR},
   { CODEC_AMRWB_OA_2305, 64000, "10,20,30",     1,       100,     CODEC_AMRWB_OA_2305_STR},
   { CODEC_AMRWB_OA_2385, 64000, "10,20,30",     1,       100,     CODEC_AMRWB_OA_2385_STR},
#endif
#if XCFG_OPUS_SUPPORT
   { CODEC_OPUS_NB_5,     64000, "10,20,30",     1,       100,     CODEC_OPUS_NB_5_STR},
   { CODEC_OPUS_NB_10,    64000, "10,20,30",     1,       100,     CODEC_OPUS_NB_10_STR},
   { CODEC_OPUS_NB_20,    64000, "10,20,30",     1,       100,     CODEC_OPUS_NB_20_STR},
   { CODEC_OPUS_NB_40,    64000, "10,20,30",     1,       100,     CODEC_OPUS_NB_40_STR},
   { CODEC_OPUS_NB_60,    64000, "10,20,30",     1,       100,     CODEC_OPUS_NB_60_STR},
   { CODEC_OPUS_WB_5,     64000, "10,20,30",     1,       100,     CODEC_OPUS_WB_5_STR},
   { CODEC_OPUS_WB_10,    64000, "10,20,30",     1,       100,     CODEC_OPUS_WB_10_STR},
   { CODEC_OPUS_WB_20,    64000, "10,20,30",     1,       100,     CODEC_OPUS_WB_20_STR},
   { CODEC_OPUS_WB_40,    64000, "10,20,30",     1,       100,     CODEC_OPUS_WB_40_STR},
   { CODEC_OPUS_WB_60,    64000, "10,20,30",     1,       100,     CODEC_OPUS_WB_60_STR},
#endif
#if XCFG_ISAC_SUPPORT
   { CODEC_ISAC_30,       64000, "10,20,30",     1,       100,     CODEC_ISAC_30_STR},
   { CODEC_ISAC_60,       64000, "10,20,30",     1,       100,     CODEC_ISAC_60_STR},
#endif
#if XCFG_FAX_SUPPORT
   { CODEC_T38,           64000, "10,20,30",     1,       500,     CODEC_T38_STR},
#endif
   { CODEC_NTE,           64000, "10,20,30",     1,       600,     CODEC_NTE_STR}
};

#ifdef DMP_VOICE_SERVICE_2
static char codecList[VOICEUTIL_MAX_NETWORKS][VOICEUTIL_MAX_STR] = {{ 0 }};
#endif /* DMP_VOICE_SERVICE_2 */

/* ---- Private Functions ---------------------------------- */

/*****************************************************************************
* FUNCTION:   setMdmNodeVal
*
* PURPOSE:    Sets the Node and Value pair to MDM.
*
* PARAMETERS: pNode - string of node path
*             pVal  - string of the value to apply
*
* RETURNS:    nothing
*
* NOTE:       None
*
******************************************************************************/
static void setMdmNodeVal(char *pNode, char *pVal)   
{
   MdmPathDescriptor pathDesc = { 0 };
   const int arraySize = 1;
   CmsRet ret = CMSRET_SUCCESS;

   if ( VOICEUTIL_LOCAL_DEBUG )
   {
      voiceLogStr( "pNode(%s), pVal(%s)",
                   pNode,
                   pVal );
   }

   // Convert new full paths to path descriptors
   voiceCmsAcquireLock();
   ret = cmsMdm_fullPathToPathDescriptor(pNode, &pathDesc);
   voiceCmsReleaseLock();
   if (ret != CMSRET_SUCCESS)
   {
      voiceLogErr("Invalid node (%s)", pNode);
      return;
   }

   /* fill CMS PHL structure and use CMS PHL API to send into MDM */
   PhlSetParamValue_t *setParamValueList = NULL;
   PhlGetParamValue_t *getParamValueList = NULL;
   SINT32 numGetParamValues = 0;

   /* we have to do a getParameterValues first to get the type of each param */
   voiceCmsAcquireLock();
   ret = cmsPhl_getParameterValues(&pathDesc, arraySize, TRUE,
                                   &getParamValueList,
                                   &numGetParamValues);
   voiceCmsReleaseLock();
   if (ret != CMSRET_SUCCESS)
   {
      voiceLogErr("Could not get param value, ret=%d", ret);
      return;
   }
   else if (numGetParamValues != arraySize)
   {
      voiceLogErr("mismatch between numGetParamValues (%d) and arraySize (%d)",
                  numGetParamValues, arraySize);
      cmsPhl_freeGetParamValueBuf(getParamValueList, numGetParamValues);
      return;
   }

   /* Allocate a list of setParamValue elements */
   setParamValueList = cmsMem_alloc(arraySize * sizeof(PhlSetParamValue_t), ALLOC_ZEROIZE);
   if (setParamValueList == NULL)
   {
      voiceLogErr("alloc of setParamValue list failed");
      cmsPhl_freeGetParamValueBuf(getParamValueList, numGetParamValues);
      return;
   }

   /* fill in each setParamValue element */
   SINT32 setIdx=0;
   while (setIdx < arraySize)
   {
      /* paramType doesn't need to be freed, pointing to a constant */
      setParamValueList[setIdx].pParamType = (char *)getParamValueList[setIdx].pParamType;
      setParamValueList[setIdx].pValue = pVal;
      setParamValueList[setIdx].pathDesc = pathDesc;
      setParamValueList[setIdx].status = CMSRET_SUCCESS;
      setIdx++;
   }

   /* Set the values */
   voiceCmsAcquireLock();
   ret = cmsPhl_setParameterValues(setParamValueList, arraySize);
   voiceCmsReleaseLock();
   if (ret != CMSRET_SUCCESS)
   {
      voiceLogErr("set failed, ret=%d", ret);
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(setParamValueList);
   cmsPhl_freeGetParamValueBuf(getParamValueList, numGetParamValues);
}

/*****************************************************************************
* FUNCTION:   applyValueToMdm
*
* PURPOSE:    Applies a value to the MDM.
*
* PARAMETERS: pNode - string of node path
*             pVal  - string of the value to apply
*
* RETURNS:    Nothing.
*
* NOTE:       Instance numbers are interpreted as indexes, not instance IDs.
*             '0' is used to indicate that ALL instances of the given path 
*             should be updated.
*             - Example:
*                                               Will apply to all clients
*                                                         V
*               Device.Services.VoiceService.1.SIP.Client.0.X_BROADCOM_COM_InitRegDelay
*                                            ^
*                              First instance of the voice service
**************************************************************e*********************/
static void applyValueToMdm(char *pNode, char *pVal)
{
   CmsRet ret = CMSRET_SUCCESS;
   char newpath[CMGRCFG_USER_MAX][VOICEUTIL_MAX_LINE_LEN] = { 0 }; // List of new paths
   char localNode[VOICEUTIL_MAX_LINE_LEN] = { 0 }; // Local copy of the original pNode
   char *pChar = localNode; // Pointer to the current character in the localNode string
   char *pDot = NULL; // Pointer to the next dot in the localNode string
   int newpathCnt = 1; // Number of active rows in the newpath list
   int len = 0;

   if ( VOICEUTIL_LOCAL_DEBUG )
   {
      voiceLogStr( "pNode(%s), pVal(%s)",
                   pNode,
                   pVal );
   }

   // Make a copy of the original pNode
   len = snprintf(localNode, sizeof(localNode), "%s", pNode);
   if (len < 0 || len >= sizeof(localNode))
   {
      voiceLogErr("snprintf failed, len(%d), localNode(%s)", len, localNode);
      return;
   }

   // Find indexes
   do
   {
      // Find the next dot
      pDot = strchr(pChar, '.');

      if ( NULL != pDot )
      {
         // Replace the dot with a null terminator
         pDot[0] = '\0';
      }

      /* Loop through all the rows in the newpath list
       * eg. newpath[0] = "testA.11."
       *     newpath[1] = "testA.12."
       *                            ^
       *                         pNewChar
       *
       *                  pChar
       *                     V
       *     pNode = testA.0.testB.1.testC
       *                          ^
       *                        pDot
       */
      int rowsAdded = 0; // Number of rows added to the newpath list during the current for loop
      for (int i = 0; i < newpathCnt; i++)
      {
         /* pNewChar is a pointer to the end of the current newpath string.  It
          * is used to append the next parameter to the current newpath string.
          */
         char *pNewChar = &newpath[i][0] + strlen(&newpath[i][0]);

         // Last parameter has been reached
         if ( NULL == pDot )
         {
            // Copy the last parameter
            snprintf(pNewChar, VOICEUTIL_MAX_LINE_LEN - strlen(&newpath[i][0]), "%s", pChar);
            continue;
         }

         // Handle index parameters
         if (isdigit(pChar[0]))
         {
            MdmPathDescriptor rootpath = { 0 };

            // Get index
            int idx = atoi(pChar);

            // Get the root path desc
            voiceCmsAcquireLock();
            ret = cmsMdm_fullPathToPathDescriptor(&newpath[i][0], &rootpath);
            voiceCmsReleaseLock();
            if (ret != CMSRET_SUCCESS)
            {
               voiceLogErr("cmsMdm_fullPathToPathDescriptor failed, ret(%d), newpath[%d](%s)", ret, i, &newpath[i][0]);
               return;
            }

            if ( VOICEUTIL_LOCAL_DEBUG )
            {
               voiceLogStr("idx(%d), newpath(%s), rootpath oid(%d), paramName(%s)",
                           idx,
                           &newpath[i][0],
                           rootpath.oid,
                           rootpath.paramName);
            }

            /* Convert indexes to instance IDs
             * 
             * This is done by iterating through the instance ID stack of the root path
             * and checking if the instance count matches the index.  If the index is 0,
             * all instances after the first one are added to the newpath list.
             */
            InstanceIdStack searchIidStack = EMPTY_INSTANCE_ID_STACK;
            int instCnt = 0; // instance count
            do
            {
               void *pDummy;

               voiceCmsAcquireLock();
               ret = cmsObj_getNextInSubTreeFlags(rootpath.oid, &rootpath.iidStack,
                                                  &searchIidStack, OGF_NO_VALUE_UPDATE,
                                                  &pDummy);
               voiceCmsReleaseLock();
               cmsObj_free(&pDummy);

               if (ret != CMSRET_SUCCESS)
               {
                  break;
               }

               // Increment instance count and get the instance ID
               instCnt++;
               int inst = PEEK_INSTANCE_ID(&searchIidStack);

               if ( VOICEUTIL_LOCAL_DEBUG )
               {
                  voiceLogStr( "instCnt(%d), inst(%d)", instCnt, inst );
               }

               /* If the instance count matches the index, append the instance ID 
                * to the new path and break out of the loop.
                * If the index is 0 and this is the first instance, append the instance ID
                * to the new path and continue the loop.
                */
               if (instCnt == idx || (instCnt == 1 && idx == 0))
               {
                  // Write instance ID to the new path
                  snprintf(pNewChar, VOICEUTIL_MAX_LINE_LEN - (pNewChar - &newpath[i][0]),
                           "%d.", inst);
                  if (instCnt == idx)
                  {
                     break;
                  }
               }
               /* If the index is 0 and this is not the first instance, add a new row to the
                * newpath list with the current newpath string with updated instance ID.
                */
               else if (instCnt > 1 && idx == 0)
               {
                  if (newpathCnt + rowsAdded >= VOICEUTIL_MAX_NETWORKS)
                  {
                     voiceLogErr("Too many new paths");
                     break;
                  }

                  /* Add a new row to the newpath list with the current newpath string
                   * with updated instance ID.
                   */
                  rowsAdded++;
                  int newrow = newpathCnt + rowsAdded - 1;

                  // Copy the current newpath string to the new row
                  len = snprintf(&newpath[newrow][0], VOICEUTIL_MAX_LINE_LEN,
                                 "%s", &newpath[i][0]);
                  if (len < 0 || len >= VOICEUTIL_MAX_LINE_LEN)
                  {
                     voiceLogErr("snprintf failed, len(%d), newpath[%d](%s)", 
                                 len, newrow, &newpath[newrow][0]);
                  }

                  // Remove the last dot
                  newpath[newrow][strlen(&newpath[newrow][0])-1] = '\0';
                  // Update instance ID for the new row
                  char *pRevDot = strrchr(&newpath[newrow][0], '.');
                  if ( NULL != pRevDot )
                  {
                     snprintf(pRevDot, VOICEUTIL_MAX_LINE_LEN - (pRevDot - &newpath[newrow][0]),
                     ".%d.", inst);
                  }

               }
            } while (ret == CMSRET_SUCCESS);
         }
         else 
         {
            // Copy the parameter up to pDot
            snprintf(pNewChar, VOICEUTIL_MAX_LINE_LEN - (pNewChar - &newpath[i][0]), "%s.", pChar);
         }

         if ( VOICEUTIL_LOCAL_DEBUG )
         {
            voiceLogStr( "newpath[%d](%s)", i, &newpath[i][0] );
         }
      }

      // Add the number of rows added to the newpath count
      newpathCnt += rowsAdded;

      // Move the pointer forward
      pChar = pDot + 1;
   } while (pDot);

   // Set the values for all the new paths
   for (int i = 0; i < newpathCnt; i++)
   {
      setMdmNodeVal(&newpath[i][0], pVal);
   }
}

#ifdef DMP_VOICE_SERVICE_2
/*****************************************************************************
* FUNCTION:   saveCodecListsForSipNetworks
*
* PURPOSE:    Saves codec list for restoring later on, 
*             when codec capabilities are verified. Applies only to TR-104v2
*
* PARAMETERS: None
*
* RETURNS:    None
*
* NOTE:       Assumes that voiceCmsAcquireLock() has been called by upper layers
*
******************************************************************************/
static void saveCodecListsForSipNetworks()
{
   CmsRet ret;
   DAL_VOICE_PARMS parms = {0};
   int vpInst = 0;

   dalVoice_mapSpNumToVpInst ( 0, &vpInst );

   if ( vpInst > 0 )
   {
      int numNetworks = 0;
      parms.op[0] = vpInst;

      ret = dalVoice_GetNumSipNetwork( &parms, &numNetworks );

      if ( CMSRET_SUCCESS == ret )
      {
         for ( int i = 0; i < numNetworks; i++ )
         {
            int netInst = -1;
            parms.op[1] = i;    
            ret = dalVoice_mapNetworkNumToInst( &parms, &netInst );
            if ( CMSRET_SUCCESS == ret )
            {
               char szNetCodecList[VOICEUTIL_MAX_STR] = {0};
               parms.op[1] = netInst;
               ret = dalVoice_GetSipNetworkCodecList( &parms, szNetCodecList, sizeof(szNetCodecList) );
               if ( CMSRET_SUCCESS == ret )
               {
                  snprintf(codecList[i], VOICEUTIL_MAX_STR, "%s", szNetCodecList);
               }
            }
         }
      }
   }
}

/*****************************************************************************
* FUNCTION:   setCodecListsForSipNetworks
*
* PURPOSE:    Sets previously saved codec lists for SIP network objects.
*             Applies only to TR-104v2
*
* PARAMETERS: None
*
* RETURNS:    None
*
* NOTE:       Assumes that voiceCmsAcquireLock() has been called by upper layers
*
******************************************************************************/
static void setCodecListsForSipNetworks()
{
   CmsRet ret;
   DAL_VOICE_PARMS parms = {0};
   int vpInst = 0;

   dalVoice_mapSpNumToVpInst ( 0, &vpInst );

   if ( vpInst > 0 )
   {
      int numNetworks = 0;
      parms.op[0] = vpInst;

      ret = dalVoice_GetNumSipNetwork( &parms, &numNetworks );
      if ( CMSRET_SUCCESS == ret )
      {
         for ( int i = 0; i < numNetworks; i++ )
         {
            int netInst = -1;
            parms.op[1] = i;    
            ret = dalVoice_mapNetworkNumToInst( &parms, &netInst );
            if ( CMSRET_SUCCESS == ret )
            {
               parms.op[1] = netInst;
               ret = dalVoice_SetSipNetworkCodecList( &parms, codecList[i] );
               if ( CMSRET_SUCCESS != ret )
               {
                  voiceLogErr("Could not restore the SIP network codec list");
               }
            }
         }
      }
   }
}
#endif /* DMP_VOICE_SERVICE_2 */

/*****************************************************************************
* FUNCTION:   checkCodecCapabilitiesForSwUpgrade
*
* PURPOSE:    Checks if the current MDM codec capabilities match the DSP
*
* PARAMETERS: None
*
* RETURNS:    BOS_TRUE if codec capabilities need adjustment
*             BOS_FALSE otherwise
*
* NOTE:       Assumes that voiceCmsAcquireLock() has been called by upper layers
*
******************************************************************************/
static BOS_BOOL checkCodecCapabilitiesForSwUpgrade()
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   unsigned int numCodecsInMdm = 0;
   VoiceCapCodecsObject *pCodec = NULL;

   /* Check if codecs have already been initialized, and if the codec capabilities need to change due to software upgrade */
   while ( cmsObj_getNext(MDMOID_VOICE_CAP_CODECS, &iidStack, (void **) &pCodec) == CMSRET_SUCCESS)
   {
      cmsObj_free( (void **) &pCodec );
      numCodecsInMdm++;
   }

   if (numCodecsInMdm != VOIP_MAX_CODECS)
   {
      /* 
       *  MDM codec capabilities do not match the actual voipCodecTable that is derived 
       *  from DSP capabilities. Remove all MDM codec capabilities and report to upper
       *  layers that the MDM codec capabilities should be rebuilt
       */
#ifdef DMP_VOICE_SERVICE_2
      /* Save the current codec list from all network objects present in the system */
      saveCodecListsForSipNetworks();
#endif

      /* Remove the current codec capabilities and profiles, and recreate them from the saved list after updating the codec capabilities */
      while ( cmsObj_getNextFlags(MDMOID_VOICE_CAP_CODECS, &iidStack, OGF_NO_VALUE_UPDATE, (void **) &pCodec) == CMSRET_SUCCESS)
      {
         cmsObj_free( (void **) &pCodec );
         cmsObj_deleteInstance(MDMOID_VOICE_CAP_CODECS, &iidStack);
         INIT_INSTANCE_ID_STACK(&iidStack);
      }

#ifdef DMP_VOICE_SERVICE_2
      /* For TR-104v2, remove all codec profile objects */
      CodecProfileObject *pCodecProfile = NULL;
      while ( cmsObj_getNextFlags(MDMOID_CODEC_PROFILE, &iidStack, OGF_NO_VALUE_UPDATE, (void **) &pCodecProfile) == CMSRET_SUCCESS)
      {
         cmsObj_free( (void **) &pCodecProfile );
         cmsObj_deleteInstance(MDMOID_CODEC_PROFILE, &iidStack);
         INIT_INSTANCE_ID_STACK(&iidStack);
      }
#else /* DMP_VOICE_SERVICE_2 */
      /* For TR-104v1, Remove codec lists for all lines */
      VoiceLineCodecListObject *pLineCodec = NULL;
      while ( cmsObj_getNextFlags(MDMOID_VOICE_LINE_CODEC_LIST, &iidStack, OGF_NO_VALUE_UPDATE, (void **) &pLineCodec) == CMSRET_SUCCESS)
      {
         cmsObj_free( (void **) &pLineCodec );
         cmsObj_deleteInstance(MDMOID_VOICE_LINE_CODEC_LIST, &iidStack);
         INIT_INSTANCE_ID_STACK(&iidStack);
      }
#endif /* DMP_VOICE_SERVICE_2 */
      return BOS_TRUE;
   }
   else
   {
      return BOS_FALSE;
   }
}

/*****************************************************************************
* FUNCTION:   checkForSwUpgrade
*
* PURPOSE:    Checks if MDM needs to be adjusted due to sw upgrade
*
* PARAMETERS: None 
*
* RETURNS:    BOS_TRUE if adjustment is needed
*             BOS_FALSE otherwise
*
* NOTE:       Assumes that voiceCmsAcquireLock() has been called by upper layers
*
******************************************************************************/
static BOS_BOOL checkForSwUpgrade()
{
   /* 
    * At this point, the only criteria for upgrade check is codec capabilities.
    *  Other criteria may follow in the future
    */
   return checkCodecCapabilitiesForSwUpgrade();
}

/*****************************************************************************
* FUNCTION:   isQuotedString
*
* PURPOSE:    Helper function to check if input string is already quoted
*             (i.e. first and last character of string has '"')
*
* PARAMETERS: input - string to check for quotes
*             maxlen - length of buffer pointed to by input
*
* RETURNS:    BOS_TRUE if input string is "quoted".
*             BOS_FALSE otherwise
*
* NOTE:       Returns BOS_FALSE if there is no terminating NULL character in
*             maxlen buffer size.
*
******************************************************************************/
static BOS_BOOL isQuotedString( char *input, unsigned int maxlen )
{
   BOS_UINT32 uLength;
   if ( !input )
   {
      return BOS_FALSE;
   }

   uLength = strnlen( input, maxlen );
   if ( uLength == maxlen )
   {
      /* No NULL terminating character */
      return BOS_FALSE;
   }
   else if ( uLength < 2 )
   {
      /* Must be at least two characters long */
      return BOS_FALSE;
   }

   /* Check for a first and last character quotes */
   if ( ( input[0] == '"' ) && ( input[uLength-1] == '"' ) )
   {
      return BOS_TRUE;
   }
   else
   {
      return BOS_FALSE;
   }
}

/* ---- Public Functions ---------------------------------- */

CmsRet voiceUtilFinishAdjustForVoiceHardware()
{
   CmsRet ret, status = CMSRET_UNKNOWN_ERROR;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   VoiceCapCodecsObject *pCodec = NULL;

   voiceCmsAcquireLock();

#ifdef DMP_VOICE_SERVICE_2
   /* TR104v2 */

   /* Deletes the codec capability instances from MDM if the MDM config does not match the actual system's capabilities */
   BOS_BOOL mdmAdjustmentNeeded = checkForSwUpgrade();

   /* Check if codecs have already been initialized */
   if ( (ret = cmsObj_getNext(MDMOID_VOICE_CAP_CODECS, &iidStack, (void **) &pCodec)) == CMSRET_SUCCESS)
   {
      cmsObj_free( (void **) &pCodec );
      status = CMSRET_SUCCESS;
      goto EXIT;
   }

   /* VoiceService.{i}.Capabilities.Codecs.{i}. */
   voiceLogDebug("Creating VoiceService.1.Capabilities.Codecs.{i} sub-tree");
   for (int i = 0; i < VOIP_MAX_CODECS; i++)
   {
      INIT_INSTANCE_ID_STACK(&iidStack);
      PUSH_INSTANCE_ID(&iidStack, 1); // VoiceService instance

      if ((ret = cmsObj_addInstance(MDMOID_VOICE_CAP_CODECS, &iidStack)) != CMSRET_SUCCESS)
      {
         voiceLogErr("Failed to add MDMOID_VOICE_CAP_CODECS, %d, 0x%x\n", i, ret);
         goto EXIT;
      }

      ret = cmsObj_get(MDMOID_VOICE_CAP_CODECS, &iidStack, OGF_NO_VALUE_UPDATE, (void **)&pCodec);
      if (ret == CMSRET_SUCCESS)
      {
         UINT32 iid = PEEK_INSTANCE_ID( &iidStack ); /* get current instance */

         if (iid > 0)
         {
            CMSMEM_REPLACE_STRING(pCodec->codec, voipCodecTable[i].name);
            CMSMEM_REPLACE_STRING(pCodec->packetizationPeriod, voipCodecTable[i].pTime);
            pCodec->bitRate = voipCodecTable[i].bitRate;
            pCodec->silenceSuppression = voipCodecTable[i].silSup ? TRUE : FALSE;

            if( cmsObj_set((void *)pCodec, &iidStack) != CMSRET_SUCCESS)
            {
               voiceLogErr("Failed set codec object");
            }
         }
         else
         {
            voiceLogErr("iid = 0, invalid IID from MDMOID_VOICE_CAP_CODECS");
         }
         cmsObj_free((void **)&pCodec);
      }
      else
      {
         voiceLogErr("Failed to get VoiceCapCodecsObject, %d, 0x%x", i, ret);
         goto EXIT;
      }
   }

   if (mdmAdjustmentNeeded == BOS_TRUE)
   {
      /* 
       * Use previously saved codec lists to recreate the codec profile objects using new codec capabilities, 
       *  and set each network object with corresponding saved codec list 
       */ 
      setCodecListsForSipNetworks();
   }

#else  /* DMP_VOICE_SERVICE_2 */
   /* TR104v1 */
   /* In TR104v1, there are many parameters that are read-only and so do not
    * get backed up when the data is saved.  This means we have to rewrite
    * these settings each time we start. */

   /* Deletes the codec capability instances from MDM if the MDM config does not match the actual system's capabilities */
   checkForSwUpgrade();

   /* Check if this is the first time */
   int firstTime = 1, redoCounter = 10;
   {
      /* Check if codecs have already been initialized */
      while (redoCounter)
      {
         if ( (ret = cmsObj_getNext(MDMOID_VOICE_CAP_CODECS, &iidStack, (void **) &pCodec)) == CMSRET_SUCCESS)
         {
            // Voice codec capabilities object found.
            cmsObj_free( (void **) &pCodec );
            firstTime = 0;
            break;
         }
         else if (ret == CMSRET_TIMED_OUT)
         {
            // CMS read timed out. 
            redoCounter--;
            voiceLogInfo("Can't retrieve voice codec capabilities object. Sleeping for 1 second and retry.");
            sleep(1);
         }
         else
         {
            // Object does not exist. We should create it.
            break;
         }
      }
   }
   if (!redoCounter)
   {
      voiceLogErr("Could not retrieve voice codec capabilities object.");
      goto EXIT;
   }

   /* VoiceService.{i}.Capabilities.
    * Set maxSessionCount and maxLineCount */
   {
      VoiceCapObject *capObj = NULL;

      INIT_INSTANCE_ID_STACK(&iidStack);
      if ( (ret = cmsObj_getNext(MDMOID_VOICE_CAP, &iidStack, (void **) &capObj)) != CMSRET_SUCCESS)
      {
         voiceLogErr("Can't retrieve voice capabilities object" );
         goto EXIT;
      }

      capObj->maxSessionCount = VOICE_MAX_CNX;
      capObj->maxProfileCount = VOICE_MAX_VOICE_PROFILE;
      if (CMSRET_SUCCESS != cmsObj_set(capObj, &iidStack))
      {
         voiceLogErr("Failed to set the maxSessionCount in the voice capabilities object" );
      }

      cmsObj_free((void **) &capObj);
   }

   /* Reset the stack, existing codec capabilities will be re-populated */
   INIT_INSTANCE_ID_STACK(&iidStack);

   /* VoiceService.{i}.Capabilities.Codecs.{i}. */
   voiceLogDebug("VoiceService.1.Capabilities.Codecs.{i} sub-tree");
   for (int i = 0; i < VOIP_MAX_CODECS; i++)
   {
      if (firstTime)
      {
         /* Reset the instance ID stack every time a new codec object is added */ 
         INIT_INSTANCE_ID_STACK(&iidStack);
         PUSH_INSTANCE_ID(&iidStack, 1); // VoiceService instance
         if ((ret = cmsObj_addInstance(MDMOID_VOICE_CAP_CODECS, &iidStack)) != CMSRET_SUCCESS)
         {
            voiceLogErr("Failed to add MDMOID_VOICE_CAP_CODECS, %d, 0x%x\n", i, ret);
            goto EXIT;
         }
         ret = cmsObj_get(MDMOID_VOICE_CAP_CODECS, &iidStack, OGF_NO_VALUE_UPDATE, (void **)&pCodec);
      }
      else
      {
         /* Instances have already been created */
         ret = cmsObj_getNext(MDMOID_VOICE_CAP_CODECS, &iidStack, (void **)&pCodec);
      }

      if (ret == CMSRET_SUCCESS)
      {
         CMSMEM_REPLACE_STRING(pCodec->codec, voipCodecTable[i].name);
         CMSMEM_REPLACE_STRING(pCodec->packetizationPeriod, voipCodecTable[i].pTime);
         pCodec->bitRate = voipCodecTable[i].bitRate;
         pCodec->entryID = voipCodecTable[i].entryId;
         pCodec->silenceSuppression = voipCodecTable[i].silSup ? TRUE : FALSE;

         if( cmsObj_set((void *)pCodec, &iidStack) != CMSRET_SUCCESS)
         {
            voiceLogErr("Failed set codec object");
         }
         cmsObj_free((void **)&pCodec);
      }
      else
      {
         voiceLogErr("Failed to get VoiceCapCodecsObject, %d, 0x%x", i, ret);
         goto EXIT;
      }
   }

   int numLines = 0;
   /* VoiceService.{i}.VoiceProfile.{i}.
    * Retrieve number of lines and set the maxSessions */
   {
      VoiceProfObject *profObj = NULL;

      INIT_INSTANCE_ID_STACK(&iidStack);
      if ( (ret = cmsObj_getNext(MDMOID_VOICE_PROF, &iidStack, (void **) &profObj)) != CMSRET_SUCCESS)
      {
         voiceLogErr("Can't retrieve voice profile object" );
         goto EXIT;
      }

      numLines = profObj->numberOfLines;

      profObj->maxSessions = VOICE_MAX_CNX;
      if (CMSRET_SUCCESS != cmsObj_set(profObj, &iidStack))
      {
         voiceLogErr("Failed to set the maxSessions in the voice profile object" );
      }

      cmsObj_free((void **) &profObj);
   }

   VoiceLineCodecListObject *pLineCodec = NULL;
   INIT_INSTANCE_ID_STACK(&iidStack);
   /* VoiceService.{i}.VoiceProfile.{i}.Line.{i}.Codec.List.{i}. */
   voiceLogDebug("VoiceService.{i}.VoiceProfile.{i}.Line.{i}.Codec.List.{i}. sub-tree");
   for (int i = 0; i < numLines; i++)
   {
      for (int j = 0; j < VOIP_MAX_CODECS; j++)
      {
         if (firstTime)
         {
            INIT_INSTANCE_ID_STACK(&iidStack);
            PUSH_INSTANCE_ID(&iidStack, 1);     // VoiceService instance
            PUSH_INSTANCE_ID(&iidStack, 1);     // VoiceProfile instance
            PUSH_INSTANCE_ID(&iidStack, i + 1); // Line instance
            if ((ret = cmsObj_addInstance(MDMOID_VOICE_LINE_CODEC_LIST, &iidStack)) != CMSRET_SUCCESS)
            {
               voiceLogErr("Failed MDMOID_VOICE_LINE_CODEC_LIST, %d, %d, 0x%x", i, j, ret);
               goto EXIT;
            }

            ret = cmsObj_get(MDMOID_VOICE_LINE_CODEC_LIST, &iidStack, OGF_NO_VALUE_UPDATE, (void **)&pLineCodec);
         }
         else
         {
            /* Instances have already been created */
            ret = cmsObj_getNext(MDMOID_VOICE_LINE_CODEC_LIST, &iidStack, (void **)&pLineCodec);
         }

         if (ret == CMSRET_SUCCESS)
         {
            CMSMEM_REPLACE_STRING(pLineCodec->codec, voipCodecTable[j].name);
            CMSMEM_REPLACE_STRING(pLineCodec->packetizationPeriod, "20"); // For some reason this is hardcoded
            pLineCodec->bitRate = voipCodecTable[j].bitRate;
            pLineCodec->entryID = voipCodecTable[j].entryId;
            pLineCodec->silenceSuppression = voipCodecTable[j].silSup ? TRUE : FALSE;
            // pLineCodec->priority - Leave the default value

            if (cmsObj_set((void *)pLineCodec, &iidStack) != CMSRET_SUCCESS)
            {
               voiceLogErr("Failed set codec object");
            }
            cmsObj_free((void **)&pLineCodec);
         }
         else
         {
            voiceLogErr("Failed to get VoiceLineCodecListObject, %d, %d, 0x%x", i, j, ret);
            goto EXIT;
         }
      }
   }
#endif /* DMP_VOICE_SERVICE_2 */

   status = CMSRET_SUCCESS;
EXIT:
   voiceCmsReleaseLock();
   return status;
}

/******************************************************************************
* FUNCTION: provDefaultsOnLocaleChange
*
* PURPOSE:   To reset the endpoint provisioning table to its locale's defaults
*            on a locale change
*
* PARAMETERS:
*
* RETURNS:    None
*
* NOTE:
*****************************************************************************/
void provDefaultsOnLocaleChange()
{
   static UBOOL8 isVoiceStart = 1;
   char currLocaleStr[4];
   int lastLocaleId = 0;
   int currLocaleId = 1;
   UBOOL8 found;
   ENDPT_STATE endptState;
   EPCMD_PARMS consoleCmdParams;
   DAL_VOICE_PARMS parms;

   /* We only ever want to reset the prov table on a CM start event.
    * isVoiceStart will only ever be 1 on the first call to this function,
    * which happens when voice starts. */
   if ( isVoiceStart == 0 )
      return;

   isVoiceStart = 0;

   /* Get the locale seen on the last voice start from the prov table.
    * Here we just use line 0, though this prov table value isn't
    * actually line specific.  */
   vrgEndptProvGet( 0, EPPROV_LastLocale, &lastLocaleId, sizeof(int) );

   /* Get the currently set locale from the MDM. Assume account 1. */
   parms.op[0] = 1;

   voiceCmsAcquireLock();
   dalVoice_GetRegion( &parms, currLocaleStr, 4 );
   voiceCmsReleaseLock();

#ifndef DMP_VOICE_SERVICE_2
   /* TR104v1 */
   /* TBD: Not sure why this is only required for TR104v1 */
   dalVoice_mapCountryCode3To2( currLocaleStr, &found, 4 );
#endif /* DMP_VOICE_SERVICE_2 */

   dalVoice_mapAlpha2toVrg( currLocaleStr, &currLocaleId, &found, 4 );

   if ( currLocaleId != lastLocaleId )
   {
      /* Again, assume line 0 */
      endptState.lineId = 0;
      memset( &consoleCmdParams,
              0,
              sizeof(consoleCmdParams) );
      vrgEndptConsoleCmd( &endptState, EPCMD_RESET_PROVTABLE, &consoleCmdParams );

      /* The locale has changed so reprovision it */
      vrgEndptProvSet( 0, EPPROV_LastLocale, &currLocaleId, sizeof(int) );
   }
}

/******************************************************************************
* FUNCTION: registerInterestInEvent
*
* PURPOSE:   Register interest in a CMS event
*
* PARAMETERS:  msgType       - Message type ( i.e register or unregister )
*              positive      - 1=Register, 0=Unregister
*              *msgData      - data pointer
*              msgDataLen    - data length
*
* RETURNS:    None
*
* NOTE:
*****************************************************************************/
void registerInterestInEvent(CmsMsgType msgType, UBOOL8 positive, void *msgData, UINT32 msgDataLen)
{
   CmsMsgHeader *msg = NULL;
   char *data = NULL;
   void *msgBuf = NULL;
   char *action = (positive) ? "REGISTER" : "UNREGISTER";
   CmsRet ret;


   if (msgData != NULL && msgDataLen != 0)
   {
      /* for msg with user data */
      msgBuf = cmsMem_alloc(sizeof(CmsMsgHeader) + msgDataLen, ALLOC_ZEROIZE);
   }
   else
   {
      msgBuf = cmsMem_alloc(sizeof(CmsMsgHeader), ALLOC_ZEROIZE);
   }

   msg = (CmsMsgHeader *)msgBuf;

   /* fill in the msg header */
   msg->type = (positive) ? CMS_MSG_REGISTER_EVENT_INTEREST : CMS_MSG_UNREGISTER_EVENT_INTEREST;
   msg->src = EID_VOICE;
   msg->dst = EID_SMD;
   msg->flags_request = 1;
   msg->wordData = msgType;

   if (msgData != NULL && msgDataLen != 0)
   {
      data = (char *) (msg + 1);
      msg->dataLength = msgDataLen;
      memcpy(data, (char *)msgData, msgDataLen);
   }


   ret = cmsMsg_sendAndGetReply(msgHandle, msg);
   if (ret != CMSRET_SUCCESS)
   {
      voiceLogErr("%s_EVENT_INTEREST for 0x%x failed, ret=%d", action, msgType, ret);
   }
   else
   {
      voiceLogNotice("%s_EVENT_INTEREST for 0x%x succeeded", action, msgType);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msgBuf);

   return;
}

BOS_BOOL convertStringToBool( const char *input )
{
   if ( input && ( '\0' != input[0] ) &&
        ( !strncasecmp(input, MDMVS_ON, strlen(MDMVS_ON)) ||
          !strncasecmp(input, MDMVS_YES, strlen(MDMVS_YES)) ||
          !strncasecmp(input, MDMVS_ENABLED, strlen(MDMVS_ENABLED)) ||
          !strncasecmp(input, "true", strlen("true")) ||
          !strncasecmp(input, "1", strlen("1"))
        )
      )
   {
      return BOS_TRUE;
   }

   return BOS_FALSE;
}

void voiceUtilLoadCustomProfile()
{
   FILE *f;
   char filepath[VOICEUTIL_MAX_FILEPATH_LEN] = { 0 };
   char line[VOICEUTIL_MAX_LINE_LEN] = { 0 };
   char custProf[VOICEUTIL_MAX_STR] = { 0 };

   voiceUtilGetCustomProfile( custProf, sizeof(custProf) );

   if (custProf[0] == '\0' || !strcmp(custProf, "none"))
   {
      // Ignore invalid custom profile selection
      return;
   }

   // Find matching profile file
   int nOutput = snprintf(filepath,
                          sizeof(filepath),
                          VOICEUTIL_CUSTPROF_PATH_FORMAT,
                          custProf);
   if (nOutput >= sizeof(filepath))
   {
      /* Truncation occurred */
      voiceLogErr("truncation occurred: custProf: tried to copy %d bytes "
                  "into dst buffer of size %u",
                  nOutput, sizeof(filepath));
   }

   // Open and parse file
   f = fopen(filepath, "r");
   if (f)
   {
      voiceLogStr("Applying custom profile '%s'", filepath);

      // Parse the file and create a path desc and value pair list, then set to mdm
      while (fgets(line, sizeof(line), f))
      {
         // Split node and value
         char *pNode = strtok(line, " ");
         char *pVal = strtok(NULL, "\n");

         // Handle comments and empty lines
         if ('#' == line[0] || '\n' == line[0])
         {
            continue;
         }

         /* Apply the value to the MDM */
         applyValueToMdm(pNode, pVal);
      }
      fclose(f);
   }
   else
   {
      voiceLogErr("Invalid filepath(%s) or file does not exist", filepath);
      return;
   }
}

BOS_BOOL voiceUtilGetBoundIfaceName( char *ifname, int ifnameLen )
{
   if ( !ifname || ifnameLen <= 0 )
   {
      voiceLogErr( "Error, invalid parameters" );
      return BOS_FALSE;
   }

   /* Get the bound interface name */
   CmsRet ret;
   DAL_VOICE_PARMS parmsList = { 0 };

   voiceCmsAcquireLock();
   ret = dalVoice_mapSpNumToVpInst( 0, &parmsList.op[0] );
   voiceCmsReleaseLock();

   if ( CMSRET_SUCCESS == ret )
   {
      voiceCmsAcquireLock();
      ret = dalVoice_GetBoundIfName( &parmsList, ifname, ifnameLen );
      voiceCmsReleaseLock();
   }
   else
   {
      voiceLogErr( "Error in mapping SpNum to VpInst, ret=0x%08x", ret );
      return BOS_FALSE;
   }

   if ( CMSRET_SUCCESS != ret )
   {
      voiceLogErr( "Error in getting bound interface name, vpInst = %d, ret=0x%08x",
         parmsList.op[0], ret );
      return BOS_FALSE;
   }

   return BOS_TRUE;
}

BOS_BOOL voiceUtilGetMacAddrForBoundIface( char *macAddr, int macAddrLen )
{
   if ( !macAddr || macAddrLen < 0 )
   {
      voiceLogErr( "invalid input parameters" );
      return BOS_FALSE;
   }

   char boundIfName[ VOICEUTIL_MAX_STR ] = { 0 };

   /* Get bound interface name */
   if ( !voiceUtilGetBoundIfaceName( boundIfName, sizeof(boundIfName) ) )
   {
      voiceLogErr( "Error in getting bound interface name" );
      return BOS_FALSE;
   }

   return voiceSysAccessGetMacAddrForIface( boundIfName, macAddr, macAddrLen );
}

BOS_BOOL voiceUtilGenerateIpBasedPublicId( int vpInst, int account, char *pubId, int maxLen )
{
   char boundIpAddr[ VOICEUTIL_MAX_STR ] = { 0 };
   DAL_VOICE_PARMS parms = { 0 };
   CmsRet ret;

   parms.op[0] = vpInst;

   voiceCmsAcquireLock();
   ret = dalVoice_GetBoundIPAddr( &parms, (char*)boundIpAddr, sizeof(boundIpAddr) );
   voiceCmsReleaseLock();

   if ( ret != CMSRET_SUCCESS )
   {
      voiceLogErr( "Cannot get bound IP address, ret = 0x%08x", ret );
      return BOS_FALSE;
   }

   char* tempChar = boundIpAddr + strlen(boundIpAddr) - 1;
   char delim = '.';
#if VOICE_IPV6_SUPPORT
   char ipFamily[ VOICEUTIL_MAX_STR ] = { 0 };
   voiceCmsAcquireLock();
   ret = dalVoice_GetIpFamily( &parms, (char*)ipFamily, sizeof(ipFamily) ) ;
   voiceCmsReleaseLock();

   if ( ret != CMSRET_SUCCESS )
   {
      voiceLogErr( "Cannot get bound IP family, ret = 0x%08x", ret );
      return BOS_FALSE;
   }

   if ( !strcmp( ipFamily, MDMVS_IPV6  ) )
   {
      delim = ':';
   }
#endif
   while( (tempChar > boundIpAddr) && *(tempChar-1) != delim )
   {
      tempChar--;
   }
   snprintf( pubId, maxLen, "%d%03d", account, atoi(tempChar) );

   return BOS_TRUE;
}

BOS_BOOL voiceUtilIsPktcblMode()
{
   char custProf[VOICEUTIL_MAX_STR] = { 0 };

   voiceUtilGetCustomProfile( custProf, sizeof(custProf) );

   if ( !strcmp( custProf, "pktcbl" )
        || !strcmp( custProf, "charter" )
        || !strcmp( custProf, "comcast" )
        || !strcmp( custProf, "lgi" )
        || !strcmp( custProf, "rogers" )
      )
   {
      return BOS_TRUE;
   }

   return BOS_FALSE;
}

BOS_BOOL voiceUtilIsComcastMode()
{
   char custProf[VOICEUTIL_MAX_STR] = { 0 };

   voiceUtilGetCustomProfile( custProf, sizeof(custProf) );

   if ( !strcmp( custProf, "comcast" )
        || !strcmp( custProf, "rogers" ) // Make Rogers also behave like Comcast for now
      )
   {
      return BOS_TRUE;
   }

   return BOS_FALSE;
}

/*****************************************************************************
** FUNCTION:   voiceUtilGetIpAddressString
**
** PURPOSE:    Checks if the input contains a valid IP address
**             and if yes, copies it to output. If not, does a resolution
**             on input, parses the query result, obtains an IP address 
**             from it and copies it to output
**
** PARAMETERS: input - input string to check/resolve
**             result - resulting IP address if successful
**             length - length of result buffer
**             ipFamily - IP address family to use for resolving
**
** RETURNS:    BOS_TRUE if check and conversion is successful
**             BOS_FALSE otherwise
**
** NOTE:
**
******************************************************************************/
BOS_BOOL voiceUtilGetIpAddressString( char *input, char *result, unsigned int length, BOS_IP_ADDRESS_TYPE ipFamily )
{
    unsigned char tempBuf[VOICEUTIL_MAX_STR] = {0};
    ns_msg handle = {0};
    ns_rr rr = {0};
    int type = ns_t_a; // IPv4 by default

    if (inet_pton(AF_INET, input, tempBuf) 
        || inet_pton(AF_INET6, input, tempBuf))
    {
        /* Valid IP address has been supplied. Copy to output and return success */
        snprintf( result, VOICEUTIL_MAX_STR, "%s", input );
        return TRUE;
    }

    if (ipFamily == BOS_IPADDRESS_TYPE_V6)
    {
        type = ns_t_aaaa;
    }

    /* Use DNS resolution to try and obtain a valid IP */
    int len = res_query(input, C_IN, type, tempBuf, VOICEUTIL_MAX_STR);
    if (len <= 0)
    {
        voiceLogErr( "res_query returned %d", len);
        return FALSE;
    }

    /* Initialize the DNS response parsing, to parse individual DNS answers later on */
    int status = ns_initparse(tempBuf, len, &handle);
    if (status != 0)
    {
        voiceLogErr( "Unable to parse query result, status %d", status);
        return FALSE;
    }

    /* Parse individual DNS answers */
    for (unsigned int i = 0; i < ns_msg_count(handle, ns_s_an); i++)
    {
        if (ns_parserr(&handle, ns_s_an, i, &rr) == 0)
        {
            char ip_str[VOICEUTIL_MAX_STR] = {0};

            /* Resolved an IPv4 address, with IPv4 voice family */
            if (rr.type == ns_t_a && ipFamily == BOS_IPADDRESS_TYPE_V4)
            {
                struct in_addr addr = {0};
                memcpy(&addr, rr.rdata, sizeof(addr));
                if (inet_ntop(AF_INET, &addr, ip_str, VOICEUTIL_MAX_STR) == NULL)
                {
                    voiceLogErr( "Unable to convert address to a valid IP string, answer %d", i);
                }
            }
            /* Resolved an IPv6 address, with IPv6 voice family */
            else if (rr.type == ns_t_aaaa && ipFamily == BOS_IPADDRESS_TYPE_V6)
            {
                struct in6_addr addr6 = {0};
                memcpy(&addr6, rr.rdata, sizeof(addr6));
                if (inet_ntop(AF_INET6, &addr6, ip_str, VOICEUTIL_MAX_STR) == NULL)
                {
                    voiceLogErr( "Unable to convert address to a valid IP string, answer %d", i);
                }
            }

            /* Found a valid string in answers */
            if ( strlen(ip_str) > 0 && strlen(ip_str) < length )
            {
                snprintf( result, VOICEUTIL_MAX_STR, "%s", ip_str );
                return TRUE;
            }
        }
    }

    voiceLogErr( "Unable to resolve %s into an IP address", input);
    return FALSE;
}

BOS_BOOL voiceUtilMakeQuotedString( char *input, unsigned int bufLen )
{
   BOS_UINT32 uLength;

   if ( !input || bufLen == 0 )
   {
      return BOS_FALSE;
   }

   uLength = strnlen( input, bufLen );
   if ( uLength == 0 )
   {
      /* Empty string, return BOS_FALSE */
      return BOS_FALSE;
   }
   else if ( uLength == bufLen )
   {
      /* string not NULL terminated, return BOS_FALSE */
      return BOS_FALSE;
   }

   if ( isQuotedString( input, bufLen ) )
   {
      /* string is already quoted, so just return. */
      return BOS_TRUE;
   }

   /* Need space for 2 '"' characters */
   if ( uLength + 2 < bufLen )
   {
      /* There is enough space in the buffer */

      /* First move the string+NULL over 1 space. */
      memmove( &input[1], &input[0], uLength+1 );

      /* Add first '"' */
      input[0] = '"';

      /* Add second '"' */
      input[uLength+1] = '"';

      /* NULL terminate */
      input[uLength+2] = '\0';

      return BOS_TRUE;
   }
   else
   {
      /* Not enough space remaining for 2 more characters */
      return BOS_FALSE;
   }
}

void voiceUtilGetCustomProfile( char *custProf, BOS_UINT32 profLen )
{
   if ( !custProf || !profLen )
   {
      return;
   }

#ifdef DMP_VOICE_SERVICE_2
   int spInst = -1;
   DAL_VOICE_PARMS parmsList; /* Used for dal functions */
   memset( &parmsList, 0, sizeof(parmsList) );

   /* Acquire lock */
   voiceCmsAcquireLock();

   dalVoice_mapSpNumToSvcInst( 0, &spInst );
   parmsList.op[0] = spInst;

   // Get custom profile flag
   dalVoice_GetCustomProfile( &parmsList, custProf, profLen );

   /* Release lock */
   voiceCmsReleaseLock();
#endif /* DMP_VOICE_SERVICE_2 */
}

int voiceUtilCheckValidShellString( char *str )
{
   unsigned int i = 0;

   while (str[i] != '\0')
   {
      if (!((str[i] >= 'A' && str[i] <= 'Z') || (str[i] >= 'a' && str[i] <= 'z') ||
            (str[i] >= '0' && str[i] <= '9') || str[i] == '.' || str[i] == '_' ||
            str[i] == '-' || str[i] == '/' || str[i] == ':'))
      {
         return 0;
      }
      i++;
   }
   
   return 1;
}
