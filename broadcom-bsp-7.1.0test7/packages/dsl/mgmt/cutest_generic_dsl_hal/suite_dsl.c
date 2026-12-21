/***********************************************************************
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

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "bcm_ulog.h"
#include "bcm_retcodes.h"
#include "CuTest.h"
#include "bcm_generic_hal.h"
#include "bcm_generic_dsl_hal.h"


/**************************************************************************
 *
 * Notes on running this unit test:
 *
 * In BDK mode:
 * 0. To be extra careful, you may want first type "restoredefault" in the
 *    CMS/sysmgmt CLI ensure you start with a clean DSL data model.  This
 *    will cause the system to reboot.
 * 1. Stop the DSL stack using: killall dsl_md
 * 2. do a ps to verify dsl_ssk and "bcm_msgd -c dsl" are dead.  If not,
 *    kill them.
 * 3. Run the test: cutest_generic_dsl_hal (some manual steps are needed,
 *    so follow the instructions on the console).
 * 4. After test is finished, reboot the system to return to normal state.
 *
 * In RDK mode:
 * 0. To be extra careful, you may want to put the DSL settings in a default
 *    state.  Unknown how to do this in RDK, but you could run "restoredefault"
 *    in the UBoot booloader.
 * 1. Wait about 60 seconds after system boots.
 * 2. do a ps to verify dsl_ssk and "bcm_msgd -c dsl" are dead.  If not,
 *    kill them.
 * 3. Run the test: cutest_generic_dsl_hal (some manual steps are needed,
 *    so follow the instructions on the console).
 * 4. After test is finished, reboot the system to return to normal state.
 *
 **************************************************************************/

#define CHANNEL_ATM 0
#define CHANNEL_PTM 1
#define MAX_TRY 10
#define MAX_SLEEP_UP 25
#define MAX_SLEEP_DOWN 25

UINT32 prevAddInstance=0;



/** Verify GetParameterName returns correct values
 * Expect to receive the full Device.DSL., Device.ATM, Device.PTM, and Device.QoS data model.
 */
void getParameterNames(CuTest *tc)
{
   const char *fullpath = "Device.";
   BcmGenericParamInfo *paramInfoArray = NULL;
   UINT32 numParamInfos = 0;
   UINT32 i;
   BcmRet ret;

   bcmuLog_notice("Starting...");

   ret = bcm_generic_getParameterNames(fullpath, FALSE, 0,
                                       &paramInfoArray, &numParamInfos);
   if (ret == BCMRET_SUCCESS)
   {
      printf("\nGot %d parameters\n", numParamInfos);
      for (i = 0; i < numParamInfos; i++)
      {
         // Could also print out type, profile, writable, and isPassword.
         printf("[%03d] %s\n", i, paramInfoArray[i].fullpath);
      }

      bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
   }
   else
   {
      bcmuLog_error("getParamNames failed, retcode %d", ret);
   }

   CuAssertTrue(tc, (ret == BCMRET_SUCCESS));
   bcmuLog_notice("Passed.");
}

/** Verify GetParameterValue
 */
void getParameterValues(CuTest *tc)
{
   const char *fullpathArray[3]={"Device.DSL.Line.1.Enable","Device.DSL.Line.1.","Device.PTM."};
   UINT32 numFullpaths=sizeof(fullpathArray)/sizeof(char *);
   BcmGenericParamInfo *paramInfoArray = NULL;
   UINT32 numParamInfos = 0;
   UINT32 i;
   BcmRet ret;


   bcmuLog_notice("Starting... (numFullpaths=%d)", numFullpaths);

   ret = bcm_generic_getParameterValues(fullpathArray, numFullpaths,
                                        FALSE, 0,
                                        &paramInfoArray, &numParamInfos);

   if (ret == BCMRET_SUCCESS)
   {
      printf("\nGot %d parameters\n", numParamInfos);
      for (i = 0; i < numParamInfos; i++)
      {
         // could also print out profile, writable, and isPassword.
         printf("[%03d] %s (%s) %s\n", i,
                paramInfoArray[i].fullpath,
                paramInfoArray[i].type,
                paramInfoArray[i].value);
      }

      bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
   }
   else
   {
      bcmuLog_error("getParamValues failed, retcode %d", ret);
   }

   CuAssertTrue(tc, (ret == BCMRET_SUCCESS));
   bcmuLog_notice("Passed.");
}

