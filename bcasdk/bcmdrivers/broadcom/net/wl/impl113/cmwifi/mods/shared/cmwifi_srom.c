/*
 * The CMWIFI SROM kernel support
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: cmwifi_srom.c 837733 2024-03-13 20:21:46Z $
 */

#ifndef CMWIFI
#error CMWIFI is not defined!
#endif

#include <osl.h>
#include <siutils.h>
#include <bcmutils.h>
#ifdef CMWIFI_EROUTER
#include <wl_erouter.h>
#endif

int dhd_wl_instances = 2;	/* default with two radios */

#define BRCM_CABLE_APPS_PATH	"/usr/local/"
#define BRCM_CABLE_DATA_PATH	"/data"

#ifdef CMWIFI_WBID_SROM_MAP
#include <wbid.h>
/* WiFi Daughter Board IDs from [major version.minor.version], remove the minor version, the 4 LSBs */
#define BCM94366DCHX3		(0x10 >> 4)	/* BCM94366DCHX3 (4366x3) WBID = 0x10 */
#define BCM94366DCHX2		(0x20 >> 4)	/* BCM94366DCHx2 (4366x2) WBID = 0x20 */
#define BCM94366DCMX3		(0x30 >> 4)	/* BCM94366DCMX3 (4366x3) WBID = 0x30 */
#define BCM94366DCMX2		(0x40 >> 4)	/* BCM94366DCMX2 (4366x2) WBID = 0x40 */
/* Note: WBID = 0x50 - 43602 is NOT SUPPORTED */
#define BCM9436602DCMX3		(0x50 >> 4)	/* BCM9436602DCMX3 (43602 2G & 4366x2 5G) WBID = 0x50 */
#define BCM9436602DCMX2		(0x60 >> 4)	/* BCM9436602DCMX2 (43602 2G & 4366 5G) WBID = 0x60 */
#define BCM9436617DCMX3		(0x70 >> 4)	/* BCM9436617DCMX3 (43217 2G & 4366x2 5G) WBID = 0x70 */
#define BCM9436617DCMX2		(0x80 >> 4)	/* BCM9436617DCMX2 (43217 2G & 4366 5G) WBID = 0x80 */
#define BCM9436066DCMX2		(0x90 >> 4)	/* BCM9436066DCMX2 (4360 2G & 4366 5G) WBID = 0x90 */
#define BCM9436066DCHX2		(0xa0 >> 4)	/* BCM9436066DCHX2 (4360 2G & 4366 5G) WBID = 0xa0 */
#define BCM94366DCMQX3		(0xb0 >> 4)	/* BCM94366DCMQX3 (4366x3 with Q front end) WBID = 0xb0 */
#define BCM94366DCMQX2		(0xc0 >> 4)	/* BCM94366DCMQX2 (4366x2) WBID = 0xc0 */
#define BCM9436617DCMQX3	(0xd0 >> 4)	/* BCM9436617DCMQX3 (43217 2G & 4366x2 5G) WBID = 0xd0 */
#define BCM9436617DCMQX2	(0xe0 >> 4)	/* BCM9436617DCMQX2 (43217 2G & 4366 5G) WBID = 0xe0 */
#define BCM94366DCIMX2		(0x110 >> 4)	/* BCM94366DCIMX2 (4366x2) WBID = 0x110 */
#define BCM9WIFI_ADPT_V10	(0x130 >> 4)	/* BCM9WIFI_ADPT_V10 has two PCIe slots */
#define THE_END			(0x0000)

