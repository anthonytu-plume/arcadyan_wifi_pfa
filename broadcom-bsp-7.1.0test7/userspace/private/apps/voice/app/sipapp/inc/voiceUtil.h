/****************************************************************************
*
* <:copyright-BRCM:2000:proprietary:sip
* 
*    Copyright (c) 2000 Broadcom 
*    All Rights Reserved
* 
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
* 
*  Except as expressly set forth in the Authorized License,
* 
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
* 
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
* 
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
* :>
*
****************************************************************************
*    Filename: voiceUtil.h
*    Creation Date: 2000 14 June 2000 (v0.00)
*    VSS Info:
*        $Revision: 8 $
*        $Date: 5/10/01 11:28a $
*
****************************************************************************
*    Description:
*
*      This file contains the API for the voice utility functions.
*
****************************************************************************/

#ifndef _VOICE_UTIL_H_
#define _VOICE_UTIL_H_

/* ---- Includes  -------------------------------------------- */
#include <stdio.h>
#include <env.h>
#include <cms.h>
#include <cms_msg.h>

#include <bosTypes.h>
#include <bosIpAddr.h>
#include <voiceLog.h>

/* ---- Constants and Macros ---------------------------------- */
#define MUTEX_ACQUIRE( mutex, mutexName )   \
{                                           \
   BOS_STATUS  bosStatus;                   \
   BOS_MUTEX*  tempmutex = &( mutex );      \
   bosStatus = bosMutexAcquire( tempmutex );\
   if( bosStatus != BOS_STATUS_OK )         \
   {                                        \
      voiceLogErr( "Failed to acquire %s mutex at line %u - error code (%d)", \
         mutexName, __LINE__, bosStatus );  \
      return BOS_STATUS_ERR;                \
   }                                        \
}

#define MUTEX_RELEASE( mutex, mutexName )   \
{                                           \
   BOS_STATUS  bosStatus;                   \
   BOS_MUTEX*  tempmutex = &( mutex );      \
   bosStatus = bosMutexRelease( tempmutex );\
   if( bosStatus != BOS_STATUS_OK )         \
   {                                        \
      voiceLogErr( "Failed to release %s mutex at line %u - error code (%d)", \
         mutexName, __LINE__, bosStatus );  \
      return BOS_STATUS_ERR;                \
   }                                        \
}

#define MUTEX_ACQUIRE_NORET( mutex, mutexName ) \
{                                           \
   BOS_STATUS  bosStatus;                   \
   BOS_MUTEX*  tempmutex = &( mutex );      \
   bosStatus = bosMutexAcquire( tempmutex );\
   if( bosStatus != BOS_STATUS_OK )         \
   {                                        \
      voiceLogErr( "Failed to acquire %s mutex at line %u - error code (%d)", \
         mutexName, __LINE__, bosStatus );  \
      return;                               \
   }                                        \
}

#define MUTEX_RELEASE_NORET( mutex, mutexName ) \
{                                           \
   BOS_STATUS  bosStatus;                   \
   BOS_MUTEX*  tempmutex = &( mutex );      \
   bosStatus = bosMutexRelease( tempmutex );\
   if( bosStatus != BOS_STATUS_OK )         \
   {                                        \
      voiceLogErr( "Failed to release %s mutex at line %u - error code (%d)", \
         mutexName, __LINE__, bosStatus );  \
      return;                               \
   }                                        \
}

#ifdef BRCM_VOICE_MEM_DEBUG
#define cm_free(arg)                      mdbg_free(arg, __FILE__, __LINE__ )
#define cm_alloc(arg)                     mdbg_calloc(1, arg, __FILE__, __LINE__)    /* zero initialized */
#else
#define cm_free(arg)                      free(arg)
#define cm_alloc(arg)                     calloc(1, arg) /* zero initialized */
#endif /* BRCM_VOICE_MEM_DEBUG */

/* ---- Functions  -------------------------------------------- */

/******************************************************************************
* FUNCTION: provDefaultsOnLocaleChange
*
* PURPOSE:   To reset the endpoint provisioning table to its locale's defaults
*            on a locale change
*
* PARAMETERS:
*
* RETURNS:    None
*
* NOTE:
*****************************************************************************/
void provDefaultsOnLocaleChange();