/** Verify GetParameterValue returns correct values
 */
void setParameterValues(CuTest *tc)
{
   BcmGenericParamInfo setParamInfoArray[2];
   UINT32 numSetParamInfos = sizeof(setParamInfoArray)/sizeof(BcmGenericParamInfo);

   const char *getFullpathArray[2] = 
                   {"Device.DSL.Line.1.Alias",
                    "Device.DSL.Line.1.X_BROADCOM_COM_AdslModulationCfg"};
   UINT32 numFullpaths = sizeof(getFullpathArray)/sizeof(char *);

   BcmGenericParamInfo *getParamInfoArray = NULL;
   UINT32 numGetParamInfos = 0;

   int c = 0;
   BcmRet ret;

   bcmuLog_notice("Starting...");

   // Fill out the set param values array
   // Note everything with this array is statically allocated, so no need to free.
   memset(setParamInfoArray, 0, sizeof(setParamInfoArray));
   setParamInfoArray[0].fullpath = "Device.DSL.Line.1.Alias";
   setParamInfoArray[0].type = "string";
   setParamInfoArray[0].value = "AliasDSLsetParmeterTest";
   setParamInfoArray[1].fullpath = "Device.DSL.Line.1.X_BROADCOM_COM_AdslModulationCfg";
   setParamInfoArray[1].type = "string";
   setParamInfoArray[1].value = "ADSL_Modulation_All";

   ret = bcm_generic_setParameterValues(setParamInfoArray, numSetParamInfos, 0);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("SetparameterValues failed, ret=%d", ret);
   }
   CuAssertTrue(tc, (ret == BCMRET_SUCCESS));
   printf("set %d params successful, now read back...\n", numSetParamInfos);


   // Now to a get to validate the values
   ret = bcm_generic_getParameterValues(getFullpathArray, numFullpaths,
                                        TRUE, 0,
                                        &getParamInfoArray, &numGetParamInfos);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("GetParameterValues failed, ret=%d", ret);
   }
   CuAssertTrue(tc, (ret == BCMRET_SUCCESS));
   CuAssertTrue(tc, (numFullpaths == numGetParamInfos));

   /* check the values   Assuming that data is returned in the same order as given. (should be ok) */
   CuAssertTrue(tc, (getParamInfoArray[0].value != NULL));
   c = strcmp(getParamInfoArray[0].value, "AliasDSLsetParmeterTest");
   if (c != 0)
   {
      bcmuLog_error("Comparison of %s failed, got %s expected AliasDSLsetParmeterTest",
                     getParamInfoArray[0].fullpath, getParamInfoArray[0].value);
   }
   CuAssertTrue(tc, (c == 0));

   CuAssertTrue(tc, (getParamInfoArray[1].value != NULL));
   c = strcmp(getParamInfoArray[1].value, "ADSL_Modulation_All");
   if (c != 0)
   {
      bcmuLog_error("Comparison of %s failed, got %s expected ADSL_Modulation_All",
                     getParamInfoArray[1].fullpath, getParamInfoArray[1].value);
   }
   CuAssertTrue(tc, (c == 0));

   bcm_generic_freeParamInfoArray(&getParamInfoArray, numGetParamInfos);
   bcmuLog_notice("Passed.");
}

void addObject(CuTest *tc)
{
   BcmRet ret;

   bcmuLog_notice("Starting...");

   prevAddInstance = 0;
   ret = bcm_generic_addObject("Device.PTM.Link.", 0, &prevAddInstance);
   if (ret == BCMRET_SUCCESS)
   {
      printf("New instance of PTM.Link added at %d\n", prevAddInstance);
      
   }
   else
   {
      printf("Add object failed, ret %d\n", ret);
   }

   CuAssertTrue(tc, (ret == BCMRET_SUCCESS));
   CuAssertTrue(tc, (prevAddInstance != 0));
   bcmuLog_notice("Passed.");
}


