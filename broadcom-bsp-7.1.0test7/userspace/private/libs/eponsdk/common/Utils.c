/*
* <:copyright-BRCM:2013:proprietary:epon
* 
*    Copyright (c) 2013 Broadcom 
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
* :> 
*/

/*
* \file Utils.c
* \brief Utilities APIs
*
*/

#include "TkOs.h"
#include "Utils.h"
#include "cms_util.h"

#define DEF_QOS_MAP "0:0 1:1 2:2 3:3 4:4 5:5 6:6 7:7"

int EponRunSystemCommandTrace(int line, const char* from, const char *cmd)
{
    int ret = 0;

    ret = system(cmd);
    if (ret)
    {
        if (ret == -1)
        {
            EponSdkError("%s - %d: %s :failed to execute (system() returned -1)\n", from, line, cmd);
        }
        else if (WIFEXITED(ret))
        {
            EponSdkError("%s - %d: %s :failed with exit code %d\n", from, line, cmd, WEXITSTATUS(ret));
        }
        else if (WIFSIGNALED(ret))
        {
            EponSdkError("%s - %d: %s :terminated by signal %d\n", from, line, cmd, WTERMSIG(ret));
        }
        else
        {
            EponSdkError("%s - %d: %s :failed with wait status %d\n", from, line, cmd, ret);
        }
    }
    else
    {
        EponSdkDebug("%s :executed successfully\n", cmd);
    }

    return ret;
}

int ipCreateVfrwdDev(const char *dev, const char *vfdev)
{
    char cmd[LINUX_CMD_LEN_MAX] = {0};

    snprintf(cmd, sizeof(cmd), "ip link add link %s name %s type vfrwd", dev, vfdev);
    return EponRunSystemCommand(cmd);
}

int ipCreateVlanDev(const char *dev, const char *vlandev, UINT32 vlanid)
{
    char cmd[LINUX_CMD_LEN_MAX] = {0};

    snprintf(cmd, sizeof(cmd),
             "ip link add link %s name %s type vlan id %u"
             " ingress-qos-map %s egress-qos-map %s",
             dev, vlandev, vlanid, DEF_QOS_MAP, DEF_QOS_MAP);
    return EponRunSystemCommand(cmd);
}

int ipDeleteVirtualDev(const char *dev)
{
    char cmd[LINUX_CMD_LEN_MAX] = {0};

    snprintf(cmd, sizeof(cmd), "ip link del dev %s", dev);
    return EponRunSystemCommand(cmd);
}

int ipSetDevMaster(const char *dev, const char *master)
{
    char cmd[LINUX_CMD_LEN_MAX] = {0};

    snprintf(cmd, sizeof(cmd), "ip link set dev %s master %s", dev, master);
    return EponRunSystemCommand(cmd);
}

int ipSetDevNoMaster(const char *dev)
{
    char cmd[LINUX_CMD_LEN_MAX] = {0};

    snprintf(cmd, sizeof(cmd), "ip link set dev %s nomaster", dev);
    return EponRunSystemCommand(cmd);
}

int ipSetDevUpDown(const char *dev, UBOOL8 isUp)
{
    char cmd[LINUX_CMD_LEN_MAX] = {0};

    snprintf(cmd, sizeof(cmd), "ip link set dev %s %s", dev, isUp ? "up" : "down");
    return EponRunSystemCommand(cmd);
}

int ipCreateBridge(const char *brDev)
{
    char cmd[LINUX_CMD_LEN_MAX] = {0};
    int ret = 0;

    snprintf(cmd, sizeof(cmd), "ip link add name %s type bridge", brDev);
    ret = EponRunSystemCommand(cmd);

    ret |= ipSetDevUpDown(brDev, TRUE);

    return ret;
}
