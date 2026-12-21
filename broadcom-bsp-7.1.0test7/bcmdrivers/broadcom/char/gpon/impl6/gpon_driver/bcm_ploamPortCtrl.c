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
*/
#define UNASSIGNED_GEMPORT_ID    0xffff
#define MAX_ENG_RING_OMCI_CODE   0x3

#include "bcm_ploamPortCtrl.h"
#include "bcm_gponBasicDefs.h"
#include "bcm_omciUsr.h"
#include "bcm_ploamAlarm.h"
#include "bcm_ploam.h"
#include <linux/bcm_log.h>
#include <board.h>
#include <rdpa_ag_gpon.h>
#include "bcm_ploamUsr.h"
#include "ngpon_ploam.h"
#include "rdpa_gpon_misc.h"

extern bdmf_object_handle gponObj;
extern void enet_pon_drv_link_change(int link);

/*
 * Constants and types.
 */
typedef struct BCM_OmciPortPrivate
{
    BCM_OmciPortInfo omciPortInfo;
    bool created;
} BCM_OmciPortPrivate;

typedef struct {
    struct list_head list;
    BCM_Ploam_Tcont2GemMapRecord rec;
} BCM_gemPortEntry;

typedef struct BCM_PloamPortCtrlState
{
    /* G.984.3(G-PON) only. Not indexed, search by gemPortID. */
    BCM_GemPortEncryptionInfo encryptionInfo[BCM_PLOAM_PORTCTRL_NUM_GEMPORTS];
    BCM_OmciPortPrivate omciPort;
    uint16_t assignedOnuId;
    BCM_PloamEventState *ploamEventObjp;
    struct list_head gemPorts[BCM_PLOAM_NUM_DATA_TCONTS+1];
    bool initialized;
} BCM_PloamPortCtrlState;

typedef struct
{
    rdpa_pon_link_operational_state state;
    BOARD_LED_STATE ledState;
} OnuLedState;

/*
 * Private variables.
 */
static BCM_PloamPortCtrlState ploamPortCtrlState;
static BCM_PloamPortCtrlState *statep = &ploamPortCtrlState;
static BOARD_LED_STATE curLedState = kLedStateOff;

const OnuLedState ponStateToLedState[] =
{
    {rdpa_pon_init_o1,           kLedStateOff},
    {rdpa_pon_standby_o2,        kLedStateOff},
    {rdpa_pon_serial_num_o3,     kLedStateSlowBlinkContinues},
    {rdpa_pon_ranging_o4,        kLedStateSlowBlinkContinues},
    {rdpa_pon_operational_o5,    kLedStateOn},
    {rdpa_pon_popup_o6,          kLedStateFastBlinkContinues},
    {rdpa_pon_emergency_stop_o7, kLedStateOff},
    {rdpa_pon_ds_tuning_o8,      kLedStateSlowBlinkContinues},
    {rdpa_pon_us_tuning_o9,      kLedStateSlowBlinkContinues},
    {rdpa_pon_serial_num_o2_3,   kLedStateSlowBlinkContinues},
};

/*
 * Private function prototypes.
 */
static void bcm_ploamlinkStateTransition(rdpa_pon_link_operational_state old_state,
                                         rdpa_pon_link_operational_state new_state);
static void setGponLedState(BOARD_LED_STATE newLedState);
/* G.984.3(G-PON) only functions. */
static void initGponGemEncryptionInfo(void);
static BCM_GemPortEncryptionInfo* findGponGemPortEncryptionInfo(uint16_t gemPortId);
static bool getGponGemPortEncryptionInfo(const uint16_t gemPortId);
static bool setGponGemPortEncryptionInfo(const uint16_t gemPortId, const bool encrypted);
static int bcm_cfgXGemPort_encryption(UINT16 gemPortIdx, UINT16 gemPortID, UINT8 encRing);


void bcm_ploamPortCtrlInit(bool keepConfig, BCM_PloamEventState *ploamEventObjp)
{
    BCM_ASSERT(statep);

    /* Initialize the entire object. */
    statep->omciPort.created = 0;
    statep->omciPort.omciPortInfo.enabled = 0;
    statep->omciPort.omciPortInfo.encrypted = 0;
    statep->omciPort.omciPortInfo.portId = BCM_PLOAM_GEM_PORT_ID_UNASSIGNED;
    statep->assignedOnuId = BCM_PLOAM_ONU_ID_UNASSIGNED;
    statep->initialized = 1;

    initGponGemEncryptionInfo();

    statep->ploamEventObjp = ploamEventObjp;
    BCM_LOG_INFO(BCM_LOG_ID_PLOAM_PORT,
      "ploamPortCtrl Initialized. keepConfig %d", keepConfig);
}

static void update_enet_link(int new_state)
{
    /* o5/o6/o8/o9 are considered link up, don't want to remove connections/discard
       packets while in these states */
    int link_up = new_state == rdpa_pon_operational_o5 ||
        new_state == rdpa_pon_popup_o6 ||
        new_state == rdpa_pon_ds_tuning_o8 ||
        new_state == rdpa_pon_us_tuning_o9;

    enet_pon_drv_link_change(link_up);
}

