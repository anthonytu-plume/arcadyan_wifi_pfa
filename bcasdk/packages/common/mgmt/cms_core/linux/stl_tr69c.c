/***********************************************************************
 *
 *  Copyright (c) 2007  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:standard 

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


#ifdef DMP_BASELINE_1

#include "cms.h"
#include "cms_msg.h"
#include "cms_util.h"
#include "cms_qdm.h"
#include "rcl.h"
#include "rut_wan.h"
#include "rut_network.h"


CmsRet stl_managementServerObject(_ManagementServerObject *obj, const InstanceIdStack *iidStack __attribute__((unused)))
{
   char dateTimeBuf[BUFLEN_64];
   CmsRet ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;

   /*
    * parameterKey should be updated by tr69c during protocol processing.
    * Handler function does not need to generate it or do anything with it.
    */


   /*
    * Set informtime to 0.  Does this get updated somewhere else?
    */
   cmsTms_getXSIDateTime(0, dateTimeBuf, sizeof(dateTimeBuf));
   CMSMEM_REPLACE_STRING_FLAGS(obj->periodicInformTime, dateTimeBuf, mdmLibCtx.allocFlags);
   if (obj->periodicInformTime == NULL)
   {
      cmsLog_error("insufficient memory to strdup");
      return CMSRET_RESOURCE_EXCEEDED;
   }
   else
   {
      ret = CMSRET_SUCCESS;
   }

   return ret;
}


CmsRet stl_manageableDeviceObject(_ManageableDeviceObject *obj __attribute__((unused)), const InstanceIdStack *iidStack __attribute__((unused)))
{
   /* DONE.  This handler function does not need to do anything. */
   return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE 
CmsRet stl_autonXferCompletePolicyObject(_AutonXferCompletePolicyObject *obj __attribute__((unused)), 
                                         const InstanceIdStack *iidStack __attribute__((unused)))
{
   return (CMSRET_SUCCESS);
}

#endif /* SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE */

#ifdef DMP_DUSTATECHNGCOMPLPOLICY_1
CmsRet stl_dUStateChangeComplPolicyObject(_DUStateChangeComplPolicyObject *obj __attribute__((unused)), 
                                          const InstanceIdStack *iidStack __attribute__((unused)))
{
   return (CMSRET_SUCCESS);
}
#endif /* DMP_DUSTATECHNGCOMPLPOLICY_1 */

#endif  /* DMP_BASELINE_1 */

