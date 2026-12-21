/***********************************************************************
 *
 *  Copyright (c) 2007  Broadcom Corporation
 *  All Rights Reserved
 *
 * <:label-BRCM:2011:DUAL/GPL:standard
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


#ifndef __CMS_IMAGE_H__
#define __CMS_IMAGE_H__

#include "cms.h"
#include "bcm_imgutil_def.h" 


/*!\file cms_image.h
 * \brief Header file for public flash image functions.
 *
 * These functions can be included by any application, including GPL applications.
 * The image can be software images (cfe+fs+kernel, fs+kernel) or config files.
 *
 */


/* The original definition of this enum is in tr69c/inc/tr69cdefs.h
 * It is copied here so that tr69c, cwmpd and cgi can all refer it
 * for image download.
 */
typedef enum {
   eFirmwareUpgrade=1,
   eWebContent     =2,
   eVendorConfig   =3,
   eVendorLog      =4,
   eFirmwareStored =6
} eFileType;


/*!\structure CmsImageTransferStats
 * \Keep track of upload/download image statistics
 * \32/64 bits version are defined separately for the Y2K38 issue.
 */
typedef struct
{
   UBOOL8 isDownload;         /**< indicate whether transfer was a download(true) or upload(false). */
   UINT8  fileType;           /**< CmsImageFormat */
   UINT32 fileSize;           /**< size of file/image */
   UINT32 faultCode;          /**< fault code as defined in TR69 Amendment 5 */
   char faultStr[BUFLEN_64];  /**< fault string as defined in TR69 Amendment 5; but reduce to 64 byte instead of 256 */
   UINT32 startTime;          /**< record at start of transfer number of seconds since Jan 1 1970. */
   UINT32 completeTime;       /**< record at end of transfer number of seconds since Jan 1 1970. */
} CmsImageTransferStats32;

typedef struct
{
   UBOOL8 isDownload;         /**< indicate whether transfer was a download(true) or upload(false). */
   UINT8  fileType;           /**< CmsImageFormat */
   UINT32 fileSize;           /**< size of file/image */
   UINT32 faultCode;          /**< fault code as defined in TR69 Amendment 5 */
   char faultStr[BUFLEN_64];  /**< fault string as defined in TR69 Amendment 5; but reduce to 64 byte instead of 256 */
   UINT64 startTime;          /**< record at start of transfer number of seconds since Jan 1 1970. */
   UINT64 completeTime;       /**< record at end of transfer number of seconds since Jan 1 1970. */
} CmsImageTransferStats;

/** Validate the given image and return the image format of the given image.
 * 
 * The image can be a broadcom image, whole image, or config file.
 *
 * @param imagePtr (IN) image to be parsed.
 * @param imageLen (IN) Length of image in bytes.
 * @param msgHandle (IN) message handle from the caller.
 * 
 * @return CmsImageFormat enum.
 */
CmsImageFormat cmsImg_validateImage(const char *imagePtr, UINT32 imageLen, void *msgHandle);


/** Just calls cmsImg_writeValidatedImageEx with opts=0 */
CmsRet cmsImg_writeValidatedImage(char *imagePtr, UINT32 imageLen,
                                  CmsImageFormat format, void *msgHandle);

CmsRet cmsImg_writeValidatedImage_noReboot(char *imagePtr, UINT32 imageLen,
                                  CmsImageFormat format, void *msgHandle);


/** Write a validated config file to flash.
 *
 * @param configPtr (IN) config file to be written.
 * @param configLen (IN) Length of config file.
 * @param format   (IN) CmsImageFormat of the image.  The only valid format is CMS_IMAGE_FORMAT_XML_CFG.
 *                      This function used to accept firmware image, but now
 *                      only accepts config files.
 * @param msgHandle (IN) message handle from the caller.
 * 
 * @return CmsRet enum.  On success, this function will reboot the system
 *        so will not return.  On error, it will return an error code and not reboot system.
 */
CmsRet cmsImg_writeValidatedConfig(char *configPtr, UINT32 configLen,
                                   CmsImageFormat format, void *msgHandle);


/** Validate and write the config file.
 *  This function only supports config files (not images).
 */