/******************************************************************************
* FUNCTION: registerInterestInEvent
*
* PURPOSE:   Register interest in a CMS event
*
* PARAMETERS:  msgType       - Message type ( i.e register or unregister )
*              positive      - 1=Register, 0=Unregister
*              *msgData      - data pointer
*              msgDataLen    - data length
*
* RETURNS:    None
*
* NOTE:
*****************************************************************************/
void registerInterestInEvent(CmsMsgType msgType, UBOOL8 positive, void *msgData, UINT32 msgDataLen);

/*****************************************************************************
* FUNCTION:    convertStringToBool
*
* PURPOSE:     Convert string to boolean
*
* PARAMETERS:  input - NULL terminated string pointer
*
* RETURNS:     TRUE if the string describes a 'true' state.  FALSE otherwise.
*
* NOTE:
*****************************************************************************/
BOS_BOOL convertStringToBool( const char *input );

/*****************************************************************************
* FUNCTION:    voiceUtilLoadCustomProfile
*
* PURPOSE:     Load a custom profile to MDM if it is configured and available.
*
* PARAMETERS:  None
*
* RETURNS:     None
*
* NOTE:        This function will sequentially load all items from the custom
*              profile file.  This may take some time to execute and should
*              only be called when the system is not waiting on external
*              events.
*
*              This function is called before loglevels are properly set.
*
*              It is assumed that the calling function has NOT acquired
*              the CMS lock.
*
*              Format of the custom profile file:
*                - List of TR104 paths and their values.  Instance numbers
*                  are interpreted as indexes, not instance IDs.  '0' is
*                  used to indicate that ALL instances of the given path
*                  should be updated.
*                - Comments are supported and are denoted by a '#' character
*                - Empty lines are supported and are ignored
*                - Example:
*                  # This is a comment
*                  Device.Services.VoiceService.1.SIP.Client.0.X_BROADCOM_COM_InitRegDelay 300
*                  Device.Services.VoiceService.1.SIP.Network.1.RegisterExpires 600
*****************************************************************************/
void voiceUtilLoadCustomProfile();

/*****************************************************************************
* FUNCTION:    voiceUtilFinishAdjustForVoiceHardware
*
* PURPOSE:     Initializes the MDM with the supported codecs.
*
* PARAMETERS:  none
*
* RETURNS:     CMSRET_SUCCESS is retrieving data from MDM is successful. 
*              CMSRET_UNKNOWN_ERROR othrewise.
*
* NOTE:
*****************************************************************************/
CmsRet voiceUtilFinishAdjustForVoiceHardware();

/*****************************************************************************
* FUNCTION:    voiceUtilGetBoundIfaceName
*
* PURPOSE:     Get the bound interface name from the MDM.
*
* PARAMETERS:  ifname - buffer to fill the bound interface name with
*              ifnameLen - size of ifname buffer
*
* RETURNS:     BOS_TRUE if ifname buffer populated with bound interface name
*              BOS_FALSE otherwise
*
* NOTE:        This function assumes the calling function does NOT have
*              the CMS lock.
*****************************************************************************/
BOS_BOOL voiceUtilGetBoundIfaceName( char *ifname, int ifnameLen );

/*****************************************************************************
* FUNCTION:    voiceUtilGetMacAddrForBoundIface
*
* PURPOSE:     Get the MAC address of the current bound interface.
*
* PARAMETERS:  macAddr - buffer to fill the MAC address with
*              macAddrLen - size of macAddr buffer
*
* RETURNS:     BOS_TRUE if macAddr buffer populated with MAC address
*              BOS_FALSE otherwise
*
* NOTE:        This function assumes the calling function does NOT have
*              the CMS lock.
*
*              The MAC address is returned as ASCII (NULL-terminated) string
*              without ':' character.  Example:
*              ABCDEF012345
*****************************************************************************/
BOS_BOOL voiceUtilGetMacAddrForBoundIface( char *macAddr, int macAddrLen );

