/*
<:copyright-BRCM:2013:proprietary:standard

   Copyright (c) 2013 Broadcom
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
*/

#include <stdio.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <pthread.h>
#include <netinet/in.h>
#include <netdb.h>
#include <sys/time.h>
#include <time.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>

#include "genutil_bcmstdlib_s.h"

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "mdm_validstrings.h"
#include "cms_msg.h"
#include "cms_util.h"
#include "cms_log.h"
#endif

#if defined(CC_SPEEDSVC_OFFLOAD)
#include "spdsvc_api.h"
#endif

#if defined(CC_BRCM_CPE)
#include <net/if.h>
#include "bcm_net.h"
#endif

#define SPEEDSVC_VERSION   "1.2"
#define VERSION_STR_SIZE   8

#define BUFFSIZE           2048
#define MAXPENDING         5    /* Max connection requests */
#define SOCKET_TIMEOUT_SEC 1    // timeout interval, in seconds
#define SOCKET_TIMEOUT_MAX 60   // maximum number of timeouts
#define SESSION_ID         1
#define UDPRCV_MAXERROR    100

#define CMDSIZE            32

#define CMD_VERSION        "Speed_Service"
#define CMD_DATA           "DATA"
#define CMD_DATA_ACK       "DATA_ACK"
#define CMD_REDIRECT       "REDIRECT"
#define CMD_SPEED          "SPEED"
#define CMD_SPEED_ACK      "SPEED_ACK"
#define CMD_TRAIN          "TRAIN"
#define CMD_TRAIN_ACK      "TRAIN_ACK"
#define CMD_PREPARE        "PREPARE"
#define CMD_PREPARE_ACK    "PREPARE_ACK"
#define CMD_START          "START"
#define CMD_START_ACK      "START_ACK"
#define CMD_READY          "READY"
#define CMD_READY_ACK      "READY_ACK"
#define CMD_LATENCY        "LATENCY"
#define CMD_LATENCY_ACK    "LATENCY_ACK"
#define CMD_END            "END"
#define CMD_END_ACK        "END_ACK"
#define CMD_STREAM         "STREAM........." // Must be 15 characters

#define CMD_VERSION_FMT       CMD_VERSION " %7s\n"
#define CMD_DATA_FMT          CMD_DATA " %7s\n"
#define CMD_DATA_ACK_FMT      CMD_DATA_ACK " %1024s %u\n"
#define CMD_REDIRECT_FMT      CMD_REDIRECT " %1024s %u\n"
#define CMD_SPEED_FMT         CMD_SPEED "\n"
#define CMD_SPEED_ACK_FMT     CMD_SPEED_ACK " %u\n"
#define CMD_TRAIN_FMT         CMD_TRAIN "\n"
#define CMD_TRAIN_ACK_FMT     CMD_TRAIN_ACK " %u\n"
#define CMD_PREPARE_FMT       CMD_PREPARE " %u %u %u %u %u %u\n" // sessionId, mode, packets, length, kbps, msec
#define CMD_PREPARE_ACK_FMT   CMD_PREPARE_ACK "\n"
#define CMD_START_FMT_1_0     CMD_START " %u\n" // sessionId
#define CMD_START_FMT         CMD_START " %u %u %u\n" // sessionId, overhead, packets
#define CMD_START_ACK_FMT     CMD_START_ACK "\n"
#define CMD_READY_FMT         CMD_READY " %u\n" // sessionId
#define CMD_READY_ACK_FMT_1_0 CMD_READY_ACK " %u %u %u\n" // sessionId, packets, bytes
#define CMD_READY_ACK_FMT     CMD_READY_ACK " %u %u %u %u\n" // sessionId, packets, bytes, rxTimeUsec
#define CMD_LATENCY_FMT       CMD_LATENCY " %16llu\n" // client time stamp
#define CMD_LATENCY_ACK_FMT   CMD_LATENCY_ACK " %16llu %u\n" // client time stamp, running flag
#define CMD_END_FMT_1_0       CMD_END " %u, %u, %u, %u, %u, %u, %u, %u\n" /* sessionId, kbps, loss, avgLatency,
                                                                             rxPackets, rxBytes, txLatency, rxLatency */
#define CMD_END_FMT           CMD_END " %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u\n" /* sessionId, kbps, loss, avgLatency,
                                                                                             rxPackets, rxBytes, txLatency, rxLatency,
                                                                                             rxKbps, rxTimeUsec, overhead,
                                                                                             payloadKbps */
#define CMD_END_ACK_FMT       CMD_END_ACK " %u\n" // sessionId

#define CMD_PADDING           '*'

#define PACKET_LENGTH_MIN           32
#define PACKET_LENGTH_MAX           1472
#define PACKET6_LENGTH_MAX          1452

#define SPDSVC_DEFAULT_TCP_PORT     "50000"
#define SPDSVC_DEFAULT_UDP_PORT     "0"

#define LATENCY_INTERVAL_MSEC       100 // ms

#define LATENCY_TOLERANCE(_latency, _tolerance) ( (_latency) + (((_latency) * (_tolerance)) / 100) )

#define PAYLOAD_OFFSET_32_PACKETS   (0 + 4)  // includes CMD_STREAM size
#define PAYLOAD_OFFSET_32_KBPS      (1 + 4)
#define PAYLOAD_OFFSET_32_MSEC      (2 + 4)
#define PAYLOAD_OFFSET_32_SEQNBR    (3 + 4)

#define __print(fmt, arg...) fprintf(stdout, fmt, ##arg)
#define __error(fmt, arg...) fprintf(stderr, "ERROR[%s, %d]: " fmt, __FUNCTION__, __LINE__, ##arg)
#define __info(fmt, arg...) __print(fmt, ##arg)

//#define CC_SPEEDSVC_DEBUG

#if defined(CC_SPEEDSVC_DEBUG)
//#define __debug(fmt, arg...) __print("%s, %d: " fmt, __FUNCTION__, __LINE__, ##arg)
#define __debug(fmt, arg...) __print(fmt, ##arg)
#define __debugBuffer(buffer_p, length) __dumpBuffer(buffer_p, length)
#else
#define __debug(fmt, arg...)
#define __debugBuffer(buffer_p, length)
#endif

#define	max(a,b)	((a) > (b) ? (a) : (b))
#define	min(a,b)	((a) < (b) ? (a) : (b))

typedef enum {
    TEST_MODE_SEND_US=0,
    TEST_MODE_SEND_DS,
    TEST_MODE_BW_US,
    TEST_MODE_BW_DS,
    TEST_MODE_MAX,
} testMode_t;

typedef struct {
    uint32_t major;
    uint32_t minor;
    uint32_t id;
} speedSvcVersion_t;

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)

// Intermediate data and final results of speedservice run.
// Triggered by CMS_MSG_SPDSVC_DIAG_EVENT.  Read by websockd.
// Must be sync'd with wsd_spdsvc.c
#define SPDSVC_EVENT_FILE "/tmp/spdsvcEvent"

// The final results of speedservice run.
// Triggered by CMS_MSG_SPDSVC_DIAG_COMPLETE.  Read by ssk/diag_ssk.
// Must be sync'd with rut_spdsvc.h.
#define SPDSVC_RESULT_FILE "/tmp/spdsvcResult"

static int isFromCMS = 0;        // app started by RCL/RUT func in CMS mode
static int isFromBDK = 0;        // app started by RCL/RUT func in BDK mode
static void *msgHandle = NULL;   // null means CMS msg bus was not initialized, don't send any updates to ssk and websockd.

static void __initCMSorBDK(char **argv);
static void __cleanupCMSorBDK(void);
static void writeResultToFile(const char *filename);
static void __sendCmsEvent(CmsMsgType type, CmsEntityId dst);

#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */

#if defined(CONFIG_BRCM_OPENWRT)
static int __sendUbusEvent();
#endif /* defined(CONFIG_BRCM_OPENWRT) */

static char buffer_g[BUFFSIZE];

static int offload_g = 0;

static speedSvcVersion_t myVersion_g;
static void __die(char *message);

static void __dumpBuffer(uint8_t *buffer_p, uint32_t length)
{
    int i;

    __print("addr 0x%p, length %u\n", buffer_p, length);

    __print("%04X : ", 0);

    for(i=0; i<length; ++i)
    {
        if((i != 0) && ((i % 16) == 0))
        {
            __print("\n%04X : ", i);
        }
        __print("%02X ", *(buffer_p + i));
    }

    __print("\n");
}

#if defined(CC_SPEEDSVC_OFFLOAD)
static int spdsvc_g = 0;

static void __spdsvc_enable(spdsvc_config_t *config_p)
{
    if(spdsvc_enable(config_p))
    {
        __die("spdsvc_enable");
    }
    spdsvc_g = 1;
}

static void __spdsvc_disable()
{
    spdsvc_config_t config = {};

    if(!spdsvc_g)
    {
        return;
    }

    spdsvc_g = 0;
    if(spdsvc_disable(&config))
    {
        __die("spdsvc_disable");
    }
}
#endif

static void __die(char *message)
{
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    /**/
    if (isFromCMS || isFromBDK)
    {
        writeResultToFile(SPDSVC_RESULT_FILE);
        __sendCmsEvent(CMS_MSG_SPDSVC_DIAG_COMPLETE, EID_SSK);
#ifdef SUPPORT_WEB_SOCKETS
        writeResultToFile(SPDSVC_EVENT_FILE);
        __sendCmsEvent(CMS_MSG_SPDSVC_DIAG_EVENT, EID_WEBSOCKD);
#endif  /* WEBSOCKET */
        __cleanupCMSorBDK();
    }
#if defined(CONFIG_BRCM_OPENWRT) && defined(SUPPORT_WEB_SOCKETS)
    /* In Openwrt, websockd use speedsvc cmdline directly not from MDM RCL */
    else
    {
        writeResultToFile(SPDSVC_RESULT_FILE);
        writeResultToFile(SPDSVC_EVENT_FILE);
        __sendUbusEvent();
    }
#endif  /* CONFIG_BRCM_OPENWRT */
#endif  /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */
#if defined(CC_SPEEDSVC_OFFLOAD)
    __spdsvc_disable();
#endif
    if (message != NULL)
    {
        perror(message);
        exit(1);
    }
    else
        exit(0);
}

static void showUsage(char *program)
{
    fprintf(stderr, "\nBroadcom Speed Service %s (" __DATE__ ", " __TIME__ ")\n", SPEEDSVC_VERSION);
    fprintf(stderr, "\nUsage:\n");
    fprintf(stderr, "\t%s <client/client-sw> send <us/ds> <server_ip> <tcp_port> <duration_msec> <packet_length> <kbps>\n\n", program);
    fprintf(stderr, "\t%s <client/client-sw> bw <us/ds> <server_ip> <tcp_port> <duration_msec> <packet_length> <max_kbps> ...\n", program);
    fprintf(stderr, "\t\tdualrate <sust_rate_duration_msec> <sust_rate_threshold_pct> <peak_rate_factor> <peak_rate_max_steps> <loss_percentage> <peak_rate_latency_tolerance_pct (optional)>\n");
    fprintf(stderr, "\t\tramp <max_steps> <loss_percentage> <latency_tolerance_pct (optional)>\n");
    fprintf(stderr, "\t\tbin <max_steps> <loss_percentage> <latency_tolerance_pct (optional)>\n");
    fprintf(stderr, "\t\tfast <max_steps> <loss_percentage>\n");
    fprintf(stderr, "\t\trxrate\n\n");
    fprintf(stderr, "\t%s <server/server-sw> <tcp_port> <udp_port (0 for any port)> <lock_file (optional)>\n\n", program);
    fprintf(stderr, "Note:\n\tMaximum packet_length - 1472 bytes (IPv4) 1452 bytes (IPv6)\n");

    __die(NULL);
}

static inline uint32_t __versionId(uint32_t major, uint32_t minor)
{
    return (major * 1000) + minor;
}

static void __getVersion(char *versionString, speedSvcVersion_t *version_p)
{
    if(sscanf(versionString, "%u.%u", &version_p->major, &version_p->minor) < 2)
    {
        __die("__getVersion");
    }

    version_p->id = __versionId(version_p->major, version_p->minor);
}

static int __recvMessage(int sockfd, char *buffer, size_t len)
{
    while(1)
    {
        int bytes;

        bytes = recv(sockfd, buffer, len - 1, 0);

        if(bytes == 0)
        {
            __debug("TCP Connection closed by peer\n");

            break;
        }
        else if(bytes < 1)
        {
            __error("TCP recv Timeout\n");

            break;
        }

        if(buffer[bytes-1] == '\n')
        {
            /* Make it a NULL terminated string */

            buffer[bytes] = '\0';

            return bytes;
        }
    }

    return -1;
}

static void __getCommand(char *buffer, char *cmd)
{
    if(sscanf(buffer, "%31s", cmd) != 1)
    {
        __dumpBuffer((uint8_t *)buffer, CMDSIZE);

        __die("Invalid Message Format");
    }
}

static int __getAddr(char *ip, struct sockaddr_storage *addr)
{
    struct addrinfo *res = NULL, hints = {.ai_family = AF_UNSPEC, .ai_flags = AI_NUMERICHOST};

    if(getaddrinfo(ip, NULL, &hints, &res) < 0 || !res)
    {
        return -1;
    }

    memset(addr, 0, sizeof(*addr));              /* Clear struct */
    addr->ss_family = res->ai_family;            /* IP/IPv6 */
    memcpy(addr, res->ai_addr, res->ai_addrlen); /* Copy address */
    freeaddrinfo(res);

    return 0;
}

