/***********************************************************************
 *
 *  Copyright (c) 2023  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:standard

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

#include "wbd.h"

short i5_controller_port __attribute__ ((weak)) = -1;

/* Base 64 Encoding */
char* wbd_dataelms_utils_base64_enc(const char *p, size_t in_len, size_t *out_len)
{
	int i = 0;
	char *b64_ptr = wbd_base64_url_enc(p, in_len, out_len);

	if (b64_ptr == NULL) {
		return NULL;
	}

	/* Since wbd implements Base64 "URL" encoding, need to manually convert
	 * the character '-' and '_' in the encoded string to the character '+'
	 * and '/' respectively in order to fulfil the normal Base64 encoding.
	 */
	while (b64_ptr[i] != '\0')
	{
		if (b64_ptr[i] == '-')
		{
		    b64_ptr[i] = '+';
		}
		else if (b64_ptr[i] == '_')
		{
		    b64_ptr[i] = '/';
		}
		i++;
	}

	return b64_ptr;
}

/* Returns current local time in RFC3339 YYYY-MM-DDTHH:MM:SS.XXXXXXZ format. */
void wbd_dataelms_utils_get_curr_timestamp(char* buf, int size)
{
	struct timeval tv;
	struct tm *tm_info;
	int len = 0;

	if (buf)
	{
		bzero((void*)buf, size);
		gettimeofday(&tv, NULL);
		tm_info = localtime(&(tv.tv_sec));
		len = strftime(buf, size, "%Y-%m-%dT%H:%M:%S", tm_info);
		if (len < size)
			snprintf(buf+len, size-len, ".%06ldZ", tv.tv_usec);
	}
	return;
}
