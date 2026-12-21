/***********************************************************************
 *
 *
<:copyright-BRCM:2025:proprietary:standard

   Copyright (c) 2025 Broadcom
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
/**
 * \file vendor_op_sync.c
 *
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <pthread.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/sysmacros.h>
#include <string.h>

#include "usp_err_codes.h"
#include "vendor_defs.h"
#include "vendor_api.h"
#include "usp_api.h"
#include "usp_log.h"
#include "usp_mem.h"
#include "data_model.h"
#include "database.h"
#include "msg_handler.h"
#include "dm_exec.h"
#include "os_utils.h"

#include "vendor_op.h"

/* Portions of the code in this file may have been refactored with the help of AI */

#include <dirent.h>

/* Helper function to find device in /dev directory by major/minor numbers */
static int findDeviceInDev(unsigned int majorNum, unsigned int minorNum, char *foundPath, size_t pathSize)
{
   DIR *dir;
   struct dirent *entry;
   struct stat statBuf;
   char fullPath[MAX_DM_PATH];
   
   dir = opendir("/dev");
   if (dir == NULL)
   {
      printf("  %s: Cannot open /dev directory (errno: %d, %s)\n", USP_ROBOT_NAME, errno, strerror(errno));
      return -1;
   }
   
   while ((entry = readdir(dir)) != NULL)
   {
      /* Skip . and .. entries */
      if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
         continue;
      
      /* Skip entries that would cause path truncation */
      if (strlen(entry->d_name) > sizeof(fullPath) - 6)  /* 6 = strlen("/dev/") + 1 for null terminator */
         continue;
         
      snprintf(fullPath, sizeof(fullPath), "/dev/%s", entry->d_name);
      
      if (stat(fullPath, &statBuf) == 0)
      {
         /* Check if it's a character or block device with matching major/minor */
         if ((S_ISCHR(statBuf.st_mode) || S_ISBLK(statBuf.st_mode)) &&
             major(statBuf.st_rdev) == majorNum && minor(statBuf.st_rdev) == minorNum)
         {
            snprintf(foundPath, pathSize, "%s", fullPath);
            closedir(dir);
            return 0;
         }
      }
   }

   closedir(dir);
   return -1;
}

#define USP_ROBOT_TEST_FILE "/etc/data/"USP_ROBOT_NAME"_testfile"

extern exit_action_t scheduled_exit_action;
extern int maxMem;
extern int memInUse;

static char *steal_mem_ptr = NULL;
static unsigned totalMemStolen = 0;

void *getServiceInfoThreadMain(void *input __attribute__((unused)));
int getFlashDemoAvailable(int *maxAvailable);
extern char database_filename[128];

static void removeUspRobotDatabase(void)
{
   DATABASE_PerformFactoryReset_ControllerInitiated();
}

static void freeResources(void)
{
   int ret = 0, errsv = 0;

   /* delete tmp file from StealFlash() */
   ret = unlink(USP_ROBOT_TEST_FILE);
   if (ret != 0)
   {
      errsv = errno;
      /* 
       * if the file does not exist, could be first time running demo,
       * don't print the error
       */
      if (errsv != 2) 
      {
         printf("%s: Failed to remove file, errno %d, errmsg '%s'\n",
                       USP_ROBOT_NAME, errsv, strerror(errsv));
      }
   }

   /* free stolen memory */
   if (steal_mem_ptr != NULL)
   {
      free(steal_mem_ptr);
      steal_mem_ptr = NULL;
      totalMemStolen = 0;
   }

   /* memory is freed. update data model asynchronously */
   ret = getServiceInfoViaControllerAsync();
   if (ret!= USP_ERR_OK)
   {
       printf(" %s: cannot send service info request to controller thread, ret<%d>\n", USP_ROBOT_NAME,
              ret);
   }
}

/* vendor_init calls this func to register supported synchronous
 * operations by usp_spRobot. 
 * When these commands are received from the controller, usp_robot
 * will call the registered callback with request along with the
 * input_args to handle the operation.
 */

