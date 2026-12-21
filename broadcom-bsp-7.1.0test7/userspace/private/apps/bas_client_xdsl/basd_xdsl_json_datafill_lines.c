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

#include "xdsldrv.h"
#undef bool // bcm header files have "bool" defined which conflicts with stdbool.h

#include "bas_defines.h"
#include "bas_json.h"
#include "basd_xdsl_json_datafill_lines.h"
#include "xdsl_misc.h"

#include <assert.h>



extern double xdsl_get_lpselt_event_ts(int lineId);

typedef struct {
	unsigned short len;

	unsigned char  impairmentFlag;
	unsigned char  openShort;
	unsigned char  shuntFault;
	unsigned char  TCLdB;
	unsigned short distanceFeet;
	unsigned short reserved;
	unsigned short reserved1;
} lpSeltRes_t;

/**
 * As a reference, used GetModulationStr2 function from adslctl.c
 */
static
int xdsldrv_GetAnnexTypeIdxForDatamodel(int annexType)
{
	int retval = 0 ;
	switch(annexType) {
	case kAdslTypeAnnexA:retval=1;break;
	case kAdslTypeAnnexB:retval=2;break;
	case kAdslTypeAnnexC:retval=3;break;
	case kAdslTypeAnnexL:retval=4;break; // returnig index for AnnexL1 for the time being
	}
	return retval;
}

static
int xdsldrv_GetAnnexForDatamodel(int lineId, adslMibInfo* pAdslMib) {
	int retval = 0;

	int modType = pAdslMib->adslConnection.modType;
	int xdslType = pAdslMib->xdslInfo.xdslMode;

#if defined(CONFIG_VDSL_SUPPORTED)
	if ( modType == kVdslModVdsl2 )
		return xdsldrv_GetAnnexTypeIdxForDatamodel(xdslType >> kXdslModeAnnexShift);
#endif

	if (xdslType & kAdsl2ModeAnnexMask)
		retval = 6; // return index for AnnexM
	else
		retval = xdsldrv_GetAnnexTypeIdxForDatamodel(xdslType >> kXdslModeAnnexShift);

	return retval;
}

static
int datafill_lineState_leaves(datafill_meta_t* pmeta_parent, int fieldIdx)
{
	lines_t *plines = (lines_t*)(pmeta_parent->parent->cobj);
	lineState_t* cobj = &plines->lineState.data;

	adslMibInfo *pAdslMib = DFMGetAdslMib(pmeta_parent);

	// No particular need to create meta object for this
	// just need to check whether filter/acl would allow access to this field
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, true))
		return 1; // reminder: uri in the parent will be restored by the parent itself

	{
		/*
		  States mapping
		  kAdslTrainingIdle               0        1
		  kAdslTrainingG994               1        2
		  kAdslTrainingG992Started        2        3
		  kAdslTrainingG992ChanAnalysis   3        3
		  kAdslTrainingG992Exchange       4        3
		  kAdslTrainingConnected          5        4
		  kAdslTrainingG993Started        6        3
		  kAdslTrainingG993ChanAnalysis   7        3
		  kAdslTrainingG993Exchange       8        3
		 */
		static const int statesToSchemaMap[9] = {0, 2, 3, 3, 3, 4, 3, 3, 3};
		cobj->state = pAdslMib->adslTrainingState;
		if ( (0 < pAdslMib->adslTrainingState) && (pAdslMib->adslTrainingState < 9) )
			cobj->state = statesToSchemaMap[pAdslMib->adslTrainingState];
		pmeta_parent->dfstate[LINESTATE_DFIDX_state] = true;
	}

	cobj->uptimeInSec =pAdslMib->adslPerfData.perfTotal.adslAS;
	pmeta_parent->dfstate[LINESTATE_DFIDX_uptimeInSec] = true;

	cobj->operationMode = pAdslMib->adslConnection.modType;
	pmeta_parent->dfstate[LINESTATE_DFIDX_operationMode] = true;

	cobj->profile = pAdslMib->vdslInfo[0].vdsl2Profile;
	pmeta_parent->dfstate[LINESTATE_DFIDX_profile] = true;

	cobj->annex.valid = true;
	cobj->annex.data = xdsldrv_GetAnnexForDatamodel(plines->number.data, pAdslMib);
	pmeta_parent->dfstate[LINESTATE_DFIDX_annex] = true;
	
	cobj->linkPowerState = pAdslMib->xdslInfo.pwrState;
	pmeta_parent->dfstate[LINESTATE_DFIDX_linkPowerState] = true;

	cobj->actVectorMode = GetActiveVectoringState(plines->number.data, pAdslMib->adslConnection.modType);
	pmeta_parent->dfstate[LINESTATE_DFIDX_actVectorMode] = true;

	cobj->tpsTcEncapsulation = GetConnectionTypeStr(pAdslMib->xdslInfo.dirInfo[1].lpInfo[0].tmType[0]);
	pmeta_parent->dfstate[LINESTATE_DFIDX_tpsTcEncapsulation] = true;
	
	return 0;
}

static
void calcLoadedToneCount(adslMibInfo *pAdslMib, int* usds) {
    // using a shortcut to calc loadedToneCount by summing up Medley band plan ranges

    int n, nMax, usStartIdx, tmp;
    VdslToneGroup * pToneGroups;
    
    // US0 could be dropped, so need to check if reported num of bands changed
    if ( pAdslMib->usNegBandPlan.noOfToneGroups < pAdslMib->usNegBandPlanDiscovery.noOfToneGroups )
        usStartIdx = 1;
    else
        usStartIdx = 0;

    nMax = (pAdslMib->usNegBandPlan.noOfToneGroups<(MAX_NUM_BANDS-usStartIdx))
			?pAdslMib->usNegBandPlan.noOfToneGroups
			:(MAX_NUM_BANDS-usStartIdx);

    pToneGroups = &pAdslMib->usNegBandPlan.toneGroups[0];
    for (n=0, tmp=0; n<nMax; n++)
        tmp += 1+ pToneGroups[n].endTone - pToneGroups[n].startTone;

    usds[US_DIRECTION] = tmp;

    nMax = (pAdslMib->dsNegBandPlan.noOfToneGroups<MAX_NUM_BANDS)
			? pAdslMib->dsNegBandPlan.noOfToneGroups: MAX_NUM_BANDS;

    pToneGroups = &pAdslMib->dsNegBandPlan.toneGroups[0];
    for (n=0, tmp=0; n<nMax; n++)
        tmp += 1+ pToneGroups[n].endTone - pToneGroups[n].startTone;

    usds[DS_DIRECTION] = tmp;
}

static
int datafill_lineState_direction(datafill_meta_t* pmeta_parent, int fieldIdx)
{
	lines_t *plines = (lines_t*)(pmeta_parent->parent->cobj);
	direction_t* cobj = &plines->lineState.data.direction.data;

	adslMibInfo *pAdslMib = DFMGetAdslMib(pmeta_parent);

    int loadedToneCount[2];

#if 1
	 // just a check for debugging, can be commented out/removed once tried during runtime
	assert( pmeta_parent->cobj == &plines->lineState.data );
#endif
	
	// not going to drill down to leaves, but checking if direction info might be requested
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, false))
		return 1; // reminder: uri in the parent will be restored by the parent itself

    calcLoadedToneCount(pAdslMib, loadedToneCount);

	cobj->us.ndr = pAdslMib->xdslInfo.dirInfo[US_DIRECTION].lpInfo[0].dataRate;
	cobj->us.rtxMode.data = pAdslMib->xdslStat[0].ginpStat.status & (kGinpUsEnabled | kFireUsEnabled);
	cobj->us.rtxMode.valid = cobj->us.rtxMode.data != 0;
	cobj->us.snrm = (double) pAdslMib->xdslAtucPhys.adslCurrSnrMgn * 0.1;// /10;
	cobj->us.snrmRocRmc = (double) pAdslMib->xdslAtucPhys.snrmRoc * 0.1; // /10;
	cobj->us.kl0 = pAdslMib->xdslAtucPhys.kl0PerBand[0];
	cobj->us.attndr.valid = true;
	cobj->us.attndr.data = pAdslMib->xdslAtucPhys.adslCurrAttainableRate * 0.001;// /1000;
	cobj->us.txPower = (double)pAdslMib->xdslPhys.adslCurrOutputPwr * 0.1;// /10;
    cobj->us.loadedToneCount = loadedToneCount[US_DIRECTION];
	
	cobj->ds.ndr = pAdslMib->xdslInfo.dirInfo[DS_DIRECTION].lpInfo[0].dataRate;
	cobj->ds.rtxMode.data = pAdslMib->xdslStat[0].ginpStat.status & (kGinpDsEnabled | kFireDsEnabled);
    cobj->ds.rtxMode.valid = cobj->ds.rtxMode.data != 0;
	cobj->ds.snrm = (double) pAdslMib->xdslPhys.adslCurrSnrMgn * 0.1;// /10;
	cobj->ds.snrmRocRmc = (double) pAdslMib->xdslPhys.snrmRoc *0.1;// /10;
	cobj->ds.kl0 = pAdslMib->xdslPhys.UPBOkle;
	cobj->ds.attndr.valid = true;
	cobj->ds.attndr.data = pAdslMib->xdslPhys.adslCurrAttainableRate * 0.001;// /1000;
	cobj->ds.txPower = (double)pAdslMib->xdslAtucPhys.adslCurrOutputPwr * 0.1;// /10;
    cobj->ds.loadedToneCount = loadedToneCount[DS_DIRECTION];

	plines->lineState.data.direction.valid = true;
	
	pmeta_parent->dfstate[LINESTATE_DFIDX_direction] = true;
	return 0;
}

static
int datafill_lineState(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	bool isRequested = false;
	datafill_meta_t *pmeta = NULL;
	lines_t *plines = (lines_t*)(pmeta_parent->cobj);
	lineState_t *cobj = &plines->lineState.data;
	bool updated = false;
	
	if(NULL==(pmeta = DFMCreate( LINESTATE_DFIDX_MAX ) ) )
		return 1;
	if(!DFMInitChild(pmeta, cobj, lineState_dfnames, pmeta_parent, fieldIdx, true)) {
		DFMFreeChild(pmeta);
		return 1;
	}

    // lineState field is marked OPTIONAL
	// we only want to do datafill if it was specifically requested
	isRequested
		// so either we specifically set it to be available
		= plines->lineState.valid
		// or it is in the uri
		|| ( strstr(pmeta->pcommon->filter, pmeta->pcommon->uri->path)==pmeta->pcommon->filter);
	
	if ( isRequested
         && DFMCheckFilter(pmeta, pmeta->pcommon->uri->path, false) ) {
		unsigned int curFieldIdx;
		for (curFieldIdx=0;curFieldIdx<pmeta->field_count;curFieldIdx++) {
			if (pmeta->dfstate[curFieldIdx]!=true) {
				switch(curFieldIdx) {
				case LINESTATE_DFIDX_state:
				case LINESTATE_DFIDX_uptimeInSec:
				case LINESTATE_DFIDX_operationMode:
				case LINESTATE_DFIDX_profile:
				case LINESTATE_DFIDX_annex:
				case LINESTATE_DFIDX_linkPowerState:
				case LINESTATE_DFIDX_actVectorMode:
				case LINESTATE_DFIDX_tpsTcEncapsulation:
					if (!datafill_lineState_leaves(pmeta, curFieldIdx))
						updated = true; // we found at least one field was filled
					break;
				case LINESTATE_DFIDX_direction:
					if (!datafill_lineState_direction(pmeta, curFieldIdx))
						updated = true; // we found at least one field was filled
					break;
				default:;
				}
			}
			BPTruncate(pmeta->pcommon->uri, pmeta->uri_length);
		}

		plines->lineState.valid // making sure this field is enabled for JSON processing when we "detect" access based on "filter/acl"
			= pmeta_parent->dfstate[fieldIdx]
			= updated;
	}

	DFMFreeChild(pmeta);
	
	return !updated;
}

static
int datafill_framing(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	bool isRequested = false;
	lines_t *plines = (lines_t*)(pmeta_parent->cobj);
	framing_t *cobj = &plines->framing.data;
	bool updated = false;

	adslMibInfo *pAdslMib = DFMGetAdslMib(pmeta_parent);
	
	// No particular need to create meta object for this
	// just need to check whether filter/acl would allow access to this field
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, false))
		return 1; // reminder: uri in the parent will be restored by the parent itself
	
	// framing field is marked OPTIONAL
	// we only want to do datafill if it was specifically requested
	isRequested
		// so either we specifically set it to be available
		= plines->framing.valid
		// or it is in the uri 
		|| ( strstr(pmeta_parent->pcommon->filter, pmeta_parent->pcommon->uri->path)==pmeta_parent->pcommon->filter);

#if !defined(MAX_LP_NUM) || (MAX_LP_NUM<1) || (MAX_LP_NUM>2)
	#error "Unsupported MAX_LP_NUM"
	//quickfix #undef MAX_LP_NUM
	//quickfix #define MAX_LP_NUM 1
