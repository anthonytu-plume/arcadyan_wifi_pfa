/***********************************************************************
 *
 *
<:copyright-BRCM:2022:proprietary:standard

   Copyright (c) 2022 Broadcom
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

/*!\file fwupgrade_hal.c
 * \brief Broadcom implementation of the (RDK) firmware upgrade HAL.
 */


#include <stdio.h>
#include <curl/curl.h>

#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "bcm_flashutil.h"
#include "bcm_imgutil_api.h"
#include "fwupgrade_hal.h"

/* Aligned with definitions in the RDK FwUpgrade Manager. */
#define FWUPGRADE_URL_LEN_MAX           512
#define FWUPGRADE_FN_LEN_MAX            128

typedef enum
{
    FWUPGRADE_IF_WAN0 = 0,
    FWUPGRADE_IF_EROUTER0 = 1
} FwUpgradeInterface_e;

typedef enum
{
    FWUPGRADE_STATUS_NOTSTARTED = 0,
    /* Number between 0 to 100: values of percent of download. */
    FWUPGRADE_STATUS_INPROGRESS = 37,
    /* Download is completed and waiting for reboot. */
    FWUPGRADE_STATUS_COMPLETED = 200,
    FWUPGRADE_STATUS_FAILED_INVALID_URL = 400,
    /* Cannot connect to the server. */
    FWUPGRADE_STATUS_FAILED_CONNECT = 401,
    /* File is not found on the server. */
    FWUPGRADE_STATUS_FAILED_FILE_NOT_FOUND = 402,
    /* General download failure. */
    FWUPGRADE_STATUS_FAILED = 500
} FwUpgradeStatus_e;

typedef struct
{
    char *buf;
    size_t size;
} CurlChunkData_t;

typedef struct
{
    /* Input parameters to the HAL API. */
    int upgradeFlags;
    char url[FWUPGRADE_URL_LEN_MAX];
    char hostName[FWUPGRADE_URL_LEN_MAX];
    char fullHostName[FWUPGRADE_URL_LEN_MAX];
    char imageName[FWUPGRADE_FN_LEN_MAX];
    UINT32 interface;

    /* Parameters updated by the HAL implementation. */
    int imgBootState;
    UINT32 imageSize;
    IMGUTIL_HANDLE imgutilHandle;
    FwUpgradeStatus_e status;
} FwUpgradeCtrlData_t;

#define FWUPGRADE_DUMP_INFO \
     "\n------------------------------------------------------------\n" \
     "fwupgrade info: \n" \
     "flags=%d, url=%s, hostName=%s, fullHostName=%s, \n" \
     "imageName=%s, interface=%d, imgBootState=%d\n" \
     "imageSize=%u, imgutilHandle=%p, status=%d\n" \
     "------------------------------------------------------------\n", \
     FwUpgradeCtrlData.upgradeFlags, \
     FwUpgradeCtrlData.url, \
     FwUpgradeCtrlData.hostName, \
     FwUpgradeCtrlData.fullHostName, \
     FwUpgradeCtrlData.imageName, \
     FwUpgradeCtrlData.interface, \
     FwUpgradeCtrlData.imgBootState, \
     FwUpgradeCtrlData.imageSize, \
     FwUpgradeCtrlData.imgutilHandle, \
     FwUpgradeCtrlData.status

#define fwupgrade_dump_debug() bcmuLog_debug(FWUPGRADE_DUMP_INFO)
#define fwupgrade_dump_error() bcmuLog_error(FWUPGRADE_DUMP_INFO)


/* Private function prototypes. */

static void fwupgrade_parse_url(char *urlP, char *fullHostNameP,
  int fullLen, char *hostNameP, int len);
static int curlRcMap(int curlRc);
static size_t fwupgrade_write_cb(void *data, size_t size, size_t nmemb,
  void *userp);
static int fwupgrade_start(void);
static int fwupgrade_end(void);
static int fwupgrade_curl_proc(void);
static void fwupgrade_factoryreset(void);
static int fwupgrade_proc(int flags);


/* Private variables. */

static FwUpgradeCtrlData_t FwUpgradeCtrlData = {0, "", "", "", "",
  FWUPGRADE_IF_WAN0, -1, 0, NULL, FWUPGRADE_STATUS_NOTSTARTED};

