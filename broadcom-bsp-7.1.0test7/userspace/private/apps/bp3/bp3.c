/*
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
*/

#include <termios.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#include <sys/mman.h>
#include <curl/curl.h>
#include <ctype.h>
#include <getopt.h>
#include <arpa/inet.h>
#include "cJSON.h"
#include <pthread.h>
#if !defined(BP3_TELCO_SUPPORT)
#include "bchp_common.h"
#include "bchp_sun_top_ctrl.h"
#include "nexus_base_os.h" // for NEXUS_GetEnv
#include "nexus_platform.h"
#include "bp3_features.h"
#include "nexus_tee.h"
#include "nexus_tee_bp3_globalsram.h"
#include "sage_app_utils.h"
#include "bp3_session.h"
#endif // #if !defined(BP3_TELCO_SUPPORT)
#if defined(BP3_TELCO_SUPPORT)
#include <bp3hal.h>
#include <byteswap.h>
#include <bp3user.h>
#else // #if defined(BP3_TELCO_SUPPORT)
#include "bp3_halapi.h"
#endif // #if defined(BP3_TELCO_SUPPORT)
#if NEXUS_HAS_AUDIO
#include "nexus_audio_dsp_private.h"
#endif
#include "bp3.h"
#include "bp3_status.h"
#if !defined(BP3_TELCO_SUPPORT)
#include "nexus_tee_bp3_bin_path.h"
#include "bp3_module_host.h"
#endif // #if !defined(BP3_TELCO_SUPPORT)
#if defined(BP3_TELCO_SUPPORT)
#include <time.h>
#define BDBG_MSG(fmt) {printf fmt; printf("\n");}
#define BDBG_LOG(fmt) {printf fmt; printf("\n");}
#define BKNI_Sleep(t) sleep(t/1000)
#define BERR_SUCCESS 0
#define BSTD_FUNCTION __FUNCTION__
#define URL_MAX 2048
//#define CURL_VERBOSE_MODE
#endif // #if defined(BP3_TELCO_SUPPORT)

#if defined(CURL_VERBOSE_MODE)
static void __dump(char *text, FILE *stream, unsigned char *ptr, size_t size)
{
	size_t i;
	size_t c;
	unsigned int width=0x10;

	if (!text) {
		return;
	}

	fprintf(stream, "%s, %10.10ld bytes (0x%8.8lx)\n", text, (long)size, (long)size);

	for(i=0; i<size; i+= width) {
		fprintf(stream, "%4.4lx: ", (long)i);

		for(c = 0; c < width; c++) {
			if(i+c < size) {
				fprintf(stream, "%02x ", ptr[i+c]);
			} else {
				fputs("   ", stream);
			}
		}

		for(c = 0; (c < width) && (i+c < size); c++) {
			char x = (ptr[i+c] >= 0x20 && ptr[i+c] < 0x80) ? ptr[i+c] : '.';
			fputc(x, stream);
		}

		fputc('\n', stream);
	}
}

static int __curl_trace(CURL *handle, curl_infotype type, char *data, size_t size, void *userp)
{
	char *text = "---";
	(void)handle;
	(void)userp;

	switch (type) {
	case CURLINFO_TEXT:
		fprintf(stderr, "== Info: %s", data);
		break;
	case CURLINFO_HEADER_OUT:
		text = "=> Send header";
		break;
	case CURLINFO_DATA_OUT:
		text = "=> Send data";
		break;
	case CURLINFO_SSL_DATA_OUT:
		text = "=> Send SSL data";
		break;
	case CURLINFO_HEADER_IN:
		text = "<= Recv header";
		break;
	case CURLINFO_DATA_IN:
		text = "<= Recv data";
		break;
	case CURLINFO_SSL_DATA_IN:
		text = "<= Recv SSL data";
		break;
	default:
		return 0;
	}

	__dump(text, stderr, (unsigned char *)data, size);

	return 0;
}
#endif

#define BP3_Error_(x) #x

#ifdef SAGE_SUPPORT
const char * const bp3_errors[] = {
    BP3_Error_(None),
    BP3_Error_(Unknown),
    BP3_Error_(Session token mismatch),
    BP3_Error_(Unable to get time of day after creating session token),
    BP3_Error_(Invalid session token time),
    BP3_Error_(Session token expired),
    BP3_Error_(Failed to read bond option),
    BP3_Error_(Internal DEV bond option),
    BP3_Error_(Sage Internal Error 0),
    BP3_Error_(Invalid IP Owner),
    BP3_Error_(Sage Internal Error 1),
    BP3_Error_(SAGE Internal Error 2),
    BP3_Error_(SAGE Internal Error 3),
    BP3_Error_(SAGE Internal Error 4),
    BP3_Error_(SAGE Internal Error 5),
    BP3_Error_(SAGE Internal Error 6),
    BP3_Error_(SAGE Internal Error 7),
    BP3_Error_(SAGE Internal Error 8),
    BP3_Error_(Corrupted config block detected),
    BP3_Error_(SAGE Internal Error 9),
    BP3_Error_(Corrupted license contract detected),
    BP3_Error_(SAGE Internal Error 10),
    BP3_Error_(SAGE Internal Error 11),
    BP3_Error_(Invalid CCF  file version),
    BP3_Error_(Antirollback violation),
    BP3_Error_(Invalid number of data blocks),
    BP3_Error_(Invalid provisioning type),
    BP3_Error_(Invalid contract payload type),
    BP3_Error_(Invalid contract version),
    BP3_Error_(Chip info payload type mismatch),
    BP3_Error_(Chip info version mismatch),
    BP3_Error_(Product ID mismatch),
    BP3_Error_(Product security type mismatch),
    BP3_Error_(Chip ID mismatch),
    BP3_Error_(DateCode mismatch),
    BP3_Error_(Invalid IP owner ID),
    BP3_Error_(SAGE Internal Error 12),
    BP3_Error_(Minimum BP3 TA version requirement not met. Please update your BP3 TA),
    BP3_Error_(SAGE Internal Error 13),
    BP3_Error_(Minimum secure video TA version requirement not met. Please update your secure video TA),
    BP3_Error_(Existing bp3.bin corrupted or not valid),
    BP3_Error_(Already provisioned),
    BP3_Error_(SAGE Internal Error 14),
    BP3_Error_(SAGE Internal Error 15),
    BP3_Error_(BP3 bin file buffer not present),
    BP3_Error_(BP3 log buffer not present),
    BP3_Error_(BP3 log buffer size invalid),
    BP3_Error_(SAGE Internal Error 16),
    BP3_Error_(SAGE Internal Error 17),
    BP3_Error_(SAGE Internal Error 18),
    BP3_Error_(SAGE Internal Error 19),
    BP3_Error_(SAGE Internal Error 20),
    BP3_Error_(Corrupted BP3 CCF detected),
    BP3_Error_(SAGE Internal Error 21),
    BP3_Error_(SAGE Internal Error 22),
    BP3_Error_(Bond option invalid),
    BP3_Error_(Broadcom license required),
    BP3_Error_(Processing CCF header failed),
    BP3_Error_(Processing session token failed),
    BP3_Error_(Processing CCF file failed),
    BP3_Error_(SAGE Internal Error 23),
    BP3_Error_(SAGE Internal Error 24),
    BP3_Error_(SAGE Internal Error 25),
    BP3_Error_(ProvBlock),
    BP3_Error_(SAGE Internal Error 26),
    BP3_Error_(Infield provisioning update failed),
    BP3_Error_(SAGE Internal Error 27),
    BP3_Error_(SAGE Internal Error 28),
    BP3_Error_(Unable to generate session token),
    BP3_Error_(Unable to get time of day at session token generation),
    BP3_Error_(SAGE Internal Error 29),
    BP3_Error_(SAGE Internal Error 30),
    BP3_Error_(SAGE Internal Error 31),
    BP3_Error_(SAGE Internal Error 32),
    BP3_Error_(SAGE Internal Error 33),
    BP3_Error_(SAGE Internal Error 34),
    BP3_Error_(SAGE Internal Error 35),
    BP3_Error_(SAGE Internal Error 36),
    BP3_Error_(SAGE Internal Error 37),
    BP3_Error_(SAGE Internal Error 38),
    BP3_Error_(SAGE Internal Error 39),
    BP3_Error_(SAGE Internal Error 40),
    BP3_Error_(SAGE Internal Error 41),
    BP3_Error_(SAGE Internal Error 42),
    BP3_Error_(SAGE Internal Error 43),
    BP3_Error_(SAGE Internal Error 44),
    BP3_Error_(SAGE Internal Error 45),
    BP3_Error_(Read IPDisable register failed),
    BP3_Error_(Write IPDisable register failed),
    BP3_Error_(Read GenCtrl0 register failed),
    BP3_Error_(Write GenCtrl0 register failed),
    BP3_Error_(Reset QAM failed),
    BP3_Error_(Brcm feature required for Dolby audio feature),
    BP3_Error_(Brcm feature required for Dolby host feature),
    BP3_Error_(Brcm feature required for Rovi feature),
    BP3_Error_(Brcm feature required for Technicolor feature),
    BP3_Error_(Brcm feature required for DTS feature),
    BP3_Error_(SAGE Internal Error),
    BP3_Error_(Sage Internal Error 46),
    BP3_Error_(This part is not allowed for provisioning),
    BP3_Error_(SAGE Internal Error 47),
    BP3_Error_(SAGE Internal Error 48),
    BP3_Error_(Invalid bp3.bin file size),
    BP3_Error_(CRC32 mismatch),
    BP3_Error_(Insufficient memory for bp3.bin),
    BP3_Error_(License sequence number in CCF but not in bp3.bin),
    BP3_Error_(SAGE Internal Error 49),
    BP3_Error_(Insufficient memory for feature list),
    BP3_Error_(Invalid feature list read size),
    BP3_Error_(Failed to read ProductID),
    BP3_Error_(Failed to read BondOption),
    BP3_Error_(SAGE Internal Error 50),
    BP3_Error_(Invalid license bond option),
    BP3_Error_(License bond option mismatch),
    BP3_Error_(SAGE Internal Error 51),
    BP3_Error_(SAGE Internal Error 52),
    BP3_Error_(SAGE Internal Error 53),
    BP3_Error_(SAGE Internal Error 54),
    BP3_Error_(PAK provision on a unprovisioned BP3 part is not allowed),
    BP3_Error_(Invalid PAK file parameter),
    BP3_Error_(Invalid PAK file size),
    BP3_Error_(bp3.bin required for PAK provisioning on a provisioned part),
    BP3_Error_(PAK Provision: Invalid bp3.bin parameter),
    BP3_Error_(PAK Provision: Invalid bp3.bin file size),
    BP3_Error_(PAK Provision: Invalid drm.bin file parameter),
    BP3_Error_(PAK Provision: Invalid drm.bin file size),
    BP3_Error_(PAK Provision: Invalid drm.bin),
    BP3_Error_(PAK provisioning is not allowed on this unprovisioned part),
    BP3_Error_(PAK SAGE section invalid),
    BP3_Error_(drm.bin needs to be present for PAK provisioning),
    BP3_Error_(Corrupted or wrong PAK file detected),
    BP3_Error_(Invalid PAK file),
    BP3_Error_(Invalid PAK file version),
    BP3_Error_(Invalid PAK provisioning type),
    BP3_Error_(PAK provisioning update failed),
    BP3_Error_(Failed to append to existing bp3.bin),
    BP3_Error_(SAGE Internal Error 55),
    BP3_Error_(SAGE Internal Error 56),
    BP3_Error_(SAGE Internal Error 57),
    BP3_Error_(SAGE Internal Error 58),
    BP3_Error_(SAGE Internal Error 69),
    BP3_Error_(SAGE Internal Error 60),
    BP3_Error_(PAK Provision: Already provisioned with a more recent URSR version),
    BP3_Error_(SAGE Internal Error 61),
    BP3_Error_(Insufficient memory for OEM ID),
    BP3_Error_(Invalid OEM ID size),
    BP3_Error_(Insufficient memory for operator ID),
    BP3_Error_(Invalid operator ID size),
    BP3_Error_(Invalid bp3.bin size),
    BP3_Error_(Operator ID field in bp3.bin not valid),
    BP3_Error_(Astra Internal Error),
    BP3_Error_(Astra Chip Info Error),
    BP3_Error_(Astra OTP ID Error),
    BP3_Error_(Astra Security Code Error),
    BP3_Error_(Astra Feature List Error),
    BP3_Error_(Astra Security Code Or Bond Option Error),
    BP3_Error_(Astra Invalid URSR Version),
    BP3_Error_(Astra Invalid Status Block Size),
    BP3_Error_(Astra Date Code Error),
    BP3_Error_(Invalid Operator Ping File Parameter),
    BP3_Error_(Invalid Operator Ping File Size),
    BP3_Error_(Corrupted Operator Ping File Detected),
    BP3_Error_(Invalid Operator Ping Message Version),
    BP3_Error_(Invalid Operator Ping Payload Type),
    BP3_Error_(Invalid Operator Ping Activation Message),
    BP3_Error_(Initial Operator Ping Continuity Count is zero),
    BP3_Error_(SAGE Internal Error 62),
    BP3_Error_(Continuity Count In Operator Ping Not Greater),
    BP3_Error_(SAGE Internal Error 63),
    BP3_Error_(SAGE Internal Error 64),
    BP3_Error_(Invalid Operator Public Key buff),
    BP3_Error_(Invalid Operator Public Key size),
    BP3_Error_(Invalid Bp3 TA Public Key buff),
    BP3_Error_(Invalid Bp3 TA Public Key size),
    BP3_Error_(Failed To Send Contact Loss Enforcement Invoked Msg),
    BP3_Error_(Basd Invalid Drm Bin File Parameter),
    BP3_Error_(Basd Invalid Drm Bin File Size),
    BP3_Error_(Basd Invalid Basd Bin File),
    BP3_Error_(Basd Invalid Operator Id Size In Basd Bin File),
    BP3_Error_(Basd Invalid Operator Id),
    BP3_Error_(Basd Operator Id Mismatch),
    BP3_Error_(Basd Invalid Public Ec Key Size In Basd Bin File),
    BP3_Error_(Basd Operator Public Ec Key Mismatch),
    BP3_Error_(Invalid BAS-D Buffer),
    BP3_Error_(Invalid BAS-D Buffer Size),
    BP3_Error_(Minimum Astra Version Not Met),
    BP3_Error_(SAGE Internal Error 68),
    BP3_Error_(SAGE Internal Error 69),
    BP3_Error_(DPC Feature Check Failed),
    BP3_Error_(DPC Feature Check Mismatch),
    BP3_Error_(DPC Internal Error 01),
    BP3_Error_(DPC Internal Error 02),
    BP3_Error_(DPC Internal Error 03),
    BP3_Error_(DPC Internal Error 04),
    BP3_Error_(DPC Internal Error 05),
    BP3_Error_(DPC Internal Error 06),
    BP3_Error_(DPC Internal Error 07),
    BP3_Error_(DPC Internal Error 08),
    BP3_Error_(DPC Internal Error 09),
    BP3_Error_(DPC Internal Error 10),
    BP3_Error_(DPC Internal Error 11),
    BP3_Error_(DPC Internal Error 12),
    BP3_Error_(DPC Invalid URSR),
    BP3_Error_(BP3 Provisioning done but not committed.),
    BP3_Error_(An error occurred during BAM programming.  Please initiate another BP3 provisioning.),
    BP3_Error_(BAM Programming Error 1),
    BP3_Error_(BAM Programming Error 2),
    BP3_Error_(BAM Programming Error 3),
    BP3_Error_(BAM Programming Error 4),
    BP3_Error_(BAM Programming Error 5),
    BP3_Error_(BAM Programming Error 6),
    BP3_Error_(BAM Programming Error 7),
    BP3_Error_(BAM Programming Error 8),
    BP3_Error_(BAM Programming Error 9),
    BP3_Error_(BAM Programming Error 10),
    BP3_Error_(Wrong BAM file. The BFW does not recognize this BAM file. Please verify the BAM file Minimum BFW version against the running BFW in the box.),
    BP3_Error_(Wrong BAM file version. Please verify the BAM file version.),
    BP3_Error_(Wrong BAM file. BAM product ID does not match with the SoC product ID.),
    BP3_Error_(BAM Programming Error 12),
    BP3_Error_(BAM personality code mismatch. This error could occur if a wrong BAM file is used on the second attempt of BP3 Provisioning/BAM programming.),
    BP3_Error_(BAM Programming Error 14),
    BP3_Error_(BAM Programming Error 15),
    BP3_Error_(Wrong BAM file. BAM bond option does not match with the bond option of SoC.),
    BP3_Error_(Wrong BAM file. Platform mismatch.),
    BP3_Error_(Wrong BAM file. BAM BFW version mismatch. Verify the BAM file Minimum BFW version against the running BFW in the box.),
    BP3_Error_(BAM personality code mismatch. This error could occur if a wrong BAM file is used on the second attempt of BP3 Provisioning/BAM programming.),
    BP3_Error_(BAM Programming Error 17),
    BP3_Error_(BAM Programming Error 18),
    BP3_Error_(BAM Programming Error 19),
    BP3_Error_(BAM OTP Key Invalid),
    BP3_Error_(Check For Sco Part Failed),
    BP3_Error_(Invalid State At Start Provision),
    BP3_Error_(SCO Part Requires V2 Bp3 Ccf),
    BP3_Error_(Internal 68),
    BP3_Error_(Invalid Extension Payload ID),
    BP3_Error_(Invalid Extension Payload Size),
    BP3_Error_(Invalid Extension Payload Offset),
    BP3_Error_(Invalid Extension List Element Ptr),
    BP3_Error_(Extension List),
    BP3_Error_(Invalid_V3_License),
    BP3_Error_(Internal 69),
    BP3_Error_(Corrupted V3 License Detected),
    BP3_Error_(Internal 70),
    BP3_Error_(Internal 71),
    BP3_Error_(Internal 72),
    BP3_Error_(Internal 73),
    BP3_Error_(Internal 74),
    BP3_Error_(Internal 75),
    BP3_Error_(Internal 76),
    BP3_Error_(Internal 77),
    BP3_Error_(Internal 78),
    BP3_Error_(Internal 79),
    BP3_Error_(Internal 80),
    BP3_Error_(Otp Id Mismatch),
    BP3_Error_(Ip Owner Mismatch),
    BP3_Error_(Invalid Bp3 Ccf Creation Time),
    BP3_Error_(Invalid Payload Type Bit Map),
    BP3_Error_(Attached Extension Payload),
    BP3_Error_(Invalid V3 License),
    BP3_Error_(V2 Bp3 Ccf Requires V3 License),
    BP3_Error_(Internal 81),
    BP3_Error_(BAM_Log_Verbosity),
    BP3_Error_(FeatureLogPayloadIncludeSetForBAM),
    BP3_Error_(FailedToCreateBp3Bin),
    BP3_Error_(Internal 82),
    BP3_Error_(FailedToConvertLicenseToV3),
    BP3_Error_(FailedToUpdateV2Ccf),
    BP3_Error_(FailedToCreateV2Log),
    BP3_Error_(Bp3BinAndProvisioningLicenseBp3CcfVersionMismatch),
    BP3_Error_(PakProvisionNotSupportedForThisPart),
    BP3_Error_(BP3 Provisioning did not complete successfully.  The BP3 Bin file will not be processed.  Please run provisioning again.),
    BP3_Error_(In-Field or Development License is not allowed to have a BP3 Activation Map.),
};

