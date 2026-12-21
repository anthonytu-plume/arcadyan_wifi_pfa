/***********************************************************************
 *
 *  Copyright (c) 2007 Broadcom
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

#ifndef _OMCIUTL_MISC_H_
#define _OMCIUTL_MISC_H_

/* ---- Include Files ----------------------------------------------------- */

#include <sys/ioctl.h>

#include "omcisdk_dts.h"
#include "omcicmn_defs.h"
#include "omcipkt_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef void (*OmciDebugFunc)(uintptr_t arg, ...);

typedef struct
{
    char *funcName;
    OmciDebugFunc funcPtr;
} OmciDebugCmd;


/* ---- Macro API definitions --------------------------------------------- */

#define omciUtl_redirectOutputs() \
  int savedStdErr = omciUtl_redirectOutput(STDERR_FILENO, OMCI_DUMPOUT_FILE_NAME);

#define omciUtl_restoreOutputs() \
   omciUtl_restoreOutput(STDERR_FILENO, savedStdErr);


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

UBOOL8 omciUtl_isBufEmpty(UINT8 *bufP, UINT32 len);
char *omciUtl_removeTrailingSpace(char *strP);
UBOOL8 omciUtl_isValidIfName(const char *ifName);

void omciUtl_dumpMem(unsigned char *pBuf, int len);
void omciUtl_dumpMemWidth(unsigned char *pBuf, int len, int width);
void omciUtl_dumpMemWidthToFile(FILE *fs,
   unsigned char *pBuf, int len, int width);
void omciUtl_dumpPacket(omciPacket *pPacket, int len);
void omciUtl_dumpPacketToFile(FILE *fs, omciPacket *pPacket, int len);
BcmRet omciUtl_HexToAscii(char *string, const char *binString, int len);
BcmRet omciUtl_AsciiToHex(char *binString, const char *string, int len);
void omciUtl_printHash(char *noteP, UINT8 *msgP, UINT32 msgLen);
int omciUtil_ioctlWrap(int fd, int req, void *argp);
OmciEthPortType omciUtil_getPortType(UINT8 port, UINT32 typesAll);

BcmRet omciUtl_openDebugFile(void);
void omciUtl_closeDebugFile(void);
FILE *omciUtl_getOmciDebugFile(void);

void omciUtl_ddi(UINT32 cmdLen, UINT8 *cmdP, OmciDebugCmd *cmdTableP,
  UINT32 tableSize);
int omciUtl_redirectOutput(int outFd, char *fileNameP);
void omciUtl_restoreOutput(int outFd, int savedFd);

#ifdef SUPPORT_NF_TABLES
void omciUtl_removeNftRulesByComment(const char *familyTableNameP,
  const char *chainNameP, const char *commentP);
#endif /* SUPPORT_NF_TABLES */


#endif /* _OMCIUTL_MISC_H_ */

