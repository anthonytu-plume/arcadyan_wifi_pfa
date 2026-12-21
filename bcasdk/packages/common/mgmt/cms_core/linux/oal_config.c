/***********************************************************************
 *
 *  Copyright (c) 2006-2008  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:standard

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


#include <sys/stat.h> /* for stat */
#include <fcntl.h>
#include <errno.h>
#include "../oal.h"
#include "cms_util.h"
#include "prctl.h"
#include "sysutil.h"
#include "sysutil_fs.h"
#include "genutil_crc.h"
#include "genutil_bcmstdlib_s.h"

// Define a huge max upper limit (100MB) for config file size for Coverity
#define MAX_CONFIG_FILE_LEN   (100*1024*1024)


/** Return the length field in the compressed config buf header.
 *
 * @param buf (IN) the compressed config header.
 *
 * @return the length field in the compressed config header.
 */
static UINT32 getCompressedConfigFileLength(const char *buf)
{
   char tmpbuf[COMPRESSED_CONFIG_HEADER_LENGTH];
   UINT32 headerLen=strlen(COMPRESSED_CONFIG_HEADER);
   UINT32 i, compressedLen;
   UBOOL8 found=FALSE;


   memcpy(tmpbuf, buf, COMPRESSED_CONFIG_HEADER_LENGTH);

   /* look for end marker and insert a null terminator */
   for (i=0; i < COMPRESSED_CONFIG_HEADER_LENGTH && !found; i++)
   {
      if (tmpbuf[i] == '>')
      {
         tmpbuf[i] = 0;
         found = TRUE;
      }
   }

   compressedLen = atoi(&(tmpbuf[headerLen]));
   cmsLog_debug("compressedLen=%d", compressedLen);

   /* sanity check for Coverity */
   if (compressedLen > MAX_CONFIG_FILE_LEN)
   {
      cmsLog_error("invalid length %u in compressed config file header", compressedLen);
      return -1;
   }

   return compressedLen;
}


/** Return the crc field in the crc config buf header.
 *
 * @param buf (IN) the crc config header.
 *
 * @return the crc field in the crc config header.
 */
static UINT32 getConfigCrc(const char *buf)
{
   char tmpbuf[CRC_CONFIG_HEADER_LENGTH];
   UINT32 headerLen=strlen(CRC_CONFIG_HEADER);
   UINT32 i, crc=0;
   UBOOL8 found=FALSE;
   CmsRet ret;


   memcpy(tmpbuf, buf, CRC_CONFIG_HEADER_LENGTH);

   /* look for end marker and insert a null terminator */
   for (i=0; i < CRC_CONFIG_HEADER_LENGTH && !found; i++)
   {
      if (tmpbuf[i] == '>')
      {
         tmpbuf[i] = 0;
         found = TRUE;
      }
   }

   ret = cmsUtl_strtoul(&(tmpbuf[headerLen]), 0, 0, &crc);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not convert crc header ret=%d, header=%s", ret, tmpbuf);
   }
   else
   {
      cmsLog_debug("crc in header 0x%x", crc);
   }

   return crc;
}


/** Get a bunch of information related to the config file headers in one call.
 *
 * Config files may start with a compression header and a CRC header,
 * or just a compression header, or just a CRC header, or no header.
 * Get information from those headers.
 *
 * @param buf (IN) Buffer read from the config flash.
 * @param len (IN) Length of buffer.
 * @param isCompressed  (OUT) TRUE if this is a compressed config file.
 * @param compressedLen (OUT) Length of compressed data from the header.
 * @param isCrc         (OUT) TRUE if there is a CRC header.
 * @param crc           (OUT) crc value from the header.
 *
 * @return number of bytes to start of real data, past all the headers.
 */
