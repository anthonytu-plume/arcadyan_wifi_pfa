/****************************************************************************
Copyright (c) 2000-2012 Broadcom Corporation

<:label-BRCM:2000:proprietary:voice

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
****************************************************************************/

/* Standard Include */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Voice App Includes */
#include <voiceCfg.h>
#include <voiceLog.h>

/* Userspace Endpoint API */
#include <endpoint_api.h>

#define PROVTEST_MAX_SIZE           1024
#define PROVTEST_END_DELIMITER      "."



#define STRTOK_R_MACRO( retVal, arg1, arg2, arg3 ) \
{                                                  \
   retVal = strtok_r( arg1, arg2, arg3 );          \
   if ( retVal == NULL )                           \
   {                                               \
      printf("Wrong number of arguments \n");      \
      ret = -1;                                    \
      goto error;                                  \
   }                                               \
}

static int endptprov_cmdValue(EPPROV cmd, char * pToken, unsigned char * pValueArray)
{
   int bytesUsed = 0;
   int value = atoi(pToken);

   bytesUsed = sizeof(int);
   memcpy(pValueArray, &value, bytesUsed);

   return( bytesUsed );
}

void endptprov_help()
{
   VOICE_LOG(( "syntax:" ));
   VOICE_LOG(( "  voice eptprov get <lineId> <provId>" ));
   VOICE_LOG(( "  voice eptprov set <lineId> <provId> <value1> <value2> ... <valueN> %s", PROVTEST_END_DELIMITER ));
   VOICE_LOG((  "  NOTE:" ));
   VOICE_LOG(( "  - The value for provId should be taken from the enum EPPROV available in endpoint_api.h" ));
   VOICE_LOG((  "  - Make sure you add \"%s\" as end character for the set command \n", PROVTEST_END_DELIMITER ));
}

int endptprov( char * cmdLine )
{
   int            i;
   char *pToken = NULL, *pLast = NULL;
   int            setOperation = 0;
   char           buffer[PROVTEST_MAX_SIZE];
   int            ret = 0;
   int            line;
   EPPROV         provId;
   unsigned char* provValue = NULL;
   int            provValueSize = 0;

   strncpy(buffer, cmdLine, PROVTEST_MAX_SIZE-1);

   /* Process the provisioning operation (set or get) */
   STRTOK_R_MACRO( pToken, buffer, " ", &pLast );
   if ( (strncmp( pToken, "set", sizeof("set") ) == 0) || (strncmp( pToken, "set", sizeof("set") ) == 0) )
   {
      setOperation = 1;
   }
   else
   if ( strncmp( pToken, "get", sizeof("get") ) == 0 )
   {
      setOperation = 0;
   }
   else
   {
      VOICE_LOGERROR(( "Specify set or get as provisioning operation \n" ));
      endptprov_help();
      return( -1 );
   }

   /* Process the line id */
   STRTOK_R_MACRO( pToken, NULL, " ", &pLast );
   line = atoi( pToken );
   if ( (line < 0) || (line > VOICE_MAX_PHYS_ENDPT) )
   {
      VOICE_LOGERROR(( "Specify a line id between 0 and %d \n", VOICE_MAX_PHYS_ENDPT ));
      endptprov_help();
      return( -1 );
   }

   /* Process the provisioning item id */
   STRTOK_R_MACRO( pToken, NULL, " ", &pLast );
   provId = atoi( pToken );
   if ( line >= EPPROV_LastItem )
   {
      VOICE_LOGERROR(( "Specify a provisioning id between 0 and %d \n", EPPROV_LastItem ));
      endptprov_help();
      return( -1 );
   }

   provValue = calloc( PROVTEST_MAX_SIZE, 1 );

   /*
   ** This is the main code that performs SET or GET operation
   ** for a provisionable item in the endpoint.
   */
   if ( setOperation )
   {
      /* Process the provisioning values */
      STRTOK_R_MACRO( pToken, NULL, " ", &pLast );

      /*
      ** Parse until reaching the end delimiter and fill in
      ** the provisioning data buffer that needs to be passed to the endpoint
      */
      while (  (provValueSize < PROVTEST_MAX_SIZE) &&
               (strncmp( pToken, PROVTEST_END_DELIMITER, sizeof(PROVTEST_END_DELIMITER) ) != 0 )
             )
      {
         /* Each command has its own interpretation of the token */
         provValueSize += endptprov_cmdValue(provId, pToken, provValue);
         STRTOK_R_MACRO( pToken, NULL, " ", &pLast );
      }

      VOICE_LOGINFO(( "Executing set operation for line %d provId %d", line, provId ));
      if ( vrgEndptProvSet( line, provId, provValue, provValueSize ) == EPSTATUS_SUCCESS )
      {
         VOICE_LOGINFO(("vrgEndptProvSet executed successfully." ));
      }
      else
      {
         VOICE_LOGERROR(( "vrgEndptProvSet couldn't execute successfully" ));
      }
   }
   else
   {
      VOICE_LOGINFO(( "Executing get operation for line %d provId %d", line, provId ));
      if ( vrgEndptProvGet( line, provId, provValue, PROVTEST_MAX_SIZE ) == EPSTATUS_SUCCESS )
      {
         VOICE_LOGINFO(("vrgEndptProvSet executed successfully." ));
         VOICE_LOGDEBUG(("vrgEndptProvGet returned:"));
         for ( i = 0; i < PROVTEST_MAX_SIZE; i++ )
         {
            VOICE_LOGDEBUG(("0x%02X ", ((unsigned char*)provValue)[i] ));
         }
      }
      else
      {
         VOICE_LOGERROR(( "%s: Couldn't get provisioning value for provId %d \n", __FUNCTION__, provId ));
      }
   }

error:
   if( provValue != NULL)
   {
       free( provValue );
   }
   return( ret );
}
