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
#include "bcm_generic_gpon_hal.h"


// This file will pretend to be the JSON HAL Client (gpon), and will test the
// JSON HAL Server (gpon).
// On a BDK system:
// 1. /etc/init.d/gpon_md.sh stop
// 2. json_hal_server_gpon /etc/json_hal/json_hal_server_gpon_config.json &
// 3. cutest_json_hal_client_gpon -v 1 /etc/json_hal/json_hal_server_gpon_config.json
//
// On a RDK system:
// 1. stop the gpon manager first using systemctl stop RdkGponManager.service
// 2. json_hal_server_gpon /etc/rdk/conf/gpon_manager_conf.json &
// 3. cutest_json_hal_client_gpon -v 1 /etc/rdk/conf/gpon_manager_conf.json


// Set in main() from command line arg
char configFile[1024];


static int send_json_rpc_request(json_object *jrequest)
{
    json_object *reply_msg;

    int rc = RETURN_OK;

    if (jrequest == NULL ) {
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
   bcmuLog_notice("Passed.\n");
}


/** JSON HAL getSchema
 */
void getSchema(CuTest *tc)
{
   // This is a JSON client request buffer as provided by RDK in
   // example_getParameters_msg.json
   char jsonReqBuf[] = "{ \"module\": \"gponhal\", \"version\": \"0.0.1\", \"reqId\" : \"100001\", \"action\": \"getSchema\" }";
   json_object *jsonReq = NULL;
   int rc;

   bcmuLog_notice("getSchema starting...");

   /* create a json request from json buffer */
   jsonReq = json_tokener_parse(jsonReqBuf);
   if (jsonReq == NULL)
   {
      bcmuLog_error("Parse of %s failed!", jsonReqBuf);
   }
   CuAssertTrue(tc, (jsonReq != NULL));

   rc = send_json_rpc_request(jsonReq);
   if (rc != RETURN_OK)
       printf("Test execution failed \n\n");
   else
       printf("Test execution successful \n\n");  // must visually check result, no code to verify for now.

   CuAssertTrue(tc, (rc == RETURN_OK));
   bcmuLog_notice("Passed.\n");
}


/** JSON HAL getParameters means getParameterValues
 */
void getParameters(CuTest *tc)
{
   // This is a JSON client request buffer as provided by RDK in
   // example_getParameters_msg.json
   char jsonReqBuf1[] = "{ \"module\": \"gponhal\", \"version\": \"0.0.1\", \"reqId\" : \"100002\", \"action\": \"getParameters\", \"params\": [ {\"name\" : \"Device.X_RDK_ONT.Ploam.VendorId\"} ] }";
   char jsonReqBuf3[] = "{ \"module\": \"gponhal\", \"version\": \"0.0.1\", \"reqId\" : \"100001\", \"action\": \"getParameters\", \"params\": [ {\"name\" : \"Device.X_RDK_ONT.PhysicalMedia.1.\"} ] }";
   json_object *jsonReq = NULL;
   int rc;

   bcmuLog_notice("getParameters starting...");

   /* create a json request from json buffer */
   jsonReq = json_tokener_parse(jsonReqBuf1);
   if (jsonReq == NULL)
   {
      bcmuLog_error("Parse of %s failed!", jsonReqBuf1);
   }
   CuAssertTrue(tc, (jsonReq != NULL));

   rc = send_json_rpc_request(jsonReq);
   if (rc != RETURN_OK)
       printf("Test execution failed \n\n");
   else
       printf("Test execution successful \n\n");  // must visually check result, no code to verify for now.

   CuAssertTrue(tc, (rc == RETURN_OK));

   /* create a json request from json buffer */
   jsonReq = json_tokener_parse(jsonReqBuf3);
   if (jsonReq == NULL)
   {
      bcmuLog_error("Parse of %s failed!", jsonReqBuf3);
   }
   CuAssertTrue(tc, (jsonReq != NULL));

   rc = send_json_rpc_request(jsonReq);
   if (rc != RETURN_OK)
       printf("Test execution failed \n\n");
   else
       printf("Test execution successful \n\n");  // must visually check result, no code to verify for now.

   CuAssertTrue(tc, (rc == RETURN_OK));

   bcmuLog_notice("Passed.\n");
}


int gotCallback = 0;

static void subscribeEventCb(const char *msg, const int len)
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

    if ((strncmp(event_name, "Device.X_RDK_ONT.Veip.1.OperationalState",
        sizeof("Device.X_RDK_ONT.Veip.1.OperationalState")) == 0) ||
       (strncmp(event_name, "Device.X_RDK_ONT.Ploam.RegistrationState",
        sizeof("Device.X_RDK_ONT.Ploam.RegistrationState")) == 0))
    {
        printf("Event got for %s and its value =%s \n", event_name, event_val);
    }

    json_object_put(jobj);
}

