/***********************************************************************
 *
 *
<:copyright-BRCM:2019:proprietary:standard

   Copyright (c) 2019 Broadcom
   All Rights Reserved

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
#ifndef __REMOTE_ZBUS_H__
#define __REMOTE_ZBUS_H__

#include "cms_mdm.h"
#include "bcm_retcodes.h"
#include "bcm_generic_hal_utils.h"
#include "cms_msg_pubsub.h"

#include "parray.h"
#include "pattrarray.h"
#include "sys_directory_ns.h"

#define REMOTE_CONFIG_READ_PSI 0
#define REMOTE_CONFIG_READ_MDM 1


BcmRet zbus_out_getNextObj(const char *genericPath,
                           UBOOL8 isMultiCompGetNext,
                           const InstanceIdStack *parentIidstack,
                           const InstanceIdStack *iidStack,
                           UINT32 flags,
                           char **pNextFullpath,
                           ParamArray **result);

BcmRet zbus_out_getAncestorObj(const char *ancestorGenericPath,
                               const char *decendentGenericPath,
                               InstanceIdStack *iidStack,
                               UINT32 flags,
                               ParamArray **result);

BcmRet zbus_out_addInstance(const char *fullpath, UINT32 flags, UINT32 *newInstance);
BcmRet zbus_out_delInstance(const char *fullpath, UINT32 flags);
BcmRet zbus_out_clearStatistics(const char *fullpath, UINT32 flags);
BcmRet zbus_out_getParamValues(const char **fullpathArray, UINT32 numEntries,
                               UBOOL8 nextLevelOnly, UINT32 flags,
                               ParamArray **result);

BcmRet zbus_out_setParamValues(ParamArray *pList, UINT32 flags);

BcmRet zbus_out_getParamNames(const char *fullPath,
                              UBOOL8 nextLevelOnly,
                              UINT32 flags,
                              ParamArray **result);

BcmRet zbus_out_getParamAttributes(const char **fullpathArray, UINT32 numEntries,
                                   UBOOL8 nextLevelOnly, UINT32 flags,
                                   ParamAttrArray **result);
BcmRet zbus_out_setParamAttributes(const ParamAttrArray *pList);
BcmRet zbus_out_saveConfig(void);
BcmRet zbus_out_invalidateConfig(void);
BcmRet zbus_out_readConfig(char **buf, UINT32 type);
BcmRet zbus_out_writeConfig(const char *buf);
BcmRet zbus_out_validateConfig(const char *buf);
BcmRet zbus_out_clearAllParamValueChanges(void);
BcmRet zbus_out_getNumberOfParamValueChanges(UINT32 *num);
BcmRet zbus_out_getChangedParams(char **componentStringOfChangedParams);

#endif