#else
const char * const bp3_astra_errors[] = {
    BP3_Error_(None),
    BP3_Error_(Unknown),
    BP3_Error_(Session token mismatch),
    BP3_Error_(Unable to get time of day after creating session token),
    BP3_Error_(Invalid session token time),
    BP3_Error_(Session token expired),
    BP3_Error_(Failed to read bond option),
    BP3_Error_(Internal DEV bond option),
    BP3_Error_(Sage Internal Error 0),
    BP3_Error_(Invalid IP Owner),
    BP3_Error_(Sage Internal Error 1),
    BP3_Error_(SAGE Internal Error 2),
    BP3_Error_(SAGE Internal Error 3),
    BP3_Error_(SAGE Internal Error 4),
    BP3_Error_(SAGE Internal Error 5),
    BP3_Error_(SAGE Internal Error 6),
    BP3_Error_(SAGE Internal Error 7),
    BP3_Error_(SAGE Internal Error 8),
    BP3_Error_(Corrupted config block detected),
    BP3_Error_(SAGE Internal Error 9),
    BP3_Error_(Corrupted license contract detected),
    BP3_Error_(SAGE Internal Error 10),
    BP3_Error_(SAGE Internal Error 11),
    BP3_Error_(Invalid CCF  file version),
    BP3_Error_(Antirollback violation),
    BP3_Error_(Invalid number of data blocks),
    BP3_Error_(Invalid provisioning type),
    BP3_Error_(Invalid contract payload type),
    BP3_Error_(Invalid contract version),
    BP3_Error_(Chip info payload type mismatch),
    BP3_Error_(Chip info version mismatch),
    BP3_Error_(Product ID mismatch),
    BP3_Error_(Product security type mismatch),
    BP3_Error_(Chip ID mismatch),
    BP3_Error_(DateCode mismatch),
    BP3_Error_(Invalid IP owner ID),
    BP3_Error_(SAGE Internal Error 12),
    BP3_Error_(Minimum BP3 TA version requirement not met. Please update your BP3 TA),
    BP3_Error_(SAGE Internal Error 13),
    BP3_Error_(Minimum secure video TA version requirement not met. Please update your secure video TA),
    BP3_Error_(Existing bp3.bin corrupted or not valid),
    BP3_Error_(Already provisioned),
    BP3_Error_(SAGE Internal Error 14),
    BP3_Error_(SAGE Internal Error 15),
    BP3_Error_(BP3 bin file buffer not present),
    BP3_Error_(BP3 log buffer not present),
    BP3_Error_(BP3 log buffer size invalid),
    BP3_Error_(SAGE Internal Error 16),
    BP3_Error_(SAGE Internal Error 17),
    BP3_Error_(SAGE Internal Error 18),
    BP3_Error_(SAGE Internal Error 19),
    BP3_Error_(SAGE Internal Error 20),
    BP3_Error_(Corrupted BP3 CCF detected),
    BP3_Error_(SAGE Internal Error 21),
    BP3_Error_(SAGE Internal Error 22),
    BP3_Error_(Bond option invalid),
    BP3_Error_(Broadcom license required),
    BP3_Error_(Processing CCF header failed),
    BP3_Error_(Processing session token failed),
    BP3_Error_(Processing CCF file failed),
    BP3_Error_(SAGE Internal Error 23),
    BP3_Error_(SAGE Internal Error 24),
    BP3_Error_(SAGE Internal Error 25),
    BP3_Error_(ProvBlock),
    BP3_Error_(SAGE Internal Error 26),
    BP3_Error_(Infield provisioning update failed),
    BP3_Error_(SAGE Internal Error 27),
    BP3_Error_(SAGE Internal Error 28),
    BP3_Error_(Unable to generate session token),
    BP3_Error_(Unable to get time of day at session token generation),
    BP3_Error_(SAGE Internal Error 29),
    BP3_Error_(SAGE Internal Error 30),
    BP3_Error_(SAGE Internal Error 31),
    BP3_Error_(SAGE Internal Error 32),
    BP3_Error_(SAGE Internal Error 33),
    BP3_Error_(SAGE Internal Error 34),
    BP3_Error_(SAGE Internal Error 35),
    BP3_Error_(SAGE Internal Error 36),
    BP3_Error_(SAGE Internal Error 37),
    BP3_Error_(SAGE Internal Error 38),
    BP3_Error_(SAGE Internal Error 39),
    BP3_Error_(SAGE Internal Error 40),
    BP3_Error_(SAGE Internal Error 41),
    BP3_Error_(SAGE Internal Error 42),
    BP3_Error_(SAGE Internal Error 43),
    BP3_Error_(SAGE Internal Error 44),
    BP3_Error_(SAGE Internal Error 45),
    BP3_Error_(Read IPDisable register failed),
    BP3_Error_(Write IPDisable register failed),
    BP3_Error_(Read GenCtrl0 register failed),
    BP3_Error_(Write GenCtrl0 register failed),
    BP3_Error_(Reset QAM failed),
    BP3_Error_(Brcm feature required for Dolby audio feature),
    BP3_Error_(Brcm feature required for Dolby host feature),
    BP3_Error_(Brcm feature required for Rovi feature),
    BP3_Error_(Brcm feature required for Technicolor feature),
    BP3_Error_(Brcm feature required for DTS feature),
    BP3_Error_(SAGE Internal Error),
    BP3_Error_(Sage Internal Error 46),
    BP3_Error_(This part is not allowed for provisioning),
    BP3_Error_(SAGE Internal Error 47),
    BP3_Error_(SAGE Internal Error 48),
    BP3_Error_(Invalid bp3.bin file size),
    BP3_Error_(CRC32 mismatch),
    BP3_Error_(Insufficient memory for bp3.bin),
    BP3_Error_(License sequence number in CCF but not in bp3.bin),
    BP3_Error_(SAGE Internal Error 49),
    BP3_Error_(Insufficient memory for feature list),
    BP3_Error_(Invalid feature list read size),
    BP3_Error_(Failed to read ProductID),
    BP3_Error_(Failed to read BondOption),
    BP3_Error_(SAGE Internal Error 50),
    BP3_Error_(Invalid license bond option),
    BP3_Error_(License bond option mismatch),
    BP3_Error_(SAGE Internal Error 51),
    BP3_Error_(SAGE Internal Error 52),
    BP3_Error_(SAGE Internal Error 53),
    BP3_Error_(SAGE Internal Error 54),
    BP3_Error_(PAK provision on a unprovisioned BP3 part is not allowed),
    BP3_Error_(Invalid PAK file parameter),
    BP3_Error_(Invalid PAK file size),
    BP3_Error_(bp3.bin required for PAK provisioning on a provisioned part),
    BP3_Error_(PAK Provision: Invalid bp3.bin parameter),
    BP3_Error_(PAK Provision: Invalid bp3.bin file size),
    BP3_Error_(PAK Provision: Invalid drm.bin file parameter),
    BP3_Error_(PAK Provision: Invalid drm.bin file size),
    BP3_Error_(PAK Provision: Invalid drm.bin),
    BP3_Error_(PAK provisioning is not allowed on this unprovisioned part),
    BP3_Error_(PAK SAGE section invalid),
    BP3_Error_(drm.bin needs to be present for PAK provisioning),
    BP3_Error_(Corrupted or wrong PAK file detected),
    BP3_Error_(Invalid PAK file),
    BP3_Error_(Invalid PAK file version),
    BP3_Error_(Invalid PAK provisioning type),
    BP3_Error_(PAK provisioning update failed),
    BP3_Error_(Failed to append to existing bp3.bin),
    BP3_Error_(SAGE Internal Error 55),
    BP3_Error_(SAGE Internal Error 56),
    BP3_Error_(SAGE Internal Error 57),
    BP3_Error_(SAGE Internal Error 58),
    BP3_Error_(SAGE Internal Error 69),
    BP3_Error_(SAGE Internal Error 60),
    BP3_Error_(PAK Provision: Already provisioned with a more recent URSR version),
    BP3_Error_(SAGE Internal Error 61),
    BP3_Error_(Insufficient memory for OEM ID),
    BP3_Error_(Invalid OEM ID size),
    BP3_Error_(Insufficient memory for operator ID),
    BP3_Error_(Invalid operator ID size),
    BP3_Error_(Invalid bp3.bin size),
    BP3_Error_(Operator ID field in bp3.bin not valid)
    BP3_Error_(Astra Internal Error),
    BP3_Error_(Astra Chip Info Error),
    BP3_Error_(Astra OTP ID Error),
    BP3_Error_(Astra Security Code Error),
    BP3_Error_(Astra Feature List Error),
    BP3_Error_(Astra Security Code Or Bond Option Error),
    BP3_Error_(Astra Invalid URSR Version),
    BP3_Error_(Astra Invalid Status Block Size),
    BP3_Error_(Astra Date Code Error),
    BP3_Error_(Invalid Operator Ping File Parameter),
    BP3_Error_(Invalid Operator Ping File Size),
    BP3_Error_(Corrupted Operator Ping File Detected),
    BP3_Error_(Invalid Operator Ping Message Version),
    BP3_Error_(Invalid Operator Ping Payload Type),
    BP3_Error_(Invalid Operator Ping Activation Message),
    BP3_Error_(Initial Operator Ping Continuity Count is zero),
    BP3_Error_(SAGE Internal Error 62),
    BP3_Error_(Continuity Count In Operator Ping Not Greater),
    BP3_Error_(SAGE Internal Error 63),
    BP3_Error_(SAGE Internal Error 64),
    BP3_Error_(Invalid Operator Public Key buff),
    BP3_Error_(Invalid Operator Public Key size),
    BP3_Error_(Invalid Bp3 TA Public Key buff),
    BP3_Error_(Invalid Bp3 TA Public Key size),
    BP3_Error_(Failed To Send Contact Loss Enforcement Invoked Msg),
    BP3_Error_(Basd Invalid Drm Bin File Parameter),
    BP3_Error_(Basd Invalid Drm Bin File Size),
    BP3_Error_(Basd Invalid Basd Bin File),
    BP3_Error_(Basd Invalid Operator Id Size In Basd Bin File),
    BP3_Error_(Basd Invalid Operator Id),
    BP3_Error_(Basd Operator Id Mismatch),
    BP3_Error_(Basd Invalid Public Ec Key Size In Basd Bin File),
    BP3_Error_(Basd Operator Public Ec Key Mismatch),
    BP3_Error_(Invalid BAS-D Buffer),
    BP3_Error_(Invalid BAS-D Buffer Size),
    BP3_Error_(Minimum Astra Version Not Met),
    BP3_Error_(Astra Internal Error 1),
    BP3_Error_(Astra Internal Error 2),
    BP3_Error_(Astra Internal Error 3),
    BP3_Error_(Astra Internal Error 4),
    BP3_Error_(Astra Internal Error 5),
    BP3_Error_(Astra Internal Error 6),
    BP3_Error_(Astra Internal Error 7),
    BP3_Error_(Astra Internal Error 8),
    BP3_Error_(Astra Internal Error 9),
    BP3_Error_(Astra Internal Error 10),
    BP3_Error_(Astra Internal Error 11),
    BP3_Error_(Astra Internal Error 12),
    BP3_Error_(Astra Internal Error 13),
    BP3_Error_(Astra Internal Error 14),
    BP3_Error_(Astra Internal Error 15),
    BP3_Error_(Astra Internal Error 16),
    BP3_Error_(Astra Internal Error 17),
    BP3_Error_(Astra Internal Error 18),
    BP3_Error_(Astra Internal Error 19),
    BP3_Error_(Astra Internal Error 20),
    BP3_Error_(Astra Internal Error 21),
    BP3_Error_(Astra Internal Error 22),
    BP3_Error_(Astra Internal Error 23),
    BP3_Error_(Astra Internal Error 24),
    BP3_Error_(Astra Internal Error 25),
    BP3_Error_(Astra Internal Error 26),
    BP3_Error_(Astra Internal Error 27),
    BP3_Error_(Astra Internal Error 28),
    BP3_Error_(Astra Internal Error 29),
    BP3_Error_(Astra Internal Error 30),
    BP3_Error_(Astra Internal Error 31),
    BP3_Error_(Astra Internal Error 32),
    BP3_Error_(Astra Internal Error 33),
    BP3_Error_(Astra Internal Error 34),
    BP3_Error_(Astra Internal Error 35),
    BP3_Error_(Astra Internal Error 36),
    BP3_Error_(Astra Internal Error 37),
    BP3_Error_(Astra Internal Error 38),
    BP3_Error_(Astra Internal Error 39),
    BP3_Error_(Astra Internal Error 40),
    BP3_Error_(Astra Internal Error 41),
    BP3_Error_(Astra Internal Error 42),
    BP3_Error_(Astra Internal Error 43),
    BP3_Error_(Astra Internal Error 44),
    BP3_Error_(Astra Internal Error 45),
    BP3_Error_(Astra Internal Error 46),
    BP3_Error_(Astra Internal Error 47),
    BP3_Error_(Astra Internal Error 48),
    BP3_Error_(Astra Internal Error 49),
    BP3_Error_(Astra Internal Error 50),
    BP3_Error_(Astra Internal Error 51),
    BP3_Error_(Astra Internal Error 52),
    BP3_Error_(Astra Internal Error 53),
    BP3_Error_(Astra Internal Error 54),
    BP3_Error_(Astra Internal Error 55),
    BP3_Error_(Astra Internal Error 56),
    BP3_Error_(Astra Internal Error 57),
    BP3_Error_(Astra Internal Error 58),
    BP3_Error_(Astra Internal Error 59),
    BP3_Error_(Astra Internal Error 60),
    BP3_Error_(Astra Internal Error 61),
    BP3_Error_(Astra Internal Error 62),
    BP3_Error_(Astra Internal Error 63),
    BP3_Error_(Astra Internal Error 64),
    BP3_Error_(Astra Internal Error 65),
    BP3_Error_(Astra Internal Error 66),
    BP3_Error_(Astra Internal Error 67),
    BP3_Error_(Astra Internal Error 68),
    BP3_Error_(Astra Internal Error 69),
    BP3_Error_(Astra Internal Error 70),
    BP3_Error_(Astra Internal Error 71),
    BP3_Error_(Astra Internal Error 72),
    BP3_Error_(Astra Internal Error 73),
    BP3_Error_(Astra Internal Error 74),
    BP3_Error_(Astra Internal Error 75),
    BP3_Error_(Astra Internal Error 76),
    BP3_Error_(Astra Internal Error 77),
    BP3_Error_(Astra Internal Error 78),
    BP3_Error_(Astra Internal Error 79),
    BP3_Error_(Astra Internal Error 80),
    BP3_Error_(Astra Internal Error 81),
    BP3_Error_(Astra Internal Error 82),
    BP3_Error_(Astra Internal Error 83),
    BP3_Error_(Astra Internal Error 84),
    BP3_Error_(Astra Internal Error 85),
    BP3_Error_(Astra Internal Error 86),
    BP3_Error_(Astra Internal Error 87),
    BP3_Error_(Astra Internal Error 88),
    BP3_Error_(Astra Internal Error 89),
    BP3_Error_(Astra Internal Error 90),
    BP3_Error_(Astra Internal Error 91),
    BP3_Error_(Astra Internal Error 92),
    BP3_Error_(Astra Internal Error 93),
    BP3_Error_(Astra Internal Error 94),
    BP3_Error_(Astra Internal Error 95),
    BP3_Error_(Astra Internal Error 96),
    BP3_Error_(Astra Internal Error 97),
    BP3_Error_(Astra Internal Error 98),
    BP3_Error_(Astra Internal Error 99),
    BP3_Error_(Astra Internal Error 100),
    BP3_Error_(Astra Internal Error 101),
    BP3_Error_(Astra Internal Error 102),
    BP3_Error_(Astra Internal Error 103),
    BP3_Error_(Astra Internal Error 104),
    BP3_Error_(Astra Internal Error 105),
    BP3_Error_(Astra Internal Error 106),
    BP3_Error_(Astra Internal Error 107),
    BP3_Error_(Astra Internal Error 108),
    BP3_Error_(Astra Internal Error 109),
    BP3_Error_(Astra Internal Error 110),
    BP3_Error_(Astra Internal Error 111),
    BP3_Error_(Astra Internal Error 112),
    BP3_Error_(Astra Internal Error 113),
    BP3_Error_(Astra Internal Error 114),
    BP3_Error_(Astra Internal Error 115),
    BP3_Error_(Astra Internal Error 116),
    BP3_Error_(Astra Internal Error 117),
    BP3_Error_(Astra Internal Error 118),
    BP3_Error_(Astra Internal Error 119),
    BP3_Error_(Astra Internal Error 120),
    BP3_Error_(Astra Internal Error 121),
    BP3_Error_(Astra Internal Error 122),
    BP3_Error_(Astra Internal Error 123),
    BP3_Error_(Astra Internal Error 124),
    BP3_Error_(Astra Internal Error 125),
    BP3_Error_(Astra Internal Error 126),
    BP3_Error_(Astra Internal Error 127),
    BP3_Error_(Astra Internal Error 128),
    BP3_Error_(Astra Internal Error 129),
    BP3_Error_(Astra Internal Error 130),
    BP3_Error_(Astra Internal Error 131),
    BP3_Error_(Astra Internal Error 132),
    BP3_Error_(Astra Internal Error 133),
    BP3_Error_(Astra Internal Error 134),
    BP3_Error_(Astra Internal Error 135),
    BP3_Error_(Astra Internal Error 136),
    BP3_Error_(Astra Internal Error 137),
    BP3_Error_(Astra Internal Error 138),
    BP3_Error_(Astra Internal Error 139),
    BP3_Error_(Astra Internal Error 140),
    BP3_Error_(Astra Internal Error 141),
    BP3_Error_(Astra Internal Error 142),
    BP3_Error_(Astra Internal Error 143),
    BP3_Error_(Astra Internal Error 144),
    BP3_Error_(Astra Internal Error 145),
    BP3_Error_(Astra Internal Error 146),
    BP3_Error_(Astra Internal Error 147),
    BP3_Error_(Astra Internal Error 148),
    BP3_Error_(Astra Internal Error 149),
    BP3_Error_(Astra Internal Error 150),
    BP3_Error_(Astra Internal Error 151),
    BP3_Error_(Astra Internal Error 152),
    BP3_Error_(Astra Internal Error 153),
    BP3_Error_(Astra Internal Error 154),
    BP3_Error_(Astra Internal Error 155),
    BP3_Error_(Astra Internal Error 156),
    BP3_Error_(Astra Internal Error 157),
    BP3_Error_(Astra Internal Error 158),
    BP3_Error_(Astra Internal Error 159),
    BP3_Error_(Astra Internal Error 160),
    BP3_Error_(Astra Internal Error 161),
    BP3_Error_(Astra Internal Error 162),
    BP3_Error_(Astra Internal Error 163),
    BP3_Error_(Astra Internal Error 164),
    BP3_Error_(Astra Internal Error 165),
    BP3_Error_(Astra Internal Error 166),
    BP3_Error_(Astra Internal Error 167),
    BP3_Error_(Astra Internal Error 168),
    BP3_Error_(Astra Internal Error 169),
    BP3_Error_(Astra Internal Error 170),
    BP3_Error_(Astra Internal Error 171),
    BP3_Error_(Astra Internal Error 172),
    BP3_Error_(Astra Internal Error 173),
    BP3_Error_(Astra Internal Error 174),
    BP3_Error_(Astra Internal Error 175),
    BP3_Error_(Astra Internal Error 176),
    BP3_Error_(Astra Internal Error 177),
    BP3_Error_(Astra Internal Error 178),
    BP3_Error_(Astra Internal Error 179),
    BP3_Error_(Astra Internal Error 180),
    BP3_Error_(Astra Internal Error 181),
    BP3_Error_(Astra Internal Error 182),
    BP3_Error_(Astra Internal Error 183),
    BP3_Error_(Astra Internal Error 184),
    BP3_Error_(Astra Internal Error 185),
    BP3_Error_(Astra Internal Error 186),
    BP3_Error_(Astra Internal Error 187),
    BP3_Error_(Astra Internal Error 188),
    BP3_Error_(Astra Internal Error 189),
    BP3_Error_(Astra Internal Error 190),
    BP3_Error_(Astra Internal Error 191),
    BP3_Error_(Astra Internal Error 192),
    BP3_Error_(Astra Internal Error 193),
    BP3_Error_(Astra Internal Error 194),
    BP3_Error_(Astra Internal Error 195),
    BP3_Error_(Astra Internal Error 196),
    BP3_Error_(Astra Internal Error 197),
    BP3_Error_(Astra Internal Error 198),
    BP3_Error_(Astra Internal Error 199),
    BP3_Error_(Astra Internal Error 200),
    BP3_Error_(Astra Internal Error 201),
    BP3_Error_(Astra Internal Error 202),
    BP3_Error_(Astra Internal Error 203),
    BP3_Error_(Astra Internal Error 204),
    BP3_Error_(Astra Internal Error 205),
    BP3_Error_(Astra Internal Error 206),
    BP3_Error_(Astra Internal Error 207),
    BP3_Error_(Astra Internal Error 208),
    BP3_Error_(Astra Internal Error 209),
    BP3_Error_(Astra Internal Error 210),
    BP3_Error_(Astra Internal Error 211),
    BP3_Error_(Astra Internal Error 212),
    BP3_Error_(Astra Internal Error 213),
    BP3_Error_(Astra Internal Error 214),
    BP3_Error_(Astra Internal Error 215),
    BP3_Error_(Astra Internal Error 216),
    BP3_Error_(Astra Internal Error 217),
    BP3_Error_(Astra Internal Error 218),
    BP3_Error_(Astra Internal Error 219),
    BP3_Error_(Astra Internal Error 220),
    BP3_Error_(Astra Internal Error 221),
    BP3_Error_(Astra Internal Error 222),
    BP3_Error_(Astra Internal Error 223),
    BP3_Error_(Astra Internal Error 224),
    BP3_Error_(Astra Internal Error 225),
    BP3_Error_(Astra Internal Error 226),
    BP3_Error_(Astra Internal Error 227),
    BP3_Error_(Astra Internal Error 228),
    BP3_Error_(Astra Internal Error 229),
    BP3_Error_(Astra Internal Error 230),
    BP3_Error_(Astra Internal Error 231),
    BP3_Error_(Astra Internal Error 232),
    BP3_Error_(Astra Internal Error 233),
    BP3_Error_(Astra Internal Error 234),
    BP3_Error_(Astra Internal Error 235),
    BP3_Error_(Astra Internal Error 236),
    BP3_Error_(Astra Internal Error 237),
    BP3_Error_(Astra Internal Error 238),
    BP3_Error_(Astra Internal Error 239),
    BP3_Error_(Astra Status Block Buffer Not Present),
    BP3_Error_(Astra Status Block Buffer Size Invalid)
};
#endif

