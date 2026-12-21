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

#ifndef __TRAVERSAL_CONTEXT__
#define __TRAVERSAL_CONTEXT__

#include "cms_mdm.h"
#include "constants.h"

/* instance cache for instance mapping algorithm.
 * A simple cache of the last resolved instance node should be
 * sufficient. This is because the traversal algorithm will visit
 * the parent node first, before visiting any of the children
 * nodes. As a result, we can just keep an record of the most recently
 * resoved instance nodes and we should be able to calculate the parent
 * node's instance mapping, which is a base for searching for the target
 * instance. A bonus is that sometimes this searching can be omitted if
 * src_subtree_path is a prefix of the src_subtree_path in the cache, and
 * the src_stack also matches the src_stack in the cache.
 * */
struct instance_mapping_cache {
	char src_subtree_path[MAX_PATH_LEN];    /* the generic subtree path of the last resolved source node. */
	InstanceIdStack src_stack;              /* the instance Id stack of the source subtree. */
	InstanceIdStack target_stack;           /* the instance Id stack of the target subtree for the last resolved node. */
};

/* The traversal context of D2N or N2D mapping. */
struct traversal_context {
	char generic_path[MAX_PATH_LEN];        /* generic "object" path of the node being visited.
											   It must combine with param_name to form the generic
											   path of the node being visited. */
	char param_name[MAX_PARAM_NAME_LEN];    /* the "parameter" name of the node being visited. */
	InstanceIdStack stack;                  /* the instance id stack of the node being visited. */
	struct instance_mapping_cache im_cache; /* instance mapping cache. */
	void *jso_root;                         /* in D2N mapping, jso_root is the data storing the output of mapping.
	                                         * in N2D mapping, jso_root is the source data base.
											 */
	void *data;                             /* Any additional data to be used. Currently this is used in N2D mapping
	                                         * to store the mdm_prune_list in order to implement "delete" operation
											 * in N2D mapping.
											 */
};

void dump_context(const struct traversal_context *context);

#endif /* __TRAVERSAL_CONTEXT__ */
