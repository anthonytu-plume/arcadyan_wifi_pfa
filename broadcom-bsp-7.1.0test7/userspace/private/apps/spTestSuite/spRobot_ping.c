/***********************************************************************
 *
 *  Copyright (c) 2019  Broadcom 
 *  All Rights Reserved
 *
<:label-BRCM:2019:proprietary:standard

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

#include <gio/gio.h>
#include <glib/gprintf.h>

#include <sys/param.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <sys/sysinfo.h>
#include <netinet/in.h>
#include <net/if.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <unistd.h>
#include <string.h>

#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <ctype.h>

#include "beep_common.h"
#include "spTestSuite.h"

#include "bdk_dbus.h"

#define CMD_MAX_PARMS 16

#if defined(SUPPORT_DM_LEGACY98) || defined(SUPPORT_DM_HYBRID) 
#define PING_DIAG_OBJECT   "InternetGatewayDevice.IPPingDiagnostics."
#elif defined(SUPPORT_DM_PURE181)
#define PING_DIAG_OBJECT   "Device.IP.Diagnostics.IPPing."
#else
/* Data Model type is unknown. default to HYBRID */
#define PING_DIAG_OBJECT   "InternetGatewayDevice.IPPingDiagnostics."
#endif

GMainLoop *ping_loop = NULL;
GThread   *ping_thread = NULL;

GMainLoop *pingDiag_loop = NULL;
GThread   *pingDiag_thread = NULL;

gint      ping_sequence = 0;

extern GDBusConnection *spRobot_connection;
extern char containerName[];

static GDBusProxy *proxy = NULL;

#define DEFDATALEN   (64 - 8)	/* default data length */
#define MAXIPLEN    	60
#define MAXICMPLEN   76
#define	TIMEOUT		4
static int ping_id = 0;

typedef struct {
    int s;
    int datalen;
    struct sockaddr_in whereto;
    unsigned short seq;
    unsigned short id;
    char outpack[256];
} pinger_t;

static int pinger(pinger_t *);
static gboolean isValidIPv4Address(char *input);
static int start_ping_diag_test(GVariantBuilder *params);
static int get_ping_diag_result(GVariantBuilder *name, GVariant **result);

/* Compute INET checksum */
#define checksum inet_cksum


/*---------------------------------------------------------------------------*/

int inet_cksum(u_short *addr, int len)
{
    unsigned short sum16 = 0;
    unsigned int sum32 = 0;
    while (len > 1)
    {
       sum32 += *addr++;
       len -= 2;
    }
    if (len == 1)
    {
       sum32 += *(unsigned char *) addr;
    }
    while (sum32 >> 16)
    {
       sum32 = (sum32 >> 16) + (sum32 & 0xFFFF);
    }
    sum16 = (unsigned short) (sum32 & 0xFFFF);
    return ~sum16;
}

int icmp_ping(unsigned int dst, int seq, int timeout)
{
    fd_set fdmask;
    unsigned int packetlen, hold, cc, fromlen;
    pinger_t pc;
    struct sockaddr_in from, *to;
    struct timeval select_timeout;
    struct icmp *icp;
    char *packet;

    memset((char *)&pc, 0, sizeof(pc));
    pc.datalen = DEFDATALEN;

    to = (struct sockaddr_in *)&pc.whereto;
    to->sin_family = AF_INET;
    to->sin_addr.s_addr = dst;

    packetlen = pc.datalen + MAXIPLEN + MAXICMPLEN;
    if (!(packet = (char *)malloc(packetlen))) {
        printf("\n\rping: out of memory\n");
        return -1;
    }

    if ((pc.s = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP)) < 0) {
        printf("\n\rping: socket error\n");
        free(packet);
        return -1;
    }

    hold = 4096;
    if (setsockopt(pc.s, SOL_SOCKET, SO_RCVBUF, (char *)&hold, sizeof(hold)) < 0)
    {
        fprintf(stderr, "setsockopt error: errno:%d", errno);
        free(packet);
        close(pc.s);
        return -1;
    }

    pc.seq = seq & 0xffff;
    pc.id  = getpid() & 0xffff;

    /* send the ping message */
    if (pinger(&pc) < 0) {
        free(packet);
        close(pc.s);
        return -1;
    }

    FD_ZERO(&fdmask);
    FD_SET(pc.s, &fdmask);
    select_timeout.tv_sec = 0;
    select_timeout.tv_usec = timeout * 1000;
    if (select(pc.s + 1, (fd_set *)&fdmask,
                NULL,	NULL, &select_timeout) >= 1) {
        fromlen = sizeof(from);
        if ((cc = recvfrom(pc.s, (char *)packet, packetlen, 0,
                        (struct sockaddr *)&from, &fromlen)) <= 0) {
            free(packet);
            close(pc.s);
            return -2;
        }
        else  {
            icp = (struct icmp *) (((packet[0] & 0xf) << 2) + packet);

            if ((icp->icmp_seq == pc.seq) && (icp->icmp_id == pc.id)) {
                free(packet);
                close(pc.s);
                return 0;
            }

        }
    }

    free(packet);
    close(pc.s);
    return -1;
}

