/*
* <:copyright-BRCM:2013:DUAL/GPL:standard
*
*    Copyright (c) 2013 Broadcom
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
*/

#ifndef _BCM_PON_SHARED_H_
#define _BCM_PON_SHARED_H_

/* Shared between the proprietary bcm_ploam_api.h and the GPL rdpa_gpon.h.
 * Kept in a single GPL header so both can include it without either
 * duplicating the type (which would conflict) or the GPL side pulling in
 * the proprietary header. */
typedef struct
{
    unsigned char reboot_depth;
    unsigned char reboot_image;
    unsigned char onu_state;
    unsigned char flags;
}
PON_REBOOT_PLOAM_FLAGS;

#define BCM_PLOAM_PASSWORD_SIZE_BYTES 36

#endif /* _BCM_PON_SHARED_H_ */
