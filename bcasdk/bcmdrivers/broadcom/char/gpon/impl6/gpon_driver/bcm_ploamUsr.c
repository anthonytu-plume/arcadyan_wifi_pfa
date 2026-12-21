/*
 * <:copyright-BRCM:2007:proprietary:gpon
 *
 *    Copyright (c) 2007 Broadcom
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
 */ /*impl4 API:*/
#include <bcmtypes.h>
#include <bcm_ploam_api.h>
#include "bcm_ploamUsr.h"
#include "bcm_ploamPortCtrl.h"
#include <linux/bcm_log.h>
#include <rdpa_api.h>
#include <rdpa_gpon.h>
#include <rdpa_gpon_misc.h>
#include <rdpa_ag_gpon.h>
#include "bcm_ploam.h"
#include "bcm_ploamCounterMon.h"
#include "bcm_ploamEvent.h"
#include "bcm_ploamAlarm.h"
#include "bcm_gponGenl.h"
#include "wan_drv.h"
#include "pon_sm_common.h"
#include "pon_pwm_api.h"
#ifdef CONFIG_BCM_GPON_TODD
#include <gpon_tod_gpl.h>
#endif

extern bdmf_object_handle *rdpa_port_obj;

#ifndef PLOAM_DEVICE_MAJOR
#define PLOAM_DEVICE_MAJOR            319
#endif /*PLOAM_DEVICE_MAJOR*/
#ifndef USER_PLOAM_DEVICE_MAJOR
#define USER_PLOAM_DEVICE_MAJOR       317
#endif /*USER_PLOAM_DEVICE_MAJOR*/

#ifndef USER_PLOAM_TOD_DEVICE_MAJOR
#define USER_PLOAM_TOD_DEVICE_MAJOR   307
#endif /*USER_PLOAM_TOD_DEVICE_MAJOR*/

#define UNCONFIGURE_TCONT_ID 255

extern PON_SM_CALLBACK_FUNC pon_sm_cb;

/**
 * Local Types
 **/
typedef struct {
  wait_queue_head_t ploamWriteWaitQueue;
  wait_queue_head_t ploamReadWaitQueue;
  wait_queue_head_t eventReadWaitQueue;
  struct semaphore ploamSem;
  struct semaphore usrPloamSem;
  wait_queue_head_t ploamTodReadWaitQueue;
  BCM_Ploam_AllocId_Events_Map allocIdEventsMap;
  struct semaphore usrPloamTodSem;
  BCM_PloamEventState *eventObjp;
  bool initialized;
  bool created;
} BCM_PloamUsrState;

/**
 * Local variables
 **/
static int ploamMajor = PLOAM_DEVICE_MAJOR;
static int userPloamMajor = USER_PLOAM_DEVICE_MAJOR;
static BCM_PloamUsrState ploamUsrState;
static BCM_PloamUsrState *ploamUsrStatep = &ploamUsrState;
static int ploamIOCsetSerialPasswd(BCM_Ploam_SerialPasswdInfo* serialPasswdInfop);
static int get_gem_object_by_port_or_flow(UINT16 *gemPortIndex, UINT16 gemPortID, bdmf_object_handle *gem);
extern bdmf_object_handle gponObj;

typedef int (PloamIOCfun)(void* arg);

typedef struct {
    uint8_t cmdId;
    PloamIOCfun* fun;
    int argSize;
    bool checkArg;
    ploam_dump_ops_t dump_ops;
} PloamIOCentry;

static int prbs_mode, prbs_enabled;


static int ploamIOCgetEventStatus(BCM_Ploam_EventStatusInfo* eventStatusInfop) {
    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"");

  eventStatusInfop->eventBitmap = bcm_ploamEventRead(ploamUsrStatep->eventObjp);
  eventStatusInfop->eventMask = ~bcm_ploamEventGetMask(ploamUsrStatep->eventObjp);

  return 0;
}

static int ploamIOCmaskEvent(BCM_Ploam_EventMaskInfo* eventMaskInfop) {
  BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"");
  bcm_ploamEventSetMask(ploamUsrStatep->eventObjp, ~eventMaskInfop->eventMask);

  return 0;
}

static int ploamIOCgetAlarmStatus(BCM_Ploam_AlarmStatusInfo* alarmStatusInfop) {
    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"");

  bcm_ploamAlarmStatus(alarmStatusInfop);
    alarmStatusInfop->alarmMaskBitmap ^= 0xffffffff;

    return 0;
}

static int ploamIOCmaskAlarm(BCM_Ploam_MaskAlarmInfo* maskAlarmInfop) {
    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"");
  bcm_ploamAlarmSetMask(~maskAlarmInfop->alarmMaskBitmap);
    return 0;
}

static int ploamIOCsetSfSdThreshold(BCM_Ploam_SFSDthresholdInfo* sfsdThresholdInfop) {
    rdpa_gpon_link_cfg_t link_cfg;
    bdmf_error_t rc;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"");

    bdmf_lock();
    rc = rdpa_gpon_link_cfg_get(gponObj, &link_cfg);
    if (rc < 0)
        goto exit;

    link_cfg.ber_threshold_for_sf_assertion = sfsdThresholdInfop->sf_exp;
    link_cfg.ber_threshold_for_sd_assertion = sfsdThresholdInfop->sd_exp;
    rc = rdpa_gpon_link_cfg_set(gponObj, &link_cfg);

exit:
    bdmf_unlock();
    BCM_LOG_DEBUG (BCM_LOG_ID_PLOAM,
        "ploamIOCsetSfSdThreshold: sf = %d sd = %d rc = %d \n",
        sfsdThresholdInfop->sf_exp, sfsdThresholdInfop->sd_exp, rc);
    return rc;
}

static int ploamIOCgetSfSdThreshold(BCM_Ploam_SFSDthresholdInfo* sfsdThresholdInfop) {
    bdmf_error_t rc = BDMF_ERR_OK;
    rdpa_gpon_link_cfg_t pon_param;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"");

    rc = rdpa_gpon_link_cfg_get(gponObj, &pon_param);
    if(rc < 0)
        return rc;

    sfsdThresholdInfop->sf_exp = pon_param.ber_threshold_for_sf_assertion;
    sfsdThresholdInfop->sd_exp = pon_param.ber_threshold_for_sd_assertion;

    BCM_LOG_DEBUG (BCM_LOG_ID_PLOAM," get gpon link cfg: sf = %d sd = %d rc = %d\n",
        sfsdThresholdInfop->sf_exp, sfsdThresholdInfop->sd_exp,rc);

    return 0;
}



static int ploamIOCstart(BCM_Ploam_StartInfo* startInfop) {
    return bcm_ploamStart(startInfop->initOperState);
}

static int ploamIOCstop(BCM_Ploam_StopInfo* stopInfop)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    rdpa_pon_link_state link_state;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"sendDyingGasp = %d\n", stopInfop->sendDyingGasp);

    if (stopInfop->sendDyingGasp)
    {
        bdmf_lock();
        rc = rdpa_gpon_pon_link_state_get(gponObj, &link_state);
        if (rc != BDMF_ERR_OK)
        {
            BCM_LOG_NOTICE( BCM_LOG_ID_PLOAM,"rdpa_gpon_pon_link_state_get: error = %d", rc);
            bdmf_unlock();
            return rc;
        }

        if (link_state.link_oper_state == rdpa_pon_operational_o5)
        {
            rc = bcm_ploamSendDyingGasp();

            if (rc != BDMF_ERR_OK)
            {
                BCM_LOG_NOTICE( BCM_LOG_ID_PLOAM,"bcm_ploamSendDyingGasp: error = %d", rc);
            }
        }
        else
        {
            BCM_LOG_NOTICE( BCM_LOG_ID_PLOAM_FSM, "ONU is not in operation state. Dying Gasp is not sent" );
        }

        bdmf_unlock();
    }

    udelay (1000);

    rc = rdpa_gpon_link_activate_set(gponObj, rdpa_link_deactivate);

    BCM_LOG_NOTICE(BCM_LOG_ID_PLOAM, "\nploamIOCstop: error = %d \n", rc);

    return rc;
}

static int ploamIOCgetState(BCM_Ploam_StateInfo* stateInfop) {
    bdmf_error_t rc = BDMF_ERR_OK;
    rdpa_pon_link_state pon_link_state;

    rc = rdpa_gpon_pon_link_state_get(gponObj, &pon_link_state);
    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "rdpa_gpon_pon_link_state_get returned %d", rc);
    }

    switch (pon_link_state.admin_state)
    {
    case rdpa_pon_admin_state_not_ready:
    case rdpa_pon_admin_state_inactive:
        stateInfop->adminState = BCM_PLOAM_ASTATE_OFF ;
        break;
    case rdpa_pon_admin_state_active:
        stateInfop->adminState = BCM_PLOAM_ASTATE_ON ;
        break;
    default:
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "pon_link_state.admin_state == %d", pon_link_state.admin_state);
        return (-1);
    }


    switch (pon_link_state.link_oper_state)
    {
    case rdpa_pon_init_o1:
        stateInfop->operState = BCM_PLOAM_OSTATE_INITIAL_O1 ;
        break;
    case rdpa_pon_standby_o2:
        stateInfop->operState = BCM_PLOAM_OSTATE_STANDBY_O2 ;
        break;
    case rdpa_pon_serial_num_o3:
    case rdpa_pon_serial_num_o2_3:
        stateInfop->operState = BCM_PLOAM_OSTATE_SERIAL_NUMBER_O3 ;
        break;
    case rdpa_pon_ranging_o4:
        stateInfop->operState = BCM_PLOAM_OSTATE_RANGING_O4 ;
        break;
    case rdpa_pon_operational_o5:
        stateInfop->operState = BCM_PLOAM_OSTATE_OPERATION_O5 ;
        break;
    case rdpa_pon_popup_o6:
        stateInfop->operState = BCM_PLOAM_OSTATE_POPUP_O6 ;
        break;
    case rdpa_pon_emergency_stop_o7:
        stateInfop->operState = BCM_PLOAM_OSTATE_EMERGENCY_STOP_O7 ;
        break;
    case rdpa_pon_ds_tuning_o8:
        stateInfop->operState = BCM_PLOAM_OSTATE_DS_TUNING_O8 ;
        break;
    case rdpa_pon_us_tuning_o9:
        stateInfop->operState = BCM_PLOAM_OSTATE_US_TUNING_O9 ;
        break;
    default:
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "pon_link_state.link_oper_state == %d", pon_link_state.link_oper_state);
        return (-2);
    }

    return 0;
}


static int ploamIOCgetMsgCounters(BCM_Ploam_MessageCounters* msgCountersp) {
    BCM_PloamSwCounters swCounters;

    bcm_ploamGetCounters(&swCounters, msgCountersp->reset);

    msgCountersp->crcErrors = bcm_ploamCounterMonGetLinkCounter(BCM_GPON_MACDS_COUNTER_UERR_PLOAM,
        msgCountersp->reset);
    msgCountersp->rxPloamsBcast = swCounters.rxPloamsBcast;
    msgCountersp->rxPloamsDiscarded = swCounters.rxPloamsDiscarded;
    msgCountersp->rxPloamsNonStd = swCounters.rxPloamsNonStd;
    msgCountersp->rxPloamsTotal = swCounters.rxPloamsTotal;
    msgCountersp->rxPloamsUcast = swCounters.rxPloamsUcast;
    msgCountersp->txPloams = swCounters.txPloams;
    msgCountersp->txPloamsNonStd = swCounters.txPloamsNonStd;

    return 0;
}

static int ploamIOCgetStats(BCM_Ploam_StatCounters* statCounters)
{
    bcm_ploamGetStats(statCounters);

    return 0;
}

