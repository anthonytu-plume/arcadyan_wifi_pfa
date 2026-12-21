/*****************************************************************************
 *
 *  Copyright (c) 2023 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:standard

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

#include <stdio.h>
#include <string.h>
#include "bas.h"
#include "bas_client.h"
#include "bas_debug_log.h"
#include "eyescope.h"

#include <pthread.h>
#include <unistd.h>
#include <sys/inotify.h>

#define EYE_EYESCOPE_ALARM  "eyescopeAlarm"
#define EYE_EVENT_VERSION              2.0

#define EVENT_STR_LEN 512
#define MAX_JSON_EVENT_SIZE 200000


extern BAS_ClientHandle eyeClient;
extern BAS_EventLoop eyeEventLoop;
extern BAS_ServiceHandle eyeServiceHandle;

static int inotifyFd;
static int watchFd;
static int eyescope_alarm_enabled = 1;


#define ADD_JSON_EVENT_STR(...) l = snprintf(json_event_str + json_event_len, MAX_JSON_EVENT_SIZE - json_event_len, __VA_ARGS__);     \
    if (l >= MAX_JSON_EVENT_SIZE - json_event_len)                                                                  \
    {                                                                                                   \
        fprintf(stderr, "\n\n\nError exceeding the maximum JSON string length %d!\n\n", MAX_JSON_EVENT_SIZE); \
        goto Exit;                                                                                   \
    }                                                                                                   \
    json_event_len += l;

static char json_event_str[MAX_JSON_EVENT_SIZE];
static size_t json_event_len;

static int eye_get_mask_param(float *right, float *left, int *top, int *bottom, float *dx, int *dy, int *pct)
{
    FILE *file = NULL;
    int read_pct = 0;
    float read_right = 0;
    float read_left = 0;
    int read_top = 0;
    int read_bottom = 0;
    float read_dx = 0;
    int read_dy = 0;
    int rc = -1;

    if ((file = fopen(EYE_MASK_PARAM_PATH_FILE, "r")) == NULL)
        goto Exit;

    if (fscanf(file, "%f,%f,%d,%d,%f,%d,%d", &read_right, &read_left, &read_top, &read_bottom, &read_dx, &read_dy, &read_pct) == 7 && read_pct > 0 && read_pct < 100)
    {
        *pct = read_pct;
        *right = read_right;
        *left = read_left;
        *bottom = read_bottom;
        *top = read_top;
        *dx = read_dx;
        *dy = read_dy;
        rc = 0;
    }

Exit:
    if (file)
        fclose(file);
    return rc;
}

void static eye_event_result_set(int isGood)
{
    int l, x;
    float p, v;
    float base_right = 0;
    float base_left = 0;
    int base_top = 0;
    int base_bottom = 0;
    int percent = 0;
    float base_dx = 0;
    int base_dy = 0;

    eyescope_params_t params = {
        .depth = 1000000, /* 1e-6 */
        .scan_type = EYESCOPE_SCAN_FULL,
    };

    json_event_len = 0;
    bzero(json_event_str, MAX_JSON_EVENT_SIZE);

    if (eye_get_mask_param(&base_right, &base_left, &base_top, &base_bottom, &base_dx, &base_dy, &percent))
    {
        percent = ALARM_PERCENT;
    }

    if (eyescope_scan(&params))
        goto Exit;

    ADD_JSON_EVENT_STR("{\n\t\"shape\":\"");
    if (isGood)
    {
        ADD_JSON_EVENT_STR("good");
    }
    else
    {
        ADD_JSON_EVENT_STR("bad");
    }

    ADD_JSON_EVENT_STR("\",");
    ADD_JSON_EVENT_STR("\n\t\"base\":");
    ADD_JSON_EVENT_STR("{\n\t\t\"right\":%f, \n\t\t\"left\":%f, \n\t\t\"top\":%d, \n\t\t\"bottom\":%d},", base_right, base_left, base_top, base_bottom);
    ADD_JSON_EVENT_STR("\n\t\"scan\":");
    ADD_JSON_EVENT_STR("{\n\t\t\"right\":%f, \n\t\t\"left\":%f, \n\t\t\"top\":%d, \n\t\t\"bottom\":%d},", params.right, params.left, params.top, params.bottom);
    ADD_JSON_EVENT_STR("\n\t\"dx\":%f,\n\t\"dy\":%d,\n\t\"percent\":%d,\n\t\"eye\": {\n\t\t\"phase\": [", base_dx, base_dy, percent);
    
    /* Phase header for each vertical voffset column */
    for (p = params.phase_start; p <= params.phase_end; p += params.phase_step) /* from left to right (phase) */
    {
        ADD_JSON_EVENT_STR((p == params.phase_start ? "%.2f" : ",%.2f"), p);
    }

    ADD_JSON_EVENT_STR("],\n\t\t\"voffset\": [");
    for (v = params.voffset_start; v <= params.voffset_end ; v += params.voffset_step)
    {
        ADD_JSON_EVENT_STR((v == params.voffset_start ? "%d" : ",%d"), (int)v);
    }
    ADD_JSON_EVENT_STR("],\n\t\t\"ber\": [\n");

    for (v = 0; v <= (params.voffset_end - params.voffset_start)/params.voffset_step; v++) /* from bottom to top (voffset) */
    {
        ADD_JSON_EVENT_STR("\t\t\t[");
        for (x = 0; x <= (params.phase_end - params.phase_start)/params.phase_step; x++) /* from left to right (phase) */
        {
            ADD_JSON_EVENT_STR((0 == x ? "%e" : ",%e"), params.eye[x][(int)v]);
        }
        ADD_JSON_EVENT_STR(((params.voffset_end - params.voffset_start)/params.voffset_step == v ? "]\n" : "],\n"));
    }
    ADD_JSON_EVENT_STR("\t\t]\n\t}\n}\n");

    eyescope_free(&params);

Exit:
    return;
}

static void eye_event_send(void)
{
    BAS_ObjectHandle info = NULL;
    BAS_MessageHandle message = NULL;

    message = BAS_Message_Create();
    BAS_Message_SetVersion(message, EYE_EVENT_VERSION);
    BAS_Message_SetName(message, EYE_EYESCOPE_ALARM);
    info = BAS_Object_CreateFromJson(json_event_str, sizeof(json_event_str));
    BAS_Message_SetData(message, info);

    BAS_LOG_TRACE(("Send event: %s\n", EYE_EYESCOPE_ALARM));
    BAS_Service_SendEvent(eyeClient, eyeServiceHandle, message);
}

static int eye_process_inotify_events(int fd)
{
    char buf[EVENT_STR_LEN];
    struct inotify_event *event;
    int event_size = sizeof(struct inotify_event);
    int pos = 0;
    int temp_size = 0;
    int isOK = 1;
    
    int read_len = read(fd, buf, sizeof(buf));

    if (read_len < event_size)
    {
        printf("fail to get event.\r\n");
        return -1;
    }

    while((read_len >= event_size) && (eyescope_alarm_enabled))
    {
        event = (struct inotify_event *) (buf + pos);

        temp_size = event_size + event->len;
        if (read_len < temp_size) {
            break;
        }

        if (event->len)
        {
            if (event->mask & IN_CREATE)
            {
                if (strncmp(event->name, EYE_GOOD_FILE, sizeof(EYE_GOOD_FILE)) == 0)
                {
                    isOK = 1;
                    eye_event_result_set(isOK);
                    eye_event_send();
                }
                
                if (strncmp(event->name, EYE_BAD_FILE, sizeof(EYE_BAD_FILE)) == 0)
                {
                    isOK = 0;
                    eye_event_result_set(isOK);
                    eye_event_send();
                }
            }
            else
            {
                if (strncmp(event->name, EYE_BAD_FILE, sizeof(EYE_BAD_FILE)) == 0)
                {
                    isOK = 1;
                    eye_event_result_set(isOK);
                    eye_event_send();
                }
            }
        }

        read_len -= temp_size;
        pos += temp_size;
    }
    
    return 0;
}

static void * eye_thread_run(void *parm)
{
    while(1)
    {
        eye_process_inotify_events(inotifyFd);
    }

    return NULL;
}

void eye_event_Init(void)
{
    pthread_t tid;

    system("mkdir -p "EYE_EVENT_PATH);
    
    inotifyFd = inotify_init();
    if (inotifyFd == -1)
    {
        printf("inotify_init error \r\n");
        goto exit;
    }

    watchFd = inotify_add_watch(inotifyFd, EYE_EVENT_PATH, IN_CREATE | IN_DELETE);
    if (watchFd < 0)
    {
        printf("inotify_add_watch failed: %s\r\n", EYE_EVENT_PATH);
        close(inotifyFd);
        goto exit;
    }

    if (pthread_create(&tid, NULL, eye_thread_run, NULL))
    {
        printf("pthread_create failed \r\n");
        close(inotifyFd);
        close(watchFd);
    }
exit:
    return;
}

void eye_configuration_update(void)
{
    int percent = 0;
    char cmdStr[EVENT_STR_LEN] = {0};
    int rc = 0;

    eyescope_alarm_enabled = BAS_Events_GetEnabled(eyeClient, EYE_EYESCOPE_ALARM);

    if (eyescope_alarm_enabled)
    {
        rc = BAS_Events_GetParamNumber(eyeClient, EYE_EYESCOPE_ALARM,  "alarmPercent", &percent);
        if ((percent != 0) && (rc == 0))
        {
            snprintf(cmdStr, EVENT_STR_LEN -1, "echo %d > %s", percent, EYE_ALARM_PERCENT_PATH_FILE);
            system(cmdStr);
        }

        memset(&cmdStr[0], 0, sizeof(cmdStr));
        snprintf(cmdStr, EVENT_STR_LEN -1, "echo %d > %s", SCAN_DEFAULT_INTERVAL_SEC, EYE_DETECTION_INTERVAL_PATH_FILE);
        system(cmdStr);
    }
    else
    {
        /* 0x7FFFFFFFF is about 68 years, it is simliar to be disabled according to the home gateway */
        system("rm -f "EYE_ALARM_PERCENT_PATH_FILE);
        snprintf(cmdStr, EVENT_STR_LEN -1, "echo %d > %s", SCAN_INVALID_TIME_SEC, EYE_DETECTION_INTERVAL_PATH_FILE);
        system(cmdStr);
    }
}

