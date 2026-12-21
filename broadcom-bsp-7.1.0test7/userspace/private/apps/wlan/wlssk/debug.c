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
#include <stdlib.h>
#include "bcmnvram.h"
#include "nvram_api.h"
#include "debug.h"

#ifdef BUILD_NEO_BDK
#include <debug/sahtrace.h>
/*
 * Uncomment to enable Ambiorix library (amxb/amxp/amxutils) internal tracing.
 * Useful for debugging UBUS connection, event subscription, or signal
 * dispatching issues within the Ambiorix framework.
 */
/* #define WLSSK_AMXB_TRACE */
#define WLSSK_AMXB_TRACE
#endif /* BUILD_NEO_BDK */

#ifdef WLSSK_AMXB_TRACE
static int cms_level_to_sahtrace(int level)
{
	if (level >= 7) return 450;
	if (level >= 5) return 300;
	return 100;
}
#endif

static int s_log_level;
//int logMode = 0;

static int get_nvram_log_level(void)
{
	char *val = nvram_unf_get("loglevel");
	int level = -1;

	if (val) {
		level = atoi(val);
		free(val);
	}
	return level;
}

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "cms_util.h"
#include "cms_log.h"

void log_init(int level)
{
	s_log_level = level;
	cmsLog_init(EID_WLSSK);
	cmsLog_setLevel(level);

#ifdef WLSSK_AMXB_TRACE
	sahTraceOpen("wlssk", TRACE_TYPE_STDOUT);
	sahTraceSetLevel(cms_level_to_sahtrace(level));
	sahTraceAddZone(cms_level_to_sahtrace(level), "wlssk");
#endif
}

void log_reinit(void)
{
	int level = get_nvram_log_level();
	if (level < 0) {
		level = s_log_level;
	}
	cmsLog_setLevel(level);

#ifdef WLSSK_AMXB_TRACE
	sahTraceSetLevel(cms_level_to_sahtrace(level));
#endif
}

void log_cleanup()
{
#ifdef WLSSK_AMXB_TRACE
	sahTraceClose();
#endif
	cmsLog_cleanup();
}

#else // NO_CMS
#include "bcm_ulog.h"

void log_init(int level)
{
	s_log_level = level;
	bcmuLog_setName("wlssk");
	bcmuLog_setLevel(level);
}

void log_reinit(void)
{
	int level = get_nvram_log_level();
	if (level < 0) {
		level = s_log_level;
	}
	bcmuLog_setLevel(level);
}

void log_cleanup()
{
	return;
}

#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */
