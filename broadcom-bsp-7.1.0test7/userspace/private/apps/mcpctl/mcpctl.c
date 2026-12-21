/*
* <:copyright-BRCM:2011:proprietary:standard
* 
*    Copyright (c) 2011 Broadcom 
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
:>
*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <asm/types.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <net/ethernet.h>
#include <netinet/in.h>
#include <errno.h>
#include <fcntl.h>
#include "mcpctl.h"
#include "genutil_bcmstdlib_s.h"
#include <sys/time.h>

void mcp_log(const char *str  __attribute__((unused)))
{
// remove ifdef for detailed logs of command execution
#ifdef TRACE_LOG
    struct timeval tv;
    gettimeofday(&tv, NULL);
    fprintf(stderr, "mcpctl:%d:%02ld.%03ld:%s\n",
            getpid(), tv.tv_sec%100, tv.tv_usec/1000, str);
    fflush(stderr);
#endif
}

static int mcpdCtlReqReplyHandler(void *pCmd, int argc __attribute__((unused)), char *argv[] __attribute__((unused)))
{
    t_MCPD_CTL_CMD *pMcpdCmd = (t_MCPD_CTL_CMD *)pCmd;
    int             sd;
    int             rc = 0;
    char            buf[256]={0};
    char            *data = NULL;
    size_t          datalen = 0;

    sd = mcpd_api_open();
    if (sd < 0) {
      return sd;
    }

    snprintf(buf, sizeof(buf), "conn opened, send cmd %d", pMcpdCmd->cmd);
    mcp_log(buf);

    rc = mcpd_api_send_message(sd, pMcpdCmd->cmd, 0, 0);
    if (rc >= 0)
    {
        rc = mcpd_api_recv_message_dynamic(sd, &data, &datalen);
        if (rc >= 0 && data != NULL)
        {
            /* Validate received data size */
            if (datalen == 0)
            {
                snprintf(buf, sizeof(buf), "warning: received zero-length data for cmd %d", pMcpdCmd->cmd);
                mcp_log(buf);
                /* Free the allocated buffer even for zero-length data */
                free(data);
                data = NULL;
            }
            else
            {
                snprintf(buf, sizeof(buf), "received %zu bytes for cmd %d", datalen, pMcpdCmd->cmd);
                mcp_log(buf);
            }
            
            /* Sanitize tainted datalen: ensure it's within reasonable bounds before using as index */
            if (datalen > MAX_MCPD_DATA_SIZE)
            {
                snprintf(buf, sizeof(buf), "error: received data size too large (datalen=%zu) for cmd %d", datalen, pMcpdCmd->cmd);
                mcp_log(buf);
                free(data);
                data = NULL;
                rc = -1;
            }
            else if (datalen > 0 && datalen <= MAX_MCPD_DATA_SIZE)
            {
                /* At this point, datalen is validated: 0 < datalen <= MAX_MCPD_DATA_SIZE
                 * Buffer is allocated as malloc(datalen + 1), so data[datalen] is a valid index
                 * Verify null termination for safety (function guarantees this, but defensive check)
                 */
                if (data[datalen] != '\0')
                {
                    snprintf(buf, sizeof(buf), "error: data not null-terminated (datalen=%zu)", datalen);
                    mcp_log(buf);
                    /* Force null termination as safety measure */
                    data[datalen] = '\0';
                }
                
                /* Print the data (printf with %s is safe due to null termination) */
                printf("%s", data);
                free(data);
                data = NULL;
            }
        }
        else if (rc >= 0 && data == NULL)
        {
            /* This condition should not occur - if rc >= 0, the function should have set *data.
             * This is a defensive check for unexpected behavior or future code changes.
             */
            snprintf(buf, sizeof(buf), "error: received NULL data pointer for cmd %d (datalen=%zu) - unexpected condition", pMcpdCmd->cmd, datalen);
            mcp_log(buf);
            /* data is NULL, nothing to free */
        }
        else if (rc < 0)
        {
            snprintf(buf, sizeof(buf), "error: failed to receive message for cmd %d, rc=%d", pMcpdCmd->cmd, rc);
            mcp_log(buf);
            /* Defensive: free data if somehow set (shouldn't happen, but be safe) */
            if (data != NULL)
            {
                snprintf(buf, sizeof(buf), "warning: data pointer set on error, freeing");
                mcp_log(buf);
                free(data);
                data = NULL;
            }
        }
    }

    mcpd_api_close(sd);
    snprintf(buf, sizeof(buf), "conn closed, rc=%d", rc);
    mcp_log(buf);

    return rc;
}

