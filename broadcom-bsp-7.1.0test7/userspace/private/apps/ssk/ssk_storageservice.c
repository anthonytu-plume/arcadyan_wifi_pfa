
/***********************************************************************
 *
 *  Copyright (c) 2009  Broadcom Corporation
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

#ifdef DMP_STORAGESERVICE_1

#include<stdio.h>
#include<sys/vfs.h>
#include<dirent.h>
#include<linux/unistd.h>
#include <errno.h>

#include "cms_util.h"
#include "cms_core.h"
#include "ssk.h"
#include "genutil_validate.h"
#include "rut_util.h"


#define STORAGE_MOUNT_POINT "/mnt/"

#define FS_TYPE_VFAT   0x4D44
#define FS_TYPE_EXFAT  0x2011BAB0
#define FS_TYPE_NTFS3G 0x65735546 
#define FS_TYPE_NTFS   0x5346544E
#define FS_TYPE_NTFS3  0x7366746E
#define FS_TYPE_EXT3   0xEF53
#define FS_TYPE_EXT2   0xEF51


#define TR140_AUTH_NONE 0x00

#ifdef SUPPORT_SAMBA
static UBOOL8 isFolderPresent(char *dirpath)
{
   DIR *dfd;
   UBOOL8 ret;

   dfd = opendir(dirpath);

   if((dfd ==NULL) && (errno == ENOENT))
   {
      ret = FALSE;
   }
   else
   {
      ret = TRUE;
   }

   if(dfd != NULL)
	closedir(dfd);

   return ret;
}
/*caller should free the memory allocated for folder list */
static CmsRet getToplevelFolders(char *volumeName, char ***FolderList, int *nFolders)
{
   struct dirent **dlist=NULL;
   int n = 0,count =0;
   char **tmpFolderList=NULL;

   if(!volumeName)
   {
      return CMSRET_INVALID_ARGUMENTS;
   }

   n = scandir(volumeName, &dlist, 0, 0);

   if (n < 0)
   {
      cmsLog_error("Logical volume scan failed");
      return CMSRET_INTERNAL_ERROR;
   }
   else if (n > 0)
   {
      tmpFolderList = cmsMem_alloc( n * sizeof(char *), 0);
      while (n--) 
      {
         if((dlist[n]->d_type == DT_DIR) && (dlist[n]->d_name[0] != '.'))
         {
            tmpFolderList[count++] = cmsMem_strdup(dlist[n]->d_name);
         }
         free(dlist[n]);
      }
      free(dlist);
   }
   *FolderList = tmpFolderList;
   *nFolders = count;
   return CMSRET_SUCCESS;
}

#ifdef not_used_for_now
static CmsRet getMountedPartitions(char *baseMntPoint, char ***partitionList, int *nPartitions)
{

   struct dirent **namelist;
   int n = 0,count =0;
   char **tmpPartitionList;

   if(!baseMntPoint)
   {
      return CMSRET_INVALID_ARGUMENTS;
   }

   n = scandir(baseMntPoint, &namelist, 0, 0);
   if (n < 0)
   {
      return CMSRET_INTERNAL_ERROR;
   }
   else if (n > 0)
   {
      tmpPartitionList = cmsMem_alloc( n * sizeof(char *), 0);
      while (n--) 
      {
         if(namelist[n]->d_name[0] != '.')
         {
         tmpPartitionList[count++] = cmsMem_strdup(namelist[n]->d_name);
         }
         free(namelist[n]);
      }
      free(namelist);
   }
   *partitionList = tmpPartitionList;
   *nPartitions = count;
   return CMSRET_SUCCESS;
}
#endif /* not_used_for_now */

#endif  /* SUPPORT_SAMBA */

