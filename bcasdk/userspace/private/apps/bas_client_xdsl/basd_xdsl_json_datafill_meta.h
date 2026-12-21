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

#ifndef __BASD_XDSL_JSON_DATAFILL_META_H__
#define __BASD_XDSL_JSON_DATAFILL_META_H__

#include <stdbool.h>

#include "datafill_meta_field_names.h"
#include "basic_path.h"

enum {
    SPIDX_ADSLMIB =0
    ,SPIDX_TONEDATABUFFS
    ,SPIDX_PATHOBJ
    ,SPIDX_BASROOTOBJ
    ,SPIDX_MAX
};

typedef struct scratchpad_t {
    void* data;
    void (*delete)(void*);
    bool no_cleanup;
} scratchpad_t;

typedef struct datafill_meta_t {
	bool isHeap; // just in case
	///////////////////////////
	// shared fields - i.e. these pointers are common for all parents and children nodes for the whole current tree
	struct {
		const char* filter;
		const char* acl;
        basic_path_t* uri;
        scratchpad_t* scratchpads; // warning: atm a "child" meta object cannot have its own scratchpads, so this field is ALWAYS "shared"
	} common, *pcommon;

	///////////////////////////
	// private fields - i.e. should be modified only by current node or current child
	struct datafill_meta_t *parent;	
	const char* jname; // json name for the object pointed by cobj
	void *cobj;        // c object with data which gets converted to json
	
	// uri_length
	// uri is "shared" between parents and childer and could be modified by children (expanding the path)
	// so we need a way to get back the original uri
	unsigned int uri_length;
	
	unsigned int field_count;
	const char** field_names;
	
	bool *dfstate; // datafill state - filled or not filled. Each field for the current node has its own state field in this array
} datafill_meta_t;

datafill_meta_t* DFMCreate(unsigned int field_count);
bool DFMInitChild(datafill_meta_t *child, void* cobj, const char** field_names, datafill_meta_t *parent, unsigned int childIdx, bool useParentCommon);
bool DFMFreeChild(datafill_meta_t *child);

// some common scratchpad functions
struct _adslMibInfo; // fw decl
struct _adslMibInfo* DFMGetAdslMib(datafill_meta_t* m);
bool DFMCheckFilter(datafill_meta_t* m, const char* uri, bool strict);

#endif
