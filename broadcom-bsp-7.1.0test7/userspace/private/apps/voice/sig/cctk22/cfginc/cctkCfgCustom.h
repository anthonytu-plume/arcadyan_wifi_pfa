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
*****************************************************************************/

/*****************************************************************************
*
*    Description:
*
*      This file contains the custom configuration headers for cctkCfg.h.
*
*****************************************************************************/

#ifndef __CCTK_CFG_CUSTOM__H__INCLUDED__
#define __CCTK_CFG_CUSTOM__H__INCLUDED__


/* For picking up global configuration information.
*/
#include <voiceCfg.h>

/* --- FEATURES --- */

#undef SIP_CLID_FROM_PAI_SIP_URI
#define SIP_CLID_FROM_PAI_SIP_URI                        1

/*
** -- IPv6 facility --
** This feature allows control over IPv6 support.
**
** If ENABLED,
**   SIP stack:   Run in IPv4/IPv6 hybrid mode.
**   Sending:     Allow sending to remote party with IPv4 or
**                IPv6 IP addresses.
**   Receiving:   Allow listening to IPv4 and IPv6
**                IP addresses, depending on system config.
**
** If DISABLED,
**   SIP stack:   Run in IPv4 mode.
**   Sending:     Allow sending to remote party with IPv4
**                IP addresses only.
**   Receiving:   Allow listening to IPv4 IP addresses only.
*/
#undef CCTKCFG_IPV6
#if VOICE_IPV6_SUPPORT
#   define CCTKCFG_IPV6                                  1
#else
#   define CCTKCFG_IPV6                                  0
#endif


/*
** -- TLS facility --
** This feature allows control over TLS transport support.
*/
#undef CCTKCFG_TLS
#ifdef BRCM_SIP_TLS_SUPPORT
#   define CCTKCFG_TLS                                   1
#else
#   define CCTKCFG_TLS                                   0
#endif


/*
** -- Telephone call facility --
** This feature allows control over telephone call facility,
** including both Tel-URI and electronic numbering (ENUM) service.
** CCTKCFG_TEL_URI_MODE must be defined with one of the following:
** - CCTKCFG_TEL_DISABLED
**    Both Tel-URI and ENUM supports are disabled.
** - CCTKCFG_TEL_ALL
**    Tel-URI is enabled with ENUM service.
** - CCTKCFG_TEL_WITHOUT_ENUM
**    Tel-URI is enabled without ENUM service.
*/
#undef CCTKCFG_TEL_MODE
#define CCTKCFG_TEL_MODE                                 CCTKCFG_TEL_ALL


/*
** -- Session Timer facility --
** This feature allows control over the session timer facility
** defined in RFC4028.
*/
#undef CCTKCFG_SESSION_TIMER
#define CCTKCFG_SESSION_TIMER                            1


/*
** -- Privacy facility --
** This feature allows control over the SIP privacy facility
** defined in RFC3323 and RFC3324.
*/
#undef CCTKCFG_PRIVACY
#define CCTKCFG_PRIVACY                                  1


/*
** -- Network Asserted Identity facility --
** This feature allows control over the network-asserted identity facility
** defined in RFC3325.
*/
#undef CCTKCFG_NETWORK_ASSERTED_ID
#define CCTKCFG_NETWORK_ASSERTED_ID                      1


/*
** -- Memory Monitoring facility --
** This feature allows control over memory usage monitoring.
**
** Note: This can only be enabled if CCTKCFG_DEBUG is enabled.
*/
#undef CCTKCFG_MEMORY_MONITORING
#define CCTKCFG_MEMORY_MONITORING                        0


/*
** -- Debug facility --
** This feature allows control over the CCTK's debug facility.
** Enabling this facility MUST enable CCTKCFG_ASSERT_MODE.
**
** Note: always enable this in order to see the full CCTK trace content.
**       This define also affects memory monitoring.
*/
#undef CCTKCFG_DEBUG
#define CCTKCFG_DEBUG                                    1



/*
** -- Application Status facility --
** This feature allows control over the ability for the publishing
** dynamic application information via the log system.
*/
#undef CCTKCFG_APPLICATION_STATUS
#define CCTKCFG_APPLICATION_STATUS                       1


/*
** -- Proxy Failover facility --
** This feature allows control on failover mechanism when a proxy cannot
** be reached for a given SIP request.
*/
#   undef CCTKCFG_PROXY_FAILOVER
#   define CCTKCFG_PROXY_FAILOVER                        1