static UINT32 getConfigHeaderInfo(const char *buf, UINT32 len, UBOOL8 *isCompressed, UINT32 *compressedLen, UBOOL8 *isCrc, UINT32 *crc)
{
   cmsLog_debug("len=%d", len);

   *isCompressed = FALSE;
   *compressedLen = 0;
   *isCrc = FALSE;
   *crc = 0;

   if ((len > COMPRESSED_CONFIG_HEADER_LENGTH) &&
       (!cmsUtl_strncmp(buf, COMPRESSED_CONFIG_HEADER, strlen(COMPRESSED_CONFIG_HEADER))))
   {
      /* compressed header detected, get length of data */
      *isCompressed = TRUE;
      *compressedLen = getCompressedConfigFileLength(buf);
      cmsLog_debug("compressed header detected, len=%d", *compressedLen);

      if ((len > COMPRESSED_CONFIG_HEADER_LENGTH + CRC_CONFIG_HEADER_LENGTH) &&
          (!cmsUtl_strncmp(&(buf[COMPRESSED_CONFIG_HEADER_LENGTH]), CRC_CONFIG_HEADER, strlen(CRC_CONFIG_HEADER))))
      {
         /* both headers present */
         *isCrc = TRUE;
         *crc = getConfigCrc(&(buf[COMPRESSED_CONFIG_HEADER_LENGTH]));
         cmsLog_debug("crc header detected (after compression header), crc=0x%x", *crc);

         return COMPRESSED_CONFIG_HEADER_LENGTH + CRC_CONFIG_HEADER_LENGTH;
      }
      else
      {
         /* only compression header present */
         return COMPRESSED_CONFIG_HEADER_LENGTH;
      }
   }
   else if ((len > CRC_CONFIG_HEADER_LENGTH) &&
            (!cmsUtl_strncmp(buf, CRC_CONFIG_HEADER, strlen(CRC_CONFIG_HEADER))))
   {
      /* only CRC header present */
      *isCrc = TRUE;
      *crc = getConfigCrc(buf);
      cmsLog_debug("crc header detected, crc=0x%x", *crc);

      return CRC_CONFIG_HEADER_LENGTH;
   }

   return 0;
}


// This is for reading the config file only.
static void composeConfigFileName(const char *compName, const char *selector,
                                  char *fname, size_t len)
{
    if (!cmsUtl_strcmp(selector, CMS_CONFIG_DEFAULT))
    {
        snprintf(fname, len, "%s", CMS_DEFAULT_CONFIG_FILE_NAME);
        return;
    }

    // Distributed MDM config files ends in _compName.
    if (compName != NULL && compName[0] != '\0')
    {
        if (!cmsUtl_strcmp(selector, CMS_CONFIG_NEXTBOOT))
        {
           snprintf(fname, len, "%s/%s/%s_%s",
                    CMS_PERSIS_DATA_DIR, CMS_CONFIG_NEXTBOOT_DIR, CMS_CONFIG_FILE_NAME, compName);
        }
        else if (!cmsUtl_strcmp(selector, CMS_CONFIG_PRIMARY))
        {
            snprintf(fname, len, "%s/%s_%s",
                     CMS_PERSIS_DATA_DIR, CMS_CONFIG_FILE_NAME, compName);
        }
        else
        {
            snprintf(fname, len, "%s/%s_%s",
                     CMS_PERSIS_DATA_DIR, CMS_BACKUP_CONFIG_FILE_NAME, compName);
        }

        return;
    }

    // If we get here, we are either in CMS mode or caller wants us to
    // create the monolithic config file name.
    if (!cmsUtl_strcmp(selector, CMS_CONFIG_NEXTBOOT))
    {
        snprintf(fname, len, "%s/%s/%s",
                 CMS_PERSIS_DATA_DIR, CMS_CONFIG_NEXTBOOT_DIR, CMS_CONFIG_FILE_NAME);
    }
    else if (!cmsUtl_strcmp(selector, CMS_CONFIG_PRIMARY))
    {
        snprintf(fname, len, "%s/%s",
                 CMS_PERSIS_DATA_DIR, CMS_CONFIG_FILE_NAME);
    }
    else
    {
        snprintf(fname, len, "%s/%s",
                 CMS_PERSIS_DATA_DIR, CMS_BACKUP_CONFIG_FILE_NAME);
    }

    return;
}


