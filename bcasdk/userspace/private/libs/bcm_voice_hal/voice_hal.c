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

/*!\file voice_hal.c
 * \brief Implementation of the (RDK) Voice HAL. (includes both MTA and
 *        telco voice?  We could split into multiple files if there is too
 *        much code for 1 file.)
 */

#include <pthread.h>
#include <errno.h>
#include <semaphore.h>

#include "sysutil.h"
#include "bcm_comp_md.h"
#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "bcm_generic_hal.h"
#include "voice_hal_private.h"

#include "cms_core.h"
#include "cms_util.h"

/* call back storage - used by callback thread */
callBackCtrlBlkType callBackCtrlBlk = { PTHREAD_MUTEX_INITIALIZER, /* lock                     */
                                        NULL,                      /* cbSubIfInfo              */
                                        NULL,                      /* cbSetFwRule              */
                                        NULL,                      /* cbGetCertInfo            */
                                        NULL,                      /* lineRegisterStatusCbFunc */
                                        NULL };                    /* cbPublishKeyValue        */

/* Synchronization semaphore to ensure thread starts before returning */
sem_t semVoiceHalInit;
static int voice_hal_init_called = 0;
static pthread_t voice_cb_tid;

/******************************************************************************
* FUNCTION:   getMacAddrForIface
*
* PURPOSE:    Get MAC address ASCII string for the specified interface.
*             If no MAC address can be found, the buffer is not modified.
*
* PARAMETERS: pIfName     - Pointer to interface name
*             pMacAddr    - Buffer for MAC address string
*             macAddrSz   - Buffer size
*
* RETURNS:    None
*
* NOTE:       The MAC address will be of form:
*             AABBCCDDEEFF
*             Example: 12:34:56:ab:cd:ef would be "123456ABCDEF"
*
*             MAC address is read from Linux filesystem at:
*             /sys/class/net/<intfName>/address
*
*             Minimum size for macAddrSz is 13 (12 chars + 1 NULL)
*****************************************************************************/
/* Minimum MAC address ascii buffer size (12 characters + 1 NULL character) */
#define MACADDR_ASCII_BUF_MIN_SIZE        13
/* MAC address ascii length (just the 12 characters) */
#define MACADDR_ASCII_LEN                 (MACADDR_ASCII_BUF_MIN_SIZE-1)
/* Max local string size */
#define MAX_STR                           128
static void getMacAddrForIface(char *pIfName,
                               char *pMacAddr,
                               int macAddrSz)
{
   if ( !pMacAddr )
   {
      bcmuLog_error( "pMacAddr is NULL" );
      return;
   }

   if ( macAddrSz < MACADDR_ASCII_BUF_MIN_SIZE )
   {
      bcmuLog_error( "macAddrSz = %d, must be >= %d", macAddrSz, MACADDR_ASCII_BUF_MIN_SIZE );
      return;
   }
   
   if ( !pIfName || pIfName[0] == '\0' )
   {
      bcmuLog_error( "intfName is empty! Cannot get MAC address" );
      return;
   }

   /* Now we have a valid interface name, can read MAC address of that interface
    * in Linux by reading /sys/class/net/<intfName>/address
    */
   char intfFile[ MAX_STR ] = { 0 };

   int intfFileLen = snprintf( intfFile, sizeof(intfFile), "/sys/class/net/%s/address", pIfName );
   if ( intfFileLen < 0 || intfFileLen >= sizeof(intfFile) )
   {
      bcmuLog_error( "error line=%u snprintf truncation attempt to write %d bytes into buf size=%d",
                     __LINE__,
                     intfFileLen,
                     macAddrSz );
      return;
   }

   FILE *fp = fopen( intfFile, "r" );
   if ( NULL == fp )
   {
      /* Sometimes this function is called too early and the system is not ready yet.
       * Do not print an error here. */
      bcmuLog_notice( "cannot open file [%s]. Cannot get MAC address", intfFile );
      return;
   }

   /* Read from the file into macAddrTmp, file contains MAC address */
   char macAddrTmp[ MAX_STR ] = { 0 };
   fgets( macAddrTmp, sizeof(macAddrTmp), fp );
   fclose(fp);

   /* Remove trailing '\n' */
   int macAddrLen = strnlen(macAddrTmp, sizeof(macAddrTmp));
   if ( macAddrLen > 0 )
   {
      macAddrTmp[ macAddrLen - 1 ] = '\0';
   }
   if ( macAddrLen < ( MACADDR_ASCII_LEN + 5 ) ) /* 12 ASCII chacters plus 5 ':' */
   {
      bcmuLog_error( "wrong size read to get MAC address. Len=%d, expecting %d",
                     macAddrLen, ( MACADDR_ASCII_LEN + 5 ) );
      return;
   }

   bcmuLog_debug( "Read [%s] from file=[%s]", macAddrTmp, intfFile );

   /* Remove ":" from macAddrTmp, make characters upper-case, copy to macAddr */
   memset( pMacAddr, 0, macAddrSz );
   char *pRead = macAddrTmp;
   uint32_t writeIdx = 0;
   while (*pRead)
   {
      if (isalnum(*pRead) && *pRead != ':')
      {
         pMacAddr[writeIdx++] = toupper(*pRead);
         if ( writeIdx >= macAddrSz )
         {
            pMacAddr[macAddrSz-1] = '\0';
            writeIdx--;
            break;
         }
      }
      pRead++;
   }
   pMacAddr[writeIdx] = '\0';

   if ( strlen( pMacAddr ) != MACADDR_ASCII_LEN )
   {
      bcmuLog_error( "wrong size for pMacAddr. Len=%d, expecting %d",
                     strlen( pMacAddr ), MACADDR_ASCII_LEN );
   }
}


