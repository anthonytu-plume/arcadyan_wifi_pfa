/***********************************************************************
 * <:copyright-BRCM:2006:proprietary:standard
 *
 *    Copyright (c) 2006 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 ************************************************************************/

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>

#include "cms.h"
#include "cms_util.h"
#include "cms_obj.h"   // for OGF_LOCAL_MDM_ONLY
#include "cms_mgm.h"
#include "cms_msg.h"
#include "cms_msg_remoteobj.h"
#include "mdm.h"
#include "cms_params_modsw.h"
#include "prctl.h"
#include "genutil_crc.h"
#include "genutil_bcmstdlib_s.h"
#include "sysutil.h"
#if defined(SUPPORT_OPENPLAT)
#include "beep_common.h"
#include "genutil_validate.h"
#endif

// This API allows the caller to specify whether the config file should be saved
// to the current location or to the nextboot directory using the flags arg.
// This really should be a static func, but there is 1 other caller in rut_system.c
#define WRITE_CONFIG_NEXTBOOT    0x0001
CmsRet writeValidatedBufToConfigFlashCompNameEx(const char *buf, UINT32 len,
                                                const char *compName,
                                                UINT32 flags);


UINT32 cmsMgm_getLocalMdmBytesInUse()
{
   MdmInfo mInfo;
   CmsMemStats memStats;
   UINT32 localMdmLen = 0;

   // Calculate how many bytes are in use in the local MDM.  This is useful
   // for sizing a buffer for dumpMdm or dumpCfg.
   // MDM size consists of 2 parts:
   // the MDM structure itself (mallocBegin - shmBegin) + dynamically allocated
   // shared mem (shmBytesAllocd).
   cmsMdm_getInfo(&mInfo);
   cmsMem_getStats(&memStats);
   localMdmLen = ((UINT32)(mInfo.mallocBegin - mInfo.shmBegin)) + memStats.shmBytesAllocd;

   // string representation is bigger than binary, so multiply by 3
   return (localMdmLen * 3);
}

void cmsMgm_deleteAllCmsConfigFiles()
{
   char cmd[CMS_CONFIG_FILE_PATH_LEN * 2] = {0};

   // CMS monolitic config file /data/psi
   snprintf(cmd, sizeof(cmd), "rm -f %s/%s", CMS_PERSIS_DATA_DIR, CMS_CONFIG_FILE_NAME);
   prctl_runCommandInShellBlocking(cmd);

   // also delete CMS monolithic backup config file (/data/psibackup), in case it is there.
   snprintf(cmd, sizeof(cmd), "rm -f %s/%s", CMS_PERSIS_DATA_DIR, CMS_BACKUP_CONFIG_FILE_NAME);
   prctl_runCommandInShellBlocking(cmd);

   // also delete any tmp files that might be left over
   snprintf(cmd, sizeof(cmd), "rm -f %s/%s_*.tmp", CMS_PERSIS_DATA_DIR, CMS_CONFIG_FILE_NAME);
   prctl_runCommandInShellBlocking(cmd);

   return;
}

void cmsMgm_deleteAllBdkConfigFiles()
{
   char cmd[CMS_CONFIG_FILE_PATH_LEN * 2] = {0};

   snprintf(cmd, sizeof(cmd), "rm -f %s/%s_*", CMS_PERSIS_DATA_DIR, CMS_CONFIG_FILE_NAME);
   prctl_runCommandInShellBlocking(cmd);

   snprintf(cmd, sizeof(cmd), "rm -f %s/%s_*", CMS_PERSIS_DATA_DIR, CMS_BACKUP_CONFIG_FILE_NAME);
   prctl_runCommandInShellBlocking(cmd);

   // also delete any tmp files that might be left over
   snprintf(cmd, sizeof(cmd), "rm -f %s/%s_*.tmp", CMS_PERSIS_DATA_DIR, CMS_CONFIG_FILE_NAME);
   prctl_runCommandInShellBlocking(cmd);

   return;
}


#ifdef COMPRESSED_CONFIG_FILE

/** Compress the given buffer and add a compression header.
 *
 * @param buf (IN)     Buffer to be compressed.
 * @param len (IN/OUT) On entry into the function, len is the length of the buffer to
 *                     be compressed.  On successful exit, len is the length of the
 *                     compressed buffer that is returned.
 *
 * @return the compressed buffer.  Caller is responsible for freeing this buffer.
 */
static UINT8 *compressBuf(const char *buf, UINT32 *len)
{
   UINT32 uncompressedLen = *len;
   UINT32 outbufLen=(uncompressedLen * 3) / 2 + (COMPRESSED_CONFIG_HEADER_LENGTH);
   UINT8 *outbuf;
   LZWEncoderState *encoder=NULL;
   SINT32 rc;
   CmsRet ret;

   outbuf = cmsMem_alloc(outbufLen, ALLOC_ZEROIZE);
   if (outbuf == NULL)
   {
      cmsLog_error("could not allocate %d bytes for compressed buf", outbufLen);
      *len = 0;
      return NULL;
   }

   if ((ret = cmsLzw_initEncoder(&encoder,
                                 &(outbuf[COMPRESSED_CONFIG_HEADER_LENGTH]),
                                 outbufLen-COMPRESSED_CONFIG_HEADER_LENGTH)) != CMSRET_SUCCESS)
   {
      cmsLog_error("initEncoder failed, ret=%d", ret);
      cmsMem_free(outbuf);
      *len = 0;
      return NULL;
   }

   if ((rc = cmsLzw_encode(encoder, (UINT8 *)buf, *len)) < 0)
   {
      cmsLog_error("encode failed");
      cmsMem_free(outbuf);
      *len = 0;
      cmsLzw_cleanupEncoder(&encoder);
      return NULL;
   }
   else
   {
      *len = rc;
   }

   if ((rc = cmsLzw_flushEncoder(encoder)) < 0)
   {
      cmsLog_error("encode flush failed");
      cmsMem_free(outbuf);
      *len = 0;
      cmsLzw_cleanupEncoder(&encoder);
      return NULL;
   }
   else
   {
      *len += rc;
   }

   cmsLzw_cleanupEncoder(&encoder);

   cmsLog_notice("compressed len=%d uncompressed len=%d\n", *len, uncompressedLen);

   /*
    * now add a header to the config file so we know it is
    * compressed and how many compressed bytes there are.
    */
   snprintf((char *)outbuf, outbufLen, "%s%d>", COMPRESSED_CONFIG_HEADER, *len);

   *len += COMPRESSED_CONFIG_HEADER_LENGTH;

   return outbuf;
}

#endif /* COMPRESSED_CONFIG_FILE */


/** Add a CRC header to the config buffer, which may already contain a compression header.
 *
 * Do not calculate the CRC on the compression header.
 *
 * @param buf (IN)     Buffer containing the config file, but may contain the compress
 *                     header.  Do not calculate crc over the compression header.
 * @param len (IN/OUT) On entry into the function, len is the length of the entire buffer.
 *                     On successful exit, len is the length of the new buffer with
 *                     crc header.
 *
 * @return the compressed buffer.  Caller is responsible for freeing this buffer.
 */
