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

#ifndef __NFM_HELPER__
#define __NFM_HELPER__

#include <json-c/json_types.h>
#include <stdbool.h>

#include "os_defs.h"
#include "instance_mapping.h"
#include "value_mapping.h"


/* Add an instance to the NFM database with nfm_generic_path and
 * parent_iidStack.
 * This function also sets the key parameters' values based
 * on key_info and nfm_key_value passed in.
 * Return value: On success, this function returns 0, and instance_id is
 * set with the instance id added.
 * On failure, this function returns -1.
 */
int search_nfm_instance(json_object *jso_root,
						const char *nfm_generic_path,
						const InstanceIdStack *parent_iidStack,
						const KeyParamInfo *key_info,
						const KeyParamValue *nfm_key_value,
						UINT32 *instance_id);

/* Search for a particular nfm instance given the generic_obj_path,
 * parent_stack, key_info and nfm_key_value. In effect, this function will
 * compare all instances under the specified [nfm_generic_obj_path, nfm_stack]
 * to locate a match for key parameters passed in as [key_info, nfm_key_value].
 * Return value: if a match is found, return 0 and set instance_id to be
 * the instance located.
 * If no match is found, return -1.
 */
int add_nfm_instance(json_object *jso_root,
					 const char *nfm_generic_obj_path,
					 const InstanceIdStack *nfm_stack,
					 const KeyParamInfo *key_info,
					 KeyParamValue *nfm_key_value,
					 UINT32 *instance_id);

/* Given a nfm_generic_path and iidStack, walk the NFM json tree to locate
 * the end point of the path. If create is true, this function will create
 * json objects along the way. If create is false, this function will stop
 * warking the path once no match is found.
 */
json_object *walk_nfm_fullpath(json_object *jso_root,
							   const char *nfm_generic_path,
							   const InstanceIdStack *iidStack,
							   bool create);

/* Set a NFM parameter to specified value. */
int apply_nfm_value(json_object *jso_root,
					const char *target_generic_path,
					const InstanceIdStack *iidStack,
					GenericParamValue *val);

/* Retrive key values of a given NFM instance in a NFM json array object. */
int get_nfm_key_values(const void *parent, const KeyParamInfo *key_info, KeyParamValue *key_value);

#endif /* __NFM_HELPER__ */