// DPC-specific constants
#define BP3_DPC_FEATURE_GENET_0_MASK      0x00000002
#define BP3_DPC_FEATURE_GENET_1_MASK      0x00000004
#define BP3_DPC_FEATURE_PCIE_0_MASK       0x00000008
#define BP3_DPC_FEATURE_PCIE_1_MASK       0x00000010
#define BP3_DPC_FEATURE_SATA_MASK         0x00000020
#define BP3_DPC_FEATURE_VICE_MASK         0x00000100
#define BP3_DPC_FEATURE_HDMI_RX_MASK      0x00000200
#define BP3_DPC_FEATURE_MTSIF_MASK        0x00000400
#define BP3_DPC_FEATURE_WBDC_MASK         0x00010000
#define BP3_DPC_FEATURE_WTB_6E_MASK       0x00020000

#define BP3_DPC_HW_INTERFACE_VALID_MASK   0x00000001
#define BP3_DPC_LINUX_FEATURES_MASK       0x0000003E
#define BP3_DPC_NEXUS_FEATURES_MASK       0x00000700
#define BP3_DPC_WIFI_FEATURES_MASK        0x00030000
#define BP3_DPC_OTHER_FEATURES_MASK       ~(BP3_DPC_WIFI_FEATURES_MASK | BP3_DPC_NEXUS_FEATURES_MASK | BP3_DPC_LINUX_FEATURES_MASK | BP3_DPC_HW_INTERFACE_VALID_MASK)

#ifdef SAGE_SUPPORT
// SCO-specific constants
const char * const sBamProgrammingStatus[] = {
    "Successful",
    "Error (MSP log generated)",
    "Completed with final CRC error",
    "Already programmed",
    "A general error occurred",
    "Unknown status"
};
const char * const sMspProgrammingStatus[] = {
    "Not started",
    "Already programmed",
    "In progress",
    "Failed",
    "Successful",
    "Unknown status"
};
#define BP3_BAM_LOG_PRINT_WORDS_PER_ROW     4
#define BP3_MAX_FILE_NAME_LENGTH            256
#define BP3_COMPANY_NAME_STRING_LENGTH      64
static const char  *sUnknownIdStr = "Unknown ID";
static const char  *msp_log_file_name =     "bml.bin";
static const char  *otpip_log_file_name =   "bol.bin";
static const char  *sage_log_file_name =    "bsl.bin";
static const char  *recovery_log_file_name = "brl.bin";
static const char  *otpip_standalone_log_file_name =   "otpip_log.bin";
static const char  *recovery_standalone_log_file_name = "recovery_log.bin";

typedef enum
{
    BP3_BamMspProgrammingStatus_eNotStarted = 0,
    BP3_BamMspProgrammingStatus_eBamAlreadyProgrammed,
    BP3_BamMspProgrammingStatus_eInProgress,
    BP3_BamMspProgrammingStatus_eFailed,
    BP3_BamMspProgrammingStatus_eSuccess,
    BP3_BamMspProgrammingStatus_eMax
} BP3_BamMspProgrammingStatus_e;
#endif /* #ifdef SAGE_SUPPORT */

//#define BP3_DEBUG_DUMP  1
#ifdef BP3_DEBUG_DUMP
#define BP3_DEBUG_DUMP_BYTES_PER_ROW    4
#define BP3_DEBUG_DUMP_PRINT_STRING_MAX_BYTES   256
static void BP3_MsgPrintBuf(const char *pBufferName, const uint8_t *pBuff, uint32_t bufferSize)
{
    uint32_t    bytesPerRow = BP3_DEBUG_DUMP_BYTES_PER_ROW;
    uint32_t    numFullRows = bufferSize / bytesPerRow;
    uint32_t    remainingBytes = bufferSize % bytesPerRow;
    uint32_t    i, j;
    char        printString[BP3_DEBUG_DUMP_PRINT_STRING_MAX_BYTES] = {0};
    char       *pCurrentPrintString = NULL;

    if(pBufferName == NULL || pBuff == NULL || bufferSize == 0)
    {
        printf("Invalid debug print parameter(s) =  pBufferName = '%p'   pBuff = '%p'   bufferSize = '%u' \n", pBufferName, pBuff, bufferSize);
        return;
    }

    printf("#############################################################\n");
    printf(" %s: Printing %s (at %p (%d bytes): \n", BSTD_FUNCTION, pBufferName, pBuff, bufferSize);
    for (i = 0; i < numFullRows; i++)
    {
        memset(printString, 0, sizeof(printString));
        pCurrentPrintString = printString;

        pCurrentPrintString += sprintf(pCurrentPrintString, "    ");
        for (j = 0; j < BP3_DEBUG_DUMP_BYTES_PER_ROW; j++)
        {
           pCurrentPrintString += sprintf(pCurrentPrintString, "0x%02X ", pBuff[i*bytesPerRow + j]);
        }
        pCurrentPrintString += sprintf(pCurrentPrintString, "\n");
        printf("%s", printString);
    }

    if (remainingBytes > 0)
    {
        memset(printString, 0, sizeof(printString));
        pCurrentPrintString = printString;

        pCurrentPrintString += sprintf(pCurrentPrintString, "    ");
        for (j = 0; j < remainingBytes; j++)
        {
            pCurrentPrintString += sprintf(pCurrentPrintString, "0x%02X ", pBuff[i*bytesPerRow + j]);
        }
        pCurrentPrintString += sprintf(pCurrentPrintString, "\n");
        printf("%s", printString);
    }

    printf("#############################################################\n");
    return;
}
#endif


#if !defined(BP3_TELCO_SUPPORT)
BDBG_MODULE(bp3_curl);

extern bp3featuresStruct bp3_features[];
#endif // #if !defined(BP3_TELCO_SUPPORT)

typedef struct inputfile_params_t {
  char user[256];
  char password[256];
  char portal[256];
  char key[256];
  char license[256];
  char resportal[256];
  char cacert[256];
} inputfile_params;

static long response_code = 0;
static char *g_cacert_file = NULL;

static const char *get_ca_bundle_path(void)
{
  /* Explicit CLI option or config file setting */
  if (g_cacert_file && g_cacert_file[0] != '\0')
  {
    if (access(g_cacert_file, R_OK) == 0)
      return g_cacert_file;
    else
      printf("Warning: specified CA certificate file '%s' is not accessible\n", g_cacert_file);
  }

  /* Fallback CA bundle locations */
  static const char * const standard_ca_paths[] = {
    "/etc/ssl/certs/cert.pem",            /* Broadcom RefSDK, Alpine, OpenSSL standard */
    "/etc/ssl/certs/ca-certificates.crt", /* Debian, Ubuntu, OpenEmbedded / Yocto, RDK */
  };
  for (size_t i = 0; i < sizeof(standard_ca_paths)/sizeof(standard_ca_paths[0]); i++)
  {
    if (access(standard_ca_paths[i], R_OK) == 0)
      return standard_ca_paths[i];
  }

  /* Fallback to libcurl built-in compile-time default */
  return NULL;
}

typedef struct _curl_memory_t {
  uint8_t *memory;
  curl_off_t size;
  curl_off_t position;
} curl_mem_t;

static size_t write_mem_callback(void *contents, size_t size, size_t nmemb, void *userp)
{
  size_t realsize = size * nmemb;
  curl_mem_t *mem = (curl_mem_t *) userp;

  mem->memory = realloc(mem->memory, mem->size + realsize + 1);
  if(mem->memory == NULL) {
    /* out of memory! */
    perror("not enough memory (realloc returned NULL)");
    return 0;
  }

  memcpy(&(mem->memory[mem->size]), contents, realsize);
  mem->size += realsize;
  mem->memory[mem->size] = 0;

  return realsize;
}

#if CURL_AT_LEAST_VERSION(7,56,0)
static size_t read_mem_callback(char *buffer, size_t size, size_t nitems, void *arg)
{
  curl_mem_t *p = (curl_mem_t *) arg;
  curl_off_t realsize = p->size - p->position;

  nitems *= size;
  if (realsize > (curl_off_t) nitems)
    realsize = nitems;
  if(realsize)
    memcpy(buffer, p->memory + p->position, (size_t)realsize);
  p->position += realsize;
  return realsize;
}

static void reset(CURL *curl, curl_mime **multipart) {
  curl_mime_free(*multipart);
  *multipart = NULL;
#else
static void reset(CURL *curl, struct curl_httppost **post, struct curl_httppost **last) {
  curl_formfree(*post);
  *post = NULL;
  *last = NULL;
#endif
  curl_easy_reset(curl);
  //show messages for debugging
//  (void)curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);

  // SSL

  if (curl) {
      /* coverity[CHECKED_RETURN] cannot fail: non-NULL handle (checked above) and constant long-value option. */
      (void)curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
      /* coverity[CHECKED_RETURN] cannot fail: non-NULL handle (checked above) and constant long-value option. */
      (void)curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);

      const char *ca_bundle = get_ca_bundle_path();
      if (ca_bundle != NULL) {
          /* coverity[CHECKED_RETURN] cannot fail: non-NULL handle (checked above) and valid path */
          (void)curl_easy_setopt(curl, CURLOPT_CAINFO, ca_bundle);
      }
  }
}

static inline void* coverity_cast(void *ptr) { // dummy function to make coverity happy
  return ptr;
}

#define DATE_PREFIX "date:"
#define DATE_PREFIX_LEN (sizeof(DATE_PREFIX) - 1)

static inline bool is_date_header(const char *buffer, size_t len)
{
    return len >= DATE_PREFIX_LEN && !strncasecmp(buffer, DATE_PREFIX, DATE_PREFIX_LEN);
}

#define DATE_BUF_SIZE 128
static size_t header_date_callback(char *buffer, size_t size, size_t nitems, void *userdata)
{
    time_t *portal_time = (time_t *)userdata;
    size_t len = size * nitems;

    if (is_date_header(buffer, len))
    {
        const char *value = buffer + DATE_PREFIX_LEN;
        size_t value_len = len - DATE_PREFIX_LEN;
        while (value_len > 0 && *value == ' ')
        {
            value++;
            value_len--;
        }

        while (value_len > 0 && (value[value_len-1] == '\r' || value[value_len-1] == '\n'))
            value_len--;

        char value_buf[DATE_BUF_SIZE];
        if (value_len >= sizeof(value_buf))
            value_len = sizeof(value_buf) - 1;

        memcpy(value_buf, value, value_len);
        value_buf[value_len] = '\0';

        *portal_time = curl_getdate(value_buf, NULL);
    }

    return len;
}

/* Fetch the portal's Date header via a throwaway handle, without touching
 * the system clock yet. Verification is disabled only on this probe,
 * since a wrong clock is what makes verification fail (error 60) later. */
static time_t fetch_portal_date(const char *portal)
{
    if (portal == NULL)
    {
        printf("Error: portal is NULL\n");
        return (time_t)-1;
    }

    CURL *probe = curl_easy_init();
    if (probe == NULL)
    {
        printf("Error: curl_easy_init failed\n");
        return (time_t)-1;
    }

    time_t portal_time = (time_t)-1;
    (void)curl_easy_setopt(probe, CURLOPT_URL, portal);
    (void)curl_easy_setopt(probe, CURLOPT_SSL_VERIFYPEER, 0L);
    (void)curl_easy_setopt(probe, CURLOPT_SSL_VERIFYHOST, 0L);
    (void)curl_easy_setopt(probe, CURLOPT_NOBODY, 1L); /* HEAD -- headers only */
    (void)curl_easy_setopt(probe, CURLOPT_HEADERFUNCTION, header_date_callback);
    (void)curl_easy_setopt(probe, CURLOPT_HEADERDATA, coverity_cast(&portal_time));

    CURLcode rc = curl_easy_perform(probe);
    if (rc || portal_time == -1)
        printf("Warning: failed to retrieve date from portal %s: %s (%d)\n", portal, curl_easy_strerror(rc), rc);

    curl_easy_cleanup(probe);

    return portal_time;
}

static void set_clock_from_portal_time(time_t portal_time)
{
    char timebuf[64];
    struct tm tm_buf;

    strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S UTC", gmtime_r(&portal_time, &tm_buf));
    printf("Setting system date to '%s'\n", timebuf);

    struct timespec ts = {.tv_sec = portal_time};
    clock_settime(CLOCK_REALTIME, &ts);
}

#if CURL_AT_LEAST_VERSION(7,56,0)
#define ADD_PART(name, fmt, ...) \
    part = curl_mime_addpart(multipart); \
    curl_mime_name(part, name); \
    snprintf(buf, sizeof(buf), fmt, __VA_ARGS__); \
    curl_mime_data(part, buf, CURL_ZERO_TERMINATED);
#else
#define ADD_PART(name, fmt, ...) \
    snprintf(buf, sizeof(buf), fmt, __VA_ARGS__); \
    curl_formadd(&post, &last, \
      CURLFORM_COPYNAME, name, \
      CURLFORM_COPYCONTENTS, buf, CURLFORM_END);
