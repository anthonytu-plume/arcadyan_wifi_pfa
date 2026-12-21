/***********************************************************************
 *
 *
<:copyright-BRCM:2019:proprietary:standard

   Copyright (c) 2019 Broadcom 
   All Rights Reserved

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

/*!\file mta_hal.c
 * \brief Implementation of the (RDK) Voice HAL.
 */

#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <pthread.h>  // for pthread_mutex_lock

#include <sysutil.h>
#include "bcm_comp_md.h"
#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "mta_hal.h"  // from RDK
#include "bcm_mta_hal.h"
#include "bcm_generic_hal.h"
#include "bcm_voice_sys_hal.h"  // for bcmvoicesys_init
#include "cms_mdm.h"
#include "cms_core.h"
#include "cms_util.h"
#include "dal_voice.h"

#define MAX_TMPSTR_LEN 64
#define MAX_CALL_LOG_NUM 20
#define MAX_BCM_INET_ADDR_V4_STRING_LEN  16

/* mta_hal_InitDB :  */
/**
* @description Retrieves the global information for all shared DBs and makes them accessible locally.
* @param None
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.

*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*
*/
INT mta_hal_InitDB(void)
{
   if (bcmvoicesys_init())
   {
      return RETURN_OK;
   }
   else
   {
      return RETURN_ERR;
   }
}

#ifdef DMP_VOICE_SERVICE_2

/*
*****************************************************************************
** FUNCTION:   inet_pton4
**
** PURPOSE:    Converts charecter presented IPv4 address to network byte ordered
**             address.
**
** PARAMETERS: pcIpStr  - character string with an IPv4 address
**             puBuf    - pointer to where the converted address to be stored
**             bufSize  - buffer size
**
** RETURNS:    1 if conversion OK, 0 otherwise.
**
** NOTE:
**
*****************************************************************************
*/
static int inet_pton4( const CHAR *pcIpAddr, UCHAR *puBuf,
   const INT bufSize )
{
   CHAR   cIpstring[MAX_BCM_INET_ADDR_V4_STRING_LEN] = {0};
   CHAR   tmp[4] = {0};
   CHAR   *pcPtr1, *pcPtr2;
   INT         i = 0;
   INT         j;

   if ( ( pcIpAddr == NULL ) ||
        ( strlen((CHAR *)pcIpAddr) == 0 ) ||
        ( strlen((CHAR *)pcIpAddr) > (MAX_BCM_INET_ADDR_V4_STRING_LEN-1) ) ||
        ( bufSize < 4 ) )
   {
      return 0;
   }

   snprintf(cIpstring, sizeof(cIpstring), "%s", pcIpAddr);

   pcPtr2 = cIpstring;

   for (j=24; j>=0; j-=8)
   {
      pcPtr1 = pcPtr2;
      while(( *pcPtr2 ) && ( *pcPtr2 != '.' ))
      {
         pcPtr2++;
      }
      if( *pcPtr2 )
      {
         *pcPtr2++ = '\0';
      }

      if (pcPtr1)
      {
         if ( *pcPtr1 == '0' )
         {
            tmp[i++] = 0;
         }
         else
         {
            if ( (tmp[i++] = (CHAR)atoi((CHAR *)pcPtr1))== 0 )
            {
               return 0;
            }
         }
      }
      else
      {
         break;
      }
   }

   if ( i != 4 )
   {
      return 0;
   }

   memcpy( puBuf, tmp, 4 );

   return 1;
}

/*
*****************************************************************************
** FUNCTION:   populateMtaLogEntry
**
** PURPOSE:    Populates the log entry struct in the inputs with various items
**              read from the MDM
**
** PARAMETERS: parms    - voice parameters
**             pLogEntry - log entry to populate
**             logNum  - number of the log in MDM to be used for populating the struct
**
** RETURNS:    TRUE if populated OK, FALSE otherwise.
**
** NOTE: This function implementation calls strdup() and stores the pointer in
**       pLogEntry->pDescription, so it is up to the calling function to call
**       free() on pLogEntry->pDescription.
**
*****************************************************************************
*/
static BOOLEAN populateMtaLogEntry(DAL_VOICE_PARMS *parms, PMTAMGMT_MTA_MTALOG_FULL pLogEntry, INT logNum)
{
   INT mtaLogInst;
   CHAR tmpStr[MAX_TMPSTR_LEN] = {0};

   if (dalVoice_mapMtaLogNumToInst( logNum, &mtaLogInst ) != CMSRET_SUCCESS)
   {
      return FALSE; // If MTA log instance cannot be obtained, pLogEntry will be left unpopulated, all 0 as previously set
   }

   parms->op[1] = mtaLogInst;

   dalVoice_GetMtaLogIndex(parms, &pLogEntry->Index);
   dalVoice_GetMtaLogEventId(parms, &pLogEntry->EventID);
   // pLogEntry->EventLevel = PktcDevEventDescrLevel; not clear. Event level belongs to descriptor object
   if (CMSRET_SUCCESS == dalVoice_GetMtaLogTime( parms, tmpStr, sizeof(tmpStr)))
   {
      snprintf(pLogEntry->Time, sizeof(pLogEntry->Time), "%s", tmpStr);
   }

   memset(tmpStr, 0, sizeof(tmpStr));
   if (CMSRET_SUCCESS == dalVoice_GetMtaLogAddlInfo( parms, tmpStr, sizeof(tmpStr)))
   {
      pLogEntry->pDescription = (CHAR *)strdup(tmpStr);
   }

   return TRUE;
}

