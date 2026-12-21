/**********************************************************************************
<:copyright-BRCM:2008-2012:proprietary:sip

   Copyright (c) 2008-2012 Broadcom 
   All Rights Reserved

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
***********************************************************************************/

/***********************************************************************************
**
**    Description:
**
**      This file contains the custom configuration headers for cmgrCfg.h.
**
***********************************************************************************/

#ifndef __CMGR_CFG_CUSTOM__H__INCLUDED__
#define __CMGR_CFG_CUSTOM__H__INCLUDED__

#include <voiceCfg.h>

#undef VOICE_CFG_MAX_REMOTE_USR
#define VOICE_CFG_MAX_REMOTE_USR 0

/*
** -- Maximum calls per user --
**
** This value limits the maximum number of calls per user.
** NOTE: MUST be equal to CCTKCFG_MAX_CALLS_PER_USER
*/
#undef CMGRCFG_MAX_CALLS_PER_USER
#define CMGRCFG_MAX_CALLS_PER_USER                         5

/*
** -- Maximum users --
**
** This defines the maximum number of users managed by the Call Manager at any
** one time.
*/
#undef CMGRCFG_USER_MAX
#define CMGRCFG_USER_MAX       ( VOICE_MAX_PHYS_ENDPT + 3 + VOICE_CFG_MAX_REMOTE_USR )

/*
** Maximum depth of the BOS Message Queue.
*/
#undef CMGRCFG_THREAD_QDEPTH
#define CMGRCFG_THREAD_QDEPTH                              240

/*
** -- Maximum physical interface --
**
** This defines the maximum number of physical interface that can be managed
** at once.
*/
#undef CMGRCFG_PHY_MAX
#define CMGRCFG_PHY_MAX                  VOICE_MAX_PHYS_ENDPT + 3

/*
** -- Multiline Support  --
**
** This feature is used to control multiline support.
*/
#undef CMGRCFG_MULTILINE
#define CMGRCFG_MULTILINE                 1


/*
** -- DECT Support  --
**
** This feature is used to control DECT support.
*/
#undef CMGRCFG_DECT
#define CMGRCFG_DECT                      1

/*
** -- Multiple users per active account (Multiline support) --
**
** This configures the ability to have multiple users using the same active account.  
** An active account is one where a call is engaged.  For outgoing calls, when this 
** flag is set, it allows another user to select the same (active account) for calls.
** For incoming calls, when this flag is set, it allow all users associated with the 
** account to be alerted.
*/
#undef CMGRCFG_MULTILINE_MODE_ACTIVE_ACCNT_MULTIPLE_USR
#define CMGRCFG_MULTILINE_MODE_ACTIVE_ACCNT_MULTIPLE_USR          1


/*
** -- TLS Support  --
**
** This feature is used to control TLS support.
*/
#undef CMGRCFG_TLS
#ifdef BRCM_SIP_TLS_SUPPORT
#   define CMGRCFG_TLS                                     1
#else
#   define CMGRCFG_TLS                                     0
#endif


/*
** -- IPv6 Support  --
**
** This feature is used to control IPv6 support.
*/
#undef CMGRCFG_IPv6
#if VOICE_IPV6_SUPPORT
#   define CMGRCFG_IPv6                                    1
#else
#   define CMGRCFG_IPv6                                    0
#endif


/*
** -- Outboud Signaling Keep Alive --
**
** The following configuration element determines whether to use keep alive for
** signaling or not.  Keep alive for signaling is implemented through the
** mechanisms of 'sip-outbound' (IETF draft).  It also setups the application to
** use the 'outbound' destination as a fixed destination until failure is
** encountered.
**
** For IMS configuration profile, it is MANDATORY to have it enabled in order to
** be compliant with the requirements of the IMS core, which are that once a target
** destination (P-CSCF) is found, it MUST continue to be used for any outgoing
** signaling until that target is determined unusable (failed).  Enabling this does
** not necessarely implies that a keep alive of some sort will be transmitted over
** the signaling link, but it will setup the link to the target as intended.
**
** Default configuration is 'enabled' since default profile configuration is IMS.
*/
#undef CMGRCFG_OUTBOUND_KEEP_ALIVE
#define CMGRCFG_OUTBOUND_KEEP_ALIVE                                    1

/*
** -- Remote User Control Facility --
** This feature allows the CMGR to manage remote user and remote user resources,
** in particular it means the CMGR will consider a registered remote user as its
** own resource and can use it to offer calls and services in conjunction with
** other users (local) on the system.
*/
#undef CMGRCFG_REMOTE_USER_CONTROL
#if DSLX_SIP_REMOTE_USR
#   define CMGRCFG_REMOTE_USER_CONTROL                      1
#else
#   define CMGRCFG_REMOTE_USER_CONTROL                      0
#endif

/*
** -- Thread related information --
**
** The following configuration elements can be used to customize the Call Manager
** thread.
**
** Note that it is *NOT* recommended to change those values unless you are well
** aware of the consequences since mocking up with this information may render
** the system useless and non functional.
*/
#undef CMGRCFG_THREAD_PRI
#define CMGRCFG_THREAD_PRI                                 MTA_TASK_DEFAULT

/*
** -- Show CMGR status information --
**
** This enables CMGR internal status information to be displayed to the
** user through the CMGR logging callback.
** 
*/
#undef CMGRCFG_STATUS_SHOW
#define CMGRCFG_STATUS_SHOW                                            1

/*
** -- Firewall control --
**
** This feature allows control over an external to the Call Manager firewall.
** Typically a system wide firewall which the Call Manager needs to be able to
** setup accordingly in order for the calls to succeed.
*/
#undef CMGRCFG_FIREWALL_CONTROL
#define CMGRCFG_FIREWALL_CONTROL                                              1 


/*
** -- Call Manager feature support.
*/

#define CMGR__FEATURE__AUTOMATIC_CALL_REJECTION
#define CMGR__FEATURE__AUTOMATIC_CALLBACK
#define CMGR__FEATURE__AUTOMATIC_RECALL
#define CMGR__FEATURE__CALL_WAITING
#define CMGR__FEATURE__CLID_DELIVERY
#define CMGR__FEATURE__CLID_SUPPRESSION
#define CMGR__FEATURE__CUSTOMER_ORIGINATED_TRACE
#define CMGR__FEATURE__DO_NOT_DISTURB
#define CMGR__FEATURE__EMERGENCY_CALL
#define CMGR__FEATURE__HOLD_ACTIVATE
#define CMGR__FEATURE__HOOKFLASH_CONTROL
#define CMGR__FEATURE__HOTLINE
#define CMGR__FEATURE__CALL_FORWARD_VARIABLE
#define CMGR__FEATURE__CALL_BARRING

/*
** -- CCTK user configuration --
*/
#define CMGRCFG_MAX_LINE_ASSOCIATIONS            ((CMGRCFG_USER_MAX)*(CMGRCFG_USER_MAX))
#define CMGRCFG_MAX_LINE_FORCED                  CMGRCFG_USER_MAX
#define CMGRCFG_MAX_CCTK                         CMGRCFG_USER_MAX

#undef CMGRCFG_SRTP 
#define CMGRCFG_SRTP                                1

#endif /* __CMGR_CFG_CUSTOM__H__INCLUDED__ */
