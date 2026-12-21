/******************************************************************************
 *
 * <:copyright-BRCM:2026:proprietary:standard
 *
 *    Copyright (c) 2026 Broadcom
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
 *****************************************************************************/

/*
 * ethoamctl_main.c -- chained instance parser and command driver.
 *
 * The grammar is "instance keyword plus short options", so a single command
 * line can bring up all five instances: the parser keeps consuming argv after
 * each section completes.  Sections are delimited by the next instance
 * keyword, which is why no section terminator is needed.
 */
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "ethoam_common.h"
#include "ethoam_ipc.h"
#include "ethoam_output.h"
#include "ethoamctl_output.h"
#include "ethoamctl_usage.h"

#define ETHOAMCTL_MAX_REQ  8

typedef enum {
    VERB_NONE = 0,
    VERB_START, VERB_STOP, VERB_CMD, VERB_ADD, VERB_DELETE,
    VERB_ENABLE, VERB_DISABLE, VERB_TLV,
    VERB_SEND_LBM, VERB_SEND_LTM, VERB_SEND_DMM, VERB_SEND_LMM, VERB_SEND_SLM
} ethoamctl_verb_t;

static const struct {
    const char       *name;
    ethoamctl_verb_t  verb;
    ethoam_op_t       op;
} g_verbs[] = {
    { "start",    VERB_START,    ETHOAM_OP_START    },
    { "stop",     VERB_STOP,     ETHOAM_OP_STOP     },
    { "cmd",      VERB_CMD,      ETHOAM_OP_CMD      },
    { "add",      VERB_ADD,      ETHOAM_OP_ADD      },
    { "delete",   VERB_DELETE,   ETHOAM_OP_DELETE   },
    { "enable",   VERB_ENABLE,   ETHOAM_OP_ENABLE   },
    { "disable",  VERB_DISABLE,  ETHOAM_OP_DISABLE  },
    { "tlv",      VERB_TLV,      ETHOAM_OP_TLV      },
    { "send_lbm", VERB_SEND_LBM, ETHOAM_OP_SEND_LBM },
    { "send_ltm", VERB_SEND_LTM, ETHOAM_OP_SEND_LTM },
    { "send_dmm", VERB_SEND_DMM, ETHOAM_OP_SEND_DMM },
    { "send_lmm", VERB_SEND_LMM, ETHOAM_OP_SEND_LMM },
    { "send_slm", VERB_SEND_SLM, ETHOAM_OP_SEND_SLM }
};

static ethoam_ipc_req_t g_req[ETHOAMCTL_MAX_REQ];
static int              g_nreq;
static int              g_stream;

static void fail_usage(const char *fmt, ...)
{
    char    buf[256] = {0};
    va_list ap;

    memset(&ap, 0, sizeof(ap));
    va_start(ap, fmt);
    (void)vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    ethoamctl_error("parse", ETHOAM_RC_USAGE, buf);
    ethoamctl_usage();
    exit(ETHOAM_RC_USAGE);
}

/* Decode "+vr+le+lb+ac" into the 802.3ah local configuration octet. */
static int parse_oam_flags(const char *s)
{
    int cfg = 0;

    while (*s != '\0') {
        if (*s != '+') {
            return -1;
        }
        s++;
        if (strncmp(s, "ac", 2) == 0) {
            cfg |= ETHOAM_3AH_CFG_ACTIVE;
        } else if (strncmp(s, "ud", 2) == 0) {
            cfg |= ETHOAM_3AH_CFG_UNIDIR;
        } else if (strncmp(s, "lb", 2) == 0) {
            cfg |= ETHOAM_3AH_CFG_LOOPBACK;
        } else if (strncmp(s, "le", 2) == 0) {
            cfg |= ETHOAM_3AH_CFG_LINK_EVENTS;
        } else if (strncmp(s, "vr", 2) == 0) {
            cfg |= ETHOAM_3AH_CFG_VAR_RETRIEVAL;
        } else {
            return -1;
        }
        s += 2;
    }
    return cfg;
}

static int is_instance(const char *s)
{
    return ethoam_inst_from_name(s) >= 0;
}

static int is_top_keyword(const char *s)
{
    return (strcmp(s, "status") == 0 || strcmp(s, "monitor") == 0);
}

static long need_int(const char *opt, const char *val, long lo, long hi)
{
    long v;

    if (val == NULL || ethoam_parse_int(val, lo, hi, &v) != 0) {
        fail_usage("%s expects an integer in [%ld-%ld]", opt, lo, hi);
    }
    return v;
}

/*
 * Parse one section's options.  The meaning of -i and -t depends on the verb:
 * -i is an interface for start/add but a probe interval for the Y.1731
 * measurements, and -t is a CCM interval, a TTL or a timeout.
 */
