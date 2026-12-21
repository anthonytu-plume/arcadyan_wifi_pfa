/***********************************************************************
 *
 *  Copyright (c) 2024 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:standard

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
#include <json-c/json_object.h>
#include <json-c/json_tokener.h>
#include <stdio.h>
#include <assert.h>

#include "cms_msg.h"
#include "cms_mdm.h"
#include "cms_obj.h"
#include "cms_log.h"
#include "bcm_retcodes.h"
#include "demap.h"

static void *msgHandle = NULL;

static BcmRet getShmId(void *msgHandle, SINT32 *shmId)
{
	UINT32 timeoutMs = 1000;
	CmsMsgHeader msg = EMPTY_MSG_HEADER;
	BcmRet ret;

	// msg.src expects the specificEid, which is returned by getHandleEid
	msg.src = cmsMsg_getHandleEid(msgHandle);
	// Traditionally, this was sent to SMD.  In Distributed MDM, it will be
	// handled by the bus manager(*_md).
	msg.dst = EID_SMD;
	msg.type = CMS_MSG_GET_SHMID;
	msg.flags_request = 1;

	ret = cmsMsg_sendAndGetReplyWithTimeout(msgHandle, &msg, timeoutMs);
	if (ret == BCMRET_TIMED_OUT)
	{
		/* assumes shmId is never 9809, which is value of BCMRET_TIMED_OUT */
		cmsLog_error("could not get shmId from smd (ret=%d)", ret);
		return ret;
	}

	*shmId = (SINT32) ret;
	cmsLog_debug("got smdId=%d", *shmId);
	return BCMRET_SUCCESS;
}

static BcmRet initDMdm(void *msgHandle, SINT32 *shmId, SINT32 keyOffset, void *shmAttachAddr)
{
	MdmInitConfig mdmConfig;
	BcmRet ret;

	memset(&mdmConfig, 0, sizeof(MdmInitConfig));
	// Because we are attaching to existing MDM, we can leave most of the
	// mdmConfig empty(except keyoffset)
	mdmConfig.shmAttachAddr = shmAttachAddr;
	mdmConfig.lockKeyOffset = keyOffset;
	// mdmConfig.eid expects the generic EID.
	mdmConfig.eid = cmsMsg_getHandleGenericEid(msgHandle);
	ret = cmsMdm_initWithConfig(&mdmConfig, msgHandle, shmId);
	if (ret != BCMRET_SUCCESS)
	{
		cmsLog_error("MdmInit failed, ret=%d", ret);
		return ret;
	}

	cmsLog_debug("attached to mdm at %p (shmId=%d)", shmAttachAddr, *shmId);
	return ret;
}

static int init_cms()
{
	SINT32 shmId = 0;
	BcmRet cret;

	if ((cmsMsg_initOnBus(EID_WLNVRAM, EIF_MULTIPLE_INSTANCES, WIFI_MSG_BUS, &msgHandle)) !=
		CMSRET_SUCCESS)
	{
		cmsLog_error("Failed to initialize cms message!");
		return -1;
	}

	if ((cret = getShmId(msgHandle, &shmId)) != BCMRET_SUCCESS)
	{
		cmsLog_error("getShmId failed, cret=%d", cret);
		cmsMsg_cleanup(&msgHandle);
		return -1;
	}

	cmsLog_debug("#### shmId=%d ####\n", shmId);
	if (shmId == UNINITIALIZED_SHM_ID)
	{
		cmsLog_error("shared memory is unintialized!");
		cmsMsg_cleanup(&msgHandle);
		return -1;
	}

	if ((cret = initDMdm(msgHandle, &shmId, WIFI_KEY_OFFSET,
			(void *)MDM_SHM_ATTACH_ADDR_WIFI)) != BCMRET_SUCCESS)
	{
		cmsLog_error("initMdm failed, cret=%d", cret);
		cmsMsg_cleanup(&msgHandle);
		return -1;
	}
	return 0;
}

int main(int argc, char **argv)
{
	char *buf;
	size_t count, t;
	SINT32 c;
	int d2n = 0, n2d = 0;
	int num;
	char *filename = NULL;
	CmsLogLevel logLevel = LOG_LEVEL_ERR;

	while ((c = getopt(argc, argv, "v:f:DN")) != -1)
	{
		switch (c)
		{
			case 'v':
				num = atoi(optarg);
				switch (num)
				{
					case 0:
						logLevel = LOG_LEVEL_ERR;
						break;

					case 1:
						logLevel = LOG_LEVEL_NOTICE;
						break;

					case 2:
						logLevel = LOG_LEVEL_DEBUG;
						break;

					default:
						break;
				}
				break;

			case 'f':
				filename = optarg;
				break;

			case 'D':
				d2n = 1;
				break;

			case 'N':
				n2d = 1;
				break;

			default:
				printf("bad arguments, exit");
				exit(-1);
		}
	}

	if (filename == NULL)
	{
		cmsLog_error("must provide filename via -f option!\n");
		exit(-1);
	}

	cmsLog_initWithName(EID_WLDATAELD, "get");

	if (init_cms() != 0)
	{
		exit(-1);
	}

	cmsLog_setLevel(logLevel);

	if (n2d)
	{
		FILE *input;
		long file_size;
		char *p;

		input = fopen(filename, "r");
		if (input == NULL)
		{
			cmsLog_error("Failed to open input file simple.json!");
			goto exit;
		}

		fseek(input, 0, SEEK_END);
		file_size = ftell(input);
		fseek(input, 0, SEEK_SET);
		buf = malloc(file_size);
		if (buf == NULL)
		{
			cmsLog_error("Failed to allocate buffer");
			goto exit;
		}
		count = 0;
		p = buf;
		while (count < (size_t)file_size)
		{
			t = fread(p, 1, (size_t)file_size, input);
			if (t == 0) break;
			p += t;
			count += t;
		}
		fclose(input);
		json_object *root_jso = json_tokener_parse(buf);
		free(buf);
		demap_nfm_to_mdm(root_jso);
		json_object_put(root_jso);
	}
	else if (d2n)
	{
		const char *str_output;
		FILE *output;
		const char *p;
		json_object *jso_root;

		jso_root = demap_mdm_to_nfm(MDMOID_DEV2_DATA_ELM_NETWORK);
		str_output = json_object_get_string(jso_root);
		if (str_output != NULL)
		{
			output = fopen(filename, "w");
			if (output == NULL)
			{
				cmsLog_error("Failed to open output file %s!", filename);
			}
			else
			{
				p = str_output;
				count = 0;
				while (count < strlen(str_output))
				{
					t = fwrite(str_output, 1, strlen(str_output), output);
					if (t == 0) break;
					p += t;
					count += t;
				}
			}
		}
		json_object_put(jso_root);
	}

exit:
	cmsLog_cleanup();
	cmsMsg_cleanup(&msgHandle);
	return 0;
}
