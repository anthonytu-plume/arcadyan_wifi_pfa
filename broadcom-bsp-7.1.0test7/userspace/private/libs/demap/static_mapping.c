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

#include <stdlib.h>
#include <assert.h>

#include "cms_util.h"
#include "static_mapping.h"

static int dm_generic_path_cmp(const void *a1, const void *a2)
{
    const NfmDmMappingParam *b1, *b2;
    const char *s1, *s2;

    b1 = (NfmDmMappingParam *)a1;
    b2 = (NfmDmMappingParam *)a2;
    s1 = (const char *)b1->mi.generic_path;
    s2 = (const char *)b2->mi.generic_path;
    assert(s1);
    assert(s2);
    return cmsUtl_strcmp(s1, s2);
}

static int nfm_generic_path_cmp(const void *a1, const void *a2)
{
    const NfmDmMappingParam *b1, *b2;
    const char *s1, *s2;

    b1 = (NfmDmMappingParam *)a1;
    b2 = (NfmDmMappingParam *)a2;
    s1 = (const char *)b1->ni.generic_path;
    s2 = (const char *)b2->ni.generic_path;
    assert(s1);
    assert(s2);
    return cmsUtl_strcmp(s1, s2);
}

NfmDmMappingParam *do_static_mapping(const char *generic_path,
             const char *param_name,
             DIRECTION dir)
{
    NfmDmMappingParam key = {0};
    NfmDmMappingParam *result;
    size_t remaining;
    char path_buf[MAX_PATH_LEN] = {0};

    //Construct full path key for bsearch
    remaining = sizeof(path_buf);
    strncpy(path_buf, generic_path, sizeof(path_buf) - 1);
    remaining -= strlen(path_buf);
    strncat(path_buf, param_name, remaining - 1);

    if (dir == N2D)
    {
        key.ni.generic_path = path_buf;
        result = bsearch(&key, static_mapping_table_sorted_by_nfm_path,
            static_mapping_table_size, sizeof(NfmDmMappingParam),
            &nfm_generic_path_cmp);
    }
    else
    {
        key.mi.generic_path = path_buf;
        result = bsearch(&key, static_mapping_table_sorted_by_dm_path,
                static_mapping_table_size, sizeof(NfmDmMappingParam),
                &dm_generic_path_cmp);
    }

    if (result && (result->dir & (1 << dir)) == 0)
    {
        result = NULL;
    }

    return result;
}
