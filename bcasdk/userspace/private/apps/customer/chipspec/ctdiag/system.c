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
#include "sysutil_fs.h"
#include <sys/sysinfo.h>
#include <libfdt.h>

/* In BRCM system, the nand has one partition. It is defined as "#define LINUX_NAND_MTD_ID              "brcmnand.0"" *
  * If you need more than one partitions, you need check if the nand flash is only mtd0, maybe mtd1 or mtdX  is also     *
  * used as nand */
double sys_get_flashBadRate(void *parms)
{
#define BAD_BLK_FILE    "/sys/class/mtd/mtd0/bad_blocks"
#define CMD_GET_TOTAL_BLK "mtdinfo /dev/mtd0 | grep 'Amount of eraseblocks' | awk -F ':' '{print $2}' | awk -F ' ' '{print $1}'"
#define CMD_GET_BAD_BLK   "cat "BAD_BLK_FILE

    char out[BUFF_LEN_64] = {0};
    int totalBlk = 1;
    int badBlk = 0;
    double badRate;

    if (do_cmd(CMD_GET_TOTAL_BLK, out, sizeof(out)) != 0)
    {
        logError("get total block num failed\n");
        return -1;
    }
    sscanf(out,"%d",&totalBlk);

    if (!sysUtil_isFilePresent(BAD_BLK_FILE))
    {
       logError("bad block info missing\n");
       return -1;
    }

    memset(out, 0, sizeof(out));
    if (do_cmd(CMD_GET_BAD_BLK, out, sizeof(out)) != 0)
    {
        logError("get bad block num failed\n");
        return -1;
    }
    sscanf(out,"%d", &badBlk);

    logDebug("FLASH: totalBlk=%d, badBlk=%d\n", totalBlk, badBlk);

    badRate = precisionLimit(badBlk * 100.0 / totalBlk, 2);

    return badRate;
}

double sys_get_ddrSize(void *parms)
{
    BcmRet bcmret;
    char *fdt = NULL;
    int memory_node;
    char *reg;
    int reg_len;
    UINT32 fdtLen = 0;
    unsigned long long memory_size = 0;

    bcmret = sysUtil_readFileToDynamicBuf("/sys/firmware/fdt", (UINT8 **) &fdt, &fdtLen);
    if (bcmret != BCMRET_SUCCESS)
    {
        logError("sysUtil_readFileToDynamicBuf error\n");
        return -1;
    }

    if ((memory_node = fdt_path_offset(fdt, "/memory")) < 0)
    {
        logError("Memory node not found\n");
        free(fdt);
        return -1;
    }

    reg = (char *)fdt_getprop(fdt, memory_node, "reg", &reg_len);
    if (reg == NULL || (reg_len != 8 && reg_len != 16))
    {
        logError("Error reading memory reg property\n");
        free(fdt);
        return -1;
    }

    if (reg_len == 8)
        memory_size = fdt32_to_cpu(*(const uint32_t *)(reg + 4));
    else
        memory_size = fdt64_to_cpu(*(const uint64_t *)(reg + 8));

    logDebug("DDR Size: %llu bytes\n", memory_size);

    free(fdt);
    return (double)(memory_size  >> 10);
}


double sys_get_memUsage(void *parms)
{
    int totalDdr = 1;   /* kB */
    int freeMem = 0;    /* kB */
    struct sysinfo info;
    double memUsage;

    sysinfo(&info);
    freeMem = info.freeram >> 10;

    totalDdr = sys_get_ddrSize(NULL);
    if (totalDdr <= 0)
    {
        logError("DDR Memory Size invalid\n");
        return -1;
    }
    memUsage = precisionLimit((totalDdr - freeMem) * 100.0 / totalDdr, 0);

    logDebug("MEM: freeMem=%dK, totalDDR:%dK, usage:%f%%\n", freeMem, totalDdr, memUsage);

    return memUsage;
}

double sys_get_cpuUsage(void *parms)
{
#define TOKEN_FILE      "/var/ctdiag/cpuusage/token_fifo.cpu_usage"
#define CPU_USAGE_FILE  "/var/ctdiag/cpuusage/tmp_cpu_usage.txt"

    char out[BUFF_LEN_64] = {0};
    int cpuIdle = 100;

    /* get token/lock */
    system("read < "TOKEN_FILE);
    /* get cpu idle data */
    if (do_cmd("cat "CPU_USAGE_FILE, out, sizeof(out)) != 0)
    {
        logError("get cpu usage failed\n");
        /* release token/lock */
        system("echo > "TOKEN_FILE);
        return -1;
    }
    sscanf(out,"%d%%", &cpuIdle);

    /* release token/lock */
    system("echo > "TOKEN_FILE);
    logDebug("cpuIdle: %d%%\n", cpuIdle);

    return (double)(100 - cpuIdle);
}

