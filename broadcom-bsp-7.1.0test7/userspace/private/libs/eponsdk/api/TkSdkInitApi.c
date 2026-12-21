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
* \file TkSdkInitApi.c
* \brief the TK sdk init 
*
*/

#include "TkSdkInitApi.h"
#include "TkMsgProcess.h"
#include "TkOamCommon.h"
#include "TkOsAlDataInOut.h"
#include "OamProcessInit.h"
#include "TkOamMem.h"
#include "rdpactl_wrap.h"
#include "rdpa_types.h"
#include <bcmnet.h>
#include "ponsys_api.h"
#include <assert.h>
#include "cms_util.h"
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "cms_qos.h"
#include "tmctl_defs.h"
#include "tmctl_api.h"
#include "CmsWrapper.h"
#endif
#ifdef DPOE_OAM_BUILD
#include "MacLearning.h"
#include "OamDpoeMgmt.h"
#include "DpoeDm.h"
#endif
#include "eponctl_api.h"
#include "UniConfigDb.h"
#include "Utils.h"
#include "VlanUtil_defs.h"

static EponAppResourceCounter eponAppResourceCount;

BOOL stand_alone_mode = FALSE;
U8 g_vendorMask;

char eponRealIfname[IFNAMESIZ] = {0};
char eponVlanIfname[IFNAMESIZ] = {0};
char eponVeipIfname[MAX_VEIP_If_NUM][IFNAMESIZ];
char eponSfuEmtaIfname[IFNAMESIZ] = {0};
char eponSfuEptaIfname[IFNAMESIZ] = {0};

unsigned char eponVeipCmsIfIdx = 0;
BOOL qosManagedByOAM = TRUE;

#define idx_to_priority(index, qidPrioMap, priority) \
            priority = (qidPrioMap == QID_PRIO_MAP_Q7P7) ? i : MAX_PBIT_VALUE - i;

void EponTcQdiscInit(void)
{
    char cmdStr[BUFLEN_256] = {0};

    if (!EponVlanTcQdiscExist(eponRealIfname))
    {
        snprintf(cmdStr, BUFLEN_256, TC_QDISC_CFG_CMD, eponRealIfname);
        EponRunSystemCommand(cmdStr);
    }
}

void EponTcQdiscUnInit(void)
{
    char cmdStr[BUFLEN_256] = {0};

    if (EponVlanTcQdiscExist(eponRealIfname))
    {
        snprintf(cmdStr, BUFLEN_256, TC_QDISC_DEL_CMD, eponRealIfname);
        EponRunSystemCommand(cmdStr);
    }
}

/* the system task exit, delete the tasks, message queue, semphore etc. */
void TkOamStackExit()
{
    U8 linkNum = 0;

    /* Disable all links */
    eponStack_CfgLinkNum(EponSetOpe, &linkNum, NULL);

    EponTcQdiscUnInit();

    EponDataPathUnInit(EponDevGetOamSel());

    TkOsDataRxTxRelease();

    TkOamMemsFree();

    EponDevInfoUnInit();

    return;
}

#ifdef EPON_HGU
static void eponVeipVportNameInit(void)
{
    U8 loop = 0;
    char tempName[IFNAMESIZ] = {0};

    do
    {
        memset(tempName, 0, IFNAMESIZ);
        snprintf(tempName, IFNAMESIZ, "%s%d", EPON_IFC_STR, loop);

        memcpy(eponVeipIfname[loop], tempName, IFNAMESIZ);
        EponSdkDebug("eponVeipIfname[%d] %s\n", loop, eponVeipIfname[loop]);

        loop++;
    } while ((loop < UniCfgDbGetOamManagedPortCount()) && (loop < MAX_VEIP_If_NUM));
}
#endif

static void eponVportNameInit(void)
{
#ifdef EPON_HGU
    if (EponDevGetOnuType() == EponOnuHgu)
    {
        eponVeipVportNameInit();
    }
#endif
}

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
static void rdpaDataPathInit(void)
{
    UINT32 qosOwner = TMCTL_OWNER_FE;
    UINT32 qidPrioMap = QID_PRIO_MAP_Q7P7;

    dmWrapperGetQueueScheme(&qosOwner, &qidPrioMap);
    qosManagedByOAM = (qosOwner == TMCTL_OWNER_BH);
    EponSdkDebug("qosManagedByOAM %s, qidPrioMap %s\n", qosManagedByOAM ? "TRUE" : "FALSE",
                 qidPrioMap == QID_PRIO_MAP_Q7P7 ? "QID_PRIO_MAP_Q7P7" : "QID_PRIO_MAP_Q0P7");

    if (EponDevGetOnuType() == EponOnuHgu)
    {
        /*
         * The system.car_mode setting has impact on the llid/egress_tm
         * configuration. Ideally, it should be configured by a system-wide
         * component, however such a component may not always exist in some
         * environments. It is OK to let more than one component (eponapp and others)
         * in the system to configure the system.car_mode, as long as the value
         * is consistent.
         */
        if (qosManagedByOAM)
        {
            rdpactl_set_sys_car_mode(FALSE);
        }
        else
        {
            rdpactl_set_sys_car_mode(TRUE);
        }
    }
}