void bcm_ploamIndicationCallback(rdpa_pon_indication xi_indication_type,
                                 rdpa_callback_indication indParam)
{
    if (!statep->initialized)
    {
        return;
    }

    /*switch begin*/
    switch (xi_indication_type)
    {
        /* Applicable to all PON variations. */
        case rdpa_indication_cfg_port_id_msg:
        {
        int ret;
        BCM_OmciPortInfo omciPortInfo;
        uint32_t portId = indParam.configure_port_id_parameters.port_id;
        uint8_t status = indParam.configure_port_id_parameters.status;

        switch (status)
        {
            case rdpa_indication_on:
                bcm_omciLastOmciPacketEncryptedSet(-1);
                ret = bcm_ploamPortCtrlGetOmciPortInfo(&omciPortInfo);
                if (ret == 0)
                {
                    /* OMCI port already exists. */

                    /* Tear down and recreate if the portId has changed. */
                    if (omciPortInfo.portId != portId)
                    {
                        ret = bcm_ploamPortCtrlRemoveOmciPort();
                        BCM_ASSERT(ret == 0);
                        ret = bcm_ploamPortCtrlCreateOmciPort(portId);
                        BCM_ASSERT(ret == 0);
                    }
                    else
                    {
                        /*
                         * Set encryption status on OMCI GEM:
                         * GPON: from getGponGemPortEncryptionInfo(), to be
                         * consistent with bcm_ploamPortCtrlCreateOmciPort().
                         * XGPON: ON so the ONU can decrypt when needed.
                         */
                        const bool def_enc_mode = is_xgpon() ? TRUE :
                          getGponGemPortEncryptionInfo(portId);

                        /* Set the OMCI channel GEM encryption mode. */
                        ret = bcm_ploamPortCtrlEncryptGemPortByIdx(RDPA_OMCI_FLOW_ID,
                          def_enc_mode);
                        BCM_ASSERT(ret == 0);
                        /* Update DB. */
                        statep->omciPort.omciPortInfo.encrypted = def_enc_mode;
                    }
                }
                else
                {
                    /* OMCI port does not exist yet -> create it. */
                    ret = bcm_ploamPortCtrlCreateOmciPort(portId);
                    if (ret != 0)
                    {
                        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_FSM,
                            "CreateOmciPort failed: rc=%d. OLT must retry Configure OMCI Port ID.", ret);
                        /* Do not assert — BDMF_ERR_ALREADY indicates a deferred GEM destroy
                         * is still in progress. The port will be created on the next OLT retry. */
                        return;
                    }
                }
                break;

            case rdpa_indication_off:
                ret = bcm_ploamPortCtrlGetOmciPortInfo(&omciPortInfo);
                if (ret != 0)
                {
                    /* Silently return if OMCI port does no exist. */
                    BCM_LOG_NOTICE(BCM_LOG_ID_PLOAM_FSM,
                        "ConfigPortID deactivate failed. No OMCI port configured.ret = %d", ret);
                    return;
                }
                if (omciPortInfo.portId != portId)
                {
                    BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_FSM,
                        "ConfigPortID deactivate failed. OMCI portID=%d, given portID=%d",
                        omciPortInfo.portId, portId);
                    return;
                }
                ret = bcm_ploamPortCtrlRemoveOmciPort();
                BCM_ASSERT(ret == 0);

                break;

            default:
                BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_FSM,"ConfigPortID. Unknow action: 0x%x", status);
                return;

            }//switch status
        }//case rdpa_indication_cfg_port_id_msg
        break;

        case rdpa_indication_assign_onu_id_msg:
        {
            if (statep->assignedOnuId != BCM_PLOAM_ONU_ID_UNASSIGNED &&
                statep->assignedOnuId != indParam.onu_id)
            {
                bcm_ploamPortCtrlRemoveOmciPort();
            }
            statep->assignedOnuId = indParam.onu_id;
            BCM_LOG_INFO(BCM_LOG_ID_PLOAM_FSM, "Assigned onuID: %d",
              statep->assignedOnuId);
        }//case rdpa_indication_assign_onu_id_msg
        break;

        case rdpa_indication_reboot_msg:
        {
            BCM_LOG_INFO(BCM_LOG_ID_PLOAM_PORT, "rdpa_indication_reboot_msg invoked, flags=0x%08x", *(uint32_t *)&indParam.reboot_ploam_flags);
            bcm_ploamEventSet(statep->ploamEventObjp, BCM_PLOAM_EVENT_REBOOT);
            break;
        }

        case rdpa_indication_save_o_state:
        {
            BCM_LOG_INFO(BCM_LOG_ID_PLOAM_PORT, "rdpa_indication_save_o_state invoked, val=0x%08x\n", indParam.o_state_val);
            kerSysFsFileSet(ACT_DBG_O, (char *)&indParam.o_state_val, 1);
            break;
        }

        case rdpa_indication_save_act_dbg_ploam:
        {
            BCM_LOG_INFO(BCM_LOG_ID_PLOAM_PORT, "rdpa_indication_save_act_dbg_ploam invoked, val=0x%08x\n", indParam.act_dbg_ploam_val);
            kerSysFsFileSet(ACT_DBG_PLOAM, (char *)&indParam.act_dbg_ploam_val, 1);
            break;
        }

        case rdpa_indication_encrypted_port_id_msg:
        {
            /* Applicable to G.984.3(G-PON) only. */
            if (!is_xgpon())
            {
                int ret;
                uint16_t gemPortId = indParam.encrypted_port_id_parameters.port_id;
                bool encrypt = indParam.encrypted_port_id_parameters.encryption;

                /* Update DB */
                if (gemPortId == statep->omciPort.omciPortInfo.portId)
                {
                    statep->omciPort.omciPortInfo.encrypted = encrypt;
                }
                if (setGponGemPortEncryptionInfo(gemPortId, encrypt) == FALSE)
                {
                    /* Encryption mode not changed. */
                    return;
                }

                ret = bcm_ploamPortCtrlEncryptGemPortById(gemPortId, encrypt);
                if (ret < 0 && ret != -ENOENT)
                {
                    BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_PORT,
                      "Failed to modify GEM port encryption mode: portID=%d, mode=%d, ret=%d",
                      gemPortId, encrypt, ret);
                }
                bcm_ploamEventSet(statep->ploamEventObjp, BCM_PLOAM_EVENT_ENCR_STATE_CHANGED);
                return;
            }
        } //case rdpa_indication_encrypted_port_id_msg
        break;

        /*LOF (and LODS) Alarm*/
        case rdpa_indication_lof:
            bcm_ploamAlarmSet(BCM_PLOAM_ALARM_ID_LOF, indParam.sd_status==rdpa_indication_on);
            break;

        /*LCDG Alarm*/
        case rdpa_indication_lcdg:
            bcm_ploamAlarmSet(BCM_PLOAM_ALARM_ID_LCDG, indParam.sd_status==rdpa_indication_on);
            break;

        /*SD Alarm*/
        case rdpa_indication_sd:
            bcm_ploamAlarmSet(BCM_PLOAM_ALARM_ID_SD, indParam.sd_status==rdpa_indication_on);
            break;

        /*SF Alarm*/
        case rdpa_indication_sf:
            bcm_ploamAlarmSet(BCM_PLOAM_ALARM_ID_SF, indParam.sf_status==rdpa_indication_on);
            break;

        /*DACT Alarm*/
        case rdpa_indication_dact:
            if (indParam.sd_status == rdpa_indication_on)
            {
                bcm_ploamPortCtrlRemoveOmciPort();
                statep->assignedOnuId = BCM_PLOAM_ONU_ID_UNASSIGNED;
            }
            bcm_ploamAlarmSet(BCM_PLOAM_ALARM_ID_DACT, indParam.sd_status == rdpa_indication_on);
            break;

        /*DACT Alarm*/
        case rdpa_indication_dis:
            bcm_ploamAlarmSet(BCM_PLOAM_ALARM_ID_DIS, indParam.sd_status==rdpa_indication_on);
            break;

        /*PEE Alarm*/
        case rdpa_indication_pee:
            bcm_ploamAlarmSet(BCM_PLOAM_ALARM_ID_PEE, indParam.sd_status==rdpa_indication_on);
            break;

        /*MEM Alarm*/
        case rdpa_indication_mem:
            bcm_ploamAlarmSet(BCM_PLOAM_ALARM_ID_MEM, indParam.sd_status==rdpa_indication_on);
            break;

        /* Transition to O1/O7 link state */
        case rdpa_indication_link_state_transition:
        {
            rdpa_pon_link_operational_state old_state = indParam.link_state_transition_parameters.old_state;
            rdpa_pon_link_operational_state new_state = indParam.link_state_transition_parameters.new_state;

            if ((new_state == rdpa_pon_emergency_stop_o7) ||
                (old_state == rdpa_pon_emergency_stop_o7))
            {
                bcm_ploamlinkStateTransition(old_state, new_state);
            }

            /* GPON LED control */
            setGponLedState(ponStateToLedState[new_state].ledState);

            bcm_ploamEventSet(statep->ploamEventObjp, BCM_PLOAM_EVENT_GEM_STATE_CHANGE);

            update_enet_link(new_state);
        }
        break;

        case rdpa_indication_sa_ploam:
        {
            uint32_t event = (indParam.sa_ploam_val != 0) ?
                             BCM_PLOAM_EVENT_SA_ON : BCM_PLOAM_EVENT_SA_OFF;

            bcm_ploamEventSet(statep->ploamEventObjp, event);
            break;
        }
        default:
            break;
    }//switch xi_indication_type
}

