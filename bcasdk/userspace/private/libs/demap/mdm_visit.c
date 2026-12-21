/***********************************************************************
 *
 *	Copyright (c) 2024 Broadcom
 *	All Rights Reserved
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

#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <assert.h>
#include <stdbool.h>
#include "mdm.h"
#include "mdm_private.h"
#include "cms_phl.h"
#include "cms_obj.h"
#include "cms_util.h"
#include "cms_log.h"
#include "mdm_visit.h"

static int _mdm_visit(MdmNode *mno,
			  const InstanceIdStack *iidStack,
			  mdmTraverseCallbackFunc userfunc, void *userarg);


/* callback function to be used in mdm_traverseParamNodes */
static UBOOL8 _mdmParamTrvCb(const MdmParamNode *paramNode,
							 void *newVal __attribute__((unused)),
							 void *currVal,
							 void *cbContext)
{
	int userret;
	struct mdmParamTrvCbCtx *ctx = (struct mdmParamTrvCbCtx*)cbContext;
	MdmNode node = {0};
	char valBuf[BUFLEN_32] = {0};
	char *currStr = NULL;

	currStr = valBuf;

	switch(paramNode->type)
	{
		case MPT_STRING:
		case MPT_DATE_TIME:
		case MPT_BASE64:
		case MPT_HEX_BINARY:
		case MPT_UUID:
		case MPT_IP_ADDR:
		case MPT_MAC_ADDR:
		case MPT_DECIMAL:
		{
			char **currStrPtr = (char **) currVal;

			currStr = (*currStrPtr);

			if (currStr == NULL)
			{
			   currStr = valBuf;
			}
			break;
		}

		case MPT_INTEGER:
		{
			SINT32 *ivalPtr = (SINT32 *) currVal;
			SINT32 ival = (*ivalPtr);

			/* convert integer to string */
			sprintf(valBuf, "%d", ival);
			break;
		}

		case MPT_UNSIGNED_INTEGER:
		case MPT_STATS_COUNTER32:
		{
			UINT32 *uvalPtr = (UINT32 *) currVal;
			UINT32 uval = (*uvalPtr);

			/* convert integer to string */
			sprintf(valBuf, "%u", uval);
			break;
		}

		case MPT_LONG64:
		{
			SINT64 *ivalPtr = (SINT64 *) currVal;
			SINT64 ival = (*ivalPtr);

			/* convert integer to string */
			sprintf(valBuf, "%" PRId64, ival);
			break;
		}

		case MPT_UNSIGNED_LONG64:
		case MPT_STATS_COUNTER64:
		{
			UINT64 *uvalPtr = (UINT64 *) currVal;
			UINT64 uval = (*uvalPtr);;

			/* convert integer to string */
			sprintf(valBuf, "%" PRIu64, uval);
			break;
		}

		case MPT_BOOLEAN:
		{
			UBOOL8 *bvalPtr = (UBOOL8 *) currVal;
			UBOOL8 bval = (*bvalPtr);

			sprintf(valBuf, "%s", (bval ? "TRUE" : "FALSE"));
			break;
		}
	}

	node.type = MDM_PARAM_NODE;
	node.data.paramNode = paramNode;
	node.data.paramValue = currStr;
	userret = ctx->userret = _mdm_visit(&node, ctx->iidStack, ctx->userfunc, ctx->userarg);

	/* return TRUE to tell mdm_traverseParamNodes it's ok to walk through the next param node,
	 * otherwise, return FALSE to abort.
	 */
	return (userret == MDM_VISIT_RETURN_CONTINUE) ? TRUE : FALSE;
}