static int ploamIOCgetEqD(BCM_Ploam_EqD* EqD)
{
    bdmf_error_t rc = BDMF_ERR_OK;

    rc = rdpa_gpon_equalization_delay_get(gponObj, (bdmf_number *) &(EqD->equalization_delay));
    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "rdpa_gpon_equalization_delay_get returned %d", rc);
    }

    rc = rdpa_gpon_initial_equalization_delay_get(gponObj, (bdmf_number *) &(EqD->equalization_delay_o5_entry));
    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "rdpa_gpon_initial_equalization_delay_get returned %d", rc);
    }

    return 0;
}

static int ploamIOCgetStackMode(BCM_Ploam_StackMode* stackModeP)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    rdpa_gpon_stack_mode_t rdpaStackMode;
    /* rdpa to pon mode convTable, this must do same as 'rdpa_stack_mode_2_pon_mac_mode' table */
    const BCM_Ploam_StackModeEnum convTable[] = {
        [rdpa_stack_mode_hsp_50g]     =  BCM_PLOAM_MODE_HSP_50G,
        [rdpa_stack_mode_hsp_25g]     =  BCM_PLOAM_MODE_HSP_25G,
        [rdpa_stack_mode_hsp_12_5g]   =  BCM_PLOAM_MODE_HSP_12_5G,
        [rdpa_stack_mode_xgpon]       =  BCM_PLOAM_MODE_XGPON,
        [rdpa_stack_mode_ngpon2_10g]  =  BCM_PLOAM_MODE_NGPON2_10G,
        [rdpa_stack_mode_ngpon2_2_5g] =  BCM_PLOAM_MODE_NGPON2_2_5G,
        [rdpa_stack_mode_xgs]         =  BCM_PLOAM_MODE_XGS,
        [rdpa_stack_mode_gpon]        =  BCM_PLOAM_MODE_GPON
    };

    rc = rdpa_gpon_stack_mode_get(gponObj, &rdpaStackMode);
    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "rdpa_gpon_stack_mode_get returned %d", rc);
        return (-1);
    }
    else if (rdpaStackMode < ARRAY_SIZE(convTable))
    {
        stackModeP->stackMode = (UINT32) convTable[(int) rdpaStackMode];
    }
    else
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "rdpaStackMode(%d) out of range", rdpaStackMode);
        return (-1);
    }

    return 0;
}

static int readGemCounters(int index, BCM_Ploam_GemPortCounters* gemPortCountersp)
{
    int rc;
    BCM_Ploam_GemPortCounters gemCounters;

    rc = bcm_ploamIOCgetGemCounters(gemPortCountersp->reset, index, &gemCounters);

    if (rc == 0)
    {
        /* convert structures */
        gemPortCountersp->rxBytes += gemCounters.rxBytes;
        gemPortCountersp->rxFragments += gemCounters.rxFragments;
        gemPortCountersp->rxFrames += gemCounters.rxFrames;
        gemPortCountersp->rxDroppedFrames += gemCounters.rxDroppedFrames;
        gemPortCountersp->rxMcastAcceptedFrames += gemCounters.rxMcastAcceptedFrames;
        gemPortCountersp->rxMcastDroppedFrames += gemCounters.rxMcastDroppedFrames;
        gemPortCountersp->txBytes += gemCounters.txBytes;
        gemPortCountersp->txFragments += gemCounters.txFragments;
        gemPortCountersp->txFrames += gemCounters.txFrames;
        gemPortCountersp->txDroppedFrames += gemCounters.txDroppedFrames;
   }

   return rc;
}

static int ploamIOCgetGemPortCounters(BCM_Ploam_GemPortCounters* gemPortCountersp)
{
    int rc = 0;
    int index;
    UINT16 gemFlow;

    if (INVALID_GEM_INDEX_ETH_ALL(gemPortCountersp->gemPortIndex) ||
        INVALID_GEM_PORT(gemPortCountersp->gemPortID))
    {
        return -EINVAL_PLOAM_GEM_PORT;
    }

    /* Reset counters */
    gemPortCountersp->rxBytes = 0;
    gemPortCountersp->txBytes = 0;
    gemPortCountersp->rxFragments = 0;
    gemPortCountersp->txFragments = 0;
    gemPortCountersp->txFrames = 0;
    gemPortCountersp->rxFrames = 0;
    gemPortCountersp->rxDroppedFrames = 0;
    gemPortCountersp->txDroppedFrames = 0;
    gemPortCountersp->rxMcastAcceptedFrames = 0;
    gemPortCountersp->rxMcastDroppedFrames = 0;

    /* Read all counters */
    if (gemPortCountersp->gemPortIndex == BCM_PLOAM_GEM_PORT_IDX_ALL)
    {
        for(index=0; index < RDPA_MAX_GEM_FLOW; index++)
        {
            readGemCounters(index, gemPortCountersp);
        }
    }
    else if (gemPortCountersp->gemPortIndex == BCM_PLOAM_GEM_PORT_IDX_ETH_ALL)
    {
        BCM_OmciPortInfo omciPortInfo;
		
        bcm_ploamPortCtrlGetOmciPortInfo(&omciPortInfo);

        for (index=0; index < RDPA_MAX_GEM_FLOW; index++)
        {
            if (index != omciPortInfo.portId)
            {
                readGemCounters(index, gemPortCountersp);
            }
        }
    }
    else
    {
        /* Found specific counter according to Port */
        if (gemPortCountersp->gemPortIndex == BCM_PLOAM_GEM_PORT_IDX_UNASSIGNED)
        {
            if (gemPortCountersp->gemPortID == BCM_PLOAM_GEM_PORT_ID_UNASSIGNED)
            {
                return -EINVAL_PLOAM_GEM_PORT;
            }
            else
            {
                rc = get_gem_flow_id_by_gem_port((bdmf_number)gemPortCountersp->gemPortID, &gemFlow);
                if (rc < 0)
                {
                    BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_PORT,
                        "ploamIOCgetGemPortCounters: failed to find GEM port; rc=%d\n", rc);
                    return rc;
                }
            }
        }
        /* Found specific counter according to flow index */
        else
        {
            gemFlow = gemPortCountersp->gemPortIndex;
        }

        readGemCounters(gemFlow, gemPortCountersp);
    }

    return rc;
}

static int ploamIOCcfgGemPort(BCM_Ploam_CfgGemPortInfo* cfgGemPortInfop)
{
    return bcm_cfgGemPort (cfgGemPortInfop);
}


static int ploamIOCsetGemPortEncryption(BCM_Ploam_GemPortEncryption* dsGemEncription)
{
    int rc = 0;

    if (is_xgpon())
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "Not applicable to G.984.3 G-PON mode.\n");
        return rc;
    }

    if (INVALID_GEM_INDEX(dsGemEncription->gemIndex))  /* Configure by port */
    {
        rc = bcm_ploamPortCtrlEncryptGemPortById(dsGemEncription->gemPortId,
          dsGemEncription->encryption);
        if (rc == -ENOENT)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "Gem port doesn't exist: GEM portID=%d error %d\n",
              dsGemEncription->gemPortId, rc);
        }
    }
    else
    {
        rc = bcm_ploamPortCtrlEncryptGemPortByIdx(dsGemEncription->gemIndex,
          dsGemEncription->encryption);
        if (rc == -ENOENT)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "Gem port doesn't exist: Index %d error %d\n",
              dsGemEncription->gemIndex, rc);
        }
    }
    return rc;
}

static int ploamIOCgetTcontCfg(BCM_Ploam_TcontInfo* tcontInfop) {
    bdmf_number alloc_id;
    bdmf_boolean ploam_flag;
    bdmf_error_t rc = BDMF_ERR_OK;
    bdmf_object_handle tcont;
    bdmf_object_handle scheduler = NULL;
    rdpa_tm_sched_mode policy=rdpa_tm_sched_disabled;
    int tcontID = 0;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM_PORT,"");
    BCM_ASSERT(tcontInfop);

    if (INVALID_TCONT_INDEX(tcontInfop->tcontIdx))
        return -EINVAL_PLOAM_ARG;

    tcontID = tcontInfop->tcontIdx;
    SET_TCONT_IDX(tcontID);

    memset(tcontInfop, 0, sizeof (BCM_Ploam_TcontInfo));

    rc = rdpa_tcont_get(tcontID, &tcont);
    if(rc < 0)
    {
        BCM_LOG_ERROR (BCM_LOG_ID_PLOAM_PORT, "ploamIOCgetTcontCfg: can't get tcont error %d\n",rc);
        return -EINVAL_PLOAM_RESOURCE_UNAVAIL;
    }

    rc = rdpa_gpon_tcont_alloc_id_get(gponObj, tcont, &alloc_id);
    if(rc < 0)
    {
         BCM_LOG_ERROR (BCM_LOG_ID_PLOAM_PORT, "ploamIOCgetTcontCfg: can't get tcont alloc error %d\n",rc);
        goto exit;
    }

    tcontInfop->enabled = true;
    tcontInfop->allocID = alloc_id;

    rc = rdpa_gpon_tcont_assign_ploam_flag_get(gponObj, tcont, &ploam_flag);
    if(rc < 0)
    {
        BCM_LOG_ERROR (BCM_LOG_ID_PLOAM_PORT, "ploamIOCgetTcontCfg: can't get tcont ploam flag error %d\n",rc);
        goto exit;
    }
    if (ploam_flag)
        tcontInfop->ploamCreated = true;

    rc = rdpa_tcont_egress_tm_get(tcont, &scheduler );
    if(rc < 0)
    {
        if (scheduler==NULL)
            tcontInfop->schdPolicy = TCONT_SCHD_POLICY_NONE;
        else
        {
            BCM_LOG_ERROR (BCM_LOG_ID_PLOAM_PORT, "ploamIOCgetTcontCfg: can't get tcont scheduler %d\n",rc);
        goto exit;
        }
    }

    tcontInfop->refCount = 1;
    if (scheduler==NULL)
        tcontInfop->schdPolicy = TCONT_SCHD_POLICY_NONE;
    else
    {
        rc = rdpa_egress_tm_mode_get(scheduler,&policy);
        if(rc < 0)
        {
            BCM_LOG_ERROR (BCM_LOG_ID_PLOAM_PORT, "ploamIOCgetTcontCfg: can't get tcont policy %d\n",rc);
            goto exit;
        }
     }
     if ( policy == rdpa_tm_sched_sp )
         tcontInfop->schdPolicy = TCONT_SCHD_POLICY_SP;
     else if ( policy == rdpa_tm_sched_wrr )
         tcontInfop->schdPolicy = TCONT_SCHD_POLICY_WRR;
     else
         tcontInfop->schdPolicy = TCONT_SCHD_POLICY_NONE;

     BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"tcontIdx %d created by omci and enabled, ploam arrived %u allocId %d ",
         tcontInfop->tcontIdx,tcontInfop->ploamCreated, tcontInfop->allocID);

exit:
    bdmf_put(tcont);
    return rc;
}

