/***********************************************************************
 *
 *  Copyright (c) 2018  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:standard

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

#include <string.h>
#include <stdio.h>
#include <assert.h>
#include "os_defs.h"
#include "nvc.h"

int main()
{
    json_object *jlist = json_object_new_object();
    char *p;
    char *serialized;
    UBOOL8 exist;

    /* Test append */
    nvc_list_update_from_jlist(jlist, "chestnut", "jason");
    nvc_list_update_from_jlist(jlist, "eagle", "bird");
    nvc_list_update_from_jlist(jlist, "rice", "pudding");
    nvc_list_update_from_jlist(jlist, "chocolate", "black");

    serialized = nvc_list_object_to_string(jlist);
    printf("After append: %s\n", serialized);
    free(serialized);

    /* Test search */
    p = nvc_list_get_from_jlist(jlist, "rice", &exist);
    if (p == NULL || 0 != strcmp(p, "pudding"))
    {
        printf("Test Failed: Searching returned unexpecetd string: %s\n", p);
        free(p);
        exit(0);
    }
    else
    {
        printf("Searching for \"rice\" returned expecetd string: %s\n", p);
    }
    free(p);

    /* Test replace */
    nvc_list_update_from_jlist(jlist, "eagle", "feather");
    serialized = nvc_list_object_to_string(jlist);
    printf("After replacing: %s\n", serialized);
    free(serialized);

    p = nvc_list_get_from_jlist(jlist, "eagle", &exist);
    if (p == NULL || 0 != strcmp(p, "feather"))
    {
        printf("Test Failed: Searching returned unexpecetd string: %s\n", p);
        free(p);
        exit(0);
    }
    free(p);

    /* Test delete */
    nvc_list_delete_from_jlist(jlist, "eagle");
    p = nvc_list_get_from_jlist(jlist, "eagle", &exist);
    if (exist)
    {
        printf("Test Failed: Deleting operation failed.");
        exit(0);
    }
    else
    {
        serialized = nvc_list_object_to_string(jlist);
        printf("After deleting \"eagle\": %s\n", serialized);
        free(serialized);
    }
    if (p != NULL)
    {
        free(p);
    }

    json_object_put(jlist);

    printf("Test Passed!\n");
}
