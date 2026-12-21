/***********************************************************************
 *
 *  Copyright (c) 2023 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:omcid

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
 ************************************************************************/

/*****************************************************************************
*    Description:
*
*      OMCI configuration file (settings) module. This module involves
*      three entities related to the OMCI settings:
*        - A. Setting in C structure format.
*        - B. Setting in MDM format (handled by OMCI SAL).
*        - C. Setting in JSON file format.
*
*      Operations:
*        - During initialization, OMCISDK creates A with default values.
*        - OMCISDK checks the environment (MDM or non-MDM) and
*          the existence of C.
*          1) In a MDM environment:
*            a) OMCISDK checks B and updates A, via SAL.
*            b) Creates/replaces C from A (A->C).
*          2) In a non-MDM environment:
*            a) If C exists, OMCISDK updates A with C (C->A).
*               Otherwise, OMCISDK creates C from A (A->C).
*
*      In other words:
*        - In a MDM environment, B is the source of truth.
*        - In a non-MDM environment, C is the source of truth.
*        - A is for other OMCISDK modules to look up the setting
*          parameters.
*        - The content of A, B (if applicable), and C are always
*          consistent, with one exception when B has been updated but
*          the omcid process is not restarted yet.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <json-c/json.h>
#include <board.h>
#include "owsvc_api.h"
#include "ponsys_api.h"
#include "bcm_ethswutils.h"
#include "ethswctl_api.h"
#include "bcm_retcodes.h"
#include "bcm_boarddriverctl.h"
#include "bcm_boardutils.h"
#include "omcicfg_defs.h"
#include "omcipal_conf.h"
#include <wanconf_api.h>


/* ---- Private Constants and Types --------------------------------------- */

#define OMCI_CONF_JSON_FILE_PATH \
  OMCI_CONF_JSON_FILE_DIR OMCI_CONF_JSON_FILE_NAME


/* ---- Macro API definitions --------------------------------------------- */

