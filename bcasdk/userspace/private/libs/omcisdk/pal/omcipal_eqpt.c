/***********************************************************************
 *
 *  Copyright (c) 2017 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:omcid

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
*      Miscellaneous non-MIB related OMCI utilities.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omcipal_eqpt.h"
#include "gponctl_api.h"
#include "bcm_boardctl.h"
#include "bcm_boardutils.h"
#include "omcipal_util.h"


/* ---- Private Constants and Types --------------------------------------- */

#define BCM_BOOT_REASON_STR_WATCHDOG        "Watchdog"
#define BCM_BOOT_REASON_STR_KPANIC          "Kernel Panic"


/* ---- Macro API definitions --------------------------------------------- */

#define palEqptTrace(fmt, arg...) \
  omciPalTrace(OMCI_DEBUG_MODULE_PAL, "paleqpt", __FUNCTION__, fmt, ##arg)


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */


/*****************************************************************************
*  FUNCTION:  owpal_eqpt_getCircuitPackSerialNum
*  PURPOSE:   Get the serial number for the given circuit pack type.
*  PARAMETERS:
*      cpSnP - pointer to the input circuit pack type and the bufffer to
*              return the serial number.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_eqpt_getCircuitPackSerialNum(OwPalCircuitPackSerialNum *cpSnP)
{
    BCM_Ploam_SerialPasswdInfo info = {0};
    int ret = gponCtl_getSerialPasswd(&info);

    if (cpSnP == NULL)
    {
        omciLog_error("cpSnP is NULL");
        return;
    }

    if (ret == 0)
    {
        snprintf(cpSnP->buf, sizeof(cpSnP->buf),
          "%02x%02x%02x%02x%02x%02x%02x%02x",
          (UINT8)info.serialNumber[0], (UINT8)info.serialNumber[1],
          (UINT8)info.serialNumber[2], (UINT8)info.serialNumber[3],
          (UINT8)info.serialNumber[4], (UINT8)info.serialNumber[5],
          (UINT8)info.serialNumber[6], (UINT8)info.serialNumber[7]);
    }

    palEqptTrace("type=%d, bufP=%s\n", cpSnP->type, cpSnP->buf);
}

/*****************************************************************************
*  FUNCTION:  owpal_eqpt_getBaseMacAddr
*  PURPOSE:   Get the base MAC address of the board.
*  PARAMETERS:
*      macAddrP - pointer to the returned MAC address array.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_eqpt_getBaseMacAddr(UINT8 *macAddrP)
{
    UINT8 macAddr[OMCI_MACADDR_LEN] = {0};
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc((macAddrP == NULL), "Invalid input",
      BCMRET_INVALID_ARGUMENTS);

    ret = devCtl_getBaseMacAddress(macAddr);
    if (ret == BCMRET_SUCCESS)
    {
        memcpy(macAddrP, &macAddr, OMCI_MACADDR_LEN);
    }

    palEqptTrace("macAddr=%02X:%02X:%02X:%02X:%02X:%02X, ret=%d\n",
      macAddr[0], macAddr[1], macAddr[2],
      macAddr[3], macAddr[4], macAddr[5],
      ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_eqpt_getMfgData
*  PURPOSE:   Get ONU manufacturing data for ME 456 (G.988 clause 9.1.16).
*  PARAMETERS:
*      mfgP - pointer to the OmciMfgData buffer to populate.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_eqpt_getMfgData(OmciMfgData *mfgP)
{
    /* bcmUtl_getBaseMacAddress() writes 17 bytes ("AA:BB:CC:DD:EE:FF")
     * without a null terminator; the extra byte in macStr[18] and
     * zero-initialization ensure sscanf always receives a valid C string.
     */
    char macStr[18] = {0};
    char tmp[128] = {0};

    retOnCondLogErrMsgRc((mfgP == NULL), "Invalid input",
      BCMRET_INVALID_ARGUMENTS);

    memset(mfgP, 0, sizeof(*mfgP));

    /* Manufacturer name. */
    if (bcmUtl_getManufacturer(tmp, sizeof(tmp)) == BCMRET_SUCCESS)
    {
        snprintf(mfgP->manufacturerName, sizeof(mfgP->manufacturerName),
          "%.*s", (int)(sizeof(mfgP->manufacturerName) - 1), tmp);
    }

    /* Serial number (fits in part 1; part 2 left zero). */
    memset(tmp, 0, sizeof(tmp));
    if (bcmUtl_getSerialNumber(tmp, sizeof(tmp)) == BCMRET_SUCCESS)
    {
        size_t snLen = strnlen(tmp, OMCI_MFG_SERIAL_TOTAL);

        if (snLen <= OMCI_MFG_STR_LEN)
        {
            snprintf(mfgP->serialNumPart1, sizeof(mfgP->serialNumPart1),
              "%.*s", (int)(sizeof(mfgP->serialNumPart1) - 1), tmp);
        }
        else
        {
            /* Serial number exceeds 25 bytes: split across both parts. */
            snprintf(mfgP->serialNumPart1, sizeof(mfgP->serialNumPart1),
              "%.*s", (int)(sizeof(mfgP->serialNumPart1) - 1), tmp);
            snprintf(mfgP->serialNumPart2, sizeof(mfgP->serialNumPart2),
              "%.*s", (int)(sizeof(mfgP->serialNumPart2) - 1),
              tmp + OMCI_MFG_STR_LEN);
        }
    }

    /* Model name. */
    memset(tmp, 0, sizeof(tmp));
    if (bcmUtl_getModelName(tmp, sizeof(tmp)) == BCMRET_SUCCESS)
    {
        snprintf(mfgP->modelName, sizeof(mfgP->modelName),
          "%.*s", (int)(sizeof(mfgP->modelName) - 1), tmp);
    }

    /* Manufacturing date, returned empty. */

    /* Hardware revision. */
    memset(tmp, 0, sizeof(tmp));
    if (bcmUtl_getHardwareVersion(tmp, sizeof(tmp)) == BCMRET_SUCCESS)
    {
        snprintf(mfgP->hwRevision, sizeof(mfgP->hwRevision),
          "%.*s", (int)(sizeof(mfgP->hwRevision) - 1), tmp);
    }

    /* Firmware revision. */
    memset(tmp, 0, sizeof(tmp));
    if (bcmUtl_getSoftwareVersion(tmp, sizeof(tmp)) == BCMRET_SUCCESS)
    {
        snprintf(mfgP->fwRevision, sizeof(mfgP->fwRevision),
          "%.*s", (int)(sizeof(mfgP->fwRevision) - 1), tmp);
    }

    /*
     * MAC address:
     * bcmUtl_getBaseMacAddress() returns "AA:BB:CC:DD:EE:FF" (no null).
     * Parse into 6 raw bytes.
     */
    if (bcmUtl_getBaseMacAddress(macStr) == BCMRET_SUCCESS)
    {
        sscanf(macStr, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",
          &mfgP->macAddr[0], &mfgP->macAddr[1], &mfgP->macAddr[2],
          &mfgP->macAddr[3], &mfgP->macAddr[4], &mfgP->macAddr[5]);
    }
    else
    {
        omciLog_error("bcmUtl_getBaseMacAddress() failed");
    }

    palEqptTrace("mfg=%s sn1=%s model=%s hwRev=%s fwRev=%s "
      "mac=%02X:%02X:%02X:%02X:%02X:%02X\n",
      mfgP->manufacturerName, mfgP->serialNumPart1, mfgP->modelName,
      mfgP->hwRevision, mfgP->fwRevision,
      mfgP->macAddr[0], mfgP->macAddr[1], mfgP->macAddr[2],
      mfgP->macAddr[3], mfgP->macAddr[4], mfgP->macAddr[5]);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owpal_eqpt_getLatestRebootReason
*  PURPOSE:   Get the latest reboot reason of the ONU.
*  PARAMETERS:
*      reasonP - pointer to the reboot reason.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_eqpt_getLatestRebootReason(OmciLatestRestartReason *reasonP)
{
    char buf[REBOOT_REASON_MAX_LENGTH] = {0};
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc((reasonP == NULL), "Invalid input",
      BCMRET_INVALID_ARGUMENTS);

    ret = bcmUtl_getLastRebootReason(buf, sizeof(buf));
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("bcmUtl_getLastRebootReason() failed, ret=%d", ret);
        return ret;
    }

    if (omciUtl_strstr(buf, "omcid") != NULL)
    {
        /* OLT initiated software restart remotely by OMCI/PLOAM. */
        *reasonP = OMCI_RESTART_REASON_OLT;
    }
    else if ((omciUtl_strstr(buf, "httpd") != NULL) ||
      (omciUtl_strstr(buf, "cmscli") != NULL))
    {
        /* User initiated software restart locally by CLI/WEB. */
        *reasonP = OMCI_RESTART_REASON_USER_SW;
    }
    else if (omciUtl_strstr(buf, BCM_BOOT_REASON_STR_WATCHDOG) != NULL)
    {
        /* Self-monitor timer expiration. */
        *reasonP = OMCI_RESTART_REASON_TIMER_EXP;
    }
    else if (omciUtl_strstr(buf, BCM_BOOT_REASON_STR_KPANIC) != NULL)
    {
        /*
         * Software auto-restart (unresolvable references,
         * critical internal inconsistency).
         */
        *reasonP = OMCI_RESTART_REASON_SW_AUTO;
    }
    else
    {
        *reasonP = OMCI_RESTART_REASON_OTHER;
    }

    palEqptTrace("reason=%u, ret=%d\n", *reasonP, ret);

    return ret;
}