/* List of exsiting SROM files in use */
#define BCM43217_2G_P205	"/etc/wlan/bcm_43217_2G_P205_vars.txt"
/* Note: for 43602 don't have a specific SROM file currently (generally not supported) */
#define BCM43602_2G_P203	"/etc/wlan/bcm_4360_2G_P203_vars.txt"
#define BCM4360_2G_P203		"/etc/wlan/bcm_4360_2G_P203_vars.txt"
#define BCM4365_2G_P120		"/etc/wlan/bcm_4365_2G_P120_vars.txt"
#define BCM4366_2G_P222		"/etc/wlan/bcm_4366_2G_P222_vars.txt"
#define BCM4366_2G_P223		"/etc/wlan/bcm_4366_2G_P223_vars.txt"
#define BCM4360x_2G_P103_WL0	"/etc/wlan/bcm_4360x_2G_P103_wl0_vars.txt"
#define BCM4360x_2G_P103_WL1	"/etc/wlan/bcm_4360x_2G_P103_wl1_vars.txt"
#define BCM4365_5G_P123		"/etc/wlan/bcm_4365_5G_P123_vars.txt"
#define BCM4366_5G_P145_WL0	"/etc/wlan/bcm_4366_5G_P145_wl0_vars.txt"
#define BCM4366_5G_P145_WL1	"/etc/wlan/bcm_4366_5G_P145_wl1_vars.txt"
#define BCM4366_5G_P145_HIGH	"/etc/wlan/bcm_4366_5G_P145_high_vars.txt"
#define BCM4366_5G_P146_WL0	"/etc/wlan/bcm_4366_5G_P146_wl0_vars.txt"
#define BCM4366_5G_P146_WL1	"/etc/wlan/bcm_4366_5G_P146_wl1_vars.txt"
#define BCM4366_5G_P146_HIGH	"/etc/wlan/bcm_4366_5G_P146_high_vars.txt"
#define BCM4366_5G_P152_WL0	"/etc/wlan/bcm_4366_5G_P152_wl0_vars.txt"
#define BCM4366_5G_P152_WL1	"/etc/wlan/bcm_4366_5G_P152_wl1_vars.txt"
#define BCM4366_5G_P152_HIGH	"/etc/wlan/bcm_4366_5G_P152_high_vars.txt"

#define BCM4365_5G_P121		"/etc/wlan/bcm_4365_5G_P121_vars.txt"
#define BCM4366_5G_P103_WL1	"/etc/wlan/bcm_4366_5G_P103_wl1_vars.txt"
#define BCM4366_5G_P103_HIGH	"/etc/wlan/bcm_4366_5G_P103_high_vars.txt"

#define BCM43684_DUAL_P363_WL0	"/etc/wlan/bcm_43684_dual_P363_wl0_vars.txt"
#define BCM43684_DUAL_P363_WL1	"/etc/wlan/bcm_43684_dual_P363_wl1_vars.txt"

#define BCM43684_DUAL_P401_WL0	"/etc/wlan/bcm_43684_dual_P401_wl0_vars.txt"
#define BCM43684_DUAL_P401_WL1	"/etc/wlan/bcm_43684_dual_P401_wl1_vars.txt"

#define BCM43684_DUAL_P420_WL0  "/etc/wlan/bcm_43684_dual_P420_wl0_vars.txt"
#define BCM43684_DUAL_P420_WL1  "/etc/wlan/bcm_43684_dual_P420_wl1_vars.txt"

#define BCM43684_MCH2S_P323_WL0  "/etc/wlan/bcm_43684mch2s_P323_wl0_vars.txt"
#define BCM43684_MCH5_P287_WL1   "/etc/wlan/bcm_43684mch5_P287_wl1_vars.txt"

#define NO_RADIO		""

struct SromFileDefs
{
	uint16 wbid;
	char * srom_file [3];
};