#endif
	
	if (isRequested) {
		int bearerIdx;
		int i;
		xdslFramingInfo *pFramingInfo[]
			= {
			&pAdslMib->xdslInfo.dirInfo[US_DIRECTION].lpInfo[0]
			, &pAdslMib->xdslInfo.dirInfo[DS_DIRECTION].lpInfo[0]
#if (MAX_LP_NUM==2)
			, &pAdslMib->xdslInfo.dirInfo[US_DIRECTION].lpInfo[1]
			, &pAdslMib->xdslInfo.dirInfo[DS_DIRECTION].lpInfo[1]
#endif
		};
		
		bearerFramingParameters_t *pParams[]
			= {
			&cobj->us.data
			, &cobj->ds.data
#if (MAX_LP_NUM==2)
			, &cobj->us.roc.data
			, &cobj->ds.roc.data
#endif
		};
				
		cobj->us.trellis = (pAdslMib->adslConnection.trellisCoding2 & kAdsl2TrellisTxEnabled)?true:false;
		cobj->ds.trellis = (pAdslMib->adslConnection.trellisCoding2 & kAdsl2TrellisTxEnabled)?true:false;

		for (bearerIdx = 0; bearerIdx<MAX_LP_NUM; bearerIdx++) {
			if ( bearerIdx ) {
				if (IsGfastConnection(pAdslMib->adslConnection.modType)
					|| !(pAdslMib->lp2Active || pAdslMib->lp2TxActive) )
					continue;
				// marking the corresponding datamodel fields to be available
				cobj->us.roc.valid = cobj->ds.roc.valid = true;
			}
				 
			for (i =0 ;i < 2; i++) {
				xdslFramingInfo *fi = pFramingInfo[(bearerIdx<<1)+i];
				bearerFramingParameters_t *p = pParams[(bearerIdx<<1)+i];
				
				p->rfec = fi->R;
				p->nfec = fi->N;
				p->mds.valid = IsGfastConnection(pAdslMib->adslConnection.modType);
				p->mds.data = fi->M;
				p->l = fi->L;
				p->d = fi->D;
				
				if (IsGfastConnection(pAdslMib->adslConnection.modType)) {
					
					p->q.valid = true;
					p->q.data = fi->Q;
					
					p->lrmc.valid = true;
					p->lrmc.data = fi->Lrmc;
					p->ldoi.valid = true;
					p->ldoi.data = fi->Ldoi;
					p->rrmc.valid = true;
					p->rrmc.data = fi->Rrmc;
					p->drmc.valid = true;
					p->drmc.data = fi->Drmc;			
					p->mf.valid = true;
					p->mf.data = fi->Mf;
					p->mndsnoi.valid = true;
					p->mndsnoi.data = fi->MNDSNOI;
					p->ackWindowShift.valid = true;
					p->ackWindowShift.data = fi->ackWindowShift;
#if defined(SUPPORT_DSL_GFAST)
					p->etru.valid = true;
					p->etru.data = fi->etru;
					p->etrMinEoc.valid = true;
					p->etrMinEoc.data = fi->ETRminEoc;
					p->ldr.valid = true;
					p->ldr.data = fi->Ldr;
#endif
				}
				else {
					p->msgc.valid = true;
					p->msgc.data = fi->U*fi->G-6;
					if (((int32_t) p->msgc.data) < 0)
						p->msgc.data = 0;
					
					p->b.valid = true;
					p->b.data = fi->B[0];
					p->t.valid = true;
					p->t.data = fi->T;
					p->s.valid = true;
					p->s.data = (fi->S.denom) ? (float)fi->S.num/(float)fi->S.denom : 0;
					
					if (kVdslModVdsl2 == pAdslMib->adslConnection.modType) {
						p->i.valid = true;
						p->i.data = fi->I;
					}
					
					if (pAdslMib->xdslStat[0].ginpStat.status & (kGinpDsEnabled | kGinpUsEnabled)) {
						p->q.valid = true;
						p->q.data = fi->Q;
						p->v.valid = true;
						p->v.data = fi->V;
						p->rxQueue.valid = true;
						p->rxQueue.data = fi->rxQueue;
						p->txQueue.valid = true;
						p->txQueue.data = fi->txQueue;
					}
				}
				
				p->tpsTestMode.valid = true;
				p->tpsTestMode.data = (fi->tpsTcOptions)?true:false;
				p->draTestMode.valid = true; // TODO: need to figure out how to fill this field
				p->draTestMode.data = (0)?true:false;
				
				p->delay = fi->delay;
				p->inpShine = (fi->INP >> 1); // /2
				p->inpRein = (fi->INPrein >> 1);// /2
				p->inpReport.valid = false; // TODO: need to figure out how to fill this field
				p->inpReport.data = 0;
			} // end of for (i =0 ;i < 2; i++) {
		} // for (bearerIdx = 0; bearerIdx<MAX_LP_NUM; bearerIdx++) {
		
		plines->framing.valid = true; // just in case if this flag was not set and we access this field by explicit uri
		pmeta_parent->dfstate[fieldIdx] = true;
		updated = true;
	}

	return !updated;
}

static
int datafill_inventory(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	bool isRequested = false;
	lines_t *plines = (lines_t*)(pmeta_parent->cobj);
	inventory_t *cobj = &plines->inventory.data;
	bool updated = false;

	// No particular need to create meta object for this
	// just need to check whether filter/acl would allow access to this field
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, false))
		return 1; // reminder: uri in the parent will be restored by the parent itself
	
	// inventory field is marked OPTIONAL
	// we only want to do datafill if it was specifically requested
	isRequested
		// so either we specifically set it to be available
		= plines->inventory.valid
		// or it is in the uri 
		|| ( strstr(pmeta_parent->pcommon->filter, pmeta_parent->pcommon->uri->path)==pmeta_parent->pcommon->filter);

	if (isRequested) {
		typedef struct {
		  char vendorId[kAdslPhysVendorIdLen + 1];
		  char sysVendorId[kAdslPhysVendorIdLen + 1];
		  char sysVersion[kAdslPhysVersionNumLen + 1];
		  char serNumber[kAdslPhysSerialNumLen + 1];
		} invData;
		static invData ntInv, ltInv;
		adslMibInfo *pAdslMib = DFMGetAdslMib(pmeta_parent);
		
		static adslVersionInfo adslVer;
		if(BCMRET_SUCCESS != xdslCtl_GetVersion(0, &adslVer)) {
			fprintf(stderr, "%s: error - failed to pull adslVersionInfo\n", __FUNCTION__);
			// not really that critical, we only want adslVer.phyVerStr
			// so making it an empty string (adslVer.phyVerStr is a char array)
			adslVer.phyVerStr[0] = 0;
		}
		
		
		cobj->lt.g994VendorId = GetVendorIdStr_(pAdslMib->xdslAtucPhys.adslVendorID, ltInv.vendorId, sizeof(ltInv.vendorId));
		cobj->nt.g994VendorId = GetVendorIdStr_(pAdslMib->adslPhys.adslVendorID, ntInv.vendorId, sizeof(ntInv.vendorId));
		
		cobj->lt.systemVendorId = GetVendorIdStr_(pAdslMib->xdslAtucPhys.adslSysVendorID, ltInv.sysVendorId, sizeof(ltInv.sysVendorId));
		cobj->nt.systemVendorId = GetInventoryObject(plines->number.data, ADSL_OEM_EOC_VENDOR_ID, 
			ntInv.sysVendorId, sizeof(ntInv.sysVendorId), cobj->nt.g994VendorId);
		
		memcpy(ltInv.sysVersion, pAdslMib->adslAtucPhys.adslVersionNumber, kAdslPhysVersionNumLen);
		cobj->lt.versionNumber = ltInv.sysVersion;
		cobj->nt.versionNumber = GetInventoryObject(plines->number.data, ADSL_OEM_EOC_VERSION, 
			ntInv.sysVersion, sizeof(ntInv.sysVersion), adslVer.phyVerStr);
			
		memcpy(ltInv.serNumber, pAdslMib->adslAtucPhys.adslSerialNumber, kAdslPhysSerialNumLen);
		cobj->lt.serialNumber = ltInv.serNumber;
		cobj->nt.serialNumber = GetInventoryObject(plines->number.data, ADSL_OEM_EOC_SERIAL_NUMBER, 
			ntInv.serNumber, sizeof(ntInv.serNumber), "");
			
		cobj->lt.selfTestResult.valid = false;
		
		cobj->nt.selfTestResult.valid = false;
				
		plines->inventory.valid = true; // just in case if this flag was not set and we access this field by explicit uri
		pmeta_parent->dfstate[fieldIdx] = true;
		updated = true;
	}

	return !updated;
}

static
int datafill_lineCounters(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	bool isRequested = false;
	lines_t *plines = (lines_t*)(pmeta_parent->cobj);
	lineCounters_t *cobj = &plines->lineCounters.data;
	bool updated = false;

	// No particular need to create meta object for this
	// just need to check whether filter/acl would allow access to this field
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, false))
		return 1; // reminder: uri in the parent will be restored by the parent itself
	
	// lineCounters field is marked OPTIONAL
	// we only want to do datafill if it was specifically requested
	isRequested
		// so either we specifically set it to be available
		= plines->lineCounters.valid
		// or it is in the uri 
		|| ( strstr(pmeta_parent->pcommon->filter, pmeta_parent->pcommon->uri->path)==pmeta_parent->pcommon->filter);

	if (isRequested) {
		frameCounter_t *frm;

		adslMibInfo *pAdslMib = DFMGetAdslMib(pmeta_parent);
		
		// US
		cobj->us.frame.valid = true;
		cobj->us.olr.valid = true;
		
		frm = &cobj->us.frame.data;
		frm->ohf.valid = true;
		frm->ohf.data = pAdslMib->xdslStat[0].xmtStat.cntSF;
		frm->ohfErr = pAdslMib->xdslStat[0].xmtStat.cntSFErr;
		frm->rsCW.valid = true;
		frm->rsCW.data = pAdslMib->xdslStat[0].xmtStat.cntRS;
		frm->rsCorr.valid = true;
		frm->rsCorr.data = pAdslMib->xdslStat[0].xmtStat.cntRSCor;
		frm->rsUnCorr.valid = true;
		frm->rsUnCorr.data = pAdslMib->xdslStat[0].xmtStat.cntRSUncor;
		frm->rtxTx.valid = true;
		frm->rtxTx.data = pAdslMib->adslStat.ginpStat.cntUS.rtx_tx;
		frm->rtxC.valid = true;
		frm->rtxC.data = pAdslMib->adslStat.ginpStat.cntUS.rtx_c;
		frm->rtxUC.valid = true;
		frm->rtxUC.data = pAdslMib->adslStat.ginpStat.cntUS.rtx_uc;
#if defined(SUPPORT_DSL_GFAST) || defined(CONFIG_BCM_DSL_GFAST) || defined(WINNT) || defined(LINUX_DRIVER)
		frm->eocBytes.valid = true;
		frm->eocBytes.data = pAdslMib->adslStat.eocStat.bytesSent;
		frm->eocPackets.valid = true;
		frm->eocPackets.data = pAdslMib->adslStat.eocStat.packetsSent;
#endif
		frm->minEftr.valid = true;
		frm->minEftr.data = pAdslMib->adslStat.ginpStat.cntUS.minEFTR;
		frm->errFreeBits.valid = true;
		frm->errFreeBits.data = pAdslMib->adslStat.ginpStat.cntUS.errFreeBits;
			
		{
			olrCounter_t *olr = &cobj->us.olr.data;

			if (IsGfastConnection(pAdslMib->adslConnection.modType)) {
#if defined(SUPPORT_DSL_GFAST) // need this redundant check because the used mib datastructers might be missing if not gfast board
				gfastOlrCounters *pUsCnt = &pAdslMib->gfastOlrXoiCounterData[0].cntUS.perfSinceShowTime;
				gfastOlrCounters *pDoiUsCnt = &pAdslMib->gfastOlrXoiCounterData[1].cntUS.perfSinceShowTime;
				
				olr->total.bs = pUsCnt->bswCompleted + pDoiUsCnt->bswCompleted;
				olr->total.sra.valid = true;
				olr->total.sra.data = pUsCnt->sraCompleted + pDoiUsCnt->sraCompleted;
				olr->total.fra.valid = true;
				olr->total.fra.data = pUsCnt->fraCompleted + pDoiUsCnt->fraCompleted;
				olr->total.rpa.valid = true;
				olr->total.rpa.data = pUsCnt->rpaCompleted + pDoiUsCnt->rpaCompleted;
				olr->total.tiga.valid = true;
				olr->total.tiga.data = pUsCnt->tigaCompleted + pDoiUsCnt->tigaCompleted;
				
				olr->doi.valid = true;
				olr->doi.data.bs = pDoiUsCnt->bswCompleted;
				olr->doi.data.sra.valid = true;
				olr->doi.data.sra.data = pDoiUsCnt->sraCompleted;
				olr->doi.data.fra.valid = true;
				olr->doi.data.fra.data = pDoiUsCnt->fraCompleted;
				olr->doi.data.rpa.valid = true;
				olr->doi.data.rpa.data = pDoiUsCnt->rpaCompleted;
				olr->doi.data.tiga.valid = true;
				olr->doi.data.tiga.data = pDoiUsCnt->tigaCompleted;
#endif
			}
			else {
				gfastOlrCounters *pUsCnt = &pAdslMib->gfastOlrCounterData.cntUS.perfSinceShowTime;
				olr->total.bs = pUsCnt->bswCompleted;
				olr->total.sra.valid = true;
				olr->total.sra.data = pUsCnt->sraCompleted;
				olr->total.sos.valid = true;
				olr->total.sos.data = pUsCnt->fraCompleted;
			}
		}

		// DS
		cobj->ds.frame.valid = true;
		cobj->ds.olr.valid = true;
		
		frm = &cobj->ds.frame.data;
		frm->ohf.valid = true;
		frm->ohf.data = pAdslMib->xdslStat[0].rcvStat.cntSF;
		frm->ohfErr = pAdslMib->xdslStat[0].rcvStat.cntSFErr;
		frm->rsCW.valid = true;
		frm->rsCW.data = pAdslMib->xdslStat[0].rcvStat.cntRS;
		frm->rsCorr.valid = true;
		frm->rsCorr.data = pAdslMib->xdslStat[0].rcvStat.cntRSCor;
		frm->rsUnCorr.valid = true;
		frm->rsUnCorr.data = pAdslMib->xdslStat[0].rcvStat.cntRSUncor;
		frm->rtxTx.valid = true;
		frm->rtxTx.data = pAdslMib->adslStat.ginpStat.cntDS.rtx_tx;
		frm->rtxC.valid = true;
		frm->rtxC.data = pAdslMib->adslStat.ginpStat.cntDS.rtx_c;
		frm->rtxUC.valid = true;
		frm->rtxUC.data = pAdslMib->adslStat.ginpStat.cntDS.rtx_uc;
#if defined(SUPPORT_DSL_GFAST) || defined(CONFIG_BCM_DSL_GFAST) || defined(WINNT) || defined(LINUX_DRIVER)
		frm->eocBytes.valid = true;
		frm->eocBytes.data = pAdslMib->adslStat.eocStat.bytesReceived;
		frm->eocPackets.valid = true;
		frm->eocPackets.data = pAdslMib->adslStat.eocStat.packetsReceived;
#endif
		frm->minEftr.valid = true;
		frm->minEftr.data = pAdslMib->adslStat.ginpStat.cntDS.minEFTR;
		frm->errFreeBits.valid = true;
		frm->errFreeBits.data = pAdslMib->adslStat.ginpStat.cntDS.errFreeBits;
			
		{
			olrCounter_t *olr = &cobj->ds.olr.data;

			if (IsGfastConnection(pAdslMib->adslConnection.modType)) {
#if defined(SUPPORT_DSL_GFAST) // need this redundant check because the used mib datastructers might be missing if not gfast board
				gfastOlrCounters *pDsCnt = &pAdslMib->gfastOlrXoiCounterData[0].cntDS.perfSinceShowTime;
				gfastOlrCounters *pDoiDsCnt = &pAdslMib->gfastOlrXoiCounterData[1].cntDS.perfSinceShowTime;
				olr->total.bs = pDsCnt->bswCompleted + pDoiDsCnt->bswCompleted;
				olr->total.sra.valid = true;
				olr->total.sra.data = pDsCnt->sraCompleted + pDoiDsCnt->sraCompleted;
				olr->total.fra.valid = true;
				olr->total.fra.data = pDsCnt->fraCompleted + pDoiDsCnt->fraCompleted;
				olr->total.rpa.valid = true;
				olr->total.rpa.data = pDsCnt->rpaCompleted + pDoiDsCnt->rpaCompleted;
				olr->total.tiga.valid = true;
				olr->total.tiga.data = pDsCnt->tigaCompleted + pDoiDsCnt->tigaCompleted;
				
				olr->doi.valid = true;
				olr->doi.data.bs = pDoiDsCnt->bswCompleted;
				olr->doi.data.sra.valid = true;
				olr->doi.data.sra.data = pDoiDsCnt->sraCompleted;
				olr->doi.data.fra.valid = true;
				olr->doi.data.fra.data = pDoiDsCnt->fraCompleted;
				olr->doi.data.rpa.valid = true;
				olr->doi.data.rpa.data = pDoiDsCnt->rpaCompleted;
				olr->doi.data.tiga.valid = true;
				olr->doi.data.tiga.data = pDoiDsCnt->tigaCompleted;
#endif
			}
			else {
				gfastOlrCounters *pDsCnt = &pAdslMib->gfastOlrCounterData.cntDS.perfSinceShowTime;
				olr->total.bs = pDsCnt->bswCompleted;
				olr->total.sra.valid = true;
				olr->total.sra.data = pDsCnt->sraCompleted;
				olr->total.sos.valid = true;
				olr->total.sos.data = pDsCnt->fraCompleted;
			}
		}
		
		plines->lineCounters.valid = true; // just in case if this flag was not set and we access this field by explicit uri
		pmeta_parent->dfstate[fieldIdx] = true;
		updated = true;
	}

	return !updated;
}

