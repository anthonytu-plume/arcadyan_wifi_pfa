/***********************************************************************
 *
 *  Copyright (c) 2019  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2014:proprietary:standard 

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

#ifndef __HEADER_LOG__
#define __HEADER_LOG__

#include "config.h"

typedef enum
{
   BBC_LOG_ERROR,
   BBC_LOG_INFO,
   BBC_LOG_DEBUG,
   BBC_LOG_VERBOSE,  /*Used to dump contents of payload
                             * or buffer to debug
                             */
   BBC_LOG_MAX
}LOG_LEVEL;

void bbc_log_set(unsigned int level);
void bbc_log(LOG_LEVEL level, const char *format, ...);
void bbcLog_dump(unsigned char *buf, int len, int type);

#ifdef RUN_SIMULATION
   #define bbcLog_init()
   #define bbcLog_set(level)         bbc_log_set(level)
   #define bbcLog_error(args...)  bbc_log(BBC_LOG_ERROR, args)
   #define bbcLog_info(args...)      bbc_log(BBC_LOG_INFO, args)
   #define bbcLog_debug(args...) bbc_log(BBC_LOG_DEBUG, args)
   #define bbcLog_verbose(args...)     bbc_log(BBC_LOG_VERBOSE, args)
#else
   #include "cms_log.h"
   #include "cms_eid.h"
   #define bbcLog_init()                     cmsLog_initWithName(EID_BBCD, "bbcd")
   #define bbcLog_set(level)           cmsLog_setLevel(((level == 0)? LOG_LEVEL_ERR: ((level == 1)? LOG_LEVEL_NOTICE: LOG_LEVEL_DEBUG))) 
   #define bbcLog_error(args...)    log_log((CmsLogLevel)LOG_ERR, __FUNCTION__, __LINE__, args)
   #define bbcLog_info(args...)        log_log((CmsLogLevel)LOG_NOTICE, __FUNCTION__, __LINE__, args)
   #define bbcLog_debug(args...)   log_log((CmsLogLevel)LOG_DEBUG, __FUNCTION__, __LINE__, args)
   #define bbcLog_verbose(args...)   log_log((CmsLogLevel)LOG_DEBUG, __FUNCTION__, __LINE__, args)
#endif

#endif
