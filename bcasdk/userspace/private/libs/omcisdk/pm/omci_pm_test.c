/***********************************************************************
 *
 *  Copyright (c) 2014 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:omcid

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
*      OMCI PM lib test functions implementation.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "laser.h"
#include "omcitest_defs.h"
#include "owsvc_api.h"
#include "owrut_api.h"
#include "omci_pm_priv.h"


/* ---- Private Constants and Types --------------------------------------- */

#define OMCI_TEST_PING_TIMEOUT        30 // unit is second
#define OMCI_TEST_PING_COUNT          4
#define OMCI_TEST_PING_DATA_LEN       32 // ping message size
#define OMCI_TEST_TRACERT_TIMEOUT     60 // unit is second
#define OMCI_TEST_TRACERT_MAX_HOP     15 // max hop

typedef struct
{
    BCM_COMMON_DECLARE_LL_ENTRY();
    UINT16 tcId;
    UINT16 meOid;
    UINT16 meInst;
    UINT8  testType;            /* Pertains to Ping/Traceroute. */
    UINT8  numOfPings;          /* Pertains to Ping test. */
    time_t expireTime;
    SINT32 pid;
} BCM_OMCIPM_TEST_ENTRY, *PBCM_OMCIPM_TEST_ENTRY;


/* ---- Macro API definitions --------------------------------------------- */

#define terminateProcess(_pid) \
{ \
    OwSalActionParams actionParams; \
    actionParams.processParams.pid = (_pid); \
    (void)_owsal_action(OWSAL_ACTION_KILLPROC, &actionParams); \
}


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

static BCM_COMMON_DECLARE_LL(testLL);


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  test_find
*  PURPOSE:   Find a test entry with the given tcId.
*  PARAMETERS:
*      tcId - OMCI message tcId that can be used to identify a test entry.
*  RETURNS:
*     OMCIPM_TEST_ENTRY.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCIPM_TEST_ENTRY* test_find(UINT16 tcId)
{
    BCM_OMCIPM_TEST_ENTRY *entry = BCM_COMMON_LL_GET_HEAD(testLL);

    while (entry != NULL)
    {
        if (entry->tcId == tcId)
        {
            break;
        }

        entry = BCM_COMMON_LL_GET_NEXT(entry);
    }

    return entry;
}

/*****************************************************************************
*  FUNCTION:  test_exist
*  PURPOSE:   Check whether a test entry exists.
*  PARAMETERS:
*      tcId - OMCI message tcId.
*  RETURNS:
*     UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 test_exist(UINT16 tcId)
{
    return ((test_find(tcId) == NULL) ? FALSE : TRUE);
}

/*****************************************************************************
*  FUNCTION:  test_iphost_timeout
*  PURPOSE:   Handle test entry timeout.
*  PARAMETERS:
*      e - pointer to a test entry.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void test_iphost_timeout(BCM_OMCIPM_TEST_ENTRY *e)
{
    OmciIcmpTestResult result = {0};

    omciLog_debug("tcId=%u, meOid=%u, meInst=%u",
      e->tcId, e->meOid, e->meInst);

    result.resultType = OMCI_ICMP_TEST_RESULT_TYPE_TIME_OUT;
    result.icmpEchoRsp.count = 0;

    /* Send the test result. */
    omci_pm_sendTestResult(e->meOid, e->meInst, e->tcId,
      OMCI_TEST_RESULT_TYPE_ICMP, &result);
}

/*****************************************************************************
*  FUNCTION:  test_aniG_timeout
*  PURPOSE:   Handle test entry timeout.
*  PARAMETERS:
*      e - pointer to a test entry.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void test_aniG_timeout(BCM_OMCIPM_TEST_ENTRY *e)
{
    OmciTestResultTypeValueList result = {0};
    RawOpticalTrxData rawTrxData = {0};
    UINT8 count = 0;
    UINT32 vcc = 0;
    SINT32 txDb, rxDb;

    omciLog_debug("tcId=%u, meOid=%u, meInst=%u",
      e->tcId, e->meOid, e->meInst);

    /* Get the raw data. */
    omci_alarm_getOpticalTrxData(&rawTrxData);

    /* Fill the test result. */

    /* Fill vcc, raw unit is 100 uV, convert it to 20mV. */
    vcc = rawTrxData.voltage / 200;
    result.entry[count].type = OMCI_OPTICAL_TEST_RESULT_TYPE_POWER_FEED_VOLTAGE;
    result.entry[count].value = (SINT32)vcc;
    count++;

    /* Fill rxPower, raw unit is 0.1 uW. */
    rxDb = omciUtl_convertPointOneMicroWattsToOmcidB("RX", rawTrxData.rxPower,
      -32768, 32767, 2, 0);
    result.entry[count].type = OMCI_OPTICAL_TEST_RESULT_TYPE_RX_OPTICAL_POWER_DB;
    result.entry[count].value = (SINT32)rxDb;
    count++;

    /* Fill txPower, raw unit is 0.1 uW. */
    txDb = omciUtl_convertPointOneMicroWattsToOmcidB("TX", rawTrxData.txPower,
      -32768, 32767, 2, 0);
    result.entry[count].type = OMCI_OPTICAL_TEST_RESULT_TYPE_TX_OPTICAL_POWER_DB;
    result.entry[count].value = (SINT32)txDb;
    count++;

    /* Fill bias current, raw unit is 2 uA, no conversion. */
    result.entry[count].type = OMCI_OPTICAL_TEST_RESULT_TYPE_LASER_BIAS_CURRENT;
    result.entry[count].value = (SINT32)rawTrxData.biasCurrent;
    count++;

    /* Fill temperature, raw unit is 1/256 C, no conversion. */
    result.entry[count].type = OMCI_OPTICAL_TEST_RESULT_TYPE_TEMPERATURE;
    result.entry[count].value = (SINT32)rawTrxData.temperature;
    count++;

    result.count = count;

    /* Send the test result. */
    omci_pm_sendTestResult(e->meOid, e->meInst, e->tcId,
      OMCI_TEST_RESULT_TYPE_OPTICAL, &result);
}

