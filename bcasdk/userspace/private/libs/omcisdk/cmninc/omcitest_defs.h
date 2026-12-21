/***********************************************************************
 *
 *  Copyright (c) 2021 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2021:proprietary:omcid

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
*      OMCI Test definitions. Reference: G.988 clause A.2.39 and A.3.39.
*
*****************************************************************************/

#ifndef _OMCITEST_DEFS_H_
#define _OMCITEST_DEFS_H_


/* ---- Include Files ----------------------------------------------------- */

#include <net/if.h>
#include <netinet/in.h>
#include "omcisdk_dts.h"
#include "omci_msg.h"
#include "omciattr_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

#define OMCI_TEST_TRACEROUTE_RSP_MAX_NUM        4
#define OMCI_TEST_ICMPECHO_RSP_MAX_NUM          7       /* Clause A.3.21.2. */
#define OMCI_TEST_ICMP_MSG_TRUNCATED_LEN        OMCI_ICMP_MSG_LEN
#define OMCI_TEST_RESULT_LIST_MAX_NUM           14

typedef enum
{
    OMCI_TEST_RESULT_TYPE_SELF_TEST,
    OMCI_TEST_RESULT_TYPE_VENDOR_SPECIFIC,
    OMCI_TEST_RESULT_TYPE_POTS,
    OMCI_TEST_RESULT_TYPE_ICMP,
    OMCI_TEST_RESULT_TYPE_OPTICAL,
    OMCI_TEST_RESULT_TYPE_DOT1AG_LOOPBACK,
    OMCI_TEST_RESULT_TYPE_DOT1AG_LINKTRACE
} OmciTestResultType;

typedef enum
{
    OMCI_SELF_TEST_RESULT_FAILED = 0,
    OMCI_SELF_TEST_RESULT_PASSED = 1,
    OMCI_SELF_TEST_RESULT_NOT_COMPLETED = 2
} OmciSelfTestResult;

typedef enum
{
    OMCI_OPTICAL_TEST_RESULT_TYPE_POWER_FEED_VOLTAGE = 1,
    OMCI_OPTICAL_TEST_RESULT_TYPE_LOW_VOLTAGE = 2,
    OMCI_OPTICAL_TEST_RESULT_TYPE_RX_OPTICAL_POWER_DB = 3,
    OMCI_OPTICAL_TEST_RESULT_TYPE_RX_OPTICAL_POWER_W = 4,
    OMCI_OPTICAL_TEST_RESULT_TYPE_TX_OPTICAL_POWER_DB = 5,
    OMCI_OPTICAL_TEST_RESULT_TYPE_TX_OPTICAL_POWER_W = 6,
    OMCI_OPTICAL_TEST_RESULT_TYPE_VIDEO_LEVEL_DB = 7,
    OMCI_OPTICAL_TEST_RESULT_TYPE_VIDEO_LEVEL_V = 8,
    OMCI_OPTICAL_TEST_RESULT_TYPE_LASER_BIAS_CURRENT = 9,
    OMCI_OPTICAL_TEST_RESULT_TYPE_RX_VOICE_SIGNAL_Q = 10,
    OMCI_OPTICAL_TEST_RESULT_TYPE_SNR = 11,
    OMCI_OPTICAL_TEST_RESULT_TYPE_TEMPERATURE = 12
} OmciOpticalTestResultType;

typedef struct
{
    UINT8 type;
    SINT32 value;
} OmciTestResultTypeValue;

typedef struct
{
    UINT8 count;
    OmciTestResultTypeValue entry[OMCI_TEST_RESULT_LIST_MAX_NUM];
} OmciTestResultTypeValueList;

typedef enum
{
    OMCI_ICMP_TEST_TYPE_PING = 1,
    OMCI_ICMP_TEST_TYPE_TRACEROUTE = 2,
    OMCI_ICMP_TEST_TYPE_EXTPING = 3
} OmciIcmpTestType;

typedef struct
{
    UINT8 testType;
    UINT8 numOfPings;
    UBOOL8 isIpv4;
    UINT8 targetAddr8[OMCI_IPV6_ADDR_LEN]; /* For both v4 and v6. */
    char *srcIPStrP;
    char *targetNameP;
} OmciIcmpTestReqData;

typedef enum
{
    OMCI_ICMP_TEST_RESULT_TYPE_TIME_OUT = 0,
    OMCI_ICMP_TEST_RESULT_TYPE_ICMP_ECHO_RSP = 1,
    OMCI_ICMP_TEST_RESULT_TYPE_ICMP_TIME_EXCEED = 2,
    OMCI_ICMP_TEST_RESULT_TYPE_UNEXPECTED_ICMP = 3,
    OMCI_ICMP_TEST_RESULT_TYPE_NOT_RESOLVED = 4
} OmciIcmpTestResultType;

typedef union OmciSockAddr
{
    struct sockaddr_in  addr;
    struct sockaddr_in6 addr6;
} OmciSockAddr;

typedef struct
{
    struct sockaddr targetIpAddr;
    UINT8 count;
    UINT16 rspDelay[OMCI_TEST_ICMPECHO_RSP_MAX_NUM];
} OmciIcmpEchoRsp;

typedef struct
{
    UINT8 count;
    UINT8 af; /* AF_INET or AF_INET6. */
    OmciSockAddr neighborIpAddr[OMCI_TEST_TRACEROUTE_RSP_MAX_NUM];
} OmciIcmpTimeExceedRsp;

typedef struct
{
    UINT8 dataLen;
    UINT8 icmpMsg[OMCI_TEST_ICMP_MSG_TRUNCATED_LEN];
} OmciUnexpectedIcmpRsp;

typedef struct
{
    OmciIcmpTestResultType resultType;
    union
    {
        OmciIcmpEchoRsp icmpEchoRsp;
        OmciIcmpTimeExceedRsp icmpTimeExceedRsp;
        OmciUnexpectedIcmpRsp unexpectedIcmpRsp;
    };
} OmciIcmpTestResult;


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCITEST_DEF_H_ */