// This is a new version of the function which allocates a buffer for the caller.
CmsRet oal_readConfigFileToBufCompName(const char *compName, const char *selector,
                                       char **buf, UINT32 *len)
{
   CmsRet ret=CMSRET_SUCCESS;
   char *tmpBuf=NULL;
   UINT32 tmpBufLen=0;
   UINT32 readLen=0;
   UINT32 offset=0;
   UBOOL8 isCompressed=FALSE;
   UBOOL8 isCrc=FALSE;
   UINT32 crc=0;
   UINT32 cdataLen=0;
   char configFile[CMS_CONFIG_FILE_PATH_LEN] = {0};
   SINT32 fileSize;

   if ((selector == NULL) || (buf == NULL) || (len == NULL))
   {
      cmsLog_error("one or more params are NULL! %p/%p/%p", selector, buf, len);
      return CMSRET_INVALID_ARGUMENTS;
   }

   *len = 0;
   *buf = NULL;

   if (cmsUtl_strcmp(selector, CMS_CONFIG_NEXTBOOT) &&
       cmsUtl_strcmp(selector, CMS_CONFIG_PRIMARY) &&
       cmsUtl_strcmp(selector, CMS_CONFIG_BACKUP) &&
       cmsUtl_strcmp(selector, CMS_CONFIG_DEFAULT))
    {
        cmsLog_error("Invalid selector %s", selector);
        return CMSRET_INTERNAL_ERROR;
    }

   // create config file name based on selector and compName
   composeConfigFileName(compName, selector,
                         configFile, sizeof(configFile));

   if (!cmsFil_isFilePresent(configFile))
   {
       return CMSRET_NO_MORE_INSTANCES;
   }

   fileSize = cmsFil_getSize(configFile);
   if (fileSize < 0)
   {
      cmsLog_error("negative filesize! %d", fileSize);
      return CMSRET_INTERNAL_ERROR;
   }
   if (fileSize > MAX_CONFIG_FILE_LEN)
   {
      cmsLog_error("Filesize too large! %d", fileSize);
      return CMSRET_INTERNAL_ERROR;
   }

   // allocate 1 more byte in case we have to append a 0 byte.
   tmpBufLen = fileSize + 1;
   tmpBuf= cmsMem_alloc(tmpBufLen, ALLOC_ZEROIZE);
   if (tmpBuf == NULL)
   {
      cmsLog_error("could not allocate %u bytes for config file buffer", tmpBufLen);
      return CMSRET_RESOURCE_EXCEEDED;
   }

   if (fileSize == 0)
   {
      // This is a valid but empty config file.  No need to read it, just return now.
      // We are still returing a "zero-length" buffer which caller must free.
      *buf = tmpBuf;
      return CMSRET_SUCCESS;
   }

   readLen = tmpBufLen;
   ret = cmsFil_copyToBuffer(configFile, (UINT8 *)tmpBuf, &readLen);
   if (ret != CMSRET_SUCCESS)
   {
      CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf);
      cmsLog_error("failed to read %s, ret=%d", configFile, ret);
      return ret;
   }

   cmsLog_debug("read %u bytes from %s", readLen, configFile);

   if (readLen != (UINT32) fileSize)
   {
      cmsLog_error("Inconsistent file size for %s, expected %d got %u",
                   configFile, fileSize, readLen);
      CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf);
      return CMSRET_INTERNAL_ERROR;
   }

   // check for special case where the config file is just a single 0 byte
   if (fileSize == 1)
   {
      if (tmpBuf[0] != '\0')
      {
         cmsLog_error("Unexpected value in single byte config file, expected 0, got 0x%x", tmpBuf[0]);
         CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf);
         return CMSRET_INVALID_CONFIG_FILE;
      }
      else
      {
         // treat single byte config file that has a 0 byte as if it was 0 length file.
         *buf = tmpBuf;
         return CMSRET_SUCCESS;
      }
   }

   // /etc/default.cfg does not have a CRC and is never compressed, so if we
   // are reading /etc/default.cfg, we can return here.
   if (!cmsUtl_strcmp(selector, CMS_CONFIG_DEFAULT))
   {
      // if no 0 byte at end, add it by increasing len by 1.
      // The tmpBuf we allocated already has an extra 0 byte at the end.
      if (tmpBuf[readLen-1] != '\0')
      {
         *len = readLen + 1;
      }
      else
      {
         // This is the normal case: final 0 byte is already in config file.
         *len = readLen;
      }
      *buf = tmpBuf;
      return CMSRET_SUCCESS;
   }

   /*
    * Now check CRC.  If the CRC check fails, we do not return the buffer
    * to the user.
    */
   offset = getConfigHeaderInfo(tmpBuf, tmpBufLen, &isCompressed, &cdataLen, &isCrc, &crc);