static uint16_t __getPort(struct sockaddr_storage *addr)
{
    return ntohs(addr->ss_family == AF_INET ? ((struct sockaddr_in *)addr)->sin_port :
                 ((struct sockaddr_in6 *)addr)->sin6_port);
}

static void __setPort(struct sockaddr_storage *addr, uint16_t port)
{
    if(addr->ss_family == AF_INET)
    {
        ((struct sockaddr_in *)addr)->sin_port = htons(port);
    }
    else
    {
        ((struct sockaddr_in6 *)addr)->sin6_port = htons(port);
    }
}

static void __getUdpSocketAddr(int tcpSock, int udpSock, struct sockaddr_storage *addr, char *host)
{
    struct sockaddr_storage udp_addr = {};
    unsigned int addrLen = sizeof(udp_addr);

   if(getsockname(tcpSock, (struct sockaddr *)addr, &addrLen) < 0)
   {
        __die("Could not getsockname");
   }

   if( getnameinfo((struct sockaddr *)addr, addrLen, host, NI_MAXHOST, NULL, 0, NI_NUMERICHOST) != 0 )
       __error("Could not getnameinfo");

   if(getsockname(udpSock, (struct sockaddr *)&udp_addr, &addrLen) < 0)
   {
        __die("Could not getsockname");
   }

   __setPort(addr, __getPort(&udp_addr));
}

static int __udpSend(int udpSock, struct sockaddr_storage *udpDestAddr, char *buffer, int msgLen)
{
    __debug("UDP (%u) --> %s", msgLen, buffer);

    return sendto(udpSock, buffer, msgLen, 0, (struct sockaddr *)udpDestAddr, sizeof(*udpDestAddr));
}

static inline uint32_t __getSystemTicks(void)
{
    return (uint32_t)(sysconf(_SC_CLK_TCK));
}

static inline int __msecSleep(uint32_t ms)
{
    struct timespec sleep_ts = {0, ms * 1000000};

    return nanosleep(&sleep_ts, NULL);
}

static inline int __usecSleep(uint32_t us)
{
    struct timespec sleep_ts = {0, us * 1000};

    return nanosleep(&sleep_ts, NULL);
}

static inline int __nsecSleep(uint32_t ns)
{
    struct timespec sleep_ts = {0, ns};

    return nanosleep(&sleep_ts, NULL);
}

static inline uint32_t __usecClock()
{
    struct timeval tv;

    gettimeofday(&tv, NULL);
    return ((tv.tv_sec * 1000000) + tv.tv_usec);
}

/******************************************************************************
 *
 * Test Implementation
 *
 ******************************************************************************/

#define PACKET_OVERHEAD_DEFAULT (14 + 20 + 8 + 4 + 20)  /* ETH+IPv4+UDP+CRC+IFG */
#define PACKET6_OVERHEAD_DEFAULT (14 + 40 + 8 + 4 + 20) /* ETH+IPv6+UDP+CRC+IFG */

#define PEAK_RATE_FACTOR_PRECISION  100
#define PEAK_RATE_FACTOR_MIN        (PEAK_RATE_FACTOR_PRECISION + 10)
#define PEAK_RATE_FACTOR_MAX        ((PEAK_RATE_FACTOR_PRECISION * 10) - 1)

#define PEAK_RATE_START_KBPS        100

typedef enum {
    ALGORITHM_BIN,
    ALGORITHM_FAST,
    ALGORITHM_RAMP,
    ALGORITHM_RXRATE,
    ALGORITHM_DUAL_RATE_PEAK,
    ALGORITHM_DUAL_RATE_SUSTAINED,
    ALGORITHM_MAX
} algorithm_t;

enum testState {
    TESTSTATE_NONE,
    TESTSTATE_COMPLETE,
    TESTSTATE_ERROR
};

typedef struct {
    uint32_t factor;
    uint32_t kbps;
    uint32_t mult;
} peakRate_t;

typedef struct {
    uint32_t rxPackets;
    uint32_t rxBytes;
    uint32_t rxTimeUsec;
    int loss;
    uint32_t avgLatency;
    uint64_t rxKbps;
} stepResults_t;

typedef struct {
    algorithm_t algorithm;
    uint32_t msec;
    uint32_t packets;
    uint32_t length;
    uint32_t kbps;
    int maxSteps;
    int latencyTolerance;
    uint32_t lossPercentage;
    uint32_t sustMsec;
    uint32_t sustThresh;
    peakRate_t peakRate;
    uint32_t scaling;
    uint32_t payloadKbps;
    uint32_t overhead;
    uint32_t minKbps;
    uint32_t maxKbps;
    uint32_t bestKbps;
    uint32_t minLoss;
    uint32_t bestRxKbps;
    uint32_t bestRxTimeUsec;
    int step;
    uint32_t latencySamples;
    uint32_t minAvgLatency;
    uint32_t cumLatency;
    uint32_t bestLatency;
    uint32_t state;
    int isIpv6;
    testMode_t mode;
} testParams_t;

static testParams_t params;

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
static testParams_t *gTestParams_p = NULL;
static void __sendCmsEvent(CmsMsgType type, CmsEntityId dst)
{
    CmsRet cms_ret;
    CmsMsgHeader msg = EMPTY_MSG_HEADER;

    if (msgHandle == NULL)
    {
        // we were started on command line, don't send updates.
        return;
    }

    msg.type = type;
    msg.src = MAKE_SPECIFIC_EID(getpid(), EID_SPEEDSVC);
    // In BDK mode, messages to ssk and websockd will be forwarded to diag_ssk.
    msg.dst = dst;
    msg.flags_event = 1;
    msg.dataLength = 0;
    if ((cms_ret = cmsMsg_send(msgHandle, &msg)) != CMSRET_SUCCESS)
    {
        cmsLog_error("could not send out 0x%x to 0x%" PRIx64 ", ret=%d", type, dst, cms_ret);
    }
    else
    {
        cmsLog_notice("sent 0x%x to requesterId 0x%" PRIx64, type, dst);
    }
}
#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */

#if defined(CONFIG_BRCM_OPENWRT)
static int __sendUbusEvent()
{
    __print("send notify via ubus\n");
    system("ubus send spdsvcaction_done");
    return 0;
}
#endif /* defined(CONFIG_BRCM_OPENWRT) */

static uint32_t __peakRateKbps(uint32_t maxKbps, uint32_t steps, uint32_t factor)
{
    uint32_t divider = 1;
    int i;

    for(i=0; i<(steps-1); ++i)
    {
        divider *= factor;

        if(i)
        {
            divider /= PEAK_RATE_FACTOR_PRECISION;
        }
    }

    return (maxKbps * PEAK_RATE_FACTOR_PRECISION) / divider;
}

static void __peakRateInit(peakRate_t *peakRate_p, uint32_t peakRateFactor, uint32_t maxKbps, uint32_t maxSteps)
{
    peakRate_p->factor = peakRateFactor;

    if(peakRate_p->factor < PEAK_RATE_FACTOR_MIN || peakRate_p->factor > PEAK_RATE_FACTOR_MAX)
    {
        __info("Invalid peakRateFactor: %u (min %u, max %u)\n",
               peakRate_p->factor, PEAK_RATE_FACTOR_MIN, PEAK_RATE_FACTOR_MAX);

        __die("Exitting...");
    }

    peakRate_p->kbps = __peakRateKbps(maxKbps, maxSteps, peakRate_p->factor);

    if(!peakRate_p->kbps)
    {
        __info("Could not calculate peakRateKbps: kbps %u, maxSteps %u, peakRateFactor %u\n",
               maxKbps, maxSteps, peakRate_p->factor);

        __die("Exitting...");
    }

    peakRate_p->mult = peakRate_p->factor;
}

static void __initTestParams(algorithm_t algorithm, int maxSteps, int msec,
                             int length, int kbps, uint32_t overhead,
                             uint32_t lossPercentage, int latencyTolerance,
                             uint32_t sustMsec, uint32_t sustThresh,
                             uint32_t peakRateFactor, int isIpv6, testMode_t mode)
{
    if(maxSteps < 0)
    {
        __die("Invalid number of steps");
    }

    if(msec <= 0)
    {
        __die("Invalid test duration");
    }

    if(length <= 0 || (!isIpv6 && (length > PACKET_LENGTH_MAX)) || (isIpv6 && (length > PACKET6_LENGTH_MAX)))
    {
        __die("Invalid packet length");
    }

    if(kbps <= 0)
    {
        __die("Invalid bandwidth");
    }

    memset(&params, 0, sizeof(testParams_t));

    /* Initialize Test context */

    params.algorithm = algorithm;
    params.maxSteps = maxSteps;
    params.scaling = (params.algorithm == ALGORITHM_RAMP) ? params.maxSteps : 1;

    params.msec = msec;
    params.length = length;
    params.kbps = (kbps / params.scaling);
    params.overhead = overhead;
    params.maxKbps = kbps;
    params.minLoss = ~0;
    params.state = TESTSTATE_NONE;
    params.minAvgLatency = ~0;

    params.lossPercentage = lossPercentage;
    params.latencyTolerance = latencyTolerance;
    params.sustMsec = sustMsec;
    params.sustThresh = sustThresh;
    params.mode = mode;

    if(params.algorithm == ALGORITHM_DUAL_RATE_PEAK)
    {
        __peakRateInit(&params.peakRate, peakRateFactor, params.maxKbps, params.maxSteps);

        params.kbps = PEAK_RATE_START_KBPS;
    }

    params.isIpv6 = isIpv6;
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    gTestParams_p = &params;
#endif
}

static void __setNbrOfPackets(testParams_t *params_p)
{
    uint64_t kbps = (uint64_t)(params_p->kbps / 8);
    uint64_t total_bytes = (uint64_t)(params_p->msec) * kbps;
    uint64_t total_length = params_p->length + params_p->overhead;
    uint64_t total_packets = total_bytes / total_length;

    params_p->packets = total_packets;

    __debug("__setNbrOfPackets: total_bytes %"PRIu64", total_length %"PRIu64", packets %u\n",
            total_bytes, total_length, params_p->packets);
}

#define TIMER_SIGNAL_PACKET_GENERATOR   SIGUSR1
#define TIMER_SIGNAL_LATENCY            SIGUSR2

typedef void (* timerHandler_t)(int, siginfo_t *, void *);

static void __timerCreate(struct itimerspec *its_p, timer_t *timerid_p, timerHandler_t timerHandler, int signo, void *arg_p)
{
    struct sigevent sev = {};
    sigset_t mask;
    struct sigaction sa;
    uint32_t syncSleep;

    /* Establish handler for timer signal */

    sa.sa_flags = SA_SIGINFO;
    sa.sa_sigaction = timerHandler;

    sigemptyset(&sa.sa_mask);

    if(sigaction(signo, &sa, NULL) == -1)
    {
        __die("sigaction");
    }

    /* Block timer signal temporarily */

    sigemptyset(&mask);

    sigaddset(&mask, signo);

    if(sigprocmask(SIG_SETMASK, &mask, NULL) == -1)
    {
        __die("sigprocmask");
    }

    /* Create the timer */

    sev.sigev_notify = SIGEV_SIGNAL;
    sev.sigev_signo = signo;
    sev.sigev_value.sival_ptr = arg_p;

    if(timer_create(CLOCK_REALTIME, &sev, timerid_p) == -1)
    {
        __die("timer_create");
    }

    /* Start the timer */
    syncSleep = 1000000000 / (__getSystemTicks() - 1);
//    __print("syncSleep %u\n", syncSleep);
    __nsecSleep(syncSleep);

    if(timer_settime(*timerid_p, 0, its_p, NULL) == -1)
    {
        __die("timer_settime");
    }

    /* Unlock the timer signal, so that timer notification can be delivered */

    if(sigprocmask(SIG_UNBLOCK, &mask, NULL) == -1)
    {
        __die("sigprocmask");
    }
}

#if defined(CC_BRCM_CPE)
#define GENERATOR_HZ             100  // events per second
#else
#define GENERATOR_HZ             1000 // events per second
#endif
#define GENERATOR_INTERVAL_USEC  (1000000 / GENERATOR_HZ)
#define GENERATOR_MBS            2000 // bytes

typedef struct {
    uint32_t rxPackets;
    uint32_t rxBytes;
    uint32_t startTime;
    uint32_t endTime;
} analyzerCtrl_t;

typedef struct {
    int udpSock;
    struct sockaddr_storage udpSockAddr;
    uint32_t packets;
    uint32_t overhead;
    uint32_t tokens;
    uint32_t bucketSize;
    uint32_t bucket;
    uint32_t length;
    uint32_t *payload_p;
    timer_t timerid;
    uint32_t timestamp;
    uint32_t usecStartTime;
    uint32_t usecDuration;
    uint32_t txLoss;
    uint32_t hzCounter;
} generatorCtrl_t;

static generatorCtrl_t generator_g;

static void __startPacketAnalyzer(analyzerCtrl_t *analyzer_p, testParams_t *params_p)
{
    memset(analyzer_p, 0, sizeof(analyzerCtrl_t));

    __debug("Packet Analyzer: START\n");
}

static void __stopPacketAnalyzer(analyzerCtrl_t *analyzer_p)
{
    __debug("Packet Analyzer: STOP\n");
}

