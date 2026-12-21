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

#ifndef XDSL_DATA_H
#define XDSL_DATA_H
#include "xdsl_data_types.h"

/**
   Returns allocated query descriptor via pQueryDescr.
   If pQueryDescr==NULL , do nothing and return 0.
   If the implementation does not require or use the descriptor,
   the stub function should return 0, and *pQueryDescr should be set to NULL.

   On sucess: return 0
   On failure: return negative integer (*pQueryDescr can be a non-NULL pointer to a partially initialized instance)
*/
int xdsl_createQueryDescriptor(void** pQueryDescr);
void xdsl_deleteQueryDescriptor(void* queryDescr);
#define SETQUERYDESCRIPTORBASROOT
void xdsl_setQueryDescriptorBASRoot(void* queryDescr, void* pBASRoot);

identification_t *xdsl_getIdentification(void* queryDescr);
void xdsl_freeIdentification(identification_t *identification);

lines_t *xdsl_getLines(int lineNumber, const char* filter, void* queryDescr);
void xdsl_freeLines(lines_t *lines);

bondingGroup_t *xdsl_getBondingGroup(int id, void* queryDescr);
void xdsl_freeBondingGroup(bondingGroup_t *bondingGroup);

typedef struct range_list_t {
	int isOnStack;
	range_t r;
	struct range_list_t* next;
} range_list_t;

range_list_t* getRangesFromQuery(const char* filter);

#define XDSL_PLUGIN_PHY_LOGS_SUPPORT
#ifdef XDSL_PLUGIN_PHY_LOGS_SUPPORT
typedef struct fsdir_t {
    const char *dirname;
    int fileCount;
    const char **filenames;
} fsdir_t;
fsdir_t* xdsl_getDirFilenames(const char* dirname, const char* filter);
void xdsl_freeDirFilenames(fsdir_t* fs);
logs_t * xdsl_getLogs(const char* logDirname, const char* logFilename, const char *filter, void* queryDescr);
void xdsl_freeLogs(logs_t* logs);
#endif

#define XDSL_PLUGIN_MISC_CONFIG_SUPPORT
#ifdef XDSL_PLUGIN_MISC_CONFIG_SUPPORT
misc_t * xdsl_getMisc(const char *filter, void* queryDescr);
void xdsl_freeMisc(misc_t* misc);
#endif

#endif