int pinger(pinger_t *pc)
{
    register struct icmp *icp;
    register int cc;

    icp = (struct icmp *)pc->outpack;
    icp->icmp_type = ICMP_ECHO;
    icp->icmp_code = 0;
    icp->icmp_cksum = 0;
    icp->icmp_seq = pc->seq;
    icp->icmp_id = pc->id;            /* ID */

    cc = pc->datalen + 8;            /* skips ICMP portion */

    /* compute ICMP checksum here */
    icp->icmp_cksum = checksum((unsigned short *)icp, cc);

    /* Record sequence number for FW check smurf attack */
    ping_id = pc->id;
    if (sendto(pc->s, (char *)pc->outpack,
                cc, 0, (struct sockaddr *)&pc->whereto,
                sizeof(struct sockaddr_in)) < 0) {
        printf("\n\rping: sendto error\n");
        return -1;
    }
    return (0);
}

gboolean ping_action(gpointer user_data)
{
    int ip[4] = {0};
    unsigned int dst = 0;
    int ret, timeout = 300;  //300ms
    gint64 time1, time2;

    if (!isValidIPv4Address((char*)user_data))
    {
        fprintf(stderr, "Invalid IP Address format\n");
        g_main_loop_quit(ping_loop);
        ping_sequence = 0;
        return FALSE;
    }

    sscanf((char*)user_data, "%d.%d.%d.%d", &ip[0], &ip[1], &ip[2], &ip[3]);
    dst = ((ip[0] & 0xFF) << 24) + ((ip[1] & 0xFF) << 16) + ((ip[2] & 0xFF) << 8) + (ip[3] & 0xFF);

    if (ping_sequence >= 5)
    {
        g_main_loop_quit(ping_loop);
        ping_sequence = 0;
        return FALSE;
    }

    time1 = g_get_real_time();
    ret = icmp_ping(htonl(dst), ping_sequence++, timeout);
    if (ret == 0)
    {
        time2 = g_get_real_time();
        printf("seq %u: rtt=%.3fms\n", ping_sequence, (double)((time2 - time1) * 0.001));
    }
    else if (ret == -2)
        fprintf(stderr, "seq %u: timeout\n", ping_sequence);
    else
        fprintf(stderr, "ping (%s) fail! ret=%d\n", (char *)user_data, ret);

    return TRUE;
}


