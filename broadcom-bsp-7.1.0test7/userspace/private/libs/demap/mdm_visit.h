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

#ifndef __MDM_VISIT__
#define __MDM_VISIT__

#include "cms_mdm.h"
#include "cms_params.h"
#include "mdm_types.h"

typedef enum {
	MDM_OBJECT_NODE,
	MDM_PARAM_NODE,
} MDM_NODE_TYPE;

typedef struct mdm_node {
	MDM_NODE_TYPE type;
	union {
		const MdmObjectNode *objNode;
		struct {
			const MdmParamNode *paramNode;
			void *paramValue;
		};
	} data;
} MdmNode;

struct mdmParamTrvCbCtx
{
	InstanceIdStack *iidStack;
	void *userfunc; //passed from mdm_visit
	void *userarg; //passed from mdm_visit
	int userret;
};

typedef int (mdmTraverseCallbackFunc)(const char *generic_obj_path,
									  const char *param_name,
									  const InstanceIdStack *iidStack,
									  const void *value,
									  void *userarg,
									  int flags);
/**
 * Passed to mdmTraverseCallbackFunc as one of the flags values to indicate
 * that this is the second time a container (array or object) is being
 * called, after all of it's members have been iterated over.
 */
#define MDM_VISIT_SECOND 0x02

/**
 * This mdmTraverseCallbackFunc return value indicates that iteration
 * should proceed normally.
 */
#define MDM_VISIT_RETURN_CONTINUE 0

/**
 * This mdmTraverseCallbackFunc return value indicates that iteration
 * over the members of the current object should be skipped.
 * If the current object isn't a container (array or object), this
 * is no different than MDM_VISIT_RETURN_CONTINUE.
 */
#define MDM_VISIT_RETURN_SKIP 7547

/**
 * This mdmTraverseCallbackFunc return value indicates that iteration
 * of the fields/elements of the <b>containing</b> object should stop
 * and continue "popped up" a level of the object hierarchy.
 * For example, returning this when handling arg will result in
 * arg3 and any other fields being skipped.   The next call to userfunc
 * will be the MDM_VISIT_SECOND call on "foo", followed by a userfunc
 * call on "bar".
 * <pre>
 * {
 *	 "foo": {
 *	   "arg1": 1,
 *	   "arg2": 2,
 *	   "arg3": 3,
 *	   ...
 *	 },
 *	 "bar": {
 *	   ...
 *	 }
 * }
 * </pre>
 */
#define MDM_VISIT_RETURN_POP 767

/**
 * This mdmTraverseCallbackFunc return value indicates that iteration
 * should stop immediately, and cause mdm_visit to return success.
 */
#define MDM_VISIT_RETURN_STOP 7867

/**
 * This mdmTraverseCallbackFunc return value indicates that iteration
 * should stop immediately, and cause mdm_visit to return an error.
 */
#define MDM_VISIT_RETURN_ERROR -1

int mdm_visit(MdmNode *mno,
			  const InstanceIdStack *iidStack,
			  mdmTraverseCallbackFunc *userfunc, void *userarg);
#endif /* __MDM_VISIT__ */