/* ---- External Functions ------------------------------------ */

uint8_t bcmvoicesys_init(void)
{
   int rc;

   if (voice_hal_init_called)
   {
      bcmuLog_notice("already initialized");
      return 1;
   }
   else
   {
      voice_hal_init_called = 1;
   }

   // Since this is a multi-threaded app, add threadId to log lines.
   bcmuLog_setHdrMask(BCMULOG_DEFAULT_HDRMASK|BCMULOG_HDRMASK_THREAD_ID);

   // Set logLevel for all threads.
   bcmuLog_setLevel(BCMULOG_DEFAULT_LEVEL);
   
   // Set my per-thread logLevel and create EID to threadId mapping.
   bcmuLog_setLevelEx(BCMULOG_DEFAULT_LEVEL, sysUtl_getThreadId(), EID_VOICE_MD);

   /* Initialize semaphore to wait for voice callback thread to complete */
   sem_init(&semVoiceHalInit, 0 , 0);

   // Create thread to handle async events and callbacks.
   rc = pthread_create(&voice_cb_tid, NULL, voice_cb_thread_main, NULL);
   if (rc != 0)
   {
      bcmuLog_error("pthread_create failed, errno=%d", errno);
      sem_destroy(&semVoiceHalInit);
      return 0;
   }

   /* Wait for initialization to complete */
   sem_wait(&semVoiceHalInit);

   /* Done with voice callback semaphore */
   sem_destroy(&semVoiceHalInit);

   bcmuLog_notice("initialized and created callback thread.");

   return 1;
}

uint8_t bcmvoicesys_hal_register_cb(BCMVOICESYS_CB_SUBS_IF_INFO cbSubIfInfo,
                                    BCMVOICESYS_CB_SET_FIREWALL_RULE cbSetFwRule,
                                    BCMVOICESYS_CB_GET_CERT_INFO cbGetCertInfo)
{
   pthread_mutex_lock(&callBackCtrlBlk.lock);

   callBackCtrlBlk.cbSubIfInfo   = cbSubIfInfo;
   callBackCtrlBlk.cbSetFwRule   = cbSetFwRule;
   callBackCtrlBlk.cbGetCertInfo = cbGetCertInfo;

   pthread_mutex_unlock(&callBackCtrlBlk.lock);

   return 1;
}

