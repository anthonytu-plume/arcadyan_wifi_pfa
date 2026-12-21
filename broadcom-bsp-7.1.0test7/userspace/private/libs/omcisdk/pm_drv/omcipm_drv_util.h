/***********************************************************************
 *
 *  Copyright (c) 2023 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:omcid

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

/*****************************************************************************
*    Description:
*
*      OMCI_PM Driver utility API.
*
*****************************************************************************/

#ifndef _OMCIPM_DRV_UTIL_H_
#define _OMCIPM_DRV_UTIL_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcicust_defs.h"
#include "omcipm_drv_api.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define isExtPmIngress(_c) \
  ((((_c)->portType == OMCI_PM_ETHFRAME_PORTTYPE_GEM) && \
   ((_c)->isDs == TRUE)) || \
   (((_c)->portType == OMCI_PM_ETHFRAME_PORTTYPE_UNI) && \
   ((_c)->isDs == FALSE)))

#define isExtPmPortTypeGem(_t) \
  (((_t) == OMCI_PM_ETHFRAME_PORTTYPE_GEM) ? TRUE : FALSE)

#define isExtPmGemEgress(_c) \
  (((_c)->portType == OMCI_PM_ETHFRAME_PORTTYPE_GEM) && \
   ((_c)->isDs != TRUE))

#define isAnyExtPmFilterSet(_filter) \
  (((_filter)->vid != (UINT16)OMCI_DONT_CARE) || \
   ((_filter)->pbit != (UINT8)OMCI_DONT_CARE))

/* #define CC_OMCIPM_LOG_DEBUG */

#define OMCIPM_LOG_ERROR(fmt, arg...) \
  do \
  { \
    fprintf(stderr, "[ERROR " "%s" "] %-10s, %d:" fmt, \
      OMCIPM_LOG_NAME, __FUNCTION__, __LINE__, ##arg); \
    fflush(stderr); \
  } while (0)

#define pmDrvPrint(...) \
  do \
  { \
    fprintf(stderr, __VA_ARGS__); \
    fflush(stderr); \
  } while (0)

#define pmDrvDumpCmdOutput(_cmd) \
{ \
    char buf[BUFLEN_512] = {0}; \
    FILE *fp = NULL; \
 \
    if ((fp = popen((_cmd), "r")) != NULL) \
    { \
        while (fgets(buf, sizeof(buf), fp) != NULL) \
        { \
            pmDrvPrint("%s", buf); \
        } \
 \
        (void)pclose(fp); \
    } \
}

#if defined(CC_OMCIPM_LOG_DEBUG)
#define OMCIPM_LOG_DEBUG(fmt, arg...)       \
  do \
  { \
    fprintf(stderr, ("[DEBUG " "%s" "] %-10s, %d:" fmt, \
      OMCIPM_LOG_NAME, __FUNCTION__, __LINE__, ##arg); \
    fflush(stderr); \
  } while (0)
#else
#define OMCIPM_LOG_DEBUG(fmt, arg...)
#endif


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

/* fcctl based APIs for egress-direction statistics. */
BCM_OMCI_PM_STATUS createEthFrameExtFilterFc(BCM_OMCI_EXTPM_CTRL *ctlP);
BCM_OMCI_PM_STATUS deleteEthFrameExtFilterFc(BCM_OMCI_EXTPM_CTRL *ctlP);
BCM_OMCI_PM_STATUS getEthFrameExtCountersFc(BCM_OMCI_EXTPM_CTRL *ctlP);

/* RDPA based APIs for ingress-direction statistics. */
BCM_OMCI_PM_STATUS createEthFrameExtFilterRdpa(BCM_OMCI_EXTPM_CTRL *ctlP);
BCM_OMCI_PM_STATUS deleteEthFrameExtFilterRdpa(BCM_OMCI_EXTPM_CTRL *ctlP);
BCM_OMCI_PM_STATUS getEthFrameExtCountersRdpa(BCM_OMCI_EXTPM_CTRL *ctlP);

void bcm_omcipmdebug_dumpInfoFc(void);


#endif /* _OMCIPM_DRV_UTIL_H_ */