/* WBID matrix table */
static struct SromFileDefs SromFileTable[] =
{
	/* RADIO BOARD		PCIE_0			PCIE_1			PCIE_2 */
	{BCM94366DCHX3,		{ BCM4366_2G_P222,	BCM4366_5G_P145_WL1,	BCM4366_5G_P145_HIGH}},
	{BCM94366DCHX2,		{ BCM4366_2G_P222,	BCM4366_5G_P145_WL1,	NO_RADIO}},
	{BCM94366DCMX3,		{ BCM4366_2G_P223,	BCM4366_5G_P146_WL1,	BCM4366_5G_P146_HIGH}},
	{BCM94366DCMX2,		{ BCM4366_2G_P223,	BCM4366_5G_P145_WL1,	NO_RADIO}},
	{BCM9436617DCMX3,	{ BCM43217_2G_P205,     BCM4366_5G_P145_WL1,	BCM4366_5G_P145_HIGH}},
	{BCM9436617DCMX2,	{ BCM43217_2G_P205,	BCM4366_5G_P146_WL1,	NO_RADIO}},
	{BCM9436066DCMX2,	{ BCM4360x_2G_P103_WL0,	BCM4366_5G_P146_WL1,	NO_RADIO}},
	{BCM9436066DCHX2,	{ BCM4360_2G_P203,	BCM4366_5G_P145_WL1,	NO_RADIO}},
	{BCM94366DCMQX3,	{ BCM4366_2G_P223,	BCM4366_5G_P152_WL1,	BCM4366_5G_P152_HIGH}},
	{BCM94366DCMQX2,	{ BCM4366_2G_P222,	BCM4366_5G_P145_WL1,	NO_RADIO}},
	{BCM9436617DCMQX3,	{ BCM43217_2G_P205,     BCM4366_5G_P145_WL1,	BCM4366_5G_P145_HIGH}},
	{BCM9436617DCMQX2,	{ BCM43217_2G_P205,	BCM4366_5G_P152_WL1,	NO_RADIO}},
	{BCM94366DCIMX2,	{ BCM4366_2G_P222,	BCM4366_5G_P145_WL1,	NO_RADIO}},
	/* Initial use of this card will be for 43684
	 * - use /data/provisioned_wifi_wl0_vars.txt /data/provisioned_wifi_wl1_vars.txt otherwise
	 */
	{BCM9WIFI_ADPT_V10,	{ BCM43684_DUAL_P420_WL0, BCM43684_DUAL_P420_WL1, NO_RADIO}},

	{THE_END,		{ NO_RADIO,		NO_RADIO,		NO_RADIO}}
};

static struct SromFileDefs DefaultSromFileTable [] =
{
	/* Radio PCIE_0			PCIE_1			PCIE_2 */
	{0,	{NO_RADIO,		NO_RADIO,		NO_RADIO}},
	{1,	{BCM4365_2G_P120,	NO_RADIO,		NO_RADIO}},
	{2,	{BCM43217_2G_P205,	BCM4366_5G_P146_WL1,	NO_RADIO}},
	{3,	{BCM4366_2G_P222,	BCM4366_5G_P145_WL1,	BCM4366_5G_P145_HIGH}}
};

static void
select_srom_file(char *fname, int fname_sz, int radio, int radio_instances)
{
	int i, wbid;

	/* read wbid from the i2c */
	wbid = wbid_read();

	printf("%s wbid = 0x%x\n", __FUNCTION__, wbid);

	/* Search table for matching WBID */
	for (i = 0; SromFileTable[i].wbid != THE_END; i++) {
		/* WBID must match (board identifier - upper 12 bits) */
		if ((wbid >> 4) == SromFileTable[i].wbid) {
			break;
		}
	}

	if (SromFileTable[i].wbid != THE_END) {
		snprintf(fname, fname_sz, BRCM_CABLE_APPS_PATH "%s", SromFileTable[i].srom_file[radio]);
	} else {
		/* no match in table, use old defaults based on number of radios */
		snprintf(fname, fname_sz, BRCM_CABLE_APPS_PATH "%s",
			DefaultSromFileTable[radio_instances].srom_file[radio]);
	}
}
#endif /* CMWIFI_WBID_SROM_MAP */

/* Select the srom file and return by nv_path per the given unit.
 * Return 0 if no error, < 0 otherwise.
 */