static inline void __updateBucket(void)
{
    uint32_t currentTime = __usecClock();
    uint32_t expectedTime = generator_g.timestamp + GENERATOR_INTERVAL_USEC;
    int deltaInterval = currentTime - expectedTime;
    int deltaTokens = ((int)(generator_g.tokens) * deltaInterval) / (int)(GENERATOR_INTERVAL_USEC);
    int adjustedTokens = (int)(generator_g.tokens) + deltaTokens;
    uint32_t bucket;
#if 0
    static int debug = 0;

    if(!(debug++ % GENERATOR_HZ))
    {
        __print("currentTime %u, expectedTime %u, deltaInterval %d, tokens %u, deltaTokens %d, adjustedTokens %d\n",
                currentTime, expectedTime, deltaInterval, generator_g.tokens, deltaTokens, adjustedTokens);
        __print("timestamp %u - usecStartTime %u (%u) <= usecDuration %u\n",
                generator_g.timestamp, generator_g.usecStartTime,
                generator_g.timestamp - generator_g.usecStartTime, generator_g.usecDuration);
    }
#endif
    generator_g.timestamp = currentTime;

    bucket = generator_g.bucket + adjustedTokens;

    if(bucket > generator_g.bucketSize)
    {
        generator_g.bucket = generator_g.bucketSize;
    }
    else
    {
        generator_g.bucket = bucket;
    }
}

static void __packetGenerator(int sig, siginfo_t *si, void *uc)
{
    uint32_t totalLen = generator_g.length + generator_g.overhead;

    __updateBucket();
#if 0
    if(!(generator_g.hzCounter % GENERATOR_HZ))
    {
        __print("hzCounter %u, timestamp %u, packets %u\n", generator_g.hzCounter, generator_g.timestamp, generator_g.packets);
    }
#endif
    generator_g.hzCounter++;

    while(generator_g.packets &&
          generator_g.payload_p != NULL &&
          generator_g.bucket >= totalLen)
    {
        uint32_t seqNbr;

        if((generator_g.timestamp - generator_g.usecStartTime) >
           generator_g.usecDuration)
        {
            __print("%s: Timeout (%u packets remaining)\n", __FUNCTION__, generator_g.packets);

            generator_g.packets = 0;

            break;
        }

        generator_g.packets--;
        generator_g.bucket -= totalLen;

        /* Increment sequence number */

        seqNbr = ntohl(generator_g.payload_p[PAYLOAD_OFFSET_32_SEQNBR]) + 1;
        generator_g.payload_p[PAYLOAD_OFFSET_32_SEQNBR] = htonl(seqNbr);

        /* Transmit packet */

        if(__udpSend(generator_g.udpSock, &generator_g.udpSockAddr, (char *)generator_g.payload_p, generator_g.length) < 0)
        {
            generator_g.txLoss++;
        }
    }
}

static void __stopPacketGenerator(void)
{
    __debug("Packet Generator: STOP\n");

    if(timer_delete(generator_g.timerid) < 0)
    {
        __die("timer_delete");
    }

    free(generator_g.payload_p);

    generator_g.payload_p = NULL;

    __print("Generator: hzCounter %u/%u, txLoss %u\n", generator_g.hzCounter, GENERATOR_HZ, generator_g.txLoss);
}

static int __startTest(int server, testMode_t mode, int tcpSock, int udpSock, struct sockaddr_storage *udpSockAddr_p,
                       testParams_t *params_p)
{
    int ret = 0;

    if(params_p->length < PACKET_LENGTH_MIN || params_p->length > PACKET_LENGTH_MAX)
    {
        __die("Invalid packet length\n");
    }

    if((!server && (mode == TEST_MODE_SEND_US ||
                    mode == TEST_MODE_BW_US)) ||
       (server && (mode == TEST_MODE_SEND_DS ||
                   mode == TEST_MODE_BW_DS)))
    {
        if(offload_g)
        {
            uint32_t *payload_p;

            __debug("Transmit...\n");

            payload_p = calloc(params_p->length, sizeof(uint8_t));
            if(payload_p == NULL)
            {
                __die("Could not calloc");
            }

            strlcpy((char *)payload_p, CMD_STREAM, params_p->length);
            payload_p[PAYLOAD_OFFSET_32_PACKETS] = htonl(params_p->packets);
            payload_p[PAYLOAD_OFFSET_32_KBPS] = htonl(params_p->kbps);
            payload_p[PAYLOAD_OFFSET_32_MSEC] = htonl(params_p->msec);

//        __debugBuffer((uint8_t *)payload_p, 256);

            if(__udpSend(udpSock, udpSockAddr_p, (char *)payload_p, params_p->length) != params_p->length)
            {
                free(payload_p);

                __die("Could not Start Traffic");
            }

            /* free the payload buffer */

            free(payload_p);
        }
        else
        {
            struct itimerspec its;

            generator_g.udpSock = udpSock;
            generator_g.udpSockAddr = *udpSockAddr_p;
            generator_g.packets = params_p->packets;
            generator_g.overhead = params_p->overhead;
            generator_g.tokens = (((params_p->kbps + 7) / 8) * 1000) / GENERATOR_HZ;
            __info("Generator: kbps %u, GENERATOR_HZ %u (Ticks %u), tokens %u, packets %u, overhead %u\n",
                   params_p->kbps, GENERATOR_HZ, __getSystemTicks(), generator_g.tokens,
                   generator_g.packets, generator_g.overhead);
            generator_g.bucketSize = generator_g.tokens + GENERATOR_MBS;
            generator_g.bucket = generator_g.bucketSize;
            generator_g.length = params_p->length;
            generator_g.payload_p = calloc(params_p->length, sizeof(uint8_t));
            if(generator_g.payload_p == NULL)
            {
                __die("Could not calloc");
            }
            snprintf((char *)generator_g.payload_p, params_p->length, "%s", CMD_STREAM);
            generator_g.payload_p[PAYLOAD_OFFSET_32_PACKETS] = htonl(params_p->packets);
            generator_g.payload_p[PAYLOAD_OFFSET_32_KBPS] = htonl(params_p->kbps);

//        __debugBuffer((uint8_t *)generator_g.payload_p, 256);

            generator_g.timestamp = __usecClock();
            generator_g.usecStartTime = generator_g.timestamp;
            generator_g.usecDuration = params_p->msec * 1000;
            generator_g.usecDuration += ((generator_g.usecDuration * 10) / 100);
            generator_g.txLoss = 0;
            generator_g.hzCounter = 0;

            its.it_value.tv_sec = 0;
            its.it_value.tv_nsec = GENERATOR_INTERVAL_USEC * 1000;
            its.it_interval.tv_sec = its.it_value.tv_sec;
            its.it_interval.tv_nsec = its.it_value.tv_nsec;

            __timerCreate(&its, &generator_g.timerid, __packetGenerator, TIMER_SIGNAL_PACKET_GENERATOR, &generator_g.timerid);

            __debug("Packet Generator: START\n");
        }
    }

    return ret;
}

static inline ssize_t __send(int sockfd, const void *buf, size_t len, int flags)
{
    __debug("TCP --> %s", (char *)buf);

    return send(sockfd, buf, len, flags);
}

static void __cmdLatencyPadding(char *buffer, int length)
{
    buffer[strlen(buffer)] = CMD_PADDING;

    buffer[length-1] = '\0';
}

static void __cmdTrainPadding(char *buffer, int length)
{
    int msgLen = strlen(buffer);

    memset(&buffer[msgLen], CMD_PADDING, length - msgLen);

    buffer[length-1] = '\0';
}

static void __printResults(testMode_t mode, uint32_t kbps, uint32_t loss, uint32_t avgLatency,
                           uint32_t rxPackets, uint32_t rxBytes, uint32_t txLatency, uint32_t rxLatency,
                           uint32_t rxKbps, uint32_t rxTimeUsec, uint32_t overhead, uint32_t payloadKbps)
{
    if(mode == TEST_MODE_BW_US ||
       mode == TEST_MODE_BW_DS)
    {
        __info("BW: Goodput %u Kbps, PayloadRate %u Kbps, Loss %d, AvgLatency %u us\n"
               "    AdjRxRate %u Kbps, RxTime %u us, Overhead %u bytes\n",
               kbps, payloadKbps, loss, avgLatency, rxKbps, rxTimeUsec, overhead);
    }
    else
    {
        __info("SEND: RxPackets %u, RxBytes %u, Loss %d, AdjRxRate %u Kbps, AdjRxPayloadRate %u Kbps\n"
               "      RxTime %u us, AvgLatency %u us (tx %u, rx %u), Overhead %u bytes\n",
               rxPackets, rxBytes, loss, rxKbps, payloadKbps, rxTimeUsec, avgLatency, txLatency, rxLatency, overhead);
    }
}

/******************************************************************************
 *
 * Server Implementation
 *
 ******************************************************************************/

static int __serverUdpSocket(unsigned int udpPortNbr, sa_family_t family)
{
    struct sockaddr_storage udpSockAddr = {};
    int udpSock, udpSockAddrLen = sizeof(udpSockAddr);

    /* Construct the server sockaddr_storage structure */
    udpSockAddr.ss_family = family; /* IP/IPv6 */

    __setPort(&udpSockAddr, udpPortNbr); /* udpPortNbr: 0 = any port; > 0 = specific port */

    /* Create the UDP socket */
    if((udpSock = socket(family, SOCK_DGRAM, IPPROTO_UDP)) < 0)
    {
        __die("Failed to create socket");
    }

    if( fcntl(udpSock, F_SETFL, O_NONBLOCK) == -1 )
       __error("Failed to F_SETFL socket");

   /* Bind the socket */
    if(bind(udpSock, (struct sockaddr *)&udpSockAddr, udpSockAddrLen) < 0)
    {
        __die("Failed to bind server socket");
    }

    return udpSock;
}

#if defined(CC_SPEEDSVC_FORCE_REDIRECT)
static void __serverForceRedirect(int tcpSock, int tcpPortNbr)
{
    struct sockaddr_storage redirectSockAddr;
    unsigned int redirectSockLen = sizeof(redirectSockAddr);
    char redirectHost[NI_MAXHOST] = {};
    char redirectService[NI_MAXSERV] = {};
    int msgLen;

    /* Get server address from TCP socket */
    if(getsockname(tcpSock, (struct sockaddr *) &redirectSockAddr, &redirectSockLen) < 0)
    {
        __die("Could not getsockname");
    }

    getnameinfo((struct sockaddr *)&redirectSockAddr, redirectSockLen, redirectHost, sizeof(redirectHost),
                redirectService, sizeof(redirectService), NI_NUMERICHOST | NI_NUMERICSERV);

    msgLen = snprintf(buffer_g, BUFFSIZE, CMD_REDIRECT_FMT, redirectHost, tcpPortNbr + 1);

    if(__send(tcpSock, buffer_g, msgLen, 0) != msgLen)
    {
        __die(CMD_DATA_ACK);
    }
}
#endif