static
int datafill_atmIndicators(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	bool isRequested = false;
	lines_t *plines = (lines_t*)(pmeta_parent->cobj);
	atmIndicators_t *cobj = &plines->atmIndicators.data;
	bool updated = false;

	// No particular need to create meta object for this
	// just need to check whether filter/acl would allow access to this field
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, false))
		return 1; // reminder: uri in the parent will be restored by the parent itself
	
	// atmIndicators field is marked OPTIONAL
	// we only want to do datafill if it was specifically requested
	isRequested
		// so either we specifically set it to be available
		= plines->atmIndicators.valid
		// or it is in the uri 
		|| ( strstr(pmeta_parent->pcommon->filter, pmeta_parent->pcommon->uri->path)==pmeta_parent->pcommon->filter);

	if (isRequested) {

		adslMibInfo *pAdslMib = DFMGetAdslMib(pmeta_parent);
		
		cobj->us.lcd = (pAdslMib->atmStat2lp[0].xmtStat.cntLCD)?true:false;
		cobj->us.ncd = (pAdslMib->atmStat2lp[0].xmtStat.cntOCD)?true:false;
		cobj->us.hec.valid = true;
		cobj->us.hec.data = pAdslMib->atmStat2lp[0].xmtStat.cntHEC;

		cobj->ds.lcd = (pAdslMib->atmStat2lp[0].rcvStat.cntLCD)?true:false;
		cobj->ds.lcd = (pAdslMib->atmStat2lp[0].rcvStat.cntOCD)?true:false;
		cobj->ds.hec.valid = true;
		cobj->ds.hec.data = pAdslMib->atmStat2lp[0].rcvStat.cntHEC;

		
		
		plines->atmIndicators.valid = true; // just in case if this flag was not set and we access this field by explicit uri
		pmeta_parent->dfstate[fieldIdx] = true;
		updated = true;
	}

	return !updated;
}

static
int datafill_atmCounters(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	bool isRequested = false;
	lines_t *plines = (lines_t*)(pmeta_parent->cobj);
	atmCounters_t *cobj = &plines->atmCounters.data;
	bool updated = false;

	// No particular need to create meta object for this
	// just need to check whether filter/acl would allow access to this field
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, false))
		return 1; // reminder: uri in the parent will be restored by the parent itself
	
	// atmCounters field is marked OPTIONAL
	// we only want to do datafill if it was specifically requested
	isRequested
		// so either we specifically set it to be available
		= plines->atmCounters.valid
		// or it is in the uri 
		|| ( strstr(pmeta_parent->pcommon->filter, pmeta_parent->pcommon->uri->path)==pmeta_parent->pcommon->filter);

	if (isRequested) {

		adslMibInfo *pAdslMib = DFMGetAdslMib(pmeta_parent);
		
		cobj->us.hec = pAdslMib->atmStat2lp[0].xmtStat.cntHEC;
		cobj->us.cellTotal = pAdslMib->atmStat2lp[0].xmtStat.cntCellTotal;
		cobj->us.cellData = pAdslMib->atmStat2lp[0].xmtStat.cntCellData;
		cobj->us.cellDrop.valid = true;
		cobj->us.cellDrop.data = pAdslMib->atmStat2lp[0].xmtStat.cntCellDrop;

		cobj->ds.hec = pAdslMib->atmStat2lp[0].rcvStat.cntHEC;
		cobj->ds.cellTotal = pAdslMib->atmStat2lp[0].rcvStat.cntCellTotal;
		cobj->ds.cellData = pAdslMib->atmStat2lp[0].rcvStat.cntCellData;
		cobj->ds.cellDrop.valid = true;
		cobj->ds.cellDrop.data = pAdslMib->atmStat2lp[0].rcvStat.cntCellDrop;
		
		plines->atmCounters.valid = true; // just in case if this flag was not set and we access this field by explicit uri
		pmeta_parent->dfstate[fieldIdx] = true;
		updated = true;
	}

	return !updated;
}

static
int datafill_failIndicators(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	bool isRequested = false;
	lines_t *plines = (lines_t*)(pmeta_parent->cobj);
	failIndicators_t *cobj = &plines->failIndicators.data;
	bool updated = false;

	// No particular need to create meta object for this
	// just need to check whether filter/acl would allow access to this field
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, false))
		return 1; // reminder: uri in the parent will be restored by the parent itself
	
	// atmIndicators field is marked OPTIONAL
	// we only want to do datafill if it was specifically requested
	isRequested
		// so either we specifically set it to be available
		= plines->failIndicators.valid
		// or it is in the uri 
		|| ( strstr(pmeta_parent->pcommon->filter, pmeta_parent->pcommon->uri->path)==pmeta_parent->pcommon->filter);

	if (isRequested) {

		adslMibInfo *pAdslMib = DFMGetAdslMib(pmeta_parent);
		
		cobj->us.los = (pAdslMib->adslTxPerfSinceShowTime.adslLoss)?true:false;
		cobj->us.lof = (pAdslMib->adslTxPerfSinceShowTime.adslLofs)?true:false;
		cobj->us.lpr.valid = true;
		cobj->us.lpr.data = (pAdslMib->adslTxPerfSinceShowTime.adslLprs)?true:false;
		cobj->us.lom = (pAdslMib->adslTxPerfSinceShowTime.xdslLoms)?true:false;
		cobj->us.lor.valid = true;
		cobj->us.lor.data = (pAdslMib->adslTxPerfSinceShowTime.xdslLors)?true:false;
		
		cobj->ds.los = (pAdslMib->adslPerfData.perfSinceShowTime.adslLoss)?true:false;
		cobj->ds.lof = (pAdslMib->adslPerfData.perfSinceShowTime.adslLofs)?true:false;
		cobj->ds.lpr.valid = true;
		cobj->ds.lpr.data = (pAdslMib->adslPerfData.perfSinceShowTime.adslLprs)?true:false;
		cobj->ds.lom = (pAdslMib->adslPerfData.perfSinceShowTime.xdslLoms)?true:false;
		cobj->ds.lor.valid = true;
		cobj->ds.lor.data = (pAdslMib->adslPerfData.perfSinceShowTime.xdslLors)?true:false;	
		
		plines->failIndicators.valid = true; // just in case if this flag was not set and we access this field by explicit uri
		pmeta_parent->dfstate[fieldIdx] = true;
		updated = true;
	}

	return !updated;
}

static
int datafill_intervalCounters(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	bool isRequested = false;
	lines_t *plines = (lines_t*)(pmeta_parent->cobj);
	intervalCounters_t *cobj = &plines->intervalCounters.data;
	adslMibInfo *pAdslMib = DFMGetAdslMib(pmeta_parent);
	
	enum { INTERVAL_COUNTERS_MAX =5 };

	adslFailureCounters *pAdslCountersObjs[INTERVAL_COUNTERS_MAX] = {
		&pAdslMib->adslPerfData.failTotal
		,&pAdslMib->adslPerfData.failCur15Min
		,&pAdslMib->adslPerfData.failSinceShowTime
		,&pAdslMib->adslPerfData.failCurDay
		,&pAdslMib->adslPerfData.failPrevDay
	};

	UINT32 timeElapsed[INTERVAL_COUNTERS_MAX] = {
		pAdslMib->adslPerfData.adslSinceDrvStartedTimeElapsed
		,pAdslMib->adslPerfData.adslPerfCurr15MinTimeElapsed
		, ((pAdslMib->adslPerfData.adslPerfValidIntervals > 0) ? 15*60 : 0)
		, pAdslMib->adslPerfData.adslPerfCurr1DayTimeElapsed
		, pAdslMib->adslPerfData.adslAturPerfPrev1DayMoniSecs
	};

	adslPerfCounters* pAdslPerfCountersDS[INTERVAL_COUNTERS_MAX] = {
		&pAdslMib->adslPerfData.perfTotal
		,&pAdslMib->adslPerfData.perfCurr15Min
		,((pAdslMib->adslPerfData.adslPerfValidIntervals > 0) ? &pAdslMib->adslPerfIntervals[0] : &pAdslMib->adslPerfData.perfPrev1Day)
		,&pAdslMib->adslPerfData.perfCurr1Day
		,&pAdslMib->adslPerfData.perfPrev1Day
	};

	adslPerfCounters* pAdslPerfCountersUS[INTERVAL_COUNTERS_MAX] = {
		&pAdslMib->adslTxPerfTotal
		,&pAdslMib->adslTxPerfCur15Min
		,((pAdslMib->adslPerfData.adslPerfValidIntervals > 0) ? &pAdslMib->adslTxPerfLast15Min : &pAdslMib->adslTxPerfLast1Day)
		,&pAdslMib->adslTxPerfCur1Day
		,&pAdslMib->adslTxPerfLast1Day
	};
	
	oamCounters_t *pCounterObjs[INTERVAL_COUNTERS_MAX] = {
		&cobj->total
		,&cobj->cur15min
		,&cobj->prev15min
		,&cobj->cur24h
		,&cobj->prev24h
	};
	
	bool updated = false;

	
	// No particular need to create meta object for this
	// just need to check whether filter/acl would allow access to this field
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, false))
		return 1; // reminder: uri in the parent will be restored by the parent itself
	
	// intervalCounters field is marked OPTIONAL
	// we only want to do datafill if it was specifically requested
	isRequested
		// so either we specifically set it to be available
		= plines->intervalCounters.valid
		// or it is in the uri 
		|| ( strstr(pmeta_parent->pcommon->filter, pmeta_parent->pcommon->uri->path)==pmeta_parent->pcommon->filter);

	if (isRequested) {
		unsigned int i;
			
		for (i=0; i<INTERVAL_COUNTERS_MAX; i++) {
			oamInitCounters_t *pInitCounters = &pCounterObjs[i]->init;
			oamPeriodCounters_t *pPeriodCountersDS = &pCounterObjs[i]->derived.ds;
			oamPeriodCounters_t *pPeriodCountersUS = &pCounterObjs[i]->derived.us;
			
			pInitCounters->time = (int)timeElapsed[i];
			pInitCounters->fullInitCnt = pAdslCountersObjs[i]->adslRetr;
			pInitCounters->failedFullInitCnt = pAdslCountersObjs[i]->adslInitErr + pAdslCountersObjs[i]->adslInitTo;
			pInitCounters->fastInitCnt.data = pAdslCountersObjs[i]->xdslFastRetr;
			pInitCounters->fastInitCnt.valid = true;
			pInitCounters->failedFastInitCnt.data = pAdslCountersObjs[i]->xdslFastInitErr;
			pInitCounters->failedFastInitCnt.valid = true;

			pPeriodCountersDS->fecs = pAdslPerfCountersDS[i]->adslFECs;
			pPeriodCountersUS->fecs = pAdslPerfCountersUS[i]->adslFECs;
			pPeriodCountersDS->loss = pAdslPerfCountersDS[i]->adslLoss;
			pPeriodCountersUS->loss = pAdslPerfCountersUS[i]->adslLOSS;
			pPeriodCountersDS->es = pAdslPerfCountersDS[i]->adslESs;
			pPeriodCountersUS->es = pAdslPerfCountersUS[i]->adslESs;
			pPeriodCountersDS->ses = pAdslPerfCountersDS[i]->adslSES;
			pPeriodCountersUS->ses = pAdslPerfCountersUS[i]->adslSES;
			pPeriodCountersDS->uas = pAdslPerfCountersDS[i]->adslUAS;
			pPeriodCountersUS->uas = pAdslPerfCountersUS[i]->adslUAS;
			pPeriodCountersDS->as = pAdslPerfCountersDS[i]->adslAS;
			pPeriodCountersUS->as = pAdslPerfCountersUS[i]->adslAS;
			pPeriodCountersDS->lofs = pAdslPerfCountersDS[i]->adslLofs;
			pPeriodCountersUS->lofs = pAdslPerfCountersUS[i]->adslLofs;
			pPeriodCountersDS->lols = pAdslPerfCountersDS[i]->adslLols;
			pPeriodCountersUS->lols = pAdslPerfCountersUS[i]->adslLols;
			pPeriodCountersDS->lors = pAdslPerfCountersDS[i]->xdslLORS;
			pPeriodCountersUS->lors = pAdslPerfCountersUS[i]->xdslLORS;
			pPeriodCountersDS->lprs = 0; // TODO
			pPeriodCountersUS->lprs = 0; // TODO
		}
		
		plines->intervalCounters.valid = true; // just in case if this flag was not set and we access this field by explicit uri
		pmeta_parent->dfstate[fieldIdx] = true;
		updated = true;
	}

	return !updated;
}


