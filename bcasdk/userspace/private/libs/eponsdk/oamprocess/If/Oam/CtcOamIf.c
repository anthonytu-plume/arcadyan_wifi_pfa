//
// <:copyright-BRCM:2002:proprietary:epon
//
//   Copyright (c) 2002 Broadcom
//   All Rights Reserved
//
// This program is the proprietary software of Broadcom and/or its
// licensors, and may only be used, duplicated, modified or distributed pursuant
// to the terms and conditions of a separate, written license agreement executed
// between you and Broadcom (an "Authorized License").  Except as set forth in
// an Authorized License, Broadcom grants no license (express or implied), right
// to use, or waiver of any kind with respect to the Software, and Broadcom
// expressly reserves all rights in and to the Software and all intellectual
// property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
// NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
// BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
//
// Except as expressly set forth in the Authorized License,
//
// 1. This program, including its structure, sequence and organization,
//    constitutes the valuable trade secrets of Broadcom, and you shall use
//    all reasonable efforts to protect the confidentiality thereof, and to
//    use this information only in connection with your use of Broadcom
//    integrated circuit products.
//
// 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
//    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
//    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
//    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
//    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
//    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
//    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
//    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
//    PERFORMANCE OF THE SOFTWARE.
//
// 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
//    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
//    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
//    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
//    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
//    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
//    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
//    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
//    LIMITED REMEDY.
//:>

#include "CtcOnuOam.h"
#include "CtcOamDiscovery.h"
#include "CtcAlarms.h"
#include "CtcOamIf.h"
#include "CtcVlan.h"
#include "CtcOamFileTransfer.h"
#include "CtcEncryption.h"
#include "CtcStats.h"
#include "CtcOptDiag.h"
#include "OamOnu.h"
#include "OnuOs.h"
#include "OamIeee.h"
#include "OsAstMsgQ.h"
#include "OntmTimer.h"
#include "PonMgrEncrypt.h"
#include "Utils.h"
#include "eponctl_api.h"
#include "TkMsgProcess.h"
#include "OamProcessInit.h"
#include "rdpa_types.h"
#include "rdpactl_api.h"
#include "Alarms.h"
#include <linux/if_bridge.h>
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "rut_tmctl_wrap.h"
#endif
#include "CmsWrapper.h"
#ifdef EPON_ENABLE_LINUXTC
#include "CtcMcast.h"
#endif
#include "TkOs.h"
#include "VlanUtil_defs.h"
#include "tmctl_api.h"
#include "Laser.h"

#define CTC_CTRL_LLID_INDEX 0

extern BOOL BULK ctcIeeeOamProcessing;

static void CtcSpecialRegisterSet(BOOL isSet)
{
#if defined(CONFIG_BCM96858)
    if (eponDevInfo.upPonRate != LaserRate10G)
    {
        return;
    }

    if (isSet)
    {
        EponRunSystemCommand("/opt/scripts/sw 0x80180314 0x00100010");
        EponRunSystemCommand("/opt/scripts/dw 0x80180314");
    }
    else
    {
        EponRunSystemCommand("/opt/scripts/sw 0x80180314 0x00040004");
        EponRunSystemCommand("/opt/scripts/dw 0x80180314");
    }
#endif
}

void CtcDisableWanService(U8 link)
{
    EponSdkNotice("link=%d", link);
    if (EponDevGetOnuType() == EponOnuSfu)
    {
        CtcVlanProcessWanService(FALSE);
    }
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    if (msgWrapperSendLinkStatusEvent(link, FALSE, NULL, 0) != 0)
    {
        EponSdkError("stop wan_service fail");
    }
#endif
}