static BOOLEAN populateMtaCallEntry(DAL_VOICE_PARMS *parms, PMTAMGMT_MTA_CALLS pCallEntry, INT lineNum)
{
   INT callLogInst, sessionInst;
   CHAR tmpStr[MAX_TMPSTR_LEN] = {0};

   if (dalVoice_mapCallLogNumToInst( parms, &callLogInst ) != CMSRET_SUCCESS)
   {
      return FALSE; // If call log instance cannot be obtained, pCallEntry will be left unpopulated, all 0 as previously set
   }

   parms->op[1] = callLogInst;
   parms->op[2] = 0; // Single session per call log

   // If used line does not match input, do not populate
   dalVoice_GetCallLogUsedLine(parms, tmpStr, sizeof(tmpStr));
   if (atoi(tmpStr) != lineNum)
   {
      return FALSE;
   }

   if (dalVoice_mapCallLogSessionNumToInst( parms, &sessionInst ) != CMSRET_SUCCESS)
   {
      return FALSE; // If session instance in call log instance cannot be obtained, pCallEntry will be left unpopulated, all 0 as previously set
   }

   parms->op[2] = sessionInst;

   // Obtain all items from call log
   dalVoice_GetCallLogStartDateTime( parms, pCallEntry->CallStartTime, sizeof(pCallEntry->CallStartTime));
   dalVoice_GetCallLogStopDateTime( parms, pCallEntry->CallEndTime, sizeof(pCallEntry->CallEndTime));
   memset(tmpStr, 0, sizeof(tmpStr));
   dalVoice_GetCallLogDirection( parms, tmpStr, sizeof(tmpStr) );
   if (!cmsUtl_strcmp(tmpStr, "Incoming"))
   {
      pCallEntry->Originator = 0;
   }
   else
   {
      pCallEntry->Originator = 1;
   }

   memset(tmpStr, 0, sizeof(tmpStr));
   dalVoice_GetCallLogDuration( parms, tmpStr, sizeof(tmpStr) );
   pCallEntry->CallDuration = atoi(tmpStr)/60;  // Call duration in minutes

   memset(tmpStr, 0, sizeof(tmpStr));
   if( dalVoice_GetCallLogSessionStatsLocalValid( parms, tmpStr, sizeof(tmpStr) ) == CMSRET_SUCCESS
       && 0 == cmsUtl_strcmp( tmpStr, "Yes" ) )
   {
      memset(tmpStr, 0 , sizeof(tmpStr));
      if (dalVoice_GetCallLogSessionSrcRtpFarEndIpAddress( parms, tmpStr, sizeof(tmpStr) ) == CMSRET_SUCCESS)
      {
         inet_pton4(tmpStr, (UCHAR *)pCallEntry->RemoteIPAddress.Dot, sizeof(pCallEntry->RemoteIPAddress.Dot));
      }

      dalVoice_GetCallLogSessionStatsLossRate( parms, pCallEntry->LossRate, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsDiscardRate( parms, pCallEntry->DiscardRate, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsBurstDensity( parms, pCallEntry->BurstDensity, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsGapDensity( parms, pCallEntry->GapDensity, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsBurstDuration( parms, pCallEntry->BurstDuration, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsGapDuration( parms, pCallEntry->GapDuration, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRoundTripDelay( parms, pCallEntry->RoundTripDelay, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsSignalLevel( parms, pCallEntry->SignalLevel, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsNoiseLevel( parms, pCallEntry->NoiseLevel, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRERL( parms, pCallEntry->EchoReturnLoss, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsGMin( parms, pCallEntry->Gmin, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRFactor( parms, pCallEntry->RFactor, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsExtRFactor( parms, pCallEntry->ExternalRFactor, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsMOSLQ( parms, pCallEntry->MOS_LQ, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsMOSCQ( parms, pCallEntry->MOS_CQ, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsPLC( parms, pCallEntry->PktLossConcealment, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsJBRate( parms, pCallEntry->JitterBufRate, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsJBNominal( parms, pCallEntry->JBNominalDelay, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsJBMaximum( parms, pCallEntry->JBMaxDelay, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsJBAbsMax( parms, pCallEntry->JBAbsMaxDelay, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionSrcRtpReceiveInterarrivalJitter( parms, pCallEntry->IntervalJitter, MTA_HAL_SHORT_VALUE_LEN );
   }

   memset(tmpStr, 0 , sizeof(tmpStr));
   if( dalVoice_GetCallLogSessionStatsRemoteValid( parms, tmpStr, sizeof(tmpStr) ) == CMSRET_SUCCESS
       && 0 == cmsUtl_strcmp( tmpStr, "Yes" ) )
   {
      dalVoice_GetCallLogSessionStatsRemLossRate( parms, pCallEntry->RemoteLossRate, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRemDiscardRate( parms, pCallEntry->RemoteDiscardRate, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRemBurstDensity( parms, pCallEntry->RemoteBurstDensity, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRemGapDensity( parms, pCallEntry->RemoteGapDensity, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRemBurstDuration( parms, pCallEntry->RemoteBurstDuration, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRemGapDuration( parms, pCallEntry->RemoteGapDuration, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRemRoundTripDelay( parms, pCallEntry->RemoteRoundTripDelay, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRemSignalLevel( parms, pCallEntry->RemoteSignalLevel, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRemNoiseLevel( parms, pCallEntry->RemoteNoiseLevel, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRemRERL( parms, pCallEntry->RemoteEchoReturnLoss, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRemGMin( parms, pCallEntry->RemoteGmin, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRemRFactor( parms, pCallEntry->RemoteRFactor, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRemExtRFactor( parms, pCallEntry->RemoteExternalRFactor, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRemMOSLQ( parms, pCallEntry->RemoteMOS_LQ, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRemMOSCQ( parms, pCallEntry->RemoteMOS_CQ, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRemPLC( parms, pCallEntry->RemotePktLossConcealment, MTA_HAL_SHORT_VALUE_LEN );
      memset(tmpStr, 0 , sizeof(tmpStr));
      dalVoice_GetCallLogSessionStatsRemJBAdaptive( parms, tmpStr, sizeof(tmpStr) );
      if (atoi(tmpStr) == 0)
      {
         pCallEntry->RemoteJitterBufferAdaptive = 0;  // RemoteJitterBufferAdaptive is defined as a BOOLEAN
      }
      else
      {
         pCallEntry->RemoteJitterBufferAdaptive = 1;
      }
      dalVoice_GetCallLogSessionStatsRemJBRate( parms, pCallEntry->RemoteJitterBufRate, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRemJBNominal( parms, pCallEntry->RemoteJBNominalDelay, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRemJBMaximum( parms, pCallEntry->RemoteJBMaxDelay, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionStatsRemJBAbsMax( parms, pCallEntry->RemoteJBAbsMaxDelay, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionSrcRtpRoundTripDelay( parms, pCallEntry->RemoteRoundTripDelay, MTA_HAL_SHORT_VALUE_LEN );
      dalVoice_GetCallLogSessionSrcRtpFarEndInterarrivalJitter( parms, pCallEntry->RemoteIntervalJitter, MTA_HAL_SHORT_VALUE_LEN );
   }

   dalVoice_GetCallLogSessionSrcRtpPacketsReceived( parms, pCallEntry->RxPackets, MTA_HAL_SHORT_VALUE_LEN );
   dalVoice_GetCallLogSessionSrcRtpPacketsSent( parms, pCallEntry->TxPackets, MTA_HAL_SHORT_VALUE_LEN );
   dalVoice_GetCallLogSessionSrcRtpPacketsLost( parms, pCallEntry->PacketLoss, MTA_HAL_SHORT_VALUE_LEN );
   dalVoice_GetCallLogSessionSrcRtpBytesReceived( parms, pCallEntry->RxOctets, MTA_HAL_SHORT_VALUE_LEN );
   dalVoice_GetCallLogSessionSrcRtpBytesSent( parms, pCallEntry->TxOctets, MTA_HAL_SHORT_VALUE_LEN );

   return TRUE;
}

/*  mta_hal_GetDHCPInfo : */
/**
* @description Retrieve all the relevant DHCP info for MTA.
* @param PMTAMGMT_MTA_DHCP_INFO pInfo - all DHCP info for MTA, to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*
*/
INT mta_hal_GetDHCPInfo(PMTAMGMT_MTA_DHCP_INFO pInfo)
{
   CHAR *tok = NULL;
   CHAR *saveptr = NULL;
   int nOutput = 0;

   /* Get parameters from VoiceSysAccess */

   /* get the first object */
   VoiceSysAccessObject *pObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   cmsLck_acquireLock();
   CmsRet ret = cmsObj_getNext(MDMOID_VOICE_SYS_ACCESS, &iidStack, (void **) &pObj);
   cmsLck_releaseLock();

   if (ret != CMSRET_SUCCESS)
   {
      bcmuLog_error("could not get MDMOID_VOICE_SYS_ACCESS object, ret=%d", ret);
      return RETURN_ERR;
   }

   /* IPAddress */
   inet_pton4(pObj->X_BROADCOM_COM_Ipv4Addr, (UCHAR *)pInfo->IPAddress.Dot, sizeof(pInfo->IPAddress.Dot));

   /* BootFileName[64] */
   nOutput = snprintf(pInfo->BootFileName, sizeof(pInfo->BootFileName), "%s", pObj->X_BROADCOM_COM_Ipv4BootFileName);
   if (nOutput < 0 || nOutput >= sizeof(pInfo->BootFileName))
   {
      bcmuLog_error("Error: truncation of pInfo->BootFileName, would have copied %d bytes into size %zu",
                    nOutput, sizeof(pInfo->BootFileName));
   }

   /* FQDN[64] */
   nOutput = snprintf(pInfo->FQDN, sizeof(pInfo->FQDN), "%s.%s",
                      pObj->X_BROADCOM_COM_Ipv4HostName, pObj->X_BROADCOM_COM_Ipv4DomainName);
   if (nOutput < 0 || nOutput >= sizeof(pInfo->FQDN))
   {
      bcmuLog_error("Error: truncation of pInfo->FQDN, would have copied %d bytes into size %zu",
                    nOutput, sizeof(pInfo->FQDN));
   }

   /* SubnetMask - Unavailable */
   memset(pInfo->SubnetMask.Dot, 0, sizeof(pInfo->SubnetMask.Dot));
   /* Gateway - Unavailable */
   memset(pInfo->Gateway.Dot, 0, sizeof(pInfo->Gateway.Dot));
   /* LeaseTimeRemaining - Unavailable */
   pInfo->LeaseTimeRemaining = 0;
   /* RebindTimeRemaining[64] - Unavailable */
   memset(pInfo->RebindTimeRemaining, 0, sizeof(pInfo->RebindTimeRemaining));
   /* RenewTimeRemaining[64] - Unavailable */
   memset(pInfo->RenewTimeRemaining, 0, sizeof(pInfo->RenewTimeRemaining));

   /* PrimaryDNS */
   saveptr = NULL;
   tok = strtok_r(pObj->X_BROADCOM_COM_Ipv4DnsServers, ",", &saveptr);
   if (tok != NULL)
   {
      inet_pton4(tok, (UCHAR *)pInfo->PrimaryDNS.Dot, sizeof(pInfo->PrimaryDNS.Dot));
   }
   /* SecondaryDNS */
   tok = strtok_r(NULL, ",", &saveptr);
   if (tok != NULL)
   {
      inet_pton4(tok, (UCHAR *)pInfo->SecondaryDNS.Dot, sizeof(pInfo->SecondaryDNS.Dot));
   }

   /* DHCPOption3[64] - Unavailable */
   snprintf(pInfo->DHCPOption3, sizeof(pInfo->DHCPOption3), "Unavailable");
   /* DHCPOption6[64] - Unavailable */
   snprintf(pInfo->DHCPOption6, sizeof(pInfo->DHCPOption6), "Unavailable");
   /* DHCPOption7[64] - Unavailable */
   snprintf(pInfo->DHCPOption7, sizeof(pInfo->DHCPOption7), "Unavailable");
   /* DHCPOption8[64] - Unavailable */
   snprintf(pInfo->DHCPOption8, sizeof(pInfo->DHCPOption8), "Unavailable");
   /* PCVersion[64] - Unavailable */
   snprintf(pInfo->PCVersion, sizeof(pInfo->PCVersion), "Unavailable");

   /* MACAddress[64] */
   nOutput = snprintf(pInfo->MACAddress, sizeof(pInfo->MACAddress), "%s", pObj->X_BROADCOM_COM_MacAddress);
   if (nOutput < 0 || nOutput >= sizeof(pInfo->MACAddress))
   {
      bcmuLog_error("Error: truncation of pInfo->MACAddress, would have copied %d bytes into size %zu",
                    nOutput, sizeof(pInfo->MACAddress));
   }

   /* PrimaryDHCPServer - Unavailable */
   memset(pInfo->PrimaryDHCPServer.Dot, 0, sizeof(pInfo->PrimaryDHCPServer.Dot));
   /* SecondaryDHCPServer - Unavailable */
   memset(pInfo->SecondaryDHCPServer.Dot, 0, sizeof(pInfo->SecondaryDHCPServer.Dot));

   /* Free object */
   cmsObj_free((void **) &pObj);

   return RETURN_OK;
}

INT mta_hal_GetDHCPV6Info(PMTAMGMT_MTA_DHCPv6_INFO pInfo)
{
   CHAR *tok = NULL;
   CHAR *saveptr = NULL;
   int nOutput = 0;

   /* Get parameters from VoiceSysAccess */

   /* get the first object */
   VoiceSysAccessObject *pObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   cmsLck_acquireLock();
   CmsRet ret = cmsObj_getNext(MDMOID_VOICE_SYS_ACCESS, &iidStack, (void **) &pObj);
   cmsLck_releaseLock();

   if (ret != CMSRET_SUCCESS)
   {
      bcmuLog_error("could not get MDMOID_VOICE_SYS_ACCESS object, ret=%d", ret);
      return RETURN_ERR;
   }

   /* IPV6Address[INET6_ADDRSTRLEN] */
   if (pObj->X_BROADCOM_COM_Ipv6Addr)
   {
      inet_pton(AF_INET6, pObj->X_BROADCOM_COM_Ipv6Addr, pInfo->IPV6Address);
   }

   /* BootFileName[256] */
   nOutput = snprintf(pInfo->BootFileName, sizeof(pInfo->BootFileName), "%s", pObj->X_BROADCOM_COM_Ipv6TftpFileName);
   if (nOutput < 0 || nOutput >= sizeof(pInfo->BootFileName))
   {
      bcmuLog_error("Error: truncation of pInfo->BootFileName, would have copied %d bytes into size %zu",
                    nOutput, sizeof(pInfo->BootFileName));
   }

   /* FQDN[64] */
   nOutput = snprintf(pInfo->FQDN, sizeof(pInfo->FQDN), "%s", pObj->X_BROADCOM_COM_Ipv6ClientFqdn);
   if (nOutput < 0 || nOutput >= sizeof(pInfo->FQDN))
   {
      bcmuLog_error("Error: truncation of pInfo->FQDN, would have copied %d bytes into size %zu",
                    nOutput, sizeof(pInfo->FQDN));
   }

   /* Prefix[INET6_ADDRSTRLEN] - Unavailable */
   memset(pInfo->Prefix, 0, sizeof(pInfo->Prefix));
   /* Gateway[INET6_ADDRSTRLEN] - Unavailable */
   memset(pInfo->Gateway, 0, sizeof(pInfo->Gateway));
   /* LeaseTimeRemaining - Unavailable */
   pInfo->LeaseTimeRemaining = 0;
   /* RebindTimeRemaining[64] - Unavailable */
   memset(pInfo->RebindTimeRemaining, 0, sizeof(pInfo->RebindTimeRemaining));
   /* RenewTimeRemaining[64] - Unavailable */
   memset(pInfo->RenewTimeRemaining, 0, sizeof(pInfo->RenewTimeRemaining));

   /* PrimaryDNS[INET6_ADDRSTRLEN] */
   saveptr = NULL;
   tok = strtok_r(pObj->X_BROADCOM_COM_Ipv6DnsServers, ",", &saveptr);
   if (tok != NULL)
   {
      inet_pton(AF_INET6, tok, pInfo->PrimaryDNS);
   }
   /* SecondaryDNS[INET6_ADDRSTRLEN] */
   tok = strtok_r(NULL, ",", &saveptr);
   if (tok != NULL)
   {
      inet_pton(AF_INET6, tok, pInfo->SecondaryDNS);
   }

   /* DHCPOption3[64] - Unavailable */
   snprintf(pInfo->DHCPOption3, sizeof(pInfo->DHCPOption3), "Unavailable");
   /* DHCPOption6[64] - Unavailable */
   snprintf(pInfo->DHCPOption6, sizeof(pInfo->DHCPOption6), "Unavailable");
   /* DHCPOption7[64] - Unavailable */
   snprintf(pInfo->DHCPOption7, sizeof(pInfo->DHCPOption7), "Unavailable");
   /* DHCPOption8[64] - Unavailable */
   snprintf(pInfo->DHCPOption8, sizeof(pInfo->DHCPOption8), "Unavailable");
   /* PCVersion[64] - Unavailable */
   snprintf(pInfo->PCVersion, sizeof(pInfo->PCVersion), "Unavailable");

   /* MACAddress[64] */
   nOutput = snprintf(pInfo->MACAddress, sizeof(pInfo->MACAddress), "%s", pObj->X_BROADCOM_COM_MacAddress);
   if (nOutput < 0 || nOutput >= sizeof(pInfo->MACAddress))
   {
      bcmuLog_error("Error: truncation of pInfo->MACAddress, would have copied %d bytes into size %zu",
                    nOutput, sizeof(pInfo->MACAddress));
   }

   /* PrimaryDHCPv6Server[INET6_ADDRSTRLEN] - Unavailable */
   memset(pInfo->PrimaryDHCPv6Server, 0, sizeof(pInfo->PrimaryDHCPv6Server));
   /* SecondaryDHCPv6Server[INET6_ADDRSTRLEN] - Unavailable */
   memset(pInfo->SecondaryDHCPv6Server, 0, sizeof(pInfo->SecondaryDHCPv6Server));

   /* Free object */
   cmsObj_free((void **) &pObj);

   return RETURN_OK;
}

/*  mta_hal_LineTableGetNumberOfEntries :  */
/**
* @description Get number of entries in the line table.
* @param None
*
* @return ULONG - number of entries
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*
*/
ULONG mta_hal_LineTableGetNumberOfEntries(void)
{
   int lineNumEntries = 0;
   DAL_VOICE_PARMS parmsList;
   int  spInst;

   memset( &parmsList, 0, sizeof(parmsList) );

   cmsLck_acquireLock();

   if (CMSRET_SUCCESS != dalVoice_mapSpNumToSvcInst( 0, &spInst ))
   {
      bcmuLog_error("Error mapping voice service inst");
   }

   parmsList.op[0] = spInst;

   if (CMSRET_SUCCESS != dalVoice_GetNumOfLine( &parmsList, &lineNumEntries ))
   {
      bcmuLog_error("Error getting num voice lines");
   }

   cmsLck_releaseLock();

   return lineNumEntries;
}

/* mta_hal_LineTableGetEntry : */
/**
* @description Get entry of the line table at the given index
* @param INT Index - index to the table entry
* @param PMTAMGMT_MTA_LINETABLE_INFO pEntry - entry info, to be returned
*
* @return The status of the operation
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
* BRCM NOTE: This function implementation calls malloc() on
* pEntry->pCalls, so it is up to the calling function to call free() on
* pEntry->pCalls.
*
*/
INT mta_hal_LineTableGetEntry(ULONG Index, PMTAMGMT_MTA_LINETABLE_INFO pEntry)
{
   INT lineNumEntries = 0, totalCallLogNum = 0;
   unsigned int numCallsForLine = 0;
   DAL_VOICE_PARMS parmsList;
   INT  spInst, lineInst, fxsInst;
   CHAR tmpStr[MAX_TMPSTR_LEN] = {0};
   CmsRet ret = CMSRET_SUCCESS;
   PMTAMGMT_MTA_CALLS pCall = NULL;

   memset( &parmsList, 0, sizeof(parmsList) );

   cmsLck_acquireLock();

   dalVoice_mapSpNumToSvcInst( 0, &spInst );
   parmsList.op[0] = spInst;

   dalVoice_GetNumOfLine( &parmsList, &lineNumEntries );

   if (Index >= lineNumEntries)
   {
      pEntry = NULL;
      cmsLck_releaseLock();
      return RETURN_ERR;
   }

   memset(pEntry, 0, sizeof(MTAMGMT_MTA_LINETABLE_INFO));

   ret = dalVoice_mapAcntNumToLineInst( parmsList.op[0], Index, &lineInst );
   if (ret != CMSRET_SUCCESS)
   {
      free(pEntry);
      pEntry = NULL;
      cmsLck_releaseLock();
      return RETURN_ERR;
   }

   pEntry->InstanceNumber = lineInst;
   pEntry->LineNumber = Index;

   parmsList.op[1] = Index;//lineInst;
   ret = dalVoice_mapPotsFxsNumToInst(&parmsList, &fxsInst);
   if (ret == CMSRET_SUCCESS)
   {
      parmsList.op[1] = fxsInst;
      ret = dalVoice_GetVoiceFxsLineHookState(&parmsList, tmpStr, sizeof(tmpStr));
      if (ret == CMSRET_SUCCESS)
      {
         if (!cmsUtl_strcmp(tmpStr, "Onhook"))
         {
            pEntry->Status = 1; // Onhook is 1, offhook is 2
         }
         else
         {
            pEntry->Status = 2;
         }
      }
   }
   else
   {
      bcmuLog_error("Error mapping FXS line %d to line instance", Index);
   }

   pEntry->HazardousPotential[0] = '\0';
   pEntry->ForeignEMF[0] = '\0';
   pEntry->ResistiveFaults[0] = '\0';
   pEntry->ReceiverOffHook[0] = '\0';
   pEntry->RingerEquivalency[0] = '\0';
   pEntry->CAName[0] = '\0';
   pEntry->CAPort = 0;
   pEntry->MWD = 0;

   //parmsList.op[1] = lineInst;

   memset(tmpStr, 0, sizeof(tmpStr));
   ret = dalVoice_GetNumCallLog( &parmsList, tmpStr, sizeof(tmpStr));
   if (ret == CMSRET_SUCCESS)
   {
      totalCallLogNum = atoi(tmpStr);
      if (totalCallLogNum > 0 && totalCallLogNum < MAX_CALL_LOG_NUM)
      {
         dalVoice_GetNumCallLogForLine( Index, &numCallsForLine);
         pEntry->CallsNumber = numCallsForLine;
         pEntry->pCalls = (PMTAMGMT_MTA_CALLS)malloc(numCallsForLine*sizeof(MTAMGMT_MTA_CALLS));
         memset(pEntry->pCalls, 0, numCallsForLine*sizeof(MTAMGMT_MTA_CALLS));
         pCall = pEntry->pCalls;
         for (INT i = 0; i < totalCallLogNum; i++)
         {
            // Fill out each call structure and move to the next. Entry will only be populated if the log's used line matches
            parmsList.op[1] = i;
            if (TRUE == populateMtaCallEntry(&parmsList, pCall, Index))
            {
               pCall++;
            }
         }
      }
      else
      {
         pEntry->CallsNumber = 0;
         pEntry->pCalls = NULL;
      }
   }

   cmsLck_releaseLock();

   pEntry->CallsUpdateTime = 0;
   pEntry->OverCurrentFault = 1; // Normal

   return RETURN_OK;
}

/*  mta_hal_TriggerDiagnostics : */
/**
* @description Trigger GR909 Diagnostics
* @param INT Index - line number to perform the GR909 diagnostics on
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*
*/
INT mta_hal_TriggerDiagnostics(ULONG Index)
{
   DAL_VOICE_PARMS parmsList = {0};
   INT spInst, lineInst;

   memset( &parmsList, 0, sizeof(parmsList) );

   cmsLck_acquireLock();

   dalVoice_mapSpNumToSvcInst( 0, &spInst );
   parmsList.op[0] = spInst;

   parmsList.op[1] = Index;
   if (CMSRET_SUCCESS != dalVoice_mapPotsFxsNumToInst(&parmsList, &lineInst))
   {
      return RETURN_ERR;
   }
   parmsList.op[1] = lineInst;

   // Trigger Foreign Voltage test, for the lack of parameter telling us which test to trigger
   dalVoice_SetFxsLineTest(&parmsList, MDMVS_FOREIGN_VOLTAGE);

   cmsLck_releaseLock();
   return RETURN_OK;
}

/*  mta_hal_GetCalls : */
/**
* @description Retrieve all call info for the given instance number of LineTable
* @param ULONG InstanceNumber - LineTable's instance number
* @param ULONG *Count - number of entries(calls) for the call info array, to be returned
* @param PMTAMGMT_MTA_CALLS *ppCfg - Array of call info, to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
* BRCM NOTE: This function implementation calls malloc() on ppCfg so it is up to
* the calling function to call free() on ppCfg.
* 
*/
INT mta_hal_GetCalls(ULONG InstanceNumber, ULONG *Count, PMTAMGMT_MTA_CALLS *ppCfg)
{
   DAL_VOICE_PARMS parmsList = {0};
   CHAR tmpStr[MAX_TMPSTR_LEN] = {0};
   INT numCalls = 0, lineNumEntries = 0;
   unsigned int numCallsForLine = 0;
   PMTAMGMT_MTA_CALLS pCall = NULL;
   CmsRet ret = CMSRET_SUCCESS;
   INT spInst, lineInst;

   memset( &parmsList, 0, sizeof(parmsList) );

   cmsLck_acquireLock();

   dalVoice_mapSpNumToSvcInst( 0, &spInst );
   parmsList.op[0] = spInst;

   dalVoice_GetNumOfLine( &parmsList, &lineNumEntries );

   if (InstanceNumber >= lineNumEntries)
   {
      *Count = 0;
      *ppCfg = NULL;
      cmsLck_releaseLock();
      return RETURN_ERR;
   }

   ret = dalVoice_mapAcntNumToLineInst( parmsList.op[0], InstanceNumber, &lineInst );
   if (ret != CMSRET_SUCCESS)
   {
      *Count = 0;
      *ppCfg = NULL;
      cmsLck_releaseLock();
      return RETURN_ERR;
   }

   if (Count != NULL)
   {
      ret = dalVoice_GetNumCallLog( &parmsList, tmpStr, sizeof(tmpStr));
      if (ret == CMSRET_SUCCESS)
      {
         numCalls = atoi(tmpStr);
         dalVoice_GetNumCallLogForLine( InstanceNumber, &numCallsForLine );
         if (numCallsForLine > 0 && numCalls < MAX_CALL_LOG_NUM)
         {
            *Count = numCallsForLine;
            *ppCfg = (PMTAMGMT_MTA_CALLS)malloc(numCallsForLine*sizeof(MTAMGMT_MTA_CALLS));
            memset(*ppCfg, 0, numCallsForLine*sizeof(MTAMGMT_MTA_CALLS));
            pCall = *ppCfg;
            for (INT i = 0; i < numCalls; i++)
            {
               parmsList.op[1] = i;
               // Fill out each call structure and move to the next
               if (TRUE == populateMtaCallEntry(&parmsList, pCall, InstanceNumber))
               {
                  pCall++;
               }
            }
         }
         else
         {
            *Count = 0;
            *ppCfg = NULL;
         }
      }
   }

   cmsLck_releaseLock();

   return RETURN_OK;
}

/*  mta_hal_GetCALLP : */
/**
* @description Retrieve the CALLP status info for the line number
* @param  ULONG LineNumber - Line number for which to retrieve info on
* @param  PMTAMGMT_MTA_CALLP pCallp - CallP info, to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*
*/
INT mta_hal_GetCALLP(ULONG LineNumber, PMTAMGMT_MTA_CALLP pCallp)
{
   DAL_VOICE_PARMS parmsList = {0};
   INT lineNumEntries = 0;
   CmsRet ret = CMSRET_SUCCESS;
   INT spInst, lineInst;
   CHAR tmpStr[MAX_TMPSTR_LEN] = {0};
   BOOLEAN inService = FALSE;

   memset( &parmsList, 0, sizeof(parmsList) );

   cmsLck_acquireLock();

   dalVoice_mapSpNumToSvcInst( 0, &spInst );
   parmsList.op[0] = spInst;

   dalVoice_GetNumOfLine( &parmsList, &lineNumEntries );

   if (LineNumber >= lineNumEntries)
   {
      cmsLck_releaseLock();
      return RETURN_ERR;
   }

   parmsList.op[1] = LineNumber;

   ret = dalVoice_mapAcntNumToClientInst( &parmsList, &lineInst );
   if (ret != CMSRET_SUCCESS)
   {
      cmsLck_releaseLock();
      return RETURN_ERR;
   }

   memset(pCallp, 0, sizeof(MTAMGMT_MTA_CALLP));

   parmsList.op[1] = lineInst;
   if ( dalVoice_GetSipClientStatus( &parmsList, tmpStr, MAX_TMPSTR_LEN ) != CMSRET_SUCCESS )
   {
      printf( "Error getting line status for line %lu\n", LineNumber );
   }
   else
   {
      if (!cmsUtl_strcmp(tmpStr, MDMVS_UP))
      {
         cmsUtl_strcpy(pCallp->CallPState, "In Service");
         inService = TRUE;
      }
      else
      {
         cmsUtl_strcpy(pCallp->CallPState, "OOS");
      }
   }

   ret = dalVoice_mapAcntNumToLineInst( parmsList.op[0], LineNumber, &lineInst );
   parmsList.op[1] = lineInst;
   memset( tmpStr, 0, sizeof(tmpStr) );
   if ( dalVoice_GetCallCtrlLineCallStatus( &parmsList, tmpStr, MAX_TMPSTR_LEN ) != CMSRET_SUCCESS )
   {
      printf( "Error getting call status for line %lu\n", LineNumber );
   }
   else
   {
      /* If the line is in service, it's either idle or in use. Otherwise set the "Out of Service" state */
      if (inService == TRUE)
      {
         if (!cmsUtl_strcmp(tmpStr, MDMVS_IDLE))
         {
            cmsUtl_strcpy(pCallp->LCState, "Idle");
         }
         else
         {
            cmsUtl_strcpy(pCallp->LCState, "In Use");
         }
      }
      else
      {
         cmsUtl_strcpy(pCallp->LCState, "Out of Service");
      }
   }

   pCallp->LoopCurrent[0] = '\0';
   cmsLck_releaseLock();
   return RETURN_OK;
}

/*  mta_hal_GetCallSignallingLogEnable : */
/**
* @description Get the value of if CallSignalling log is enabled
* @param BOOLEAN * pBool - boolean value of enable, to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*
*/
INT mta_hal_GetCallSignallingLogEnable(BOOLEAN *pBool)
{
   DAL_VOICE_PARMS parmsList = {0};
   INT spInst;
   CHAR tmpStr[MAX_TMPSTR_LEN] = {0};

   memset( &parmsList, 0, sizeof(parmsList) );

   if (pBool == NULL)
   {
      return RETURN_ERR;
   }

   cmsLck_acquireLock();

   dalVoice_mapSpNumToSvcInst( 0, &spInst );
   parmsList.op[0] = spInst;

   if (CMSRET_SUCCESS == dalVoice_GetSigLogEnable(&parmsList, tmpStr, sizeof(tmpStr)))
   {
      *pBool = ( atoi( tmpStr ) ) ? TRUE : FALSE;

      cmsLck_releaseLock();
      return RETURN_OK;
   }
   else
   {
      printf( "Error getting sip log enable\n" );
      cmsLck_releaseLock();
      return RETURN_ERR;
   }
}

/*  mta_hal_SetCallSignallingLogEnable : */
/**
* @description Set value of CallSignalling enable to the value
* @param BOOLEAN Bool - value to set CallSignalling log enable to
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*
*/
INT mta_hal_SetCallSignallingLogEnable(BOOLEAN Bool)
{
   DAL_VOICE_PARMS parmsList = {0};
   INT spInst;

   memset( &parmsList, 0, sizeof(parmsList) );

   cmsLck_acquireLock();

   dalVoice_mapSpNumToSvcInst( 0, &spInst );
   parmsList.op[0] = spInst;

   if (Bool == 1)
   {
      dalVoice_SetSigLogEnable( &parmsList, MDMVS_ON );
   }
   else
   {
      dalVoice_SetSigLogEnable( &parmsList, MDMVS_OFF );
   }

   cmsLck_releaseLock();

   return RETURN_OK;
}

/*  mta_hal_ClearCallSignallingLog : */
/**
* @description Set value of CallSignalling enable to the value
* @param BOOLEAN Bool - value to set to clear CallSignalling log.
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*
*/
INT mta_hal_ClearCallSignallingLog(BOOLEAN Bool)
{
   if (Bool == TRUE)
   {
      cmsLck_acquireLock();
      if (CMSRET_SUCCESS != dalVoice_DeleteSigLogs())
      {
         return RETURN_ERR;
      }
      cmsLck_releaseLock();
   }
   return RETURN_OK;
}

/*  mta_hal_GetMtaLog : */
/**
* @description Get all log entries from the MTA Log
* @param ULONG *Count - number of entries in the log, to be returned
* @param PMTAMGMT_MTA_MTALOG_FULL *ppCfg - array of log entries, to be returned
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
* BRCM NOTE: This function implementation calls malloc() on ppCfg, so it is up
* to the calling function to call free() on ppCfg.  Also for each item in the
* ppCfg array, a strdup() is called and stored in ppCfg->pDescription.  Thus,
* the calling function must also perform a "deep free" and call free() on each
* pDescription in the ppCfg array.
*
*/
INT mta_hal_GetMtaLog(ULONG *Count, PMTAMGMT_MTA_MTALOG_FULL *ppCfg)
{
   unsigned int numLogs = 0;
   PMTAMGMT_MTA_MTALOG_FULL pLog = NULL;
   DAL_VOICE_PARMS parmsList = {0};

   if (Count == NULL)
   {
      *ppCfg = NULL;
      return RETURN_ERR;
   }

   cmsLck_acquireLock();

   if (CMSRET_SUCCESS != dalVoice_GetNumSigLogs(&numLogs))
   {
      *ppCfg = NULL;
      *Count = 0;

      cmsLck_releaseLock();
      return RETURN_ERR;
   }
   else if (numLogs == 0)
   {
      *ppCfg = NULL;
      *Count = 0;

      cmsLck_releaseLock();
      return RETURN_OK;
   }
   else
   {
      *Count = numLogs;
      *ppCfg = (PMTAMGMT_MTA_MTALOG_FULL)malloc(numLogs*sizeof(MTAMGMT_MTA_MTALOG_FULL));
      pLog = *ppCfg;
      for (unsigned int i = 0; i < numLogs; i++)
      {
         parmsList.op[1] = i;
         // Fill out each call structure and move to the next
         if (TRUE == populateMtaLogEntry(&parmsList, pLog, i))
         {
            pLog++;
         }
      }
   }

   cmsLck_releaseLock();
   return RETURN_OK;
}

/*  mta_hal_Get_MTAResetCount: */
/**
* @description Get the reset count of MTA
* @param ULONG *pValue- count
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*
*/
INT mta_hal_Get_MTAResetCount(ULONG *resetcnt)
{
   DAL_VOICE_PARMS parmsList = {0};
   int spInst = 0;
   unsigned int resetCount;

   if (resetcnt != NULL)
   {
      cmsLck_acquireLock();
      dalVoice_mapSpNumToSvcInst( 0, &spInst );
      parmsList.op[0] = spInst;
      if (CMSRET_SUCCESS != dalVoice_GetNumVoiceReboots(&parmsList, &resetCount))
      {
         *resetcnt = 0;
         cmsLck_releaseLock();
         return RETURN_ERR;
      }
      else
      {
         *resetcnt = resetCount;
         cmsLck_releaseLock();
         return RETURN_OK;
      }
   }
   else
   {
      return RETURN_ERR;
   }
}

/*  mta_hal_Get_LineResetCount: */
/**
* @description Get the reset count of MTA Lines
* @param ULONG *pValue- count
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*
*/
INT mta_hal_Get_LineResetCount(ULONG *resetcnt)
{
   DAL_VOICE_PARMS parmsList = {0};
   int spInst = 0;
   unsigned int resetCount;

   if (resetcnt != NULL)
   {
      cmsLck_acquireLock();
      dalVoice_mapSpNumToSvcInst( 0, &spInst );
      parmsList.op[0] = spInst;
      if (CMSRET_SUCCESS != dalVoice_GetNumVoiceReboots(&parmsList, &resetCount))
      {
         *resetcnt = 0;
         cmsLck_releaseLock();
         return RETURN_ERR;
      }
      else
      {
         *resetcnt = resetCount;
         cmsLck_releaseLock();
         return RETURN_OK;
      }
   }
   else
   {
      return RETURN_ERR;
   }
}

/**
* @description clear the VQM stats per line
* @param ULONG InstanceNumber - instance number
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*
*/
INT mta_hal_ClearCalls(ULONG InstanceNumber)
{
   DAL_VOICE_PARMS parmsList = {0};
   int lineInst = 0, spInst = 0;

   cmsLck_acquireLock();

   dalVoice_mapSpNumToSvcInst( 0, &spInst );
   parmsList.op[0] = spInst;

   if (CMSRET_SUCCESS != dalVoice_mapAcntNumToLineInst( parmsList.op[0], InstanceNumber, &lineInst ))
   {
      cmsLck_releaseLock();
      return RETURN_ERR;
   }

   parmsList.op[1] = lineInst;
   dalVoice_SetCcLineResetStats(&parmsList, MDMVS_ON);

   cmsLck_releaseLock();
   return RETURN_OK;
}

/* mta_hal_getDhcpStatus: */
/**
* @description Get the DHCP status for MTA
* @param MTAMGMT_MTA_STATUS *output_pIpv4status - ipv4 dhcp status
* @param MTAMGMT_MTA_STATUS *output_pIpv6status - ipv6 dhcp status
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*
*/
INT mta_hal_getDhcpStatus(MTAMGMT_MTA_STATUS *output_pIpv4status, MTAMGMT_MTA_STATUS *output_pIpv6status)
{
   /* Get parameters from VoiceSysAccess */

   /* get the first object */
   VoiceSysAccessObject *pObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   cmsLck_acquireLock();
   CmsRet ret = cmsObj_getNext(MDMOID_VOICE_SYS_ACCESS, &iidStack, (void **) &pObj);
   cmsLck_releaseLock();

   if (ret != CMSRET_SUCCESS)
   {
      bcmuLog_error("could not get MDMOID_VOICE_SYS_ACCESS object, ret=%d", ret);
      return RETURN_ERR;
   }

   /* Get IPv4 DHCP status */
   if (TRUE == pObj->X_BROADCOM_COM_IsIpv4Up)
   {
      *output_pIpv4status = MTA_COMPLETE;
   }
   else
   {
      *output_pIpv4status = MTA_INIT;
   }

   /* Get IPv6 DHCP status */
   if (TRUE == pObj->X_BROADCOM_COM_IsIpv6Up)
   {
      *output_pIpv6status = MTA_COMPLETE;
   }
   else
   {
      *output_pIpv6status = MTA_INIT;
   }

   /* Free object */
   cmsObj_free((void **) &pObj);

   return RETURN_OK;
}

typedef enum {
   PKTCMTADEVPROVISIONINGSTATE_PASS = 1,
   PKTCMTADEVPROVISIONINGSTATE_INPROGRESS = 2,
   PKTCMTADEVPROVISIONINGSTATE_FAILCONFIGFILEERROR = 3,
   PKTCMTADEVPROVISIONINGSTATE_PASSWITHWARNINGS = 4,
   PKTCMTADEVPROVISIONINGSTATE_PASSWITHINCOMPLETEPARSING = 5,
   PKTCMTADEVPROVISIONINGSTATE_FAILUREINTERNALERROR = 6,
   PKTCMTADEVPROVISIONINGSTATE_FAILUREOTHERREASON = 7,
} pktcMtaDevProvisioningState;

/* mta_hal_getConfigFileStatus: */
/**
* @description Get the MTA config file status
* @param MTAMGMT_MTA_STATUS *poutput_status - config file status
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*
*/
INT mta_hal_getConfigFileStatus(MTAMGMT_MTA_STATUS *poutput_status)
{
   unsigned int provStatus = 0;
   if (poutput_status == NULL)
   {
      return RETURN_ERR;
   }

   cmsLck_acquireLock();
   if (CMSRET_SUCCESS == dalVoice_GetMtaCfgFileStatus(&provStatus))
   {
      switch (provStatus)
      {
         case PKTCMTADEVPROVISIONINGSTATE_PASS:
         case PKTCMTADEVPROVISIONINGSTATE_PASSWITHINCOMPLETEPARSING:
         case PKTCMTADEVPROVISIONINGSTATE_PASSWITHWARNINGS:
            *poutput_status = MTA_COMPLETE;
            break;
         case PKTCMTADEVPROVISIONINGSTATE_INPROGRESS:
            *poutput_status = MTA_START;
            break;
         default:
            *poutput_status = MTA_ERROR;
            break;
      }
   }
   else
   {
      *poutput_status = MTA_ERROR;
   }

   cmsLck_releaseLock();

   return RETURN_OK;
}

/* mta_hal_getLineRegisterStatus: */
/**
* @description Get the register status for all lines
* @param MTAMGMT_MTA_STATUS *output_status_array - return array buffer for all line register status
* @param int array_size - buffer size (total line number)
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*
*/
INT mta_hal_getLineRegisterStatus(MTAMGMT_MTA_STATUS *output_status_array, int array_size)
{
   DAL_VOICE_PARMS parmsList = {0};
   INT lineNumEntries = 0;
   INT spInst, lineInst;
   INT i = 0;
   CHAR tmpStr[MAX_TMPSTR_LEN] = {0};

   if (output_status_array == NULL)
   {
      return RETURN_ERR;
   }

   memset( &parmsList, 0, sizeof(parmsList) );

   cmsLck_acquireLock();

   dalVoice_mapSpNumToSvcInst( 0, &spInst );
   parmsList.op[0] = spInst;

   dalVoice_GetNumOfLine( &parmsList, &lineNumEntries );

   if (lineNumEntries < array_size)
   {
      // Not all line objects have been created yet, i.e. voice has not yet initialized
      for (i = 0; i < lineNumEntries; i++)
      {
         output_status_array[i] = MTA_INIT;
      }

      cmsLck_releaseLock();
      return RETURN_OK;
   }
   else if (lineNumEntries == array_size)
   {
      for (i = 0; i < lineNumEntries; i++)
      {
         if(CMSRET_SUCCESS == dalVoice_mapAcntNumToLineInst( parmsList.op[0], i, &lineInst ))
         {
            parmsList.op[1] = lineInst;
            memset(tmpStr, 0, sizeof(tmpStr));
            if (CMSRET_SUCCESS == dalVoice_GetSipClientStatus( &parmsList, tmpStr, sizeof(tmpStr) ))
            {
               if (!cmsUtl_strcmp(tmpStr, MDMVS_REGISTERING) || !cmsUtl_strcmp(tmpStr, MDMVS_DEREGISTERING))
               {
                  output_status_array[i] = MTA_START;
               }
               else if (!cmsUtl_strcmp(tmpStr, MDMVS_UP))
               {
                  output_status_array[i] = MTA_COMPLETE;
               }
               else
               {
                  output_status_array[i] = MTA_ERROR;
               }
            }
            else
            {
               // Unable to obtain client status for some reason. Set error
               output_status_array[i] = MTA_ERROR;
            }
         }
         else
         {
            // Unable to map line, set error
            output_status_array[i] = MTA_ERROR;
         }
      }

      cmsLck_releaseLock();
      return RETURN_OK;
   }
   else
   {
      // Error - expected array size is smaller than the actual number of lines in the system
      cmsLck_releaseLock();
      return RETURN_ERR;
   }

   cmsLck_releaseLock();
   return RETURN_OK;
}

/* mta_hal_getMtaOperationalStatus: */
/**
* @description Get the operational status of MTA
* @param MTAMGMT_MTA_STATUS *operationalStatus - return buffer for operational status
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*
*/
INT mta_hal_getMtaOperationalStatus(MTAMGMT_MTA_STATUS *operationalStatus)
{
   DAL_VOICE_PARMS parmsList = {0};
   INT spInst = 0;
   CHAR tmpStr[MAX_TMPSTR_LEN] = {0};

   if (operationalStatus == NULL)
   {
      return RETURN_ERR;
   }

   memset( &parmsList, 0, sizeof(parmsList) );

   cmsLck_acquireLock();

   dalVoice_mapSpNumToSvcInst( 0, &spInst );
   parmsList.op[0] = spInst;

   if (CMSRET_SUCCESS != dalVoice_GetMtaOperationalStatus(&parmsList, tmpStr, sizeof(tmpStr)) )
   {
      *operationalStatus = MTA_ERROR;
      cmsLck_releaseLock();
      return RETURN_ERR;
   }
   else
   {
      if (!cmsUtl_strcmp(tmpStr, MDMVS_MTAINIT))
      {
         *operationalStatus = MTA_INIT;
      }
      else if (!cmsUtl_strcmp(tmpStr, MDMVS_MTASTART))
      {
         *operationalStatus = MTA_START;
      }
      else if (!cmsUtl_strcmp(tmpStr, MDMVS_MTACOMPLETE))
      {
         *operationalStatus = MTA_COMPLETE;
      }
      else
      {
         *operationalStatus = MTA_ERROR;
      }

      cmsLck_releaseLock();
      return RETURN_OK;
   }
}

/* mta_hal_getMtaProvisioningStatus: */
/**
* @description Get the provisional status of MTA
* @param MTAMGMT_MTA_PROVISION_STATUS *provisionStatus - return buffer for provision status
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*
*/
INT mta_hal_getMtaProvisioningStatus(MTAMGMT_MTA_PROVISION_STATUS *provisionStatus)
{
   DAL_VOICE_PARMS parmsList = {0};
   INT spInst = 0;
   INT retVal = RETURN_OK;
   CHAR tmpStr[MAX_TMPSTR_LEN] = {0};

   if (provisionStatus == NULL)
   {
      return RETURN_ERR;
   }

   *provisionStatus = MTA_NON_PROVISIONED;
   memset( &parmsList, 0, sizeof(parmsList) );

   cmsLck_acquireLock();

   dalVoice_mapSpNumToSvcInst( 0, &spInst );
   parmsList.op[0] = spInst;

   if (CMSRET_SUCCESS != dalVoice_GetVoiceAppState(&parmsList, tmpStr, sizeof(tmpStr)) )
   {
      retVal = RETURN_ERR;
   }
   else
   {
      /* Starting, Active or Stopping state means that the application is provisioned.
       *  Any other state (currently defined other states are Idle or Provisioning)
       *  mean that the application is not provisioned 
       */
      if (!cmsUtl_strcmp(tmpStr, "STARTING") ||
          !cmsUtl_strcmp(tmpStr, "ACTIVE") ||
          !cmsUtl_strcmp(tmpStr, "STOPPING")) 
      {
         *provisionStatus = MTA_PROVISIONED;
      }
      /* retVal initialized to RETURN_OK applies here */
   }
   
   cmsLck_releaseLock();
   return retVal;
}

// This item's behaviour is TBD. We currently start provisioning automatically
INT mta_hal_start_provisioning(PMTAMGMT_MTA_PROVISIONING_PARAMS pParameters)
{
   return RETURN_OK;
}

/*  mta_hal_devResetNow: */
/**
* @description Set boolean value passed to reset MTA device
* @param BOOLEAN bResetValue - boolean value to reset the device
*
* @return The status of the operation.
* @retval RETURN_OK if successful.
* @retval RETURN_ERR if any error is detected
*
* @execution Synchronous.
* @sideeffect None.
*
* @note This function must not suspend and must not invoke any blocking system
* calls. It should probably just send a message to a driver event handler task.
*
*/
// Assume voice HAL only provides API for voice reboot
INT mta_hal_devResetNow(BOOLEAN bResetValue)
{
   unsigned int numReboots = 0;
   DAL_VOICE_PARMS parmsList = {0};

   if (bResetValue)
   {
      /* Acquire lock */
      cmsLck_acquireLock();

      // Map voice instance
      dalVoice_mapSpNumToSvcInst( 0, &parmsList.op[0] );

      // reset voice
      dalVoice_SetVoiceMsgReq(&parmsList, CMS_MSG_VOICE_RESTART);

      // Update reboot count
      dalVoice_GetNumVoiceReboots(&parmsList, &numReboots);
      numReboots++;
      dalVoice_SetNumVoiceReboots(&parmsList, numReboots);

      /* Release lock */
      cmsLck_releaseLock();
   }
   return RETURN_OK;
}

#else // TR-104v1 build. All functions are stubbed out and return error

INT mta_hal_GetDHCPInfo(PMTAMGMT_MTA_DHCP_INFO pInfo)
{
   return RETURN_ERR;
}

INT mta_hal_GetDHCPV6Info(PMTAMGMT_MTA_DHCPv6_INFO pInfo)
{
   return RETURN_ERR;
}

ULONG mta_hal_LineTableGetNumberOfEntries(void)
{
   return 0;
}

INT mta_hal_LineTableGetEntry(ULONG Index, PMTAMGMT_MTA_LINETABLE_INFO pEntry)
{
   return RETURN_ERR;
}

INT mta_hal_TriggerDiagnostics(ULONG Index)
{
   return RETURN_ERR;
}

INT mta_hal_GetCalls(ULONG InstanceNumber, ULONG *Count, PMTAMGMT_MTA_CALLS *ppCfg)
{
   return RETURN_ERR;
}

INT mta_hal_GetCALLP(ULONG LineNumber, PMTAMGMT_MTA_CALLP pCallp)
{
   return RETURN_ERR;
}

INT mta_hal_GetCallSignallingLogEnable(BOOLEAN *pBool)
{
   return RETURN_ERR;
}

INT mta_hal_SetCallSignallingLogEnable(BOOLEAN Bool)
{
   return RETURN_ERR;
}

INT mta_hal_ClearCallSignallingLog(BOOLEAN Bool)
{
   return RETURN_ERR;
}

INT mta_hal_GetMtaLog(ULONG *Count, PMTAMGMT_MTA_MTALOG_FULL *ppCfg)
{
   return RETURN_ERR;
}

INT mta_hal_Get_MTAResetCount(ULONG *resetcnt)
{
   return RETURN_ERR;
}

INT mta_hal_Get_LineResetCount(ULONG *resetcnt)
{
   return RETURN_ERR;
}

INT mta_hal_ClearCalls(ULONG InstanceNumber)
{
   return RETURN_ERR;
}

INT mta_hal_getDhcpStatus(MTAMGMT_MTA_STATUS *output_pIpv4status, MTAMGMT_MTA_STATUS *output_pIpv6status)
{
   return RETURN_ERR;
}

INT mta_hal_getConfigFileStatus(MTAMGMT_MTA_STATUS *poutput_status)
{
   return RETURN_ERR;
}

INT mta_hal_getLineRegisterStatus(MTAMGMT_MTA_STATUS *output_status_array, int array_size)
{
   return RETURN_ERR;
}

// Assume voice HAL only provides API for voice reboot
INT mta_hal_devResetNow(BOOLEAN bResetValue)
{
   return RETURN_ERR;
}

INT mta_hal_getMtaOperationalStatus(MTAMGMT_MTA_STATUS *operationalStatus)
{
   return RETURN_ERR;
}

INT mta_hal_start_provisioning(PMTAMGMT_MTA_PROVISIONING_PARAMS pParameters)
{
   return RETURN_ERR;
}

#endif /* DMP_VOICE_SERVICE_2 */

mta_hal_getLineRegisterStatus_callback lineRegisterStatusCb = NULL;

static void bcmmtahal_cb_line_reg_status_change(void)
{
   MTAMGMT_MTA_STATUS *pStatusArray = NULL;
   MTAMGMT_MTA_STATUS *pStatus = NULL;
   int lineNumEntries = 0;
   DAL_VOICE_PARMS parmsList;
   int  spInst, lineInst;
   char tmpStr[MAX_TMPSTR_LEN];

   memset( &parmsList, 0, sizeof(parmsList) );

   cmsLck_acquireLock();

   if (CMSRET_SUCCESS != dalVoice_mapSpNumToVpInst( 0, &spInst ))
   {
      bcmuLog_error("Error mapping voice service inst");
   }

   parmsList.op[0] = spInst;

#ifdef DMP_VOICE_SERVICE_2
   if (CMSRET_SUCCESS != dalVoice_GetNumOfLine( &parmsList, &lineNumEntries ))
#else
   if (CMSRET_SUCCESS != dalVoice_GetNumAccPerSrvProv( 0, &lineNumEntries ) )
#endif
   {
      bcmuLog_error("Error getting num voice lines");
   }

   if (lineNumEntries > 0)
   {
      pStatusArray = (MTAMGMT_MTA_STATUS *)malloc(lineNumEntries*sizeof(MTAMGMT_MTA_STATUS));
      memset(pStatusArray, 0, lineNumEntries*sizeof(MTAMGMT_MTA_STATUS));
      pStatus = pStatusArray;
   }
   else
   {
      cmsLck_releaseLock();
      return;
   }

   for (unsigned int i = 0; i < lineNumEntries; i++)
   {
      if(CMSRET_SUCCESS == dalVoice_mapAcntNumToLineInst( parmsList.op[0], i, &lineInst ))
      {
         parmsList.op[1] = lineInst;
#ifdef DMP_VOICE_SERVICE_2
         if (CMSRET_SUCCESS == dalVoice_GetSipClientStatus(&parmsList, tmpStr, MAX_TMPSTR_LEN ))
#else
         if (CMSRET_SUCCESS == dalVoice_GetVlVoipStatus(&parmsList, tmpStr, MAX_TMPSTR_LEN ))
#endif
         {
            if (!cmsUtl_strcmp(tmpStr, MDMVS_REGISTERING)
#ifdef DMP_VOICE_SERVICE_2
             || !cmsUtl_strcmp(tmpStr, MDMVS_DEREGISTERING)
#endif
               )
            {
               *pStatus = MTA_START;
            }
            else if (!cmsUtl_strcmp(tmpStr, MDMVS_UP))
            {
               *pStatus = MTA_COMPLETE;
            }
            else if (!cmsUtl_strcmp(tmpStr, MDMVS_DISABLED))
            {
               *pStatus = MTA_INIT;
            }
            else
            {
               *pStatus = MTA_ERROR;
            }
         }
         else
         {
            // Unable to obtain client status for some reason. Set error
            *pStatus = MTA_ERROR;
         }
      }
      else
      {
         // Unable to map line, set error
         *pStatus = MTA_ERROR;
      }

      pStatus++;
   }

   cmsLck_releaseLock();

   /* Call registered callback function */
   if (lineRegisterStatusCb)
   {
      lineRegisterStatusCb(pStatusArray, lineNumEntries);
   }

   free(pStatusArray);
}
void mta_hal_LineRegisterStatus_callback_register(mta_hal_getLineRegisterStatus_callback callback_proc)
{
   /* Save external call back */
   lineRegisterStatusCb = callback_proc;

   /* Register local callback handler */
   bcm_mta_hal_LineRegisterStatus_callback_register(bcmmtahal_cb_line_reg_status_change);

   return;
}

/* The following stub functions do not apply to BCA voice */
INT mta_hal_GetServiceFlow(ULONG* Count, PMTAMGMT_MTA_SERVICE_FLOW *ppCfg)
{
   return RETURN_ERR;
}
INT mta_hal_DectGetEnable(BOOLEAN *pBool)
{
   *pBool = FALSE;
   return RETURN_OK;
}
INT mta_hal_DectSetEnable(BOOLEAN bBool)
{
   return RETURN_ERR;
}
INT mta_hal_DectGetRegistrationMode(BOOLEAN* pBool)
{
   return RETURN_ERR;
}
INT mta_hal_DectSetRegistrationMode(BOOLEAN bBool)
{
   return RETURN_ERR;
}
INT mta_hal_DectDeregisterDectHandset(ULONG uValue)
{
   return RETURN_ERR;
}
INT mta_hal_GetDect(PMTAMGMT_MTA_DECT pDect)
{
   return RETURN_ERR;
}
INT mta_hal_GetDectPIN(char* pPINString)
{
   return RETURN_ERR;
}
INT mta_hal_SetDectPIN(char* pPINString)
{
   return RETURN_ERR;
}
INT mta_hal_GetHandsets(ULONG* pulCount, PMTAMGMT_MTA_HANDSETS_INFO* ppHandsets)
{
   return RETURN_ERR;
}
INT mta_hal_GetDSXLogs(ULONG *Count, PMTAMGMT_MTA_DSXLOG *ppDSXLog)
{
   return RETURN_ERR;
}
INT mta_hal_GetDSXLogEnable(BOOLEAN *pBool)
{
   *pBool = FALSE;
   return RETURN_OK;
}
INT mta_hal_SetDSXLogEnable(BOOLEAN Bool)
{
   return RETURN_ERR;
}
INT mta_hal_ClearDSXLog(BOOLEAN Bool)
{
   return RETURN_ERR;
}
INT mta_hal_BatteryGetInstalled(BOOLEAN* Val)
{
   return RETURN_ERR;
}
INT mta_hal_BatteryGetTotalCapacity(ULONG* Val)
{
   return RETURN_ERR;
}
INT mta_hal_BatteryGetActualCapacity(ULONG* Val)
{
   return RETURN_ERR;
}
INT mta_hal_BatteryGetRemainingCharge(ULONG* Val)
{
   return RETURN_ERR;
}
INT mta_hal_BatteryGetRemainingTime(ULONG* Val)
{
   return RETURN_ERR;
}
INT mta_hal_BatteryGetNumberofCycles(ULONG* Val)
{
   return RETURN_ERR;
}
INT mta_hal_BatteryGetPowerStatus(CHAR *Val, ULONG *len)
{
   return RETURN_ERR;
}
INT mta_hal_BatteryGetCondition(CHAR *Val, ULONG *len)
{
   return RETURN_ERR;
}
INT mta_hal_BatteryGetStatus(CHAR* Val, ULONG *len)
{
   return RETURN_ERR;
}
INT mta_hal_BatteryGetLife(CHAR* Val, ULONG *len)
{
   return RETURN_ERR;
}
INT mta_hal_BatteryGetInfo(PMTAMGMT_MTA_BATTERY_INFO pInfo)
{
   return RETURN_ERR;
}
INT mta_hal_BatteryGetPowerSavingModeStatus(ULONG *pValue)
{
   return RETURN_ERR;
}
