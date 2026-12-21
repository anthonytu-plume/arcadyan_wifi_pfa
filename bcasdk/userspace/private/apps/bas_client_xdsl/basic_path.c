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

#include "basic_path.h"

#include <stdlib.h>
#include <string.h>

#define PARANOID_FREE

basic_path_t* BPCreate(unsigned int maxlen)
{
	basic_path_t* pBp = NULL;

	unsigned int objsize = sizeof(basic_path_t);
	
    pBp = (basic_path_t*)calloc(1, objsize + (maxlen+1));

	if(pBp) {
		pBp->pathLenMax = maxlen;
		pBp->path = (char*)(pBp+1);//((char*)pBp)+objsize;
	}
	
	return pBp;
}

void BPFree(basic_path_t* obj) {
	if(obj) {
#ifdef PARANOID_FREE
		memset(obj, 0, sizeof(basic_path_t) + (obj->pathLenMax+1));
#endif
		free(obj);
	}
}

basic_path_t* BPClone(basic_path_t* src)
{
	basic_path_t* pBp = NULL;

	unsigned int objsize = sizeof(basic_path_t);

	if ( src && (pBp=(basic_path_t*)malloc(objsize + (src->pathLenMax+1))) ) {
		char* tmp = (char*)(pBp+1);
		memcpy(pBp, src, objsize + (src->pathLenMax+1));
		pBp->path = tmp;
	}
	
	return pBp;
}

void BPClear(basic_path_t* pBp)
{
	pBp->pathLen = 0;
	pBp->path[pBp->pathLen] = '\0';
}

bool BPSet(basic_path_t* pBp, const char* p)
{
	pBp->pathLen = strlen(p);
	if (pBp->pathLen >= pBp->pathLenMax)
	{
		pBp->pathLen = 0;
		pBp->path[pBp->pathLen] = '\0';
		return false;
	}
	memcpy(pBp->path, p, pBp->pathLen);
	pBp->path[pBp->pathLen] = '\0';
	return true;
}

bool BPAdd(basic_path_t* pBp, const char* childName)
{
	unsigned int childNameLen = strlen(childName);

	if ((pBp->pathLen+childNameLen+1)>=pBp->pathLenMax) { // being paranoid, i.e. +1 is for '/' char if it's needed
		return false;
	}

	if ( pBp->pathLen && (pBp->path[pBp->pathLen-1] != '/') )
		pBp->path[pBp->pathLen++] = '/'; // at this point cstring might be broken
	
	memcpy(&pBp->path[pBp->pathLen], childName, childNameLen);
	pBp->pathLen += childNameLen;
	pBp->path[pBp->pathLen] = '\0';
	
	return true;
}

bool BPTruncate(basic_path_t* pBp, unsigned int len)
{
	if ((!pBp) || (len>pBp->pathLen))
		return false;
	pBp->path[len] = '\0';
	pBp->pathLen = len;
	return true;
}

