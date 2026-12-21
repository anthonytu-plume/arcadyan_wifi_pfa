/***********************************************************************
 *
 *  Copyright (c) 2024  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:standard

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
 
#ifdef DMP_DEVICE2_BASELINE_1

#ifdef DMP_DEVICE2_FAST_1

#include "cms.h"
#include "cms_mdm.h"
#include "cms_obj.h"
#include "cms_qdm.h"
#include "cms_util.h"
#include "qdm_dsl.h"
#include "AdslMibDef.h"
#include "devctl_adsl.h"


void qdmFast_cfgProfileInit_dev2(adslCfgProfile * pAdslCfg, unsigned char lineId)
{
   Dev2FastLineObject *pFastLineObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   UBOOL8 found = FALSE;

   while (!found && (cmsObj_getNext(MDMOID_DEV2_FAST_LINE, &iidStack, (void **) &pFastLineObj) == CMSRET_SUCCESS))
   {
      if (pFastLineObj->X_BROADCOM_COM_BondingLineNumber == lineId)
      {
         found = TRUE;
         break;
      }
      cmsObj_free((void **) &pFastLineObj);
   }
   if (!found)
   {
      return;
   }
   if(!pFastLineObj->X_BROADCOM_COM_FAST_106a)
   {
      pAdslCfg->vdslParam |= kGfastProfile106aDisable;
   }
   if(!pFastLineObj->X_BROADCOM_COM_FAST_212a)
   {
      pAdslCfg->vdslParam |= kGfastProfile212aDisable;
   }
   if(!pFastLineObj->X_BROADCOM_COM_FAST_106b)
   {
      pAdslCfg->vdslParam |= kGfastProfile106bDisable;
   }
   if(!pFastLineObj->X_BROADCOM_COM_FAST_106c)
   {
      pAdslCfg->vdslParam |= kGfastProfile106cDisable;
   }
   if(!pFastLineObj->X_BROADCOM_COM_FAST_212c)
   {
      pAdslCfg->vdslParam |= kGfastProfile212cDisable;
   }
#ifdef CONFIG_MGFAST_SUPPORT
   if(!pFastLineObj->X_BROADCOM_COM_FAST_P424a)
   {
      pAdslCfg->vdslParam1 |= (kMgfastProfileP424aDisable >> 16);
   }
   if(!pFastLineObj->X_BROADCOM_COM_FAST_P424d)
   {
      pAdslCfg->vdslParam1 |= (kMgfastProfileP424dDisable >> 16);
   }
   if(!pFastLineObj->X_BROADCOM_COM_FAST_Q424c)
   {
      pAdslCfg->vdslParam1 |= (kMgfastProfileQ424cDisable >> 16);
   }
   if(!pFastLineObj->X_BROADCOM_COM_FAST_Q424d)
   {
      pAdslCfg->vdslParam1 |= (kMgfastProfileQ424dDisable >> 16);
   }
   if(!pFastLineObj->X_BROADCOM_COM_FAST_P424amp)
   {
      pAdslCfg->vdslParam1 |= (kMgfastProfileP424ampDisable >> 16);
   }
   if(!pFastLineObj->X_BROADCOM_COM_FAST_P424dmp)
   {
      pAdslCfg->vdslParam1 |= (kMgfastProfileP424dmpDisable >> 16);
   }
   if(!pFastLineObj->X_BROADCOM_COM_FAST_Q424cmp)
   {
      pAdslCfg->vdslParam1 |= (kMgfastProfileQ424cmpDisable >> 16);
   }
   if(!pFastLineObj->X_BROADCOM_COM_FAST_Q424dmp)
   {
      pAdslCfg->vdslParam1 |= (kMgfastProfileQ424dmpDisable >> 16);
   }
#endif
   cmsObj_free((void **) &pFastLineObj);
}

void qdmFast_intfCfgInit_dev2(const adslCfgProfile *pAdslCfg, Dev2FastLineObject *pFastLineObj)
{
   pFastLineObj->X_BROADCOM_COM_FAST_106a = ((pAdslCfg->vdslParam & kGfastProfile106aDisable) == 0);
   pFastLineObj->X_BROADCOM_COM_FAST_212a = ((pAdslCfg->vdslParam & kGfastProfile212aDisable) == 0);
   pFastLineObj->X_BROADCOM_COM_FAST_106b = ((pAdslCfg->vdslParam & kGfastProfile106bDisable) == 0);
   pFastLineObj->X_BROADCOM_COM_FAST_106c = ((pAdslCfg->vdslParam & kGfastProfile106cDisable) == 0);
   pFastLineObj->X_BROADCOM_COM_FAST_212c = ((pAdslCfg->vdslParam & kGfastProfile212cDisable) == 0);
#ifdef CONFIG_MGFAST_SUPPORT
   {
   int vdslParam1 = (pAdslCfg->vdslParam1 << 16);
   pFastLineObj->X_BROADCOM_COM_FAST_P424a = ((vdslParam1 & kMgfastProfileP424aDisable) == 0);
   pFastLineObj->X_BROADCOM_COM_FAST_P424d = ((vdslParam1 & kMgfastProfileP424dDisable) == 0);
   pFastLineObj->X_BROADCOM_COM_FAST_Q424c = ((vdslParam1 & kMgfastProfileQ424cDisable) == 0);
   pFastLineObj->X_BROADCOM_COM_FAST_Q424d = ((vdslParam1 & kMgfastProfileQ424dDisable) == 0);
   pFastLineObj->X_BROADCOM_COM_FAST_P424amp = ((vdslParam1 & kMgfastProfileP424ampDisable) == 0);
   pFastLineObj->X_BROADCOM_COM_FAST_P424dmp = ((vdslParam1 & kMgfastProfileP424dmpDisable) == 0);
   pFastLineObj->X_BROADCOM_COM_FAST_Q424cmp = ((vdslParam1 & kMgfastProfileQ424cmpDisable) == 0);
   pFastLineObj->X_BROADCOM_COM_FAST_Q424dmp = ((vdslParam1 & kMgfastProfileQ424dmpDisable) == 0);
   }
#endif
}




#endif /* DMP_DEVICE2_FAST_1 */

#endif /* DMP_DEVICE2_BASELINE_1 */

