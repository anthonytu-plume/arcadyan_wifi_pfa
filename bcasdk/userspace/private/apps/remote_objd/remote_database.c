/***********************************************************************
 *
 *
<:copyright-BRCM:2019:proprietary:standard

   Copyright (c) 2019 Broadcom
   All Rights Reserved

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

#include <stdio.h>
#include <errno.h>

#include "cms_util.h"
#include "bcm_ulog.h"
#include "remote_zbus.h"
#include "remote_database.h"
#include "sys_directory_ns.h"
#include "bcm_zbus_intf.h"

BcmRet database_init(const char *compName)
{
#define MAX_CONNECTION_RETRY 3
    char *strDB = NULL;
    UINT32 flags = 0;
    BcmRet ret;
    int retry = 0;

    while (retry < MAX_CONNECTION_RETRY)
    {
        ret = zbus_out_subscribeNamespaces(compName, EID_REMOTE_OBJD, flags, &strDB);
        if (ret == BCMRET_SUCCESS)
        {
            break;
        }
        else
        {
            retry++;
            bcmuLog_error("Retrying to subscribe to namespaces! retry=%d", retry);
            sleep(1);
        }
    }

    if (ret == BCMRET_SUCCESS)
    {
        bcmuLog_notice("strDB=%s", strDB);
        sysdir_ns_init(strDB, compName);
    }
    else
    {
        bcmuLog_error("Failed to subscribe to namespaces! ret=%d", ret);
    }
    cmsMem_free(strDB);

    return ret;
}

BcmRet database_refresh()
{
    char *strDB = NULL;
    BcmRet ret;

    ret = zbus_out_getNamespaces("", &strDB);
    if (ret == BCMRET_SUCCESS)
    {
        bcmuLog_notice("strDB=%s", strDB);
        sysdir_ns_close();
        sysdir_ns_init(strDB, NULL);
    }
    cmsMem_free(strDB);
    return ret;
}

BcmRet database_close()
{
    return sysdir_ns_close();
}