static int ploamIOCcfgTcontAllocId(BCM_Ploam_TcontAllocIdInfo* cfgTcontp)
{
    bdmf_error_t rc = BDMF_ERR_OK, rc_exist = BDMF_ERR_OK;
    bdmf_object_handle tcont = NULL;
    BDMF_MATTR_ALLOC(tcont_attrs, rdpa_tcont_drv());
    int tcontID = 0;

    BCM_LOG_DEBUG (BCM_LOG_ID_PLOAM, "ploamIOCcfgTcontAllocId: tcontIdx=0x%x, allocID=0x%x\n",
        cfgTcontp->tcontIdx, cfgTcontp->allocID);

    if (INVALID_TCONT_INDEX(cfgTcontp->tcontIdx) || INVALID_ALLOC(cfgTcontp->allocID))
    {
        rc = -EINVAL_PLOAM_ARG;
        goto exit;
    }

    tcontID = cfgTcontp->tcontIdx;
    SET_TCONT_IDX(tcontID);

    if ( cfgTcontp->allocID != BCM_PLOAM_ALLOC_ID_UNASSIGNED ) 	
    {
        /* configure tcont */
        rc_exist = rdpa_tcont_get(tcontID, &tcont);
        if (rc_exist != BDMF_ERR_OK) /* New TCONT Object */
        {
            rc = rdpa_tcont_index_set(tcont_attrs, tcontID);
            rc = rc ? rc : bdmf_new_and_set(rdpa_tcont_drv(), NULL, tcont_attrs, &tcont);
            if (rc < 0)
            {
                BCM_LOG_NOTICE(BCM_LOG_ID_PLOAM, "Create Object TCONT=%d, RDPA TCONT=%d, error = %d",
                    cfgTcontp->tcontIdx, tcontID, rc);
                goto exit;
            }
        }

        /* Configure / Modify Alloc ID */
        rc = rdpa_gpon_tcont_alloc_id_set(gponObj, tcont, cfgTcontp->allocID);
        if (rc < 0)
        {
            BCM_LOG_ERROR (BCM_LOG_ID_PLOAM, "Config GPON allocID=%d failed, error = %d",
                cfgTcontp->allocID, rc);
        }

        /* Modify or New TCONT create - GPON configuration failed */
        if (rc_exist == BDMF_ERR_OK || rc < 0)
            bdmf_put(tcont);

        bcm_initGemPortList(tcontID);
    }

exit:
    BDMF_MATTR_FREE(tcont_attrs);
    return rc;
}

static int ploamIOCdecfgTcontAllocId(BCM_Ploam_TcontAllocIdInfo* cfgTcontp)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    bdmf_object_handle tcont = NULL;
    int tcontID = 0;

    BCM_LOG_DEBUG( BCM_LOG_ID_PLOAM, "ploamIOCdecfgTcontAllocId: tcontIdx=0x%x, allocID=0x%x\n",
        cfgTcontp->tcontIdx, cfgTcontp->allocID);

    if (INVALID_TCONT_INDEX(cfgTcontp->tcontIdx))
        return -EINVAL_PLOAM_ARG;

    tcontID = cfgTcontp->tcontIdx;
    SET_TCONT_IDX(tcontID) ;
    bdmf_lock();
    rc = rdpa_tcont_get(tcontID, &tcont);
    if (rc)
    {
        bdmf_unlock();
        BCM_LOG_NOTICE(BCM_LOG_ID_PLOAM, "Remove failed OMCI TCONT=%d, RDPA TCONT=%d, allocID=%d, error = %d",
            cfgTcontp->tcontIdx, tcontID, cfgTcontp->allocID, rc);
        return rc;
    }

    /*
     * bw_mon_set_tcont will return error code if TCONT is not
     * monitored by UBM
     * error code could be ignored in those cases
     */
    pon_sm_cb.bw_mon_set_tcont (tcontID, BDMF_FALSE);

    rc = rdpa_gpon_tcont_alloc_id_delete(gponObj, tcont);
    bdmf_put(tcont);
    if (rc)
    {
        bdmf_unlock();
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "Remove TCONT=%d from GPON failed, error = %d",
            cfgTcontp->tcontIdx, rc);
        return rc;
    }

    bdmf_destroy(tcont);
    bdmf_unlock();

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM, "removed OMCI TCONT=%d, RDPA TCONT=%d, allocID=%d ",
        cfgTcontp->tcontIdx, tcontID, cfgTcontp->allocID);

    bcm_removeGemPortList(tcontID);

    return rc;
}

static int ploamIOCdeleteTcont(BCM_Ploam_TcontAllocIdInfo* cfgTcontp)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    bdmf_object_handle tcont = NULL;
    int tcontID = 0;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM, "ploamIOCdeleteTcont: tcontIdx=0x%x\n", cfgTcontp->tcontIdx);

    if (INVALID_TCONT_INDEX(cfgTcontp->tcontIdx))
        return -EINVAL_PLOAM_ARG;

    tcontID = cfgTcontp->tcontIdx;
    SET_TCONT_IDX(tcontID);

    bdmf_lock();
    rc = rdpa_tcont_get(tcontID, &tcont);
    if (rc)
    {
        bdmf_unlock();
        BCM_LOG_NOTICE(BCM_LOG_ID_PLOAM, "Delete failed, RDPA TCONT=%d, error = %d", tcontID, rc);
        return rc;
    }

    bdmf_put(tcont);
    bdmf_destroy(tcont);
    bdmf_unlock();

    return rc;
}

static int ploamIOCdeleteTcontConf(BCM_Ploam_TcontAllocIdInfo* cfgTcontp)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    bdmf_object_handle tcont = NULL;
    int tcontID = 0;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM, "ploamIOCdeleteTcontConf: tcontIdx=0x%x, allocID=0x%x\n",
        cfgTcontp->tcontIdx, cfgTcontp->allocID);

    if (INVALID_TCONT_INDEX(cfgTcontp->tcontIdx))
        return -EINVAL_PLOAM_ARG;

    tcontID = cfgTcontp->tcontIdx;
    SET_TCONT_IDX(tcontID);
    bdmf_lock();
    rc = rdpa_tcont_get(tcontID, &tcont);
    if (rc)
    {
        bdmf_unlock();
        BCM_LOG_NOTICE(BCM_LOG_ID_PLOAM, "Remove failed OMCI TCONT=%d, RDPA TCONT=%d, allocID=%d, error = %d",
            cfgTcontp->tcontIdx, tcontID, cfgTcontp->allocID, rc);
        return rc;
    }

    pon_sm_cb.bw_mon_set_tcont(tcontID, BDMF_FALSE);

    rc = rdpa_gpon_tcont_alloc_id_delete(gponObj, tcont);
    bdmf_put(tcont);
    if (rc)
    {
        bdmf_unlock();
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "Remove TCONT=%d from GPON failed, error = %d",
            cfgTcontp->tcontIdx, rc);
        return rc;
    }

    bdmf_unlock();

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM, "deconfigured OMCI TCONT=%d, RDPA TCONT=%d, allocID=%d ",
        cfgTcontp->tcontIdx, tcontID, cfgTcontp->allocID);

    bcm_removeGemPortList(tcontID);

    return rc;
}

/* FALSE: G.984.3(G-PON), TRUE: G.987(XG-PON), G.989(NG-PON2), G.9807(XGS). */
int is_xgpon(void)
{
    static rdpa_port_type wan_type = rdpa_port_type_none;

    if (wan_type != rdpa_port_type_none)
        return wan_type == rdpa_port_xgpon || wan_type == rdpa_port_hsp;

    rdpa_port_type_get(*rdpa_port_obj, &wan_type);

    return wan_type == rdpa_port_xgpon || wan_type == rdpa_port_hsp;
}

static int ploamIOCdecfgGemPort(BCM_Ploam_DecfgGemPortInfo* decfgGemPortInfop)
{
    bdmf_object_handle gem = NULL;
    rdpa_gpon_gem_ds_cfg_t gem_ds_cfg = {};
    int rc;

    if (INVALID_GEM_INDEX_ALL(decfgGemPortInfop->gemPortIndex) ||
        INVALID_GEM_PORT(decfgGemPortInfop->gemPortID))
    {
        return -EINVAL_PLOAM_ARG;
    }

    /* Remove all GEM flows */
    if (decfgGemPortInfop->gemPortIndex == BCM_PLOAM_GEM_PORT_IDX_ALL)
    {
        while ((gem = bdmf_get_next(rdpa_gem_drv(), gem, NULL)))
        {
            bcm_removeGemPortFromList(gem);
            /* Remove from GPON MAC */
            rdpa_gpon_gem_enable_set(gponObj, gem, BDMF_FALSE);
            /* Remove Object */
            bdmf_destroy(gem);
        }

        if (!is_xgpon())
        {
            bcm_ploamPortCtrlEraseAllEncryptionInfo();
        }

        return 0;
    }

    rc = get_gem_object_by_port_or_flow(&decfgGemPortInfop->gemPortIndex, decfgGemPortInfop->gemPortID, &gem);
    if (rc < 0)
    {
        BCM_LOG_NOTICE(BCM_LOG_ID_PLOAM,
          "decfgGemPort: not found, index=%d, portID=%d\n",
          decfgGemPortInfop->gemPortIndex, decfgGemPortInfop->gemPortID);
        return -EINVAL_PLOAM_GEM_PORT;
    }

    /* erase encrypt info */
    rc = rdpa_gpon_gem_ds_cfg_get(gponObj, gem, &gem_ds_cfg);
    if ((rc == BDMF_ERR_OK) && !is_xgpon())
    {
        bcm_ploamPortCtrlEraseEncryptionInfo(gem_ds_cfg.port);
    }

    bcm_removeGemPortFromList(gem);
    rdpa_gpon_gem_enable_set(gponObj, gem, BDMF_FALSE);
    bdmf_put(gem);
    bdmf_destroy(gem);


    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,
      "decfgGemPort: success, index=%d, portID=%d\n",
      decfgGemPortInfop->gemPortIndex, decfgGemPortInfop->gemPortID);

    return 0;
}

static int ploamIOClistGemPorts(BCM_Ploam_GemPortsList* gemPortsList)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    bdmf_object_handle gem = NULL;
    rdpa_gpon_gem_ds_cfg_t gem_ds_cfg = {};
    uint8_t numGemPorts = 0;
    bdmf_number gem_index;

    while ((gem = bdmf_get_next(rdpa_gem_drv(), gem, NULL)))
    {
        rc = rdpa_gpon_gem_ds_cfg_get(gponObj, gem, &gem_ds_cfg);
        if ((rc == BDMF_ERR_OK) && (numGemPorts < BCM_PLOAM_NUM_DATA_GEM_PORTS))
        {
            rdpa_gem_index_get(gem, &gem_index);
            gemPortsList->gemPort[numGemPorts].gemPortIndex = gem_index;
            gemPortsList->gemPort[numGemPorts].gemPortID = gem_ds_cfg.port;
            numGemPorts ++;
        }
    }
    gemPortsList->gemPortNum = numGemPorts;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,
      "listGemPorts: success, numGemPorts=%d\n", numGemPorts);

    return 0;
}


static int ploamIOCenableGemPort(BCM_Ploam_EnableGemPortInfo* enableGemPortInfop)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    bdmf_object_handle gem = NULL;
    int error = 0;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM, "gemPortIndex=0x%x, gemPortId=0x%x, enable=%d",
        enableGemPortInfop->gemPortIndex, enableGemPortInfop->gemPortID,
        enableGemPortInfop->enable);

    if (INVALID_GEM_INDEX(enableGemPortInfop->gemPortIndex) ||
        INVALID_GEM_PORT(enableGemPortInfop->gemPortID))
    {
        return -EINVAL_PLOAM_ARG;
    }

    bdmf_lock();
    rc = get_gem_object_by_port_or_flow(&enableGemPortInfop->gemPortIndex, enableGemPortInfop->gemPortID, &gem);
    rc = rc ? rc : rdpa_gpon_gem_enable_set(gponObj, gem, enableGemPortInfop->enable);
    bdmf_unlock();

    if (rc < 0)
    {
        BCM_LOG_ERROR (BCM_LOG_ID_PLOAM_PORT, "ploamIOCenableGemPort: GEM %d, E %d, error %d\n", enableGemPortInfop->gemPortID, enableGemPortInfop->enable, rc);
        error = -EINVAL_PLOAM_GEM_PORT;
    }

    if (gem)
        bdmf_put(gem);

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM, "enableGem(), gemPortIndex=0x%x, gemPortId=0x%x, enable=%d, ret %d",
        enableGemPortInfop->gemPortIndex, enableGemPortInfop->gemPortID,
        enableGemPortInfop->enable, error);
    return error;
}