static int mcpdCtlGenericHandler(void *pCmd, int argc __attribute__((unused)), char *argv[] __attribute__((unused)))
{
    t_MCPD_CTL_CMD *pMcpdCmd = (t_MCPD_CTL_CMD *)pCmd;
    int             sd;
    int             rc = 0;
    char            buf[512]={0};

    sd = mcpd_api_open();
    if (sd < 0) {
      return sd;
    }

    snprintf(buf, sizeof(buf), "conn opened, send cmd %d", pMcpdCmd->cmd);
    mcp_log(buf);

    rc = mcpd_api_send_message(sd, pMcpdCmd->cmd, 0, 0);

    mcpd_api_close(sd);
    snprintf(buf, sizeof(buf), "cmd %d sent, conn closed, rc=%d", pMcpdCmd->cmd, rc);
    mcp_log(buf);

    return rc;
}

static int mcpdCtlGrpModeHandler(void *pCmd, int argc __attribute__((unused)), char *argv[])
{
    t_MCPD_CTL_CMD      *pMcpdCmd = (t_MCPD_CTL_CMD *)pCmd;
    t_MCPD_CTL_GRP_MODE  msg;
    int                  sd;
    int                  rc = 0;
    char                 data[512] = {0};

    if (strcmp(argv[2], "firstin") == 0)
    {
        msg.mode = MCPD_CTL_CMD_MCGRPMODE_FIRST_IN;
    }
    else if (strcmp(argv[2], "iana") == 0)
    {
        msg.mode = MCPD_CTL_CMD_MCGRPMODE_IANA;
    }
    else
    {
        return -1;
    }

    sd = mcpd_api_open();
    if (sd < 0) {
      return sd;
    }
    rc = mcpd_api_send_message(sd, pMcpdCmd->cmd, &msg, sizeof(msg));
    if (rc >= 0)
    {
        rc = mcpd_api_recv_message(sd, data, sizeof(data)-1);
        if (rc >= 0)
        {
            printf("%s", data);
        }
    }
    mcpd_api_close(sd);

    return rc;
}

static int mcpdCtlQueryModeHandler(void *pCmd, int argc __attribute__((unused)), char *argv[])
{
    t_MCPD_CTL_CMD      *pMcpdCmd = (t_MCPD_CTL_CMD *)pCmd;
    t_MCPD_CTL_QUERY_MODE  msg;
    int                  sd;
    int                  rc = 0;
    char                 data[512]={0};

    msg.mode = MCPD_CTL_CMD_QUERYMODE_DISPLAY;
    if (argc > 2)
    {
        if (strcmp(argv[2], "routed") == 0)
        {
            msg.mode = MCPD_CTL_CMD_QUERYMODE_ROUTED;
        }
        else if (strcmp(argv[2], "all") == 0)
        {
            msg.mode = MCPD_CTL_CMD_QUERYMODE_ALL;
        }
    }
    
    sd = mcpd_api_open();
    if (sd < 0) {
      return sd;
    }
    rc = mcpd_api_send_message(sd, pMcpdCmd->cmd, &msg, sizeof(msg));
    if (rc >= 0)
    {
        rc = mcpd_api_recv_message(sd, data, sizeof(data)-1);
        if (rc >= 0)
        {
            printf("%s", data);
        }
    }

    mcpd_api_close(sd);

    return rc;
}