/*
** -- Keep Alive facility --
** This feature allows control over signaling keep alive.
*/
#undef CCTKCFG_KEEP_ALIVE
#if DSLX_SIG_KA
#   define CCTKCFG_KEEP_ALIVE                            1
#else
#   define CCTKCFG_KEEP_ALIVE                            0
#endif

/*
** -- Remote User Control Facility --
** This feature allows remote user to REGISTER and be controlled via the local
** CCTK application.  The CCTK plays a proxy role in this case for those users.
*/
#undef CCTKCFG_REMOTE_USER_CONTROL
#if DSLX_SIP_REMOTE_USR
#   define CCTKCFG_REMOTE_USER_CONTROL                      1
#else
#   define CCTKCFG_REMOTE_USER_CONTROL                      0
#endif

/*
** -- GRUU Support --
** This feature is not fully supported currently and therefore disabled by default.
*/
#undef CCTKCFG_GRUU_SUPPORT
#if DSLX_SIP_GRUU_SUPPORT
#   define CCTKCFG_GRUU_SUPPORT                      1
#else
#   define CCTKCFG_GRUU_SUPPORT                      0
#endif


/*
** -- ICE-LITE Support --
*/
#undef CCTKCFG_ICE_LITE_SUPPORT
#if VOICE_CFG_ICE_LITE_SUPPORT
#   define CCTKCFG_ICE_LITE_SUPPORT                  1
#else
#   define CCTKCFG_ICE_LITE_SUPPORT                  0
#endif

/*
** -- Enable different hold method
*/
#undef CCTKCFG_MULTI_HOLD_METHOD
#define CCTKCFG_MULTI_HOLD_METHOD                        1

/*
** -- Assert facility --
** This feature allows control over the assert facility.
** CCTKCFG_ASSERT_MODE must be defined with one of the following:
** - CCTKCFG_ASSERT_DISABLED
**    Asserts are disabled.
** - CCTKCFG_ASSERT_ALL
**    Asserts are enabled in both CCTK and the SIP stack.
** - CCTKCFG_ASSERT_CCTK
**    Asserts are enabled in CCTK only. Asserts in the SIP stack are disabled.
*/
#undef CCTKCFG_ASSERT_MODE
#if CXC_SIP_DBG
#   define CCTKCFG_ASSERT_MODE                           CCTKCFG_ASSERT_ALL
#else
#   define CCTKCFG_ASSERT_MODE                           CCTKCFG_ASSERT_CCTK
#endif


/*
** -- Tracing facility --
** This feature allows control over the tracing facility.
** CCTKCFG_TRACE_MODE must be defined with one of the following:
** - CCTKCFG_TRACE_DISABLED
**    Tracing is disabled.
** - CCTKCFG_TRACE_ALL
**    Tracing is enabled in both CCTK and the SIP stack.
** - CCTKCFG_TRACE_CCTK
**    Tracing is enabled in CCTK only. Tracing in the SIP stack is disabled.
*/
#undef CCTKCFG_TRACE_MODE
#define CCTKCFG_TRACE_MODE                            CCTKCFG_TRACE_ALL

/*
** -- Video SDP Negotiation facility --
** This feature allows control over the support of video
** SDP offer/answer negotiation
*/
#undef CCTKCFG_VIDEO
#define CCTKCFG_VIDEO                                    0


/* --- CONSTANTS --- */

/*
** -- Maximum number of host addresses
** This value limits the maximum number of configured host addresses.
** MUST be at least 1.
*/
#undef CCTKCFG_MAX_HOSTADDR
#define CCTKCFG_MAX_HOSTADDR                             2


/*
** -- Maximum number of access networks
** This value limits the maximum number of accessible network for a given
** network interface address. MUST be at least 1.
*/
#undef CCTKCFG_MAX_ACCESSNET
#define CCTKCFG_MAX_ACCESSNET                            2


/*
** -- Maximum number of outbound proxies
** This value limits the maximum number of configured outbound proxies.
** MUST be at least 1.
*/
#undef CCTKCFG_MAX_OBPROXY
#define CCTKCFG_MAX_OBPROXY                              1


/*
** -- Maximum number of realms for authentication per user
** This value limits the maximum number of realms for authentication.
** MUST be at least 1.
*/
#undef CCTKCFG_MAX_REALM
#define CCTKCFG_MAX_REALM                                2


/*
** -- Maximum size of an address list
** This value limits the maximum size of an address list.
** MUST be at least 1.
*/
#undef CCTKCFG_MAX_ADDRLST
#define CCTKCFG_MAX_ADDRLST                              2