int vendorRegisterSyncCommand(void)
{
   int err = USP_ERR_OK;
   static char *stealMemoryInputArgs[] = {"MemorySize"};
   static char *stealMemoryOutputArgs[] = {"StolenMemorySize", "ErrorString"};
   static char *stealFlashInputArgs[] = {"FlashSize"};
   static char *stealFlashOutputArgs[] = {"StolenFlashSize", "ErrorString"};
   static char *doDeviceReadInputArgs[] = {"DevicePath", "MajorNumber", "MinorNumber"};
   static char *doDeviceReadOutputArgs[] = {"Status", "ErrorString"};
   static char *doDeviceWriteInputArgs[] = {"DevicePath", "MajorNumber", "MinorNumber"};
   static char *doDeviceWriteOutputArgs[] = {"Status", "ErrorString"};

   err |= USP_REGISTER_SyncOperation(USP_ROBOT_CRASH_COMMAND_PATH, doCrash);
   err |= USP_REGISTER_OperationArguments(USP_ROBOT_CRASH_COMMAND_PATH,
                                          NULL, 0, NULL, 0);
   
   err |= USP_REGISTER_SyncOperation(USP_ROBOT_SWITCHOFF_COMMAND_PATH, doSwitchOff);
   err |= USP_REGISTER_OperationArguments(USP_ROBOT_SWITCHOFF_COMMAND_PATH,
                                          NULL, 0, NULL, 0);
   
   err |= USP_REGISTER_SyncOperation(USP_ROBOT_STEALMEMORY_COMMAND_PATH, doStealMemory);
   err |= USP_REGISTER_OperationArguments(USP_ROBOT_STEALMEMORY_COMMAND_PATH,
                                          stealMemoryInputArgs,
                                          NUM_ELEM(stealMemoryInputArgs),
                                          stealMemoryOutputArgs,
                                          NUM_ELEM(stealMemoryOutputArgs));
   
   err |= USP_REGISTER_SyncOperation(USP_ROBOT_STEALFLASH_COMMAND_PATH, doStealFlash);
   err |= USP_REGISTER_OperationArguments(USP_ROBOT_STEALFLASH_COMMAND_PATH,
                                          stealFlashInputArgs,
                                          NUM_ELEM(stealFlashInputArgs),
                                          stealFlashOutputArgs,
                                          NUM_ELEM(stealFlashOutputArgs));
   
   err |= USP_REGISTER_SyncOperation(USP_ROBOT_FREERESOURCES_COMMAND_PATH, doFreeResources);
   err |= USP_REGISTER_OperationArguments(USP_ROBOT_FREERESOURCES_COMMAND_PATH,
                                          NULL, 0, NULL, 0);
   
   err |= USP_REGISTER_SyncOperation(USP_ROBOT_RESET_COMMAND_PATH, doReset);
   err |= USP_REGISTER_OperationArguments(USP_ROBOT_RESET_COMMAND_PATH,
                                          NULL, 0, NULL, 0);

   err |= USP_REGISTER_SyncOperation(USP_ROBOT_DO_DEVICE_READ_COMMAND_PATH, doDeviceRead);
   err |= USP_REGISTER_OperationArguments(USP_ROBOT_DO_DEVICE_READ_COMMAND_PATH,
                                          doDeviceReadInputArgs,
                                          NUM_ELEM(doDeviceReadInputArgs),
                                          doDeviceReadOutputArgs,
                                          NUM_ELEM(doDeviceReadOutputArgs));

   err |= USP_REGISTER_SyncOperation(USP_ROBOT_DO_DEVICE_WRITE_COMMAND_PATH, doDeviceWrite);
   err |= USP_REGISTER_OperationArguments(USP_ROBOT_DO_DEVICE_WRITE_COMMAND_PATH,
                                          doDeviceWriteInputArgs,
                                          NUM_ELEM(doDeviceWriteInputArgs),
                                          doDeviceWriteOutputArgs,
                                          NUM_ELEM(doDeviceWriteOutputArgs));

   return err;
}

int doCrash(dm_req_t *req, char *command_key,
            kv_vector_t *input_args, kv_vector_t *output_args)
{
    char *pointer = NULL;

    setUspRobotLastCmd("Crash");
    printf("%s: receive 'Crash' command, server will access NULL pointer\n",
           __FUNCTION__);

    // Access to NULL pointer, segmentation fault
    /* Also ignore the Coverity error here since we intentionally want to dereference null pointer */
    /* coverity[var_deref_op] */
    *pointer = 'a';

    return USP_ERR_OK;
}

int doSwitchOff(dm_req_t *req, char *command_key,
                kv_vector_t *input_args, kv_vector_t *output_args)
{
   setUspRobotLastCmd("SwitchOff");
   exit(-1);
}

int doStealMemory(dm_req_t *req, char *command_key,
                    kv_vector_t *input_args, kv_vector_t *output_args)
{
   int err = USP_ERR_OK;
   unsigned int memSize = 0;
   char *ptr = NULL;
   
   /* set the lastCmd to StealMemory_start before stealing the memory
    * set the lastCmd to StealMemory after stealing the memory
    * At bootup, if the lastCmd is StealMemory_start, it must be oom crash incurred by this test.
    * If the lastCmd is StealMemory, it means the command was successful and
    * the service is restart by local admin.
    */
   err = setUspRobotLastCmd("StealMemory_start");
   if (err!= USP_ERR_OK)
   {
      printf("  %s: fail to set LastCmd, err %d\n", USP_ROBOT_NAME, err);
   }

   /* input argument, input name, default, min, max, input value */
   err = USP_ARG_GetUnsignedWithinRange(input_args, "MemorySize", 10,
                                        1, USP_ROBOT_MAX_STOLEN_SIZE, &memSize);
   if (err != USP_ERR_OK)
   {
      printf("  %s: MemorySize has invalid value, err %d\n", USP_ROBOT_NAME, err);
      USP_ARG_AddUnsigned(output_args, "StolenMemorySize", 0);
      USP_ARG_Add(output_args, "ErrorString", "Input MemorySize out of range.");      
      return err;
   }


   /* We store the accumulative total stolen memory size for demo purposes.
    * The idea is to cause the OOM condition.
    * Memory stolen is only freed when FreeResources() is executed or when the application exits
    */
   printf("%s: Trying to allocate %d KB (%d + %d) ....\n",
      USP_ROBOT_NAME, totalMemStolen+memSize, totalMemStolen, memSize);

   ptr = (char *)realloc(steal_mem_ptr, ((totalMemStolen+memSize) * 1024));
   if (ptr != NULL)
   {
      printf("  Success! (ptr:%p)\n", ptr);
      steal_mem_ptr = ptr;
      totalMemStolen += memSize;      
      printf("%s: %u KB memory allocated, total stolen: %u KB\n", USP_ROBOT_NAME, memSize, totalMemStolen);

      /* linux may not allocate the memory until it is written to */
      memset(ptr,'1',(totalMemStolen * 1024));

      // Estimate current memory usage based on previous value + allocated memory
      // This avoids deadlock while providing a reasonable approximation
      int currentMemUsage = -1;
      if (memInUse != -1)
      {
         // Estimate: previous memory usage + newly allocated memory
         currentMemUsage = memInUse + memSize;
         printf("%s: Estimated memory usage: %d KB (previous: %d KB + allocated: %u KB)\n", 
                USP_ROBOT_NAME, currentMemUsage, memInUse, memSize);
         
         // Update global memInUse with our estimate so next call uses correct baseline
         memInUse = currentMemUsage;
         printf("%s: Updated global memInUse to: %d KB\n", USP_ROBOT_NAME, memInUse);
      }
      else
      {
         // If no previous info, use total stolen as minimum estimate
         currentMemUsage = totalMemStolen;
         memInUse = currentMemUsage; // Update global for next time
         printf("%s: Using total stolen memory as estimate: %u KB, updated global memInUse\n", USP_ROBOT_NAME, totalMemStolen);
      }

      USP_ARG_AddUnsigned(output_args, "StolenMemorySize", memSize);
      USP_ARG_AddUnsigned(output_args, "TolalStolenMemorySize", totalMemStolen);
      USP_ARG_AddUnsigned(output_args, "MemoryUsed", currentMemUsage);

      if (maxMem != -1 && currentMemUsage != -1)
      {
         int available = maxMem - currentMemUsage;
         USP_ARG_AddUnsigned(output_args, "MemoryAvailable", (available > 0) ? available : 0);
      }
      else
      {
         USP_ARG_AddUnsigned(output_args, "MemoryAvailable", -1);
      }

      USP_ARG_Add(output_args, "ErrorString", "");      
   }
   else
   {
      printf("  %s: StealMem() Failed! Unable to allocate %u KB (total would be %u KB)\n", 
             USP_ROBOT_NAME, memSize, totalMemStolen + memSize);
      
      USP_ARG_AddUnsigned(output_args, "StolenMemorySize", 0);
      USP_ARG_AddUnsigned(output_args, "TolalStolenMemorySize", totalMemStolen);
      USP_ARG_AddUnsigned(output_args, "MemoryUsed", memInUse);
      
      if (maxMem != -1 && memInUse != -1)
      {
         int available = maxMem - memInUse;
         USP_ARG_AddUnsigned(output_args, "MemoryAvailable", (available > 0) ? available : 0);
      }
      else
      {
         USP_ARG_AddUnsigned(output_args, "MemoryAvailable", -1);
      }

      USP_ARG_Add(output_args, "ErrorString", "Unable to allocate memory. Likely approaching container memory limit.");
   }

   err = setUspRobotLastCmd("StealMemory");
   if (err!= USP_ERR_OK)
   {
      printf("  %s: fail to set LastCmd, err %d\n", USP_ROBOT_NAME, err);
   }

   // Update memory info asynchronously for future operations (avoids deadlock)
   err = getServiceInfoViaControllerAsync();
   if (err!= USP_ERR_OK)
   {
       printf(" %s: cannot send async service info request to controller thread, err<%d>\n", USP_ROBOT_NAME,
              err);
   }

   return USP_ERR_OK;
}

