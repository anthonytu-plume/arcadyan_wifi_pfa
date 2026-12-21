/***********************************************************************
 *
 *  Copyright (c) 2014 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:omcid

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
*      OMCI PM lib multicast related counter collection.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omci_pm_priv.h"


/* ---- Private Constants and Types --------------------------------------- */

//#define OMCI_PM_TEST_MCAST


/* ---- Macro API definitions --------------------------------------------- */

#define getStatData(portIndex, pmdrvPort, newStatP, baseStatP) \
{ \
    if (omci_pm_isEnetPortOmciMae(portIndex) == TRUE) \
    { \
        newStatP = &multicastStatArray_ETH[portIndex]; \
        baseStatP = &baseStatArray_ETH[portIndex]; \
        pmdrvPort = portIndex; \
    } \
    else if ((omci_pm_isEnetPortVeipMae(portIndex) == TRUE) && \
      omci_pm_getVeipCreatedFlag(portIndex) == TRUE) \
    { \
        newStatP = &multicastStatArray_Veip; \
        baseStatP = &baseStatArray_Veip; \
        pmdrvPort = PORT_VEIP; \
    } \
    else \
    { \
        newStatP = NULL; \
        baseStatP = NULL; \
        pmdrvPort = portIndex; \
    } \
}


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

/*
 * ONU's best effort estimate of "current multicast bandwidth" attribute
 * in "Multicast subscriber monitor" ME.
 * This implementation reads octets. The alternative approach is to read
 * multicastPackets and multiply with the estimated packet size.
 */
static UINT32 baseStatArray_ETH[ETHERNET_PORT_MAX] = {0};
static UINT32 multicastStatArray_ETH[ETHERNET_PORT_MAX] = {0};

/* Current implementation supports single VEIP interface. */
static UINT32 baseStatArray_Veip = 0;
static UINT32 multicastStatArray_Veip = 0;

#ifdef SUPPORT_MOCA
static UINT32 baseStatArray_MoCA[MOCA_PORT_MAX] = {0};
static UINT32 multicastStatArray_MoCA[MOCA_PORT_MAX] = {0};
static UINT32 errArray[MOCA_PORT_MAX] = {0};
#endif /* SUPPORT_MOCA */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  pm_mcast_enet_read
*  PURPOSE:   Read multicast counter from enet driver.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_mcast_enet_read(void)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;
    UINT16 portIndex = 0;
    UINT16 pmdrvPort = 0;
    UBOOL8 veipDone = FALSE;
    BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 localStatArray = {0};
    UINT32 ethLanNum = omci_pm_getEthLanNum();
    UINT32 *newStatP = NULL;
    UINT32 *baseStatP = NULL;

    if (ethLanNum > ETHERNET_PORT_MAX)
    {
        omciLog_error("ethLanNum (%u) exceeds ETHERNET_PORT_MAX (%u), clamping",
          ethLanNum, ETHERNET_PORT_MAX);
        ethLanNum = ETHERNET_PORT_MAX;
    }

    // Loop thru ETHERNET ports.
    for (portIndex = 0; portIndex < ethLanNum; portIndex++)
    {
        getStatData(portIndex, pmdrvPort, newStatP, baseStatP);
        if ((newStatP == NULL) || (baseStatP == NULL))
        {
            continue;
        }

        /* Current implementation supports single VEIP interface. */
        if ((pmdrvPort == PORT_VEIP) && (veipDone == TRUE))
        {
            continue;
        }

        // Get current ETHERNET port counters.
        pmRet = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_ENETDN,
          pmdrvPort, (void*)&localStatArray);
        if (pmRet == OMCI_PM_STATUS_SUCCESS)
        {
            // Calc one-second delta and copy to output rec,
            // accounting for register wrap.
            *newStatP = omci_pm_calcStatDelta(*baseStatP,
              localStatArray.octets) / (WAIT_MULTICAST_TIME / MSECS_PER_SEC);

#ifdef OMCI_PM_TEST_MCAST
            // Output multicast stats.
            omciPrintf("Multicast txOctets: Raw:  %10" PRIu64 "  Base: %10u  Delta: %10u\n",
              localStatArray.octets, *baseStatP, *newStatP);
#endif
            // Set base value for next call.
            *baseStatP = localStatArray.octets;
            omciLog_debug("bcm_omcipm_getCounters, "
              "portIdx=%d, pmdrvPort=%d, delta=%u",
              portIndex, pmdrvPort, *newStatP);
        }
        else
        {
            // Log error.
            omciLog_error("bcm_omcipm_getCounters failed, "
              "portIdx=%d, pmdrvPort=%d, ret=%d",
              portIndex, pmdrvPort, pmRet);
        }

        if ((pmdrvPort == PORT_VEIP) && (veipDone == FALSE))
        {
            veipDone = TRUE;
        }
    }
}