static void bcm_ploamlinkStateTransition(rdpa_pon_link_operational_state old_state,
                                         rdpa_pon_link_operational_state new_state)
{
    int error;
    char tokBuf[SP_LINK_STATE_BUFFER_SIZE];

    /* ONU receives Disable Request -> Operation State Stop */
    if (new_state == rdpa_pon_emergency_stop_o7)
    {
        memcpy(&tokBuf, "stop   ", SP_LINK_STATE_BUFFER_SIZE);
    }

    /* ONU receives Enable Request -> Operation State Standby */
    else if (old_state == rdpa_pon_emergency_stop_o7)
    {
        memcpy(&tokBuf, "standby", SP_LINK_STATE_BUFFER_SIZE);
    }

    error = kerSysScratchPadSet("linkState", tokBuf, SP_LINK_STATE_BUFFER_SIZE);
    if (error != 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_PORT,
                      "Failed to keep initial state in data partition. error: %d.",
                       error);
    }
}

/* Set GPON Led state */
static void setGponLedState(BOARD_LED_STATE newLedState)
{
    if (curLedState != newLedState)
    {
        kerSysLedCtrl(kLedGpon, newLedState);
        curLedState = newLedState;
    }
}

int bcm_ploamPortCtrlGetOmciPortInfo(OUT BCM_OmciPortInfo *omciPortInfo)
{
    int rc = 0;

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM_PORT,"");
    BCM_ASSERT(statep);
    BCM_ASSERT(statep->initialized);

    if (!statep->omciPort.created)
      rc = -ENOENT;

    *omciPortInfo = statep->omciPort.omciPortInfo;
    return rc;
}

int bcm_ploamPortCtrlRemoveOmciPort(void)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    bdmf_object_handle tcont = NULL;
    bdmf_object_handle gem = NULL;

    BCM_ASSERT(statep);
    BCM_ASSERT(statep->initialized);

    if (!statep->omciPort.created)
        return -ENOENT;

    bcm_removeGemPortFromTcontList(RDPA_OMCI_TCONT_ID, RDPA_OMCI_FLOW_ID);

    /*OMCI Port info can still be read after it's been removed.
     *=>Set enabled status to 0.
     */
    statep->omciPort.omciPortInfo.enabled = 0;

    /* erase encryption info */
    if (!is_xgpon())
    {
        bcm_ploamPortCtrlEraseEncryptionInfo(statep->omciPort.omciPortInfo.portId);
        bcm_ploamPortCtrlEncryptGemPortById(statep->omciPort.omciPortInfo.portId, BDMF_FALSE);
    }

    /* Remove omci gem flow */
    rc = rdpa_gem_get(RDPA_OMCI_FLOW_ID, &gem);
    if (rc < 0)
        return rc;
    rdpa_gpon_gem_enable_set(gponObj, gem, BDMF_FALSE);
    bdmf_put(gem);
    bdmf_destroy(gem);

    /* Clear created flag after RDPA teardown is initiated to avoid window where
       created==0 but gem_objects[0] is still active (before deferred destroy completes) */
    statep->omciPort.created = 0;

    /* Tcont must be configured prior to rate controller API */
    rc = rdpa_tcont_get(RDPA_OMCI_TCONT_ID, &tcont);
    if (rc < 0)
        return rc;

    rc = rdpa_gpon_tcont_alloc_id_delete(gponObj, tcont);
    bdmf_put(tcont);
    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM,
            "Remove TCONT from GPON failed, error = %d", (int)rc);
        return rc;
    }
    bdmf_destroy(tcont);

    /*disable the cpu queue*/
    rdpa_cpu_int_disable(RDPA_CPU_PON, RDPA_OMCI_CPU_RX_QUEUE_ID);
    rdpa_cpu_int_clear(RDPA_CPU_PON, RDPA_OMCI_CPU_RX_QUEUE_ID);

    statep->omciPort.omciPortInfo.portId = BCM_PLOAM_GEM_PORT_ID_UNASSIGNED;

    BCM_LOG_NOTICE(BCM_LOG_ID_PLOAM_PORT,"Removed OmciPort.");
    return 0;
}

/* Beginning of G.984.3(G-PON)-only functions. */

static void initGponGemEncryptionInfo(void)
{
    int i;

    for (i = 0; i < BCM_PLOAM_PORTCTRL_NUM_GEMPORTS; ++i)
    {
        statep->encryptionInfo[i].gemPortId = UNASSIGNED_GEMPORT_ID;
        statep->encryptionInfo[i].encrypted = 0;
        statep->encryptionInfo[i].entry_updated = BDMF_FALSE;
    }
}

static BCM_GemPortEncryptionInfo* findGponGemPortEncryptionInfo(uint16_t gemPortId)
{
    int i;

    for (i = 0; i < BCM_PLOAM_PORTCTRL_NUM_GEMPORTS; ++i)
    {
        if (statep->encryptionInfo[i].gemPortId == gemPortId)
            return &statep->encryptionInfo[i];
    }

    return NULL;
}