int doStealFlash(dm_req_t *req, char *command_key,
                   kv_vector_t *input_args, kv_vector_t *output_args)
{
   unsigned i = 0;
   int fd = 0;
   ssize_t s = 0;
   char data[1024] = {[0 ... 1023] = 5};
   int errnum = 0;
   int err = USP_ERR_OK;
   unsigned int flashSize = 0;
   unsigned allocated = 0;
   unsigned used = 0;
   unsigned percentUsed = 0;
   int maxForDemo = 0;
   unsigned available = 0;
   
   err = setUspRobotLastCmd("StealFlash");
   if (err!= USP_ERR_OK)
   {
      printf("  %s: fail to set LastCmd, err %d\n", USP_ROBOT_NAME, err);
   }

   err = getFlashStats(&allocated,&used,&percentUsed,&available);
   if (err !=USP_ERR_OK)
   {
       USP_ARG_AddUnsigned(output_args, "StolenFlashSize", 0);
       USP_ARG_Add(output_args, "ErrorString", "Internal error: Unable to get flash statistics.");
   }
   
   /* input argument, input name, default, min, max, input value */
   err = USP_ARG_GetUnsignedWithinRange(input_args, "FlashSize", 10,
                                        1, USP_ROBOT_MAX_STOLEN_SIZE, &flashSize);
   if (err != USP_ERR_OK)
   {
      printf("  %s: Input FlashSize (out of range) err %d\n", USP_ROBOT_NAME, err);
      USP_ARG_AddUnsigned(output_args, "StolenFlashSize", 0);
      USP_ARG_Add(output_args, "ErrorString", "Input FlashSize is out of range.");
      return err;
   }

   /* we always use max of 98% of the available flash; otherwise the usp service cannot be restarted.
    * The obuspa code needs some flash for sqlite operation 
    */
   maxForDemo = (int)(allocated*0.98);
   maxForDemo = (int)(maxForDemo -used);

   if (maxForDemo < 0)
   {
       maxForDemo = 0;
   }
   if (flashSize > maxForDemo)
   {
       printf("  %s: FlashSize request greater than available for demo %d\n", USP_ROBOT_NAME,maxForDemo);
       USP_ARG_AddUnsigned(output_args, "StolenFlashSize", 0);
       USP_ARG_Add(output_args, "ErrorString", "FlashSize request greater than available for demo.  See FlashDemoAvailable.");
       return err;      
   }

   /* proceed with flash consumption */
   fd = open(USP_ROBOT_TEST_FILE, O_CREAT | O_WRONLY | O_APPEND, S_IRUSR);

   if (fd != -1)
   {
      for (i = 0 ; i < flashSize ; i++)
      {
         s = write(fd, data, 1024);
         if (s == -1)
         {
            errnum = errno;
            break;
         }
      }
      close(fd);

      if (s == -1)
      {
         printf("%s: Error: %s\n", strerror( errnum ), USP_ROBOT_NAME);
      }
   }
   else
   {
      printf ("%s: could not open %s\n", USP_ROBOT_NAME, USP_ROBOT_TEST_FILE);
      errnum = EIO;
   }

   USP_ARG_AddUnsigned(output_args, "StolenFlashSize", i);
   if (errnum == ENOSPC)
   {
       USP_ARG_Add(output_args, "ErrorString", "Flash write returns ENOSPC error.");
   }
   else if (errnum != 0)   
   {
       USP_ARG_Add(output_args, "ErrorString", "Internal error: Flash write error.");
   }
   else
   {
      printf("%s: %u KB flash allocated\n", USP_ROBOT_NAME, i);
      USP_ARG_Add(output_args, "ErrorString", "");
   }

   return err;
}