void CtcEnableWanService(U8 link)
{
    WanStatePara para;
    para.index = link;
    para.enable = TRUE;
#if defined(EPON_ENABLE_LINUXTC)
    char *wanService = NULL;
    int wanStrlen = 0;
#else
    char wanService[] = "1=Bridge:cpe-bridge;";
    int wanStrlen = strlen(wanService);
#endif

    EponSdkNotice("link=%d", link);

    CtcSpecialRegisterSet(TRUE);

    if (eponStack_CfgL2PonState(EponSetOpe, &para) == 0)
    {
#if defined(EPON_HGU)
        static BOOL isFirst = TRUE;

        if (EponDevGetOnuType() == EponOnuHgu) //Hgu
        {
            if (isFirst)
            {
                U16 phyLlid = 0;
                U16 idxMcast = 16;

                eponStack_CtlGetMcast(0, &phyLlid, &idxMcast, ActGetMcastLlidAndIdxByUcastIdx);

                 EponVlanCreateSubInterface(EponGetEponRealIfName(), eponVeipIfname[EROUTER_VEIP_IDX], idxMcast);
                 ipSetDevUpDown(eponVeipIfname[EROUTER_VEIP_IDX], TRUE);

                 isFirst = FALSE;
            }
            if (msgWrapperSendLinkStatusEvent(link, TRUE, NULL, 0) != 0)
            {
                EponSdkError("start wan_service fail");
            }
        }

        else if (EponDevGetOnuType() == EponOnuSfu)
#endif
        {
            if (msgWrapperSendLinkStatusEvent(link, TRUE, wanService, wanStrlen) != 0)
            {
                EponSdkError("start wan_service fail");
            }
            else
            {
                CtcVlanProcessWanService(TRUE);
#ifdef EPON_ENABLE_LINUXTC
                CtcMcastTcCreate();
#endif
            }
        }
    }
    else
    {
        EponSdkError("failed to set L2 Pon state in epon stack");
    }
}

BOOL CtcNLMsgNewLinkHandleIf(U8 state, U8 port)
{
    if (state == BR_STATE_BLOCKING)
    {
        CtcAlmSetCond(OamCtcAttrEthPortFailure, port, AlmInfoLen0, 0ULL);
        CtcAlmSetCond(OamCtcAttrEthPortLoopback, port, AlmInfoLen0, 0ULL);
        return TRUE;
    }
    else if (state == BR_STATE_FORWARDING)
    {
        CtcAlmClrCond(OamCtcAttrEthPortLoopback, port, AlmInfoLen0, 0ULL);
        CtcAlmClrCond(OamCtcAttrEthPortFailure, port, AlmInfoLen0, 0ULL);
        return TRUE;
    }

    return FALSE;
}

void CtcNLMsgEthHandleIf(OnuAssertId type, U8 inst)
{
    if (type == OsAstAlmPortLinkDown)
    {
        CtcStatsSetPortChg(inst, FALSE);
        OsAstMsgQSet(OsAstAlmPortLinkDown, inst, 0);
    }
    else
    {
        CtcStatsSetPortChg(inst, TRUE);
        OsAstMsgQClr(OsAstAlmPortLinkDown, inst, 0);
    }
}

void CtcLinkResetHandleIf(U8 inst, U8 stat)
{
    OsAstMsgQClr(OsAstAlmLinkCtcOamDiscComplete, inst, stat);

    if (inst == 0)
    {
        CtcSpecialRegisterSet(FALSE);
    }

    //the link down, just reset encryption information
    OamCtcEncryptResetLink(inst);
}

void CtcAlarmNotifyHandleIf(AlmCondition cond, U8 inst, StatId stat)
{
    CtcAlmCont BULK ctcAlmCont;
    if (CtcAlmCondCreate(&ctcAlmCont, cond, inst, stat))
    {
        CtcAlmTlvAdd(&ctcAlmCont);
    }
}

void Ctc100msHandleIf(void)
{
    OamCtcProcess100MsTimer();
    CtcOamFile100MsTimer();
    CtcOptDiagPoll();
}

void Ctc1sHandleIf(void)
{
    CtcStats1sTimer();
    CtcAlm1sTimer();
    AlarmLedPoll();
}

void VendorCtcOamInit(void)
{
    OamCtcInit();

    CtcOptDiagInit();
    CtcStatsInit();

    OnuOsAssertHandleSet(OsAstAlmLinkCtcOamDiscComplete, CtcEnableWanService);
    OnuOsAssertClearHandleSet(OsAstAlmLinkCtcOamDiscComplete, CtcDisableWanService);
}

void CtcOamInfoTlvGetIf(OuiVendor oam, LinkIndex link, U8 BULK *msg, U8 *len)
{
    *len = 0;
    if (oam != OuiCtc)
        return;

    *len = CtcOamInfoTlvGet(link, msg);
}

void CtcOamInfoTlvHandleIf(OuiVendor oam, LinkIndex link, const OamInfoTlv BULK *tlv)
{
    if (oam != OuiCtc)
        return;

    CtcOamInfoTlvHandle(link, (OamCtcInfoTlvHeader *)tlv);
}

void OamCtcHandleIf(OuiVendor oam, LinkIndex link, U8 BULK *msg)
{
    if (oam != OuiCtc)
        return;

    ctcIeeeOamProcessing = TRUE;
    OamCtcHandle(link, msg);
    ctcIeeeOamProcessing = FALSE;
}

void OamCtcTimerHandleIf(OuiVendor oam, OntmTimerId timerId)
{
    if (oam != OuiCtc)
        return;

    OamCtcTimerHandle(timerId);
}