void deleteObject(CuTest *tc)
{
   BcmRet ret;
   char fullPathAdded[256]={0};

   bcmuLog_notice("Starting...");

   if (prevAddInstance == 0)
   {
      ret = BCMRET_INTERNAL_ERROR;
      printf("Add object failed, nothing to delete\n");
   }
   else
   {
      snprintf(fullPathAdded, sizeof(fullPathAdded),
               "Device.PTM.Link.%d.", prevAddInstance);
      ret = bcm_generic_deleteObject(fullPathAdded, 0);

      if (ret == BCMRET_SUCCESS)
      {
         printf("Deleted object %s\n",fullPathAdded);
      }
      else
      {
         printf("Fail to delete object %s, ret=%d\n", fullPathAdded, ret);
      }
   }
   CuAssertTrue(tc, (ret == BCMRET_SUCCESS));
   bcmuLog_notice("Passed.");
}

/* 0 for ATM, 1 for All */
BcmRet setDslModulation(int mode)
{
   BcmGenericParamInfo setParamInfoArray[2];
   UINT32 numSetParamInfos = sizeof(setParamInfoArray)/sizeof(BcmGenericParamInfo);
   BcmRet ret;

   // Fill out the set param values array
   // Note everything with this array is statically allocated, so no need to free.
   memset(setParamInfoArray, 0, sizeof(setParamInfoArray));
   if (mode)
   {
      setParamInfoArray[0].fullpath = "Device.DSL.Line.1.X_BROADCOM_COM_AdslModulationCfg";
      setParamInfoArray[0].type = "string";
      setParamInfoArray[0].value = "ADSL_Modulation_All";
   }
   else
   {
      setParamInfoArray[1].fullpath = "Device.DSL.Line.1.X_BROADCOM_COM_AdslModulationCfg";
      setParamInfoArray[1].type = "string";
      setParamInfoArray[1].value = "ADSL_G.dmt,ADSL_2plus,ADSL_G.dmt.bis,ADSL_re-adsl,ADSL_G.lite,ADSL_ANSI_T1.413";
   }

   ret = bcm_generic_setParameterValues(setParamInfoArray, numSetParamInfos, 0);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("set failed, mode=%d ret=%d", mode, ret);
   }

   return ret;
}

/* add a PTM interface, enable it and return the instance number */
UINT32 addPtmInterface()
{
   BcmRet ret;
   UINT32 instance=0;
   char linkFullPath[256]={0};
   BcmGenericParamInfo setParamInfoArray[1];
   UINT32 numSetParamInfos = sizeof(setParamInfoArray)/sizeof(BcmGenericParamInfo);

   printf("===Add PTM Interface==\n");

   /* add object */
   ret = bcm_generic_addObject("Device.PTM.Link.", 0, &instance);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Add PTM Link object failed, ret=%d", ret);
      return 0;
   }
   printf("Added PTM link instance %d\n", instance);

   // Now enable this link
   memset(setParamInfoArray, 0, sizeof(setParamInfoArray));
   snprintf(linkFullPath, sizeof(linkFullPath),"Device.PTM.Link.%d.Enable",instance);
   setParamInfoArray[0].fullpath = linkFullPath;
   setParamInfoArray[0].type = "boolean";
   setParamInfoArray[0].value = "1";

   ret = bcm_generic_setParameterValues(setParamInfoArray, numSetParamInfos, 0);
   if (ret == BCMRET_SUCCESS)
   {
      printf("enabled PTM link instance %d\n", instance);
   }
   else
   {
      bcmuLog_error("failed to enable link, ret=%d\n", ret);
   }

   return instance;
}