#endif

static bool isNumber(const char* str, const bool commaOK) {
  for (int i = 0, l = strlen(str); i < l; i++)
    if (!isdigit(str[i]) && (!commaOK || str[i] != ','))
      return false;
  return true;
}

/* somehow, termios.h APIs are not visible, so have to declare them here! */
/* Put the state of FD into *TERMIOS_P.  */
extern int tcgetattr (int __fd, struct termios *__termios_p);
/* Set the state of FD to *TERMIOS_P.
   Values for OPTIONAL_ACTIONS (TCSA*) are in <bits/termios.h>.  */
extern int tcsetattr (int __fd, int __optional_actions,
              const struct termios *__termios_p);
static void getinput(char *input, char *prompt)
{
  int i = 0;
  char c, asterisk = '*';
  struct termios t_old, t_new;

  printf("%s", prompt);
  tcgetattr(STDIN_FILENO, &t_old);
  t_new = t_old;
  t_new.c_lflag &= ~(ICANON | ECHO);
  t_new.c_cc[VMIN] = 1;
  t_new.c_cc[VTIME] = 0;
  tcsetattr (STDIN_FILENO, TCSAFLUSH, &t_new);

  while (read (STDIN_FILENO, &c, 1) && (isalnum(c) || ispunct(c))
     && i < 256 - 2)
  {
    input[i++] = c;
    if (write (STDOUT_FILENO, &asterisk, 1) != 1)
    {
      perror("Failed to write to stdout");
    }
  }

  input[i] = 0;
  tcsetattr(STDIN_FILENO, TCSANOW, &t_old);
  printf("\n");
}

static int parse_provision_file(const char *filename, inputfile_params *params)
{
  FILE *f = fopen(filename, "r");
  if (!f) {
    BDBG_MSG(("unable to open %s", filename));
    return -1;
  }
  params->user[0] = '\0';
  params->password[0] = '\0';
  params->key[0] = '\0';
  params->license[0] = '\0';
  params->portal[0] = '\0';
  params->resportal[0] = '\0';
  params->cacert[0] = '\0';
  while (!feof(f)) {
    char buf[256];
    unsigned len;
    if (fgets(buf, sizeof(buf), f) != NULL)
    {
      len = strlen(buf);
      if (len && buf[len-1] == '\n') buf[--len] = 0;
      if (len && buf[len-1] == '\r') buf[--len] = 0;
      if (strstr(buf, "portal: ") == buf) {
        const char *portal = &buf[8];
        memcpy(params->portal, portal, strlen(portal)+1);
      }
      else if (strstr(buf, "user: ") == buf) {
        const char *user = &buf[6];
        memcpy(params->user, user, strlen(user)+1);
      }
      else if (strstr(buf, "password: ") == buf) {
        const char *password = &buf[10];
        memcpy(params->password, password, strlen(password)+1);
      }
      else if (strstr(buf, "key: ") == buf) {
        const char *key = &buf[5];
        memcpy(params->key, key, strlen(key)+1);
      }
      else if (strstr(buf, "license: ") == buf) {
        const char *license = &buf[9];
        memcpy(params->license, license, strlen(license)+1);
      }
      else if (strstr(buf, "cacert: ") == buf) {
        const char *cacert = &buf[8];
        memcpy(params->cacert, cacert, strlen(cacert)+1);
      }
    }
  }
  fclose(f);
  return 0;
}

void randomWaitToRetry()
{
    /* coverity[DC.WEAK_CRYPTO] rand() used for delay, not security-critical */
    int delayTime = rand()%600+60;
    BKNI_Sleep(delayTime*1000); /* resserver is down, so wait random number of secs from 60 secs to 600 seconds, to retry */
}

int _usage(const char *appName)
{
  printf("\nusage:\n");
#if defined(BP3_TELCO_SUPPORT)
  printf("%s status [-feature <id>]\n", appName);
  printf("  list features already provisioned on this device\n\n");
  printf("  where:\n"
         "    -feature: specific feature id\n");
  printf("  Example: %s status -feature 0\n\n", appName);
#else // #if defined(BP3_TELCO_SUPPORT)
  printf("%s status\n", appName);
#endif // #if defined(BP3_TELCO_SUPPORT)
  printf("%s service [-A ip_address] [-P port_number] [-S]\n", appName);
  printf("  Run bp3 in host service mode, aka bp3 host. Optionally specify the ip address if more than one NIC,\n");
  printf("  port number if not the default 80 (if 443, implies -S),\n");
  printf("  and enable SSL (requires server.pem in the current folder).\n\n");
#if !defined(BP3_TELCO_SUPPORT)
  printf("%s provision\n", appName);
  printf("  provisions the device using input file bp3.provision.config\n\n");
#endif // #if !defined(BP3_TELCO_SUPPORT)
  printf("%s provision [-portal <server url> | -resportal <res server portal>] [ -key <key> ] [ -cacert <ca cert path> ] -license <comma delimited license IDs>\n", appName);
  printf("  where:\n"
         "    -portal: bp3 portal site\n"
         "    -resportal: bp3 reservation portal site\n"
         "    -key: your 32 digit API key from your bp3 portal user account\n"
         "    -license: license ID to provision with\n"
         "    -cacert: optional custom CA certificate bundle path\n"
         "  Note: key option is available only after License Portal March 2018 release.\n"
         "        If key is omitted, bp3 will prompt you for user/password\n");
  printf("  Example: %s provision -portal https://bp3.broadcom.com -key e906224b7cca497da11c1433c7157d4f -license 3,4\n\n", appName);
#if defined(BP3_TELCO_SUPPORT)
  printf("%s provision pak -name <file name> | -portal <server url> [ -key <key> ] [ -cacert <ca cert path> ] -license <license ID>\n", appName);
  printf("  provisions the device using PAK license\n"
         "  where:\n"
         "    -name: *.bin file (should be present at BP3 license files directory)\n"
         "    -portal: bp3 portal site\n"
         "    -key: your 32 digit API key from your bp3 portal user account\n"
         "    -license: a PAK license IDs to download\n"
         "    -cacert: optional custom CA certificate bundle path\n"
         "  Note: key option is available only after License Portal March 2018 release.\n"
         "        If key is omitted, bp3 will prompt you for user/password\n\n");
  printf("%s restore [-dump] -name <file name>\n", appName);
  printf("  restores the device using bp3.bin file (should be present at BP3 license files directory)\n");
  printf("    -dump: dumps bp3.bin to the file\n\n");
#else
  printf("%s provision pak\n", appName);
  printf("  provisions the device using pak.bin\n\n");
#endif // #if defined(BP3_TELCO_SUPPORT)
#if !defined(BP3_TELCO_SUPPORT)
  printf("%s otpip_log [-portal <server url> [ -key <key> ] [ -cacert <ca cert path> ]\n", appName);
  printf("  upload OTP/IP log. Options -portal and -key have the same meaning as above\n");
#ifdef SAGE_SUPPORT
  printf("\n%s bam process [-f <BAM SUIF file name> -v]\n", appName);
  printf("  Processes a BAM SUIF file.\n"
         "  where:\n"
         "    -f: full path and name of BAM SUIF file to be processed\n"
         "    -v: verbose logs (includes MSP log, OTP/IP log, and SAGE log data)\n"
         "  Notes: If not provided, default BAM SUIF file name is bam.bin.\n"
         "         As applicable, creates/overwrites %s, %s,\n"
         "         %s, and %s files.\n\n", msp_log_file_name, otpip_log_file_name, sage_log_file_name, recovery_log_file_name);
  printf("%s bam otpiplog [-v]\n", appName);
  printf("  Retrieves standalone OTP/IP log if BAM is already programmed. \n"
         "  where:\n"
         "    -v: verbose logs, including outputting log to terminal\n"
         "  Note: Log is stored in %s file. \n", otpip_standalone_log_file_name);
  printf("\n%s bam recoverylog  [-f <BAM SUIF file name> -v]\n", appName);
  printf("  Retrieves standalone recovery log if BAM is already programmed. \n"
         "  where:\n"
         "    -f: full path and name of BAM SUIF file for which a recovey log is required\n"
         "    -v: verbose logs, including outputting log to terminal\n"
      "  Note: Log is stored in %s file. \n", recovery_standalone_log_file_name);
#endif /* #ifdef SAGE_SUPPORT */
#endif // #if !defined(BP3_TELCO_SUPPORT)
  printf("\n");
  return -1;
}

#if !defined(BP3_TELCO_SUPPORT)
static void printLics(uint32_t num, uint32_t* lics)
{
  for (uint32_t i = 0; i < num - 1; i++)
    BP3_PRINTF("%d, ", lics[i]);
  if (num > 1)
    BP3_PRINTF("and ");
  BP3_PRINTF("%d\n", lics[num - 1]);
}

static void printLicenses(uint32_t* lics, uint32_t num, uint32_t* paks, uint32_t numPaks)
{
  if ((num == 0 || !lics) && (numPaks == 0 || !paks)) return;
  if (num > 0 && lics) {
    BP3_PRINTF("BP3 license%s used to provision the part %s: ", num > 1 ? "s": "", num > 1 ? "were" : "was");
    printLics(num, lics);
  }
  if (numPaks > 0 && paks) {
    BP3_PRINTF("PAK license%s used to provision the part %s: ", numPaks > 1 ? "s": "", numPaks > 1 ? "were" : "was");
    printLics(numPaks, paks);
  }
}
#endif // #if !defined(BP3_TELCO_SUPPORT)

#if defined(BP3_TELCO_SUPPORT)
static int __status_regular()
{
	int rc;
	unsigned int enabled;
	char feature_status[FEATURE_LIST_EXTENDED_BITS];
	uint8_t *feature_list;
	uint32_t feature_list_size;

	rc = BP3_SEC_HAL_GetFeaturesStatus(&feature_list, &feature_list_size);
	if (!rc) {
		for(int i = 0; i < (feature_list_size * 8); i++) {
			unsigned char mask = (1 << (i % 8));
			enabled = ((feature_list[i / 8] & mask) ? 1 : 0);
			if (enabled) {
				snprintf(feature_status, sizeof(feature_status), "[%d]:[%s]:[%s]\n",
					i, bp3_get_feature_name(i), ((1 == enabled) ? "ENABLED" : "DISABLED"));
				printf("%s", feature_status);
			}
		}

		free(feature_list);
	}

	return rc;
}

static void print_chip_licenses(uint32_t *license_ids_list, uint32_t license_ids_list_size, uint32_t *pak_license_ids_list, uint32_t pak_license_ids_list_size)
{
  // License ids
  printf("License IDs List: [");
  if (!license_ids_list_size)
    printf("None");
  else
  {
    printf("%u", license_ids_list[0]);
    for (int i = 1; i < license_ids_list_size; i++)
    {
      printf(",%u", license_ids_list[i]);
    }
  }
  printf("]\n");


  // PAK license ids
  printf("PAK License IDs List: [");
  if (!pak_license_ids_list_size)
    printf("None");
  else
  {
    printf("%u", pak_license_ids_list[0]);
    for (int i = 1; i < pak_license_ids_list_size; i++)
    {
      printf(",%u", pak_license_ids_list[i]);
    }
  }
  printf("]\n");
}

static int __status_full(bool status_variant)
{
  int rc;
  uint8_t feature_list[FEATURE_LIST_EXTENDED_BITS >> 3];
  uint32_t feature_list_size = sizeof(feature_list);
  uint32_t product_id;
  uint32_t security_code;
  uint32_t bond_option;
  bool provisioned;
  uint8_t *chip_sn = NULL;
  uint32_t chip_sn_size = 0;
  char feature_status[256];
  unsigned int enabled;

  rc = BP3_SEC_HAL_GetChipInfoEx(feature_list, feature_list_size,
                                 &product_id, &security_code, &bond_option, &provisioned, &chip_sn, &chip_sn_size);
  BP3_CHECK_ERROR(rc, "Unable to read chip information\n")

  printf("------------------------\n");

  printf("Chip SN: ");
  if (chip_sn && chip_sn_size) {
    for(int i = 0; i < chip_sn_size; i++) {
      printf("%02X", chip_sn[i]);
    }
  } else {
    printf("n/a");
  }
  printf("\n");

  printf("Product ID: 0x%08x\n", product_id);
  printf("Provisioned: %s\n", provisioned ? "true" : "false");
  if (provisioned)
  {
    uint32_t license_ids_list[32], license_ids_list_size, pak_license_ids_list[32], pak_license_ids_list_size;

    rc = BP3_SEC_HAL_GetChipLicenses(license_ids_list, &license_ids_list_size, pak_license_ids_list, &pak_license_ids_list_size);   
    if (!rc) {
      print_chip_licenses(license_ids_list, license_ids_list_size, pak_license_ids_list, pak_license_ids_list_size);
    } else if (rc == -EOPNOTSUPP) {
      // If not supported by kernel driver (EOPNOTSUPP) such in the case of a non-smc board
      // just continue without printing or returning error.
      rc = 0;
    } else {
      // Other error
      printf("Error: Unable to read chip licenses\n");
    }
  }
  printf("------------------------\n");

  if (status_variant) {
    __status_regular();
  } else {
    for(int i = 0; i < (feature_list_size * 8); i++) {
      unsigned char mask = (1 << (i % 8));
      enabled = ((feature_list[i / 8] & mask) ? 1 : 0);
      if (enabled) {
        snprintf(feature_status, sizeof(feature_status), "[%d]:[%s]:[%s]\n",
                 i, bp3_get_feature_name(i), ((1 == enabled) ? "ENABLED" : "DISABLED"));
        printf("%s", feature_status);
      }
    }
  }
  if (feature_list[BP3_FEATURE_MAX_NUM_CPU/8]) {
    printf("Max number of CPUs: %d\n", feature_list[BP3_FEATURE_MAX_NUM_CPU/8]);
  }

leave:

  if (chip_sn) {
    free(chip_sn);
  }

  return rc;
}

int status(int argc, char *argv[])
{
	int rc;
	unsigned int enabled;
	int feature = -1;
	char feature_status[256];
	static struct option long_options[] = {
		{ "feature",  required_argument, 0,  'f' },
		{ "alt",  0, 0,  'a' },
		{ 0, 0, 0, 0 } };
	int long_index = 0;

	if (2 == argc) {
		return __status_full(1);
	}

	while((rc = getopt_long_only(argc, argv, "", long_options, &long_index )) != -1) {
		switch(rc)
		{
		case 'a':
			return __status_full(0);
		case 'f':
			if (optarg) {
				feature = atoi(optarg);
			}
			break;
		default:
			rc = _usage(argv[0]);
			goto leave;
		}
	}

	if (0 > feature || BP3_FEATURE_MAX <= feature) {
		rc = (-EINVAL);
		goto leave;
	}

	enabled = 0;
	rc = BP3_SEC_HAL_IsFeatureEnabled(feature, &enabled);
	if (!rc) {
		snprintf(feature_status, sizeof(feature_status), "[%d]:[%s]:[%s]\n",
			feature, bp3_get_feature_name(feature), ((1 == enabled) ? "ENABLED" : "DISABLED"));
		printf("%s", feature_status);
	}

leave:
	return rc;
}
#else // #if defined(BP3_TELCO_SUPPORT)
int status()
{
  FREE_OUTPUT
  Bp3Status status;
  int rc = bp3_get_status(&status, nexus_get_bp3_bin_file_name(), nexus_get_bp3_bin_file_path());

  if (status.features) {
    BP3_PRINTF("UId = 0x%08x%08x\n\n", status.otpIdHi, status.otpIdLo);
    for (int i = 0; status.features[i].ipOwner != NULL; i++)
      BP3_PRINTF("%s - %s %s%s\n", status.features[i].ipOwner, status.features[i].name, status.features[i].value ? status.features[i].value : "",
          strcmp(status.features[i].name, "URSR Version") == 0 || status.features[i].value ? "" : status.features[i].enabled ? "[Enabled]" : "[Disabled]");
    BP3_PRINTF("\nprodId: 0x%08x, chip type: %s\n",status.prodId, status.chipType);
    BP3_PRINTF("bondOption: %d\n", status.bondOption);
    if (status.bondOption == 0)
      BP3_PRINTF("provisioned = %s\n",status.provisioned ? "true" : "false");
  }
  if (status.info)
    BP3_PRINTF("%s", status.info);
  printLicenses(status.bp3Lics, status.bp3Num, status.pakLics, status.pakNum);

  bp3_free_status(&status);

  return rc;
}
#endif // #if defined(BP3_TELCO_SUPPORT)

enum api_ver {v0 = 0, v1};

#define SET_API_KEY \
    if (headers) { \
      curl_slist_free_all(headers); \
      headers = NULL; \
    } \
    snprintf(buf, sizeof(buf), "Authorization: bearer %s", apitoken); \
    headers = curl_slist_append(headers, buf); \
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */ \
    (void)curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

#if defined(BP3_TELCO_SUPPORT)
int bp3_restore(int argc, char *argv[])
{
	FREE_OUTPUT
	int long_index = 0, rc = 0, dump = 0;
	char *fname = "bp3.bin";
	static struct option long_options[] = {
		{"name",  required_argument, 0, 'n' },
		{"dump", 0, 0, 'd' },
		{0, 0, 0, 0}
	};
	unsigned int status = 0;

	while((rc = getopt_long_only(argc, argv, "n", long_options, &long_index )) != -1) {
		switch(rc)
		{
		case 'n':
			if (optarg) {
				fname = optarg;
			}
			break;
		case 'd':
			status = dump = 1;
			break;
		default:
			rc = _usage(argv[0]);
			goto leave;
		}
	}

	rc = BP3_SEC_HAL_RestoreBp3bin(fname, &status);
  if (rc) {
    BP3_PRINTF("BP3.bin %s failed - RPC error (error code %d)\n", dump ? "dump" : "restore", rc);
  } else {
    if (status) {
      BP3_PRINTF("BP3.bin %s failed (error code %d)\n", dump ? "dump" : "restore", status);
    } else {
      BP3_PRINTF("BP3.bin %s succeeded\n", dump ? "dumping" : "restoration");
    }
  }

leave:
	return rc ? rc : (int)status;
}

static char *pak_download(char *server, char *apikey, char *license)
{
	static char fname[128];
	FREE_OUTPUT
	char buf[2048];
	char apiVersion[] = "v1";
	curl_global_init(CURL_GLOBAL_ALL);
	/* get a curl handle */
	CURL *curl = curl_easy_init();
	if (curl == NULL) {
		perror("Error: curl_easy_init failed\n");
		return NULL;
	}

	struct curl_slist *headers = NULL;
	int rc = 0;
#if CURL_AT_LEAST_VERSION(7,56,0)
	curl_mime *multipart = NULL;
	reset(curl, &multipart);
#else
	struct curl_httppost* post = NULL;
	struct curl_httppost* last = NULL;
	reset(curl, &post, &last);
#endif

	curl_mem_t cmt;
	memset(&cmt, 0, sizeof(curl_mem_t));
#ifdef CURL_VERBOSE_MODE
	/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
	(void)curl_easy_setopt(curl, CURLOPT_DEBUGFUNCTION, __curl_trace);
	/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
	(void)curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);
#endif

	/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
	(void)curl_easy_setopt(curl, CURLOPT_COOKIEFILE, "/tmp/bp3_cookie.txt"); // set to an non existing file

	char *username = NULL, *password = NULL, *apitoken = NULL;

	if (apikey == NULL) {
		getinput(buf, "Please enter user name\n");
		if (buf[0] != '\0')
			username = strdup(&buf[0]);

		getinput(buf, "Please enter password\n");
		if (buf[0] != '\0')
			password = strdup(&buf[0]);

		if ((username == NULL || password == NULL)) {
			rc = -1;
			goto leave;
		}
	}

	BDBG_LOG(("Server: %s", server));
	if (username && password) {
		/* get api key and token */
		snprintf(buf, sizeof(buf), "%s/api/%s/Token/Key", server, apiVersion);
		/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
		(void)curl_easy_setopt(curl, CURLOPT_URL, buf);
		/* coverity[OVERRUN] false positive: curl_easy_escape allocates its own buffer; length is input size, not output size */
		char *u = curl_easy_escape(curl, username, strlen(username));
		/* coverity[OVERRUN] false positive: curl_easy_escape allocates its own buffer; length is input size, not output size */
		char *p = curl_easy_escape(curl, password, strlen(password));
		if (u && p) {
			snprintf(buf, sizeof(buf), "username=%s&password=%s", u, p);
			/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
			(void)curl_easy_setopt(curl, CURLOPT_POSTFIELDS, buf);
		}
		curl_free(u);
		curl_free(p);

		curl_mem_t apiTokenKey;
		memset(&apiTokenKey, 0, sizeof(curl_mem_t));
		/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
		(void)curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_mem_callback);
		/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
		(void)curl_easy_setopt(curl, CURLOPT_WRITEDATA, coverity_cast(&apiTokenKey));
		rc = curl_easy_perform(curl);
		if (rc)
			goto leave;
		CHECK_ERROR_RESP(rc, "Authentication on server %s failed.\n%s\n%s\n", server, apiTokenKey.memory ? (char*) apiTokenKey.memory : "", rc == CURLE_OK ? "" : curl_easy_strerror(rc))
		cJSON *root = cJSON_Parse((char *) apiTokenKey.memory);
		CHECK_ERROR_RESP(!root, "Authentication on server %s failed.\n%s\n", server, apiTokenKey.memory ? (char*) apiTokenKey.memory : "")
		cJSON *json_token = cJSON_GetObjectItem(root, "token");
		cJSON *json_apiKey = cJSON_GetObjectItem(root, "apiKey");
		if (json_token == NULL || json_apiKey == NULL) {
			cJSON_Delete(root);
			printf("Invalid api token or api key from server.\n");
			rc = -1;
			goto leave;
		}
		apikey = strdup(json_apiKey->valuestring);
		apitoken = strdup(json_token->valuestring);
		cJSON_Delete(root);
	}
#if CURL_AT_LEAST_VERSION(7,56,0)
	reset(curl, &multipart);
#else
	reset(curl, &post, &last);
#endif
	if (apikey == NULL) {
		rc = -1;
		BP3_PRINTF("Error getting API key\n");
		goto leave;
	}

	if (apitoken == NULL) {
		/* get api token using api key */
		snprintf(buf, sizeof(buf), "%s/api/%s/Token", server, apiVersion);
		/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
		(void)curl_easy_setopt(curl, CURLOPT_URL, buf);
		snprintf(buf, sizeof(buf), "apiKey=%s", apikey);
		/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
		(void)curl_easy_setopt(curl, CURLOPT_POSTFIELDS, buf);

		curl_mem_t apiTokenKey;
		memset(&apiTokenKey, 0, sizeof(curl_mem_t));
		/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
		(void)curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_mem_callback);
		/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
		(void)curl_easy_setopt(curl, CURLOPT_WRITEDATA, coverity_cast(&apiTokenKey));

		rc = curl_easy_perform(curl);
		CHECK_ERROR_RESP(rc, "Authentication token on server %s failed. %s %s\n", server, apiTokenKey.memory ? (char*) apiTokenKey.memory : "", rc == CURLE_OK ? "" : curl_easy_strerror(rc))
		cJSON *root = cJSON_Parse((char*) apiTokenKey.memory);
		cJSON *json_token = cJSON_GetObjectItem(root, "token");
		if (json_token == NULL) {
			cJSON_Delete(root);
			printf("Invalid api token from server.\n");
			rc = -1;
			goto leave;
		}
		apitoken = strdup(json_token->valuestring);
		cJSON_Delete(root);

#if CURL_AT_LEAST_VERSION(7,56,0)
		reset(curl, &multipart);
#else
		reset(curl, &post, &last);
#endif
	}

	if (apitoken == NULL) {
		BP3_PRINTF("Error getting API token\n");
		rc = -1;
		goto leave;
	}

	SET_API_KEY
	snprintf(buf, sizeof(buf), "%s/api/%s/PakLicense/Download?id=%s", server, apiVersion, license);
	/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
	(void)curl_easy_setopt(curl, CURLOPT_URL, buf);
	curl_mem_t bp3_pak;
	memset(&bp3_pak, 0, sizeof(curl_mem_t));
	/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
	(void)curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_mem_callback);
	/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
	(void)curl_easy_setopt(curl, CURLOPT_WRITEDATA, coverity_cast(&bp3_pak));
	/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
	(void)curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);
	rc = curl_easy_perform(curl);
	CHECK_ERROR_RESP(rc, "Download from %s server failed.\n%s\n", server, rc == CURLE_OK ? "" : curl_easy_strerror(rc))

	snprintf(fname, sizeof(fname), "/tmp/%s.bin", license);
	FILE *f = fopen(fname, "w+b");
	if (f == NULL) {
		rc = -1;
		BP3_PRINTF("Error openening file\n");
		goto leave;
	}

	fwrite((void *)bp3_pak.memory, 1, (size_t)bp3_pak.size, f);
	fclose(f);

	snprintf(fname, sizeof(fname), "../../tmp/%s.bin", license);
leave:
	free(apitoken);
	free(username);
	free(password);
	curl_slist_free_all(headers);
	curl_easy_cleanup(curl);

	if (rc)
		return NULL;

	return fname;
}

static int pak_provision(int argc, char *argv[])
{
	FREE_OUTPUT
	int rc = 0;
	uint32_t provisionStatus = 0;
	char *fname = NULL;
	char *server = NULL, *apikey = NULL, *license = NULL;

	static struct option long_options[] = {
		{"name",    required_argument, 0,  'n' },
		{"portal",  required_argument, 0,  's' },
		{"key",     required_argument, 0,  'k' },
		{"license", required_argument, 0,  'l' },
		{"cacert",  required_argument, 0,  'c' },
		{0, 0, 0, 0}
	};
	int long_index = 0;
	while((rc = getopt_long_only(argc, argv, "nsklc",
 		long_options, &long_index )) != -1)
		switch (rc) {
		case 'n':
			fname = optarg;
			break;
		case 's':
			server = optarg;
			break;
		case 'k':
			apikey = optarg;
			break;
		case 'l':
			license = optarg;
			break;
		case 'c':
			if (g_cacert_file) free(g_cacert_file);
			g_cacert_file = strdup(optarg);
			break;
		default:
			rc = _usage(argv[0]);
			goto leave;
		}

	if (fname == NULL && (server == NULL || license == NULL)) {
		rc = _usage(argv[0]);
		goto leave;
	}

	if (fname == NULL) {
		fname = pak_download(server, apikey, license);
	}

	if (fname == NULL) {
		goto leave;
	}

	rc = BP3_SEC_HAL_ProvisionBP3Pak(fname, &provisionStatus);
	if (!rc) {
		if (provisionStatus) {
			BP3_PRINTF("Error: PAK Provision failed with error %d\n", provisionStatus);
		} else {
			BP3_PRINTF("PAK Provision succeeded\n");
		}
	} else {
		BP3_PRINTF("Error: PAK rpc failed with error %d\n", rc);
	}

leave:
	if (g_cacert_file) {
		free(g_cacert_file);
		g_cacert_file = NULL;
	}
	return rc ? rc : (int) provisionStatus;
}
#else // #if defined(BP3_TELCO_SUPPORT)
static int pak_provision()
{
  FREE_OUTPUT
  int rc = 0;
  uint32_t provisionStatus = 0;
  BP3_CHECK_ERROR(rc, "Unable to start bp3 ta\n")
  rc = BP3_SEC_HAL_ProvisionBP3Pak(&provisionStatus);
  if (rc || provisionStatus) {
#ifdef SAGE_SUPPORT
    BP3_PRINTF("PAK Provision failed with error %d: %s\n", provisionStatus, provisionStatus < COUNT(bp3_errors) ? bp3_errors[provisionStatus] : "Other new error");
#else
    BP3_PRINTF("PAK Provision failed with error %d: %s\n", provisionStatus, provisionStatus < COUNT(bp3_astra_errors) ? bp3_astra_errors[provisionStatus] : "Other new error");
#endif
  }
  else
    BP3_PRINTF("PAK Provision succeeded\n");

leave:
  return rc ? rc : (int) provisionStatus;
}
#endif // #if defined(BP3_TELCO_SUPPORT)

#ifdef SAGE_SUPPORT

static void handle_dpc_feature_check_failed(uint32_t featureFailureBitMap, bool checkFailed)
{
    BP3_PRINTF("#####################################################\n");
    if (checkFailed)
    {
        BP3_PRINTF("# Provisioning has failed because this platform has\n");
        BP3_PRINTF("# been configured for unauthorized features.\n");
        BP3_PRINTF("# \n");
        BP3_PRINTF("# The unauthorized features are:\n");
    }
    else
    {
        BP3_PRINTF("# BP3.bin file processing has failed because the license in the\n");
        BP3_PRINTF("# BP3.bin file does not match the original provisioned platform\n");
        BP3_PRINTF("# configuration.\n");
        BP3_PRINTF("# \n");
        BP3_PRINTF("# The mismatched features are:\n");
    }

    if (featureFailureBitMap & BP3_DPC_FEATURE_GENET_0_MASK)
        BP3_PRINTF("#    GENET/UNIMAC 0 \n");
    if (featureFailureBitMap & BP3_DPC_FEATURE_GENET_1_MASK)
        BP3_PRINTF("#    GENET/UNIMAC 1 \n");
    if (featureFailureBitMap & BP3_DPC_FEATURE_PCIE_0_MASK)
        BP3_PRINTF("#    PCIE 0 \n");
    if (featureFailureBitMap & BP3_DPC_FEATURE_PCIE_1_MASK)
        BP3_PRINTF("#    PCIE 1 \n");
    if (featureFailureBitMap & BP3_DPC_FEATURE_SATA_MASK)
        BP3_PRINTF("#    SATA \n");
    if (featureFailureBitMap & BP3_DPC_FEATURE_VICE_MASK)
        BP3_PRINTF("#    Hardware Transcode\n");
    if (featureFailureBitMap & BP3_DPC_FEATURE_HDMI_RX_MASK)
        BP3_PRINTF("#    HDMI RX\n");
    if (featureFailureBitMap & BP3_DPC_FEATURE_MTSIF_MASK)
        BP3_PRINTF("#    MTSIF\n");
    if (featureFailureBitMap & BP3_DPC_FEATURE_WBDC_MASK)
        BP3_PRINTF("#    WiFi Dual Band Concurrent \n");
    if (featureFailureBitMap & BP3_DPC_FEATURE_WTB_6E_MASK)
        BP3_PRINTF("#    WiFi TriBand 6E \n");
    if (featureFailureBitMap & BP3_DPC_OTHER_FEATURES_MASK)
        BP3_PRINTF("#    Undefined features [0x%08X] \n", (featureFailureBitMap & BP3_DPC_OTHER_FEATURES_MASK));
    BP3_PRINTF("# \n");

    if (checkFailed)
    {
        BP3_PRINTF("# Please ensure that you have configured your \n");
        BP3_PRINTF("# environment for your authorized features. \n");
    }
    else
    {
        BP3_PRINTF("# Please request a license that matches\n");
        BP3_PRINTF("# your platform's provisioned configuration.\n");
    }
    BP3_PRINTF("#####################################################\n");

}

static void handle_bam_otp_key_invalid(uint32_t customerID)
{
    uint32_t    companyNameCount = sizeof(gBp3CompanyNameStrings)/sizeof(char *);
    char        companyNameString[BP3_COMPANY_NAME_STRING_LENGTH+1] = { 0 };    // +1 for NULL character
    char       *pCompanyNameString = NULL;

    pCompanyNameString = companyNameString;

    if (customerID < companyNameCount)
    {
        BDBG_ASSERT( strlen(gBp3CompanyNameStrings[customerID]) < sizeof(companyNameString) );
        strncpy(pCompanyNameString, gBp3CompanyNameStrings[customerID], strlen(gBp3CompanyNameStrings[customerID]));

    }
    else
    {
        BDBG_ASSERT( customerID <= 0xFF );
        BDBG_ASSERT( (strlen(sUnknownIdStr) + 4) < sizeof(companyNameString) );    // +5 is for " (0xFF)"
        sprintf(pCompanyNameString, "%s (0x%X)", sUnknownIdStr, customerID);
    }


    BP3_PRINTF("\n###############################################################\n");
    BP3_PRINTF("# BAM Programming Status: BAM OTP Key Invalid\n");
    BP3_PRINTF("#\n");
    BP3_PRINTF("# %s Keys are either not present or invalid in\n", pCompanyNameString);
    BP3_PRINTF("# this part number. BP3/BAM provisioning cannot be performed\n");
    BP3_PRINTF("# on this part.\n");
    BP3_PRINTF("###############################################################\n\n");

}

/*
** Status Monitoring thread
*/
#define     BP3_STATUS_MONITOR_POLL_TIME_MS             (10)
#define     BP3_STATUS_MONITOR_APPROX_MAX_RUN_TIME_MS   (5000)   /* Safety margin; BAM programming alone shouldn't take longer than 1 second */
#define     BP3_STATUS_MONITOR_ABORT_COUNT              (BP3_STATUS_MONITOR_APPROX_MAX_RUN_TIME_MS/BP3_STATUS_MONITOR_POLL_TIME_MS)

static void *statusMonitorFunc(void *threadInfo)
{
    BERR_Code                   rc = BERR_UNKNOWN;
    NEXUS_Tee_BP3BamStatusData  bamStatus;
    uint32_t                    iterationCount = 0;

    BSTD_UNUSED(threadInfo);

    while(1)
    {
        rc = NEXUS_Tee_BP3_GetBamStatus(&bamStatus);
        if (rc != BERR_SUCCESS)
        {
            BP3_PRINTF(" %s Error: Failed to get BAM status rc=%d \n", BSTD_FUNCTION, rc);
            goto leave;
        }
        //BDBG_LOG(("%s - at line %d status: %d;  numProgrammed = %d; numToProgram = %d \n", BSTD_FUNCTION, __LINE__, bamStatus.mspProgrammingStatus, bamStatus.numProgrammed, bamStatus.numToProgram));

        if ( ((bamStatus.numProgrammed != 0) &&
              (bamStatus.numProgrammed == bamStatus.numToProgram)) ||
             (bamStatus.mspProgrammingStatus == BP3_BamMspProgrammingStatus_eBamAlreadyProgrammed) ||
             (bamStatus.mspProgrammingStatus == BP3_BamMspProgrammingStatus_eFailed) ||
             (bamStatus.mspProgrammingStatus == BP3_BamMspProgrammingStatus_eSuccess) )
        {
            /* Only actually display a prgraomming status block if the number to program is != 0 */
            if (bamStatus.numToProgram != 0)
            {
                uint32_t    statusStringArraySize = sizeof(sMspProgrammingStatus)/sizeof(char *);
                BP3_PRINTF("\n###############################################################\n");
                BP3_PRINTF("# BAM programming has completed with status: %s\n", bamStatus.mspProgrammingStatus < statusStringArraySize ? sMspProgrammingStatus[bamStatus.mspProgrammingStatus] : sMspProgrammingStatus[statusStringArraySize-1]);
                BP3_PRINTF("#\n");
                BP3_PRINTF("# Number of MSP enums to program: %d\n", bamStatus.numToProgram);
                BP3_PRINTF("# Number of MSP enums programmed: %d\n", bamStatus.numProgrammed);
                BP3_PRINTF("###############################################################\n\n");
            }

            /* Our work is done here; exit the thread */
            break;
        }
        BKNI_Sleep(BP3_STATUS_MONITOR_POLL_TIME_MS);

        /* Fail safe for backwards compatibilty */
        if (iterationCount >= BP3_STATUS_MONITOR_ABORT_COUNT)
            break;
        else
            iterationCount++;

    }

leave:
    BDBG_MSG(("%s - at line %d exiting thread \n", BSTD_FUNCTION, __LINE__));
    return NULL;
}

#endif  // #ifdef SAGE_SUPPORT

