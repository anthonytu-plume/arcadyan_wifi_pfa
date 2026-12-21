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


// This file will pretend to be the JSON HAL Client (voice), and will test the
// JSON HAL Server (voice).  Before running this test,
// 0. Ensure _loader_ image is used (bcm963158GV_RDK_TR104v2_nand128_ubifs_loader_update.pkgtb) 
//    to avoid possible issues with uboot loader mismatch/improper NVRAM cleanup in the next step
//   
//    BDK test instructions
//
// 1. Remove existing configuration by typing "rm /data/psi*" and "reboot".
//    This step is important because VoIPProfile object must be created with instance ID of 1. 
//    Or, do "sdk restoredefault" in uboot prompt
// 2. After system reboots, go to busybox shell and type "/etc/init.d/voice_md.sh stop"
// 3. In busybox, "killall voice" to kill voice app processes
// 3. json_hal_server_voice /etc/json_hal/json_hal_server_voice_config.json &
// 4. cutest_json_hal_client_voice -v 1 /etc/json_hal/json_hal_server_voice_config.json
//    This will run the first 6 tests (should pass), and start timer waiting for the callback trigger
// 5. Callback needs to be manually triggered:
//    - In busybox, type "voice_mdmcli". This is required as voice_md is killed and we need to 
//      access voice MDM directly (not through DBUS/remote_objd)
//    - In mdmcli, trigger callback by writing a new VoIPProfile name:
//      mdm setpv Device.Services.VoiceService.1.VoIPProfile.1.Name NewName

//    RDK test instructions
//
// 1. Remove existing configuration by typing "rm /data/psi*" and "reboot".
//    This step is important because VoIPProfile object must be created with instance ID of 1. 
//    Or, do "sdk restoredefault" in uboot prompt
// 2. Enter "systemctl stop CcspPandMSsp.service" to get rid of unrelated printing
// 3. Enter "systemctl stop CcspMtaAgentSsp.service" to stop MTA agent service
// 4. json_hal_server_voice /etc/json_hal/json_hal_server_voice_config.json &
// 5. cutest_json_hal_client_voice -v 1 /etc/json_hal/json_hal_server_voice_config.json
//    This will run the first 6 tests (should pass), and start timer waiting for the callback trigger
// 6. Callback needs to be manually triggered:
//    - In busybox, type "voice_mdmcli". This is required as voice_md is killed and we need to 
//      access voice MDM directly (not through DBUS/remote_objd)
//    - In mdmcli, trigger callback by writing a new VoIPProfile name:
//      mdm setpv Device.Services.VoiceService.1.VoIPProfile.1.Name NewName


UINT32 prevAddInstance=1;

// Set in main() from command line arg
char configFile[1024];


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
            sleep(2);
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

/* Callback for the firewall rules.
 */
static void firewallCb(const char *msg, const int len)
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

    printf("Got firewall callback!! (msg=%s)\n", msg);

    // Parse the received JSON message and extract the event name, and value.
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

    if (strcmp(event_name, "X_RDK_Firewall_Rule_Data") == 0)
    {
        printf("Event %s and its value = [%s]\n", event_name, event_val);
    }

    //  TODO: Set the firewall here given event_val

    json_object_put(jobj);
}

/** JSON HAL subscribeEvent to firewall events
 */
void subscribeEvent_Firewall(CuTest *tc)
{
   int rc;
   bcmuLog_notice("Starting...");

   printf("===> Calling subscribeEvent on X_RDK_Firewall_Rule_Data ...\n");

   // install callback handler
   // TODO: JSON server update may change the firewall event_name.
   // TODO: JSON server needs to implement onChangeWaitResponse (if same name)
   rc = json_hal_client_subscribe_event(firewallCb, "X_RDK_Firewall_Rule_Data", "onChangeWaitResponse");

   fflush(stdout);

   CuAssertTrue(tc, (rc == RETURN_OK));

   // NOTE: This test does not wait for the firewall callback (i.e. publishEvent) from the JSON server
   // because for the event to trigger from voice server, need to be in non-LAN mode.  Also, voice
   // needs to be started via voice manager (not implemented yet).
   // So for now, just check the subscribe result.

   bcmuLog_notice("Passed.");
}

/** JSON HAL getParameters means getParameterValues
 * Get the first VoiceService capabilities.
 */
void getParameters(CuTest *tc)
{
   // This is a JSON client request buffer as provided by RDK in
   // example_getParameters_msg.json
   char jsonReqBuf[] = "{ \"module\": \"voicehal\", "
                         "\"version\": \"0.0.1\", "
                         "\"reqId\" : \"100001\", "
                         "\"action\": \"getParameters\", "
                         "\"params\": [ "
#ifdef DMP_VOICE_SERVICE_2
                         "{\"name\" : \"Device.Services.VoiceService.1.Capabilities.SIP.Client.\"} "
#else
                         "{\"name\" : \"Device.Services.VoiceService.1.Capabilities.SIP.\"} "
#endif
                         "] "
                       "}";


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


/** this is just a helper function to check whether the Device.Services.VoiceService.1.VoiceProfile.3.
 *  or Device.Services.VoiceService.1.VoIPProfile.2.
 *  object is present or not.  Not present does not mean failure.
 *  Requires engineer to manually verify the results.
 */
void checkVoiceProfilePresent()
{
   char jsonReqBuf[] = "{ \"module\": \"voicehal\", "
                         "\"version\": \"0.0.1\", "
                         "\"reqId\" : \"100099\", "
                         "\"action\": \"getParameters\", "
                         "\"params\": [ "
#ifdef DMP_VOICE_SERVICE_2
                         "{\"name\": \"Device.Services.VoiceService.1.VoIPProfile.2.\"} "
#else
                         "{\"name\": \"Device.Services.VoiceService.1.VoiceProfile.3.\"} "
#endif
                         "] "
                       "}";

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


/** This test deletes the newly created VoIPProfile.2, or VoiceProfile.3 object.
 */
void deleteObject(CuTest *tc)
{
   bcmuLog_notice("Starting...");

#ifdef DMP_VOICE_SERVICE_2
   printf("===> Calling getParameters on Device.Services.VoiceService.1.VoIPProfile.2. to verify it is present...\n");
#else
   printf("===> Calling getParameters on Device.Services.VoiceService.1.VoiceProfile.3. to verify it is present...\n");
#endif

   checkVoiceProfilePresent();

   {
      json_object *jsonReq = NULL;
      int rc;
      char jsonReqBuf[] = "{ \"module\": \"voicehal\", "
                            "\"version\": \"0.0.1\", "
                            "\"reqId\" : \"100003\", "
                            "\"action\": \"deleteObject\", "
                            "\"params\": [ "
#ifdef DMP_VOICE_SERVICE_2
                            "{\"name\" : \"Device.Services.VoiceService.1.VoIPProfile.2.\"} "
#else
                            "{\"name\" : \"Device.Services.VoiceService.1.VoiceProfile.3.\"} "
#endif
                            "] "
                          "}";

      /* create a json request from json buffer */
      jsonReq = json_tokener_parse(jsonReqBuf);
      if (jsonReq == NULL)
      {
         bcmuLog_error("Parse of %s failed!", jsonReqBuf);
      }
      CuAssertTrue(tc, (jsonReq != NULL));

      printf("===> Calling deleteObject on Device.Services.VoiceService.1.VoiceProfile.3. to delete it...\n");

      rc = send_json_rpc_request(jsonReq);
      if (rc != RETURN_OK)
         printf("Send of json req failed \n");
      else
         printf("Send of json req succeeded \n");  // must visually check result, no code to verify for now.

      CuAssertTrue(tc, (rc == RETURN_OK));
   }

#ifdef DMP_VOICE_SERVICE_2
   printf("===> Calling getParameters on Device.Services.VoiceService.1.VoIPProfile.2. to verify it has been deleted...\n");
#else
   printf("===> Calling getParameters on Device.Services.VoiceService.1.VoiceProfile.3. to verify it has been deleted...\n");
#endif
   checkVoiceProfilePresent();

   bcmuLog_notice("Passed.");
}


/** JSON HAL setParameters.
 *  Since this is the first time setParameters is called with Device.Services.VoiceService.1.VoiceProfile.3.
 *  (or Device.Services.VoiceService.1.VoIPProfile.2.)
 *  the server code is supposed to create the new object.
 */
void setParametersWithAdd(CuTest *tc)
{
   // This is a simplied version of the example provided in example_setParameters_msg.json.
   char jsonReqBuf[] = "{ \"module\": \"voicehal\", "
                         "\"version\": \"0.0.1\", "
                         "\"reqId\" : \"100008\", "
                         "\"action\": \"setParameters\", "
                         "\"params\": [ "
#ifdef DMP_VOICE_SERVICE_2
                         "{\"name\": \"Device.Services.VoiceService.1.VoIPProfile.2.Name\", "
#else
                         "{\"name\": \"Device.Services.VoiceService.1.VoiceProfile.3.Name\", "
#endif
                         "\"type\": \"string\", "
                         "\"value\": \"TestVPNameAAABBBCCC\"} "
                         "] "
                       "}";

   json_object *jsonReq = NULL;
   int rc;

   bcmuLog_notice("Starting...");

#ifdef DMP_VOICE_SERVICE_2
   printf("===> Calling getParameters on Device.Services.VoiceService.1.VoIPProfile.2. to verify it is not present...\n");
#else
   printf("===> Calling getParameters on Device.Services.VoiceService.1.VoiceProfile.3. to verify it is not present...\n");
#endif
   checkVoiceProfilePresent();

   /* create a json request from json buffer */
   jsonReq = json_tokener_parse(jsonReqBuf);
   if (jsonReq == NULL)
   {
      bcmuLog_error("Parse of %s failed!", jsonReqBuf);
   }
   CuAssertTrue(tc, (jsonReq != NULL));

   // This set will create the object and enable it.
#ifdef DMP_VOICE_SERVICE_2
   printf("===> create and set Device.Services.VoiceService.1.VoIPProfile.2. ...\n");
#else
   printf("===> create and set Device.Services.VoiceService.1.VoiceProfile.3. ...\n");
#endif

   rc = send_json_rpc_request(jsonReq);
   if (rc != RETURN_OK)
       printf("Test execution failed \n");
   else
       printf("Test execution successful \n");  // must visually check result, no code to verify for now.

   CuAssertTrue(tc, (rc == RETURN_OK));

#ifdef DMP_VOICE_SERVICE_2
   printf("===> Calling getParameters on Device.Services.VoiceService.1.VoIPProfile.2. to verify it has been created and enabled...\n");
#else
   printf("===> Calling getParameters on Device.Services.VoiceService.1.VoiceProfile.3. to verify it has been created and enabled...\n");
#endif
   checkVoiceProfilePresent();

   bcmuLog_notice("Passed.");
}



/** Do a set on an existing object.  Obviously, this will not create it.
 * This test changes the name of an existing VoIPProfile or VoiceProfile object.
 */
void setParameters(CuTest *tc)
{
   char jsonReqBuf[] = "{ \"module\": \"voicehal\", "
                         "\"version\": \"0.0.1\", "
                         "\"reqId\" : \"100009\", "
                         "\"action\": \"setParameters\", "
                         "\"params\": [ "
#ifdef DMP_VOICE_SERVICE_2
                         "{\"name\": \"Device.Services.VoiceService.1.VoIPProfile.2.Name\", "
#else
                         "{\"name\": \"Device.Services.VoiceService.1.VoiceProfile.3.Name\", "
#endif
                         "\"type\":\"string\", "
                         "\"value\": \"AnotherNameXXXYYYZZZ\" } "
                         "] "
                       "}";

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

#ifdef DMP_VOICE_SERVICE_2
   printf("===> Calling setParameters on Device.Services.VoiceService.1.VoIPProfile.2.Name to change name...\n");
#else
   printf("===> Calling setParameters on Device.Services.VoiceService.1.VoiceProfile.3.Name to change name...\n");
#endif

   // This time, we will disable the Device.Services.VoiceService.1.VoiceProfile.3. object.
   rc = send_json_rpc_request(jsonReq);
   if (rc != RETURN_OK)
       printf("Test execution failed \n");
   else
       printf("Test execution successful \n");  // must visually check result, no code to verify for now.

   CuAssertTrue(tc, (rc == RETURN_OK));

#ifdef DMP_VOICE_SERVICE_2
   printf("===> Calling getParameters on Device.Services.VoiceService.1.VoIPProfile.2. to verify name has been changed...\n");
#else
   printf("===> Calling getParameters on Device.Services.VoiceService.1.VoiceProfile.3. to verify name has been changed...\n");
#endif
   checkVoiceProfilePresent();

   bcmuLog_notice("Passed.");
}


/** This is the callback function registered with json_hal_client.
 * This function will be called when the VoIPProfile.1.Name or VoiceProfile.1.Name
 * is changed.
 */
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

#ifdef DMP_VOICE_SERVICE_2
    if (strncmp(event_name,
                "Device.Services.VoiceService.1.VoIPProfile.1.Name",
                sizeof("Device.Services.VoiceService.1.VoIPProfile.1.Name")) == 0)
#else
    if (strncmp(event_name,
                "Device.Services.VoiceService.1.VoiceProfile.1.Name",
                sizeof("Device.Services.VoiceService.1.VoiceProfile.1.Name")) == 0)
#endif
    {
        printf("Event got for %s and its value =%s \n", event_name, event_val);
    }

    json_object_put(jobj);
}

/** Test subscribing to a param and getting an async callback
 * In this test, subscribe to VoIPProfile.1.Name or VoiceProfile.1.Name and
 * wait for the callback to be triggered.
 */
void subscribeEvent_WaitForPublishEvent(CuTest *tc)
{
   int count = 15;

   bcmuLog_notice("Starting...");

#ifdef DMP_VOICE_SERVICE_2
   printf("===> Calling subscribeEvent on Device.Services.VoiceService.1.VoIPProfile.1.Name ...\n");
#else
   printf("===> Calling subscribeEvent on Device.Services.VoiceService.1.VoiceProfile.1.Name ...\n");
#endif

   // install callback handler
   // BRCM: use Status and not LinkStatus
#ifdef DMP_VOICE_SERVICE_2
   json_hal_client_subscribe_event(subscribeEventCb, "Device.Services.VoiceService.1.VoIPProfile.1.Name", "onChange");
   printf("===== Trigger the event... in  voice_mdmcli \"mdm setpv Device.Services.VoiceService.1.VoIPProfile.1.Name NewName\" =====\n");
#else
   json_hal_client_subscribe_event(subscribeEventCb, "Device.Services.VoiceService.1.VoiceProfile.1.Name", "onChange");
   printf("===== Trigger the event... in  voice_mdmcli \"mdm setpv Device.Services.VoiceService.1.VoiceProfile.1.Name NewName\" =====\n");
#endif

   fflush(stdout);

   // Wait in loop for voice to trigger the callback.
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

void setParameters_tvm(CuTest *tc)
{
   char jsonReqBuf[] = "{ \"module\": \"voicehal\", "
                         "\"version\": \"0.0.1\", "
                         "\"reqId\" : \"100009\", "
                         "\"action\": \"setParameters\", "
                         "\"params\": [ "
                         "{\"name\": \"Device.Services.VoiceService.1.X_RDK_BoundIfName\", "
                         "\"type\":\"string\", "
                         "\"value\": \"LAN\" }, "
                         "{\"name\": \"Device.Services.VoiceService.1.X_RDK_IpAddressFamily\", "
                         "\"type\":\"string\", "
                         "\"value\": \"IPv4\" }, "
                         "{\"name\": \"Device.Services.VoiceService.1.VoIPProfile.1.Name\", "
                         "\"type\":\"string\", "
                         "\"value\": \"AnotherNameXXXYYYZZZ\" }, "
                         "{\"name\": \"Device.Services.VoiceService.1.SIP.Network.1.RegistrarServer\", "
                         "\"type\":\"string\", "
                         "\"value\": \"192.168.2.160\" }, "
                         "{\"name\": \"Device.Services.VoiceService.1.SIP.Network.1.ProxyServer\", "
                         "\"type\":\"string\", "
                         "\"value\": \"192.168.2.160\" }, "
                         "{\"name\": \"Device.Services.VoiceService.1.SIP.Client.1.AuthPassword\", "
                         "\"type\":\"string\", "
                         "\"value\": \"default_value_pwd\" }, "
                         "{\"name\": \"Device.Services.VoiceService.1.SIP.Client.1.AuthUserName\", "
                         "\"type\":\"string\", "
                         "\"value\": \"1156\" } "
                         "] "
                       "}";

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

void setParameters_tvm_ip_enable(CuTest *tc)
{
   // This is a JSON client request buffer to set IP parameters and send X_RDK_Enable to voice,
   //  as Telco Voice Manager does it 
   char jsonReqBuf[] = "{ \"module\": \"voicehal\", "
                         "\"version\": \"0.0.1\", "
                         "\"reqId\" : \"00000102\", "
                         "\"action\": \"setParameters\", "
                         "\"params\": [ "
                         "{\"name\": \"Device.Services.VoiceService.1.X_RDK_Enable\", "
                         "\"type\":\"unsignedInt\", "
                         "\"value\": \"1\" }, "
                         //"{\"name\": \"Device.Services.VoiceService.1.Device.Services.VoiceService.1.X_RDK_DnsServers\", "
                         //"\"type\":\"string\", "
                         //"\"value\": \"0.0.0.0,0.0.0.0\" }, "
                         "{\"name\": \"Device.Services.VoiceService.1.X_RDK_BoundIpAddr\", "
                         "\"type\":\"string\", "
                         "\"value\": \"192.168.2.156\" }, "
                         "{\"name\": \"Device.Services.VoiceService.1.X_RDK_IpAddressFamily\", "
                         "\"type\":\"string\", "
                         "\"value\": \"IPv4\" } "
                         "] "
                       "}";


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
   
   /* Sleep for 5 seconds to mimick 'ifUp' delay */
   sleep(5);

   rc = send_json_rpc_request(jsonReq);
   if (rc != RETURN_OK)
       printf("Test execution failed \n");
   else
       printf("Test execution successful \n");  // must visually check result, no code to verify for now.

   CuAssertTrue(tc, (rc == RETURN_OK));
   bcmuLog_notice("Passed.");
}

/** JSON HAL getParameters means getParameterValues
 * Get the first VoiceService capabilities.
 */
void getParameters_tvm(CuTest *tc)
{
   // This is a JSON client request buffer as provided by RDK in
   // example_getParameters_msg.json
   char jsonReqBuf[] = "{ \"module\": \"voicehal\", "
                         "\"version\": \"0.0.1\", "
                         "\"reqId\" : \"00000103\", "
                         "\"action\": \"getParameters\", "
                         "\"params\": [ "
                         "{\"name\" : \"Device.Services.VoiceService.1.\"} "

                         "] "
                       "}";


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

/*
 * Put this function at the bottom of the file.
 * It registers this suite of tests with the main tester.
 */
CuSuite *jsonHalClientGetSuite(int rdkOption)
{
   CuSuite *suite = CuSuiteNew("json_hal_client_voice");

   SUITE_ADD_TEST(suite, initClient);   // this must be run first, inits the client

   // Sample test to subscribe to firewall data
   // TODO: Need update to JSON HAL server.
   if (rdkOption)
   {
#ifdef DMP_VOICE_SERVICE_2
      /* Add special RDK test options */
      printf("Running RDK tests...\n");

      /* These tests are intended to replicate the actions taken by Telco Voice Manager. They
       *  set the basic voice parameters, then obtain a full voice MDM configuration, and then enable
       *  voice by configuring IP address and providing X_RDK_Enable flag. 
       * This test does not automatically verify that all configured parameters have been set correctly.
       *  This verification can be done by the engineer manually, like in other tests from the cutest suite 
       */
      SUITE_ADD_TEST(suite, setParameters_tvm);
      SUITE_ADD_TEST(suite, getParameters_tvm);
      SUITE_ADD_TEST(suite, setParameters_tvm_ip_enable);
#else
      printf("RDK TVM tests are only available for TR-104v2\n");
#endif
   }
   else
   {
      SUITE_ADD_TEST(suite, subscribeEvent_Firewall);

      SUITE_ADD_TEST(suite, getParameters);
      SUITE_ADD_TEST(suite, setParametersWithAdd);
      SUITE_ADD_TEST(suite, setParameters);
      SUITE_ADD_TEST(suite, deleteObject);
      SUITE_ADD_TEST(suite, subscribeEvent_WaitForPublishEvent);
   }
   return suite;
}