void handleClient(int tcpSock, int udpPortNbr, int tcpPortNbr, sa_family_t family)
{
    char cmd[CMDSIZE];
    int msgLen = 0;
    int udpSock = -1;
    struct timeval tv;
    struct sockaddr_storage udpClientAddr = {};
    struct sockaddr_storage udpServerAddr = {};
    char udpServerIpAddr[NI_MAXHOST];
    uint32_t sessionId;
    uint32_t mode;
    int timeout_count;
    int maxfdp1;
    fd_set rset;
    int udpSpeedAckPending = 0;
    int udpTrainAckPending = 0;
    int isTcpRx = 0;
    int ret;
    analyzerCtrl_t analyzer;
    speedSvcVersion_t clientVersion = {0, 0, 0};
    uint32_t socketStartTime;
    int udp_rcv_error;

    /* Send version string to client */
    msgLen = snprintf(buffer_g, BUFFSIZE, CMD_VERSION_FMT, SPEEDSVC_VERSION);

    if(__send(tcpSock, buffer_g, msgLen, 0) != msgLen)
    {
        __die(CMD_VERSION);
    }

    /* Receive message */

    socketStartTime = __usecClock();

    timeout_count = 0;
    udp_rcv_error = 0;

    while(1)
    {
        uint32_t socketEndTime;
        uint32_t socketInterval;

        FD_ZERO(&rset);

        if(udpSock != -1)
        {
            maxfdp1 = max(tcpSock, udpSock) + 1;
            FD_SET(tcpSock, &rset);
            FD_SET(udpSock, &rset);
        }
        else
        {
            maxfdp1 = tcpSock + 1;
            FD_SET(tcpSock, &rset);
        }

        tv.tv_sec = SOCKET_TIMEOUT_SEC;
        tv.tv_usec = 0;

        ret = select(maxfdp1, &rset, NULL, NULL, &tv);

        /* Calculate socket timeout */
        socketEndTime = __usecClock();
        socketInterval = socketEndTime - socketStartTime;

        if(!ret || (socketInterval > (SOCKET_TIMEOUT_SEC * 1000000)))
        {
            socketStartTime = __usecClock();

            __info("Timeout! (%u, %d)\n", socketInterval, ret);

            if(udpSpeedAckPending)
            {
                msgLen = snprintf(buffer_g, BUFFSIZE, CMD_SPEED_ACK_FMT, SESSION_ID);

                __udpSend(udpSock, &udpClientAddr, buffer_g, msgLen);

                __debug("UDP Retransmission: SPEED_ACK\n");
            }

            if(udpTrainAckPending)
            {
                msgLen = snprintf(buffer_g, BUFFSIZE, CMD_TRAIN_ACK_FMT, SESSION_ID);

                __udpSend(udpSock, &udpClientAddr, buffer_g, msgLen);

                __debug("UDP Retransmission: TRAIN_ACK\n");
            }

            if(++timeout_count < SOCKET_TIMEOUT_MAX)
            {
                continue;
            }
            else
            {
                __error("Exceeded timeout limit, aborting (%d)\n", timeout_count);

                goto out;
            }
        }

        if(ret < 0)
        {
            if(errno == EINTR)
            {
                continue;
            }
            else
            {
                __error("select() returned error: %s\n", strerror(errno));

                goto out;
            }
        }

        socketStartTime = __usecClock();

        while((udpSock != -1 && FD_ISSET(udpSock, &rset)) ||
              FD_ISSET(tcpSock, &rset))
        {
            if(FD_ISSET(tcpSock, &rset))
            {
                msgLen = __recvMessage(tcpSock, buffer_g, BUFFSIZE);
                if(msgLen < 0)
                {
                    __error("Could not receive Message from Client\n");

                    goto out;
                }

                FD_CLR(tcpSock, &rset);

                isTcpRx = 1;
            }
            else if(udpSock != -1 && FD_ISSET(udpSock, &rset))
            {
                unsigned int clientLen = sizeof(udpClientAddr);

                if((msgLen = recvfrom(udpSock, buffer_g, BUFFSIZE, 0,
                                      (struct sockaddr *)&udpClientAddr, &clientLen)) < 0)
                {
                    udp_rcv_error++;
                    if ((errno != EAGAIN) || (udp_rcv_error > UDPRCV_MAXERROR))
                        __die("Failed to receive UDP message");
                    else
                    {
                        // allow test to proceed, this error can occur when the server is overloaded
                        msgLen = 0;
                        FD_CLR(udpSock, &rset);
                        __usecSleep(10);
                        continue;
                    }
                }

                FD_CLR(udpSock, &rset);

                if(msgLen == 0)
                {
                    break;
                }

                isTcpRx = 0;
            }
            else
            {
                __die("Invalid Socket");
            }

            __getCommand(buffer_g, cmd);

#if defined(CC_SPEEDSVC_DEBUG)
            if(strcmp(CMD_STREAM, cmd))
            {
                __debug("%s <-- %s", isTcpRx ? "TCP" : "UDP", buffer_g);
            }
#endif
            // socket has activity, reset no activity time out
            timeout_count = 0;
            udp_rcv_error = 0;

            /* Parse Command */

            if(!strcmp(CMD_DATA, cmd))
            {
                char clientVersionString[VERSION_STR_SIZE];

                if(sscanf(buffer_g, CMD_DATA_FMT, clientVersionString) < 1)
                {
                    __die(CMD_DATA);
                }

                __getVersion(clientVersionString, &clientVersion);

                __info("Client " CMD_VERSION_FMT, clientVersionString);

//                __info("My: major %u, minor %u; Client: major %u, minor %u\n", myVersion_g.major, myVersion_g.minor, clientVersion.major, clientVersion.minor);

#if defined(CC_SPEEDSVC_FORCE_REDIRECT)
                __serverForceRedirect(tcpSock, tcpPortNbr);

                goto out;
#endif
                /* Create the UDP Data Socket */
                udpSock = __serverUdpSocket(udpPortNbr, family);

                __getUdpSocketAddr(tcpSock, udpSock, &udpServerAddr, udpServerIpAddr);

                __info("Server UDP Socket: %s:%u\n", udpServerIpAddr, __getPort(&udpServerAddr));

                /* Send UDP Data socket information to Client */
                msgLen = snprintf(buffer_g, BUFFSIZE, CMD_DATA_ACK_FMT, udpServerIpAddr, __getPort(&udpServerAddr));

                if(__send(tcpSock, buffer_g, msgLen, 0) != msgLen)
                {
                    __die(CMD_DATA_ACK);
                }
            }
            else if(!strcmp(CMD_SPEED, cmd))
            {
                char clientHost[NI_MAXHOST] = {};

                getnameinfo((struct sockaddr *)&udpClientAddr, sizeof(udpClientAddr),
                            clientHost, sizeof(clientHost), NULL, 0, NI_NUMERICHOST);
                __info("Client UDP Socket: %s:%u\n", clientHost, __getPort(&udpClientAddr));

                /* Send ACK back to client */

                msgLen = snprintf(buffer_g, BUFFSIZE, CMD_SPEED_ACK_FMT, SESSION_ID);

                __udpSend(udpSock, &udpClientAddr, buffer_g, msgLen);

                udpSpeedAckPending = 1;
            }
            else if(!strcmp(CMD_PREPARE, cmd))
            {
                if(udpSpeedAckPending)
                {
                    udpSpeedAckPending = 0;

                    if(sscanf(buffer_g, CMD_PREPARE_FMT, &sessionId, &mode,
                              &params.packets, &params.length, &params.kbps, &params.msec) < 6)
                    {
                        __die(CMD_PREPARE);
                    }

                    if(params.length >= BUFFSIZE)
                    {
                        params.length = BUFFSIZE - 1;
                    }

                    if(clientVersion.id == __versionId(1, 0))
                    {
                        params.msec *= 1000;
                    }

                    __debug("Prepare: sessionId %u, mode %u, packets %u, length %u, kbps %u, msec %u\n",
                            sessionId, mode, params.packets, params.length, params.kbps, params.msec);

#if defined(CC_SPEEDSVC_OFFLOAD)
                    if(offload_g)
                    {
                        spdsvc_config_t config = {};

                        config.mode = SPDSVC_MODE_STANDARD;

                        if(udpServerAddr.ss_family == AF_INET)
                        {
                            config.socket.local_ip_addr.family = SPDSVC_FAMILY_IPV4;
                            config.socket.local_ip_addr.ipv4.u32 = ntohl(((struct sockaddr_in *)&udpServerAddr)->sin_addr.s_addr);
                            config.socket.remote_ip_addr.family = SPDSVC_FAMILY_IPV4;
                            config.socket.remote_ip_addr.ipv4.u32 = ntohl(((struct sockaddr_in *)&udpClientAddr)->sin_addr.s_addr);
                        }
                        else
                        {
                            config.socket.local_ip_addr.family = SPDSVC_FAMILY_IPV6;
                            memcpy(config.socket.local_ip_addr.ipv6.u8, ((struct sockaddr_in6 *)&udpServerAddr)->sin6_addr.s6_addr,
                                   sizeof(config.socket.local_ip_addr.ipv6.u8));
                            config.socket.remote_ip_addr.family = SPDSVC_FAMILY_IPV6;
                            memcpy(config.socket.remote_ip_addr.ipv6.u8, ((struct sockaddr_in6 *)&udpClientAddr)->sin6_addr.s6_addr,
                                   sizeof(config.socket.remote_ip_addr.ipv6.u8));
                        }
                        config.socket.local_port_nbr = __getPort(&udpServerAddr);
                        config.socket.remote_port_nbr = __getPort(&udpClientAddr);

                        if(mode == TEST_MODE_SEND_US ||
                           mode == TEST_MODE_BW_US)
                        {
                            config.dir = SPDSVC_DIRECTION_DS;
                        }
                        else
                        {
                            config.dir = SPDSVC_DIRECTION_US;
                        }

                        __spdsvc_enable(&config);
                    }
                    else
#endif
                    {
                        if(mode == TEST_MODE_SEND_US ||
                           mode == TEST_MODE_BW_US)
                        {
                            __startPacketAnalyzer(&analyzer, &params);
                        }
                    }

                    msgLen = snprintf(buffer_g, BUFFSIZE, CMD_PREPARE_ACK_FMT);

                    if(__send(tcpSock, buffer_g, msgLen, 0) != msgLen)
                    {
                        __die(CMD_PREPARE_ACK);
                    }
                }
            }
            else if(!strcmp(CMD_TRAIN, cmd))
            {
                /* Send ACK back to client */

                msgLen = snprintf(buffer_g, BUFFSIZE, CMD_TRAIN_ACK_FMT, SESSION_ID);

                __udpSend(udpSock, &udpClientAddr, buffer_g, msgLen);

                udpTrainAckPending = 1;
            }
            else if(!strcmp(CMD_START, cmd))
            {
                if(udpTrainAckPending || clientVersion.id < __versionId(1, 1))
                {
                    udpTrainAckPending = 0;

                    if(clientVersion.id > __versionId(1, 0))
                    {
                        if(sscanf(buffer_g, CMD_START_FMT, &sessionId, &params.overhead, &params.packets) < 3)
                        {
                            __die(CMD_START);
                        }
                    }

                    msgLen = snprintf(buffer_g, BUFFSIZE, CMD_START_ACK_FMT);

                    if(__send(tcpSock, buffer_g, msgLen, 0) != msgLen)
                    {
                        __die(CMD_START_ACK);
                    }

                    ret = __startTest(1, mode, tcpSock, udpSock, &udpClientAddr, &params);
                    if(ret)
                    {
                        __die("__startTest");
                    }
                }
            }
            else if(!offload_g && !strcmp(CMD_STREAM, cmd))
            {
                if(!analyzer.rxPackets)
                {
                    analyzer.startTime = __usecClock();
                }
                else
                {
                    analyzer.endTime = __usecClock();
                }

                analyzer.rxPackets++;
                analyzer.rxBytes += msgLen;
            }
            else if(!strcmp(CMD_LATENCY, cmd))
            {
                long long unsigned int timeStamp;
                uint32_t running = 0;

#if defined(CC_SPEEDSVC_OFFLOAD)
                if(offload_g)
                {
                    spdsvc_config_t config = {};
                    spdsvc_result_t result;
                    int ret;

                    ret = spdsvc_getResult(&config, &result);
                    if(ret)
                    {
                        __die("spdsvc_getResult");
                    }

                    running = result.running;
                }
                else
#endif
                {
                    running = generator_g.packets ? 1 : 0;
                }

                if(sscanf(buffer_g, CMD_LATENCY_FMT, &timeStamp) < 1)
                {
                    __die(CMD_LATENCY);
                }

                snprintf(buffer_g, BUFFSIZE, CMD_LATENCY_ACK_FMT, timeStamp, running);

                __cmdLatencyPadding(buffer_g, params.length+1);

                __udpSend(udpSock, &udpClientAddr, buffer_g, params.length);
            }
            else if(!strcmp(CMD_READY, cmd))
            {
                uint32_t rxPackets = 0;
                uint32_t rxBytes = 0;
                uint32_t rxTimeUsec = 0;

#if defined(CC_SPEEDSVC_OFFLOAD)
                if(offload_g)
                {
                    spdsvc_config_t config = {};
                    spdsvc_result_t result;
                    int ret;

                    ret = spdsvc_getResult(&config, &result);
                    if(ret)
                    {
                        __die("spdsvc_getResult");
                    }
                    __debug("Local Results: rxPackets %u, rxBytes %u, txDropped %u\n",
                            result.rx_packets, result.rx_bytes, result.tx_discards);

                    rxPackets = result.rx_packets;
                    rxBytes = result.rx_bytes;
                    rxTimeUsec = result.rx_time_usec;

                    __spdsvc_disable();
                }
                else
#endif
                {
                    if(mode == TEST_MODE_SEND_US ||
                       mode == TEST_MODE_BW_US)
                    {
                        rxPackets = analyzer.rxPackets;
                        rxBytes = analyzer.rxBytes;
                        rxTimeUsec = analyzer.endTime - analyzer.startTime;

                        __stopPacketAnalyzer(&analyzer);
                    }
                    else
                    {
                        __stopPacketGenerator();
                    }
                }

                if(clientVersion.id > __versionId(1, 0))
                {
                    msgLen = snprintf(buffer_g, BUFFSIZE, CMD_READY_ACK_FMT, SESSION_ID, rxPackets, rxBytes, rxTimeUsec);
                }
                else
                {
                    msgLen = snprintf(buffer_g, BUFFSIZE, CMD_READY_ACK_FMT_1_0, SESSION_ID, rxPackets, rxBytes);
                }

                if(__send(tcpSock, buffer_g, msgLen, 0) != msgLen)
                {
                    __die(CMD_READY_ACK);
                }

                udpSpeedAckPending = 1;
            }
            else if(!strcmp(CMD_END, cmd))
            {
                uint32_t rxPackets;
                uint32_t rxBytes;
                uint32_t txLatency;
                uint32_t rxLatency;

                if(clientVersion.id > __versionId(1, 0))
                {
                    if(sscanf(buffer_g, CMD_END_FMT, &sessionId,
                              &params.bestKbps, &params.minLoss, &params.bestLatency,
                              &rxPackets, &rxBytes, &txLatency, &rxLatency,
                              &params.bestRxKbps, &params.bestRxTimeUsec, &params.overhead,
                              &params.payloadKbps) < 12)
                    {
                        __die(CMD_END);
                    }
                }
                else
                {
                    if(sscanf(buffer_g, CMD_END_FMT_1_0, &sessionId,
                              &params.bestKbps, &params.minLoss, &params.bestLatency,
                              &rxPackets, &rxBytes, &txLatency, &rxLatency) < 8)
                    {
                        __die(CMD_END);
                    }
                }

                __printResults(mode, params.bestKbps, params.minLoss, params.bestLatency,
                               rxPackets, rxBytes, txLatency, rxLatency, params.bestRxKbps,
                               params.bestRxTimeUsec, params.overhead, params.payloadKbps);

                msgLen = snprintf(buffer_g, BUFFSIZE, CMD_END_ACK_FMT, SESSION_ID);

                if(__send(tcpSock, buffer_g, msgLen, 0) != msgLen)
                {
                    __die(CMD_END_ACK);
                }

                goto out;
            }
            else
            {
                if(isTcpRx)
                {
                    buffer_g[CMDSIZE-1] = '\0';
                    __error("Invalid Command: %s, '%s'\n", isTcpRx ? "TCP" : "UDP", buffer_g);

                    __dumpBuffer((uint8_t *)buffer_g, CMDSIZE);

                    goto out;
                }
            }
        }
    }

out:
#if defined(CC_SPEEDSVC_OFFLOAD)
    __spdsvc_disable();
#endif

    close(tcpSock);

    if(udpSock != -1)
    {
        close(udpSock);
    }
}

