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

#include "cms_util.h"
#include "cms_core.h"
#include "rut_util.h"
#include "rut_diag.h"
#include "mdm.h"

#ifdef DMP_X_BROADCOM_COM_ETHERNETOAM_1
#include <sys/stat.h>
#include "prctl.h"
#include "odl.h"
#include "genutil_validate.h"
#endif


#ifdef DMP_ADSLWAN_1

#include "devctl_atm.h"

CmsRet rutDiag_runAtmOamLoopbackTest(int type, void *new,
                                   const void *curr __attribute__((unused)),
                                   const InstanceIdStack *iidStack)
{
   WanDslLinkCfgObject *dslLinkCfg=NULL;
   CmsRet ret = CMSRET_INVALID_ARGUMENTS;
   SINT32 vpi, vci, port;
   ATM_VCC_ADDR vccAddr;
   ATMDRV_OAM_LOOPBACK results;

   WanAtm5LoopbackDiagObject *newObj = (WanAtm5LoopbackDiagObject*)new;
   //WanAtm5LoopbackDiagObject *currObj = (WanAtm5LoopbackDiagObject*)curr;


   /*
    * Now we must be dealing with runtime modification of this object.
    * Check for error conditions first.
    */
   /*if ((cmsUtl_strcmp(newObj->diagnosticsState, MDMVS_REQUESTED) == 0) &&
       (cmsUtl_strcmp(currObj->diagnosticsState, MDMVS_REQUESTED) == 0))
   {
      cmsLog_debug("Cannot start OAM Loopback on while it is currently running.");
      return CMSRET_INVALID_ARGUMENTS;
   }*/

   if (cmsUtl_strcmp(newObj->diagnosticsState,MDMVS_REQUESTED) == 0)
   {
      cmsLog_debug("newObj->diagnosticsState %s, repetitions %d, timeout %d",
                   newObj->diagnosticsState,(int)newObj->numberOfRepetitions,
                   newObj->timeout);


      /* Get the VPI/VCI info */
      if ( cmsObj_get(MDMOID_WAN_DSL_LINK_CFG, iidStack, 0, (void **) &dslLinkCfg) == CMSRET_SUCCESS )
      {
         port = dslLinkCfg->X_BROADCOM_COM_ATMInterfaceId;
         cmsUtl_atmVpiVciStrToNum(dslLinkCfg->destinationAddress, &vpi, &vci);
         cmsObj_free((void **) &dslLinkCfg);


         vccAddr.ulInterfaceId = port;
         vccAddr.usVpi = vpi;
         if (type == OAM_F4_LB_SEGMENT_TYPE)
         {
            vccAddr.usVci = VCI_OAM_F4_SEGMENT;
         }

         else if (type == OAM_F4_LB_END_TO_END_TYPE)
         {
            vccAddr.usVci = VCI_OAM_F4_END_TO_END;
         }
         else
         {
            vccAddr.usVci = vci;
         }

         ret = devCtl_atmSendOamLoopbackTest(type,&vccAddr,newObj->numberOfRepetitions,
                                             newObj->timeout, &results);

         /* Assuming we only do OAM loopback test with very small iteration (1);
          * we are blocking and waiting for the test result, update MDM immediately.
          * However, if when bigger number of repetition of OAM loopback test is required,
          * we would need to keep the result at the ATM driver level; periodically wakeUpMonitor
          * SSK which then calls the driver to get the current OAM test result, and then update
          * the MDM.   We cannot just block here and wait for results.
          */

         REPLACE_STRING_IF_NOT_EQUAL_FLAGS(newObj->diagnosticsState,MDMVS_COMPLETE, mdmLibCtx.allocFlags);
         newObj->successCount = results.received;
         newObj->failureCount = (results.sent - results.received);
         newObj->averageResponseTime = results.avgResponseTime;
         newObj->minimumResponseTime = results.minResponseTime;
         newObj->maximumResponseTime = results.maxResponseTime;

         if (mdmLibCtx.eid == EID_TR69C)
         {
            CmsMsgHeader msg = EMPTY_MSG_HEADER;
            msg.type = CMS_MSG_DIAG;
            msg.src =  EID_SMD;
            msg.dst = mdmLibCtx.eid;

            msg.flags_event = 1;
            if (cmsMsg_send(mdmLibCtx.msgHandle, &msg) != CMSRET_SUCCESS)
            {
               cmsLog_error("could not send out CMS_MSG_DIAG event msg");
            }
            else
            {
               cmsLog_debug("Send out CMS_MSG_DIAG event msg.");
            }
         }/* send msg_diag if tr69c initiated this test */
      } /* dslLinkCfg */
   } /* requested */
   else
   {
      /* don't do anything if not requested */
      ret = CMSRET_SUCCESS;
   }
   return (ret);

}

