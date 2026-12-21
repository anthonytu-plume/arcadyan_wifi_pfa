/*
* <:copyright-BRCM:2011:proprietary:epon
* 
*    Copyright (c) 2011 Broadcom 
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
 
*/
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "cms_eid.h"
#include "cms_boardcmds.h"
#include "cms_boardioctl.h"
#include "cms_msg.h"
#include "cms_mdm.h"
#include "cms_log.h"
#include "cms_util.h"
#else
#include "eponapp.h"
#endif
#include "eponctl_api.h"
#include "TkSdkInitApi.h"
#include "EponSdkMsg.h"
#include "bcm_epon_cfg.h"
#include "rdpactl_api.h"
#include <unistd.h>
#include <stdlib.h>
#include <signal.h>

// Global variables

/* CMS or BDK specific context. */
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)

typedef struct
{
    CmsEntityId entityId;
    SINT32 shmId;
    UBOOL8 isDistributedMdm;
} EponCmsBdkContext;

static EponCmsBdkContext cmsBdkContext = {EID_EPON_APP, UNINITIALIZED_SHM_ID, FALSE};
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
void *msgHandle = NULL;
void *tmrHandle = NULL;

static char *eponappVendorName[OuiOamEnd] = {
    "bcm", "ctc", "ntt", "dasan", "dpoe", "kt", "pmc"};

static U8 eponAppLookupVendorType(char *vendorStr)
{
    U8 i;
    U16 vendorType = 0;

    for (i = 0; i < OuiOamEnd; i ++)
    {
    if (!strncmp(vendorStr, eponappVendorName[i], strlen(eponappVendorName[i])))
        {//find the rigth vendor name
        vendorType = 1<<i;
        break;
        }
    }

    return vendorType;
}

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
/*****************************************************************************
*  FUNCTION:  eponAppCleanUp
*  PURPOSE:   Clean up functions when eponApp exits.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void eponAppCleanUp(void)
{
    cmsMdm_cleanup();

    if (msgHandle != NULL)
    {
        cmsMsg_cleanup(&msgHandle);
    }

    if (tmrHandle != NULL)
    {
        cmsTmr_cleanup(&tmrHandle);
    }
    cmsLog_cleanup();
    printf("eponAppCleanUp\n");
}


/*****************************************************************************
*  FUNCTION:  eponAppInitCmsBdk
*  PURPOSE:   Initialize CMS/BDK related context.
*  PARAMETERS:
*      entityId - eponApp entity id.
*      cmsShmId - eponApp share memory id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet eponAppInitCmsBdk(EponCmsBdkContext *cxtP)
{
    const char *busName = EPON_MSG_BUS;
    CmsRet ret = CMSRET_SUCCESS;
    MdmInitConfig mdmConfig;

    /*
     * To initialize message handle and MDM:
     * In CMS Classic, cmsMsg_init() & cmsMdm_init() is called.
     * In Distributed MDM case, cmsMsg_initOnBus() &
     * cmsMdm_initWithConfig() is called.
     */        
    if (cxtP->isDistributedMdm)
    {
        ret = cmsMsg_initOnBus(cxtP->entityId, 0, busName, &msgHandle);
    }
    else
    {
        ret = cmsMsg_init(cxtP->entityId, &msgHandle);
    }

    if (ret != CMSRET_SUCCESS)
    {
        cmsLog_error("msg initialization failed, ret=%d", ret);
        return ret;
    }

    if (cxtP->isDistributedMdm)
    {
        memset(&mdmConfig, 0, sizeof(MdmInitConfig));
        mdmConfig.shmAttachAddr = (void*)MDM_SHM_ATTACH_ADDR_EPON;
        mdmConfig.lockKeyOffset = EPON_KEY_OFFSET;
        mdmConfig.eid = EID_EPON_APP;
        mdmConfig.mgmtEid = EID_EPON_HAL_THREAD;

        ret = cmsMdm_initWithConfig(&mdmConfig, msgHandle, &(cxtP->shmId));
    }
    else
    {
        ret = cmsMdm_init(cxtP->entityId, msgHandle, &(cxtP->shmId));
    }

    if (ret != CMSRET_SUCCESS)
    {
        cmsLog_error("MDM init failed(isDistributed %d), ret=%d",
            ret, cxtP->isDistributedMdm);
    }

    return ret;
}

