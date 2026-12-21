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

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <ctype.h>
#include <arpa/inet.h>

#include "bchp_common.h"
#include "bchp_sun_top_ctrl.h"
#include "nexus_platform.h"
#include "blst_slist.h"
#include "bp3_halapi.h"
#include "bp3_features.h"
#include "nexus_tee.h"
#include "nexus_tee_bp3_globalsram.h"

#include "sage_app_utils.h"
#include "bp3_session.h"
#include "bp3.h"
#include "bp3_module_host.h"
#include "bp3_module_ids.h"
#include "bp3_status.h"

#ifdef SAGE_SUPPORT
#include "bsagelib_drm_types.h"
#define BINFILE_DRMTYPE_IZB BSAGElib_BinFileDrmType_eBp3iZB
#else
#include "astra_drm_types.h"
#define BINFILE_DRMTYPE_IZB ASTRA_BinFileDrmType_eBp3iZB
#endif

extern bp3featuresStruct bp3_features[];
BLST_S_HEAD(bp3_featuresList, bp3featuresStruct);

#define FEATURE_BYTES 32
static const char *ipOwners[] = {"Unused", "Broadcom", "Dolby", "Rovi", "Technicolor", "DTS"};

static uint32_t features[BP3_GlobalSram_IPLicensing_Info_size-1];

static struct {
    eSramMap SramMap[7];
} owners[] = {
    { {Video0, Video1, Host, Audio, Sage, Astra, Reserved} },
    { {Audio, Host} },
    { {Host} },
    { {0, Host} },
    { {Audio} }
};

static const uint32_t crctable[] =
{
 0x00000000, 0x1db71064, 0x3b6e20c8, 0x26d930ac,
 0x76dc4190, 0x6b6b51f4, 0x4db26158, 0x5005713c,
 0xedb88320, 0xf00f9344, 0xd6d6a3e8, 0xcb61b38c,
 0x9b64c2b0, 0x86d3d2d4, 0xa00ae278, 0xbdbdf21c
};

#define DRM_FORMAT_600 0xCC060000
#define  CRC_XOR_IO  0xFFFFFFFF

static inline void* coverity_cast(void *ptr) { // dummy function to make coverity happy
  return ptr;
}

BDBG_MODULE(bp3_status);

#ifdef CATCH_OUTPUT
char* get_output() { return output; }
void free_output() {  FREE_OUTPUT }
#endif

static uint32_t
crc32_update(uint32_t crc, const void* message, uint32_t msg_length)
{
    const uint8_t *cmsg = (uint8_t *)message;
    crc ^= CRC_XOR_IO;
    while(msg_length--){
        crc ^= *cmsg++;
        crc = crctable[crc & 0x0F] ^ (crc >> 4);
        crc = crctable[crc & 0x0F] ^ (crc >> 4);
    }
    return crc^CRC_XOR_IO;
}

static int _check_Bp3_Crc(int fd)
{
    int rc = 0;
    uint8_t *pBuff = NULL;
    uint32_t crc;
    uint32_t temp,targetCrc;
    ssize_t readSize = 0;

    /*determine file size, allocate buffer, and verify CRC*/
    off_t f_size = lseek(fd, 0L, SEEK_END);
    /*read CRC*/
    lseek(fd, (f_size-4), SEEK_SET);
    readSize = read(fd, (void*)&temp, 4);
    if( readSize != 4) {
        rc = -1;
        goto end;
    }
    targetCrc = ntohl(temp);

    /*rewind*/
    lseek(fd, 0L, SEEK_SET);

    pBuff = (uint8_t*)BKNI_Malloc((uint32_t)f_size);
    if(!pBuff) {
        rc = -1;
        goto end;
    }
    readSize = read(fd, (void*) pBuff, (ssize_t)f_size);
    if( readSize != (ssize_t)f_size) {
        BP3_PRINTF("size mismatch (read %d, expected %d)\n", (uint32_t)readSize, (uint32_t)f_size);
        rc = -1;
        goto end;
    }

    /*rewind*/
    lseek(fd, 0L, SEEK_SET);

    crc = crc32_update(0, pBuff, (uint32_t)(f_size - sizeof(uint32_t)));
    if ( crc != targetCrc ) {
        BP3_PRINTF("CRC mismatch (computed 0x%x, expected 0x%x)\n", crc, targetCrc);
        rc = -1;
        goto end;
    }
end:
    if(pBuff)
        BKNI_Free(pBuff);

    BDBG_LOG(("%s: Exit with status = %d\n", BSTD_FUNCTION, rc));

    return rc;
}