#ifndef COMPRESSED_CONFIG_FILE
   if (isCompressed)
   {
      cmsLog_error("compressed config file detected, but this image does not support compressed config file.");
      CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf);
      return CMSRET_INVALID_CONFIG_FILE;
   }
#endif

   if (offset >= readLen)
   {
      cmsLog_error("impossible offset %u when readLen is %u", offset, readLen);
      CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf);
      return CMSRET_INVALID_CONFIG_FILE;
   }

   if (isCrc)
   {
      UINT32 calculatedCrc;
      UINT32 crcLen;

#ifdef COMPRESSED_CONFIG_FILE
      crcLen = cdataLen;
#else
      {
         /*
          * If there is no compression header, I need to figure out the actual
          * length of the data to do the CRC over.
          */
         for (crcLen=offset; (crcLen < tmpBufLen) && (tmpBuf[crcLen] != '\0'); crcLen++);

         /* include the first 0 byte by incrementing crcLen by 1 */
         crcLen++;

         /* subtract off the header offset to get true crcLen */
         if (crcLen >= offset)
         {
            crcLen -= offset;
         }
      }
#endif

      calculatedCrc = genUtl_getCrc32((UINT8 *) &(tmpBuf[offset]), crcLen, CRC_INITIAL_VALUE);

      cmsLog_debug("calculated=0x%x headerCrc=0x%x", calculatedCrc, crc);
      if (calculatedCrc != crc)
      {
         cmsLog_error("crc check for %s failed, calculated=0x%x headerCrc=0x%x",
                      configFile, calculatedCrc, crc);
         CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf);
         return CMSRET_INVALID_CONFIG_FILE;
      }
   }
   else
   {
      cmsLog_error("Invalid config file!  (no CRC header found)");
      CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf);
      return CMSRET_INVALID_CONFIG_FILE;
   }

#ifdef COMPRESSED_CONFIG_FILE
   if (isCompressed)
   {
      SINT32 dlen;
      LZWDecoderState *decoder=NULL;
      char *tmpBuf2=NULL;
      UINT32 tmpBufLen2=0;
      CmsRet r2;

      /* allocate a bigger buffer here to hold decoded output */
      tmpBufLen2 = fileSize * LZW_MAX_COMPRESSION_RATIO;
      tmpBuf2 = cmsMem_alloc(tmpBufLen2 + 1, ALLOC_ZEROIZE);
      if (tmpBuf2 == NULL)
      {
         cmsLog_error("alloc of %u bytes failed!", tmpBufLen2);
         CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf);
         return CMSRET_RESOURCE_EXCEEDED;
      }

      cmsLog_debug("offset to config data is %u", offset);

      r2 = cmsLzw_initDecoder(&decoder, (UINT8 *) &(tmpBuf[offset]), cdataLen);
      if (r2 != CMSRET_SUCCESS)
      {
         CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf);
         CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf2);
         return r2;
      }

      dlen = (UINT32) cmsLzw_decode(decoder, (UINT8 *) tmpBuf2, tmpBufLen2);
      cmsLog_debug("decode returned %d", dlen);

      cmsLzw_cleanupDecoder(&decoder);
      CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf);

      if ((dlen < 1) || (dlen > MAX_CONFIG_FILE_LEN))
      {
         // dlen == -1 is error, dlen == 0 is too short.
         // dlen > 100MB is too big
         cmsLog_error("decode of %s failed! (dlen=%d)", configFile, dlen);
         CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf2);
         return CMSRET_INVALID_CONFIG_FILE;
      }
      else
      {
         if (tmpBuf2[dlen - 1] != '\0')
         {
            // no final 0 byte, so increase length by 1 (tmpBuf2 was
            // allocated with an extra byte so there is 1 byte available.)
            *len = (UINT32) dlen + 1;
         }
         else
         {
            // This is the normal case: final 0 byte is already in config file.
            *len = (UINT32) dlen;
         }
         *buf = tmpBuf2;
         ret = CMSRET_SUCCESS;
      }
   }
   else
