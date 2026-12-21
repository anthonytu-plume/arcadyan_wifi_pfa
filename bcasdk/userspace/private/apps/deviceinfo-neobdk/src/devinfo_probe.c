/***********************************************************************
 *
 *
<:copyright-BRCM:2026:proprietary:standard

   Copyright (c) 2026 Broadcom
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

/****************************************************************************
 * Native probes for Device.DeviceInfo aligned with stl2_devinfo.c logic.
 ****************************************************************************/
#include <stdio.h>
#include <string.h>

#include "cms.h"
#include "cms_boardioctl.h"
#include "bcm_boardutils.h"
#include "bcm_flashutil.h"
#include "bcm_retcodes.h"
#include "sysutil.h"

#include "cms_version.h"

#ifndef CMS_RELEASE_VERSION
#define CMS_RELEASE_VERSION "unknown"
#endif

/* Linked from build_timestamp.o in full image; weak fallback for link tests */
char *build_timestamp __attribute__((weak))=NULL;

#include "devinfo_probe.h"

int devinfo_probe_additional_hardware_version(char *buf, size_t len)
{
	char boardId[64] = { 0 };
	char finalString[128] = { 0 };
	CmsRet ret;

	if (len == 0)
		return -1;

	ret = devCtl_boardIoctl(BOARD_IOCTL_GET_ID, 0, boardId, sizeof(boardId), 0, NULL);
	if (ret != CMSRET_SUCCESS)
		snprintf(finalString, sizeof(finalString), "BoardId=unknown");
	else
		snprintf(finalString, sizeof(finalString), "BoardId=%s", boardId);
	snprintf(buf, len, "%s", finalString);
	return 0;
}

int devinfo_probe_additional_software_version(char *buf, size_t len)
{
	unsigned char cfeVersion[64] = { 0 };
	BcmRet bret;

	if (len == 0)
		return -1;

	bret = bcmUtl_getBootloaderVersion(buf, (UINT32) len);
	if (bret == BCMRET_SUCCESS)
		return 0;

	if (devCtl_boardIoctl(BOARD_IOCTL_GET_CFE_VER, 0, (char *) cfeVersion, sizeof(cfeVersion), 0, NULL) != CMSRET_SUCCESS)
		snprintf(buf, len, "CFE (before 1.0.37-5.12)");
	else
		snprintf(buf, len, "CFE %d.%d.%d-%d.%d",
			 cfeVersion[0], cfeVersion[1], cfeVersion[2], cfeVersion[3], cfeVersion[4]);
	return 0;
}

int devinfo_probe_sw_build_timestamp(char *buf, size_t len)
{
	if (len == 0)
		return -1;

	if (build_timestamp && build_timestamp[0] != '\0')
		snprintf(buf, len, "%s", build_timestamp);
	else
		snprintf(buf, len, "%s %s", __DATE__, __TIME__);

	return 0;
}

unsigned int devinfo_probe_processor_number_of_entries(void)
{
	return (unsigned int) sysUtil_getNumCpuThreads();
}

int devinfo_probe_software_version(char *buf, size_t len)
{
	if (len == 0)
		return -1;
	snprintf(buf, len, "%s", CMS_RELEASE_VERSION);
	return 0;
}

int devinfo_probe_hardware_version(char *buf, size_t len)
{
	if (len == 0)
		return -1;
	/* Same placeholder string as stl2_devinfo.c when unset */
	snprintf(buf, len, "tmp_hardware1.0");
	return 0;
}

int devinfo_probe_dsl_phy_version(char *buf, size_t len)
{
	/*
	 * STL uses cmsAdsl_getPhyVersion() when DMP_X_BROADCOM_COM_DSL_1 — link the
	 * ADSL client library in Makefile and call that here if you need parity.
	 */
	if (len == 0)
		return -1;
	buf[0] = '\0';
	return 0;
}

int devinfo_probe_voice_service_version(char *buf, size_t len)
{
	if (len == 0)
		return -1;
	/* Matches stl2_devinfo.c placeholder when voice is enabled */
	snprintf(buf, len, "Voice");
	return 0;
}