int bp3_get_chip_info (
    uint8_t  *pFeatureList,
    uint32_t  featureListByteSize,
    uint32_t *pProductID,
    uint32_t *pSecurityCode,
    uint32_t *pBondOption,
    bool     *pProvisioned)
{
    int rc = 0;
    uint8_t *pFeatures = NULL;

    pFeatures = TEE_BP3Module_Malloc(featureListByteSize);
    if (pFeatures == NULL)
    {
      rc = -1;
      goto error;
    }

    if (TEE_BP3Module_GetChipInfo (
        pFeatures,
        featureListByteSize,
        pProductID,
        pSecurityCode,
        pBondOption,
        pProvisioned))
    {
        rc = -9;
        goto error;
    }
    // copy feature list
    memcpy(pFeatureList, pFeatures, featureListByteSize);

error:
    if (pFeatures != NULL)
    {
        NEXUS_Memory_Free(pFeatures);
    }
    if (rc)
    {
        fprintf(stderr, "%s ERROR #%d\n", BSTD_FUNCTION, rc);
    }
    return rc;
}

int bp3_get_opt_id(uint32_t *pOtpIdHigh, uint32_t *pOtpIdLow)
{
    int rc = 0;

    if (TEE_BP3Module_GetOtpId(pOtpIdHigh, pOtpIdLow))
    {
        rc = -8;
        goto error;
    }
error:
    if (rc)
    {
        fprintf(stderr, "%s ERROR #%d\n", BSTD_FUNCTION, rc);
    }
    return rc;
}


static bool isOn(bitmapStruct bitmap[], uint8_t owner, uint8_t bit)
{
    bitmapStruct i = bitmap[bit];
    return ((features[(int)owners[owner-1].SramMap[i.key]] & i.value) == 0);
}