void convertSocket(int socket)
{
    int addrform_out = AF_INET;

    /* Try to convert socket to AF_INET family - will fail for IPv6 connection */
    if( setsockopt(socket, IPPROTO_IPV6, IPV6_ADDRFORM, &addrform_out, sizeof(addrform_out)) < 0 )
        __error("setsockopt IPPROTO_IPV6 fail\n");
}

void server(char *port, char *udpPort, char *path)
{
    int serverSock;
    struct sockaddr_storage serverSockAddr = {};
    int udpPortNbr = atoi(udpPort);
    int tcpPortNbr = atoi(port);

    __info("Server " CMD_VERSION_FMT, SPEEDSVC_VERSION);

    /* Create the TCP socket */
    /* Incoming IPv4 connections will be converted to IPv4 family later */
    if((serverSock = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP)) < 0)
    {
        __die("Failed to create socket");
    }

    /* Construct the server sockaddr_storage structure */

    serverSockAddr.ss_family = AF_INET6;     /* IP/IPv6 */
    __setPort(&serverSockAddr, tcpPortNbr); /* server port */

    /* Bind the server socket */

    if(bind(serverSock, (struct sockaddr *)&serverSockAddr, sizeof(serverSockAddr)) < 0)
    {
        __die("Failed to bind the server socket");
    }

    /* Listen on the server socket */

    if(listen(serverSock, MAXPENDING) < 0)
    {
        __die("Failed to listen on server socket");
    }

    /* Run until cancelled */

    while(1)
    {
        struct sockaddr_storage clientSockAddr = {};
        unsigned int clientLen = sizeof(clientSockAddr);
        int clientSock;
        char clientHost[NI_MAXHOST];
        char clientService[NI_MAXSERV];

        /* Wait for client connection */
        if((clientSock = accept(serverSock, NULL, NULL)) < 0)
        {
            if(errno == EINTR)
            {
                continue;
            }
            else
            {
                __die("Failed to accept client connection");
            }
        }

        /* Try to convert socket from IPv6 to IPv4 family */
        convertSocket(clientSock);

        if(getpeername(clientSock, (struct sockaddr *)&clientSockAddr, &clientLen) < 0)
        {
            __die("Failed to get peer address");
        }

        memset(clientHost, 0, sizeof(clientHost));
        memset(clientService, 0, sizeof(clientService));

        getnameinfo((struct sockaddr *)&clientSockAddr, clientLen, clientHost, sizeof(clientHost),
                    clientService, sizeof(clientService), NI_NUMERICHOST | NI_NUMERICSERV);

        if(path != NULL)
        {
            FILE *file_p;

            if((file_p = fopen(path, "w+")) == NULL)
            {
                __die("fopen");
            }

            fprintf(file_p, "Client connected: %s:%s\n", clientHost, clientService);

            if(fclose(file_p))
            {
                __die("fclose");
            }
        }

        fprintf(stdout, "Client connected: %s:%s\n", clientHost, clientService);

        handleClient(clientSock, udpPortNbr, tcpPortNbr, clientSockAddr.ss_family);

        fprintf(stdout, "Client disconnected: %s:%s\n", clientHost, clientService);

        if(path && remove(path))
        {
            __die("remove");
        }
    }
}


/******************************************************************************
 *
 * Client Implementation
 *
 ******************************************************************************/

static int __clientUdpSocket(char *ipAddr, unsigned int udpPortNbr,
                             struct sockaddr_storage *udpServerAddr_p)
{
    int udpSock;

    /* Construct the server sockaddr_storage structure */
    if(__getAddr(ipAddr, udpServerAddr_p))
    {
        __die("Failed to get IP address");
    }
    __setPort(udpServerAddr_p, udpPortNbr);  /* server port */

    /* Create the UDP socket */
    if((udpSock = socket(udpServerAddr_p->ss_family, SOCK_DGRAM, IPPROTO_UDP)) < 0)
    {
        __die("Failed to create socket");
    }

    if( fcntl(udpSock, F_SETFL, O_NONBLOCK) == -1 )
       __error("Failed to F_SETFL socket");

    return udpSock;
}

typedef struct {
    int active;
    timer_t timerid;
    int udpSock;
    struct sockaddr_storage udpSockAddr;
    uint32_t length;
    char buffer[BUFFSIZE];
    uint32_t txPackets;
} latencyCtrl_t;

static latencyCtrl_t latencyCtrl_g;

static void __latencyTimerHandler(int sig, siginfo_t *si, void *uc)
{
    long long unsigned int timeStamp = __usecClock();
    latencyCtrl_t *latency_p = si->si_value.sival_ptr;

    /******************* LATENCY *******************/

    latency_p->txPackets++;

    snprintf(latency_p->buffer, latency_p->udpSockAddr.ss_family == AF_INET ? PACKET_LENGTH_MAX : PACKET6_LENGTH_MAX,
             CMD_LATENCY_FMT, timeStamp);

    __cmdLatencyPadding(latency_p->buffer, latency_p->length+1);

    if( __udpSend(latency_p->udpSock, &latency_p->udpSockAddr, latency_p->buffer, latency_p->length) < 0 )
        __debug("UDP transmission: fail\n");
}

static void __clientInit(char *server_ip, int server_port,
                         int *tcpSock_p, struct sockaddr_storage *serverSockAddr_p)
{
    /* Construct the server sockaddr_storage structure */
    if(__getAddr(server_ip, serverSockAddr_p))
    {
        __die("Failed to parse server IP address");
    }

    __setPort(serverSockAddr_p, server_port);                 /* server port */

    /* Create the TCP socket */
    if((*tcpSock_p = socket(serverSockAddr_p->ss_family, SOCK_STREAM, IPPROTO_TCP)) < 0)
    {
        __die("Failed to create TCP Socket");
    }

    /* Establish connection */

    if(connect(*tcpSock_p, (struct sockaddr *) serverSockAddr_p, sizeof(*serverSockAddr_p)) < 0)
    {
        __die("Failed to connect with server");
    }
}

static uint32_t __maxAvgLatency(int latencyTolerance, uint32_t avgLatency)
{
    uint32_t maxAvgLatency;

    if(params.latencySamples > 1)
    {
        params.minAvgLatency = min(params.minAvgLatency, avgLatency);
    }

    if(latencyTolerance != -1)
    {
        maxAvgLatency = LATENCY_TOLERANCE(params.minAvgLatency, latencyTolerance);
    }
    else
    {
        maxAvgLatency = avgLatency + 1;
    }

    return maxAvgLatency;
}

static uint32_t __maxLoss(uint32_t lossPercentage)
{
    if(lossPercentage)
    {
        return ((params.packets * lossPercentage) / 100);
    }
    else
    {
        return (params.packets / 1000); // 0.1% margin
    }
}

static void __rxRateAlgorithm(stepResults_t *res_p)
{
    if(!res_p->rxKbps)
    {
        __die("Could not calculate Rx Rate");
    }

    __info("[%02u] currKbps %7u, rxKbps %7u, rxTimeUsec %u, packets %u, loss %d,\n"
           "     latency %u (tx %u, rx %u)\n",
           params.step, params.kbps, (uint32_t)res_p->rxKbps, res_p->rxTimeUsec, params.packets,
           res_p->loss, res_p->avgLatency, latencyCtrl_g.txPackets, params.latencySamples);

    if(!params.step)
    {
        params.bestRxKbps = res_p->rxKbps;

        params.bestKbps = res_p->rxKbps;
        params.kbps = res_p->rxKbps;
    }
    else
    {
        params.bestLatency = res_p->avgLatency;
        params.bestRxTimeUsec = res_p->rxTimeUsec;

        params.minLoss = res_p->loss;
    }
}

static void __rampAlgorithm(stepResults_t *res_p, uint32_t nextKbps)
{
    uint32_t maxAvgLatency = __maxAvgLatency(params.latencyTolerance, res_p->avgLatency);
    uint32_t maxLoss = __maxLoss(params.lossPercentage);

    if(!res_p->rxKbps)
    {
        __die("Could not calculate Rx Rate");
    }

    __info("[%02u] currKbps %7u, rxKbps %7u, rxTimeUsec %u, packets %u, loss %d/%u, "
           "latency %u/%u (tx %u, rx %u)\n",
           params.step, params.kbps, (uint32_t)res_p->rxKbps, res_p->rxTimeUsec, params.packets,
           res_p->loss, maxLoss, res_p->avgLatency, maxAvgLatency, latencyCtrl_g.txPackets,
           params.latencySamples);

    __debug("     bestRxKbps %u\n", params.bestRxKbps);

    if(res_p->loss > maxLoss ||
       res_p->rxKbps <= params.bestRxKbps ||
       res_p->avgLatency > maxAvgLatency ||
       res_p->rxKbps < (params.kbps / 2))
    {
        /* Stop Test */
        params.maxKbps = 0;
    }
    else
    {
        params.bestLatency = res_p->avgLatency;
    }

    params.kbps = nextKbps;

    if(res_p->rxKbps > params.bestRxKbps)
    {
        params.bestRxKbps = res_p->rxKbps;
        params.bestKbps = res_p->rxKbps;
        params.bestRxTimeUsec = res_p->rxTimeUsec;
        params.minLoss = res_p->loss;
    }
}

static void __peakRateAlgorithm(stepResults_t *res_p)
{
    uint32_t nextKbps;

    if(params.step == (params.maxSteps - 2))
    {
        nextKbps = params.maxKbps;
    }
    else
    {
        nextKbps = (((params.peakRate.kbps * params.peakRate.mult) / PEAK_RATE_FACTOR_PRECISION) +
                    PEAK_RATE_START_KBPS);
    }

    params.peakRate.mult = (params.peakRate.mult * params.peakRate.factor) / PEAK_RATE_FACTOR_PRECISION;

    __rampAlgorithm(res_p, nextKbps);

    __debug("nextKbps %u, peakRate.kbps %u, peakRate.mult %u, peakRate.factor %u\n",
            nextKbps, params.peakRate.kbps, params.peakRate.mult, params.peakRate.factor);

    if(!params.maxKbps || (params.step + 1) == params.maxSteps)
    {
        /* We have found the peak rate, now calculate the sustained rate */

        __info("\nPeak Rate: %u Kbps\n\n", params.bestKbps);

        __initTestParams(ALGORITHM_DUAL_RATE_SUSTAINED, 8, params.sustMsec,
                         params.length, params.bestKbps, params.overhead,
                         params.lossPercentage, params.latencyTolerance,
                         params.sustMsec, params.sustThresh,
                         params.peakRate.factor, params.isIpv6, params.mode);

        params.step = -1;
    }
}

//#define CC_SPDSVC_SUST_RATE_SIM

#if defined(CC_SPDSVC_SUST_RATE_SIM)
static void __sustRateSim(stepResults_t *res_p, uint32_t maxLoss)
{
    if(params.step == 0)
    {
        params.peakRate.mult = (params.maxKbps * 90) / 100;
        __print("Max %u\n", params.peakRate.mult);

        res_p->loss = maxLoss + 1;
        res_p->rxKbps = (params.peakRate.mult * 90) / 100;
    }
    else
    {
        if(params.kbps > ((params.peakRate.mult * 102) / 100))
        {
            res_p->loss = maxLoss + 1;
            res_p->rxKbps = params.peakRate.mult;
        }
        else
        {
            res_p->loss = 0;
            res_p->rxKbps = (params.kbps * 99) / 100;
        }
    }
}
#endif

static void __sustRateAlgorithm(stepResults_t *res_p)
{
    uint32_t maxLoss = __maxLoss(params.lossPercentage);
    int threshKbps;
    int deltaKbps;

    if(!res_p->rxKbps)
    {
        __die("Could not calculate Rx Rate");
    }

#if defined(CC_SPDSVC_SUST_RATE_SIM)
    __sustRateSim(res_p, maxLoss);
#endif

    __info("[%02u] currKbps %7u, rxKbps %7u, rxTimeUsec %u, packets %u, loss %d/%u, "
           "latency %u (tx %u, rx %u)\n",
           params.step, params.kbps, (uint32_t)res_p->rxKbps, res_p->rxTimeUsec, params.packets,
           res_p->loss, maxLoss, res_p->avgLatency, latencyCtrl_g.txPackets, params.latencySamples);

    if(res_p->rxKbps > params.bestRxKbps)
    {
        params.bestRxKbps = res_p->rxKbps;
        params.bestKbps = res_p->rxKbps;
        params.bestRxTimeUsec = res_p->rxTimeUsec;
        params.minLoss = res_p->loss;
        params.bestLatency = res_p->avgLatency;
    }

    if(res_p->loss > maxLoss)
    {
        /* Loss */

        /* Decrease BW of next step */

        params.maxKbps = params.kbps;

        params.kbps = (params.kbps + params.bestRxKbps) / 2;
    }
    else /* Lossless */
    {
        /* Increase BW of next step, if possible */

        if(params.step == 0)
        {
            /* Lossless && FirstStep */

            /* Stop Test (we can't go higher than Peak Rate) */
            params.maxKbps = 0;
        }
        else
        {
            /* Lossless && NotFirstStep */

            /* Increase BW for next step */
            params.kbps = (params.kbps + params.maxKbps) / 2;
        }
    }

    threshKbps = (int)((params.maxKbps * params.sustThresh) / 100);
    deltaKbps = abs((int)(params.maxKbps) - (int)(params.bestRxKbps));

    __info("     maxKbps %u, bestRxKbps %u, threshKbps %d, deltaKbps %d\n",
           params.maxKbps, params.bestRxKbps, threshKbps, deltaKbps);

    if(deltaKbps <= threshKbps)
    {
        /* Stop Test */
        params.maxKbps = 0;
    }
}

