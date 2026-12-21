/*
 * Copyright (C) 2026, Broadcom.
 *
 *      Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed to you
 * under the terms of the GNU General Public License version 2 (the "GPL"),
 * available at http://www.broadcom.com/licenses/GPLv2.php, with the
 * following added to such license:
 *
 *      As a special exception, the copyright holders of this software give you
 * permission to link this software with independent modules, and to copy and
 * distribute the resulting executable under terms of your choice, provided that
 * you also meet, for each linked independent module, the terms and conditions of
 * the license of that module.  An independent module is a module which is not
 * derived from this software.  The special exception does not apply to any
 * modifications of the software.
 *
 *
 * <<Broadcom-WL-IPTag/Dual:>>
 *
 * + svnvers.py --workspace-base=/auto/bcajenkins/workspace/CommEngine_Dev_Stage_Dorel/opt1/linux/bcmdrivers/broadcom/net/wl/impl113.staging_musl --bsp-patch-support --custom-vers-support --legacy /auto/bcajenkins/workspace/CommEngine_Dev_Stage_Dorel/opt1/linux/bcmdrivers/broadcom/net/wl/impl113.staging_musl/main/src/include/epivers.h
 *
 * FILE-CSTYLED
 *
 */

#ifndef _epivers_h_
#define _epivers_h_

/* TAG=KUDU_REL_27_569_4 */

#define EPI_MAJOR_VERSION	27u

#define EPI_MINOR_VERSION	569u

#define EPI_RC_NUMBER		4u

#define EPI_INCREMENTAL_NUMBER	0u

#define EPI_VERSION		27, 569, 4, 0

#define EPI_VERSION_NUM		0x1b239040u

#define EPI_UNIQUE_NUM		0x1b2390400u

#define EPI_VERSION_DEV		27.569.4

#define EPI_CUSTOM_VERS		""
#if defined __has_include
#if __has_include ("epicustomvers.h")
#include "epicustomvers.h"
#endif
#endif /* EPI_CUSTOM_VERS */

#define EPI_BSP_PATCH		""
#if defined __has_include
#if __has_include ("epibsppatch.h")
#include "epibsppatch.h"
#endif
#endif /* EPI_BSP_PATCH */

/* Driver Version String, ASCII, 32 chars max */
#if defined(WLTEST) && defined(BCMDBG)
#define EPI_VERSION_STR		"27.569.4 (r881022 WLTEST BCMDBG)" EPI_CUSTOM_VERS EPI_BSP_PATCH
#elif defined(WLTEST)
#define EPI_VERSION_STR		"27.569.4 (r881022 WLTEST)" EPI_CUSTOM_VERS EPI_BSP_PATCH
#elif defined(BCMDBG)
#define EPI_VERSION_STR		"27.569.4 (r881022 BCMDBG)" EPI_CUSTOM_VERS EPI_BSP_PATCH
#else
#define EPI_VERSION_STR		"27.569.4 (r881022)" EPI_CUSTOM_VERS EPI_BSP_PATCH
#endif

#endif /* _epivers_h_ */