static bool getGponGemPortEncryptionInfo(const uint16_t gemPortId)
{
    const BCM_GemPortEncryptionInfo *encryptionInfop = findGponGemPortEncryptionInfo(gemPortId);

    if (encryptionInfop)
    {
        return encryptionInfop->encrypted;
    }

    return BDMF_FALSE;
}

static bool setGponGemPortEncryptionInfo(const uint16_t gemPortId, const bool encrypted)
{
    BCM_GemPortEncryptionInfo *encryptionInfop = findGponGemPortEncryptionInfo(gemPortId);
    int i;
    bool updated = BDMF_FALSE;

    if (encryptionInfop)
    {
        if (encryptionInfop->encrypted != encrypted)
        {
            encryptionInfop->encrypted = encrypted;
            updated = TRUE;
        }
    }
    else
    {
        for (i = 0; i < BCM_PLOAM_PORTCTRL_NUM_GEMPORTS; ++i)
        {
            if (statep->encryptionInfo[i].gemPortId == UNASSIGNED_GEMPORT_ID)
            {
                statep->encryptionInfo[i].gemPortId = gemPortId;
                statep->encryptionInfo[i].entry_updated = BDMF_TRUE;
                statep->encryptionInfo[i].encrypted = encrypted;
                updated = BDMF_TRUE;
                break;
            }
        }
    }
    return updated;
}

void bcm_ploamPortCtrlEraseEncryptionInfo(uint16_t gemPortId)
{
    BCM_GemPortEncryptionInfo *encryptionInfop = NULL;

    encryptionInfop = findGponGemPortEncryptionInfo(gemPortId);

    if (encryptionInfop != NULL)
    {
        encryptionInfop->gemPortId = UNASSIGNED_GEMPORT_ID;
        encryptionInfop->encrypted = 0;
        encryptionInfop->entry_updated = BDMF_FALSE;
    }
}

void bcm_ploamPortCtrlEraseAllEncryptionInfo(void)
{
    initGponGemEncryptionInfo();
}

void bcm_ploamPortCtrlCreateEncryptGemStateUpd(BCM_PloamGemEncryptUpd *encryptUpd)
{
    int i;
    int num = 0;

    for (i = 0; i < BCM_PLOAM_NUM_DATA_GEM_PORTS; ++i)
    {
        if (statep->encryptionInfo[i].entry_updated)
        {
            encryptUpd->encryptState[num].gemPortId = statep->encryptionInfo[i].gemPortId;
            encryptUpd->encryptState[num].encrypted = statep->encryptionInfo[i].encrypted;
            num++;
            statep->encryptionInfo[i].entry_updated = 0;
        }
    }
    encryptUpd->numOfEntries = num;
}

int bcm_ploamPortCtrlEncryptGemPortById(uint16_t gemPortId, bool encrypt)
{
    UINT16 gem_index = 0;

    if (get_gem_flow_id_by_gem_port(gemPortId, &gem_index) < 0)
        return -ENOENT;

    return (bcm_ploamPortCtrlEncryptGemPortByIdx(gem_index, encrypt));
}

int bcm_ploamPortCtrlEncryptGemPortByIdx(uint16_t gemPortIdx, bool encrypt)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    bdmf_object_handle gem = NULL;

    bdmf_lock();
    rc = rdpa_gem_get(gemPortIdx, &gem);
    rc = rc ? rc : rdpa_gpon_gem_encryption_set(gponObj, gem, encrypt);
    bdmf_unlock();
    if (rc < 0)
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_ploamPortCtrlEncryptGemPortByIdx: error %d\n", rc);

    if (gem)
        bdmf_put(gem);

    return rc;
}

/* End of G.984.3(G-PON)-only functions. */

