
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

#ifdef DMP_DEVICE2_USBHOSTSBASIC_1

#include<stdio.h>
#include<sys/vfs.h>
#include<dirent.h>
#include<linux/unistd.h>
#include <errno.h>

#include "cms.h"
#include "cms_obj.h"
#include "cms_util.h"
#include "cms_core.h"
#include "ssk.h"


#define USB_DEVICES_FILE "/sys/kernel/debug/usb/devices"
#define MAX_USB_DEVICES 64


static UBOOL8 getUsbHostDeviceIidStackByBusLevDev(int bus, int level, int devnum, InstanceIdStack *usbHostDeviceIidStack)
{
   InstanceIdStack usbIidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2UsbHostDeviceObject *usbObj=NULL;
   UBOOL8 found=FALSE;
   char busLev[16];

   snprintf(busLev, sizeof(busLev),  "%02d_%02d", bus, level);
   
   while (!found &&
          (cmsObj_getNext(MDMOID_DEV2_USB_HOST_DEVICE,
                         &usbIidStack,
                         (void **)&usbObj)) == CMSRET_SUCCESS)
   {
      if (!cmsUtl_strncmp(usbObj->X_BROADCOM_COM_DeviceKey, busLev, 5) &&
          usbObj->deviceNumber == devnum)
      {
         found = TRUE;
		 
         if (usbHostDeviceIidStack)		 
         {
            *usbHostDeviceIidStack = usbIidStack;
         }
      }
	  
      cmsObj_free((void **) &usbObj);
   }

   return found;
}


static UBOOL8 foundUsbHostDeviceObjByDeviceKey(char *deviceKey)
{
   InstanceIdStack usbIidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2UsbHostDeviceObject *usbObj=NULL;
   UBOOL8 found=FALSE;

   while (!found &&
          (cmsObj_getNext(MDMOID_DEV2_USB_HOST_DEVICE,
                         &usbIidStack,
                         (void **)&usbObj)) == CMSRET_SUCCESS)
   {
      if (!cmsUtl_strcmp(usbObj->X_BROADCOM_COM_DeviceKey, deviceKey))
      {
         found = TRUE;
      }
	  
      cmsObj_free((void **) &usbObj);
   }

   return found;
}