uint8_t bcmvoicesys_hal_interface_info_notify(BcmVoiceSysInterfaceInfoType *pInfo)
{
   VoiceSysAccessObject *pObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_UNKNOWN_ERROR;

   if (!pInfo)
   {
      cmsLog_error("pInfo cannot be NULL");
      return 0;
   }

   bcmuLog_notice("intfName(%s)", pInfo->intfName);

   cmsLck_acquireLock();

   /* get the first object */
   ret = cmsObj_getNext(MDMOID_VOICE_SYS_ACCESS, &iidStack, (void **) &pObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get MDMOID_VOICE_SYS_ACCESS object, ret=%d", ret);
      cmsLck_releaseLock();
      return 0;
   }

   /* If the IF name matches, store it */
   if (pObj->X_BROADCOM_COM_IfName && !strcmp(pInfo->intfName, pObj->X_BROADCOM_COM_IfName))
   {
      char *prefix = NULL;

      /* Get MAC address - TBD: bcm_voice_sys_hal should be updated to include this param */
      char macAddr[MACADDR_ASCII_BUF_MIN_SIZE] = { 0 };
      getMacAddrForIface(pInfo->intfName, macAddr, sizeof(macAddr));

      /* Save interface info */
      pObj->X_BROADCOM_COM_IsPhyUp = pInfo->isPhyUp;
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_MacAddress         , macAddr);

      pObj->X_BROADCOM_COM_IsIpv4Up = pInfo->isIpv4Up;
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv4Addr           , pInfo->ipv4Addr);
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv4NextServerIp   , pInfo->v4NextServerIp  );
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv4ServerHostName , pInfo->v4ServerHostName);
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv4BootFileName   , pInfo->v4BootFileName  );
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv4DnsServers     , pInfo->v4DnsServers);
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv4LogServerIp    , pInfo->v4LogServerIp   );
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv4HostName       , pInfo->v4HostName      );
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv4DomainName     , pInfo->v4DomainName    );
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv4ProvServer     , pInfo->v4ProvServer    );

      pObj->X_BROADCOM_COM_IsIpv6Up = pInfo->isIpv6Up;
      /* Need to remove prefix from IPv6 address */
      prefix = strchr(pInfo->ipv6GlobalAddr, '/');
      if (prefix)
      {
         *prefix = '\0';
      }
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv6Addr           , pInfo->ipv6GlobalAddr);
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv6TftpServerIp   , pInfo->v6TftpServerIp  );
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv6TftpFileName   , pInfo->v6TftpFileName  );
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv6SyslogServerIp , pInfo->v6SyslogServerIp);
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv6ProvServerIp   , pInfo->v6ProvServerIp  );
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv6DnsServers     , pInfo->v6DnsServers);
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv6DomainName     , pInfo->v6DomainName    );
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv6ClientFqdn     , pInfo->v6ClientFqdn    );

      ret = cmsObj_set((void *)pObj, &iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error( "could not set MDMOID_VOICE_SYS_ACCESS object, ret=%d", ret);
      }
   }

   cmsLck_releaseLock();

   /* Free object */
   cmsObj_free((void **) &pObj);

   return 1;
}