#endif  /* DMP_ADSLWAN_1 */


#ifdef DMP_X_BROADCOM_COM_ETHERNETOAM_1
/* Ethernet OAM uses the user-space ethoam suite. */

void rutEthOam_setService(UBOOL8 enabled, const char* ifname)
{
   char cmd[BUFLEN_1024] = {0};
   char configCmd[BUFLEN_1024] = {0};
   char ifNameBuf[BUFLEN_64] = {0};
   FILE *f = NULL;
   struct stat st;

   f = fopen(ETHOAM_CONFIG_FILE, "r");
   if (f != NULL)
   {
      if (fstat(fileno(f), &st) != 0 || !S_ISREG(st.st_mode) ||
          st.st_uid != 0 || (st.st_mode & (S_IWGRP | S_IWOTH)) != 0)
      {
         cmsLog_error("reject %s: not root-owned regular file with safe perms", ETHOAM_CONFIG_FILE);
         fclose(f);
         return;
      }
      if (fgets(configCmd, BUFLEN_1024, f) != NULL)
      {
         /* To avoid OAM service disruption when DSL interface link down/up, check the interface. */
         if(ifname)
         {
            snprintf(ifNameBuf, sizeof(ifNameBuf), "-i %s", ifname);
            if(strstr(configCmd, ifNameBuf) == NULL)
            {
               fclose(f);
               return;
            }
         }
      }
      fclose(f);
   }

   snprintf(cmd, sizeof(cmd), "%s 3ah stop", ETHOAM_CTL_BIN);
   rut_doSystemAction( __FUNCTION__, cmd);

   snprintf(cmd, sizeof(cmd), "%s 1731 stop", ETHOAM_CTL_BIN);
   rut_doSystemAction( __FUNCTION__, cmd);

   snprintf(cmd, sizeof(cmd), "%s 1ag stop", ETHOAM_CTL_BIN);
   rut_doSystemAction( __FUNCTION__, cmd);

   if(enabled && (configCmd[0] != '\0'))
   {
      rut_doSystemAction( __FUNCTION__, configCmd);
   }
   return;
}

static void rutEthOam_prepare3ahCmd(const Ieee8023ahCfgObject *ieee8023ahCfg, char *cmd3ah, UINT32 cmd3ahLen)
{
   char ifNameBuf[BUFLEN_32];
   char oamIdBuf[BUFLEN_32];
   char variableRetrievalBuf[BUFLEN_32];
   char linkEventsBuf[BUFLEN_32];
   char remoteLoopbackBuf[BUFLEN_32];
   char activeModeBuf[BUFLEN_32];
   char autoEventBuf[BUFLEN_32];

   cmd3ah[0] = ifNameBuf[0] = oamIdBuf[0] = variableRetrievalBuf[0] = '\0';
   linkEventsBuf[0] = remoteLoopbackBuf[0] = activeModeBuf[0] = autoEventBuf[0] = '\0';

   if (ieee8023ahCfg == NULL || !ieee8023ahCfg->enabled)
   {
      return;
   }

   if (ieee8023ahCfg->ifName && !genutil_validateIfname(ieee8023ahCfg->ifName))
   {
      cmsLog_error("invalid ieee8023ahCfg->ifName");
      return;
   }

   if(ieee8023ahCfg->ifName)
   {
      snprintf(ifNameBuf, sizeof(ifNameBuf)," -i %s", ieee8023ahCfg->ifName);
   }
   snprintf(oamIdBuf, sizeof(oamIdBuf), " -m %d", ieee8023ahCfg->oamId);
   if(ieee8023ahCfg->variableRetrievalEnabled)
   {
      snprintf(variableRetrievalBuf, sizeof(variableRetrievalBuf), "+vr");
   }
   if(ieee8023ahCfg->linkEventsEnabled)
   {
      snprintf(linkEventsBuf, sizeof(linkEventsBuf), "+le");
   }
   if(ieee8023ahCfg->remoteLoopbackEnabled)
   {
      snprintf(remoteLoopbackBuf, sizeof(remoteLoopbackBuf), "+lb");
   }
   if(ieee8023ahCfg->activeModeEnabled)
   {
      snprintf(activeModeBuf, sizeof(activeModeBuf), "+ac");
   }
   if(ieee8023ahCfg->autoEventEnabled)
   {
      snprintf(autoEventBuf, sizeof(autoEventBuf), " -e");
   }
   if((variableRetrievalBuf[0] != '\0') || (linkEventsBuf[0] != '\0') ||
      (remoteLoopbackBuf[0] != '\0') || (activeModeBuf[0] != '\0'))
   {
      snprintf(cmd3ah, cmd3ahLen, "3ah start%s%s%s -f %s%s%s%s",
         ifNameBuf, oamIdBuf, autoEventBuf,
         variableRetrievalBuf, linkEventsBuf, remoteLoopbackBuf, activeModeBuf);
   }
   else
   {
      /* No OAM feature flag selected: omit -f rather than emit a bare "-f"
       * with no value.  ethoamctl would take it as --follow and never
       * return, which blocks the caller. */
      snprintf(cmd3ah, cmd3ahLen, "3ah start%s%s%s",
         ifNameBuf, oamIdBuf, autoEventBuf);
   }
}

