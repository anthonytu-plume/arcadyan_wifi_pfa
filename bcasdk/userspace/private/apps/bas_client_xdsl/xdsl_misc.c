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

#include "xdsl_misc.h"

#include <stdarg.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

void TBClear(txtbuf_t *ptbObj, bool zeroOut);
unsigned int TBConcatf(txtbuf_t *ptbObj, const char *fmt, ...);


bool TBInit(txtbuf_t *ptbObj, bool isTBMalloc, bool isBufMalloc, unsigned int bufSize, unsigned int csLen, char* buf)
{
	if ( !ptbObj || !buf || (bufSize==0))
		return false;
	ptbObj->isTBMalloc = isTBMalloc;
	ptbObj->isBufMalloc = isBufMalloc;
	ptbObj->bufSize = bufSize;
	ptbObj->csLen = (csLen<bufSize)?csLen:(bufSize-1);
	ptbObj->buf = buf;

	ptbObj->clear = TBClear;
	ptbObj->concatf = TBConcatf;

	ptbObj->buf[ptbObj->csLen] = '\0';
	
	return true;
}

void TBFree(txtbuf_t *ptbObj)
{
	if (!ptbObj)
		return;
	if (ptbObj->buf && ptbObj->isBufMalloc)
		free(ptbObj);
	if (ptbObj->isTBMalloc)
		free(ptbObj);
}

void TBClear(txtbuf_t *ptbObj, bool zeroOut) 
{
	if (ptbObj) {
		ptbObj->csLen = 0;
		ptbObj->buf[0] = '\0';
		if (zeroOut)
			memset(ptbObj->buf, 0, ptbObj->bufSize);
	}
}

unsigned int TBConcatf(txtbuf_t *ptbObj, const char *fmt, ...)
{
	va_list ap;
	int len = 0;

	va_start(ap, fmt);

	if (ptbObj) {
		len = (int)(ptbObj->bufSize - ptbObj->csLen);
		if (len > 1) {
			int printlen = vsnprintf(&ptbObj->buf[ptbObj->csLen], len, fmt, ap);
			if ( 0 < printlen ) {
				len = (printlen<len)?printlen:(len-1);
				ptbObj->csLen += len;
				ptbObj->buf[ptbObj->csLen] = '\0';
			}
			else
				len = 0;// setting return value to indicate nothing was updated
		}
		else
			len = 0;// setting return value to indicate nothing was updated
	}

	va_end(ap);

	return len;
}


