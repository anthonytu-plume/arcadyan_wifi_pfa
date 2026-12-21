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

/*!\file platform_hal_soc.c
 * \brief Implementation of the RDK Platform HAL.  RDK does not specify this
 *        split, but BCA believes the functions in this file are the 
 *        responsibility of the SoC vendor because they deal with
 *        low level chip functionality.
 */

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>  // for system()
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <ctype.h>
#include <errno.h>

#include "bcm_ulog.h"
#include "bcm_flashutil.h"
#include "bcm_boarddriverctl.h"
#include "bcm_boardutils.h"
#include "sysutil_fs.h"
#include "cms_image.h"
#include "cms_version.h"  // for software version
#include "platform_hal.h" // This is the RDK hal header file

#define ONE_KILOBYTE        1024
#define IMAGE_VERSION_KEY "imageversion"
INT platform_hal_GetModelName(CHAR* pValue)
{
   char strBuf[64]={0};
   BcmRet ret;

   if (pValue == NULL)
   {
       bcmuLog_error("NULL pValue!");
       return RETURN_ERR;
   }

   ret = bcmUtl_getModelName(strBuf, sizeof(strBuf));
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Could not get BoardId, ret=%d", ret);
      return RETURN_ERR;
   }

   // The RDK definition of this function is dangerous because it does not say
   // how big the pValue buffer is.  We have no choice but to just copy over.
   strcpy(pValue, strBuf);
   return RETURN_OK;
}


INT platform_hal_GetSerialNumber(CHAR* pValue)
{
   char serialBuf[32]={0};

   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }

   if (bcmUtl_getSerialNumber(serialBuf, sizeof(serialBuf)) != BCMRET_SUCCESS)
   {
      bcmuLog_error("Could not get serial number");
      return RETURN_ERR;
   }

   strcpy(pValue, serialBuf);
   return RETURN_OK;
}


INT platform_hal_GetHardwareVersion(CHAR* pValue)
{
   char buf[32]={0};

   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }

   bcmUtl_getHardwareVersion(buf, sizeof(buf));
   sprintf(pValue, "%s", buf);
   return RETURN_OK;
}


INT platform_hal_GetSoftwareVersion(CHAR* pValue, ULONG maxSize)
{
   BcmRet ret;

   ret = bcmUtl_getSoftwareVersion(pValue, maxSize);
   return ((ret == BCMRET_SUCCESS)? RETURN_OK : RETURN_ERR);
}


INT platform_hal_GetBootloaderVersion(CHAR* pValue, ULONG maxSize)
{
   BcmRet ret;

   ret = bcmUtl_getBootloaderVersion(pValue, maxSize);
   return ((ret == BCMRET_SUCCESS)? RETURN_OK : RETURN_ERR);
}

INT platform_hal_GetFirmwareName(CHAR* pValue, ULONG maxSize)
{
   char strBuf[256]={0};
   int partition;
   BcmRet ret;

   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }

   partition = getBootPartition();
   bcmuLog_debug("getBootPartition=%d", partition);

   ret = (BcmRet)cmsImg_getIdent(partition, IMAGE_VERSION_KEY, strBuf, sizeof(strBuf)-1);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("cmsImg_getIdent failed, partition=%d ret=%d", partition, ret);
      return RETURN_ERR;
   }

   bcmuLog_notice("partition %d, strBuf=%s", partition, strBuf);

   snprintf(pValue, maxSize, "%s", strBuf);
   return RETURN_OK;
}


INT platform_hal_GetBaseMacAddress(CHAR *pValue)
{
   char macAddrBuf[32]={0};
   BcmRet ret;

   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }

   ret = bcmUtl_getBaseMacAddress(macAddrBuf);
   if (ret != BCMRET_SUCCESS)
      return RETURN_ERR;

   sprintf(pValue, "%s", macAddrBuf);
   return RETURN_OK;
}

INT platform_hal_GetHardware(CHAR *pValue)
{
   UINT32 totalKB;
   BcmRet ret;

   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }

   ret = getFlashTotalSizeKb(&totalKB);
   if (ret != BCMRET_SUCCESS)
   {
      return RETURN_ERR;
   }

   sprintf(pValue, "%d", (UINT32)(totalKB/ONE_KILOBYTE));
   return RETURN_OK;
}

