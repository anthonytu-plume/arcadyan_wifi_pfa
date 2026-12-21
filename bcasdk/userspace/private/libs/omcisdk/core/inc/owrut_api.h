/***********************************************************************
 *
 *  Copyright (c) 2017 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:omcid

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

/*****************************************************************************
*    Description:
*
*      OMCI header file for OMCI Wrapper System Configuration/Adaptation
*      Layer (SAL) APIs.
*      It exposes the GPON data model; it is also an east/west-bound API
*      from OMCI to other components (such as Gateway, Voice) in the CPE.
*
*****************************************************************************/

#ifndef _OWRUT_API_H_
#define _OWRUT_API_H_

/* ---- Include Files ----------------------------------------------------- */

#include "owrut_defs.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

BcmRet _owsal_init(omciRutCxt *rutCxtP);
BcmRet owsal_init(omciRutCxt *rutCxtP);

BcmRet _owsal_exit(void);
BcmRet owsal_exit(void);

BcmRet _owsal_event(eOwSalEventType eventType,
  OwSalEventParams *eventParamsP);
BcmRet owsal_event(eOwSalEventType eventType,
  OwSalEventParams *eventParamsP);

BcmRet _owsal_action(eOwSalActionType actionType,
  OwSalActionParams *actionParamsP);
BcmRet owsal_action(eOwSalActionType actionType,
  OwSalActionParams *actionParamsP);

BcmRet _owsal_actionSwdl(eOwSalActionSwdlType actionType,
  OmciSwImgId swId, OwSalActionSwdlParams *actionParamsP);
BcmRet owsal_actionSwdl(eOwSalActionSwdlType actionType,
  OmciSwImgId swId, OwSalActionSwdlParams *actionParamsP);

BcmRet _owsal_get(eOwSalGetType getType,
  OwSalResourceId *rcIdP, OwSalGetParams *getParamsP);
BcmRet owsal_get(eOwSalGetType getType,
  OwSalResourceId *rcIdP, OwSalGetParams *getParamsP);

BcmRet _owsal_updateGen(eOwSalUpdateType updateType,
  OwSalResourceId *rcIdP, OwSalUpdateParams *updateParamsP);
BcmRet owsal_updateGen(eOwSalUpdateType updateType,
  OwSalResourceId *rcIdP, OwSalUpdateParams *updateParamsP);

BcmRet _owsal_updateMcast(eOwSalUpdateMcastType updateType,
  OwSalResourceId *rcIdP, OwSalUpdateMcastParams *updateParamsP);
BcmRet owsal_updateMcast(eOwSalUpdateMcastType updateType,
  OwSalResourceId *rcIdP, OwSalUpdateMcastParams *updateParamsP);

BcmRet _owsal_updateIpHost(eOwSalUpdateIpHostType updateType,
  OwSalResourceId *rcIdP, OwSalUpdateIpHostParams *updateParamsP);
BcmRet owsal_updateIpHost(eOwSalUpdateIpHostType updateType,
  OwSalResourceId *rcIdP, OwSalUpdateIpHostParams *updateParamsP);

BcmRet _owsal_getVoice(eOwSalGetVoiceType getType,
  OwSalResourceId *rcIdP, OwSalGetVoiceParams *getParamsP);
BcmRet owsal_getVoice(eOwSalGetVoiceType getType,
  OwSalResourceId *rcIdP, OwSalGetVoiceParams *getParamsP);

BcmRet _owsal_updateVoice(eOwSalUpdateVoiceType updateType,
  OwSalResourceId *rcIdP, OwSalUpdateVoiceParams *updateParamsP);
BcmRet owsal_updateVoice(eOwSalUpdateVoiceType updateType,
  OwSalResourceId *rcIdP, OwSalUpdateVoiceParams *updateParamsP);


#endif /* _OWRUT_API_H_ */