/*****************************************************************************
** FUNCTION:   voiceUtilGenerateIpBasedPublicId
**
** PURPOSE:    Generate public ID (IMPU) based on bound IP address.
**
** PARAMETERS: vpInst - voice profile instance number
**             account- sip account number
**             pubId  - buffer that will contain the generated public ID
**             maxLen - size of pubId buffer
**
** RETURNS:    BOS_TRUE if successful
**             BOS_FALSE otherwise
**
** NOTE:       The IP address-based public ID will be of form:
**             XYYY
**             where X = sip account number (starts at 1)
**             where Y = the decimal suffix of last octet of bound IP address
**                       padded to 3 digits
**                       Example: 192.168.1.15 would be Y = "015"
**
**             It is assumed that the calling function has NOT acquired
**             the CMS lock.
******************************************************************************/
BOS_BOOL voiceUtilGenerateIpBasedPublicId( int vpInst, int account, char *pubId, int maxLen );

/**********************************************************************************
** FUNCTION:   voiceUtilIsPktcblMode
**
** PURPOSE:    Helper function to see if the mode is PKTCBL.
**
** PARAMETERS: None
**
** RETURNS:    BOS_TRUE if in PKTCBL mode, BOS_FALSE otherwise.
**
** NOTE:       It is assumed that the calling function has NOT acquired
**             the CMS lock.
***********************************************************************************/
BOS_BOOL voiceUtilIsPktcblMode();

/**********************************************************************************
** FUNCTION:   voiceUtilIsComcastMode
**
** PURPOSE:    Helper function to see if the mode is Comcast.
**
** PARAMETERS: None
**
** RETURNS:    BOS_TRUE if in Comcast mode, BOS_FALSE otherwise.
**
** NOTE:       It is assumed that the calling function has NOT acquired
**             the CMS lock.
***********************************************************************************/
BOS_BOOL voiceUtilIsComcastMode();

/*****************************************************************************
** FUNCTION:   voiceUtilGetIpAddressString
**
** PURPOSE:    Checks if the input contains a valid IP address
**             and if yes, copies it to output. If not, does a resolution
**             on input, parses the query result, obtains an IP address 
**             from it and copies it to output
**
** PARAMETERS: input - input string to check/resolve
**             result - resulting IP address if successful
**             length - length of result buffer
**             ipFamily - IP address family to use for resolving
**
** RETURNS:    BOS_TRUE if check and conversion is successful
**             BOS_FALSE otherwise
**
** NOTE:
**
******************************************************************************/
BOS_BOOL voiceUtilGetIpAddressString( char *input, char *result, unsigned int length, BOS_IP_ADDRESS_TYPE ipFamily );

/*****************************************************************************
** FUNCTION:   voiceUtilMakeQuotedString
**
** PURPOSE:    Adds quotes (") around an existing string.  If the input
**             string is empty or there is not enough space in the
**             input buffer (bufLen) for 2 additional quotes, this function
**             will return BOS_FALSE.
**
** PARAMETERS: input - input string to add quotes around
**             bufLen - length of input buffer
**
** RETURNS:    BOS_TRUE if input string was "quoted" (i.e. quotes around input
**             string placed successfully)
**             BOS_FALSE otherwise
**
** NOTE:       The quotes are added to the buffer "in-place" (i.e. the calling
**             function can access the string via input pointer after this
**             function call).
**
******************************************************************************/
BOS_BOOL voiceUtilMakeQuotedString( char *input, unsigned int bufLen );

/**********************************************************************************
* FUNCTION:   voiceUtilGetCustomProfile
*
* PURPOSE:    Function to get custom profile from MDM.
*
* PARAMETERS: custProf - buffer to copy custom profile into
*             profLen - length of custProf buffer
*
* RETURNS:    Nothing.
*
* NOTE:       None
***********************************************************************************/
void voiceUtilGetCustomProfile( char *custProf, BOS_UINT32 profLen );

/**********************************************************************************
* FUNCTION:   voiceUtilCheckValidShellString
*
* PURPOSE:    Check if a string is valid for shell commands.
*
* PARAMETERS: str - string to check (must be NULL terminated)
*
* RETURNS:    1 if string is valid, 0 otherwise.
*
* NOTE:       None
***********************************************************************************/
int voiceUtilCheckValidShellString( char *str );

#endif /* _VOICE_UTIL_H_ */