/* add a ATM interface, enable it and return the instance number */
UINT32 addAtmInterface()
{
   BcmRet ret;
   UINT32 instance=0;
   char linkFullPath[256]={0};
   char destFullPath[512]={0};
   char enableFullPath[512]={0};
   BcmGenericParamInfo setParamInfoArray[2];
   UINT32 numSetParamInfos = sizeof(setParamInfoArray)/sizeof(BcmGenericParamInfo);


   /* First add a ATM Link specifying the Link Type, QoSClass (if not UBR, enter QoS params), 
    * VPI/VCI, then enable it.   The rest of the parameters are filled in by 
    * default, ATM will be stacked on ATM channel on Line 1.
    * ATM interface with these default parameters VPI/VCI: 0/35
    */

   printf("===Add ATM Interface==\n");

   /* add object */
   ret = bcm_generic_addObject("Device.ATM.Link.", 0, &instance);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Add ATM Link object failed, ret=%d", ret);
      return 0;
   }

   snprintf(linkFullPath, sizeof(linkFullPath),"Device.ATM.Link.%d.",instance);
   printf("Added %s\n",linkFullPath);

   memset(setParamInfoArray, 0, sizeof(setParamInfoArray));
   snprintf(destFullPath, sizeof(destFullPath), "%sDestinationAddress",linkFullPath);
   setParamInfoArray[0].fullpath = destFullPath;
   setParamInfoArray[0].type = "string";
   setParamInfoArray[0].value = "0/35";
   snprintf(enableFullPath, sizeof(enableFullPath), "%sEnable",linkFullPath);
   setParamInfoArray[1].fullpath = enableFullPath;
   setParamInfoArray[1].type = "boolean";
   setParamInfoArray[1].value = "1";

   ret = bcm_generic_setParameterValues(setParamInfoArray, numSetParamInfos, 0);
   if (ret == BCMRET_SUCCESS)
   {
      printf("enabled ATM link instance %d\n", instance);
   }
   else
   {
      bcmuLog_error("failed to enable link, ret=%d\n", ret);
   }

   return instance;
}


// Returns 1 if link up, 0 if link down.
int dslLinkUpAndMode(int *mode, int *isFast)
{
   int dslLinkUp=0;
   int channelUp=0;
   const char *dslPathArray[3]={"Device.DSL.Line.1.Status","Device.DSL.Channel.1.Status","Device.DSL.Channel.1.LinkEncapsulationUsed"};
   UINT32 numDslPaths = sizeof(dslPathArray)/sizeof(char *);
   BcmGenericParamInfo *paramInfoArray = NULL;
   UINT32 numParamInfos = 0;
   BcmRet ret;

   ret = bcm_generic_getParameterValues(dslPathArray, numDslPaths,
                                   TRUE, 0,
                                   &paramInfoArray, &numParamInfos);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Could not get linkstatus! ret=%d", ret);
      return 0;
   }

   /* get link status (assuming the returned array is in the same order that was sent in) */
   printf("[0] %s = %s\n", paramInfoArray[0].fullpath, paramInfoArray[0].value);
   if (strcmp(paramInfoArray[0].value,"Up") == 0)
   {
         dslLinkUp = 1;
         *isFast = 0;

         /* get channel 1's status */
         printf("[1] %s = %s\n", paramInfoArray[1].fullpath, paramInfoArray[1].value);
         if (strcmp(paramInfoArray[1].value,"Up") == 0)
         {
            channelUp=1;
         }
         else
         {
            channelUp=0;
         }

         /* get encapsulation of Channel 1 */
         printf("[2] %s = %s\n", paramInfoArray[2].fullpath, paramInfoArray[2].value);
         if (strstr(paramInfoArray[2].value,"PTM") != 0)
         {
            if (channelUp)
            {
               /* this channel is PTM and it's up */
               *mode = CHANNEL_PTM;
            }
            else
            {
               /* this channel is PTM and it's down, so the one that is UP is ATM mode */
               *mode = CHANNEL_ATM;
            }
         }
         else
         {
            /* channel 1 is ATM mode */
            if (channelUp)
            {
               *mode = CHANNEL_ATM;
            }
            else
            {
               *mode = CHANNEL_PTM;
            }
         }
   }
   bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);

