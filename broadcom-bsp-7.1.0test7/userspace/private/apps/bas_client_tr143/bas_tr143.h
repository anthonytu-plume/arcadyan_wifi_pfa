/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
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
*********************************************************************/
#include "bas.h"
#include "bas_client.h"
#include "bas_debug_log.h"
#include "bcm_retcodes.h"

#define BAS_TR143_TELEMETRY_NAME            "tr143"
#define BAS_TR143_TELEMETRY_VERSION         1
#define BAS_TR143_TELEMETRY_DESCRIPTION     "BAS TR143 diagnostics telemetry"

/* TR143 Download Diagnostics service */
#define BAS_TR143_CMD_SERVICE_NAME          "tr143"
#define BAS_TR143_SERVICE_DOWNLOAD          "DownloadDiagnostics"
/* TR143 Upload Diagnostics service */
#define BAS_TR143_SERVICE_UPLOAD            "UploadDiagnostics"
/* TR143 UDPEcho Diagnostics service, not supported now */
#define BAS_TR143_SERVICE_UDPECHO           "UDPEchoDiagnostics"
/* TR143 Server Selection Diagnostics service, not supported now */
#define BAS_TR143_SERVICE_SERVERSELECTION   "ServerSelectionDiagnostics"
#define BAS_TR143_SERVICE_CLEARHISTORY      "ClearHistory"
#define BAS_TR143_SERVICE_STOP              "StopDiagnostics"

#define BAS_TR143_HELP_FILTER               "help"
#define BAS_TR143_DOWNLOAD_FILTER           "download"
#define BAS_TR143_UPLOAD_FILTER             "upload"
#define BAS_TR143_UDPECHO_FILTER            "udpecho"

#define BAS_TR143_HISTORY_DIR               "/var/bas"
#define BAS_TR143_DOWNLOAD_HISTORY          "tr143dn.log"
#define BAS_TR143_UPLOAD_HISTORY            "tr143up.log"
#define BAS_TR143_DOWNLOAD_HISTORY_RESULT   "tr143dnResult"
#define BAS_TR143_UPLOAD_HISTORY_RESULT     "tr143upResult"
#define BAS_TR143_DOWNLOAD_INCREMENTAL_FILE "/tmp/incrementalinfodn"
#define BAS_TR143_UPLOAD_INCREMENTAL_FILE   "/tmp/incrementalinfoup"
#define BAS_TR143_UDPECHO_INCREMENTAL_FILE  "/tmp/incrementalinfoudp"

#define BAS_TR143_HISTORY_RESULT_MAX        10

#define BAS_TR143_UDPECHO_CLIENT            "/bin/tr143EchoCfgClient"
#define BAS_TR143_UDPECHO_RESULT            "/tmp/udpEchoDiagResult"
#define BAS_TR143_UDPECHO_HISTORY           "tr143udp.log"
#define BAS_TR143_UDPECHO_HISTORY_RESULT    "tr143udpResult"

#define BAS_TR143_DOWNLOAD_EXE              "tr143DownloadDiag"
#define BAS_TR143_UPLOAD_EXE                "tr143UploadDiag"
#define BAS_TR143_UDPECHO_EXE               "tr143EchoCfgClient"

typedef enum {
    TR143_SERVICE_DOWNLOAD,
    TR143_SERVICE_UPLOAD,
    TR143_SERVICE_UDPECHO,
    TR143_SERVICE_MAX
} tr143_service_t;

void tr143_telemetry_handler(BAS_MessageHandle req, BAS_MessageHandle resp);
void tr143_service_download(BAS_MessageHandle req, BAS_MessageHandle resp,
                            void *context);
void tr143_service_upload(BAS_MessageHandle req, BAS_MessageHandle resp,
                          void *context);
void tr143_service_udpEcho(BAS_MessageHandle req, BAS_MessageHandle resp,
                           void *context);
void tr143_service_serverSelect(BAS_MessageHandle req, BAS_MessageHandle resp,
                                void *context);
void tr143_service_clearHistory(BAS_MessageHandle req, BAS_MessageHandle resp,
                                void *context);
void tr143_service_stop(BAS_MessageHandle req, BAS_MessageHandle resp,
                        void *context);

void tr143_notification_handler(void);

BcmRet tr143_sys_init(int argc, char **argv);
void tr143_client_stop(void);