static int readBp3(uint32_t** lics, uint32_t *num, uint32_t *otpIdHi, uint32_t *otpIdLo,
    uint32_t** paks, uint32_t *numPaks, const char* bp3binFilePath, bool *iZbDrmType)
{
  int rc = 0;
  ssize_t readSize = 0;
  uint32_t temp = 0;
  off_t pos = 0;
  uint32_t numBytes = 0;
  uint32_t id[2];
  uint32_t bp3OtpPersonalityCode = 0;
  uint32_t mainOtpKeyIndex = 0;
  uint32_t aMainOtpKeyIndexOtpId[2] = {0,0};
  uint32_t mainOtpCrIndex = 0;
  uint32_t aMainOtpCrIndexOtpId[2] = {0,0};
  uint32_t numClearDataFields = 0;
  uint8_t  debug3ByteString[3] = {0,0,0};

  *iZbDrmType = false;

  int fd = open(bp3binFilePath, O_RDONLY);
  if (fd == -1)
    goto bp3_bin_err;

  rc = _check_Bp3_Crc(fd);
  if(rc != 0)
      goto bp3_bin_err;

/* Check for DRM Format 6 bp3.bin which has CRC attached and clear data inside DRM bin */
{
    uint32_t drmFormat;

    readSize = read(fd, (void*) &temp, 4);
    if (readSize != 4)
        goto bp3_bin_err;

    drmFormat = ntohl(temp);
    BDBG_LOG(("drmFormat 0x%08x\n",drmFormat));
    if (drmFormat == DRM_FORMAT_600)
    {
        int offsetToClearData;
        /* skip over encrypted BP3_CCF section */
        pos = lseek(fd, 0x120, SEEK_SET);
        if (pos != 0x120)
            goto bp3_bin_err;
        readSize = read(fd, (void*) &temp, 4);
        if (readSize != 4)
            goto bp3_bin_err;
        BP3_PRINTF("bp3_ccf offset in drm 0x%08x \n",ntohl(temp));
        offsetToClearData = ntohl(temp);
        offsetToClearData += 16-(offsetToClearData % 16)+0x130+0x50;
        pos = lseek(fd, offsetToClearData, SEEK_SET);
        if (pos != offsetToClearData)
            goto bp3_bin_err;
        readSize = read(fd, (void*) &temp, 4);
        if (readSize != 4)
            goto bp3_bin_err;

        /* read the clear data section data byte size */
        numClearDataFields = ntohl(temp);
        BP3_PRINTF("number of clear data fields %u \n",numClearDataFields);
        offsetToClearData += 16;
        pos = lseek(fd, offsetToClearData, SEEK_SET);
        if (pos != offsetToClearData)
            goto bp3_bin_err;
        readSize = read(fd, (void*) &temp, 4);
        if (readSize != 4)
            goto bp3_bin_err;

        /* read the number of License Sequence Numbers */
        *num = ntohl(temp);
        BP3_PRINTF("number of License Sequence Numbers in drm %u\n",*num/4);
        if (*num > 64000)
            goto bp3_bin_err;
        if (*num > 0)
        {
            *lics = BKNI_Malloc(*num);
            if (!*lics)
                goto bp3_bin_err;
            offsetToClearData += 16;
            pos = lseek(fd, offsetToClearData, SEEK_SET);
            if (pos != offsetToClearData)
                goto bp3_bin_err;
            readSize = read(fd, (void*)*lics, *num);
            if (readSize != (ssize_t) *num)
                goto bp3_bin_err;
            numBytes = *num;
            offsetToClearData += numBytes & 0xFFFFFFF0;
            *num /= 4;
            for (uint32_t i=0; i < *num; i++)
            {
                (*lics)[i] = ntohl((*lics)[i]);
                BP3_PRINTF("license[%d] = %d\n",i,(*lics)[i]);
            }
        }

        /* read the number of PAKs */
        offsetToClearData += 16;
        pos = lseek(fd, offsetToClearData, SEEK_SET);
        if (pos != offsetToClearData)
            goto bp3_bin_err;
        readSize = read(fd, (void*) &temp, 4);
        if (readSize != 4)
            goto bp3_bin_err;
        *numPaks = ntohl(temp);
        BP3_PRINTF("number of PAKs in drm %u \n",*numPaks/4);
        if (*numPaks > 64000)
            goto bp3_bin_err;
        offsetToClearData += 16;
        if (*numPaks > 0)
        {
            *paks = BKNI_Malloc(*numPaks);
            if (!paks)
                goto bp3_bin_err;
            pos = lseek(fd, offsetToClearData, SEEK_SET);
            if (pos != offsetToClearData)
                goto bp3_bin_err;
            readSize = read(fd, (void*)*paks, *numPaks);
            if (readSize != (ssize_t) *numPaks)
                goto bp3_bin_err;
            numBytes = *num;
            offsetToClearData += numBytes & 0xFFFFFFF0;
            *numPaks /= 4;
            for (uint32_t i=0; i < *numPaks; i++)
            {
                (*paks)[i] = ntohl((*paks)[i]);
                BP3_PRINTF("pak[%d] = %d\n",i,(*paks)[i]);
            }
        }

        /* read the OTP ID A */
        offsetToClearData += 32;    // skip the size field
        pos = lseek(fd, offsetToClearData, SEEK_SET);
        if (pos != offsetToClearData)
            goto bp3_bin_err;
        readSize = read(fd, coverity_cast(id), sizeof(id));
        if (readSize != sizeof(id))
            goto bp3_bin_err;
        *otpIdHi = ntohl(id[0]);
        *otpIdLo = ntohl(id[1]);
        BP3_PRINTF("OTP ID A 0x%08X %08X\n",*otpIdHi, *otpIdLo);

        if (numClearDataFields == 8)
        {
            /* read the BP3 OTP Personality Code (valid on SCO part only) */
            offsetToClearData += 32;    // skip the size field
            pos = lseek(fd, offsetToClearData, SEEK_SET);
            if (pos != offsetToClearData)
                goto bp3_bin_err;
            readSize = read(fd, (void*) &temp, 4);
            if (readSize != 4)
                goto bp3_bin_err;
            bp3OtpPersonalityCode = ntohl(temp);
            debug3ByteString[0] = ('A' + ((bp3OtpPersonalityCode >> 12) & 0x3f) - 1);
            debug3ByteString[1] = ('A' + ((bp3OtpPersonalityCode >>  4) & 0x3f) - 1);
            BP3_PRINTF("BP3 OTP Personality Code 0x%08X %s \n",bp3OtpPersonalityCode, debug3ByteString);

            /* read the Main OTP Key Index (valid on SCO part only) */
            offsetToClearData += 32;    // skip the size field
            pos = lseek(fd, offsetToClearData, SEEK_SET);
            if (pos != offsetToClearData)
                goto bp3_bin_err;
            readSize = read(fd, (void*) &temp, 4);
            if (readSize != 4)
                goto bp3_bin_err;
            mainOtpKeyIndex = ntohl(temp);
            BP3_PRINTF("Main OTP Key Index %u\n", mainOtpKeyIndex);

            /* Read the Main OTP Key Index OTP ID value (valid on SCO part only) */
            offsetToClearData += 32;    // skip the size field
            pos = lseek(fd, offsetToClearData, SEEK_SET);
            if (pos != offsetToClearData)
                goto bp3_bin_err;
            readSize = read(fd, coverity_cast(id), sizeof(id));
            if (readSize != sizeof(id))
                goto bp3_bin_err;
            aMainOtpKeyIndexOtpId[0] = ntohl(id[0]);
            aMainOtpKeyIndexOtpId[1] = ntohl(id[1]);
            BP3_PRINTF("Main OTP Key Index OTP ID 0x%08X %08X\n", aMainOtpKeyIndexOtpId[0], aMainOtpKeyIndexOtpId[1]);

            /* Read the Main OTP Challenge Response Index  (valid on SCO part only) */
            offsetToClearData += 32;    // skip the size field
            pos = lseek(fd, offsetToClearData, SEEK_SET);
            if (pos != offsetToClearData)
                goto bp3_bin_err;
            readSize = read(fd, (void*) &temp, 4);
            if (readSize != 4)
                goto bp3_bin_err;
            mainOtpCrIndex = ntohl(temp);
            BP3_PRINTF("Main OTP Challenge Response Index %u\n", mainOtpCrIndex);

            /* Read the Main OTP Challenge Response OTP ID value (valid on SCO part only) */
            offsetToClearData += 32;    // skip the size field
            pos = lseek(fd, offsetToClearData, SEEK_SET);
            if (pos != offsetToClearData)
                goto bp3_bin_err;
            readSize = read(fd, coverity_cast(id), sizeof(id));
            if (readSize != sizeof(id))
                goto bp3_bin_err;
            aMainOtpCrIndexOtpId[0] = ntohl(id[0]);
            aMainOtpCrIndexOtpId[1] = ntohl(id[1]);
            BP3_PRINTF("Main OTP Challenge Response Index OTP ID 0x%08X %08X\n", aMainOtpCrIndexOtpId[0], aMainOtpCrIndexOtpId[1]);
        }
        goto bp3_bin_ok;
    }
}

  pos = lseek(fd, 0x50, SEEK_SET);
  if (pos != 0x50)
    goto bp3_bin_err;

  readSize = read(fd, (void*) &temp, 4);
  if (readSize != 4)
    goto bp3_bin_err;

  pos = ntohl(temp);
  off_t pos2 = lseek(fd, pos, SEEK_SET);
  if (pos != pos2)
    goto bp3_bin_err;

  readSize = read(fd, (void*) &temp, 4);
  if (readSize == 0)
  {
    /*
    ** We didn't find any clear attachments in the bp3.bin file.
    ** So, we'll check to see if this is an iZB bp3.bin file.
    ** If it is, we'll set the iZB DRM Type flag and immediately
    ** return with a bin file okay indication. Otherwise, return
    ** a bin file error.
    */
    uint32_t    drmType;
    pos = lseek(fd, 0xD0, SEEK_SET);
    if (pos != 0xD0)
      goto bp3_bin_err;

    readSize = read(fd, (void*) &temp, 4);
    if (readSize != 4)
      goto bp3_bin_err;

    drmType = ntohl(temp);
    if (drmType == BINFILE_DRMTYPE_IZB)
    {
        *iZbDrmType = true;
        goto bp3_bin_ok;
    }
    else
    {
        /* The bp3.bin may be an old format without clear attachments. */
        goto bp3_bin_err;
    }
  }
  else if (readSize != 4)
    goto bp3_bin_err;

  *num = ntohl(temp);
  if (*num > 64000)
    goto bp3_bin_err;
  if (*num > 0) {
    *lics = BKNI_Malloc(*num);
    if (!*lics)
      goto bp3_bin_err;

    readSize = read(fd, (void*) *lics, *num);
    if (readSize != (ssize_t) *num)
      goto bp3_bin_err;

    *num /= 4;
    for (uint32_t i = 0; i < *num; i++)
      (*lics)[i] = ntohl((*lics)[i]);
  }

  readSize = read(fd, coverity_cast(id), sizeof(id));
  if (readSize != sizeof(id))
    goto bp3_bin_err;
  *otpIdHi = ntohl(id[0]);
  *otpIdLo = ntohl(id[1]);

  // read 8 bytes, if failed, there's no pak, if succeeded, continue with pak
  readSize = read(fd, (void*) id, sizeof(id));
  if (readSize == sizeof(id)) {
    *numPaks = ntohl(id[0]);
    if (*numPaks < 64000) {
      *paks = BKNI_Malloc(*numPaks);
      if (*paks) {
        *numPaks /= 4;
        (*paks)[0] = ntohl(id[1]);
        if (*numPaks > 1) {
          ssize_t rest = (*numPaks - 1) * 4;
          readSize = read(fd, (void*) *paks + 4, rest);
          if (readSize == rest) {
            for (uint32_t i = 1; i < *numPaks; i++)
              (*paks)[i] = ntohl((*paks)[i]);
          }
          else {
            BKNI_Free(*paks);
            *paks = NULL;
          }
        }
      }
    }
  }

  goto bp3_bin_ok;

bp3_bin_err:
  rc = -1;

bp3_bin_ok:
  if (fd != -1)
    close(fd);

  return rc;
}