#define loadBoolParam(_section, _field) \
  omciConf._section._field = getBoolParamFromJsonObj(jObjP, #_field)
#define loadIntParam(_section, _field) \
  omciConf._section._field = getIntParamFromJsonObj(jObjP, #_field)
#define loadStrParam(_section, _field) \
  omciMem_strrep(omciConf._section._field, \
  getStrParamFromJsonObj(jObjP, #_field))
#define saveBoolParam(_section, _field) \
  json_object_object_add(jObjP, #_field, \
  json_object_new_boolean(omciConf._section._field));
#define saveIntParam(_section, _field) \
  json_object_object_add(jObjP, #_field, \
  json_object_new_int(omciConf._section._field));
#define saveStrParam(_section, _field) \
  if (omciConf._section._field != NULL) \
  { \
    json_object_object_add(jObjP, #_field, \
      json_object_new_string(omciConf._section._field)); \
  } \
  else \
  { \
    json_object_object_add(jObjP, #_field, \
      json_object_new_string("")); \
  }
#define printBoolParam(_section, _field) \
  omciPrintf("  %s: %s\n", #_field, \
  (omciConf._section._field == 1) ? "true" : "false")
#define printIntParam(_section, _field) \
  omciPrintf("  %s: %u(0x%x)\n", #_field, \
  omciConf._section._field, omciConf._section._field)
#define printStrParam(_section, _field) \
  omciPrintf("  %s: %s\n", #_field, omciConf._section._field)

#define matchValue(_buf, _value) \
  !cmsUtl_strncasecmp((const char*)_buf, _value, strlen(_value))


/* ---- Private Function Prototypes --------------------------------------- */

static json_bool getBoolParamFromJsonObj(json_object *jObjP, char *paramNameP);
static int32_t getIntParamFromJsonObj(json_object *jObjP, char *paramNameP);
static const char *getStrParamFromJsonObj(json_object *jObjP, char *paramNameP);

static void initConfDefaultAnicontPolicies(OmciConfAni *aniConfP);
static void initConfDefaultAni(void);
static BcmRet loadConfFromJsonAni(json_object *rootJObjP);
static BcmRet saveConfToJsonAni(json_object *rootJObjP);
static void printConfAni(void);

static void initConfDefaultEth(void);
static BcmRet loadConfFromJsonEth(json_object *rootJObjP);
static BcmRet saveConfToJsonEth(json_object *rootJObjP);
static void printConfEth(void);

static void initConfDefaultMoca(void);
static BcmRet loadConfFromJsonMoca(json_object *rootJObjP);
static BcmRet saveConfToJsonMoca(json_object *rootJObjP);
static void printConfMoca(void);

static void initConfDefaultVoice(void);
static BcmRet loadConfFromJsonVoice(json_object *rootJObjP);
static BcmRet saveConfToJsonVoice(json_object *rootJObjP);
static void printConfVoice(void);

static void initConfDefaultOmci(void);
static BcmRet loadConfFromJsonOmci(json_object *rootJObjP);
static BcmRet saveConfToJsonOmci(json_object *rootJObjP);
static void printConfOmci(void);

static void initConfDefaultDatapath(void);
static BcmRet loadConfFromJsonDatapath(json_object *rootJObjP);
static BcmRet saveConfToJsonDatapath(json_object *rootJObjP);
static void printConfDatapath(void);

static void initConfDefaultEqpt(void);
static BcmRet loadConfFromJsonEqpt(json_object *rootJObjP);
static BcmRet saveConfToJsonEqpt(json_object *rootJObjP);
static void printConfEqpt(void);

static void initConfDefaultMcast(void);
static BcmRet loadConfFromJsonMcast(json_object *rootJObjP);
static BcmRet saveConfToJsonMcast(json_object *rootJObjP);
static void printConfMcast(void);

static void initConfDefaultMisc(void);
static BcmRet loadConfFromJsonMisc(json_object *rootJObjP);
static BcmRet saveConfToJsonMisc(json_object *rootJObjP);
static void printConfMisc(void);

static void initConfDefault(void);
static BcmRet saveConfToJson(void);

static void getPonType(UINT32 *appTypeP, UINT32 *ifTypeP);
static UINT32 initNumOfDsQsPerUni(UINT32 uniNum);
static void updateConfByEnv(void);


/* ---- Private Variables ------------------------------------------------- */

/*
 * BCM OMCI configuration settings.
 * Access serialized by top-level OMCI MIB lock (see omcimib_wrap.h).
 */
static OmciSysConf omciConf;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  getBoolParamFromJsonObj
*  PURPOSE:   Get parameter value by name and expected type.
*  PARAMETERS:
*      jObjP - pointer to the JSON object.
*      paramNameP - parameter name.
*  RETURNS:
*      Parameter value.
*  NOTES:
*      None.
*****************************************************************************/
static json_bool getBoolParamFromJsonObj(json_object *jObjP, char *paramNameP)
{
    json_object *valObj = NULL;
    json_bool b = 0;

    if (json_object_object_get_ex(jObjP, paramNameP, &valObj))
    {
        json_type valType = json_object_get_type(valObj);

        if (valType == json_type_boolean)
        {
            b = json_object_get_boolean(valObj);
            omciLog_debug("Got %s=%d", paramNameP, b);
        }
        else
        {
            omciLog_error("Type mismatch on %s, expected boolean, got %s (%d)",
              paramNameP, json_type_to_name(valType), valType);
        }
    }

    return b;
}

/*****************************************************************************
*  FUNCTION:  getIntParamFromJsonObj
*  PURPOSE:   Get parameter value by name and expected type.
*  PARAMETERS:
*      jObjP - pointer to the JSON object.
*      paramNameP - parameter name.
*  RETURNS:
*      Parameter value.
*  NOTES:
*      None.
*****************************************************************************/
static int32_t getIntParamFromJsonObj(json_object *jObjP, char *paramNameP)
{
    json_object *valObj = NULL;
    int32_t i = 0;

    if (json_object_object_get_ex(jObjP, paramNameP, &valObj))
    {
        json_type valType = json_object_get_type(valObj);
        if (valType == json_type_int)
        {
            i = json_object_get_int(valObj);
            omciLog_debug("Got %s=%d", paramNameP, i);
        }
        else
        {
            omciLog_error("Type mismatch on %s, expected int, got %s (%d)",
              paramNameP, json_type_to_name(valType), valType);
        }
    }

    return i;
}

/*****************************************************************************
*  FUNCTION:  getStrParamFromJsonObj
*  PURPOSE:   Get parameter value by name and expected type.
*  PARAMETERS:
*      jObjP - pointer to the JSON object.
*      paramNameP - parameter name.
*  RETURNS:
*      Parameter value.
*  NOTES:
*      None.
*****************************************************************************/
static const char *getStrParamFromJsonObj(json_object *jObjP, char *paramNameP)
{
    json_object *valObj = NULL;
    const char *s = NULL;

    if (json_object_object_get_ex(jObjP, paramNameP, &valObj))
    {
        json_type valType = json_object_get_type(valObj);
        if (valType == json_type_string)
        {
            s = json_object_get_string(valObj);
            omciLog_debug("Got %s=%s", paramNameP, s);
        }
        else
        {
            omciLog_error("Type mismatch on %s, expected string, got %s (%d)",
              paramNameP, json_type_to_name(valType), valType);
        }
    }

    return s;
}

/*****************************************************************************
*  FUNCTION:  initConfDefaultAnicontPolicies
*  PURPOSE:   Init default settings in C structure.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initConfDefaultAnicontPolicies(OmciConfAni *aniConfP)
{
    UINT8 *tcontPoliciesBufP = NULL;
    UINT32 bufSize = sizeof(UINT16) * OMCI_TCONT_DFLT;
    char *hexStr = NULL;
    BcmRet ret = BCMRET_SUCCESS;

    if ((tcontPoliciesBufP = omciMem_alloc(bufSize)) == NULL)
    {
        omciLog_error("omciMem_alloc(%u) failed", bufSize);
        return;
    }

    omciSetTcontPoliciesBuf(tcontPoliciesBufP, bufSize, OMCI_TCONT_DFLT,
      OMCI_TCONT_POL_POLICY_SP, OMCI_DFLT_PQ_PER_TCONT);

    if ((ret = (BcmRet)omciUtl_binaryBufToHexString(tcontPoliciesBufP,
      bufSize, &hexStr)) == BCMRET_SUCCESS)
    {
        omciMem_strrep(aniConfP->tcontPolicies, hexStr);
        omciMem_freeAndNullPtr(hexStr);
        aniConfP->numOfTconts = OMCI_TCONT_DFLT;
    }

    omciMem_freeAndNullPtr(tcontPoliciesBufP);
}

/*****************************************************************************
*  FUNCTION:  initConfDefaultAni
*  PURPOSE:   Init default settings in C structure.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initConfDefaultAni(void)
{
    omciConf.ani.tcontMeId = 0x8000;
    omciConf.ani.queueInit = OMCI_USPQ_INIT_TCONT;
    omciConf.ani.numOfTs = 0;
    omciConf.ani.ponAppType = OMCI_PON_APP_TYPE_984;
    omciConf.ani.ponIfType = OMCI_CPTYPE_GPON_2488_1244;
    omciConf.ani.allocIdInitValue = OMCI_ALLOCID_INIT_VAL;
    omciConf.ani.tmOption = OMCI_TRAFFIC_MANAGEMENT_PRIO;

    initConfDefaultAnicontPolicies(&(omciConf.ani));
}

/*****************************************************************************
*  FUNCTION:  loadConfFromJsonAni
*  PURPOSE:   Load settings from JSON object.
*  PARAMETERS:
*      rootJObjP - pointer to the root JSON object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet loadConfFromJsonAni(json_object *rootJObjP)
{
    json_object *jObjP = NULL;

    if (json_object_object_get_ex(rootJObjP, "ani", &jObjP) == 0)
    {
        omciLog_error("json_object_object_get_ex() failed, err='%s'\n",
          json_util_get_last_err());
        return BCMRET_INTERNAL_ERROR;
    }

    loadIntParam(ani, tcontMeId);
    loadIntParam(ani, queueInit);
    loadIntParam(ani, numOfTs);
    loadIntParam(ani, ponAppType);
    loadIntParam(ani, ponIfType);
    loadIntParam(ani, allocIdInitValue);
    loadIntParam(ani, tmOption);
    loadStrParam(ani, tcontPolicies);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  saveConfToJsonAni
*  PURPOSE:   Save settings to JSON object.
*  PARAMETERS:
*      rootJObjP - pointer to the root JSON object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet saveConfToJsonAni(json_object *rootJObjP)
{
    json_object *jObjP = NULL;

    if ((jObjP = json_object_new_object()) == NULL)
    {
        omciLog_error("json_object_new_object() failed, err='%s'\n",
          json_util_get_last_err());
        return BCMRET_INTERNAL_ERROR;
    }

    json_object_object_add(rootJObjP, "ani", jObjP);

    saveIntParam(ani, tcontMeId);
    saveIntParam(ani, queueInit);
    saveIntParam(ani, numOfTs);
    saveIntParam(ani, ponAppType);
    saveIntParam(ani, ponIfType);
    saveIntParam(ani, allocIdInitValue);
    saveIntParam(ani, tmOption);
    saveStrParam(ani, tcontPolicies);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  printConfAni
*  PURPOSE:   Print the settings.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void printConfAni(void)
{
    omciPrintf("ani:\n");

    printIntParam(ani, tcontMeId);
    printIntParam(ani, numOfTconts);
    printIntParam(ani, queueInit);
    printIntParam(ani, numOfTs);
    printIntParam(ani, ponAppType);
    printIntParam(ani, ponIfType);
    printIntParam(ani, allocIdInitValue);
    printIntParam(ani, tmOption);
    printStrParam(ani, tcontPolicies);
}

/*****************************************************************************
*  FUNCTION:  initConfDefaultEth
*  PURPOSE:   Init default settings in C structure.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initConfDefaultEth(void)
{
    UINT16 firstEthMeId = OMCI_CARD_HOLDER_ETH_MEID;

    omciConf.eth.numOfEthPorts = 4;
#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    omciConf.eth.numOfVeipPorts = OMCI_TVEIP_NUM_DFLT;
    omciConf.eth.numOfVeipDummyPorts = OMCI_DVEIP_NUM_DFLT;
#else
    omciConf.eth.numOfVeipPorts = 0;
    omciConf.eth.numOfVeipDummyPorts = 0;
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
    omciConf.eth.numOfXtmUniPorts = 0;
    omciConf.eth.ethTypes = 0xFFFFFFFF;
    omciConf.eth.veipPptpUni0 = FALSE;
    omciConf.eth.veipMeId1 = 0x401;
    omciConf.eth.veipMeIdDummy1 = 0x402;
    omciConf.eth.ethMeId1 = firstEthMeId++;
    omciConf.eth.ethMeId2 = firstEthMeId++;
    omciConf.eth.ethMeId3 = firstEthMeId++;
    omciConf.eth.ethMeId4 = firstEthMeId++;
    omciConf.eth.ethMeId5 = firstEthMeId++;
    omciConf.eth.ethMeId6 = firstEthMeId++;
    omciConf.eth.ethMeId7 = firstEthMeId++;
    omciConf.eth.ethMeId8 = firstEthMeId++;
    omciConf.eth.flexIdMode = FALSE;
    omciConf.eth.feSlotId = (UINT8)OMCI_DONT_CARE;
    omciConf.eth.gbeSlotId = 1;
    omciConf.eth.xgeSlotId = (UINT8)OMCI_DONT_CARE;
}

/*****************************************************************************
*  FUNCTION:  loadConfFromJsonEth
*  PURPOSE:   Load settings from JSON object.
*  PARAMETERS:
*      None.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet loadConfFromJsonEth(json_object *rootJObjP)
{
    json_object *jObjP = NULL;

    if (json_object_object_get_ex(rootJObjP, "eth", &jObjP) == 0)
    {
        omciLog_error("json_object_object_get_ex() failed, err='%s'\n",
          json_util_get_last_err());
        return BCMRET_INTERNAL_ERROR;
    }

    loadIntParam(eth, numOfEthPorts);
    loadIntParam(eth, numOfVeipPorts);
    loadIntParam(eth, numOfVeipDummyPorts);
    loadIntParam(eth, numOfXtmUniPorts);
    loadIntParam(eth, ethTypes);
    loadIntParam(eth, veipMeId1);
    loadIntParam(eth, veipMeIdDummy1);
    loadIntParam(eth, ethMeId1);
    loadIntParam(eth, ethMeId2);
    loadIntParam(eth, ethMeId3);
    loadIntParam(eth, ethMeId4);
    loadIntParam(eth, ethMeId5);
    loadIntParam(eth, ethMeId6);
    loadIntParam(eth, ethMeId7);
    loadIntParam(eth, ethMeId8);
    loadIntParam(eth, feSlotId);
    loadIntParam(eth, gbeSlotId);
    loadIntParam(eth, xgeSlotId);

    loadBoolParam(eth, veipPptpUni0);
    loadBoolParam(eth, flexIdMode);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  saveConfToJsonEth
*  PURPOSE:   Save settings to JSON object.
*  PARAMETERS:
*      rootJObjP - pointer to the root JSON object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet saveConfToJsonEth(json_object *rootJObjP)
{
    json_object *jObjP = NULL;

    if ((jObjP = json_object_new_object()) == NULL)
    {
        omciLog_error("json_object_new_object() failed, err='%s'\n",
          json_util_get_last_err());
        return BCMRET_INTERNAL_ERROR;
    }

    json_object_object_add(rootJObjP, "eth", jObjP);

    saveIntParam(eth, numOfEthPorts);
    saveIntParam(eth, numOfVeipPorts);
    saveIntParam(eth, numOfVeipDummyPorts);
    saveIntParam(eth, numOfXtmUniPorts);
    saveIntParam(eth, ethTypes);
    saveIntParam(eth, veipMeId1);
    saveIntParam(eth, veipMeIdDummy1);
    saveIntParam(eth, ethMeId1);
    saveIntParam(eth, ethMeId2);
    saveIntParam(eth, ethMeId3);
    saveIntParam(eth, ethMeId4);
    saveIntParam(eth, ethMeId5);
    saveIntParam(eth, ethMeId6);
    saveIntParam(eth, ethMeId7);
    saveIntParam(eth, ethMeId8);
    saveIntParam(eth, feSlotId);
    saveIntParam(eth, gbeSlotId);
    saveIntParam(eth, xgeSlotId);

    saveBoolParam(eth, veipPptpUni0);
    saveBoolParam(eth, flexIdMode);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  printConfEth
*  PURPOSE:   Print the settings.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void printConfEth(void)
{
    omciPrintf("eth:\n");

    printIntParam(eth, numOfEthPorts);
    printIntParam(eth, numOfVeipPorts);
    printIntParam(eth, numOfVeipDummyPorts);
    printIntParam(eth, numOfXtmUniPorts);
    printIntParam(eth, ethTypes);
    printIntParam(eth, veipMeId1);
    printIntParam(eth, veipMeIdDummy1);
    printIntParam(eth, ethMeId1);
    printIntParam(eth, ethMeId2);
    printIntParam(eth, ethMeId3);
    printIntParam(eth, ethMeId4);
    printIntParam(eth, ethMeId5);
    printIntParam(eth, ethMeId6);
    printIntParam(eth, ethMeId7);
    printIntParam(eth, ethMeId8);
    printIntParam(eth, feSlotId);
    printIntParam(eth, gbeSlotId);
    printIntParam(eth, xgeSlotId);

    printBoolParam(eth, veipPptpUni0);
    printBoolParam(eth, flexIdMode);
}

/*****************************************************************************
*  FUNCTION:  initConfDefaultMoca
*  PURPOSE:   Init default settings in C structure.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initConfDefaultMoca(void)
{
    omciConf.moca.numOfMocaPorts = 0;
    omciConf.moca.mocaMeId1 = 0x201;
    omciConf.moca.mocaMeId2 = 0x202;
}

/*****************************************************************************
*  FUNCTION:  loadConfFromJsonMoca
*  PURPOSE:   Load settings from JSON object.
*  PARAMETERS:
*      rootJObjP - pointer to the root JSON object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet loadConfFromJsonMoca(json_object *rootJObjP)
{
    json_object *jObjP = NULL;

    if (json_object_object_get_ex(rootJObjP, "moca", &jObjP) == 0)
    {
        omciLog_error("json_object_object_get_ex() failed, err='%s'\n",
          json_util_get_last_err());
        return BCMRET_INTERNAL_ERROR;
    }

    loadIntParam(moca, numOfMocaPorts);
    loadIntParam(moca, mocaMeId1);
    loadIntParam(moca, mocaMeId2);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  saveConfToJsonMoca
*  PURPOSE:   Save settings to JSON object.
*  PARAMETERS:
*      rootJObjP - pointer to the root JSON object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet saveConfToJsonMoca(json_object *rootJObjP)
{
    json_object *jObjP = NULL;

    if ((jObjP = json_object_new_object()) == NULL)
    {
        omciLog_error("json_object_new_object() failed, err='%s'\n",
          json_util_get_last_err());
        return BCMRET_INTERNAL_ERROR;
    }

    json_object_object_add(rootJObjP, "moca", jObjP);

    saveIntParam(moca, numOfMocaPorts);
    saveIntParam(moca, mocaMeId1);
    saveIntParam(moca, mocaMeId2);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  printConfMoca
*  PURPOSE:   Print the settings.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void printConfMoca(void)
{
    omciPrintf("moca:\n");

    printIntParam(moca, numOfMocaPorts);
    printIntParam(moca, mocaMeId1);
    printIntParam(moca, mocaMeId2);
}

/*****************************************************************************
*  FUNCTION:  initConfDefaultVoice
*  PURPOSE:   Init default settings in C structure.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initConfDefaultVoice(void)
{
    omciConf.voice.numOfPotsPorts = 0;
    omciConf.voice.potsMeId1 = 0x301;
    omciConf.voice.potsMeId2 = 0x302;
    omciConf.voice.voiceModelOption = OMCI_VOIP_PATH_OMCI;
}

/*****************************************************************************
*  FUNCTION:  loadConfFromJsonVoice
*  PURPOSE:   Load settings from JSON object.
*  PARAMETERS:
*      rootJObjP - pointer to the root JSON object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet loadConfFromJsonVoice(json_object *rootJObjP)
{
    json_object *jObjP = NULL;

    if (json_object_object_get_ex(rootJObjP, "voice", &jObjP) == 0)
    {
        omciLog_error("json_object_object_get_ex() failed, err='%s'\n",
          json_util_get_last_err());
        return BCMRET_INTERNAL_ERROR;
    }

    loadIntParam(voice, numOfPotsPorts);
    loadIntParam(voice, potsMeId1);
    loadIntParam(voice, potsMeId2);
    loadIntParam(voice, voiceModelOption);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  saveConfToJsonVoice
*  PURPOSE:   Save settings to JSON object.
*  PARAMETERS:
*      rootJObjP - pointer to the root JSON object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet saveConfToJsonVoice(json_object *rootJObjP)
{
    json_object *jObjP = NULL;

    if ((jObjP = json_object_new_object()) == NULL)
    {
        omciLog_error("json_object_new_object() failed, err='%s'\n",
          json_util_get_last_err());
        return BCMRET_INTERNAL_ERROR;
    }

    json_object_object_add(rootJObjP, "voice", jObjP);

    saveIntParam(voice, numOfPotsPorts);
    saveIntParam(voice, potsMeId1);
    saveIntParam(voice, potsMeId2);
    saveIntParam(voice, voiceModelOption);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  printConfVoice
*  PURPOSE:   Print the settings.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void printConfVoice(void)
{
    omciPrintf("voice:\n");

    printIntParam(voice, numOfPotsPorts);
    printIntParam(voice, potsMeId1);
    printIntParam(voice, potsMeId2);
    printIntParam(voice, voiceModelOption);
}

/*****************************************************************************
*  FUNCTION:  initConfDefaultOmci
*  PURPOSE:   Init default settings in C structure.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initConfDefaultOmci(void)
{
    /* OMCI protocol related. */
    omciConf.omci.omccVersion = 0x0;
    omciConf.omci.promiscMode = TRUE;
    omciConf.omci.extMsgSetEnable = TRUE;
    omciConf.omci.debugFlags = 0x0;
}

/*****************************************************************************
*  FUNCTION:  loadConfFromJsonOmci
*  PURPOSE:   Load settings from JSON object.
*  PARAMETERS:
*      rootJObjP - pointer to the root JSON object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet loadConfFromJsonOmci(json_object *rootJObjP)
{
    json_object *jObjP = NULL;

    if (json_object_object_get_ex(rootJObjP, "omci", &jObjP) == 0)
    {
        omciLog_error("json_object_object_get_ex() failed, err='%s'\n",
          json_util_get_last_err());
        return BCMRET_INTERNAL_ERROR;
    }

    loadIntParam(omci, omccVersion);
    loadIntParam(omci, debugFlags);

    loadBoolParam(omci, promiscMode);
    loadBoolParam(omci, extMsgSetEnable);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  saveConfToJsonOmci
*  PURPOSE:   Save settings to JSON object.
*  PARAMETERS:
*      rootJObjP - pointer to the root JSON object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet saveConfToJsonOmci(json_object *rootJObjP)
{
    json_object *jObjP = NULL;

    if ((jObjP = json_object_new_object()) == NULL)
    {
        omciLog_error("json_object_new_object() failed, err='%s'\n",
          json_util_get_last_err());
        return BCMRET_INTERNAL_ERROR;
    }

    json_object_object_add(rootJObjP, "omci", jObjP);

    saveIntParam(omci, omccVersion);
    saveIntParam(omci, debugFlags);

    saveBoolParam(omci, promiscMode);
    saveBoolParam(omci, extMsgSetEnable);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  printConfOmci
*  PURPOSE:   Print the settings.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void printConfOmci(void)
{
    omciPrintf("omci:\n");

    printIntParam(omci, omccVersion);
    printIntParam(omci, debugFlags);

    printBoolParam(omci, promiscMode);
    printBoolParam(omci, extMsgSetEnable);
}

/*****************************************************************************
*  FUNCTION:  initConfDefaultDatapath
*  PURPOSE:   Init default settings in C structure.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initConfDefaultDatapath(void)
{
    omciConf.datapath.mapperDsMode = FALSE;
    omciConf.datapath.localXvlanDsMode = (UINT8)OMCI_DONT_CARE;
    omciConf.datapath.xvlanSortMode = OMCI_RFVTO_SORT_NONE;
    omciConf.datapath.xvlanDfltRuleMode = OMCI_FLOW_UPSTREAM;
    omciConf.datapath.uniDataPathMode = FALSE;
    omciConf.datapath.numOfDSQsPerUni = OMCI_ETH_DS_PQ_MAX;
    omciConf.datapath.dsInvalidQAction =
      OMCI_DS_INVALID_QUEUE_ACTION_PBIT_EXT;
}

/*****************************************************************************
*  FUNCTION:  loadConfFromJsonDatapath
*  PURPOSE:   Load settings from JSON object.
*  PARAMETERS:
*      rootJObjP - pointer to the root JSON object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet loadConfFromJsonDatapath(json_object *rootJObjP)
{
    json_object *jObjP = NULL;

    if (json_object_object_get_ex(rootJObjP, "datapath", &jObjP) == 0)
    {
        omciLog_error("json_object_object_get_ex() failed, err='%s'\n",
          json_util_get_last_err());
        return BCMRET_INTERNAL_ERROR;
    }

    loadIntParam(datapath, localXvlanDsMode);
    loadIntParam(datapath, xvlanSortMode);
    loadIntParam(datapath, xvlanDfltRuleMode);
    loadIntParam(datapath, numOfDSQsPerUni);
    loadIntParam(datapath, dsInvalidQAction);

    loadBoolParam(datapath, uniDataPathMode);
    loadBoolParam(datapath, mapperDsMode);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  saveConfToJsonDatapath
*  PURPOSE:   Save settings to JSON object.
*  PARAMETERS:
*      rootJObjP - pointer to the root JSON object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet saveConfToJsonDatapath(json_object *rootJObjP)
{
    json_object *jObjP = NULL;

    if ((jObjP = json_object_new_object()) == NULL)
    {
        omciLog_error("json_object_new_object() failed, err='%s'\n",
          json_util_get_last_err());
        return BCMRET_INTERNAL_ERROR;
    }

    json_object_object_add(rootJObjP, "datapath", jObjP);

    saveIntParam(datapath, localXvlanDsMode);
    saveIntParam(datapath, xvlanSortMode);
    saveIntParam(datapath, xvlanDfltRuleMode);
    saveIntParam(datapath, numOfDSQsPerUni);
    saveIntParam(datapath, dsInvalidQAction);

    saveBoolParam(datapath, uniDataPathMode);
    saveBoolParam(datapath, mapperDsMode);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  printConfDatapath
*  PURPOSE:   Print the settings.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void printConfDatapath(void)
{
    omciPrintf("datapath:\n");

    printIntParam(datapath, localXvlanDsMode);
    printIntParam(datapath, xvlanSortMode);
    printIntParam(datapath, xvlanDfltRuleMode);
    printIntParam(datapath, numOfDSQsPerUni);
    printIntParam(datapath, dsInvalidQAction);

    printBoolParam(datapath, uniDataPathMode);
    printBoolParam(datapath, mapperDsMode);
}

/*****************************************************************************
*  FUNCTION:  initConfDefaultEqpt
*  PURPOSE:   Init default settings in C structure.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initConfDefaultEqpt(void)
{
    omciMem_freeAndNullPtr(omciConf.eqpt.psk);
    omciMem_freeAndNullPtr(omciConf.eqpt.logicalOnuId);
    omciMem_freeAndNullPtr(omciConf.eqpt.logicalPassword);
}

/*****************************************************************************
*  FUNCTION:  loadConfFromJsonEqpt
*  PURPOSE:   Load settings from JSON object.
*  PARAMETERS:
*      rootJObjP - pointer to the root JSON object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet loadConfFromJsonEqpt(json_object *rootJObjP)
{
    json_object *jObjP = NULL;

    if (json_object_object_get_ex(rootJObjP, "eqpt", &jObjP) == 0)
    {
        omciLog_error("json_object_object_get_ex() failed, err='%s'\n",
          json_util_get_last_err());
        return BCMRET_INTERNAL_ERROR;
    }

    loadStrParam(eqpt, logicalOnuId);
#ifdef OMCI_SECDATA_DEBUG
    loadStrParam(eqpt, psk);
    loadStrParam(eqpt, logicalPassword);
#endif /* OMCI_SECDATA_DEBUG */

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  saveConfToJsonEqpt
*  PURPOSE:   Save settings to JSON object.
*  PARAMETERS:
*      rootJObjP - pointer to the root JSON object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet saveConfToJsonEqpt(json_object *rootJObjP)
{
    json_object *jObjP = NULL;

    if ((jObjP = json_object_new_object()) == NULL)
    {
        omciLog_error("json_object_new_object() failed, err='%s'\n",
          json_util_get_last_err());
        return BCMRET_INTERNAL_ERROR;
    }

    json_object_object_add(rootJObjP, "eqpt", jObjP);

    saveStrParam(eqpt, logicalOnuId);
#ifdef OMCI_SECDATA_DEBUG
    saveStrParam(eqpt, psk);
    saveStrParam(eqpt, logicalPassword);
#endif /* OMCI_SECDATA_DEBUG */

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  printConfEqpt
*  PURPOSE:   Print the settings.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void printConfEqpt(void)
{
    omciPrintf("eqpt:\n");

    printStrParam(eqpt, logicalOnuId);
#ifdef OMCI_SECDATA_DEBUG
    printStrParam(eqpt, psk);
    printStrParam(eqpt, logicalPassword);
#endif /* OMCI_SECDATA_DEBUG */
}

/*****************************************************************************
*  FUNCTION:  initConfDefaultMcast
*  PURPOSE:   Init default settings in C structure.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initConfDefaultMcast(void)
{
    omciConf.mcast.hostCtrlMode = FALSE;
    omciConf.mcast.joinForceForward = FALSE;
}

/*****************************************************************************
*  FUNCTION:  loadConfFromJsonMcast
*  PURPOSE:   Load settings from JSON object.
*  PARAMETERS:
*      rootJObjP - pointer to the root JSON object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet loadConfFromJsonMcast(json_object *rootJObjP)
{
    json_object *jObjP = NULL;

    if (json_object_object_get_ex(rootJObjP, "mcast", &jObjP) == 0)
    {
        omciLog_error("json_object_object_get_ex() failed, err='%s'\n",
          json_util_get_last_err());
        return BCMRET_INTERNAL_ERROR;
    }

    loadBoolParam(mcast, hostCtrlMode);
    loadBoolParam(mcast, joinForceForward);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  saveConfToJsonMcast
*  PURPOSE:   Save settings to JSON object.
*  PARAMETERS:
*      rootJObjP - pointer to the root JSON object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet saveConfToJsonMcast(json_object *rootJObjP)
{
    json_object *jObjP = NULL;

    if ((jObjP = json_object_new_object()) == NULL)
    {
        omciLog_error("json_object_new_object() failed, err='%s'\n",
          json_util_get_last_err());
        return BCMRET_INTERNAL_ERROR;
    }

    json_object_object_add(rootJObjP, "mcast", jObjP);

    saveBoolParam(mcast, hostCtrlMode);
    saveBoolParam(mcast, joinForceForward);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  printConfMcast
*  PURPOSE:   Print the settings.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void printConfMcast(void)
{
    omciPrintf("mcast:\n");

    printBoolParam(mcast, hostCtrlMode);
    printBoolParam(mcast, joinForceForward);
}

/*****************************************************************************
*  FUNCTION:  initConfDefaultMisc
*  PURPOSE:   Init default settings in C structure.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initConfDefaultMisc(void)
{
    omciMem_freeAndNullPtr(omciConf.misc.dfltLanBrgName);
    omciConf.misc.brgGrpFwdMask = 0;
}

/*****************************************************************************
*  FUNCTION:  loadConfFromJsonMisc
*  PURPOSE:   Load settings from JSON object.
*  PARAMETERS:
*      rootJObjP - pointer to the root JSON object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet loadConfFromJsonMisc(json_object *rootJObjP)
{
    json_object *jObjP = NULL;

    if (json_object_object_get_ex(rootJObjP, "misc", &jObjP) == 0)
    {
        omciLog_error("json_object_object_get_ex() failed, err='%s'\n",
          json_util_get_last_err());
        return BCMRET_INTERNAL_ERROR;
    }

    loadIntParam(misc, brgGrpFwdMask);
    loadStrParam(misc, dfltLanBrgName);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  saveConfToJsonMisc
*  PURPOSE:   Save settings to JSON object.
*  PARAMETERS:
*      rootJObjP - pointer to the root JSON object.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet saveConfToJsonMisc(json_object *rootJObjP)
{
    json_object *jObjP = NULL;

    if ((jObjP = json_object_new_object()) == NULL)
    {
        omciLog_error("json_object_new_object() failed, err='%s'\n",
          json_util_get_last_err());
        return BCMRET_INTERNAL_ERROR;
    }

    json_object_object_add(rootJObjP, "misc", jObjP);

    saveIntParam(misc, brgGrpFwdMask);
    saveStrParam(misc, dfltLanBrgName);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  printConfMisc
*  PURPOSE:   Print the settings.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void printConfMisc(void)
{
    omciPrintf("misc:\n");

    printIntParam(misc, brgGrpFwdMask);
    printStrParam(misc, dfltLanBrgName);
}

/*****************************************************************************
*  FUNCTION:  initConfDefault
*  PURPOSE:   Init default values for the OMCI settings. The values are
*             later updated according to the device inventory data, and
*             the following:
*             - B. Setting in MDM format (handled by OMCI SAL).
*             - C. Setting in JSON file format.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initConfDefault(void)
{
    initConfDefaultAni();
    initConfDefaultEth();
    initConfDefaultMoca();
    initConfDefaultVoice();
    initConfDefaultOmci();
    initConfDefaultDatapath();
    initConfDefaultEqpt();
    initConfDefaultMcast();
    initConfDefaultMisc();
}

/*****************************************************************************
*  FUNCTION:  saveConfToJson
*  PURPOSE:   Save OMCI settings to a JSON file.
*  PARAMETERS:
*      None.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet saveConfToJson(void)
{
    json_object *rootJObjP = NULL;
    BcmRet ret = BCMRET_SUCCESS;
    int jrv = 0;

    if ((rootJObjP = json_object_new_object()) == NULL)
    {
        ret = BCMRET_INTERNAL_ERROR;
        omciLog_error("json_object_new_object() failed, err='%s'\n",
          json_util_get_last_err());
        goto out1;
    }

    ret = saveConfToJsonAni(rootJObjP);
    ret = (ret != BCMRET_SUCCESS) ? ret : saveConfToJsonEth(rootJObjP);
    ret = (ret != BCMRET_SUCCESS) ? ret : saveConfToJsonMoca(rootJObjP);
    ret = (ret != BCMRET_SUCCESS) ? ret : saveConfToJsonVoice(rootJObjP);
    ret = (ret != BCMRET_SUCCESS) ? ret : saveConfToJsonOmci(rootJObjP);
    ret = (ret != BCMRET_SUCCESS) ? ret : saveConfToJsonDatapath(rootJObjP);
    ret = (ret != BCMRET_SUCCESS) ? ret : saveConfToJsonEqpt(rootJObjP);
    ret = (ret != BCMRET_SUCCESS) ? ret : saveConfToJsonMcast(rootJObjP);
    ret = (ret != BCMRET_SUCCESS) ? ret : saveConfToJsonMisc(rootJObjP);

#ifdef OMCICONF_DEBUG
    {
        const char *buf = json_object_to_json_string_ext(rootJObjP,
          JSON_C_TO_STRING_SPACED | JSON_C_TO_STRING_PRETTY);

        omciPrintf("\nomciConf=%s\n\n", buf);
    }
#endif /* OMCICONF_DEBUG */

    jrv = json_object_to_file_ext(OMCI_CONF_JSON_FILE_PATH, rootJObjP,
      JSON_C_TO_STRING_SPACED | JSON_C_TO_STRING_PRETTY);

    if (jrv != 0)
    {
        omciLog_error("json_object_to_file(%s) failed, jrv=%d\n",
          OMCI_CONF_JSON_FILE_PATH, jrv);
    }
#ifdef OMCICONF_DEBUG
    else
    {
        owpal_conf_print();
    }
#endif /* OMCICONF_DEBUG */

out1:

    if (rootJObjP != NULL)
    {
        json_object_put(rootJObjP);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  loadConfFromJson
*  PURPOSE:   Load OMCI settings from a JSON file.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet loadConfFromJson(void)
{
    json_object *rootJObjP = NULL;
    BcmRet ret = BCMRET_SUCCESS;

    rootJObjP = json_object_from_file(OMCI_CONF_JSON_FILE_PATH);
    if (rootJObjP == NULL)
    {
        omciLog_notice("Load OMCI conf JSON data from %s failed",
          OMCI_CONF_JSON_FILE_PATH);
        ret = BCMRET_INTERNAL_ERROR;
        goto out1;
    }

    omciLog_notice("OMCI conf JSON data from %s loaded successfully",
      OMCI_CONF_JSON_FILE_PATH);

#ifdef OMCICONF_DEBUG
    omciPrintf("\n%s\n", json_object_to_json_string_ext(rootJObjP,
      JSON_C_TO_STRING_SPACED | JSON_C_TO_STRING_PRETTY));
#endif /* OMCICONF_DEBUG */

    loadConfFromJsonAni(rootJObjP);
    loadConfFromJsonEth(rootJObjP);
    loadConfFromJsonMoca(rootJObjP);
    loadConfFromJsonVoice(rootJObjP);
    loadConfFromJsonOmci(rootJObjP);
    loadConfFromJsonDatapath(rootJObjP);
    loadConfFromJsonEqpt(rootJObjP);
    loadConfFromJsonMcast(rootJObjP);
    loadConfFromJsonMisc(rootJObjP);

out1:
    if (rootJObjP != NULL)
    {
        json_object_put(rootJObjP);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  getPonType
*  PURPOSE:   Get PON type based on the scratchpad (PSP) content.
*  PARAMETERS:
*      appTypeP - returned PON application type.
*      ifTypeP - returned PON interface type.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void getPonType(UINT32 *appTypeP, UINT32 *ifTypeP)
{
    UINT32 appType = OMCI_PON_APP_TYPE_984;
    UINT32 ifType = OMCI_CPTYPE_GPON_2488_1244;
    net_port_t net_port = {0};

    if (wanconf_parameters_get(&net_port, NULL) < 0)
    {
        omciLog_error("Could not get WAN parameters from scratch pad");
    }

    if (net_port.sub_type == NET_PORT_SUBTYPE_XGPON)
    {
        appType = OMCI_PON_APP_TYPE_987;
        ifType = OMCI_CPTYPE_XGPON_10G2488;
    }
    else if (net_port.sub_type == NET_PORT_SUBTYPE_NGPON)
    {
        appType = OMCI_PON_APP_TYPE_987;

        /* NG-PON2 has three rate variations. */
        if (net_port.speed == NET_PORT_SPEED_1010)
        {
            ifType = OMCI_CPTYPE_TWDMPON_10G10;
        }
        else if (net_port.speed == NET_PORT_SPEED_0202)
        {
            ifType = OMCI_CPTYPE_TWDMPON_2G2;
        }
        else if (net_port.speed == NET_PORT_SPEED_1025)
        {
            ifType = OMCI_CPTYPE_TWDMPON_10G2;
        }
        else
        {
            omciLog_error("Invalid net_port.speed %d, default to TWDMPON_10G2",
              net_port.speed);
            ifType = OMCI_CPTYPE_TWDMPON_10G2;
        }
    }
    else if (net_port.sub_type == NET_PORT_SUBTYPE_HSP)
    {
        appType = OMCI_PON_APP_TYPE_987;

        /* HSP has two rate variations. */
        if (net_port.speed == NET_PORT_SPEED_5050)
        {
            ifType = OMCI_CPTYPE_HSP50G50;
        }
        else if (net_port.speed == NET_PORT_SPEED_5025)
        {
            ifType = OMCI_CPTYPE_HSP50G25;
        }
        else
        {
            omciLog_error("Invalid net_port.speed %d, default to HSP50G25",
              net_port.speed);
            ifType = OMCI_CPTYPE_HSP50G25;
        }
    }
    else if (net_port.sub_type == NET_PORT_SUBTYPE_25GS)
    {
        appType = OMCI_PON_APP_TYPE_987;
        ifType = OMCI_CPTYPE_MSA25G25;
    }
    else if (net_port.sub_type == NET_PORT_SUBTYPE_XGS)
    {
        appType = OMCI_PON_APP_TYPE_987;
        ifType = OMCI_CPTYPE_XGPON_10G10;
    }
    else if (net_port.sub_type != NET_PORT_SUBTYPE_GPON)
    {
        omciLog_error("Unknown net_port.sub_type %d, default to GPON",
          net_port.sub_type);
    }

    *appTypeP = appType;
    *ifTypeP = ifType;
}

/*****************************************************************************
*  FUNCTION:  initNumOfDsQsPerUni
*  PURPOSE:   Initialize number of DS queues per UNI parameter
*             based on the RDPA info.
*  PARAMETERS:
*      uniNum - number of UNIs.
*  RETURNS:
*      Number of DS queues per UNI.
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 initNumOfDsQsPerUni(UINT32 uniNum)
{
    UINT32 totalQueues = get_rdpa_user_num_ds_queues();
    UINT32 numOfQsPerUni = OMCI_ETH_DS_PQ_MAX;

    if (uniNum)
    {
        numOfQsPerUni = totalQueues / uniNum;
        numOfQsPerUni = (numOfQsPerUni > OMCI_ETH_DS_PQ_MAX)?
          OMCI_ETH_DS_PQ_MAX : numOfQsPerUni;
    }

    return numOfQsPerUni;
}

/*****************************************************************************
*  FUNCTION:  updateConfByEnv
*  PURPOSE:   Update settings based on the HW and build environment info.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateConfByEnv(void)
{
    BcmRet ret = BCMRET_SUCCESS;
    UINT32 ethLanCount = 0;
    char lanPortList[BUFLEN_1024] = {0};

    /* Update PON type. */
    getPonType(&(omciConf.ani.ponAppType), &(omciConf.ani.ponIfType));

    /* Update the number of UNI ports. */

    /*
     * The following API returns a list of LAN ports. Supported use cases:
     * - Single WAN (PON) + ETH LAN scenario.
     * - ETH + PON dual-WAN scenario (ETH WAN port excluded from the list).
     * - Runner+SF2 devices where lan ports have LANOnly capability,
     *   other devices ports have LANWAN capability.
     */
    ret = (bcm_enet_driver_getLANEthPortIfNameList(lanPortList,
      sizeof(lanPortList), (int*)&ethLanCount) == 0) ?
      BCMRET_SUCCESS : BCMRET_INTERNAL_ERROR;
    if (ret != BCMRET_SUCCESS)
    {
        /* Log error and continue. */
        omciLog_error("ethswUtil failed, ret=%d", ret);
    }

    if ((ethLanCount + omciConf.eth.numOfXtmUniPorts) >
      OMCI_PHY_ETH_PORT_MAX)
    {
        omciLog_error("ethLanCount %u exceeds max %u",
          ethLanCount, OMCI_PHY_ETH_PORT_MAX);
        ethLanCount = (OMCI_PHY_ETH_PORT_MAX -
          omciConf.eth.numOfXtmUniPorts);
    }

    if ((ret == BCMRET_SUCCESS) &&
      (omciConf.eth.numOfEthPorts != ethLanCount))
    {
        omciConf.eth.numOfEthPorts = ethLanCount;
    }

    omciConf.datapath.numOfDSQsPerUni =
      initNumOfDsQsPerUni(omciConf.eth.numOfEthPorts +
      omciConf.eth.numOfXtmUniPorts);

    /* Set the default dfltLanBrgName value if it is empty. */
    if ((omciConf.misc.dfltLanBrgName == NULL) ||
      strlen(omciConf.misc.dfltLanBrgName) == 0)
    {
#if defined(RDK_BUILD)
        omciMem_strrep(omciConf.misc.dfltLanBrgName,
          "brlan0");
#elif defined(BRCM_OPENWRT_BUILD)
        omciMem_strrep(omciConf.misc.dfltLanBrgName,
          "br-lan");
#else
        omciMem_strrep(omciConf.misc.dfltLanBrgName,
          DEFAULT_RG_BRIDGE_NAME);
#endif
    }

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
#ifdef ENABLE_PPTPETHUNI_AS_VEIP
    omciConf.eth.veipPptpUni0 = 1;
    omciConf.eth.veipMeId1 = OMCI_CARD_HOLDER_ETH_MEID;
    omciLog_notice("veipPptpUni0=%u, veipManagedEntityId1=%u",
      omciConf.eth.veipPptpUni0, omciConf.eth.veipMeId1);
#endif /* ENABLE_PPTPETHUNI_AS_VEIP */
#else /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
    omciConf.eth.numOfVeipPorts = 0;
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
}

/*****************************************************************************
*  FUNCTION:  owpal_conf_init
*  PURPOSE:   Initialize the settings in C structure format.
*  PARAMETERS:
*      cbFuncP - callback function for additional setting updates.
*      omciConfPP - pointer to the resulting settings.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_conf_init(OMCICONF_UPDT_CALLBACK cbFuncP, OmciSysConf **omciConfPP)
{
    UBOOL8 saveJsonAction = FALSE;
    int rc;
    BcmRet ret = BCMRET_SUCCESS;

    initConfDefault();

    /* Update with device/platform info. */
    updateConfByEnv();

    /* Additional initialization by OMCI SAL. */
    if (cbFuncP != NULL)
    {
        ret = cbFuncP(&omciConf);
    }

    rc = mkdir(OMCI_CONF_JSON_FILE_DIR, 0755);
    if ((rc < 0) && (errno != EEXIST))
    {
        omciLog_error("mkdir() failed, %s (%d)", strerror(errno), errno);
        return BCMRET_INTERNAL_ERROR;
    }

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    saveJsonAction = TRUE;
#else
    if (loadConfFromJson() != BCMRET_SUCCESS)
    {
        saveJsonAction = TRUE;
    }
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */

    if (saveJsonAction == TRUE)
    {
        ret = saveConfToJson();
    }

    if (omciConfPP != NULL)
    {
        *omciConfPP = &omciConf;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_conf_print
*  PURPOSE:   Print the settings.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_conf_print(void)
{
    char cmd[BUFLEN_128] = {0};
    char buf[BUFLEN_512] = {0};
    FILE *fp = NULL;

    omciPrintf("\n\nOMCI conf in JSON:\n");
    snprintf(cmd, sizeof(cmd), "cat %s", OMCI_CONF_JSON_FILE_PATH);

    /*
     * Let the calling process to read and print the "cat" command output.
     * This ensures orderly display of data when the output results from
     * both the calling process and the child process ("cat") are redirected.
     */
    if ((fp = popen(cmd, "r")) != NULL)
    {
        while (fgets(buf, sizeof(buf), fp) != NULL)
        {
            omciPrintf("%s", buf);
        }

        (void)pclose(fp);
    }

    omciPrintf("\n\nOMCI conf in C struct:\n");

    printConfAni();
    printConfEth();
    printConfMoca();
    printConfVoice();
    printConfOmci();
    printConfDatapath();
    printConfEqpt();
    printConfMcast();
    printConfMisc();
}
