/*
* <:copyright-BRCM:2023:proprietary:cxc
*
*    Copyright (c) 2023 Broadcom
*    All Rights Reserved
*
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*
*  Except as expressly set forth in the Authorized License,
*
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
*
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
*
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
:>
*/


/*
 */

#include "common.h"
#include "bcm_optrx.h"
#include "cms_util.h"
#include "eponctl_api.h"
#include "gponctl_api.h"

double pon_get_frameErrRate(void *parms)
{
/* the following files were created by daemon chipspec_d.sh */
#define TOKEN_FILE         "/var/ctdiag/rxerrrate/token_fifo.pon_stats"
#define ERR_FRAMES_FILE    "/var/ctdiag/rxerrrate/err_frames.txt"
#define TOTAL_FRAMES_FILE  "/var/ctdiag/rxerrrate/total_frames.txt"

    char out[BUFF_LEN_64] = {0};
    uint32_t errFrames_curr = 0;
    uint32_t errFrames_last = 0; /* 1 min ago */
    int      errFrames_diff;
    uint64_t totalFrames_curr = 0;
    uint64_t totalFrames_last = 0; /* 1 min ago */
    int64_t  totalFrames_diff;
    double errRate = 0;
    int rc = 0;

    /* get token/lock */
    system("read < "TOKEN_FILE);

    /* 1. get error frames */
    /* 1.1 get currrent error frames */
    if (do_cmd("tail -n 1 "ERR_FRAMES_FILE, out, sizeof(out)) != 0)
    {
        logError("get currrent error frames failed\n");
        rc = -1;
        goto exit;
    }
    sscanf(out,"%u", &errFrames_curr);

    /* 1.2 get last error frames */
    memset(out, 0, sizeof(out));
    if (do_cmd("tail -n 30 "ERR_FRAMES_FILE" | head -n 1", out, sizeof(out)) != 0)
    {
        logError("get last error frames failed\n");
        rc = -1;
        goto exit;
    }
    sscanf(out,"%u", &errFrames_last);

    errFrames_diff = RollOverDiff32(errFrames_curr, errFrames_last);

    /* 2. get total frames */
    /* 2.1 get currrent total frames */
    if (do_cmd("tail -n 1 "TOTAL_FRAMES_FILE, out, sizeof(out)) != 0)
    {
        logError("get currrent total frames failed\n");
        rc = -1;
        goto exit;
    }
    sscanf(out,"%" SCNu64, &totalFrames_curr);

    /* 2.2 get last total frames */
    memset(out, 0, sizeof(out));
    if (do_cmd("tail -n 30 "TOTAL_FRAMES_FILE" | head -n 1", out, sizeof(out)) != 0)
    {
        logError("get last total frames failed\n");
        rc = -1;
        goto exit;
    }
    sscanf(out,"%" SCNu64, &totalFrames_last);

    totalFrames_diff = RollOverDiff64(totalFrames_curr, totalFrames_last);

    logDebug("PON Stats: errFrames=%u, totalFrames=%" PRIu64 "\n", errFrames_diff, totalFrames_diff);
    errRate = totalFrames_diff ? (double)errFrames_diff * 1e6 / totalFrames_diff : 0;
    errRate = precisionLimit(errRate, 2);

exit:
    /* release token/lock */
    system("echo > "TOKEN_FILE);

    if (rc)
    {
        return rc;
    }

    return errRate;
}

double pon_get_isOptErr(void *parms)
{
    char out[BUFF_LEN_64] = {0};
    char wan_type[BUFF_LEN_64] = {0};
    uint32_t count = 0;

#define CMD_GET_WAN_TYPE   "pspctl dump RdpaWanType"

    if (do_cmd(CMD_GET_WAN_TYPE, out, sizeof(out)) != 0)
    {
        logError("get wan type for opt err failed\n");
        return -1;
    }
    sscanf(out,"%s", wan_type);

    if (cmsUtl_strcmp(wan_type, "EPON") == 0)
    {

        if (eponStack_CtlGetRogueCount(&count))
        {
            logError("get EPON OptErr num failed\n");
            return -1;
        }
    }
    else
    {
        BCM_Ploam_StatCounters stats;
        stats.reset = 0;

        if (gponCtl_getStats(&stats))
        {
            logError("get GPON OptErr num failed\n");
            return -1;
        }

        count = stats.rogueOnuCnt;
    }

    logDebug("PON: OptErr num=%u\n", count);

    return (double)count;
}

double pon_get_ponTemp(void *parms)
{
#define CMD_GET_BOARD_ID "cat /proc/environment/boardid"
#define BOARD_ID_6846   "96846"
#define BOARD_ID_68782   "968782"

    OpticalTrxData trxData;
    double tempInC = 0;
    char out[BUFF_LEN_64] = {0};

    if (bcmOpTrx_getOpticalTrxInfo(&trxData) != BCMRET_SUCCESS)
    {
        logError("get ponTemp failed\n");
        return -1;
    }

    tempInC = precisionLimit(((trxData.temperature >> 8) & 0xff) + (trxData.temperature & 0xff) / 256.0, 1);

    /* workaround for 68461 on our HW, need to calibrate the die temperature.
    ** please feel free to adapt this to your HW.
    */
    memset(out, 0, sizeof(out));
    if (do_cmd(CMD_GET_BOARD_ID, out, sizeof(out)) != 0)
    {
        logError("get boardId failed\n");
        return -1;
    }
    if (!strncmp(out, BOARD_ID_6846, strlen(BOARD_ID_6846))) 
    {
        tempInC += 22.0;
    }

    if (!strncmp(out, BOARD_ID_68782, strlen(BOARD_ID_68782)))
    {
        tempInC += 20.0;
    }
    
    logDebug("ponTemp: %.1f C\n", tempInC);

    return precisionLimit(tempInC, 0);
}