CmsRet cmsImg_validateAndWriteConfig(char *configPtr, UINT32 configLen, void *msgHandle);


/** Write a UBoot pkgtb format image to flash using new incremental write api.
 *  This is a convenience function for some apps, e.g. tr69c and obuspa, 
 *  who still downloads the entire image to memory first.  This function
 *  just writes the image incrementally to flash.
 */
CmsRet cmsImg_writeImageIncremental(const char *buf, UINT32 bufLen);


/** Return the number of bytes available in the flash for storing an image.
 * 
 * Note this function does not return the size of the entire flash.
 * Rather, it returns the number of bytes available in
 * the flash for storing the image.
 * 
 * @return the number of bytes available in the flash for storing an image.
 */
UINT32 cmsImg_getImageFlashSize(void);


/** Return true if the image will fit in the flash.
 * 
 * Compares the given image length with the image flash size minus a
 * CMS_IMAGE_OVERHEAD margin.  Do we really need to have this margin?
 * Currently, only httpd uses this code.
 * 
 * @param imageLen (IN) Length of image in bytes.
 * 
 * @return True if the image will fit in the flash.
 */
UBOOL8 cmsImg_willFitInFlash(UINT32 imageLen);


#define CMS_CONFIG_XML_TAG "<?xml version="

/** Check the first CMS_CONFIG_FILE_DETECTION_LENGTH bytes of the given
 *  buffer to see if this is a config file.
 * 
 * @param buf (IN) buffer containing the image to be analyzed.
 * 
 * @return TRUE if the image is likely to be a config file.
 */
UBOOL8 cmsImg_isConfigFileLikely(const char *buf);


/** Given a config buf, return the BDK component name corresponding to the buf.
 *
 * Note: the buffer could be a CMS Classic monolithic config file, so return
 * value will be BDK_COMP_CMS_CLASSIC.
 * Or the buffer could be a single segment of a config file generated by
 * BDK distrubuted MDM, in which case the return value will be one of the BDK
 * components defined by bdk.h.
 * Or NULL if it could not be identified.
 * Or BDK_CONFIG_INVALID ("ERROR_INVALID_CONFIG") if the config file is really badly formatted.
 * or BDK_CONCAT_CONFIG ("BDK_Concatenated_Config") if it is a BDK concatenated config file.
 */
const char* cmsImg_configTagToComponentName(const char *buf);

/** Return count of number of sections in given config buf.
 */
UINT32 cmsImg_countConfigSections(const char *buf);


/** Given a buffer containing a config file, parse it into individual sections.
 *
 * @param buf (IN)  Buffer containing the config file.
 *
 * @param sectionArray (OUT) an array of strings, each string is one section of the config buf.
 *                           Caller is responsible for freeing using cmsUtl_freeArrayOfStrings.
 * @param sectionCount (OUT) the number of sections in the buf, same as cmsImg_countConfigSections()
 *
 * @return CmsRet code
 */
CmsRet cmsImg_parseConfigBufIntoSections(const char *buf, char ***sectionArray, UINT32 *sectionCount);


/** cmsImg_sendLoadStartingMsg() and cmsImg_sendLoadDoneMsg() are obsolete.
 *
 * On modern systems which have more memory and memory efficient image util
 * API's, there is no need to do anything prior to download, so there is no
 * need to call these functions.
 */
void cmsImg_sendLoadStartingMsg(void *msgHandle, const char *connIfName); 
void cmsImg_sendLoadDoneMsg(void *msgHandle); 


/** This is an immediate hardware reset, which causes a reboot.
 *  All CMS and BDK apps should use bcmUtl_loggedBusybox_reboot(), except in
 *  case of a new config file, where we DO need an immediate hardware reset.
 */
void cmsImg_reboot(void);


/** Given a socket file descriptor, return the interface that the socket is bound to.
 *
 * This function is useful during image upload when we need to know if the 
 * image data will be coming from the LAN side or WAN side, and if WAN side, 
 * which interface on the WAN it will be coming from (so we can bring down the
 * other WAN interfaces to save memory.)
 *
 * @param socketfd    (IN) the socket of the connection
 * @param connIfName (OUT) on successful return, this buffer will contain the
 *                         linux interface name that is associated with the socket.
 *                         Caller must supply a buffer of at least CMS_IFNAME_LENGTH bytes.
 *
 * @return CmsRet enum.
 */