static void parse_section_opts(char **av, int ac, ethoamctl_verb_t verb,
                               ethoam_ipc_req_t *req)
{
    int i;

    for (i = 0; i < ac; i++) {
        const char *tok = av[i];
        const char *val = (i + 1 < ac) ? av[i + 1] : NULL;

        if (strcmp(tok, "--follow") == 0) {
            req->flags |= ETHOAM_REQF_STREAM;
            continue;
        }

        if (tok[0] != '-' || tok[1] == '\0') {
            /* The only positional argument is the target MAC of a send_*. */
            if (ethoam_mac_parse(tok, req->target_mac) == 0) {
                req->has_target = 1;
                continue;
            }
            fail_usage("unexpected argument \"%s\"", tok);
        }

        switch (tok[1]) {
        case 'e':
            req->flags |= ETHOAM_REQF_AUTOEVENT;
            continue;
        case 'b':
            req->flags |= ETHOAM_REQF_BACKGROUND;
            continue;
        case 'f':
            if (req->inst != ETHOAM_INST_3AH) {
                req->flags |= ETHOAM_REQF_STREAM;
                continue;
            }
            /* For 3ah: check if val is an OAM flag combination (+vr, +ac, etc.) */
            if (val != NULL && parse_oam_flags(val) >= 0) {
                break;
            }
            /*
             * For 3ah, -f is the OAM feature-flag option and always takes a
             * value.  Treating a bare or unparsable -f as --follow turned a
             * malformed command line into a process that streams for ever
             * instead of reporting the error, which is invisible to a script
             * or to a caller blocked in system().  Use --follow to stream.
             */
            fail_usage("-f expects a combination of +vr +le +lb +ac +ud");
            continue;
        default:
            break;
        }

        if (val == NULL) {
            fail_usage("%s expects a value", tok);
        }
        i++;

        switch (tok[1]) {
        case 'i':
            if (verb == VERB_SEND_DMM || verb == VERB_SEND_LMM ||
                verb == VERB_SEND_SLM) {
                req->interval_ms = (int)need_int(tok, val, 0, 600000);
            } else {
                if (ethoam_validate_ifname(val) != 0) {
                    fail_usage("invalid interface name \"%s\"", (val != NULL) ? val : "");
                }
                snprintf(req->ifname, sizeof(req->ifname), "%s", val);
            }
            break;

        case 't':
            if (verb == VERB_SEND_LTM) {
                req->ttl = (int)need_int(tok, val, 1, 255);
            } else if (verb == VERB_SEND_DMM || verb == VERB_SEND_LMM ||
                       verb == VERB_SEND_SLM) {
                req->timeout_ms = (int)need_int(tok, val, 1, 3600000);
            } else {
                req->ccm_interval = (int)need_int(tok, val,
                                                  ETHOAM_CCM_INTERVAL_MIN,
                                                  ETHOAM_CCM_INTERVAL_MAX);
            }
            break;

        case 'm':
            if (req->inst == ETHOAM_INST_3AH) {
                req->oam_id = (int)need_int(tok, val, 0, 65535);
            } else {
                req->mep_id = (int)need_int(tok, val, ETHOAM_MEPID_MIN,
                                            ETHOAM_MEPID_MAX);
            }
            break;

        case 'l':
            req->level = (int)need_int(tok, val, ETHOAM_LEVEL_MIN,
                                       ETHOAM_LEVEL_MAX);
            break;
        case 'r':
            req->rmep_id = (int)need_int(tok, val, ETHOAM_MEPID_MIN,
                                         ETHOAM_MEPID_MAX);
            break;
        case 'v':
            req->vlan = (int)need_int(tok, val, ETHOAM_VLAN_MIN,
                                      ETHOAM_VLAN_MAX);
            break;
        case 'w':
            req->vlan2 = (int)need_int(tok, val, ETHOAM_VLAN_MIN,
                                       ETHOAM_VLAN_MAX);
            break;
        case 'p':
            req->cos = (int)need_int(tok, val, 0, 7);
            break;
        case 'c':
            req->count = (int)need_int(tok, val, 0, 1000000);
            break;
        case 'd':
            if (strlen(val) >= sizeof(req->md)) {
                fail_usage("MD name too long \"%s\"", val);
            }
            snprintf(req->md, sizeof(req->md), "%s", val);
            break;
        case 'a':
            if (strlen(val) >= sizeof(req->ma)) {
                fail_usage("MA/MEG name too long \"%s\"", val);
            }
            snprintf(req->ma, sizeof(req->ma), "%s", val);
            break;
        case 's':
            if (strcmp(val, "ccm") != 0) {
                fail_usage("-s expects \"ccm\"");
            }
            req->flags |= ETHOAM_REQF_CCM;
            break;
        case 'f': {
            int cfg = parse_oam_flags(val);

            if (cfg < 0) {
                fail_usage("-f expects a combination of +vr +le +lb +ac +ud");
            }
            req->oam_cfg = cfg;
            break;
        }
        default:
            fail_usage("unknown option \"%s\"", tok);
        }
    }
}

static void parse_cmd_section(char **av, int ac, ethoam_ipc_req_t *req)
{
    if (ac < 1) {
        fail_usage("cmd expects a keyword");
    }
    if (strlen(av[0]) >= sizeof(req->sub)) {
        fail_usage("command name too long \"%s\"", av[0]);
    }
    snprintf(req->sub, sizeof(req->sub), "%s", av[0]);

    if (strcmp(av[0], "resetdsc") == 0) {
        return;
    }
    if (strcmp(av[0], "orgspecpdu") == 0) {
        if (ac < 2) {
            fail_usage("cmd orgspecpdu expects a file path");
        }
        if (strlen(av[1]) >= sizeof(req->path)) {
            fail_usage("file path too long \"%s\"", av[1]);
        }
        snprintf(req->path, sizeof(req->path), "%s", av[1]);
        return;
    }
    if (strcmp(av[0], "loopback") == 0 || strcmp(av[0], "linkfault") == 0 ||
        strcmp(av[0], "dyinggasp") == 0 || strcmp(av[0], "critical") == 0) {
        if (ac < 2) {
            fail_usage("cmd %s expects 0 or 1", av[0]);
        }
        req->onoff = (int)need_int("cmd", av[1], 0, 1);
        if (ac >= 3 && strcmp(av[2], "strict") == 0) {
            req->flags |= ETHOAM_REQF_STRICT;
        }
        return;
    }
    fail_usage("unknown cmd \"%s\"", av[0]);
}

static void parse_tlv_section(char **av, int ac, ethoam_ipc_req_t *req)
{
    int i;

    if (ac < 3) {
        fail_usage("tlv expects <pdu> <field> <on|off> [args...]");
    }
    if (strlen(av[0]) >= sizeof(req->sub)) {
        fail_usage("PDU name too long \"%s\"", av[0]);
    }
    if (strlen(av[1]) >= sizeof(req->sub2)) {
        fail_usage("TLV field name too long \"%s\"", av[1]);
    }
    snprintf(req->sub, sizeof(req->sub), "%s", av[0]);
    snprintf(req->sub2, sizeof(req->sub2), "%s", av[1]);

    if (strcmp(av[2], "on") == 0) {
        req->onoff = 1;
    } else if (strcmp(av[2], "off") == 0) {
        req->onoff = 0;
    } else {
        fail_usage("tlv expects \"on\" or \"off\", got \"%s\"", av[2]);
    }

    for (i = 3; i < ac && req->tlv_argc < ETHOAM_TLV_ARGC_MAX; i++) {
        if (strlen(av[i]) >= sizeof(req->tlv_argv[req->tlv_argc])) {
            fail_usage("TLV argument too long \"%s\"", av[i]);
        }
        snprintf(req->tlv_argv[req->tlv_argc],
                 sizeof(req->tlv_argv[req->tlv_argc]), "%s", av[i]);
        req->tlv_argc++;
    }
}

/* Length of the current section: everything up to the next section start. */
static int section_len(char **av, int ac, int inst)
{
    int n = 0;

    while (n < ac && !is_instance(av[n]) && !is_top_keyword(av[n])) {
        if (av[n][0] == '-' && av[n][1] != '\0') {
            /* Skip option and its argument so values like "-d 1ag" don't collide with section keywords */
            /* -f is the OAM feature-flag option only for 3ah; for the CFM
             * instances it is the follow switch and takes no value. */
            if (strchr("itmlrvwpcdafs", av[n][1]) != NULL && n + 1 < ac &&
                (av[n][1] != 'f' || inst == ETHOAM_INST_3AH)) {
                n += 2;
                continue;
            }
        }
        n++;
    }
    return n;
}

static ethoam_ipc_req_t *req_push(ethoam_op_t op, int inst)
{
    ethoam_ipc_req_t *req;

    if (g_nreq >= ETHOAMCTL_MAX_REQ) {
        fail_usage("at most %d sections per command line",
                   ETHOAMCTL_MAX_REQ);
    }
    req = &g_req[g_nreq++];
    ethoam_req_init(req, op, inst);
    return req;
}

/*
 * True when every section on the command line is a "stop". With no daemon
 * running there is nothing for any of them to stop -- that is success, not
 * a reason to start one just so it can immediately find nothing to do and
 * shut itself down again.
 */
static int all_requests_are_stop(void)
{
    int i;

    for (i = 0; i < g_nreq; i++) {
        if (g_req[i].op != ETHOAM_OP_STOP) {
            return 0;
        }
    }
    return 1;
}