int read_features(uint32_t *features) {
    int rc = 0;

#ifdef SAGE_SUPPORT
    for(int i=0; i< BP3_GlobalSram_IPLicensing_Info_size-1; i++)
    {
        uint32_t *pFeature = features+i;
        NEXUS_Error rc;
        rc = NEXUS_Tee_BP3_GetGlobalSram(BP3_GlobalSram_eIPLicensing + (i+1), pFeature);
        if (rc) return BERR_TRACE(rc);
    }
#elif ASTRA_SUPPORT
#define FEATURE_SIZE 6
    uint32_t prodId = 0;
    uint32_t securityCode = 0;
    uint32_t  featureList[FEATURE_SIZE]; // ptr to audio, video0, video1, host, sage, host1 - starting with byte 0, 0 enabled
    uint32_t featureListSize = FEATURE_SIZE * 4;
    uint32_t bondOption = 0xFFFFFFFF;
    bool     provisioned = false;

    rc = bp3_get_chip_info(
      (uint8_t *) featureList,
      featureListSize,
      &prodId,
      &securityCode,
      &bondOption,
      &provisioned);
    BP3_CHECK_ERROR(rc, "Unable to read chip information\n");

    // re-arragne feature list to match global SRAM
    features[Video0] = featureList[Audio];
    features[Audio] = featureList[Video0];
    features[Host] = featureList[Sage];
    features[Sage] = featureList[Astra];
    features[Astra] = featureList[Video1];
    features[Video1] = featureList[Host];
leave:
#endif
  return rc;
}