static int ploamIOCgetGemPortCfg(BCM_Ploam_GemPortInfo* gemPortInfop)
{
    rdpa_gem_flow_ds_cfg_t ds_cfg;
    rdpa_gpon_gem_ds_cfg_t gem_ds_cfg = {};
    rdpa_gem_flow_us_cfg_t us_cfg;
    bdmf_object_handle gem = NULL;
    bdmf_error_t rc;
    bdmf_number allocID;
    int error = 0;

    if (INVALID_GEM_INDEX(gemPortInfop->gemPortIndex) ||
        INVALID_GEM_PORT(gemPortInfop->gemPortID))
    {
        BCM_LOG_ERROR (BCM_LOG_ID_PLOAM, "Parameter check failed for gemPortIdx %d gemPortId %d",
            gemPortInfop->gemPortIndex, gemPortInfop->gemPortID);
        return -EINVAL_PLOAM_ARG ;
    }

    gemPortInfop->allocID = BCM_PLOAM_ALLOC_ID_UNASSIGNED;

    rc = get_gem_object_by_port_or_flow(&gemPortInfop->gemPortIndex, gemPortInfop->gemPortID, &gem);
    rc = rc ? rc : rdpa_gem_ds_cfg_get(gem, &ds_cfg);
    if (rc < 0)
        goto out;

    /* Upstream Configuration */
    if (ds_cfg.destination != rdpa_flow_dest_iptv)
    {
        /* It's possible that gem object will have no upstream configuration */
        if (rdpa_gem_us_cfg_get(gem, &us_cfg) == BDMF_ERR_OK)
        {
            if (rdpa_gpon_tcont_alloc_id_get(gponObj, us_cfg.tcont, &allocID) == BDMF_ERR_OK)
                gemPortInfop->allocID = (UINT16)allocID;
        }
        gemPortInfop->isMcast = BDMF_FALSE;
    }
    else
    {
        gemPortInfop->isMcast = BDMF_TRUE;
    }

    rc = rdpa_gpon_gem_ds_cfg_get(gponObj, gem, &gem_ds_cfg);
    if (rc == BDMF_ERR_OK)
    {
        if (is_xgpon())
        {
            gemPortInfop->encryptionState = (gem_ds_cfg.enc_ring > rdpa_no_enc) ?
              BDMF_TRUE : BDMF_FALSE;
        }
        else
        {
            gemPortInfop->encryptionState = gem_ds_cfg.encryption;
        }
    }

out:
    if (rc < 0)
    {
        BCM_LOG_ERROR (BCM_LOG_ID_PLOAM_PORT, "ploamIOCgetGemPortCfg: GEM %d, error %d\n", gemPortInfop->gemPortID, rc);
        error = -EINVAL_PLOAM_GEM_PORT;
    }

    if (gem)
        bdmf_put(gem);

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,
      "getGemPortCfg: success, index=%d, portID=%d\n",
      gemPortInfop->gemPortIndex, gemPortInfop->gemPortID);

    return error;
}

static int ploamIOCgetAllocIds(BCM_Ploam_AllocIDs* allocIds) {

    bdmf_number alloc_id;
    bdmf_number tcont_id = 0;
    bdmf_boolean management = BDMF_FALSE;
    bdmf_object_handle tcont = NULL;
    UINT16 numAllocIDs = 0;
    bdmf_error_t rc = BDMF_ERR_OK;

    while ((tcont = bdmf_get_next(rdpa_tcont_drv(), tcont, NULL)))
    {
        rdpa_tcont_index_get(tcont, &tcont_id);
        rdpa_tcont_management_get(tcont, &management);
    
        rc = rdpa_gpon_tcont_alloc_id_get(gponObj, tcont, &alloc_id);
        if (rc == BDMF_ERR_OK)
        {
            allocIds->tcontIDs[numAllocIDs] = tcont_id;
            allocIds->allocIDs[numAllocIDs] = alloc_id;
            allocIds->management[numAllocIDs] = management;
            numAllocIDs++;
        }
    }
    allocIds->numAllocIDs = numAllocIDs ;

    return 0;
}

static int ploamIOCgetOmciPortInfo(BCM_Ploam_OmciPortInfo* omciPortInfop) {

    BCM_OmciPortInfo omciPortInfo;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"");

    bcm_ploamPortCtrlGetOmciPortInfo(&omciPortInfo);

    omciPortInfop->encrypted = omciPortInfo.encrypted;
    omciPortInfop->omciGemPortActivated = omciPortInfo.enabled;
    omciPortInfop->omciGemPortID = omciPortInfo.portId;

    return 0;
}


static int ploamIOCgetOnuId(BCM_Ploam_GetOnuIdInfo* getOnuIdInfop)
{
    bdmf_number onu_id;
    bdmf_error_t rc;

    rc = rdpa_gpon_onu_id_get(gponObj, &onu_id);
    if (rc < 0)
        return -ENOENT;

    getOnuIdInfop->onuId = (UINT16)onu_id;

    return 0;
}

static int ploamIOCsetGemBlockLength(BCM_Ploam_GemBlkLenInfo* gemBlkLenInfop)
{
    bdmf_error_t rc;

    rc = rdpa_gpon_gem_block_size_set(gponObj, gemBlkLenInfop->gemBlkLen);
    if (rc != BDMF_ERR_OK)
        return -1;

    return 0;
}

static int ploamIOCgetGemBlockLength(BCM_Ploam_GemBlkLenInfo* gemBlkLenInfop)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    BCM_ASSERT(gemBlkLenInfop);
    rc = rdpa_gpon_gem_block_size_get(gponObj, (bdmf_number*)&(gemBlkLenInfop->gemBlkLen));
    if ( rc != BDMF_ERR_OK ){
        return -1;
    }
    return 0;
}

static int ploamIOCsetTodInfo(BCM_Ploam_TimeOfDayInfo* todInfop)
{

#ifdef CONFIG_BCM_GPON_TODD
    uint32_t sframe_ls;
    uint32_t sframe_ms;
    gpon_todd_tstamp_t tstamp_n;

    /* Read Super Frame counter [SFC]*/
    gpon_tod_get_sfc(&sframe_ls, &sframe_ms);

    sframe_ls = todInfop->superframe;
    tstamp_n.sec_ms = todInfop->tStampN.secondsMSB;
    tstamp_n.sec_ls = todInfop->tStampN.secondsLSB;
    tstamp_n.nsec = todInfop->tStampN.nanoSeconds;

    gpon_todd_set_tod_info(sframe_ls, sframe_ms, &tstamp_n);
#endif

    return 0;
}

static int ploamIOCgetTodInfo(BCM_Ploam_TimeOfDayInfo* todInfop)
{
#ifdef CONFIG_BCM_GPON_TODD
    uint32_t sframe_ls;
    uint32_t sframe_ms;
    gpon_todd_tstamp_t tstamp_n;

    gpon_todd_get_tod_info(&sframe_ls, &sframe_ms, &tstamp_n);

    todInfop->superframe = sframe_ls;

    todInfop->tStampN.secondsMSB = tstamp_n.sec_ms;
    todInfop->tStampN.secondsLSB = tstamp_n.sec_ls;
    todInfop->tStampN.nanoSeconds = tstamp_n.nsec;
#endif
    return 0;
}


static int ploamIOCgetFecMode(BCM_Ploam_GetFecModeInfo* getFecModeInfop)
{
    bdmf_boolean   fec_state;


    getFecModeInfop->fecMode = 0;

    rdpa_gpon_ds_fec_state_get(gponObj, &fec_state);

    if (fec_state)
    {
        getFecModeInfop->fecMode |=  BCM_PLOAM_FEC_MODE_FLAG_DS_FEC_ON;
}

    return 0;
}

static int ploamIOCgetEncryptionKey(BCM_Ploam_GetEncryptionKeyInfo* getEncryptionKeyInfop)
{
    int rc;

    rc = rdpa_gpon_encryption_key_get(gponObj, &getEncryptionKeyInfop->key,
        BCM_PLOAM_ENCRYPTION_KEY_SIZE_BYTES*sizeof(UINT8));

    if (rc < 0)
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "failed to get encription key: rc=%d", rc);

    return rc;
}


static int ploamIOCsetMcastEncryptionKeys(BCM_Ploam_McastEncryptionKeysInfo* mcastEncryptionKeysInfop)
{
    int rc;
    rdpa_gpon_mcast_enc_key_param_t mcastKeys;
    int key_idx = mcastEncryptionKeysInfop->key_idx;

    if (key_idx != 1 && key_idx != 2)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "unsupported multicast encryption key index: key_idx=%d", key_idx);
        return -1;
    }

    rc = rdpa_gpon_mcast_enc_key_parameters_get(gponObj, &mcastKeys);
    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "failed to get encryption keys: rc=%d", rc);
        return rc;
    }

    mcastKeys.is_encrypted = mcastEncryptionKeysInfop->is_encrypted;
    memcpy(key_idx == 2 ? mcastKeys.key_2 : mcastKeys.key_1, mcastEncryptionKeysInfop->key, BCM_PLOAM_ENCRYPTION_KEY_SIZE_BYTES);
    rc = rdpa_gpon_mcast_enc_key_parameters_set(gponObj, &mcastKeys);
    if (rc < 0)
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "failed to set encryption keys: rc=%d", rc);

    return rc;
}

static int ploamIOCsetSerialPasswd(BCM_Ploam_SerialPasswdInfo* serialPasswdInfop) {

    /* keep SN and password */
    bcm_ploamSetNewSerialPasswd(serialPasswdInfop) ;

    /* Configure new serial number and password */
    bcm_ploamSetSerialPasswd(serialPasswdInfop) ;

    return 0;
}

static int ploamIOCgetSerialPasswd(BCM_Ploam_SerialPasswdInfo* serialPasswdInfop) {

    bcm_ploamGetSerialPasswd(serialPasswdInfop);

    return 0;
}


static int ploamIOCgenPrbs(BCM_Ploam_GenPrbsInfo* genPrbsInfop)
{
    int dummy;

    if (genPrbsInfop->mode >= BCM_GPON_SERDES_WRAPPER_PSEUDO_RANDOM ||
        genPrbsInfop->mode == BCM_GPON_SERDES_PRBS15)
    {
        BCM_LOG_ERROR ( BCM_LOG_ID_PLOAM,
                "Parameter check failed for genPrbsInfop->mode - %d not supported",
                genPrbsInfop->mode);
        return ( -EINVAL_PLOAM_ARG );
    }

    /* genPrbsInfop->mode same value is hardcoded in wan_drv.. */
    wan_prbs_gen(genPrbsInfop->enable, 1, genPrbsInfop->mode, SERDES_WAN_TYPE_NONE, &dummy);
    prbs_enabled = genPrbsInfop->enable;
    prbs_mode = genPrbsInfop->mode;

    return 0;
}

/* This will return prbs enabled state by ploamIOCgenPrbs, not other means */
static int ploamIOCgetPrbsState(BCM_Ploam_GenPrbsInfo* genPrbsInfop) {

    genPrbsInfop->enable = prbs_enabled;
    genPrbsInfop->mode = prbs_mode;
    return BDMF_ERR_OK;
}



