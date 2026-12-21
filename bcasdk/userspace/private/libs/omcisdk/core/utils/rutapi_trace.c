/***********************************************************************
 *
 *  Copyright (c) 2017 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:omcid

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
*      OMCI Wrapper SAL API trace functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "owrut_defs.h"
#include "owrut_api.h"
#include "cms_actionlog.h"


/* ---- Private Constants and Types --------------------------------------- */

#define OMCI_TRACE_PREFIX_NAME    "omci"
#define OMCI_TRACE_IF_NAME_SIZE   16
#define OMCI_TRACE_FILE_NAME      "/var/omcisal.log"


/* ---- Macro API definitions --------------------------------------------- */

#if defined(ENABLE_OMCISAL)

/* Enable trace and map to OMCI trace API. */

#define RUTAPI_TRACE

#define __trace(cmd, fmt, arg...) \
  rutTrace(OMCI_DEBUG_MODULE_EXT, "salapi", fmt, ##arg)

#else

#define RUTAPI_TRACE_ONLY 1

//#define CC_OMCI_TRACE_DEFAULT_ON
#define CC_OMCI_TRACE_DEFAULT_PRINT_TO_FILE

#define __error(fmt, arg...) \
  fprintf(stderr, "ERROR[%s, %d]: " fmt, __FUNCTION__, __LINE__, ##arg)

#define __print(fmt, arg...) \
 do { \
         if (omciApiTraceEnable) \
         { \
             if (omciApiTracePrintToFile) \
             { \
                 FILE *fd = fopen(OMCI_TRACE_FILE_NAME, "a+"); \
                 if (fd == NULL) \
                 { \
                     __error("Could not open %s\n", OMCI_TRACE_FILE_NAME); \
                 } \
                 else \
                 { \
                     fprintf(fd, fmt, ##arg); \
                     fclose(fd); \
                 } \
             } \
             else \
             { \
                 fprintf(stdout, fmt, ##arg); \
             } \
        } \
        calLog_library(fmt, ##arg); \
    } while (0)

#define __trace(cmd, fmt, arg...) \
 do { \
      if (omciApiTraceEnable) \
      { \
          __print("["OMCI_TRACE_PREFIX_NAME " " #cmd "] " fmt, ##arg); \
      } \
    } while(0)

#endif


#define dummyFunc(argu, arg1...)

/*
 * RUTAPI_TRACE_ONLY: trace only.
 * RUTAPI_TRACE: trace and execution.
 * None: execution only.
 */
#if defined(RUTAPI_TRACE_ONLY)
#define _owtrace(func) func##Trace
#define _owsal(func) dummyFunc
#elif defined(RUTAPI_TRACE)
#define _owtrace(func) func##Trace
#define _owsal(func) owsal_##func
#else
#define _owtrace(func) dummyFunc
#define _owsal(func) owsal_##func
#endif


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

#if !(defined(ENABLE_OMCISAL))
#if defined(CC_OMCI_TRACE_DEFAULT_ON)
static int omciApiTraceEnable = 1;
#else
static int omciApiTraceEnable = 0;
#endif

#if defined(CC_OMCI_TRACE_DEFAULT_PRINT_TO_FILE)
static int omciApiTracePrintToFile = 1;
#else
static int omciApiTracePrintToFile = 0;
#endif
#endif /* ENABLE_OMCISAL */


/* ---- Functions --------------------------------------------------------- */

/* Trace functions. */

BcmRet owsal_initTrace(omciRutCxt *rutCxtP)
{
    __trace(owsal, "%s(%p)\n",
      "init",
      rutCxtP);
    return BCMRET_SUCCESS;
}

BcmRet owsal_exitTrace(void)
{
    __trace(owsal, "%s()\n",
      "exit");
    return BCMRET_SUCCESS;
}

BcmRet owsal_eventTrace(eOwSalEventType eventType,
  OwSalEventParams *eventParamsP)
{
    __trace(owsal, "%s(%d, %p)\n",
      "event",
      eventType, eventParamsP);
    return BCMRET_SUCCESS;
}

BcmRet owsal_actionTrace(eOwSalActionType actionType,
  OwSalActionParams *actionParamsP)
{
    __trace(owsal, "%s(%d, %p)\n",
      "action",
      actionType, actionParamsP);
    return BCMRET_SUCCESS;
}

BcmRet owsal_actionSwdlTrace(eOwSalActionSwdlType actionType,
  OmciSwImgId swId, OwSalActionSwdlParams *actionParamsP)
{
    __trace(owsal, "%s(%d, (%u,%u), %p)\n",
      "actionSwdl",
      actionType, swId.slotNo, swId.id, actionParamsP);
    return BCMRET_SUCCESS;
}

BcmRet owsal_getTrace(eOwSalGetType getType, OwSalResourceId *rcIdP,
  OwSalGetParams *getParamsP)
{
    __trace(owsal, "%s(%d, %p, %p)\n",
      "get",
      getType, rcIdP, getParamsP);
    return BCMRET_SUCCESS;
}

BcmRet owsal_updateGenTrace(eOwSalUpdateType updateType,
  OwSalResourceId *rcIdP, OwSalUpdateParams *updateParamsP)
{
    __trace(owsal, "%s(%d, %p, %p)\n",
      "update",
      updateType, rcIdP, updateParamsP);
    return BCMRET_SUCCESS;
}

BcmRet owsal_updateMcastTrace(eOwSalUpdateMcastType updateType,
  OwSalResourceId *rcIdP, OwSalUpdateMcastParams *updateParamsP)
{
    __trace(owsal, "%s(%d, %p, %p)\n",
      "updateMcast",
      updateType, rcIdP, updateParamsP);
    return BCMRET_SUCCESS;
}

BcmRet owsal_updateIpHostTrace(eOwSalUpdateIpHostType updateType,
  OwSalResourceId *rcIdP, OwSalUpdateIpHostParams *updateParamsP)
{
    __trace(owsal, "%s(%d, %p, %p)\n",
      "updateIpHost",
      updateType, rcIdP, updateParamsP);
    return BCMRET_SUCCESS;
}

BcmRet owsal_getVoiceTrace(eOwSalGetVoiceType getType,
  OwSalResourceId *rcIdP, OwSalGetVoiceParams *getParamsP)
{
    __trace(owsal, "%s(%d, %p, %p)\n",
      "getVoice",
      getType, rcIdP, getParamsP);
    return BCMRET_SUCCESS;
}

BcmRet owsal_updateVoiceTrace(eOwSalUpdateVoiceType updateType,
  OwSalResourceId *rcIdP, OwSalUpdateVoiceParams *updateParamsP)
{
    __trace(owsal, "%s(%d, %p, %p)\n",
      "updateVoice",
      updateType, rcIdP, updateParamsP);
    return BCMRET_SUCCESS;
}

/* API wrapper functions. */

BcmRet _owsal_init(omciRutCxt *rutCxtP)
{
#if defined(RUTAPI_TRACE_ONLY)
    return _owtrace(owsal_init)(rutCxtP);
#else
    _owtrace(owsal_init)(rutCxtP);
    return _owsal(init)(rutCxtP);
#endif /* RUTAPI_TRACE_ONLY */
}

BcmRet _owsal_exit(void)
{
#if defined(RUTAPI_TRACE_ONLY)
    return _owtrace(owsal_exit)();
#else
    _owtrace(owsal_exit)();
    return _owsal(exit)();
#endif /* RUTAPI_TRACE_ONLY */
}

BcmRet _owsal_event(eOwSalEventType eventType,
  OwSalEventParams *eventParamsP)
{
#if defined(RUTAPI_TRACE_ONLY)
    return _owtrace(owsal_event)(eventType, eventParamsP);
#else
    _owtrace(owsal_event)(eventType, eventParamsP);
    return _owsal(event)(eventType, eventParamsP);
#endif /* RUTAPI_TRACE_ONLY */
}

BcmRet _owsal_action(eOwSalActionType actionType,
  OwSalActionParams *actionParamsP)
{
#if defined(RUTAPI_TRACE_ONLY)
    return _owtrace(owsal_action)(actionType, actionParamsP);
#else
    _owtrace(owsal_action)(actionType, actionParamsP);
    return _owsal(action)(actionType, actionParamsP);
#endif /* RUTAPI_TRACE_ONLY */
}

BcmRet _owsal_actionSwdl(eOwSalActionSwdlType actionType,
  OmciSwImgId swId, OwSalActionSwdlParams *actionParamsP)
{
#if defined(RUTAPI_TRACE_ONLY)
    return _owtrace(owsal_actionSwdl)(actionType, swId, actionParamsP);
#else
    _owtrace(owsal_actionSwdl)(actionType, swId, actionParamsP);
    return _owsal(actionSwdl)(actionType, swId, actionParamsP);
#endif /* RUTAPI_TRACE_ONLY */
}

BcmRet _owsal_get(eOwSalGetType getType, OwSalResourceId *rcIdP,
  OwSalGetParams *getParamsP)
{
#if defined(RUTAPI_TRACE_ONLY)
    return _owtrace(owsal_get)(getType, rcIdP, getParamsP);
#else
    _owtrace(owsal_get)(getType, rcIdP, getParamsP);
    return _owsal(get)(getType, rcIdP, getParamsP);
#endif /* RUTAPI_TRACE_ONLY */
}

BcmRet _owsal_updateGen(eOwSalUpdateType updateType,
  OwSalResourceId *rcIdP, OwSalUpdateParams *updateParamsP)
{
#if defined(RUTAPI_TRACE_ONLY)
    return _owtrace(owsal_updateGen)(updateType, rcIdP, updateParamsP);
#else
    _owtrace(owsal_updateGen)(updateType, rcIdP, updateParamsP);
    return _owsal(updateGen)(updateType, rcIdP, updateParamsP);
#endif /* RUTAPI_TRACE_ONLY */
}

BcmRet _owsal_updateMcast(eOwSalUpdateMcastType updateType,
  OwSalResourceId *rcIdP, OwSalUpdateMcastParams *updateParamsP)
{
#if defined(RUTAPI_TRACE_ONLY)
    return _owtrace(owsal_updateMcast)(updateType, rcIdP, updateParamsP);
#else
    _owtrace(owsal_updateMcast)(updateType, rcIdP, updateParamsP);
    return _owsal(updateMcast)(updateType, rcIdP, updateParamsP);
#endif /* RUTAPI_TRACE_ONLY */
}

BcmRet _owsal_updateIpHost(eOwSalUpdateIpHostType updateType,
  OwSalResourceId *rcIdP, OwSalUpdateIpHostParams *updateParamsP)
{
#if defined(RUTAPI_TRACE_ONLY)
    return _owtrace(owsal_updateIpHost)(updateType, rcIdP, updateParamsP);
#else
    _owtrace(owsal_updateIpHost)(updateType, rcIdP, updateParamsP);
    return _owsal(updateIpHost)(updateType, rcIdP, updateParamsP);
#endif /* RUTAPI_TRACE_ONLY */
}

#ifdef DMP_X_ITU_ORG_VOICE_1

BcmRet _owsal_getVoice(eOwSalGetVoiceType getType,
  OwSalResourceId *rcIdP, OwSalGetVoiceParams *getParamsP)
{
#if defined(RUTAPI_TRACE_ONLY)
    return _owtrace(owsal_getVoice)(getType, rcIdP, getParamsP);
#else
    _owtrace(owsal_getVoice)(getType, rcIdP, getParamsP);
    return _owsal(getVoice)(getType, rcIdP, getParamsP);
#endif /* RUTAPI_TRACE_ONLY */
}

BcmRet _owsal_updateVoice(eOwSalUpdateVoiceType updateType,
  OwSalResourceId *rcIdP, OwSalUpdateVoiceParams *updateParamsP)
{
#if defined(RUTAPI_TRACE_ONLY)
    return _owtrace(owsal_updateVoice)(updateType, rcIdP, updateParamsP);
#else
    _owtrace(owsal_updateVoice)(updateType, rcIdP, updateParamsP);
    return _owsal(updateVoice)(updateType, rcIdP, updateParamsP);
#endif /* RUTAPI_TRACE_ONLY */
}

#endif /* DMP_X_ITU_ORG_VOICE_1 */