#ifdef SUPPORT_DSL_GFAST
   if (!dslLinkUp)
   {
      const char *fastPathArray[1]={"Device.FAST.Line.1.Status"};
      UINT32 numFastPaths = sizeof(fastPathArray)/sizeof(char *);
      /* try g.fast */

      paramInfoArray = NULL;
      numParamInfos = 0;
      ret = bcm_generic_getParameterValues(fastPathArray, numFastPaths,
                                      TRUE, 0,
                                      &paramInfoArray, &numParamInfos);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("Could not get FAST link status! ret=%d", ret);
         return 0;
      }

      printf("[0] %s = %s\n", paramInfoArray[0].fullpath, paramInfoArray[0].value);
      if (strcmp(paramInfoArray[0].value, "Up") == 0)
      {
            dslLinkUp = 1;
            *mode = CHANNEL_PTM;
            *isFast = 1;
      }
      bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
   }
#endif /*(SUPPORT_DSL_GFAST) */   
   bcmuLog_debug("dslLinkUp %d, mode %d\n",dslLinkUp,*mode);
   return (dslLinkUp);
}


int isLinkUp(const char** linkStatusFullPath)
{
   int up = 0;
   int ret;
   UINT32 numFullPaths=1;  // caller always passes in exactly 1 fullpath
   BcmGenericParamInfo *paramInfoArray = NULL;
   UINT32 numParamInfos = 0;

   ret = bcm_generic_getParameterValues(linkStatusFullPath, numFullPaths,
                                        TRUE, 0,
                                        &paramInfoArray, &numParamInfos);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("getParameterValues failed on %s, ret=%d",
                    linkStatusFullPath[0], ret);
      return 0;
   }


   printf("isLinkUp: name %s, type %s, value %s\n",
          paramInfoArray[0].fullpath,
          paramInfoArray[0].type,
          paramInfoArray[0].value);

   if (strcmp(paramInfoArray[0].value, "Up") == 0)
   {
      up = 1;
   }
   bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
   return (up);
}

void dumpLowerLayersStatus(const char *linkPath)
{
   const char *fullpathArray[1];
   char tempStr[256]={0};
   BcmGenericParamInfo *paramInfoArray = NULL;
   UINT32 numParamInfos = 0;
   BcmRet ret;
   char *pToken = NULL, *pLast = NULL;
   const char *delim=",";

   snprintf(tempStr, sizeof(tempStr), "%sLowerLayers",linkPath);
   fullpathArray[0] = tempStr;
   ret = bcm_generic_getParameterValues(fullpathArray, 1,
                                        TRUE, 0,
                                        &paramInfoArray, &numParamInfos);

   if (ret == BCMRET_SUCCESS)
   {
      char *lowerLayers = NULL;

      printf("Got %s = %s",
             paramInfoArray[0].fullpath, paramInfoArray[0].value);
      lowerLayers = strdup(paramInfoArray[0].value);
      bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);

      /* get status of each lowerLayers */
      pToken = strtok_r(lowerLayers, delim, &pLast);
      while (pToken != NULL)
      {
         snprintf(tempStr, sizeof(tempStr),"%s.Status",pToken);
         fullpathArray[0] = tempStr;
         ret = bcm_generic_getParameterValues(fullpathArray, 1,
                                              TRUE, 0,
                                              &paramInfoArray, &numParamInfos);

         if (ret == BCMRET_SUCCESS) {
            printf("===dumpLowerLayersStatus %s = %s\n",
                   paramInfoArray[0].fullpath,
                   paramInfoArray[0].value);
            bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
         }
         else
         {
            printf("Cannot get value of lowerLayersPath %s, error %d\n",
                   tempStr,ret);
         }
         
         pToken = strtok_r(NULL, delim, &pLast);
      }
      free(lowerLayers);
   }
   else
   {
      bcmuLog_error("Cannot get value of (linkPath %s), lowerLayersPath %s,  error %d \n",
                    linkPath, fullpathArray[0], ret);
   }
}