INT platform_hal_GetHardware_MemUsed(CHAR *pValue)
{
   UINT32 totalKB;
   BcmRet ret;

   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }
   /* Read-only file system */
   ret = getFlashTotalSizeKb(&totalKB);
   if (ret != BCMRET_SUCCESS)
   {
      return RETURN_ERR;
   }

   sprintf(pValue, "%d", (UINT32)(totalKB/ONE_KILOBYTE));
   return RETURN_OK;
}

INT platform_hal_GetHardware_MemFree(CHAR *pValue)
{
   UINT32 freeKB=0;

   if (pValue == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }
   /* Read-only file system */
   sprintf(pValue, "%d", freeKB);
   return RETURN_OK;
}


static INT getMemInfo(ULONG *total, ULONG *freeMem, ULONG *used)
{
   const char *fileName = "/proc/meminfo";
   char strBuf[128]={0};
   char colBuf[128]={0};
   int line=1, rc=0;
   FILE *fp = NULL;

   if ((fp = fopen(fileName, "r")) == NULL)
   {
      bcmuLog_error("failed to open file %s", fileName);
      return RETURN_ERR;
   }

   while (line < 3)
   {
      if (line == 1)
      {
         if ( fgets(strBuf, sizeof(strBuf)-1, fp) != NULL)
         {
            rc = sscanf(strBuf, "%s%lu", colBuf, total);
            bcmuLog_debug("rc=%d s=%s lu=%lu", rc, colBuf, *total);
         }
      }
      else if (line == 2)
      {
         if ( fgets(strBuf, sizeof(strBuf)-1, fp) != NULL)
         {
            rc = sscanf(strBuf, "%s%lu", colBuf, freeMem);
            bcmuLog_debug("rc=%d s=%s lu=%lu", rc, colBuf, *freeMem);
         }
      }
      if (rc != 2)
      {
         bcmuLog_error("parsing of memInfo failed, rc=%d", rc);
         fclose(fp);
         return RETURN_ERR;
      }
      line++;
   }
   fclose(fp);

   *used = *total - *freeMem;
   return RETURN_OK;
}

INT platform_hal_GetTotalMemorySize(ULONG *pulSize)
{
   ULONG total=0, freeMem=0, used=0;

   if (pulSize == NULL)
   {
      bcmuLog_error("NULL pulSize!");
      return RETURN_ERR;
   }

   // BCM low level code reports mem in KB, RDK expect MB.
   if (getMemInfo(&total, &freeMem, &used) != RETURN_OK)
      return RETURN_ERR;

   *pulSize = total/ONE_KILOBYTE;
   return RETURN_OK;
}

INT platform_hal_GetUsedMemorySize(ULONG *pulSize)
{
   ULONG total=0, freeMem=0, used=0;

   if (pulSize == NULL)
   {
      bcmuLog_error("NULL pulSize!");
      return RETURN_ERR;
   }

   // BCM low level code reports mem in KB, RDK expect MB.
   if (getMemInfo(&total, &freeMem, &used) != RETURN_OK)
      return RETURN_ERR;

   *pulSize = used/ONE_KILOBYTE;
   return RETURN_OK;
}

INT platform_hal_GetFreeMemorySize(ULONG *pulSize)
{
   ULONG total=0, freeMem=0, used=0;

   if (pulSize == NULL)
   {
      bcmuLog_error("NULL pulSize!");
      return RETURN_ERR;
   }

   // BCM low level code reports mem in KB, RDK expect MB.
   if (getMemInfo(&total, &freeMem, &used) != RETURN_OK)
      return RETURN_ERR;

   *pulSize = freeMem/ONE_KILOBYTE;
   return RETURN_OK;
}


