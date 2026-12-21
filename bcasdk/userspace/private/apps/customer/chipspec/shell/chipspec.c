/*
* <:copyright-BRCM:2023:proprietary:cxc
*
*    Copyright (c) 2023 Broadcom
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


/*
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <getopt.h>
#include <unistd.h>
#include <errno.h>

#include "build_version.h" /* auto generate during each build */


#define VERSION_MAJOR       "V1.0.00"
#define VERSION_FULL        BUILD_CHIP "X_" VERSION_MAJOR " " BUILD_TIMESTAMP

#define CMD_CTDIAG          "ctdiag"
#define CMD_DBUS_SEND       "dbus-send"
#define CMD_WHICH_CTDIAG    "which "CMD_CTDIAG
#define CMD_WHICH_DBUS_SEND "which "CMD_DBUS_SEND
#define CMD_DBUS_PREFIX "dbus-send --system --print-reply --dest=com.ctc.igd1 \
/com/ctc/igd1/Broadcom/ChipSpec com.ctc.igd1.Broadcom.ChipSpec.GetInfo string:"
#define PATH_CTDIAG         "/bin/ctdiag"

#define OUT_BUFF_SIZE      (4 * 1024)

static void usage(char *progName)
{
    printf("usage: %s [options]\n", progName);
    printf( "\n"
            "-h,   Help\n"
            "-v,   Get Version\n"
            "-a,   Get ALL\n"
            "-f,   Get FlashBadRatio\n"
            "-e,   Get FrameErrRatio\n"
            "-d,   Get IsOptErr\n"
            "-pt,  Get PonTemp\n"
            "-r,   Get MEMUsage\n"
            "-c,   Get CPUUsage\n"
            "-ct,  Get CPUTemp\n"
            "-wt,  Get WIFITemp\n"
            "-ds,  Get DDRSIZE\n"
            "\n");
}

static void show_ver(void)
{
    printf("{\"Info\":{\"Version\":\"%s\"}}\n", VERSION_FULL); /* in json */
}


/* Execute cmd, and return cmd outputs */
static int do_cmd(char *cmd, char *out, int outLen, int quiet)
{
    FILE *p = NULL;
    int rc = 0;
    size_t cnt = 0;

    p = popen(cmd, "r");
    if ((NULL == p) || ((cnt = (fread(out, 1, outLen - 2, p))) == 0))
    {
        if (!quiet)
            fprintf(stderr, "ERR! do_cmd failed: %s\n", errno ? strerror(errno) : "No response"); /* Note: please do not printf the cmd string for security! */
        rc = -1;
    }

    if (p)
    {
        pclose(p);
    }

    out[cnt] = '\0';

    return rc;
}


/* Execute dbus cmd, and return cmd outputs */
static int do_dbus_cmd(char *cmd, char *out, int outLen)
{
    FILE *p = NULL;
    int rc = 0;
    size_t cnt = 0;    
    char dbus_cmd[512] = {0};    
    int off = 0;
    char *cmd_out = NULL;
    char *content_p = NULL;

    off += snprintf(dbus_cmd, sizeof(dbus_cmd), "%s", CMD_DBUS_PREFIX);
    off += snprintf(&dbus_cmd[off], sizeof(dbus_cmd), "\"%s", cmd);
    off += snprintf(&dbus_cmd[off], sizeof(dbus_cmd), "\"");

    cmd_out = (char*) malloc(OUT_BUFF_SIZE);
    if (!cmd_out)
    {
        fprintf(stderr, "ERR! malloc out buffer failed: %s\n", strerror(errno));
        rc = -1;
        goto exit;
    }

    p = popen(dbus_cmd, "r");
    if ((NULL == p) || ((cnt = (fread(cmd_out, 1, outLen - 2, p))) == 0))
    {
        fprintf(stderr, "ERR! do_cmd failed: %s\n", errno ? strerror(errno) : "No response"); /* Note: please do not printf the cmd string for security! */
        rc = -1;
    }

    if (p)
    {
        pclose(p);
    }

    cmd_out[cnt] = '\0';
    
    /*Strip the dbus format string.*/
    content_p = strstr(cmd_out, "string \"");
    if (content_p == NULL)
    {
        fprintf(stderr, "ERR! do_cmd failed, unknown response:\n");
        rc = -1;
        goto exit;
    }
    
    /*Strip the ending characters '"' and '\n' for dbus format.*/
    cmd_out[cnt-2] = '\0';
    
    content_p = content_p + strlen("string \"");
    strcpy(out, content_p);

exit:
    if (cmd_out)
    {
        free(cmd_out);
        cmd_out = NULL;
    }

    return rc;
}

int main(int argc, char** argv)
{
    char *out = NULL;
    char cmd[64] = {0};
    int off = 0;
    int curarg = 1;
    int rc = 0;    
    int cmd_ret = 0;
    int support_dbus = 0;

    if (argc == 1)
    {
        fprintf(stderr, "ERR! Missing options!\n");
        usage(argv[0]);
        return -1;
    }
    
    out = (char*) malloc(OUT_BUFF_SIZE);
    if (!out)
    {
        fprintf(stderr, "ERR! malloc out buffer failed: %s\n", strerror(errno));
        rc = -1;
        goto exit;
    }

    if (access(PATH_CTDIAG,F_OK) != 0)
    {
        support_dbus = 1;
    }

    off += snprintf(cmd, sizeof(cmd), "%s ", CMD_CTDIAG);

    while (argc > curarg)
    {
        /* only handle option '-h' and '-v' in root shell */
        if (!strcmp(argv[curarg], "-h"))
        {
            usage(argv[0]);
            goto exit;
        }
        else if (!strcmp(argv[curarg], "-v"))
        {
            show_ver();
            goto exit;
        } 

        /* for other optioins, reconstruct cmdline request to child service */
        off += snprintf(&cmd[off], sizeof(cmd), "%s ", argv[curarg]);

        /* for '-a', pass the version string to child service */
        if (!strcmp(argv[curarg], "-a"))
        {
            if (support_dbus == 1)
            {
                off += snprintf(&cmd[off], sizeof(cmd), " \\\"%s\\\"", VERSION_FULL);
            }
            else
            {
                off += snprintf(&cmd[off], sizeof(cmd), "\"%s\" ", VERSION_FULL);
            }
        } 

        curarg++;
    }

    if (support_dbus == 1)/* container */
    {
        cmd_ret = do_dbus_cmd(cmd, out, OUT_BUFF_SIZE);
        if (cmd_ret != 0)
        {
            if (do_cmd(CMD_WHICH_DBUS_SEND, out, OUT_BUFF_SIZE, 1) == 0)
            {
                fprintf(stderr, "ERR! Dbus system. But dbus has no response. Please update your SDK.\n");
            }
            else
            {
                fprintf(stderr, "ERR! Dbus is not supported. Please update your SDK.\n");
            }
        }     
    }
    else /* host  */
    {
        cmd_ret = do_cmd(cmd, out, OUT_BUFF_SIZE, 0);
    }

    if (cmd_ret != 0)
    {
        rc = -1;
        goto exit;
    }

    printf("%s", out);

exit:
    if (out)
    {
        free(out);
        out = NULL;
    }

    return rc;
}