static void parse_argv(int argc, char **argv)
{
    int i = 1;

    while (i < argc) {
        const char *tok = argv[i];
        int         inst;

        if (tok[0] == '\0') {
            i++;                    /* tolerate runs of extra whitespace */
            continue;
        }

        if (strcmp(tok, "--ts") == 0) {
            if (i + 1 < argc && strcmp(argv[i + 1], "mono") == 0) {
                ethoam_ts_mode = ETHOAM_TS_MODE_MONO;
                i += 2;
                continue;
            }
            fail_usage("--ts expects \"mono\"");
        }

        if (is_top_keyword(tok)) {
            ethoam_op_t op = (strcmp(tok, "status") == 0)
                             ? ETHOAM_OP_STATUS : ETHOAM_OP_MONITOR;
            ethoam_ipc_req_t *req;
            int               target = ETHOAM_INST_ALL;

            i++;
            if (i < argc && is_instance(argv[i])) {
                target = ethoam_inst_from_name(argv[i]);
                i++;
            }
            req = req_push(op, target);
            if (op == ETHOAM_OP_MONITOR) {
                req->flags |= ETHOAM_REQF_STREAM;
                g_stream = 1;
            }
            continue;
        }

        inst = ethoam_inst_from_name(tok);
        if (inst < 0) {
            fail_usage("expected an instance keyword, got \"%s\"", tok);
        }
        i++;
        if (i >= argc) {
            fail_usage("%s expects a command", tok);
        }

        {
            const char       *vtok = argv[i];
            ethoamctl_verb_t  verb = VERB_NONE;
            ethoam_op_t       op   = ETHOAM_OP_NONE;
            ethoam_ipc_req_t *req;
            int               n;
            unsigned          k;

            for (k = 0; k < sizeof(g_verbs) / sizeof(g_verbs[0]); k++) {
                if (strcmp(vtok, g_verbs[k].name) == 0) {
                    verb = g_verbs[k].verb;
                    op   = g_verbs[k].op;
                    break;
                }
            }
            if (verb == VERB_NONE) {
                fail_usage("unknown command \"%s\" for %s", vtok, tok);
            }
            i++;

            req = req_push(op, inst);
            n   = section_len(&argv[i], argc - i, inst);

            if (verb == VERB_CMD) {
                parse_cmd_section(&argv[i], n, req);
            } else if (verb == VERB_TLV) {
                parse_tlv_section(&argv[i], n, req);
            } else {
                parse_section_opts(&argv[i], n, verb, req);
            }
            i += n;

            /*
             * start returns immediately by default. If --follow or -f is passed,
             * or for monitor, the CLI streams events.
             */
            if (verb == VERB_START &&
                (req->flags & ETHOAM_REQF_STREAM) != 0) {
                g_stream = 1;
            }
        }
    }
}

int main(int argc, char **argv)
{
    int fd;
    int i;
    int rc = ETHOAM_RC_OK;

    /* A broken pipe must not kill the CLI mid-stream. */
    (void)signal(SIGPIPE, SIG_IGN);

    if (argc < 2) {
        ethoamctl_usage();
        return ETHOAM_RC_USAGE;
    }
    if (strcmp(argv[1], "--output-version") == 0) {
        printf("%d\n", ETHOAM_OUTPUT_VERSION);
        return ETHOAM_RC_OK;
    }
    if (strcmp(argv[1], "--version") == 0 || strcmp(argv[1], "-v") == 0 ||
        strcmp(argv[1], "version") == 0) {
        printf("ethoamctl version %s (%s %s)\n", ETHOAM_VERSION, __DATE__, __TIME__);
        return ETHOAM_RC_OK;
    }
    if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0) {
        ethoamctl_usage();
        return ETHOAM_RC_USAGE;
    }

    parse_argv(argc, argv);
    if (g_nreq == 0) {
        ethoamctl_usage();
        return ETHOAM_RC_USAGE;
    }

    {
        int stop_only = all_requests_are_stop();

        fd = ethoam_ipc_connect(!stop_only);
        if (fd < 0) {
            if (stop_only) {
                return ETHOAM_RC_OK;
            }
            ethoamctl_error("connect", ETHOAM_RC_NO_DAEMON,
                            "cannot reach " ETHOAM_SOCK_PATH);
            return ETHOAM_RC_NO_DAEMON;
        }
    }

    for (i = 0; i < g_nreq; i++) {
        rc = ethoam_ipc_transact(fd, &g_req[i]);
        if (rc != ETHOAM_RC_OK) {
            close(fd);
            return rc;
        }
    }

    if (g_stream) {
        ethoamctl_streaming_note();
        rc = ethoam_ipc_stream(fd);
    }
    close(fd);
    return rc;
}