static int OamCtcDataQueueCreate(void)
{
    int rc = 0;
    U8 qIndex = 0;
    tmctl_if_t tm_if;
    tmctl_queueCfg_t tmctl_queueCfg;

    for (qIndex = 0; qIndex <= DEF_CTC_SLLID_LAST_Q_NUM; qIndex++)
    {
        tm_if.eponIf.llid = CTC_CTRL_LLID_INDEX;
        memset(&tmctl_queueCfg, 0, sizeof(tmctl_queueCfg));
        tmctl_queueCfg.qid = qIndex;
#if HIGH_P_LOW_IDX
        /*to adapt tmctl HIGH_P_LOW_IDX*/
        tmctl_queueCfg.priority = DEF_CTC_SLLID_LAST_Q_NUM;
        if (qIndex == DEF_CTC_SLLID_LAST_Q_NUM)
        {
            tmctl_queueCfg.priority = DEF_CTC_SLLID_LAST_Q_NUM - 1;
        }
#else
        tmctl_queueCfg.priority = 0;
        if (qIndex == DEF_CTC_SLLID_LAST_Q_NUM)
        {
            tmctl_queueCfg.priority = 1;
        }
#endif
        tmctl_queueCfg.qsize = TMCTL_DEFAULT_QUEUE_SIZE;
        tmctl_queueCfg.weight = 0;
        tmctl_queueCfg.schedMode = TMCTL_SCHED_SP;

        if (tmctl_setQueueCfg(TMCTL_DEV_EPON, &tm_if, &tmctl_queueCfg) != TMCTL_SUCCESS)
        {
            EponSdkError("tmctl_setQueueCfg failed :qid=%d\n", qIndex);
            rc = -1;
            break;
        }
    }

    return rc;
}

int VendorCtcDataPathInit(void)
{
    int rc = 0;
    rdpa_epon_mode epon_mode = rdpa_epon_ctc_dyn;

    if (EponDevGetOnuType() == EponOnuSfu) //Sfu
        epon_mode = rdpa_epon_ctc;

    if ((rc = rdpaCtl_LlidCreate(epon_mode, CTC_CTRL_LLID_INDEX)))
    {
        EponSdkError("rdpaCtl_LlidCreate() failed: rc(%d)\n", rc);
    }

    if (EponDevGetOnuType() == EponOnuHgu) //Hgu
        rdpaCtl_set_sys_car_mode(TRUE);

    if (EponDevGetOnuType() == EponOnuSfu) //Sfu
        rc = OamCtcDataQueueCreate();

    return rc;
}

int VendorCtcDataPathUnInit(void)
{
    return OamDestroyLlid(CTC_CTRL_LLID_INDEX, rdpa_epon_ctc);
}

void VendorCtcInit(U8 VendorMask)
{
    // create a CB structure
    OamHandlerCB *ctcCbPtr;

    ctcCbPtr = OamProcessAllocCB();
    if (ctcCbPtr == NULL)
        return;

    if ((!VendorMask) || (VendorMask & OAM_CTC_SUPPORT) || (VendorMask & OAM_CUC_SUPPORT))
    {
        ctcCbPtr->isActive = TRUE;
        EponSdkPrint("CTC OAM stack registered\n");
    }

    // register feature callback
    ctcCbPtr->VendorOamInit = VendorCtcOamInit;
    ctcCbPtr->VendorLinkInit = CtcLinkInit;
    ctcCbPtr->VendorOamInfoTlvGet = CtcOamInfoTlvGetIf;
    ctcCbPtr->VendorOamInfoTlvHandle = CtcOamInfoTlvHandleIf;
    ctcCbPtr->VendorOamVendorHandle = OamCtcHandleIf;
    ctcCbPtr->VendorLinkResetHandle = CtcLinkResetHandleIf;
    ctcCbPtr->VendorAlarmNotify = CtcAlarmNotifyHandleIf;
    //ctcCbPtr->VendorEncKeyExchange;
    ctcCbPtr->VendorOamPoll = OamCtcPoll;

    // register timer callback
    ctcCbPtr->Timer100msHandler = Ctc100msHandleIf;
    ctcCbPtr->Timer1sHandler = Ctc1sHandleIf;
    ctcCbPtr->PollTimerHandler = OamCtcTimerHandleIf;

    ctcCbPtr->NLMsgEthLinkStHandler = CtcNLMsgEthHandleIf;
    ctcCbPtr->NLMsgNewLinkHandler = CtcNLMsgNewLinkHandleIf;
}

// end CtcOamIf.c
