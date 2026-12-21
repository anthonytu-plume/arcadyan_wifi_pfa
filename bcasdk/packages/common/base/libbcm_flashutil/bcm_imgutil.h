/****************************************************************************
 *
 *  Copyright (c) 2016  Broadcom
 *  All Rights Reserved
 *
 * <:label-BRCM:2016:DUAL/GPL:standard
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

/* Split from cms_image.h. */

#ifndef _BCM_IMGUTIL_H_
#define _BCM_IMGUTIL_H_

/* ---- Include Files ----------------------------------------------------- */

#include "os_defs.h"
#include "bcm_retcodes.h"
#include "bcm_imgutil_def.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef enum
{
    IMGUTIL_PROC_OK = 0,
    IMGUTIL_PROC_ERR,
    IMGUTIL_PROC_INVALID_IMG,
    IMGUTIL_PROC_NOT_FOUND,
    IMGUTIL_PROC_FOUND,
    IMGUTIL_PROC_MORE_DATA /* Need more data. */
} imgutil_ret_e;


/* ---- Variable Externs -------------------------------------------------- */

/* ---- Function Prototypes ----------------------------------------------- */

UINT8* bcmImg_allocImgBuf(UINT32 maxBufSize, UINT32 *allocBufSizeP);
UINT32 bcmImg_getImageFlashSize(void);
CmsImageFormat bcmImg_parseImgHdr(UINT8 *bufP, UINT32 bufLen);

/** bcmImg_reboot does an immediate hardware reset, which causes a reboot.
 *  Consider using bcmImg_busybox_reboot(), or even better, bcmUtl_loggedBusybox_reboot().
 */
void bcmImg_reboot(void);
void bcmImg_busybox_reboot(void);

UBOOL8 bcmImg_willFitInFlash(UINT32 imageSize);
CmsImageFormat bcmImg_validateImage(const char *imageBuf, UINT32 imageLen);

/** Return max length of a CMS config file.
 *  In most cases, the CMS MGM API's will estimate and dynamically allocate
 *  the appropriate sized buffer, but if an app cannot call the CMS MGM API
 *  because it is not linked with the cms_core lib, it can call this function,
 *  which is slightly less reliable because the value is hard coded.  But still,
 *  1MB should be more than enough (was 256KB).
 */
unsigned int bcmImg_getConfigFileMaxLen(void);

#define CMS_CONFIG_FILE_MAX_LEN     (1024 * 1024)


UBOOL8 bcmImg_MatchChipId( const char *strTagChipId );
UBOOL8 bcmImg_MatchRevId( const char *strTagRevId );

#endif /*_BCM_IMGUTIL_H_*/
