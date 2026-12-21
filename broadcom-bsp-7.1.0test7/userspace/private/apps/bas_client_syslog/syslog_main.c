/*****************************************************************************
 *
 *  Copyright (c) 2024  Broadcom Corporation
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
*********************************************************************/

#include <unistd.h>
#include <signal.h>

#include "bas_syslog.h"


BAS_ClientHandle g_client = NULL;
BAS_EventLoop g_loop = NULL;
BAS_ServiceHandle g_syslogService = NULL;
int g_syslog_connected = 0;

static BAS_Timer syslogEventTimer;
static bool basSyslogStop = false;

extern syslogCsMethodTable_t g_syslogCsMethod[];

void syslog_disconnect(void* context, void* param)
{
    BAS_LOG_MSG(("Client syslog disconnect callback!\n"));
    g_syslog_connected = 0;

    return;
}

void syslog_connect(void* context, void* param)
{
    BAS_LOG_MSG(("Client syslog connect callback!\n"));
    g_syslog_connected = 1;

    return;
}

void syslog_config(void* context, void* param)
{
    BAS_LOG_MSG(("Client syslog config callback!\n"));

    return;
}

static void syslog_sigHandler(int sig)
{
    BAS_LOG_ERROR(("bas_syslog: Caught signal %d\n", sig));
    g_syslog_connected = 0;
    basSyslogStop = true;
}


static void printUsage(void)
{
    printf(
    "usage: bas_syslog [options]\n"
    "\n"
    "-h, --help\n"
    "-d, --debug\t Specifies the debug level (0 all - 6 crit)\n"
    "\n");
}

int main(int argc, char** argv)
{
    int curarg = 1;
    int debug = Bas_DebugMessage;
    BAS_ClientOptions options;
    syslogCsMethodTable_t *csmTbl;
    struct sigaction sigIntHandler;
    int i;

    // Args Parse
    while (argc > curarg)
    {
        if (!strcmp(argv[curarg], "--help") || !strcmp(argv[curarg], "-h"))
        {
            printUsage();
            return 0;
        }
        else if ((!strcmp(argv[curarg], "--debug") || !strcmp(argv[curarg], "-d"))
                && argc > curarg+1)
        {
            debug = atoi(argv[++curarg]);
        }
        curarg++;
    }
    BAS_Log_SetLevel(debug);

    // SigHandler Init
    sigIntHandler.sa_handler = syslog_sigHandler;
    sigemptyset(&sigIntHandler.sa_mask);
    sigIntHandler.sa_flags = 0;

    sigaction(SIGINT, &sigIntHandler, NULL);
    sigaction(SIGQUIT, &sigIntHandler, NULL);
    sigaction(SIGTERM, &sigIntHandler, NULL);

    bas_syslog_init();    

    // BAS Init
    BAS_Client_GetDefaultOptions(&options);
    g_client = BAS_Client_Create(&options);
    BAS_Client_AddConnectCallback(g_client,syslog_connect,NULL);
    BAS_Client_AddDisconnectCallback(g_client,syslog_disconnect,NULL);
    BAS_Client_AddConfigurationChangeCallback(g_client,syslog_config,NULL);


    // Create syslog custom service
    g_syslogService = BAS_Service_Create(SYSLOG_CS_NAME);
    for (i = CS_METHOD_MIN; i < CS_METHOD_MAX; i++)
    {
        csmTbl = &g_syslogCsMethod[i];
        BAS_Service_AddMethod(g_syslogService, csmTbl->method, csmTbl->callback, NULL);
    }
    BAS_Client_AddService(g_client, g_syslogService);

    g_loop = BAS_EventLoop_Create(false, SYSLOG_EVENT_NAME);
    syslogEventTimer = BAS_EventLoop_StartTimer(g_loop, bas_syslog_event_handler, SYSLOG_EVENT_TIMER_MS, SYSLOG_EVENT_TIMER_MS, g_client);
    BAS_EventLoop_Run(g_loop);

    // Start client after everything is done in above
    BAS_Client_Start(g_client);

    while (!basSyslogStop)
    {
        sleep(1);
    }

    BAS_EventLoop_StopTimer(g_loop, syslogEventTimer);
    bas_syslog_uninit();
    BAS_Client_Stop(g_client);
    BAS_Client_Destroy(g_client);
}