static int ploamIOCgetDriverVersion(BCM_Gpon_DriverVersionInfo* driverVersionInfop) {
  BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"");

  driverVersionInfop->apiMajor = BCM_PLOAM_VERSION_API_MAJOR;
  driverVersionInfop->apiMinor = BCM_PLOAM_VERSION_API_MINOR;
  driverVersionInfop->driverMajor = BCM_PLOAM_VERSION_DRIVER_MAJOR;
  driverVersionInfop->driverMinor = BCM_PLOAM_VERSION_DRIVER_MINOR;
  driverVersionInfop->driverFix = BCM_PLOAM_VERSION_DRIVER_FIX;

  return 0;
}

static int ploamIOCsetTO1TO2(BCM_Ploam_TO1TO2Info* to1to2Infop) {
    rdpa_gpon_link_cfg_t link_configuration;
    bdmf_error_t rc;

    if ((to1to2Infop->to1 > BCM_PLOAM_MAX_TO1_MS) ||
        (to1to2Infop->to2 > BCM_PLOAM_MAX_TO2_MS))
        return -EINVAL_PLOAM_ARG;

    bdmf_lock();
    rc = rdpa_gpon_link_cfg_get(gponObj, &link_configuration);
    if (rc < 0)
        goto exit;

    link_configuration.to1_timeout = to1to2Infop->to1;
    link_configuration.to2_timeout = to1to2Infop->to2;

    rc = rdpa_gpon_link_cfg_set(gponObj, &link_configuration );

exit:
    bdmf_unlock();
    return rc;
}

static int ploamIOCgetTO1TO2(BCM_Ploam_TO1TO2Info* to1to2Infop) {
    rdpa_gpon_link_cfg_t link_configuration;
    bdmf_error_t rc;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"");
    rc = rdpa_gpon_link_cfg_get(gponObj, &link_configuration);
    if (rc < 0)
        return rc;

    to1to2Infop->to1 = link_configuration.to1_timeout;
    to1to2Infop->to2 = link_configuration.to2_timeout;
    return 0;
}

static int ploamIOCsetDWELL_TIMER(BCM_Ploam_DWELL_TIMERInfo* dwell_timerInfop) {
    rdpa_gpon_link_cfg_t link_configuration;
    bdmf_error_t rc;

    if (dwell_timerInfop->dwell_timer > BCM_PLOAM_MAX_DWELL_TIMER_MS)
        return -EINVAL_PLOAM_ARG;

    bdmf_lock();
    rc = rdpa_gpon_link_cfg_get(gponObj, &link_configuration);
    if (rc < 0)
        goto exit;

    link_configuration.dwell_timer_timeout = dwell_timerInfop->dwell_timer;

    rc = rdpa_gpon_link_cfg_set(gponObj, &link_configuration );

exit:
    bdmf_unlock();
    return rc;
}

static int ploamIOCgetDWELL_TIMER(BCM_Ploam_DWELL_TIMERInfo* dwell_timerInfop) {
    rdpa_gpon_link_cfg_t link_configuration;
    bdmf_error_t rc;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"");
    rc = rdpa_gpon_link_cfg_get(gponObj, &link_configuration);
    if (rc < 0)
        return rc;

    dwell_timerInfop->dwell_timer = link_configuration.dwell_timer_timeout;
    return 0;
}

static int ploamIOCgetRebootFlags(BCM_Ploam_RebootFlagsInfo *rebootFlagsInfop) {
    PON_REBOOT_PLOAM_FLAGS reboot_ploam_flags;

    pon_sm_cb.pon_get_reboot_ploam_flags(&reboot_ploam_flags);
    rebootFlagsInfop->reboot_depth = reboot_ploam_flags.reboot_depth;
    rebootFlagsInfop->reboot_image = reboot_ploam_flags.reboot_image;
    rebootFlagsInfop->onu_state    = reboot_ploam_flags.onu_state   ;
    rebootFlagsInfop->flags        = reboot_ploam_flags.flags       ;
    return 0;
}

static int _gpio_request(unsigned int gpio, const char *name)
{
    bcmFun_t *cb = bcmFun_get(BCM_FUN_ID_GPIO_REQUEST);
    BCM_ASSERT(cb);
    return cb((void *)(&(gpio_request_t){.gpio = gpio, .name = name}));
}
#define gpio_request _gpio_request


static int _gpio_direction_output(unsigned int gpio, int val)
{
    bcmFun_t *cb = bcmFun_get(BCM_FUN_ID_GPIO_DIR_OUT);
    BCM_ASSERT(cb);
    return cb((void *)(&(gpio_direction_output_t){.gpio = gpio, .val = val}));
}
#define gpio_direction_output _gpio_direction_output

extern void dg_set_gpio(int gpio);

static int ploamIOCsetDG_GPIO(BCM_Ploam_DG_GPIOInfo* Infop) {
    bdmf_error_t rc;

    if (Infop->gpio >= 0x40)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "gpio should be < 0x40");
        return -EINVAL_PLOAM_ARG;
    }

    if ((rc = gpio_request(Infop->gpio, "DG")) < 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "gpio_request failed: rc=%d", rc);
        return -EINVAL_PLOAM_ARG;
    }

    gpio_direction_output(Infop->gpio, 1);
    dg_set_gpio(Infop->gpio);
    pon_sm_cb.set_dg_gpio(Infop->gpio);
    return 0;
}


#ifdef SUPPORT_TO6
static int ploamIOCsetTO6(BCM_Ploam_TO6Info* to6Infop) {
    rdpa_gpon_link_cfg_t link_configuration;
    bdmf_error_t rc;

    if (to6Infop->to6 > BCM_PLOAM_MAX_TO6_MS)
        return -EINVAL_PLOAM_ARG;

    bdmf_lock();
    rc = rdpa_gpon_link_cfg_get(gponObj, &link_configuration);
    if (rc < 0)
        goto exit;

    link_configuration.to6_timeout = to6Infop->to6;

    rc = rdpa_gpon_link_cfg_set(gponObj, &link_configuration );

exit:
    bdmf_unlock();
    return rc;
}

static int ploamIOCgetTO6(BCM_Ploam_TO6Info* to6Infop) {
    rdpa_gpon_link_cfg_t link_configuration;
    bdmf_error_t rc;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"");
    rc = rdpa_gpon_link_cfg_get(gponObj, &link_configuration);
    if (rc < 0)
        return rc;

    to6Infop->to6 = link_configuration.to6_timeout;

    return 0;
}
#endif


static int ploamIOCgetSRIndication(BCM_Ploam_SRIndInfo *srIndication)
{
    int rc=0;
    rdpa_dba_interval_t dba_interval;
    rc = rdpa_gpon_dba_interval_get(gponObj, &dba_interval);
    if (!rc)
        srIndication->srIndication = dba_interval ? true : false;
    else
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "failed to get dba interval");
    return rc;
}

static int ploamIOCgetGemEncrUpd(BCM_PloamGemEncryptUpd *encrUpd)
{
    if (!is_xgpon())
    {
        bcm_ploamPortCtrlCreateEncryptGemStateUpd(encrUpd);
    }
    return 0;
}

static int ploamIOCsetOmciCtrlMsk(BCM_PLoam_OmciCtrlMsk* omciCtrlMskInfoP)
{
    int rc;

    rc = rdpa_gpon_set_msk(omciCtrlMskInfoP->isValid, omciCtrlMskInfoP->msk);
    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "failed to set Master Session Key: rc=%d", rc);
    }
    return rc;
}


static int ploamIOCgetKek(BCM_Ploam_Kek* kekInfo)
{
    int rc;

    rc = rdpa_gpon_get_kek(kekInfo->kek);
    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "failed to get Key Encryption Key: rc=%d", rc);
    }
    return rc;
}

/**
 * @brief 
 * @param pwmInfo 
 * @return int 
 */
static int ploamIOCsetPWMParams(BCM_Ploam_PowerManagementParams* pwmInfo)
{
    PON_PWM_PARAMS pwm_params;
    PON_PWM_ERR rc = -PON_PWM_ERR_PARAM_NOT_SET;

    if (pwmInfo != NULL)
    {
        pon_sm_cb.api_pwm_params_get(&pwm_params);
        if (!memcmp(&pwm_params, pwmInfo, sizeof(BCM_Ploam_PowerManagementParams)))
        {
            rc = PON_PWM_ERR_OK;
        }
        else
        {
            pwm_params.mode_cap         = pwmInfo->mode_cap;
            pwm_params.mode_conf        = pwmInfo->mode_conf;
            pwm_params.itransinit       = pwmInfo->itransinit;
            pwm_params.itxinit          = pwmInfo->itxinit;
            pwm_params.ilowpower        = pwmInfo->ilowpower;
            pwm_params.irxoff           = pwmInfo->irxoff;
            pwm_params.iaware           = pwmInfo->iaware;
            pwm_params.ihold            = pwmInfo->ihold;
            pwm_params.ilowpower_doze   = pwmInfo->ilowpower_doze;
            pwm_params.ilowpower_wsleep = pwmInfo->ilowpower_wsleep;

            rc = pon_sm_cb.api_pwm_params_set(&pwm_params);
        }
    }

    return rc;
}

static int ploamIOCgetPWMParams(BCM_Ploam_PowerManagementParams* pwmInfo)
{
    PON_PWM_PARAMS pwm_params;

    pon_sm_cb.api_pwm_params_get(&pwm_params);

    pwmInfo->mode_cap = pwm_params.mode_cap;
    pwmInfo->mode_conf =  pwm_params.mode_conf;
    pwmInfo->itransinit =  pwm_params.itransinit;
    pwmInfo->itxinit = pwm_params.itxinit;
    pwmInfo->ilowpower = pwm_params.ilowpower;
    pwmInfo->irxoff = pwm_params.irxoff;
    pwmInfo->iaware = pwm_params.iaware;
    pwmInfo->ihold = pwm_params.ihold;
    pwmInfo->ilowpower_doze = pwm_params.ilowpower_doze;
    pwmInfo->ilowpower_wsleep = pwm_params.ilowpower_wsleep;

    return 0;
}

/**
 * @brief 
 * @return int 
 */
static int ploamIOCinitPwmStats(void *)
{
    return pon_sm_cb.api_pwm_stats_init();
}

/**
 * @brief 
 * @param pwmStats 
 * @return int 
 */
static int ploamIOCgetPWMStats(BCM_Ploam_PowerManagementStats* pwmStats)
{
    PON_PWM_ERR rc = -PON_PWM_ERR_PARAM_NOT_SET;

    if (pwmStats)
        rc = pon_sm_cb.api_pwm_stats_get(pwmStats);

    return rc;
}

static int ploamIOCgetBwMonParams(BCM_Ploam_BwMonParams* BwMonInfo)
{
    PON_BW_MON_GL *data_p = NULL;

    pon_sm_cb.bw_mon_get_status (&data_p);

    BwMonInfo->is_enabled = data_p->is_enabled;    
    BwMonInfo->sampling_period = data_p->sampling_period;
    BwMonInfo->holdoff_time_in_ticks = data_p->holdoff_time_in_ticks;
    BwMonInfo->holdoff_time_in_usec = data_p->holdoff_time_in_usec;
    BwMonInfo->num_rec_to_print = data_p->num_rec_to_print;

    return 0;
}

