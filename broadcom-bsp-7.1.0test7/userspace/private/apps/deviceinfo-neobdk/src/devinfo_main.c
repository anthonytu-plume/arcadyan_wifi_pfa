/***********************************************************************
 *
 *
<:copyright-BRCM:2026:proprietary:standard

   Copyright (c) 2026 Broadcom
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
 *
 ************************************************************************/

/****************************************************************************
 * devinfo plugin loads Device.DeviceInfo ODL and native read probes
 ****************************************************************************/
#include <string.h>

#include <amxc/amxc_macros.h>
#include <amxc/amxc.h>
#include <amxp/amxp.h>
#include <amxo/amxo.h>
#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include "devinfo_main.h"
#include "devinfo_populate.h"

static amxd_dm_t *data_model_p;
static amxo_parser_t *parser_p;
static uint32_t debug_level;
static bool log_to_console;

static void devinfo_set_dm(amxd_dm_t *dm)
{
	data_model_p = dm;
}

static void devinfo_set_parser(amxo_parser_t *parser)
{
	parser_p = parser;
}

amxd_dm_t *devinfo_get_dm(void)
{
	return data_model_p;
}

amxo_parser_t *devinfo_get_parser(void)
{
	return parser_p;
}

uint32_t devinfo_get_debug_level(void)
{
	return debug_level;
}

bool devinfo_log_to_console(void)
{
	return log_to_console;
}

static int devinfo_init(amxd_dm_t *dm, amxo_parser_t *parser)
{
	devinfo_set_dm(dm);
	devinfo_set_parser(parser);

	debug_level = GETP_UINT32(&parser->config, "sahtrace.level");
	const char *log_dest = GETP_CHAR(&parser->config, "sahtrace.type");
	if (log_dest) {
		if (strcmp(log_dest, "stdout") && strcmp(log_dest, "stderr"))
			log_to_console = false;
		else
			log_to_console = true;
	} else {
		log_to_console = false;
	}

	SAH_TRACEZ_NOTICE(ME, "devinfo plugin initialized (native probes)");
	devinfo_populate_processor();
	return 0;
}

static int devinfo_cleanup(UNUSED amxd_dm_t *dm, UNUSED amxo_parser_t *parser)
{
	devinfo_set_dm(NULL);
	devinfo_set_parser(NULL);
	return 0;
}

int _device_info_main(int reason, amxd_dm_t *dm, amxo_parser_t *parser)
{
	int rc = -1;

	switch (reason) {
	case AMXO_START:
		SAH_TRACEZ_NOTICE(ME, "Start devinfo plugin");
		rc = devinfo_init(dm, parser);
		break;
	case AMXO_STOP:
		SAH_TRACEZ_NOTICE(ME, "Stop devinfo plugin");
		rc = devinfo_cleanup(dm, parser);
		break;
	default:
		break;
	}

	return rc;
}