int provision(int argc, char *argv[])
{
  if (argc >= 3 && strcmp(argv[2], "pak") == 0)
#if defined(BP3_TELCO_SUPPORT)
    return pak_provision(argc, argv);
#else // #if defined(BP3_TELCO_SUPPORT)
    return pak_provision();
#endif // #if defined(BP3_TELCO_SUPPORT)
  FREE_OUTPUT
  char buf[2048];
  char apiVersion[] = "v1";
  uint32_t otpIdHi = 0, otpIdLo = 0;
  curl_global_init(CURL_GLOBAL_ALL);
  pthread_t statusMonitorThreadId = 0;

#if defined(BP3_TELCO_SUPPORT)
  char platform_name[NAME_MAX] = {0};
  char protocol_name[NAME_MAX] = {0};
  char bp3_ta_version[NAME_MAX] = {0};
  BP3_SEC_HAL_GetProductType(platform_name, sizeof(platform_name),
                             protocol_name, sizeof(protocol_name),
                             bp3_ta_version, sizeof(bp3_ta_version));
  
  printf("Platform: %s (%s)\nBP3 TA Version: %s\n", platform_name, protocol_name, bp3_ta_version);
#endif // #if defined(BP3_TELCO_SUPPORT)

  /* get a curl handle */
  CURL *curl = curl_easy_init();
  if (curl == NULL) {
    perror("Error: curl_easy_init failed\n");
    return CURLE_FAILED_INIT;
  }

  struct curl_slist *headers = NULL;
  int rc = 0;
#if CURL_AT_LEAST_VERSION(7,56,0)
  curl_mime *multipart = NULL;
  curl_mimepart *part = NULL;
  reset(curl, &multipart);
#else
  struct curl_httppost* post = NULL;
  struct curl_httppost* last = NULL;
  reset(curl, &post, &last);
#endif
  uint32_t* status = NULL; /* status by IP owner */
  curl_mem_t cmt;
  memset(&cmt, 0, sizeof(curl_mem_t));
  uint8_t *session = NULL;

#if defined(BP3_TELCO_SUPPORT)
  int licenseId = 0;
#endif // #if defined(BP3_TELCO_SUPPORT)

#ifdef CURL_VERBOSE_MODE
  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_DEBUGFUNCTION, __curl_trace);
  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);
#endif

  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_COOKIEFILE, "/tmp/bp3_cookie.txt"); // set to an non existing file

  char *server = NULL, *resserver= NULL, *license = NULL;
#if defined(BP3_TELCO_SUPPORT)
  char *server_alt = NULL;
#endif // #if defined(BP3_TELCO_SUPPORT)
  char *username = NULL, *password = NULL;
  char *apikey = NULL, *apitoken = NULL, *requestId = NULL;
  int long_index = 0;
  static struct option long_options[] = {
    {"resportal",  required_argument, 0,  'r' },
    {"portal",     required_argument, 0,  's' },
    {"key",        required_argument, 0,  'k' },
    {"license",    required_argument, 0,  'l' },
    {"cacert",     required_argument, 0,  'c' },
    {0, 0, 0, 0}
  };
  while ((rc = getopt_long_only(argc, argv, "sklrc",
    long_options, &long_index )) != -1)
    switch (rc) {
    case 's':
      free(server);
      server = strdup(optarg);
      break;
    case 'r':
      free(resserver);
      resserver = strdup(optarg);
      break;
    case 'k':
      free(apikey);
      apikey = strdup(optarg);
      break;
    case 'c':
      if (g_cacert_file) free(g_cacert_file);
      g_cacert_file = strdup(optarg);
      break;
    case 'l':
      if (license) free(license);

      size_t license_capacity = 256;
      license = (char*) malloc(license_capacity);
      if (!license) {
        perror("Error: malloc for license failed. Out of memory.\n");
        rc = -1;
        goto leave;
      }
      snprintf(license, license_capacity, "%s", argv[optind - 1]);
      for (int i = optind; i < argc; i++) {
        if (!isNumber(argv[i], true)) break;
        if (strlen(license) + strlen(argv[i]) + 1 > license_capacity) {
          license_capacity += 256;
          char *new_license = (char*) realloc(license, license_capacity);
          if (!new_license) {
            perror("Error: realloc for license failed. Out of memory.\n");
            rc = -1;
            goto leave;
          }
          license = new_license;
        }
        strcat(license, argv[i]);
      }
      break;
    default:
      rc = _usage(argv[0]);
      goto leave;
    }

  if (argc == 2) {
    inputfile_params params = {0};
    parse_provision_file("bp3.provision.config", &params);
    if (params.portal[0] != '\0') {
      free(server);
      server = strdup(params.portal);
    }
    if (params.resportal[0] != '\0') {
      free(resserver);
      resserver = strdup(params.resportal);
    }
    if (params.user[0] != '\0') {
      username = strdup(params.user);
    }
    if (params.password[0] != '\0') {
      password = strdup(params.password);
    }
    if (params.license[0] != '\0') {
      license = strdup(params.license);
    }
    if (params.key[0] != '\0') {
      apikey = strdup(params.key);
    }
    if (params.cacert[0] != '\0') {
      if (g_cacert_file) free(g_cacert_file);
      g_cacert_file = strdup(params.cacert);
    }
  }

  if (((server == NULL) && (resserver == NULL)) || (license == NULL)) {
    rc = _usage(argv[0]);
    goto leave;
  }

  if ((server != NULL) && (resserver != NULL)) {
    rc = _usage(argv[0]);
    goto leave;
  }

  if (apikey == NULL) {
    getinput(buf, "Please enter user name\n");
    if (buf[0] != '\0')
      username = strdup(&buf[0]);

    getinput(buf, "Please enter password\n");
    if (buf[0] != '\0')
      password = strdup(&buf[0]);

    if ((username == NULL || password == NULL)) {
      rc = _usage(argv[0]);
      goto leave;
    }
  }

  time_t portal_time = (time_t)-1;

  if (server != NULL) {
    BDBG_LOG(("Server: %s", server));
    portal_time = fetch_portal_date(server);
  }

  if (resserver != NULL) {
    BDBG_LOG(("ResServer: %s", resserver));
    if (portal_time == (time_t) -1)
      portal_time = fetch_portal_date(resserver);

    // get permission of request id from resserver to proceed with provisioning
    // if failure, keep retrying again until resserver returns OK to proceed
    while (1)
    {
        snprintf(buf, sizeof(buf), "%s/provisionrequest", resserver);
	/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
        (void)curl_easy_setopt(curl, CURLOPT_URL, buf);
        curl_mem_t provisionRequestId;
        memset(&provisionRequestId, 0, sizeof(curl_mem_t));
	/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
        (void)curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_mem_callback);
	/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
        (void)curl_easy_setopt(curl, CURLOPT_WRITEDATA, coverity_cast(&provisionRequestId));
	/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
        (void)curl_easy_setopt(curl, CURLOPT_POSTFIELDS, NULL);
	/* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
        (void)curl_easy_setopt(curl, CURLOPT_POST, 0L);

        rc = curl_easy_perform(curl);
        if (rc && portal_time != (time_t)-1)
        {
            printf("Request to resserver %s failed: %s (%d)\n", resserver, curl_easy_strerror(rc), rc);
            set_clock_from_portal_time(portal_time);
            printf("Resending the request\n");
            rc = curl_easy_perform(curl);
        }
        if (rc == 0) {
            curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response_code);
            if (response_code == 200) {
                cJSON *root = cJSON_Parse((char*) provisionRequestId.memory);

                char *token = cJSON_GetObjectItem(root, "message")->valuestring;
                BP3_PRINTF("message=%s\n", token);

                cJSON *top = cJSON_GetObjectItem(root, "proceed");
                if (top != NULL) {
                    token = cJSON_GetObjectItem(top, "requestId")->valuestring;
                    requestId = strdup(token);
                    BP3_PRINTF("requestId=%s\n", requestId);
                    char *url = cJSON_GetObjectItem(top, "url")->valuestring;
                    BP3_PRINTF("url=%s\n", url);
#if defined(BP3_TELCO_SUPPORT)
                    server_alt = malloc(URL_MAX);
                    if (server_alt) {
                      snprintf(server_alt, URL_MAX, "%s/TELCO/", url);
                      server = strdup(server_alt);
                    } else {
                      server = strdup("http://localhost/"); // error case, should not occur !
                    }
#else // #if defined(BP3_TELCO_SUPPORT)
                    server = strdup(url);
#endif // #if defined(BP3_TELCO_SUPPORT)
                    break;      /* succeeded in getting permission to provision */
                }
                else {
                    cJSON *topRetry = cJSON_GetObjectItem(root, "waitToRetry");
                    if (topRetry != NULL) {
                        int waitToRetry = topRetry->valueint;
                        BP3_PRINTF("res server is busy, will retry in %d secs\n", waitToRetry);
                        BKNI_Sleep(waitToRetry*1000); /* reserver busy, so wait in seconds before retrying again */
                    }
                    else {
                        randomWaitToRetry();
                    }
                }
                cJSON_Delete(root);
            }
            else {
                cJSON *root = cJSON_Parse((char*) provisionRequestId.memory);
                if (root != NULL) {
                    cJSON *topRetry = cJSON_GetObjectItem(root, "waitToRetry");
                    if (topRetry != NULL) {
                        int waitToRetry = topRetry->valueint;
                        BP3_PRINTF("res server is busy, will retry in %d secs\n", waitToRetry);

                        char *message = cJSON_GetObjectItem(root, "message")->valuestring;
                        BP3_PRINTF("mesage=%s\n", message);
                        BKNI_Sleep(waitToRetry*1000); /* reserver busy, so wait in seconds before retrying again */

                        cJSON_Delete(root);
                    }
                    else {
                        randomWaitToRetry();
                    }
                }
                else {
                    randomWaitToRetry();
                }
            }
        }
        else {
            randomWaitToRetry();
        }
    }

#if CURL_AT_LEAST_VERSION(7,56,0)
    reset(curl, &multipart);
#else
    reset(curl, &post, &last);
#endif
  }

  enum api_ver apiVer = v1;

  for (; apiVer >= v0; apiVer--) {
  if (username && password) {
    /* get api key and token */
    if (apiVer == v1)
      snprintf(buf, sizeof(buf), "%s/api/%s/Token/Key", server, apiVersion);
    else
      snprintf(buf, sizeof(buf), "%s/api/account/login", server);
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_URL, buf);
    char *u = curl_easy_escape(curl, username, strlen(username));
    char *p = curl_easy_escape(curl, password, strlen(password));
    snprintf(buf, sizeof(buf), "username=%s&password=%s", u, p);
    curl_free(u);
    curl_free(p);
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_POSTFIELDS, buf);

    curl_mem_t apiTokenKey;
    memset(&apiTokenKey, 0, sizeof(curl_mem_t));
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_mem_callback);
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_WRITEDATA, coverity_cast(&apiTokenKey));
    rc = curl_easy_perform(curl);
    if (apiVer == v1) {
      if (rc) continue;
      CHECK_ERROR_RESP(rc, "Authentication on server %s failed.\n%s\n%s\n", server, apiTokenKey.memory ? (char*) apiTokenKey.memory : "", rc == CURLE_OK ? "" : curl_easy_strerror(rc))
      cJSON *root = cJSON_Parse((char *) apiTokenKey.memory);
      CHECK_ERROR_RESP(!root, "Authentication on server %s failed.\n%s\n", server, apiTokenKey.memory ? (char*) apiTokenKey.memory : "")
      cJSON *json_token = cJSON_GetObjectItem(root, "token");
      cJSON *json_apiKey = cJSON_GetObjectItem(root, "apiKey");
      if (json_token == NULL || json_apiKey == NULL) {
        cJSON_Delete(root);
        printf("Invalid api token or api key from server.\n");
        rc = -1;
        goto leave;
      }
      apikey = strdup(json_apiKey->valuestring);
      apitoken = strdup(json_token->valuestring);
      cJSON_Delete(root);
    }
#if CURL_AT_LEAST_VERSION(7,56,0)
    reset(curl, &multipart);
#else
    reset(curl, &post, &last);
#endif
    if (apiVer == v0) break;
    if (apikey == NULL) {
      rc = _usage(argv[0]);
      goto leave;
    }
  }

  if (apitoken == NULL) {
    /* get api token using api key */
    snprintf(buf, sizeof(buf), "%s/api/%s/Token", server, apiVersion);
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_URL, buf);
    snprintf(buf, sizeof(buf), "apiKey=%s", apikey);
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_POSTFIELDS, buf);

    curl_mem_t apiTokenKey;
    memset(&apiTokenKey, 0, sizeof(curl_mem_t));
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_mem_callback);
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_WRITEDATA, coverity_cast(&apiTokenKey));

    rc = curl_easy_perform(curl);
    if (rc && portal_time != -1)
    {
        printf("Request to server %s failed: %s (%d)\n", server, curl_easy_strerror(rc), rc);
        set_clock_from_portal_time(portal_time);
        printf("Resending the request\n");
        rc = curl_easy_perform(curl);
    }

    CHECK_ERROR_RESP(rc, "Authentication token on server %s failed. %s %s\n", server, apiTokenKey.memory ? (char*) apiTokenKey.memory : "", rc == CURLE_OK ? "" : curl_easy_strerror(rc))
    cJSON *root = cJSON_Parse((char*) apiTokenKey.memory);
    cJSON *token = cJSON_GetObjectItem(root, "token");
    if (token == NULL)
    {
        cJSON_Delete(root);
        printf("Invalid api token or api key from server.\n");
        rc = -1;
        goto leave;
    }
    char *token_str = token->valuestring;
    apitoken = strdup(token_str);
    cJSON_Delete(root);

#if CURL_AT_LEAST_VERSION(7,56,0)
    reset(curl, &multipart);
#else
    reset(curl, &post, &last);
#endif
  }

  if (apitoken == NULL) {
    rc = _usage(argv[0]);
    goto leave;
  }
  if (apiVer == v1) break;
  }

  // read ids
  uint32_t prodId, securityCode;
  uint32_t sessionSize = 0;
  uint32_t status_pb = 0;
#if defined(BP3_TELCO_SUPPORT)
  rc = BP3_SEC_HAL_GetProvisioningBlob(&session, &sessionSize, &status_pb);
#else // #if defined(BP3_TELCO_SUPPORT)
  rc = BP3_SEC_HAL_GetSessionToken(&session, &sessionSize);
#endif // #if defined(BP3_TELCO_SUPPORT)

  BP3_CHECK_ERROR(status_pb, "Unable to start bp3 session\n")

#ifdef BP3_TA_FEATURE_READ_SUPPORT
  rc = BP3_SEC_HAL_GetOtpId(&otpIdHi, &otpIdLo);
  BP3_CHECK_ERROR(rc, "Unable to read Chip ID\n")
#else
  NEXUS_Platform_ReadRegister(BCHP_BSP_GLB_CONTROL_v_PubOtpUniqueID_hi, &otpIdHi);
  NEXUS_Platform_ReadRegister(BCHP_BSP_GLB_CONTROL_v_PubOtpUniqueID_lo, &otpIdLo);
#endif
  BP3_PRINTF("UId = 0x%08x%08x\n", otpIdHi, otpIdLo);

// Supported with BP3 TA v4.0.9 and later
#if defined BP3_TA_FEATURE_READ_SUPPORT
{
    uint8_t  featureList[32]; // ptr to audio, video0, video1, host0/astra, sage, host1
    uint32_t featureListSize = 32;
    uint32_t bondOption;
    bool     provisioned;

    rc = BP3_SEC_HAL_GetChipInfo(
        (uint8_t *)featureList,
        featureListSize,
        &prodId,
        &securityCode,
        &bondOption,
        &provisioned);
    BP3_CHECK_ERROR(rc, "Unable to read chip information\n")

    printf("prodId: 0x%08x, securityCode: 0x%08x\n",prodId, securityCode);
    printf("bondOption: %d\n",bondOption);
    printf("provisioned = %s\n",provisioned ? "true" : "false");
}
#else
#error *** To read chip id and security code, BP3_TA_FEATURE_READ_SUPPORT must be defined. ***
#endif

  /* get ccf */
  if (apiVer == v0)
    snprintf(buf, sizeof(buf), "%s/api/provision/ccf", server);
  else {
    SET_API_KEY
#if defined(BP3_TELCO_SUPPORT)
    snprintf(buf, sizeof(buf), "%s/api/%s/provision/ccfProvisioningBlob", server, apiVersion);
#else // #if defined(BP3_TELCO_SUPPORT)
    snprintf(buf, sizeof(buf), "%s/api/%s/provision/ccf", server, apiVersion);
#endif // #if defined(BP3_TELCO_SUPPORT)
  }
  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_URL, buf);
#if CURL_AT_LEAST_VERSION(7,56,0)
  multipart = curl_mime_init(curl);
#endif
#if !defined(BP3_TELCO_SUPPORT)
  ADD_PART("otpId", "0x%x%08x", otpIdHi, otpIdLo)
#ifdef BP3_TA_FEATURE_READ_SUPPORT
  ADD_PART("otpSelect", "%d", BP3_OTPKeyTypeA)
#else
  ADD_PART("otpSelect", "%d", 0)
#endif
  ADD_PART("prodId", "0x%x", prodId)
  ADD_PART("secCode", "0x%x", securityCode & 0x03FFC000)
#endif // #if !defined(BP3_TELCO_SUPPORT)
  char *saveptr = NULL;
  char *token = strtok_r(license, ",", &saveptr);
  while (token != NULL) {
    BP3_CHECK_ERROR(!isNumber(token, false), "Invalid license ID: %s . License ID should be comma separated.\n", token)
    BDBG_LOG(("License ID: %s", token));
    ADD_PART("lic", "%s", token)
#if defined(BP3_TELCO_SUPPORT)
    licenseId = 0;
    if(token)
	licenseId = atoi(token);
#endif // #if defined(BP3_TELCO_SUPPORT)
    token = strtok_r(NULL, ",", &saveptr);
  }

  if (requestId != NULL) {
    ADD_PART("requestId", "%s", requestId)
  }

  if (apiVer == v0) {
#if CURL_AT_LEAST_VERSION(7,56,0)
  part = curl_mime_addpart(multipart);
  curl_mime_name(part, "token");
  curl_mem_t tok;
  tok.memory = session;
  tok.size = sessionSize;
  tok.position = 0;
  curl_mime_filedata(part, "token.bin");
  curl_mime_data_cb(part, sessionSize, read_mem_callback, NULL, NULL, &tok);

  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_MIMEPOST, multipart);
#else
  curl_formadd(&post, &last,
    CURLFORM_COPYNAME, "token",
    CURLFORM_BUFFER, "token.bin",
    CURLFORM_BUFFERPTR, session,
    CURLFORM_BUFFERLENGTH, (long) sessionSize,
    CURLFORM_END);
  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_HTTPPOST, post);
#endif
  } else {
    /* token */
    for (uint32_t i=0; i<sessionSize; i++)
    {
#if defined(BP3_TELCO_SUPPORT)
      ADD_PART("provisioningBlob", "%d", ((uint8_t *)session)[i])
#else
      ADD_PART("token", "%d", session[i])
#endif
    }

#if defined(BP3_TELCO_SUPPORT)
      // Attach GetProductType returned info
      ADD_PART("productInfo",
             "{Plat: \"%s\", BP3Protocol: \"%s\", BP3TAVersion: \"%s\"}", 
             platform_name, protocol_name, bp3_ta_version);
#endif
  }

#if CURL_AT_LEAST_VERSION(7,56,0)
  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_MIMEPOST, multipart);
#else
  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_HTTPPOST, post);
#endif

  curl_mem_t ccf;
  memset(&ccf, 0, sizeof(curl_mem_t));
  /* send all data to this function  */
  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_mem_callback);
  /* pass 'ccf' struct to the callback function */
  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_WRITEDATA, coverity_cast(&ccf));

  rc = curl_easy_perform(curl);
  CHECK_ERROR_RESP(rc, "create CCF failed. %s %s\n", (ccf.memory ? (char*) ccf.memory : ""), (rc == CURLE_OK ? "" : curl_easy_strerror(rc)))
#if CURL_AT_LEAST_VERSION(7,56,0)
    reset(curl, &multipart);
#else
    reset(curl, &post, &last);
#endif
  /* provision */
  uint8_t *logbuf = NULL;
  uint32_t logsize = 0;
#if defined(BP3_TELCO_SUPPORT)
  uint8_t *binbuf = NULL;
  uint32_t binsize = 0;
#endif // #if defined(BP3_TELCO_SUPPORT)
  uint32_t statusSize = 0;
#ifdef SAGE_SUPPORT
  bool     dpcFeatureCheckFailed = false;
  bool     dpcFeatureMismatch = false;
  bool     bamOtpKeyInvalid = false;

  if ( pthread_create(&statusMonitorThreadId, NULL, statusMonitorFunc, NULL) )
  {
      BP3_PRINTF(" %s Error: Failed to create status monitoring thread \n", BSTD_FUNCTION);
  }
#endif /* #ifdef SAGE_SUPPORT */
#if defined(BP3_TELCO_SUPPORT)
  int errCode = BP3_SEC_HAL_ProvisionBp3(ccf.memory, ccf.size, &logbuf, &logsize, &status, &statusSize, &binbuf, &binsize);
#else
  int errCode = BP3_SEC_HAL_ProvisionBp3(ccf.memory, ccf.size, &logbuf, &logsize, &status, &statusSize, NULL, NULL);
#endif // #if defined(BP3_TELCO_SUPPORT)
  session = NULL; // the call above freed session, so need to set it to null
  if (ccf.memory) free(ccf.memory);
  if (!errCode) {
#if defined(BP3_TELCO_SUPPORT)
    if (strcmp("V3", protocol_name)) { // Not V3
      if (status && status[0]) {
        BP3_PRINTF("Error: Provision failed (bp3 ta error code %d)\n", status[0]);
      } else {
        BP3_PRINTF("Provisioning finished successfully\n");
      }
    } else { // V3
      if (status && status[0] && status[0] != BP3_TA_PROVISIONED_BUT_NOT_COMMITED_ERROR_CODE) {
        BP3_PRINTF("Error: Provision failed (bp3 ta error code %d)\n", status[0]);
      }
    }
#else // #if defined(BP3_TELCO_SUPPORT)
#ifdef SAGE_SUPPORT
    for (uint32_t i = 0; i < statusSize; i++)
      if (status[i]) {
        if ( (status[i] < COUNT(bp3_errors)) && (i == 0) && (strcmp(bp3_errors[status[i]], "DPC Feature Check Failed") == 0) ) {
            dpcFeatureCheckFailed = true;
        }
        else if ( (status[i] < COUNT(bp3_errors)) && (i == 0) && (strcmp(bp3_errors[status[i]], "DPC Feature Check Mismatch") == 0) ) {
            dpcFeatureMismatch = true;
        }
        else if ( (status[i] < COUNT(bp3_errors)) && (i == 0) && (strcmp(bp3_errors[status[i]], "BAM OTP Key Invalid") == 0) ) {
            bamOtpKeyInvalid = true;
        }
        else if ( (i == 1) && (dpcFeatureCheckFailed == true) ) {
            handle_dpc_feature_check_failed(status[i], true);
            continue;
        }
        else if ( (i == 1) && (dpcFeatureMismatch == true) ) {
            handle_dpc_feature_check_failed(status[i], false);
            continue;
        }
        else if ( (i == 1) && (bamOtpKeyInvalid == true) ) {
            handle_bam_otp_key_invalid(status[i]);
            continue;
        }
        BP3_PRINTF("Provision failed in block %d, with error %d: %s\n", i, status[i], status[i] < COUNT(bp3_errors) ? bp3_errors[status[i]] : "Other new error");
      }
    BP3_PRINTF("Provision failed with error %d: %s\n", errCode, errCode < 0 ? "Unexpected" : errCode < COUNT(bp3_errors) ? bp3_errors[errCode] : "Other new error");
#else
    if (status[0]) {
        BP3_PRINTF("Provision failed with error %d from BP3 TA: %s\n", status[0], status[0] < COUNT(bp3_astra_errors) ? bp3_astra_errors[status[0]] : "Other new error");
      }
    BP3_PRINTF("Provision failed with error %d: %s\n", errCode, errCode < 0 ? "Unexpected" : errCode < COUNT(bp3_astra_errors) ? bp3_astra_errors[errCode] : "Other new error");
#endif
#endif // #if defined(BP3_TELCO_SUPPORT)
  }

  // upload log and bp3.bin
  if (apiVer == v0)
    snprintf(buf, sizeof(buf), "%s/api/provision/result", server);
  else {
    SET_API_KEY
    snprintf(buf, sizeof(buf), "%s/api/%s/provision/uploadlog", server, apiVersion);
  }
  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_URL, buf);

#if CURL_AT_LEAST_VERSION(7,56,0)
  multipart = curl_mime_init(curl);
#endif
  for (uint32_t i = 0; i < statusSize; i++) {
    ADD_PART("status", "%d", status[i])
  }

#if defined(BP3_TELCO_SUPPORT)
  ADD_PART("licenseId", "%d", licenseId)
#endif // #if defined(BP3_TELCO_SUPPORT)

  ADD_PART("errCode", "%d", errCode)


  /* logFile */
  if (logsize > 0) {
#if defined(BP3_TELCO_SUPPORT)
    part = curl_mime_addpart(multipart);
    curl_mime_name(part, apiVer == v0 ? "log" : "logFile");
    curl_mime_filename(part, "log.bin");
    curl_mime_data(part, (char *)logbuf, logsize);
#else // if defined(BP3_TELCO_SUPPORT) 
#if CURL_AT_LEAST_VERSION(7,56,0)
    part = curl_mime_addpart(multipart);
    curl_mime_name(part, apiVer == v0 ? "log" : "logFile");
    curl_mem_t log;
    log.memory = logbuf;
    log.size = logsize;
    log.position = 0;
    curl_mime_filedata(part, "log.bin");
    curl_mime_data_cb(part, logsize, read_mem_callback, NULL, NULL, &log);
#else
    curl_formadd(&post, &last,
      CURLFORM_COPYNAME, apiVer == v0 ? "log" : "logFile",
      CURLFORM_BUFFER, "log.bin",
      CURLFORM_BUFFERPTR, logbuf,
      CURLFORM_BUFFERLENGTH, (long) logsize,
      CURLFORM_END);
#endif
#endif // if defined(BP3_TELCO_SUPPORT)
  }

#if defined(BP3_TELCO_SUPPORT)
  if (errCode == 0) {
    part = curl_mime_addpart(multipart);
    curl_mime_name(part, apiVer == v0 ? "bp3" : "bp3File");
    curl_mime_filename(part, "bp3.bin");
    curl_mime_data(part, (char *)binbuf, binsize);
  }
#else // #if defined(BP3_TELCO_SUPPORT)
  /* bp3File */
  if (errCode == 0) {
    snprintf(buf, sizeof(buf), "%s/%s",
	nexus_get_bp3_bin_file_path(), nexus_get_bp3_bin_file_name());
#if CURL_AT_LEAST_VERSION(7,56,0)
    part = curl_mime_addpart(multipart);
    curl_mime_name(part, apiVer == v0 ? "bp3" : "bp3File");
    curl_mime_filedata(part, buf);
#else
    curl_formadd(&post, &last,
      CURLFORM_COPYNAME, apiVer == v0 ? "bp3" : "bp3File",
      CURLFORM_FILE, buf,
      CURLFORM_END);
#endif
  }
#endif // #if defined(BP3_TELCO_SUPPORT)

  if (requestId != NULL) {
    ADD_PART("requestId", "%s", requestId)
  }

#if CURL_AT_LEAST_VERSION(7,56,0)
  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_MIMEPOST, multipart);
#else
  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_HTTPPOST, post);
#endif

  // if commit pending read commit file
  /* send all data to this function  */
  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_mem_callback);
  /* pass 'cmt' struct to the callback function */
  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_WRITEDATA, coverity_cast(&cmt));
  rc = curl_easy_perform(curl);
#if defined(BP3_TELCO_SUPPORT)
  if (binbuf) free(binbuf);
#endif // #if defined(BP3_TELCO_SUPPORT)
  if (logbuf) free(logbuf);
    if (!cmt.memory)
      CHECK_ERROR_RESP(rc, "Upload log response - %s\n", rc == CURLE_OK ? "" : curl_easy_strerror(rc))
    else
      CHECK_ERROR_RESP(rc, "Upload log response - %s %s\n", cmt.memory ? (char*) cmt.memory : "", rc == CURLE_OK ? "" : curl_easy_strerror(rc))
  
  // If provisioning succeeded and commit memory populated successfully
  if (errCode == 0 && cmt.memory) {
#ifdef BP3_DEBUG_DUMP
      BP3_MsgPrintBuf("CMT", cmt.memory, cmt.size);
#endif
      rc = BP3_SEC_HAL_CommitBp3Provision(cmt.memory, cmt.size, status);
      if (!rc) {
        if (*status) {
          BP3_PRINTF("Error: Commit bp3 license failed (error code %u)\n", *status);
        } else {
          BP3_PRINTF("Provisioning finished successfully\n");
        }
      } else if (rc == -EOPNOTSUPP) {
        // If not supported by kernel driver (EOPNOTSUPP) such in the case of a non-smc board
        // just continue without printing or returning error.
        rc = 0;
        goto leave;
      } else { 
        BP3_PRINTF("Error: Commit rpc failed (error code %u)\n", rc);
      }
  }

#if CURL_AT_LEAST_VERSION(7,56,0)
    reset(curl, &multipart);
#else
    reset(curl, &post, &last);
#endif
    // notify portal our commit result
    if (apiVer == v0)
      snprintf(buf, sizeof(buf), "%s/api/provision/commit", server);
    else {
      SET_API_KEY
      snprintf(buf, sizeof(buf), "%s/api/%s/provision/commit", server, apiVersion);
    }
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_URL, buf);
#if CURL_AT_LEAST_VERSION(7,56,0)
    multipart = curl_mime_init(curl);
#endif
#if CURL_AT_LEAST_VERSION(7,56,0)
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_MIMEPOST, multipart);
#else
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_HTTPPOST, post);
#endif
    ADD_PART("errCode", "%d", rc) // return code from commit
    rc = curl_easy_perform(curl);
    CHECK_ERROR_RESP(rc, "Commit failed. %s\n", rc == CURLE_OK ? "" : curl_easy_strerror(rc))

leave:
  if (statusMonitorThreadId)
    pthread_join(statusMonitorThreadId, NULL);
  if (status) free(status);
  if (cmt.memory) free(cmt.memory);

  if ((response_code == 400) || (response_code == 401) || (response_code == 404))
    rc = 1;
  if (session)  // bp3_session_end never called! Call it to free memory
    BP3_SEC_HAL_ProvisionBp3(NULL, 0, NULL, NULL, NULL, NULL, NULL, NULL);
#if CURL_AT_LEAST_VERSION(7,56,0)
  if (multipart) curl_mime_free(multipart);
#else
  if (post) curl_formfree(post);
#endif
  curl_slist_free_all(headers);
  if (curl) curl_easy_cleanup(curl);
  curl_global_cleanup();
  if (server) free(server);
  if (resserver) free(resserver);
  if (username) free(username);
  if (password) free(password);
  if (apikey) free(apikey);
  if (apitoken) free(apitoken);
  if (requestId) free(requestId);
  if (license) free(license);
  if (g_cacert_file) {
    free(g_cacert_file);
    g_cacert_file = NULL;
  }
  if (rc)
    fprintf(stderr, "%s ERROR #%d\n", BSTD_FUNCTION, rc);
#if defined(BP3_TELCO_SUPPORT)
  if (server_alt)
    free(server_alt);
#endif // #if defined(BP3_TELCO_SUPPORT)
  return rc;
}

#if !defined(BP3_TELCO_SUPPORT)
int otpip_log(int argc, char *argv[])
{
  FREE_OUTPUT
  char buf[2048];
  char apiVersion[] = "v1";
  curl_global_init(CURL_GLOBAL_ALL);

  /* get a curl handle */
  CURL *curl = curl_easy_init();
  if (curl == NULL) {
    perror("Error: curl_easy_init failed\n");
    return CURLE_FAILED_INIT;
  }

  struct curl_slist *headers = NULL;
  int rc = 0;
#if CURL_AT_LEAST_VERSION(7,56,0)
  curl_mime *multipart = NULL;
  curl_mimepart *part = NULL;
  reset(curl, &multipart);
#else
  struct curl_httppost* post = NULL;
  struct curl_httppost* last = NULL;
  reset(curl, &post, &last);
#endif

  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_COOKIEFILE, "/tmp/bp3_cookie.txt"); // set to an non existing file

  char *server = NULL;
  char *username = NULL, *password = NULL;
  char *apikey = NULL, *apitoken = NULL;
  int long_index = 0;
  static struct option long_options[] = {
    {"portal",  required_argument, 0,  's' },
    {"key",     required_argument, 0,  'k' },
    {"cacert",  required_argument, 0,  'c' },
    {0, 0, 0, 0}
  };
  while ((rc = getopt_long_only(argc, argv, "sklc",
    long_options, &long_index )) != -1)
    switch (rc) {
    case 's':
      server = optarg;
      break;
    case 'k':
      apikey = optarg;
      break;
    case 'c':
      if (g_cacert_file) free(g_cacert_file);
      g_cacert_file = strdup(optarg);
      break;
    default:
      rc = _usage(argv[0]);
      goto leave;
    }

  if (server == NULL) {
    rc = _usage(argv[0]);
    goto leave;
  }

  if (apikey == NULL) {
    getinput(buf, "Please enter user name\n");
    if (buf[0] != '\0')
      username = strdup(&buf[0]);

    getinput(buf, "Please enter password\n");
    if (buf[0] != '\0')
      password = strdup(&buf[0]);

    if ((username == NULL || password == NULL)) {
      rc = _usage(argv[0]);
      goto leave;
    }
  }

  if (server != NULL) {
    BDBG_LOG(("Server: %s", server));
  }

  if (username && password) {
    /* get api key and token */
    snprintf(buf, sizeof(buf), "%s/api/%s/Token/Key", server, apiVersion);
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_URL, buf);
    char *u = curl_easy_escape(curl, username, strlen(username));
    char *p = curl_easy_escape(curl, password, strlen(password));
    snprintf(buf, sizeof(buf), "username=%s&password=%s", u, p);
    curl_free(u);
    curl_free(p);
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_POSTFIELDS, buf);

    curl_mem_t apiTokenKey;
    memset(&apiTokenKey, 0, sizeof(curl_mem_t));
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_mem_callback);
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_WRITEDATA, coverity_cast(&apiTokenKey));
    rc = curl_easy_perform(curl);
    CHECK_ERROR_RESP(rc, "Authentication on server %s failed.\n%s\n%s\n", server, apiTokenKey.memory ? (char*) apiTokenKey.memory : "", rc == CURLE_OK ? "" : curl_easy_strerror(rc))
    cJSON *root = cJSON_Parse((char *) apiTokenKey.memory);
    CHECK_ERROR_RESP(!root, "Authentication on server %s failed.\n%s\n", server, apiTokenKey.memory ? (char*) apiTokenKey.memory : "")
    char *token = cJSON_GetObjectItem(root, "token")->valuestring;
    char *apiKey = cJSON_GetObjectItem(root, "apiKey")->valuestring;
    apikey = strdup(apiKey);
    apitoken = strdup(token);
    cJSON_Delete(root);
#if CURL_AT_LEAST_VERSION(7,56,0)
    reset(curl, &multipart);
#else
    reset(curl, &post, &last);
#endif
    if (apikey == NULL) {
      rc = _usage(argv[0]);
      goto leave;
    }
  }

  if (apitoken == NULL) {
    /* get api token using api key */
    snprintf(buf, sizeof(buf), "%s/api/%s/Token", server, apiVersion);
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_URL, buf);
    snprintf(buf, sizeof(buf), "apiKey=%s", apikey);
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_POSTFIELDS, buf);

    curl_mem_t apiTokenKey;
    memset(&apiTokenKey, 0, sizeof(curl_mem_t));
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_mem_callback);
    /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
    (void)curl_easy_setopt(curl, CURLOPT_WRITEDATA, coverity_cast(&apiTokenKey));

    rc = curl_easy_perform(curl);
    CHECK_ERROR_RESP(rc, "Authentication token on server %s failed. %s %s\n", server, apiTokenKey.memory ? (char*) apiTokenKey.memory : "", rc == CURLE_OK ? "" : curl_easy_strerror(rc))
    cJSON *root = cJSON_Parse((char*) apiTokenKey.memory);
    char *token = cJSON_GetObjectItem(root, "token")->valuestring;
    apitoken = strdup(token);
    cJSON_Delete(root);

#if CURL_AT_LEAST_VERSION(7,56,0)
    reset(curl, &multipart);
#else
    reset(curl, &post, &last);
