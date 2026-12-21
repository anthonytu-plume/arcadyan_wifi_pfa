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

#include <getopt.h>
#include <unistd.h>
#include <errno.h>

#include "common.h"
#include "cjson/cJSON.h"
#include "system.h"
#include "pon.h"


#define MAX_CHILD_NODE_NUM  3
#define DEFAULT_VERSION     "Unknown"

#define PERMISSED_CALLER    "chipspec"

/* validate the caller. only allow PERMISSED_CALLER to execute this app.
**  if want to execute this app in standalone for debugging purpose, please comment out this.
*/
#define VALIDATE_CALLER


typedef enum
{
    OPTION_MIN,
    OPTION_HELP = OPTION_MIN,
    OPTION_VERSION,
    OPTION_FORMATJSON, /* BRCM private */
    OPTION_DEBUG,      /* BRCM private */
    OPTION_ALL,
    OPTION_FLASHBADRATE,
    OPTION_FRAMEERRRATE,
    OPTION_ISOPTERR,
    OPTION_PONTEMP,
    OPTION_MEMUSAGE,
    OPTION_CPUUSAGE,
    OPTION_CPUTEMP,
    OPTION_WIFITEMP,
    OPTION_DDRSIZE,
    OPTION_MAX
} options_t;


typedef double (*cmdHandler) (void *parms);

typedef struct
{
    char *nm; /* json name */
    struct
    {
        uint8_t num; /* number of cnm */
        char *cnm[MAX_CHILD_NODE_NUM]; /* child json name */
    } child;
    cmdHandler fn;
} cmdInfo_t;


const struct option g_longopts[] =
{
    [OPTION_HELP]         =  {"h",    no_argument,  NULL,  0},
    [OPTION_VERSION]      =  {"v",    no_argument,  NULL,  0},
    [OPTION_FORMATJSON]   =  {"fmt",  no_argument,  NULL,  0},
    [OPTION_DEBUG]        =  {"dbg",  no_argument,  NULL,  0},
    [OPTION_ALL]          =  {"a",    no_argument,  NULL,  0},
    [OPTION_FLASHBADRATE] =  {"f",    no_argument,  NULL,  0},
    [OPTION_FRAMEERRRATE] =  {"e",    no_argument,  NULL,  0},
    [OPTION_ISOPTERR]     =  {"d",    no_argument,  NULL,  0},
    [OPTION_PONTEMP]      =  {"pt",   no_argument,  NULL,  0},
    [OPTION_MEMUSAGE]     =  {"r",    no_argument,  NULL,  0},
    [OPTION_CPUUSAGE]     =  {"c",    no_argument,  NULL,  0},
    [OPTION_CPUTEMP]      =  {"ct",   no_argument,  NULL,  0},
    [OPTION_WIFITEMP]     =  {"wt",   no_argument,  NULL,  0},
    [OPTION_DDRSIZE]      =  {"ds",   no_argument,  NULL,  0},
    [OPTION_MAX]          =  { NULL,  no_argument,  NULL,  0}
};

/* The cmd table for the unified cmds handler with 'void' param type,
** For other un-unified cmds handler, please call it directly in each switch/case.
*/
const cmdInfo_t g_cmdTable[] =
{
    [OPTION_VERSION]      =  {.nm = "Version",       .fn = NULL},
    [OPTION_FLASHBADRATE] =  {.nm = "FlashBadRatio", .fn = sys_get_flashBadRate},
    [OPTION_FRAMEERRRATE] =  {.nm = "FrameErrRatio", .fn = pon_get_frameErrRate},
    [OPTION_ISOPTERR]     =  {.nm = "IsOptErr",      .fn = pon_get_isOptErr},
    [OPTION_PONTEMP]      =  {.nm = "PonTemp",       .fn = pon_get_ponTemp},
    [OPTION_MEMUSAGE]     =  {.nm = "MEMUsage",      .fn = sys_get_memUsage},
    [OPTION_CPUUSAGE]     =  {.nm = "CPUUsage",      .fn = sys_get_cpuUsage},
    [OPTION_CPUTEMP]      =  {.nm = "CPUTemp",       .fn = sys_get_cpuTemp},
    [OPTION_WIFITEMP]     =  {.nm = "WIFITemp",  
                              .child = {.num = 3, .cnm = {"WIFI", "2.4G",  "5G"}},
                              .fn = sys_get_wifiTemp
                             },
    [OPTION_DDRSIZE]      =  {.nm = "DDRSize",       .fn = sys_get_ddrSize}
};

bool g_debugInfo = false;

static void usage(char *progName)
{
    printf("usage: %s [options]\n", progName);
    printf( "\n"
            "-h,   Help\n"
            "-v,   Get Version\n"  /*  version string from parent shell(optional) */
            "-fmt, Format JSON. e.g. -fmt -a\n" /* BRCM private */
            "-dbg, Debug info.  e.g. -dbg -f\n" /* BRCM private */
            "-a,   Get ALL\n"      /*  version string from parent shell(optional) */
            "-f,   Get FlashBadRatio\n"
            "-e,   Get FrameErrRatio\n"
            "-d,   Get IsOptErr\n"
            "-pt,  Get PonTemp\n"
            "-r,   Get MEMUsage\n"
            "-c,   Get CPUUsage\n"
            "-ct,  Get CPUTemp\n"
            "-wt,  Get WIFITemp\n"
            "-ds,  Get DDRSIZE\n"
            "\n");
}

