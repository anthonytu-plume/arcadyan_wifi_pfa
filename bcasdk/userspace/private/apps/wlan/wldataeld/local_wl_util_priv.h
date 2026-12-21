/***********************************************************************
 *
 *  Copyright (c) 2018  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:standard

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

/*
 * Local Wifi Util
 */

#ifndef __LOCAL_WIFI_UTIL_PRIV__
#define __LOCAL_WIFI_UTIL_PRIV__


#include <wlioctl.h>

#include <stdbool.h>
#include <unistd.h>
#include <time.h>
#include <errno.h>
#include <assert.h>
#include "util.h"

/* #include <local_wl_access.h> */
#include <local_wl_util.h>

#include "wlsysutil.h"

#define BUFLEN_64    64
#define BUFLEN_1024  1024


/* definition for tanslating HT Capabilities */
#define LWU_HT_CAP_40MHZ           0x0002
#define LWU_HT_CAP_SGI_40MHZ       0x0004
#define LWU_HT_CAP_SGI_20MHZ       0x0008
/* HT RX Streams is represented by bits 5 and 4  */
#define LWU_HT_CAP_RX_NSS_1        0x0000
#define LWU_HT_CAP_RX_NSS_2        0x0010
#define LWU_HT_CAP_RX_NSS_3        0x0020
#define LWU_HT_CAP_RX_NSS_4        0x0030
/* HT TX Streams is represented by bits 7 and 6  */
#define LWU_HT_CAP_TX_NSS_1        0x0000
#define LWU_HT_CAP_TX_NSS_2        0x0040
#define LWU_HT_CAP_TX_NSS_3        0x0080
#define LWU_HT_CAP_TX_NSS_4        0x00C0

/* definition for tanslating VHT Capabilities */
/* VHT caps represented by 2 bytes */
/* First byte bits 0 to 3 are reserved. */
#define LWU_VHT_CAP_MU_BEAMFMR     0x0010
#define LWU_VHT_CAP_SU_BEAMFMR     0x0020
#define LWU_VHT_CAP_160MHZ         0x0040
#define LWU_VHT_CAP_8080MHZ        0x0080

/* VHT cap second byte */
#define LWU_VHT_CAP_SGI_160MHZ     0x0001
#define LWU_VHT_CAP_SGI_80MHZ      0x0002
/* VHT RX Streams is represented by bits 4, 3 and 2 */
#define LWU_VHT_CAP_RX_NSS_1       0x0000  /* (4:0 3:0 2:0) */
#define LWU_VHT_CAP_RX_NSS_2       0x0004  /* (4:0 3:0 2:1) */
#define LWU_VHT_CAP_RX_NSS_3       0x0008  /* (4:0 3:1 2:0) */
#define LWU_VHT_CAP_RX_NSS_4       0x000C  /* (4:0 3:1 2:1) */
#define LWU_VHT_CAP_RX_NSS_8       0x001C  /* (4:1 3:1 2:1) */
/* VHT TX Streams is represented by bits 7, 6 and 5 */
#define LWU_VHT_CAP_TX_NSS_1       0x0000  /* (7:0 6:0 5:0) */
#define LWU_VHT_CAP_TX_NSS_2       0x0020  /* (7:0 6:0 5:1) */
#define LWU_VHT_CAP_TX_NSS_3       0x0040  /* (7:0 6:1 5:0) */
#define LWU_VHT_CAP_TX_NSS_4       0x0060  /* (7:0 6:1 5:1) */
#define LWU_VHT_CAP_TX_NSS_8       0x00E0  /* (7:1 6:1 5:1) */

/* definition for tanslating HE Capabilities */
/* HE caps represented by 2 bytes */
/* First byte bits 0 is reserved. */
#define LWU_HE_CAP_DL_OFDMA        0x0002
#define LWU_HE_CAP_UL_OFDMA        0x0004
#define LWU_HE_CAP_DL_MU_OFDMA     0x0008
#define LWU_HE_CAP_UL_MU_OFDMA     0x0010
#define LWU_HE_CAP_UL_MU           0x0020
#define LWU_HE_CAP_MU_BEAMFMR      0x0040
#define LWU_HE_CAP_SU_BEAMFMR      0x0080

/* HE cap second byte */
#define LWU_HE_CAP_160MHZ         0x0001
#define LWU_HE_CAP_8080MHZ        0x0002
/* HE RX Streams is represented by bits 4, 3 and 2 */
#define LWU_HE_CAP_RX_NSS_1       0x0000  /* (4:0 3:0 2:0) */
#define LWU_HE_CAP_RX_NSS_2       0x0004  /* (4:0 3:0 2:1) */
#define LWU_HE_CAP_RX_NSS_3       0x0008  /* (4:0 3:1 2:0) */
#define LWU_HE_CAP_RX_NSS_4       0x000C  /* (4:0 3:1 2:1) */
#define LWU_HE_CAP_RX_NSS_8       0x001C  /* (4:1 3:1 2:1) */
/* HE TX Streams is represented by bits 7, 6 and 5 */
#define LWU_HE_CAP_TX_NSS_1       0x0000  /* (7:0 6:0 5:0) */
#define LWU_HE_CAP_TX_NSS_2       0x0020  /* (7:0 6:0 5:1) */
#define LWU_HE_CAP_TX_NSS_3       0x0040  /* (7:0 6:1 5:0) */
#define LWU_HE_CAP_TX_NSS_4       0x0060  /* (7:0 6:1 5:1) */
#define LWU_HE_CAP_TX_NSS_8       0x00E0  /* (7:1 6:1 5:1) */

/* sync to wlc_txbf.h */
#define TXBF_HE_SU_BFR_CAP	0x04
#define TXBF_HE_MU_BFR_CAP	0x08
#define TXBF_HE_SU_BFE_CAP  0x04
#define TXBF_HE_MU_BFE_CAP  0x08 /* In HE, MUBFE=1 if SUBFE=1 */


/* sync to wlc_pub.h */
#define WL_HE_FEATURES_5G		0x0001
#define WL_HE_FEATURES_2G		0x0002
#define WL_HE_FEATURES_DLOMU		0x0004 /**< HE DL-OFDMA MU */
#define WL_HE_FEATURES_ULOMU		0x0008
#define WL_HE_FEATURES_DLMMU		0x0010 /**< HE DL-MIMO MU */
#define WL_HE_FEATURES_ULMMU		0x0020
#define WL_HE_FEATURES_ULMU_STA		0x0040 /**< HE STA UL-MU */

/* synce to wlc_rate.h */
#define HE_CAP_MAX_MCS_NONE_ALL  0xFFFF

#endif /* __LOCAL_WIFI_UTIL_PRIV__ */