int bcm_ploamPortCtrlCreateOmciPort(uint16_t gemPortId)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    bdmf_object_handle tcont = NULL;
    bdmf_object_handle gem = NULL;
    bdmf_object_handle sched = NULL;
    bdmf_boolean gem_enabled = BDMF_FALSE;
    rdpa_gem_flow_ds_cfg_t ds_cfg = {};
    rdpa_gem_flow_us_cfg_t us_cfg = {};
    rdpa_tm_queue_cfg_t queue_cfg = {};
    rdpa_gpon_gem_ds_cfg_t gem_ds_cfg = {};
    BDMF_MATTR_ALLOC(tcont_attrs, rdpa_tcont_drv());
    BDMF_MATTR_ALLOC(gem_attrs, rdpa_gem_drv());
    BDMF_MATTR_ALLOC(sched_attrs, rdpa_egress_tm_drv());

    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM_PORT,"");
    BCM_ASSERT(statep);
    BCM_ASSERT(statep->initialized);
    if (statep->omciPort.created)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_PORT, "OMCI port already created, using GEM portID=%d.",
          statep->omciPort.omciPortInfo.portId);
        rc = -EPERM;
        goto exit;
    }

    rc = rdpa_tcont_index_set(tcont_attrs, RDPA_OMCI_TCONT_ID);
    rc = rc ? rc : rdpa_tcont_management_set(tcont_attrs, 1);

    rc = rc ? rc : bdmf_new_and_set(rdpa_tcont_drv(), NULL, tcont_attrs, &tcont);

    if (rc < 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_PORT, "OMCI TCONT create object failed: rc = %d.", rc);
        goto exit;
    }

    rc = rdpa_gpon_tcont_alloc_id_set(gponObj, tcont, statep->assignedOnuId);
    if (rc < 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_PORT,
            "OMCI TCONT creation - set Alloc ID failed: rc = %d.", rc);
        goto exit;
    }

    rc = rdpa_gem_index_set(gem_attrs, RDPA_OMCI_FLOW_ID);
    rc = rc ? rc : rdpa_gem_gem_port_set(gem_attrs, gemPortId);
    rc = rc ? rc : rdpa_gem_flow_type_set(gem_attrs, rdpa_gem_flow_omci);

    ds_cfg.discard_prty = rdpa_discard_prty_high;
    ds_cfg.destination = rdpa_flow_dest_omci;
    rc = rc ? rc : rdpa_gem_ds_cfg_set(gem_attrs, &ds_cfg);

    us_cfg.tcont = tcont;
    rc = rc ? rc : rdpa_gem_us_cfg_set(gem_attrs, &us_cfg);


    rc = rc ? rc : bdmf_new_and_set(rdpa_gem_drv(), NULL, gem_attrs, &gem);

    if (rc < 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_PORT, "OMCI GEM creation failed: rc = %d.", rc);
        goto exit;
    }

    /* Configure and enable GEM in GPON MAC */
    gem_ds_cfg.encryption = is_xgpon() ? BDMF_TRUE :
        getGponGemPortEncryptionInfo(gemPortId);
    gem_ds_cfg.port = gemPortId;
    gem_ds_cfg.discard_prty = rdpa_discard_prty_high;
    gem_ds_cfg.crc = BDMF_FALSE;
    /* Set to unicast encryption; HW decides on per-frame basis whether the frame is encrypted. */
    gem_ds_cfg.enc_ring = rdpa_unicast_both_dir_enc;
    gem_ds_cfg.flow_type = rdpa_gpon_flow_type_omci;

    rc = rdpa_gpon_gem_ds_cfg_set(gponObj, gem, &gem_ds_cfg);
    if (rc < 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_PORT, "Configure OMCI GEM in GPON MAC failed: rc = %d.", rc);
        goto exit;
    }

    rdpa_gpon_gem_enable_set(gponObj, gem, BDMF_TRUE);
    gem_enabled = BDMF_TRUE;

    rc = rc ? rc : rdpa_egress_tm_level_set(sched_attrs, rdpa_tm_level_queue);
    rc = rc ? rc : rdpa_egress_tm_mode_set(sched_attrs, rdpa_tm_sched_sp);
    rc = rc ? rc : rdpa_egress_tm_num_queues_set(sched_attrs, 1); /* Set egress_tm type complex */
    rc = rc ? rc : bdmf_new_and_set(rdpa_egress_tm_drv(), tcont, sched_attrs, &sched);
    if (rc < 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_PORT, "Configure OMCI Egress TM failed: rc = %d.", rc);
        goto exit;
    }

    queue_cfg.drop_alg = rdpa_tm_drop_alg_dt;
    queue_cfg.drop_threshold = RDPA_OMCI_US_PRIQ_PACKET_THRESHOLD;

    /* Configure queue 0  in egress tm */
    rc = rdpa_egress_tm_queue_cfg_set(sched, 0, &queue_cfg);

    if (rc < 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM_PORT, "Configure OMCI Queues failed: rc = %d.", rc);
        goto exit;
    }

    rdpa_cpu_int_enable(RDPA_CPU_PON, RDPA_OMCI_CPU_RX_QUEUE_ID);

    bcm_initGemPortList(RDPA_OMCI_TCONT_ID);
    bcm_addGemPortToTcontList(RDPA_OMCI_TCONT_ID, RDPA_OMCI_FLOW_ID, gemPortId);

    statep->omciPort.omciPortInfo.portId = gemPortId;
    statep->omciPort.omciPortInfo.encrypted = gem_ds_cfg.encryption;
    statep->omciPort.omciPortInfo.enabled = true;
    statep->omciPort.created = true;

    BCM_LOG_INFO(BCM_LOG_ID_PLOAM_PORT,"Created OmciPort, GEM portID=%d", gemPortId);

    bcm_omciUsrWakeupWriters(0);

exit:
    if (rc < 0)
    {
        if (sched)
            bdmf_destroy(sched);
        if (gem)
        {
            if (gem_enabled)
                rdpa_gpon_gem_enable_set(gponObj, gem, BDMF_FALSE);
            bdmf_destroy(gem);
        }
        if (tcont)
        {
            rdpa_gpon_tcont_alloc_id_delete(gponObj, tcont);
            bdmf_destroy(tcont);
        }
    }
    BDMF_MATTR_FREE(tcont_attrs);
    BDMF_MATTR_FREE(gem_attrs);
    BDMF_MATTR_FREE(sched_attrs);
    return rc;
}

/* This function is not applicable to G.984.3(G-PON). */
static int bcm_cfgXGemPort_encryption(UINT16 gemPortIdx, UINT16 gemPortID, UINT8 encRing)
{
    /*
     * Since the encryption ring configuration code points defined in G.988 are:
     *     0 - unencrypted
     *     1 - unicast encryption (bidirectional)
     *     2 - multicast encryption at this GEM
     *     3 - unicast encryption (downstream only)
     *  while upstream encryption for RDPA is a binary variable (true/false)
     *  the mapping is provided by the following table
     */
    static const bdmf_boolean enc_ring_to_us_enc[] = {
      BDMF_FALSE, /* unencrypted */
      BDMF_TRUE,  /* unicast encryption, we _always_ use keys of ONU #1 */
      BDMF_FALSE, /* multicast key set */
      BDMF_FALSE  /* unicast encryption, downstream only - but here the downstream is configured , we _always_ use keys of ONU #1 */
    },
    enc_ring_to_ds_enc[] = {
      BDMF_FALSE, /* unencrypted */
      BDMF_TRUE,  /* unicast encryption, we _always_ use keys of ONU #1 */
      BDMF_TRUE, /* multicast key set */
      BDMF_TRUE  /* unicast encryption, downstream only - but here the downstream is configured , we _always_ use keys of ONU #1 */
    };
    bool encrypted;
    bdmf_object_handle gem = NULL;
    rdpa_gem_flow_us_cfg_t us_cfg = {};
    rdpa_gpon_gem_ds_cfg_t gem_ds_cfg = {};
    bdmf_boolean cur_gem_state = FALSE;
    int rc = 0;

    if (encRing > MAX_ENG_RING_OMCI_CODE)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "Error: illegal Encryption Ring value encRing=%d\n", encRing);
        return -1;
    }

    encrypted = enc_ring_to_ds_enc[encRing];
    BCM_LOG_DEBUG(BCM_LOG_ID_PLOAM, "GEM portID=%d, encrypt=%d", gemPortID, encrypted);

    rc = rdpa_gem_get(gemPortIdx, &gem);
    if (rc == BDMF_ERR_OK)
    {
        rdpa_gpon_gem_enable_get(gponObj, gem, &cur_gem_state);
        rdpa_gpon_gem_enable_set(gponObj, gem, BDMF_FALSE);
    }
    rc = rc ? rc : rdpa_gem_us_cfg_get(gem, &us_cfg);
    us_cfg.enc = enc_ring_to_us_enc[encRing];
    if (us_cfg.tcont)
    {
        rc = rc ? rc : rdpa_gem_us_cfg_set(gem, &us_cfg);
    }

    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM,
          "Error: failed to configure gem encryption rc %d GEM portID=%d enc_state=%d encRing=%d\n",
          rc, gemPortID, us_cfg.enc, encRing);
        goto exit;
    }

    rc = rc ? rc : rdpa_gpon_gem_ds_cfg_get(gponObj, gem, &gem_ds_cfg);
    gem_ds_cfg.encryption = encrypted;
    gem_ds_cfg.enc_ring = encRing; /* GPON stack ignores this parameter */
    rc = rc ? rc : rdpa_gpon_gem_ds_cfg_set(gponObj, gem, &gem_ds_cfg);

    if (rc)
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM,
          "Error: failed to configure gem encryption rc %d GEM portID=%d enc_state=%d encRing=%d\n",
          rc, gemPortID, us_cfg.enc, encRing);

