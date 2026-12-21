/*****************************************************************************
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
 ****************************************************************************/

/*****************************************************************************
* Description:
*
* This file contains the BCM unified software image flashing utility
* (imgutil) library implementation.
*
* This library runs on top of several utilities: devCtl (NOR, BCM image
* flashing), bcm_flashutil (NAND & UBI flashing), and bcm_imgif (NAND
* incremental flashing). It includes the following functions:
*   - Provide a unified flash programming interface to application clients.
*     The clients do not need to be aware of the image format, and the
*     underlying flashing mechanism.
*   - Support the following image formats:
*     * Raw SPI-NOR, raw NAND, raw pure-UBI, and BCM image format (without
*       the bundle image header).
*     * Bundled image with image header, where multiple image files are
*       concatenated, and only one actually needs to be programmed.
*   - Support the whole image upgrade and incremental image upgrade. In
*     the NAND flash case, the library provides the option to either flash
*     at the end, or flash on-the-fly.

* Basic design concept:
*   - Receive enough data to determine the image type.
*     * Bundle image
*     * Configuration file.
*     * Non-bundle image: BCM image(tag in head), UBI, NOR flash, NAND, UBI.
* A: No bundle image header:
*  - NOR flash: buffer the whole image. When done, validate and then
*    call devCtl flashing API.
*  - NAND flash and incremental flashing disabled: buffer the whole
*    image. When done, validate and then call incremental flashing API.
*  - BCM image (tag in head): buffer the whole image. When done, validate
*    and then call devCtl flashing API.
*  - UBI image: buffer the whole image. When done, validate and then call
*    bcm_flashutil API (will be replaced by incremental API later).
*  - NAND and incremental enabled: call incremental flashing API.
* B: Bundle image header:
*  - Image header parsing, find the correct start offset of
*    applicable image (criteria: chip ID, optionally board ID), and find
*    the other fields in the header (image len, image flags, CRC, version,
*    etc.).
*  - Discard non-applicable image buffer.
*  - After header parsing: same as (A).
*
* Additional notes:
*  - It is client's responsibility to set the image state for the next
*    reboot, and reboot the system after the upgrade, using devCtl APIs.
*
* Future extensions:
*  - Incremental flashing for the pure UBI image.
*  - Incremental flashing for the compressed image (decompress on-the-fly).
*  - The bundle image may include both software image and configuration
*    file?
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "bcm_flashutil.h"
#include "bcm_imgutil_api.h"
#include "genutil_crc.h"
#include "bcm_imgutil.h"
#include "bcm_imgif.h"
#include "bcm_flashutil_nor.h"



/* ---- Private Constants and Types --------------------------------------- */

/* #define CC_IMGUTIL_DEBUG 0 */ 
#define IMGUTIL_HDR_BUF_SIZE    0x100000
#define MTD_NAME_IMAGE          "image"
#define MTD_NAME_IMAGE_UPDATE   "image_update"

typedef enum
{
    IMGUTIL_STATE_IDLE = 0,
    IMGUTIL_STATE_HDR,
    IMGUTIL_STATE_IMG,
    IMGUTIL_STATE_NO_IMG,
    IMGUTIL_STATE_ERR
} imgutil_upgrade_state_e;

/*
 * Bundled image header information related to upgrade
 * (parsed, not the original header):
 *   - chip_family ID
 *   - board id (specific board, or any)
 *   - image size
 *   - image flags (compressed, etc.)
 *     Suggest to add:
 *   - image crc value
 *   - image version
 *   - image format (BCM, FLASH, CFG)
 *   - flash type (NOR, NAND)
 */
#define IMGHDR_CHIPID_LEN       0x8
#define IMGHDR_BOARDID_LEN      0x10
#define IMGHDR_VERSION_LEN      0x20

typedef struct
{
    UINT8 chipId[IMGHDR_CHIPID_LEN];
    UINT8 boardId[IMGHDR_BOARDID_LEN];
    UINT8 version[IMGHDR_VERSION_LEN];
    UINT32 imgSize;
    UINT32 flags;
    UINT32 offSet;
    UINT32 crc;
    CmsImageFormat format;
    UINT32 flashType;
} imgutil_imghdr_info_t;