int doFreeResources(dm_req_t *req, char *command_key,
                    kv_vector_t *input_args, kv_vector_t *output_args)
{
    int err;

    setUspRobotLastCmd("FreeResources");
    freeResources();

    err = getServiceInfoViaController();
    if (err!= USP_ERR_OK)
    {
        printf(" %s: cannot send service info request to controller thread, err<%d>\n", USP_ROBOT_NAME,
               err);
    }


    return USP_ERR_OK;
}

int doReset(dm_req_t *req, char *command_key,
            kv_vector_t *input_args, kv_vector_t *output_args)
{
   kv_vector_t *event_args;
   int maxFlashAvailable = 0;
   int maxMemAvailable = 0;
   char path[MAX_DM_PATH] = {0};
   char buf[32] = {0};
   dm_hash_t hash;

   removeUspRobotDatabase();
   freeResources();

   setUspRobotLastCmd("Reset");

   /* now generate the event */
   event_args = USP_ARG_Create();

   getFlashDemoAvailable(&maxFlashAvailable);
   USP_ARG_AddUnsigned(event_args, "FlashDemoAvailable", maxFlashAvailable);
   /* to get the most updated memUsed info */
   getServiceInfo();
   if (maxMem != -1 && memInUse != -1)
   {
       maxMemAvailable = maxMem - memInUse;
       if (maxMemAvailable < 0)
       {
           maxMemAvailable = 0;
       }
   }
   else
   {
       maxMemAvailable =  -1;
   }
   USP_ARG_AddUnsigned(event_args, "MemoryAvailable", maxMemAvailable);
   
   /* for the writable parameter, need to get from the data-base and return the value */
   USP_SNPRINTF(path, sizeof(path), "%sWritableParamString", usp_service_objects);
   DM_PRIV_CalcHashFromPath(path, NULL, &hash, 0);
   DATABASE_GetParameterValue(path, hash, "", buf, sizeof(buf), 0);
   USP_ARG_Add(event_args, "WritableParamString", buf);

   USP_SIGNAL_DataModelEvent(USP_ROBOT_RESET_EVENT, event_args);

   /* Event handler would free the event_args created here */
   return USP_ERR_OK;
}