int main( int argc, char **argv )
{
    SINT32 c, logLevelNum;
    CmsRet ret;
    Bool stand_alone = FALSE;
    CmsLogLevel logLevel = DEFAULT_LOG_LEVEL;
    UBOOL8 useConfiguredLogLevel = 1;
    U8 vendorMask = 0;
    char *saveptr = NULL;

    /*enable epon application only in case of epon pon activated*/
    if (!rdpactl_has_rdpa_port_type_epon(eponRealIfname))
        return 0;
    cmsUtl_strlcpy(eponVlanIfname, eponRealIfname, IFNAMESIZ);
    cmsUtl_strncat(eponVlanIfname, IFNAMESIZ, ".1");
    cmsLog_debug("real %s, vlan %s", eponRealIfname, eponVlanIfname);

    while ((c = getopt(argc, argv, "v:m:b:s:o:n")) != -1)
    {
       switch(c)
       {
          case 'v':
          logLevelNum = atoi(optarg);
          if (logLevelNum == 0)
          {
              logLevel = LOG_LEVEL_ERR;
          }
          else if (logLevelNum == 1) 
          {
              logLevel = LOG_LEVEL_NOTICE;
          }
          else 
          {
              logLevel = LOG_LEVEL_DEBUG;
          }
          cmsLog_setLevel(logLevel);
          useConfiguredLogLevel = 0;
          break;

         /* Need to use cms shimId for cmsMdm_init which is different from MDK share memory 
         * created either here or in swmdk.c
         */
         case 'm':
         cmsBdkContext.shmId = atoi(optarg);
         break;

         case 'n':
         cmsBdkContext.isDistributedMdm = TRUE;
         break;

         case 's':
         /* stand_alone mode for debugging purpose */
         stand_alone = atoi(optarg);
         break;

         case 'o':
            {
            //parse oam parameter, oam stack maybe support more than one vendor at same time
            //they are separated by '/'
            char vendorArg[32];
            char *valPtr = vendorArg;
            char *tmpPtr;
            cmsUtl_strlcpy(vendorArg, optarg, sizeof(vendorArg));
            tmpPtr = strtok_r(valPtr, "/", &saveptr);
            vendorMask = 0;
            while (valPtr)
                {
                vendorMask |= eponAppLookupVendorType(valPtr);
                valPtr = tmpPtr;
                tmpPtr = strtok_r(NULL, "/", &saveptr);
                }
            }
         break;

         default:
         break;
       }
    }

    /* detach from terminal and detach from smd session group. */
    if (setsid() < 0)
    {
        cmsLog_error("could not detach from terminal");
        exit(-1);
    }

    EponAppResourceCounterInit();

    /* ignore some common, problematic signals */
    signal(SIGHUP, SIG_IGN);
    signal(SIGINT, SIG_IGN);
    signal(SIGPIPE, SIG_IGN);

    if(stand_alone == FALSE) 
    {
        /* Initialize the CMS/BDK framework. */
        if ((ret = eponAppInitCmsBdk(&cmsBdkContext)) != CMSRET_SUCCESS)
        {
            cmsLog_error("eponAppInitCmsBdk failed, ret=%d", ret);
            eponAppCleanUp();
            exit(-1);
        }

        if ((ret = cmsTmr_init(&tmrHandle)) != CMSRET_SUCCESS)
        {
            cmsLog_error("cmsTmr_init failed, ret=%d", ret);
            eponAppCleanUp();
            exit(-1);
        }
    
        dmWrapperInitLoggingFromConfig(useConfiguredLogLevel);
    }
 
    if ( TkOamStackInit(stand_alone, vendorMask) != 0 )
    {
        TkOamStackExit();
        cmsLog_error("TkExtOamTaskInit failed!");
        return -1;
    }
    else
    {
        printf( "TkExtOamTaskInit success!\r\n" );           
    }

    // Tell the rest of the system that the EPON MAC has completed BOOTING
    if(stand_alone == FALSE)
    {  
        msgWrapperSendBootCompleteMsg();
    }

    /* Waiting for main thread exit */
    TkOsDataRxThreadWaitExit();
    
    if(stand_alone == FALSE)
    {
        eponAppCleanUp();
    }
    else
        cmsLog_cleanup();

    TkOamStackExit(); 
    EponAppResourceCounterExitChecker();
    return 0;
}
#else
int main( int argc, char **argv )
{
    //SINT32 c;
    SINT32 c, logLevelNum;
    Bool stand_alone = FALSE;
    U8 vendorMask = 0;
    CmsLogLevel logLevel=DEFAULT_LOG_LEVEL;
    char *saveptr = NULL;
    
    /*enable epon application only in case of epon pon activated*/
    if (!rdpactl_has_rdpa_port_type_epon(NULL))
        return 0;

    while ((c = getopt(argc, argv, "b:o:")) != -1)
    {
        switch(c)
        {  
         
            case 'v':
                logLevelNum = atoi(optarg);
                if (logLevelNum == 0)
                {
                    logLevel = LOG_LEVEL_ERR;
                }
                else if (logLevelNum == 1) 
                {
                    logLevel = LOG_LEVEL_NOTICE;
                }
                else 
                {
                    logLevel = LOG_LEVEL_DEBUG;
                }
                break;

            case 'o':
            {
                //parse oam parameter, oam stack maybe support more than one vendor at same time
                //they are separated by '/'
                char vendorArg[32];
                char *valPtr = vendorArg;
                char *tmpPtr;
                strncpy(vendorArg, optarg, sizeof(vendorArg)-1);
                tmpPtr = strtok_r(valPtr, "/", &saveptr);
                vendorMask = 0;
                while (valPtr)
                    {
                    vendorMask |= eponAppLookupVendorType(valPtr);
                    valPtr = tmpPtr;
                    tmpPtr = strtok_r(NULL, "/", &saveptr);
                    }
                break;
            }
                
            default:
                break;
        }
    }
    
    cmsLog_setLevel(logLevel);

    /* detach from terminal and detach from smd session group. */
    if (setsid() < 0)
    {
        //cmsLog_error("could not detach from terminal");
        exit(-1);
    }

    /* ignore some common, problematic signals */
    signal(SIGHUP, SIG_IGN);
    signal(SIGINT, SIG_IGN);
    signal(SIGPIPE, SIG_IGN);

    if ( TkOamStackInit(stand_alone, vendorMask) != 0 )
    {
        TkOamStackExit();
        cmsLog_error("TkExtOamTaskInit failed!");
        return -1;
    }
    else
    {
        printf( "TkExtOamTaskInit success!\r\n" );           
    }
    
    while ( 1 )
    {
        sleep(1000);
    }
}
#endif