static CmsRet setLogicalVolumeInfo(struct statfs *fsStats, LogicalVolumeObject *logicalVolumeObj)
{
   if(!fsStats || !logicalVolumeObj)
   {
      return CMSRET_INVALID_ARGUMENTS;
   }

   logicalVolumeObj->capacity  = cmsFil_scaleSizetoKB(fsStats->f_blocks, fsStats->f_bsize)/KILOBYTE ;/*Mega Bytes*/
   logicalVolumeObj->usedSpace = logicalVolumeObj->capacity - (cmsFil_scaleSizetoKB(fsStats->f_bfree, fsStats->f_bsize)/KILOBYTE);/*Mega Bytes*/

   if((fsStats->f_type == FS_TYPE_VFAT) || (fsStats->f_type == FS_TYPE_EXFAT))
   {
      CMSMEM_REPLACE_STRING(logicalVolumeObj->fileSystem,"fat");
   }
   else if((fsStats->f_type == FS_TYPE_NTFS3G) ||(fsStats->f_type == FS_TYPE_NTFS3) || (fsStats->f_type == FS_TYPE_NTFS))
   {
      CMSMEM_REPLACE_STRING(logicalVolumeObj->fileSystem,"ntfs");
   }
   else if(fsStats->f_type == FS_TYPE_EXT2)
   {
      CMSMEM_REPLACE_STRING(logicalVolumeObj->fileSystem,"ext2");
   }
   else if(fsStats->f_type ==FS_TYPE_EXT3)
   {
      CMSMEM_REPLACE_STRING(logicalVolumeObj->fileSystem,"ext3");
   }
   else 
   {
      CMSMEM_REPLACE_STRING(logicalVolumeObj->fileSystem,"unknown");
   }

   return CMSRET_SUCCESS;
}


