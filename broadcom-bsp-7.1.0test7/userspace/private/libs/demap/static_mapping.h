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

#ifndef __STATIC_MAPPING__
#define __STATIC_MAPPING__

#include "value_mapping.h"
#include "constants.h"

/* The nfm param information for static mapping. */
typedef struct nfm_param_info
{
	char *generic_path;   /* A generic path which contains {i} notation to represent instance nodes.*/
	json_type type;                    /* The json_type of the node. */
	json_type sub_type;                /* sub_type is valid when type is json_array. */
} NfmParamInfo;

/* The mdm param information for static mapping.
 * There is some redundancy in the information, for example:
 * generic_path is the static path of the node to be mapped, this generally
 * is a static path of a MDM parameter. Generic_path contains the information
 * of oid and param_name already. The reason that oid and param_name are included
 * are for ease of programming. The static mapping table is auto-generated anyways.
 */
typedef struct mdmParam_info
{
	char *generic_path;  /* A generic path which contains {i} notation to represent instance nodes. */
	MdmObjectId oid;                                 /* the oid of the correpsonding MDM object. */
	char *param_name;  /* parameter name of the node to be mapped. */
	MdmParamTypes type;                              /* The type of parameter as in MDM. */
} MdmParamInfo;


/* The static mapping entry structure between NFM and MDM. */
typedef struct nfm_dm_mapping_param
{
	NfmParamInfo ni;              /* Static mapping information of the NFM node. */
	MdmParamInfo mi;              /* Static mapping information of the MDM node. */
	ValueMapper *vmapper;         /* The value mapper if value conversion is needed. */
	unsigned char dir;            /* Either D2N(DataModel/MDM to NFM) or N2D(NFM to DataModel/MDM */
} NfmDmMappingParam;

extern NfmDmMappingParam static_mapping_table_sorted_by_dm_path[];
extern NfmDmMappingParam static_mapping_table_sorted_by_nfm_path[];
extern NfmDmMappingParam static_mapping_table[];
extern const unsigned int static_mapping_table_size;

extern const char *wfa_fake_list_table[];
extern const unsigned int wfa_fake_list_table_size;

NfmDmMappingParam *do_static_mapping(const char *generic_path,
									 const char *param_name,
									 DIRECTION dir);

#endif /* __STATIC_MAPPING__ */
