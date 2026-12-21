/***********************************************************************
 *
 *  Copyright (c) 2021  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2014:proprietary:standard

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

#if defined(CONFIG_BRCM_OPENWRT)
#ifdef SUPPORT_WEB_SOCKETS
#ifdef DMP_X_BROADCOM_COM_SPDSVC_1


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "libwebsockets.h"
#include "wsd_main.h"
#include "genutil_validate.h"

#define MDMVS_CLIENT_SEND    "client_send"
#define MDMVS_CLIENT_BW      "client_bw"
#define MDMVS_BIN            "Bin"
#define MDMVS_RAMP           "Ramp"
#define MDMVS_FAST           "Fast"
#define MDMVS_RXRATE         "RxRate"
//#define SPDSVC_RESULT_FILE   "/tmp/spdsvcResult"
#define SPDSVC_EVENT_FILE    "/tmp/spdsvcEvent"

enum {
    SPDSVC_CLIENT_SEND,
    SPDSVC_CLIENT_BW,
    SPDSVC_SERVER
};

/*
 * Reject shell metacharacters in serverAddr before it is interpolated into
 * the command string (see SWBCACPE-72574). Allow hostname / IPv4 / IPv6 literals.
 */
static int wsd_server_addr_valid(const char *addr)
{
    if (addr[0] == '\0')
        return 0;
    return genutil_validateServerAddress(addr);
}


void wsd_parse_speed_service_info
    (const char *info,
     struct psd_speed_service *psd)
{
    char strTcpPort[BUFLEN_8];
    char strDuration[BUFLEN_8];
    char strPktLength[BUFLEN_8];
    char strKbps[BUFLEN_16];
    char strSteps[BUFLEN_8];
    char strLoss[BUFLEN_8];
    char strLatency[BUFLEN_8];
    char strLossPercentage[BUFLEN_8];

    // parse speed service information with '|' as delimeter
    sscanf(info,
            "%15[^|]|%31[^|]|%7[^|]|%15[^|]|%15[^|]|%7[^|]|%7[^|]|%15[^|]|%7[^|]|%7[^|]|%7[^|]|%7[^|]|%7s",
            psd->mode, psd->serverAddr, strTcpPort, psd->direction,
            psd->dataPath, strDuration, strPktLength, strKbps,
            psd->algorithm, strSteps, strLoss, strLatency, strLossPercentage);

    sscanf(strTcpPort, "%u", &(psd->tcpPort));
    sscanf(strDuration, "%u", &(psd->duration));
    sscanf(strPktLength, "%u", &(psd->pktLength));
    sscanf(strKbps, "%u", &(psd->kbps));
    sscanf(strSteps, "%u", &(psd->steps));
    sscanf(strLoss, "%u", &(psd->loss));
    sscanf(strLatency, "%d", &(psd->latency));
    sscanf(strLossPercentage, "%u", &(psd->lossPercentage));

    /*
       printf("info=%s\nmode=%s, direction=%s, serverAddr=%s, dataPath=%s, algorithm=%s\ntcpPort=%s, duration=%s, pktLength=%s, kbps=%s, steps=%s, loss=%s, latency=%s\n\n",
       info, psd->mode, psd->direction, psd->serverAddr, psd->dataPath, psd->algorithm,
       strTcpPort, strDuration, strPktLength, strKbps, strSteps, strLoss, strLatency);
       */
}


int assemble_cmd(const struct psd_speed_service *psd, char *command)
{
    char *ptr = command;
    int mode;

    ptr += sprintf(command, "speedsvc ");

    /* check dataPath */
    if (psd->dataPath[0] == '\0')
    {
        bcmuLog_error("dataPath is not assigned");
        return -1;
    }

    if (psd->dataPath[0] == 'H')
        ptr += sprintf(ptr, "client ");
    else
        ptr += sprintf(ptr, "client-sw ");

    /* check the testing mode */
    if (strcmp(psd->mode, MDMVS_CLIENT_SEND) == 0)
    {
        ptr += sprintf(ptr, "send ");
        mode = SPDSVC_CLIENT_SEND;
    }
    else if (strcmp(psd->mode, MDMVS_CLIENT_BW) == 0)
    {
        ptr += sprintf(ptr, "bw ");
        mode = SPDSVC_CLIENT_BW;
    }
    else
    {
        bcmuLog_error("speed test mode is invalid");
        return -1;
    }

    if (mode == SPDSVC_CLIENT_SEND || mode == SPDSVC_CLIENT_BW)
    {
        /* check direction */
        if (psd->direction[0] == '\0')
        {
            bcmuLog_error("direction is not assigned");
            return -1;
        }

        if (psd->direction[0] == 'u')
            ptr += sprintf(ptr, "us ");
        else
            ptr += sprintf(ptr, "ds ");

        /* check server ip port*/
        if (psd->serverAddr[0] == '\0')
        {
            bcmuLog_error("invalid server IP address");
            return -1;
        }
        if (psd->tcpPort == 0)
        {
            bcmuLog_error("invalid TCP port number");
            return -1;
        }
        ptr += sprintf(ptr, "%s %u ",
                psd->serverAddr,
                psd->tcpPort);

        ptr += sprintf(ptr, "%u %u %u",
                psd->duration,
                psd->pktLength,
                psd->kbps);

        /* band width test only parameters: algo, steps, loss rate */
        if (mode == SPDSVC_CLIENT_BW)
        {
            if (strcmp(psd->algorithm, MDMVS_BIN) == 0)
            {
                if (psd->latency == -1)
                    ptr += sprintf(ptr, " %s %u %u",
                            "bin",
                            psd->steps,
                            psd->loss);
                else
                    ptr += sprintf(ptr, " %s %u %u %d",
                            "bin",
                            psd->steps,
                            psd->loss,
                            psd->latency);
            }
            if (strcmp(psd->algorithm, MDMVS_RAMP) == 0)
            {
                if (psd->latency == -1)
                    ptr += sprintf(ptr, " %s %u %u",
                            "ramp",
                            psd->steps,
                            psd->lossPercentage);
                else
                    ptr += sprintf(ptr, " %s %u %u %d",
                            "ramp",
                            psd->steps,
                            psd->lossPercentage,
                            psd->latency);
            }
            else if (strcmp(psd->algorithm, MDMVS_FAST) == 0)
            {
                ptr += sprintf(ptr, " %s %u %u", "fast", psd->steps, psd->loss);
            }
            else if (strcmp(psd->algorithm, MDMVS_RXRATE) == 0)
            {
                ptr += sprintf(ptr, " rxrate");
            }
        }

        bcmuLog_debug("final assemble command:[%s]", command);
    }
    else
    {
        return -1;
    }
    return 0;
}


