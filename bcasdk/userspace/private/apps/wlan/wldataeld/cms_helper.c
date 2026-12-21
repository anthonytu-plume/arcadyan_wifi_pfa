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

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)

#include <assert.h>

#include "sysutil.h"

#include "cms.h"
#include "cms_msg.h"
#include "cms_mdm.h"
#include "cms_util.h"
#include "cms_core.h"
#include "rut2_util.h"
#include "bcm_retcodes.h"
#include "bcm_ulog.h"

#include "debug.h"
#include "util.h"
#include "cms_helper.h"

/* ============  Global Var  ============ */
extern UBOOL8 isDistributedMdm;
extern SINT32 shmId;
int initLinkCheckDone = 0;

#define COLLECT_RESTART_MSG_PERIOD 500 //ms

/* ============  Function    ============ */

static void processSysMessage(CmsMsgHeader* msg)
{
#ifdef BRCM_BDK_BUILD
	switch ((UINT32) msg->type)
	{
		case CMS_MSG_MDM_INIT_DONE:
			// When we get this msg, all the intfStack msgs have been processed.
			if (!initLinkCheckDone)
			{
#if 0
				char initMsgBuf[sizeof(CmsMsgHeader)+sizeof(UINT32)] = {0};
				CmsMsgHeader *initMsg = (CmsMsgHeader *) initMsgBuf;
				UINT32 *dmPtr = (UINT32 *) (initMsg+1);
				CmsRet ret;

				NOTICE("Sending MDM_INITIALIZED from EID_WLSSK "
					"to EID_WIFI_MD");

				initMsg->type = CMS_MSG_MDM_INITIALIZED;
				initMsg->src = EID_WLSSK;
				initMsg->dst = EID_WIFI_MD;
				initMsg->flags_event = 1;
				initMsg->wordData = 0;
				initMsg->dataLength = sizeof(UINT32);
				*dmPtr = (UINT32) cmsMdm_isDataModelDevice2();

				if ((ret = cmsMsg_send(msgHandle, initMsg)) != CMSRET_SUCCESS)
				{
					ERROR("send of MDM_INITIALIZED event msg "
						"to %d failed. ret=%d", EID_WIFI_MD, ret);
				}
#endif /* 0 */
				initLinkCheckDone = TRUE;
			}
			break;

		default:
			ERROR("unknown message type (%d)\n", msg->type);
	}
#endif /* BRCM_BDK_BUILD */
}


BcmRet getShmId(void *msgHandle, SINT32 *shmId)
{
	UINT32 timeoutMs = 1000;
	CmsMsgHeader msg = EMPTY_MSG_HEADER;
	BcmRet ret;

	// msg.src expects the specificEid, which is returned by getHandleEid
	msg.src = cmsMsg_getHandleEid(msgHandle);
	// Traditionally, this was sent to SMD.  In Distributed MDM, it will be
	/* handled by the bus manager (*_md). */
	msg.dst = EID_SMD;
	msg.type = CMS_MSG_GET_SHMID;
	msg.flags_request = 1;

	ret = cmsMsg_sendAndGetReplyWithTimeout(msgHandle, &msg, timeoutMs);
	if (ret == BCMRET_TIMED_OUT)
	{
		/* assumes shmId is never 9809, which is value of BCMRET_TIMED_OUT */
		bcmuLog_error("could not get shmId from smd (ret=%d)", ret);
		return ret;
	}

	*shmId = (SINT32) ret;
	bcmuLog_debug("got smdId=%d", *shmId);
	return BCMRET_SUCCESS;
}


static CmsRet msghandle_init(CmsEntityId eid, void **msgHandle)
{
	CmsRet ret = CMSRET_SUCCESS;
	const char *busName;

	// Connect to the "CMS message bus".
	// For classic CMS, will attach to SMD_MESSAGE_ADDR,
	// For distributed MDM, will attach to WIFI_MSG_BUS
	busName = (isDistributedMdm) ? WIFI_MSG_BUS : SMD_MESSAGE_ADDR;
	NOTICE("initializing msg bus %s", busName);

	ret = cmsMsg_initOnBus(eid, 0, busName, msgHandle);
	if (ret != CMSRET_SUCCESS)
	{
		ERROR("msg initialization on %s failed, ret=%d", busName, ret);
		return ret;
	}

	ret = cmsMdm_registerThreadMsgHandle(TRUE, *msgHandle);

	return ret;
}

int init_local_cmsMsgHandle(int is_Encap_thread, void **msgHandle)
{
	CmsRet ret = CMSRET_SUCCESS;
	ret = msghandle_init(
		 (is_Encap_thread) ? EID_WLDATAELD : EID_WLDATAELD_COLLECT_THREAD,
		 msgHandle);

	return (ret == CMSRET_SUCCESS);
}

