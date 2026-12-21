/****************************************************************************
*
* <:copyright-BRCM:2019:proprietary:sip
* 
*    Copyright (c) 2019 Broadcom 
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
*
****************************************************************************
*    Description:
*
*      This file contains the API for the voice FSM Interface.
*
****************************************************************************/

#ifndef _VOICE_MAINFSM_H_
#define _VOICE_MAINFSM_H_

/* ---- Includes  -------------------------------------------- */

/* ---- Defines  --------------------------------------------- */

typedef enum
{
   eVOICEMAINFSMEVENT_VOICE_START,            /* Start voice from provisioning */
   eVOICEMAINFSMEVENT_VOICE_STOP,             /* Stop voice operations */
   eVOICEMAINFSMEVENT_VOICE_RESTART,          /* Restart voice from provisioning */
   eVOICEMAINFSMEVENT_CMGR_RESTART,           /* Restart call manager */
   eVOICEMAINFSMEVENT_CONFIG_UPDATED,         /* Configuration updated */
   eVOICEMAINFSMEVENT_IF_READY,               /* Bound interface is ready */
   eVOICEMAINFSMEVENT_IF_NOT_READY,           /* Bound interface is not ready */
   eVOICEMAINFSMEVENT_IF_CHANGE,              /* Bound interface has changed */
   eVOICEMAINFSMEVENT_UPDATE_LOGGING,         /* Update logging */
   eVOICEMAINFSMEVENT_DIAG_REQ,               /* Diagnostic request */
   eVOICEMAINFSMEVENT_OMCI_UPLD_COMPLETE,     /* OMCI upload complete */
   eVOICEMAINFSMEVENT_CHANGE_VMWI,            /* FORCE update VMWI indicator */

   /* Only originates from internal process */
   eVOICEMAINFSMEVENT_INT_IF_CHECK,           /* Interface check */
   eVOICEMAINFSMEVENT_INT_PROV_COMPLETE,      /* Provisioning has completed */
   eVOICEMAINFSMEVENT_INT_PCSCFDISCOVERY_COMPLETE, /* PCSCF Discovery has completed */
   eVOICEMAINFSMEVENT_INT_CMGR_START_SUCCESS, /* CMGR started successfully */
   eVOICEMAINFSMEVENT_INT_CMGR_START_FAILED,  /* CMGR start failure */
   eVOICEMAINFSMEVENT_INT_CMGR_STOPPED,       /* CMGR stop completed */
   eVOICEMAINFSMEVENT_INT_TIMEOUT_CERT_RETRY, /* Timeout occurred - certificate retry */
   eVOICEMAINFSMEVENT_INT_TIMEOUT_PROV_RETRY, /* Timeout occurred - provisioning retry */
   eVOICEMAINFSMEVENT_INT_TIMEOUT_IDLE_LINES_CHECK, /* Timeout occurred - check if there are still active calls */

   eVOICEMAINFSMEVENT_NULL,                      /* INTERNAL */
   eVOICEMAINFSMEVENT_SIZE = eVOICEMAINFSMEVENT_NULL /* INTERNAL */
} VOICEMAINFSMEVENT;

/* ---- Functions  -------------------------------------------- */

/******************************************************************************
* FUNCTION:   voiceMainFsmInit
*
* PURPOSE:    Initialize FSM.
*
* PARAMETERS: None
*
* RETURNS:    None
*
* NOTE:
*****************************************************************************/
void voiceMainFsmInit();

/******************************************************************************
* FUNCTION:   voiceMainFsmHandleEvent
*
* PURPOSE:    Handle FSM event
*
* PARAMETERS: evt   - Event
*             pData - Pointer to event data (can be NULL)
*
* RETURNS:    None
*
* NOTE:
*****************************************************************************/
void voiceMainFsmHandleEvent(VOICEMAINFSMEVENT evt, void *pData);

/*****************************************************************************
* FUNCTION:    voiceMainFsmDoDefaults
*
* PURPOSE:     Applies defaults
*
* PARAMETERS:  None
*
* RETURNS:     Nothing
*
* NOTE:        None
*****************************************************************************/
void voiceMainFsmDoDefaults();

#endif /* _VOICE_MAINFSM_H_ */