static int mcpdCtlAdmissionHandler(void *pCmd, int argc __attribute__((unused)), char *argv[])
{
    t_MCPD_CTL_CMD      *pMcpdCmd = (t_MCPD_CTL_CMD *)pCmd;
    t_MCPD_CTL_ADMISSION msg;
    int                  sd;
    int                  rc = 0;

    if (strcmp(argv[2], "on") == 0)
    {
        msg.enable = 1;
    }
    else if (strcmp(argv[2], "off") == 0)
    {
        msg.enable = 0;
    }
    else
    {
        return -1;
    }

    sd = mcpd_api_open();
    if (sd < 0) {
      return sd;
    }
    rc = mcpd_api_send_message(sd, pMcpdCmd->cmd, &msg, sizeof(msg));
    mcpd_api_close(sd);

    return rc;
}

static int mcpdCtlSetLogLevelHandler(void *pCmd, int argc, char *argv[])
{
    t_MCPD_CTL_CMD         *pMcpdCmd = (t_MCPD_CTL_CMD *)pCmd;
    t_MCPD_CTL_SET_LOGLEVEL msg;
    int                  sd;
    int                  rc = 0;
    char                 data[512] = {0};

    if ( argc < 3 )
    {
        msg.logLevel = 0xFF; /* Special value to display current setting */
    }
    else
    {
        msg.logLevel = atoi(argv[2]);
    }

    sd = mcpd_api_open();
    if (sd < 0) {
      return sd;
    }
    rc = mcpd_api_send_message(sd, pMcpdCmd->cmd, &msg, sizeof(msg));
    if (rc >= 0)
    {
        rc = mcpd_api_recv_message(sd, data, sizeof(data)-1);
        if (rc >= 0)
        {
            printf("%s", data);
        }
    }
    mcpd_api_close(sd);

    return rc;
}

static int mcpdCtlEnableRtpSeqTestHandler(void *pCmd, int argc __attribute__((unused)), char *argv[])
{
    t_MCPD_CTL_CMD         *pMcpdCmd = (t_MCPD_CTL_CMD *)pCmd;
    t_MCPD_CTL_EN_RTPSEQ_TEST msg;
    int                  sd;
    int                  rc = 0;

    if ( argc < 3 )
    {
        msg.enable = 0xFF; /* Special value to display current RtpSeqTest setting */
    }
    else
    {
        msg.enable = atoi(argv[2]);
    }

    sd = mcpd_api_open();
    if (sd < 0) {
      return sd;
    }
    rc = mcpd_api_send_message(sd, pMcpdCmd->cmd, &msg, sizeof(msg));
    mcpd_api_close(sd);

    return rc;
}

static int mcpdCtlInterfaceResetHandler(void *pCmd, int argc __attribute__((unused)), char *argv[])
{
    t_MCPD_CTL_CMD         *pMcpdCmd = (t_MCPD_CTL_CMD *)pCmd;
    t_MCPD_CTL_INTERFACE_RESET msg;
    int protoType = 0;
    int sd;
    int rc = 0;
  
    if (argc == 4)
    {
        protoType = atoi(argv[3]);
        if (protoType > 2)
        {
            return -1;
        } 
    }
    else if (argc == 3)
    {
        protoType = 2;
    }
    else
    {
       return -1;
    }
        
    if (strlen(argv[2]) > (MCPD_CTL_IFNAME_SIZE-1))
    {
       return -1;
    }    

    (void)strlcpy(msg.ifName, argv[2], sizeof(msg.ifName));
    msg.ifName[sizeof(msg.ifName) - 1] = '\0';
    msg.protoType = protoType;
        
    sd = mcpd_api_open();
    if (sd < 0) {
      return sd;
    }
    rc = mcpd_api_send_message(sd, pMcpdCmd->cmd, &msg, sizeof(msg));
    mcpd_api_close(sd);
    
    return rc;
}