static const UINT32 udefDefaultVals[] = {0x888e};
#endif

static int eponAppInitOamIfHwAddr(MacAddr *if_mac)
{
    char cmd[128];
    int __unused_ret __attribute__((unused));

    sprintf(cmd, "ifconfig %s down", EPON_OAM_IF_NAME);
    __unused_ret = system(cmd);

    sprintf(cmd, "ifconfig %s hw ether %02x%02x%02x%02x%02x%02x", EPON_OAM_IF_NAME, if_mac->byte[0],
            if_mac->byte[1], if_mac->byte[2], if_mac->byte[3], if_mac->byte[4], if_mac->byte[5]);
    __unused_ret = system(cmd);

    sprintf(cmd, "ifconfig %s up", EPON_OAM_IF_NAME);
    __unused_ret = system(cmd);

    return 0;
}

/* the system task init */
int TkOamStackInit(BOOL stand_alone, U8 vendorMask)
{
    EponDevInfo *devInfo = NULL;
    BOOL MpcpRegisterEn = FALSE;
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    int i;
    int ret = 0;
#endif

    devInfo = EponDevInfoInit();
    eponAppInitOamIfHwAddr(&devInfo->resbaseEponMac);

    if (!vendorMask)
        vendorMask = devInfo->oamsel;

    stand_alone_mode = stand_alone;
    g_vendorMask = vendorMask;

    /* stop Mpcp Register process*/
    eponStack_CtlMpcpRegister(EponSetOpe, &MpcpRegisterEn);

    ipSetDevUpDown(EponGetEponRealIfName(), TRUE);
    eponVportNameInit();

    EponTcQdiscInit();

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    for (i = 0; i < sizeof(udefDefaultVals) / sizeof(UINT32); i++)
    {
        ret = dmWrapperWanFilterEntryConfig(udefDefaultVals[i]);
        if (ret)
            EponSdkError("Could not set udefDefaultVals, ret=%d", ret);
    }

    rdpaDataPathInit();
#endif
    OamProcessInit(vendorMask);

    TkOamMemInit(24, 2048);

    TkOsDataRxTxInit();

    TkOsDataRxThreadInit(TkDataProcessHandle);

#ifdef DPOE_OAM_BUILD
    if (vendorMask & OAM_DPOE_SUPPORT)
    {
        TkOsOnuBusyMonitorThreadInit();

        dmDpoe_OnuRebootReadyUpdate(TRUE);

        dmDpoe_DynLearnMaxTableSizeUpdate(MAX_MAC_ENTRIES_NUM);

        dmDpoe_DynLearnAggregateLimitUpdate(MAX_MAC_ENTRIES_NUM);

        dmDpoe_OnuS1InterfaceNameUpdate();
    }
#endif

    return 0;
}

char *EponGetUniRealIfName(U16 port)
{
    return EponDevGetUniRealIfName(port);
}

char *EponGetEponRealIfName(void)
{
    return eponRealIfname;
}

void EponGetUniMcastName(char *mcastIfName, const char *ifname)
{
    if (!ifname || !mcastIfName)
        return;

#ifdef EPON_ENABLE_LINUXTC
    if ((g_vendorMask & OAM_CTC_SUPPORT) && (EponDevGetOnuType() == EponOnuSfu))
    {
        sprintf(mcastIfName, "%s.m", ifname);
    }
    else
#endif
    {
        sprintf(mcastIfName, "%s", ifname);
    }
}

void EponGetEponMcastName(char *mcastIfName, const char *ifname)
{
    if (!mcastIfName)
        return;

#ifdef EPON_ENABLE_LINUXTC
    if ((g_vendorMask & OAM_CTC_SUPPORT) && (EponDevGetOnuType() == EponOnuSfu))
    {
        sprintf(mcastIfName, "%s.m", ifname);
    }
    else
#endif
    {
        sprintf(mcastIfName, "%s", eponVlanIfname);
    }
}

void EponAppResourceCounterInit(void)
{
    memset(&eponAppResourceCount, 0, sizeof(EponAppResourceCounter));
}

void EponAppResourceCounterExitChecker(void)
{
    assert(eponAppResourceCount.rxtx_socket_num == 0);
    assert(eponAppResourceCount.mac_alloc_num == 0);
}

void EponAppResourceCounterIncrease(EponAppResourceCounterType type)
{
    switch (type)
    {
        case EPONAPP_COUNTER_RXTX_SOCKET:
            eponAppResourceCount.rxtx_socket_num++;
            break;
        case EPONAPP_COUNTER_MAC_ALLOC:
            eponAppResourceCount.mac_alloc_num++;
            break;
        default:
            return;
    }
}

void EponAppResourceCounterDecrease(EponAppResourceCounterType type)
{
    switch (type)
    {
        case EPONAPP_COUNTER_RXTX_SOCKET:
            eponAppResourceCount.rxtx_socket_num--;
            break;
        case EPONAPP_COUNTER_MAC_ALLOC:
            eponAppResourceCount.mac_alloc_num--;
            break;
        default:
            return;
    }
}