INT platform_hal_SetDeviceCodeImageTimeout(INT seconds __attribute((unused)))
{
   // BCM: assume this function and SetDeviceCodeImageValue work together to
   // implement a "firmware upgrade watchdog timer" feature.  See
   // userspace/public/apps/wdtctl/README.txt for a description of how this
   // feature works in the BCA SDK.

   // BCM: assume this function is called after a new image is downloaded
   // and now RDK wants to try to reboot to this new image, setting a watchdog
   // timer in case the new image is bad.

   // Mark the new image as "TRY_ONCE".  (Technically, not part of the
   // SetDeviceCodeImageTimeout operation, but keeps the code together).

   BcmRet ret;
   ret = devCtl_setImageState(BOOT_SET_NEW_IMAGE_ONCE);
   if (ret != BCMRET_SUCCESS)
   {
      printf("setImageState(BOOT_SET_NEW_IMAGE_ONCE) failed, ret=%d", ret);
      return RETURN_ERR;
   }

   // Assume there is no wdtd running (so we don't need to stop it).  So now
   // we just set the watchdog timer for 60 seconds, which ensures we do not
   // hang while shutting down.  We are guaranteeded to get into UBoot after a
   // max of 60 seconds.
   // We ignore the seconds arg that is passed in because we cannot track the
   // amount of time spent from reboot to successful boot on the other side.
   if ( system("wdtctl -t 60 start") != 0 )
      bcmuLog_error("Failed to run wdtctl command.");

   return RETURN_OK;
}

INT platform_hal_SetDeviceCodeImageValid(BOOLEAN flag)
{
   char curVersion[256]={0};
   char altVersion[256]={0};
   int curPartition;
   int altPartition;
   BcmRet ret;

   // BCM: See comments in SetDeviceCodeImageTimeout.
   // This function should be called after the new image is successfully
   // booted.  Now we want to COMMIT this image (flag == TRUE).
   // (flag==FALSE is also supported).

   // During bootup, S26wdtd would have pinged the watchdog one more time
   // to give the system more time to reach this point.  Once we get here.
   // stop the watchdog timer (and assume we don't want to start a wdtd).
   if ( system("wdtctl stop") != 0 )
      bcmuLog_error("Failed to run wdtctl command.");

   // TODO: BCM: there is a complication for the BCA RDK reference port though.
   // In case of normal boot/reboot, S26wdtd will ping the watchdog just once
   // during system startup.  But there is no need to call this function
   // because it is just a normal boot/reboot.  But something still needs to
   // stop the watchdog timer.  Otherwise, it will expire and reboot the
   // system!

   curPartition = getBootPartition();
   if (curPartition <= 0)  // should be either 1 or 2
   {
      bcmuLog_error("Could not get current partition! %d", curPartition);
      return RETURN_ERR;
   }
   altPartition = (curPartition == 1) ? 2 : 1;

   // Also get the version strings.  This is optional, so if it fails, no
   // big deal.  The imageversion string looks like:
   // 5041GW_PURE1812211109
   ret = (BcmRet)cmsImg_getIdent(curPartition, IMAGE_VERSION_KEY, curVersion, sizeof(curVersion)-1);
   if (ret != BCMRET_SUCCESS)
      bcmuLog_error("cmsImg_getIdent curPartition(%d) failed, ret=%d", curPartition, ret);
   else
      printf("current partition %d: %s\n", curPartition, curVersion);

   ret = (BcmRet)cmsImg_getIdent(altPartition, IMAGE_VERSION_KEY, altVersion, sizeof(altVersion)-1);
   if (ret != BCMRET_SUCCESS)
      bcmuLog_error("cmsImg_getIdent altPartition(%d) failed, ret=%d", altPartition, ret);
   else
      printf("alternate partition %d: %s\n", altPartition, altVersion);

   // Broadcom: assuming flag==TRUE means set currently running image as
   // the committed image.  flag==FALSE means set the previous (old) as the
   // committed image.  See bcm_flashutil.h for details.  Also use the
   // bcm_bootstate command to inspect bootstate.
   if (flag == TRUE)
   {
     printf("Commit current partition (%d)\n", curPartition);
     ret = setBootImageState((curPartition == 1) ? 
                             BOOT_SET_PART1_IMAGE : BOOT_SET_PART2_IMAGE);
   }
   else
   {
      printf("Commit previous partition (%d)\n", altPartition);
      ret = setBootImageState((altPartition == 1) ?
                              BOOT_SET_PART1_IMAGE : BOOT_SET_PART2_IMAGE);
   }

   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("setBootImageState failed, ret=%d", ret);
      return RETURN_ERR;
   }
   return RETURN_OK;
}