static int _mdm_visit(MdmNode *mno,
					  const InstanceIdStack *iidStack,
					  mdmTraverseCallbackFunc *userfunc, void *userarg)
{
	int userret = MDM_VISIT_RETURN_ERROR;
	CmsRet ret;

	if (!mno || !iidStack || !userfunc)
	{
		return MDM_VISIT_RETURN_ERROR;
	}

	/* Immediately call userfunc for the paramNode or the objNode that belongs to
	 * indirect0, indirect1 and indirect2 is the instance of the deepest level
	 */
	if (mno->type == MDM_PARAM_NODE)
	{
		const MdmParamNode *paramNode = mno->data.paramNode;

		if (!paramNode)
		{
			userret = MDM_VISIT_RETURN_ERROR;
		}
		else
		{
			userret = userfunc((const char *)paramNode->parent->genericFullpath,
							paramNode->name,
							iidStack,
							mno->data.paramValue,
							userarg,
							0);
		}
	}
	else if (mno->type == MDM_OBJECT_NODE)
	{
		const MdmObjectNode *objNode = mno->data.objNode;

		if (!objNode)
		{
			userret = MDM_VISIT_RETURN_ERROR;
		}
		else if ((IS_INDIRECT0(objNode)) ||
			     (IS_INDIRECT1(objNode)) ||
			     (IS_INDIRECT2(objNode) && (DEPTH_OF_IIDSTACK(iidStack) == objNode->instanceDepth ||
										    DEPTH_OF_IIDSTACK(iidStack) + 1 == objNode->instanceDepth)))
		{
			userret = userfunc((const char *)objNode->genericFullpath,
							NULL,
							iidStack,
							NULL,
							userarg,
							0);
		}
		else
		{
			userret = MDM_VISIT_RETURN_CONTINUE;
		}
	}

	switch (userret)
	{
		case MDM_VISIT_RETURN_CONTINUE:
			break;

		case MDM_VISIT_RETURN_SKIP:
		case MDM_VISIT_RETURN_POP:
		case MDM_VISIT_RETURN_STOP:
		case MDM_VISIT_RETURN_ERROR:
			return userret;

		default:
			cmsLog_error("ERROR: invalid return value from _mdm_visit userfunc: %d",
				 userret);
			return MDM_VISIT_RETURN_ERROR;
	}

	/* traverse down if mno is an object node */
	if (mno->type == MDM_OBJECT_NODE)
	{
		const MdmObjectNode *objNode = mno->data.objNode;
		MdmNode node = {0};

		node.type = MDM_OBJECT_NODE;

		if ((IS_INDIRECT0(objNode)) ||
		   (IS_INDIRECT1(objNode)) ||
		   (IS_INDIRECT2(objNode) && (DEPTH_OF_IIDSTACK(iidStack) == objNode->instanceDepth)))
		{
			UINT32 i;
			struct mdmParamTrvCbCtx ctx = {0};

			ctx.iidStack = (InstanceIdStack*)iidStack;
			ctx.userfunc = userfunc;
			ctx.userarg = userarg;

			/* (1) traverse each parameters of this object node */
			ret = mdm_traverseParamNodes(objNode->oid,
									  iidStack,
									  NULL,
									  _mdmParamTrvCb,
									  (void*)&ctx);
			if (ret != CMSRET_SUCCESS)
			{
				cmsLog_error("mdm_traverseParamNodes failed, ret=%d", ret);
				cmsAst_assert(0); /* this should never happen */
			}

			if (ctx.userret != MDM_VISIT_RETURN_CONTINUE)
			{
				return ctx.userret;
			}

			/* (2) and recurse to its child objNodes. */
			for (i=0; i < objNode->numChildObjNodes; i++)
			{
				node.data.objNode = &(objNode->childObjNodes[i]);

				userret = _mdm_visit(&node, iidStack, userfunc, userarg);
				if (userret == MDM_VISIT_RETURN_POP)
					break;
				if (userret == MDM_VISIT_RETURN_STOP ||
					userret == MDM_VISIT_RETURN_ERROR)
					return userret;
				if (userret != MDM_VISIT_RETURN_CONTINUE &&
					userret != MDM_VISIT_RETURN_SKIP)
				{
					cmsLog_error("INTERNAL ERROR: _mdm_visit returned %d",
						   userret);
					return MDM_VISIT_RETURN_ERROR;
				}
			}

			// Call userfunc for the second type on object types, after all
			// members of the object have been visited.
			// Non-object types will have already returned before this point.
			userret = userfunc((const char *)objNode->genericFullpath,
							NULL,
							iidStack,
							NULL,
							userarg,
							MDM_VISIT_SECOND);
			switch (userret)
			{
				case MDM_VISIT_RETURN_SKIP:
				case MDM_VISIT_RETURN_POP:
				 // These are not really sensible during MDM_VISIT_SECOND,
				 // but map them to MDM_VISIT_CONTINUE anyway.
				 // FALLTHROUGH
				case MDM_VISIT_RETURN_CONTINUE: return MDM_VISIT_RETURN_CONTINUE;
				case MDM_VISIT_RETURN_STOP:
				case MDM_VISIT_RETURN_ERROR: return userret;
				default:
					cmsLog_error("ERROR: invalid return value from _mdm_visit userfunc: %d",
						   userret);
					return MDM_VISIT_RETURN_ERROR;
			}
		}
		else if (IS_INDIRECT2(objNode) && (DEPTH_OF_IIDSTACK(iidStack)+1 == objNode->instanceDepth))
		{
			InstanceIdStack childIidStack;
			InstanceHeadNode *instHead = NULL;
			InstanceDescNode *instDesc = NULL;

			if ((instHead = mdm_getInstanceHead(objNode, iidStack)) == NULL)
			{
				cmsLog_error("could not find instance head for %s",
						 cmsMdm_dumpIidStack(iidStack));
			}
			else
				instDesc = (InstanceDescNode *) instHead->objData;

			while (instDesc != NULL)
			{
				/* recursively visit each instance of this object, which is the top of a sub-tree */
				{
					node.data.objNode = objNode;
					childIidStack = *iidStack;
					PUSH_INSTANCE_ID(&childIidStack, instDesc->instanceId);
					//printf("(instanceId=%d)======> DOWN to _mdm_visit\n\n", instDesc->instanceId);

					userret = _mdm_visit(&node, &childIidStack, userfunc, userarg);
					if (userret == MDM_VISIT_RETURN_POP)
						break;
					if (userret == MDM_VISIT_RETURN_STOP ||
						userret == MDM_VISIT_RETURN_ERROR)
						return userret;
					if (userret != MDM_VISIT_RETURN_CONTINUE &&
						userret != MDM_VISIT_RETURN_SKIP)
					{
						cmsLog_error("INTERNAL ERROR: _mdm_visit returned %d",
							   userret);
						return MDM_VISIT_RETURN_ERROR;
					}
					//printf("(instanceId=%d)<====== BACK from _mdm_visit\n\n", instDesc->instanceId);
				}
				instDesc = instDesc->next;
			}
		}
		else
		{
			cmsLog_error("could not determine action, objNode %s depth=%d iidStack=%s",
						 mdm_oidToGenericPath(objNode->oid),
						 objNode->instanceDepth,
						 cmsMdm_dumpIidStack(iidStack));
			return MDM_VISIT_RETURN_ERROR;
		}
	}
	return MDM_VISIT_RETURN_CONTINUE;
}

/* assumes locks are acquired! */
int mdm_visit(MdmNode *mno,
			  const InstanceIdStack *iidStack,
			  mdmTraverseCallbackFunc *userfunc, void *userarg)
{
	int ret;

	ret = _mdm_visit(mno, iidStack, userfunc, userarg);

	switch (ret)
	{
		case MDM_VISIT_RETURN_CONTINUE:
		case MDM_VISIT_RETURN_SKIP:
		case MDM_VISIT_RETURN_POP:
		case MDM_VISIT_RETURN_STOP:
			return 0;
		default:
			return MDM_VISIT_RETURN_ERROR;
	}
}