#ifndef CONFIG_VDSL_SUPPORTED
#define SCRATCH_SIZE (kAdslMibAnnexAToneNum*2*2)
#elif defined(CONFIG_VDSLBRCMPRIV2_SUPPORT)
#define SCRATCH_SIZE (kVdslMibToneNum*2*2*4)
#elif defined(CONFIG_VDSLBRCMPRIV1_SUPPORT)
#define SCRATCH_SIZE (kVdslMibToneNum*2*4)
#elif defined(SUPPORT_SELT) || defined(CONFIG_VDSL_SUPPORTED)
#define SCRATCH_SIZE (kVdslMibToneNum*4)
#else
#define SCRATCH_SIZE (kVdslMibToneNum*2)
#endif

static short scratchBuf[SCRATCH_SIZE] __attribute__((unused));

// have to have all three just in case the data query wants all three
enum {
	TONEDATABUF_IDX_SNR =0
	,TONEDATABUF_IDX_SNRMIN
	,TONEDATABUF_IDX_SNRMAX
	,TONEDATABUF_IDX_QLN
	,TONEDATABUF_IDX_QLNCM
	,TONEDATABUF_IDX_HLOG
	,TONEDATABUF_IDX_BITS
	,TONEDATABUF_IDX_ALBCM
	,TONEDATABUF_IDX_HLIN
	,TONEDATABUF_IDX_UER
	,TONEDATABUF_IDX_GI
	,TONEDATABUF_IDX_SNRM
    ,TONEDATABUF_IDX_SNRMMIN
    ,TONEDATABUF_IDX_SNRMMAX
    ,TONEDATABUF_IDX_ECHO_IR
    ,TONEDATABUF_IDX_ECHO_CM_IR
    ,TONEDATABUF_IDX_G994RCVCL
    ,TONEDATABUF_IDX_AGC
    ,TONEDATABUF_IDX_MSGRTA
	,TONEDATABUF_IDX_MAX
};

typedef struct tonedatabuf_t {
	unsigned int oid; // xdsldrv oid for tone data
	unsigned int dataByteSizeMax;
	unsigned int dataByteSize;
	unsigned int sampleTypeSize;
	char *dataBytes;
} tonedatabuf_t;
static const tonedatabuf_t ToneDataBuffers[TONEDATABUF_IDX_MAX]
={
	{kOidAdslPrivSNR, SCRATCH_SIZE*sizeof(short), 0, 2, NULL}
    ,{kOidAdslPrivSNRmin, SCRATCH_SIZE*sizeof(short), 0, 2, NULL}
    ,{kOidAdslPrivSNRmax, SCRATCH_SIZE*sizeof(short), 0, 2, NULL}
	,{kOidAdslPrivQuietLineNoise, SCRATCH_SIZE*sizeof(short), 0, 2, NULL}
    ,{kOidAdslPrivQuietLineNoiseRnc, SCRATCH_SIZE*sizeof(short), 0, 2, NULL}
	,{kOidAdslPrivChanCharLog, SCRATCH_SIZE*sizeof(short), 0, 2, NULL}
	,{kOidAdslPrivBitAlloc, SCRATCH_SIZE*sizeof(short), 0, 1, NULL}
	,{kOidAdslPrivRncCmAlb, SCRATCH_SIZE*sizeof(short), 0, 2, NULL}
	,{kOidAdslPrivChanCharLin, SCRATCH_SIZE*sizeof(short), 0, 2, NULL}
	,{kOidAdslPrivUER, SCRATCH_SIZE*sizeof(short), 0, 4, NULL}
	,{kOidAdslPrivGain, SCRATCH_SIZE*sizeof(short), 0, 2, NULL}
	,{kOidAdslPrivShowtimeMargin, SCRATCH_SIZE*sizeof(short), 0, 2, NULL}
    ,{kOidAdslPrivShowtimeMarginMin, SCRATCH_SIZE*sizeof(short), 0, 2, NULL}
    ,{kOidAdslPrivShowtimeMarginMax, SCRATCH_SIZE*sizeof(short), 0, 2, NULL}
    ,{kOidAdslPrivLpSeltEchoIR, SCRATCH_SIZE*sizeof(short), 0, 2, NULL}
    ,{kOidAdslPrivLpSeltEchoCmIR, SCRATCH_SIZE*sizeof(short), 0, 2, NULL}
	,{kOidAdslPrivGetG994RcvCLMsg, 256, 0, 1, NULL} // size is taken from AdslMib.gh for g994RcvCLMsg field
	,{kOidAdslPrivGetTrainedAgc, 10*2, 0, 2, NULL} // size is taken from AdslMib.gh for agc field
	,{kOidAdslPrivGetSocMsgRtaUpdate, 20, 0, 1, NULL} // size is taken from AdslMib.gh for socMsgRTA field
};

void deleteToneDataBuffs(void* dataptr)
{
    int i;
    tonedatabuf_t* buffs = (tonedatabuf_t*)dataptr;
    if (NULL==dataptr)
        return;
    for (i=0;i<TONEDATABUF_IDX_MAX;i++) {
        if (buffs[i].dataBytes) {
            free(buffs[i].dataBytes);
            buffs[i].dataBytes = NULL;
        }
    }
    free(dataptr);
}

static tonedatabuf_t* getToneDataBuff(datafill_meta_t* m, unsigned int toneBufIdx)
{
    tonedatabuf_t* retval = NULL;
    scratchpad_t* s;
    if ( (NULL==m) || (NULL==m->pcommon->scratchpads) )
        return NULL;
    s = m->pcommon->scratchpads;
    s = s+SPIDX_TONEDATABUFFS;
    if (NULL==s->data) {
        if ( (s->data = malloc(sizeof(ToneDataBuffers))) ) {
            memcpy(s->data, &ToneDataBuffers[0], sizeof(ToneDataBuffers));
        }
        s->delete = deleteToneDataBuffs;
    }

    if (s->data) {
        tonedatabuf_t* buffs = (tonedatabuf_t*)s->data;
        if (NULL==buffs[toneBufIdx].dataBytes) {
            buffs[toneBufIdx].dataBytes = malloc(buffs[toneBufIdx].dataByteSizeMax);
        }
        retval = &buffs[toneBufIdx];
    }
    return retval;
}

// tonedata_t is a temporary dummy struc decl to be used instead of snr_t, qln_t, etc.
// until they are fixed to use common struct decl in json generator
typedef struct tonedata_t {
	range_t range;
	vectorBinMetadata_t metadata;
	void *dataB64;
			
} tonedata_t;

/**
   Reminder: this function is used by datafill_testParameters_ToneData and datafill_diagnostics_bytestream
 */
static
BcmRet xdsldrv_GetToneData (datafill_meta_t* pmeta_parent, tonedata_t* pToneData, unsigned int toneBufIdx, unsigned int lineIdx, bool isUS)
{
	BcmRet ret;
	char oidStr[] = {kOidAdslPrivate, 0};

	tonedatabuf_t* tb = getToneDataBuff(pmeta_parent, toneBufIdx);

	adslMibInfo *pAdslMib = DFMGetAdslMib(pmeta_parent);

	if ( (NULL==tb) || (NULL==tb->dataBytes)) {
		PRINT_BAS_ERROR("Failed to get buff for tone data", BCMRET_INTERNAL_ERROR);
		return BCMRET_INTERNAL_ERROR;
	}

	oidStr[1] = tb->oid;

	pToneData->range.start =0;
	pToneData->range.stop =0;

    pToneData->range.increment.valid = true;
    pToneData->range.increment.data = 1;
	
	pToneData->dataB64 = tb->dataBytes;

	tb->dataByteSize = tb->dataByteSizeMax; // reminder: specifying buf size we pass to xdslCtl_GetObjectValue
	
	ret = xdslCtl_GetObjectValue(lineIdx, oidStr, sizeof(oidStr), &tb->dataBytes[0], (long*)&tb->dataByteSize);
	if ((ret != BCMRET_SUCCESS)) {
		fprintf(stderr, "%s: devCtl_adslGetObjectValue error\n", __FUNCTION__);
		tb->dataByteSize = 0;
	}
	pToneData->metadata.isComplex = ((TONEDATABUF_IDX_UER == toneBufIdx) || (TONEDATABUF_IDX_HLIN == toneBufIdx));

	{
		unsigned int datalen = tb->dataByteSize / tb->sampleTypeSize;
		pToneData->range.start =0;
		if (pToneData->metadata.isComplex)
			datalen >>= 1;
		pToneData->range.stop = (datalen>0)?(datalen-1):0;

		if (IsGfastConnection(pAdslMib->adslConnection.modType)
			&& (TONEDATABUF_IDX_ECHO_IR != toneBufIdx)
			&& (TONEDATABUF_IDX_ECHO_CM_IR != toneBufIdx)
			&& (TONEDATABUF_IDX_G994RCVCL != toneBufIdx)
			&& (TONEDATABUF_IDX_AGC != toneBufIdx)
			&& (TONEDATABUF_IDX_MSGRTA != toneBufIdx)
			) {
			pToneData->range.stop = pAdslMib->dsNegBandPlanDiscovery.toneGroups[0].endTone;
			if (pToneData->range.stop) {
				int upperHalfSamplesPos = 1<<((sizeof(int)<<3) - __builtin_clz((int)(pToneData->range.stop)));
				pToneData->range.stop = upperHalfSamplesPos-1;
				if (upperHalfSamplesPos && isUS) {
					int bytePos = upperHalfSamplesPos * tb->sampleTypeSize;
					pToneData->dataB64 = &tb->dataBytes[bytePos];
				}				
			}
		}

	}

	if ((tb->sampleTypeSize==1)
		|| (TONEDATABUF_IDX_ECHO_IR == toneBufIdx)
		|| (TONEDATABUF_IDX_ECHO_CM_IR == toneBufIdx)
		|| (TONEDATABUF_IDX_UER == toneBufIdx)
		|| (TONEDATABUF_IDX_HLIN == toneBufIdx)
		|| (TONEDATABUF_IDX_GI == toneBufIdx)
		|| (TONEDATABUF_IDX_AGC == toneBufIdx))
		pToneData->metadata.scale = 1;
	else
		pToneData->metadata.scale = 0.0625;// div by 16;
	
	pToneData->metadata.size = __builtin_ctz(tb->sampleTypeSize)+1;
	
	return ret;
}

static
int datafill_testParameters_inm(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	lines_t *plines = (lines_t*)(pmeta_parent->parent->parent->parent->cobj);
	testParam_t* cobj_parent = (testParam_t*)pmeta_parent->cobj;
	
	// No particular need to create meta object for this
	// just need to check whether filter/acl would allow access to this field
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, true))
		return 1; // reminder: uri in the parent will be restored by the parent itself

	{
		int i;
		unsigned char	dataBuf[1];
		inmData_t *cobj = &cobj_parent->inm.data;
		char  oidStr[] = { kOidAdslPrivate, 0, 0, kOidAdslExtraPLNDataUpdate};
		long dataLen;

		adslINMConfiguration    inmConfig;
		adslPLNDataEntry adslPLNData;
		short  PLNIntrArvlBins[kPlnNumberOfInterArrivalBins];
		UINT32  PLNDurationHist[kPlnNumberOfDurationBins];
		UINT32  PLNIntrArvlHist[kPlnNumberOfInterArrivalBins];

		unsigned int lineId = plines->number.data;

		oidStr[1]=kOidAdslPrivExtraInfo;
		oidStr[2]=kOidAdslExtraPLNData;
		dataBuf[0] = 1;
		dataLen = 1;
		if (BCMRET_SUCCESS != xdslCtl_SetObjectValue(lineId, oidStr,4,(char*)dataBuf,&dataLen)) {
			fprintf( stderr, "%s: devCtl_adslSetObjectValue error\n", __FUNCTION__ );
			return 1;
		}
		sleep(1);

		oidStr[1]=kOidAdslPrivExtraInfo;
		oidStr[2]=kOidAdslExtraPLNInfo;
		dataLen=sizeof(adslPLNData);
		if ( (BCMRET_SUCCESS != xdslCtl_GetObjectValue(lineId, oidStr, 3, (char *)(&adslPLNData), &dataLen))
			 || (adslPLNData.PLNUpdateData==0)) {
			fprintf( stderr, "%s: devCtl_adslGetObjectValue error -  adslPLNData\n", __FUNCTION__ );
			return 1;
		}

		cobj->ame.valid = true;
		cobj->ame.data = adslPLNData.PLNBBCounter;

		oidStr[1]=kOidAdslPrivPLNIntrArvlBins;
		oidStr[2]=kOidAdslExtraPLNInfo;
		dataLen=sizeof(PLNIntrArvlBins);
		if (BCMRET_SUCCESS != xdslCtl_GetObjectValue(lineId, oidStr, 3, (char *)(&PLNIntrArvlBins), &dataLen)) {
			fprintf( stderr, "%s: devCtl_adslGetObjectValue error - PLNIntrArvlBins\n", __FUNCTION__ );
			return 1;
		}

		cobj->inmIatBins.valid = true;
		for(i=0; i<7; i++) {
			cobj->inmIatBins.data[i<<1] = PLNIntrArvlBins[i];
			cobj->inmIatBins.data[(i<<1)+1] = PLNIntrArvlBins[i+1]-1;
		}
		cobj->inmIatBins.data[i<<1] = PLNIntrArvlBins[i];
		
		oidStr[1]=kOidAdslPrivPLNDurationHist;
		oidStr[2]=kOidAdslExtraPLNInfo;
		dataLen=sizeof(PLNDurationHist);
		if (BCMRET_SUCCESS != xdslCtl_GetObjectValue(lineId, oidStr, 3, (char *)(&PLNDurationHist), &dataLen)) {
			fprintf( stderr, "%s: devCtl_adslGetObjectValue error - PLNDurationHist\n", __FUNCTION__ );
			return 1;
		}

		for(i=0; i<17; i++) {
			cobj->inmHistogram[i] = PLNDurationHist[i];
		}
		
		oidStr[1]=kOidAdslPrivPLNIntrArvlHist;
		oidStr[2]=kOidAdslExtraPLNInfo;
		dataLen=sizeof(PLNIntrArvlHist);
		if (BCMRET_SUCCESS != xdslCtl_GetObjectValue(lineId, oidStr, 3, (char *)(&PLNIntrArvlHist), &dataLen)) {
			fprintf( stderr, "%s: devCtl_adslGetObjectValue error - PLNIntrArvlHist\n", __FUNCTION__ );
			return 1;
		}

		for(i=0; i<8; i++) {
			cobj->inmIat[i] = PLNIntrArvlHist[i];
		}

		oidStr[1]=kOidAdslPrivExtraInfo;
		oidStr[2]=kOidAdslPrivINMConfigParameters;
		dataLen=sizeof(inmConfig);
		if (BCMRET_SUCCESS != xdslCtl_GetObjectValue(lineId, oidStr, 3, (char *)(&inmConfig), &dataLen)) {
			fprintf( stderr, "%s: devCtl_adslGetObjectValue error -  inmConfig\n", __FUNCTION__ );
			return 1;
		}

		cobj->inpeqMode.valid = true;
		cobj->inpeqMode.data = inmConfig.INM_INPEQ_MODE;
		cobj->inpeqFormat.valid = true;
		cobj->inpeqFormat.data = inmConfig.INM_INPEQ_FORMAT;
		cobj->cc.valid = true;
		cobj->cc.data = inmConfig.INMCC;
		cobj->iato.valid = true;
		cobj->iato.data = inmConfig.INMIATO;
		cobj->iats.valid = true;
		cobj->iats.data = inmConfig.INMIATS;

		cobj->enabled = true;
	}
	
	cobj_parent->inm.valid = true;
	pmeta_parent->dfstate[fieldIdx] = true;
	
	return 0;
}

