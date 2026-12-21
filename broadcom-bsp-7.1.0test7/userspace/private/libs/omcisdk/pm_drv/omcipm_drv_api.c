/***********************************************************************
 *
 *  Copyright (c) 2007 Broadcom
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
*      The implementation of the Driver counter to OMCI PM counter API
*      library (OMCI PM DRV).
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <dirent.h>
#include <ctype.h>

#include "os_defs.h"
#include "bcmtypes.h"
#include "omcipm_drv_api.h"
#include "omcipm_drv_util.h"
#include "ethswctl_api.h"
#include "sysutil_net.h"
#include "gponctl_api.h"

#include "bcm/bcmswapitypes.h"
#include "bcm/bcmswapistat.h"
#include "bcm_tc.h"


/* ---- Private Constants and Types --------------------------------------- */

/* #define OMCIPM_TEST 1 */

#define SYSFS_CLASS_NET "/sys/class/net/"
#define SYSFS_PATH_MAX  256

typedef struct
{
    UINT64 frames;
    UINT64 bytes;
} TCRULE_HIT_COUNTER;

/*
 * In the BCM OMCI implementation, all upstream rules that may drop frames
 * on a UNI are on chain BCM_TC_CHAIN_ID_OMCI_BASE, this can simplify the
 * dropped counter implementation. In a vendor OMCI implementation, in case
 * upstream frames on a UNI can be dropped at other chains, the following
 * command needs to be adjusted accordingly.
 *
 * Using awk to find "action drop" and sum up non-zero "dropped" counters.
 *   /action drop/: Look for lines that contain "action drop".
 *   getline: Moves to the next line after finding the match.
 *   if ($0 ~ /dropped/): If the next line contains "dropped", proceed.
 */
#define VEIP_US_RX_DROPPED_STAT_CMD \
  "tc -s filter show dev %s chain %d egress 2>/dev/null | awk ' " \
  "BEGIN { sumBytes=0; sumFrames=0; } " \
  "/action drop/ { " \
  "    getline; while($0 !~ /dropped/ && getline) {}; " \
  "    if ($0 ~ /dropped/) { " \
  "        sumBytes += $2; " \
  "        sumFrames += $7; " \
  "    } "\
  " } " \
  " END {print sumBytes \" \" sumFrames; }' "


typedef BCM_OMCI_PM_STATUS (*PM_ENET_FUNC)(UINT16 physPortId, void *Counters);


/* ---- Macro API definitions --------------------------------------------- */

#define IFNAME_DECL(_ifName, _portIdx, _err) \
  char *(_ifName) = bcm_enet_util_get_lan_port_name((_portIdx)); \
  if ((_ifName) == NULL) \
  { \
    OMCIPM_LOG_ERROR("bcm_enet_util_get_lan_port_name() failed, port=%u\n",\
      (_portIdx)); \
    return (_err); \
  }

#define getVeipRxTcDropCounterBaseFrames()  (veipRxTcDropCounterBase.frames)
#define getVeipRxTcDropCounterBaseBytes()   (veipRxTcDropCounterBase.bytes)
#define incVeipRxTcDropCounterBaseFrames(_f)\
  (veipRxTcDropCounterBase.frames += (_f))
#define incVeipRxTcDropCounterBaseBytes(_b) \
  (veipRxTcDropCounterBase.bytes += (_b))


/* ---- Private Function Prototypes --------------------------------------- */

static int getVeipUsDroppedCounters(UINT64 *rxFramesP, UINT64 *rxBytesP);


/* ---- Private Variables ------------------------------------------------- */

static PM_GET_RTP_STATS_CALLBACK omcipmRtpStatsCbFunc = NULL;
static PM_GET_DNS_STATS_CALLBACK omcipmDnsStatsCbFunc = NULL;

/* Refer to bcm_omcipm_rebaseCounters() for details. */
static TCRULE_HIT_COUNTER veipRxTcDropCounterBase = {0, 0};

/* Debug counters. */
static struct emac_stats emac_stat_debug;
static BCM_Ploam_StatCounters ani_stat_debug;
static BCM_Omci_Counters omci_stat_debug;
static BCM_Ploam_GemPortCounters gem_stat_debug;
static BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 ethstat_usgem_debug;
static BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 ethstat_dsgem_debug;
static BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 ethstat_usuni_debug;
static BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 ethstat_dsuni_debug;
static struct SysUtl_IntfStats_s intf_stat_debug;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  fpopen
*  PURPOSE:   Open a file whose path is the concatenation of dir and name.
*  PARAMETERS:
*      dir - file directory.
*      name - file name.
*  RETURNS:
*      FILE pointer.
*  NOTES:
*      None.
*****************************************************************************/
static FILE *fpopen(const char *dir, const char *name)
{
    char path[SYSFS_PATH_MAX] = {0};

    snprintf(path, sizeof(path), "%s/%s", dir, name);
    return fopen(path, "r");
}

/*****************************************************************************
*  FUNCTION:  fetch_uint
*  PURPOSE:   Fetch an unsigned integer attribute out of sysfs.
*  PARAMETERS:
*      dev - file path.
*      name - attribute name.
*  RETURNS:
*      Attribute value.
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 fetch_uint(const char *dev, const char *name)
{
    FILE *f = fpopen(dev, name);
    UINT32 value = 0;

    if (!f)
    {
        OMCIPM_LOG_ERROR("%s: %s\n", dev, strerror(errno));
    }
    else
    {
        if (fscanf(f, "%u", &value) < 1)
        {
            OMCIPM_LOG_ERROR("%s: %s\n", dev, strerror(errno));
        }
        fclose(f);
    }

    return value;
}

/*****************************************************************************
*  FUNCTION:  fetch_uint64
*  PURPOSE:   Fetch an 64-bit integer attribute out of sysfs.
*  PARAMETERS:
*      dev - file path.
*      name - attribute name.
*      value - 64-bit attribute value.
*  RETURNS:
*      0 - success, < 0 otherwise.
*  NOTES:
*      None.
*****************************************************************************/
#ifndef OMCIPM_TEST
static int fetch_uint64(const char *dev, const char *name, UINT64 *value)
{
    FILE *f = fpopen(dev, name);
    int ret = -1;

    if (!f)
    {
        OMCIPM_LOG_ERROR("%s: %s\n", dev, strerror(errno));
    }
    else
    {
        if (fscanf(f, "%" PRIu64, value) < 1)
        {
            OMCIPM_LOG_ERROR("%s: %s\n", dev, strerror(errno));
        }
        else
        {
            ret = 0;
        }
        fclose(f);
    }

    return ret;
}
#endif /* OMCIPM_TEST */

/*****************************************************************************
*  FUNCTION:  bcm_stat_get_emac_wrap
*  PURPOSE:   Wrapper function to collect Ethernet MAC counters.
*  PARAMETERS:
*      portIdx - Ethernet port index.
*      value - pointer to the counter object structure.
*  RETURNS:
*      0 - success, < 0 otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static int bcm_stat_get_emac_wrap(int portIdx, struct emac_stats *value)
{
    int rc = 0;
    char *ifName = bcm_enet_util_get_lan_port_name(portIdx);

    if (ifName == NULL)
    {
        return -1;
    }

    rc = bcm_stat_get_emac_by_name(ifName, value, FALSE);

    return rc;
}

/*****************************************************************************
*  FUNCTION:  bcm_omcipm_registerUsrRtpStatsCb
*  PURPOSE:   Register the callback function for RTP statistics.
*  PARAMETERS:
*      cbFuncP - pointer to the callback function.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void bcm_omcipm_registerUsrRtpStatsCb(PM_GET_RTP_STATS_CALLBACK cbFuncP)
{
    omcipmRtpStatsCbFunc = cbFuncP;
}

/*****************************************************************************
*  FUNCTION:  bcm_omcipm_registerUsrDnsStatsCb
*  PURPOSE:   Register the callback function for DNS statistics.
*  PARAMETERS:
*      cbFuncP - pointer to the callback function.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void bcm_omcipm_registerUsrDnsStatsCb(PM_GET_DNS_STATS_CALLBACK cbFuncP)
{
    omcipmDnsStatsCbFunc = cbFuncP;
}

/*****************************************************************************
*  FUNCTION:  bcm_omcipmdebug_setStat
*  PURPOSE:   Debug function to set debug counters.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void bcm_omcipmdebug_setStat(UINT32 type, UINT32 counter1, UINT32 counter2,
  UINT32 counter3, UINT32 counter4)
{
    switch (type)
    {
        case BCM_OMCI_PM_CLASS_GEM_PORT:
            /* GEM. */
            gem_stat_debug.txFrames += counter1;
            gem_stat_debug.rxFrames += counter2;
            gem_stat_debug.rxBytes += counter3;
            gem_stat_debug.txBytes += counter4;
            break;
        case BCM_OMCI_PM_CLASS_FEC:
        case BCM_OMCI_PM_CLASS_EFEC:
            /* FEC. */
            ani_stat_debug.fecCorrectedBits += counter1;
            ani_stat_debug.fecCorrectedCw += counter2;
            ani_stat_debug.fecUcCw += counter3;
            break;
        case BCM_OMCI_PM_CLASS_XGTC:
        case BCM_OMCI_PM_CLASS_ETC:
            /* XG-TC. */
            ani_stat_debug.psbdHecErr += counter1;
            ani_stat_debug.fsHecErr += counter2;
            ani_stat_debug.gemKeyErr += counter3;
            ani_stat_debug.gemHecErr += counter4;
            break;
        case BCM_OMCI_PM_CLASS_XGDS:
            /* XG-DS. */
            ani_stat_debug.rxPloam += counter1;
            ani_stat_debug.rxRanging += counter2;
            ani_stat_debug.rxDisable += counter3;
            ani_stat_debug.rxSleep += counter4;
            omci_stat_debug.rxBaseLinePackets += counter1;
            omci_stat_debug.rxExtendedPackets += counter2;
            omci_stat_debug.rxMicCrcErrCnt += counter3;
            break;
        case BCM_OMCI_PM_CLASS_XGUS:
            /* XG-US. */
            ani_stat_debug.txPloam += counter1;
            ani_stat_debug.txReg += counter2;
            ani_stat_debug.txKeyRep += counter3;
            break;
        case BCM_OMCI_PM_CLASS_ENETDN:
            /* ETH tx. */
            emac_stat_debug.tx_byte += counter1;
            emac_stat_debug.tx_packet += counter2;
            emac_stat_debug.tx_broadcast_packet += counter2;
            emac_stat_debug.tx_multicast_packet += counter2;
            emac_stat_debug.tx_frame_64 += counter3;
            emac_stat_debug.tx_frame_65_127 += counter3;
            emac_stat_debug.tx_frame_128_255 += counter3;
            emac_stat_debug.tx_frame_256_511 += counter3;
            emac_stat_debug.tx_frame_512_1023 += counter3;
            emac_stat_debug.tx_frame_1024_1518 += counter3;
            emac_stat_debug.tx_error += counter4;
            emac_stat_debug.tx_fcs_error += counter4;
            emac_stat_debug.tx_undersize_frame += counter4;
            emac_stat_debug.tx_oversize_frame += counter4;

            /* VEIP rx. */
            intf_stat_debug.byteRx += counter1;
            intf_stat_debug.packetRx += counter2;
            intf_stat_debug.packetBcastRx += counter3;
            intf_stat_debug.packetMultiRx += counter3;
            intf_stat_debug.packetDropRx += counter4;
            break;
        case BCM_OMCI_PM_CLASS_ENET:
        case BCM_OMCI_PM_CLASS_ENET2:
        case BCM_OMCI_PM_CLASS_ENET3:
        case BCM_OMCI_PM_CLASS_ENETUP:
            /* ETH rx. */
            emac_stat_debug.rx_byte += counter1;
            emac_stat_debug.rx_packet += counter2;
            emac_stat_debug.rx_frame_64 += counter3;
            emac_stat_debug.rx_frame_65_127 += counter3;
            emac_stat_debug.rx_frame_128_255 += counter3;
            emac_stat_debug.rx_alignment_error += counter4;

            /* VEIP tx. */
            intf_stat_debug.byteTx += counter1;
            intf_stat_debug.packetTx += counter2;
            intf_stat_debug.packetBcastTx += counter3;
            intf_stat_debug.packetMultiTx += counter3;
            intf_stat_debug.packetDropTx += counter4;
            break;
        default:
            break;
    }
}