#endif
   {
      char *tmpBuf2=NULL;
      UINT32 i=0;

      /*
       * This is not a compressed config file.  Skip over the crc header and
       * copy the real config file portion to new buffer.
       */
      tmpBuf2 = cmsMem_alloc(readLen + 1, ALLOC_ZEROIZE);
      if (tmpBuf2 == NULL)
      {
         cmsLog_error("alloc of %u bytes failed!", readLen + 1);
         CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf);
         return CMSRET_RESOURCE_EXCEEDED;
      }

      (void) memcpy_s(tmpBuf2, readLen, &(tmpBuf[offset]), readLen - offset);
      CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf);

      // set length based on location of final 0 byte.  Since we allocated
      // extra space at the end, there is guaranteed to be a final 0 byte.
      while (i < readLen + 1)
      {
         if (tmpBuf2[i] == '\0')
         {
            *len = (i == 0) ? 0 : i+1;
            break;
         }
         i++;
      }

      *buf = tmpBuf2;
      ret = CMSRET_SUCCESS;
   }

   cmsLog_debug("returning %s ret=%d len=%d", configFile, ret, *len);

   return ret;
}


void oal_deleteNextbootConfigFile()
{
   char configFile[CMS_CONFIG_FILE_PATH_LEN] = {0};

   composeConfigFileName(mdmShmCtx->compName, CMS_CONFIG_NEXTBOOT,
                         configFile, sizeof(configFile));
                         
   (void) unlink(configFile);
   return;
}

void oal_deleteNextbootDir()
{
   char cmd[CMS_CONFIG_FILE_PATH_LEN * 2] = {0};

   snprintf(cmd, sizeof(cmd), "rm -rf %s/%s", CMS_PERSIS_DATA_DIR, CMS_CONFIG_NEXTBOOT_DIR);
   prctl_runCommandInShellBlocking(cmd);
   return;
}

void oal_makeNextbootDir()
{
   char nextbootDir[CMS_CONFIG_FILE_PATH_LEN] = {0};

   snprintf(nextbootDir, sizeof(nextbootDir), "%s/%s", CMS_PERSIS_DATA_DIR, CMS_CONFIG_NEXTBOOT_DIR);
   if (mkdir(nextbootDir, 0777) != 0)
   {
      if (errno != EEXIST)
      {
         cmsLog_error("could not create %s, errno=%d", nextbootDir, errno);
         // this should not happen.  Log the error and keep going.
      }
   }
   return;
}


// Instead of just writing the file, we first write to a tmp file, sync it to the filesystem,
// and then rename the tmp file to the final destination file, which will
// delete the dest file if it exists.  This rename-delete operation is atomic,
// so the final file is guaranteed to be not corrupted.
CmsRet oal_safeWriteConfigFile(const char *realName, const char *buf, UINT32 len)
{
   char tmpName[CMS_CONFIG_FILE_PATH_LEN]={0};
   int fd, rc;
   int threadId = sysUtl_getThreadId();

   snprintf(tmpName, sizeof(tmpName), "%s_%d.tmp", realName, threadId);

   // First write contents to a tmp file.
   if ((fd = open(tmpName, (O_RDWR|O_CREAT|O_TRUNC), (S_IRUSR|S_IWUSR))) < 0)
   {
      cmsLog_error("could not open %s for write", tmpName);
      return CMSRET_INTERNAL_ERROR;
   }

   rc = write(fd, buf, len);
   if (rc < (SINT32) len)
   {
      cmsLog_error("write to %s failed, rc=%d (len=%d)", tmpName, rc, len);
      close(fd);
      (void) unlink(tmpName);
      return CMSRET_INTERNAL_ERROR;
   }

   fsync(fd);
   close(fd);

   // the rename operation is atomic.  If the dest file (realName) already
   // exists, it is atomically replaced by src file (tmpName).
   rc = rename(tmpName, realName);
   if (rc != 0)
   {
      cmsLog_error("rename of %s to %s failed, rc=%d", tmpName, realName, rc);
      (void) unlink(tmpName);
      return CMSRET_INTERNAL_ERROR;
   }

   /* flush to the file system (this just calls sync() ) */
   oal_flushFsToMedia();

   cmsLog_notice("wrote %s (len=%d)", realName, len);
   return CMSRET_SUCCESS;
}


void oal_flushFsToMedia( void )
{
   sync();
}