int doDeviceRead(dm_req_t *req, char *command_key,
                 kv_vector_t *input_args, kv_vector_t *output_args)
{
   int err = USP_ERR_OK;
   char *inputDevicePath = NULL;
   unsigned int majorNumber = 0;
   unsigned int minorNumber = 0;
   char devicePath[MAX_DM_PATH] = {0};
   int fd = -1;
   bool success = false;
   char errorMsg[512] = {0};
   struct stat statBuf;
   ssize_t bytesRead = 0;
   
   err = setUspRobotLastCmd("doDeviceRead");
   if (err != USP_ERR_OK)
   {
      printf("  %s: fail to set LastCmd, err %d\n", USP_ROBOT_NAME, err);
   }

   /* Check if DevicePath is provided */
   inputDevicePath = USP_ARG_Get(input_args, "DevicePath", "");
   if (inputDevicePath != NULL && strlen(inputDevicePath) > 0)
   {
      /* Validate the device path length */
      if (strlen(inputDevicePath) >= sizeof(devicePath))
      {
         printf("  %s: DevicePath too long: %zu characters\n", USP_ROBOT_NAME, strlen(inputDevicePath));
         USP_ARG_Add(output_args, "Status", "Fail");
         USP_ARG_Add(output_args, "ErrorString", "DevicePath is too long.");
         return USP_ERR_INVALID_ARGUMENTS;
      }

      strlcpy(devicePath, inputDevicePath, sizeof(devicePath));
      devicePath[sizeof(devicePath) - 1] = '\0';
   }
   else
   {
      /* Try to get major and minor numbers */
      int major_err = USP_ARG_GetUnsignedWithinRange(input_args, "MajorNumber", 0, 0, 255, &majorNumber);
      int minor_err = USP_ARG_GetUnsignedWithinRange(input_args, "MinorNumber", 0, 0, 255, &minorNumber);

      if (major_err == USP_ERR_OK && minor_err == USP_ERR_OK)
      {
         /* Search for the device in /dev directory */
         if (findDeviceInDev(majorNumber, minorNumber,
                           devicePath, sizeof(devicePath)) != 0)
         {
            printf("  %s: No device found in /dev with major=%u, minor=%u\n", USP_ROBOT_NAME, majorNumber, minorNumber);
            snprintf(errorMsg, sizeof(errorMsg), "No device found in /dev directory with major=%u, minor=%u", majorNumber, minorNumber);
            USP_ARG_Add(output_args, "Status", "Fail");
            USP_ARG_Add(output_args, "ErrorString", errorMsg);
            return USP_ERR_INVALID_ARGUMENTS;
         }
      }
      else
      {
         printf("  %s: Neither DevicePath nor valid MajorNumber/MinorNumber provided\n", USP_ROBOT_NAME);
         USP_ARG_Add(output_args, "Status", "Fail");
         USP_ARG_Add(output_args, "ErrorString", "Either DevicePath or both MajorNumber (0-255) and MinorNumber (0-255) must be provided.");
         return USP_ERR_INVALID_ARGUMENTS;
      }
   }

   if (stat(devicePath, &statBuf) == 0)
   {
      /* Open based on file type */
      if (S_ISCHR(statBuf.st_mode) || S_ISBLK(statBuf.st_mode))
      {
         fd = open(devicePath, O_RDONLY | O_NONBLOCK);
      }
      else
      {
         fd = open(devicePath, O_RDONLY);
      }
      
      if (fd >= 0)
      {
         /* Try to read some data(may fail for some devices, which is normal) */
         char readBuffer[4];
         bytesRead = read(fd, readBuffer, sizeof(readBuffer));
         if (bytesRead == sizeof(readBuffer))
         {
            success = true;
         }
         else if (bytesRead == -1)
         {
            snprintf(errorMsg, sizeof(errorMsg),
                  "open device for reading success but can't read");
         }

         close(fd);
         fd = -1;
      }
      else
      {
         snprintf(errorMsg, sizeof(errorMsg),
                  "Cannot open device for reading (errno: %d, %s)", errno, strerror(errno));
      }
   }
   else
   {
      snprintf(errorMsg, sizeof(errorMsg),
               "Device does not exist for read test");
   }

   /* Prepare output arguments */
   USP_ARG_Add(output_args, "Status", success ? "Success" : "Fail");

   if (strlen(errorMsg) > 0)
   {
      USP_ARG_Add(output_args, "ErrorString", errorMsg);
   }
   else
   {
      USP_ARG_Add(output_args, "ErrorString", "");
   }

   printf("%s: Device read permission test completed: %s\n", 
          USP_ROBOT_NAME, success ? "true" : "false");

   return USP_ERR_OK;
}