static int bcm_ploamBwMonStartStop(BCM_Ploam_BwMonStartStop *pStartStopIndicator)
{
    int ret = 0;
    PON_ERROR_DTE rc = PON_NO_ERROR;

    if (pStartStopIndicator->bw_mon_start_req)  /* enable */
    {
        /*
         *  bw_mon will not use pon log if activated by ioctl
         */
        rc = pon_sm_cb.bw_mon_init (&pStartStopIndicator->period_in_usec, (LOGGER_ITEM_ID) 0, 
            (bdmf_boolean) !is_xgpon());
        if (rc)
        {
            goto exit;
        }
    }
    else /* disable */
    {
        rc = pon_sm_cb.bw_mon_destroy ();
        if (rc)
        {
            goto exit;
        }
    }

exit:

    if (rc == PON_ERROR_INVALID_STATE)
    {
        ret = -EINVAL_PLOAM_STATE; /* double enable/disable */
    }
    else if (rc)
    {
        ret = -EINVAL_PLOAM_RESOURCE_UNAVAIL;
    }

    return ret;
}

static int bcm_ploamBwMonTcontEnable(BCM_Ploam_BwMonSetTcont *pTcontState)
{
    int ret = 0;
    PON_ERROR_DTE rc = PON_NO_ERROR;

    rc = pon_sm_cb.bw_mon_set_tcont (pTcontState->tcont_idx, 
        (pTcontState->tcont_status)? BDMF_TRUE : BDMF_FALSE);

    if (rc != PON_NO_ERROR)
    {
        ret = -EINVAL_PLOAM_INTERNAL_ERR;
    }
    return ret;
}

static PON_BW_MON_STAT_REC *ubm_stat_rec = NULL;
static uint32_t ubm_read_rec_num = 0;
static int bcm_ploamBwMonStartStatRecords(BCM_Ploam_BW_Mon_Stat_Recs *pStatisticsRecords)
{
    int ret = 0;

    if (pStatisticsRecords->rec_num > BCM_Ploam_BW_Mon_MAX_STAT_REC)
    {
        ret = -EINVAL_PLOAM_BT_OUT_OF_RANGE;
        return ret;
    }

    /* here, the ubm_read_rec_num should be zero and the pointer ubm_stat_rec should be NULL, 
    ** otherwise, the mis-order invocation occurs. 
    */
    if (ubm_read_rec_num || ubm_stat_rec)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "mis-order invocation occurs! ubm_read_rec_num=%u, ubm_stat_rec=%p\n", 
            ubm_read_rec_num, ubm_stat_rec);
        KFREE_AND_NULL(ubm_stat_rec);
        ubm_read_rec_num = 0;
    }

    /* alloc a buff to hold the dump results table */
    ubm_stat_rec = kmalloc(sizeof(PON_BW_MON_STAT_REC) * pStatisticsRecords->rec_num, GFP_KERNEL);
    if (!ubm_stat_rec)
    {
        return -ENOMEM;
    }

    ret = pon_sm_cb.bw_mon_get_stats(pStatisticsRecords->tcont_idx, 
        pStatisticsRecords->timestamp, pStatisticsRecords->rec_num,
        &ubm_stat_rec[0], &ubm_read_rec_num);

    if (ret != PON_NO_ERROR)
    {
        /*
         * Convert driver's retcode for userspace
         */
        switch (ret)
        {
        case PON_ERROR_INVALID_OBJECT:
            ret = -EINVAL_PLOAM_NOENT;
            break;
        default:
            /* should not get here */
            ret = -EINVAL_PLOAM_INTERNAL_ERR;
        }
        goto error;
    }

    if (ubm_read_rec_num == 0)
    {
        ret = -EINVAL_PLOAM_NOENT;
        goto error;
    }

    return 0;

error:
    KFREE_AND_NULL(ubm_stat_rec);
    ubm_read_rec_num = 0;

    return ret;
}

static int bcm_ploamBwMonGetStatRecords(int idx, void *buff)
{
    BCM_Ploam_BW_Mon_Stat_Rec *stat_records = (BCM_Ploam_BW_Mon_Stat_Rec *)buff;

    if ((idx >= ubm_read_rec_num) || (idx >= BCM_Ploam_BW_Mon_MAX_STAT_REC))
    {
        return -EINVAL_PLOAM_NOENT;
    }

    stat_records->hours = ((unsigned int)ubm_stat_rec[idx].ts.tv_sec / 3600) % (24);
    stat_records->minutes = ((unsigned int)ubm_stat_rec[idx].ts.tv_sec / 60) % (60);
    stat_records->sec = (unsigned int)ubm_stat_rec[idx].ts.tv_sec % 60;
    stat_records->usec = ubm_stat_rec[idx].ts.tv_nsec / 1000;
    stat_records->timestamp = ubm_stat_rec[idx].timestamp;
    stat_records->num_of_allocs = ubm_stat_rec[idx].num_of_allocs;
    stat_records->avg_us_rate = ubm_stat_rec[idx].avg_us_rate;
    stat_records->avg_alloc_size = ubm_stat_rec[idx].avg_alloc_size;
    stat_records->above_thr_or_dropped_pkt = ubm_stat_rec[idx].above_thr_or_dropped_pkt;
    stat_records->queue_occ = ubm_stat_rec[idx].queue_occ;
    stat_records->queue_occ_delta = ubm_stat_rec[idx].queue_occ_delta;
    stat_records->queue_pass_pkt = ubm_stat_rec[idx].queue_pass_pkt;
    stat_records->queue_pass_byte = ubm_stat_rec[idx].queue_pass_byte;
    stat_records->queue_drop_pkt = ubm_stat_rec[idx].queue_drop_pkt;
    stat_records->queue_drop_byte = ubm_stat_rec[idx].queue_drop_byte;

    return 0;
}

static int bcm_ploamBwMonDoneStatRecords(void)
{
    /* here, the ubm_read_rec_num should be NOT zero and pointer ubm_stat_rec should be NOT NULL,
    ** otherwise, the mis-order invocation occurs.
    */
    BUG_ON(!ubm_read_rec_num || !ubm_stat_rec);

    KFREE_AND_NULL(ubm_stat_rec);
    ubm_read_rec_num = 0;

    return 0;
}

static void bcm_ploamQueuePacketDrop(PON_TCONT_ID_DTE tcont_id)
{
    bcm_ploamEventSet(ploamUsrStatep->eventObjp, BCM_PLOAM_EVENT_ALLOC_ID_PACKETS_DROP);

    ploamUsrStatep->allocIdEventsMap.alloc_id_packets_drop |= 
        (1 << tcont_id);
}

static void bcm_ploamQueueAboveThr(PON_TCONT_ID_DTE tcont_id)
{
    bcm_ploamEventSet(ploamUsrStatep->eventObjp, BCM_PLOAM_EVENT_ALLOC_ID_OCC_THR_CROSS);

    ploamUsrStatep->allocIdEventsMap.alloc_id_queue_occupancy |= 
        (1 << tcont_id);
}


static int bcm_ploamBwMonSetReporting(BCM_Ploam_BwMonSetReporting *pReportingConf)
{
    int ret = 0;

    if (pReportingConf->report == report_qdrop)
    {
        pon_sm_cb.bw_mon_set_qdrop_reporting(pReportingConf->holdoff_time_in_usec, pReportingConf->num_rec, 
            bcm_ploamQueuePacketDrop);
    } 
    else if (pReportingConf->report == report_q_occ)
    {
        pon_sm_cb.bw_mon_set_q_occ_reporting(pReportingConf->holdoff_time_in_usec, pReportingConf->num_rec, 
            bcm_ploamQueueAboveThr, pReportingConf->q_thr_in_bytes, 
            pReportingConf->q_thr_in_percents);
    }
    else 
        ret = -EINVAL_PLOAM_ARG;

    return ret;
}

static int bcm_ploamBwMonGetEvents(BCM_Ploam_AllocId_Events_Map *pBwMonEventsMap)
{
    int ret = 0;

    memcpy(pBwMonEventsMap,(void *) &(ploamUsrStatep->allocIdEventsMap), sizeof(BCM_Ploam_AllocId_Events_Map));
    memset((void *) &(ploamUsrStatep->allocIdEventsMap), 0, sizeof(BCM_Ploam_AllocId_Events_Map));

    return ret;
}

static int  bcm_ploamGetTcont2GemMap(BCM_Ploam_Tcont2GemMap *pMap)
{
    int ret = 0;

    if (pMap->tcont_idx > BCM_PLOAM_NUM_DATA_TCONTS)
    {
        return -EINVAL_PLOAM_ARG;
    }
   
    pMap->num_gems = bcm_getTcontGemList(pMap->tcont_idx, pMap->recs);

    return ret;    
}

static int bcm_ploamBwMonLinkStartStop(BCM_Ploam_BW_Mon_Link_StartStop *startStop)
{
    int ret = 0;

    if (startStop->is_start)
    {
        ret = pon_sm_cb.bw_mon_link_start_bw_recording(startStop->stop_mode, startStop->rcd_mode, startStop->alloc_id);
    }
    else
    {
        ret = pon_sm_cb.bw_mon_link_stop_bw_recording();
    }

    return ret;
}

static int bcm_ploamBwMonLinkGetStats(BCM_Ploam_BW_Mon_Link_Stats *linkStats)
{
    int ret = 0;
    PON_BW_MON_LINK_STATS stats;
    PON_MAC_MODE stack_mode;
    uint32_t num_tconts;

    pon_sm_cb.get_stack_mode(&stack_mode, &num_tconts);

    ret = pon_sm_cb.bw_mon_link_get_stats (stack_mode, &stats);
    if (ret != PON_NO_ERROR)
    {
        if (ret == PON_ERROR_INVALID_STATE)
        {
            ret = -EINVAL_PLOAM_RESOURCE_UNAVAIL;
        }
        else
        {
            ret = -EINVAL_PLOAM_INTERNAL_ERR;
        }
        goto exit;
    }

    linkStats->total_bw_pure = stats.total_bw_pure;
    linkStats->total_bw_mixed = stats.total_bw_mixed;
    linkStats->access_read_num = stats.access_read_num;
    linkStats->ds_frame_num = stats.ds_frame_num;

exit:
    return ret;
}

/**
 * @brief 
 * @param pwm_state 
 * @return int 
 */
static int bcm_ploamGetPwmState(BCM_Ploam_Pwm_States *pwm_state)
{
    return pon_sm_cb.api_pwm_state_get(pwm_state);
}

/**
 * @brief 
 * @param pwm_li 
 * @return int 
 */
static int bcm_ploamSetPWMMode(BCM_Ploam_Pwm_Local_Indicators *pwm_li)
{

    int rc = -1;

    switch (*pwm_li)
    {
    case PON_PWM_LOCAL_WAKE_INDICATOR:
        rc = pon_sm_cb.api_pwm_handle_lwi();
        break;
    case PON_PWM_LOCAL_SLEEP_INDICATOR:
        rc = pon_sm_cb.api_pwm_handle_lsi();
        break;
    case PON_PWM_LOCAL_DOSE_INDICATOR:
        rc = pon_sm_cb.api_pwm_handle_ldi();
        break;
    case PON_PWM_LOCAL_LOW_POWER_INDICATOR:
        rc = pon_sm_cb.api_pwm_handle_lpi();
        break;
    default:
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM,"Unsupported local indicator, %d", (unsigned)*pwm_li);
        break;
    }

    return rc;
}