static char *protocolArrayNames[] =
{
    "http://",
    "https://",
    "www.",
    "ftp://",
};

static unsigned int protocolArrayLen =
  sizeof(protocolArrayNames) / sizeof(char*);


/* Functions. */

/* The mapping from the curl error code to the fwupgrade error code. */
static int curlRcMap(int curlRc)
{
    int ret;

    switch (curlRc)
    {
        case CURLE_OK:
            ret = FWUPGRADE_STATUS_COMPLETED;
            break;
        case CURLE_URL_MALFORMAT:
            ret = FWUPGRADE_STATUS_FAILED_INVALID_URL;
            break;
        case CURLE_COULDNT_CONNECT:
            ret = FWUPGRADE_STATUS_FAILED_CONNECT;
            break;
        case CURLE_REMOTE_FILE_NOT_FOUND:
            ret = FWUPGRADE_STATUS_FAILED_FILE_NOT_FOUND;
            break;
        default:
            ret = FWUPGRADE_STATUS_FAILED;
            break;
    }

    return ret;
}

/*
 * The pUrl from the RDK FwUpgrade Manager may includes URL only,
 * or both URL and image name, and the content is inside single
 * quotes ''. For example,
 * 'ftp://172.30.40.50/image.pkgtb', or 'ftp://172.30.40.50/'.
 * Therefore pUrl can not be used as is. Need to parse/extract
 * the URL to get the full host name, for example, ftp://172.30.40.50.
 */
static void fwupgrade_parse_url(char *urlP, char *fullHostNameP,
  int fullLen, char *hostNameP, int len)
{
    char *strP = NULL;
    int wrote = 0;
    int i;

    memset(fullHostNameP, 0x0, fullLen);
    memset(hostNameP, 0x0, len);

    for (i = 0; i < (int)protocolArrayLen; i++)
    {
        if ((strP = strstr(urlP, protocolArrayNames[i])))
        {
            strP += strlen(protocolArrayNames[i]);
            wrote = snprintf(fullHostNameP, fullLen, "%s",
              protocolArrayNames[i]);
            break;
        }
    }

    if (strP != NULL)
    {
        i = 0;

        while ((*strP != '/') && (*strP != '\0') && (*strP != ':') &&
          (*strP != '\'') && (i < (len - 1)))
        {
            hostNameP[i++] = *strP;
            ++strP;
        }

        hostNameP[i] = '\0';
        snprintf(fullHostNameP + wrote, fullLen - wrote, "%s", hostNameP);
    }

    bcmuLog_debug("urlP=%s, fullHostNameP=%s, hostname=%s\n",
      urlP, fullHostNameP, hostNameP);
}

/* The write callback function called by libcurl. */
static size_t fwupgrade_write_cb(void *data, size_t size, size_t nmemb,
  void *userp)
{
    size_t realsize = size * nmemb;
    CurlChunkData_t *mem = (CurlChunkData_t*)userp;
    int byteCount;

    /*
     * If the image size is known in advance, it is possible to update
     * FwUpgradeCtrlData.status with the download progress percentage
     * (a number between 0 to 100) here. Do nothing for now to simplify.
     */
    mem->size += realsize;

    byteCount = img_util_write(FwUpgradeCtrlData.imgutilHandle, data, realsize);
    if ((byteCount < 0) || (byteCount != (int)realsize))
    {
        bcmuLog_error("img_util_write() failed, towrite=%d, ret=%d",
          realsize, byteCount);
        fwupgrade_dump_error();
    }

    /*
     * Enable the following line for debugging purposes.
     * bcmuLog_debug("data=%p, realsize=%u, written=%u", data, realsize, byteCount);
     */

    /*
     * Return the number of bytes actually taken care of. If byteCount is
     * different from realsize, it will signal an error condition, which
     * will cause the image download to get aborted.
     */
    return (size_t)byteCount;
}

