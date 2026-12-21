/***********************************************************************
 *
 *  Copyright (c) 2020  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:standard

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
#include <signal.h>
#include <getopt.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include <cms_core.h>
#include <cms_log.h>
#include <cms_msg.h>
#include <cms_mem.h>
#include <cms_util.h>
#include <bcm_retcodes.h>
#include <wde_mdm2json.h>

#include "cms_helper.h"
#include "demap.h"


/* ============  Global Var  ============ */
static void *msgHandle = NULL;
extern UBOOL8 isDistributedMdm;

/* ============  Function    ============ */

static void usage(char *progName)
{
	printf("usage: %s [-d] [-o file] [-n] \n", progName);
	printf("       d: dump TR-181 WiFi.DataElements. MDM in WFA DataElements JSON format\n");
	printf("       o: output to the file if -d is specified\n");
	printf("       n: specify if distributed mdm is used\n");
}

int ctl_main(int argc, char** argv)
{
	SINT32 c;
	int dump_wde_json = 0;
	char *file = NULL;
	int ret = 0;

	if (argc < 2)
	{
		usage(argv[0]);
		return -1;
	}
	/* parse command line args */
	while ((c = getopt(argc, argv, "dhno:v:")) != -1)
	{
		switch (c)
		{
			case 'd':
				dump_wde_json = 1;
				break;

			case 'o':
				if (file)
				{
					free(file);
				}
				file = strdup(optarg);
				break;

			case 'n':
#if defined(BRCM_BDK_BUILD)
				isDistributedMdm = TRUE;
#else
				printf("ignore -n option since Distributed MDM "
						"is not supported!\n");
#endif
				break;

			case 'h':
				usage(argv[0]);
				break;

			default:
				usage(argv[0]);
				ret = -1;
				goto done;
		}
	}

	if (dump_wde_json == 1)
	{
		cmsLog_init(EID_WLDATAELM_CTL);

		if (cms_init(EID_WLDATAELM_CTL, &msgHandle) == CMSRET_SUCCESS)
		{
			json_object *jobj = NULL;
			char * j_string = NULL;

			jobj = demap_mdm_to_nfm(MDMOID_DEV2_DATA_ELM_NETWORK);

			j_string = (char *) json_object_to_json_string(jobj);
			if (file)
			{
				json_object_to_file(file, jobj);
			}
			else
			{
				printf("%s\n", j_string);
			}

			json_object_put(jobj);

			cmsMdm_cleanup();
			cmsMsg_cleanup(&msgHandle);
			cmsLog_cleanup();
		}
	}

	ret = 0;

done:
	if (file)
	{
		free(file);
	}

	return ret;
} /* ctl_main */