static
int datafill_testParameters_dta(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	//lines_t *plines = (lines_t*)(pmeta_parent->parent->parent->parent->cobj);
	testParam_t* cobj_parent = (testParam_t*)pmeta_parent->cobj;

	// No particular need to create meta object for this
	// just need to check whether filter/acl would allow access to this field
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, true))
		return 1; // reminder: uri in the parent will be restored by the parent itself

#if defined(SUPPORT_DSL_GFAST)
	{		
		static int imax = (MAX_LAST_Mds<(sizeof( ((dtaData_t*)0)->lastMds.data ) / sizeof(int)))
			? MAX_LAST_Mds
			: (sizeof( ((dtaData_t*)0)->lastMds.data ) / sizeof(int));
		int i;
		dtaData_t *cobj = &cobj_parent->dta.data;

		adslMibInfo *pAdslMib = DFMGetAdslMib(pmeta_parent);

		cobj->dtaFlags = pAdslMib->gfastDta.dtaFlags;

		cobj->dsCurRate.valid = true;
		cobj->dsCurRate.data = pAdslMib->gfastDta.dsCurRate;
		cobj->usCurRate.valid = true;
		cobj->usCurRate.data = pAdslMib->gfastDta.usCurRate;
		cobj->curMds.valid = true;
		cobj->curMds.data = pAdslMib->gfastDta.curMds;
		cobj->maxMds.valid = true;
		cobj->maxMds.data = pAdslMib->gfastDta.maxMds;
		cobj->hsMds.valid = true;
		cobj->hsMds.data = pAdslMib->gfastDta.hsMds;
		cobj->minMds.valid = true;
		cobj->minMds.data = pAdslMib->gfastDta.minMds;
		cobj->dtaEventCnt.valid = true;
		cobj->dtaEventCnt.data = pAdslMib->gfastDta.dtaEventCnt;

		if (pAdslMib->gfastDta.lastMdsIdx<0) {
			cobj->lastMdsIdx.valid
				= cobj->lastMds.valid
				= false;
		}
		else {
			cobj->lastMdsIdx.valid = true;
			cobj->lastMdsIdx.data = pAdslMib->gfastDta.lastMdsIdx;
			//printf("%s: imax = %d\n", __FUNCTION__, imax);
			cobj->lastMds.valid = true;
			for(i=0;i<imax;i++)
				cobj->lastMds.data[i] = pAdslMib->gfastDta.lastMds[i];
		}
		
		cobj->annexXenabled.valid = true;
		cobj->annexXenabled.data = pAdslMib->gfastDta.annexXenabled;
		cobj->iDtaEnabled.valid = true;
		cobj->iDtaEnabled.data = pAdslMib->gfastDta.iDtaEnabled;
		cobj->annexDenabled.valid = true;
		cobj->annexDenabled.data = pAdslMib->gfastDta.annexDenabled;
		cobj->cDtaEnabled.valid = true;
		cobj->cDtaEnabled.data = pAdslMib->gfastDta.cDtaEnabled;

	}
#endif
	cobj_parent->dta.valid = true;
	pmeta_parent->dfstate[fieldIdx] = true;

	return 0;
}

static
int datafill_testParameters_ToneData(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	lines_t *plines = (lines_t*)(pmeta_parent->parent->parent->parent->cobj);
	// No particular need to create meta object for this
	// just need to check whether filter/acl would allow access to this field
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, true))
		return 1; // reminder: uri in the parent will be restored by the parent itself

	// at this point we are ok to fill tone data and range since we confirmed filter/acl permits access, thus JSON will also try to process this data
	{
		testParam_t* cobj_parent = (testParam_t*)pmeta_parent->cobj;
		bool isUS = (void*)&plines->testParameters.data.dir.us == (void*)cobj_parent;

		adslMibInfo *pAdslMib = DFMGetAdslMib(pmeta_parent);

		tonedata_t* pToneData = NULL;
		bool *pToneDataValid = NULL;
		unsigned int toneBufIdx = TONEDATABUF_IDX_MAX;
		switch(fieldIdx) {
		case TESTPARAM_DFIDX_snr:
			pToneDataValid = &cobj_parent->snr.valid;
			pToneData = (tonedata_t*)&cobj_parent->snr.data;
			toneBufIdx = TONEDATABUF_IDX_SNR;
			break;
        case TESTPARAM_DFIDX_snrMin:
			pToneDataValid = &cobj_parent->snrMin.valid;
			pToneData = (tonedata_t*)&cobj_parent->snrMin.data;
			toneBufIdx = TONEDATABUF_IDX_SNRMIN;
			break;
        case TESTPARAM_DFIDX_snrMax:
			pToneDataValid = &cobj_parent->snrMax.valid;
			pToneData = (tonedata_t*)&cobj_parent->snrMax.data;
			toneBufIdx = TONEDATABUF_IDX_SNRMAX;
			break;
		case TESTPARAM_DFIDX_snrm:
			pToneDataValid = &cobj_parent->snrm.valid;
			pToneData = (tonedata_t*)&cobj_parent->snrm.data;
			toneBufIdx = TONEDATABUF_IDX_SNRM;
			break;
        case TESTPARAM_DFIDX_snrmMin:
			pToneDataValid = &cobj_parent->snrmMin.valid;
			pToneData = (tonedata_t*)&cobj_parent->snrmMin.data;
			toneBufIdx = TONEDATABUF_IDX_SNRMMIN;
			break;
        case TESTPARAM_DFIDX_snrmMax:
			pToneDataValid = &cobj_parent->snrmMax.valid;
			pToneData = (tonedata_t*)&cobj_parent->snrmMax.data;
			toneBufIdx = TONEDATABUF_IDX_SNRMMAX;
			break;
		case TESTPARAM_DFIDX_bi:
			pToneDataValid = &cobj_parent->bi.valid;
			pToneData = (tonedata_t*)&cobj_parent->bi.data;
			toneBufIdx = TONEDATABUF_IDX_BITS;
			break;
		case TESTPARAM_DFIDX_gi:
			pToneDataValid = &cobj_parent->gi.valid;
			pToneData = (tonedata_t*)&cobj_parent->gi.data;
			toneBufIdx = TONEDATABUF_IDX_GI;
			break;
		case TESTPARAM_DFIDX_qln:
			pToneDataValid = &cobj_parent->qln.valid;
			pToneData = (tonedata_t*)&cobj_parent->qln.data;
			toneBufIdx = TONEDATABUF_IDX_QLN;
			break;
        case TESTPARAM_DFIDX_qlnCm:
			pToneDataValid = &cobj_parent->qlnCm.valid;
			pToneData = (tonedata_t*)&cobj_parent->qlnCm.data;
			toneBufIdx = TONEDATABUF_IDX_QLNCM;
			break;
		case TESTPARAM_DFIDX_hlog:
			pToneDataValid = &cobj_parent->hlog.valid;
			pToneData = (tonedata_t*)&cobj_parent->hlog.data;
			toneBufIdx = TONEDATABUF_IDX_HLOG;
			break;
		case TESTPARAM_DFIDX_hlin:
			pToneDataValid = &cobj_parent->hlin.valid;
			pToneData = (tonedata_t*)&cobj_parent->hlin.data;
			toneBufIdx = TONEDATABUF_IDX_HLIN;
			break;
		case TESTPARAM_DFIDX_uer:
			pToneDataValid = &cobj_parent->uer.valid;
			pToneData = (tonedata_t*)&cobj_parent->uer.data;
			toneBufIdx = TONEDATABUF_IDX_UER;
			break;
		case TESTPARAM_DFIDX_uerCm:
			pToneDataValid = &cobj_parent->uerCm.valid;
			pToneData = (tonedata_t*)&cobj_parent->uerCm.data;
			toneBufIdx = TONEDATABUF_IDX_ALBCM;
			break;
		case TESTPARAM_DFIDX_TclEst:
			{
				cobj_parent->tclEstimate.data.avgTCLXmt1 = pAdslMib->tclResults.avgTCLXmt1;
				cobj_parent->tclEstimate.data.avgTCLXmt2 = pAdslMib->tclResults.avgTCLXmt2;
				cobj_parent->tclEstimate.valid  = true;
				pmeta_parent->dfstate[fieldIdx] = true;
			}
			return 0;
		case TESTPARAM_DFIDX_lpSelt:
			{
				char  oidStr[] = { kOidAdslPrivate, kOidAdslPrivLpSeltResults };
				lpSeltRes_t	  lpSeltRes;
				long  dataLen = sizeof(lpSeltRes);
				lines_t *plines = (lines_t*)(pmeta_parent->parent->parent->parent->cobj);

				if (BCMRET_SUCCESS != xdslCtl_GetObjectValue(plines->number.data, oidStr, 2, (char *)(&lpSeltRes), &dataLen)) {
					//fprintf( stderr, "%s: devCtl_adslGetObjectValue error -  lpSeltRes\n", __FUNCTION__ );
					return 1;
				}
				if (0 == lpSeltRes.len) {
					//fprintf( stderr, "%s: devCtl_adslGetObjectValue error -  lpSeltRes no data\n", __FUNCTION__ );
					return 1;
				}

				cobj_parent->lpSeltResults.data.impairment = lpSeltRes.impairmentFlag;
				cobj_parent->lpSeltResults.data.openShort  = lpSeltRes.openShort;
				cobj_parent->lpSeltResults.data.shuntFault = lpSeltRes.shuntFault;
				cobj_parent->lpSeltResults.data.time = xdsl_get_lpselt_event_ts(plines->number.data);
#if !defined(CONFIG_BCM963146)
				lpSeltRes.distanceFeet = (lpSeltRes.distanceFeet >> 8) + ((lpSeltRes.distanceFeet & 0xFF) << 8);
#endif
				cobj_parent->lpSeltResults.data.distFt     = lpSeltRes.distanceFeet;
				cobj_parent->lpSeltResults.valid  = true;

				if ( (lpSeltRes.len >= (sizeof(lpSeltRes) - sizeof(lpSeltRes.len))) && (255 != lpSeltRes.TCLdB) ) {
					cobj_parent->lpSeltResults.data.tclDB.data  = lpSeltRes.TCLdB;
					cobj_parent->lpSeltResults.data.tclDB.valid = true;
				}
				else
					cobj_parent->lpSeltResults.data.tclDB.valid = false;
				pmeta_parent->dfstate[fieldIdx] = true;

				pToneData = (tonedata_t*)&cobj_parent->lpSeltResults.data.echoIR.data;
				cobj_parent->lpSeltResults.data.echoIR.valid = false;
				if (BCMRET_SUCCESS == xdsldrv_GetToneData(pmeta_parent, pToneData, TONEDATABUF_IDX_ECHO_IR, plines->number.data, isUS)) {
					if (pToneData->range.stop > 1)
						cobj_parent->lpSeltResults.data.echoIR.valid = true;
				}
				pToneData = (tonedata_t*)&cobj_parent->lpSeltResults.data.echoCmIR.data;
				cobj_parent->lpSeltResults.data.echoCmIR.valid = false;
				if (BCMRET_SUCCESS == xdsldrv_GetToneData(pmeta_parent, pToneData, TONEDATABUF_IDX_ECHO_CM_IR, plines->number.data, isUS)) {
					if (pToneData->range.stop > 1)
						cobj_parent->lpSeltResults.data.echoCmIR.valid = true;
				}
			}
			return 0;
		default:
			return 1;
		}

		*pToneDataValid = false; // mark valid on successfull datafill
		
		if ( BCMRET_SUCCESS!=xdsldrv_GetToneData(pmeta_parent, pToneData, toneBufIdx, plines->number.data, isUS)) {
			return 1;
		}

		*pToneDataValid = true;
		
		pmeta_parent->dfstate[fieldIdx] = true;
	}
	
	return 0;
}


static
int datafill_testParameters_dirData_usds(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	datafill_meta_t *pmeta = NULL;
	bool updated = false;
	dir_t *pcobj = (dir_t*)(pmeta_parent->cobj);
	testParam_t* cobj = NULL;
	
	if (fieldIdx==DIRDATA_DFIDX_us)
		cobj = &pcobj->us;
	else if(fieldIdx==DIRDATA_DFIDX_ds)
		cobj = &pcobj->ds;
	else
		return 1;

#if 1 // pointer check, disable once not needed
	{
		lines_t *plines = (lines_t*)pmeta_parent->parent->parent->cobj;
		assert( (cobj == &plines->testParameters.data.dir.us) || (cobj == &plines->testParameters.data.dir.ds));
	}
#endif

	if(NULL==(pmeta = DFMCreate( TESTPARAM_DFIDX_MAX ) ) )
		return 1;
	if(!DFMInitChild(pmeta, cobj, testParam_dfnames, pmeta_parent, fieldIdx, true)) {
		DFMFreeChild(pmeta);
		return 1;
	}

	if ( DFMCheckFilter(pmeta, pmeta->pcommon->uri->path, false) ) {
		unsigned int curFieldIdx;
		
		for (curFieldIdx=0;curFieldIdx<pmeta->field_count;curFieldIdx++) {
			if (pmeta->dfstate[curFieldIdx]!=true) {
				switch(curFieldIdx) {
				case TESTPARAM_DFIDX_snr:
                case TESTPARAM_DFIDX_snrMin:
                case TESTPARAM_DFIDX_snrMax:
				case TESTPARAM_DFIDX_snrm:
                case TESTPARAM_DFIDX_snrmMin:
                case TESTPARAM_DFIDX_snrmMax:
				case TESTPARAM_DFIDX_bi:
				case TESTPARAM_DFIDX_gi:
				case TESTPARAM_DFIDX_qln:
                case TESTPARAM_DFIDX_qlnCm:
				case TESTPARAM_DFIDX_hlog:
				case TESTPARAM_DFIDX_hlin:
				case TESTPARAM_DFIDX_uer:
				case TESTPARAM_DFIDX_uerCm:
				case TESTPARAM_DFIDX_TclEst:
				case TESTPARAM_DFIDX_lpSelt:
					if(!datafill_testParameters_ToneData(pmeta, curFieldIdx))
						updated = true; // we found at least one field was filled
					break;
				case TESTPARAM_DFIDX_inm:
					if(!datafill_testParameters_inm(pmeta, curFieldIdx))
						updated = true; // we found at least one field was filled
					break;
				case TESTPARAM_DFIDX_dta:
					if(!datafill_testParameters_dta(pmeta, curFieldIdx))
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
int datafill_testParameters_dirData(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	datafill_meta_t *pmeta = NULL;
	bool updated = false;
	dir_t *cobj = &((testParameters_t*)(pmeta_parent->cobj))->dir;

#if 1 // pointer check, disable once not needed
	{
		lines_t *plines = (lines_t*)pmeta_parent->parent->cobj;
		assert( cobj == &plines->testParameters.data.dir );
	}
#endif

	if(NULL==(pmeta = DFMCreate( DIRDATA_DFIDX_MAX ) ) )
		return 1;
	if(!DFMInitChild(pmeta, cobj, dirData_dfnames, pmeta_parent, fieldIdx, true)) {
		DFMFreeChild(pmeta);
		return 1;
	}

	if ( DFMCheckFilter(pmeta, pmeta->pcommon->uri->path, false) ) {
		unsigned int curFieldIdx;
		for (curFieldIdx=0;curFieldIdx<pmeta->field_count;curFieldIdx++) {
			if (pmeta->dfstate[curFieldIdx]!=true) {
				switch(curFieldIdx) {
				case DIRDATA_DFIDX_us:
				case DIRDATA_DFIDX_ds:
					if (!datafill_testParameters_dirData_usds(pmeta, curFieldIdx))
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
int datafill_testParameters_bandData(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	static const unsigned int jBandDataCountMax = sizeof(((testParameters_t*)0)->band) /sizeof(band_t);
	
	testParameters_t* cobj = (testParameters_t*)pmeta_parent->cobj;
	lines_t *plines = (lines_t*)(pmeta_parent->parent->cobj);
	unsigned int lineId = plines->number.data;

	adslMibInfo *pAdslMib = DFMGetAdslMib(pmeta_parent);

	char  oidStr[]={kOidAdslPrivate,kOidAdslPrivExtraInfo, 0};
	char  oidStr2[]={kOidAdslPrivate, 0};
	
    /* bandDataSize */
	cobj->_bandSize = 0; // setting to 0, so initially no band_t object will be processed by C2JSON api

	// No particular need to create meta object for this
	// just need to check whether filter/acl would allow access to this field
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, true)) {
		return 1; // reminder: uri in the parent will be restored by the parent itself
	}

	////////////////////////////////////////////////////////////////
	//   filling up Discovery ranges and line attenuation values
	{
		bandPlanDescriptor32 usNegBandPlanDiscPresentation,dsNegBandPlanDiscPresentation;
		unsigned int n, nMax;
		long dataLen;
		short bandData[MAX_NUM_BANDS];
		enum { BANDIDSIZE = 16 };
		static char bandIds[2][MAX_NUM_BANDS][BANDIDSIZE] = {0};
		if ( bandIds[0][0][0] == 0 ) {
			static const char bandIdStr[BANDIDSIZE] = {"Discovery_dS_#"};
			for (n=0;n < MAX_NUM_BANDS;n++) {
				memcpy(&bandIds[0][n][0], bandIdStr, BANDIDSIZE);
				memcpy(&bandIds[1][n][0], bandIdStr, BANDIDSIZE);
				bandIds[0][n][10] = 'U';
				bandIds[1][n][10] = 'D';
				bandIds[0][n][13] = (char)n + '0'; // US start from 0
				bandIds[1][n][13] = (char)(n + 1) + '0'; // DS start from 1
			}
		}
			
		/// Discovery US ///
		oidStr[2]=kOidAdslPrivBandPlanUSNegDiscoveryPresentation;
		dataLen=sizeof(bandPlanDescriptor32);
		if (BCMRET_SUCCESS == xdslCtl_GetObjectValue(lineId, oidStr, sizeof(oidStr), (char *)&usNegBandPlanDiscPresentation, &dataLen) ) {
			oidStr2[1] = kOidAdslPrivLATNusperband;
			dataLen = sizeof(bandData);
			xdslCtl_GetObjectValue(lineId, oidStr2, sizeof(oidStr2), (char *)&bandData[0], &dataLen);
		}
		else {
			usNegBandPlanDiscPresentation.noOfToneGroups = 0;
		}
		
		nMax = (pAdslMib->usNegBandPlanDiscovery.noOfToneGroups<MAX_NUM_BANDS)
			?pAdslMib->usNegBandPlanDiscovery.noOfToneGroups:MAX_NUM_BANDS;
		for(n=0;(n<nMax)&&(cobj->_bandSize<jBandDataCountMax);n++) {
			int k = cobj->_bandSize++;
			band_t *jBandData =&cobj->band[k];

			jBandData->bandId = bandIds[0][n];

			jBandData->range.start = pAdslMib->usNegBandPlanDiscovery.toneGroups[n].startTone;
			jBandData->range.stop = pAdslMib->usNegBandPlanDiscovery.toneGroups[n].endTone;

			jBandData->latn.valid = true;
			if (n<usNegBandPlanDiscPresentation.noOfToneGroups)
				jBandData->latn.data = bandData[n] / (double)10;
			else
				jBandData->latn.data = 1023;				
		}

		/// Discovery DS ///
		oidStr[2]=kOidAdslPrivBandPlanDSNegDiscoveryPresentation;
		dataLen=sizeof(bandPlanDescriptor32);
		if (BCMRET_SUCCESS == xdslCtl_GetObjectValue(lineId, oidStr, sizeof(oidStr), (char *)&dsNegBandPlanDiscPresentation, &dataLen) ) {
			oidStr2[1] = kOidAdslPrivLATNdsperband;
			dataLen = sizeof(bandData);
			xdslCtl_GetObjectValue(lineId, oidStr2, sizeof(oidStr2), (char *)&bandData[0], &dataLen);
		}
		else {
			dsNegBandPlanDiscPresentation.noOfToneGroups = 0;
		}
		
		nMax = (pAdslMib->dsNegBandPlanDiscovery.noOfToneGroups<MAX_NUM_BANDS)
			?pAdslMib->dsNegBandPlanDiscovery.noOfToneGroups:MAX_NUM_BANDS;
		for(n=0;(n<nMax)&&(cobj->_bandSize<jBandDataCountMax);n++) {
			int k = cobj->_bandSize++;
			band_t *jBandData =&cobj->band[k];

			jBandData->bandId = bandIds[1][n];

			jBandData->range.start = pAdslMib->dsNegBandPlanDiscovery.toneGroups[n].startTone;
			jBandData->range.stop = pAdslMib->dsNegBandPlanDiscovery.toneGroups[n].endTone;

			jBandData->latn.valid = true;
			if (n<dsNegBandPlanDiscPresentation.noOfToneGroups)
				jBandData->latn.data = bandData[n] / (double)10;
			else
				jBandData->latn.data = 1023;				
		}
	}
	
    ////////////////////////////////////////////////////////////////
	//   filling up Medley ranges and other values (signal attenuation, snrm, etc)
	{
		bandPlanDescriptor32 usNegBandPlanPresentation,dsNegBandPlanPresentation;
		unsigned int n, nMax;
		unsigned int usStartIdx;
		long dataLen;
		short bandDataSATN[MAX_NUM_BANDS];
		short bandDataSNRM[MAX_NUM_BANDS];
		enum { BANDIDSIZE = 16 };
		static char bandIds[2][MAX_NUM_BANDS][BANDIDSIZE] = {0};
		if ( bandIds[0][0][0] == 0 ) {
			static const char bandIdStr[BANDIDSIZE] = {"Medley_dS_#"};
			for (n=0;n < MAX_NUM_BANDS;n++) {
				memcpy(&bandIds[0][n][0], bandIdStr, BANDIDSIZE);
				memcpy(&bandIds[1][n][0], bandIdStr, BANDIDSIZE);
				bandIds[0][n][7] = 'U';
				bandIds[1][n][7] = 'D';
				bandIds[0][n][10] = (char)n + '0'; // US start from 0
				bandIds[1][n][10] = (char)(n + 1) + '0'; // DS start from 1
			}
		}

		/// Medley US ///
		oidStr[2]=kOidAdslPrivBandPlanUSNegPresentation;
		dataLen=sizeof(bandPlanDescriptor32);
		if (BCMRET_SUCCESS == xdslCtl_GetObjectValue(lineId, oidStr, sizeof(oidStr), (char *)&usNegBandPlanPresentation, &dataLen) ) {
			oidStr2[1]=kOidAdslPrivSATNusperband;
			dataLen = sizeof(bandDataSATN);
			xdslCtl_GetObjectValue(lineId, oidStr2, sizeof(oidStr2), (char *)&bandDataSATN[0], &dataLen);

			oidStr2[1]=kOidAdslPrivSNRMusperband;
			dataLen = sizeof(bandDataSNRM);
			xdslCtl_GetObjectValue(lineId, oidStr2, sizeof(oidStr2), (char *)&bandDataSNRM[0], &dataLen);
		}
		else {
			usNegBandPlanPresentation.noOfToneGroups = 0;
		}

		// US0 could be dropped, so need to check if reported num of bands changed
		if ( pAdslMib->usNegBandPlan.noOfToneGroups < pAdslMib->usNegBandPlanDiscovery.noOfToneGroups )
			usStartIdx = 1;
		else
			usStartIdx = 0;

		nMax = (pAdslMib->usNegBandPlan.noOfToneGroups<(MAX_NUM_BANDS-usStartIdx))
			?pAdslMib->usNegBandPlan.noOfToneGroups
			:(MAX_NUM_BANDS-usStartIdx);

		for (n=0;(n<nMax)&&(cobj->_bandSize<jBandDataCountMax);n++) {
			int k = cobj->_bandSize++;
			band_t *jBandData =&cobj->band[k];
			short d;

			jBandData->bandId = bandIds[0][n+usStartIdx];

			jBandData->range.start = pAdslMib->usNegBandPlan.toneGroups[n].startTone;
			jBandData->range.stop = pAdslMib->usNegBandPlan.toneGroups[n].endTone;

#if 0
			{
				bool test;
				// want to catch discrepancy, so having this asserts
				if ( !(test=jBandData->range.start == usNegBandPlanPresentation.toneGroups[n+usStartIdx].startTone) ) {
					fprintf(stderr, "%s: error: %u != %u\n", __FUNCTION__, jBandData->range.start, usNegBandPlanPresentation.toneGroups[n+usStartIdx].startTone);
					assert( test );
				}
				if ( !(test=jBandData->range.stop == usNegBandPlanPresentation.toneGroups[n+usStartIdx].endTone) ) {
					fprintf(stderr, "%s: error: %u != %u\n", __FUNCTION__, jBandData->range.stop, usNegBandPlanPresentation.toneGroups[n+usStartIdx].endTone);
					assert( test );
				}
			}
#endif
			jBandData->satn.valid = true;
			d = bandDataSATN[n+usStartIdx];
			if ( (d==1023) || (usNegBandPlanPresentation.toneGroups[n+usStartIdx].startTone==0xFFFF) || (usNegBandPlanPresentation.noOfToneGroups==0) )
				jBandData->satn.data = 0;//1023; // just pass it as is, on BASP side going to check for this
			else
				jBandData->satn.data = (double) d * 0.1;

			d = bandDataSNRM[n+usStartIdx];
			if ( (d<-511) || (d>511) || (usNegBandPlanPresentation.toneGroups[n+usStartIdx].startTone==0xFFFF) || (usNegBandPlanPresentation.noOfToneGroups==0) )
				jBandData->snrm = -31;//-512; // just pass it as is, on BASP side going to check for this
			else
				jBandData->snrm = (double) d * 0.1;

			jBandData->kl0.valid = true;
			if ( n < pAdslMib->xdslAtucPhys.numKl0BandReported )
				jBandData->kl0.data = pAdslMib->xdslAtucPhys.kl0PerBand[n];
			else
				jBandData->kl0.data = 0;//1023; // temporary "N/A" value, need to confirm which would be a good choice
		}

		/// Medley DS ///
		oidStr[2]=kOidAdslPrivBandPlanDSNegPresentation;
		dataLen=sizeof(bandPlanDescriptor32);
		if (BCMRET_SUCCESS == xdslCtl_GetObjectValue(lineId, oidStr, sizeof(oidStr), (char *)&dsNegBandPlanPresentation, &dataLen) ) {
			oidStr2[1]=kOidAdslPrivSATNdsperband;
			dataLen = sizeof(bandDataSATN);
			xdslCtl_GetObjectValue(lineId, oidStr2, sizeof(oidStr2), (char *)&bandDataSATN[0], &dataLen);

			oidStr2[1]=kOidAdslPrivSNRMdsperband;
			dataLen = sizeof(bandDataSNRM);
			xdslCtl_GetObjectValue(lineId, oidStr2, sizeof(oidStr2), (char *)&bandDataSNRM[0], &dataLen);
		}
		else {
			dsNegBandPlanPresentation.noOfToneGroups = 0;
		}

		nMax = (pAdslMib->dsNegBandPlan.noOfToneGroups<MAX_NUM_BANDS)
			? pAdslMib->dsNegBandPlan.noOfToneGroups: MAX_NUM_BANDS;

		for (n=0;(n<nMax)&&(cobj->_bandSize<jBandDataCountMax);n++) {
			int k = cobj->_bandSize++;
			band_t *jBandData =&cobj->band[k];
			short d;

			jBandData->bandId = bandIds[1][n];

			jBandData->range.start = pAdslMib->dsNegBandPlan.toneGroups[n].startTone;
			jBandData->range.stop = pAdslMib->dsNegBandPlan.toneGroups[n].endTone;

#if 0
			{
				bool test;
				// want to catch discrepancy, so having this asserts
				if ( !(test=jBandData->range.start == dsNegBandPlanPresentation.toneGroups[n].startTone) ) {
					fprintf(stderr, "%s: error: %u != %u\n", __FUNCTION__, jBandData->range.start, dsNegBandPlanPresentation.toneGroups[n].startTone);
					assert( test );
				}
				if ( !(test=jBandData->range.stop == dsNegBandPlanPresentation.toneGroups[n].endTone) ) {
					fprintf(stderr, "%s: error: %u != %u\n", __FUNCTION__, jBandData->range.stop, dsNegBandPlanPresentation.toneGroups[n].endTone);
					assert( test );
				}
			}
#endif

			jBandData->satn.valid = true;
			d = bandDataSATN[n];
			if ( (d==1023) || (dsNegBandPlanPresentation.toneGroups[n].startTone==0xFFFF) || (dsNegBandPlanPresentation.noOfToneGroups==0) )
				jBandData->satn.data = 0;//1023; // just pass it as is, on BASP side going to check for this
			else
				jBandData->satn.data = (double) d * 0.1;

			d = bandDataSNRM[n];
			if ( (d<-511) || (d>511) || (dsNegBandPlanPresentation.toneGroups[n].startTone==0xFFFF) || (dsNegBandPlanPresentation.noOfToneGroups==0) )
				jBandData->snrm = -31;//-512; // just pass it as is, on BASP side going to check for this
			else
				jBandData->snrm = (double) d * 0.1;

			jBandData->kl0.valid = true;
			if ( n < pAdslMib->xdslPhys.numKl0BandReported )
				jBandData->kl0.data = pAdslMib->xdslPhys.kl0PerBand[n];
			else
				jBandData->kl0.data = 0;//1023; // temporary "N/A" value, need to confirm which would be a good choice
		}
	}

	pmeta_parent->dfstate[TESTPARAMETERS_DFIDX_bandSize] = true;
	pmeta_parent->dfstate[TESTPARAMETERS_DFIDX_band] = true;

	return 0;
}

static
int datafill_testParameters(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	bool isRequested = false;
	datafill_meta_t *pmeta = NULL;
	lines_t *plines = (lines_t*)(pmeta_parent->cobj);
	testParameters_t *cobj = &plines->testParameters.data;
	bool updated = false;
	
	if(NULL==(pmeta = DFMCreate( TESTPARAMETERS_DFIDX_MAX ) ) )
		return 1;
	if(!DFMInitChild(pmeta, cobj, testParameters_dfnames, pmeta_parent, fieldIdx, true)) {
		DFMFreeChild(pmeta);
		return 1;
	}
	
	// testParameters field is marked OPTIONAL
	// we only want to do datafill if it was specifically requested
	isRequested
		// so either we specifically set it to be available
		= plines->testParameters.valid
		// or it is in the uri
		|| ( strstr(pmeta->pcommon->filter, pmeta->pcommon->uri->path)==pmeta->pcommon->filter); 

	if ( isRequested
		 && DFMCheckFilter(pmeta, pmeta->pcommon->uri->path, false) ) {
		unsigned int curFieldIdx;

		cobj->_bandSize = 0; // initializing this field just in case, so that it is set only when bandData processed

		for (curFieldIdx=0;curFieldIdx<pmeta->field_count;curFieldIdx++) {
			if (pmeta->dfstate[curFieldIdx]!=true) {
				switch(curFieldIdx) {
				case TESTPARAMETERS_DFIDX_band:
					if(!datafill_testParameters_bandData(pmeta, curFieldIdx))
						updated = true; // we found at least one field was filled
					break;
				case TESTPARAMETERS_DFIDX_dir:
					if(!datafill_testParameters_dirData(pmeta, curFieldIdx))
						updated = true; // we found at least one field was filled
					break;
				default:;
				}
			}
			BPTruncate(pmeta->pcommon->uri, pmeta->uri_length);
		}

		plines->testParameters.valid // making sure this field is enabled for JSON processing when we "detect" access based on "filter/acl"
			= pmeta_parent->dfstate[fieldIdx]
			= updated;
	}

	DFMFreeChild(pmeta);

	return !updated;
}

static
int datafill_afe(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	bool isRequested = false;
	lines_t *plines = (lines_t*)(pmeta_parent->cobj);
	afe_t *cobj = &plines->afe.data;
	bool updated = false;

	// No particular need to create meta object for this
	// just need to check whether filter/acl would allow access to this field
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, false))
		return 1; // reminder: uri in the parent will be restored by the parent itself
	
	// afe field is marked OPTIONAL
	// we only want to do datafill if it was specifically requested
	isRequested
		// so either we specifically set it to be available
		= plines->afe.valid
		// or it is in the uri 
		|| ( strstr(pmeta_parent->pcommon->filter, pmeta_parent->pcommon->uri->path)==pmeta_parent->pcommon->filter);

	if (isRequested) {

		adslMibInfo *pAdslMib = DFMGetAdslMib(pmeta_parent);
		
		cobj->afeId.data = pAdslMib->afeId[plines->number.data];
		cobj->afeId.valid = true;

		{
			static char LD[32];
			static char name[256];
			txtbuf_t tb;
			TBInit(&tb, false, false, sizeof(name), 0, name);

			PrintAFEIDLDToBuf(cobj->afeId.data, LD, sizeof(LD));
			cobj->ld = LD;

			tb.concatf(&tb,"0x%08x;", cobj->afeId.data);
			PrintAFEIDVerboseToBuf(cobj->afeId.data, name+tb.csLen, sizeof(name)-tb.csLen);
#ifdef SECONDARY_AFEID_FN
			{
				unsigned int afeid2 = pAdslMib->xdslSecondaryAfeId[plines->number.data];
				// WARNING: need to update tb->csLen to point to the end of the string
				tb.csLen = strlen(name);
				tb.concatf(&tb,";SECONDARY;0x%08x;", afeid2);
				PrintAFEIDVerboseToBuf(afeid2, name+tb.csLen, sizeof(name)-tb.csLen);
			}
#endif
			
			cobj->name = name;

		}
		
		plines->afe.valid = true; // just in case if this flag was not set and we access this field by explicit uri
		pmeta_parent->dfstate[fieldIdx] = true;
		updated = true;
	}

	return !updated;
}

static
int datafill_diagnostics_plcDetected(datafill_meta_t* pmeta_parent, int fieldIdx)
{
    lines_t *plines = (lines_t*)(pmeta_parent->parent->cobj);
    diagnostics_t *diagnostics = (diagnostics_t*)(pmeta_parent->cobj);

    // checking if the field requested
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, false))
		return 1; // reminder: uri in the parent will be restored by the parent itself

    {
        unsigned int lineId = plines->number.data;
        char oidStr[] = {kOidAdslPrivate, kOidAdslPrivPLC};

        ulong plcDetected = 0;
        long len = sizeof(plcDetected);
        if(BCMRET_SUCCESS!=xdslCtl_GetObjectValue(lineId, oidStr, sizeof(oidStr), (char*)&plcDetected, (long*)&len)) {
            PRINT_BAS_ERROR("Failed to read PLC value", BCMRET_INTERNAL_ERROR);
            return 1;
        }
        
        diagnostics->plcDetected.data = (plcDetected & 1)?true:false;
        diagnostics->plcDetected.valid = true;

        pmeta_parent->dfstate[fieldIdx] = true;
    }
    
    return 0;
}

static
int datafill_diagnostics_linkHealth(datafill_meta_t* pmeta_parent, int fieldIdx)
{
    lines_t *plines = (lines_t*)(pmeta_parent->parent->cobj);
    diagnostics_t *diagnostics = (diagnostics_t*)(pmeta_parent->cobj);

    // checking if the field requested
    // Note: linkHealth fills two fields, and if any of them are requested, both are returned
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, false))
		return 1; // reminder: uri in the parent will be restored by the parent itself

    {
        unsigned int lineId = plines->number.data;
        char oidStr[] = {kOidAdslPrivate, kOidAdslPrivLinkHealth};

        ulong linkHealthState = 0;
        long len = sizeof(linkHealthState);
        if(BCMRET_SUCCESS!=xdslCtl_GetObjectValue(lineId, oidStr, sizeof(oidStr), (char*)&linkHealthState, (long*)&len)) {
            PRINT_BAS_ERROR("Failed to read linkHealth value", BCMRET_INTERNAL_ERROR);
            return 1;
        }

        diagnostics->healthScore.data = (linkHealthState >> 8) & 0xFF;
        diagnostics->healthScore.valid = true;
        diagnostics->impairmentType.data = linkHealthState & 0xFF;
        diagnostics->impairmentType.valid = true;

        // marking that both fields where filled up
        pmeta_parent->dfstate[DIAGNOSTICS_DFIDX_healthScore]
            = pmeta_parent->dfstate[DIAGNOSTICS_DFIDX_impairmentType]
            = true;
    }
    
    return 0;
}

#ifndef MAX_NR_RFI_BANDS
#define MAX_NR_RFI_BANDS 32
#endif

static
int datafill_diagnostics_rfi(datafill_meta_t* pmeta_parent, int fieldIdx)
{
    lines_t *plines = (lines_t*)(pmeta_parent->parent->cobj);
    diagnostics_t *diagnostics = (diagnostics_t*)(pmeta_parent->cobj);
    
    unsigned int lineId = plines->number.data;
    char oidStr[] = {kOidAdslPrivate, 0};
    long len;
    int i;
    
    rfiBands_t *modelRfiBands = &(diagnostics->rfiBands.data);
    rfiPeaks_t *modelRfiPeaks = &(diagnostics->rfiPeaks.data);
    
    struct {
        uint8 numOfBands;
        uint8 numOfGaps;
        struct {
            unsigned short endTone;
            unsigned short startTone;
        } bands[MAX_NR_RFI_BANDS];
    } rfiBands;
    
    struct {
        short qlnSource;
        struct {
            short value;
            short tone;
        } peaks[MAX_NR_RFI_BANDS];
    } rfiPeaks;
    
	// checking if the field requested
	// Note: rfi fills two fields - rfiBands and rfiPeaks, and if any of them are requested, both are returned when applicable
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, false))
		return 1; // reminder: uri in the parent will be restored by the parent itself

    //////////////////////////////////////////////
    //      reading rfiBands (required field)
    //
    if (!pmeta_parent->dfstate[DIAGNOSTICS_DFIDX_rfiBands]) { // need this check to avoid double processing due to filter iteration ordering
        long dataBandCount;
        
        oidStr[1] = kOidAdslPrivLineMonRfiBands;
        len = sizeof(rfiBands);
        
        if((BCMRET_SUCCESS!=xdslCtl_GetObjectValue(lineId, oidStr, sizeof(oidStr), (char*)&rfiBands, (long*)&len))
           || (!len)) {
            PRINT_BAS_ERROR("Failed to read RFI bands", BCMRET_INTERNAL_ERROR);
            return 1;
        }
        
        dataBandCount = (len - (long)(2* sizeof(uint8))) >> 2; // counting returned bands based on len (note: each band is 4 bytes long)
        
        // paranoia check
        if (dataBandCount<0) {
            PRINT_BAS_ERROR("Invalid len returned by the driver reading rfi bands", BCMRET_INTERNAL_ERROR);
            return 1;
        }
        
        if(dataBandCount>32)
            dataBandCount = 32;
        
        modelRfiBands->numOfBands = rfiBands.numOfBands;
        modelRfiBands->numOfGaps = rfiBands.numOfGaps;
            
        modelRfiBands->_bandsSize = dataBandCount;
        if ((modelRfiBands->bands = (rfiBand_t*)malloc(dataBandCount*sizeof(rfiBand_t)))) {
            for (i=0;i<dataBandCount;i++) {
                rfiBand_t *currBand = &modelRfiBands->bands[i];
                currBand->endTone = DSL_SWAP16(rfiBands.bands[i].endTone);
                currBand->startTone = DSL_SWAP16(rfiBands.bands[i].startTone);
            }
        }
        else if (dataBandCount) {
            PRINT_BAS_ERROR("Failed to malloc RFI bands", BCMRET_INTERNAL_ERROR);
            return 1;
        }
        
        diagnostics->rfiBands.valid = true;
        pmeta_parent->dfstate[DIAGNOSTICS_DFIDX_rfiBands] = true;

        //////////////////////////////////////////////
        //      reading rfiPeaks
        //
        // note: rfiPeaks is dependant on rfiBands
        if (0< modelRfiBands->numOfBands) {
            long dataPeakCount;
            
            oidStr[1] = kOidAdslPrivLineMonRfiPeaks;
            len = sizeof(rfiPeaks);
            if((BCMRET_SUCCESS!=xdslCtl_GetObjectValue(lineId, oidStr, sizeof(oidStr), (char*)&rfiPeaks, (long*)&len))
               || (!len)) {
                PRINT_BAS_ERROR("Failed to read RFI peaks", BCMRET_INTERNAL_ERROR);
                return 1;
            }
            
            dataPeakCount = (len - (long)(sizeof(short))) >> 2; // counting returned peaks based on len (note: each band is 4 bytes long)

            // paranoia check
            if (dataPeakCount<0) {
                PRINT_BAS_ERROR("Invalid len returned by the driver reading rfi peaks", BCMRET_INTERNAL_ERROR);
                return 1;
            }

            if(dataPeakCount>32)
                dataPeakCount = 32;

            modelRfiPeaks->qlnSource = DSL_SWAP16(rfiPeaks.qlnSource);

            modelRfiPeaks->_peaksSize = dataPeakCount;
            if ((modelRfiPeaks->peaks = (rfiPeak_t*)malloc(dataPeakCount*sizeof(rfiPeak_t)))) {
                for (i=0;i<dataPeakCount;i++) {
                    rfiPeak_t *currPeak = &modelRfiPeaks->peaks[i];
                    currPeak->value = (int32_t)(short)DSL_SWAP16(rfiPeaks.peaks[i].value);
                    currPeak->tone = (int32_t)(short)DSL_SWAP16(rfiPeaks.peaks[i].tone);
                }
            }
            else if (dataPeakCount) {
                PRINT_BAS_ERROR("Failed to malloc RFI peaks", BCMRET_INTERNAL_ERROR);
                return 1;
            }

            diagnostics->rfiPeaks.valid = true;
            pmeta_parent->dfstate[DIAGNOSTICS_DFIDX_rfiPeaks] = true;
        }
    }

    return 0;
}