t_MCPD_CTL_CMD mcpctl_cmds[] = {
    {"objinfo",   "Display mcpd object tree information.", MCPD_CTL_CMD_OBJINFO, mcpdCtlReqReplyHandler, 0},
    {"meminfo",   "Display mcpd object memory usage information.", MCPD_CTL_CMD_MEMINFO, mcpdCtlReqReplyHandler, 0},
    {"mcgrpmode", "Set Multicast Group rules for categorizing ASM vs SSM. (iana|firstin)", MCPD_CTL_CMD_MCGRPMODE, mcpdCtlGrpModeHandler, 2},
    {"admission", "Set Admission Filter on for Bridging interfaces (off|on)", MCPD_CTL_CMD_ADMISSION, mcpdCtlAdmissionHandler, 2},
    {"setloglevel", "Set loglevel (1:err, 2:log, 3:info)", MCPD_CTL_CMD_SET_LOGLEVEL, mcpdCtlSetLogLevelHandler, 1},
    {"configinfo","Display mcpd configuration.", MCPD_CTL_CMD_CONFIGINFO, mcpdCtlReqReplyHandler, 0},
    {"reload",    "Reload mcpd configuration.", MCPD_CTL_CMD_RELOAD, mcpdCtlGenericHandler, 0},
    {"reloadipv4","Reload mcpd configuration for IPv4 only.", MCPD_CTL_CMD_RELOAD_IPV4, mcpdCtlGenericHandler, 0},
    {"reloadipv6","Reload mcpd configuration for IPv6 only.", MCPD_CTL_CMD_RELOAD_IPV6, mcpdCtlGenericHandler, 0},
    {"reset",     "Reset mcpd.", MCPD_CTL_CMD_RESET, mcpdCtlGenericHandler, 0},
    {"mibreset",  "Reset mcpd MIB (used by omci).", MCPD_CTL_CMD_OMCI_MIB_RESET, mcpdCtlGenericHandler, 0},
    {"enrtpseqtest",  "Enable RTP Sequencing on all IGMP mcast flows for debug/testing purposes (1:enable, 0:disable)", MCPD_CTL_CMD_ENABLE_RTPSEQ_TEST, mcpdCtlEnableRtpSeqTestHandler, 1},
    {"allinfo",   "Display all information", MCPD_CTL_CMD_ALLINFO, mcpdCtlReqReplyHandler, 0},
    {"querymode",   "Query mode (routed|all)", MCPD_CTL_CMD_QUERY_MODE, mcpdCtlQueryModeHandler, 1},
    {"ifreset",   "Cleanup all groups of the interface (ifname none|0:igmp, 1:mld, 2:all)", MCPD_CTL_CMD_INTERFACE_RESET, mcpdCtlInterfaceResetHandler, 1},
};

void usage(char *prog_name)
{
    unsigned int i;

    printf("Usage: %s <option>\n", prog_name);
    for (i = 0; i < (sizeof(mcpctl_cmds) / sizeof(t_MCPD_CTL_CMD)); i++)
    {
        printf("        %-12s  -%s\n", mcpctl_cmds[i].cmdstr, mcpctl_cmds[i].description);
    }
}

t_MCPD_CTL_CMD *mcpdCtlCmdLookup(const char *cmdName)
{
    unsigned int i;
    for (i = 0; i < (sizeof(mcpctl_cmds)/sizeof(mcpctl_cmds[0])); i++) {
        if (!strcmp(cmdName, mcpctl_cmds[i].cmdstr)) {
            return &mcpctl_cmds[i];
        }
    }

    return NULL;
}

/***************************************************************************
 * Function Name: main
 * Description  : This utility sends user selectable control messages to
 *                mcpd for diagnostic purposes.
 ***************************************************************************/
#ifdef BUILD_STATIC
int mcpctl_main(int argc, char *argv[])
#else
int main(int argc, char *argv[])
#endif
{
    t_MCPD_CTL_CMD *pCmd;
    char            buf[512]={0};

    if (argc == 1) 
    {
        usage(argv[0]);
        return -EINVAL;
    }

    pCmd = mcpdCtlCmdLookup(argv[1]);
    if (pCmd == NULL) {
        printf("unknown command [%s]\n", argv[1]);
        usage(argv[0]);
        return -EINVAL;
    }

    if ( (unsigned int) argc < (pCmd->nargs + 1)) {
        printf("incorrect number of arguments\n");
        usage(argv[0]);
        return -EINVAL;
    }

    snprintf(buf, sizeof(buf), "started cmd=%s", argv[1]);
    mcp_log(buf);

    /* found a match - call handler */
    pCmd->func((void *)pCmd, argc, &argv[0]);

    snprintf(buf, sizeof(buf), "EXIT cmd=%s", argv[1]);
    mcp_log(buf);

    return 0;
}