gboolean pingDiag_action(gpointer user_data)
{
    int  i, ret = 0;
    gboolean   done = FALSE;
    gulong  testTime = 0;
    GVariantBuilder  *params = NULL;
    GVariantBuilder  *names = NULL;
    GVariant   *result = NULL;
    GVariantIter  *iter = NULL;
    const gchar   *response = NULL;
    const gchar   *strName = NULL, *strType = NULL, *strValue = NULL;

    if (!isValidIPv4Address((char*)user_data))
    {
        fprintf(stderr, "Invalid IP Address format\n");
        g_main_loop_quit(pingDiag_loop);
        return FALSE;
    }

    /* initialize variant builder */
    params = g_variant_builder_new (G_VARIANT_TYPE ("a*"));
    g_variant_builder_add (params, "(sss)",
                           PING_DIAG_OBJECT"Host",
                           "string",
                           (char *)user_data);
    g_variant_builder_add (params, "(sss)",
                           PING_DIAG_OBJECT"NumberOfRepetitions",
                           "unsignedInt",
                           "3");
    g_variant_builder_add (params, "(sss)",
                           PING_DIAG_OBJECT"Timeout",
                           "unsignedInt",
                           "300");  /* 300ms */
    g_variant_builder_add (params, "(sss)",
                           PING_DIAG_OBJECT"DataBlockSize",
                           "unsignedInt",
                           "38");
    g_variant_builder_add (params, "(sss)",
                           PING_DIAG_OBJECT"DSCP",
                           "unsignedInt",
                           "0");
    g_variant_builder_add (params, "(sss)",
                           PING_DIAG_OBJECT"DiagnosticsState",
                           "string",
                           "Requested");

    ret = start_ping_diag_test(params);
    g_variant_builder_unref (params);
    if (ret != 0)
    {
        fprintf(stderr, "pingDiag (%s) fail! ret=%d\n", (char *)user_data, ret);
        g_object_unref (proxy);

        g_main_loop_quit(pingDiag_loop);
        return FALSE;
    }

    /* wait for test complete then read test results */
    testTime = 3 * 300 * 1000;   /* numberOfRepetitions * timeout * 1000 */
    for (i = 0; !done && (i < 5); i++)
    {
        g_usleep (testTime);

        if (result != NULL)
        {
            g_variant_unref (result);
        }

        /* initialize variant builder.  GIO needs a new builder every loop. */
        names = g_variant_builder_new (G_VARIANT_TYPE ("as"));
        g_variant_builder_add (names, "s", PING_DIAG_OBJECT);

        /* read test results */
        ret = get_ping_diag_result(names, &result);
        if (ret == 0)
        {
            g_variant_get(result, "(a*su)", &iter, &response, &ret);

            if (ret == 0)
            {
                const gchar *profile = NULL;
                const gboolean writable = 0, isPassword = 0;

                while (g_variant_iter_loop(iter, "(&s&s&s&sbb)",
                          &strName, &strType, &strValue, &profile,
                          &writable,&isPassword))
                {
                    if (strstr(strName, "DiagnosticsState") &&
                        strcmp(strValue, "Requested") &&
                        strcmp(strValue, "Ping_InProgress"))
                    {
                        done = TRUE;
                        break;
                    }
                }
            }

            if (done == FALSE)
            {
                g_variant_unref(result);
                result = NULL;
            }

            g_variant_iter_free (iter);
        }

        g_variant_builder_unref (names);
    } /* for */

    /* display result information */
    g_variant_get (result, "(a*su)", &iter, &response, &ret);

    if (response != NULL)
    {
        g_print ("   %s Return code %d\n\n", response, ret);

        i = 1;
        while (g_variant_iter_loop (iter, "(&s&s&s)", &strName, &strType, &strValue))
        {
            if (strName && strName[0] != 0)
            {
                g_print ("[#%d]name:%s type:%s value:%s\n", i, strName, strType, strValue);
                i++;
            }
        }
    }

    if (iter != NULL)
    {
        g_variant_iter_free (iter);
        iter = NULL;
    }

    if (result != NULL)
    {
        g_variant_unref (result);
        result = NULL;
    }

    if (proxy != NULL)
    {
        g_object_unref (proxy);
        proxy = NULL;
    }

    g_main_loop_quit (pingDiag_loop);

    return TRUE;

}  /* End of pingDiag_action() */