exit:

    /* Restore the GEM enable/disable state. */
    if (cur_gem_state != BDMF_FALSE)
    {
        rdpa_gpon_gem_enable_set(gponObj, gem, BDMF_TRUE);
    }

    if (gem)
        bdmf_put(gem);

    return rc;
}

/* This function returns a tcont object on success, caller should handle bdmf_put(). */
static int bcm_tcontByAllocIdLookup(bdmf_number look4allocID, UINT16 gemPortIndex,
    UINT16 gemPortID, bdmf_object_handle *tcont_p)
{
    bdmf_object_handle tcont = NULL;
    bdmf_number allocID = 0;
    int rc = BDMF_ERR_OK;

    if (look4allocID != BCM_PLOAM_ALLOC_ID_UNASSIGNED)
    {
        while ((tcont = bdmf_get_next(rdpa_tcont_drv(), tcont, NULL)))
        {
            rc = rc ? rc : rdpa_gpon_tcont_alloc_id_get(gponObj, tcont, &allocID);
            if (rc != BDMF_ERR_OK)
            {
                BCM_LOG_ERROR(BCM_LOG_ID_PLOAM,
                    "bcm_cfgGemPort: can't get tcont's allocId from GPON obj. error = %d, "
                    "index=%d, portID=%d, allocID=%d\n",
                    rc, gemPortIndex, gemPortID, (int) look4allocID);
                rc = BDMF_ERR_NOENT;
                *tcont_p = NULL;
                return rc;
            }
            if ((rc == BDMF_ERR_OK) && (allocID == look4allocID))
                break;
        }

        if ((allocID != look4allocID) || (tcont == NULL))
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PLOAM,
                "bcm_cfgGemPort: can't find tcont's allocId. error = %d, "
                "index=%d, portID=%d, allocID=%d\n",
                rc, gemPortIndex, gemPortID, (int) look4allocID);
            rc = BDMF_ERR_NOENT;
        }
        else
        {
            *tcont_p = tcont;
        }
    }
    else
    {
        *tcont_p = NULL;
    }
    return rc;
}


void bcm_addGemPortToTcontList(int tcont_idx, int gem_idx,
    int gem_port)
{
    BCM_gemPortEntry *entry;

    entry = kmalloc(sizeof(BCM_gemPortEntry), GFP_KERNEL);
    if (!entry)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM,
            "Cannot allocate memory for list entry");
        return;
    }

    entry->rec.gem_idx = gem_idx;
    entry->rec.gem_port = gem_port;
    list_add_tail(&entry->list, &statep->gemPorts[tcont_idx]);
}


void bcm_removeGemPortFromTcontList(int tcont_idx, int gem_idx)
{
    BCM_gemPortEntry *entry;
    struct list_head *ptr;

    list_for_each(ptr, &statep->gemPorts[tcont_idx])
    {
        entry = list_entry(ptr, BCM_gemPortEntry, list);
        if (entry->rec.gem_idx == gem_idx)
        {
            list_del(ptr);
            kfree(entry);
            return;
        }
    }
}

int bcm_getTcontGemList(int tcont_idx, BCM_Ploam_Tcont2GemMapRecord *rec_p)
{
    BCM_gemPortEntry *entry;
    struct list_head *ptr;
    int i = 0;

    list_for_each(ptr, &statep->gemPorts[tcont_idx])
    {
        entry = list_entry(ptr, BCM_gemPortEntry, list);
        memcpy (&rec_p[i], &entry->rec, sizeof(BCM_Ploam_Tcont2GemMapRecord));

        i++;
        if (i >= BCM_PLOAM_NUM_DATA_GEM_PORTS)
            break;
    }
    return i;
}

void bcm_removeGemPortFromList(bdmf_object_handle gem)
{
    rdpa_gem_flow_us_cfg_t us_cfg = {};
    bdmf_number gem_idx;
    bdmf_number tcont_idx;
    bdmf_error_t rc = BDMF_ERR_OK;

    rc = rdpa_gem_index_get(gem, &gem_idx);
    if (rc != BDMF_ERR_OK)
    {
        BCM_LOG_NOTICE(BCM_LOG_ID_PLOAM,
          "Cannot get GEM index\n");
        return;
    }
    rc = rdpa_gem_us_cfg_get(gem, &us_cfg);
    if (rc != BDMF_ERR_OK)
    {
        BCM_LOG_NOTICE(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: failed to get GEM Port"
            " upstream configuration, GEM Port index %d rc=%d", (int)gem_idx, rc);
        return;

    }
    if (us_cfg.tcont)
    {
        rc = rdpa_tcont_index_get(us_cfg.tcont, &tcont_idx);
        if (rc != BDMF_ERR_OK)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: failed to get TCONT index"
                " GEM Port index %d rc=%d", (int)gem_idx, rc);
            return;
        }

        bcm_removeGemPortFromTcontList(tcont_idx, gem_idx);
    }
}

void bcm_removeGemPortList(int tcont_idx)
{
    BCM_gemPortEntry *entry;
    struct list_head *ptr = NULL;
    struct list_head *ptr_next = NULL;

    list_for_each_safe(ptr, ptr_next, &statep->gemPorts[tcont_idx])
    {
        entry = list_entry(ptr, BCM_gemPortEntry, list);
        list_del(ptr);
        kfree(entry);
    }
}

void bcm_initGemPortList(int tcont_idx)
{
    INIT_LIST_HEAD(&statep->gemPorts[tcont_idx]);
}

/*
 * The following function supports several configuration scenarios,
 * (Note a downstream-only GEM port can be either broadcast or multicast,
 * in which the rdpa_flow_destination settings will be different):
 * 1) Creating a GEM port (bi-directional or ds-only).
 * 2) Creating a GEM port (bi-directional or ds-only), then updating the GEM
 *    configuration.
 * 3) Creating a bi-directional GEM port without a valid Alloc ID, then
 *    re-configuring the GEM with a valid Alloc ID value.
 * 4) Creating a ds-only GEM port with isMcast = FALSE, then changing
 *    isMcast to TRUE.
 */
