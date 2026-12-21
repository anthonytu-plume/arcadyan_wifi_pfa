/*****************************************************************************
 *
 *  Copyright (c) 2022 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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
 ****************************************************************************/

#include <unistd.h>
#include <signal.h>

#include "bas.h"
#include "bas_client.h"
#include "bas_debug_log.h"
#include "bas_client_eye.h"

static bool eyeStop = false;
BAS_ClientHandle eyeClient = NULL;
BAS_EventLoop eyeEventLoop;
BAS_ServiceHandle eyeServiceHandle = NULL;

void eye_onDisconnect(void *context __attribute__((unused)),
  void *param __attribute__((unused)))
{
    BAS_LOG_MSG(("Client eye disconnect callback\n"));
}

void eye_onConnect(void *context __attribute__((unused)),
  void *param __attribute__((unused)))
{
    BAS_LOG_MSG(("Client eye connect callback\n"));
    eye_configuration_update();
}

void eye_onConfigChanged(void *context __attribute__((unused)),
  void *param __attribute__((unused)))
{
    BAS_LOG_MSG(("Client eye config callback\n"));
    eye_configuration_update();
}

void eye_cmdHandler(BAS_MessageHandle req, BAS_MessageHandle resp,
  void *context __attribute__((unused)))
{
    BAS_ObjectHandle rootObj = NULL;
    BAS_ObjectHandle input = BAS_Message_GetData(req);
    char *cmdReq;
    char *cmdRsp = NULL;

    char * buffer = (char *)malloc(MAX_JSON_SIZE);
   
    /* MetadataHandle is the actual data that goes up to portal */
    rootObj = BAS_Object_Create();

    cmdReq = BAS_Object_GetString(input, "cmd");
    if (cmdReq != NULL)
    {
        if (NULL == buffer)
            cmdRsp = "{\"result\":\"error\"}";
        else
        {
            eyeUtil_procCmd(cmdReq, buffer);
            cmdRsp = buffer;
        }

        BAS_Object_AddString(rootObj, "response", cmdRsp);
    }
    else
    {
        BAS_Object_AddString(rootObj, "response", "Error: can't get the command request.");
    }

    /* passes ownership to caller so no need to close */
    BAS_Message_SetData(resp, rootObj);

    if (NULL != buffer)
    {
        cmdRsp = NULL;
        free(buffer);
    }
    
    BAS_LOG_MSG(("Remote Debug Service sends a response to the server.\n"));
}

static void eye_sigHandler(int sig)
{
    BAS_LOG_ERROR(("bas_eye: Caught signal %d\n", sig));

    eyeStop = true;
}

static void printUsage(void)
{
    printf(
    "usage: bas_eye [options]\n"
    "\n"
    "-h, --help\n"
    "-d, --debug\t Specifies the debug level (0 all - 6 crit)\n"
    "\n");
}

int main(int argc, char **argv)
{
    int curarg = 1;
    int debugLevel = Bas_DebugError;
    BAS_ClientOptions options;
    struct sigaction sigIntHandler;

    /* Ignore broken pipes. */
    (void)signal(SIGINT, SIG_IGN);
    (void)signal(SIGPIPE, SIG_IGN);

    /* SigHandler Init */
    sigIntHandler.sa_handler = eye_sigHandler;
    sigemptyset(&sigIntHandler.sa_mask);
    sigIntHandler.sa_flags = 0;

    sigaction(SIGQUIT, &sigIntHandler, NULL);
    sigaction(SIGTERM, &sigIntHandler, NULL);

    /* Args Parse */
    while (argc > curarg)
    {
        if (!strcmp(argv[curarg], "--help") || !strcmp(argv[curarg], "-h"))
        {
            printUsage();
            return 0;
        }
        else if ((!strcmp(argv[curarg], "--debug") || !strcmp(argv[curarg], "-d"))
          && (argc > curarg+1))
        {
            debugLevel = atoi(argv[++curarg]);
        }
        curarg++;
    }

    BAS_Log_SetLevel(debugLevel);

    eye_event_Init();

    /* BAS Init */
    BAS_Client_GetDefaultOptions(&options);
    eyeClient = BAS_Client_Create(&options);
    BAS_Client_AddConnectCallback(eyeClient, eye_onConnect, NULL);
    BAS_Client_AddDisconnectCallback(eyeClient, eye_onDisconnect, NULL);
    BAS_Client_AddConfigurationChangeCallback(eyeClient, eye_onConfigChanged, NULL);
    BAS_Client_Start(eyeClient);

    /* Register datasets the remote debug service client supports.
       No dataset for now

       Create custom remote debug service */
    eyeServiceHandle = BAS_Service_Create(EYE_SERVICE_NAME);
    BAS_Service_AddMethod(eyeServiceHandle, EYE_METHOD_RUN_TEST, eye_cmdHandler, NULL);
    BAS_Client_AddService(eyeClient, eyeServiceHandle);

    /* Use a BAS eventloop to check for notifications
       The first parameter tells eventloop to create its own thread and
       not use the caller's */
    eyeEventLoop = BAS_EventLoop_Create(false, EYE_EVENT_LOOP_NAME);
    BAS_EventLoop_Run(eyeEventLoop);

    while (!eyeStop)
    {
        sleep(1);
    }

    BAS_EventLoop_Stop(eyeEventLoop);
    BAS_Client_Stop(eyeClient);
    BAS_Client_Destroy(eyeClient);
}