int
cmwifi_select_srom(unsigned char *nv_path, int nv_path_sz, int unit)
{
	void *fp;
	char value = 0;
	char fname[128] = {0};

	if (nv_path == NULL)
		return BCME_ERROR;

	/* Get the number of instances */
	fp = (void*)osl_os_open_image("/tmp/wl_instances.txt");
	if (fp != NULL) {
		while (osl_os_get_image_block(&value, 1, fp));
		osl_os_close_image(fp);
		value -= '0'; /* Convert char to number */
	}
	if ((value > 0) && (value <= MAX_WLAN_ADAPTER))
		dhd_wl_instances = value;

	/* Load provisioned SROM file if present */
	snprintf(fname, sizeof(fname), BRCM_CABLE_DATA_PATH "/provisioned_wifi_wl%d_vars.txt", unit);
	fp = (void *)osl_os_open_image(fname);
	if (fp != NULL) {
		strncpy(nv_path, fname, nv_path_sz);
		osl_os_close_image(fp);
		printf("%s: Loaded %s for unit %d!\n", __FUNCTION__, fname, unit);
		return BCME_OK;
	}

#ifdef CMWIFI_WBID_SROM_MAP
	/* Select the default SROM file */
	select_srom_file(fname, sizeof(fname), unit, dhd_wl_instances);
	fp = (void*)osl_os_open_image(fname);
	if (fp != NULL)	{
		strncpy(nv_path, fname, nv_path_sz);
		osl_os_close_image(fp);
		return BCME_OK;
	}
#endif /* CMWIFI_WBID_SROM_MAP */

	printf("%s: Error: could not open SROM file for unit %d!\n", __FUNCTION__, unit);
	return BCME_BADARG;
}

/* Prefix fw_path with cmwifi apps install path */
#define MAX_FW_PLEN 64
int
cmwifi_get_fw_path(unsigned char * fw_path)
{
	char mnt_prefix[] = BRCM_CABLE_APPS_PATH;
	char loc_fw_path[MAX_FW_PLEN];
	int tot_plen;

	/*
	 * Do two checks here so we know if fw_path is NULL
	 * or whether tot_plen > MAX_FW_PLEN
	 */
	if (fw_path == NULL) {
		printf("%s: fw_path is NULL, bail\n", __FUNCTION__);
		return BCME_ERROR;
	}

	tot_plen = strlen(fw_path) + strlen(mnt_prefix);
	if (tot_plen > MAX_FW_PLEN) {
		printf(" %s: fw_path too long fw_path=%s mnt_prefix=%s tot_plen=%d \n",
			__FUNCTION__, fw_path, mnt_prefix, tot_plen);
		return BCME_ERROR;
	}
	bzero((char *)loc_fw_path, MAX_FW_PLEN);
	strcpy(loc_fw_path, fw_path);
	strcpy(fw_path, mnt_prefix);
	strcat(fw_path, loc_fw_path);
	printf("%s: Final fw path is %s len=%d ......\n", __FUNCTION__, fw_path, (int)strlen(fw_path));

	return BCME_OK;
}

#if !defined(BCMDONGLEHOST) && defined(CMWIFI) && defined(BCMEXTNVM)
static void
parse_srom_text_input(char *buf)
{
	char *tmpptr;
	tmpptr = buf;

	while (*tmpptr != '\0')
	{
		if ((*tmpptr) == '\n')
		{
			*tmpptr = '\0';
		}
		tmpptr++;
	}
}

int
BCMATTACHFN(cmwifi_sromvars_map)(si_t *sih, uint chipId, void *buf, uint nbytes)
{
	void *fp = NULL;
	char fname[64] = {0};
	int ret = BCME_OK;
	uint unit = OSL_UNIT(si_osh(sih));

	printf("Init SROM: unit=%d chipId=0x%x\n", unit, chipId);

	if (unit < MAX_WLAN_ADAPTER)
		snprintf(fname, sizeof(fname), BRCM_CABLE_DATA_PATH "/provisioned_wifi_wl%d_vars.txt", unit);
	else {
		printf("Error: More than 3 not supported unit=%d\n", unit);
		return BCME_ERROR;
	}

	/* Read board srom var files */
	printf("Reading SROM vars file: %s UNIT: %d\n", fname, unit);

	fp = (void*)osl_os_open_image(fname);
	if (fp != NULL)	{
		while (osl_os_get_image_block(buf, nbytes, fp));
		osl_os_close_image(fp);
		parse_srom_text_input(buf);
	}
	else {
		printf("Init SROM: Could not open new file %s\n", fname);
		ret = BCME_ERROR;
	}

	return ret;
}
#endif /* !defined(BCMDONGLEHOST) && defined(CMWIFI) && defined(BCMEXTNVM) */