int wsd_run_speed_test(const struct psd_speed_service *psd)
{
    char cmd[256] = {0};
    int ret = 0;
    bcmuLog_debug("Enter %s...", __FUNCTION__);

    printf("mode=%s, direction=%s, serverAddr=%s, dataPath=%s, algorithm=%s\ntcpPort=%d, duration=%d, pktLength=%d, kbps=%d, steps=%d, loss=%d, latency=%d, lossPercentage=%d\n\n",
            psd->mode, psd->direction, psd->serverAddr, psd->dataPath, psd->algorithm,
            psd->tcpPort, psd->duration, psd->pktLength, psd->kbps, psd->steps, psd->loss, psd->latency, psd->lossPercentage);

    //system("speedsvc client bw us 192.168.1.110 8005 1000 1472 100000 bin 8 0");
    //system("speedsvc client bw ds 192.168.1.110 8005 1000 1472 100000 fast 8 2");
    //system("speedsvc client bw us 192.168.1.237 8005 1000 1472 200000 rxrate");
    if (!wsd_server_addr_valid(psd->serverAddr))
    {
        bcmuLog_debug("%s: invalid serverAddr, aborting", __FUNCTION__);
        return -1;
    }
    ret = assemble_cmd(psd, cmd);
    if (ret != 0)
    {
        printf("assemble_cmd failed!");
        return -1;
    }
    system(cmd);

    bcmuLog_debug("Exit %s...", __FUNCTION__);
    return 0;
}


int wsd_callback_speed_service (struct lws *wsi, enum lws_callback_reasons reason,
        void *user, void *in, size_t len)
{
    int ret = 0;
    int m = 0, n = 0;
    unsigned char buf[LWS_SEND_BUFFER_PRE_PADDING + 512 + LWS_SEND_BUFFER_POST_PADDING];
    unsigned char *p = &buf[LWS_SEND_BUFFER_PRE_PADDING];
    struct psd_speed_service *psd = (struct psd_speed_service *)user;
    FILE *result;
    char data[BUFLEN_128] = {'\0'};

    switch (reason) {

        case LWS_CALLBACK_ESTABLISHED:
            // initialize speed service information
            memset(psd, 0, sizeof(struct psd_speed_service));
            lwsl_info("wsd_callback_speed_service: LWS_CALLBACK_ESTABLISHED\n");
            break;

        case LWS_CALLBACK_SERVER_WRITEABLE:
            // only write out if the session is validated.
            if (psd->sessionKey != 0)
            {
                //result = fopen(SPDSVC_RESULT_FILE,"r");
                result = fopen(SPDSVC_EVENT_FILE,"r");
                if (result != NULL)
                {
                    fgets(data, sizeof(data), result);
                    fclose(result);

                    n = sprintf((char *)p, "%s", data);
                    m = lws_write(wsi, p, n, LWS_WRITE_TEXT);
                    if (m < n)
                    {
                        lwsl_err("ERROR %d writing to speed_service socket\n", n);
                        ret = -1;
                    }
                }
            }
            break;

        case LWS_CALLBACK_RECEIVE:
            // sessionKey should be sent as single input
            // when websockets is open, other information
            // should be sent later without sessionKey
            if (psd->sessionKey == 0)
            {
                // haven't validated session key yet
                // sessionKey should be in the input
                // and should be cached for the whole session
                sscanf((const char *)in, "sessionKey=%d", &psd->sessionKey);
                if (wsd_validate_session_key(psd->sessionKey) == FALSE)
                    psd->sessionKey = 0;
            }

            // only continue if the session is validated.
            // and sessionKey is NOT in the input
            if (psd->sessionKey != 0 &&
                strstr((const char *)in, "sessionKey") == NULL)
            {
                // parse speed service information with '|' as delimeter
                wsd_parse_speed_service_info((const char *)in, psd);

                // run speed test with speed service information
                psd->status = (UINT32) wsd_run_speed_test(psd);

                // if error then write back error code
                if (psd->status != 0)
                    lws_callback_on_writable(wsi);
            }
            break;

        case LWS_CALLBACK_FILTER_PROTOCOL_CONNECTION:
            //dump_handshake_info(wsi);
            if (wsd_validate_origin(wsi) == FALSE)
            {
                lwsl_err("%s: Security check failed\n", __FUNCTION__);
                ret = -1;
            }
            break;

        default:
            break;
    }

    return ret;
}


#endif   // DMP_X_BROADCOM_COM_SPDSVC_1
#endif   // SUPPORT_WEB_SOCKETS
#endif   // CONFIG_BRCM_OPENWRT

