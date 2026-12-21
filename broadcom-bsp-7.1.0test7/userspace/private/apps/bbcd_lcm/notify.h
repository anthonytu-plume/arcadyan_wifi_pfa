/***********************************************************************
 *
 *  Copyright (c) 2023  Broadcom Corporation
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

#ifndef __HEADER_NOTIFY__
#define __HEADER_NOTIFY__

#include "cms_linklist.h"

#define NOTIFY_ACTIVE        1
#define NOTIFY_INACTIVE   0

#define NOTIFY_BUF_LIMIT  (8)

typedef struct _Notify
{
   unsigned char *buf;  /*Reply to the client: header + payload if any*/
   int buf_len;
}Notify;

typedef struct _BBCNotify
{
   LIST_TYPE list;
   unsigned int buf_depth;
   int client_id;
   unsigned char target;
   int status;
}BBCNotify;

/*Register notify
* Parammeter:
*  @request(IN): pointer of request
* return: handle of notify
*/
int notify_register(void *request);

/*Register notify
* Parammeter:
*  @request(IN): pointer of request
* return: handle of notify
*/
int notify_unregister(int handle);

/*Set notify
* Parammeter:
*  @handle(IN): handle of notify. this value is returned by notify_register
*  @buf(IN): buffer to hold notification content
*  @len(IN): buffer length
*  @type(IN): type of content: binary or text
* return: 0: OK; -1: failed due to remote disconnection, etc. if failed, the target should stop the nofity task.
*/
int notify_set(int handle, unsigned char *buf, int len, int type);

/*Set notify
* Parammeter:
*  @bbcNotify(IN): pointer of structure of BBCNotify
* return: buffer of notify
*/
Notify* notify_get(BBCNotify *bbcNotify);

void notify_free_entry(Notify*notify);

void notify_free_all(BBCNotify *bbcNotify);

int notify_left(BBCNotify *bbcNotify);
/*Check if registered notifier is valid or not
* Parammeter:
*  @handle(IN): handle of previous notify.
*  @request(IN): current request
* return: 0: still valid; -1: invalid
*/
int notify_valid_check(int handle, void *request);

#endif
