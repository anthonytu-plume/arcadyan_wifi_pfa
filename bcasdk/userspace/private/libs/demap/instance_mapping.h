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

#ifndef __INSTANCE_MAPPING__
#define __INSTANCE_MAPPING__

#include <stdbool.h>
#include <json-c/json_types.h>

#include "static_mapping.h"
#include "value_mapping.h"
#include "traversal_context.h"
#include "constants.h"

/* The values of key parameters. */
typedef struct key_param_value
{
	size_t num_keys;                    /* The number of key parameters for a given object. Can be up to MAX_KEY_NUM. */
	GenericParamValue val[MAX_KEY_NUM]; /* The value of each key parameters. */
} KeyParamValue;

/* The static mapping between a Datamodel key parameter and a NFM key parameter. */
typedef struct key_param_mapping
{
	MdmParamTypes dm_param_type;                  /* The type of the DM key parameter. */
	char dm_param_name[MAX_PARAM_NAME_LEN];       /* The name of the DM key parameter. */
	json_type nfm_param_type;                     /* The type of the NFM key parameter. */
	json_type nfm_param_subtype;                  /* The subtype of the NFM key parameter.
													 It is only valid when nfm_param_subtype
													 is json_array.
												   */
	char nfm_param_name[MAX_PARAM_NAME_LEN];     /* The name of the NFM key parameter. */
	ValueMapper *vmapper;                        /* The value mapper if needed. */
} KeyParamMapping;

typedef struct key_param_info
{
	size_t num_keys;
	KeyParamMapping key_map[MAX_KEY_NUM];
} KeyParamInfo;


/* The structure holdes all key parameter information for a pair of mapped static node. */
typedef struct key_param_entry
{
	const char *dm_generic_obj_path;   /* the generic object path of DM node. */
	const char *nfm_generic_obj_path;  /* the generic object path of the NFM node. */
	MdmObjectId oid;                   /* include redundant oid information for ease of processing. */
	KeyParamInfo key_info;             /* key parameters for the both sides of NFM and DM. */
} KeyParamEntry;

int do_instance_mapping(struct traversal_context *context,
						const void *parent,
						const NfmDmMappingParam *p,
						InstanceIdStack *iidStack,
						DIRECTION dir,
						bool add_if_not_found);

const KeyParamEntry* get_key_param_info(const char *generic_path, DataDomain domain);

#endif /* __INSTANCE_MAPPING__ */
