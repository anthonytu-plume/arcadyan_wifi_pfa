/*
 * <:copyright-BRCM:2026:proprietary:standard
 * 
 *    Copyright (c) 2026 Broadcom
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
:>
*/
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include "cms.h"
#include "cms_log.h"
#include "cms_util.h"
#include "rut_util.h"
#include "rut_qos_batch.h"

#ifdef SUPPORT_QOS
#ifdef SUPPORT_NF_TABLES
#include "rut_nftables.h"

__thread QosNftBatchContext g_qosBatchCtx = {0};

void rutQos_startBatchMode(void)
{
   if (g_qosBatchCtx.batchDepth > 0)
   {
      g_qosBatchCtx.batchDepth++;
      if (g_qosBatchCtx.batchDepth > 8)
      {
         cmsLog_error("Unusually deep QoS batch nesting (depth=%u), possible leak!",
                      g_qosBatchCtx.batchDepth);
      }
      else
      {
         cmsLog_debug("QoS batch mode nested (depth=%u)", g_qosBatchCtx.batchDepth);
      }
      return;
   }
   
   g_qosBatchCtx.batchFile = fopen(QOS_NFT_BATCH_FILE, "w");
   if (g_qosBatchCtx.batchFile == NULL)
   {
      cmsLog_error("Failed to open batch file %s: %s (%d)",
                   QOS_NFT_BATCH_FILE, strerror(errno), errno);
      return;
   }
   
   g_qosBatchCtx.commandCount = 0;
   g_qosBatchCtx.batchDepth = 1;
   rutNft_flushChainCache();
   
   cmsLog_debug("QoS batch mode started");
}

void rutQos_endBatchMode(void)
{
   if (g_qosBatchCtx.batchDepth == 0)
   {
      return;
   }
   
   /* Self-healing: if in batch mode (batchDepth > 0) but file pointer is missing, force reset */
   if (g_qosBatchCtx.batchFile == NULL)
   {
      cmsLog_error("In batch mode but batchFile is NULL! Forcing state reset.");
      g_qosBatchCtx.batchDepth = 0;
      g_qosBatchCtx.commandCount = 0;
      rutNft_flushChainCache();
      return;
   }
   
   if (g_qosBatchCtx.batchDepth > 1)
   {
      g_qosBatchCtx.batchDepth--;
      cmsLog_debug("QoS batch mode unnested (depth=%u)", g_qosBatchCtx.batchDepth);
      return;
   }

   g_qosBatchCtx.batchDepth = 0;
   fclose(g_qosBatchCtx.batchFile);
   g_qosBatchCtx.batchFile = NULL;
   rutNft_flushChainCache();
   
   if (g_qosBatchCtx.commandCount > 0)
   {
      // Execute all commands atomically in one system call
      rut_doSystemAction("rutQos_endBatchMode", "nft -f " QOS_NFT_BATCH_FILE);
      cmsLog_notice("QoS batch: executed %d nft commands in single syscall",
                    g_qosBatchCtx.commandCount);
      if (rename(QOS_NFT_BATCH_FILE, QOS_NFT_BATCH_FILE_BAK) != 0)
      {
         cmsLog_error("Unable to rename %s to %s: %s (%d)",
                      QOS_NFT_BATCH_FILE, QOS_NFT_BATCH_FILE_BAK,
                      strerror(errno), errno);
      }
   }
   else
   {
      if (unlink(QOS_NFT_BATCH_FILE) != 0 && errno != ENOENT)
      {
         cmsLog_error("Unable to unlink %s: %s (%d)",
                      QOS_NFT_BATCH_FILE, strerror(errno), errno);
      }
   }
   g_qosBatchCtx.commandCount = 0;
}

void rutQos_addBatchCommand(const char *cmd)
{
   if (cmd == NULL || IS_EMPTY_STRING(cmd))
   {
      return;
   }

   if (g_qosBatchCtx.batchFile != NULL)
   {
      const char *postfix;
      size_t printLen;

      while (*cmd == ' ' || *cmd == '\t')
      {
         cmd++;
      }
      
      // Skip "nft " prefix - batch file doesn't need it
      if (cmsUtl_strncmp(cmd, "nft ", 4) == 0)
      {
         cmd += 4;
      }
      
      postfix = cmsUtl_strstr(cmd, " 2>/dev/null");
      printLen = postfix ? (size_t)(postfix - cmd) : strlen(cmd);
      
      if (fwrite(cmd, 1, printLen, g_qosBatchCtx.batchFile) != printLen)
      {
         cmsLog_error("Failed to write batch file");
         return;
      }
      
      fputc('\n', g_qosBatchCtx.batchFile);
      g_qosBatchCtx.commandCount++;
   }
}

UBOOL8 rutQos_inBatchMode(void)
{
   return (g_qosBatchCtx.batchDepth > 0);
}

#endif // SUPPORT_NF_TABLES

#endif  /* SUPPORT_QOS */
