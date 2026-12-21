/*****************************************************************************
 *
 *  Copyright (c) 2022 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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
 ****************************************************************************/

#ifndef _BAS_RG_CLIENT_RDS_H_
#define _BAS_RG_CLIENT_RDS_H_


#define RDS_NAME                    "remotedebug"
#define RDS_VERSION                 2.0
#define RDS_DESCRIPTION \
  "Application that runs Linux command/script and returns result"

// Remote Debug Service utilities. Adjust in case response
// content can be larger
#define RDS_RSP_LEN_MAX             524288  // (512 * 1024)
#define RDS_PIPE_SZ_MAX             1048576 // (1024 * 1024)

typedef enum
{
    RDSRET_SUCCESS = 0,
    RDSRET_RSP_EMPTY,
    RDSRET_CMD_NOT_FOUND,
    RDSRET_CMD_EXEC_FAIL,
    RDSRET_UNKNOWN_ERR,
    RDSRET_MAX
} rdsRetCode;

#define RDS_RSP_CMD_NOT_FOUND       "Command not found"
#define RDS_RSP_EMPTY               "Empty response"
#define RDS_RSP_CMD_EXEC_FAIL       "Command execution failure"
#define RDS_RSP_UNKNOWN_ERR         "Unknown error"


// rds_util.c
rdsRetCode rdsUtil_procCmd(char *cmd, char **rsp);
char *rdsUtil_getErrString(rdsRetCode rdsRet);

// rds_cmdtable.c
char *rdsUtil_lookupCmd(char *cmd);


#endif // _BAS_RG_CLIENT_RDS_H_
