/*
   Copyright (c) 2026 Broadcom Limited
   All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:

       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.

    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.

:>
*/
/*
 *  External switch configuration definitions for crossbow2.
 */

#ifndef _BCM_EXTSW_H_
#define _BCM_EXTSW_H_

/* -----------------------------------------------------------------------
 * Select exactly one external-switch tag mode.
 * ----------------------------------------------------------------------- */
#define SWTAG_BRCM  1       /* 4-byte Broadcom proprietary tag */
//#define SWTAG_RTK8  1       /* 8-byte Realtek tag (ethtype 0x8899, proto 4) */
//#define SWTAG_VLAN  1       /* 4-byte 802.1Q VLAN tag */

#if defined(SWTAG_BRCM) || defined(SWTAG_VLAN)
#define EXTSW_TAG_SIZE 4
#elif defined(SWTAG_RTK8)
#define EXTSW_TAG_SIZE 8
#else
#define EXTSW_TAG_SIZE 0
#endif

#endif /* _BCM_EXTSW_H_ */