static CmsRet processAddUsbDeviceMsg()
{
   FILE  *fp;
   char  line[512], nousebuf[64], deviceKey[64];
   int bus = 0, level = 0, pdevnum = 0, port = 0, count = 0, dev = 0, maxchild = 0;
   char version[32] = "\0", cls[8] = "\0", subcls[8] = "\0", speed[8] = "\0";
   char icls[8] = "\0", isubcls[8] = "\0", iprotocol[8] = "\0", rev[16] = "\0";
   char serialNumber[128] = "\0", product[128] = "\0", manufacturer[128] = "\0", protocol[8] = "\0";
   int ifnumber = 0, cfgs = 0, nouseint = 0, attributes = 0;
   int vendor = 0, prodId = 0, intfEntries = 0, configNum = 0;
   CmsRet ret;
   Dev2UsbHostDeviceObject *usbHostDeviceObj=NULL;
   Dev2UsbHostDeviceConfigObject *usbHostDeviceConfigObj=NULL;
   Dev2UsbHostDeviceConfigIfcObject *usbHostDeviceConfigIntfObj=NULL;
   InstanceIdStack usbHostDeviceIidStack = EMPTY_INSTANCE_ID_STACK, parentUsbHostDeviceIidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack usbHostDeviceConfigIidStack = EMPTY_INSTANCE_ID_STACK, usbHostDeviceConfigIntfIidStack = EMPTY_INSTANCE_ID_STACK;

   if ((fp = fopen(USB_DEVICES_FILE, "r")) == NULL)
   {
      cmsLog_error("cannot open usb devices file\n");
      return -1;
   }

   while (fgets(line, sizeof(line), fp))
   {
      if (!strncmp(line, "T:  Bus=", 8))
      {
         sscanf(line, "T:  Bus=%d Lev=%d Prnt=%d Port=%d Cnt=%d Dev#=%d Spd=%7s MxCh=%d", 
                &bus, &level, &pdevnum, &port, &count, &dev, speed, &maxchild);

         snprintf(deviceKey, sizeof(deviceKey), "%02d_%02d_%02d_%02d", bus, level, pdevnum, port);

         manufacturer[0] = product[0] = serialNumber[0] = '\0';
		 
         //skip host controller and device that already added in mdm
         if ((level == 0 && pdevnum == 0 && port == 0) ||
             foundUsbHostDeviceObjByDeviceKey(deviceKey))
         {
            cmsLog_debug("skip %s", deviceKey);
            while(fgets(line, sizeof(line), fp) && line[1] == ':');
         } 

      }
      else if (!strncmp(line, "D:  Ver=", 8))
      {
         sscanf(line, "D:  Ver=%31s Cls=%2s(%63[^)]) Sub=%2s Prot=%2s MxPS=%2d #Cfgs=%3d", 
                version, cls, nousebuf, subcls, protocol, &nouseint, &cfgs);
      }
      else if (!strncmp(line, "P:  Vendor=", 11))
      {
         sscanf(line, "P:  Vendor=%04x ProdID=%04x Rev=%15[^\n]", &vendor, &prodId, rev);
      }
      else if (!strncmp(line, "S:  Manufacturer=", 17))
      {
         sscanf(line, "S:  Manufacturer=%127[^\n]", manufacturer);
      }
      else if (!strncmp(line, "S:  Product=", 12))
      {
         sscanf(line, "S:  Product=%127[^\n]", product);
      }
      else if (!strncmp(line, "S:  SerialNumber=", 17))
      {
         sscanf(line, "S:  SerialNumber=%127[^\n]", serialNumber);
      }
      else if (!strncmp(line, "C:* #Ifs=", 9) || !strncmp(line, "C:  #Ifs=", 9))
      {
         //Add Device.USB.USBHosts.Host.{i}.Device.{i}.
         cmsLog_notice("\n--------------------------------------------------------------");
         cmsLog_notice("bus:%d, level:%d, pdevnum:%d, port:%d, count:%d, dev:%d, speed:%s, maxchild:%d", 
                      bus, level, pdevnum, port, count, dev, speed, maxchild);
         cmsLog_notice("version:%s, cls:%s, subcls:%s, protocol:%s, cfgs:%d", 
                      version, cls, subcls, protocol, cfgs);
         cmsLog_notice("Vendor:%x, ProdID:%x, manufacturer:%s, product:%s, serialNumber:%s", 
                      vendor, prodId, manufacturer, product, serialNumber);

         sscanf(line, "C:%c #Ifs=%d Cfg#=%d Atr=%x", (char *)&nouseint, &intfEntries, &configNum, &attributes);

         INIT_INSTANCE_ID_STACK(&usbHostDeviceIidStack);
         PUSH_INSTANCE_ID(&usbHostDeviceIidStack, bus);
         if((ret=cmsObj_addInstance(MDMOID_DEV2_USB_HOST_DEVICE, &usbHostDeviceIidStack)) != CMSRET_SUCCESS)
         {
            cmsLog_error("Could not add USB_HOST_DEVICE object, ret=%d", ret);
            return ret;
         }
       
         if ((ret = cmsObj_get(MDMOID_DEV2_USB_HOST_DEVICE, &usbHostDeviceIidStack, 0, (void **) &usbHostDeviceObj)) != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to get USB_HOST_DEVICE, ret = %d", ret);
            return ret;
         }
      
         CMSMEM_REPLACE_STRING(usbHostDeviceObj->X_BROADCOM_COM_DeviceKey, deviceKey);
         usbHostDeviceObj->deviceNumber = dev;
         CMSMEM_REPLACE_STRING(usbHostDeviceObj->USBVersion, version);
         CMSMEM_REPLACE_STRING(usbHostDeviceObj->deviceClass, cls);
         CMSMEM_REPLACE_STRING(usbHostDeviceObj->deviceSubClass, subcls);
         CMSMEM_REPLACE_STRING(usbHostDeviceObj->deviceProtocol, protocol);
         usbHostDeviceObj->productID = prodId;   
         usbHostDeviceObj->vendorID = vendor;   
         usbHostDeviceObj->deviceVersion = atoi(rev);   
         CMSMEM_REPLACE_STRING(usbHostDeviceObj->manufacturer, manufacturer);
         CMSMEM_REPLACE_STRING(usbHostDeviceObj->productClass, product);
         CMSMEM_REPLACE_STRING(usbHostDeviceObj->serialNumber, serialNumber);
         usbHostDeviceObj->port = port;
   
         snprintf(nousebuf, sizeof(nousebuf), "Device.USB.USBHosts.Host.%d", bus);
         CMSMEM_REPLACE_STRING(usbHostDeviceObj->USBPort, nousebuf);
   
         CMSMEM_REPLACE_STRING(usbHostDeviceObj->rate, speed);
   
         if (getUsbHostDeviceIidStackByBusLevDev(bus, level-1, pdevnum, &parentUsbHostDeviceIidStack))
         {
            snprintf(nousebuf, sizeof(nousebuf), "Device.USB.USBHosts.Host.%d.Device.%d", 
                    parentUsbHostDeviceIidStack.instance[0], parentUsbHostDeviceIidStack.instance[1]);
            CMSMEM_REPLACE_STRING(usbHostDeviceObj->parent, nousebuf);
         }
      
         usbHostDeviceObj->maxChildren = maxchild;

#ifdef DMP_DEVICE2_USBHOSTSADV_1
         usbHostDeviceObj->isSelfPowered = (attributes & 0x40) ? TRUE: FALSE;
#endif      
         if(( ret =cmsObj_set(usbHostDeviceObj, &usbHostDeviceIidStack)) != CMSRET_SUCCESS)
         {
            cmsLog_error("Could not set USB_HOST_DEVICE object, ret=%d", ret);
         } 
      
         cmsObj_free((void **) &usbHostDeviceObj);

         do 
         {
            //Add Device.USB.USBHosts.Host.{i}.Device.{i}.Configuration.{i}.
            sscanf(line, "C:%c #Ifs=%d Cfg#=%d", (char *)&nouseint, &intfEntries, &configNum);

            cmsLog_notice("***\nintfEntries:%d, configNum:%d", intfEntries, configNum);

            usbHostDeviceConfigIidStack = usbHostDeviceIidStack;
            if((ret=cmsObj_addInstance(MDMOID_DEV2_USB_HOST_DEVICE_CONFIG, &usbHostDeviceConfigIidStack)) != CMSRET_SUCCESS)
            {
               cmsLog_error("Could not add USB_HOST_DEVICE_CONFIG object, ret=%d", ret);
               return ret;
            }
   	  
            if ((ret = cmsObj_get(MDMOID_DEV2_USB_HOST_DEVICE_CONFIG, &usbHostDeviceConfigIidStack, 0, (void **) &usbHostDeviceConfigObj)) != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to get MDMOID_DEV2_USB_HOST_DEVICE_CONFIG, ret = %d", ret);
               cmsObj_deleteInstance(MDMOID_DEV2_USB_HOST_DEVICE_CONFIG, &usbHostDeviceConfigIidStack);
               return ret;
            }

            usbHostDeviceConfigObj->configurationNumber = configNum;
   
            if(( ret =cmsObj_set(usbHostDeviceConfigObj, &usbHostDeviceConfigIidStack)) != CMSRET_SUCCESS)
            {
               cmsLog_error("Could not set MDMOID_DEV2_USB_HOST_DEVICE_CONFIG object, ret=%d", ret);
            } 
         
            cmsObj_free((void **) &usbHostDeviceConfigObj);
			
            while(fgets(line, sizeof(line), fp) && line[1] == ':' && line[0] != 'C')
            {
               if (!strncmp(line, "I:* If#=", 8) || !strncmp(line, "I:  If#=", 8))
               {
                  sscanf(line, "I:%c If#=%2d Alt=%2d #EPs=%2d Cls=%2s(%63[^)]) Sub=%2s Prot=%2s Driver=%63s", 
                         (char *)&nouseint, &ifnumber, &nouseint, &nouseint, icls, nousebuf, isubcls, iprotocol, nousebuf);
				  
                  //Add Device.USB.USBHosts.Host.{i}.Device.{i}.Configuration.{i}.Interface.{i}.
                  cmsLog_notice("ifnumber:%d, icls:%s, isubcls:%s, iprotocol:%s\n", ifnumber, icls, isubcls, iprotocol);
				  
                  usbHostDeviceConfigIntfIidStack = usbHostDeviceConfigIidStack;
                  if((ret=cmsObj_addInstance(MDMOID_DEV2_USB_HOST_DEVICE_CONFIG_IFC, &usbHostDeviceConfigIntfIidStack)) != CMSRET_SUCCESS)
                  {
                     cmsLog_error("Could not add MDMOID_DEV2_USB_HOST_DEVICE_CONFIG_IFC object, ret=%d", ret);
                     return ret;
                  }
         	  
                  if ((ret = cmsObj_get(MDMOID_DEV2_USB_HOST_DEVICE_CONFIG_IFC, &usbHostDeviceConfigIntfIidStack, 0, (void **) &usbHostDeviceConfigIntfObj)) != CMSRET_SUCCESS)
                  {
                     cmsLog_error("Failed to get MDMOID_DEV2_USB_HOST_DEVICE_CONFIG, ret = %d", ret);
                     cmsObj_deleteInstance(MDMOID_DEV2_USB_HOST_DEVICE_CONFIG_IFC, &usbHostDeviceConfigIntfIidStack);
                     return ret;
                  }
      
                  usbHostDeviceConfigIntfObj->interfaceNumber = ifnumber;
                  CMSMEM_REPLACE_STRING(usbHostDeviceConfigIntfObj->interfaceClass, icls);
                  CMSMEM_REPLACE_STRING(usbHostDeviceConfigIntfObj->interfaceSubClass, isubcls);
                  CMSMEM_REPLACE_STRING(usbHostDeviceConfigIntfObj->interfaceProtocol, iprotocol);
         
                  if(( ret =cmsObj_set(usbHostDeviceConfigIntfObj, &usbHostDeviceConfigIntfIidStack)) != CMSRET_SUCCESS)
                  {
                     cmsLog_error("Could not set MDMOID_DEV2_USB_HOST_DEVICE_CONFIG_IFC object, ret=%d", ret);
                  } 
               
                  cmsObj_free((void **) &usbHostDeviceConfigIntfObj);
               }
            }
         }
         while (!strncmp(line, "C:* #Ifs=", 9) || !strncmp(line, "C:  #Ifs=", 9));
      }
   }

   fclose(fp);
   return 0;

}

