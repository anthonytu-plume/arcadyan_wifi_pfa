/***********************************************************************
 * <:copyright-BRCM:2016:DUAL/GPL:standard
 *
 *    Copyright (c) 2016 Broadcom
 *    All Rights Reserved
 *
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 *
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 ************************************************************************/

/*!\file bcm_imgutil.c
 * \brief Broadcom firmware image utils.  Most of this file is copied from
 *        cms_util/image.c   This file is the correct place for most
 *        Broadcom image utils, since the image functions applies to
 *        non-CMS builds as well.   Going forward, make fixes and enhancements
 *        in this file and redirect calls from image.c to this file.
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <net/if.h>

#include "board.h"
#include "bcm_boarddriverctl.h"

#include "genutil_crc.h"
#include "bcm_flashutil.h"
#include "bcm_flashutil_nand.h"
#include "bcm_flashutil_emmc.h"
#include "bcm_flashutil_nor.h"
#ifdef BCM_FLASH_VFBIO
#include "bcm_flashutil_vfbio.h"
#endif
#include "bcm_imgutil.h"
#include "libfdt.h"


// Always log errors
#define imgutil_error(fmt, arg...) \
  printf("ERROR[%s.%u]: " fmt "\n", __FUNCTION__, __LINE__, ##arg)

// If you want to log sparse messages, uncomment out the following line
// #define CC_IMGUTIL_NOTICE 1
#if defined(CC_IMGUTIL_NOTICE)
#define imgutil_notice(fmt, arg...) \
  printf("NOTICE[%s.%u]: " fmt "\n", __FUNCTION__, __LINE__, ##arg)
#else
#define imgutil_notice(fmt, arg...)
#endif /* CC_IMGUTIL_NOTICE */

// If you want to log full debug messages, uncomment out the following line
// #define CC_IMGUTIL_DEBUG 1
#if defined(CC_IMGUTIL_DEBUG)
#define imgutil_debug(fmt, arg...) \
  printf("DEBUG[%s.%u]: " fmt "\n", __FUNCTION__, __LINE__, ##arg)
#else
#define imgutil_debug(fmt, arg...)
#endif /* CC_IMGUTIL_DEBUG */

static UBOOL8 matchChipId(const char *strTagChipId, const char *signature2);

UBOOL8 bcmImg_MatchChipId( const char *strTagChipId )
{
    return(matchChipId(strTagChipId, NULL));
}

UBOOL8 bcmImg_MatchRevId( const char *strTagRevId )
{
    UINT32 revId;
    UINT32 tagRevId = strtol(strTagRevId, NULL, 16);
    UBOOL8 match = FALSE;

    devCtl_boardIoctl(BOARD_IOCTL_GET_CHIP_REV, 0, NULL, 0, 0, (void *)&revId);
    if(strTagRevId[2] == '+')
    {
        if(revId >= tagRevId)
            match = TRUE;
    }
    else if(revId == tagRevId)
    {
        match = TRUE;
    }

    return match;
}

/**
 * @return TRUE if the modem's chip id matches that of the image.
 */
static UBOOL8 matchChipId(const char *strTagChipId, const char *signature2 __attribute__((unused)))
{
    UINT32 tagChipId = 0;
    UINT32 chipId;
    UBOOL8 match;

    /* this is the image's chip id */
    tagChipId = (UINT32) strtol(strTagChipId, NULL, 16);

    /* get the system's chip id */
    devCtl_getChipId(&chipId);
    if (tagChipId == chipId)
    {
        match = TRUE;
    }
    else if (tagChipId == CHIP_FAMILY_ID_HEX)
    {
        match = TRUE;
    }
    else
    {
        imgutil_error("Chip Id error.  Image Chip Id = %04x, Board Chip Id = %04x.", tagChipId, chipId);
        match = FALSE;
    }
    return match;
}

BcmRet get_mtd_device_size(const char * partition, unsigned int * size)
{
    FILE *fp;
    char sze[MAX_MTD_NAME_SIZE]     = {0};
    char line[MAX_MTD_NAME_SIZE*2]  = {0};
    char name[MAX_MTD_NAME_SIZE]    = {0};
    char compare[MAX_MTD_NAME_SIZE] = {0};
    long int temp;

    if ( (fp = fopen("/proc/mtd","r")) == 0)
    {
        printf("ERROR in %s!!! Could not open /proc/mtd\n", __FUNCTION__);

        return(BCMRET_OPEN_FILE_ERROR);
    }

    snprintf(compare, sizeof(compare), "%s%s%s", "\"", partition, "\"");

    while(fgets(line, MAX_MTD_NAME_SIZE*2, fp))
    {
        sscanf(line, "%*s %s %*s %s", sze, name);

        if(!strncmp(name, compare, strlen(compare)))
        {
	    unsigned int temp2;
            fclose(fp);

            temp = strtol(sze, NULL, 16);
            getFlashTotalSizeKb(&temp2);

            if ((temp > 0) && (temp <= ((int)temp2 * 1024)))
            {
                *size = (unsigned int) temp;

                return(BCMRET_SUCCESS);
            }

            printf("ERROR in %s!!! Could not get mtd partition %s device size\n", __FUNCTION__, partition);
            *size = 0;
            return(BCMRET_INTERNAL_ERROR);
        }
    }

    fclose(fp);

    printf("%s: MTD partition/device %s not found/opened\n", __FUNCTION__, partition);
    return(BCMRET_OBJECT_NOT_FOUND);
}

unsigned int bcmImg_getImageFlashSize(void)
{
   UINT32 flashSize=0;
   BcmRet ret = BCMRET_OBJECT_NOT_FOUND;

   unsigned int gFlashInfo = 0;

   getFlashInfo(&gFlashInfo);

   if (gFlashInfo == FLASH_INFO_FLAG_NAND)
   {
      ret = get_mtd_device_size("image", &flashSize);
   }
   else if (gFlashInfo == FLASH_INFO_FLAG_EMMC)
   {
      uint64_t flashSize64, r;
      uint32_t flashSizeKb;
      flashSize64 = emmcGetAvailLoaderSpace();
      if (flashSize64 > UINT_MAX) {
          printf("Variable named flashSize64 will be overflowed!\n");
      }

      /* Total available writeable flash size */
      getFlashTotalSizeKb(&flashSizeKb);
      r = (flashSizeKb * 1024) - flashSize64;
      if (r > UINT_MAX) {
          printf("Variable named r will be overflowed!\n");
      }
      if (flashSize64 > UINT64_MAX -r) {
          printf("Variable named flashSize64 will be overflowed!\n");
      } else {
          flashSize64 += r;
      }

      flashSize = (flashSize64 > UINT_MAX) ? UINT_MAX : flashSize64;
      printf("HACK: FLASH SIZE %u\n", flashSize);
      ret = BCMRET_SUCCESS;
   }
#if BCM_FLASH_VFBIO
   else if (gFlashInfo == FLASH_INFO_FLAG_VFBIO)
   {
       /* TODO: Simply get rudimentary flash size here, detailed flash size
        * calculations are done inside the upgrade utility */
      int img_idx = getUpgradePartition();
      uint64_t flashSize64, r;
      if( img_idx != -1 )
      {
          flashSize64 = vfbioGetAvailLoaderSpace(); 
          if (flashSize64 > UINT_MAX) {
              printf("Variable named flashSize64 will be overflowed!\n");
          }
	  r = vfbioGetAvailImgSpace(img_idx);
          if (r > UINT_MAX) {
              printf("Variable named r will be overflowed!\n");
          }
          if (flashSize64 > UINT64_MAX -r) {
              printf("Variable named flashSize64 will be overflowed!\n");
              flashSize64 = UINT_MAX;
          }else{
              flashSize64 += r;
          }
      }
      else
      {
          uint64_t size1 = vfbioGetAvailImgSpace(1), r;
          flashSize64 = vfbioGetAvailImgSpace(2);
          if(size1 < flashSize64)
               flashSize64 = size1;
          r = vfbioGetAvailLoaderSpace();
          if (flashSize64 > UINT64_MAX -r) {
              printf("Variable named flashSize64 will be overflowed!\n");
              flashSize64 = UINT_MAX;
          }else{
              flashSize64 += r;
          }
          printf("%s: getUpgradePartition failed, estimated available flash size could be less then actually\n", __FUNCTION__);
      }
      // clip if needed as historically it is 32 bits only, 4GB should be enough any case 
      flashSize = (flashSize64 > UINT_MAX) ? UINT_MAX : flashSize64; 
      printf("%s: Flash size %" PRIx64 " (clipped %x)\n", __FUNCTION__, flashSize64, flashSize);
      ret = BCMRET_SUCCESS;
   }
#endif
   else if (gFlashInfo == FLASH_INFO_FLAG_NOR)
         ret = get_mtd_device_size(SPI_NOR_FLASH_NAME, &flashSize);

   if (ret != BCMRET_SUCCESS)
   {
      imgutil_error("Could not get flash size, return 0");
      flashSize = 0;
   }

   return flashSize;
}


unsigned int bcmImg_getConfigFileMaxLen()
{
    return CMS_CONFIG_FILE_MAX_LEN;
}


unsigned char bcmImg_willFitInFlash(unsigned int imageSize)
{
   UINT32 flashSize;

   flashSize = bcmImg_getImageFlashSize();

   imgutil_debug("flash size is %u bytes, imageSize=%u bytes", flashSize, imageSize);

   return (flashSize > (imageSize + CMS_IMAGE_OVERHEAD));
}


unsigned char bcmImg_isConfigFileLikely(const char *buf)
{
   const char *header = "<?xml version";
   const char *dslCpeConfig = "<DslCpeConfig";
   UINT32 len, i;
   UBOOL8 likely=FALSE;

   if (strncmp(buf, "<?xml version", strlen(header)) == 0)
   {
      len = strlen(dslCpeConfig);
      for (i=20; i<50 && !likely; i++)
      {
         if (strncmp(&(buf[i]), dslCpeConfig, len) == 0)
         {
            likely = TRUE;
         }
      }
   }

   return likely;
}


void bcmImg_reboot(void)
{
    // This is an immediate hardware reset, which causes a reboot.
    // Consider using bcmImg_busybox_reboot(), or even better, bcmUtl_loggedBusybox_reboot().
    sync();
    devCtl_boardIoctl(BOARD_IOCTL_MIPS_SOFT_RESET, 0, NULL, 0, 0, 0);
}

void bcmImg_busybox_reboot(void)
{
    // This is a more graceful reboot, just like typing reboot in busybox shell.
    // If possible, use bcmUtl_loggedBusybox_reboot().
    sync();
   if ( system("reboot") != 0 )
      imgutil_error("Failed to run reboot cmd.");
}


CmsImageFormat bcmImg_validateImage(const char *imageBuf, UINT32 imageLen)
{
   CmsImageFormat result = CMS_IMAGE_FORMAT_INVALID;

   if (imageBuf == NULL)
   {
      imgutil_error("FORMAT_INVALID");
      return CMS_IMAGE_FORMAT_INVALID;
   }

   if ((imageLen > sizeof(struct fdt_header)) && (fdt_check_header(imageBuf) == 0))
   {
      /* Found a valid Broadcom defined TAG record at the beginning of the image */
      imgutil_debug("Broadcom pktb format verified.");

      //FIXME: Cannot detemine total size of image at this point since we may not
      //have the entire dtb in memory. Will do that later
      result = CMS_IMAGE_FORMAT_BROADCOM;
   }

   imgutil_debug("returning image format %d", result);

   return result;
}

CmsImageFormat bcmImg_parseImgHdr(UINT8 *bufP, UINT32 bufLen)
{
   CmsImageFormat result = CMS_IMAGE_FORMAT_INVALID;

   if (bufP == NULL)
   {
       imgutil_debug("NULL bufP pointer.");
       result = CMS_IMAGE_FORMAT_INVALID;
   }
   else if ((bufLen > CMS_CONFIG_FILE_DETECTION_LENGTH) &&
            bcmImg_isConfigFileLikely((char*)bufP))
   {
       imgutil_debug("Detected possible CMS XML config file format");
       result = CMS_IMAGE_FORMAT_XML_CFG;
   }
   else if ((bufLen > sizeof(struct fdt_header)) && (fdt_check_header(bufP) == 0))
   {
       imgutil_debug("Detected Broadcom pkgtb image format.");
       result = CMS_IMAGE_FORMAT_BROADCOM;
   }

   return result;
}

/*
 * IMGUTIL_TODO: the following logic is replicated in a few places.
 * To consolidate.
 * ./private/apps/tr69c/main/informer.c: allocSize -= 64 * 1024;
 * ./gpl/apps/ftpd/ftpd/commands.c:   totalAllocatedSize -= 64 * 1024;
 */

/*
 * If maxBufSize is initialized, try that (with allocSize = maxBufSize)
 * and if still failing, try reducing 64K from allocSize and try again as
 * long as allocSize > CMS_IMAGE_REQUIRED_LEN.
 */
UINT8* bcmImg_allocImgBuf(UINT32 maxBufSize, UINT32 *allocBufSizeP)
{
    UINT32 allocSize;
    UINT8 *bufP = NULL;

    if (maxBufSize > 0)
    {
        allocSize = maxBufSize;
    }
    else
    {
        allocSize = bcmImg_getImageFlashSize();
    }

    imgutil_debug("bcmImg_allocImgBuf() begin, %d", allocSize);

    if ((bufP = (UINT8*)malloc(allocSize)) == NULL)
    {
        /* TODO: this logic in commands.c does not seem to be correct. */
        /* if (maxBufSize > 0) */
        {
            while (((bufP = (UINT8*)malloc(allocSize)) == NULL) &&
              (allocSize > CMS_IMAGE_REQUIRED_LEN))
            {
               allocSize -= 64 * 1024;
               imgutil_debug("Try allocating %d kb", allocSize/1024);
            }
        }

        if (bufP == NULL)
        {
            imgutil_error("Not enough memory to alloc %u bytes.", allocSize);
            *allocBufSizeP = 0;
            return NULL;
        }
    }

    imgutil_debug("bcmImg_allocImgBuf() end, %d", allocSize);

    *allocBufSizeP = allocSize;
    return bufP;
}