/*****************************************************************************
*  FUNCTION:  test_timeout
*  PURPOSE:   Handle test entry timeout.
*  PARAMETERS:
*      e - pointer to a test entry.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void test_timeout(BCM_OMCIPM_TEST_ENTRY *e)
{
    switch (e->meOid)
    {
        case MDMOID_IP_HOST_CONFIG_DATA:
            switch (e->testType)
            {
                case OMCI_ICMP_TEST_TYPE_PING:
                case OMCI_ICMP_TEST_TYPE_TRACEROUTE:
                    test_iphost_timeout(e);
                    break;
                default:
                    omciLog_error("Test type %d on oid %u not supported",
                      e->testType, e->meOid);
                    break;
            }
            break;
        case MDMOID_ANI_G:
            test_aniG_timeout(e);
            break;
        case MDMOID_CIRCUIT_PACK:
        case MDMOID_PPTP_POTS_UNI:
        case MDMOID_ONU_G:
        default:
            omciLog_error("OMCI Test on oid %u not supported",
              e->meOid);
            break;
    }
}

/*****************************************************************************
*  FUNCTION:  omci_test_iphost_ping
*  PURPOSE:   Start a test.
*  PARAMETERS:
*      tcId - OMCI message tcId.
*      meOid - ME oid.
*      meInst - ME instance.
*      reqDataP - pointer to test request data.
*  RETURNS:
*      omciMsgResult.
*  NOTES:
*      PM_TODO: support IPv6.
*****************************************************************************/
UINT8 omci_test_iphost_ping(UINT16 tcId, UINT16 meOid, UINT16 meInst,
  OmciIcmpTestReqData *reqDataP)
{
    BCM_OMCIPM_TEST_ENTRY *newEntry = NULL;
    char cmdLine[BUFLEN_256] = {0};
    char host[BUFLEN_16] = {0};
    OwSalActionParams actionParams = {0};
    UINT8 numOfPings;
    int pid = OMCI_INVALID_PID;

    // check duplicated tcId
    if (test_exist(tcId) == TRUE)
    {
        omciLog_error("Duplicated tcId %u. meOid=%u, meInst=%u",
          tcId, meOid, meInst);
        return OMCI_MSG_RESULT_PARM_ERROR;
    }

    numOfPings = (reqDataP->numOfPings == 0) ? OMCI_TEST_PING_COUNT :
      ((reqDataP->numOfPings > OMCI_TEST_ICMPECHO_RSP_MAX_NUM) ?
      OMCI_TEST_ICMPECHO_RSP_MAX_NUM : reqDataP->numOfPings);

    snprintf(host, sizeof(host), "%u.%u.%u.%u",
      reqDataP->targetAddr8[0], reqDataP->targetAddr8[1],
      reqDataP->targetAddr8[2], reqDataP->targetAddr8[3]);

    if (reqDataP->srcIPStrP != NULL)
    {
        snprintf(cmdLine, sizeof(cmdLine), "-q -I %s -x %u -c %d -s %d %s",
          reqDataP->srcIPStrP, tcId,
          numOfPings, OMCI_TEST_PING_DATA_LEN, host);
    }
    else
    {
        snprintf(cmdLine, sizeof(cmdLine), "-q -x %u -c %d -s %d %s", tcId,
          numOfPings, OMCI_TEST_PING_DATA_LEN, host);
    }

    omciLog_debug("tcId=%u, meOid=%u, meInst=%u, ping command string=%s",
      tcId, meOid, meInst, cmdLine);

    actionParams.l3TestParams.cmdP = cmdLine;
    actionParams.l3TestParams.pid = OMCI_INVALID_PID;
    if ((_owsal_action(OWSAL_ACTION_STARTPING,
      &actionParams) != BCMRET_SUCCESS) ||
      (actionParams.l3TestParams.pid == OMCI_INVALID_PID))
    {
        omciLog_error("failed to start PING test.");
        return OMCI_MSG_RESULT_PROC_ERROR;
    }
    else
    {
        pid = actionParams.l3TestParams.pid;
        omciLog_debug("Start PING msg sent, new PING pid=%d", pid);
    }

    // Attempt to allocate entry & test result.
    newEntry = (BCM_OMCIPM_TEST_ENTRY*)omciMem_alloc(
      sizeof(BCM_OMCIPM_TEST_ENTRY));
    if (newEntry == NULL)
    {
        omciLog_error("omciMem_alloc() failed.");
        return OMCI_MSG_RESULT_PROC_ERROR;
    }

    // Setup test rec.
    newEntry->tcId = tcId;
    newEntry->meOid = meOid;
    newEntry->meInst = meInst;
    newEntry->testType = reqDataP->testType;
    newEntry->numOfPings = numOfPings;
    newEntry->pid = pid;
    newEntry->expireTime = time(NULL) + OMCI_TEST_PING_TIMEOUT;

    // Append new test entry to linked-list.
    BCM_COMMON_LL_APPEND(&testLL, newEntry);

    return OMCI_MSG_RESULT_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omci_test_iphost_ping_result
*  PURPOSE:   Handler when receiving a test result.
*  PARAMETERS:
*      msgPtr - pointer to a result message.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_test_iphost_ping_result(OmciPingDataMsgBody *msgPtr)
{
    int i = 0;
    BCM_OMCIPM_TEST_ENTRY *entry = NULL;
    OmciPingDataMsgBody *pingInfo = msgPtr;
    OmciIcmpTestResult result = {0};

    omciLog_debug("Receive IPHost Ping result message tcid=%d result=%d",
      pingInfo->tcid, pingInfo->result);

    //find test entry by tcid
    entry = test_find(pingInfo->tcid);
    if (entry == FALSE)
    {
        omciLog_notice("Can not find tcid %d", pingInfo->tcid);
        return;
    }

    omciLog_debug("Found matched entry meOid=%d meInst=%d",
      entry->meOid, entry->meInst);

    // test successfully
    if (pingInfo->result == CMSRET_SUCCESS)
    {
        result.resultType = OMCI_ICMP_TEST_RESULT_TYPE_ICMP_ECHO_RSP;
        result.icmpEchoRsp.count = entry->numOfPings;
        //fill response time
        for (i = 0; i < entry->numOfPings; i++)
        {
            if (pingInfo->msg.responseTime[i] == 0)
            {
                //reponse timeout
                result.icmpEchoRsp.rspDelay[i] = 0xffff;
            }
            else
            {
                result.icmpEchoRsp.rspDelay[i] = pingInfo->msg.responseTime[i];
            }
        }
    }
    else // test failed
    {
        if (pingInfo->msg.icmpReply[0])
        {
            // unexpected reply
            result.resultType = OMCI_ICMP_TEST_RESULT_TYPE_UNEXPECTED_ICMP;
            result.unexpectedIcmpRsp.dataLen = OMCI_TEST_ICMP_MSG_TRUNCATED_LEN;
            //copy reply packet
            if (memcpy_s(result.unexpectedIcmpRsp.icmpMsg,
              sizeof(result.unexpectedIcmpRsp.icmpMsg),
              pingInfo->msg.icmpReply,
              sizeof(pingInfo->msg.icmpReply)) != 0)
            {
                /* Log an error and continue. */
                omciLog_error("memcpy_s() failed, dsz=%zu, count=%zu",
                  sizeof(result.unexpectedIcmpRsp.icmpMsg),
                  sizeof(pingInfo->msg.icmpReply));
            }
        }
        else
        {
            // timeout
            result.resultType = OMCI_ICMP_TEST_RESULT_TYPE_TIME_OUT;
            result.icmpEchoRsp.count = 0;
        }
    }

    /* Send the test result. */
    omci_pm_sendTestResult(entry->meOid, entry->meInst, entry->tcId,
      OMCI_TEST_RESULT_TYPE_ICMP, &result);

    terminateProcess(entry->pid);

    /* Remove entry from list. */
    BCM_COMMON_LL_REMOVE(&testLL, entry);

    /* Release entry's memory. */
    omciMem_freeAndNullPtr(entry);
}

/*****************************************************************************
*  FUNCTION:  omci_test_iphost_trace_route
*  PURPOSE:   Start a test.
*  PARAMETERS:
*      tcId - OMCI message tcId.
*      meOid - ME oid.
*      meInst - ME instance.
*      testType - test type.
*      ipAddr - pointer to IP address.
*  RETURNS:
*      omciMsgResult.
*  NOTES:
*      PM_TODO: support IPv6.
*****************************************************************************/
UINT8 omci_test_iphost_trace_route(UINT16 tcId, UINT16 meOid, UINT16 meInst,
  UINT8 testType, char *srcIPStrP, UINT8 *ipAddr)
{
    BCM_OMCIPM_TEST_ENTRY *newEntry = NULL;
    char cmdLine[BUFLEN_256] = {0};
    char host[BUFLEN_16] = {0};
    OwSalActionParams actionParams = {0};
    int pid = OMCI_INVALID_PID;

    // check duplicated tcId
    if (test_exist(tcId))
    {
        omciLog_error("Duplicated tcId %u.", tcId);
        return OMCI_MSG_RESULT_PARM_ERROR;
    }

    snprintf(host, sizeof(host), "%u.%u.%u.%u",
      ipAddr[0], ipAddr[1], ipAddr[2], ipAddr[3]);

    //send 1 probe per ttl, wait for 3 seconds per probe
    //specify source ip address of traceroute packet
    if (srcIPStrP != NULL)
    {
        snprintf(cmdLine, sizeof(cmdLine), "-q 1 -w 3 -s %s -m %d -T %u %s",
          srcIPStrP, OMCI_TEST_TRACERT_MAX_HOP, tcId, host);
    }
    else
    {
        snprintf(cmdLine, sizeof(cmdLine), "-q 1 -w 3 -m %d -T %u %s",
          OMCI_TEST_TRACERT_MAX_HOP, tcId, host);
    }

    omciLog_debug("tcId=%u, meOid=%u, meInst=%u, traceroute command string=%s",
      tcId, meOid, meInst, cmdLine);

    actionParams.l3TestParams.cmdP = cmdLine;
    actionParams.l3TestParams.pid = OMCI_INVALID_PID;
    if ((_owsal_action(OWSAL_ACTION_STARTTRACEROUTE,
      &actionParams) != BCMRET_SUCCESS) ||
      (actionParams.l3TestParams.pid == OMCI_INVALID_PID))
    {
        omciLog_error("failed to start Traceroute test.");
        return OMCI_MSG_RESULT_PROC_ERROR;
    }
    else
    {
        pid = actionParams.l3TestParams.pid;
        omciLog_debug("Start Traceroute msg sent, new traceroute pid=%d", pid);
    }

    // Attempt to allocate entry & test result.
    newEntry = (BCM_OMCIPM_TEST_ENTRY*)omciMem_alloc(
      sizeof(BCM_OMCIPM_TEST_ENTRY));
    if (newEntry == NULL)
    {
        omciLog_error("omciMem_alloc() failed.");
        return OMCI_MSG_RESULT_PROC_ERROR;
    }

    // Setup test rec.
    newEntry->tcId = tcId;
    newEntry->meOid = meOid;
    newEntry->meInst = meInst;
    newEntry->testType = testType;
    newEntry->pid = pid;
    newEntry->expireTime = time(NULL) + OMCI_TEST_TRACERT_TIMEOUT;
    // Append new test entry to linked-list.
    BCM_COMMON_LL_APPEND(&testLL, newEntry);

    return OMCI_MSG_RESULT_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omci_test_iphost_trace_route_result
*  PURPOSE:   Handler when receiving a test result.
*  PARAMETERS:
*      msgPtr - pointer to a result message.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_test_iphost_trace_route_result(OmciTracertDataMsgBody *msgPtr)
{
    BCM_OMCIPM_TEST_ENTRY *entry = NULL;
    OmciTracertDataMsgBody *tracertInfo = msgPtr;
    OmciIcmpTestResult result = {0};
    UINT32 idx;

    omciLog_debug("Receive IPHost Traceroute result message tcid=%d result=%d",
      tracertInfo->tcid, tracertInfo->result);

    //find test entry by tcid
    entry = test_find(tracertInfo->tcid);
    if (entry == NULL)
    {
        omciLog_notice("Can not find tcid %d", tracertInfo->tcid);
        return;
    }

    omciLog_debug("Found matched entry meOid=%d meInst=%d",
      entry->meOid, entry->meInst);

    // test successfully
    if (tracertInfo->result == 0x2)
    {
        if (tracertInfo->hops > OMCI_TEST_TRACEROUTE_RSP_MAX_NUM)
        {
            omciLog_error("hops %u unexpected, reduce to max %u",
              tracertInfo->hops, OMCI_TEST_TRACEROUTE_RSP_MAX_NUM);
            tracertInfo->hops = OMCI_TEST_TRACEROUTE_RSP_MAX_NUM;
        }

        /* Time exceeded. */
        result.resultType = OMCI_ICMP_TEST_RESULT_TYPE_ICMP_TIME_EXCEED;
        result.icmpTimeExceedRsp.count = tracertInfo->hops;
        result.icmpTimeExceedRsp.af = AF_INET;
        for (idx = 0; idx < tracertInfo->hops; idx++)
        {
            /* Support IPv4 only for now. Add IPv6 support here when needed. */
            struct sockaddr_in *psin = (struct sockaddr_in*)
              &(result.icmpTimeExceedRsp.neighborIpAddr[idx].addr);
            psin->sin_family = AF_INET;
            psin->sin_addr.s_addr = tracertInfo->msg.neighbour[idx];
        }
    }
    else if (tracertInfo->result == 0x3)
    {
        /* Unexpected reply. */
        result.resultType = OMCI_ICMP_TEST_RESULT_TYPE_UNEXPECTED_ICMP;
        result.unexpectedIcmpRsp.dataLen = OMCI_TEST_ICMP_MSG_TRUNCATED_LEN;
        /* Copy reply packet. */
        if (memcpy_s(result.unexpectedIcmpRsp.icmpMsg,
          sizeof(result.unexpectedIcmpRsp.icmpMsg),
          tracertInfo->msg.icmpReply,
          sizeof(tracertInfo->msg.icmpReply)) != 0)
        {
            /* Log an error and continue. */
            omciLog_error("memcpy_s() failed, dsz=%zu, count=%zu",
              sizeof(result.unexpectedIcmpRsp.icmpMsg),
              sizeof(tracertInfo->msg.icmpReply));
        }
    }
    else
    {
        /* Timeout. */
        result.resultType = OMCI_ICMP_TEST_RESULT_TYPE_TIME_OUT;
        result.icmpEchoRsp.count = 0;
    }

    /* Send the test result. */
    omci_pm_sendTestResult(entry->meOid, entry->meInst, entry->tcId,
      OMCI_TEST_RESULT_TYPE_ICMP, &result);

    terminateProcess(entry->pid);

    /* Remove entry from list. */
    BCM_COMMON_LL_REMOVE(&testLL, entry);

    /* Release entry's memory. */
    omciMem_freeAndNullPtr(entry);
}

/*****************************************************************************
*  FUNCTION:  omci_test_aniG
*  PURPOSE:   Start a test.
*  PARAMETERS:
*      tcId - OMCI message tcId.
*      meOid - ME oid.
*      meInst - ME instance.
*  RETURNS:
*      omciMsgResult.
*  NOTES:
*      Instead of putting the test request in the testLL queue with a timer,
*      and actually starting a test, just fetch the transceiver data from
*      the most recent polling, and construct the Test Result message.
*      Reason: some operators use the interval between OMCI Test Request and
*      Test Result as KPI to evaluate the ONU.
*****************************************************************************/
UINT8 omci_test_aniG(UINT16 tcId, UINT16 meOid, UINT16 meInst)
{
    BCM_OMCIPM_TEST_ENTRY entry = {0};

    entry.tcId = tcId;
    entry.meOid = meOid;
    entry.meInst = meInst;
    entry.expireTime = 0;
    test_aniG_timeout(&entry);

    return OMCI_MSG_RESULT_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omci_poll_test
*  PURPOSE:   Scan the linked list for timed out entries.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_poll_test(void)
{
    BCM_OMCIPM_TEST_ENTRY *entryPtr = NULL;
    BCM_OMCIPM_TEST_ENTRY *nextEntryPtr = NULL;
    time_t currentTime = time(NULL);

    // Get 1st entry (if any).
    entryPtr = BCM_COMMON_LL_GET_HEAD(testLL);

    // Loop until all alarm entries are released as defined by end-of-list.
    while (entryPtr != NULL)
    {
        // Get list's next entry.
        nextEntryPtr = BCM_COMMON_LL_GET_NEXT(entryPtr);

        // check expire time
        if (entryPtr->expireTime <= currentTime)
        {
            omciLog_notice("Test timeout tcid=%d meOid=%d meInst=%d type=%d",
              entryPtr->tcId, entryPtr->meOid, entryPtr->meInst,
              entryPtr->testType);

            // handle test timeout
            test_timeout(entryPtr);

            // Remove entry from list.
            BCM_COMMON_LL_REMOVE(&testLL, entryPtr);

            // Free current entry.
            omciMem_freeAndNullPtr(entryPtr);
        }

        // Setup list's next entry.
        entryPtr = nextEntryPtr;
    }
}

/*****************************************************************************
*  FUNCTION:  omci_test_releaseAll
*  PURPOSE:   Release all test entries.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_test_releaseAll(void)
{
    BCM_OMCIPM_TEST_ENTRY *entryPtr = NULL;
    BCM_OMCIPM_TEST_ENTRY *nextEntryPtr = NULL;

    // Get 1st entry (if any).
    entryPtr = BCM_COMMON_LL_GET_HEAD(testLL);

    // Loop until all alarm entries are released as defined by end-of-list.
    while (entryPtr != NULL)
    {
        // Get list's next entry.
        nextEntryPtr = BCM_COMMON_LL_GET_NEXT(entryPtr);

        // Remove entry from list.
        BCM_COMMON_LL_REMOVE(&testLL, entryPtr);

        // Free current entry.
        omciMem_freeAndNullPtr(entryPtr);

        // Setup list's next entry.
        entryPtr = nextEntryPtr;
    }
}