static int __lossBasedAlgorithms(stepResults_t *res_p)
{
    uint32_t maxAvgLatency = __maxAvgLatency(params.latencyTolerance, res_p->avgLatency);
    uint32_t maxLoss = __maxLoss(params.lossPercentage);

    if(res_p->loss <= maxLoss && params.kbps >= params.bestKbps &&
       res_p->avgLatency < maxAvgLatency)
    {
        params.minLoss = res_p->loss;

        params.bestKbps = params.kbps;

        params.bestLatency = res_p->avgLatency;

        params.bestRxKbps = res_p->rxKbps;

        params.bestRxTimeUsec = res_p->rxTimeUsec;
    }

    __debug("\n[%02u] minKbps  %7u, maxKbps  %7u, rxPackets %u, rxBytes %u (%u)\n",
            params.step, params.minKbps, params.maxKbps, res_p->rxPackets,
            res_p->rxBytes, res_p->rxBytes / params.length);

    __info("[%02u] currKbps %7u, bestKbps %7u, loss %d (max %u), rxKbps %7u (%u us)\n"
           "     latency %u/%u (tx %u, rx %u), packets %u\n",
           params.step, params.kbps, params.bestKbps, res_p->loss, maxLoss, (uint32_t)res_p->rxKbps, res_p->rxTimeUsec,
           res_p->avgLatency, maxAvgLatency, latencyCtrl_g.txPackets, params.latencySamples, params.packets);

    if(params.algorithm == ALGORITHM_FAST)
    {
        if(res_p->loss > maxLoss)
        {
            uint32_t kbpsPercentage = ((params.packets - res_p->loss) * 1000) / params.packets;

            params.maxKbps = params.kbps;

            params.kbps = (uint32_t)(((uint64_t)kbpsPercentage * params.kbps) / 1000);

            if (params.kbps == 0)
            {
                params.kbps = 1;
            }
        }
        else
        {
            params.minKbps = params.kbps;

            params.kbps = (params.maxKbps + params.minKbps) / 2;
        }
    }
    else if(params.algorithm == ALGORITHM_BIN)
    {
        if(res_p->loss > maxLoss || res_p->avgLatency >= maxAvgLatency)
        {
            params.maxKbps = params.kbps;
        }
        else
        {
            params.minKbps = params.kbps;
        }

        params.kbps = (params.maxKbps + params.minKbps) / 2;
    }
    else
    {
        __error("Invalid algorithm: %u\n", params.algorithm);
        params.state = TESTSTATE_ERROR;

        return -1;
    }

    return 0;
}

static int __runBwAlgorithm(stepResults_t *res_p)
{
    int ret = 0;

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#ifdef SUPPORT_WEB_SOCKETS
    /* capture the bw to be tested by the algorithm; the data will be used
       for updating the GUI */
    FILE *fp = fopen(SPDSVC_EVENT_FILE, "w");
    if( fp != NULL )
    {
        fprintf(fp,"Data %u", params.kbps);
        fclose(fp);
    }
    else
    {
        __error("fopen SPDSVC_EVENT_FILE fail!\n");
    }
#if !defined(CONFIG_BRCM_OPENWRT)
    __sendCmsEvent(CMS_MSG_SPDSVC_DIAG_EVENT, EID_WEBSOCKD);
#else
    __sendUbusEvent();
#endif  /* CONFIG_BRCM_OPENWRT */
#endif  /* SUPPORT_WEB_SOCKETS */
#endif  /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */

    if(params.algorithm == ALGORITHM_RXRATE)
    {
        __rxRateAlgorithm(res_p);
    }
    else if(params.algorithm == ALGORITHM_RAMP)
    {
        uint32_t nextKbps = params.kbps + (params.maxKbps / params.scaling);

        __rampAlgorithm(res_p, nextKbps);
    }
    else if(params.algorithm == ALGORITHM_DUAL_RATE_PEAK)
    {
        __peakRateAlgorithm(res_p);
    }
    else if(params.algorithm == ALGORITHM_DUAL_RATE_SUSTAINED)
    {
        /* Search for the sustained rate */

//        __rxRateAlgorithm(res_p);

        __sustRateAlgorithm(res_p);
    }
    else
    {
        ret = __lossBasedAlgorithms(res_p);
    }

    params.cumLatency = 0;
    params.latencySamples = 0;

    return ret;
}

static void __getStepResults(testMode_t mode, speedSvcVersion_t serverVersion,
                             analyzerCtrl_t *analyzer_p, stepResults_t *res_p)
{
    memset(res_p, 0, sizeof(stepResults_t));

    if(mode == TEST_MODE_BW_US ||
       mode == TEST_MODE_SEND_US)
    {
        /* Use results from server */

        uint32_t sessionId;

        if(serverVersion.id > __versionId(1, 0))
        {
            if(sscanf(buffer_g, CMD_READY_ACK_FMT, &sessionId,
                      &res_p->rxPackets, &res_p->rxBytes, &res_p->rxTimeUsec) < 4)
            {
                __die(CMD_READY_ACK);
            }
        }
        else
        {
            if(sscanf(buffer_g, CMD_READY_ACK_FMT_1_0, &sessionId,
                      &res_p->rxPackets, &res_p->rxBytes) < 3)
            {
                __die(CMD_READY_ACK);
            }
        }

#if defined(CC_SPEEDSVC_OFFLOAD)
        if(offload_g)
        {
            __spdsvc_disable();
        }
        else
#endif
        {
            __stopPacketGenerator();
        }
    }
    else // DS test
    {
        /* Use results from client */

#if defined(CC_SPEEDSVC_OFFLOAD)
        if(offload_g)
        {
            spdsvc_config_t config = {};
            spdsvc_result_t result;
            int ret;

            ret = spdsvc_getResult(&config, &result);
            if(ret)
            {
                __die("spdsvc_getResult");
            }
            __debug("Local Results: rxPackets %u, rxBytes %u, txDropped %u\n",
                    result.rx_packets, result.rx_bytes, result.tx_discards);

            res_p->rxPackets = result.rx_packets;
            res_p->rxBytes = result.rx_bytes;
            res_p->rxTimeUsec = result.rx_time_usec;
            __spdsvc_disable();
        }
        else
#endif
        {
            res_p->rxPackets = analyzer_p->rxPackets;
            res_p->rxBytes = analyzer_p->rxBytes;
            if(!analyzer_p->endTime)
            {
                // In case only one packet was received
                analyzer_p->endTime = __usecClock();
            }
            res_p->rxTimeUsec = analyzer_p->endTime - analyzer_p->startTime;

            __stopPacketAnalyzer(analyzer_p);
        }
    }

    if(res_p->rxTimeUsec || (!res_p->rxTimeUsec && res_p->rxPackets))
    {
        uint32_t txTimeUsec = params.msec * 1000;

        if(res_p->rxTimeUsec < txTimeUsec)
        {
            res_p->rxTimeUsec = txTimeUsec;
        }

        if(!(params.packets - res_p->rxPackets) && res_p->rxTimeUsec == txTimeUsec)
        {
            res_p->rxKbps = params.kbps;
        }
        else
        {
            res_p->rxKbps = ((uint64_t)res_p->rxPackets * (params.overhead + params.length)) * 8; // bits
            if( (res_p->rxTimeUsec / 1000) != 0 )
                res_p->rxKbps = res_p->rxKbps / (res_p->rxTimeUsec / 1000);
        }
    }

    res_p->loss = ((params.packets - res_p->rxPackets) +
                   (latencyCtrl_g.txPackets - params.latencySamples));
    if(res_p->loss < 0)
    {
        res_p->loss = 0;
    }

    res_p->avgLatency = params.cumLatency/params.latencySamples;
}