static const PloamIOCentry ploamIOCfunTable[] = {
    {BCM_PLOAM_IOC_GET_ENCR_STATE_UPDATE, (PloamIOCfun*)ploamIOCgetGemEncrUpd, sizeof(BCM_PloamGemEncryptUpd), 1},
    {BCM_PLOAM_IOC_GET_EVENT_STATUS, (PloamIOCfun*)ploamIOCgetEventStatus, sizeof(BCM_Ploam_EventStatusInfo), 1},
    {BCM_PLOAM_IOC_MASK_EVENT, (PloamIOCfun*)ploamIOCmaskEvent, sizeof(BCM_Ploam_EventMaskInfo), 1},
    {BCM_PLOAM_IOC_GET_ALARM_STATUS, (PloamIOCfun*)ploamIOCgetAlarmStatus, sizeof(BCM_Ploam_AlarmStatusInfo), 1},
    {BCM_PLOAM_IOC_MASK_ALARM, (PloamIOCfun*)ploamIOCmaskAlarm, sizeof(BCM_Ploam_MaskAlarmInfo), 1},
    {BCM_PLOAM_IOC_SET_SF_SD_THRESHOLD, (PloamIOCfun*)ploamIOCsetSfSdThreshold, sizeof(BCM_Ploam_SFSDthresholdInfo), 1},
    {BCM_PLOAM_IOC_GET_SF_SD_THRESHOLD, (PloamIOCfun*)ploamIOCgetSfSdThreshold, sizeof(BCM_Ploam_SFSDthresholdInfo), 1},
    {BCM_PLOAM_IOC_START, (PloamIOCfun*)ploamIOCstart, sizeof(BCM_Ploam_StartInfo), 1},
    {BCM_PLOAM_IOC_STOP, (PloamIOCfun*)ploamIOCstop, sizeof(BCM_Ploam_StopInfo), 1},
    {BCM_PLOAM_IOC_GET_STATE, (PloamIOCfun*)ploamIOCgetState, sizeof(BCM_Ploam_StateInfo), 1},
    {BCM_PLOAM_IOC_GET_MESSAGE_COUNTERS, (PloamIOCfun*)ploamIOCgetMsgCounters, sizeof(BCM_Ploam_MessageCounters), 1},
    {BCM_PLOAM_IOC_GET_GEM_PORT_COUNTERS, (PloamIOCfun*)ploamIOCgetGemPortCounters, sizeof(BCM_Ploam_GemPortCounters), 1},
    {BCM_PLOAM_IOC_CFG_GEM_PORT, (PloamIOCfun*)ploamIOCcfgGemPort, sizeof(BCM_Ploam_CfgGemPortInfo), 1},
    {BCM_PLOAM_IOC_CFG_DS_GEM_PORT_ENCRYPTION, (PloamIOCfun*)ploamIOCsetGemPortEncryption, sizeof(BCM_Ploam_GemPortEncryption), 1},
    {BCM_PLOAM_IOC_GET_TCONT_CFG, (PloamIOCfun*)ploamIOCgetTcontCfg, sizeof(BCM_Ploam_TcontInfo), 1},

    {BCM_PLOAM_IOC_CFG_TCONT_ALLOCID, (PloamIOCfun*)ploamIOCcfgTcontAllocId, sizeof(BCM_Ploam_TcontAllocIdInfo), 1},
    {BCM_PLOAM_IOC_DECFG_TCONT_ALLOCID, (PloamIOCfun*)ploamIOCdecfgTcontAllocId, sizeof(BCM_Ploam_TcontAllocIdInfo), 1},
    {BCM_PLOAM_IOC_DELETE_TCONT, (PloamIOCfun*)ploamIOCdeleteTcont, sizeof(BCM_Ploam_TcontAllocIdInfo), 1},
    {BCM_PLOAM_IOC_DELETE_TCONT_CONF, (PloamIOCfun*)ploamIOCdeleteTcontConf, sizeof(BCM_Ploam_TcontAllocIdInfo), 1},

    {BCM_PLOAM_IOC_DECFG_GEM_PORT, (PloamIOCfun*)ploamIOCdecfgGemPort, sizeof(BCM_Ploam_DecfgGemPortInfo), 1},
    {BCM_PLOAM_IOC_ENABLE_GEM_PORT, (PloamIOCfun*)ploamIOCenableGemPort, sizeof(BCM_Ploam_EnableGemPortInfo), 1},
    {BCM_PLOAM_IOC_GET_GEM_PORT_CFG, (PloamIOCfun*)ploamIOCgetGemPortCfg, sizeof(BCM_Ploam_GemPortInfo), 1},
    {BCM_PLOAM_IOC_GET_ALLOC_IDS, (PloamIOCfun*)ploamIOCgetAllocIds, sizeof(BCM_Ploam_AllocIDs), 1},
    {BCM_PLOAM_IOC_GET_OMCI_PORT_INFO, (PloamIOCfun*)ploamIOCgetOmciPortInfo, sizeof(BCM_Ploam_OmciPortInfo), 1},
    {BCM_PLOAM_IOC_GET_ONU_ID, (PloamIOCfun*)ploamIOCgetOnuId, sizeof(BCM_Ploam_GetOnuIdInfo), 1},
    {BCM_PLOAM_IOC_GET_FEC_MODE, (PloamIOCfun*)ploamIOCgetFecMode, sizeof(BCM_Ploam_GetFecModeInfo), 1},
    {BCM_PLOAM_IOC_GET_ENCRYPTION_KEY, (PloamIOCfun*)ploamIOCgetEncryptionKey, sizeof(BCM_Ploam_GetEncryptionKeyInfo), 1},

    {BCM_PLOAM_IOC_SET_SERIAL_PASSWD, (PloamIOCfun*)ploamIOCsetSerialPasswd, sizeof(BCM_Ploam_SerialPasswdInfo), 1},
    {BCM_PLOAM_IOC_GET_SERIAL_PASSWD, (PloamIOCfun*)ploamIOCgetSerialPasswd, sizeof(BCM_Ploam_SerialPasswdInfo), 1},
    {BCM_PLOAM_IOC_GEN_PRBS, (PloamIOCfun*)ploamIOCgenPrbs, sizeof(BCM_Ploam_GenPrbsInfo), 1},
    {BCM_PLOAM_IOC_GET_PRBS_STATE, (PloamIOCfun*)ploamIOCgetPrbsState, sizeof(BCM_Ploam_GenPrbsInfo), 1},
    {BCM_PLOAM_IOC_GET_DRIVER_VERSION, (PloamIOCfun*)ploamIOCgetDriverVersion, sizeof(BCM_Gpon_DriverVersionInfo), 1},
    {BCM_PLOAM_IOC_SET_DG_GPIO, (PloamIOCfun*)ploamIOCsetDG_GPIO, sizeof(BCM_Ploam_DG_GPIOInfo), 1},
    {BCM_PLOAM_IOC_SET_TO1_TO2, (PloamIOCfun*)ploamIOCsetTO1TO2, sizeof(BCM_Ploam_TO1TO2Info), 1},
    {BCM_PLOAM_IOC_GET_TO1_TO2, (PloamIOCfun*)ploamIOCgetTO1TO2, sizeof(BCM_Ploam_TO1TO2Info), 1},
    {BCM_PLOAM_IOC_SET_DWELL_TIMER, (PloamIOCfun*)ploamIOCsetDWELL_TIMER, sizeof(BCM_Ploam_DWELL_TIMERInfo), 1},
    {BCM_PLOAM_IOC_GET_DWELL_TIMER, (PloamIOCfun*)ploamIOCgetDWELL_TIMER, sizeof(BCM_Ploam_DWELL_TIMERInfo), 1},
    {BCM_PLOAM_IOC_GET_REBOOT_FLAGS, (PloamIOCfun*)ploamIOCgetRebootFlags, sizeof(BCM_Ploam_RebootFlagsInfo), 1},
#ifdef SUPPORT_TO6
    {BCM_PLOAM_IOC_SET_TO6, (PloamIOCfun*)ploamIOCsetTO6, sizeof(BCM_Ploam_TO6Info), 1},
    {BCM_PLOAM_IOC_GET_TO6, (PloamIOCfun*)ploamIOCgetTO6, sizeof(BCM_Ploam_TO6Info), 1},
#endif

    {BCM_PLOAM_IOC_SET_GEM_BLOCK_LENGTH, (PloamIOCfun*)ploamIOCsetGemBlockLength, sizeof(BCM_Ploam_GemBlkLenInfo), 1},
    {BCM_PLOAM_IOC_GET_GEM_BLOCK_LENGTH, (PloamIOCfun*)ploamIOCgetGemBlockLength, sizeof(BCM_Ploam_GemBlkLenInfo), 1},
    {BCM_PLOAM_IOC_SET_TIME_OF_DAY, (PloamIOCfun*)ploamIOCsetTodInfo, sizeof(BCM_Ploam_TimeOfDayInfo), 1},
    {BCM_PLOAM_IOC_GET_TIME_OF_DAY, (PloamIOCfun*)ploamIOCgetTodInfo, sizeof(BCM_Ploam_TimeOfDayInfo), 1},
    {BCM_PLOAM_IOC_GET_SR_IND, (PloamIOCfun*)ploamIOCgetSRIndication, sizeof(BCM_Ploam_SRIndInfo),1},
    {BCM_PLOAM_IOC_SET_MCAST_ENCRYPTION_KEY, (PloamIOCfun*)ploamIOCsetMcastEncryptionKeys, sizeof(BCM_Ploam_McastEncryptionKeysInfo), 1},
    {BCM_PLOAM_IOC_SET_MSK, (PloamIOCfun*)ploamIOCsetOmciCtrlMsk, sizeof(BCM_PLoam_OmciCtrlMsk), 1},
    {BCM_PLOAM_IOC_GET_KEK, (PloamIOCfun*)ploamIOCgetKek, sizeof(BCM_Ploam_Kek), 1},
    {BCM_PLOAM_IOC_GET_PWM_PARAMS, (PloamIOCfun*)ploamIOCgetPWMParams, sizeof(BCM_Ploam_PowerManagementParams), 1},
    {BCM_PLOAM_IOC_SET_PWM_PARAMS, (PloamIOCfun*)ploamIOCsetPWMParams, sizeof(BCM_Ploam_PowerManagementParams), 1},
    {BCM_PLOAM_IOC_INIT_PWM_STATS, (PloamIOCfun*)ploamIOCinitPwmStats, 0, 0},
    {BCM_PLOAM_IOC_GET_PWM_STATS, (PloamIOCfun*)ploamIOCgetPWMStats, sizeof(BCM_Ploam_PowerManagementStats), 1},
    {BCM_PLOAM_IOC_GET_STATS, (PloamIOCfun*)ploamIOCgetStats, sizeof(BCM_Ploam_StatCounters), 1},
    {BCM_PLOAM_IOC_GET_EQD, (PloamIOCfun*)ploamIOCgetEqD, sizeof(BCM_Ploam_EqD), 1},
    {BCM_PLOAM_IOC_GET_STACK_MODE, (PloamIOCfun*)ploamIOCgetStackMode, sizeof(BCM_Ploam_StackMode), 1},
    {BCM_PLOAM_IOC_GET_GEM_PORTS_LIST, (PloamIOCfun*)ploamIOClistGemPorts, sizeof(BCM_Ploam_GemPortsList), 1},
    {BCM_PLOAM_IOC_SET_STATS_SIM_RATE, (PloamIOCfun*)bcm_ploamSetStatsSimRate, sizeof(BCM_Ploam_ErrStatsSimInfo), 1},
    {BCM_PLOAM_IOC_GET_STATS_SIM_RATE, (PloamIOCfun*)bcm_ploamGetStatsSimRate, sizeof(BCM_Ploam_ErrStatsSimInfo), 1},
    {BCM_PLOAM_IOC_BW_MON_START_STOP, (PloamIOCfun*)bcm_ploamBwMonStartStop, sizeof(BCM_Ploam_BwMonStartStop), 1},
    {BCM_PLOAM_IOC_BW_MON_SET_TCONT, (PloamIOCfun*)bcm_ploamBwMonTcontEnable, sizeof(BCM_Ploam_BwMonSetTcont), 1},
    {BCM_PLOAM_IOC_BW_MON_GET_STAT_RECS, (PloamIOCfun*)bcm_ploamBwMonStartStatRecords, sizeof(BCM_Ploam_BW_Mon_Stat_Recs), 1, \
    .dump_ops = {.dumpit = bcm_ploamBwMonGetStatRecords, .itemsize = sizeof(BCM_Ploam_BW_Mon_Stat_Rec), .done = bcm_ploamBwMonDoneStatRecords}},
    {BCM_PLOAM_IOC_BW_MON_GET_EVENTS, (PloamIOCfun*)bcm_ploamBwMonGetEvents, sizeof(BCM_Ploam_AllocId_Events_Map), 1},
    {BCM_PLOAM_IOC_BW_MON_SET_REPORTING, (PloamIOCfun*)bcm_ploamBwMonSetReporting, sizeof(BCM_Ploam_BwMonSetReporting), 1},
    {BCM_PLOAM_IOC_BW_MON_LINK_START_STOP, (PloamIOCfun*)bcm_ploamBwMonLinkStartStop, sizeof(BCM_Ploam_BW_Mon_Link_StartStop), 1},
    {BCM_PLOAM_IOC_BW_MON_LINK_GET_STATS, (PloamIOCfun*)bcm_ploamBwMonLinkGetStats, sizeof(BCM_Ploam_BW_Mon_Link_Stats), 1},
    {BCM_PLOAM_IOC_BW_MON_GET_PARAMS, (PloamIOCfun*)ploamIOCgetBwMonParams, sizeof(BCM_Ploam_BwMonParams), 1},
    {BCM_PLOAM_IOC_GET_TCONT_2_GEM_MAP, (PloamIOCfun*)bcm_ploamGetTcont2GemMap, sizeof(BCM_Ploam_Tcont2GemMap), 1},
    {BCM_PLOAM_IOC_GET_PWM_STATE, (PloamIOCfun*)bcm_ploamGetPwmState, sizeof(BCM_Ploam_Pwm_States), 1},
    {BCM_PLOAM_IOC_SET_PWM_LOCAL_INDICATOR, (PloamIOCfun*)bcm_ploamSetPWMMode, sizeof(BCM_Ploam_Pwm_Local_Indicators), 1},
};

