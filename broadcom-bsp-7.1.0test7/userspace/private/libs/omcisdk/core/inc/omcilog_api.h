/***********************************************************************
 *
 *  Copyright (c) 2021 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2021:proprietary:omcid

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
*      OMCI header file for logging macros.
*
*****************************************************************************/

#ifndef _OMCILOG_API_H_
#define _OMCILOG_API_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcicmn_defs.h"
#include "bcm_ulog.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define omciLog_error   bcmuLog_error
#define omciLog_notice  bcmuLog_notice
#define omciLog_debug   bcmuLog_debug

#define omciAssert(cond, fmt, arg...) \
  do { \
      if (!(cond)) \
      { \
          omciLog_error(fmt, ##arg); \
      } \
  } while (0)

/* Goto _out on condition, log at error level with message. */
#define gotoOutOnCondLogErr(_cond, _msg, _out) \
  do { \
      if (_cond) \
      { \
          omciLog_error("%s", (_msg)); \
          goto _out; \
      } \
  } while (0)

/*
 * Goto _out on condition, log at error level with message, variable name
 * and value.
 */
#define gotoOutOnCondLogErrNameVal(_cond, _msg, _name, _val, _out) \
  do { \
      if (_cond) \
      { \
          omciLog_error("%s, %s=%u", (_msg), (_name), (UINT32)(_val)); \
          goto _out; \
      } \
  } while (0)

#define gotoOutOnCondLogErrNameStrVal(_cond, _msg, _name, _val, _out) \
  do { \
      if (_cond) \
      { \
          omciLog_error("%s, %s=%s", (_msg), (_name), (const char *)(_val)); \
          goto _out; \
      } \
  } while (0)

/*
 * Goto _out on condition, log at debug level with message, variable name
 * and value.
 */
#define gotoOutOnCondLogDbgNameVal(_cond, _msg, _name, _val, _out) \
  do { \
      if (_cond) \
      { \
          omciLog_debug("%s, %s=%u", (_msg), (_name), (UINT32)(_val)); \
          goto _out; \
      } \
  } while (0)

/*
 * Goto _out on condition, log at error level with message, variable name
 * and value, and ret.
 */
#define gotoOutOnCondLogErrNameValRc(_cond, _msg, _name, _val, _ret, _out) \
  do { \
      if (_cond) \
      { \
          omciLog_error("%s, %s=%u, ret=%d", (_msg), (_name), (UINT32)(_val), \
            (int)(_ret)); \
          goto _out; \
      } \
  } while (0)

/*
 * Goto _out on error, log at error level with message, variable name
 * and value, and ret.
 */
#define gotoOutOnErrLogErrNameValRc(_msg, _name, _val, _ret, _out) \
  do { \
      CmsRet _rc = (CmsRet)(_ret); \
      if (_rc != CMSRET_SUCCESS) \
      { \
          omciLog_error("%s, %s=%u, ret=%d", (_msg), (_name), (UINT32)(_val), \
            (int)_rc); \
          goto _out; \
      } \
  } while (0)

#define gotoOutOnErrLogErrNameStrValRc(_msg, _name, _val, _ret, _out) \
  do { \
      CmsRet _rc = (CmsRet)(_ret); \
      if (_rc != CMSRET_SUCCESS) \
      { \
          omciLog_error("%s, %s=%s, ret=%d", (_msg), (_name), \
            (const char *)(_val), (int)_rc); \
          goto _out; \
      } \
  } while (0)

/* Goto _out on condition, log at error level with message, OMCI oidMeId. */
#define gotoOutOnCondLogErrMsgMeKey(_cond, _msg, _oid, _meId, _out) \
  do { \
      if (_cond) \
      { \
          omciLog_error("%s, oidMeId(%u,%u)", (_msg), (UINT32)(_oid), \
            (UINT32)(_meId)); \
          goto _out; \
      } \
  } while (0)

/*
 * Goto _out on error, log at error level with message, OMCI oidMeId,
 * and ret.
 */
#define gotoOutOnErrMeKey(_msg, _oid, _meId, _ret, _out) \
  do { \
      CmsRet _rc = (CmsRet)(_ret); \
      if (_rc != CMSRET_SUCCESS) \
      { \
          omciLog_error("%s, oidMeId(%u,%u), ret=%d", (_msg), (UINT32)(_oid), \
            (UINT32)(_meId), (int)_rc); \
          goto _out; \
      } \
  } while (0)

/*
 * Return on condition, log at error level with variable name and value,
 * and ret.
 */
#define retOnCondLogErrNameValRc(_cond, _name, _val, _ret) \
  do { \
      if (_cond) \
      { \
          CmsRet _rc = (CmsRet)(_ret); \
          omciLog_error("%s=%u, ret=%d", (_name), (UINT32)(_val), (int)_rc); \
          return _rc; \
      } \
  } while (0)

/* Return on condition, log at error level with msg and ret. */
#define retOnCondLogErrMsgRc(_cond, _msg, _ret) \
  do { \
      if (_cond) \
      { \
          CmsRet _rc = (CmsRet)(_ret); \
          omciLog_error("%s, ret=%d", (_msg), (int)_rc); \
          return _rc; \
      } \
  } while (0)

/*
 * Return on condition, log at debug level with variable name and value,
 * and ret.
 */
#define retOnCondLogDbgNameValRc(_cond, _name, _val, _ret) \
  do { \
      if (_cond) \
      { \
          CmsRet _rc = (CmsRet)(_ret); \
          omciLog_debug("%s=%u, ret=%d", (_name), (UINT32)(_val), (int)_rc); \
          return _rc; \
      } \
  } while (0)

/*
 * Return on condition, log at error level with message, variable name
 * and value, and ret.
 */
#define retOnCondLogErrMsgNameValRc(_cond, _msg, _name, _val, _ret) \
  do { \
      if (_cond) \
      { \
          CmsRet _rc = (CmsRet)(_ret); \
          omciLog_error("%s, %s=%u, ret=%d", (_msg), (_name), (UINT32)(_val), \
            (int)_rc); \
          return _rc; \
      } \
  } while (0)

/*
 * Return on condition, log at debug level with message, variable name
 * and value, and ret.
 */
#define retOnCondLogDbgMsgNameValRc(_cond, _msg, _name, _val, _ret) \
  do { \
      if (_cond) \
      { \
          CmsRet _rc = (CmsRet)(_ret); \
          omciLog_debug("%s, %s=%u, ret=%d", (_msg), (_name), (UINT32)(_val), \
            (int)_rc); \
          return _rc; \
      } \
  } while (0)

/*
 * Return on condition, log at error level with message, variable name
 * and value.
 */
#define retOnCondLogErrMsgNameVal(_cond, _msg, _name, _val) \
  do { \
      if (_cond) \
      { \
          omciLog_error("%s, %s=%u", (_msg), (_name), (UINT32)(_val)); \
          return; \
      } \
  } while (0)

/*
 * Return on condition, log at debug level with message, variable name
 * and value, and ret.
 */
#define retOnCondLogDbgMsgNameVal(_cond, _msg, _name, _val) \
  do { \
      if (_cond) \
      { \
          omciLog_debug("%s, %s=%u", (_msg), (_name), (UINT32)(_val)); \
          return; \
      } \
  } while (0)

/*
 * Return on condition, log at error level with message, OMCI oidMeId,
 * and ret.
 */
#define retOnCondLogErrMsgMeKeyRc(_cond, _msg, _oid, _meId, _ret) \
  do { \
      if (_cond) \
      { \
          CmsRet _rc = (CmsRet)(_ret); \
          omciLog_error("%s, oidMeId(%u,%u), ret=%d", (_msg), (UINT32)(_oid), \
            (UINT32)(_meId), (int)_rc); \
          return _rc; \
      } \
  } while (0)

/* Return on error, log at error level with message, OMCI oidMeId, and ret. */
#define retOnErrMeKey(_msg, _oid, _meId, _ret) \
  do { \
      CmsRet _rc = (CmsRet)(_ret); \
      if (_rc != CMSRET_SUCCESS) \
      { \
          omciLog_error("%s, (%u,%u), ret=%d", (_msg), (UINT32)(_oid), \
            (UINT32)(_meId), (int)_rc); \
          return _rc; \
      } \
  } while (0)

/* Log at error level with OMCI ME id, and ret. */
#define omciLogMeIdOnErr(_meId, _ret) \
  do { \
      CmsRet _rc = (CmsRet)(_ret); \
      if ((_rc != CMSRET_SUCCESS) && \
        (_rc != CMSRET_SUCCESS_OBJECT_UNCHANGED)) \
      { \
          omciLog_error("meId=%u, ret=%d", (UINT32)(_meId), (int)_rc); \
      } \
  } while (0)

/* Log at error level with message, OMCI ME id, and ret. */
#define omciLogMeIdMsgOnErr(_msg, _meId, _ret) \
  do { \
      CmsRet _rc = (CmsRet)(_ret); \
      if (_rc != CMSRET_SUCCESS) \
      { \
          omciLog_error("%s, meId=%u, ret=%d", (_msg), (UINT32)(_meId), \
            (int)_rc); \
      } \
  } while (0)

/* Log at error level with message, and ret. */
#define omciLogOnErr(_msg, _ret) \
  do { \
      CmsRet _rc = (CmsRet)(_ret); \
      if (_rc != CMSRET_SUCCESS) \
      { \
          omciLog_error("%s, ret=%d", (_msg), (int)_rc); \
      } \
  } while (0)

/* Log at debug level with message, and ret. */
#define omciDebugLogOnErr(_msg, _ret) \
  do { \
      CmsRet _rc = (CmsRet)(_ret); \
      if (_rc != CMSRET_SUCCESS) \
      { \
          omciLog_debug("%s, ret=%d", (_msg), (int)_rc); \
      } \
  } while (0)


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCILOG_API_H_ */