static void client(testMode_t mode, char *server_ip, char *port, char *durationMsec, char *packetLength,
                   char *rateKbps, algorithm_t algorithmType, char *nbrOfSteps, char *lossPercent,
                   char *latencyTolerancePct, char *sustRateDurationMsec, char *sustRateThresh,
                   char *peakRateFactor)
{
    int tcpSock;
    struct sockaddr_storage serverSockAddr;
    int msgLen = 0;
    char cmd[CMDSIZE];
    struct timeval tv;
    /* UDP socket */
    struct sockaddr_storage udpServerSockAddr = {};
    char udpServerIpAddr[NI_MAXHOST];
    uint32_t udpServerPortNbr;
    struct sockaddr_storage udpClientSockAddr = {};
    uint32_t sessionId = 0xDEADBEEF;
    int udpSock = -1;
    int timeout_count;
    int maxfdp1;
    fd_set rset;
    int udpSpeedAckPending = 0;
    int udpTrainAckPending = 0;
    int isTcpRx = 0;
    analyzerCtrl_t analyzer;
    speedSvcVersion_t serverVersion = {0, 0, 0};
    uint32_t socketStartTime;
    int ret;
    int isIpv6;
    int kbps;
    int udp_rcv_error;

    __info("Client " CMD_VERSION_FMT, SPEEDSVC_VERSION);

    __debug("mode %u, server_ip %s, port %s, durationMsec %s, packetLength %s, rateKbps %s, "
            "algorithm %u, nbrOfSteps %s, lossPercent %s, latencyTolerancePct %s\n",
            mode, server_ip, port, durationMsec, packetLength, rateKbps,
            algorithmType, nbrOfSteps, lossPercent, latencyTolerancePct);

    /* Initialize client */

    __clientInit(server_ip, atoi(port), &tcpSock, &serverSockAddr);

    isIpv6 = serverSockAddr.ss_family == AF_INET6;

    /* if rateKbps is zero, try to determine the maximum rate speedservice
       can handle for the given server */
    kbps = atoi(rateKbps);
#ifdef CC_BRCM_CPE
    {
        char intfName[IFNAMSIZ] = {0};
        char intfIp[INET6_ADDRSTRLEN] = {0};
        int upSpeed = 0;
        int downSpeed = 0;

        bcmNet_getRouteInfoToServer(server_ip, intfName, intfIp, &upSpeed, &downSpeed);
        if (kbps == 0) {
            if ((mode == TEST_MODE_SEND_US) || (mode == TEST_MODE_BW_US)) {
                kbps = upSpeed;
            } else {
                kbps = downSpeed;
            }
        }
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#ifdef SUPPORT_WEB_SOCKETS
        /* Notify websocket about the local interface and routing information that
           can reach to the given server */
        {
            FILE *fp = fopen(SPDSVC_EVENT_FILE, "w");
            if( fp != NULL )
            {
                fprintf(fp,"Info %s %s %d %d", intfName, intfIp, upSpeed, downSpeed);
                fclose(fp);
            }
            else
            {
                __error("fopen SPDSVC_EVENT_FILE fail!\n");
            }

#if !defined(CONFIG_BRCM_OPENWRT)
            __sendCmsEvent(CMS_MSG_SPDSVC_DIAG_EVENT, EID_WEBSOCKD);
#else
            __sendUbusEvent();
#endif  /* CONFIG_BRCM_OPENWRT */

        }
#endif  /* SUPPORT_WEB_SOCKETS */
#endif  /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */
    }
#endif  /* CC_BRCM_CPE */

    __initTestParams(algorithmType, atoi(nbrOfSteps), atoi(durationMsec),
                     atoi(packetLength), kbps,
                     isIpv6 ? PACKET6_OVERHEAD_DEFAULT : PACKET_OVERHEAD_DEFAULT,
                     lossPercent ? atoi(lossPercent) : 0,
                     latencyTolerancePct ? atoi(latencyTolerancePct) : -1,
                     sustRateDurationMsec ? atoi(sustRateDurationMsec) : 0,
                     sustRateThresh ? atoi(sustRateThresh) : 0,
                     peakRateFactor ? atoi(peakRateFactor) : 0, isIpv6, mode);

    /* Receive message */

    socketStartTime = __usecClock();

    timeout_count = 0;
    udp_rcv_error = 0;

    while(1)
    {
        uint32_t socketEndTime;
        uint32_t socketInterval;

        FD_ZERO(&rset);

        if(udpSock != -1)
        {
            FD_SET(udpSock, &rset);
        }

        maxfdp1 = max(tcpSock, udpSock) + 1;
        FD_SET(tcpSock, &rset);

        tv.tv_sec = SOCKET_TIMEOUT_SEC;
        tv.tv_usec = 0;

        ret = select(maxfdp1, &rset, NULL, NULL, &tv);

        /* Calculate socket timeout */
        socketEndTime = __usecClock();
        socketInterval = socketEndTime - socketStartTime;

        if(!ret || (socketInterval > (SOCKET_TIMEOUT_SEC * 1000000)))
        {
            socketStartTime = __usecClock();

            __info("Timeout! (%u, %d)\n", socketInterval, ret);

            if(udpSpeedAckPending)
            {
                /******************* SPEED *******************/

                msgLen = snprintf(buffer_g, BUFFSIZE, CMD_SPEED_FMT);

                __udpSend(udpSock, &udpServerSockAddr, buffer_g, msgLen);

                __debug("UDP Retransmission: SPEED\n");
            }

            if(udpTrainAckPending)
            {
                /******************* TRAIN *******************/

                snprintf(buffer_g, BUFFSIZE, CMD_TRAIN_FMT);

                __cmdTrainPadding(buffer_g, params.length+1);

                __udpSend(udpSock, &udpServerSockAddr, buffer_g, params.length);

                __debug("UDP Retransmission: TRAIN\n");
            }

            if(++timeout_count < SOCKET_TIMEOUT_MAX)
            {
                continue;
            }
            else
            {
                __error("Exceeded timeout limit, aborting (%d)\n", timeout_count);

                goto out;
            }
        }

        if(ret < 0)
        {
            if(errno == EINTR)
            {
                continue;
            }
            else
            {
                __error("select() returned error: %s\n", strerror(errno));

                params.state = TESTSTATE_ERROR;

                goto out;
            }
        }

        socketStartTime = __usecClock();

        while((udpSock != -1 && FD_ISSET(udpSock, &rset)) ||
              FD_ISSET(tcpSock, &rset))
        {
            if(udpSock != -1 && FD_ISSET(udpSock, &rset))
            {
                struct sockaddr_storage udpRxSockAddr = {};
                unsigned int clientLen = sizeof(struct sockaddr_storage);

                if((msgLen = recvfrom(udpSock, buffer_g, BUFFSIZE, 0,
                                      (struct sockaddr *)&udpRxSockAddr, &clientLen)) < 0)
                {
                    udp_rcv_error++;
                    if ((errno != EAGAIN) || (udp_rcv_error > UDPRCV_MAXERROR))
                        __die("Failed to receive UDP message");
                    else
                    {
                        // allow test to proceed, this error can occur when the server is overloaded
                        FD_CLR(udpSock, &rset);
                        __usecSleep(10);
                        continue;
                    }
                }

                /* Check that client and server are using the same socket */
                if(memcmp(&udpServerSockAddr, &udpRxSockAddr, clientLen))
                {
                    __die("Received a packet from an unexpected server");
                }

                FD_CLR(udpSock, &rset);

                isTcpRx = 0;
            }
            else if(FD_ISSET(tcpSock, &rset))
            {
                msgLen = __recvMessage(tcpSock, buffer_g, BUFFSIZE);
                if(msgLen < 0)
                {
                    __error("Could not receive Message from Server\n");
                    params.state = TESTSTATE_ERROR;

                    goto out;
                }

                FD_CLR(tcpSock, &rset);

                isTcpRx = 1;
            }
            else
            {
                __die("Invalid Socket");
            }

            __getCommand(buffer_g, cmd);

#if defined(CC_SPEEDSVC_DEBUG)
            if(strcmp(CMD_STREAM, cmd))
            {
                __debug("%s <-- %s", isTcpRx ? "TCP" : "UDP", buffer_g);
            }
#endif

            // socket has activity, reset no activity time out
            timeout_count = 0;
            udp_rcv_error = 0;

            /* Parse Command */

            if(!strcmp(CMD_VERSION, cmd))
            {
                char serverVersionString[VERSION_STR_SIZE];

                if(sscanf(buffer_g, CMD_VERSION_FMT, serverVersionString) < 1)
                {
                    __die(CMD_VERSION);
                }

                __getVersion(serverVersionString, &serverVersion);

                __info("Server " CMD_VERSION_FMT, serverVersionString);

                if(serverVersion.id < __versionId(1, 1))
                {
                    if(params.algorithm == ALGORITHM_RXRATE)
                    {
                        __die("rxrate algorithm is not supported by server");
                    }

                    if(params.algorithm == ALGORITHM_RAMP)
                    {
                        __die("ramp algorithm is not supported by server");
                    }
                }

                /* Establish an UDP Data Connection with the Server */

                /******************* DATA *******************/

                msgLen = snprintf(buffer_g, BUFFSIZE, CMD_DATA_FMT, SPEEDSVC_VERSION);

                if(__send(tcpSock, buffer_g, msgLen, 0) != msgLen)
                {
                    __die(CMD_DATA);
                }
            }
            else if(!strcmp(CMD_REDIRECT, cmd))
            {
                char redirectServerIpAddr[NI_MAXHOST];
                unsigned int redirectServerPortNbr;

                if(sscanf(buffer_g, CMD_REDIRECT_FMT, redirectServerIpAddr, &redirectServerPortNbr) < 2)
                {
                    __die("Invalid Message Format");
                }

                __info("Redirect Server: %s:%u\n", redirectServerIpAddr, redirectServerPortNbr);

                close(tcpSock);

                if(udpSock != -1)
                {
                    __die("REDIRECT while UDP socket is open");
                }

                /* Re-Initialize client */

                __clientInit(redirectServerIpAddr, redirectServerPortNbr, &tcpSock, &serverSockAddr);
            }
            else if(!strcmp(CMD_DATA_ACK, cmd))
            {
                if(sscanf(buffer_g, CMD_DATA_ACK_FMT, udpServerIpAddr, &udpServerPortNbr) < 2)
                {
                    __die("Invalid Message Format");
                }

                __info("Server UDP Socket: %s:%u\n", udpServerIpAddr, udpServerPortNbr);

                /* Create UDP Socket */

                udpSock = __clientUdpSocket(udpServerIpAddr, udpServerPortNbr, &udpServerSockAddr);

                /******************* SPEED *******************/

                msgLen = snprintf(buffer_g, BUFFSIZE, CMD_SPEED_FMT);

                __udpSend(udpSock, &udpServerSockAddr, buffer_g, msgLen);

                udpSpeedAckPending = 1;
            }
            else if(!strcmp(CMD_SPEED_ACK, cmd))
            {
                if(udpSpeedAckPending)
                {
                    char udpClientIpAddr[NI_MAXHOST] = {};
                    uint32_t duration;

                    udpSpeedAckPending = 0;

                    /* Get Client UDP socket info */

                    __getUdpSocketAddr(tcpSock, udpSock, &udpClientSockAddr, udpClientIpAddr);

                    __info("Client UDP Socket: %s:%u\n", udpClientIpAddr, __getPort(&udpClientSockAddr));

                    /* Get Session ID */

                    if(sscanf(buffer_g, CMD_SPEED_ACK_FMT, &sessionId) < 1)
                    {
                        __die("Invalid CMD_SPEED_ACK_FMT Format");
                    }

                    __debug("Session ID: %u\n", sessionId);

                    /******************* PREPARE *******************/

                    __setNbrOfPackets(&params);

                    if(serverVersion.id < __versionId(1, 1))
                    {
                        duration = params.msec / 1000; // seconds
                    }
                    else
                    {
                        duration = params.msec; // milliseconds
                    }

                    msgLen = snprintf(buffer_g, BUFFSIZE, CMD_PREPARE_FMT, sessionId, mode,
                                      params.packets, params.length, params.kbps, duration);

                    if(__send(tcpSock, buffer_g, msgLen, 0) != msgLen)
                    {
                        __die(CMD_PREPARE);
                    }
                }
            }
            else if(!strcmp(CMD_PREPARE_ACK, cmd))
            {
#if defined(CC_SPEEDSVC_OFFLOAD)
                if(offload_g)
                {
                    spdsvc_config_t config = {};

                    config.mode = SPDSVC_MODE_STANDARD;

                    if(udpClientSockAddr.ss_family == AF_INET)
                    {
                        config.socket.local_ip_addr.family = SPDSVC_FAMILY_IPV4;
                        config.socket.local_ip_addr.ipv4.u32 = ntohl(((struct sockaddr_in *)&udpClientSockAddr)->sin_addr.s_addr);
                        config.socket.remote_ip_addr.family = SPDSVC_FAMILY_IPV4;
                        config.socket.remote_ip_addr.ipv4.u32 = ntohl(((struct sockaddr_in *)&udpServerSockAddr)->sin_addr.s_addr);
                    }
                    else
                    {
                        config.socket.local_ip_addr.family = SPDSVC_FAMILY_IPV6;
                        memcpy(config.socket.local_ip_addr.ipv6.u8,
                               ((struct sockaddr_in6 *)&udpClientSockAddr)->sin6_addr.s6_addr, sizeof(config.socket.local_ip_addr.ipv6.u8));
                        config.socket.remote_ip_addr.family = SPDSVC_FAMILY_IPV6;
                        memcpy(config.socket.remote_ip_addr.ipv6.u8,
                               ((struct sockaddr_in6 *)&udpServerSockAddr)->sin6_addr.s6_addr, sizeof(config.socket.remote_ip_addr.ipv6.u8));
                    }
                    config.socket.local_port_nbr = __getPort(&udpClientSockAddr);
                    config.socket.remote_port_nbr = udpServerPortNbr;
                    if(mode == TEST_MODE_SEND_US ||
                       mode == TEST_MODE_BW_US)
                    {
                        config.dir = SPDSVC_DIRECTION_US;
                    }
                    else
                    {
                        config.dir = SPDSVC_DIRECTION_DS;
                    }

                    __spdsvc_enable(&config);
                }
                else
#endif
                {
                    if(mode == TEST_MODE_SEND_DS ||
                       mode == TEST_MODE_BW_DS)
                    {
                        __startPacketAnalyzer(&analyzer, &params);
                    }
                }

                if(serverVersion.id > __versionId(1, 0))
                {
                    /******************* TRAIN *******************/

                    snprintf(buffer_g, BUFFSIZE, CMD_TRAIN_FMT);

                    __cmdTrainPadding(buffer_g, params.length+1);

                    __udpSend(udpSock, &udpServerSockAddr, buffer_g, params.length);

                    udpTrainAckPending = 1;
                }
                else
                {
                    /******************* START *******************/

                    msgLen = snprintf(buffer_g, BUFFSIZE, CMD_START_FMT_1_0, sessionId);

                    if(__send(tcpSock, buffer_g, msgLen, 0) != msgLen)
                    {
                        __die(CMD_START);
                    }
                }
            }
            else if(!strcmp(CMD_TRAIN_ACK, cmd))
            {
                if(udpTrainAckPending)
                {
                    udpTrainAckPending = 0;

#if defined(CC_SPEEDSVC_OFFLOAD)
                    if(offload_g)
                    {
                        spdsvc_config_t config = {};

                        // Update the payload overhead size
                        ret = spdsvc_getOverhead(&config, &params.overhead);
                        if(ret)
                        {
                            __die("spdsvc_getOverhead");
                        }

                        __debug("Offload Overhead: %u\n", params.overhead);
                    }
#endif
                    /******************* START *******************/

                    __setNbrOfPackets(&params);

                    msgLen = snprintf(buffer_g, BUFFSIZE, CMD_START_FMT, sessionId, params.overhead, params.packets);

                    if(__send(tcpSock, buffer_g, msgLen, 0) != msgLen)
                    {
                        __die(CMD_START);
                    }
                }
            }
            else if(!strcmp(CMD_START_ACK, cmd))
            {
                struct itimerspec its;
                int ret;

                ret = __startTest(0, mode, tcpSock, udpSock, &udpServerSockAddr, &params);
                if(ret)
                {
                    __die("__startTest");
                }

                /******************* LATENCY *******************/

                /* Initialize the Latency measurement timer */

                latencyCtrl_g.active = 1;

                latencyCtrl_g.udpSock = udpSock;
                latencyCtrl_g.udpSockAddr = udpServerSockAddr;
                latencyCtrl_g.length = params.length;
                memset(latencyCtrl_g.buffer, CMD_PADDING, BUFFSIZE);
                latencyCtrl_g.txPackets = 0;

                its.it_value.tv_sec = 0;
                its.it_value.tv_nsec = LATENCY_INTERVAL_MSEC * 1000000; // ms
                its.it_interval.tv_sec = its.it_value.tv_sec; // cyclic
                its.it_interval.tv_nsec = its.it_value.tv_nsec;

                __timerCreate(&its, &latencyCtrl_g.timerid, __latencyTimerHandler, TIMER_SIGNAL_LATENCY, &latencyCtrl_g);
            }
            else if(!strcmp(CMD_STREAM, cmd) && !offload_g)
            {
                if(!analyzer.rxPackets)
                {
                    analyzer.startTime = __usecClock();
                }
                else
                {
                    analyzer.endTime = __usecClock();
                }

                analyzer.rxPackets++;
                analyzer.rxBytes += msgLen;
            }
            else if(!strcmp(CMD_LATENCY_ACK, cmd))
            {
                if(latencyCtrl_g.active)
                {
                    uint32_t endTime = __usecClock();
                    long long unsigned int timeStamp;
                    uint32_t startTime;
                    uint32_t serverRunning;
                    uint32_t running;

                    if(sscanf(buffer_g, CMD_LATENCY_ACK_FMT, &timeStamp, &serverRunning) < 2)
                    {
                        __die(CMD_LATENCY_ACK);
                    }

                    startTime = (uint32_t)timeStamp;

                    params.latencySamples++;
                    params.cumLatency += (endTime - startTime);

//                    __info("samples %u, cumLatency %u, startTime %u, endTime %u\n", params.latencySamples, params.cumLatency, startTime, endTime);

                    if(mode == TEST_MODE_SEND_US ||
                       mode == TEST_MODE_BW_US)
                    {
#if defined(CC_SPEEDSVC_OFFLOAD)
                        if(offload_g)
                        {
                            spdsvc_config_t config = {};
                            spdsvc_result_t result;
                            int ret;

                            ret = spdsvc_getResult(&config, &result);
                            if(ret)
                            {
                                __die("spdsvc_getResult");
                            }

                            running = result.running;
                        }
                        else
#endif
                        {
                            running = generator_g.packets ? 1 : 0;
                        }
                    }
                    else
                    {
                        running = serverRunning;
                    }

                    if(!running)
                    {
                        /* Test Done */

                        latencyCtrl_g.active = 0;

                        if(timer_delete(latencyCtrl_g.timerid) < 0)
                        {
                            __die("Latency timer_delete");
                        }

                        /******************* READY *******************/

                        msgLen = snprintf(buffer_g, BUFFSIZE, CMD_READY_FMT, sessionId);

                        if(__send(tcpSock, buffer_g, msgLen, 0) != msgLen)
                        {
                            __die(CMD_READY);
                        }
                    }
                }
            }
            else if(!strcmp(CMD_READY_ACK, cmd))
            {
                int testComplete = 0;
                stepResults_t res;

                __getStepResults(mode, serverVersion, &analyzer, &res);

                if(mode == TEST_MODE_BW_US ||
                   mode == TEST_MODE_BW_DS)
                {
                    ret = __runBwAlgorithm(&res);
                    if(ret)
                    {
                        goto out;
                    }

                    if(++params.step == params.maxSteps || params.minKbps == params.maxKbps)
                    {
                        params.payloadKbps = ((uint64_t)((uint64_t)params.bestKbps * params.length) /
                                              (params.overhead + params.length));

                        testComplete = 1;
                    }
                    else
                    {
                        /******************* PREPARE *******************/

                        uint32_t duration;

                        __setNbrOfPackets(&params);

                        if(serverVersion.id < __versionId(1, 1))
                        {
                            duration = params.msec / 1000; // seconds
                        }
                        else
                        {
                            duration = params.msec; // milliseconds
                        }

                        snprintf(buffer_g, BUFFSIZE, CMD_PREPARE_FMT, sessionId, mode,
                                 params.packets, params.length, params.kbps, duration);

                        msgLen = strlen(buffer_g);

                        if(__send(tcpSock, buffer_g, msgLen, 0) != msgLen)
                        {
                            __die(CMD_PREPARE);
                        }
                    }
                }
                else // SEND
                {
                    params.bestKbps = params.kbps;
                    params.bestRxKbps = res.rxKbps;
                    params.payloadKbps = ((uint64_t)((uint64_t)params.bestRxKbps * params.length) /
                                          (params.overhead + params.length));
                    params.bestRxTimeUsec = res.rxTimeUsec;
                    params.bestLatency = res.avgLatency;
                    params.minLoss = res.loss;

                    testComplete = 1;
                }

                if(testComplete)
                {
                    __printResults(mode, params.bestKbps, params.minLoss, params.bestLatency,
                                   res.rxPackets, res.rxBytes, latencyCtrl_g.txPackets, params.latencySamples,
                                   params.bestRxKbps, params.bestRxTimeUsec, params.overhead, params.payloadKbps);

                    params.state = TESTSTATE_COMPLETE;

                    /******************* END *******************/

                    if(serverVersion.id > __versionId(1, 0))
                    {
                        msgLen = snprintf(buffer_g, BUFFSIZE, CMD_END_FMT, sessionId,
                                          params.bestKbps, params.minLoss, params.bestLatency,
                                          res.rxPackets, res.rxBytes, latencyCtrl_g.txPackets, params.latencySamples,
                                          params.bestRxKbps, params.bestRxTimeUsec, params.overhead, params.payloadKbps);
                    }
                    else
                    {
                        msgLen = snprintf(buffer_g, BUFFSIZE, CMD_END_FMT_1_0, sessionId,
                                          params.bestKbps, params.minLoss, params.bestLatency,
                                          res.rxPackets, res.rxBytes, latencyCtrl_g.txPackets, params.latencySamples);
                    }

                    if(__send(tcpSock, buffer_g, msgLen, 0) != msgLen)
                    {
                        __die(CMD_END);
                    }
                }
            }
            else if(!strcmp(CMD_END_ACK, cmd))
            {
                goto out;
            }
            else
            {
                if(isTcpRx)
                {
                    buffer_g[CMDSIZE-1] = '\0';
                    __error("Invalid Command: %s, '%s'\n", isTcpRx ? "TCP" : "UDP", buffer_g);

                    __dumpBuffer((uint8_t *)buffer_g, CMDSIZE);

                    params.state = TESTSTATE_ERROR;

                    goto out;
                }
            }
        }
    }

out:
#if defined(CC_SPEEDSVC_OFFLOAD)
    __spdsvc_disable();
#endif

    close(tcpSock);

    if(udpSock != -1)
    {
        close(udpSock);
    }
}