/* Upgrade context initialization. */
static void fwupgrade_init(void)
{
    /* Not expected, but clean up anyway. */
    if (FwUpgradeCtrlData.imgutilHandle != NULL)
    {
        fwupgrade_dump_error();
        img_util_abort(FwUpgradeCtrlData.imgutilHandle);
        FwUpgradeCtrlData.imgutilHandle = NULL;
    }

    FwUpgradeCtrlData.imageSize = 0;
    FwUpgradeCtrlData.status = FWUPGRADE_STATUS_NOTSTARTED;

    /* Record the current image boot state. */
    FwUpgradeCtrlData.imgBootState = devCtl_getImageState();
}

/* The processing before the image download. */
static int fwupgrade_start(void)
{
    UBOOL8 imgIfEnabled;
    imgutil_open_parms_t openParams;
    int ret = 0;

    imgIfEnabled = img_util_get_incflash_mode();

    /* Call img_util_open(). */
    memset(&openParams, 0x0, sizeof(imgutil_open_parms_t));
    openParams.options = CMS_IMAGE_WR_OPT_NO_REBOOT;

    FwUpgradeCtrlData.imgutilHandle = img_util_open(&openParams);
    if (FwUpgradeCtrlData.imgutilHandle != NULL)
    {
        bcmuLog_notice("%s image flashing",
          (imgIfEnabled == TRUE) ? "incremental" : "whole");
    }
    else
    {
        bcmuLog_error("img_util_open() failed");
        ret = -1;
    }

    return ret;
}

/* The processing after the image download. */
static int fwupgrade_end(void)
{
    int rc;

    rc = img_util_close(FwUpgradeCtrlData.imgutilHandle, NULL, NULL);
    if (rc == 0)
    {
        bcmuLog_debug("img_util_close() ok");
        devCtl_setImageState(BOOT_SET_NEW_IMAGE);
    }
    else
    {
        bcmuLog_error("img_util_close() failed, ret=%d", rc);
        devCtl_setImageState(BOOT_SET_OLD_IMAGE);
    }

    FwUpgradeCtrlData.imgutilHandle = NULL;

    return rc;
}

/* The processing that is specific to libcurl. */
static int fwupgrade_curl_proc(void)
{
    CURL *curlHandle;
    CurlChunkData_t chunk = {NULL, 0};
    char url[FWUPGRADE_URL_LEN_MAX * 2];
    int wrote = 0, offset = 0, max = FWUPGRADE_URL_LEN_MAX * 2;
    CURLcode curlRc;
    int ret = FWUPGRADE_STATUS_FAILED;

    curl_global_init(CURL_GLOBAL_DEFAULT);

    curlHandle = curl_easy_init();
    if (curlHandle)
    {
        wrote = snprintf(&url[offset], max - offset, "%s",
          FwUpgradeCtrlData.fullHostName);
        offset += wrote;
        wrote = snprintf(&url[offset], max - offset, "%s", "/");
        offset += wrote;
        wrote = snprintf(&url[offset], max - offset, "%s",
          FwUpgradeCtrlData.imageName);
        offset += wrote;

        curlRc = curl_easy_setopt(curlHandle, CURLOPT_URL, url);
        if (curlRc != CURLE_OK)
        {
            bcmuLog_error("curl_easy_setopt() failed: %s\n",
              curl_easy_strerror(curlRc));
        }

        /* Send all data to this function. */
        curlRc = curl_easy_setopt(curlHandle, CURLOPT_WRITEFUNCTION,
          fwupgrade_write_cb);
        if (curlRc != CURLE_OK)
        {
            bcmuLog_error("curl_easy_setopt() failed: %s\n",
              curl_easy_strerror(curlRc));
        }

        /* Pass 'chunk' struct to the callback function. */
        // coverity[bad_sizeof] reviewed code and it is correct, does not call sizeof(&chunk)
        curlRc = curl_easy_setopt(curlHandle, CURLOPT_WRITEDATA, (void*)&chunk);
        if (curlRc != CURLE_OK)
        {
            bcmuLog_error("curl_easy_setopt() failed: %s\n",
              curl_easy_strerror(curlRc));
        }

        curlRc = curl_easy_perform(curlHandle);
        if (curlRc != CURLE_OK)
        {
            bcmuLog_error("curl_easy_perform() failed: %s. url=%s\n",
              curl_easy_strerror(curlRc), url);
        }

        ret = curlRcMap(curlRc);

        /* Always cleanup. */
        curl_easy_cleanup(curlHandle);

        bcmuLog_notice("Total file size = %u\n", chunk.size);
        FwUpgradeCtrlData.imageSize = chunk.size;
    }

    curl_global_cleanup();

    return ret;
}