/* IMGUTIL context. */
typedef struct
{
    /* FLASH type: NAND/NOR. */
    UINT32 flashType;
    UINT32 flashSize;
    UINT32 eraseSize;

    /*
     * imgHdr - header for the desired image.
     */
    imgutil_imghdr_info_t imgHdrInfo;

    /* Client inputs. */
    UINT32 maxBufSize;
    UINT32 options;
    IMGUTIL_VALIDATE_IMG_FUNC clientValidateFuncP;
    IMGUTIL_WRITE_IMG_FUNC clientFlashFuncP;
    IMGUTIL_CAL_CRC32_FUNC calCrc32FuncP;
    void *clientCtxP;

    /*
     * Run time upgrade info:
     * hdrBufP - pointer to the image header buffer. After the header of the
     *   expected image is parsed, the header is copied to imgBufP, and
     *   hdrBufP is not used any more.
     * hdrBufSize - allocated buffer size for hdrBufP.
     * imgBufP - pointer to the whole image to be flashed. not used for
     *   the incremental flashing case.
     * imgBufSize - allocated buffer size for imgBufP.
     * usrBytes - accumulated copied bytes from _write().
     * accImgSize - accumulated image size from _write(), for both whole and
     *  incremental cases. 
     * crc - whole image crc.
     * imgStartP - starting point of the image to be flashed.
     */
    imgutil_upgrade_state_e upgradeState;
    UINT8 *hdrBufP;
    UINT32 hdrBufSize;
    UINT8 *imgBufP;
    UINT32 imgBufSize;
    UINT32 usrBytes;
    UINT32 accImgSize;
    UINT32 crc;
    UINT8 *imgStartP;
    UINT8 *currP;
    UINT8 *endP;
    IMGIF_HANDLE imgifHandle;

    /*
     * Software image info:
     * imgFormat - parsed image format (not from header).
     * imgInfoBi - built-in image information (not from header).
     * imgInfoEx - client-provided image information.
     */
    UINT32 imgFormat;
    imgutil_img_info_t imgInfoBi;
    imgutil_img_info_t imgInfoEx;
    UINT8 pending_version_info;
} imgutil_ctx_t;

#define getCtx() (&imgutilCtx)
#define getCtxByHandle(h) ((imgutil_ctx_t*)h)
#define copyDataToBucket(ctxP, usrP, copyLen) \
{ \
    memcpy(ctxP->currP, usrP, copyLen); \
    ctxP->currP += copyLen; \
    ctxP->accImgSize += copyLen; \
    ctxP->usrBytes += copyLen; \
}