static
int datafill_diagnostics_chanDiscDsPsd(datafill_meta_t* pmeta_parent, int fieldIdx)
{
	lines_t *plines = (lines_t*)(pmeta_parent->parent->cobj);
	diagnostics_t *diagnostics = (diagnostics_t*)(pmeta_parent->cobj);

	// checking if the field requested
    // Note: mrefPsd fills the whole object
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, false))
		return 1; // reminder: uri in the parent will be restored by the parent itself

	{
		unsigned int i;
		mrefPsdDescriptor_t *cobjDsDescr = &diagnostics->chanDiscDsPsd.data;

		unsigned int lineId = plines->number.data;
		char oidStr[] = {kOidAdslPrivate, kOidAdslPrivGetChanDiscPsdInfo};

		DsMrefPsdDescriptor drvData;
		DsMrefPsdDescriptor *drvDsDescr = &drvData; // so i can copy-paste code from mrefPsd function
		long len = sizeof(drvData);
		if(BCMRET_SUCCESS!=xdslCtl_GetObjectValue(lineId, oidStr, sizeof(oidStr), (char*)&drvData, (long*)&len)) {
            PRINT_BAS_ERROR("Failed to read chanDiscDsPsd value", BCMRET_INTERNAL_ERROR);
            return 1;
        }

		cobjDsDescr->count = drvDsDescr->n;
		if(cobjDsDescr->count>( sizeof(cobjDsDescr->bp)/sizeof(mrefPsdBreakpoint_t) )) {
			PRINT_BAS_ERROR("Invalid mrefPsd(for chanDiscDsPsd) breakpoint count", BCMRET_INTERNAL_ERROR);
			cobjDsDescr->count = sizeof(cobjDsDescr->bp)/sizeof(mrefPsdBreakpoint_t);
		}
		for (i=0;i<cobjDsDescr->count;i++) {
			mrefPsdBreakpoint_t *cobjBp = &cobjDsDescr->bp[i];
			BreakPoint *drvBp = &drvDsDescr->bp[i];
			cobjBp->tone = drvBp->toneIndex;
			cobjBp->psd = drvBp->psd;
		}

		diagnostics->chanDiscDsPsd.valid
			= pmeta_parent->dfstate[fieldIdx]
			= true;
	}
	
	return 0;
}

