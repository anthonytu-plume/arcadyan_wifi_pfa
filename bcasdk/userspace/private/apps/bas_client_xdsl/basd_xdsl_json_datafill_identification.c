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
#include "basd_xdsl_json_datafill_identification.h"
#include <assert.h>
#include "bcm_boarddriverctl.h"


#undef bool
#include "xdsldrv.h"

static
int datafill_fwInfo_phyVersion(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	bool isRequested = true;
	fwVersion_t* cobj = (fwVersion_t*)pmeta_parent->cobj;
	static char* verEmpty = "";
	BcmRet bcmRet;

	static adslVersionInfo adslVer; // no particular reason to treat it similar to adslMib object, so keeping it simple for now
	
	// No particular need to create meta object for this
	// just need to check whether filter/acl would allow access to this field
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	
	if ( fieldIdx == FWINFO_DFIDX_drvVersion ) {
		// drv field is marked OPTIONAL
		isRequested
			// so either we specifically set it to be available
			= cobj->drv.valid
			// or it is in the uri
			|| ( strstr(pmeta_parent->pcommon->filter, pmeta_parent->pcommon->uri->path)==pmeta_parent->pcommon->filter); 
	}

	if ( !(isRequested
		   && DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, true) ))
		return 1; // reminder: uri in the parent will be restored by the parent itself
	
	// we are not expecting this function to be called more than once per request
	// so on entry we set all the affected fields to the empty values
	cobj->phy = verEmpty;
	cobj->drv.data = verEmpty;

	
	if ( fieldIdx == FWINFO_DFIDX_drvVersion ) {
		// not particularly needed because we always set it to true in identification object
		// but formally setting here for scenarios when it's not set and isRequested thru explicit query
		cobj->drv.valid = true;
	}

	if ( BCMRET_SUCCESS==(bcmRet = xdslCtl_GetVersion(0, &adslVer)) ) {
		char* ptrDotStr = NULL;
		// need to "erase" portion ".d" in phyVerStr
		if ( NULL!= (ptrDotStr=strstr(adslVer.phyVerStr,".d")) ) {
			*ptrDotStr = '\0';
		}

		// need to change drvVerStr to have "A2x0" followed by drvVerStr
		// since we have drvVerStr in phyVerStr, we can reuse it
		if (ptrDotStr) // just in case make sure we found ".d" section
		{
			snprintf(adslVer.drvVerStr, sizeof(adslVer.drvVerStr), "A2x0%s", ptrDotStr+2);
		}
		
		cobj->phy = adslVer.phyVerStr;
		cobj->drv.data = adslVer.drvVerStr;
		
		pmeta_parent->dfstate[FWINFO_DFIDX_phyVersion] = true;
		pmeta_parent->dfstate[FWINFO_DFIDX_drvVersion] = true;
	}
	else
		return 1;

	return 0;
}

static
int datafill_identification_fwInfo(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	datafill_meta_t *pmeta = NULL;
	fwVersion_t *cobj = &((identification_t*)(pmeta_parent->cobj))->fwVersion;
	bool updated = false;

	if(NULL==(pmeta = DFMCreate( FWINFO_DFIDX_MAX ) ) )
		return 1;
	if(!DFMInitChild(pmeta, cobj, fwInfo_dfnames, pmeta_parent, fieldIdx, true)) {
		DFMFreeChild(pmeta);
		return 1;
	}

	if ( DFMCheckFilter(pmeta, pmeta->pcommon->uri->path, false) ) {
		// Since for this object we have only phyVersion drvVersion fields
		// which can be handled by single driver function call
		// but for the sake of example, going to fill the data formally
		unsigned int curFieldIdx;

		for (curFieldIdx=0;curFieldIdx<pmeta->field_count;curFieldIdx++) {
			if (pmeta->dfstate[curFieldIdx]!=true) {
				switch(curFieldIdx) {
				case FWINFO_DFIDX_phyVersion:
				case FWINFO_DFIDX_drvVersion:
					if(!datafill_fwInfo_phyVersion(pmeta, curFieldIdx))
						updated = true; // we found at least one field was filled
					break;
				default:;
				}
			}
			BPTruncate(pmeta->pcommon->uri, pmeta->uri_length);
		}
		pmeta_parent->dfstate[fieldIdx] = updated;
	}

	DFMFreeChild(pmeta);

	return !updated;
}

static
int datafill_identification_others(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	identification_t *cobj = (identification_t*) (pmeta_parent->cobj);

	// No particular need to create meta object for this
	// just need to check whether filter/acl would allow access to this field
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, true))
		return 1; // reminder: uri in the parent will be restored by the parent itself
	
	switch (fieldIdx) {
	case IDENT_DFIDX_deviceType:
		cobj->deviceType = "CPE";
		pmeta_parent->dfstate[fieldIdx] = true;
		break;
	case IDENT_DFIDX_chipset:
        {
            static char chipStr[16]="BCM";
            unsigned int  n, chipId;
            cobj->chipset = chipStr;
            pmeta_parent->dfstate[fieldIdx] = true;
            n = 3; // to point past 'BCM'
            if (0 == chipStr[n]) {
              if (BCMRET_SUCCESS==devCtl_boardIoctl(BOARD_IOCTL_GET_CHIP_ID, 0, NULL, 0, 0, (void *)&chipId)) {
                n += snprintf(chipStr + n, sizeof(chipStr) - n, "%X", chipId);
                if (BCMRET_SUCCESS == devCtl_boardIoctl(BOARD_IOCTL_GET_CHIP_REV, 0, NULL, 0, 0, (void *)&chipId))
                  snprintf(chipStr + n, sizeof(chipStr) - n, "%X", chipId);
              }
              else
                strncpy(chipStr, "unknown", sizeof(chipStr));
			}
        }
		break;
	case IDENT_DFIDX_board:
        {
            static char boardId[64]={0};
            cobj->board.valid = true;
            cobj->board.data = boardId;
            pmeta_parent->dfstate[fieldIdx] = true;
            if ( (boardId[0]==0) && (BCMRET_SUCCESS!=devCtl_boardIoctl(BOARD_IOCTL_GET_ID, 0, boardId, sizeof(boardId), 0, NULL)) ) {
                boardId[0] = 0; // just in case
                cobj->board.data = "unknown";
            }
        }
		break;
	case IDENT_DFIDX_serialNumber:
		{
		static char serNumStr[kAdslPhysSerialNumLen+1];
		cobj->serialNumber = GetInventoryObject(0, ADSL_OEM_EOC_SERIAL_NUMBER, serNumStr, kAdslPhysSerialNumLen, "");
		serNumStr[kAdslPhysSerialNumLen] = 0;
		pmeta_parent->dfstate[fieldIdx] = true;
		}
		break;
	}
	
	return 0;
}

/**
   This function always sets:
   - firstLine
   - numberOfLines
   - numberOfBondingGroups
 */
static
void datafill_identification_default(datafill_meta_t* pmeta_parent)
{
    unsigned int fieldIdx;
    identification_t *cobj = (identification_t*) (pmeta_parent->cobj);

    {
        fieldIdx = IDENT_DFIDX_firstLine;
        cobj->firstLine = 0;
		pmeta_parent->dfstate[fieldIdx] = true;
    }
    
    {
        fieldIdx = IDENT_DFIDX_numberOfLines;
        #if defined(SUPPORT_DSL_BONDING)
		cobj->numberOfLines = 2;
#else
		cobj->numberOfLines = 1;
#endif
		pmeta_parent->dfstate[fieldIdx] = true;
    }

    /**
       Another special case:
       only need this for queries which request "bondingGroups"
       so doing some hack-y check here
     */
    {
        bool isFilterPass = false;
        fieldIdx = IDENT_DFIDX_numberOfBondingGroups;
        BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
        // checking if filter is for "identification" type of query 
        isFilterPass = DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, true);
        BPTruncate(pmeta_parent->pcommon->uri, pmeta_parent->uri_length);// restore uri
        // checking of filter is for "bondingGroup"
        isFilterPass = isFilterPass || DFMCheckFilter(pmeta_parent, top_jnames[TOPMETA_DFIDX_bondingGroup], false);
        if (isFilterPass)
        {
            long len = sizeof(adslMibInfo);
            adslMibInfo* pAdslMib = DFMGetAdslMib(pmeta_parent);
            if (pAdslMib && (BCMRET_SUCCESS != xdslCtl_GetObjectValue(0, NULL, 0, (char *)pAdslMib, &len))) {
                fprintf( stderr, "%s: devCtl_adslGetObjectValue error (pAdslMib=%p)\n", __FUNCTION__ , pAdslMib);
                cobj->numberOfBondingGroups = 0;
            }
            else {
                cobj->numberOfBondingGroups = (pAdslMib->xdslStat[0].bondingStat.status!=0)? 1 : 0; 
            }
            pmeta_parent->dfstate[fieldIdx] = true;
        }
    }
}

int datafill_identification(identification_t* cobj
                            ,datafill_meta_t* pmeta_parent
							,unsigned int metaFieldIdx)
{
	datafill_meta_t *pmeta = NULL;

	if(NULL==(pmeta = DFMCreate( IDENT_DFIDX_MAX )))
		return 1;
	if(!DFMInitChild(pmeta, cobj, identification_dfnames, pmeta_parent, metaFieldIdx, true)) {
		DFMFreeChild(pmeta);
		return 1;
	}

	/**
		IMPORTANT: filter check works differently in BAS2
		so, the "indentification" object requires special handling
		reason being these fields are used for other queries:
		-  firstLine
		-  numberOfLines
		-  numberOfBondingGroups
		, so datafill_identification_default is executed unconditionally
	*/
	datafill_identification_default(pmeta);
	// because of datafill_identification_default, xdsl/identification C structure always gets updated
	pmeta_parent->dfstate[metaFieldIdx] = true;
	
	if ( DFMCheckFilter(pmeta, pmeta->pcommon->uri->path, false) ) {
		unsigned int curFieldIdx;
		for (curFieldIdx=0;curFieldIdx<pmeta->field_count;curFieldIdx++) {
			if (pmeta->dfstate[curFieldIdx]!=true) {
				switch(curFieldIdx) {
				case IDENT_DFIDX_fwInfo:
					datafill_identification_fwInfo(pmeta, curFieldIdx);
					break;
				default:
					datafill_identification_others(pmeta, curFieldIdx);
				}
			}
			BPTruncate(pmeta->pcommon->uri, pmeta->uri_length);
		}
    }

	DFMFreeChild(pmeta);

	return 0;
}