void uninit_local_cmsMsgHandle(void **msgHandle)
{
	cmsMsg_cleanup(msgHandle);
}

int cms_init(CmsEntityId eid, void **msgHandle)
{
	CmsRet ret = CMSRET_SUCCESS;
	SINT32 fd;
	CmsMsgHeader* msg = NULL;

	msghandle_init(eid, msgHandle);

	if (isDistributedMdm)
	{
		MdmInitConfig mdmConfig;
		memset(&mdmConfig, 0, sizeof(MdmInitConfig));

		mdmConfig.eid = eid;

		DEBUG("#### %s:%d #### mdmConfig.eid:0x%" PRIx64 " EID_WLDATAELD:0x%08X",
			__FUNCTION__, __LINE__, mdmConfig.eid, EID_WLDATAELD);

		mdmConfig.accessBit = NDA_ACCESS_BDK_MD;
		mdmConfig.intfStackEid = eid;
		mdmConfig.shmAttachAddr = (void *) MDM_SHM_ATTACH_ADDR_WIFI;
		mdmConfig.lockKeyOffset = WIFI_KEY_OFFSET;

		if (shmId == UNINITIALIZED_SHM_ID)
		{
			getShmId(*msgHandle, &shmId);
		}

		ret = cmsMdm_initWithConfig(&mdmConfig, *msgHandle, &shmId);
		if (ret != CMSRET_SUCCESS)
		{
			bcmuLog_error("MdmInit of existing MDM failed, ret=%d", ret);
			return ret;
		}
	}
	else
	{
		/* Regular MDM init (attach) */
		ret = cmsMdm_init(eid, msgHandle, &shmId);
	}

	if (ret != CMSRET_SUCCESS)
	{
		ERROR("MdmInit failed, ret=%d", ret);
		cmsMsg_cleanup(msgHandle);
		return ret;
	}

	DEBUG("consume messages before init\n");
	while ((ret = cmsMsg_receiveWithTimeout(*msgHandle, &msg,
		COLLECT_RESTART_MSG_PERIOD)) == CMSRET_SUCCESS)
	{
		processSysMessage(msg);
		CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
	}

	ret = cmsMsg_getEventHandle(*msgHandle, &fd);

	return ret;
}


void cms_cleanup(void **msgHandle)
{
	cmsMdm_cleanup();
	cmsMsg_cleanup(msgHandle);
}

void cms_dumpshminfo()
{
	MdmInfo mInfo;
	cmsMdm_getInfo(&mInfo);
	printf("MDM Shared Memory Region %p-%p (%dKB)\n\n",
		mInfo.shmBegin, mInfo.shmEnd,
		((UINT32)(mInfo.shmEnd - mInfo.shmBegin))/1024);
#ifdef SUPPORT_DEBUG_TOOLS
	cmsMem_dumpMemStats();
#endif
}

int cms_clean_object(MdmObjectId oid)
{
	void *mdmObj = NULL;
	InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
	UBOOL8 locked = FALSE;

	DEBUG("Entered: OID=%d", oid);

	if (RET_OK != cms_try_lock(&locked))
		return RET_FAIL;

	while (cmsObj_getNextFlags(oid, &iidStack, OGF_NO_VALUE_UPDATE,
			(void **)&mdmObj) == CMSRET_SUCCESS)
	{
		DEBUG("Delete [%d] with iid=%s", oid, cmsMdm_dumpIidStack(&iidStack));
		cmsObj_deleteInstance(oid, &iidStack);
		INIT_INSTANCE_ID_STACK(&iidStack);
		cmsObj_free((void**)&mdmObj);
	}

	cms_try_unlock(&locked);
	return RET_OK;
}

int cms_try_lock(UBOOL8 *locked_here)
{
	CmsRet cret;
	assert(locked_here);

	if ((cret = cmsLck_acquireLockWithTimeout(LOCK_TIMEOUT)) == CMSRET_SUCCESS)
	{
		*locked_here = TRUE;
		return RET_OK;
	}
	else if (cret == CMSRET_WOULD_DEADLOCK)
	{
		/* We ignore CMSRET_WOULD_DEADLOCK,
		 * assuming the calling thread already has cms lock.
		 */
		*locked_here = FALSE;
		return RET_OK;
	}
	else
	{
		ERROR("failed to get cms lock, error=%d", cret);
		cmsLck_dumpInfo();
		return RET_FAIL;
	}
}


int cms_try_unlock(UBOOL8 *locked_here)
{
	assert(locked_here);

	if (*locked_here == TRUE)
	{
		cmsLck_releaseLock();
		*locked_here = FALSE;
	}

	return RET_OK;
}

int cms_allow_mdm_update(void)
{
	int ret = 0;
	ret = (CMSRET_SUCCESS != rutUtil_Check_Dataelm_HOLD_status());
	return ret;
}

#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */
