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

#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include "bas_client_eye.h"
#include "bas_debug_log.h"
#include "eyescope.h"

#define ADD_JSON_STR(...) l = snprintf(rsp + json_len, MAX_JSON_SIZE - json_len, __VA_ARGS__);     \
    if (l >= MAX_JSON_SIZE - json_len)                                                                  \
    {                                                                                                   \
        fprintf(stderr, "\n\n\nError exceeding the maximum JSON string length %d!\n\n", MAX_JSON_SIZE); \
        goto Exit;                                                                                   \
    }                                                                                                   \
    json_len += l;

void eyeUtil_procCmd(char *cmd, char *rsp)
{
    int l, x;
    float p, v;
    size_t json_len = 0;
    
    eyescope_params_t params = {
        .depth = 1000000, /* 1e-6 */
        .scan_type = EYESCOPE_SCAN_FULL,
    };
    
    bzero(rsp, MAX_JSON_SIZE);

    snprintf(rsp, MAX_JSON_SIZE - 1, "{\"result\":\"error\"}");

    if (strcmp(EYE_CMD_GET_EYE, cmd))
    {
        BAS_LOG_ERROR(("Got a wrong command '%s'\n", cmd));
        snprintf(rsp, MAX_JSON_SIZE - 1, "{\"result\":\"unsupported\"}");
        goto Exit;
    }

    if (eyescope_scan(&params))
        goto Exit;

    ADD_JSON_STR("{\n\t\"result\":\"ok\",\n\t\"eye\": {\n\t\t\"phase\": [");

    /* Phase header for each vertical voffset column */
    for (p = params.phase_start; p <= params.phase_end; p += params.phase_step) /* from left to right (phase) */
    {
        ADD_JSON_STR((p == params.phase_start ? "%.2f" : ",%.2f"), p);
    }

    ADD_JSON_STR("],\n\t\t\"voffset\": [");
    for (v = params.voffset_start; v <= params.voffset_end ; v += params.voffset_step)
    {
        ADD_JSON_STR((v == params.voffset_start ? "%d" : ",%d"), (int)v);
    }
    ADD_JSON_STR("],\n\t\t\"ber\": [\n");
    
    for (v = 0; v <=(params.voffset_end - params.voffset_start)/params.voffset_step; v++) /* from bottom to top (voffset) */
    {
        ADD_JSON_STR("\t\t\t[");
        for (x = 0; x <= (params.phase_end - params.phase_start)/params.phase_step; x++) /* from left to right (phase) */
        {
            ADD_JSON_STR((0 == x ? "%e" : ",%e"), params.eye[x][(int)v]);
        }
        ADD_JSON_STR(((params.voffset_end - params.voffset_start)/params.voffset_step == v ? "]\n" : "],\n"));
    }
    ADD_JSON_STR("\t\t]\n\t}\n}\n");

    eyescope_free(&params);

 Exit:
    return;
}