static void rutEthOam_prepare1agCmd(const Ieee8021agCfgObject *ieee8021agCfg, char *cmd1ag, UINT32 cmd1agLen)
{
   InstanceIdStack localMepIidStack;
   LocalMepObject *localMep = NULL;
   InstanceIdStack remoteMepIidStack;
   RemoteMepObject *remoteMep = NULL;
   UBOOL8 enbl1731 = FALSE;
   char mdIdBuf[BUFLEN_32];
   char mdLvlBuf[BUFLEN_32];
   char maIdBuf[BUFLEN_32];
   char megIdBuf[BUFLEN_32];
   char ccmIntervalBuf[BUFLEN_32];
   char locIntfBuf[BUFLEN_32];
   char locMepIdBuf[BUFLEN_32];
   char locVlanIdBuf[BUFLEN_32];
   char locCcmEnblBuf[BUFLEN_64];
   char remMepIdBuf[BUFLEN_32];
   CmsRet ret = CMSRET_SUCCESS;

   cmd1ag[0] = mdIdBuf[0] = mdLvlBuf[0] = ccmIntervalBuf[0] = locIntfBuf[0] = '\0';
   locMepIdBuf[0] = locVlanIdBuf[0] = locCcmEnblBuf[0] = remMepIdBuf[0] = '\0';
   maIdBuf[0] = megIdBuf[0] = '\0';

   if (ieee8021agCfg == NULL || !ieee8021agCfg->enabled)
   {
      return;
   }

   enbl1731 = ieee8021agCfg->Y1731Enabled;
   if ((ieee8021agCfg->mdId && !genutil_validateCmdArg(ieee8021agCfg->mdId)) ||
       (!enbl1731 && ieee8021agCfg->maId && !genutil_validateCmdArg(ieee8021agCfg->maId)))
   {
      cmsLog_error("invalid ieee8021agCfg mdId/maId");
      return;
   }

   if(ieee8021agCfg->mdId)
   {
      snprintf(mdIdBuf, sizeof(mdIdBuf)," -d %s", ieee8021agCfg->mdId);
      snprintf(megIdBuf, sizeof(megIdBuf)," -a %s", ieee8021agCfg->mdId);
   }
   snprintf(mdLvlBuf, sizeof(mdLvlBuf), " -l %d", ieee8021agCfg->mdLevel);
   if(ieee8021agCfg->maId)
   {
      snprintf(maIdBuf, sizeof(maIdBuf)," -a %s", ieee8021agCfg->maId);
   }
   snprintf(ccmIntervalBuf, sizeof(ccmIntervalBuf), " -t %d", ieee8021agCfg->ccmInterval);

   /* MDMOID_LOCAL_MEP */
   INIT_INSTANCE_ID_STACK(&localMepIidStack);
   if ((ret = cmsObj_getNext(MDMOID_LOCAL_MEP, &localMepIidStack, (void **)&localMep)) != CMSRET_SUCCESS)
   {
      //cmsLog_error("cmsObj_getNext <MDMOID_LOCAL_MEP> returns error. ret=%d", ret);
      return;
   }
   if (localMep->ifName && !genutil_validateIfname(localMep->ifName))
   {
      cmsLog_error("invalid localMep->ifName");
      cmsObj_free((void **) &localMep);
      return;
   }
   if(localMep->ifName)
   {
      snprintf(locIntfBuf, sizeof(locIntfBuf), " -i %s", localMep->ifName);
   }
   snprintf(locMepIdBuf, sizeof(locMepIdBuf), " -m %d", localMep->mepId);
   if(localMep->vlanId > 0)
   {
      snprintf(locVlanIdBuf, sizeof(locVlanIdBuf), " -v %d", localMep->vlanId);
   }
   if(localMep->ccmEnabled)
   {
      snprintf(locCcmEnblBuf, sizeof(locCcmEnblBuf), " -s ccm%s", ccmIntervalBuf);
   }
   cmsObj_free((void **) &localMep);

   /* MDMOID_REMOTE_MEP */
   INIT_INSTANCE_ID_STACK(&remoteMepIidStack);
   if ((ret = cmsObj_getNext(MDMOID_REMOTE_MEP, &remoteMepIidStack, (void **)&remoteMep)) != CMSRET_SUCCESS)
   {
      //cmsLog_error("cmsObj_getNext <MDMOID_REMOTE_MEP> returns error. ret=%d", ret);
      return;
   }
   if(remoteMep->mepId > 0)
   {
      snprintf(remMepIdBuf, sizeof(remMepIdBuf), " -r %d", remoteMep->mepId);
   }
   cmsObj_free((void **) &remoteMep);

   if(enbl1731)
   {
      snprintf(cmd1ag, cmd1agLen, "1731 start%s%s%s%s%s%s%s",
         locIntfBuf, megIdBuf, mdLvlBuf, locMepIdBuf,
         locVlanIdBuf, locCcmEnblBuf, remMepIdBuf);
   }
   else
   {
      snprintf(cmd1ag, cmd1agLen, "1ag start%s%s%s%s%s%s%s%s",
         locIntfBuf, mdIdBuf, mdLvlBuf, maIdBuf, locMepIdBuf,
         locVlanIdBuf, locCcmEnblBuf, remMepIdBuf);
   }
}