#if defined(CC_IMGUTIL_DEBUG)
#define imgutil_debug(fmt, arg...) \
  printf("%s.%u: " fmt "\n", __FUNCTION__, __LINE__, ##arg)
#define DUMPIMGUTILCTX(cxtP) dumpImgutilCtx(ctxP)
#else
#define imgutil_debug(fmt, arg...)
#define DUMPIMGUTILCTX(cxtP)
#endif

#define imgutil_error(fmt, arg...) \
  printf("ERROR[%s.%u]: " fmt "\n", __FUNCTION__, __LINE__, ##arg)

#define imgutil_info(fmt, arg...) \
  printf("%s.%u: " fmt "\n", __FUNCTION__, __LINE__, ##arg)

/* ---- Private Function Prototypes --------------------------------------- */

static imgutil_ret_e hdrBufInit(imgutil_ctx_t *ctxP);
static imgutil_ret_e hdrBufClean(imgutil_ctx_t *ctxP);
static imgutil_ret_e imgutil_ctx_clean(imgutil_ctx_t *ctxP);

#if defined(CC_IMGUTIL_DEBUG)
static void dumpImgutilCtx(imgutil_ctx_t *ctxP);
#endif
static UINT32 getFlashType(void);
static UBOOL8 hasEnoughDataToProcImgHdr(UINT32 bufSize);
static void parseImgHdr(imgutil_ctx_t *ctxP);
static imgutil_ret_e procSingleImgHdr(imgutil_ctx_t *ctxP);
static int validateAndFlashConfigFile(imgutil_ctx_t *ctxP);
static imgutil_ret_e validateImageWithExtInfo(imgutil_ctx_t *ctxP,
  imgutil_img_info_t *imgInfoInP);
static void imgInfoConvert(imgutil_img_info_t *imgUtilInfoP,
  imgif_img_info_t *imgIfInfoP);

/* ---- Public Variables -------------------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

static imgutil_ctx_t imgutilCtx;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  img_util_get_incflash_mode
*  PURPOSE:   Check whether incremental flashing is supported and enabled.
*  PARAMETERS:
*      None.
*  RETURNS:
*      TRUE - supported and enabled. FALSE - else.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 img_util_get_incflash_mode(void)
{
    return imgif_get_enable_mode();
}

/*****************************************************************************
*  FUNCTION:  img_util_get_flash_info
*  PURPOSE:   Obtain flash info.
*  PARAMETERS:
       h (IN) - IMGIF context pointer.
       flashInfoP (OUT) - flash info pointer.
*  RETURNS:
*      0 - successful operation.
*      < 0 - failed operation.
*  NOTES:
*      This function may be invoked at any time after img_util_open().
*****************************************************************************/
int img_util_get_flash_info(IMGUTIL_HANDLE h, imgutil_flash_info_t *flashInfoP)
{
    imgutil_ctx_t *ctxP;

    ctxP = getCtxByHandle(h);
    if ((ctxP != NULL) && (flashInfoP != NULL))
    {
        flashInfoP->flashType = ctxP->flashType;
        flashInfoP->flashSize = ctxP->flashSize;
        flashInfoP->eraseSize = ctxP->eraseSize;
        return 0;
    }

    return -1;
}

/*****************************************************************************
*  FUNCTION:  img_util_open
*  PURPOSE:   Initialize flash write context.
*  PARAMETERS:
*      openParmsP (IN) - pointer to the open parameters.
*  RETURNS:
*      Pointer to the flash write context - successful operation.
*      NULL - failed operation, for example, another software upgrade already
*             in progress.
*  NOTES:
*      During open(), if maxBufSize is 0 for the whole flashing case,
*      attempt to malloc() maximum possible size. If not successful retry
*      with smaller sizes.
*****************************************************************************/
IMGUTIL_HANDLE img_util_open(imgutil_open_parms_t *openParmsP)
{
    imgutil_ctx_t *ctxP = NULL;
    imgutil_ret_e ret;

    if (openParmsP == NULL)
    {
        imgutil_error("Invalid params");
        return IMGUTIL_HANDLE_INVALID;
    }
    
    imgutil_debug("Enter, maxBufSize=%d, options=%d",
      openParmsP->maxBufSize, openParmsP->options);

    ctxP = getCtx();
    memset(ctxP, 0x0, sizeof(imgutil_ctx_t));

    /* Check if incremental flashing is enabled */
    if ( imgif_get_enable_mode() )
    {
        /* Retrieve flashInfo from imgif api */
        imgif_flash_info_t flashInfo;
        if( imgif_get_flash_info(&flashInfo) == 0 )
        {
            ctxP->flashType = flashInfo.flashType;
            ctxP->flashSize = flashInfo.flashSize;
            ctxP->eraseSize = flashInfo.eraseSize;
        }
        else
        {
            imgutil_error("Cant retrieve flashinfo from imgif!");
            return IMGUTIL_HANDLE_INVALID;
        }
    }
    else
    {
        ctxP->flashSize = bcmImg_getImageFlashSize();
        ctxP->flashType = getFlashType();
    }

    /* Reject the request if the estimated image size does not fit. */
    if ((openParmsP->maxBufSize != 0) && (openParmsP->maxBufSize > ctxP->flashSize))
    {
        imgutil_error("Image size %d does not fit flash size %d.",
          openParmsP->maxBufSize, ctxP->flashSize);
        return IMGUTIL_HANDLE_INVALID;
    }


    ret = hdrBufInit(ctxP);
    if (ret != IMGUTIL_PROC_OK)
    {
        imgutil_error("hdrBufInit() failed.");
        return IMGUTIL_HANDLE_INVALID;
    }


    ctxP->imgStartP = ctxP->hdrBufP;
    ctxP->currP = ctxP->hdrBufP;
    ctxP->endP = ctxP->hdrBufP + ctxP->hdrBufSize;

    ctxP->maxBufSize = openParmsP->maxBufSize;
    ctxP->options = openParmsP->options;
    ctxP->calCrc32FuncP = openParmsP->calCrc32Func;
    ctxP->clientValidateFuncP = openParmsP->clientValidateFuncP;
    ctxP->clientFlashFuncP = openParmsP->clientFlashFuncP;
    ctxP->clientCtxP = openParmsP->clientCtxP;
    if (openParmsP->calStdCrcB == TRUE)
    {
        ctxP->calCrc32FuncP = genUtl_getCrc32Staged;
    }

    if (ctxP->calCrc32FuncP != NULL)
    {
        ctxP->calCrc32FuncP(0, &ctxP->crc, NULL, 0);
    }

    ctxP->upgradeState = IMGUTIL_STATE_HDR;

    DUMPIMGUTILCTX(ctxP);

    return (IMGUTIL_HANDLE)ctxP;
}

/*****************************************************************************
*  FUNCTION:  img_util_write
*  PURPOSE:   Write image block to IMGUTIL.
*  PARAMETERS:
*      h (IN) - IMGUTIL context pointer.
*      dataP (IN) - image block data pointer.
*      len (IN) - image block size.
*  RETURNS:
*      >=0 - number of bytes written.
*      < 0 - failed operation.
*  NOTES:
*      None.
*****************************************************************************/
int img_util_write(IMGUTIL_HANDLE h, UINT8 *dataP, int len)
{
    imgutil_ctx_t *ctxP;
    int remainLen = 0;
    int copyLen = 0;
    int newLen = len;
    int writeBytes = 0;
    UINT8 *usrP = NULL;
    int offset = 0;
    imgutil_ret_e ret;

    imgutil_debug("Enter, len=%d.", len);

    if ((h == NULL) || (dataP == NULL))
    {
        imgutil_error("Invalid params");
        return -1;
    }

    ctxP = getCtxByHandle(h);

    DUMPIMGUTILCTX(ctxP);

    if (ctxP->calCrc32FuncP != NULL)
    {
        ctxP->calCrc32FuncP(1, &ctxP->crc, dataP, len);
    }

    remainLen = newLen;

    /* Incremental flashing. */
    if ((ctxP->upgradeState == IMGUTIL_STATE_IMG) &&
      (ctxP->imgifHandle != NULL))
    {
        writeBytes = imgif_write(ctxP->imgifHandle, dataP, newLen);
        if ((writeBytes < 0) || (writeBytes != newLen))
        {
            imgutil_error("imgif_write() failed, towrite=%d, written=%d",
                          newLen, writeBytes);
        }
        else
        {
            ctxP->accImgSize += newLen;
            ctxP->usrBytes += newLen;
        }

        return (writeBytes + offset);
    }

    usrP = dataP;
    do
    {
        copyLen = ((ctxP->currP + remainLen) > ctxP->endP) ?
          (ctxP->endP - ctxP->currP) : remainLen;
        imgutil_debug("Copy from user, usrP=%p, copyLen=%d.", usrP, copyLen);
        if (copyLen == 0)
        {
            break;
        }

        /* Either a header buffer or an image buffer. */
        copyDataToBucket(ctxP, usrP, copyLen);

        usrP += copyLen;
        remainLen -= copyLen;
        writeBytes += copyLen;

        if ((ctxP->upgradeState == IMGUTIL_STATE_HDR) &&
          (hasEnoughDataToProcImgHdr(ctxP->accImgSize) == TRUE))
        {
            parseImgHdr(ctxP);
            ret = procSingleImgHdr(ctxP);
            if (ret != IMGUTIL_PROC_OK)
            {
                /* Abort. */
                writeBytes = -1;
                break;
            }
        }

        DUMPIMGUTILCTX(ctxP);

    } while (remainLen > 0);

    if (writeBytes != newLen)
    {
        imgutil_error("Error, len=%d, written=%d", newLen, writeBytes);
        return -1;
    }

    imgutil_debug("Exit, len=%d, written=%d", len, writeBytes + offset);

    DUMPIMGUTILCTX(ctxP);

    return (writeBytes + offset);
}

/*****************************************************************************
*  FUNCTION:  img_util_close
*  PURPOSE:   Close IMGUTIL context in successful condition.
*  PARAMETERS:
*      h (IN) - IMGUTIL context pointer.
*      imgInfoInP (IN) - image info obtained externally. The client protocol
*        may provide additional image integrity (size, CRC) information at
*        the end of the upgrade.
*      imgInfoOutP (OUT) - info (e.g. version) obtained from the image,
*        either from the bundle header or from the image itself. A client
*        may need the information.
*  RETURNS:
*      0 - successful operation.
*      < 0 - failed operation.
*  NOTES:
*      The client should provide callback functions for the configuration
*      file validation and upgrade, which are tightly coupled with CMS.
*
*      The flashing time for a whole image can be long (> 10s). Certain
*      client protocol specification (e.g. OMCI) expects timely responses
*      from the client agent during the flashing operation. To avoid the
*      blocking condition, the client may choose to invoke this API from a
*      different thread.
*****************************************************************************/
int img_util_close(IMGUTIL_HANDLE h, imgutil_img_info_t *imgInfoInP,
  imgutil_img_info_t *imgInfoOutP)
{
    imgutil_ctx_t *ctxP;
    imgutil_ret_e ret = IMGUTIL_PROC_OK;
    int rc = -1;

    if (h == NULL)
    {
        imgutil_error("Invalid params");
        return -1;
    }

    imgutil_debug("Enter, imgInfoInP=%p, imgInfoOutP=%p",
      imgInfoInP, imgInfoOutP);

    ctxP = getCtxByHandle(h);

    DUMPIMGUTILCTX(ctxP);

    if (ctxP->upgradeState == IMGUTIL_STATE_NO_IMG)
        goto close_exit;

    if (ctxP->upgradeState != IMGUTIL_STATE_IMG)
    {
        imgutil_error("Invalid state");
        goto close_exit;
    }

    if (ctxP->calCrc32FuncP != NULL)
    {
        ctxP->calCrc32FuncP(2, &ctxP->crc, NULL, 0);
    }

    if (imgInfoInP != NULL)
    {
        ret = validateImageWithExtInfo(ctxP, imgInfoInP);
        if (ret != IMGUTIL_PROC_OK)
        {
            imgutil_error("validateImageWithExtInfo() failed");
            goto close_exit;
        }
    }

    if (ctxP->imgFormat == CMS_IMAGE_FORMAT_XML_CFG)
    {
	/* Config File */
        if ((ctxP->clientValidateFuncP == NULL) ||
          (ctxP->clientFlashFuncP == NULL))
        {
            imgutil_error("Invalid client function for config file");
            goto close_exit;
        }

        rc = validateAndFlashConfigFile(ctxP);
    }
    else
    {
        /* Incrementatl flashing. */
        rc = imgif_close(ctxP->imgifHandle, 0);
    }

    if ((rc >= 0) && (imgInfoOutP != NULL))
    {
        imgInfoOutP->bitmask = IMG_INFO_BITMASK_SIZE;
        imgInfoOutP->size = ctxP->usrBytes;
    }

    /* dump out version info now that upgrade is complete */
    if ( ctxP->pending_version_info && imgInfoOutP )
    {
        ctxP->pending_version_info = 0;
        if (devCtl_getImageVersion(getUpgradePartition(), (char*)imgInfoOutP->version,
              IMGUTIL_VERSION_LEN)<0)
	{
	     rc=-1;
	}
    }

close_exit:
    imgutil_ctx_clean(ctxP);

    return rc;
}

/*****************************************************************************
*  FUNCTION:  img_util_abort
*  PURPOSE:   Close IMGUTIL context in error condition.
*  PARAMETERS:
*      h (IN) - IMGUTIL context pointer.
*  RETURNS:
*      0 - successful operation.
*      < 0 - failed operation.
*  NOTES:
*      Client may stop an upgrade at any time, when there is an operator
*      command, protocol failure, or unmatched image size and/or CRC values
*      between IMGUTIL and client.
*****************************************************************************/
int img_util_abort(IMGUTIL_HANDLE h)
{
    imgutil_ctx_t *ctxP;
    int rc = 0;

    imgutil_debug("Enter");

    if (h == NULL)
    {
        imgutil_error("Invalid params");
        return -1;
    }

    ctxP = getCtxByHandle(h);
    DUMPIMGUTILCTX(ctxP);

    if (ctxP->imgifHandle != NULL)
    {
        rc = imgif_close(ctxP->imgifHandle, 1);
    }

    imgutil_ctx_clean(ctxP);
    imgutil_info("rc = %d", rc);

    return rc;
}

/*****************************************************************************
*  FUNCTION:  img_util_get_imginfo
*  PURPOSE:   Get image information from library.
*  PARAMETERS:
*      h (IN) - IMGUTIL context pointer.
*      bitmask (IN) - image info bitmask.
*      imgInfoP (OUT) - image info pointer.
*  RETURNS:
*      0 - successful operation.
*      < 0 - failed operation.
*  NOTES:
*      This function may be invoked right before img_util_close(), after last
*      img_util_write().
*****************************************************************************/
int img_util_get_imginfo(IMGUTIL_HANDLE h, imgutil_info_src_e src,
  UINT32 bitmask, imgutil_img_info_t *imgInfoP)
{
    imgutil_ctx_t *ctxP;
    UINT32 finalCrc;
    int rc = 0;

    imgutil_debug("Enter");

    if ((h == NULL) || (imgInfoP == NULL))
    {
        imgutil_error("Invalid params");
        return -1;
    }

    ctxP = getCtxByHandle(h);
    if (src == IMGINFO_SRC_CALCOMBO)
    {
        if (bitmask & IMGUTIL_IMGINFO_BIT_SIZE)
        {
            imgInfoP->bitmask |= IMGUTIL_IMGINFO_BIT_SIZE;
            imgInfoP->size = ctxP->usrBytes;
        }

        if (bitmask & IMGUTIL_IMGINFO_BIT_CRC)
        {
            if (ctxP->calCrc32FuncP != NULL)
            {
                finalCrc = ctxP->crc;
                ctxP->calCrc32FuncP(2, &finalCrc, NULL, 0);
                imgInfoP->bitmask |= IMGUTIL_IMGINFO_BIT_CRC;
                imgInfoP->crc = finalCrc;
            }
        }
    }
    else if (src == IMGINFO_SRC_BLTIN)
    {
        if (bitmask & IMGUTIL_IMGINFO_BIT_VERSION)
        {
            if( ctxP->upgradeState == IMGUTIL_STATE_IMG )
            {
                /* We are in the middle of an upgrade, the upgrade hasnt finished
                 * yet, and new image has not been committed. Postpone the image
                 * version retrieval until img_util_close is called */
                ctxP->pending_version_info = 1;
            } 
            else 
            {
                ctxP->pending_version_info = 0;
                if (devCtl_getImageVersion(getUpgradePartition(), (char*)imgInfoP->version,
                      IMGUTIL_VERSION_LEN)<0)
		{
		     rc=-1;
		}
            }
        }
    }

   return rc;
}


/* ---- Private Functions ------------------------------------------------- */

/* Allocate a small buffer to store the image header or the whole config. */
static imgutil_ret_e hdrBufInit(imgutil_ctx_t *ctxP)
{
    UINT32 hdrBufSize;
    UINT32 configFlashSize;

    configFlashSize = bcmImg_getConfigFileMaxLen();
    hdrBufSize = (configFlashSize > IMGUTIL_HDR_BUF_SIZE)?
      configFlashSize : IMGUTIL_HDR_BUF_SIZE;

    ctxP->hdrBufP = malloc(hdrBufSize);
    if (ctxP->hdrBufP == NULL)
    {
        imgutil_error("malloc(%d) failed.", hdrBufSize);
        goto init_exit;
    }

    ctxP->hdrBufSize = hdrBufSize;
    return IMGUTIL_PROC_OK;

init_exit:
    ctxP->hdrBufSize = 0;
    return IMGUTIL_PROC_ERR;
}

static imgutil_ret_e hdrBufClean(imgutil_ctx_t *ctxP)
{
    if (ctxP->hdrBufP != NULL)
    {
        free(ctxP->hdrBufP);
        ctxP->hdrBufP = NULL;
    }

    ctxP->hdrBufSize = 0;
    return IMGUTIL_PROC_OK;
}

static imgutil_ret_e imgutil_ctx_clean(imgutil_ctx_t *ctxP)
{
    hdrBufClean(ctxP);

    memset(ctxP, 0x0, sizeof(imgutil_ctx_t));

    DUMPIMGUTILCTX(ctxP);

    return IMGUTIL_PROC_OK;
}

#if defined(CC_IMGUTIL_DEBUG)
static void dumpImgutilCtx(imgutil_ctx_t *ctxP)
{
    printf("--------------------------------------------------------------\n");
    printf("\tFlash:      type=%d, size=%d, eraseSize=%d\n",
      ctxP->flashType, ctxP->flashSize, ctxP->eraseSize);
    printf("\tUser input: maxBufSize=%d, options=%d\n",
      ctxP->maxBufSize, ctxP->options);
    printf("\tBuffer:     hdrBufP=%p, hdrBufSize=%d, imgBufP=%p, imgBufSize=%d\n",
      ctxP->hdrBufP, ctxP->hdrBufSize, ctxP->imgBufP, ctxP->imgBufSize);
    printf("\tPointer:    currP=%p, endP=%p\n", ctxP->currP, ctxP->endP);
    printf("\tUpgrade:    format=%d, state=%d, usrBytes=%d, "
      "accImgSize=%d\n",
      ctxP->imgFormat, ctxP->upgradeState, ctxP->usrBytes,
      ctxP->accImgSize);
    printf("--------------------------------------------------------------\n");
}
#endif

UINT32 getFlashType(void)
{
    unsigned int flags = 0;
    UINT32 flashType = 0;
    int ret;

    ret = getFlashInfo(&flags);
    if (ret >= 0) /* OK */
    {
        flashType = flags;
    }
    else
    {
        imgutil_error("getFlashInfo() failed, ret=%d.", ret);
    }

    return flashType;
}

int validateAndFlashConfigFile(imgutil_ctx_t *ctxP)
{
    int rc = 0;

    imgutil_debug("Enter, bufP=%p, size=%d", ctxP->imgStartP, ctxP->accImgSize);

    /* Config file always in hdrBufP. */
    // Typically, this function points to cmsImg_ConfigFileValidate, which 
    // returns a CmsImageFormat enum defined in bcm_imgutil_def.h.  Note that
    // CMS_IMAGE_FORMAT_INVALID is 0.
    rc = ctxP->clientValidateFuncP(ctxP->imgStartP, ctxP->accImgSize,
                                   ctxP->clientCtxP);
    if (rc == CMS_IMAGE_FORMAT_INVALID)
    {
        imgutil_error("clientValidateFuncP() failed, rc=%d", rc);
        return -1;
    }

    // Typically, this function points to cmsImg_ConfigFileWrite, which 
    // returns 0 on success or -1 on error.
    rc = ctxP->clientFlashFuncP(ctxP->imgStartP, ctxP->accImgSize,
                                ctxP->clientCtxP);
    if (rc != 0)
    {
        imgutil_error("clientFlashFuncP() failed, rc=%d", rc);
        return -1;
    }

    return rc;
}

static UBOOL8 hasEnoughDataToProcImgHdr(UINT32 bufSize)
{
    UBOOL8 enough = FALSE;

    if (bufSize >= CMS_CONFIG_FILE_DETECTION_LENGTH) 
    {
        enough = TRUE;
    }

    return enough;
}


/*
 * This function is used to parse a single image only (standalone single
 * image 
 */
static void parseImgHdr(imgutil_ctx_t *ctxP)
{
    CmsImageFormat imgFormat = CMS_IMAGE_FORMAT_BROADCOM;

    imgutil_debug("Enter, imgStartP=%p, accImgSize=%d",
      ctxP->imgStartP, ctxP->accImgSize);

    imgFormat = bcmImg_parseImgHdr(ctxP->imgStartP, ctxP->accImgSize);
    ctxP->imgFormat = imgFormat;
    ctxP->upgradeState = IMGUTIL_STATE_IMG;

    imgutil_debug("Exit, imgStartP=%p, accImgSize=%d",
      ctxP->imgStartP, ctxP->accImgSize);
}

/*
 * This function is used to process a single image only (standalone single
 * image 
 */
static imgutil_ret_e procSingleImgHdr(imgutil_ctx_t *ctxP)
{
    int byteCount;

    if (ctxP->imgFormat == CMS_IMAGE_FORMAT_XML_CFG)
    {
        /* Do nothing, the hdrBuf is sufficient for XML_CFG. */
        goto proc_exit;
    }

    /* Call incremental flashing API, flush out accumulated buffer. */
    ctxP->imgifHandle = imgif_open(NULL, ctxP->calCrc32FuncP);
    if (ctxP->imgifHandle == NULL)
    {
        imgutil_error("imgif_open() failed.");
        return IMGUTIL_PROC_ERR;
    }

    byteCount = imgif_write(ctxP->imgifHandle, (UINT8*)ctxP->imgStartP,
      ctxP->accImgSize);
    if ((byteCount < 0) || ((UINT32)byteCount != ctxP->accImgSize))
    {
        imgutil_error("imgif_write() failed, towrite=%d, written=%d",
          ctxP->accImgSize, byteCount);
          return IMGUTIL_PROC_ERR;
    }

    /* Header buffer is not needed from this point on. */
    hdrBufClean(ctxP);
    ctxP->currP = NULL;
    ctxP->endP = NULL;
    

proc_exit:
    return IMGUTIL_PROC_OK;
}

imgutil_ret_e validateImageWithExtInfo(imgutil_ctx_t *ctxP,
  imgutil_img_info_t *imgInfoInP)
{
    imgutil_ret_e rc = IMGUTIL_PROC_OK;

    if ((imgInfoInP->bitmask & IMG_INFO_BITMASK_SIZE) &&
      (imgInfoInP->size != ctxP->usrBytes))
    {
        imgutil_error("Unmatched file size values, ext=%d, cal=%d",
          imgInfoInP->size, ctxP->usrBytes);
        rc = IMGUTIL_PROC_ERR;
    }

    if (ctxP->imgifHandle != NULL)
    {
        imgif_img_info_t imgIfInfo;

        memset(&imgIfInfo, 0x0, sizeof(imgIfInfo));
        imgInfoConvert(imgInfoInP, &imgIfInfo);
        imgif_set_image_info(ctxP->imgifHandle, &imgIfInfo);
    }

    return rc;
}

static void imgInfoConvert(imgutil_img_info_t *imgUtilInfoP,
  imgif_img_info_t *imgIfInfoP)
{
    imgIfInfoP->bitmask |= (imgUtilInfoP->bitmask & IMGUTIL_IMGINFO_BIT_SIZE) ?
      IMG_INFO_BITMASK_SIZE : 0;
    imgIfInfoP->bitmask |= (imgUtilInfoP->bitmask & IMGUTIL_IMGINFO_BIT_CRC) ?
      IMG_INFO_BITMASK_CRC : 0;
    imgIfInfoP->size = imgUtilInfoP->size;
    imgIfInfoP->crc = imgUtilInfoP->crc;
}