// Test subscribing to param(s) and getting async callback(s)
void subscribeEvents(CuTest *tc)
{
   int count = 60;
   int rc;

   // install callback handler
   rc = json_hal_client_subscribe_event(subscribeEventCb,
     "Device.X_RDK_ONT.Veip.1.OperationalState", "onChange");
   CuAssertTrue(tc, (rc == RETURN_OK));

   rc = json_hal_client_subscribe_event(subscribeEventCb,
     "Device.X_RDK_ONT.Ploam.RegistrationState", "onChange");
   CuAssertTrue(tc, (rc == RETURN_OK));

   printf("===== Perform ONU activation and OMCI provisioning now =====\n");
   fflush(stdout);

   // Wait in loop for GPON link to come up and trigger the callback.
   while (gotCallback == 0 && count > 0)
   {
      printf("waiting for callback...(%d)\n", count);
      fflush(stdout);
      sleep(10);
      count--;
   }
   CuAssertTrue(tc, (gotCallback == 1));

   bcmuLog_notice("Passed.\n");
}

#ifdef DMP_X_BROADCOM_COM_GPON_ETHFLOW_1

/** Set input Ethflow parameters, and get output Ethflow parameters.
 ** Make sure the Q-VLAN configuration matches with the OMCI provisioning.
 */
void getEthFlows(CuTest *tc)
{
   // This is a JSON client request buffer as provided by RDK in
   // example_setParameters_msg.json
   char jsonReqs[3][512] =
   {
     "{ \"module\":\"gponhal\", \"version\":\"0.0.1\", \"reqId\":\"100007\", \
        \"action\":\"setParameters\", \"params\": \
      [ { \"name\":\"Device.X_RDK_ONT.Veip.1.EthernetFlow.Ingress.Tagged\", \
          \"type\":\"string\", \"value\":\"Single\" \
      } ] \
      }",
     "{ \"module\":\"gponhal\", \"version\":\"0.0.1\", \"reqId\":\"100008\", \
        \"action\":\"setParameters\", \"params\": \
      [ { \"name\":\"Device.X_RDK_ONT.Veip.1.EthernetFlow.Ingress.Q-VLAN.Vid\", \
          \"type\":\"unsignedInt\", \"value\":\"20\" \
      } ] \
      }",
     "{ \"module\":\"gponhal\", \"version\":\"0.0.1\", \"reqId\":\"100009\", \
        \"action\": \"getParameters\", \"params\": \
      [ {\"name\" : \"Device.X_RDK_ONT.Gem.\" \
      } ] \
      }"
   };
   json_object *jsonReq = NULL;
   int i;
   int rc;

   bcmuLog_notice("getEthFlows starting...");

   for (i = 0; i < 3; i++)
   {
      /* create a json request from json buffer */
      jsonReq = json_tokener_parse(jsonReqs[i]);
      if (jsonReq == NULL)
      {
         bcmuLog_error("Parse of %s failed!", jsonReqs[i]);
      }
      CuAssertTrue(tc, (jsonReq != NULL));

      rc = send_json_rpc_request(jsonReq);
      if (rc != RETURN_OK)
          printf("Test execution failed \n\n");
      else
          printf("Test execution successful \n\n");  // must visually check result, no code to verify for now.

      CuAssertTrue(tc, (rc == RETURN_OK));
   }

   bcmuLog_notice("Passed.\n");
}

#endif /* DMP_X_BROADCOM_COM_GPON_ETHFLOW_1 */


/*
 * Put this function at the bottom of the file.
 * It registers this suite of tests with the main tester.
 */
CuSuite *jsonHalClientGetSuite()
{
   CuSuite *suite = CuSuiteNew("json_hal_client_gpon");

   SUITE_ADD_TEST(suite, initClient);   // this must be run first, inits the client
   SUITE_ADD_TEST(suite, getParameters);
   SUITE_ADD_TEST(suite, subscribeEvents);
#ifdef DMP_X_BROADCOM_COM_GPON_ETHFLOW_1
   SUITE_ADD_TEST(suite, getEthFlows);
#endif /* DMP_X_BROADCOM_COM_GPON_ETHFLOW_1 */

   return suite;
}