static int processCmd(const cmdInfo_t *cmdInfo, cJSON *parentObj)
{
    cJSON *childObj = NULL;
    uint8_t childNum;
    double val = -1;
    int j;

    if (!cmdInfo || !cmdInfo->nm)
    {
        /* ignore */
        return 0;
    }

    childNum = cmdInfo->child.num;                        
    if (childNum > 0)
    {
        childObj = cJSON_CreateObject();
        if (childObj == NULL)
        {
            logError("Failed to create json childObj for %s!\n", cmdInfo->nm);
            return -1;
        }

        cJSON_AddItemToObject(parentObj, cmdInfo->nm, childObj);
    
        for (j = 0; (j < childNum) && (j < MAX_CHILD_NODE_NUM); j++)
        {
            if (cmdInfo->fn != NULL)
            {
                val = cmdInfo->fn(&j);
            }
            else
            {
                val = -1;
            }
            cJSON_AddNumberToObject(childObj, cmdInfo->child.cnm[j], val);
        }
    }
    else
    {
        if (cmdInfo->fn != NULL)
        {
            val = cmdInfo->fn(NULL);
        }
        else
        {
            val = -1;
        }
        cJSON_AddNumberToObject(parentObj, cmdInfo->nm, val);
    }

    return 0;
}

#if defined(VALIDATE_CALLER)
static int getNameByPid(pid_t pid, char *name)
{
#define CMD_GET_NAME_BY_PID "cat /proc/%d/status | grep 'Name:'"

    char cmd[BUFF_LEN_128] = {0};
    char out[BUFF_LEN_64] = {0};

    snprintf(cmd, sizeof(cmd), CMD_GET_NAME_BY_PID, pid);
    if (do_cmd(cmd, out, sizeof(out)) != 0)
    {
        logError("Failed to get Name\n");
        return -1;
    }

    sscanf(out, "%*s %16s", name);

    return 0;
}
#endif /* VALIDATE_CALLER */

int main(int argc, char** argv)
{
    const char *optstring = "";
    cJSON *rootObj = NULL, *infoObj = NULL;
    bool formatJson = false;
    char caller[17] = {0}; /* 17 = 16 + 1. please see getNameByPid */
    int curarg = 1;
    char *verarg = NULL;
    char *buff = NULL;
    int c, index;
    int ret = 0;
    int i;

#if defined(VALIDATE_CALLER)
    if ((getNameByPid(getppid(), caller) != 0) || strcmp(caller, PERMISSED_CALLER))
    {
        logError("Permission denied!\n");
        return -1;
    }
#endif /* VALIDATE_CALLER */

    if (argc == 1)
    {
        logError("Missing options!\n");
        usage(argv[0]);
        return -1;
    }

    rootObj = cJSON_CreateObject();
    if (rootObj == NULL)
    {
        logError("Failed to create json rootObj!\n");
        ret = -1;
        goto exit;
    }

    infoObj = cJSON_CreateObject();
    if (infoObj == NULL)
    {
        logError("Failed to create json infoObj!\n");
        ret = -1;
        goto exit;
    }

    cJSON_AddItemToObject(rootObj, "Info", infoObj);


    /* parse command line args */
    while((c = getopt_long_only(argc, argv, optstring, g_longopts, &index)) != -1)
    {
        switch(index)
        {
            case OPTION_HELP:
                usage(argv[0]);
                break;

            case OPTION_VERSION:
                /* The version string should pass from parent shell */
                verarg = argv[curarg + 1];
                cJSON_AddStringToObject(infoObj, g_cmdTable[index].nm, verarg ? verarg : DEFAULT_VERSION);
                break;

            case OPTION_FORMATJSON:
                formatJson = true;
                goto next; /* to combine with others, need to specify this option in the head */

            case OPTION_DEBUG:
                g_debugInfo = true;
                goto next;; /* to combine with others, need to specify this option in the head */

            case OPTION_ALL:
                /* The version string should pass from parent shell */
                verarg = argv[curarg + 1];
                cJSON_AddStringToObject(infoObj, g_cmdTable[OPTION_VERSION].nm, verarg ? verarg : DEFAULT_VERSION);

                for (i = OPTION_MIN; i < OPTION_MAX; i++)
                {
                    if (i == OPTION_VERSION)
                    {
                        /* the cmd is already handled in above */
                        continue;
                    }

                    ret = processCmd(&g_cmdTable[i], infoObj);
                    if (ret != 0)
                    {
                        logError("processCmd(%s) failed!\n", g_cmdTable[i].nm);
                        goto exit;
                    }
                }
                break;

            case OPTION_FLASHBADRATE:
            case OPTION_FRAMEERRRATE:
            case OPTION_ISOPTERR:
            case OPTION_PONTEMP:
            case OPTION_MEMUSAGE:
            case OPTION_CPUUSAGE:
            case OPTION_CPUTEMP:
            case OPTION_WIFITEMP:
            case OPTION_DDRSIZE:
                if (g_cmdTable[index].fn != NULL)
                {
                    ret = processCmd(&g_cmdTable[index], infoObj);
                    if (ret != 0)
                    {
                        logError("processCmd(%s) failed!\n", g_cmdTable[index].nm);
                        goto exit;
                    }
                }
                else
                {
                    logError("Un-implemented option '-%s'\n", g_longopts[index].name);
                    ret = -1;
                    goto exit;
                }
                break;

            default:
                logError("Unknown option!\n");
                usage(argv[0]);
                ret = -1;
                goto exit;
        }

next:
        curarg++;
    }

    if (formatJson)
    {
        buff = cJSON_Print(rootObj);
    }
    else
    {
        buff = cJSON_PrintUnformatted(rootObj);
    }

    if (buff == NULL)
    {
        logError("Failed to convert to JSON!\n");
        ret = -1;
        goto exit;
    }

    printf("%s\n", buff);

exit:
    if (buff != NULL)
    {
        cJSON_free(buff);
    }

    if (rootObj != NULL)
    {
        cJSON_Delete(rootObj); /* this will also delete all child objects */
    }

    return ret;
}