/*****************************************************************************
*  FUNCTION:  bcm_omcipmdebug_setEthStat
*  PURPOSE:   Debug function.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void bcm_omcipmdebug_setEthStat(UINT32 portType, UINT16 portId, UBOOL8 isDs,
  UINT32 counter1, UINT32 counter2, UINT32 counter3, UINT32 counter4)
{
    printf("Enter, portType=%d, portId=%d, isDs=%d, "
      "counter1=%u, counter2=%u, counter3=%u, counter4=%u.\n",
      portType, portId, isDs, counter1, counter2, counter3, counter4);

    if (portType == OMCI_PM_ETHFRAME_PORTTYPE_UNI)
    {
        if (isDs == TRUE)
        {
            ethstat_dsuni_debug.octets += counter1;
            ethstat_dsuni_debug.packets += counter2;
            ethstat_dsuni_debug.broadcastPackets += counter3;
            ethstat_dsuni_debug.multicastPackets += counter4;
        }
        else
        {
            ethstat_usuni_debug.octets += counter1;
            ethstat_usuni_debug.packets += counter2;
            ethstat_usuni_debug.broadcastPackets += counter3;
            ethstat_usuni_debug.multicastPackets += counter4;
        }
    }
    else if (portType == OMCI_PM_ETHFRAME_PORTTYPE_GEM)
    {
        if (isDs == TRUE)
        {
            ethstat_dsgem_debug.octets += counter1;
            ethstat_dsgem_debug.packets += counter2;
            ethstat_dsgem_debug.broadcastPackets += counter3;
            ethstat_dsgem_debug.multicastPackets += counter4;
        }
        else
        {
            ethstat_usgem_debug.octets += counter1;
            ethstat_usgem_debug.packets += counter2;
            ethstat_usgem_debug.broadcastPackets += counter3;
            ethstat_usgem_debug.multicastPackets += counter4;
        }
    }
    else
    {
        OMCIPM_LOG_ERROR("Unsupported portType=%d\n", portType);
    }
}

/*****************************************************************************
*  FUNCTION:  convert32bit
*  PURPOSE:   Accumulate a 64-bit counter with collected 32bit counter.
*  PARAMETERS:
*      baseValue - base 64-bit counter.
*      currentValue - collected 32-bit counter.
*  RETURNS:
*      Accumulated 64-bit counter.
*  NOTES:
*      None.
*****************************************************************************/
static UINT64 convert32bit(UINT64 baseValue, UINT32 currentValue)
{
    UINT64 updatedValue;
    UINT32 baseValLo;
    UINT32 delta;

    baseValLo = (UINT32)(baseValue & 0xFFFFFFFF);
    if (baseValLo > currentValue)
    {
        /* Overflow. */
        delta = ~baseValLo + currentValue + 1;
    }
    else
    {
        delta = currentValue - baseValLo;
    }

    updatedValue = baseValue + (UINT64)delta;

    return updatedValue;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersRTP
*  PURPOSE:   Collect counters associated with an RTP session.
*             Ref: [G.988] 9.9.13 RTP PMHD.
*  PARAMETERS:
*      physPortId - physical port (POTS UNI).
*      countersP - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
#ifdef DMP_X_ITU_ORG_VOICE_1
static BCM_OMCI_PM_STATUS omcipm_getCountersRTP(UINT16 physPortId,
  void *countersP)
{
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;
    PBCM_OMCI_PM_RTP_COUNTER pCounters = (PBCM_OMCI_PM_RTP_COUNTER)countersP;

    memset(pCounters, 0, sizeof(*pCounters));

    if (omcipmRtpStatsCbFunc != NULL)
    {
        sts = omcipmRtpStatsCbFunc(physPortId, pCounters);
    }

    return sts;
}
#endif /* DMP_X_ITU_ORG_VOICE_1 */

/*****************************************************************************
*  FUNCTION:  omcipm_getAllGemPortCounters
*  PURPOSE:   Collect all GEM port counters associated with GPON interface.
*  PARAMETERS:
*      aggCntrsP - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      Be aware of the potential performance impact if the ONU has many
*      active GEM ports.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getAllGemPortCounters(
  BCM_Ploam_GemPortCounters *aggCntrsP)
{
    int ret;
    BCM_Ploam_GemPortCounters gemPort = {0};
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;

    gemPort.reset = 0;
    gemPort.gemPortIndex = BCM_PLOAM_GEM_PORT_IDX_ALL;
    gemPort.gemPortID = BCM_PLOAM_GEM_PORT_ID_UNASSIGNED;

    ret = gponCtl_getGemPortCounters(&gemPort);
#ifdef OMCIPM_TEST
    memcpy(&gemPort, &gem_stat_debug, sizeof(BCM_Ploam_GemPortCounters));
#endif /* OMCIPM_TEST */
    if (ret == 0)
    {
        aggCntrsP->rxBytes = gemPort.rxBytes;
        aggCntrsP->txBytes = gemPort.txBytes;
        aggCntrsP->rxFragments = gemPort.rxFragments;
        aggCntrsP->txFragments = gemPort.txFragments;
        aggCntrsP->txFrames = gemPort.txFrames;
        aggCntrsP->rxFrames = gemPort.rxFrames;
        aggCntrsP->rxDroppedFrames = gemPort.rxDroppedFrames;
        aggCntrsP->txDroppedFrames = gemPort.txDroppedFrames;
        aggCntrsP->rxMcastAcceptedFrames = gemPort.rxMcastAcceptedFrames;
        aggCntrsP->rxMcastDroppedFrames = gemPort.rxMcastDroppedFrames;
    }
    else
    {
        OMCIPM_LOG_ERROR("%s\n", strerror(errno));
        sts = OMCI_PM_STATUS_ERROR;
    }

    return sts;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersGemPort
*  PURPOSE:   Collect counters associated with a GEM port.
*             Ref: [G.988] 9.2.13 GEM port network CTP PMHD.
*  PARAMETERS:
*      physPortId - physical port where counters should be retrieved from.
*      counters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      Also used by [G.988] ME class 267 (obsolete).
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersGemPort(UINT16 physPortId,
  void *counters)
{
    int ret;
    BCM_Ploam_GemPortCounters gemPort = {0};
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;
    PBCM_OMCI_PM_GEM_PORT_COUNTER pCounters =
      (PBCM_OMCI_PM_GEM_PORT_COUNTER)counters;

    memset(pCounters, 0, sizeof(*pCounters));

    gemPort.reset = 0;
    gemPort.gemPortIndex = physPortId;
    gemPort.gemPortID = BCM_PLOAM_GEM_PORT_ID_UNASSIGNED;

    ret = gponCtl_getGemPortCounters(&gemPort);
#ifdef OMCIPM_TEST
    memcpy(&gemPort, &gem_stat_debug, sizeof(BCM_Ploam_GemPortCounters));
#endif /* OMCIPM_TEST */
    if (ret == 0)
    {
        /* Deliver GEM port stats to calling function. */
        pCounters->transmittedGEMFrames = gemPort.txFrames;
        pCounters->receivedGEMFrames = gemPort.rxFrames;
        pCounters->receivedPayloadBytes = gemPort.rxBytes;
        pCounters->transmittedPayloadBytes = gemPort.txBytes;
    }
    else
    {
        OMCIPM_LOG_ERROR("%s\n", strerror(errno));
        sts = OMCI_PM_STATUS_ERROR;
    }

    return sts;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersFec
*  PURPOSE:   Collect FEC counters on a GPON interface.
*             Ref: [G.988] 9.2.9 FEC PMHD.
*  PARAMETERS:
*      counters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersFec(void *counters)
{
    int ret = 0;
    BCM_Ploam_StatCounters ponStat = {0};
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;
    PBCM_OMCI_PM_FEC_COUNTER pCounters = (PBCM_OMCI_PM_FEC_COUNTER)counters;

    memset(pCounters, 0, sizeof(*pCounters));

    ret = gponCtl_getStats(&ponStat);
    if (ret)
    {
        OMCIPM_LOG_ERROR("%s\n", strerror(errno));
        sts = OMCI_PM_STATUS_ERROR;
        goto out;
    }
#ifdef OMCIPM_TEST
    memcpy(&ponStat, &ani_stat_debug, sizeof(BCM_Ploam_StatCounters));
#endif /* OMCIPM_TEST */

    /*
     * In most cases (when error rate is reasonably low) FEC would correct
     * a single bit in the byte, so correctedBytes will be close to
     * fecCorrectedBits.
     */
    pCounters->correctedBytes = ponStat.fecCorrectedBits;
    pCounters->correctedCodeWords = ponStat.fecCorrectedCw;
    pCounters->uncorrectedCodeWords = ponStat.fecUcCw;

    /*
     * Note: since the downstream frame size, frame rate and codeword size are
     * fixed, the value of "Total code words" is fixed in a given time interval.
     * The OMCID application is expected to poll periodically before the counter
     * overflows.
     */
    pCounters->totalCodeWords = ponStat.fecTotalCw;

    /* Not Compliant. Always returns 0. */
    pCounters->fecSeconds = 0;

out:
    return sts;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersEfec
*  PURPOSE:   Collect enhanced FEC counters on a GPON interface.
*             Ref: [G.988] 9.2.22 EFEC PMHD.
*  PARAMETERS:
*      counters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersEfec(void *counters)
{
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;
    PBCM_OMCI_PM_EFEC_COUNTER pCounters = (PBCM_OMCI_PM_EFEC_COUNTER)counters;
    BCM_OMCI_PM_FEC_COUNTER localStat = {0};
    static BCM_OMCI_PM_EFEC_COUNTER prevStat = {0};

    sts = omcipm_getCountersFec(&localStat);
    if (sts == OMCI_PM_STATUS_SUCCESS)
    {
        /* 32bit->64bit counter conversion. */
        #define X(T, A, R, M) \
          if (sizeof(T) == sizeof(UINT64)) \
          { \
            pCounters->M = convert32bit(prevStat.M, localStat.M); \
          } \
          else \
          { \
            pCounters->M = localStat.M; \
          }
          PM_EFEC
        #undef X

        /* Save last-read counters. */
        #define X(T, A, R, M) \
          if (sizeof(T) == sizeof(UINT64)) \
          { \
              prevStat.M = pCounters->M;\
          }
          PM_EFEC
        #undef X
    }

    return sts;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersXgtc
*  PURPOSE:   Collect XGTC counters on a GPON interface.
*             Ref: [G.988] 9.2.15 XG-PON TC PMHD.
*  PARAMETERS:
*      counters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersXgtc(void *counters)
{
    int ret = 0;
    BCM_Ploam_StatCounters ponStat = {0};
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;
    PBCM_OMCI_PM_XGTC_COUNTER pCounters = (PBCM_OMCI_PM_XGTC_COUNTER)counters;
    BCM_Ploam_GemPortCounters aggCntrs = {0};

    memset(pCounters, 0, sizeof(*pCounters));

    ret = gponCtl_getStats(&ponStat);
    if (ret)
    {
        OMCIPM_LOG_ERROR("%s\n", strerror(errno));
        sts = OMCI_PM_STATUS_ERROR;
        goto out;
    }
#ifdef OMCIPM_TEST
    memcpy(&ponStat, &ani_stat_debug, sizeof(BCM_Ploam_StatCounters));
#endif /* OMCIPM_TEST */

    pCounters->psbdHecErrCnt = ponStat.psbdHecErr;
    pCounters->xgtcHecErrCnt = ponStat.fsHecErr;
    pCounters->xgemKeyErr = ponStat.gemKeyErr;
    pCounters->xgemHecErrCnt = ponStat.gemHecErr;

    if (omcipm_getAllGemPortCounters(&aggCntrs) == OMCI_PM_STATUS_SUCCESS)
    {
        pCounters->txXgemFrames = aggCntrs.txFrames;
        pCounters->fragmentXgemFrames = aggCntrs.txFragments;
        pCounters->txBytesInNonIdleXgemFrames = aggCntrs.txBytes;
        pCounters->rxBytesInNonIdleXgemFrames = aggCntrs.rxBytes;
    }
    else
    {
        pCounters->txXgemFrames = 0;
        pCounters->fragmentXgemFrames = 0;
        pCounters->txBytesInNonIdleXgemFrames = 0;
        pCounters->rxBytesInNonIdleXgemFrames = 0;
    }

    /* Not Compliant. Always returns 0. */
    pCounters->unknownProfileCnt = 0;
    pCounters->xgemHecLostWordsCnt = 0;
    pCounters->lodsEventCnt = 0;
    pCounters->lodsEventRestoredCnt = 0;
    pCounters->onuReactivationbyLodsEvents = 0;

out:
    return sts;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersEtc
*  PURPOSE:   Collect ETC counters on a GPON interface.
*             Ref: [G.988] 9.2.23 Enhanced TC PMHD.
*  PARAMETERS:
*      counters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersEtc(void *counters)
{
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;
    PBCM_OMCI_PM_ETC_COUNTER pCounters = (PBCM_OMCI_PM_ETC_COUNTER)counters;
    BCM_OMCI_PM_XGTC_COUNTER localStat = {0};
    static BCM_OMCI_PM_ETC_COUNTER prevStat = {0};

    sts = omcipm_getCountersXgtc(&localStat);
    if (sts == OMCI_PM_STATUS_SUCCESS)
    {
        /* 32bit->64bit counter conversion. */
        #define X(T, A, R, M) \
          if (sizeof(T) == sizeof(UINT64)) \
          { \
            pCounters->M = convert32bit(prevStat.M, localStat.M); \
          } \
          else \
          { \
            pCounters->M = localStat.M; \
          }
          PM_ETC
        #undef X

        /* Save last-read counters. */
        #define X(T, A, R, M) \
          if (sizeof(T) == sizeof(UINT64)) \
          { \
              prevStat.M = pCounters->M;\
          }
          PM_ETC
        #undef X
    }

    return sts;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersXgDs
*  PURPOSE:   Collect XGDS counters on a GPON interface.
*             Ref: [G.988] 9.2.16 XG-PON downstream management PMHD.
*  PARAMETERS:
*      counters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersXgDs(void *counters)
{
    int ret = 0;
    BCM_Ploam_StatCounters ponStat = {0};
    BCM_Omci_Counters omciStat = {0};

    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;
    PBCM_OMCI_PM_XG_DSMGMT_COUNTER pCounters =
      (PBCM_OMCI_PM_XG_DSMGMT_COUNTER)counters;

    memset(pCounters, 0, sizeof(*pCounters));

    ret = gponCtl_getStats(&ponStat);
    if (ret)
    {
        OMCIPM_LOG_ERROR("%s\n", strerror(errno));
        sts = OMCI_PM_STATUS_ERROR;
        goto out;
    }

    ret = gponCtl_getOmciCounters(&omciStat);
    if (ret)
    {
        OMCIPM_LOG_ERROR("%s\n", strerror(errno));
        sts = OMCI_PM_STATUS_ERROR;
        goto out;
    }

#ifdef OMCIPM_TEST
    memcpy(&ponStat, &ani_stat_debug, sizeof(BCM_Ploam_StatCounters));
    memcpy(&omciStat, &omci_stat_debug, sizeof(BCM_Omci_Counters));
#endif /* OMCIPM_TEST */

    pCounters->dsPloamMsgCnt = ponStat.rxPloam;
    pCounters->profileMsgRx = ponStat.rxProfiles;
    pCounters->rangingTimeMsgRx = ponStat.rxRanging;
    pCounters->deactOnuIdMsgRx = ponStat.rxDeactivate;
    pCounters->disableOnuIdMsgRx = ponStat.rxDisable;
    pCounters->reqRegMsgRx = ponStat.rxRegReq;
    pCounters->assignAllocIdMsgRx = ponStat.rxAllocId;
    pCounters->keyCtrlMsgRx = ponStat.rxKeyCntrl;
    pCounters->sleepAllowMsgRx = ponStat.rxSleep;
    pCounters->baseOmciMsgRx = omciStat.rxBaseLinePackets;
    pCounters->extOmciMsgRx = omciStat.rxExtendedPackets;
    pCounters->omciMicErrCnt = omciStat.rxMicCrcErrCnt;
    pCounters->ploamMicErrCnt = ponStat.crcErr;
    pCounters->assignOnuIdMsgRx = ponStat.rxOnuId;

out:
    return sts;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersXgUs
*  PURPOSE:   Collect XGUS counters on a GPON interface.
*             Ref: [G.988] 9.2.17 XG-PON upstream management PMHD.
*  PARAMETERS:
*      counters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersXgUs(void *counters)
{
    int ret = 0;
    BCM_Ploam_StatCounters ponStat = {0};
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;
    PBCM_OMCI_PM_XG_USMGMT_COUNTER pCounters =
      (PBCM_OMCI_PM_XG_USMGMT_COUNTER)counters;

    memset(pCounters, 0, sizeof(*pCounters));

    ret = gponCtl_getStats(&ponStat);
    if (ret)
    {
        OMCIPM_LOG_ERROR("%s\n", strerror(errno));
        sts = OMCI_PM_STATUS_ERROR;
        goto out;
    }
#ifdef OMCIPM_TEST
    memcpy(&ponStat, &ani_stat_debug, sizeof(BCM_Ploam_StatCounters));
#endif /* OMCIPM_TEST */

    pCounters->usPloamMsgCnt = ponStat.txPloam;
    pCounters->regMsgCnt = ponStat.txReg;
    pCounters->keyReportMsgCnt = ponStat.txKeyRep;
    pCounters->ackMsgCnt = ponStat.txAck;

    /* Not Compliant. Always returns 0. */
    pCounters->snOnuMsgCnt = 0;
    pCounters->sleepReqMsgCnt = 0;

out:
    return sts;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersGalEnet
*  PURPOSE:   Collect counters associated with a GEM IWTP, when the GEM layer
*             provides Ethernet service.
*             Ref: [G.988] 9.2.8 GAL Ethernet PMHD.
*  PARAMETERS:
*      physPortId - physical port where counters should be retrieved from.
*      counters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersGalEnet(UINT16 physPortId,
  void *counters)
{
    int ret = 0;
    BCM_Ploam_GemPortCounters gemPort = {0};
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;
    PBCM_OMCI_PM_GAL_ETHERNET_COUNTER pCounters =
      (PBCM_OMCI_PM_GAL_ETHERNET_COUNTER)counters;

    memset(pCounters, 0, sizeof(*pCounters));

    gemPort.reset = 0;
    gemPort.gemPortIndex = physPortId;
    gemPort.gemPortID = BCM_PLOAM_GEM_PORT_ID_UNASSIGNED;

    ret = gponCtl_getGemPortCounters(&gemPort);
    if (ret)
    {
        OMCIPM_LOG_ERROR("%s\n", strerror(errno));
        sts = OMCI_PM_STATUS_ERROR;
        goto out;
    }

    /* Partially Compliant: not count erroneous FCS. */
    pCounters->discardedFrames = gemPort.rxDroppedFrames;
    /* Compliant - Non-standard Counter. */
    pCounters->transmittedFrames = gemPort.txFrames;
    /* Compliant - Non-standard Counter. */
    pCounters->receivedFrames = gemPort.rxFrames;

out:
    return sts;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersEnergy
*  PURPOSE:   Collect energy consumption counters.
*             Ref: [G.988] 9.2.14 Energy consumption PMHD.
*  PARAMETERS:
*      counters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersEnergy(void *counters)
{
    int ret = 0;
    BCM_Ploam_PowerManagementStats pmStat = {.doze_time = 0};
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;
    PBCM_OMCI_PM_ENERGY_COUNTER pCounters =
      (PBCM_OMCI_PM_ENERGY_COUNTER)counters;

    memset(pCounters, 0, sizeof(*pCounters));

    ret = gponCtl_getPowerManagementStats(&pmStat);
    if (ret)
    {
        OMCIPM_LOG_ERROR("%s\n", strerror(errno));
        sts = OMCI_PM_STATUS_ERROR;
        goto out;
    }

    /*
     * The data type in BCM_Ploam_PowerManagementStats is UINT64.
     * OMCI PM interval is 15 minutes. OK to perform direct
     * UINT32 casting here.
     */
    pCounters->dozeTime = (UINT32)pmStat.doze_time;
    pCounters->cyclicSleepTime = (UINT32)pmStat.cs_time;
    pCounters->watchfulSleepTime = (UINT32)pmStat.ws_time;

    /* Not Compliant. Always returns 0. */
    pCounters->energyConsumed = 0;

out:
    OMCIPM_LOG_DEBUG("Exit, sts= %d, \n"
      "dozeTime=%u, cyclicSleepTime=%u, watchfulSleepTime=%u\n",
      sts, pCounters->dozeTime, pCounters->cyclicSleepTime,
      pCounters->watchfulSleepTime);
    return sts;
}

/*****************************************************************************
*  FUNCTION:  getVeipUsDroppedCounters
*  PURPOSE:   Collect upstream dropped counters associated with VEIP.
*  PARAMETERS:
*      rxFramesP - pointer to rxFrames counter.
*      rxBytesP - pointer to rxBytes counter.
*  RETURNS:
*      0 on success, -1 otherwise.
*  NOTES:
*      The VEIP interface is implemented using the Broadcom virtual forwarder
*      driver. Upstream frames from the Gateway domain first pass TC rules
*      (and other rules) in Linux, then arrive on the virtual forwarder driver.
*      In case some frames are dropped by TC rules, those frames are not
*      reflected in the counters collected by the virtual forwarder driver;
*      In other words, unlike a physical Ethernet port, the rxFrames/rxBytes
*      counters from the virtual forwarder driver are for the forwarded
*      frames (including frames forwarded by Runner and Linux), not the actual
*      rxFrames/rxBytes counters received on VEIP.
*      To workaround this limitation, collect the upstream dropped counters
*      from the VEIP interface, then derive rxFrames by adding together
*      with rxFrames from the virtual forwarder driver.
*****************************************************************************/
static int getVeipUsDroppedCounters(UINT64 *rxFramesP, UINT64 *rxBytesP)
{
    char cmd[BUFLEN_512] = {0};
    char line[BUFLEN_512] = {0};
    FILE *fp = NULL;
    UINT64 rxFrames = 0, rxBytes = 0;
    int ret = -1;

    *rxFramesP = 0;
    *rxBytesP = 0;

    /* Construct the command. */
    snprintf(cmd, sizeof(cmd), VEIP_US_RX_DROPPED_STAT_CMD,
      OMCI_VEIP_IF_NAME, BCM_TC_CHAIN_ID_OMCI_BASE);

    fp = popen(cmd, "r");
    if (fp)
    {
        /*
         * Silently ignore fgets() error, as the cmd result may be empty
         * and it is normal.
         */
        if (fgets(line, sizeof(line), fp) != NULL)
        {
            if (sscanf(line, "%" PRIu64 "%" PRIu64, &rxBytes, &rxFrames) == 2)
            {
                *rxFramesP = rxFrames;
                *rxBytesP = rxBytes;
                OMCIPM_LOG_DEBUG("Drop rxFrames=%20" PRIu64 " rxBytes=%20" PRIu64 "\n",
                  rxFrames, rxBytes);
                ret = 0;
            }
            else
            {
                OMCIPM_LOG_ERROR("unexpected awk output: '%s'\n", line);
            }
        }
        else
        {
            /* Empty output from awk means 0 dropped packets. */
            ret = 0;
        }

        pclose(fp);
    }
    else
    {
        OMCIPM_LOG_ERROR("popen() failed, %s\n", strerror(errno));
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  getVeipUsDroppedCountersEx
*  PURPOSE:   Collect upstream dropped counters associated with VEIP,
*             including the saved base counters.
*  PARAMETERS:
*      rxFramesP - pointer to rxFrames counter.
*      rxBytesP - pointer to rxBytes counter.
*  RETURNS:
*      0 on non-zero counters, -1 otherwise.
*  NOTES:
*      Also refer to bcm_omcipm_rebaseCounters().
*****************************************************************************/
static int getVeipUsDroppedCountersEx(UINT64 *rxFramesP, UINT64 *rxBytesP)
{
    UINT64 rxFrames = 0, rxBytes = 0;

    (void)getVeipUsDroppedCounters(&rxFrames, &rxBytes);
    *rxFramesP = rxFrames + getVeipRxTcDropCounterBaseFrames();
    *rxBytesP = rxBytes + getVeipRxTcDropCounterBaseBytes();

    return ((*rxFramesP != 0) || (*rxBytesP != 0)) ? 0 : -1;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersEnet_lan
*  PURPOSE:   Collect counters associated with an Ethernet port.
*  PARAMETERS:
*      physPortId - Ethernet port index.
*      pCounters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersEnet_lan(UINT16 physPortId,
  PBCM_OMCI_PM_ETHERNET_COUNTER pCounters)
{
    bcm_error_t ret = 0;
    struct emac_stats counter = {0};
    struct SysUtl_IntfStats_s s = {0};
    IFNAME_DECL(ifName, physPortId, OMCI_PM_STATUS_ERROR);

    if (sysUtl_getIntfStats(ifName, &s) != 0)
    {
        OMCIPM_LOG_ERROR("sysUtl_getIntfStats(%s) failed\n", ifName);
    }

    ret = bcm_stat_get_emac_wrap(physPortId, &counter);
    if (ret != BCM_E_NONE)
    {
        OMCIPM_LOG_ERROR("bcm_stat_get_emac() failed, port=%d ret=%d\n",
          physPortId, ret);
        return OMCI_PM_STATUS_ERROR;
    }

#ifdef OMCIPM_TEST
    memcpy(&counter, &emac_stat_debug, sizeof(struct emac_stats));
#endif /* OMCIPM_TEST */

    /*
     * FCS errors: counts frames received that failed
     * the frame check sequence (FCS). (4 bytes)
     */
    pCounters->fcsErrors = counter.rx_fcs_error;
    /* Excessive collision counter: counts frames whose transmission
    failed due to excessive collisions. (4 bytes) */
    pCounters->excessiveCollisionCounter = counter.tx_excessive_collision;
    /* Late collision counter: counts the number of times that a collision was
    detected later than 512 bit times into the transmission of a packet. (4 bytes) */
    pCounters->lateCollisionCounter = counter.tx_late_collision;
    /* Frames too long: counts received frames that exceeded the maximum
    permitted frame size. (4 bytes) */
    pCounters->frameTooLongs = counter.rx_oversize_packet;
    /* Buffer overflows on receive: counts the number of times that the receive
    buffer overflowed. (4 bytes) */
    pCounters->bufferOverflowsOnReceive = counter.rx_overflow;
    /* Buffer overflows on transmit: counts the number of times that the transmit
    buffer overflowed. (4 bytes) */
    pCounters->bufferOverflowsOnTransmit = s.packetDropTx;
    /* Single collision frame counter: counts successfully transmitted frames whose
    transmission was delayed by exactly one collision. (4 bytes) */
    pCounters->singleCollisionFrameCounter = counter.tx_single_collision;
    /* Multiple collisions frame counter: counts successfully transmitted frames
    whose transmission was delayed by more than one collision. (4 bytes) */
    pCounters->multipleCollisionsFrameCounter = counter.tx_multiple_collision;
    /* SQE counter: counts the number of times that the SQE test error message
    was generated. (4 bytes) */
    pCounters->sqeCounter = counter.rx_fcs_error;
    /* Deferred transmission counter: counts frames whose first transmission
    attempt was delayed because the medium was busy. (4 bytes) */
    pCounters->deferredTransmissionCounter = counter.tx_deferral_packet;
    /* Internal MAC transmit error counter */
    pCounters->internalMacTransmitErrorCounter = counter.tx_error;
    /* Carrier sense error counter: counts the number of times that carrier sense
    was lost or never asserted when attempting to transmit a frame. (4 bytes)*/
    pCounters->carrierSenseErrorCounter = counter.rx_carrier_sense_error;
    /* Alignment error counter: counts received frames that were not an integral
    number of octets in length and did not pass the FCS check. (4 bytes) */
    pCounters->alignmentErrorCounter = counter.rx_alignment_error;
    /* Internal MAC receive error counter: Not supported */
    pCounters->internalMacReceiveErrorCounter = 0;

    return OMCI_PM_STATUS_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersEnet_veip
*  PURPOSE:   Collect counters associated with an Ethernet port.
*  PARAMETERS:
*      physPortId - Ethernet port index.
*      pCounters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersEnet_veip(UINT16 physPortId
  __attribute__((unused)), PBCM_OMCI_PM_ETHERNET_COUNTER pCounters)
{
    DIR *dir;
    char path[SYSFS_PATH_MAX] = {0};

    snprintf(path, sizeof(path), SYSFS_CLASS_NET "%s/statistics",
      OMCI_VEIP_IF_NAME);

    dir = opendir(path);
    if (dir == NULL)
    {
        OMCIPM_LOG_ERROR("path '%s' is not a directory\n", path);
        return OMCI_PM_STATUS_ERROR;
    }

    pCounters->excessiveCollisionCounter = fetch_uint(path, "collisions");
    pCounters->lateCollisionCounter = fetch_uint(path, "tx_window_errors");
    pCounters->bufferOverflowsOnReceive = fetch_uint(path, "tx_dropped");
    pCounters->bufferOverflowsOnTransmit = fetch_uint(path, "rx_dropped") +
      fetch_uint(path, "rx_missed_errors");
    pCounters->sqeCounter = fetch_uint(path, "tx_heartbeat_errors");
    pCounters->internalMacTransmitErrorCounter = fetch_uint(path, "tx_errors");
    (void)closedir(dir);

    return OMCI_PM_STATUS_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersEnet
*  PURPOSE:   Collect counters associated with an Ethernet port.
*  PARAMETERS:
*      physPortId - Ethernet port index.
*      pCounters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersEnet(UINT16 physPortId,
  PBCM_OMCI_PM_ETHERNET_COUNTER pCounters)
{
    PM_ENET_FUNC func = NULL;

    memset(pCounters, 0, sizeof(BCM_OMCI_PM_ETHERNET_COUNTER));

    if (physPortId == PORT_VEIP)
        func = (PM_ENET_FUNC)omcipm_getCountersEnet_veip;
    else
        func = (PM_ENET_FUNC)omcipm_getCountersEnet_lan;

    return func(physPortId, pCounters);
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersEnet2_lan
*  PURPOSE:   Collect counters associated with an Ethernet port.
*  PARAMETERS:
*      physPortId - Ethernet port index.
*      pCounters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersEnet2_lan(UINT16 physPortId
  __attribute__((unused)), PBCM_OMCI_PM_ETHERNET_2_COUNTER pCounters)
{
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;

    /* Not Compliant. Always returns 0 since ONU is in bridge mode only. */
    pCounters->pppoeFilterFrameCounter = 0;

    return sts;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersEnet2_veip
*  PURPOSE:   Collect counters associated with an Ethernet port.
*  PARAMETERS:
*      physPortId - Ethernet port index.
*      pCounters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersEnet2_veip(UINT16 physPortId
  __attribute__((unused)), PBCM_OMCI_PM_ETHERNET_2_COUNTER pCounters)
{
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;

    /* Not Compliant. Always returns 0 since ONU is in bridge mode only. */
    pCounters->pppoeFilterFrameCounter = 0;

    return sts;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersEnet2
*  PURPOSE:   Collect counters associated with an Ethernet port.
*  PARAMETERS:
*      physPortId - Ethernet port index.
*      pCounters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersEnet2(UINT16 physPortId,
  PBCM_OMCI_PM_ETHERNET_2_COUNTER pCounters)
{
    PM_ENET_FUNC func = NULL;

    memset(pCounters, 0, sizeof(BCM_OMCI_PM_ETHERNET_2_COUNTER));

    if (physPortId == PORT_VEIP)
        func = (PM_ENET_FUNC)omcipm_getCountersEnet2_veip;
    else
        func = (PM_ENET_FUNC)omcipm_getCountersEnet2_lan;

    return func(physPortId, pCounters);
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersEnet3_lan
*  PURPOSE:   Collect counters associated with an Ethernet port.
*  PARAMETERS:
*      physPortId - Ethernet port index.
*      pCounters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersEnet3_lan(UINT16 physPortId,
  PBCM_OMCI_PM_ETHERNET_3_COUNTER pCounters)
{
    bcm_error_t ret = 0;
    struct emac_stats emac_stat = {0};
    struct SysUtl_IntfStats_s s = {0};
    IFNAME_DECL(ifName, physPortId, OMCI_PM_STATUS_ERROR);

    if (sysUtl_getIntfStats(ifName, &s) != 0)
    {
        OMCIPM_LOG_ERROR("sysUtl_getIntfStats(%s) failed\n", ifName);
    }

    /*
     * Drop events: The total number of events in which packets were dropped
     * due to lack of resources. (4 bytes)
     */
    pCounters->dropEvents = s.packetDropTx;

    ret = bcm_stat_get_emac_wrap(physPortId, &emac_stat);
    if (ret != BCM_E_NONE)
    {
        OMCIPM_LOG_ERROR("bcm_stat_get_emac() failed, port=%d ret=%d\n",
          physPortId, ret);
        return OMCI_PM_STATUS_ERROR;
    }

#ifdef OMCIPM_TEST
    memcpy(&emac_stat, &emac_stat_debug, sizeof(struct emac_stats));
#endif /* OMCIPM_TEST */

    /* Octets: The total number of octets received from the CPE (4 bytes) */
    pCounters->octets = emac_stat.rx_byte;
    /* Packets: The total number of packets received (4 bytes) */
    pCounters->packets = emac_stat.rx_packet;
    /* Broadcast packets: The total number of received good packets directed to the
    broadcast address. (4 bytes)*/
    pCounters->broadcastPackets = emac_stat.rx_broadcast_packet;
    /* Multicast packets: The total number of received good packets directed to
    a multicast address. (4 bytes)*/
    pCounters->multicastPackets = emac_stat.rx_multicast_packet;
    /* Undersize packets: The total number of packets received that were less than 64 octets long
    but were otherwise well formed (4 bytes)*/
    pCounters->undersizePackets = emac_stat.rx_undersize_packet;
    /* Fragments: The total number of packets received that were less than 64 octets long,
    and had either a bad frame check sequence (FCS) with an integral number of octets (FCS error)
    or a bad FCS with a non-integral number of octets (alignment error). (4 bytes) */
    pCounters->fragments = emac_stat.rx_fragments;
    /* Jabbers: The total number of packets received that were longer than 1518 octets,
    and had either a bad frame check sequence (FCS) with an integral number of octets (FCS error)
    or a bad FCS with a non-integral number of octets (alignment error). (4 bytes) */
    pCounters->jabbers = emac_stat.rx_jabber;
    /* Rx Packets 64 octets */
    pCounters->packets64Octets = emac_stat.rx_frame_64;
    /* Rx Packets 65 to 127 octets */
    pCounters->packets127Octets = emac_stat.rx_frame_65_127;
    /* Rx Packets 128 to 255 octets */
    pCounters->packets255Octets = emac_stat.rx_frame_128_255;
    /* Rx Packets 256 to 511 octets */
    pCounters->packets511Octets = emac_stat.rx_frame_256_511;
    /* Rx Packets 512 to 1023 octets */
    pCounters->packets1023Octets = emac_stat.rx_frame_512_1023;
    /* Rx Packets 1024 to 1518 octets */
    pCounters->packets1518Octets = emac_stat.rx_frame_1024_1518;

    return OMCI_PM_STATUS_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersEnet3_veip
*  PURPOSE:   Collect counters associated with an Ethernet port.
*  PARAMETERS:
*      physPortId - Ethernet port index.
*      pCounters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersEnet3_veip(UINT16 physPortId
  __attribute__((unused)), PBCM_OMCI_PM_ETHERNET_3_COUNTER pCounters)
{
    struct SysUtl_IntfStats_s s = {0};
    UINT64 rxFrames = 0, rxBytes = 0;

    if (sysUtl_getIntfStats(OMCI_VEIP_IF_NAME, &s) != 0)
    {
        OMCIPM_LOG_ERROR("sysUtl_getIntfStats(%s) failed\n", OMCI_VEIP_IF_NAME);
    }

    /*
     * Note: upstream rx counters on veip are represented as tx counters
     * in SysUtl_IntfStats_s.
     */
    pCounters->dropEvents = s.packetDropTx;
    pCounters->octets = s.byteTx;
    pCounters->packets = s.packetTx;

    /* Add dropped counters. Refer to getVeipUsDroppedCounters() for details. */
    if (getVeipUsDroppedCountersEx(&rxFrames, &rxBytes) == 0)
    {
        pCounters->octets += rxBytes;
        pCounters->packets += rxFrames;
    }

    pCounters->broadcastPackets = s.packetBcastTx;
    pCounters->multicastPackets = s.packetMultiTx;

    return OMCI_PM_STATUS_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersEnet3
*  PURPOSE:   Collect counters (G.988 Clause 9.5.4, ME class 296) associated
*             with an Ethernet port.
*  PARAMETERS:
*      physPortId - Ethernet port index.
*      pCounters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      The counters are based on the Etherstats group of [IETF RFC 2819].
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersEnet3(UINT16 physPortId,
  PBCM_OMCI_PM_ETHERNET_3_COUNTER pCounters)
{
    PM_ENET_FUNC func = NULL;

    memset(pCounters, 0, sizeof(BCM_OMCI_PM_ETHERNET_3_COUNTER));

    if (physPortId == PORT_VEIP)
        func = (PM_ENET_FUNC)omcipm_getCountersEnet3_veip;
    else
        func = (PM_ENET_FUNC)omcipm_getCountersEnet3_lan;

    return func(physPortId, pCounters);
}

/*****************************************************************************
*  FUNCTION:  getCountersEnetDn_lan
*  PURPOSE:   Collect counters associated with an Ethernet port.
*  PARAMETERS:
*      physPortId - Ethernet port index.
*      pCounters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS getCountersEnetDn_veip(UINT16 physPortId
  __attribute__((unused)), PBCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 pCounters)
{
#ifndef OMCIPM_TEST
    DIR *dir;
    char path[SYSFS_PATH_MAX] = {0};
    UINT64 val;
#endif /* OMCIPM_TEST */
    struct SysUtl_IntfStats_s s = {0};

#ifndef OMCIPM_TEST
    snprintf(path, sizeof(path), SYSFS_CLASS_NET "%s/statistics",
      OMCI_VEIP_IF_NAME);

    dir = opendir(path);
    if (dir == NULL)
    {
        OMCIPM_LOG_ERROR("path '%s' is not a directory\n", path);
        return OMCI_PM_STATUS_ERROR;
    }

    if (fetch_uint64(path, "rx_crc_errors", &val) == 0)
    {
        pCounters->crcErroredPackets = val;
    }
    if (fetch_uint64(path, "rx_frame_errors", &val) == 0)
    {
        pCounters->crcErroredPackets += val;
    }

    if (fetch_uint64(path, "rx_over_errors", &val) == 0)
    {
        pCounters->oversizePackets = val;
    }

    if (fetch_uint64(path, "rx_length_errors", &val) == 0)
    {
        pCounters->undersizePackets = (val >= pCounters->oversizePackets) ?
          (val - pCounters->oversizePackets) : 0;
    }

    (void)closedir(dir);
#endif /* OMCIPM_TEST */

    if (sysUtl_getIntfStats(OMCI_VEIP_IF_NAME, &s) != 0)
    {
        OMCIPM_LOG_ERROR("sysUtl_getIntfStats(%s) failed\n", OMCI_VEIP_IF_NAME);
    }

#ifdef OMCIPM_TEST
    memcpy(&s, &intf_stat_debug, sizeof(s));
#endif /* OMCIPM_TEST */

    /*
     * Note: downstream tx counters on veip are represented as rx counters
     * in SysUtl_IntfStats_s.
     */
    pCounters->dropEvents = s.packetDropRx;
    pCounters->octets = s.byteRx;
    pCounters->packets = s.packetRx;
    pCounters->broadcastPackets = s.packetBcastRx;
    pCounters->multicastPackets = s.packetMultiRx;

    return OMCI_PM_STATUS_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  getCountersEnetDn_lan
*  PURPOSE:   Collect counters associated with an Ethernet port.
*  PARAMETERS:
*      physPortId - Ethernet port index.
*      pCounters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS getCountersEnetDn_lan(UINT16 physPortId,
  PBCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 pCounters)
{
    bcm_error_t rc = 0;
    struct emac_stats emac_stat = {0};
    struct SysUtl_IntfStats_s s = {0};
    IFNAME_DECL(ifName, physPortId, OMCI_PM_STATUS_ERROR);

    if (sysUtl_getIntfStats(ifName, &s) != 0)
    {
        OMCIPM_LOG_ERROR("sysUtl_getIntfStats(%s) failed\n", ifName);
    }

    rc = bcm_stat_get_emac_wrap(physPortId, &emac_stat);
#ifdef OMCIPM_TEST
    memcpy(&emac_stat, &emac_stat_debug, sizeof(struct emac_stats));
#endif /* OMCIPM_TEST */
    if (rc != BCM_E_NONE)
    {
        OMCIPM_LOG_ERROR("bcm_stat_get_emac() failed, port=%d ret=%d\n",
          physPortId, rc);
        return OMCI_PM_STATUS_ERROR;
    }

    pCounters->dropEvents = s.packetDropTx;
    pCounters->octets = emac_stat.tx_byte;
    pCounters->packets = emac_stat.tx_packet;
    pCounters->broadcastPackets = emac_stat.tx_broadcast_packet;
    pCounters->multicastPackets = emac_stat.tx_multicast_packet;
    pCounters->crcErroredPackets = emac_stat.tx_fcs_error;
    pCounters->undersizePackets = emac_stat.tx_undersize_frame;
    pCounters->oversizePackets = emac_stat.tx_oversize_frame;
    pCounters->packets64Octets = emac_stat.tx_frame_64;
    pCounters->packets127Octets = emac_stat.tx_frame_65_127;
    pCounters->packets255Octets = emac_stat.tx_frame_128_255;
    pCounters->packets511Octets = emac_stat.tx_frame_256_511;
    pCounters->packets1023Octets = emac_stat.tx_frame_512_1023;
    pCounters->packets1518Octets = emac_stat.tx_frame_1024_1518;

    return OMCI_PM_STATUS_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersEnetDn
*  PURPOSE:   Collect counters associated with an Ethernet port.
*             Ref: [G.988] 9.3.31 Ethernet frame PMHD downstream.
*  PARAMETERS:
*      physPortId - Ethernet port index.
*      pCounters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      The counters are based on the Etherstats group of [IETF RFC 2819].
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersEnetDn(UINT16 physPortId,
  PBCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 pCounters)
{
    PM_ENET_FUNC func = NULL;

    memset(pCounters, 0, sizeof(BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64));

    if (physPortId == PORT_VEIP)
        func = (PM_ENET_FUNC)getCountersEnetDn_veip;
    else
        func = (PM_ENET_FUNC)getCountersEnetDn_lan;

    return func(physPortId, pCounters);
}

/*****************************************************************************
*  FUNCTION:  getCountersEnetUp_veip
*  PURPOSE:   Collect counters associated with an Ethernet port.
*  PARAMETERS:
*      physPortId - Ethernet port index.
*      pCounters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS getCountersEnetUp_veip(UINT16 physPortId
  __attribute__((unused)), PBCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 pCounters)
{
    struct SysUtl_IntfStats_s s = {0};
    UINT64 rxFrames = 0, rxBytes = 0;

    if (sysUtl_getIntfStats(OMCI_VEIP_IF_NAME, &s) != 0)
    {
        OMCIPM_LOG_ERROR("sysUtl_getIntfStats(%s) failed\n", OMCI_VEIP_IF_NAME);
    }
#ifdef OMCIPM_TEST
    memcpy(&s, &intf_stat_debug, sizeof(s));
#endif /* OMCIPM_TEST */

    /*
     * Note: upstream rx counters on veip are represented as tx counters
     * in SysUtl_IntfStats_s.
     */
    pCounters->dropEvents = s.packetDropTx;
    pCounters->octets = s.byteTx;
    pCounters->packets = s.packetTx;

    /* Add dropped counters. Refer to getVeipUsDroppedCounters() for details. */
    if (getVeipUsDroppedCountersEx(&rxFrames, &rxBytes) == 0)
    {
        pCounters->octets += rxBytes;
        pCounters->packets += rxFrames;
    }

    pCounters->broadcastPackets = s.packetBcastTx;
    pCounters->multicastPackets = s.packetMultiTx;

    return OMCI_PM_STATUS_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  getCountersEnetUp_lan
*  PURPOSE:   Collect counters associated with an Ethernet port.
*  PARAMETERS:
*      physPortId - Ethernet port index.
*      pCounters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS getCountersEnetUp_lan(UINT16 physPortId,
  PBCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 pCounters)
{
    bcm_error_t ret = 0;
    struct emac_stats emac_stat = {0};

    ret = bcm_stat_get_emac_wrap(physPortId, &emac_stat);
#ifdef OMCIPM_TEST
    memcpy(&emac_stat, &emac_stat_debug, sizeof(struct emac_stats));
#endif /* OMCIPM_TEST */
    if (ret != BCM_E_NONE)
    {
        OMCIPM_LOG_ERROR("bcm_stat_get_emac() failed, port=%d ret=%d\n",
          physPortId, ret);
        return OMCI_PM_STATUS_ERROR;
    }

    pCounters->dropEvents = emac_stat.rx_alignment_error +
      emac_stat.rx_frame_length_error + emac_stat.rx_code_error +
      emac_stat.rx_carrier_sense_error + emac_stat.rx_fcs_error;
    pCounters->octets = emac_stat.rx_byte;
    pCounters->packets = emac_stat.rx_packet;
    pCounters->broadcastPackets = emac_stat.rx_broadcast_packet;
    pCounters->multicastPackets = emac_stat.rx_multicast_packet;
    pCounters->crcErroredPackets = emac_stat.rx_fcs_error;
    pCounters->undersizePackets = emac_stat.rx_undersize_packet;
    pCounters->oversizePackets = emac_stat.rx_oversize_packet;
    pCounters->packets64Octets = emac_stat.rx_frame_64;
    pCounters->packets127Octets = emac_stat.rx_frame_65_127;
    pCounters->packets255Octets = emac_stat.rx_frame_128_255;
    pCounters->packets511Octets = emac_stat.rx_frame_256_511;
    pCounters->packets1023Octets = emac_stat.rx_frame_512_1023;
    pCounters->packets1518Octets = emac_stat.rx_frame_1024_1518;

    return OMCI_PM_STATUS_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersEnetUp
*  PURPOSE:   Collect counters associated with an Ethernet port.
*             Ref: [G.988] 9.3.30 Ethernet frame PMHD upstream.
*  PARAMETERS:
*      physPortId - Ethernet port index.
*      pCounters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      The counters are based on the Etherstats group of [IETF RFC 2819].
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersEnetUp(UINT16 physPortId,
  void *pCounters)
{
    PM_ENET_FUNC func = NULL;

    memset(pCounters, 0, sizeof(BCM_OMCI_PM_ETHERNET_UPDN_COUNTER64));

    if (physPortId == PORT_VEIP)
        func = (PM_ENET_FUNC)getCountersEnetUp_veip;
    else
        func = (PM_ENET_FUNC)getCountersEnetUp_lan;

    return func(physPortId, pCounters);
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersBridge
*  PURPOSE:   Collect counters associated with a MAC bridge.
*             Ref: [G.988] 9.3.3 MAC bridge PMHD.
*  PARAMETERS:
*      bridgeId - MAC bridge index.
*      counters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersBridge(UINT16 bridgeId,
  void *counters)
{
    PBCM_OMCI_PM_MAC_BRIDGE_COUNTER pCounters =
      (PBCM_OMCI_PM_MAC_BRIDGE_COUNTER)counters;
    char name[BUFLEN_32] = {0};
    DIR *dir = NULL;
    char path[SYSFS_PATH_MAX] = {0};

    memset(pCounters, 0, sizeof(BCM_OMCI_PM_MAC_BRIDGE_COUNTER));

    snprintf(name, sizeof(name), OMCI_BRGNAME_BRIDGE, bridgeId);
    snprintf(path, sizeof(path), SYSFS_CLASS_NET "%s/bridge", name);

    dir = opendir(path);
    if (dir == NULL)
    {
        /*
         * There are two scenarios:
         * a) An OMCI bridge associated with a VEIP or a "PPTP_ETH_UNI as
         *    VEIP" may not have a corresponding Linux bridge, therefore
         *    dir == NULL is not an error.
         * b) An OMCI bridge associated with "real" physical UNI interfaces
         *   may have a corresponding Linux bridge.
         * Use OMCIPM_LOG_DEBUG here as the counter is not critical anyway.
         * Ideally, the omcipm library should avoid polling the Linux bridge
         * counter for scenario a).
         */
        OMCIPM_LOG_DEBUG("path '%s' is not a directory\n", path);
        return OMCI_PM_STATUS_SUCCESS;
    }

    (void)closedir(dir);

    return OMCI_PM_STATUS_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersBridgePort
*  PURPOSE:   Collect counters associated with a MAC bridge port.
*             Ref: [G.988] 9.3.9 MAC bridge port PMHD.
*  PARAMETERS:
*      physPortId - Ethernet port index associated with the MAC bridge port.
*      counters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersBridgePort(UINT16 physPortId,
  void *counters)
{
    bcm_error_t ret = 0;
    struct emac_stats emac_stat = {0};
    PBCM_OMCI_PM_MAC_BRIDGE_PORT_COUNTER pCounters =
      (PBCM_OMCI_PM_MAC_BRIDGE_PORT_COUNTER)counters;

    memset(pCounters, 0, sizeof(BCM_OMCI_PM_MAC_BRIDGE_PORT_COUNTER));

    ret = bcm_stat_get_emac_wrap(physPortId, &emac_stat);
    if (ret != BCM_E_NONE)
    {
        OMCIPM_LOG_ERROR("bcm_stat_get_emac() failed, port=%d ret=%d\n",
          physPortId, ret);
        return OMCI_PM_STATUS_ERROR;
    }

    /* Forwarded frame counter: counts frames transmitted successfully on this port. (4 bytes) */
    pCounters->forwardedFrames = emac_stat.tx_packet;
    /* Delay exceeded discard counter: counts frames discarded on this port because
    transmission was delayed. (4 bytes) */
    pCounters->delayDiscardedFrames = emac_stat.tx_error;
    /* MTU exceeded discard counter: counts frames discarded on this port because
    the MTU was exceeded. (4 bytes) */
    pCounters->mtuDiscardedFrames = emac_stat.rx_frame_length_error;
    /* Received frame counter: counts frames received on this port. (4 bytes) */
    pCounters->receivedFrames = emac_stat.rx_packet;
    /* Received and discarded counter: counts frames received on this port that were
    discarded due to errors. (4 bytes) */
    pCounters->receivedDiscardedFrames = emac_stat.rx_alignment_error +
     emac_stat.rx_frame_length_error + emac_stat.rx_code_error +
     emac_stat.rx_carrier_sense_error + emac_stat.rx_fcs_error;

    return OMCI_PM_STATUS_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omcipm_getCountersIpHost
*  PURPOSE:   Collect counters associated with an IP host.
*             Ref: [G.988] 9.4.2 IP host PMHD.
*  PARAMETERS:
*      counters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
static BCM_OMCI_PM_STATUS omcipm_getCountersIpHost(void *counters)
{
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;
    BCM_OMCI_PM_IP_HOST_COUNTER* pCounters =
      (BCM_OMCI_PM_IP_HOST_COUNTER*)counters;
    FILE *fptr = NULL;
    char buf1[BUFLEN_1024] = {0}, buf2[BUFLEN_1024] = {0};
    unsigned int p1, p2, p3, p4, p5, p6;
    int num = 0;

    /* Init data structure and message buffers. */
    memset(pCounters, 0, sizeof(BCM_OMCI_PM_IP_HOST_COUNTER));

    /* get icmpErrors
     *   read /proc/net/snmp
     *   Icmp: InMsgs InErrors InDestUnreachs InTimeExcds InParmProbs
     *         InSrcQuenchs InRedirects InEchos InEchoReps InTimestamps
     *         InTimestampReps InAddrMasks InAddrMaskReps OutMsgs OutErrors
     *         OutDestUnreachs OutTimeExcds OutParmProbs OutSrcQuenchs
     *         OutRedirects OutEchos OutEchoReps OutTimestamps
     *         OutTimestampReps OutAddrMasks OutAddrMaskReps
     *   Icmp: 3 0 1 2 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
     *   count: InDestUnreachs(type=3)
     *             InTimeExcds(type=11)
     *             InParmProbs(type=12)
     *             InSrcQuenchs(type=4)
     */
    fptr = fopen("/proc/net/snmp", "r");
    if (fptr == NULL)
    {
        OMCIPM_LOG_ERROR("Can't open /proc/net/snmp\n");
        return OMCI_PM_STATUS_NOT_FOUND;
    }

    while (fgets(buf1, sizeof(buf1), fptr))
    {
        if (strncmp(buf1, "Icmp:", 5) == 0)
        {
            if (fgets(buf2, sizeof(buf2), fptr))
            {
                num = sscanf(buf2, "Icmp: %u %u %u %u %u %u",
                  &p1, &p2, &p3, &p4, &p5, &p6);
            }
            break;
        }
    }
    fclose(fptr);

    if (num != 6)
    {
        OMCIPM_LOG_ERROR("Can't get icmp error counter. num=%d\n", num);
        return OMCI_PM_STATUS_RESOURCE_ERROR;
    }

    pCounters->icmpErrors = p3 + p4 + p5 + p6;

    if (omcipmDnsStatsCbFunc != NULL)
    {
        sts = omcipmDnsStatsCbFunc(pCounters);
    }

    return sts;
}

/*****************************************************************************
*  FUNCTION:  bcm_omcipm_getCounters
*  PURPOSE:   The application user of this API will pass the classId,
*             a physical port ID to identify which port that counters
*             information should be retrieved, and a pointer to a void type
*             that can hold the counters structure.
*             The applications must allocate the appropriate counters
*             structure corresponding with the given classId, and free
*             this structure if necessary after using it.
*             The API will return the entry if found with success status,
*             otherwise error status will be returned.
*  PARAMETERS:
*      classId - PM ME class that represents an counter object type.
*      physPortId - physical port where counters should be retrieved from.
*      counters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS bcm_omcipm_getCounters(BCM_OMCI_PM_CLASS_ID classId,
  UINT16 physPortId, void *counters)
{
    BCM_OMCI_PM_STATUS ret = OMCI_PM_STATUS_NOT_SUPPORTED;

    if (counters == NULL)
    {
        OMCIPM_LOG_ERROR("counters is NULL\n");
        return OMCI_PM_STATUS_INVALID_ARGUMENTS;
    }

    switch (classId)
    {
        case BCM_OMCI_PM_CLASS_GEM_PORT:
            ret = omcipm_getCountersGemPort(physPortId, counters);
            break;
        case BCM_OMCI_PM_CLASS_FEC:
            ret = omcipm_getCountersFec(counters);
            break;
        case BCM_OMCI_PM_CLASS_EFEC:
            ret = omcipm_getCountersEfec(counters);
            break;
        case BCM_OMCI_PM_CLASS_XGTC:
            ret = omcipm_getCountersXgtc(counters);
            break;
        case BCM_OMCI_PM_CLASS_ETC:
            ret = omcipm_getCountersEtc(counters);
            break;
        case BCM_OMCI_PM_CLASS_XGDS:
            ret = omcipm_getCountersXgDs(counters);
            break;
        case BCM_OMCI_PM_CLASS_XGUS:
            ret = omcipm_getCountersXgUs(counters);
            break;
        case BCM_OMCI_PM_CLASS_GAL_ENET:
            ret = omcipm_getCountersGalEnet(physPortId, counters);
            break;
        case BCM_OMCI_PM_CLASS_ENERGY:
            ret = omcipm_getCountersEnergy(counters);
            break;
        case BCM_OMCI_PM_CLASS_ENET:
            ret = omcipm_getCountersEnet(physPortId, counters);
            break;
        case BCM_OMCI_PM_CLASS_ENET2:
            ret = omcipm_getCountersEnet2(physPortId, counters);
            break;
        case BCM_OMCI_PM_CLASS_ENET3:
            ret = omcipm_getCountersEnet3(physPortId, counters);
            break;
        case BCM_OMCI_PM_CLASS_ENETDN:
            ret = omcipm_getCountersEnetDn(physPortId, counters);
            break;
        case BCM_OMCI_PM_CLASS_ENETUP:
            ret = omcipm_getCountersEnetUp(physPortId, counters);
            break;
        case BCM_OMCI_PM_CLASS_BRIDGE:
            ret = omcipm_getCountersBridge(physPortId, counters);
            break;
        case BCM_OMCI_PM_CLASS_BRIDGE_PORT:
            ret = omcipm_getCountersBridgePort(physPortId, counters);
            break;

#ifdef DMP_X_ITU_ORG_VOICE_1
        case BCM_OMCI_PM_CLASS_RTP:
            ret = omcipm_getCountersRTP(physPortId, counters);
            break;
#endif /* DMP_X_ITU_ORG_VOICE_1 */

        case BCM_OMCI_PM_CLASS_IPHOST:
            ret = omcipm_getCountersIpHost(counters);
            break;
        default:
            OMCIPM_LOG_ERROR("Invalid class id %d\n", classId);
            break;
    }

    OMCIPM_LOG_DEBUG("Exit, classId=%d, physPortId=%u, ret=%d\n",
      classId, physPortId, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  bcm_omcipm_rebaseCounters
*  PURPOSE:   Establish the baseline counter.
*  PARAMETERS:
*      physPortId - physical port where counters should be retrieved from.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      After creating OMCI PM MEs, the OLT may send additional OMCI commands
*      that can trigger the device re-configuration on the ONU. The drop
*      counters on a TC rule will reset when such a rule is deleted and
*      recreated. As the OMCI application assumes counters from the lower
*      layer always go up until roll over, it will be treated as a roll over
*      case if the raw drop counter is reported.
*      To workaround this issue, save the collected dropped counters as base
*      when the rules related to VEIP are deleted. Also refer to
*      getVeipUsDroppedCountersEx().
*****************************************************************************/
BCM_OMCI_PM_STATUS bcm_omcipm_rebaseCounters(UINT16 physPortId)
{
    UINT64 rxFrames = 0, rxBytes = 0;
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_NOT_SUPPORTED;

    if (physPortId == PORT_VEIP)
    {
        if (getVeipUsDroppedCounters(&rxFrames, &rxBytes) == 0)
        {
            incVeipRxTcDropCounterBaseFrames(rxFrames);
            incVeipRxTcDropCounterBaseBytes(rxBytes);
        }

        OMCIPM_LOG_DEBUG("Base rxrames=%20" PRIu64 " rxBytes=%20" PRIu64 "\n",
          getVeipRxTcDropCounterBaseFrames(),
          getVeipRxTcDropCounterBaseBytes());

        sts = OMCI_PM_STATUS_SUCCESS;
    }

    return sts;
}

/*****************************************************************************
*  FUNCTION:  bcm_omcipm_getCountersNext
*  PURPOSE:   This API call is a special function that can only be used with
*             OMCI PM object that supports get next operation.
*             The application user of this API will pass the classId,
*             a pointer to a physical port ID, and a pointer to a void type
*             that can hold the counters structure.
*             This API will search the object table starting from the physical
*             port ID plus one, and return the next available counters
*             information. This API also returns the corresponding physical
*             port ID if success. Otherwise it returns error status, and
*             values in physical port ID and counters structure are undefined.
*             The applications must allocate the appropriate counters
*             structure corresponding with the given object ID, and free this
*             structure if necessary after using it.
*  PARAMETERS:
*      classId - PM ME class that represents an counter object type.
*      physPortId - physical port of the driver that counters information
*        should be retrieved from.
*      counters - pointer to the counter object structure.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS bcm_omcipm_getCountersNext(
  BCM_OMCI_PM_CLASS_ID classId __attribute__((unused)),
  UINT16 *physPortId __attribute__((unused)),
  void *counters __attribute__((unused)))
{
    return OMCI_PM_STATUS_NOT_SUPPORTED;
}

/*****************************************************************************
*  FUNCTION:  bcm_omcipm_getCountersEthFrameExtDebug
*  PURPOSE:   Debug function.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
#ifdef OMCIPM_TEST
void bcm_omcipm_getCountersEthFrameExtDebug(
  BCM_OMCI_PM_ETHFRAME_PORTYPE portType,
  UINT16 physPortId __attribute__((unused)),
  UBOOL8 isDs,
  BCM_OMCI_PM_COUNTER_FILTERS filters __attribute__((unused)),
  PBCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 pCounters)
{
    if (portType == OMCI_PM_ETHFRAME_PORTTYPE_UNI)
    {
        if (isDs == TRUE)
        {
            pCounters->octets = ethstat_dsuni_debug.octets;
            pCounters->packets = ethstat_dsuni_debug.packets;
            pCounters->broadcastPackets = ethstat_dsuni_debug.broadcastPackets;
            pCounters->multicastPackets = ethstat_dsuni_debug.multicastPackets;
        }
        else
        {
            pCounters->octets = ethstat_usuni_debug.octets;
            pCounters->packets = ethstat_usuni_debug.packets;
            pCounters->broadcastPackets = ethstat_usuni_debug.broadcastPackets;
            pCounters->multicastPackets = ethstat_usuni_debug.multicastPackets;
        }
    }
    else if (portType == OMCI_PM_ETHFRAME_PORTTYPE_GEM)
    {
        if (isDs == TRUE)
        {
            pCounters->octets = ethstat_dsgem_debug.octets;
            pCounters->packets = ethstat_dsgem_debug.packets;
            pCounters->broadcastPackets = ethstat_dsgem_debug.broadcastPackets;
            pCounters->multicastPackets = ethstat_dsgem_debug.multicastPackets;
        }
        else
        {
            pCounters->octets = ethstat_usgem_debug.octets;
            pCounters->packets = ethstat_usgem_debug.packets;
            pCounters->broadcastPackets = ethstat_usgem_debug.broadcastPackets;
            pCounters->multicastPackets = ethstat_usgem_debug.multicastPackets;
        }
    }
}
#endif /* OMCIPM_TEST */

/*****************************************************************************
*  FUNCTION:  bcm_omcipm_createEthFrameExtFilters
*  PURPOSE:   Create counter filters for extended PM.
*             Ref: [G.988] 9.3.32 Ethernet frame extended PM.
*             Ref: [G.988] 9.3.34 Ethernet frame extended PM 64 Bit.
*  PARAMETERS:
*      ctlP - OMCI EXTPM control block.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS bcm_omcipm_createEthFrameExtFilters(
  BCM_OMCI_EXTPM_CTRL *ctlP)
{
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;

    if ((isExtPmGemEgress(ctlP) == TRUE) &&
      isAnyExtPmFilterSet(&(ctlP->filters)))
    {
        /*
         * Note: matching on GEM + VID/pbit is possible, once the following
         * issues are addressed.
         * - Additional work in OMCISDK to create per GEM upstream PM chain
         *   in its software datapath model, as Linux TC does not support
         *   matching on GEM (u32) and VLAN (flower) at the same time.
         * - Netfilter does not support TPID value 0x88a8 when matching on
         *   VID/pbit.
         */
        OMCIPM_LOG_ERROR("EXTPM filter on GEM not supported\n");
        return OMCI_PM_STATUS_NOT_SUPPORTED;
    }

    if (isExtPmIngress(ctlP) != TRUE)
    {
#ifdef SUPPORT_FCCTL
        sts = createEthFrameExtFilterFc(ctlP);
#else /* SUPPORT_FCCTL */
        OMCIPM_LOG_ERROR("EXTPM filter without fcctl not supported\n");
        sts = OMCI_PM_STATUS_NOT_SUPPORTED;
#endif /* SUPPORT_FCCTL */
    }
    else
    {
#ifdef SUPPORT_EXTPMFILTER
        sts = createEthFrameExtFilterRdpa(ctlP);
#else /* SUPPORT_EXTPMFILTER */
        OMCIPM_LOG_ERROR("EXTPM filter on this platform not supported\n");
        sts = OMCI_PM_STATUS_NOT_SUPPORTED;
#endif /* SUPPORT_EXTPMFILTER */
    }

    OMCIPM_LOG_DEBUG("Exit, handle=0x%" PRIx64 ", portType=%s, physPortId=%d, isDs=%d, "
      "filters(vid=%d, pbit=%d), sts=%d\n",
      *(ctlP->handle), getPortTypeName(ctlP->portType), ctlP->physPortId,
      ctlP->isDs, ctlP->filters.vid, ctlP->filters.pbit, sts);

    return sts;
}

/*****************************************************************************
*  FUNCTION:  bcm_omcipm_deleteEthFrameExtFilters
*  PURPOSE:   Delete counter filters for extended PM.
*             Ref: [G.988] 9.3.32 Ethernet frame extended PM.
*             Ref: [G.988] 9.3.34 Ethernet frame extended PM 64 Bit.
*  PARAMETERS:
*      ctlP - OMCI EXTPM control block.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS bcm_omcipm_deleteEthFrameExtFilters(
  BCM_OMCI_EXTPM_CTRL *ctlP)
{
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;

    if ((isExtPmGemEgress(ctlP) == TRUE) &&
      isAnyExtPmFilterSet(&(ctlP->filters)))
    {
        OMCIPM_LOG_ERROR("EXTPM filter on GEM not supported\n");
        return OMCI_PM_STATUS_NOT_SUPPORTED;
    }

    if (isExtPmIngress(ctlP) != TRUE)
    {
#ifdef SUPPORT_FCCTL
        sts = deleteEthFrameExtFilterFc(ctlP);
#else /* SUPPORT_FCCTL */
        OMCIPM_LOG_ERROR("EXTPM filter without fcctl not supported\n");
        sts = OMCI_PM_STATUS_NOT_SUPPORTED;
#endif /* SUPPORT_FCCTL */
    }
    else
    {
#ifdef SUPPORT_EXTPMFILTER
        sts = deleteEthFrameExtFilterRdpa(ctlP);
#else /* SUPPORT_EXTPMFILTER */
        OMCIPM_LOG_ERROR("EXTPM filter on this platform not supported\n");
        sts = OMCI_PM_STATUS_NOT_SUPPORTED;
#endif /* SUPPORT_EXTPMFILTER */
    }

    OMCIPM_LOG_DEBUG("Exit, handle=0x%" PRIx64 ", portType=%s, physPortId=%d, isDs=%d, "
      "filters(vid=%d, pbit=%d), sts=%d\n",
      *(ctlP->handle), getPortTypeName(ctlP->portType), ctlP->physPortId,
      ctlP->isDs, ctlP->filters.vid, ctlP->filters.pbit, sts);

    return sts;
}

/*****************************************************************************
*  FUNCTION:  bcm_omcipm_getCountersEthFrameExt
*  PURPOSE:   Get counters for extended PM.
*             Ref: [G.988] 9.3.32 Ethernet frame extended PM.
*             Ref: [G.988] 9.3.34 Ethernet frame extended PM 64 Bit.
*  PARAMETERS:
*      ctlP - OMCI EXTPM control block.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS bcm_omcipm_getCountersEthFrameExt(
  BCM_OMCI_EXTPM_CTRL *ctlP)
{
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;

    if ((isExtPmGemEgress(ctlP) == TRUE) &&
      isAnyExtPmFilterSet(&(ctlP->filters)))
    {
        OMCIPM_LOG_ERROR("EXTPM filter on GEM not supported\n");
        return OMCI_PM_STATUS_NOT_SUPPORTED;
    }

    if (isExtPmIngress(ctlP) != TRUE)
    {
#ifdef SUPPORT_FCCTL
        sts = getEthFrameExtCountersFc(ctlP);
#else /* SUPPORT_FCCTL */
        OMCIPM_LOG_ERROR("EXTPM filter without fcctl not supported\n");
        sts = OMCI_PM_STATUS_NOT_SUPPORTED;
#endif /* SUPPORT_FCCTL */
    }
    else
    {
#ifdef SUPPORT_EXTPMFILTER
        sts = getEthFrameExtCountersRdpa(ctlP);
#else /* SUPPORT_EXTPMFILTER */
        OMCIPM_LOG_ERROR("EXTPM filter on this platform not supported\n");
        sts = OMCI_PM_STATUS_NOT_SUPPORTED;
#endif /* SUPPORT_EXTPMFILTER */
    }

#ifdef OMCIPM_TEST
    bcm_omcipm_getCountersEthFrameExtDebug(ctlP->portType, ctlP->physPortId,
      ctlP->isDs, ctlP->filters, ctlP->counters);
#endif

    OMCIPM_LOG_DEBUG("Exit, sts= %d, \npackets=%20" PRIu64
      "\nmcast=%20" PRIu64 "\n",
      sts, ((PBCM_OMCI_PM_ETHERNET_UPDN_COUNTER64)ctlP->counters)->packets,
      ((PBCM_OMCI_PM_ETHERNET_UPDN_COUNTER64)ctlP->counters)->multicastPackets);

    return sts;
}

/*****************************************************************************
*  FUNCTION:  bcm_omcipmdebug_dumpInfo
*  PURPOSE:   Debug function.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void bcm_omcipmdebug_dumpInfo(void)
{
#ifdef SUPPORT_FCCTL
    bcm_omcipmdebug_dumpInfoFc();
#endif /* SUPPORT_FCCTL */
}