static CmsRet addPhysicalMedium(char *name, char *connectionType,InstanceIdStack iidStack)
{
   PhysicalMediumObject *physicalMediumObj =NULL;
   CmsRet ret;

   if((ret=cmsObj_addInstance(MDMOID_PHYSICAL_MEDIUM, &iidStack)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not add PhysicalMedium object, ret=%d", ret);
      return CMSRET_INTERNAL_ERROR;
   }

   if(( ret =cmsObj_get(MDMOID_PHYSICAL_MEDIUM, &iidStack, OGF_NO_VALUE_UPDATE,(void **) &physicalMediumObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not get PhysicalMedium object, ret=%d", ret);
      return CMSRET_INTERNAL_ERROR;
   } 

   CMSMEM_REPLACE_STRING(physicalMediumObj->name,name);
   CMSMEM_REPLACE_STRING(physicalMediumObj->connectionType,connectionType);
   physicalMediumObj->removable = TRUE;
   physicalMediumObj->capacity = 0;/*TODO update with proper value*/
   //CMSMEM_REPLACE_STRING(physicalmedium->status,"online");


   if(( ret =cmsObj_set(physicalMediumObj,&iidStack)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not set PhysicalMedium object, ret=%d", ret);
      cmsObj_free((void **) &physicalMediumObj);
      return CMSRET_INTERNAL_ERROR;
   } 

   cmsObj_free((void **) &physicalMediumObj);

   return CMSRET_SUCCESS;

}

static void removePhysicalMedium(char *phyMediumName, char *phyReference)
{
   StorageServiceObject *storageServiceObj=NULL;
   PhysicalMediumObject *physicalMediumObj =NULL;
   LogicalVolumeObject *logicalVolumeObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack tmpIidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack childIidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;
   int tobeDeleted=0;

   if(( ret =cmsObj_getNext(MDMOID_STORAGE_SERVICE, &iidStack, (void **) &storageServiceObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not get StorageService object, ret=%d", ret);
      return ;
   } 


   while(( ret = cmsObj_getNextInSubTree(MDMOID_PHYSICAL_MEDIUM, &iidStack, &tmpIidStack, (void **) &physicalMediumObj)) == CMSRET_SUCCESS)
   {
      if(cmsUtl_strcmp(physicalMediumObj->name,phyMediumName) == 0)
      {

         if((ret = cmsObj_deleteInstance(MDMOID_PHYSICAL_MEDIUM, &tmpIidStack)) != CMSRET_SUCCESS)
         {
            cmsLog_error("could not delete PhysicalMedium entry, ret=%d", ret);
         }
         else
         {
            storageServiceObj->physicalMediumNumberOfEntries--;
         } 
         cmsObj_free((void **) &physicalMediumObj);
         break;
      }
      cmsObj_free((void **) &physicalMediumObj);

   }


   /*remove any logical volumes(if not removed explicitly by hotplug already) on this physical medium*/
   INIT_INSTANCE_ID_STACK(&tmpIidStack);
   INIT_INSTANCE_ID_STACK(&childIidStack);

   tobeDeleted = 0;

   while(( ret =cmsObj_getNextInSubTreeFlags(MDMOID_LOGICAL_VOLUME, &iidStack, &childIidStack, OGF_NO_VALUE_UPDATE,(void **) &logicalVolumeObj)) == CMSRET_SUCCESS)
   {

      if(tobeDeleted)
      {
         if((ret = cmsObj_deleteInstance(MDMOID_LOGICAL_VOLUME, &tmpIidStack)) != CMSRET_SUCCESS)
         {
            cmsLog_error("could not delete Logical Volume entry, ret=%d", ret);
         }
         else
         {
            storageServiceObj->logicalVolumeNumberOfEntries--;
         } 
         tobeDeleted = 0;
      }

      if(cmsUtl_strcmp(logicalVolumeObj->physicalReference,phyReference) == 0)
      {
         /* entry matched, mark for removal
          * we cant delete this entry immediately as we need to get
          * next entry based on childIidstack,so we just mark here and it will
          * be removed in next iteration
          */

         tmpIidStack = childIidStack;
         tobeDeleted = 1;
      }

      cmsObj_free((void **) &logicalVolumeObj);
   }

   if(tobeDeleted)
   {
      if((ret = cmsObj_deleteInstance(MDMOID_LOGICAL_VOLUME, &tmpIidStack)) != CMSRET_SUCCESS)
      {
         cmsLog_error("could not delete Logical Volume entry, ret=%d", ret);
      }
      else
      {
         storageServiceObj->logicalVolumeNumberOfEntries--;
      } 
      tobeDeleted = 0;
   }

   if(( ret =cmsObj_set(storageServiceObj,&iidStack)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not set StorageServic object, ret=%d", ret);
   } 

   cmsObj_free((void **) &storageServiceObj);
   return;

}

#ifdef SUPPORT_SAMBA
static CmsRet addFolderObj(char *name, UINT32 accessPerm, InstanceIdStack iidStack)
{
   FolderObject *folderObj;
   CmsRet ret;

   if((ret=cmsObj_addInstance(MDMOID_FOLDER, &iidStack)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not add Folder object, ret=%d", ret);
      return ret;
   }

   if((ret =cmsObj_get(MDMOID_FOLDER, &iidStack, OGF_NO_VALUE_UPDATE,(void **) &folderObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not get Folder object, ret=%d", ret);
      return ret;
   } 

   CMSMEM_REPLACE_STRING(folderObj->name,name);
   folderObj->userAccountAccess = accessPerm;
   folderObj->enable = TRUE;
   
   if(( ret =cmsObj_set(folderObj,&iidStack)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not set folderObj object, ret=%d", ret);
      cmsObj_free((void **) &folderObj);
      return ret;
   } 

   cmsObj_free((void **) &folderObj);
   return CMSRET_SUCCESS;
}

#ifdef not_used_for_now
static CmsRet deleteFolder(char *name, InstanceIdStack iidStack)
{
   return CMSRET_SUCCESS;
}
#endif

#endif  /* SUPPORT_SAMBA */

static CmsRet addLogicalVolume(char *volumeName, InstanceIdStack iidStack, char *physicalReference, struct statfs *fsStats)
{
   LogicalVolumeObject *logicalVolumeObj = NULL;
   char tmpBuf[BUFLEN_128];
   CmsRet ret;

   if((ret=cmsObj_addInstance(MDMOID_LOGICAL_VOLUME, &iidStack)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not add LogicalVolume object, ret=%d", ret);
      return ret;
   }

   if((ret =cmsObj_get(MDMOID_LOGICAL_VOLUME, &iidStack, OGF_NO_VALUE_UPDATE,(void **) &logicalVolumeObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not get LogicalVolume object, ret=%d", ret);
      cmsObj_deleteInstance(MDMOID_LOGICAL_VOLUME, &iidStack);
      return ret;
   }

   CMSMEM_REPLACE_STRING(logicalVolumeObj->name,volumeName);
   CMSMEM_REPLACE_STRING(logicalVolumeObj->physicalReference, physicalReference);

   snprintf(tmpBuf, sizeof(tmpBuf), "%s%s",STORAGE_MOUNT_POINT,logicalVolumeObj->name);
   setLogicalVolumeInfo(fsStats, logicalVolumeObj);

#ifdef SUPPORT_SAMBA
   {
      char **FolderList=NULL;
      int nFolders=0;
      int i;

      /*get the top level folders information */
      getToplevelFolders(tmpBuf,&FolderList, &nFolders);
      for(i=0; i<nFolders; i++)
      {
         if((ret=addFolderObj(FolderList[i],TR140_AUTH_NONE,iidStack)) == CMSRET_SUCCESS)
         {
            logicalVolumeObj->folderNumberOfEntries++;

         }
         else
         {
            cmsLog_error(" addFolderobj Failed ret=%d", ret);
         }

         cmsMem_free(FolderList[i]);
      }
      cmsMem_free(FolderList);
   }
#endif

   CMSMEM_REPLACE_STRING(logicalVolumeObj->status,"online");
   logicalVolumeObj->enable = TRUE;

   if(( ret =cmsObj_set(logicalVolumeObj,&iidStack)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not set LogicalVolume object, ret=%d", ret);
      cmsObj_free((void **) &logicalVolumeObj);
      cmsObj_deleteInstance(MDMOID_LOGICAL_VOLUME, &iidStack);
      return ret;
   } 

   cmsObj_free((void **) &logicalVolumeObj);
   return CMSRET_SUCCESS;

}

static CmsRet removeLogicalVolume(char *volumeName, InstanceIdStack iidStack,
                                  char *physicalReference __attribute__((unused)))
{
   LogicalVolumeObject *logicalVolumeObj = NULL;
   InstanceIdStack childIidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;

   while(( ret =cmsObj_getNextInSubTreeFlags(MDMOID_LOGICAL_VOLUME, &iidStack, &childIidStack, OGF_NO_VALUE_UPDATE,(void **) &logicalVolumeObj)) == CMSRET_SUCCESS)
   {
      if(cmsUtl_strcmp(logicalVolumeObj->name,volumeName) == 0)
      {
         if((ret = cmsObj_deleteInstance(MDMOID_LOGICAL_VOLUME, &childIidStack)) != CMSRET_SUCCESS)
         {
            cmsLog_error("could not delete Logical Volume entry, ret=%d", ret);
         } 
         cmsObj_free((void **) &logicalVolumeObj);
         break;
      }
      cmsObj_free((void **) &logicalVolumeObj);
   } 
   return ret ;
}

void processAddPhysicalMediumMsg(CmsMsgHeader *msg)
{
   char phyMediumName[BUFLEN_64];
   StorageServiceObject *storageServiceObj=NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;
   int disk=0;
   char *data;

   if (msg->dataLength == 0)
   {
      cmsLog_error("No data provided!");
      return;
   }

   // input data format: "<disk number> <partition number> <devname>"
   data = (char*) (msg +1);

   // here we only need the <disk number> info so the format string "%d %*d %*s"
   // in sscanf means:
   //   - read the first number(%d) and assign it to "disk" variable
   //   - read the following number(%*d) and string(%*s), but discard them
   if (sscanf(data, "%d %*d %*s", &disk) != 1)
   {
      cmsLog_error("sscanf fail");
      return;
   }
   snprintf(phyMediumName, sizeof(phyMediumName), "disk%d",disk);

   if( (ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS )
   {
      cmsLog_error("could not get lock, ret=%d", ret);
      return;
   }

   if(( ret =cmsObj_getNext(MDMOID_STORAGE_SERVICE, &iidStack, (void **) &storageServiceObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not get StorageService object, ret=%d", ret);
      cmsLck_releaseLock();
      return ;
   } 

   if(addPhysicalMedium(phyMediumName, "disk", iidStack) != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to add physicalMedium %s",phyMediumName);
      cmsLck_releaseLock();
      return;
   }
   else
   {
      storageServiceObj->physicalMediumNumberOfEntries++;
   }


   if(( ret =cmsObj_set(storageServiceObj,&iidStack)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not set StorageServic object, ret=%d", ret);
   } 

   cmsObj_free((void **) &storageServiceObj);
   cmsLck_releaseLock();
   return;
}

void processRemovePhysicalMediumMsg(CmsMsgHeader *msg)
{
   char phyMediumName[BUFLEN_64];
   char phyReference[BUFLEN_64];
   int disk;
   char *data;
   CmsRet ret;

   if (msg->dataLength == 0)
   {
      cmsLog_error("No data provided!");
      return;
   }

   // input data format: "<disk number> <partition number> <devname>"
   data = (char*) (msg +1);

   // here we only need the <disk number> info so the format string "%d %*d %*s"
   // in sscanf means:
   //   - read the first number(%d) and assign it to "disk" variable
   //   - read the following number(%*d) and string(%*s), but discard them
   if (sscanf(data, "%d %*d %*s", &disk) != 1)
   {
      cmsLog_error("sscanf fail");
      return;
   }
   snprintf(phyMediumName, sizeof(phyMediumName), "disk%d",disk);
   snprintf(phyReference, sizeof(phyReference), "PhysicalMedium.%d", disk);

   if( (ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS )
   {
      cmsLog_error("could not get lock, ret=%d", ret);
      return;
   }

   removePhysicalMedium(phyMediumName, phyReference);

   cmsLck_releaseLock();
}

void processAddLogicalVolumeMsg(CmsMsgHeader *msg)
{
   StorageServiceObject *storageServiceObj=NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;
   char volumeName[BUFLEN_64];
   char phyReference[BUFLEN_64];
   char mountPath[BUFLEN_128];
   struct statfs fsStats;
   struct statfs *pFsStats = NULL;
   int disk, partition;
   char *data;

   if (msg->dataLength == 0)
   {
      cmsLog_error("No data provided!");
      return;
   }

   // input data format: "<disk number> <partition number> <devname>"
   data = (char*) (msg +1);

   // here we only need the <disk number> and <partition number> info 
   // so the format string "%d %d %*s" in sscanf means:
   //   - read the first number(%d) and assign it to "disk" variable
   //   - read the second number(%d) and assign it to "partition" variable
   //   - read the following string(%*s), but discard it
   if (sscanf(data, "%d %d %*s", &disk, &partition) != 2)
   {
      cmsLog_error("sscanf fail");
      return;
   }
   snprintf(volumeName, sizeof(volumeName), "disk%d_%d", disk, partition);
   snprintf(phyReference, sizeof(phyReference), "PhysicalMedium.%d", disk);

   /* Do statfs() BEFORE acquiring lock - this can be slow on some filesystems */
   snprintf(mountPath, sizeof(mountPath), "%s%s", STORAGE_MOUNT_POINT, volumeName);
   if (statfs(mountPath, &fsStats) != 0)
   {
      cmsLog_error("statfs('%s') failed, errno=%d (continuing without fs info)", mountPath, errno);
   }
   else
   {
      pFsStats = &fsStats;
   }

   if( (ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS )
   {
      cmsLog_error("could not get lock, ret=%d", ret);
      return;
   }

   if(( ret =cmsObj_getNext(MDMOID_STORAGE_SERVICE, &iidStack, (void **) &storageServiceObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not get StorageService object, ret=%d", ret);
      cmsLck_releaseLock();
      return ;
   } 
   
   if(addLogicalVolume(volumeName, iidStack, phyReference, pFsStats) == CMSRET_SUCCESS)
   {
      storageServiceObj->logicalVolumeNumberOfEntries++;

      if((ret =cmsObj_set(storageServiceObj,&iidStack)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not set StorageServic object, ret=%d", ret);
      } 
      
#ifdef SUPPORT_SAMBA
      {
         char cmd[BUFLEN_256];
         char folderName[BUFLEN_128];
         UserAccountObject *userAccountObj=NULL;
         InstanceIdStack childIidStack = EMPTY_INSTANCE_ID_STACK;

         /*check if shared folder is present on logical volume if not create one */
         snprintf(folderName, sizeof(folderName), "/mnt/%s/share",volumeName);

         if(isFolderPresent(folderName) == FALSE)
         {
            snprintf(cmd, sizeof(cmd), "mkdir %s ",folderName);
            if (system(cmd) == -1)
            {
               cmsLog_error("mkdir command failed");
            }
         }
         
         INIT_INSTANCE_ID_STACK(&iidStack); 
         while(( ret =cmsObj_getNextInSubTree(MDMOID_USER_ACCOUNT, &iidStack, &childIidStack, (void **) &userAccountObj)) == CMSRET_SUCCESS)
         {
              char volumeName[BUFLEN_64];
              char userName[BUFLEN_64];

              snprintf(volumeName, sizeof(volumeName), "%s", userAccountObj->X_BROADCOM_volumeName);
              snprintf(userName, sizeof(userName), "%s", userAccountObj->username);
              /* create a home directory for this user */
              snprintf(cmd, sizeof(cmd), "mkdir /mnt/%s/%s", volumeName, userName);
              if (system(cmd) == -1)
              {
                 cmsLog_error("mkdir command failed");
              }
              cmsObj_free((void **) &userAccountObj);
         }
      }
#endif

#ifdef DMP_X_BROADCOM_COM_DLNA_1
      {
         /* minidlna only reads media_dir at startup; if it was enabled
          * before this volume was mounted, its configured mediaPath
          * would have failed the access() check and been silently
          * dropped -- it has no way to pick up a directory that
          * appears later on its own (see rutLan_updateDlna_dev2() for
          * the analogous fixup on the network-interface side). If the
          * configured mediaPath lives on the volume that just mounted,
          * restart it so it re-parses /var/minidlna.conf and finds it. */
         DmsCfgObject *dmsObj = NULL;
         InstanceIdStack dmsIidStack = EMPTY_INSTANCE_ID_STACK;

         if (cmsObj_get(MDMOID_DMS_CFG, &dmsIidStack, 0, (void **) &dmsObj) == CMSRET_SUCCESS)
         {
            SINT32 mountPathLen = cmsUtl_strlen(mountPath);
            UBOOL8 pathMatch = (!cmsUtl_strncmp(dmsObj->mediaPath, mountPath, mountPathLen) &&
                                 (dmsObj->mediaPath[mountPathLen] == '/' ||
                                  dmsObj->mediaPath[mountPathLen] == '\0'));

            /* Match mediaPath == mountPath, or mediaPath a subdirectory
             * of mountPath (mediaPath[mountPathLen] == '/').  A plain
             * strncmp() prefix check would also (wrongly) match an
             * unrelated volume like /mnt/disk1_00 against mountPath
             * /mnt/disk1_0, since one is a string-prefix of the other
             * without actually being the same or a parent directory. */
            if (dmsObj->enable && !IS_EMPTY_STRING(dmsObj->mediaPath) && pathMatch)
            {
               RestartAppMsgBody restartAppMsg;
               SINT32 sendPid;
               memset(&restartAppMsg, 0, sizeof(restartAppMsg));
               restartAppMsg.eid = EID_DMSD;
               /* Must match DMS_CONFIG_FILENAME in rcl_dlna.c -- without
                * this, minidlnad falls back to its built-in default
                * config path instead of the one rcl_dlna.c generated,
                * and never sees the media_dir we're restarting it for. */
               snprintf(restartAppMsg.cmdline, sizeof(restartAppMsg.cmdline), "-f /var/minidlna.conf");
               sendPid = rut_sendMsgToSmd(CMS_MSG_RESTART_APP, 0, &restartAppMsg, sizeof(restartAppMsg));
               if (sendPid == CMS_INVALID_PID)
               {
                  cmsLog_error("failed to restart dms after volume mount");
               }
            }
            cmsObj_free((void **) &dmsObj);
         }
      }
#endif
   }

   cmsObj_free((void **) &storageServiceObj);
   cmsLck_releaseLock();
   return;
}

void processRemoveLogicalVolumeMsg(CmsMsgHeader *msg)
{
   StorageServiceObject *storageServiceObj=NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;
   char volumeName[BUFLEN_64];
   char phyReference[BUFLEN_64];
   int disk, partition;
   char *data;

   if (msg->dataLength == 0)
   {
      cmsLog_error("No data provided!");
      return;
   }

   // input data format: "<disk number> <partition number> <devname>"
   data = (char*) (msg +1);
   if(!data)
   {
      cmsLog_error("Invalid Msg data");
      return;
   }

   // here we only need the <disk number> and <partition number> info 
   // so the format string "%d %d %*s" in sscanf means:
   //   - read the first number(%d) and assign it to "disk" variable
   //   - read the second number(%d) and assign it to "partition" variable
   //   - read the following string(%*s), but discard it
   if (sscanf(data, "%d %d %*s", &disk, &partition) != 2)
   {
      cmsLog_error("sscanf fail");
      return;
   }
   snprintf(volumeName, sizeof(volumeName), "disk%d_%d", disk, partition);
   snprintf(phyReference, sizeof(phyReference), "PhysicalMedium.%d", disk);
   cmsLog_notice("volumeName=%s phyReference=%s", volumeName, phyReference);


   if( (ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS )
   {
      cmsLog_error("could not get lock, ret=%d", ret);
      return;
   }

   if(( ret =cmsObj_getNext(MDMOID_STORAGE_SERVICE, &iidStack, (void **) &storageServiceObj)) != CMSRET_SUCCESS)
   {
      // During firmware upgrade, we get an umount event from the kernel
      // which has nothing to do with user storage.  User might not have
      // created any storage service objects.
      cmsLog_notice("Could not get StorageService object, ret=%d", ret);
      cmsLck_releaseLock();
      return ;
   } 

   if(removeLogicalVolume(volumeName, iidStack, phyReference) == CMSRET_SUCCESS)
   {
      storageServiceObj->logicalVolumeNumberOfEntries--;

      if((ret =cmsObj_set(storageServiceObj,&iidStack)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not set StorageServic object, ret=%d", ret);
      } 

   }

   cmsObj_free((void **) &storageServiceObj);
   cmsLck_releaseLock();
   return;
}

void initStorageService(void)
{
   int ret;
#ifdef SUPPORT_SAMBA

   /*TODO get admin password from login cfg object*/
   /* add admin to smbpasswd */
   
#endif

   /* touch a file under /var to indicate the initialization stuff
    * related to the storage service has been done, such as interest
    * event registering and mdm initialization.
    * */
   ret = system("touch /var/initStorageServiceDone");
   if (-1 == ret)
   {
      cmsLog_error("failed to execute shell command, ret=%d", ret);
   }

   return;
}


#endif /* DMP_STORAGESERVICE_1 */
