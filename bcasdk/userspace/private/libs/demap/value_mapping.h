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

#ifndef __VALUE_MAPPING__
#define __VALUE_MAPPING__

#include <json-c/json_types.h>
#include "cms_mdm.h"
#include "cms_params.h"
#include "constants.h"

/* Represents the value of a nfm node. */
typedef struct nfm_param_value
{
	json_object *data;  /* the data here actually contains type and value
	                     * since it is a json_object.
						 */
	json_type type;     /* The type of the json_object. */
	json_type sub_type; /* The type of the array item if type is json_type_array */
} NfmParamValue;


/* Represents the value of a MDM parameter as in DM database. */
typedef struct dm_param_value
{
	char *data;         /* the value of the MDM parameter represented in string format. */
	MdmParamTypes type; /* the type of the MDM parameter. */
} DmParamValue;


/* An umbrella structure to hold a generic value of a node. */
typedef struct generic_param_value
{
	DataDomain domain;         /* specifies the domain of the value. */
	union {                    /* if domain is DOMAIN_NFM, use u.npv, otherwise use u.dpv */
		NfmParamValue npv;
		DmParamValue dpv;
	} u;
} GenericParamValue;

typedef int(ValueMapper)(const GenericParamValue *src, GenericParamValue *target);

int value_mapper_GENERIC_ARRAY(const GenericParamValue *src, GenericParamValue *target);

int value_mapper_CREATE_EMPTY_ARRAY(const GenericParamValue *src, GenericParamValue *target);

int do_value_mapping(ValueMapper *vmapper,
					 const GenericParamValue *src,
					 GenericParamValue *target);

#endif /* __VALUE_MAPPING__ */
