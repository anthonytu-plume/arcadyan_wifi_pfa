/*****************************************************************************
 *
 *  Copyright (c) 2025  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2025:proprietary:standard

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

/*
 *  Created on: May, 2025
 *  Author    : Fuguo Xu <fuguo.xu@broadcom.com>
 */


#include "bas_power.h"


//#include "bas_cpu_stat.h"   // This basd core header didn't get installed into fs.build yet, so use extern for now.
extern void BAS_GetTotalCpuTime(uint64_t* totalTime, uint64_t* idleTime);



/* ----------------------------------------------------------------------------
 * This function gets cpuTotalUsage.
 * It calculates cpu usage according to the diff between the last/current cpuTime and idleTime.
 *
 * Parameters:
 *    lastCpuTime  (INOUT): IN - last; OUT - current.
 *    lastIdleTime (INOUT): IN - last; OUT - current.
 *
 * Return:
 *    cpuTotalUsage(%)
 * ----------------------------------------------------------------------------
 */
double get_cpuTotalUsage(uint64_t *lastCpuTime, uint64_t *lastIdleTime)
{
    uint64_t cpuTime, idleTime;
    double usage = 0;
    uint64_t sum_diff, idle_diff;

    BAS_GetTotalCpuTime(&cpuTime, &idleTime);

    if ((*lastCpuTime == 0) && (*lastIdleTime == 0)) /* the first call */
        goto exit;
    
    sum_diff = cpuTime - *lastCpuTime;
    idle_diff = idleTime - *lastIdleTime;
    usage = 100.0 - SAFE_DIV(idle_diff, (double)sum_diff) * 100.0;

exit:
    *lastCpuTime = cpuTime;
    *lastIdleTime = idleTime;

    return usage;
}

float get_cpuTemp(void)
{
    const char *sysEntry[] =
    {
        "/sys/power/bpcm/cpu_temp",
        "/sys/power/bpcm/select0",
        "/sys/power/bpcm/DieTemp"
    };
    char *contents = NULL;
    float tempInC = 0;
    int i;

    for (i = 0; i < ARRAY_SIZE(sysEntry); i++)
    {
        if ((contents = BAS_GetFileContentProc(sysEntry[i], 32)) != NULL)
        {
            if (i == 0) /* format_1: cpu_temp: 53.519 C*/
            {
                sscanf(contents, "cpu_temp: %f C",&tempInC);
            }
            else /* format_2: e.g. DieTemp: 53.519 C*/
            {
                sscanf(contents, "DieTemp: %f C",&tempInC);
            }

            FRE(contents);
            break;
        }
    }

    return tempInC;
}