/*
** -- Maximum size of a generic header list
** This value limits the maximum size of a generic header list.
** MUST be at least 1.
*/
#undef CCTKCFG_MAX_GENHDRLST
#define CCTKCFG_MAX_GENHDRLST                            2


/*
** -- Maximum size of a profile configuration list
** This value limits the maximum size of a profile configuration list.
** MUST be at least 1.
*/
#undef CCTKCFG_MAX_PROFCFGLST
#define CCTKCFG_MAX_PROFCFGLST                           3


/*
** -- Maximum number of CCTK users
** This value limits the maximum number of CCTK users.
** MUST be at least 1.
*/
#undef CCTKCFG_MAX_USR
#define CCTKCFG_MAX_USR           VOICE_MAX_PHYS_ENDPT


/*
** -- Maximum number of calls
** This value limits the maximum number of simultaneous calls.
** MUST be at least 1.
*/
#undef CCTKCFG_MAX_CALL
#define CCTKCFG_MAX_CALL           ( VOICE_MAX_CNX + (2 * VOICE_MAX_PHYS_ENDPT) )


/*
** -- Maximum number of calls per user
** This value limits the maximum number of calls per user.
** MUST be equal to CMGRCFG_MAX_CALLS_PER_USER
**
** Value of 5 is used because of 1-to-many FxS mode, plus one is needed for the operation of server-based
**  conferencing (ReferServer mode).  In this feature/mode, conference legs are placed on hold and a call
**  to the server is initiated. This conference call requires a 3 simultaneous connections per user and per
**  terminal.  However, only one conference call is allowed at a time.
*/
#undef CCTKCFG_MAX_CALLS_PER_USER
#define CCTKCFG_MAX_CALLS_PER_USER                       5

/*
** -- Maximum number of event subscriptions
** This value limits the maximum number of simultaneous event subscriptions.
** MUST be at least 1.
*/
#undef CCTKCFG_MAX_EVT
#define CCTKCFG_MAX_EVT                                  ( VOICE_MAX_PHYS_ENDPT * 10 )


/*
** -- Maximum number of notifications
** This value limits the maximum number of simultaneous notifications.
** Notifications are for sending or receiving information not associated
** with a call or a subscription.
** MUST be at least 1.
*/
#undef CCTKCFG_MAX_NOT
#define CCTKCFG_MAX_NOT                                  ( 2 * VOICE_MAX_PHYS_ENDPT * 4 )


/*
** -- Maximum number of CCTK call data records
** This value limits the maximum number of CCTK call data records shared
** amongst all users.
** MUST be at least CCTKCFG_MAX_USR, in practical terms, this value should
** be a factor of CCTKCFG_MAX_USR such that each user is treated equally and
** there is no wasted resource.
*/
#undef CCTKCFG_MAX_CDR
#define CCTKCFG_MAX_CDR                                  ( CCTKCFG_MAX_USR * 10 )


/*
** -- Maximum number of audio codecs
** This value limited tha maximum number of audio codecs.
** MUST be at least 1.
** We are setting it to 6 codecs plus 2 PCMU/PCMA
*/
#undef CCTKCFG_MAX_AUDIO_CODEC
#define CCTKCFG_MAX_AUDIO_CODEC                          6+2


/*
** -- Maximum number of alert information
** This value limits the maximum number of alert information the call can
** deal with at once.  Alert information is provided by the SIP Alert-Info
** header and is used to direct the local signaling to the alerted user.
** MUST be at least 1.
*/
#undef CCTKCFG_MAX_ALERT_INFO
#define CCTKCFG_MAX_ALERT_INFO                           4


/*
** -- The size (depth) of the resource state history.
** This value defines the number of state (including current and
** passed) that a resource keeps track of.
** MUST be at least 2.
*/
#undef CCTKCFG_RES_STATE_DEPTH
#define CCTKCFG_RES_STATE_DEPTH                          4


/*
** -- The size (depth) of the resource event history.
** This value defines the number of event (including current and
** passed) that a resource keeps track of.
** MUST be at least 2.
*/
#undef CCTKCFG_RES_EVENT_DEPTH
#define CCTKCFG_RES_EVENT_DEPTH                          8


/*
** -- The size (depth) of the resource finite state machine history.
** This value defines the number of finite state machine (including current and
** passed) that a resource keeps track of.
** MUST be at least 2.
*/
#undef CCTKCFG_RES_FSM_DEPTH
#define CCTKCFG_RES_FSM_DEPTH                            4