gboolean isValidIPv4Address(char *input)
{
    gboolean ret = TRUE;
    char *pToken = NULL;
    char *pLast = NULL;
    char *endptr = NULL;
    char buf[16] = {0};
    unsigned int i, num;

    if (input == NULL || strlen(input) < 7 || strlen(input) > 15)
    {
        return FALSE;
    }

    /* need to copy since strtok_r updates string */
    strncpy(buf, input, 15);

    /* IP address has the following format
       xxx.xxx.xxx.xxx where x is decimal number */
    pToken = strtok_r(buf, ".", &pLast);

    errno = 0; /* set to 0 so we can detect ERANGE */
    num = strtoul(pToken, &endptr, 10);
    if ((errno != 0)|| (*endptr!='\0') || (num > 255))
    {
        ret = FALSE;
    }
    else
    {
        for ( i = 0; i < 3; i++ )
        {
            pToken = strtok_r(NULL, ".", &pLast);
            errno = 0;
            num = strtoul(pToken, &endptr, 10);

            if ((errno != 0)|| (*endptr!='\0') || (num > 255))
            {
                ret = FALSE;
                break;
            }
        }
    }

    return ret;

}  /* End of isValidIPv4Address() */


static int start_ping_diag_test(GVariantBuilder *params)
{
    guint32 flags = 0; 
    guint32 ret = 0;
    GVariant *result = NULL;
    GError *error = NULL;

    /* get synchronous proxy */
    proxy = g_dbus_proxy_new_sync (spRobot_connection,
                                   G_DBUS_PROXY_FLAGS_DO_NOT_AUTO_START,
                                   NULL,
                                   SYSMGMT_MD_BUS_NAME,
                                   SYSMGMT_MD_OBJECT_PATH,
                                   SYSMGMT_MD_INTERFACE_NAME,
                                   NULL,
                                   &error);
    g_assert_no_error (error);

    /* call SetParameterValues method synchronously */
    result = g_dbus_proxy_call_sync (proxy,
                                     "setParameterValues",
                                     g_variant_new("(a*u)", params, flags),
                                     G_DBUS_CALL_FLAGS_NONE,
                                     -1,
                                     NULL,
                                     &error);
    if (error != NULL)
    {
        g_print ("g_dbus_proxy_call_sync error: %s\n", error->message);
        g_error_free (error);
        ret = -1;
    }
    else
    {
        const gchar   *response = NULL;
        GVariantIter  *error_list = NULL;

        /* display result information */
        g_variant_get(result, "(a*&su)", &error_list, &response, &ret);
        g_print ("   %s Return code %d\n", response, ret);

        if (ret != 0)
        {
            int i = 1;
            guint32   status = 0;
            const gchar  *strName = NULL;

            while (g_variant_iter_loop (error_list, "(&su)", &strName, &status))
            {
                if (status != 0)
                {
                    g_print ("[#%d]name:%s status:%d\n", i, strName, status);
                }
                i++;
            }
        }

        if (error_list != NULL)
        {
            g_variant_iter_free (error_list);
        }
    }

    if (result != NULL)
    {
        g_variant_unref (result);
        result = NULL;
    }

    if (proxy != NULL)
    {
        g_object_unref (proxy);
        proxy = NULL;
    }

    return ret;

}  /* End of start_ping_diag_test() */


static int get_ping_diag_result(GVariantBuilder *names, GVariant **result)
{
    GError  *error = NULL;
    guint32 flags = 0; 
    gboolean nextLevel = 0;

    /* get synchronous proxy */
    proxy = g_dbus_proxy_new_sync (spRobot_connection,
                                   G_DBUS_PROXY_FLAGS_DO_NOT_AUTO_START,
                                   NULL,
                                   SYSMGMT_MD_BUS_NAME,
                                   SYSMGMT_MD_OBJECT_PATH,
                                   SYSMGMT_MD_INTERFACE_NAME,
                                   NULL,
                                   &error);
    g_assert_no_error (error);

    /* call GetParameterValues method synchronously */
    *result = g_dbus_proxy_call_sync (proxy,
                                      "getParameterValues",
                                      g_variant_new ("(asbu)", names, nextLevel, flags),
                                      G_DBUS_CALL_FLAGS_NONE,
                                      -1,
                                      NULL,
                                      &error);

    if (proxy != NULL)
    {
        g_object_unref (proxy);
        proxy = NULL;
    }

    if (error != NULL)
    {
        g_print ("g_dbus_proxy_call_sync error: %s\n", error->message);
        g_error_free (error);
        return -1;
    }
    
    return 0;

}  /* End of get_ping_diag_result() */
