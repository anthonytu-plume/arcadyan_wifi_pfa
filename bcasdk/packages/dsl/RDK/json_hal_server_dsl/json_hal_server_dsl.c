/***********************************************************************
 *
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

/*!\file json_hal_server_dsl.c
 * \brief This is a little app skeleton which initializes
 *        RDK provided libraries and Broadcom specific libraries which work
 *        together to implement the json_hal_server.  Note that both the RDK
 *        and Broadcom libraries will create some threads, which do all the
 *        work by executing various callback and library code.
 *        With just a few minor modifications, this app skeleton can be used
 *        to implement the GPON and Voice versions of the json_hal_server.
 *        From an architectural perspective, this RDK json_hal_server_dsl is
 *        similar to the dsl_md in the BDK architecture.
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/types.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <string.h>
#include <errno.h>

#include "json_hal_server.h"


// The following header files are from Broadcom
#include "bcm_ulog.h"
#include "bcm_comp_md.h"
#include "bcm_generic_dsl_hal.h"
#include "json_hal_server_glue.h"  // for the BCM callback functions


static int got_signalNum = 0;

static void sig_handler(int signo)
{
    // it is not 100% safe to call printf (or any other non-reentrant function)
    // inside a signal handle, although it probably works most of the time.
    // To be 100% correct, just set a variable here and return.
    // printf("json_hal_server_dsl: got signal %d\n", signo);
    got_signalNum = signo;
    return;
}

static void usage(void)
{
    printf("Usage: json_hal_server_dsl [-v verbosity] <fullpath_to_config_file> \n");
    printf("  e.g. json_hal_server_dsl -v 2 /etc/json_hal/json_hal_server_dsl_config.json &\n");
    printf("  verbosity: 0=errors only; 1=sparse; 2=full debug\n");
    exit(-1);
}

int main(int argc, char **argv)
{
    char *configFile = NULL;
    int opt, verbosity=0;
    int rc = RETURN_ERR;
    DslHalConfig dslHalConfig;

    // Linux may deliver a signal to any thread in a multi-threaded process,
    // but we only want the main thread to handle these signals.  So first
    // block/ignore these signals so that all threads created after this point
    // will inherit the SIG_IGN setting.  Then below, we enable the
    // signal handler for the main thread only (each thread has its own signal
    // mask) to ensure the signal is delivered to the main thread.
    signal(SIGINT, SIG_IGN);
    signal(SIGTERM, SIG_IGN);
    signal(SIGUSR1, SIG_IGN);

    while ((opt = getopt(argc, argv, "v:")) != -1)
    {
        switch (opt)
        {
            case 'v':
                verbosity = atoi(optarg);
                break;
            default:
                usage();
                break;
       }
    }
    if (optind >= argc)
    {
        usage();
    }

    configFile = argv[optind];
    printf("%s starting with config file %s\n", argv[0], configFile);

    /**
     * RPC Server Initialisation.
     * Entry point for the server. Initialise the server software.
     */
    rc = json_hal_server_init(configFile);
    if (rc != RETURN_OK)
    {
       bcmuLog_error("json_hal_server_init (%s) failed", configFile);
       exit(-1);
    }

    // Since this is a multi-threaded app, add threadId to log lines.
    bcmuLog_setHdrMask(BCMULOG_DEFAULT_HDRMASK|BCMULOG_HDRMASK_THREAD_ID);
    if (verbosity == 0)
    {
        bcmuLog_setLevel(BCMULOG_LEVEL_ERR);
    }
    else if (verbosity == 1)
    {
        bcmuLog_setLevel(BCMULOG_LEVEL_NOTICE);
    }
    else
    {
        bcmuLog_setLevel(BCMULOG_LEVEL_DEBUG);
    }
    // set name explicitly because it is too long for auto-set from /proc
    bcmuLog_setName("json_hal_server_dsl");

    memset(&dslHalConfig, 0, sizeof(dslHalConfig));
    // JSON HAL server only cares about this callback for getting notified
    // of subscribed param value changes.
    dslHalConfig.publishKeyValueFp = json_hal_server_glue_publishKeyValueCb;
    dslHalConfig.serverEid = EID_JSON_HAL_SERVER_DSL;
    // dsl_hal_init will also start its own hal thread (as well as all the
    // other apps associated with DSL, e.g. dsl_ssk, bcm_msgd).
    {
       BcmRet ret;
       ret = dsl_hal_init(&dslHalConfig, verbosity);
       if (ret != BCMRET_SUCCESS)
       {
          bcmuLog_error("dsl_hal_init failed, ret=%d", ret);
          exit(-1);
       }
    }

    /**
     *  Register RPC methods and its callback function.
     *  Register all the supported methods and its action callback with rpc server library.
     */
    json_hal_server_glue_init(dslHalConfig.serverMsgHandle);
    json_hal_server_register_action_callback("getSchema", json_hal_server_glue_getSchemaCb);
    json_hal_server_register_action_callback("getParameters", json_hal_server_glue_getParametersCb);
    json_hal_server_register_action_callback("setParameters", json_hal_server_glue_setParametersCb);
    json_hal_server_register_action_callback("deleteObject", json_hal_server_glue_deleteObjectCb);
    json_hal_server_register_action_callback("subscribeEvent", json_hal_server_glue_subscribeEventCb);

    /**
     *  Started the server socket.
     *  Server socket created and listen for the client connections at this point.
     * // BRCM: json_hal_server_run creates another thread to handle the server socket.
     **/
    rc = json_hal_server_run();
    if (rc != RETURN_OK)
    {
       bcmuLog_error("json_hal_server_run failed!");
       exit(-1);
    }

    /* Signal Handling for the main thread only. */
    signal(SIGINT, sig_handler);
    signal(SIGTERM, sig_handler);
    signal(SIGUSR1, sig_handler);

    // BRCM: the main thread just sits here and waits to be killed.
    // BRCM: the example code from RDK did not daemonize, maybe because
    // systemd expects that?  When we run in BDK, just add & at end of command
    // line to run in background.
    while (1)
    {
        unsigned int rc;
        rc = sleep(900000);
        if ((rc != 0) &&
            (errno == EINTR) &&
            ((got_signalNum == SIGINT) || (got_signalNum == SIGTERM) || (got_signalNum == SIGUSR1)))
        {
            printf("json_hal_server_dsl: got signalNum %d in main thread, cleanup and exit\n",
                   got_signalNum);
            json_hal_server_terminate();
            {
                UINT32 timeoutMs=1000;  // 1 sec, same as dsl_md.sh
                compMd_sendTerminateMsg(dslHalConfig.serverMsgHandle,
                                        EID_DSL_HAL_THREAD, timeoutMs);
            }
            exit(0);
        }
    }
    return 0;
}

