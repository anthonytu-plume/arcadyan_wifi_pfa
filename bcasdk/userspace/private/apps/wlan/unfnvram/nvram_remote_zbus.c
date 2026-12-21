/***********************************************************************
 *
 *  Copyright (c) 2026  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2026:proprietary:standard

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

/*
 * Concrete remote NVRAM transport for BDK builds (zbus-based).
 *
 * This file is only compiled when BUILD_DISTRIBUTED_MDM is set and
 * BUILD_RDKWIFI is not.  It self-registers with the abstract
 * nvram_remote layer via __attribute__((constructor)).
 */

#include "nvram_remote.h"
#include "nvram_zbus_out.h"
#include "cms_mdm.h"
#include "bcm_retcodes.h"
#include "bcm_ulog.h"

static int zbus_need_remote(void)
{
	if (cmsMdm_isInitialized() == TRUE)
	{
		if (cmsMdm_isBdkWifi() == FALSE)
			return 1;
	}
	return 0;
}

static int zbus_get(const char *name, char *value, size_t size)
{
	BcmRet bret = nvram_zbus_out_get(name, value, size);
	bcmuLog_notice("nvram_zbus_out_get %s, ret=%d", name, bret);
	return (bret == BCMRET_SUCCESS) ? 0 : -1;
}

static int zbus_set(const char *name, const char *value)
{
	BcmRet bret = nvram_zbus_out_set(name, value);
	bcmuLog_notice("nvram_zbus_out_set %s, ret=%d", name, bret);
	return (bret == BCMRET_SUCCESS) ? 0 : -1;
}

static int zbus_unset(const char *name)
{
	BcmRet bret = nvram_zbus_out_unset(name);
	bcmuLog_notice("nvram_zbus_out_unset %s, ret=%d", name, bret);
	return (bret == BCMRET_SUCCESS) ? 0 : -1;
}

static int zbus_commit(void)
{
	BcmRet bret = nvram_zbus_out_commit();
	bcmuLog_notice("nvram_zbus_out_commit ret=%d", bret);
	return (bret == BCMRET_SUCCESS) ? 0 : -1;
}

static const NvramRemoteOps zbus_remote_ops = {
	.need_remote = zbus_need_remote,
	.get         = zbus_get,
	.set         = zbus_set,
	.unset       = zbus_unset,
	.commit      = zbus_commit,
};

void __attribute__ ((constructor))
_nvram_remote_zbus_init(void)
{
	nvram_remote_register(&zbus_remote_ops);
}
