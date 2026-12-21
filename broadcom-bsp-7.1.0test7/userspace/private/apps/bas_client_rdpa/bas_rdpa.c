/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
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
*********************************************************************/

#include <math.h>

#include "bas_rdpa.h"
#include "rdpa_telemetry.h"


void rdpa_telemetry_handler(BAS_MessageHandle req, BAS_MessageHandle resp)
{
    BAS_ObjectHandle root = NULL;
    char* filter = NULL;
    int rc = -1;

    root = BAS_TelemetryObject_Create(req);
    filter = BAS_Message_GetFilter(req);

    if (!root)
    {
        BAS_Message_SetError(resp, rc, "telemetry", "internal error");
        BAS_LOG_ERROR(("Telemetry object create failed!\n"));
        return;
    }

    /* check for help */
    if (filter && strstr( filter, "help" ))
    {
        char * helpStr = "BCA RDPA Query";
        BAS_Object_AddString( root, "help", helpStr );
        goto out;
    }

    rc = rdpa_telemetry_get_data(root);

    if (rc != 0) 
    {
        BAS_Message_SetError(resp, rc, "telemetry", "internal error");
        BAS_LOG_ERROR(("Get data failed!\n"));
    }

out:
    BAS_Message_SetVersion(resp, RDPA_TELEMETRY_VERSION);
    BAS_Message_SetData(resp, root);
}

void rdpa_csHandler_help(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    // MetadataHandle is the actual data that goes up to portal
    BAS_ObjectHandle root = BAS_Object_Create();
    BAS_Object_AddString(root, "Methods", "Descripton");
    BAS_Object_AddString(root, "help", "Get help info");
    BAS_Object_AddString(root, "params", "Params example: reset_stat=1 (reset statistics), set_period=50 (Set statistics period in ms). A subset of params is supported");

    // passes ownership to caller so no need to close
    BAS_Message_SetData(resp, root);
}

void rdpa_csHandler_setParams(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    BAS_ObjectHandle objReq = NULL;
    uint32_t period_cnt = 0, reset_stats = 0, cmd_valid = 0;

    // MetadataHandle is the actual data that goes up to portal
    BAS_ObjectHandle root = BAS_Object_Create();


    objReq = BAS_Message_GetData(req);

    if (BAS_Object_GetUint32(objReq, "reset_stat", &reset_stats))
    {
        if (reset_stats)
        {
            cmd_valid = 1;
            bas_rdpa_reset_counter = 0;
            BAS_Object_AddString(root, "Result", "Statistics reset Ok");
        }
    }

    if (BAS_Object_GetUint32(objReq, "set_period", &period_cnt))
    {
        if (period_cnt)
        {
            cmd_valid = 1;
            bas_rdpa_stat_period = period_cnt;
            BAS_Object_AddUint32(root, "New statistics period", period_cnt);
        }
    }

    if (!cmd_valid)
    {
        BAS_Object_AddString(root, "cmd", "Invalid");
    }
    // passes ownership to caller so no need to close
    BAS_Message_SetData(resp, root);
}