#endif
  }

  if (apitoken == NULL) {
    rc = _usage(argv[0]);
    goto leave;
  }

  // get otpip log
  uint32_t logsize = BP3_MAX_STANDALONE_OTPIP_LOG_FILE_SIZE;
  uint8_t *logbuf = BKNI_Malloc(logsize);
  BP3_CHECK_ERROR(!logbuf, "Failed to allocate buffer for OTP/IP log\n")
  rc = BP3_SEC_HAL_GetBamOtpIpLog(logbuf, &logsize);
  BP3_CHECK_ERROR(rc, " %s Error: Failed to Commit BP3 Provisioning rc=%d \n", BSTD_FUNCTION, rc);

  // upload log
  SET_API_KEY
  /* upload logFile and bp3File */
  snprintf(buf, sizeof(buf), "%s/api/%s/provision/standaloneLog", server, apiVersion);
  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_URL, buf);

#if CURL_AT_LEAST_VERSION(7,56,0)
  multipart = curl_mime_init(curl);
#endif

  /* logFile */
#if CURL_AT_LEAST_VERSION(7,56,0)
    part = curl_mime_addpart(multipart);
    curl_mime_name(part, "logFile");
    curl_mem_t log;
    log.memory = logbuf;
    log.size = logsize;
    log.position = 0;
    curl_mime_filedata(part, "log.bin");
    curl_mime_data_cb(part, logsize, read_mem_callback, NULL, NULL, &log);
#else
    curl_formadd(&post, &last,
      CURLFORM_COPYNAME, "logFile",
      CURLFORM_BUFFER, "log.bin",
      CURLFORM_BUFFERPTR, logbuf,
      CURLFORM_BUFFERLENGTH, (long) logsize,
      CURLFORM_END);
#endif

#if CURL_AT_LEAST_VERSION(7,56,0)
  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_MIMEPOST, multipart);
#else
  /* coverity[CHECKED_RETURN] failure is non-actionable: handle is non-NULL and option is a compile-time constant */
  (void)curl_easy_setopt(curl, CURLOPT_HTTPPOST, post);
#endif

  rc = curl_easy_perform(curl);
  CHECK_ERROR_RESP(rc, "Upload log failed. %s\n", rc == CURLE_OK ? "" : curl_easy_strerror(rc))

leave:
  if ((response_code == 400) || (response_code == 401) || (response_code == 404))
    rc = 1;
  if (logbuf) BKNI_Free(logbuf);
#if CURL_AT_LEAST_VERSION(7,56,0)
  if (multipart) curl_mime_free(multipart);
#else
  if (post) curl_formfree(post);
#endif
  curl_slist_free_all(headers);
  if (curl) curl_easy_cleanup(curl);
  curl_global_cleanup();
  if (apitoken) free(apitoken);
  if (g_cacert_file) {
    free(g_cacert_file);
    g_cacert_file = NULL;
  }
  if (rc)
    fprintf(stderr, "%s ERROR #%d\n", BSTD_FUNCTION, rc);
  return rc;
}

#ifdef SAGE_SUPPORT

static void print_buffer_raw_data(const char *pBufferName, uint8_t *pBuff, uint32_t bufferSize)
{
    uint32_t    sizeOfWord  = sizeof(uint32_t);
    uint32_t    bytesPerRow = BP3_BAM_LOG_PRINT_WORDS_PER_ROW * sizeOfWord;
    uint32_t    numFullRows = bufferSize / bytesPerRow;
    uint32_t    remainingBytes = bufferSize % bytesPerRow;
    uint32_t    i, j, k;

    if(pBufferName == NULL || pBuff == NULL)
    {
        BP3_PRINTF("%s Error: Invalid debug print parameter(s) buffer name = '%p' buffer address = '%p'  buffer size = '%u'\n", BSTD_FUNCTION, pBufferName, pBuff, bufferSize);
        return;
    }

    BP3_PRINTF("\n#####################################################\n");
    BP3_PRINTF("Printing %s's raw data (%d bytes): \n", pBufferName, bufferSize);

    for (i = 0; i < numFullRows; i++)
    {
        BP3_PRINTF("    ");
        for (j = 0; j < BP3_BAM_LOG_PRINT_WORDS_PER_ROW; j++)
        {
            BP3_PRINTF("0x");
            for (k = 0; k < sizeOfWord; k++)
            {
                BP3_PRINTF("%02x", pBuff[i*bytesPerRow + j*sizeOfWord + k]);
            }
            BP3_PRINTF(" ");
        }
        BP3_PRINTF("\n");
    }

    if (remainingBytes > 0)
    {
        uint32_t    remainingBytesWritten = 0;

        BP3_PRINTF("    ");
        if (remainingBytes >= sizeOfWord)
        {
            for (j = 0; j < remainingBytes/sizeOfWord; j++)
            {
                BP3_PRINTF("0x");
                for (k = 0; k < sizeOfWord; k++)
                {
                    BP3_PRINTF("%02x", pBuff[i*bytesPerRow + j*sizeOfWord + k]);
                }
                BP3_PRINTF(" ");
            }
            remainingBytesWritten = j * sizeOfWord;
        }
        if (remainingBytes > remainingBytesWritten)
        {
            BP3_PRINTF("0x");
            for (k = 0; k < remainingBytes - remainingBytesWritten; k++)
            {
                BP3_PRINTF("%02x", pBuff[i*bytesPerRow + remainingBytesWritten + k]);
            }
            BP3_PRINTF(" ");
        }
        BP3_PRINTF("\n");
    }

    BP3_PRINTF("#####################################################\n");

    return;
}

static int create_log_file(const char *pFileName, uint8_t *pBuff, uint32_t bufferSize)
{
    int         rc = 0;
    FILE       *pBamSuifFile = NULL;
    ssize_t     writeSize = 0;

    if ( (pFileName == NULL) ||
         (pBuff == NULL) )
    {
        rc = BERR_INVALID_PARAMETER;
        BP3_PRINTF("%s Error: Client-provided parameter is invalid \n", BSTD_FUNCTION);
        goto end;
    }

    pBamSuifFile = fopen(pFileName, "w+b");
    if (pBamSuifFile == NULL)
    {
        rc = BERR_INVALID_PARAMETER;
        BP3_PRINTF("%s Error: Unable to open %s \n", BSTD_FUNCTION, pFileName);
        goto end;
    }

    writeSize = fwrite((void *)pBuff, 1, (size_t)bufferSize, pBamSuifFile);
    if (writeSize != (ssize_t)bufferSize)
    {
        rc = BERR_OS_ERROR;
        BP3_PRINTF("%s Error: File write error: %s \n", BSTD_FUNCTION, strerror(errno));
        goto end;
    }
    fflush(pBamSuifFile);

end:
    if (pBamSuifFile != NULL)
    {
        fclose(pBamSuifFile);
    }

    return rc;
}

static int process_bam_suif_file(int argc, char *argv[])
{
    int                 rc = 0;
    int                 opt;
    char                bamSuifFilePath[BP3_MAX_FILE_NAME_LENGTH] = "bam.bin";
    uint8_t            *pMspLog = NULL;
    uint8_t            *pOtpIpLog = NULL;
    uint8_t            *pSageLog = NULL;
    uint8_t            *pRecoveryLog = NULL;
    uint32_t            mspLogSize = 0;
    uint32_t            otpIpLogSize = 0;
    uint32_t            sageLogSize = 0;
    uint32_t            recoveryLogSize = 0;
    bp3HostBamLogs_t   *pBamLogs = NULL;
    bp3HostBamStatus_t *pBamStatus = NULL;
    bool                verboseLogs = false;

    while ((opt = getopt(argc, argv, "f:v")) != -1)
    {
        switch (opt)
        {
            case 'f':
                strncpy(bamSuifFilePath, optarg, BP3_MAX_FILE_NAME_LENGTH - 1);
                bamSuifFilePath[BP3_MAX_FILE_NAME_LENGTH - 1] = '\0';
                break;
            case 'v':
                verboseLogs = true;
                break;
            default:
              rc = _usage(argv[0]);
              goto leave;
        }
    }
    BDBG_LOG(("%s - at line %d bamSuifFileName: %s \n", BSTD_FUNCTION, __LINE__, bamSuifFilePath));

    pBamLogs = TEE_BP3Module_Malloc(sizeof(bp3HostBamLogs_t));
    if (pBamLogs == NULL)
    {
        rc = BERR_OUT_OF_DEVICE_MEMORY;
        BDBG_ERR(("Error allocating memory for BAM Logs. log size=%d", (uint32_t)(sizeof(bp3HostBamLogs_t))));
        goto leave;
    }
    memset(pBamLogs, 0, sizeof(bp3HostBamLogs_t));

    pBamStatus = TEE_BP3Module_Malloc(sizeof(bp3HostBamStatus_t));
    if (pBamLogs == NULL)
    {
        rc = BERR_OUT_OF_DEVICE_MEMORY;
        BDBG_ERR(("Error allocating memory for BAM Status. log size=%d", (uint32_t)(sizeof(bp3HostBamStatus_t))));
        goto leave;
    }

    rc = TEE_BP3Module_ProcessBamSuifFile(bamSuifFilePath, pBamLogs, pBamStatus);
    if (rc != BERR_SUCCESS)
    {
        /* Log the rc but continue with additional processing...*/
        BDBG_ERR((" %s Error: Failed to process BAM SUIF file rc=%d", BSTD_FUNCTION, rc));
        goto leave;
    }

    pMspLog = pBamLogs->logData;
    mspLogSize = pBamLogs->actualMspLogSize;
    pOtpIpLog = pBamLogs->logData + mspLogSize;
    otpIpLogSize = pBamLogs->actualOtpIpLogSize;
    pSageLog = pOtpIpLog + otpIpLogSize;
    sageLogSize = pBamLogs->actualSageLogSize;
    pRecoveryLog = pSageLog + sageLogSize;
    recoveryLogSize = pBamLogs->actualRecoveryLogSize;

    rc = create_log_file(msp_log_file_name, pMspLog, mspLogSize);
    if (rc != 0)
    {
        BP3_PRINTF(" %s Error: Failed to create MSP log file rc=%d \n", BSTD_FUNCTION, rc);
    }

    rc = create_log_file(otpip_log_file_name, pOtpIpLog, otpIpLogSize);
    if (rc != 0)
    {
        BP3_PRINTF(" %s Error: Failed to create OTP/IP log file rc=%d \n", BSTD_FUNCTION, rc);
    }

    rc = create_log_file(sage_log_file_name, pSageLog, sageLogSize);
    if (rc != 0)
    {
        BP3_PRINTF(" %s Error: Failed to create SAGE log file rc=%d \n", BSTD_FUNCTION, rc);
    }

    if (recoveryLogSize > 0)
    {
        rc = create_log_file(recovery_log_file_name, pRecoveryLog, recoveryLogSize);
        if (rc != 0)
        {
            BP3_PRINTF(" %s Error: Failed to create Recovery log file rc=%d \n", BSTD_FUNCTION, rc);
        }

    }

    if ( strcmp(bp3_errors[pBamStatus->bspStatus], "BAM OTP Key Invalid") == 0 )
    {
        handle_bam_otp_key_invalid(pBamStatus->customerID);
    }
    else
    {
        uint32_t    statusStringArraySize = sizeof(sBamProgrammingStatus)/sizeof(char *);
        BP3_PRINTF("\n###############################################################\n");
        BP3_PRINTF("# BAM Programming Status: %s\n", pBamStatus->bamProgrammingStatus < statusStringArraySize ? sBamProgrammingStatus[pBamStatus->bamProgrammingStatus] : sBamProgrammingStatus[statusStringArraySize-1]);
        BP3_PRINTF("#\n");
        BP3_PRINTF("# %s\n", pBamStatus->bspStatus < COUNT(bp3_errors) ? bp3_errors[pBamStatus->bspStatus] : "Unrecognized eror");
        BP3_PRINTF("###############################################################\n\n");
    }

    if (verboseLogs)
    {
        if (mspLogSize > 0)
            print_buffer_raw_data("MSP Log", pMspLog, mspLogSize);
        if (otpIpLogSize > 0)
            print_buffer_raw_data("OTP/IP Log", pOtpIpLog, otpIpLogSize);
        if (sageLogSize > 0)
            print_buffer_raw_data("SAGE Log", pSageLog, sageLogSize);
        if (recoveryLogSize > 0)
            print_buffer_raw_data("Recovery Log", pRecoveryLog, recoveryLogSize);
    }
    else
    {
        /* for readability, insert a blank line after BAM programming state */
        BP3_PRINTF("\n");
    }

leave:

    if (pBamStatus!= NULL)
    {
        NEXUS_Memory_Free(pBamStatus);
        pBamStatus = NULL;
    }

    if (pBamLogs != NULL)
    {
        NEXUS_Memory_Free(pBamLogs);
        pBamLogs = NULL;
    }

    return rc;
}

static int get_otpip_log(int argc, char *argv[])
{
    int         rc = 0;
    int         opt;
    uint8_t    *pOtpIpLog = NULL;
    uint32_t    otpIpLogSize = BP3_MAX_STANDALONE_OTPIP_LOG_FILE_SIZE;
    bool        verboseLogs = false;

    while ((opt = getopt(argc, argv, "f:v")) != -1)
    {
        switch (opt)
        {
            case 'v':
                verboseLogs = true;
                break;
            default:
              rc = _usage(argv[0]);
              goto leave;
        }
    }

    pOtpIpLog = BKNI_Malloc(otpIpLogSize);
    if (!pOtpIpLog)
    {
        BDBG_ERR(("%s: failed to allocate buffer for OTP/IP log", BSTD_FUNCTION));
        rc = BERR_OUT_OF_SYSTEM_MEMORY;
        goto leave;
    }

    rc = BP3_SEC_HAL_GetBamOtpIpLog(pOtpIpLog, &otpIpLogSize);
    if (rc != BERR_SUCCESS)
    {
        BP3_PRINTF(" %s Error: Failed to get OTP/IP log rc=%d \n", BSTD_FUNCTION, rc);
        goto leave;
    }

    rc = create_log_file(otpip_standalone_log_file_name, pOtpIpLog, otpIpLogSize);
    if (rc != 0)
    {
        BP3_PRINTF(" %s Error: Failed to create OTP/IP log file rc=%d \n", BSTD_FUNCTION, rc);
    }

    if (verboseLogs)
    {
        print_buffer_raw_data("OTP/IP Log", pOtpIpLog, otpIpLogSize);
    }
    else
    {
        /* for readability, insert a blank line after BAM programming state */
        BP3_PRINTF("\n");
    }

leave:
    if (pOtpIpLog != NULL)
    {
        BKNI_Free(pOtpIpLog);
    }

    return rc;
}

static int get_recovery_log(int argc, char *argv[])
{
    int         rc = 0;
    int         opt;
    char        bamSuifFilePath[BP3_MAX_FILE_NAME_LENGTH] = "bam.bin";
    uint8_t    *pRecoveryLog = NULL;
    uint32_t    recoveryLogSize = BP3_MAX_STANDALONE_RECOVERY_LOG_FILE_SIZE;
    bool        verboseLogs = false;

    while ((opt = getopt(argc, argv, "f:v")) != -1)
    {
        switch (opt)
        {
            case 'f':
                strncpy(bamSuifFilePath, optarg, BP3_MAX_FILE_NAME_LENGTH - 1);
                bamSuifFilePath[BP3_MAX_FILE_NAME_LENGTH - 1] = '\0';
                break;
            case 'v':
                verboseLogs = true;
                break;
            default:
              rc = _usage(argv[0]);
              goto leave;
        }
    }

    BDBG_LOG(("%s - at line %d bamSuifFileName: %s \n", BSTD_FUNCTION, __LINE__, bamSuifFilePath));

    pRecoveryLog= BKNI_Malloc(recoveryLogSize);
    if (!pRecoveryLog)
    {
        BDBG_ERR(("%s: failed to allocate buffer for Recovery log", BSTD_FUNCTION));
        rc = BERR_OUT_OF_SYSTEM_MEMORY;
        goto leave;
    }

    rc = BP3_SEC_HAL_GetBamRecoveryLog(bamSuifFilePath, pRecoveryLog, &recoveryLogSize);
    if (rc != BERR_SUCCESS)
    {
        BP3_PRINTF(" %s Error: Failed to get Recovery log rc=%d \n", BSTD_FUNCTION, rc);
        goto leave;
    }

    rc = create_log_file(recovery_standalone_log_file_name, pRecoveryLog, recoveryLogSize);
    if (rc != 0)
    {
        BP3_PRINTF(" %s Error: Failed to create Recovery log file rc=%d \n", BSTD_FUNCTION, rc);
    }

    if (verboseLogs)
    {
        print_buffer_raw_data("Recovery Log", pRecoveryLog, recoveryLogSize);
    }
    else
    {
        /* for readability, insert a blank line after BAM programming state */
        BP3_PRINTF("\n");
    }

leave:
    if (pRecoveryLog != NULL)
    {
        BKNI_Free(pRecoveryLog);
    }

    return rc;
}

int bp3_handle_bam_command(int argc, char *argv[])
{
    int rc = 0;
    if (argc >= 3 && strcmp(argv[2], "process") == 0)
    {
        pthread_t statusMonitorThreadId = 0;

        BDBG_MSG(("%s - at line %d processing BAM file\n", BSTD_FUNCTION, __LINE__));
        if ( pthread_create(&statusMonitorThreadId, NULL, statusMonitorFunc, NULL) )
        {
            BP3_PRINTF(" %s Error: Failed to create status monitoring thread \n", BSTD_FUNCTION);
        }

        rc = process_bam_suif_file(argc, argv);
        if (rc == BERR_SUCCESS)
        {
            if (statusMonitorThreadId)
              pthread_join(statusMonitorThreadId, NULL);
        }
#if !defined(ANDROID)
        else
        {
            /* error case: immediately terminate status monitoring thread */
            if (statusMonitorThreadId)
              pthread_cancel(statusMonitorThreadId);
        }
#endif
    }
    else if (argc >= 3 && strcmp(argv[2], "otpiplog") == 0)
    {
        BDBG_MSG(("%s - at line %d getting standalone OTP/IP log\n", BSTD_FUNCTION, __LINE__));
        rc = get_otpip_log(argc, argv);
    }
    else if (argc >= 3 && strcmp(argv[2], "recoverylog") == 0)
    {
        BDBG_MSG(("%s - at line %d getting standalone Recovery log\n", BSTD_FUNCTION, __LINE__));
        rc = get_recovery_log(argc, argv);
    }
    else
    {
        BP3_PRINTF("\n!!!Error: Invalid %s %s command option.", argv[0], argv[1]);
        rc = _usage(argv[0]);
    }

    return rc;
}

#endif /* #ifdef SAGE_SUPPORT */

#endif // #if !defined(BP3_TELCO_SUPPORT)