static long ploam_ioctl(struct file *fp, unsigned int cmd, unsigned long arg) {
    int i;
    int ret=-EINVAL;
    int iocFunFound=0;
    static uint32 buf[512];

    BCM_ASSERT(ploamUsrStatep->initialized);

    /* ploamSem is protecting against concurrent ioctl calls to the GPON driver */
    if (down_interruptible(&ploamUsrStatep->ploamSem))
        return -ERESTARTSYS;


    for (i=0; i<sizeof(ploamIOCfunTable)/sizeof(ploamIOCfunTable[0]); i++)
    {
        if (cmd == ploamIOCfunTable[i].cmdId)
        {

            BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"ploamIOCfunTable[i = %d ].cmdId = %d \n",
            i,  ploamIOCfunTable[i].cmdId );


            iocFunFound=true;
            if (!ploamIOCfunTable[i].checkArg) {
                ret = 0;
                arg = 0;
            } else if (!arg) {
                BCM_LOG_ERROR(BCM_LOG_ID_PLOAM,"invalid argument (1), 0x%x", (unsigned)arg);
                ret = -EINVAL;
                break;
            }

            if (arg) {
                if (ploamIOCfunTable[i].argSize < sizeof(buf))
                {    
                    ret = copy_from_user(buf, (const void*)arg, ploamIOCfunTable[i].argSize);
                    if (ret) {
                        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM,"invalid argument (2), 0x%x", (unsigned)arg);
                        ret = -EINVAL;
                        break;
                    }
                }
                else
                {
                    ret = -EINVAL;
                    BCM_LOG_ERROR(BCM_LOG_ID_PLOAM,"Argument (2), 0x%x size exceeds internal buffer", (unsigned)arg);
                    break;
                }
            }

            if (ret == 0)
            {
                ret = ploamIOCfunTable[i].fun((void*)buf);

                if (arg) 
                {
                    if(copy_to_user((void*)arg, buf, ploamIOCfunTable[i].argSize))
                    ret=-EFAULT;
                }
                break;
            }
        }
    }

    if (!iocFunFound) {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM,"invalid command, %d", cmd);
    }

    up(&ploamUsrStatep->ploamSem);

    return ret;
}

static unsigned int ploam_poll(struct file *filp, poll_table *wait) {

    unsigned int mask = 0;

    poll_wait(filp, &ploamUsrStatep->eventReadWaitQueue,  wait);

    if (bcm_ploamEventAvl(ploamUsrStatep->eventObjp)) {
        mask |= (POLLIN | POLLRDNORM);  /* readable */
    }

    BCM_LOG_INFO(BCM_LOG_ID_PLOAM, "mask=0x%x\n", mask);

    return mask;
}

static int ploam_open(struct inode *ip, struct file *fp) {
    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"");
    return 0;
}

static int ploam_close(struct inode *ip, struct file *fp) {
    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"");
    return 0;
}

static int user_ploam_open(struct inode *ip, struct file *fp) {
    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"");

    return 0;
}

static int user_ploam_close(struct inode *ip, struct file *fp) {
    BCM_LOG_INFO(BCM_LOG_ID_PLOAM,"");
    return 0;
}

static struct file_operations ploam_fops = {
    .owner = THIS_MODULE,
#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 18, 0)
    .llseek = no_llseek,
#endif /* #if LINUX_VERSION_CODE < KERNEL_VERSION(6, 18, 0) */
    .unlocked_ioctl = ploam_ioctl,
#if defined(CONFIG_COMPAT)
    .compat_ioctl = ploam_ioctl,
#endif
    .poll = ploam_poll,
    .open = ploam_open,
    .release = ploam_close,
};

static struct file_operations user_ploam_fops = {
    .owner =  THIS_MODULE,
#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 18, 0)
    .llseek = no_llseek,
#endif /* #if LINUX_VERSION_CODE < KERNEL_VERSION(6, 18, 0) */
    .open = user_ploam_open,
    .release =  user_ploam_close,
};

int __devinit bcm_ploamUsrCreate(void) {

    int result;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"");
    BCM_ASSERT(ploamUsrStatep->created==0);

    /* Register the driver and link it to our fops */
    result = register_chrdev(userPloamMajor, BCM_PLOAM_USR_DEVICE_NAME, &user_ploam_fops);

    if (result < 0) {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM,"unable to register %s device (major=%d)",
            BCM_PLOAM_USR_DEVICE_NAME, userPloamMajor);
    }

    if (userPloamMajor==0)
        userPloamMajor = result;

    result = register_chrdev(ploamMajor, BCM_PLOAM_DEVICE_NAME, &ploam_fops);

    if (result < 0) {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM,"unable to register %s device (major=%d)",
            BCM_PLOAM_DEVICE_NAME, ploamMajor);

        unregister_chrdev(userPloamMajor, BCM_PLOAM_USR_DEVICE_NAME);
        userPloamMajor=USER_PLOAM_DEVICE_MAJOR;
    }

    if (ploamMajor==0)
        ploamMajor = result;

    /* Init semaphores */
    init_MUTEX(&ploamUsrStatep->ploamSem);
    init_MUTEX(&ploamUsrStatep->usrPloamSem);

    /* for gpond/omci implementation: init read from fifo events */
    init_waitqueue_head(&(ploamUsrStatep->eventReadWaitQueue));
    init_waitqueue_head(&(ploamUsrStatep->ploamReadWaitQueue));

    ploamUsrStatep->created = 1;

    return ( result );
}

static void ploamEventCallback(void *arg) {
    BCM_LOG_INFO(BCM_LOG_ID_PLOAM,"");
    wake_up_interruptible(&ploamUsrStatep->eventReadWaitQueue);
}


void bcm_ploamUsrInit(BCM_PloamEventState* eventObjp) {

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"");

    BCM_ASSERT(ploamUsrStatep->created);
    BCM_ASSERT(eventObjp);

    ploamUsrStatep->eventObjp = eventObjp;

    bcm_ploamEventRegister(ploamUsrStatep->eventObjp, ploamEventCallback, 0 /*ctxt*/);

    ploamUsrStatep->initialized = 1;
}


void bcm_ploamUsrDelete(void) {

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM, "");

    if (ploamUsrStatep->created) {
        unregister_chrdev(userPloamMajor, BCM_PLOAM_USR_DEVICE_NAME);
        userPloamMajor=USER_PLOAM_DEVICE_MAJOR;

        unregister_chrdev(ploamMajor, BCM_PLOAM_DEVICE_NAME);
        ploamMajor=PLOAM_DEVICE_MAJOR;

        ploamUsrStatep->created=0;
    }
}

static int get_gem_object_by_port_or_flow(UINT16 *gemPortIndex, UINT16 gemPortID, bdmf_object_handle *gem)
{
    int rc;

    /* Find GEM by Port */
    if (*gemPortIndex == BCM_PLOAM_GEM_PORT_IDX_UNASSIGNED)
    {
        rc = get_gem_flow_id_by_gem_port((bdmf_number)gemPortID, gemPortIndex);
        if (rc < 0)
        {
            BCM_LOG_ERROR (BCM_LOG_ID_PLOAM_PORT, "Failed to get GEM flow ID by GEM port %d: error %d\n", gemPortID, rc);
            return -ENOENT;
        }
    }

    rc = rdpa_gem_get((bdmf_number)(*gemPortIndex), gem);
    if (rc < 0)
    {
        BCM_LOG_ERROR (BCM_LOG_ID_PLOAM_PORT, "Failed to get GEM object: error %d\n", rc);
        return -ENOENT;
    }

    return 0;
}

int ploam_do_genlCmd(gponctl_io_msg_t *iomsg, const ploam_dump_ops_t **dump_ops)
{
    int i;
    int ret = 0;
    int iocFunFound = 0;

    /* Return error if ploam is not initialized yet.
     * This can happen if a genl message arrives before bcm_ploamInit() completes,
     * though with the current init order (ploamInit before genlInit) this should
     * not occur in normal operation.
     */
    if (!ploamUsrStatep || !ploamUsrStatep->initialized)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "PLOAM not initialized, rejecting genl command\n");
        return -EINVAL_PLOAM_RESOURCE_UNAVAIL;
    }

    /* now, the genl_family.parallel_ops is not set, so no concurrent calls from genl interface.
    ** ploamSem is just to protect against concurrent calls from ioctl interface.
    ** ploamSem can be removed if ioctl interface is removed one day.
    */
    if (down_interruptible(&ploamUsrStatep->ploamSem))
        return -ERESTARTSYS;

    for (i = 0; i < ARRAY_SIZE(ploamIOCfunTable); i++)
    {
        if (iomsg->cmd == ploamIOCfunTable[i].cmdId)
        {
            BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM,"ploamIOCfunTable[i = %d ].cmdId = %d \n",
            i,  ploamIOCfunTable[i].cmdId );

            iocFunFound=true;
            if (!ploamIOCfunTable[i].checkArg) {
                ret = 0;
            } else if (iomsg->size != ploamIOCfunTable[i].argSize) {
                BCM_LOG_ERROR(BCM_LOG_ID_PLOAM,"invalid argument size(%d) for cmd(%d)", iomsg->size, iomsg->cmd);
                ret = -EINVAL;
                break;
            }

            if (ret == 0)
            {
                ret = ploamIOCfunTable[i].fun(iomsg->params);
                if (iomsg->isDump && dump_ops)
                {
                    *dump_ops = &ploamIOCfunTable[i].dump_ops;
                }
            }
            break;
        }
    }

    if (!iocFunFound) {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM,"invalid command, %d", iomsg->cmd);
        ret = -EINVAL;
    }

    up(&ploamUsrStatep->ploamSem);

    return ret;
}