void rutEthOam_prepareConfig()
{
   InstanceIdStack ieee8023ahCfgIidStack;
   Ieee8023ahCfgObject *ieee8023ahCfg = NULL;
   InstanceIdStack ieee8021agCfgIidStack;
   Ieee8021agCfgObject *ieee8021agCfg = NULL;
   char cmd3ah[BUFLEN_256];
   char cmd1ag[BUFLEN_512];
   FILE *confFile = NULL;
   char cmd[BUFLEN_1024];
   CmsRet ret = CMSRET_SUCCESS;

   cmd3ah[0] = '\0';
   cmd1ag[0] = '\0';

   /* MDMOID_IEEE8023AH_CFG */
   INIT_INSTANCE_ID_STACK(&ieee8023ahCfgIidStack);
   if ((ret = cmsObj_get(MDMOID_IEEE8023AH_CFG, &ieee8023ahCfgIidStack, 0, (void **)&ieee8023ahCfg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsObj_get <MDMOID_IEEE8023AH_CFG> returns error. ret=%d", ret);
   }
   else
   {
      rutEthOam_prepare3ahCmd(ieee8023ahCfg, cmd3ah, sizeof(cmd3ah));
      cmsObj_free((void **) &ieee8023ahCfg);
   }

   /* MDMOID_IEEE8021AG_CFG */
   INIT_INSTANCE_ID_STACK(&ieee8021agCfgIidStack);
   if ((ret = cmsObj_get(MDMOID_IEEE8021AG_CFG, &ieee8021agCfgIidStack, 0, (void **)&ieee8021agCfg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsObj_get <MDMOID_IEEE8021AG_CFG> returns error. ret=%d", ret);
   }
   else
   {
      rutEthOam_prepare1agCmd(ieee8021agCfg, cmd1ag, sizeof(cmd1ag));
      cmsObj_free((void **) &ieee8021agCfg);
   }

   if((cmd3ah[0] != '\0') || (cmd1ag[0] != '\0'))
   {
      confFile = fopen(ETHOAM_CONFIG_FILE, "w");
      if (confFile != NULL)
      {
         /* ethoamctl "start" registers with ethoamd and returns immediately,
          * so it must not be backgrounded: keeping "&" would hide a failing
          * command line from rut_doSystemAction(). */
         fprintf(confFile, "%s %s %s", ETHOAM_CTL_BIN, cmd3ah, cmd1ag);
         fclose(confFile);
      }
   }
   else
   {
      snprintf(cmd, BUFLEN_1024, "rm -f %s", ETHOAM_CONFIG_FILE);
      rut_doSystemAction( __FUNCTION__, cmd);
   }
   return;
}
#endif /* DMP_X_BROADCOM_COM_ETHERNETOAM_1 */
