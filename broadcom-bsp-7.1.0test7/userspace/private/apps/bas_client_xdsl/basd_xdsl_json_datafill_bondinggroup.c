/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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
*********************************************************************/

#include "bas_defines.h"
#include "bas_json.h"
#include "basd_xdsl_json_datafill_bondinggroup.h"

#include <assert.h>


#undef bool
#include "xdsldrv.h"

int datafill_bondingGroup(bondingGroup_t* cobj
							,datafill_meta_t* pmeta_parent
							,unsigned int metaFieldIdx
							,unsigned int idx)
{
    datafill_meta_t *pmeta = NULL;
	bool updated = false;

    static int32_t linesids[2] = {0,1};
    
    if(NULL==(pmeta = DFMCreate( BGROUP_DFIDX_MAX )))
		return 1;
	if(!DFMInitChild(pmeta, cobj, bondinggroup_dfnames, pmeta_parent, metaFieldIdx, true)) {
		DFMFreeChild(pmeta);
		return 1;
	}

    if ( DFMCheckFilter(pmeta, pmeta->pcommon->uri->path, false) ) {
        cobj->groupNumber = 0;
        pmeta->dfstate[BGROUP_DFIDX_groupNumber] = true;
#if defined(SUPPORT_DSL_BONDING)
        cobj->linesInGroup = 2;
#else
        cobj->linesInGroup = 1;
#endif
        pmeta->dfstate[BGROUP_DFIDX_linesInGroup] = true;
        cobj->lines = linesids;
        pmeta->dfstate[BGROUP_DFIDX_lines] = true;

        adslMibInfo adslMib;
        long len = sizeof(adslMib);
        if (!xdslCtl_GetObjectValue(0, NULL, 0, (char *)&adslMib, &len)) {
            cobj->aggrRateDs = adslMib.xdslInfo.dirInfo[DS_DIRECTION].lpInfo[0].dataRate;
            pmeta->dfstate[BGROUP_DFIDX_aggrRateDs] = true;
            cobj->aggrRateUs = adslMib.xdslInfo.dirInfo[US_DIRECTION].lpInfo[0].dataRate;
            pmeta->dfstate[BGROUP_DFIDX_aggrRateUs] = true;
        }
#if defined(SUPPORT_DSL_BONDING)
        if (!xdslCtl_GetObjectValue(1, NULL, 0, (char *)&adslMib, &len)) {
            cobj->aggrRateDs += adslMib.xdslInfo.dirInfo[DS_DIRECTION].lpInfo[0].dataRate;
            pmeta->dfstate[BGROUP_DFIDX_aggrRateDs] = true;
            cobj->aggrRateUs += adslMib.xdslInfo.dirInfo[US_DIRECTION].lpInfo[0].dataRate;
            pmeta->dfstate[BGROUP_DFIDX_aggrRateUs] = true;
        }
#endif
        updated = true;
    }

    DFMFreeChild(pmeta);
	
	return !updated;
}
