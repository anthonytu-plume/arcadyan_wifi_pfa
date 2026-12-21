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

#include "basd_xdsl_json_datafill_meta.h"

#include <stdlib.h>
#include <string.h>

#include "AdslMibDef.h"

#include "bas.h"
#include "bas_defines.h"

//#define PARANOID_FREE

datafill_meta_t* DFMCreate(unsigned int field_count)
{
	datafill_meta_t* m = NULL;

	unsigned int objsize = sizeof(datafill_meta_t);
	unsigned int instsize = objsize+ (field_count*sizeof(bool));
	
	if ( NULL == (m = (datafill_meta_t*)calloc(1, instsize)) )
		return NULL;

    // note: not setting m->pcommon here so that if this is a "child" instance, it can set it properly itself
    
	m->isHeap = true;
	m->field_count = field_count;
	m->dfstate = (bool*)(m+1);

	return m;
}


bool DFMInitChild(datafill_meta_t *child
				  , void* cobj
				  , const char** field_names
				  , datafill_meta_t *parent
				  , unsigned int childIdx
				  , bool useParentCommon)
{
	bool ret = true;
	if ( (!child) || (!parent) || (childIdx >= parent->field_count) ) {
		return false;
	}

	child->pcommon = parent->pcommon;
	if (child->pcommon == NULL) // just in case
		child->pcommon = &parent->common;
	
	if ( !useParentCommon ) {
		// we do not want sharing "common" fields with parent
		// so we allocate them for child, but we still require parent's common to copy them from.
		// important: atm, child->pcommon should point to parent's common whatever it is
		unsigned int bsize;
		char * tmp;

		if (child->pcommon->filter) {
			bsize = strlen(child->pcommon->filter)+1;
			child->common.filter = NULL;
			if ((tmp = (char*)malloc(bsize)) ) {
				memcpy(tmp, child->pcommon->filter, bsize);
				child->common.filter = tmp;
			}
			else
				ret = false;
		}
		else
			child->common.filter = NULL;

		if (child->pcommon->acl) {
			bsize = strlen(child->pcommon->acl)+1;
			child->common.acl = NULL;
			if ((tmp = (char*)malloc(bsize) )) {
				memcpy(tmp, child->pcommon->acl, bsize);
				child->common.acl = tmp;
			}
			else
				ret = false;
		}
		else
			child->common.filter = NULL;

		if (NULL==(child->common.uri = BPClone(child->pcommon->uri)) )
			ret = false;

        // warning: atm a "child" meta object cannot have its own scratchpads, so this field is ALWAYS "common"
        // so, only "top" meta should free up this memory
		child->common.scratchpads = child->pcommon->scratchpads;
		
		child->pcommon = &child->common;
	}

	child->parent = parent;
	child->jname = parent->field_names[childIdx];
	child->cobj = cobj;

	if ( useParentCommon || child->pcommon->uri ) { // if we do not use "sharing", need to chekc if path clone worked
		BPAdd( child->pcommon->uri, child->jname ); // REMINDER: uri could be "shared", so need to restore it after done processing child
		child->uri_length = child->pcommon->uri->pathLen;
	}
	
	child->field_names = field_names;
	
	// clearing dfstate flags
	memset(child->dfstate, 0, child->field_count * (sizeof(bool)) );
	
	return ret;
}

bool DFMFreeChild(datafill_meta_t *child)
{
	if (child && child->isHeap) {
		if (NULL==child->pcommon)
			child->pcommon = &child->common;

		if (child->parent
			&& (child->parent->pcommon != child->pcommon)
			&& (&child->parent->common != child->pcommon) ) {
			// at this point pretty sure fields in common belong with this child, ok to free
			if ( child->pcommon->filter ) {
#ifdef PARANOID_FREE
				memset((void*)child->pcommon->filter, 0, strlen(child->pcommon->filter)+1);
#endif
				free ((void*)child->pcommon->filter);
			}
			if ( child->pcommon->acl ) {
#ifdef PARANOID_FREE
				memset((void*)child->pcommon->acl, 0, strlen(child->pcommon->acl)+1);
#endif
				free ((void*)child->pcommon->acl);
			}
			BPFree(child->pcommon->uri);
		}
#ifdef PARANOID_FREE
		memset( child, 0, sizeof(datafill_meta_t) + (child->field_count*sizeof(bool)) );
#endif
		free(child);
		return true;
	}
	return false;
}

struct _adslMibInfo* DFMGetAdslMib(datafill_meta_t* m) {
    scratchpad_t* s;
    if ( (NULL==m) || (NULL==m->pcommon->scratchpads) )
        return NULL;
    s = m->pcommon->scratchpads;
    s = s+SPIDX_ADSLMIB;
    if (NULL==s->data) {
        s->data = malloc(sizeof(adslMibInfo));
        s->delete = NULL; // free() will be used
    }
    return (adslMibInfo*)s->data;
}

bool DFMCheckFilter(datafill_meta_t* m, const char* uri, bool strict) {
    scratchpad_t* s;
    BAS_ObjectHandle root;
    if (!m || !uri)
        return false;

    s = m->pcommon->scratchpads;
    s = s+SPIDX_BASROOTOBJ;

    root = s->data;
    if (NULL==root) {
        PRINT_BAS_ERROR("missing root object",-1);
        return false;
    }

    return BAS_Object_CheckFilter(root, uri, strict);
}
