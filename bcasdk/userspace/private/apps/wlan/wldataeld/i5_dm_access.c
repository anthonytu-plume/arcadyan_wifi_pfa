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

/*
 * IEEE1905 control utility
 */


#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <sys/un.h>
#include <ctype.h>
#include <net/if.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <dirent.h>

//#include "typedefs.h"
#include "ieee1905.h"
#include "i5ctl.h"
#include "ieee1905_datamodel_priv.h"
#include "i5ctl_wlcfg.h"

#include "ieee1905_wlmetric.h"
#include "ieee1905_trace.h"
#include "ieee1905_utils.h"
#include "ieee1905_glue.h"

#include "database.h"
#include "i5_dm_access.h"
#include "genutil_bcmstdlib_s.h"


/* ============  Global Var  ============ */

//BSS list for send APMetricQuery
LIST_HEAD(BSS_Monitor_list);

/* ============  Global Var  ============ */

void i5CtlDataModelAlMacPrint(unsigned char *pBuf)
{
	printf("AL_ID=" I5_MAC_DELIM_FMT "\n", I5_MAC_PRM(pBuf));
}

#if 0
static int i5CtlDataModelCmdHandler(void *pCmd, int argc, char *argv[])
{
	t_I5_CTL_CMD *pI5Cmd = (t_I5_CTL_CMD *)pCmd;
	void *pBuf = NULL;
	int rc;

	rc = i5apiTransaction(pI5Cmd->cmd, 0, 0, &pBuf, 0);
	if (rc != -1) {
		if (pI5Cmd->cmd == I5_API_CMD_RETRIEVE_DM) {
			i5CtlDataModelPrint(pBuf);
		} else if (pI5Cmd->cmd == I5_API_CMD_RETRIEVE_DM_EXT) {
			printf("%s\n", (char*)pBuf);
		}
	}

	if (pBuf)
		free(pBuf);

	return 0;
}
#endif /* 0 */


void i5Ctl_APMetricQuery_Subscribe(char *AP_MAC, char *BSS_MAC)
{
	struct list_head *pos = NULL;
	BSS_Monitor_item *entry = NULL;
	int found = 0;

	//add to BSS Monitor list

	LIST_FOR_EACH((&(BSS_Monitor_list)), pos)
	{
		entry = bcontainer_of(pos, BSS_Monitor_item, hook);
		if (!strcmp(AP_MAC, entry->device_mac) && !strcmp(BSS_MAC, entry->bss_mac))
		{
			found = 1;
			break;
		}
	}

	if (!found)
	{
		if ((entry = malloc(sizeof(BSS_Monitor_item))))
		{
			bzero(entry, sizeof(BSS_Monitor_item));

			(void)strlcpy(entry->device_mac, AP_MAC, sizeof(entry->device_mac));
			(void)strlcpy(entry->bss_mac, BSS_MAC, sizeof(entry->bss_mac));

#if 1
			DEBUG("Subscribe: AP:%s BSS:%s ",
				(entry->device_mac),
				(entry->bss_mac));
#else
			DEBUG("Subscribe: AP:"I5_MAC_DELIM_FMT" BSS:"I5_MAC_DELIM_FMT"",
				I5_MAC_PRM(entry->device_mac),
				I5_MAC_PRM(entry->bss_mac));
#endif
			list_add(&(BSS_Monitor_list), &(entry->hook));
		}
	}
}

void i5Ctl_APMetricQuery_UnSubscribe(char *AP_MAC, char *BSS_MAC)
{
	struct list_head *pos = NULL;
	BSS_Monitor_item *entry = NULL;
	int found = 0;

	//remove from BSS Monitor list

	LIST_FOR_EACH(&(BSS_Monitor_list), pos)
	{
		entry = bcontainer_of(pos, BSS_Monitor_item, hook);
		if (!strcmp(AP_MAC, entry->device_mac) && !strcmp(BSS_MAC, entry->bss_mac))
		{
			found = 1;
			break;
		}
	}

	if (!found)
	{
		list_del(&(entry->hook));
		free(entry);
	}
}

void i5Ctl_APMetricQuery_Clear(void)
{
	struct list_head *pos = NULL, *pos_tmp = NULL;
	BSS_Monitor_item *entry = NULL;

	//Clear BSS Monitor list

	LIST_FOR_EACH_SAFE(&(BSS_Monitor_list), pos, pos_tmp)
	{
		entry = bcontainer_of(pos, BSS_Monitor_item, hook);
		list_del(&(entry->hook));
		free(entry);
	}
}

void i5Ctl_APMetricQuery_Send(void)
{
	struct list_head *pos = NULL, *pos_tmp = NULL;
	BSS_Monitor_item *entry = NULL;
	char cli_buf[128] = "";

	//Send Query by BSS Monitor list
	LIST_FOR_EACH_SAFE(&(BSS_Monitor_list), pos, pos_tmp)
	{
		entry = bcontainer_of(pos, BSS_Monitor_item, hook);
		snprintf(cli_buf, sizeof(cli_buf),
			"i5ctl -m sendAPMetricQuery %s %d %s > /dev/null",
			entry->device_mac,
			1,
			entry->bss_mac);
		DEBUG(" CLI:%s", cli_buf);
		system(cli_buf);
	}
}