static char *addCrcHeader(const char *buf, UINT32 *len)
{
   UINT32 crc;
   UINT32 newLen = *len + CRC_CONFIG_HEADER_LENGTH;
   char *newBuf;

   if ((newBuf = cmsMem_alloc(newLen, ALLOC_ZEROIZE)) == NULL)
   {
      cmsLog_error("could not allocate %d bytes for crc header buf", newLen);
      *len = 0;
      return NULL;
   }

   if (!cmsUtl_strncmp(buf, COMPRESSED_CONFIG_HEADER, strlen(COMPRESSED_CONFIG_HEADER)))
   {
      /* there is a compression header already. */

      /* copy over the compression header */
      memcpy(newBuf, buf, COMPRESSED_CONFIG_HEADER_LENGTH);


      /* calculate crc and insert crc header */
      crc = genUtl_getCrc32((UINT8 *) &(buf[COMPRESSED_CONFIG_HEADER_LENGTH]),
                            *len - COMPRESSED_CONFIG_HEADER_LENGTH,
                            CRC_INITIAL_VALUE);


      snprintf(&(newBuf[COMPRESSED_CONFIG_HEADER_LENGTH]), newLen - COMPRESSED_CONFIG_HEADER_LENGTH, "%s0x%x>", CRC_CONFIG_HEADER, crc);

      /* copy over the compressed buffer */
      memcpy(&(newBuf[COMPRESSED_CONFIG_HEADER_LENGTH + CRC_CONFIG_HEADER_LENGTH]),
             &(buf[COMPRESSED_CONFIG_HEADER_LENGTH]),
             *len - COMPRESSED_CONFIG_HEADER_LENGTH);
   }
   else
   {
      /* there is no compression header */
      /* calculate crc and insert crc header */
      crc = genUtl_getCrc32((UINT8 *) buf, *len, CRC_INITIAL_VALUE);

      snprintf(newBuf, newLen, "%s0x%x>", CRC_CONFIG_HEADER, crc);

      /* copy over the real config buffer */
      memcpy(&(newBuf[CRC_CONFIG_HEADER_LENGTH]), buf, *len);
   }

   *len += CRC_CONFIG_HEADER_LENGTH;

   return newBuf;
}


CmsRet cmsMgm_saveConfigToFlash(void)
{
   return (cmsMgm_saveConfigToFlashEx(0));
}

CmsRet cmsMgm_saveConfigToFlashEx(UINT32 flags)
{
   CmsRet ret = CMSRET_SUCCESS;

   cmsLog_notice("Entered: flags=0x%x", flags);

   CHECK_MDM_EXTERNAL_CALLER(__FUNCTION__);

   // If caller did not tell us OGF_LOCAL_MDM_ONLY, and
   // this component is capable of controlling remote components, then tell
   // all other remote components to save their config.
   if (((flags & OGF_LOCAL_MDM_ONLY) == 0) &&
       (cmsMdm_isRemoteCapable()))
   {
      ret = cmsMgm_saveRemoteConfigToFlash();
   }

   // Do not save local config if remote config file save failed.
   if (ret == CMSRET_SUCCESS)
   {
      ret = cmsMgm_saveLocalConfigToFlash();
   }

   cmsLog_notice("Exit: ret=%d", ret);
   return ret;
}