INT platform_hal_SetLowPowerModeState(PPSM_STATE pState)
{
   INT rc=RETURN_ERR;

   if (pState == NULL)
   {
      bcmuLog_error("NULL pValue!");
      return RETURN_ERR;
   }
   // TODO: to be implemented.

   switch (*pState)
   {
      case PSM_AC:
         rc = RETURN_OK;
      break;
      case PSM_BATT:
         rc = RETURN_OK;
      break;
      case PSM_HOT:
          rc = RETURN_OK;
      break;
      case PSM_COOLED:
          rc = RETURN_OK;
      break;
      default:
          rc = RETURN_ERR;
      break;
   }
   return rc;
}

INT platform_hal_GetFirmwareBankInfo(FW_BANK bankIndex, PFW_BANK_INFO pFW_Bankinfo)
{
   char nameBuf[IMAGE_VERSION_TAG_SIZE+1] = {0};
   int isActive = 0, bootPartition = 0, partition = 0;
   BcmRet ret;

   if (pFW_Bankinfo == NULL)
   {
      bcmuLog_error("NULL pFW_Bankinfo!");
      return RETURN_ERR;
   }

   isActive = (bankIndex == ACTIVE_BANK);

   bootPartition = devCtl_getBootedImagePartition();
   if (bootPartition == BOOTED_PART1_IMAGE)
   {
       bootPartition = 1;
   }
   else if (bootPartition == BOOTED_PART2_IMAGE)
   {
       bootPartition = 2;
   }
   else
   {
       bcmuLog_error("Cann't get boot image partition!");
       return RETURN_ERR;
   }

   if (!isActive)
       partition = 3 - bootPartition;
   else
       partition = bootPartition;

   ret = (BcmRet) cmsImg_getFirmwareNameVersion(partition, nameBuf, NULL);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("cmsImg_getFirmwareNameVersion failed, ret=%d", ret);
      return RETURN_ERR;
   }
   
   bcmuLog_debug("isActive %d, bootPartition %d, partition %d, name %s",
      isActive, bootPartition, partition, nameBuf);

   strncpy(pFW_Bankinfo->fw_name, nameBuf, FW_NAME_MAX_LEN);
   snprintf(pFW_Bankinfo->fw_state, FW_STATE_MAX_LEN, "TrialBoot#%d", partition);

   return RETURN_OK;
}

INT platform_hal_GetCPUSpeed(char *cpuSpeed)
{
    FILE *fp = NULL;
    char line[256];
    char *token = NULL;
    int found = 0;
    double bogomips = 0.0;

    /* Validate input parameter */
    if (cpuSpeed == NULL)
    {
        bcmuLog_debug("%s: Invalid parameter - cpuSpeed is NULL\n", __FUNCTION__);
        return RETURN_ERR;
    }

    /* Initialize output buffer */
    cpuSpeed[0] = '\0';

    /* Open /proc/cpuinfo */
    fp = fopen("/proc/cpuinfo", "r");
    if (fp == NULL)
    {
        bcmuLog_debug("%s: Failed to open /proc/cpuinfo: %s\n",
                __FUNCTION__, strerror(errno));
        return RETURN_ERR;
    }

    /* Read file line by line looking for "bogomips" or "BogoMIPS" */
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        /* Check for "bogomips" (case insensitive) */
        if (strncasecmp(line, "bogomips", 8) == 0 ||
            strstr(line, "BogoMIPS") != NULL)
        {
            /* Find the colon separator */
            token = strchr(line, ':');
            if (token != NULL)
            {
                /* Skip the colon and any whitespace */
                token++;
                while (*token == ' ' || *token == '\t')
                {
                    token++;
                }

                /* Parse the bogomips value */
                if (sscanf(token, "%lf", &bogomips) == 1)
                {
                    /* Convert to string and store in output buffer */
                    snprintf(cpuSpeed, 64, "%.2f", bogomips);
                    found = 1;
                    break;
                }
            }
        }
    }

    fclose(fp);

    if (!found)
    {
        bcmuLog_debug("%s: BogoMIPS not found in /proc/cpuinfo\n", __FUNCTION__);
        return RETURN_ERR;
    }

    return RETURN_OK;
}

