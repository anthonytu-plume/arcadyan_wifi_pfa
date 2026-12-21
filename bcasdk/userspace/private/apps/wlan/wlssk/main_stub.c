/***********************************************************************
 *
 *  Copyright (c) 2021 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2021:proprietary:standard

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
#include <sys/stat.h>

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "cms.h"
#include "cms_msg.h"
#include "cms_mdm.h"
#include "cms_util.h"

#include "debug.h"
#include "wlssk_cms.h"
#include "wlssk_mdm.h"

void *msgHandle = NULL;
SINT32 shmId = 0;

static void dummy_handleCmsMessage();
static void send_mdm_initialized(CmsEntityId srcEid, CmsEntityId dstEid, UINT32 wordData);
static void usage(char *progName);
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */


int main(int argc, char** argv)
{
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
	CmsRet ret;
	SINT32 c;
	int fd, max_fd;
	int nready;
	fd_set rset;
	UBOOL8 isDistributedMdm = FALSE;
	const char *busName;

	/* parse command line args */
	while ((c = getopt(argc, argv, "m:n")) != -1)
	{
		switch (c)
		{
		case 'm':
			shmId = atoi(optarg);
			break;

		case 'n':
			isDistributedMdm = TRUE;
			break;

		default:
			usage(argv[0]);
			printf("bad arguments, exit");
			exit(-1);
		}
	}

	signal(SIGPIPE, SIG_IGN);

	cmsLog_init(EID_WLSSK);
	cmsLog_setLevel(DEFAULT_LOG_LEVEL);

	busName = (isDistributedMdm) ? WIFI_MSG_BUS : SMD_MESSAGE_ADDR;
	cmsLog_notice("initializing msg bus %s", busName);
	ret = cmsMsg_initOnBus(EID_WLSSK, 0, busName, &msgHandle);
	if (ret != CMSRET_SUCCESS)
	{
		cmsLog_error("msg initialization on %s failed, ret=%d", busName, ret);
		exit(-1);
	}

	ret = wlssk_mdm_init(isDistributedMdm, msgHandle);
	if (ret != CMSRET_SUCCESS)
	{
		cmsLog_error("Failed to initialize WiFi MDM! ret=%d exiting...", ret);
		exit(-1);
	}

	ret = cmsMsg_getEventHandle(msgHandle, &fd);
	if (ret != CMSRET_SUCCESS)
	{
		cmsLog_error("Failed to get msgHandle, ret=%d", ret);
		exit(-1);
	}

	max_fd = fd;
	for (;;)
	{
		FD_ZERO(&rset);
		FD_SET(fd, &rset);
		nready = select(max_fd + 1, &rset, NULL, NULL, NULL);
		if (nready == -1)
		{
			usleep(100);
			continue;
		}

		if (FD_ISSET(fd, &rset))
		{
			dummy_handleCmsMessage();
		}
	}
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
	return 0;
}

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)

static void usage(char *progName)
{
	printf("usage: %s -m shmId [-n]\n", progName);
	printf("-n: tell app that it is running in Distributed MDM mode\n");
}

static void dummy_handleCmsMessage()
{
	static int initLinkCheckDone = 0;
	CmsMsgHeader *msg;
	CmsRet ret;

	while ((ret = cmsMsg_receiveWithTimeout(msgHandle, &msg, 0)) == CMSRET_SUCCESS)
	{
		switch ((UINT32) msg->type)
		{
		case CMS_MSG_SET_LOG_LEVEL:
			cmsLog_setLevel(msg->wordData);
			if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_SUCCESS))
					!= CMSRET_SUCCESS)
			{
				cmsLog_error("send response for msg 0x%x failed, ret=%d",
					msg->type, ret);
				break;
			}
			break;

		case CMS_MSG_SET_LOG_DESTINATION:
			if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_INVALID_ARGUMENTS))
					!= CMSRET_SUCCESS)
			{
				cmsLog_error("send response for msg 0x%x failed, ret=%d",
					msg->type, ret);
			}
			break;

		case CMS_MSG_SET_LOG_DESTINATION_MASK:
			cmsLog_setDestination(msg->wordData);
			if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_SUCCESS))
				!= CMSRET_SUCCESS)
			{
				cmsLog_error("send response for msg 0x%x failed, ret=%d",
					msg->type, ret);
				break;
			}
			break;

		case CMS_MSG_MDM_INIT_DONE:
			cmsLog_notice("got MDM_INIT_DONE");
			// When we get this msg, all the intfStack msgs have been processed.
			if (!initLinkCheckDone)
			{
				send_mdm_initialized(EID_WLSSK, EID_WIFI_MD, 0);
				initLinkCheckDone = TRUE;
			}
			break;

		default:
			cmsLog_notice("Ignore cms msg %d", msg->type);
			break;
		}
		CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
	}
}

static void send_mdm_initialized(CmsEntityId srcEid, CmsEntityId dstEid, UINT32 wordData)
{
	char initMsgBuf[sizeof(CmsMsgHeader)+sizeof(UINT32)] = {0};
	CmsMsgHeader *initMsg = (CmsMsgHeader *) initMsgBuf;
	UINT32 *dmPtr = (UINT32 *) (initMsg+1);
	CmsRet ret;

	cmsLog_notice("Sending MDM_INITIALIZED from %d to %d", srcEid, dstEid);

	initMsg->type = CMS_MSG_MDM_INITIALIZED;
	initMsg->src = srcEid;
	initMsg->dst = dstEid;
	initMsg->flags_event = 1;
	initMsg->wordData = wordData;
	initMsg->dataLength = sizeof(UINT32);
	*dmPtr = (UINT32) cmsMdm_isDataModelDevice2();

	if ((ret = cmsMsg_send(msgHandle, initMsg)) != CMSRET_SUCCESS)
	{
		cmsLog_error("send of MDM_INITIALIZED event msg to %d failed. ret=%d",
			dstEid, ret);
	}

	return;
}
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
