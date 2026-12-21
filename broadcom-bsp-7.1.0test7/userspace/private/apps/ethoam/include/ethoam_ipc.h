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
 * ethoam_ipc.h -- ethoamctl <-> ethoamd message definitions.
 *
 * Transport is a Unix SOCK_SEQPACKET socket, so one send() is one message and
 * no framing layer is required.
 */
#ifndef _ETHOAM_IPC_H_
#define _ETHOAM_IPC_H_

#include <stdint.h>
#include "ethoam_common.h"

#define ETHOAM_SOCK_PATH     "/var/run/ethoam.sock"

/* Keep this inode across restarts: unlinking a held lock permits two owners.
 * The root-only directory prevents an unprivileged process from reserving
 * the singleton token. flock() survives daemonization and is released on exit. */
#define ETHOAM_RUNTIME_DIR   "/var/run/ethoam"
#define ETHOAM_LOCK_NAME     "daemon.lock"
int ethoam_lock_open(void);
#define ETHOAM_IPC_MAGIC     0x45544f41u   /* "ETOA" */
#define ETHOAM_IPC_VERSION   1

#define ETHOAM_DAEMON_PATH   "/bin/ethoamd"
#define ETHOAM_RX_ORGSPEC    "/var/ethoam_rx_orgspecpdu"

typedef enum {
    ETHOAM_OP_NONE = 0,
    ETHOAM_OP_START,
    ETHOAM_OP_STOP,
    ETHOAM_OP_CMD,          /* 3ah cmd ...                        */
    ETHOAM_OP_ADD,
    ETHOAM_OP_DELETE,
    ETHOAM_OP_ENABLE,
    ETHOAM_OP_DISABLE,
    ETHOAM_OP_TLV,
    ETHOAM_OP_SEND_LBM,
    ETHOAM_OP_SEND_LTM,
    ETHOAM_OP_SEND_DMM,
    ETHOAM_OP_SEND_LMM,
    ETHOAM_OP_SEND_SLM,
    ETHOAM_OP_STATUS,
    ETHOAM_OP_MONITOR
} ethoam_op_t;

/* req.flags */
#define ETHOAM_REQF_BACKGROUND  0x0001  /* legacy -b: return at once (default)*/
#define ETHOAM_REQF_AUTOEVENT   0x0002  /* 3ah -e                            */
#define ETHOAM_REQF_CCM         0x0004  /* -s ccm given                      */
#define ETHOAM_REQF_STREAM      0x0008  /* -f/--follow: keep conn for events */
#define ETHOAM_REQF_STRICT      0x0010  /* 3ah cmd loopback 1 strict         */

#define ETHOAM_TLV_ARGC_MAX     8
#define ETHOAM_TLV_ARG_LEN      64
#define ETHOAM_IPC_TEXT_LEN     512
#define ETHOAM_PATH_LEN         160

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t op;
    int32_t  inst;              /* ethoam_inst_id_t, or ETHOAM_INST_ALL */
    uint32_t flags;

    char     ifname[ETHOAM_IFNAME_LEN];
    char     md[ETHOAM_NAME_LEN];
    char     ma[ETHOAM_NAME_LEN];   /* MA name (1ag) or MEG ID (1731) */

    int32_t  level;
    int32_t  mep_id;
    int32_t  rmep_id;
    int32_t  vlan;              /* -v outer, -1 when absent */
    int32_t  vlan2;             /* -w inner, -1 when absent */
    int32_t  cos;               /* -p, -1 when absent */
    int32_t  ccm_interval;      /* -t for "-s ccm" */

    int32_t  count;             /* -c */
    int32_t  ttl;               /* -t for send_ltm */
    int32_t  interval_ms;       /* -i for send_dmm/lmm/slm */
    int32_t  timeout_ms;        /* -t for send_dmm/lmm/slm */

    int32_t  oam_id;            /* 3ah -m */
    int32_t  oam_cfg;           /* 3ah -f decoded config octet */

    uint8_t  target_mac[6];
    uint8_t  has_target;
    uint8_t  pad0;

    char     sub[24];           /* cmd keyword, or tlv pdu keyword  */
    char     sub2[24];          /* tlv field keyword                */
    int32_t  onoff;             /* cmd <0|1>, tlv <on|off>          */
    char     path[ETHOAM_PATH_LEN];

    int32_t  tlv_argc;
    char     tlv_argv[ETHOAM_TLV_ARGC_MAX][ETHOAM_TLV_ARG_LEN];
} ethoam_ipc_req_t;

typedef enum {
    ETHOAM_MSG_EVENT = 1,       /* one formatted line to print              */
    ETHOAM_MSG_DONE  = 2        /* terminal message, carries the exit code   */
} ethoam_msg_kind_t;

typedef struct {
    uint32_t magic;
    uint32_t kind;
    int32_t  code;
    char     text[ETHOAM_IPC_TEXT_LEN];
} ethoam_ipc_msg_t;

/* ---- client helpers (src/cli/ethoam_ipc_client.c) ---------------------- */

void ethoam_req_init(ethoam_ipc_req_t *req, ethoam_op_t op, int inst);

/* Connect, starting ethoamd if no daemon is running and allow_spawn is set,
 * then retrying the connect for as long as a daemon may still be publishing
 * its socket. With allow_spawn clear and no daemon alive, returns -1
 * immediately instead of spawning one: a caller whose whole command line is
 * "nothing to do without a daemon" (e.g. only stop requests) can use this to
 * skip the spawn-then-self-shutdown round trip entirely. Returns the fd, or
 * -1. */
int  ethoam_ipc_connect(int allow_spawn);

/* Send req, then print every EVENT until DONE arrives; returns DONE.code.
 * With ETHOAM_REQF_STREAM the daemon never sends DONE and this call only
 * returns when the connection drops. */
int  ethoam_ipc_transact(int fd, const ethoam_ipc_req_t *req);

/* Print events until the connection drops; used by start and monitor. */
int  ethoam_ipc_stream(int fd);

#endif /* _ETHOAM_IPC_H_ */
