/*
  <:copyright-BRCM:2019:proprietary:standard
  
     Copyright (c) 2019 Broadcom 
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

#ifndef BSEAV_TOOLS_BP3_BP3_H_
#define BSEAV_TOOLS_BP3_BP3_H_

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    const char *ipOwner;
    char *name;
    bool enabled;
    char *value; // if not null, contains extra data
} featureStruct;

typedef struct {
    bool provisioned;
    uint32_t otpIdHi;
    uint32_t otpIdLo;
    uint32_t prodId;
    char chipType[3];
    uint32_t bondOption;
    featureStruct *features; // end of array has NULL ipOwner
    uint32_t *bp3Lics;
    uint32_t bp3Num;
    uint32_t *pakLics;
    uint32_t pakNum;
    char *info;
} Bp3Status;

#if defined(BP3_TELCO_SUPPORT)
#define BP3_OTPKeyTypeA 1
#define BP3_TA_PROVISIONED_BUT_NOT_COMMITED_ERROR_CODE 10
int status(int argc, char *argv[]);
int bp3_restore(int argc, char *argv[]);
#else // #if defined(BP3_TELCO_SUPPORT)
int status(void);
#endif // #if defined(BP3_TELCO_SUPPORT)
int bp3_get_status(Bp3Status *pStatus, const char* bp3_bin_file_name, const char* bp3_bin_file_path);
void bp3_free_status(Bp3Status *pStatus);
int provision(int argc, char *argv[]); // in android, failed error can be obtained from get_output()
int otpip_log(int argc, char *argv[]);
int bp3_handle_bam_command(int argc, char *argv[]);
int bp3_handle_commit_command(int argc, char *argv[]);
int bp3_host(int argc, char **argv); // start bp3 host and block
int start_bp3_host(int argc, char **argv); // start bp3 host in a thread and return
void stop_bp3_host(void);

#ifdef CATCH_OUTPUT
char* get_output();
void free_output();
#endif

/* Maps 8-bit Customer IDs to Company Names */
static const char * const gBp3CompanyNameStrings[] = {
    "INVALID VALUE",
    "Broadcom",
    "Synamedia",
    "Verimatrix",
    "Irdeto",
    "Conax",
    "Technicolor",
    "Arris",
    "Nagra",
    "Fastcom",
    "Latens",
    "Echostar",
    "SMI",
    "Viaccess",
    "Orange",
    "Foxtel",
    "Novel-SuperTV",
    "Charter Irdeto",
    "Comcast",
    "Telefonica",
};

#endif /* BSEAV_TOOLS_BP3_BP3_H_ */