void bp3_free_status(Bp3Status *pStatus) {
  if (pStatus->features) {
    for (int i = 0; pStatus->features[i].ipOwner != NULL; i++) {
      if (pStatus->features[i].name)
        free(pStatus->features[i].name);
      if (pStatus->features[i].value)
        free(pStatus->features[i].value);
    }
    BKNI_Free(pStatus->features);
  }
  if (pStatus->bp3Lics)
    BKNI_Free(pStatus->bp3Lics);
  if (pStatus->pakLics)
    BKNI_Free(pStatus->pakLics);
  if (pStatus->info)
    free(pStatus->info);
}

static char* fullPath(const char* file_name, const char* file_path) {
    size_t len = strlen(file_name) + strlen(file_path) + 2; // for '/' and trailing 0
    char *path = BKNI_Malloc(len);
    if (!path)
    {
        BDBG_ERR((" can't allocate buffer for file path "));
        return NULL;
    }
    if (BKNI_Snprintf(path, len, "%s/%s", file_path, file_name) != (int)(len-1))
    {
        BDBG_ERR(("%s - Cannot build final bp3.bin path", BSTD_FUNCTION));
        BKNI_Free(path);
        return NULL;
    }
    return path;
}

static bool multiBit(uint8_t val, bp3featuresStruct *f, bool bitFlag, featureStruct *feature)
{
  if (bitFlag) {
    for (uint32_t j = 1; j < f->Width; j++)
      if (val & 1 << (j - 1) && f->Values[j])
        BP3_PRINTF2(feature->value, "%s, ", f->Values[j]);
    if (feature->value && strlen(feature->value) > 1)
      strcpy(feature->value + strlen(feature->value) - 2, " \0");
  }
  else if (f->Values[val])
      feature->value = strdup(f->Values[val]);
  return feature->value && strlen(feature->value) > 1;
}

