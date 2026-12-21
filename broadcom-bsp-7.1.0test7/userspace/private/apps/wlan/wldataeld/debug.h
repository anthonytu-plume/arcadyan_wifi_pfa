/***********************************************************************
 *
 *  Copyright (c) 2018  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:standard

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

#ifndef __DEBUG_H__
#define __DEBUG_H__

#define USE_ULOG (1)

#include <stdlib.h>
#include <stdio.h>
#include "bcm_timestamp.h"

#if (!defined(USE_ULOG)) && defined(BRCM_CMS_BUILD)
#include "cms_log.h"
#else
#include "bcm_ulog.h"
#endif /* !USE_ULOG && BRCM_CMS_BUILD */

#define PRIV_LOGLEVEL_ERR (1)
#define PRIV_LOGLEVEL_DEF (3)
#define PRIV_LOGLEVEL_DBG (7)

#define  DEBUG(args...) if ((logLevel & 0xF) >= PRIV_LOGLEVEL_DBG) \
	                dbg_vprint(PRIV_LOGLEVEL_DBG, __func__, __LINE__, ##args);
#define NOTICE(args...) if ((logLevel & 0xF) >= PRIV_LOGLEVEL_DEF)\
	                dbg_vprint(PRIV_LOGLEVEL_DEF, __func__, __LINE__, ##args);
#define  ERROR(args...) if ((logLevel & 0xF) >= PRIV_LOGLEVEL_ERR)\
	                dbg_vprint(PRIV_LOGLEVEL_ERR, __func__, __LINE__, ##args);

extern int verbose_mode;

void log_init();
void log_cleanup();
void cmslog_init();
void cmslog_cleanup();

extern unsigned int logLevel;
void dbg_vprint(unsigned int lvl, const char* func, unsigned int line, char *format, ...);

#endif //__DEBUG_H__