CmsRet cmsMgm_saveLocalConfigToFlash(void)
{
   CmsRet ret;
   char *buf;
   UINT32 len;
   static UBOOL8 deleteOtherConfigFileDone = FALSE;  // only need to do once.

   if (mdmShmCtx->flags & MDM_SHMCTX_NON_PERSISTENT_CONFIG)
   {
      cmsLog_notice("NON_PERSISTENT_CONFIG flag set, do not write out config file");
      return CMSRET_SUCCESS;
   }

   cmsLog_notice("Entered:");

   len = cmsMgm_getLocalMdmBytesInUse();
   if ((buf = cmsMem_alloc(len, 0)) == NULL)
   {
      cmsLog_error("malloc of %d bytes failed", len);
      return CMSRET_RESOURCE_EXCEEDED;
   }

   if ((ret = lck_autoLockAllZonesWithBackoff(0, MGM_LOCK_TIMEOUT, __FUNCTION__)) != CMSRET_SUCCESS)
   {
      CMSMEM_FREE_BUF_AND_NULL_PTR(buf);
      cmsLck_dumpInfo();
      return ret;
   }

   ret = mdm_serializeToBuf(buf, &len);

   lck_autoUnlockAllZones(__FUNCTION__);


   if (ret == CMSRET_SUCCESS)
   {
      /*
       * The buffer must contain a valid config because it came straight from the MDM,
       * so just write it out.
       */
      cmsLog_debug("writing serialized buf (len=0x%x) to config flash", len);
      ret = writeValidatedBufToConfigFlashCompNameEx(buf, len, mdmShmCtx->compName, 0);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(buf);

   // Internal SQA often switches between CMS and BDK images.  In order to
   // keep the /data partition clean, when we go from BDK to CMS, delete any
   // BDK config files.  However, in order to support a CMS TR181 system
   // upgrading to a BDK TR181 system, we cannot delete the CMS config file (/data/psi)
   // when we boot on a BDK image because all components need to read /data/psi
   // to get the old configs, see mdm_loadConfig() for the logic.  There was some complicated code
   // here to figure out which component is the last component to start up so
   // that it can delete /data/psi, but that is unreliable because we cannot be
   // sure which component will start up last.  So do not
   // delete the CMS config file when in BDK mode here.  (The CMS config file
   // will be deleted during restoredefault or config file upload though.)
   cmsLog_debug("compName=%s (deleteOtherConfigFileDone=%d)",
                mdmShmCtx->compName, deleteOtherConfigFileDone);
   if (!deleteOtherConfigFileDone)
   {
      deleteOtherConfigFileDone = TRUE;
      if (cmsMdm_isCmsClassic())
      {
         cmsLog_notice("In CMS mode, delete BDK config files...");
         cmsMgm_deleteAllBdkConfigFiles();
      }
      else
      {
         // Don't delete CMS config file in BDK mode, see comment above.
         // cmsMgm_deleteAllCmsConfigFiles();
      }
   }

   return ret;
}

CmsRet cmsMgm_saveRemoteConfigToFlash(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    CmsMsgHeader request = EMPTY_MSG_HEADER;
    CmsMsgHeader *response = NULL;
    void *msgHandle = cmsMdm_getThreadMsgHandle();

   cmsLog_notice("Entered:");

   if (mdmShmCtx->flags & MDM_SHMCTX_NON_PERSISTENT_CONFIG)
   {
      cmsLog_notice("NON_PERSISTENT_CONFIG flag set, do not write out config file");
      return CMSRET_SUCCESS;
   }

    request.src = cmsMsg_getHandleEid(msgHandle);
    request.dst = EID_REMOTE_OBJD;
    request.type = CMS_MSG_REMOTE_OBJ_SAVE_CONFIG;
    request.dataLength = 0;
    request.flags_request = 1;
    ret = cmsMsg_sendAndGetReplyBufWithTimeout(msgHandle,
                                               &request, &response, 10000);
    if (ret != CMSRET_SUCCESS)
    {
        cmsLog_error("Could not send to remote_objd!");
    }
    else
    {
        ret = response->wordData;
    }
    cmsMem_free(response);

    cmsLog_notice("Exit: ret=%d", ret);
    return ret;
}


CmsRet cmsMgm_writeMdmToBufEx(char **buf, UINT32 flags)
{
   UINT32 localLen = 0;
   UINT32 localBufLen = 0;
   UINT32 remoteBufLen = 0;
   char *tmpBuf = NULL;
   UINT32 tmpBufLen = 0;
   CmsMsgHeader *respMsg = NULL;
   CmsRet ret = CMSRET_SUCCESS;

   cmsLog_notice("Entered: flags=0x%x", flags);

   CHECK_MDM_EXTERNAL_CALLER(__FUNCTION__);

   if (buf == NULL)
   {
      cmsLog_error("NULL buf ptr");
      return CMSRET_INVALID_ARGUMENTS;
   }

   // First get all the remote MDM's from remote_objd.
   if (((flags & OGF_LOCAL_MDM_ONLY) == 0) &&
       (cmsMdm_isRemoteCapable()))
   {
      ret = cmsMgm_readRemoteMdmToBuf((void**)&respMsg);
      if ((ret == CMSRET_SUCCESS) &&
          (respMsg != NULL) &&
          (respMsg->dataLength > 0))
      {
         // Set remoteBufLen, which will indicate there is remote data to copy
         remoteBufLen = respMsg->dataLength;
      }
      else
      {
         /* may or may not be an error: maybe there is no component mdm */
         cmsLog_notice("cmsMgm_readRemoteMdmToBuf return %d, respMsg %p",
                       ret, respMsg);
      }
   }

   // TODO: Should we detect error while getting remote MDM and return now?

   // get estimate of local MDM size
   localBufLen = cmsMgm_getLocalMdmBytesInUse();

   tmpBufLen = localBufLen + remoteBufLen;
   cmsLog_debug("allocating local %d + remote %d bytes for MDM dump",
                localBufLen, remoteBufLen);
   tmpBuf = cmsMem_alloc(tmpBufLen, ALLOC_ZEROIZE);
   if (tmpBuf == NULL)
   {
      cmsLog_error("failed to allocate %d bytes", tmpBufLen);
      CMSMEM_FREE_BUF_AND_NULL_PTR(respMsg);
      return CMSRET_RESOURCE_EXCEEDED;
   }

   if ((ret = lck_autoLockAllZonesWithBackoff(0, MGM_LOCK_TIMEOUT, __FUNCTION__)) != CMSRET_SUCCESS)
   {
      CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf);
      CMSMEM_FREE_BUF_AND_NULL_PTR(respMsg);
      return ret;
   }

   mdmLibCtx.dumpAll = TRUE;

   localLen = localBufLen;
   ret = mdm_serializeToBuf(tmpBuf, &localLen);

   mdmLibCtx.dumpAll = FALSE;

   lck_autoUnlockAllZones(__FUNCTION__);

   if (ret == CMSRET_SUCCESS)
   {
      // Local MDM is already in tmpBuf[0 - localLen].  Append remote MDMs if
      // there are any.
      if (remoteBufLen > 0)
      {
         // We seem to be trying to handle case where there is no local MDM
         // (localLen == 0), but not sure if that can ever happen.
         // Normally, localLen > 0, so we start the copy at buf+localLen-1.
         if (localLen == 0)
         {
            (void)memcpy_s(tmpBuf, tmpBufLen, (char *)(respMsg+1), remoteBufLen);
         }
         else
         {
            (void)memcpy_s((tmpBuf+localLen-1), tmpBufLen-localLen+1,
                           (char *)(respMsg+1), remoteBufLen);
         }
      }

      // Finally, give our buffer to caller.
      *buf = tmpBuf;
   }
   else
   {
      // we did not give our buffer to caller due to error, free it.
      cmsLog_error("mdm_serialzeToBuf failed, ret=%d localBufLen=%d",
                   ret, localBufLen);
      CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(respMsg);
   cmsLog_debug("Exit: ret=%d buf=%p", ret, *buf);
   return ret;
}


CmsRet cmsMgm_writeObjectToBuf(const MdmObjectId oid, char *buf, UINT32 *len)
{
   CmsRet ret;

   CHECK_MDM_EXTERNAL_CALLER(__FUNCTION__);

   if ((ret = lck_autoLockZone(oid, __FUNCTION__)) != CMSRET_SUCCESS)
   {
      return ret;
   }

   mdmLibCtx.dumpAll = TRUE;

   ret = mdm_serializeObjectToBuf(oid, buf, len);

   mdmLibCtx.dumpAll = FALSE;

   lck_autoUnlockZone(oid, __FUNCTION__);

   return ret;
}

#if defined(SUPPORT_OPENPLAT)
static void umountBeepDUStorage(void)
{
   FILE *fd;
   char line[2000]={0};
   char dev[BUFLEN_128], mountPoint[BUFLEN_512], fsType[BUFLEN_32];

   /*
    * /proc/mounts is a dynamic file while operating umount. So copy the file to a temporary
    * file so that we can ensure all /local/ directories are umounted
    */
   prctl_runCommandInShellBlocking("cp /proc/mounts /var/mountsinfo");

   fd = fopen("/var/mountsinfo", "r");
   if (fd == NULL)
   {
      cmsLog_error("Failed to Open /var/mountsinfo !!");
      return;
   }

   /* find mount point "/local" */
   while (fgets(line, 2000, fd))
   {
      if (sscanf(line, "%127s %511s %31s", dev, mountPoint, fsType) == 3)
      {
         /* umount all under /local/
          * For examples:
          * /dev/loop0 /local/modsw/tr157du/Broadcom/ExampleEE2-1.0/lxc/rootfs ext4 rw,relatime 0 0
          * tmpfs /local/modsw/tr157du/Broadcom/ExampleEE2-1.0/lxc/rootfs/var tmpfs rw,relatime 0 0
          * tmpfs /local/modsw/tr157du/Broadcom/ExampleEE2-1.0/lxc/rootfs/tmp tmpfs rw,relatime 0 0
          */
         if (strstr(mountPoint, CMS_DATA_STORAGE_DIR"/"))
         {
            if (!genutil_validateFilePath(mountPoint))
            {
               cmsLog_error("unsafe characters in mountPoint, skipping: %s", mountPoint);
               continue;
            }
            snprintf(line, sizeof(line), "umount -l %s 2>/dev/null", mountPoint);
            prctl_runCommandInShellBlocking(line);
         }
      }
   }

   fclose(fd);
}
#endif


/****************************************************************************
 *
 * Some notes about "invalidating config flash"
 *
 * All apps should call cmsMgm_invalidateConfigFlash() (or in some special
 * cases, cmsMgm_invalidateConfigFlashEx(), which allows the caller to specify
 * whether the invalidate should only be for the local MDM via the flags arg.)
 *
 * In cmsMgm_invalidateConfigFlashEx(), the local config is deleted.  If this is a remote capable component,
 * cmsMgm_invalidateRemoteConfigFlash is called, which sends a CMS_MSG_REMOTE_OBJ_INVALIDATE_CONFIG
 * msg to remote_objd.  In remote_objd, processInvalidateConfig calls zbus_out_invalidateConfig,
 * which calls the mdmop method in all remote components with op == BCM_DATABASEOP_INVALIDATECONFIG_LOCAL.
 * This is handled by the component MD in bcm_generic_databaseOp, cmsMgm_invalidateConfigFlashEx(OGF_LOCAL_MDM_ONLY);
 *
 * Note that in BDK, if the restoredefault operation is done in a remote-capable component,
 * ie sysmgmt, tr69, usp, cmsMgm_invalidateConfigFlashEx will also write a
 * UBoot env variable:
 *
 * echo bcm_restoredefault_on_bootup=1 > /proc/nvram/set
 
 * This value is read by targets/fs.src/etc/init.d/system-config.sh, and if set,
 * bcm_restoredefault script is called.  This will provide an additional
 * level of correctness, although I like to make the code itself correct without
 * having to rely on these other external mechanisms.
 *
 * New in REL 6.4.0: in addition to deleting the current config files, the code
 * will also write a 0 length file to /data/psinextboot/psi_compname to indicate
 * that the config has been invalidated for the next boot.  This eliminates a
 * tiny race condition where the currently running MDM writes out its current config
 * right after the config file has been deleted because of an invalidate operation.
 * See mdm_loadconfig().
 */

void cmsMgm_invalidateConfigFlash(void)
{
   cmsMgm_invalidateConfigFlashEx(0);
   return;
}

void cmsMgm_invalidateConfigFlashEx(UINT32 flags)
{
   char nextbootDir[CMS_CONFIG_FILE_PATH_LEN] = {0};
   char cmd[CMS_CONFIG_FILE_PATH_LEN * 2] = {0};
   CmsRet ret;

   cmsLog_notice("Entered, flags=%d", flags);

   CHECK_MDM_EXTERNAL_CALLER_V(__FUNCTION__);

   // TODO: we should use or migrate most of this logic to userspace/public/scripts/bin/bcm_restoredefault

   if (cmsMdm_isCmsClassic() ||
       cmsMdm_isBdkWifi())
   {
      snprintf(cmd, sizeof(cmd), "%s/.kernel_nvram.setting", CMS_PERSIS_DATA_DIR);
      unlink(cmd);
      snprintf(cmd, sizeof(cmd), "%s/.user_nvram.setting", CMS_PERSIS_DATA_DIR);
      unlink(cmd);
   }

   {
      // nextbootDir is typically /data/psinextboot
      snprintf(nextbootDir, sizeof(nextbootDir), "%s/%s",
               CMS_PERSIS_DATA_DIR, CMS_CONFIG_NEXTBOOT_DIR);

      // If this is a CMS monolitic config, or we are about to start a
      // system wide restore-default, use this opportunity to clean up the nextboot dir.
      if (cmsMdm_isCmsClassic() ||
          (cmsMdm_isRemoteCapable() && ((flags & OGF_LOCAL_MDM_ONLY) == 0)) )
      {
         oal_deleteNextbootDir();
         oal_makeNextbootDir();
      }
   }

   cmsLog_notice("invalidating config file");
   if (cmsMdm_isCmsClassic())
   {
      // create a 0 length file in nextboot dir.
      snprintf(cmd, sizeof(cmd), "rm -f %s/%s", nextbootDir, CMS_CONFIG_FILE_NAME);
      prctl_runCommandInShellBlocking(cmd);
      snprintf(cmd, sizeof(cmd), "touch %s/%s", nextbootDir, CMS_CONFIG_FILE_NAME);
      prctl_runCommandInShellBlocking(cmd);

      // Since we have the nextboot mechanism, we do not have to delete the
      // config file.  But do it anyways.
      cmsMgm_deleteAllCmsConfigFiles();

      // Even if we are in CMS classic mode, we want to delete any
      // Distributed MDM config files in /data.  That way we start with a
      // clean slate.
      cmsMgm_deleteAllBdkConfigFiles();

      // Remove the lease file managed by udhcpd so that udhcpd can start from scratch
      snprintf(cmd, sizeof(cmd), "rm -f %s/udhcpd.leases", CMS_PERSIS_DATA_DIR);
      prctl_runCommandInShellBlocking(cmd);
   }
   else
   {
      // BDK mode
      // create 0 length file in nextboot dir.
      snprintf(cmd, sizeof(cmd), "rm -f %s/%s_%s", nextbootDir, CMS_CONFIG_FILE_NAME, mdmShmCtx->compName);
      prctl_runCommandInShellBlocking(cmd);
      snprintf(cmd, sizeof(cmd), "touch %s/%s_%s", nextbootDir, CMS_CONFIG_FILE_NAME, mdmShmCtx->compName);
      prctl_runCommandInShellBlocking(cmd);

      // Since we have the nextboot mechanism, we do not have to delete the
      // config file.  But do it anyways.
      snprintf(cmd, sizeof(cmd), "%s/%s_%s", CMS_PERSIS_DATA_DIR, CMS_CONFIG_FILE_NAME, mdmShmCtx->compName);
      if (cmsFil_isFilePresent(cmd))
      {
         // Use unlink instead of prctl_runCommandInShellBlocking as workaround for SWBCACPE-51136.
         int rc = unlink(cmd);
         if (rc < 0)
         {
            cmsLog_error("unlink of %s failed, errno=%d", cmd, errno);
            // print the error but keep going.
         }
      }

      snprintf(cmd, sizeof(cmd), "%s/%s_%s", CMS_PERSIS_DATA_DIR, CMS_BACKUP_CONFIG_FILE_NAME, mdmShmCtx->compName);
      if (cmsFil_isFilePresent(cmd))
      {
         int rc = unlink(cmd);
         if (rc < 0)
         {
            cmsLog_error("unlink of %s failed, errno=%d", cmd, errno);
            // print the error but keep going.
         }
      }

      // more cleanup actions below if we are in BDK sysmgmt component
   }


#if defined(SUPPORT_OPENPLAT)
   if (cmsMdm_isBdkOpenPlat())
   {
      /* umount DU storage */
      umountBeepDUStorage();

      /* delete all busgate config files.
       * Note: busgate config files must be deleted before passwd and group files.
       * Otherwise, dbus daemon may crash.
       */
      snprintf(cmd, sizeof(cmd), "rm -rf %s/dbus-1/system.d/*", CMS_DATA_STORAGE_DIR);
      prctl_runCommandInShellBlocking(cmd);

      /* delete /local/modsw/tmp and /local/modsw/tr157du */
      snprintf(cmd, sizeof(cmd), "rm -rf %s %s", CMS_MODSW_TMP_DIR, CMS_MODSW_DU_DIR);
      prctl_runCommandInShellBlocking(cmd);

      /* delete passwd and group files. */
      snprintf(cmd, sizeof(cmd), "rm -rf %s/busgate/*", CMS_DATA_STORAGE_DIR);
      prctl_runCommandInShellBlocking(cmd);

      /* delete openwrt/merged_rootfs/share */
      snprintf(cmd, sizeof(cmd), "rm -rf %s/openwrt/merged_rootfs/share", CMS_DATA_STORAGE_DIR);
      prctl_runCommandInShellBlocking(cmd);

      /*
       * CMS_DATA_STORAGE_DIR/openwrt/merged_rootfs is already unmounted
       * in umountBeepDUStorage
       */

      /* delete all openwrt files */
      snprintf(cmd, sizeof(cmd), "rm -rf %s/openwrt", CMS_DATA_STORAGE_DIR);
      prctl_runCommandInShellBlocking(cmd);
   }
#endif

#if defined(DMP_X_BROADCOM_COM_BASD_1)
   snprintf(cmd, sizeof(cmd), "rm -rf %s/bas", CMS_PERSIS_DATA_DIR);
   prctl_runCommandInShellBlocking(cmd);
#endif

   // If caller did not tell us OGF_LOCAL_MDM_ONLY, and
   // this component is capable of controlling remote components, then tell
   // all other remote components to invalidate their config.
   if ( cmsMdm_isRemoteCapable() && ((flags & OGF_LOCAL_MDM_ONLY) == 0) )
   {
      ret = cmsMgm_invalidateRemoteConfigFlash();
      if (ret != CMSRET_SUCCESS)
      {
          cmsLog_error("Failed to reset default config in remote MDs.");
      }

      // If we are doing a restoredefault in a remote-capable component (sysmgmt, tr69, usp),
      // and LOCAL_MDM_ONLY is not set, that means we are doing a "GLOBAL" restoredefault,
      // so set this uboot env variable to restoredefault on bootup.
      // See userspace/public/apps/restoredefault and targets/fs.src/init.d/system-config.sh
      snprintf(cmd, sizeof(cmd), "echo bcm_restoredefault_on_bootup=1 > /proc/nvram/set");
      prctl_runCommandInShellBlocking(cmd);
   }

   if (cmsMdm_isBdkSysmgmt())
   {
      // Also delete the CMS classic monolithic config file (to be consistent
      // with the behavior above)
      cmsMgm_deleteAllCmsConfigFiles();

      // Remove the lease file managed by udhcpd so that udhcpd can start from scratch
      snprintf(cmd, sizeof(cmd), "rm -f %s/udhcpd.leases", CMS_PERSIS_DATA_DIR);
      prctl_runCommandInShellBlocking(cmd);
   }

   oal_flushFsToMedia();

   cmsLog_notice("Exit");
   return;
}


CmsRet cmsMgm_invalidateRemoteConfigFlash(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    CmsMsgHeader request = EMPTY_MSG_HEADER;
    CmsMsgHeader *response = NULL;
    void *msgHandle = cmsMdm_getThreadMsgHandle();

    request.src = cmsMsg_getHandleEid(msgHandle);
    request.dst = EID_REMOTE_OBJD;
    request.type = CMS_MSG_REMOTE_OBJ_INVALIDATE_CONFIG;
    request.dataLength = 0;
    request.flags_request = 1;
    ret = cmsMsg_sendAndGetReplyBufWithTimeout(msgHandle,
                                               &request, &response, 10000);
    if (ret != CMSRET_SUCCESS)
    {
        cmsLog_error("Could not send to remote_objd!");
    }
    else
    {
        ret = response->wordData;
    }
    cmsMem_free(response);
    return ret;
}


CmsRet cmsMgm_readConfigFlashToBufEx(char **buf, UINT32 flags)
{
   UINT32 localBufLen = 0;
   UINT32 remoteBufLen = 0;
   char *localBuf = NULL;
   char *finalBuf = NULL;
   CmsMsgHeader *respMsg = NULL;
   CmsRet ret = CMSRET_SUCCESS;

   cmsLog_notice("Entered: flags=0x%x", flags);

   CHECK_MDM_EXTERNAL_CALLER(__FUNCTION__);

   if (buf == NULL)
   {
      cmsLog_error("NULL buf ptr");
      return CMSRET_INVALID_ARGUMENTS;
   }

   *buf = NULL;

   // First read the config data from all the remote MDM's.
   if (((flags & OGF_LOCAL_MDM_ONLY) == 0) &&
       (cmsMdm_isRemoteCapable()))
   {
      ret = cmsMgm_readRemoteConfigFlashToBuf((void**)&respMsg);
      if ((ret == CMSRET_SUCCESS) && (respMsg != NULL))
      {
         if (respMsg->dataLength > 0)
         {
            // Set remoteBufLen, indicating there is remote data to copy
            remoteBufLen = respMsg->dataLength;
         }
      }
      else
      {
         cmsLog_error("cmsMgm_readRemoteMdmToBuf returned %d, respMsg %p",
                       ret, respMsg);
         return CMSRET_INTERNAL_ERROR;
      }
   }

   // Now get the config from the local component.
   ret = oal_readConfigFileToBufCompName(mdmShmCtx->compName, CMS_CONFIG_PRIMARY,
                                         &localBuf, &localBufLen);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("oal_readConfigFlashToBufCompName failed, ret=%d", ret);
      CMSMEM_FREE_BUF_AND_NULL_PTR(respMsg);
      return ret;
   }

   if (localBufLen + remoteBufLen == 0)
   {
      // After MDM is initialized, there should be a config file, but if not,
      // just return error.
      CMSMEM_FREE_BUF_AND_NULL_PTR(respMsg);
      CMSMEM_FREE_BUF_AND_NULL_PTR(localBuf);
      return CMSRET_NO_MORE_INSTANCES;
   }
   cmsLog_debug("allocating local %d + remote %d bytes for config dump",
                localBufLen, remoteBufLen);
   // allocate 1 extra byte to guarantee finalBuf ends with a 0 byte
   finalBuf = cmsMem_alloc(localBufLen + remoteBufLen + 1, ALLOC_ZEROIZE);
   if (finalBuf == NULL)
   {
      cmsLog_error("failed to allocate %u bytes", localBufLen + remoteBufLen);
      CMSMEM_FREE_BUF_AND_NULL_PTR(respMsg);
      CMSMEM_FREE_BUF_AND_NULL_PTR(localBuf);
      return CMSRET_RESOURCE_EXCEEDED;
   }

   // Put the local config buf at the beginning
   if (localBufLen > 0)
   {
       (void) memcpy_s(finalBuf, localBufLen, localBuf, localBufLen);
       if (remoteBufLen > 0)
       {
          // since the local config buf ends with a 0 byte, we want to overwrite
          // it and join with the beginning of the remoteBuf
          (void) memcpy_s(&(finalBuf[localBufLen - 1]), remoteBufLen,
                       (char *)(respMsg+1), remoteBufLen);
       }
   }
   else
   {
      // strange situation where local buf has length 0, but remote has non-zero length.
      // Just copy remote buf.
      (void) memcpy_s(finalBuf, remoteBufLen,
                      (char *)(respMsg+1), remoteBufLen);
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(localBuf);
   CMSMEM_FREE_BUF_AND_NULL_PTR(respMsg);

   *buf = finalBuf;

   cmsLog_debug("Exit: ret=%d buf=%p", ret, *buf);
   return ret;
}

CmsRet cmsMgm_readRemoteConfigFlashToBuf(void **response)
{
    CmsRet ret = CMSRET_SUCCESS;
    CmsMsgHeader msg = EMPTY_MSG_HEADER;
    void *msgHandle = cmsMdm_getThreadMsgHandle();

    msg.src = cmsMsg_getHandleEid(msgHandle);
    msg.dst = EID_REMOTE_OBJD;
    msg.type = CMS_MSG_REMOTE_OBJ_READ_CONFIG;
    msg.flags_request = 1;
    
    ret = cmsMsg_sendAndGetReplyBufWithTimeout(msgHandle,
                                      &msg, (CmsMsgHeader**)response, 10000);
    if (ret != CMSRET_SUCCESS)
    {
       cmsLog_error("Could not send to remote_objd %d!",ret);
    }

    return ret;
}


/****************************************************************************
 * Some notes about "saving config to flash"
 *
 * This operation can be divided up into 2 scenarios:
 *
 * Scenario 1: an application has made some changes to the MDM and wants to
 * save those changes to the config file in the flash file system.
 * Apps should just call cmsMgm_saveConfigToFlash(). This call has a local
 * and remote part.  The local part is handled by cmsMgm_saveLocalConfigToFlash(),
 * which serializes the MDM to a buffer and then calls writeValidatedBufToConfigFlashCompNameEx()
 * with flags=0.  The remote part is handled by cmsMgm_saveRemoteConfigToFlash(),
 * which sends a CMS_MSG_REMOTE_OBJ_SAVE_CONFIG to remote_objd.  In remote_objd,
 * this msg is handled by processSaveConfig, which
 * calls zbus_out_saveConfig(), which calls the mdmop method in each component
 * with BCM_DATABASEOP_SAVECONFIG_LOCAL.  The mdmop method is handled by each
 * component MD in bcm_generic_databaseOp, which calls cmsMgm_saveConfigToFlashEx(OGF_LOCAL_MDM_ONLY),
 * which calls cmsMgm_saveLocalConfigToFlash() which calls writeValidatedBufToConfigFlashCompNameEx()
 * with flags=0.
 *
 * Scenario 2: an application has received a saved config file, and now
 * wants to use this new config file on the next reboot.  (A reboot, or
 * at least a restart of the specific component, is required.  It is not
 * possible for a new config file to take effect if the MDM is currently up and running.)
 *
 * Scenario 2 can be further sub-divided into 2 sub-scenarios:
 * Secnario 2a: this is the most common scenario used by httpd, ftp, and possibly omcid and epond:
 *      The new img_util API (see bcm_imgutil_api.h) is used.  This API can
 *      handle a system image or a config file.  The relevant path for config files is:
 *      img_util_open(), img_util_write(), img_util_close() -> validateAndFlashConfigFile()
 *      which then uses function ptrs to call cmsImg_ConfigFileValidate() and cmsImg_ConfigFileWrite(),
 *      both end up calling cmsImg_sendConfigMsg(), which sends a CMS_MSG_VALIDATE_CONFIG_FILE or
 *      CMS_MSG_WRITE_CONFIG_FILE to ssk.  In ssk, this message is processed by processConfigOpCommon().
 *      If the config file is a monolithic CMS config file, then writeCmsMonolithicConfigAndDeleteBdkConfigs()
 *      is called, which will end up calling  cmsMgm_writeValidatedBufToConfigFlashCompNameEx() with
 *      flags = 1 (WRITE_CONFIG_NEXTBOOT). In BDK mode, ssk will also send this file to remote_objd,
 *      see zbus_out_configOpCommon(), which will send it to all components to
 *      write to /data/psinextboot/psi_compname.
 *      If the config file is a multi-component concatenated config file,
 *      then the config file is parsed into section by cmsImg_parseConfigBufIntoSections().
 *      The SYSMGMT section of the file is processed locally, and then the entire config file is
 *      then sent to remote_objd by calling forwardMsgToRemoteObj().
 *      In remote_objd.c, CMS_MSG_WRITE_CONFIG_FILE is processed by processWriteConfig(),
 *      which calls zbus_out_configOpCommon(), which take each section of the config file
 *      and call the mdmOp bus method on the corresponding component with op ==
 *      BCM_DATABASEOP_WRITECONFIG.  This method is handled by the component_MD
 *      in bcm_generic_databaseOp(), which calls cmsMgm_writeValidatedBufToConfigFlash(),
 *      which ends up calling writeValidatedBufToConfigFlashCompNameEx() with
 *      flags = 1 (WRITE_CONFIG_NEXTBOOT).
 *
 * Scenario 2b: used by tr69c, obuspa, and tftp.  img_util API is not used.
 *   tftp (in busybox) will call cmsImg_validateAndWriteConfig(), which will eventually
 *   call cmsImg_writeValidatedConfig().
 *   tr69c and obuspa will call cmsImg_writeValidatedConfig(), which calls
 *   local_dl_sendConfigMsg(), which uses dlopen to find a
 *  pointer to the cmsImg_sendConfigMsg() function in libcms_msg.so, and that
 *  function will send a CMS_MSG_WRITE_CONFIG_FILE to remote_objd.  From this point,
 *  the logic is the same as scenario 2a. See zbus_out_configOpCommon().
 * (Note that remote_objd only supports CMS monolithic config files and
 * multi-component concatenated config files.  It does not support any other formats.)
 *
 * New in REL 6.4.0: in scenario 2, the new config file is written to /data/psinextboot/psi_compname
 * so that it is impossible for the current running MDM to accidentally overwrite
 * the newly uploaded config file.  In BDK, even if the newly uploaded config file is a
 * CMS monolithic config file, it will still be written to /data/psinextboot/psi_compname.
 * See mdm_loadConfig().
 */

CmsRet writeValidatedBufToConfigFlashCompNameEx(const char *buf, UINT32 len,
                                                const char *compName,
                                                UINT32 flags)
{
   char *buf2=NULL;
   char *configBuf=NULL;
   char *crcBuf=NULL;
   CmsMsgHeader msg = EMPTY_MSG_HEADER;
   void *msgHandle = NULL;
   char prefixDir[CMS_CONFIG_FILE_PATH_LEN] = {0};
   CmsRet ret = CMSRET_SUCCESS;

   /*
    * In the flash, the config file must end with a 0 byte.
    * When I send out the config file, I always include a 0 byte, but when the
    * config file comes back into CMS, it might have gotten the 0 byte
    * stripped off.  So check for that, and append a 0 byte if neccessary.
    */
   if (buf[len-1] != 0)
   {
      cmsLog_debug("final zero byte not detected, adding it.");
      if ((buf2 = cmsMem_alloc(len+1, ALLOC_ZEROIZE)) == NULL)
      {
         cmsLog_error("realloc of %u bytes for config buf failed", len);
         return CMSRET_RESOURCE_EXCEEDED;
      }
      memcpy(buf2, buf, len);
      len++;
      configBuf = buf2;
   }
   else
   {
      cmsLog_debug("final zero byte detected, do nothing.");
      configBuf = (char *) buf;
   }

#ifdef COMPRESSED_CONFIG_FILE
   configBuf = (char *) compressBuf(configBuf, &len);
#endif

   crcBuf = addCrcHeader(configBuf, &len);


   // if the NEXTBOOT flag is set, write the config file to the nextboot dir
   // for use on the next boot.  If not set, that means we are just saving
   // the current config in the MDM, so write it in the normal place.
   if (flags & WRITE_CONFIG_NEXTBOOT)
   {
      // prefixDir is typically /data/psinextboot
      snprintf(prefixDir, sizeof(prefixDir), "%s/%s",
               CMS_PERSIS_DATA_DIR, CMS_CONFIG_NEXTBOOT_DIR);

      // make sure nextboot dir exists.  We cannot delete nextboot dir here
      // because we might be just one component in the middle of a system wide
      // write uploaded config operation.
      oal_makeNextbootDir();
   }
   else
   {
      // prefixDir is just /data
      snprintf(prefixDir, sizeof(prefixDir), "%s", CMS_PERSIS_DATA_DIR);
   }

   // Directly write to filesystem instead of calling a board ioctl which then writes
   // to the filesystem.
   {
      char realName[CMS_CONFIG_FILE_PATH_LEN*2] = {0};
      char backupName[CMS_CONFIG_FILE_PATH_LEN*2] = {0};

      if (cmsMdm_isCmsClassic() ||
          IS_EMPTY_STRING(compName))
      {
         cmsLog_debug("write out monolithic psi file");
         snprintf(realName, sizeof(realName), "%s/%s", prefixDir, CMS_CONFIG_FILE_NAME);
#if defined(SUPPORT_BACKUP_PSI)
         snprintf(backupName, sizeof(backupName), "%s/%s", prefixDir, CMS_BACKUP_CONFIG_FILE_NAME);
#endif
      }
      else
      {
         // BDK mode: we should only write out the config file for our own component
         if (!cmsUtl_strcmp(compName, mdmShmCtx->compName))
         {
            snprintf(realName, sizeof(realName), "%s/%s_%s", prefixDir, CMS_CONFIG_FILE_NAME, compName);
#if defined(SUPPORT_BACKUP_PSI)
            snprintf(backupName, sizeof(backupName), "%s/%s_%s", prefixDir, CMS_BACKUP_CONFIG_FILE_NAME, compName);
#endif
         }
         else
         {
            cmsLog_error("mismatch: compName=%s mdmShmCtx->compName=%s",
                         compName, mdmShmCtx->compName);
            ret = CMSRET_INTERNAL_ERROR;
         }

         snprintf(realName, sizeof(realName), "%s/%s_%s", CMS_PERSIS_DATA_DIR, CMS_CONFIG_FILE_NAME, compName);
#if defined(SUPPORT_BACKUP_PSI)
         snprintf(backupName, sizeof(backupName), "%s/%s_%s", CMS_PERSIS_DATA_DIR, CMS_BACKUP_CONFIG_FILE_NAME, compName);
#endif
      }

      // write out the file
      if (ret == CMSRET_SUCCESS)
      {
         ret = oal_safeWriteConfigFile(realName, crcBuf, len);
         if (ret == CMSRET_SUCCESS)
         {
            // Now that we have written the primary config file, see if we need to
            // write out a backup copy.  Do not write backup file if this is for nextboot.
            if (!IS_EMPTY_STRING(backupName) && ((flags & WRITE_CONFIG_NEXTBOOT) == 0))
            {
               if (oal_safeWriteConfigFile(backupName, crcBuf, len) != CMSRET_SUCCESS)
               {
                  cmsLog_error("write of %s failed! (but write of primary was ok)", backupName);
                  // since we successfully wrote out the primary config file,
                  // just log the error if the backup config file write failed,
                  // but keep going.
               }
            }
         }
      }
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(buf2);
   CMSMEM_FREE_BUF_AND_NULL_PTR(crcBuf);

#ifdef COMPRESSED_CONFIG_FILE
   CMSMEM_FREE_BUF_AND_NULL_PTR(configBuf);
#endif

   msgHandle = cmsMdm_getThreadMsgHandle();
   if ((ret == CMSRET_SUCCESS) && (msgHandle != NULL))
   {
      CmsEntityId myEid = cmsMsg_getHandleEid(msgHandle);
      /*
       * Send out an event msg for any interested app.
       * The event message only goes out when a manangement app saves
       * the current MDM to config, but not when an app uploads a config file
       * via the network.  In the latter scenario, the app sends the whole
       * config file to smd, which validates and writes the config file to flash.
       * But the problem is, smd does not set a msgHandle in mdmLibCtx.msgHandle.
       * So it cannot send a message.  This is probably OK, beacuse right
       * after we upload a config file and write it to flash, we reboot the modem.
       */
      msg.src = myEid;
      msg.dst = EID_SMD;
      msg.type = CMS_MSG_CONFIG_WRITTEN;
      msg.flags_event = 1;
      msg.wordData = myEid;  /* this is who wrote out the config file */
      cmsMsg_send(msgHandle, &msg);
   }

   return ret;
}


#if defined(SUPPORT_OPENPLAT)

#define START_TAG_SW_MODULES    "    <SoftwareModules>"
#define END_TAG_SW_MODULES      "    </SoftwareModules>"

#ifdef SUPPORT_DM_PURE181
#define END_TAG_ROOT_MDM        "  </Device>"
#else
#define END_TAG_ROOT_MDM        "  </InternetGatewayDevice>"
#endif

/* replace <SoftwareModules>...</SoftwareModules> section in cfgIn
 * with <SoftwareModules>..</SoftwareModules> section in cfgFlash
 * and write to cfgOut with this section at the end of cfgOut */
static CmsRet writeBeepValidatedBufToConfigFlash(const char *cfgIn,
                                                 UINT32 lenCfgIn)
{
   CmsRet ret = CMSRET_SUCCESS;
   char *cfgFlash = NULL, *cfgOut = NULL;
   const char *startSmCfgIn = NULL, *endSmCfgIn = NULL, *endCfgIn = NULL;
   char *startSmCfgFlash = NULL, *endSmCfgFlash = NULL;
   UINT32 len = 0, lenEndSm = 0, lenCfgFlash = 0;
   UINT32 lenSmCfgFlash = 0, lenSmCfgIn = 0;
   UINT32 lenCfgOut = 0;

   /*
    * load primary config file from flash to buffer.
    */
   if ((ret = oal_readConfigFileToBufCompName(mdmShmCtx->compName, CMS_CONFIG_PRIMARY,
                                       &cfgFlash,
                                       &lenCfgFlash)) != CMSRET_SUCCESS)
   {
      if (ret == CMSRET_NO_MORE_INSTANCES)
      {
         cmsLog_notice("Config file does not exist, just write out given config file");
         return (writeValidatedBufToConfigFlashCompNameEx(cfgIn, lenCfgIn,
                                 mdmShmCtx->compName, WRITE_CONFIG_NEXTBOOT));
      }
      cmsLog_error("Fail to loadd primary config file from flash to buffer, ret=%d", ret);
      return CMSRET_INTERNAL_ERROR;
   }

   lenEndSm = strlen(END_TAG_SW_MODULES);

   /* calculate length of Software Modules in flash. */
   if ((startSmCfgFlash = strstr(cfgFlash, START_TAG_SW_MODULES)) != NULL &&
       (endSmCfgFlash = strstr(cfgFlash, END_TAG_SW_MODULES)) != NULL)
   {
      lenSmCfgFlash = endSmCfgFlash - startSmCfgFlash + lenEndSm;
   }
   else
   {
      cmsLog_notice("Software Modules does not exist in flash");
      CMSMEM_FREE_BUF_AND_NULL_PTR(cfgFlash);
      return (writeValidatedBufToConfigFlashCompNameEx(cfgIn, lenCfgIn,
                                 mdmShmCtx->compName, WRITE_CONFIG_NEXTBOOT));
   }

   /* calculate length of Software Modules in configuration. */
   if ((startSmCfgIn = strstr(cfgIn, START_TAG_SW_MODULES)) != NULL &&
       (endSmCfgIn = strstr(cfgIn, END_TAG_SW_MODULES)) != NULL)
   {
      lenSmCfgIn = endSmCfgIn - startSmCfgIn + lenEndSm;
   }

   /* do nothing if Software Modules in configuration file is
    * the same with Software Modules in flash */
   if (lenSmCfgIn == lenSmCfgFlash &&
       memcmp(startSmCfgIn, startSmCfgFlash, lenSmCfgIn) == 0)
   {
      cmsLog_notice("Software Modules in configuration file is the same with Software Modules in flash");
      CMSMEM_FREE_BUF_AND_NULL_PTR(cfgFlash);
      return (writeValidatedBufToConfigFlashCompNameEx(cfgIn, lenCfgIn,
                                 mdmShmCtx->compName, WRITE_CONFIG_NEXTBOOT));
   }

   /* calculate length of configuration output. */
   lenCfgOut = lenCfgIn - lenSmCfgIn + lenSmCfgFlash;

   /* malloc a buffer for holding the update config. */
   if ((cfgOut = cmsMem_alloc(lenCfgOut, ALLOC_ZEROIZE)) == NULL)
   {
      cmsLog_error("malloc of %d bytes failed", lenCfgOut);
      CMSMEM_FREE_BUF_AND_NULL_PTR(cfgFlash);
      return CMSRET_RESOURCE_EXCEEDED;
   }

   endCfgIn = strstr(cfgIn, END_TAG_ROOT_MDM);
   if(endCfgIn == NULL)
   {
      cmsLog_error("END_TAG_ROOT_MDM not found in cfgIn");
      CMSMEM_FREE_BUF_AND_NULL_PTR(cfgOut);
      return CMSRET_INTERNAL_ERROR; 
   }
   /* copy cfgIn to cfgOut without SoftwareModules section
    * up to and exclude END_TAG_ROOT_MDM */
   if (startSmCfgIn != NULL && endSmCfgIn != NULL)
   {
      len = startSmCfgIn - &(cfgIn[0]);
      memcpy(cfgOut, cfgIn, len);

      memcpy(&(cfgOut[len]),
             endSmCfgIn + lenEndSm,
             endCfgIn - (endSmCfgIn + lenEndSm));
   }
   else
   {
      len = endCfgIn - &(cfgIn[0]);
      memcpy(cfgOut, cfgIn, len);
   }

   /* copy SoftwareModules section in cfgFlash to cfgOut */
   if (startSmCfgFlash != NULL && endSmCfgFlash != NULL)
   {
      len = strlen(cfgOut);
      if ((len + lenSmCfgFlash) < lenCfgOut)
      {
         memcpy(&(cfgOut[len]), startSmCfgFlash, lenSmCfgFlash);
      }
   }

   /* copy from END_TAG_ROOT_MDM to end of cfgIn to cfgOut*/
   len = strlen(cfgOut);
   if ((len + lenCfgIn - (endCfgIn - &(cfgIn[0]))) <= lenCfgOut)
   {
      memcpy(&(cfgOut[len]), endCfgIn, lenCfgIn - (endCfgIn - &(cfgIn[0])));
   }

   ret = writeValidatedBufToConfigFlashCompNameEx(cfgOut, lenCfgOut,
                                  mdmShmCtx->compName, WRITE_CONFIG_NEXTBOOT);

   CMSMEM_FREE_BUF_AND_NULL_PTR(cfgFlash);

   CMSMEM_FREE_BUF_AND_NULL_PTR(cfgOut);

   return ret;
}

#endif


CmsRet cmsMgm_writeValidatedBufToConfigFlash(const char *buf, UINT32 len)
{
   CmsRet ret = CMSRET_SUCCESS;

   CHECK_MDM_EXTERNAL_CALLER(__FUNCTION__);

#if defined(SUPPORT_OPENPLAT)

   // Do some OPENPLAT transformation on the config buf before writing it out
   // for use on next boot.
   ret = writeBeepValidatedBufToConfigFlash(buf, len);

#else

   // This API is used to save a downloaded config file to flash for use on
   // the next boot.
   ret = writeValidatedBufToConfigFlashCompNameEx(buf, len, mdmShmCtx->compName, WRITE_CONFIG_NEXTBOOT);

#endif

   return ret;
}

CmsRet cmsMgm_writeValidatedBufToConfigFlashCompName(const char *buf,
                     UINT32 len, const char *compName)
{
   CmsRet ret = CMSRET_SUCCESS;

   CHECK_MDM_EXTERNAL_CALLER(__FUNCTION__);

   // This API is used to save a downloaded config file to flash for use on
   // the next boot.
   ret = writeValidatedBufToConfigFlashCompNameEx(buf, len, compName, WRITE_CONFIG_NEXTBOOT);

   return ret;
}


// NOTE: this is a local operation only.  does not send to remote components.
// Interestingly, there has not yet been a need for a remote-capable version of
// this function.  Apps usually just send a CMS_MSG_VALIDATE_CONFIG_FILE to ssk,
// and it will deal with the remote components if necessary.
CmsRet cmsMgm_validateConfigBuf(const char *buf, UINT32 len)
{
   char *buf2=NULL;
   UBOOL8 freeBuf2=FALSE;
   CmsRet ret;

   cmsLog_notice("Entered:buf=%p len=%d", buf, len);
      
   CHECK_MDM_EXTERNAL_CALLER(__FUNCTION__);
   
   if ((ret = lck_autoLockAllZonesWithBackoff(0, MGM_LOCK_TIMEOUT, __FUNCTION__)) != CMSRET_SUCCESS)
   {
      return ret;
   }

   // Validating a config buf can take a while, increase lock hold time
   // warning thresh.
   cmsLck_setHoldTimeWarnThresh(CMSLCK_MAX_HOLDTIME * 2);

   /*
    * mdm_validateConfigBuf expects the config file must end with a 0 byte.
    * This config file might have gotten its last 0 byte stripped off by
    * wordpad or something.  So check for that, and append a 0 byte if neccessary.
    */
   if (buf[len-1] != 0)
   {
      cmsLog_debug("final zero byte not detected, adding it.");
      if ((buf2 = cmsMem_alloc(len+1, ALLOC_ZEROIZE)) == NULL)
      {
         cmsLog_error("realloc of %u bytes for config buf failed", len);
         ret = CMSRET_RESOURCE_EXCEEDED;
      }
      else
      {
         freeBuf2 = TRUE;
         memcpy(buf2, buf, len);
         len++;
      }
   }
   else
   {
      cmsLog_debug("final zero byte detected, do nothing.");
      buf2 = (char *) buf;
   }

   ret = mdm_validateConfigBuf(buf2, len);

   if (freeBuf2)
   {
      CMSMEM_FREE_BUF_AND_NULL_PTR(buf2);
   }

   lck_autoUnlockAllZones(__FUNCTION__);

   cmsLog_notice("Exit: ret=%d", ret);
   return ret;
}

CmsRet cmsMgm_readRemoteMdmToBuf(void **response)
{
    CmsRet ret = CMSRET_SUCCESS;
    CmsMsgHeader msg = EMPTY_MSG_HEADER;
    void *msgHandle = cmsMdm_getThreadMsgHandle();

    msg.src = cmsMsg_getHandleEid(msgHandle);
    msg.dst = EID_REMOTE_OBJD;
    msg.type = CMS_MSG_REMOTE_OBJ_READ_MDM;
    msg.flags_request = 1;
    
    ret = cmsMsg_sendAndGetReplyBufWithTimeout(msgHandle,
                                     &msg, (CmsMsgHeader**)response, 10000);
    if (ret != CMSRET_SUCCESS)
    {
       cmsLog_error("Could not send to remote_objd %d!",ret);
    }

    return ret;
}