/* Clear the persistent storage setting. */
static void fwupgrade_factoryreset(void)
{
    int rc = 0;

#ifdef SUPPORT_WIRELESS
    bcmuLog_notice("invalidating wireless config file");
    unlink("/data/.kernel_nvram.setting");
#endif /* SUPPORT_WIRELESS */

    bcmuLog_notice("invalidating config file");
    if ((rc = system("rm -f /data/psi_*")) == -1)
    {
        bcmuLog_error("system(rm -f /data/psi_*) failed");
    }

    // delete all backup files regardless of whether BACKUP_PSI feature is
    // enabled or not
    bcmuLog_notice("invalidating backup config");
    if ((rc = system("rm -f /data/psibackup_*")) == -1)
    {
        bcmuLog_error("system(rm -f /data/psibackup_*) failed");
    }

    // Also delete the CMS config files in case SQA is switching back and
    // forth on the same device.
    if ((rc = system("rm -f /data/psi")) == -1)
    {
        bcmuLog_error("system(rm -f /data/psi) failed");
    }
    if ((rc = system("rm -f /data/psibackup")) == -1)
    {
        bcmuLog_error("system(rm -f /data/psibackup) failed");
    }
}

/*
 * The fwupgrade handling function.
 * flags = 0: upgrad, no reboot.
 * flags = 1: upgrade, factory reset, and reboot.
 */
static int fwupgrade_proc(int flags)
{
    int ret = 0;
    int status = FWUPGRADE_STATUS_FAILED;

    bcmuLog_debug("flags=%d", flags);

    fwupgrade_init();

    FwUpgradeCtrlData.upgradeFlags = flags;

    fwupgrade_dump_debug();

    ret = fwupgrade_start();
    if (ret < 0)
    {
        bcmuLog_error("fwupgrade_start() failed, ret=%d", ret);
        goto out1;
    }

    FwUpgradeCtrlData.status = FWUPGRADE_STATUS_INPROGRESS;

    status = fwupgrade_curl_proc();
    if (status != FWUPGRADE_STATUS_COMPLETED)
    {
        bcmuLog_error("fwupgrade_curl_proc() failed, ret=%d", status);
        fwupgrade_dump_error();
        goto out1;
    }

out1:
    ret = fwupgrade_end();
    if (ret < 0)
    {
        bcmuLog_error("fwupgrade_end() failed, ret=%d", ret);
        fwupgrade_dump_error();
    }

    FwUpgradeCtrlData.status = (ret < 0) ?
      FWUPGRADE_STATUS_FAILED : status;

    fwupgrade_dump_debug();

    if ((ret == 0) && (flags == 1))
    {
        fwupgrade_factoryreset();
    }

    return ((ret == 0) ? RETURN_OK : RETURN_ERR);
}

/*
 * HAL APIs. All fwupgrade hal API implementations can be blocking.
 * The RDK FwUpgrade Manager invokes blocking APIs in a separate thread.
*/

INT fwupgrade_hal_set_download_url(char *pUrl, char *pfilename)
{
    if ((pUrl == NULL) || (pfilename == NULL))
    {
        bcmuLog_error("Invalid url or firmware name");
        return RETURN_ERR;
    }

    bcmuLog_debug("pUrl=%s, pfilename=%s", pUrl, pfilename);

    snprintf(FwUpgradeCtrlData.url, sizeof(FwUpgradeCtrlData.url),
      "%s", pUrl);
    snprintf(FwUpgradeCtrlData.imageName, sizeof(FwUpgradeCtrlData.imageName),
       "%s", pfilename);

    fwupgrade_parse_url(pUrl,
      FwUpgradeCtrlData.fullHostName, FWUPGRADE_URL_LEN_MAX,
      FwUpgradeCtrlData.hostName, FWUPGRADE_URL_LEN_MAX);

    return RETURN_OK;
}