int bp3_get_status(Bp3Status *pStatus, const char* bp3_bin_file_name, const char* bp3_bin_file_path) {
  if (pStatus == NULL) return -1;
  int rc = 0;
  memset(pStatus, 0, sizeof(Bp3Status));

  char *bp3binFilePath = NULL;
  char *featureFile = NULL;
#ifdef BP3_TA_FEATURE_READ_SUPPORT
  rc = bp3_get_opt_id(&pStatus->otpIdHi, &pStatus->otpIdLo);
  CHECK_ERROR2(pStatus->info, rc, "Unable to read Chip ID\n")
#else
  NEXUS_Platform_ReadRegister(BCHP_BSP_GLB_CONTROL_v_PubOtpUniqueID_hi, &pStatus->otpIdHi);
  NEXUS_Platform_ReadRegister(BCHP_BSP_GLB_CONTROL_v_PubOtpUniqueID_lo, &pStatus->otpIdLo);
#endif

  // Supported with BP3 TA v4.0.9 and later
#ifdef BP3_TA_FEATURE_READ_SUPPORT
  uint32_t securityCode = 0;
  uint8_t  featureList[24]; // ptr to audio, video0, video1, host, sage - starting with byte 0, 0 enabled
  uint32_t featureListSize = 24;

  rc = bp3_get_chip_info(
    (uint8_t *)featureList,
    featureListSize,
    &pStatus->prodId,
    &securityCode,
    &pStatus->bondOption,
    &pStatus->provisioned);
  CHECK_ERROR2(pStatus->info, rc, "Unable to read chip information\n")

  pStatus->chipType[0] = CHIP_TYPE_CHAR1(securityCode);
  pStatus->chipType[1] = CHIP_TYPE_CHAR2(securityCode);
  pStatus->chipType[2] = 0;

  if (pStatus->bondOption == 95 || pStatus->bondOption == 96 || pStatus->bondOption == 98 || pStatus->bondOption == 99
      || (pStatus->bondOption != 0 && CMP_CHIP_TYPE(securityCode, "ZS"))) {
    BP3_PRINTF2(pStatus->info, "All features enabled. You are all set.\n");
  }
  else {
    // Get bp3.bin file path/name
    bp3binFilePath = fullPath(bp3_bin_file_name, bp3_bin_file_path);
    if (!bp3binFilePath)
    {
        goto leave;
    }

    if (IS_BP3_PRODUCTION_PART(pStatus->bondOption) && !pStatus->provisioned)
      BP3_PRINTF2(pStatus->info, "The BP3 part (prod ID %08x, %s part, Bond Option %d OTP ID %08x%08x) is not yet provisioned.\n",
          pStatus->prodId, pStatus->chipType, pStatus->bondOption, pStatus->otpIdHi, pStatus->otpIdLo);

    bool valid = false;
    struct stat fileStat;
    if (stat(bp3binFilePath, &fileStat) != 0) {
      if (IS_BP3_PRODUCTION_PART(pStatus->bondOption)) {
        if (pStatus->provisioned)
          BP3_PRINTF2(pStatus->info, "The BP3 part was provisioned but %s is missing.\n", bp3binFilePath);
      }
      else
        BP3_PRINTF2(pStatus->info, "The non-BP3 part doesn't have a %s file.\n", bp3binFilePath);
    }
    else {
      uint32_t idhi, idlo;
      bool iZbDrmType = false;
      if (readBp3(&pStatus->bp3Lics, &pStatus->bp3Num, &idhi, &idlo, &pStatus->pakLics, &pStatus->pakNum, bp3binFilePath, &iZbDrmType) != 0)
        if (IS_BP3_PRODUCTION_PART(pStatus->bondOption))
          if (pStatus->provisioned)
            BP3_PRINTF2(pStatus->info, "The BP3 part was provisioned but %s is invalid. Please remove it.\n", bp3binFilePath);
          else
            BP3_PRINTF2(pStatus->info, "And the %s is invalid. Please remove it before provisioning.\n", bp3binFilePath);
        else
          BP3_PRINTF2(pStatus->info, "The non-BP3 part may have been provisioned but %s is invalid. Please remove it.\n", bp3binFilePath);
      else if (iZbDrmType == true) {
        valid = true;
      }
      else {
        valid = idhi == pStatus->otpIdHi && idlo == pStatus->otpIdLo;
        if (!valid) {
          if (IS_BP3_PRODUCTION_PART(pStatus->bondOption))
            BP3_PRINTF2(pStatus->info, "The %s%s is for a different part.\n", pStatus->provisioned ? "BP3 part was provisioned but ": "existing ", bp3binFilePath);
          else
            BP3_PRINTF2(pStatus->info, "The non-BP3 part may have been provisioned but %s is for a different part.\n", bp3binFilePath);
          BP3_PRINTF2(pStatus->info, "It's for a part whose OTP ID is %08x%08x.\n", idhi, idlo);
          if (IS_BP3_PRODUCTION_PART(pStatus->bondOption) && !pStatus->provisioned)
            BP3_PRINTF2(pStatus->info, "Please remove this %s before provisioning.\n\n", bp3binFilePath);
          else
            BP3_PRINTF2(pStatus->info, "You'll need to %s this %s file.\n\n", pStatus->bondOption == 0 ? "replace" : "remove", bp3binFilePath);
        }
      }
    }

    if (!valid) {
      if (IS_BP3_PRODUCTION_PART(pStatus->bondOption))
        if (!pStatus->provisioned)
          BP3_PRINTF2(pStatus->info, "Broadcom users: please read and follow instructions on https://sites.google.com/a/broadcom.com/bp3/\n"
              "to provision the part, otherwise the part will not function properly.\n");
        else
          BP3_PRINTF2(pStatus->info, "Please goto http://bp3.igp.broadcom.net:1800/Device/Find\n"
              "or https://bp3.broadcom.com/Device/Find, enter %08x%08x,\n"
              "and click Search. Click on Download to download the BP3 bin\n"
              "and copy it to %s. This part's prod ID is %08x, %s part\n", pStatus->otpIdHi, pStatus->otpIdLo, bp3binFilePath,
              pStatus->prodId, pStatus->chipType);
      else {
        uint32_t familyId = 0;
        NEXUS_Platform_ReadRegister(BCHP_SUN_TOP_CTRL_CHIP_FAMILY_ID, &familyId);
        if (BP3_REQUIRED(familyId))
          BP3_PRINTF2(pStatus->info, "The non-BP3 part must be provisioned with BP3 licenses to enable Dolby Vision and TCH ITM/Prime.\n"
              "Broadcom users: please read and follow instructions on https://sites.google.com/a/broadcom.com/bp3/\n"
              "to provision the part. Optionally, ");
        else
          BP3_PRINTF2(pStatus->info, "Broadcom users: ");
        BP3_PRINTF2(pStatus->info, "please read and follow instructions on\n"
            "https://sites.google.com/a/broadcom.com/bp3/pak and\n"
            "request drm.bin and PAK file to enable Advanced Audio, BAS-D, etc.\n"
            "This part's prod ID is %08x, %s part, bond option %d, \n"
            "OTP ID %08x%08x\n",
            pStatus->prodId, pStatus->chipType, pStatus->bondOption, pStatus->otpIdHi, pStatus->otpIdLo);
      }
      goto leave;
    }
  }
#endif
  uint32_t feats[BP3_GlobalSram_IPLicensing_Info_size-1];
  rc = read_features(feats);
  CHECK_ERROR2(pStatus->info, rc, "Unable to read global SRAM for features\n")

  bitmapStruct bitmap[FEATURE_BYTES * 8];
  for (int i = 0; i < FEATURE_BYTES * 8; i++) {
    bitmap[i].key = i / 32;
    bitmap[i].value = 1 << (i % 32);
  }

  for (int i = 0; i < BP3_GlobalSram_IPLicensing_Info_size-1; i++)
    features[i] = feats[i];

  features[(uint32_t)Host] = ((feats[(uint32_t)Astra] & 0x3000000) << 1) | ((feats[(uint32_t)Sage] & 0xC0000000) >> 7) | ((feats[(uint32_t)Sage] & 0x7800000) >> 4) | ((feats[(uint32_t)Sage] & 0x7) << 16) | (feats[(uint32_t)Host] & 0x0000FFFF);
  features[(uint32_t)Astra] = (feats[(uint32_t)Astra] & 0xFC0F0000) | (feats[(uint32_t)Host] >> 16);
  features[(uint32_t)Reserved] = (feats[(uint32_t)Reserved] & 0xFF0F0000) | (feats[(uint32_t)Astra] & 0x00F0FFFF);

  // Supported with BP3 TA v4.0.9 and later
#ifdef BP3_TA_FEATURE_READ_SUPPORT
  if (pStatus->bondOption != 0 && ((pStatus->prodId & 0xFFFF0000) == 0x72680000 || (pStatus->prodId & 0xFFFF0000) == 0x72710000))
    features[(uint32_t)Host] |= 1;
#endif
  int count = 0;
  struct bp3_featuresList bp3FeaturesList;
  BLST_S_INIT(&bp3FeaturesList);

#ifdef ANDROID
  featureFile = "/data/vendor/misc/bp3/bp3_features.txt";
  FILE *ff = fopen(featureFile, "r");
  if (!ff) {
    featureFile = "/vendor/etc/bp3_features.txt";
    ff = fopen(featureFile, "r");
  }
#else
  featureFile = fullPath("bp3_features.txt", bp3_bin_file_path);
  if (!featureFile)
  {
      goto leave;
  }
  FILE *ff = fopen(featureFile, "r");
#endif
  if (ff) {
    char name[MAX_BP3_FEATURE_NAME_LENGTH];
    while (1) {
      bp3featuresStruct *f = (bp3featuresStruct*) BKNI_Malloc(sizeof(bp3featuresStruct));
      BKNI_Memset(f, 0, sizeof(bp3featuresStruct));
      int n = fscanf(ff, "%u,%u,%u,%u,%[^\r\n]\n", &f->OwnerId, &f->Bit, &f->Width, &f->BitFlag, name);
      if (n == 5) {
        f->Name = (char*) BKNI_Malloc(strlen(name) + 1);
        BKNI_Memcpy(f->Name, name, strlen(name) + 1);
        if (f->Width > 1) {
          int l = f-> BitFlag == 0 ? 1 << f->Width : (int)f->Width;
          f->Values = (char**) BKNI_Malloc(sizeof(char*) * l);
          BKNI_Memset(f->Values, 0, sizeof(char*) * l);
          for (int i = 0; i < l; i++) {
            int j = 0;
            int m = fscanf(ff, "%x=%[^\r\n]\n", &j, name);
            if (m != 2) {
              fgets(name, sizeof(name), ff); // skip this line
              break;
            }
            f->Values[j] = (char*) BKNI_Malloc(strlen(name) + 1);
            BKNI_Memcpy(f->Values[j], name, strlen(name) + 1);
          }
        }
        BLST_S_INSERT_HEAD(&bp3FeaturesList, f, link);
        count += 1;
      }
      else {
        bool isComment = false;
        if (n != EOF) {
          fgets(name, sizeof(name), ff);
          isComment = strncmp(name, "//", 2) == 0;
          if (!isComment)
            BP3_PRINTF("Error in bp3_features.txt, around: \"%s\"", name);
        }
        BKNI_Free(f);
        if (!isComment)
          break;
      }
    }
    fclose(ff);
  }
  else {
    BP3_PRINTF("Failed to read %s. Features will not be displayed.\n", featureFile);
    goto leave;
  }

  pStatus->features = BKNI_Malloc(sizeof(featureStruct) * (count+1));
  bp3featuresStruct* f = BLST_S_FIRST(&bp3FeaturesList);
  for (int i = count-1; f && i >=0; i--, f = BLST_S_FIRST(&bp3FeaturesList)) {
    pStatus->features[i].ipOwner = ipOwners[f->OwnerId];
    pStatus->features[i].name = strdup(f->Name);
    pStatus->features[i].value = NULL;
    if (f->Bit == ASTRA_TA_CUSTOMER_ID) {
      if (isOn(bitmap, f->OwnerId, f->Bit - 4)) {
        uint16_t v = 0;
        for (int j = 0; j < 11; j++)
          v |= isOn(bitmap, f->OwnerId, f->Bit + j) ? 0 : (1 << j);
        bool isBitmap = isOn(bitmap, f->OwnerId, f->Bit + 11);
        if (isBitmap && v == 0x3FF) {
          pStatus->features[i].enabled = true;
          pStatus->features[i].value = strdup("Broadcom internal");
        }
        else
          pStatus->features[i].enabled = multiBit(v, f, isBitmap, &pStatus->features[i]);
      }
      else
        pStatus->features[i].enabled = false;
    }
    else if (f->Bit == URSR_VERSION)
    {
      uint8_t v = 0;
      for (int j = 0; j < 8; j++)
        v |= isOn(bitmap, 1, URSR_VERSION + 8 + j) ? 0 : (1 << j);
      if (v != 0xFF) {
        BP3_PRINTF2(pStatus->features[i].value, "%d.", v);
        v = 0;
        for (int j = 0; j < 8; j++)
          v |= isOn(bitmap, 1, URSR_VERSION + j) ? 0 : (1 << j);
        BP3_PRINTF2(pStatus->features[i].value, "%d", v);
      }
      pStatus->features[i].enabled = true;
    }
    else if (f->Width > 1) {
      uint8_t v = 0;
      for (uint32_t j = 0; j < f->Width; j++)
        v |= isOn(bitmap, 1, f->Bit + j) ? 0 : (1 << j);
      pStatus->features[i].enabled = multiBit(v, f, f->BitFlag, &pStatus->features[i]);
    }
    else
        pStatus->features[i].enabled = isOn(bitmap, f->OwnerId, f->Bit);

    BLST_S_REMOVE_HEAD(&bp3FeaturesList, link);
    if (f->Width > 1) {
      int l = f-> BitFlag == 0 ? 1 << f->Width : (int)f->Width;
      for (int i = 0; i < l; i++)
        if (f->Values[i]) BKNI_Free(f->Values[i]);
      BKNI_Free(f->Values);
    }
    BKNI_Free(f->Name);
    BKNI_Free(f);
  }
  pStatus->features[count].ipOwner = NULL;

leave:
  if (bp3binFilePath)
    BKNI_Free(bp3binFilePath);
#ifndef ANDROID
  if (featureFile)
      BKNI_Free(featureFile);
#endif
  return rc;
}