static
int datafill_diagnostics_mrefPsd(datafill_meta_t* pmeta_parent, int fieldIdx)
{
	lines_t *plines = (lines_t*)(pmeta_parent->parent->cobj);
	diagnostics_t *diagnostics = (diagnostics_t*)(pmeta_parent->cobj);

	// checking if the field requested
    // Note: mrefPsd fills the whole object
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, false))
		return 1; // reminder: uri in the parent will be restored by the parent itself

	{
		unsigned int i;
		mrefPsd_t *cobj = &diagnostics->mrefPsd.data;
		
		unsigned int lineId = plines->number.data;
		char oidStr[] = {kOidAdslPrivate, kOidAdslPrivGetMrefPsdInfo};

		MrefPsd drvData;
		long len = sizeof(drvData);
		if(BCMRET_SUCCESS!=xdslCtl_GetObjectValue(lineId, oidStr, sizeof(oidStr), (char*)&drvData, (long*)&len)) {
            PRINT_BAS_ERROR("Failed to read mrefPsd value", BCMRET_INTERNAL_ERROR);
            return 1;
        }

		//// us descriptor
		mrefPsdDescriptor_t *cobjUsDescr = &cobj->us;
		UsMrefPsdDescriptor *drvUsDescr = &drvData.usDescriptor;
		cobjUsDescr->count = drvUsDescr->n;
		if(cobjUsDescr->count>( sizeof(cobjUsDescr->bp)/sizeof(mrefPsdBreakpoint_t) )) {
			PRINT_BAS_ERROR("Invalid mrefPsd breakpoint count", BCMRET_INTERNAL_ERROR);
			cobjUsDescr->count = sizeof(cobjUsDescr->bp)/sizeof(mrefPsdBreakpoint_t);
		}
		for (i=0;i<cobjUsDescr->count;i++) {
			mrefPsdBreakpoint_t *cobjBp = &cobjUsDescr->bp[i];
			BreakPoint *drvBp = &drvUsDescr->bp[i];
			cobjBp->tone = drvBp->toneIndex;
			cobjBp->psd = drvBp->psd;
		}
		
		//// ds descriptor
		mrefPsdDescriptor_t *cobjDsDescr = &cobj->ds;
		DsMrefPsdDescriptor *drvDsDescr = &drvData.dsDescriptor;
		cobjDsDescr->count = drvDsDescr->n;
		if(cobjDsDescr->count>( sizeof(cobjDsDescr->bp)/sizeof(mrefPsdBreakpoint_t) )) {
			PRINT_BAS_ERROR("Invalid mrefPsd breakpoint count", BCMRET_INTERNAL_ERROR);
			cobjDsDescr->count = sizeof(cobjDsDescr->bp)/sizeof(mrefPsdBreakpoint_t);
		}
		for (i=0;i<cobjDsDescr->count;i++) {
			mrefPsdBreakpoint_t *cobjBp = &cobjDsDescr->bp[i];
			BreakPoint *drvBp = &drvDsDescr->bp[i];
			cobjBp->tone = drvBp->toneIndex;
			cobjBp->psd = drvBp->psd;
		}

		diagnostics->mrefPsd.valid
			= pmeta_parent->dfstate[fieldIdx]
			= true;
	}

	return 0;
}

static
int datafill_diagnostics_bytestream(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
	lines_t *plines = (lines_t*)(pmeta_parent->parent->cobj);
	diagnostics_t *diagnostics = (diagnostics_t*)(pmeta_parent->cobj);

	// checking if the field requested
    // Note: mrefPsd fills the whole object
	BPAdd(pmeta_parent->pcommon->uri, pmeta_parent->field_names[fieldIdx]);
	if (! DFMCheckFilter(pmeta_parent, pmeta_parent->pcommon->uri->path, false))
		return 1; // reminder: uri in the parent will be restored by the parent itself

	{
		tonedata_t* pByteStream = NULL;
		bool *pByteStreamValid = NULL;
		unsigned int bufIdx = TONEDATABUF_IDX_MAX;
		switch(fieldIdx) {
		case DIAGNOSTICS_DFIDX_g994RcvCLMsg:
			pByteStreamValid = &diagnostics->g994RcvCLMsg.valid;
			pByteStream = (tonedata_t*)&diagnostics->g994RcvCLMsg.data;
			bufIdx = TONEDATABUF_IDX_G994RCVCL;
			break;
		case DIAGNOSTICS_DFIDX_agc:
			pByteStreamValid = &diagnostics->agc.valid;
			pByteStream = (tonedata_t*)&diagnostics->agc.data;
			bufIdx = TONEDATABUF_IDX_AGC;
			break;
		case DIAGNOSTICS_DFIDX_msgRta:
			pByteStreamValid = &diagnostics->msgRta.valid;
			pByteStream = (tonedata_t*)&diagnostics->msgRta.data;
			bufIdx = TONEDATABUF_IDX_MSGRTA;
			break;
		default:
			return 1;
		}

		*pByteStreamValid = false; // mark valid on successfull datafill
		
		if ( BCMRET_SUCCESS!=xdsldrv_GetToneData(pmeta_parent, pByteStream, bufIdx, plines->number.data, false)) {
			return 1;
		}
		
		*pByteStreamValid = true;
		
		pmeta_parent->dfstate[fieldIdx] = true;
	}

	return 0;
}

static
int datafill_diagnostics(datafill_meta_t* pmeta_parent, unsigned int fieldIdx)
{
    bool isRequested = false;
    datafill_meta_t *pmeta = NULL;
	lines_t *plines = (lines_t*)(pmeta_parent->cobj);
	diagnostics_t *cobj = &plines->diagnostics.data;
	bool updated = false;

    if(NULL==(pmeta = DFMCreate( DIAGNOSTICS_DFIDX_MAX ) ) )
		return 1;
	if(!DFMInitChild(pmeta, cobj, diagnostics_dfnames, pmeta_parent, fieldIdx, true)) {
		DFMFreeChild(pmeta);
		return 1;
	}

    // diagnostics field is marked OPTIONAL
	// we only want to do datafill if it was specifically requested
	isRequested
		// so either we specifically set it to be available
		= plines->diagnostics.valid
		// or it is in the uri
		|| ( strstr(pmeta->pcommon->filter, pmeta->pcommon->uri->path)==pmeta->pcommon->filter);

	if ( isRequested
         && DFMCheckFilter(pmeta, pmeta->pcommon->uri->path, false) ) {
		unsigned int curFieldIdx;
		for (curFieldIdx=0;curFieldIdx<pmeta->field_count;curFieldIdx++) {
			if (pmeta->dfstate[curFieldIdx]!=true) {
				switch(curFieldIdx) {
				case DIAGNOSTICS_DFIDX_plcDetected:
					if (!datafill_diagnostics_plcDetected(pmeta, curFieldIdx))
						updated = true; // we found at least one field was filled
					break;
				case DIAGNOSTICS_DFIDX_healthScore:
				case DIAGNOSTICS_DFIDX_impairmentType:
					if (!datafill_diagnostics_linkHealth(pmeta, curFieldIdx))
						updated = true; // we found at least one field was filled
					break;
				case DIAGNOSTICS_DFIDX_rfiBands:
				case DIAGNOSTICS_DFIDX_rfiPeaks:
					if (!datafill_diagnostics_rfi(pmeta, curFieldIdx))
						updated = true; // we found at least one field was filled
					break;
				case DIAGNOSTICS_DFIDX_mrefPsd:
					if (!datafill_diagnostics_mrefPsd(pmeta, curFieldIdx))
						updated = true; // we found at least one field was filled
					break;
				case DIAGNOSTICS_DFIDX_chanDiscDsPsd:
					if (!datafill_diagnostics_chanDiscDsPsd(pmeta, curFieldIdx))
						updated = true; // we found at least one field was filled
					break;
				case DIAGNOSTICS_DFIDX_g994RcvCLMsg:
				case DIAGNOSTICS_DFIDX_agc:
				case DIAGNOSTICS_DFIDX_msgRta:
					if (!datafill_diagnostics_bytestream(pmeta, curFieldIdx))
						updated = true;
					break;
				default:;
				}
			}
			BPTruncate(pmeta->pcommon->uri, pmeta->uri_length);
		}

		plines->diagnostics.valid // making sure this field is enabled for JSON processing when we "detect" access based on "filter/acl"
			= pmeta_parent->dfstate[fieldIdx]
			= updated;
	}

	DFMFreeChild(pmeta);
	
	return !updated;
}

int datafill_lines(lines_t* cobj
				   ,datafill_meta_t* pmeta_parent
				   ,unsigned int metaFieldIdx
				   ,unsigned int lineIdx)
{
	datafill_meta_t *pmeta = NULL;
	bool updated = false;
	
	if(NULL==(pmeta = DFMCreate( LINES_DFIDX_MAX )))
		return 1;
	if(!DFMInitChild(pmeta, cobj, lines_dfnames, pmeta_parent, metaFieldIdx, true)) {
		DFMFreeChild(pmeta);
		return 1;
	}
	
	if ( DFMCheckFilter(pmeta, pmeta->pcommon->uri->path, false) ) {
		unsigned int curFieldIdx;

		// setting lineNumber always regardless of the filter
		cobj->number.valid = true; // making it always available
		cobj->number.data = lineIdx;
		pmeta->dfstate[LINES_DFIDX_lineNumber] = true;
		updated = true; // WARNING: because of this field we are ALWAYS report updated, so need to figure out how to pass
                        // error from undelying functions for other fields - especially if error is due to failed data fetch from the driver
		                // And probably need to fill in the default values in case data fetch failure
		
		for (curFieldIdx=0;curFieldIdx<pmeta->field_count;curFieldIdx++) {
			if (pmeta->dfstate[curFieldIdx]!=true) {
				switch(curFieldIdx) {
				case LINES_DFIDX_lineState: 
					if(!datafill_lineState(pmeta, curFieldIdx))
						updated = true;
					break;
				case LINES_DFIDX_framing: 
					if(!datafill_framing(pmeta, curFieldIdx))
						updated = true;
					break;
				case LINES_DFIDX_inventory: 
					if(!datafill_inventory(pmeta, curFieldIdx))
						updated = true;
					break;
				case LINES_DFIDX_atmIndicators: 
					if(!datafill_atmIndicators(pmeta, curFieldIdx))
						updated = true;
					break;
				case LINES_DFIDX_atmCounters: 
					if(!datafill_atmCounters(pmeta, curFieldIdx))
						updated = true;
					break;
				case LINES_DFIDX_lineCounters: 
					if(!datafill_lineCounters(pmeta, curFieldIdx))
						updated = true;
					break;
				case LINES_DFIDX_failIndicators: 
					if(!datafill_failIndicators(pmeta, curFieldIdx))
						updated = true;
					break;
				case LINES_DFIDX_intervalCounters: 
					if(!datafill_intervalCounters(pmeta, curFieldIdx))
						updated = true;
					break;
				case LINES_DFIDX_testParameters:
					if(!datafill_testParameters(pmeta, curFieldIdx))
						updated = true;
					break;
				case LINES_DFIDX_afe:
					if(!datafill_afe(pmeta, curFieldIdx))
						updated = true;
					break;
				case LINES_DFIDX_diagnostics:
					if(!datafill_diagnostics(pmeta, curFieldIdx))
						updated = true;
					break;
				default:;
				}
			}
			BPTruncate(pmeta->pcommon->uri, pmeta->uri_length);
		}
		pmeta_parent->dfstate[metaFieldIdx] = updated;
    }

	DFMFreeChild(pmeta);
	
	return !updated;
}