int doDeviceWrite(dm_req_t *req, char *command_key,
                 kv_vector_t *input_args, kv_vector_t *output_args)
{
   int err = USP_ERR_OK;
   char *inputDevicePath = NULL;
   unsigned int majorNumber = 0;
   unsigned int minorNumber = 0;
   char devicePath[MAX_DM_PATH] = {0};
   int fd = -1;
   bool success = false;
   char errorMsg[512] = {0};
   struct stat statBuf;
   char testData[] = "test";
   ssize_t bytesWritten = 0;
   
   err = setUspRobotLastCmd("doDeviceWrite");
   if (err != USP_ERR_OK)
   {
      printf("  %s: fail to set LastCmd, err %d\n", USP_ROBOT_NAME, err);
   }

   /* Check if DevicePath is provided */
   inputDevicePath = USP_ARG_Get(input_args, "DevicePath", "");
   if (inputDevicePath != NULL && strlen(inputDevicePath) > 0)
   {
      /* Validate the device path length */
      if (strlen(inputDevicePath) >= sizeof(devicePath))
      {
         printf("  %s: DevicePath too long: %zu characters\n", USP_ROBOT_NAME, strlen(inputDevicePath));
         USP_ARG_Add(output_args, "Status", "Fail");
         USP_ARG_Add(output_args, "ErrorString", "DevicePath is too long.");
         return USP_ERR_INVALID_ARGUMENTS;
      }

      strlcpy(devicePath, inputDevicePath, sizeof(devicePath));
      devicePath[sizeof(devicePath) - 1] = '\0';
   }
   else
   {
      /* Try to get major and minor numbers */
      int major_err = USP_ARG_GetUnsignedWithinRange(input_args, "MajorNumber", 0, 0, 255, &majorNumber);
      int minor_err = USP_ARG_GetUnsignedWithinRange(input_args, "MinorNumber", 0, 0, 255, &minorNumber);

      if (major_err == USP_ERR_OK && minor_err == USP_ERR_OK)
      {
         /* Search for the device in /dev directory */
         if (findDeviceInDev(majorNumber, minorNumber,
                           devicePath, sizeof(devicePath)) != 0)
         {
            printf("  %s: No device found in /dev with major=%u, minor=%u\n", USP_ROBOT_NAME, majorNumber, minorNumber);
            snprintf(errorMsg, sizeof(errorMsg), "No device found in /dev directory with major=%u, minor=%u", majorNumber, minorNumber);
            USP_ARG_Add(output_args, "Status", "Fail");
            USP_ARG_Add(output_args, "ErrorString", errorMsg);
            return USP_ERR_INVALID_ARGUMENTS;
         }
      }
      else
      {
         printf("  %s: Neither DevicePath nor valid MajorNumber/MinorNumber provided\n", USP_ROBOT_NAME);
         USP_ARG_Add(output_args, "Status", "Fail");
         USP_ARG_Add(output_args, "ErrorString", "Either DevicePath or both MajorNumber (0-255) and MinorNumber (0-255) must be provided.");
         return USP_ERR_INVALID_ARGUMENTS;
      }
   }

   if (stat(devicePath, &statBuf) == 0)
   {
      /* Check what type of file/device this is and set detected type */
      if (S_ISREG(statBuf.st_mode))
      {
         fd = open(devicePath, O_WRONLY);
      }
      else
      {
         fd = open(devicePath, O_WRONLY | O_NONBLOCK);
      }

      if (fd >= 0)
      {
         /* Try to write data(may fail for some devices, which is normal) */
         bytesWritten = write(fd, testData, sizeof(testData));
         if (bytesWritten == sizeof(testData))
         {
            success = true;
         }
         else if (bytesWritten == -1)
         {
            snprintf(errorMsg, sizeof(errorMsg),
                  "open device for writing success but can't write");
         }

         close(fd);
         fd = -1;
      }
      else
      {
         snprintf(errorMsg, sizeof(errorMsg),
                  "Cannot open device for writing (errno: %d, %s)", errno, strerror(errno));
      }
   }
   else
   {
      snprintf(errorMsg, sizeof(errorMsg),
               "Device does not exist for write test");
   }

   /* Prepare output arguments */
   USP_ARG_Add(output_args, "Status", success ? "Success" : "Fail");

   if (strlen(errorMsg) > 0)
   {
      USP_ARG_Add(output_args, "ErrorString", errorMsg);
   }
   else
   {
      USP_ARG_Add(output_args, "ErrorString", "");
   }

   printf("%s: Device write permission test completed: %s\n", 
          USP_ROBOT_NAME, success ? "true" : "false");

   return USP_ERR_OK;
}

