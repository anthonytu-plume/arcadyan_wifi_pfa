/***********************************************************************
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
 *
 ************************************************************************/

#include "bcm_boardutils.h"
#include "bcm_ulog.h"
#include "os_defs.h"
#include "bcmnet.h"
#include "bcm_net.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

typedef void (*CommandProcessFunction)(int argc, char *argv[]);

typedef struct {
   char *cmdName;
   char *cmdHelp;
   CommandProcessFunction cmdFunction;
} CommandItem;

extern void processLaserCmd(int argc, char *argv[]);
static void processHelpCmd(int argc, char *argv[]);
static void processGetSystemVersion(int argc, char *argv[]);
static void processGetRebootReason(int argc, char *argv[]);
static void processReboot(int argc, char *argv[]);
static void processPktDropMonitor(int argc, char *argv[]);
static void processGetRouteInfo(int argc, char *argv[]);
static void processSetLowerDev(int argc, char *argv[]);

static const CommandItem cmdTable[] = {
    { "help",                "list of all commands",   processHelpCmd          },
    { "getSystemVersion",    "get System Version",     processGetSystemVersion }, 
    { "getRebootReason",     "get Reboot Reason",      processGetRebootReason  },
    { "reboot",              "reboot with reason",     processReboot           },
    { "setPktDropMonitor",   "pktdrop monitor action", processPktDropMonitor   },
    { "getRouteInfo",        "get route to ip@",       processGetRouteInfo     },
    { "setLowerDev",         "set lower device",       processSetLowerDev      },
#ifdef SUPPORT_BRCM_LASER
    { "laser",               "laser",                  processLaserCmd         },
#endif
};

#define NUM_OF_CMDS (sizeof(cmdTable) / sizeof(CommandItem))

static void processHelpCmd(int argc __attribute((unused)), char *argv[] __attribute((unused)))
{
    int i;
    for (i=0; i<NUM_OF_CMDS; i++)
    {
        printf("\t %-20s: %s\r\n", cmdTable[i].cmdName, cmdTable[i].cmdHelp);
    }
    return;
}

static void processGetSystemVersion(int argc __attribute((unused)), char *argv[] __attribute((unused)))
{
    char buffer[BUFLEN_256];
    bcmUtl_getBootloaderVersion(buffer, sizeof(buffer));
    printf("BootloaderVersion: %s\n", buffer);
    bcmUtl_getSoftwareVersion(buffer, sizeof(buffer));
    printf("SoftwareVersion: %s\n", buffer);
    return;
}

static void processGetRebootReason(int argc __attribute((unused)), char *argv[] __attribute((unused)))
{
    char buffer[REBOOT_REASON_MAX_LENGTH];
    bcmUtl_getLastRebootReason(buffer, sizeof(buffer));
    printf("%s\n", buffer);
    return;
}

static void cmdRebootHelp(void)
{
    printf("%s", "Usage:\n"
            "reboot requester reason\n"
            "       - requester: the requester string\n"
            "       - reason   : reason enum string - [ unknown | swupgrade | management | restoredefault | hwerr ]\n");
}

static void processReboot(int argc, char *argv[])
{
    char *requester = "";
    int reasonNo = REBOOT_REASON_NULL;

    if (!argv[2] || !argv[3])
    {
        goto error;
    }

    requester = argv[2];

    if (!strcmp(argv[3], "unknown"))
    {
        reasonNo = REBOOT_REASON_NULL;
    }
    else if (!strcmp(argv[3], "swupgrade"))
    {
        reasonNo = REBOOT_REASON_SOFTWARE_UPGRADE;
    }
    else if (!strcmp(argv[3], "management"))
    {
        reasonNo = REBOOT_REASON_MANAGEMENT_REBOOT;
    }
    else if (!strcmp(argv[3], "restoredefault"))
    {
        reasonNo = REBOOT_REASON_RESTORE_DEFAULT;
    }
    else if (!strcmp(argv[3], "hwerr"))
    {
        reasonNo = REBOOT_REASON_HARDWARE_ABNORMALITY;
    }
    else
    {
        goto error;
    }

    bcmUtl_loggedBusybox_reboot(requester, reasonNo);

    return;

error:

    fprintf(stderr, "Invalid Reboot Command\n");
    cmdRebootHelp();
    return;
}

static void processPktDropMonitor(int argc, char *argv[])
{
    int ret = -1, fd = -1;
    bcmnet_info_t info;

    if (!argv[2])
    {
        fprintf(stderr, "Invalid Command\n");
        printf("%s", "Usage:\n"
            "setPktDropMonitor <action>\n"
            "    0 - disble\n"
            "    1 - enable log info\n"
            "    2 - enable log call stack\n"
            "    3 - enable log info and call stack\n");

        return;
    }

    /* Open bcmnet character device using /dev pathname */
    if ((fd = open(BCMNET_DRV_DEVICE_NAME, O_RDWR)) == -1) {
        fprintf(stderr, "%s: open <%s> error no %d\n",
            argv[0], BCMNET_DRV_DEVICE_NAME, errno);
        exit(1);
    }

    memset(&info, 0, sizeof(bcmnet_info_t));
    info.pktdrop_monitor = atoi(argv[2]);
    ret = ioctl(fd, BCMNET_IOCTL_SET_PKT_DROP_MONITOR, &info);
    close(fd);
    if (ret)
    {
        fprintf(stderr, "%s: set packet drop monitor failure\n", argv[0]);
    }

    return;
}

static void processGetRouteInfo(int argc, char *argv[])
{
    int ret = -1;
    char ifc_name[IFNAMSIZ];
    char ifc_ip[64] = {0};
    int max_kbps_us, max_kbps_ds;

    if (!argv[2])
    {
        fprintf(stderr, "Invalid Command\n");
        printf("%s", "Usage:\n"
            "getRouteInfo <ip@>\n");
        return;
    }

    ret = bcmNet_getRouteInfoToServer(argv[2], ifc_name, ifc_ip, &max_kbps_us, &max_kbps_ds);

    printf("to %s: if %s max_kbps_us %d max_kbps_ds %d\n",
        argv[2], ifc_name, max_kbps_us, max_kbps_ds);

    return;
}

static void processSetLowerDev(int argc, char *argv[])
{
    int ret = -1;

    if (!argv[2] || !argv[3])
    {
        fprintf(stderr, "Invalid Command\n");
        printf("%s", "Usage:\n"
            "setLowerDev <ifname> <ifname_lower>\n");
        return;
    }

    ret = bcmnet_ioctl_add_netdev_path(argv[2], argv[3]);
    if (ret)
    {
        fprintf(stderr, "%s bcmnet_ioctl_add_netdev_path %s->%s failed\n",
                argv[1], argv[2], argv[3]);
    }

    return;
}

int main(int argc, char *argv[])
{
    int i;
    int isProcessed = 0;

    if (argc < 2)
    {
        goto exit;
    }

    for (i=0; i<NUM_OF_CMDS; i++)
    {
        if ((!strcmp(argv[1], cmdTable[i].cmdName)) &&
           (cmdTable[i].cmdFunction != NULL))
        {
            (*(cmdTable[i].cmdFunction))(argc, argv);
            isProcessed = 1;
        }
    }

exit:
    if (!isProcessed)
    {
        processHelpCmd(argc, argv);
    }
    return 0;
}