INT fwupgrade_hal_get_download_url(char *pUrl, char *pfilename)
{
    INT rc = RETURN_OK;

    bcmuLog_debug("pUrl=%p, pfilename=%p", pUrl, pfilename);

    bcmuLog_notice("This API is not used by the RDK FwUpgrade Manager");

    if ((pUrl == NULL) || (pfilename == NULL))
    {
        bcmuLog_error("Invalid url or firmware name");
        return RETURN_ERR;
    }

    if (strlen(FwUpgradeCtrlData.url) != 0)
    {
        snprintf(pUrl, FWUPGRADE_URL_LEN_MAX, "%s", FwUpgradeCtrlData.url);
    }
    else
    {
        snprintf(pUrl, FWUPGRADE_URL_LEN_MAX, "%s", "");
        rc = RETURN_ERR;
    }

    if (strlen(FwUpgradeCtrlData.imageName) != 0)
    {
        snprintf(pfilename, FWUPGRADE_FN_LEN_MAX, "%s",
          FwUpgradeCtrlData.imageName);
    }
    else
    {
        snprintf(pfilename, FWUPGRADE_FN_LEN_MAX, "%s", "");
        rc = RETURN_ERR;
    }

    bcmuLog_debug("pUrl=%s, pfilename=%s", pUrl, pfilename);

    return rc;
}

INT fwupgrade_hal_set_download_interface(unsigned int interface)
{
    bcmuLog_debug("interface=%u", interface);

    if ((interface != FWUPGRADE_IF_WAN0) &&
      (interface != FWUPGRADE_IF_EROUTER0))
    {
        bcmuLog_error("Invalid interface %u", interface);
        return RETURN_ERR;
    }

    FwUpgradeCtrlData.interface = interface;

    return RETURN_OK;
}

INT fwupgrade_hal_get_download_interface(unsigned int *pinterface)
{
    bcmuLog_debug("pinterface=%p", pinterface);

    bcmuLog_notice("This API is not used by the RDK FwUpgrade Manager");

    if (pinterface == NULL)
    {
        bcmuLog_error("Invalid pinterface");
        return RETURN_ERR;
    }

    *pinterface = FwUpgradeCtrlData.interface;

    bcmuLog_debug("interface=%u", *pinterface);

    return RETURN_OK;
}

INT fwupgrade_hal_download(void)
{
    bcmuLog_debug("");

    return fwupgrade_proc(0);
}

INT fwupgrade_hal_get_download_status(void)
{
    bcmuLog_debug("status=%d", FwUpgradeCtrlData.status);

    return (INT)FwUpgradeCtrlData.status;
}

INT fwupgrade_hal_reboot_ready(ULONG *pValue)
{
    bcmuLog_debug("pValue=%p", pValue);

    if (pValue == NULL)
    {
        bcmuLog_error("Invalid pValue");
        return RETURN_ERR;
    }

    /* Return reboot ready = 1 even if the upgrade is failed. */
    if (FwUpgradeCtrlData.status != FWUPGRADE_STATUS_INPROGRESS)
    {
        *pValue = 1;
    }
    else
    {
        *pValue = 0;
    }

    bcmuLog_debug("value=%d", *pValue);

    return RETURN_OK;
}

INT fwupgrade_hal_download_reboot_now(void)
{
    int rc = 0;

    bcmuLog_debug("");

    if ((rc = system("reboot")) == -1)
    {
        bcmuLog_error("system(reboot) failed");
    }

    return RETURN_OK;
}

INT fwupgrade_hal_update_and_factoryreset(void)
{
    bcmuLog_debug("");

    if ((strlen(FwUpgradeCtrlData.url) == 0) ||
      (strlen(FwUpgradeCtrlData.imageName) == 0))
    {
        /* Invalid url or imageName. */
        bcmuLog_error("Invalid url or imageName %s %s",
          FwUpgradeCtrlData.url, FwUpgradeCtrlData.imageName);
        return RETURN_ERR;
    }

    return fwupgrade_proc(1);
}

INT fwupgrade_hal_download_install(const char *url)
{
    bcmuLog_debug("url=%s", url);

    bcmuLog_notice("This API is not used by the RDK FwUpgrade Manager");

    return RETURN_OK;
}
