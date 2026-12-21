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
#ifndef BCM_PLOAM_PORT_CTRL_H
#define BCM_PLOAM_PORT_CTRL_H

#include "bcm_OS_Deps.h"
#include <bcm_ploam_api.h>
#include "bcm_gponBasicDefs.h"
#include "bcm_ploamEvent.h"
#include "rdpa_gpon.h"


#define BCM_PLOAM_PORTCTRL_NUM_GEMPORTS BCM_PLOAM_NUM_DATA_GEM_PORTS

typedef struct {
/*public*/
  bool enabled;
  bool encrypted;
  uint16_t portId;

} BCM_OmciPortInfo;

typedef struct BCM_GemPortEncryptionInfo {
   uint16_t gemPortId;
   bool encrypted;
   bool entry_updated;
} BCM_GemPortEncryptionInfo;

typedef struct {
/*public type*/
  uint16_t portIdx;
  uint16_t portId;
  uint16_t allocId;
  uint16_t mibIdx;
  BCM_Ploam_McastFilterMode mcastFilterMode;
  uint8_t dsQueueIdx;
  uint8_t usQueueIdx;
  uint8_t flags;
} BCM_GemPortInfo;

/**
 *Public Functions:
 **/

/*(Re)Initialize this module*/
void bcm_ploamPortCtrlInit(bool keepConfig, BCM_PloamEventState *ploamEventObjp);

int bcm_ploamPortCtrlEncryptGemPortById(uint16_t gemPortId, bool encrypt);
int bcm_ploamPortCtrlEncryptGemPortByIdx(uint16_t gemPortIdx, bool encrypt);

/*Create the OMCI port. A newly created OMCI port is enabled, not encrypted by default.
 *Returns nonzero if an OMCI port is already created.*/
int bcm_ploamPortCtrlCreateOmciPort(uint16_t portId);
int bcm_ploamPortCtrlRemoveOmciPort(void);

/*Return non-zero if OMCI port is not created.
 *The omciPortInfo output argument is always filled in.
 *If the OMCI port is removed, the previously configured OMCI port ID is returned.
 *If there is no previously configured OMCI port ID, BCM_PLOAM_GEM_PORT_ID_UNASSIGNED
 *is returned.*/
int bcm_ploamPortCtrlGetOmciPortInfo(OUT BCM_OmciPortInfo *omciPortInfo);

void bcm_ploamIndicationCallback(rdpa_pon_indication xi_indication_type,
                                 rdpa_callback_indication indParam);

int bcm_cfgGemPort(BCM_Ploam_CfgGemPortInfo* cfgGemPortInfop);
void bcm_addGemPortToTcontList(int tcont_idx, int gem_idx, 
    int gem_port);
void bcm_removeGemPortFromTcontList(int tcont_idx, int gem_idx);
void bcm_removeGemPortList(int tcont_idx);
void bcm_initGemPortList(int tcont_idx);
void bcm_removeGemPortFromList(bdmf_object_handle gem);
int bcm_getTcontGemList(int tcont_idx, BCM_Ploam_Tcont2GemMapRecord *rec_p);
void bcm_ploamPortCtrlCreateEncryptGemStateUpd(BCM_PloamGemEncryptUpd *encryptUpd);

void bcm_ploamPortCtrlEraseEncryptionInfo(uint16_t gemPortId);
void bcm_ploamPortCtrlEraseAllEncryptionInfo(void);

#endif /*BCM_PLOAM_PORT_CTRL_H*/

