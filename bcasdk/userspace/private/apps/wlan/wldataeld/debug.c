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

#include <string.h>
#include "bcmnvram.h"
#include "nvram_api.h"
#include "debug.h"

#include <time.h>
#include <unistd.h>
#include <stdlib.h>


#define OUTBUF_NUM (1<<2)
#define OUTBUF_SZ (384)

static char outbuf[OUTBUF_NUM][OUTBUF_SZ];
static unsigned short outbuf_idx_incarn = 0;

unsigned int logLevel = 0;
unsigned int logMode = 0;

#include "bcm_ulog.h"

void log_init()
{
	char *level = nvram_unf_get("dataelm_loglevel");

	if (level)
	{
		logLevel = (unsigned int) strtol(level, NULL, 16);
		free(level);
	}
	else
		logLevel = BCMULOG_LEVEL_ERR<<4|BCMULOG_LEVEL_ERR;

	DEBUG("#### %s:%d #### logLevel:0x%02X\n", __FUNCTION__, __LINE__, logLevel);

	bcmuLog_setName("wldataeld");
	bcmuLog_setLevel(logLevel>>4);

}

void log_cleanup()
{
	return;
}


void dbg_vprint(unsigned int lvl, const char* func, unsigned int line, char *format, ...)
{
	va_list arglist;
	struct timespec curr;
	char *lvl_str = NULL;
	char *buf = NULL;
	char *ptr = NULL;

	if (bcm_libc_clock_gettime(CLOCK_MONOTONIC, &curr) != 0)
		return;

	switch (lvl)
	{
		case PRIV_LOGLEVEL_DEF:
			lvl_str = "DEF";
		break;

		case PRIV_LOGLEVEL_ERR:
			lvl_str = "ERR";
		break;

		case PRIV_LOGLEVEL_DBG:
			lvl_str = "DBG";
		break;

		default:
			lvl_str = "UKN";
		break;
	}

	//May use more safe way for outout buf exclusive access
	buf = &(outbuf[(outbuf_idx_incarn++) & (OUTBUF_NUM-1)][0]);
	ptr = buf;

	ptr += snprintf(ptr, OUTBUF_SZ-(unsigned int)(ptr-buf), "%3d.%03d:%3s:%16s:%-4d:",
		(unsigned int)curr.tv_sec % 1000, (unsigned int)curr.tv_nsec/1000000,
		lvl_str, func, line);
	va_start(arglist, format);
	ptr += vsnprintf(ptr, OUTBUF_SZ-(unsigned int)(ptr-buf), format, arglist);
	va_end(arglist);

	//avoid out of buf sz printf.
	buf[OUTBUF_SZ-1] = '\0';

	printf("%s\n", buf);

}


#if (defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD))
#include "cms_util.h"
#include "cms_log.h"

void cmslog_init()
{
	char *level = nvram_unf_get("dataelm_loglevel");
	char *mode = nvram_unf_get("dataelm_logmode");

	if (level)
	{
		logLevel = (unsigned int) strtol(level, NULL, 16);
		free(level);
	}

	if (mode)
	{
		logMode = (unsigned int) strtol(mode, NULL, 16);
		free(mode);
	}

	/* init log util */
	cmsLog_init(EID_WLDATAELD);

	if (logLevel>>4)
		cmsLog_setLevel(logLevel>>4);
	else
		cmsLog_setLevel(DEFAULT_LOG_LEVEL);


	if (logMode)
		cmsLog_setDestination(logMode);

}

void cmslog_cleanup()
{
	cmsLog_cleanup();
}

#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */
