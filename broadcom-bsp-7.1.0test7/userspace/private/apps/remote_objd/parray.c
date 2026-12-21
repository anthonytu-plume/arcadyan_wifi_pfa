/***********************************************************************
 *
 *
<:copyright-BRCM:2019:proprietary:standard

   Copyright (c) 2019 Broadcom
   All Rights Reserved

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

/*!\file parray.c
 * \brief This file implements a helper data structure to hold the array of
 * parameters for a particular mdm object.
 */

#include <stdio.h>
#include <errno.h>

#include "bcm_retcodes.h"
#include "cms_mdm.h"
#include "cms_util.h"
#include "bcm_ulog.h"
#include "parray.h"

ParamArray* parray_new()
{
    return cmsVbuf_new();
}

BcmRet parray_insert(ParamArray *pa, BcmGenericParamInfo *from, UINT32 num)
{
    BcmRet ret;

    ret = (BcmRet) cmsVbuf_put(pa, from, sizeof(BcmGenericParamInfo) * num);
    if (ret == BCMRET_SUCCESS)
    {
        UINT32 i=0;
        // As an optimization, transfer ownership of the fullpath, type, value,
        // and profile strings to pInfoArray, so null out the pointers in the
        // source struct.
        for (i = 0; i < num; i++)
        {
            BcmGenericParamInfo *paramInfo = from + i;
            paramInfo->fullpath = NULL;
            paramInfo->type = NULL;
            paramInfo->value = NULL;
            paramInfo->profile = NULL;
        }
    }
    return ret;
}

UINT32 parray_get_count(const ParamArray *pa)
{
    if (pa == NULL)
    {
        return 0;
    }
    return (pa->size) / sizeof(BcmGenericParamInfo);
}

void parray_free(ParamArray *pa)
{
    UINT32 i;
    BcmGenericParamInfo *p;

    if (pa == NULL)
    {
        return;
    }

    for (i = 0; i < parray_get_count(pa); i++)
    {
        p = (BcmGenericParamInfo *)(pa->data) + i;
        CMSMEM_FREE_BUF_AND_NULL_PTR(p->fullpath);
        CMSMEM_FREE_BUF_AND_NULL_PTR(p->type);
        CMSMEM_FREE_BUF_AND_NULL_PTR(p->value);
        CMSMEM_FREE_BUF_AND_NULL_PTR(p->profile);
    }
    cmsVbuf_destroy(pa);
}