#ifdef SUPPORT_MOCA
/*****************************************************************************
*  FUNCTION:  pm_mcast_moca_read
*  PURPOSE:   Read multicast counter from MoCA driver.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void pm_mcast_moca_read(void)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;
    UINT16 portIndex = 0;
    BCM_OMCI_PM_MOCA_ETHERNET_COUNTER localStatRec = {0};

    // Loop thru MOCA ports.
    for (portIndex = 0; portIndex < MOCA_PORT_MAX; portIndex++)
    {
        // Get current MOCA port counters.
        pmRet = bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_MOCA_ENET,
          portIndex, (void *)&localStatRec);

        // Test for success.
        if (pmRet == OMCI_PM_STATUS_SUCCESS)
        {
            // Calc one-second delta and copy to output rec accounting
            // for register wrap.
            multicastStatArray_MoCA[portIndex] = omci_pm_calcStatDelta(
              baseStatArray_MoCA[portIndex], localStatRec.incomingOctets_low);

            // Set base value for next call.
            baseStatArray_MoCA[portIndex] = localStatRec.incomingOctets_low;
            errArray[portIndex] = 0;
        }
        else
        {
            // avoid flooding msgs by printing the error msg only if
            // it hasn't been reported
            if (errArray[portIndex] == 0)
            {
                // Log error.
                omciLog_error("bcm_omcipm_getCounters failed, "
                  "portIdx=%d, ret=%d", portIndex, pmRet);
                errArray[portIndex] = 1;
            }
        }
    }
}

#endif /* SUPPORT_MOCA */

/*****************************************************************************
*  FUNCTION:  omci_pm_mcast_poll
*  PURPOSE:   Poll multicast counter from driver.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omci_pm_mcast_poll(void)
{
    // Read ETHERNET stats.
    pm_mcast_enet_read();

#ifdef SUPPORT_MOCA
    // Read MOCA stats.
    pm_mcast_moca_read();
#endif // SUPPORT_MOCA
}

/*****************************************************************************
*  FUNCTION:  omci_pm_mcast_get
*  PURPOSE:   Get multicast counter.
*  PARAMETERS:
*      phyId - PPTP UNI type.
*      portId - UNI port OAM index.
*      pCounter - counter data.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS omci_pm_mcast_get(UINT16 phyId, UINT16 portId,
  UINT32 *pCounter)
{
    BCM_OMCI_PM_STATUS pmRet = OMCI_PM_STATUS_SUCCESS;

    switch (phyId)
    {
        case MULTICAST_ENET_ID:
            // Test portId is associated with valid PptpEthernetUni.
            if (omci_pm_isEnetPortOmciMae(portId) == TRUE)
            {
                *pCounter = multicastStatArray_ETH[portId];
            }
            else
            {
                pmRet = OMCI_PM_STATUS_INVALID_ARGUMENTS;
                omciLog_error("omci_pm_mcast_get() failed for invalid "
                  "eth port index %d",
                  portId);
            }
            break;
        case MULTICAST_VEIP_ID:
            *pCounter = multicastStatArray_Veip;
            break;
#ifdef SUPPORT_MOCA
        case MULTICAST_MOCA_ID:
            if (portId < MOCA_PORT_MAX)
            {
                *pCounter = multicastStatArray_MoCA[portId];
            }
            else
            {
                pmRet = OMCI_PM_STATUS_INVALID_ARGUMENTS;
                omciLog_error("omci_pm_mcast_get() failed for invalid "
                  "MoCA port index %d",
                  portId);
            }
            break;
#endif // SUPPORT_MOCA
        default:
            pmRet = OMCI_PM_STATUS_INVALID_ARGUMENTS;
            omciLog_error("omci_pm_mcast_get() failed for invalid "
              "physical port type %d",
              phyId);
            break;
    }

    return pmRet;
}