int bcm_cfgGemPort(BCM_Ploam_CfgGemPortInfo* cfgGemPortInfop)
{
    bdmf_object_handle tcont = NULL;
    bdmf_object_handle gem = NULL;
    BDMF_MATTR_ALLOC(gem_attrs, rdpa_gem_drv());
    rdpa_gem_flow_ds_cfg_t ds_cfg = {};
    rdpa_gem_flow_us_cfg_t us_cfg = {};
    rdpa_flow_destination dest_flow = rdpa_flow_dest_eth;
    rdpa_classify_mode classify_type = rdpa_classify_mode_pkt;
    bdmf_number allocID = BDMF_INDEX_UNASSIGNED;
    bdmf_error_t rc = BDMF_ERR_OK;
    bdmf_number gemPortIndex = BCM_PLOAM_GEM_PORT_IDX_UNASSIGNED;
    rdpa_gpon_gem_ds_cfg_t gem_ds_cfg = {};
    UINT16 gemFlowId = 0;
    bdmf_number tcont_idx;

    BCM_LOG_DEBUG (BCM_LOG_ID_PLOAM,"GEM portID=0x%x enc_ring=%d MaxGems %d",
      cfgGemPortInfop->gemPortID, cfgGemPortInfop->encRing,
      BCM_PLOAM_NUM_DATA_GEM_PORTS);

    if (INVALID_GEM_INDEX(cfgGemPortInfop->gemPortIndex) ||
        INVALID_GEM_PORT(cfgGemPortInfop->gemPortID) ||
        INVALID_ALLOC(cfgGemPortInfop->allocID))
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM,
          "bcm_cfgGemPort: invalid params, index=%d, portID=%d, allocID=%d\n",
          cfgGemPortInfop->gemPortIndex, cfgGemPortInfop->gemPortID,
          cfgGemPortInfop->allocID);
        rc = -EINVAL_PLOAM_ARG;
        goto exit_final;
    }

    /* Check whether the GEM port has been configured. */
    if (get_gem_flow_id_by_gem_port(cfgGemPortInfop->gemPortID, &gemFlowId) == 0)
    {
        /*
         * GEM Port reconfiguration
         */
        /* Configure encryption status for 10G-PON on already configured gem port */
        if (is_xgpon())
        {
            if (cfgGemPortInfop->encRing > MAX_ENG_RING_OMCI_CODE)
            {
                BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: invalid encRing=%d, GEM portID=%d\n",
                    cfgGemPortInfop->encRing, cfgGemPortInfop->gemPortID);
                rc = -EINVAL_PLOAM_ARG;
                goto exit_final;
            }
            rc = bcm_cfgXGemPort_encryption(gemFlowId, cfgGemPortInfop->gemPortID,
              cfgGemPortInfop->encRing);
            if (rc < 0)
            {
                BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: failed to set "
                        "encryption, GEM index=%d, portID=%d rc=%d",
                        cfgGemPortInfop->gemPortIndex, cfgGemPortInfop->gemPortID, rc);
                rc = -EINVAL_PLOAM_ARG;
                goto exit_final;
            }
        }
        rc = rdpa_gem_get(gemFlowId, &gem);
        if (rc < 0)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: failed to get GEM Port"
                " handler, GEM portID=%d GEM Port index %d rc=%d",
                cfgGemPortInfop->gemPortID, gemFlowId, rc);
            goto exit;
        }

        /* Do not call rdpa_gem_us_cfg_get() for a DS-only GEM port. */
        if (cfgGemPortInfop->isDsOnly != BDMF_TRUE)
        {
            rc = rdpa_gem_us_cfg_get(gem, &us_cfg);
            if (rc < 0)
            {
                BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: failed to get GEM Port"
                    " upstream configuration, GEM portID=%d rc=%d", cfgGemPortInfop->gemPortID, rc);
                goto exit;
            }

            rc = rdpa_gpon_tcont_alloc_id_get(gponObj, us_cfg.tcont, &allocID);
            if (rc < 0)
            {
                BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: failed to get Alloc ID"
                    " of GEM Port T-CONT, GEM portID=%d rc=%d", cfgGemPortInfop->gemPortID, rc);
                /*
                 * It is a possible configuration sequence that the Alloc-ID is configured
                 * after the GEM creation.
                 */
                rc = 0;
                goto exit_duplicate;
            }

            if ((rc == BDMF_ERR_OK) && ((UINT16)allocID != cfgGemPortInfop->allocID))
            {
                /*
                 *  Re-configure TCONT
                 */
                rc = bcm_tcontByAllocIdLookup(cfgGemPortInfop->allocID, cfgGemPortInfop->gemPortIndex,
                    cfgGemPortInfop->gemPortID, &tcont);
                if (rc < 0)
                {
                    goto exit;
                }

                if (tcont)
                {
                    us_cfg.tcont = tcont;
                    rc = rdpa_gem_us_cfg_set(gem_attrs, &us_cfg);
                    if (rc < 0)
                    {
                        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: failed to set GEM Port"
                            " upstream configuration, GEM Port index %d rc=%d", (int)gemPortIndex, rc);
                        goto exit;
                    }
                    rc = rdpa_tcont_index_get(tcont, &tcont_idx);
                    if (rc < 0)
                    {
                        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: failed to get TCONT index"
                            " GEM Port index %d rc=%d", (int)gemPortIndex, rc);
                        goto exit;
                    }
                    bcm_addGemPortToTcontList((int) tcont_idx, (int) gemPortIndex,
                        (int) cfgGemPortInfop->gemPortID);
                }
            }
        }