double sys_get_cpuTemp(void *parms)
{
#define CMD_GET_BOARD_ID "cat /proc/environment/boardid"
#define BOARD_ID_68461   "968461"

    char *sysEntry[] =
    {
        "/sys/power/bpcm/cpu_temp",
        "/sys/power/bpcm/select0",
        "/sys/power/bpcm/DieTemp"
    };
    int i;
    char cmd[BUFF_LEN_128] = {0};
    char out[BUFF_LEN_64] = {0};
    float tempInC = 0;
    bool isFound = false;

    for (i = 0; i < sizeof(sysEntry) / sizeof(char *); i++)
    {
        if (sysUtil_isFilePresent(sysEntry[i]))
        {
            isFound = true;
            snprintf(cmd, sizeof(cmd), "cat %s", sysEntry[i]);
            if (do_cmd(cmd, out, sizeof(out)) != 0)
            {
                logError("get cpuTemp failed\n");
                return -1;
            }

            if (i == 0) /* format_1: cpu_temp: 53.519 C*/
            {
                sscanf(out, "cpu_temp: %f C",&tempInC);
            }
            else /* format_2: e.g. DieTemp: 53.519 C*/
            {
                sscanf(out, "DieTemp: %f C",&tempInC);
            }
            break;
        }
    }

    if (!isFound)
    {
        logError("cpuTemp is not available\n");
        return -1;
    }

    /* workaround for 68461 on our HW, need to calibrate the die temperature.
    ** please feel free to adapt this to your HW.
    */
    memset(out, 0, sizeof(out));
    if (do_cmd(CMD_GET_BOARD_ID, out, sizeof(out)) != 0)
    {
        logError("get boardId failed\n");
        return -1;
    }
    if (!strncmp(out, BOARD_ID_68461, strlen(BOARD_ID_68461)))
    {
        tempInC += 3.878;
    }

    logDebug("cpuTemp: %.3f C\n", tempInC);

    return precisionLimit(tempInC, 0);
}

double sys_get_wifiTemp(void *parms)
{
    #define CMD_TEST_WIFI_EXIST "cat /proc/net/dev | awk -F ':' '{print $1}' | grep 'wl[0-9]'"
    #define CMD_GET_WIFI_TEMP "wl -i wl%d phy_tempsense | awk -F ' ' '{print $1}'"
    #define CMD_GET_WIFI_CHIP "wl -i wl%d revinfo | grep chipnum | awk -F ' ' '{print $2}'"

    static bool withWifi = false;
    char cmd[BUFF_LEN_128] = {0};
    char out[BUFF_LEN_64] = {0};
    int wifiTemp = -1;
    int wifiChipNum;
    int idx;
    /* wlIdxMap: {WIFI, 2.4G, 5G}. -1: not applicable.  please feel free to adapt this to your HW */
    int wlIdxMap[] = {-1, 1, 0};
    int wlIdx = 0;

    if (!withWifi && do_cmd(CMD_TEST_WIFI_EXIST, out, sizeof(out)) != 0)
    {
        logDebug("no wifi adapter is found\n");
        return -1;
    }
    else
    {
        withWifi = true;
    }

    idx = *(int *)parms;
    if (idx >= ARRAY_SIZE(wlIdxMap))
    {
        /* not applicable for our HW */
        return 0;
    }

    wlIdx = wlIdxMap[idx];
    if (wlIdx < 0)
    {
        /* not applicable for our HW */
        return 0;
    }

    snprintf(cmd, sizeof(cmd), CMD_GET_WIFI_TEMP, wlIdx);
    if (do_cmd(cmd, out, sizeof(out)) != 0)
    {
        logError("get wifiTemp failed\n");
        return -1;
    }
    sscanf(out,"%d", &wifiTemp);

    memset(cmd, 0, sizeof(cmd));
    memset(out, 0, sizeof(out));
    snprintf(cmd, sizeof(cmd), CMD_GET_WIFI_CHIP, wlIdx);
    if (do_cmd(cmd, out, sizeof(out)) != 0)
    {
        logError("get wifiChipNum failed\n");
        return -1;
    }
    sscanf(out,"%x", &wifiChipNum);

    /* workaround for 0x6705(0xaaac) and 0x6710 on our HW, need to calibrate the die temperature. 
    ** please feel free to adapt this to your HW.
    */
    if (wifiChipNum == 0xaaac)
    {
        wifiTemp += 11;
    }
    else if (wifiChipNum == 0x6710)
    {
        wifiTemp += 14;
    }
    else if (wifiChipNum == 0xa8d1)
    {
        wifiTemp += 7;
    }

    logDebug("wifiTemp: %d\n", wifiTemp);

    return (double)wifiTemp;
}