static CmsRet processRemoveUsbDeviceMsg()
{
   FILE  *fp;
   char  line[512];
   int bus = 0, level = 0, pdevnum = 0, port = 0;
   char  usbDevArray[MAX_USB_DEVICES][64];
   int usbDevIdx = 0, i;
   InstanceIdStack usbHostDeviceIidStack = EMPTY_INSTANCE_ID_STACK, savedIidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2UsbHostDeviceObject *usbHostDeviceObj=NULL;
   CmsRet ret;
   
   if ((fp = fopen(USB_DEVICES_FILE, "r")) == NULL)
   {
      cmsLog_error("cannot open usb devices file\n");
      return -1;
   }

   while (fgets(line, sizeof(line), fp))
   {
      if (!strncmp(line, "T:  Bus=", 8))
      {
         sscanf(line, "T:  Bus=%d Lev=%d Prnt=%d Port=%d", 
                &bus, &level, &pdevnum, &port);

         if (!(level == 0 && pdevnum == 0 && port == 0) && usbDevIdx < MAX_USB_DEVICES)
         {
            snprintf(usbDevArray[usbDevIdx], sizeof(usbDevArray[usbDevIdx]), "%02d_%02d_%02d_%02d", bus, level, pdevnum, port);
            usbDevIdx++;
         }
      }
   }
   
   fclose(fp);

   while (cmsObj_getNext(MDMOID_DEV2_USB_HOST_DEVICE, &usbHostDeviceIidStack,
                         (void **)&usbHostDeviceObj) == CMSRET_SUCCESS)
   {
      for (i = 0; i < usbDevIdx && cmsUtl_strcmp(usbHostDeviceObj->X_BROADCOM_COM_DeviceKey, usbDevArray[i]); i++);
	  
      //delete Device.USB.USBHosts.Host.{i}.Device.{i}. if not found in current usb devices file
      if (i == usbDevIdx)
      {
         cmsLog_notice("delete USB_HOST_DEVICE:%s", usbHostDeviceObj->X_BROADCOM_COM_DeviceKey);
		 
         if((ret = cmsObj_deleteInstance(MDMOID_DEV2_USB_HOST_DEVICE, &usbHostDeviceIidStack)) != CMSRET_SUCCESS)
         {
            cmsLog_error("could not delete USB_HOST_DEVICE, ret=%d", ret);
         } 
		 
         usbHostDeviceIidStack = savedIidStack;
      }
	  
      cmsObj_free((void **) &usbHostDeviceObj);
      savedIidStack = usbHostDeviceIidStack;
   }

   return 0;
}

void processUsbDeviceStateChange(CmsMsgHeader *msg)
{
   CmsRet ret;

#ifdef DMP_BASELINE_1
   if (!cmsMdm_isDataModelDevice2())
   {
      cmsLog_notice("no action for TR98 datamodel");
      return;
   }
#endif

   cmsLog_debug("wordData=%d", msg->wordData);
   
   if( (ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS )
   {
      cmsLog_error("could not get lock, ret=%d", ret);
      return;
   }

   if (msg->wordData)
   {
      processAddUsbDeviceMsg();
   }
   else
   {
      processRemoveUsbDeviceMsg();
   }
	
   cmsLck_releaseLock();
   
   return;
}

#endif /* DMP_DEVICE2_USBHOSTSBASIC_1 */