static int gotInterfaceCallback;
static int callbackLinkUp;

int suite_dsl_publishInterfaceCallback(int pub, const DslHalInterfaceStatus *status)
{
   bcmuLog_notice("Entered: pub=%d status: intfName=%s isLinkUp=%d fullpath=%s",
                  pub, status->intfName, status->isLinkUp, status->fullpath);
   // we could test all parts of the callback, but for now, just look for
   // linkup.
   gotInterfaceCallback = 1;
   callbackLinkUp = status->isLinkUp;
   return RETURN_OK;
}

// Just a stub to prevent error messages
int suite_dsl_subscribeKeyCallback(int sub, const char *key,
                                   char *value, int *valueLen)
{
   bcmuLog_debug("Entered: key=%s sub=%d value=%p valueLen=%d",
                 key, sub, value, *valueLen);

   // Just pretend subscribe is successful and current value is empty
   value[0] = '\0';
   *valueLen = 1;
   return RETURN_OK;
}

void linkUpDownTest(CuTest *tc)
{
   BcmRet ret = BCMRET_INTERNAL_ERROR;
   int try=0;
   int i = 0;
   int linkUp = 0;
   int mode=CHANNEL_PTM;
   char statusPath[256]={0};
   char linkPath[256]={0};
   char *linkFullPathStatus[1]={0};
   unsigned int ptmInstance=0;
   unsigned int atmInstance=0;
   int isFast = 0;

   // reset callback vars before start of test
   gotInterfaceCallback = 0;
   callbackLinkUp = 0;

   // Add PTM and ATM link objects before DSL line comes up so the UP status
   // gets propagated on the interface stack.  Workaround for SWBCACPE-46040.
   ptmInstance = addPtmInterface();
   atmInstance = addAtmInterface();

   printf("\n==== Link up/down Test requires human interaction.  Plug in DSL line 1 now......\n");
   
   while (try < MAX_TRY)
   {
      for (i=0; i<MAX_SLEEP_UP; i++)
      {
         sleep(1);
         linkUp = dslLinkUpAndMode(&mode,&isFast);
         if (linkUp)
         {
            /* continue with test */
            break;
         }
      }
      if (!linkUp)
      {
         try++;
         printf("   waiting for DSL line to come up (attempt %d/%d).........\n",try, MAX_TRY);
         fflush(stdout);
      }
      else
      {
         break;
      }
   } /* plug in link */
   
   printf("   try=%d DSL linkUp=%d (exp 1)\n", try, linkUp);
   CuAssertTrue(tc, (linkUp == 1));

   printf("   DSL line up detected, isFast=%d\n", isFast);
   fflush(stdout);
   if (mode == CHANNEL_PTM)
   {
      /* PTM */
      printf("DSL trained PTM mode.  Check status of PTM Link...\n");
      snprintf(statusPath, sizeof(statusPath), "Device.PTM.Link.%d.Status", ptmInstance);
      snprintf(linkPath, sizeof(linkPath), "Device.PTM.Link.%d.", ptmInstance);
   }
   else
   {
      /* ATM */
      printf("DSL trained ATM mode.  Check status of ATM Link...\n");
      snprintf(statusPath, sizeof(statusPath), "Device.ATM.Link.%d.Status", atmInstance);
      snprintf(linkPath, sizeof(statusPath), "Device.ATM.Link.%d.", atmInstance);
   }
   linkFullPathStatus[0] = statusPath;

   try = 0;
   while (try < MAX_TRY)
   {
      /* expect link to be up since Channel is UP */
      linkUp = isLinkUp((const char**)linkFullPathStatus);
      if (linkUp)
         break;
      else
         try++;
   }

   printf("   try=%d PTM/ATM linkUp=%d (exp 1)\n", try, linkUp);
   CuAssertTrue(tc, (linkUp == 1));

   printf("   PTM/ATM link status UP detected\n");
   fflush(stdout);

   sleep(5);  // give callback a little time to process
   printf("   gotInterfaceCallback=%d callbackLinkup=%d\n",
              gotInterfaceCallback, callbackLinkUp);
   fflush(stdout);
   CuAssertTrue(tc, (gotInterfaceCallback == 1));
   CuAssertTrue(tc, (callbackLinkUp == 1));
   printf("   Got LinkUp callback from HAL (linkUp=%d)\n", callbackLinkUp);
   gotInterfaceCallback = 0;  // reset for next test

   try = 0;
   printf("\n==== Unplug DSL line 1 now..........\n");
   fflush(stdout);
   while (try < MAX_TRY)
   {
      for (i=0; i<MAX_SLEEP_DOWN; i++)
      {
         sleep(1);
         linkUp = dslLinkUpAndMode(&mode,&isFast);
         if (!linkUp)
         {
            /* went down, continue with test */
            break;
         }
      }
      if (linkUp)
      {
         try++;
         printf("   waiting for DSL line go go down, attempt %d/%d.......\n",try,MAX_TRY);
         fflush(stdout);
      }
      else
      {
         break;
      }
   }

   printf("   try=%d DSL linkUp=%d (exp 0)\n", try, linkUp);
   CuAssertTrue(tc, (linkUp == 0));
   printf("   DSL line status down detected\n");
   fflush(stdout);

   sleep(5);  // give callback a little time to process
   printf("   gotInterfaceCallback=%d linkUp=%d (exp 0)\n",
                 gotInterfaceCallback, callbackLinkUp);
   fflush(stdout);
   CuAssertTrue(tc, (gotInterfaceCallback == 1));
   CuAssertTrue(tc, (callbackLinkUp == 0));
   printf("   Got LinkUp callback from HAL (linkUp=%d)\n", callbackLinkUp);

   /* since this DSL link down is directly from the DSL driver; SSK may not have received the event yet.
    * The DSL link down event is received at SSK level after XTM is down.  XTM can take a little longer to clean up.
    */
   try = 0;
   while (try < MAX_TRY)
   {
      sleep(1);
      linkUp = isLinkUp((const char**)linkFullPathStatus);
      if (!linkUp)
         break;
      else
      {
         /* get lower layers and their status */
         dumpLowerLayersStatus(linkPath);
         try++;
      }
   }

   printf("   try=%d PTM/ATM linkUp=%d (exp 0)\n", try, linkUp);
   CuAssertTrue(tc, (linkUp == 0));
   printf("   PTM/ATM status down detected\n");
   fflush(stdout);

   printf("   now delete the ATM and PTM links created by this test...\n");
   snprintf(linkPath, sizeof(linkPath), "Device.PTM.Link.%d.", ptmInstance);
   ret = bcm_generic_deleteObject((const char*)linkPath, 0);
   CuAssertTrue(tc, (ret == BCMRET_SUCCESS));

   snprintf(linkPath, sizeof(linkPath), "Device.ATM.Link.%d.", atmInstance);
   ret = bcm_generic_deleteObject((const char*)linkPath, 0);
   CuAssertTrue(tc, (ret == BCMRET_SUCCESS));

   printf("\nLink Up/Down Test passed!!\n");
   fflush(stdout);

   // Wait a few seconds for various CMS msgs to get processed before exiting,
   // which causes everything to shut down.
   sleep(2);
}

/*
 * Put this function at the bottom of the file.
 * It registers this suite of tests with the main tester.
 */
CuSuite *genericGetSuite()
{
   CuSuite *suite = CuSuiteNew("generic_dsl_hal");

   SUITE_ADD_TEST(suite, getParameterNames);
   SUITE_ADD_TEST(suite, getParameterValues);
   SUITE_ADD_TEST(suite, setParameterValues);
   SUITE_ADD_TEST(suite, addObject);
   SUITE_ADD_TEST(suite, deleteObject);
   SUITE_ADD_TEST(suite, linkUpDownTest);

   return suite;
}