#undef CCTKCFG_MESSAGE_PASS_THROUGH
#define CCTKCFG_MESSAGE_PASS_THROUGH                     1

/*
** -- Enable CACHING of DNS responses in the stack
*/
#undef CCTKCFG_RESOLVER_CACHE_ENABLE
#define CCTKCFG_RESOLVER_CACHE_ENABLE                    1

/*
** -- Enable random RTP and RTCP port generation
*/
#undef CCTKCFG_RANDOM_PORTS
#define CCTKCFG_RANDOM_PORTS                             1 

/*
** -- Enable SRTP support
*/
#undef CCTKCFG_SRTP
#define CCTKCFG_SRTP                                     1

/*
** -- Maximum number of supported crypto suite
** This value limits the maximum number of crypto suites.
** MUST be at least 1.
*/
#undef CCTKCFG_MAX_CRYPTO
#define CCTKCFG_MAX_CRYPTO                               2

#undef CCTKCFG_MAX_CRYPTO_SESPARM
#define CCTKCFG_MAX_CRYPTO_SESPARM                       2

/* Specify the value to include in CCTKCNXCFG when one wants to use the 
 * default values in CCTK. The default values are CFGENGINE_MIN_CNX (5), 
 * CFGENGINE_MAX_CNX (10) and CFGENGINE_MAX_CNX_IDLE_TIME (64).
 * If the values in CCTKCNXCFG are not CCTKCFG_DEFAULT_CNX_CFG, then those
 * values will be used. For example if uMinCnx is set to 4, the value of 4
 * will be assigned instead of the default value of 5.
 * Use a large value non-zero value not used by cctk to force the use of
 * specific cable values.
*/
#undef CCTKCFG_DEFAULT_CNX_CFG
#define CCTKCFG_DEFAULT_CNX_CFG                         0x7fffffff

/*
** -- Maximum number of transport address
** This value limits the maximum number of transport address.
** MUST be at least 1.
** When EDVA is dual stack, 2 transport address is needed.  
** One for IPv4 and One for IPv6.
*/
#undef CCTKCFG_MAX_TRANSPORT_ADDRESS
#define CCTKCFG_MAX_TRANSPORT_ADDRESS    1 //CHECK!!! GLOBAL_CFG_MAX_RTP_STREAM_PER_CNX

/*
** -- Maximum number of backup and recovery targets stored in NsBr component
**    (for SIP failover).  In DLM (DNS lookup mode) mode, if DNS response
**    contains more than CCTKCFG_MAX_BACKUP_RECOVERY_ITEMS IP addresses, the
**    extra targets are discarded.
*/
#undef CCTKCFG_MAX_BACKUP_RECOVERY_ITEMS
#define CCTKCFG_MAX_BACKUP_RECOVERY_ITEMS                4

/*
** -- Maximum number of targets for SIP OPTIONS ping feature.
**    This will be the MAX of CCTKCFG_MAX_ADDRLST and
**    CCTKCFG_MAX_BACKUP_RECOVERY_ITEMS.
*/
#undef CCTKCFG_MAX_SIP_OPTIONS_TARGETS
#if CCTKCFG_MAX_BACKUP_RECOVERY_ITEMS > CCTKCFG_MAX_ADDRLST
#define CCTKCFG_MAX_SIP_OPTIONS_TARGETS                  CCTKCFG_MAX_BACKUP_RECOVERY_ITEMS
#else
#define CCTKCFG_MAX_SIP_OPTIONS_TARGETS                  CCTKCFG_MAX_ADDRLST
#endif

#undef CCTKCFG_RED
#define CCTKCFG_RED                                      1

/*
** -- Set proper Thread priorities and scheduling policies for Our implementation.
**    Sip stack currently uses eNORMAL priority for all threads, therefore since 
**    we run the callmanager at mediumhigh ( 75 ) priority we map the sip stacks  
**    eNORMAL priority to mediumhigh ( 75 ) as well
*/
#undef MXD_astPOSIX_THREAD_SCHEDULING_INFO
#define MXD_astPOSIX_THREAD_SCHEDULING_INFO     \
   {                                            \
       {SCHED_RR, 0}, /*eLOWEST  - Lowest     */        \
       {SCHED_RR, 25},/*eLOW     - Low        */        \
       {SCHED_RR, 75},/*eNORMAL  - Mediumhigh */        \
       {SCHED_RR, 75},/*eHIGH    - Mediumhigh */        \
       {SCHED_RR, 99},/*eHIGHEST - High       */        \
   };

#endif /* __CCTK_CFG_CUSTOM__H__INCLUDED__ */