uint8_t bcmvoicesys_hal_get_pktcbl_capabilities(BcmVoiceSysPktcblCapType *pCap)
{
   pCap->pktcblVersion = 2;       /* Suboption  1: PacketCable Version                                  */
   pCap->numEndpoints = 2;        /* Suboption  2: Number Of Telephony Endpoints                        */
   pCap->tgtSupport = 0;          /* Suboption  3: TGT Support                                          */
   pCap->httpDownload = 0;        /* Suboption  4: HTTP Download File Access Method Support             */
   pCap->nvramInfoStorage = 1;    /* Suboption  9: NVRAM Ticket/Ticket Information Storage Support      */
                                  /* Suboption 11: Supported CODEC(s)                                   */
   pCap->supportedCodecsLen = 11;    /*            - support 11 codecs - from XB7 reference             */
   pCap->supportedCodecs[0] = 0x06;  /*            - PCMU                                               */
   pCap->supportedCodecs[1] = 0x09;  /*            - PCMA                                               */
   pCap->supportedCodecs[2] = 0x0E;  /*            - unknown                                            */
   pCap->supportedCodecs[3] = 0x15;  /*            - unknown                                            */
   pCap->supportedCodecs[4] = 0x16;  /*            - unknown                                            */
   pCap->supportedCodecs[5] = 0x0D;  /*            - T.38 fax relay                                     */
   pCap->supportedCodecs[6] = 0x14;  /*            - unknown                                            */
   pCap->supportedCodecs[7] = 0x08;  /*            - G.728                                              */
   pCap->supportedCodecs[8] = 0x03;  /*            - G.729                                              */
   pCap->supportedCodecs[9] = 0x05;  /*            - G.729E                                             */
   pCap->supportedCodecs[10] = 0x0F; /*            - unknown                                            */
   pCap->silenceSuppression = 1;  /* Suboption 12: Silence Suppression Support                          */
   pCap->echoCancellation = 1;    /* Suboption 13: Echo Cancellation Support                            */
   pCap->ugsAd = 1;               /* Suboption 15: UGS-AD Support                                       */
   pCap->ifIndexStart = 9;        /* Suboption 16: MTA's "ifIndex" starting number in "ifTable"         */
   pCap->supportedProvFlow = 4;   /* Suboption 18: Supported Provisioning Flows                         */
   pCap->t38Version = 1;          /* Suboption 19: T38 Version Support                                  */
   pCap->t38ErrorCorrection = 1;  /* Suboption 20: T38 Error Correction Support                         */
   pCap->rfc2833 = 1;             /* Suboption 21: RFC2833 DTMF Support                                 */
   pCap->voiceMetrics = 1;        /* Suboption 22: Voice Metrics Support                                */
                                  /* Suboption 23: Device MIB Support                                   */
   pCap->supportedMibsLen = 3;    /*               - binary size                                        */
   pCap->supportedMibs[0] = 0x02; /*               - size, 2 bytes                                      */
   pCap->supportedMibs[1] = 0x00; /*               - CableLab MIBs                                      */
   pCap->supportedMibs[2] = 0x3F; /*               - All PacketCable 1.5 MIBs                           */
   pCap->multiGrants = 0;         /* Suboption 24: Multiple Grants Per Interval Support                 */
   pCap->v_152 = 0;               /* Suboption 25: V.152 Support                                        */
   pCap->certBootstrapping = 0;   /* Suboption 26: Certificate Bootstrapping Support                    */
   pCap->ipAddrProvCap = 1;       /* Suboption 38: IP Address Provisioning Capability - IPv4            */

   return 1;
}

/* BCM Generic HAL */
int generic_hal_register_cb(publishKeyValueFp cbPublishKeyValue)
{
   pthread_mutex_lock(&callBackCtrlBlk.lock);

   callBackCtrlBlk.cbPublishKeyValue = cbPublishKeyValue;

   pthread_mutex_unlock(&callBackCtrlBlk.lock);

   return 1;
}

/* BCM MTA HAL */
uint8_t bcm_mta_hal_LineRegisterStatus_callback_register(BCMMTAHAL_CB_LINE_REG_STATUS_CHANGE callback_proc)
{
   bcmuLog_notice("got cbFunc at %p", callback_proc);

   pthread_mutex_lock(&callBackCtrlBlk.lock);

   callBackCtrlBlk.lineRegisterStatusCbFunc = callback_proc;

   pthread_mutex_unlock(&callBackCtrlBlk.lock);

   return 1;
}