static void terminateSignalHandler(int sig_num)
{
    __print("Speed Service terminate: %d\n", sig_num);

#if defined(CC_SPEEDSVC_OFFLOAD)
    __spdsvc_disable();
#endif
}

static int __initSignals(void)
{
    struct sigaction sa;
    int ret;

    sa.sa_handler = terminateSignalHandler;
    sa.sa_flags = SA_RESETHAND;
    sigemptyset(&sa.sa_mask);
    
    ret = sigaction(SIGTERM, &sa, NULL);
    if(ret)
    {
        return ret;
    }

    ret = sigaction(SIGINT, &sa, NULL);
    if(ret)
    {
        return ret;
    }

    return ret;
}

static algorithm_t __getAlgorithm(char *algorithmName)
{
    if(!strcmp("bin", algorithmName))
    {
        return ALGORITHM_BIN;
    }
    else if(!strcmp("fast", algorithmName))
    {
        return ALGORITHM_FAST;
    }
    else if(!strcmp("ramp", algorithmName))
    {
        return ALGORITHM_RAMP;
    }
    else if(!strcmp("rxrate", algorithmName))
    {
        return ALGORITHM_RXRATE;
    }
    else if(!strcmp("dualrate", algorithmName))
    {
        return ALGORITHM_DUAL_RATE_PEAK;
    }
    else
    {
        return ALGORITHM_MAX;
    }
}

int main(int argc, char *argv[])
{
    struct sched_param schedp = { .sched_priority = 1 };

    sched_setscheduler(0, SCHED_FIFO, &schedp);

    __getVersion(SPEEDSVC_VERSION, &myVersion_g);

    __initSignals();

    if(argc >= 2)
    {
        if(!strcmp(argv[1], "server") || !strcmp(argv[1], "server-sw"))
        {
            // Server mode is the most simple, does not require any CMS or BDK
            // args or initialization.  Deal with server mode first.
#if defined(CC_SPEEDSVC_OFFLOAD)
            if(!strcmp(argv[1], "server"))
            {
                // server means do offload, server-sw means don't do offload
                offload_g = 1;
            }
#endif
            if(argc == 2)
            {
                server(SPDSVC_DEFAULT_TCP_PORT, SPDSVC_DEFAULT_UDP_PORT, NULL);
            }
            else if(argc == 4)
            {
                server(argv[2], argv[3], NULL);
            }
            else if(argc == 5)
            {
                server(argv[2], argv[3], argv[4]);
            }
            else
            {
                showUsage(argv[0]);
            }
        }
        else if(!strcmp(argv[1], "client") || !strcmp(argv[1], "client-sw"))
        {
            testMode_t mode;

#if defined(CC_SPEEDSVC_OFFLOAD)
            if(!strcmp(argv[1], "client"))
            {
                // client means do offload, client-sw means don't do offload.
                offload_g = 1;
            }
#endif

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
            // when speedsvc is launched from rutSpdsvc_runSpeedService(),
            // the last argument will be 'fromCMS' or 'fromBDK'.  This tells
            // speedsvc to send updates to ssk and websockd on the CMS msg bus.
            if (strncmp(argv[argc-1], "fromCMS", 7) == 0)
            {
                /* skip the last "fromCMS" argument */
                argc--;
                isFromCMS = 1;
            }
            else if (strncmp(argv[argc-1], "fromBDK", 7) == 0)
            {
                argc--;
                isFromBDK = 1;
            }
            else
            {
                // But if launched from command line, user does not add the
                // fromCMS or fromBDK args, so speedsvc does not send any
                // updates to ssk or websockd.
            }
            __initCMSorBDK(argv);
#endif

            if(!strcmp(argv[2], "send"))
            {
                if(argc != 9)
                {
                    showUsage(argv[0]);
                }

                if(!strcmp(argv[3], "us"))
                {
                    mode = TEST_MODE_SEND_US;
                }
                else if(!strcmp(argv[3], "ds"))
                {
                    mode = TEST_MODE_SEND_DS;
                }
                else
                {
                    showUsage(argv[0]);
                }

                client(mode, argv[4], argv[5], argv[6], argv[7], argv[8], ALGORITHM_MAX,
                       "0", "0", NULL, NULL, NULL, NULL);
            }
            else if(!strcmp(argv[2], "bw"))
            {
                algorithm_t algorithm;

                if(argc < 10)
                {
                    showUsage(argv[0]);
                }
 
                algorithm = __getAlgorithm(argv[9]);

                if(algorithm == ALGORITHM_MAX)
                {
                    __die("Invalid Algorithm Name");
                }

                if(!strcmp(argv[3], "us"))
                {
                    mode = TEST_MODE_BW_US;
                }
                else if(!strcmp(argv[3], "ds"))
                {
                    mode = TEST_MODE_BW_DS;
                }
                else
                {
                    showUsage(argv[0]);
                }

                if(algorithm == ALGORITHM_RXRATE)
                {
                    if(argc != 10)
                    {
                        showUsage(argv[0]);
                    }

                    client(mode, argv[4], argv[5], argv[6], argv[7], argv[8], algorithm,
                           "2", "0", NULL, NULL, NULL, NULL);
                }
                else if(algorithm == ALGORITHM_DUAL_RATE_PEAK)
                {
                    if(argc < 15 || argc > 16)
                    {
                        showUsage(argv[0]);
                    }

                    client(mode, argv[4], argv[5], argv[6], argv[7], argv[8], algorithm,
                           argv[13], argv[14], (argc == 16) ? argv[15] : NULL,
                           argv[10], argv[11], argv[12]);
                }
                else // ramp, fast, bin
                {
                    if(argc < 12 || argc > 13)
                    {
                        showUsage(argv[0]);
                    }

                    client(mode, argv[4], argv[5], argv[6], argv[7], argv[8], algorithm,
                           argv[10], argv[11], (argc == 13) ? argv[12] : NULL, NULL, NULL, NULL);
                }
            }
            else
            {
                showUsage(argv[0]);
            }
        }
        else
        {
            // First arg needs to be client, client-sw, server, or server-sw.
            showUsage(argv[0]);
        }
    }
    else
    {
        // Not enough args.
        showUsage(argv[0]);
    }

    __die(NULL);
    return 0;
}

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
static void __initCMSorBDK(char **argv)
{
    CmsRet ret = CMSRET_INTERNAL_ERROR;

    cmsLog_initWithName(EID_SPEEDSVC, argv[0]);

    if ((isFromCMS == 0) && (isFromBDK == 0))
    {
       // started on command line, don't initialize CMS msg bus.
       return;
    }

    if (isFromCMS)
    {
       ret = cmsMsg_initWithFlags(EID_SPEEDSVC, EIF_MULTIPLE_INSTANCES, &msgHandle);
    }
    else if (isFromBDK)
    {
       ret = cmsMsg_initOnBus(EID_SPEEDSVC, EIF_MULTIPLE_INSTANCES, DIAG_MSG_BUS, &msgHandle);
    }

    if (ret != CMSRET_SUCCESS)
    {
       cmsLog_error("Could not initialize CMS msg bus!");
       exit(-1);
    }

    return;
}

static void __cleanupCMSorBDK(void)
{
    if (msgHandle != NULL)
        cmsMsg_cleanup(&msgHandle);
    cmsLog_cleanup();
}

static void writeResultToFile(const char *filename)
{
    FILE *fp = NULL;

    /* write test result */
    fp = fopen(filename, "w");
    if( fp == NULL )
    {
        __error("writeResultToFile fopen fail!\n");
        return;
    }
    
    if (gTestParams_p)
    {
        switch (gTestParams_p->state)
        {
        case TESTSTATE_COMPLETE:
            {
                char runtime[BUFLEN_64];
                cmsTms_getXSIDateTime(0, runtime, BUFLEN_64);
                char *dir;
                if ((gTestParams_p->mode == TEST_MODE_SEND_US) ||
                    (gTestParams_p->mode == TEST_MODE_BW_US))
                {
                    dir = "upstream";
                }
                else
                {
                    dir = "downstream";
                }
                fprintf(fp,"%s %s %u %u %u %u %u %u %u %s",
                        MDMVS_COMPLETED,
                        runtime,
                        gTestParams_p->bestKbps,
                        gTestParams_p->payloadKbps,
                        gTestParams_p->minLoss,
                        gTestParams_p->bestLatency,
                        gTestParams_p->bestRxKbps,
                        gTestParams_p->bestRxTimeUsec,
                        gTestParams_p->overhead,
                        dir);
                break;
            }
        case TESTSTATE_ERROR:
            fprintf(fp,"%s\n", MDMVS_FAILED);
            break;
        case TESTSTATE_NONE:
        default:
            fprintf(fp,"%s\n", MDMVS_ERROR_REQUEST_ABORTED);
            break;
        }
    }
    else
    {
        fprintf(fp,"%s\n", MDMVS_ERROR_REQUEST_ABORTED);
    }
    fclose(fp);

    return;
}
#endif  /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */
