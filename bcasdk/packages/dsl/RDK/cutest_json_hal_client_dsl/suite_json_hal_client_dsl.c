/***********************************************************************
*
<:copyright-BRCM:2020:proprietary:standard

   Copyright (c) 2020 Broadcom 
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

#include <json-c/json.h>

#include "json_hal_client.h"

#include "bcm_ulog.h"
#include "bcm_retcodes.h"
#include "CuTest.h"
#include "bcm_generic_hal.h"
#include "bcm_generic_dsl_hal.h"


// This file will pretend to be the JSON HAL Client (dsl), and will test the
// JSON HAL Server (dsl).
// On a BDK system:
// 1. /etc/init.d/dsl_md.sh stop
// 2. remove any DSL config with rm -f /data/psi_dsl
// 3. json_hal_server_dsl /etc/json_hal/json_hal_server_dsl_config.json &
// 4. cutest_json_hal_client_dsl -v 1 /etc/json_hal/json_hal_server_dsl_config.json
//
// On a RDK system:
// 1. Remove any existing DSL configuration: rm /data/psi_dsl; sync; reboot
// 2. stop the xdslmanager: systemctl stop RdkXdslManager.service
// 3. cutest_json_hal_client_dsl -v 1 /etc/rdk/conf/xdsl_manager_conf.json


UINT32 prevAddInstance=1;

// Set in main() from command line arg
extern char configFile[];


static int send_json_rpc_request(json_object *jrequest)
{
    json_object *reply_msg;

    int rc = RETURN_OK;

    if(jrequest == NULL ) {
        return RETURN_ERR;
    }

    printf("JSON Request message = %s \n", json_object_to_json_string_ext(jrequest, JSON_C_TO_STRING_PRETTY));
    rc = json_hal_client_send_and_get_reply(jrequest, &reply_msg);
    if (rc < 0)
    {
        printf("[%s][%d] RPC message failed \n", __FUNCTION__, __LINE__);
    }
    else
    {
        printf("Response message = %s \n", json_object_to_json_string_ext(reply_msg, JSON_C_TO_STRING_PRETTY));
        json_object_put(reply_msg);
    }

    json_object_put(jrequest);
    jrequest = NULL;
    reply_msg = NULL;
    return rc;
}


void initClient(CuTest *tc)
{
   int is_client_connected = 0;
   int retry_count = 0;
   int rc;

   bcmuLog_notice("Starting...");
   
   printf("Init with config file %s\n", configFile);
   rc = json_hal_client_init(configFile);
   if (rc != RETURN_OK)
   {
      bcmuLog_error("json_hal_client_init(%s) failed", configFile);
   }
   CuAssertTrue(tc, (rc == RETURN_OK));

   // Start client thread
   rc = json_hal_client_run();
   CuAssertTrue(tc, (rc == RETURN_OK));


    /**
     * Make sure connected to the server.
     */
    while (retry_count < 120)
    {
        /**
         * make sure connection established with server.
         * BRCM: The internal json_hal_client code seems to use some kind of
         * ENOBLOCK when establishing the TCP connection, so the first check
         * always fails.  Do not complain loudly until the count gets high.
         */
        if (!json_hal_is_client_connected())
        {
            sleep(11);
            retry_count++;
            if (retry_count > 10 && (retry_count % 10) == 0)
            {
               printf("Could not connect to json_hal_server, try again... (%d)\n",
                      retry_count);
               fflush(stdout);
            }
        }
        else
        {
            printf("json_hal_client connected to json_hal_server! \n");
            is_client_connected = 1;
            break;
        }
    }
    if (is_client_connected == 0)
    {
       printf("Could not connect to json_hal_server!!\n");
    }
    CuAssertTrue(tc, (is_client_connected == 1));

   // We hardcode the config file for the BD
   bcmuLog_notice("Passed.");
}



/** JSON HAL getParameters means getParameterValues
 */
void getParameters(CuTest *tc)
{
   // This is a JSON client request buffer as provided by RDK in
   // example_getParameters_msg.json
   char jsonReqBuf[] = "{ \"module\": \"xdslhal\", \"version\": \"0.0.1\", \"reqId\" : \"100001\", \"action\": \"getParameters\", \"params\": [ {\"name\" : \"Device.DSL.Line.1.Stats.\"} ] }";
   json_object *jsonReq = NULL;
   int rc;

   bcmuLog_notice("Starting...");

   /* create a json request from json buffer */
   jsonReq = json_tokener_parse(jsonReqBuf);
   if (jsonReq == NULL)
   {
      bcmuLog_error("Parse of %s failed!", jsonReqBuf);
   }
   CuAssertTrue(tc, (jsonReq != NULL));

   rc = send_json_rpc_request(jsonReq);
   if (rc != RETURN_OK)
       printf("Test execution failed \n");
   else
       printf("Test execution successful \n");  // must visually check result, no code to verify for now.

   CuAssertTrue(tc, (rc == RETURN_OK));
   bcmuLog_notice("Passed.");
}


/** this is just a helper function to check whether the Device.PTM.Link.1
 *  object is present or not.  Not present does not mean failure.
 *  Requires engineer to manually verify the results.
 */
void checkPtmLinkPresent()
{
   char jsonReqBuf[] = "{ \"module\": \"xdslhal\", \"version\": \"0.0.1\", \"reqId\" : \"100099\", \"action\": \"getParameters\", \"params\": [ {\"name\" : \"Device.PTM.Link.1.\"} ] }";
   json_object *jsonReq = NULL;
   int rc;

   /* create a json request from json buffer */
   jsonReq = json_tokener_parse(jsonReqBuf);
   if (jsonReq == NULL)
   {
      bcmuLog_error("Parse of %s failed!", jsonReqBuf);
      return;
   }

   rc = send_json_rpc_request(jsonReq);
   if (rc != RETURN_OK)
       printf("Could not send out request!\n");
}


void deletePtmObject(CuTest *tc)
{
   bcmuLog_notice("Starting...");

   printf("===> Calling getParameters on Device.PTM.Link.1. to verify it is present...\n");
   checkPtmLinkPresent();

   {
      char jsonReqBuf[1024] = {0};
      json_object *jsonReq = NULL;
      int rc;

      sprintf(jsonReqBuf, "{ \"module\": \"xdslhal\", \"version\": \"0.0.1\", \"reqId\" : \"100003\", \"action\": \"deleteObject\", \"params\": [ {\"name\" : \"Device.PTM.Link.%d.\"} ] }", prevAddInstance);

      /* create a json request from json buffer */
      jsonReq = json_tokener_parse(jsonReqBuf);
      if (jsonReq == NULL)
      {
         bcmuLog_error("Parse of %s failed!", jsonReqBuf);
      }
      CuAssertTrue(tc, (jsonReq != NULL));

      rc = send_json_rpc_request(jsonReq);
      if (rc != RETURN_OK)
         printf("Send of json req failed \n");
      else
         printf("Send of json req succeeded \n");  // must visually check result, no code to verify for now.

      CuAssertTrue(tc, (rc == RETURN_OK));
   }

   printf("===> Calling getParameters on Device.PTM.Link.1. to verify it has been deleted...\n");
   checkPtmLinkPresent();

   bcmuLog_notice("Passed.");
}


/** JSON HAL setParameters.
 *  Since this is the first time setParameters is called with Device.PTM.Link.1.Enable,
 *  the server code is supposed to create the Device.PTM.Link.1 object.
 * Also, in RDK, DSL.Line.1.Enable is False by default, so enable it now.
 */
void setParametersWithAdd(CuTest *tc)
{
   // This is a simplied version of the example provided in example_setParameters_msg.json.
   // They Sky example sets multiple DSL line params, which is more complicated to verify
   char jsonReqBuf[] = "{ \"module\": \"xdslhal\", \"version\": \"0.0.1\", \"reqId\" : \"100008\", \
                          \"action\": \"setParameters\", \"params\":                               \
                          [ {\"name\" : \"Device.PTM.Link.1.Enable\", \"type\":\"boolean\", \"value\":true }, \
                            {\"name\" : \"Device.DSL.Line.1.Enable\", \"type\":\"boolean\", \"value\":true }  \
                          ] }";
   json_object *jsonReq = NULL;
   int rc;

   bcmuLog_notice("Starting...");

   printf("===> Calling getParameters on Device.PTM.Link.1. to verify it is not present...\n");
   checkPtmLinkPresent();

   /* create a json request from json buffer */
   jsonReq = json_tokener_parse(jsonReqBuf);
   if (jsonReq == NULL)
   {
      bcmuLog_error("Parse of %s failed!", jsonReqBuf);
   }
   CuAssertTrue(tc, (jsonReq != NULL));

   // This set will create the object and enable it.
   printf("===> create and set Device.PTM.Link.1. ...\n");
   rc = send_json_rpc_request(jsonReq);
   if (rc != RETURN_OK)
       printf("Test execution failed \n");
   else
       printf("Test execution successful \n");  // must visually check result, no code to verify for now.

   CuAssertTrue(tc, (rc == RETURN_OK));

   printf("===> Calling getParameters on Device.PTM.Link.1. to verify it has been created and enabled...\n");
   checkPtmLinkPresent();

   bcmuLog_notice("Passed.");
}


/** Do a set on an existing object.  Obviously, this will not create it.
 */
void setParameters(CuTest *tc)
{
   char jsonReqBuf[] = "{ \"module\": \"xdslhal\", \"version\": \"0.0.1\", \"reqId\" : \"100009\", \"action\": \"setParameters\", \"params\": [ {\"name\" : \"Device.PTM.Link.1.Enable\", \"type\":\"boolean\", \"value\":false } ] }";
   json_object *jsonReq = NULL;
   int rc;

   bcmuLog_notice("Starting...");

   /* create a json request from json buffer */
   jsonReq = json_tokener_parse(jsonReqBuf);
   if (jsonReq == NULL)
   {
      bcmuLog_error("Parse of %s failed!", jsonReqBuf);
   }
   CuAssertTrue(tc, (jsonReq != NULL));

   // This time, we will disable the PTM.Link.1. object.
   rc = send_json_rpc_request(jsonReq);
   if (rc != RETURN_OK)
       printf("Test execution failed \n");
   else
       printf("Test execution successful \n");  // must visually check result, no code to verify for now.

   CuAssertTrue(tc, (rc == RETURN_OK));

   printf("===> Calling getParameters on Device.PTM.Link.1. to verify it has been disabled...\n");
   checkPtmLinkPresent();

   bcmuLog_notice("Passed.");
}


int gotCallback = 0;

static void subscribeEventCb(const char *msg, const int len __attribute__((unused)))
{
    json_object *jobj = NULL;
    json_object *msg_param = NULL;
    json_object *msg_param_val = NULL;
    char event_name[256] = {'\0'};
    char event_val[256] = {'\0'};

    if (msg == NULL)
    {
       bcmuLog_error("msg is NULL!");
       return;
    }

    printf("Got callback!! (msg=%s)\n", msg);
    gotCallback = 1;

    jobj = json_tokener_parse(msg);
    if (jobj == NULL)
    {
       bcmuLog_error("Could not parse callback msg!");
       return;
    }

    if (json_object_object_get_ex(jobj, "params", &msg_param))
    {
        json_object *jsubs_param_array = json_object_array_get_idx(msg_param, 0);
        if (jsubs_param_array == NULL)
        {
            printf("Failed to get params data from subscription json message \n");
            json_object_put(jobj);
        }

        if (json_object_object_get_ex(jsubs_param_array, "name", &msg_param_val))
        {
            strcpy(event_name, json_object_get_string(msg_param_val));
            printf("Event name = %s \n", event_name);
        }
        else
        {
            printf("Failed to get event name data from subscription json message \n");
            json_object_put(jobj);
        }

        if (json_object_object_get_ex(jsubs_param_array, "value", &msg_param_val))
        {
            strcpy(event_val, json_object_get_string(msg_param_val));
            printf("Event value = %s \n", event_val);
        }
        else
        {
            printf("Failed to get event value data from subscription json message \n");
            json_object_put(jobj);
        }
    }

    if (strncmp(event_name, "Device.DSL.Line.1.LinkStatus", sizeof("Device.DSL.Line.1.LinkStatus")) == 0)
    {
        printf("Event got for %s and its value =%s \n", event_name, event_val);
    }

    json_object_put(jobj);
}

// Test subscribing to a param and getting an async callback
void subscribeEvent(CuTest *tc)
{
   int count = 15;
   int rc;

   bcmuLog_notice("Starting...");

   // install callback handler
   // BRCM: use Status and not LinkStatus
#ifdef SUPPORT_DSL_GFAST
   rc = json_hal_client_subscribe_event(subscribeEventCb, "Device.FAST.Line.1.LinkStatus", "onChange");
#else
   rc = json_hal_client_subscribe_event(subscribeEventCb, "Device.DSL.Line.1.Status", "onChange");
#endif
   CuAssertTrue(tc, (rc == RETURN_OK));

   printf("===== Plug in DSL line now =====\n");
   fflush(stdout);

   // Wait in loop for DSL line to come up and trigger the callback.
   while (gotCallback == 0 && count > 0)
   {
      printf("waiting for callback...(%d)\n", count);
      fflush(stdout);
      sleep(10);
      count--;
   }
   CuAssertTrue(tc, (gotCallback == 1));

   bcmuLog_notice("Passed.");
}


/*
 * Put this function at the bottom of the file.
 * It registers this suite of tests with the main tester.
 */
CuSuite *jsonHalClientGetSuite()
{
   CuSuite *suite = CuSuiteNew("json_hal_client_dsl");

   SUITE_ADD_TEST(suite, initClient);   // this must be run first, inits the client
   SUITE_ADD_TEST(suite, getParameters);
   SUITE_ADD_TEST(suite, setParametersWithAdd);
   SUITE_ADD_TEST(suite, setParameters);
   SUITE_ADD_TEST(suite, deletePtmObject);
   SUITE_ADD_TEST(suite, subscribeEvent);

   return suite;
}