CmsRet cmsImg_saveIfNameFromSocket(SINT32 socketfd, char *connIfName);


// The following section deals with writing a hint to the scratchpad for
// DeviceInfo.BootFirmwareImage.  This is used by ftpd and tftpd, which are
// GPL apps and cannot write to the MDM directly.

// Key used in the scratchpad, limited to 15 chars
#define BOOT_FIRMWARE_IMAGE_KEY    "BootFwImage"

// The value portion has format:
// app=xyz;part=[1|2];ts=ISO8601DateTime
// the following struct is used to return the values to the caller.
typedef struct
{
   UINT32 part;        // parition: 1 or 2
   char appName[64];
   char timestamp[64];
} CmsImageBootFirmwareImageHint;


// part must be 1 or 2, which is the partition we will try to boot to on the
// next boot.
void cmsImg_writeBootFirmwareImageHint(const char *appName, UINT32 part);

// If the key is found in the scratchpad, will fill in bootFwHint and return CMSRET_SUCCESS 
CmsRet cmsImg_getBootFirmwareImageHint(CmsImageBootFirmwareImageHint *bootFwHint);

// Delete the key from the scratchpad.  Takes no args, and no return value.
void cmsImg_deleteBootFirmwareImageHint(void);



#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
/** Store the image statistics into scratch pad.
 *  After flashing image or config file successfully,
 *  system reboots.  So, it is neccessary to store
 *  statistic of the upload/download process.
 *
 * @param stats (IN) a pointer this structure CmsImageTransferStats
 *                   to be stored
 * @return CmsRet enum.
 */
CmsRet cmsImg_storeImageTransferStats(const CmsImageTransferStats *stats);

/** Send a autonomous transfer complete msg to smd.
 * 
 * @param msgHandle (IN) the message handle to use to send the message.
 * @param pStats (IN) the pointer to CmsImageTransferStats
 */
void cmsImg_sendAutonomousTransferCompleteMsg(void *msgHandle, const CmsImageTransferStats *pStats);

/** Get the file transfer statistics from scratch pad.
 *
 * @param stats (OUT) a pointer this structure CmsImageTransferStats
 *                   to be stored
 * @return CmsRet enum.
 */
CmsRet cmsImg_getImageTransferStats(CmsImageTransferStats *pStats);

/** Clear the file transfer statistics from scratch pad stored with CMS_IMAGE_TRANSFER_STATS_PSP_KEY
 *
 * @return CmsRet enum.
 */
CmsRet cmsImg_clearImageTransferStats(void);

#define CMS_IMAGE_TRANSFER_STATS_PSP_KEY  "xferStats"
#endif /* SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE */


/* Returns a CmsImageFormat enum */
CmsImageFormat cmsImg_ConfigFileValidate(UINT8 *imagePtr, UINT32 imageLen,
                                         void *usrDataP);

/* Returns 0 on success, -1 on error */
int cmsImg_ConfigFileWrite(UINT8 *imagePtr, UINT32 imageLen, void *usrDataP);


void cmsImg_parseImageVersionForSwVersion(const char *imageVersion,
                                          char *swVersion, SINT32 len);
CmsRet cmsImg_getIdent(SINT32 part, char *key, char *value, SINT32 len);

/** Get version tag info from the firmware image in the specified partition.
 *
 * @param (IN) part: partition number, either 1 or 2.
 * @param (OUT) fullVersionBuf: buffer to hold the "imageversion" key.  Must be
 *              at least IMAGE_VERSION_TAG_SIZE+1 bytes long.
 *              Example: 5041GW_PURE1812211109
 * @param (OUT) shortVersionBuf: if not null, will hold the short version key ("imgversion");
 *              If this key is not in image, will parse the short version from the fullVersionBuf.
 *              Must be at least IMAGE_VERSION_TAG_SIZE+1 bytes long.
 *              Example: 5.04L.01
 * @return CmsRet;
 */
CmsRet cmsImg_getFirmwareNameVersion(SINT32 part,
                                     char *fullVersionBuf,
                                     char *shortVersionBuf);

#endif /*__CMS_IMAGE_H__*/