exit_duplicate:

      BCM_LOG_NOTICE(BCM_LOG_ID_PLOAM,
        "bcm_cfgGemPort: duplicate, index=%d, portID=%d, dsOnly=%d, mcast=%d, "
        "allocID=%d, encRing=%d, encryption=%d\n",
        cfgGemPortInfop->gemPortIndex, cfgGemPortInfop->gemPortID,
        cfgGemPortInfop->isDsOnly, cfgGemPortInfop->isMcast,
        cfgGemPortInfop->allocID, cfgGemPortInfop->encRing,
        gem_ds_cfg.encryption);

        if (tcont)
        {
            bdmf_put(tcont);
        }

        if (gem)
        {
            bdmf_put(gem);
        }

        rc = -EINVAL_PLOAM_DUPLICATE; /* to indicate GEM port re-configuration */
        goto exit_final;
    }
    else
    {
        /*
         * GEM Port creation
         */

        /* Multicast GEM. */
        if (cfgGemPortInfop->isMcast == BDMF_TRUE)
        {
            classify_type = rdpa_classify_mode_flow;
            dest_flow = rdpa_flow_dest_iptv;
        }

        rc = rdpa_gem_gem_port_set(gem_attrs, cfgGemPortInfop->gemPortID);
        if (cfgGemPortInfop->gemPortIndex != BCM_PLOAM_GEM_PORT_IDX_UNASSIGNED)
        {
            rc = rdpa_gem_index_set(gem_attrs, cfgGemPortInfop->gemPortIndex);
            if (rc)
            {
                BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: failed to set GEM Port index %d, rc=%d",
                    cfgGemPortInfop->gemPortIndex, rc);
                goto exit;
            }
        }

        rc = rdpa_gem_flow_type_set(gem_attrs, rdpa_gem_flow_ethernet);
        if (rc  < 0)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: failed to set GEM Port flow type, rc=%d",
                rc);
            goto exit;
        }

        ds_cfg.discard_prty = rdpa_discard_prty_low;
        ds_cfg.destination = dest_flow;
        rc = rdpa_gem_ds_cfg_set(gem_attrs, &ds_cfg);
        if (rc < 0)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: failed to set GEM Port"
                " discard priority and destination, rc=%d", rc);
            goto exit;
        }

        rc = bcm_tcontByAllocIdLookup(cfgGemPortInfop->allocID, cfgGemPortInfop->gemPortIndex,
            cfgGemPortInfop->gemPortID, &tcont);
        if (rc < 0)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: cannot find TCONT with Alloc-ID %d, rc=%d",
                (int)cfgGemPortInfop->allocID, rc);
            goto exit;
        }

        us_cfg.enc = 0;
        if (tcont)
        {
            us_cfg.tcont = tcont;
            rc = rdpa_gem_us_cfg_set(gem_attrs, &us_cfg);
            if (rc < 0)
            {
                BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: failed to set GEM Port"
                    " upstream configuration, GEM Port index %d rc=%d", (int)gemPortIndex, rc);
                goto exit;
            }
        }

        rc = bdmf_new_and_set(rdpa_gem_drv(), NULL, gem_attrs, &gem);
        if (rc < 0)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: failed to create "
                " RDPA GEM object, GEM portID=%d rc=%d", cfgGemPortInfop->gemPortID, rc);
            goto exit;
        }

        rc = rc ? rc : rdpa_gem_index_get(gem, &gemPortIndex);
        if (rc < 0)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: failed to create "
                " RDPA GEM object, GEM portID=%d rc=%d", cfgGemPortInfop->gemPortID, rc);
            goto exit;
        }

        cfgGemPortInfop->gemPortIndex = (UINT16)gemPortIndex;

        /* GPON MAC configuration */
        gem_ds_cfg.encryption = 0;
        gem_ds_cfg.port = cfgGemPortInfop->gemPortID;
        gem_ds_cfg.enc_ring = 0; /* init value, correct value will be set below */

        gem_ds_cfg.discard_prty = rdpa_discard_prty_low;
        gem_ds_cfg.crc = BDMF_TRUE;
        gem_ds_cfg.flow_type = rdpa_gpon_flow_type_ethernet;

        /* Configure and enable GEM in GPON MAC */
        rc = rdpa_gpon_gem_ds_cfg_set(gponObj, gem, &gem_ds_cfg);
        if (rc < 0)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: failed to set "
              " GEM config to RDPA GPON object, GEM portID=%d rc=%d",
              cfgGemPortInfop->gemPortID, rc);
            /* MAC configuration failed */
            goto exit;
        }

        if (is_xgpon())
        {
            if (cfgGemPortInfop->encRing > MAX_ENG_RING_OMCI_CODE)
            {
                BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: invalid encRing=%d, GEM portID=%d\n",
                    cfgGemPortInfop->encRing, cfgGemPortInfop->gemPortID);
                rc = -EINVAL_PLOAM_ARG;
                goto exit;
            }
            rc = bcm_cfgXGemPort_encryption((UINT16)gemPortIndex, cfgGemPortInfop->gemPortID,
              cfgGemPortInfop->encRing);
            if (rc < 0)
            {
                BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: failed to set "
                        "encryption, GEM index=%d, portID=%d rc=%d",
                        cfgGemPortInfop->gemPortIndex, cfgGemPortInfop->gemPortID, rc);
                /* MAC configuration failed */
                goto exit;
            }
        }
        else
        {
            bool encrypt;
            encrypt = getGponGemPortEncryptionInfo(cfgGemPortInfop->gemPortID);
            rc = bcm_ploamPortCtrlEncryptGemPortById(cfgGemPortInfop->gemPortID, encrypt);
        }

        if (tcont)
        {
            rc = rdpa_tcont_index_get(tcont, &tcont_idx);
            if (rc < 0)
            {
                BCM_LOG_ERROR(BCM_LOG_ID_PLOAM, "bcm_cfgGemPort: failed to get TCONT index"
                    " GEM Port index %d rc=%d", (int)gemPortIndex, rc);
                goto exit;
            }

            bcm_addGemPortToTcontList((int) tcont_idx, (int) gemPortIndex,
                (int) cfgGemPortInfop->gemPortID);
        }
    }
exit:
    if (tcont)
    {
        bdmf_put(tcont);
    }

    if (rc < 0)
    {
        if (gem != NULL)
        {
            bdmf_destroy(gem);
        }
        BCM_LOG_ERROR(BCM_LOG_ID_PLOAM,
          "bcm_cfgGemPort: failed rc=%d, index=%d, portID=%d, allocID=%d\n",
          rc, cfgGemPortInfop->gemPortIndex, cfgGemPortInfop->gemPortID,
          cfgGemPortInfop->allocID);
    }
    else
    {
        BCM_LOG_NOTICE(BCM_LOG_ID_PLOAM,
          "bcm_cfgGemPort: success, index=%d, portID=%d, dsOnly=%d, mcast=%d, "
          "allocID=%d, encRing=%d, encryption=%d\n",
          cfgGemPortInfop->gemPortIndex, cfgGemPortInfop->gemPortID,
          cfgGemPortInfop->isDsOnly, cfgGemPortInfop->isMcast,
          cfgGemPortInfop->allocID, cfgGemPortInfop->encRing,
          gem_ds_cfg.encryption);
     }

exit_final:
    BDMF_MATTR_FREE(gem_attrs);
    return rc;
}

