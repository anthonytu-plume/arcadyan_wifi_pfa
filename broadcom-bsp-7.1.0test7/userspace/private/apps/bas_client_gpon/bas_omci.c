/*****************************************************************************
 *
 *  Copyright (c) 2023  Broadcom Corporation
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
*********************************************************************/

#include <math.h>
#include "os_defs.h"
#include "bas_gpon.h"
#include "bas_omci.h"
#include "cms_mem.h"
#include "omci_ipc.h"

/* OMCI Events. */
#define XPON_G_OMCI_PROV        "gponOnuOmciProv"
#define TIMER_OMCI_S            10

typedef struct
{
    uint32_t len;
    char *bufP;
} OmciInsights;


static int omci_telemetry_get_data(BAS_ObjectHandle root);


extern BAS_ClientHandle g_client;
extern BAS_ServiceHandle g_gponService;

static BAS_Timer _timer_omci = NULL;
/* Setting len to -1, so that the device can send an empty event after reboot. */
static OmciInsights _omci_cur_insights = {.len = (UINT32)-1, .bufP = NULL};


void omci_telemetry_handler(BAS_MessageHandle req, BAS_MessageHandle resp)
{
    BAS_ObjectHandle root = NULL;
    char *filter = NULL;
    int rc;

    root = BAS_TelemetryObject_Create(req);
    filter = BAS_Message_GetFilter(req);

    /* check for help */
    if (filter && strstr( filter, "help" ))
    {
        char *helpStr = "OMCI Insights Query";
        BAS_Object_AddString( root, "help", helpStr );
        goto out;
    }

    rc = omci_telemetry_get_data(root);
    if (rc != 0)
    {
        BAS_Message_SetError(resp, rc, "telemetry", "internal error");
        BAS_LOG_ERROR(("Get data failed!\n"));
    }

out:
    BAS_Message_SetVersion(resp, OMCI_TELEMETRY_VERSION);
    BAS_Message_SetData(resp, root);
}

/*
 *  Function: This function will
 *    - Collect required data
 *    - Convert to json format
 *    - Return error code if any
 */
static int omci_telemetry_get_data(BAS_ObjectHandle root)
{
    char *bufP = NULL;
    UINT32 len = 0;
    int ipcRet = 0;

    ipcRet = omciIpc_getOmciInsights(&bufP, &len);
    if ((ipcRet >= 0) && (bufP != NULL))
    {
        BAS_LOG_TRACE2(("len=%u, insight=%s\n", len, bufP));
        BAS_Object_AddString(root, "insights", bufP);
    }
    else
    {
        BAS_Object_AddString(root, "insights", "");
    }

    cmsMem_free((void*)bufP);
    return 0;
}

static void onGponOmciTimer(BAS_Timer timer)
{
    BAS_ObjectHandle info = NULL;
    BAS_MessageHandle message = NULL;
    char *bufP = NULL;
    UINT32 len = 0;
    int ipcRet = 0;

    UNUSED(timer);

    if (!atomic_read(&g_is_connected))
        return;

    ipcRet = omciIpc_getOmciInsights(&bufP, &len);
    if (ipcRet >= 0)
    {
        BAS_LOG_TRACE2(("len=%u\n", len));

        /* Raise an event if new insights is different from the current one. */
        if ((len != _omci_cur_insights.len) ||
          ((bufP != NULL) && (_omci_cur_insights.bufP != NULL) &&
          (memcmp(bufP, _omci_cur_insights.bufP, len) != 0)))
        {
            info = BAS_Object_Create();

            BAS_Object_AddString(info, "insights", (len == 0) ? "" : bufP);

            message = BAS_Message_Create();
            BAS_Message_SetVersion(message, OMCI_EVENT_VERSION);
            BAS_Message_SetName(message, XPON_G_OMCI_PROV);
            BAS_Message_SetData(message, info);

            BAS_LOG_TRACE(("Send event: %s\n", XPON_G_OMCI_PROV));
            BAS_Service_SendEvent(g_client, g_gponService, message);
        }

        /* Update the current insights. */
        cmsMem_free((void*)_omci_cur_insights.bufP);
        _omci_cur_insights.bufP = bufP;
        _omci_cur_insights.len = len;
    }
    else
    {
        BAS_LOG_WARNING(("ipcRet=%d\n", ipcRet));
    }
}

void start_evtProc_omci(BAS_EventLoop loop)
{
    if (BAS_Events_GetEnabled(g_client, XPON_G_OMCI_PROV) && (_timer_omci == NULL))
    {
        BAS_LOG_TRACE2(("Start OMCI Monitoring Timer\n"));
        _timer_omci = BAS_EventLoop_StartTimer(loop, onGponOmciTimer,
          TIMER_OMCI_S * 1000, TIMER_OMCI_S * 1000, NULL);
    }
}

void stop_evtProc_omci(BAS_EventLoop loop)
{
    if (_timer_omci)
    {
        BAS_LOG_TRACE2(("Stop OMCI Monitoring Timer\n"));
        BAS_EventLoop_StopTimer(loop, _timer_omci);
        _timer_omci = NULL;
    }
}

void update_evtProc_omci(BAS_EventLoop loop)
{
    if (BAS_Events_GetEnabled(g_client, XPON_G_OMCI_PROV) && (_timer_omci == NULL))
    {
        BAS_LOG_TRACE2(("Start OMCI Monitoring Timer\n"));
        _timer_omci = BAS_EventLoop_StartTimer(loop, onGponOmciTimer,
          TIMER_OMCI_S * 1000, TIMER_OMCI_S * 1000, NULL);
    }
    else if (!BAS_Events_GetEnabled(g_client, XPON_G_OMCI_PROV) && (_timer_omci))
    {
        BAS_LOG_TRACE2(("Stop OMCI Monitoring Timer\n"));
        BAS_EventLoop_StopTimer(loop, _timer_omci);
        _timer_omci = NULL;
    }
}

