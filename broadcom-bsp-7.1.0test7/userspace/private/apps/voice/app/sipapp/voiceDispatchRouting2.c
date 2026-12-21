/****************************************************************************
*
*  <:copyright-BRCM:2010-2012:proprietary:sip
*  
*     Copyright (c) 2010-2012 Broadcom 
*     All Rights Reserved
*  
*   This program is the proprietary software of Broadcom and/or its
*   licensors, and may only be used, duplicated, modified or distributed pursuant
*   to the terms and conditions of a separate, written license agreement executed
*   between you and Broadcom (an "Authorized License").  Except as set forth in
*   an Authorized License, Broadcom grants no license (express or implied), right
*   to use, or waiver of any kind with respect to the Software, and Broadcom
*   expressly reserves all rights in and to the Software and all intellectual
*   property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*   NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*   BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*  
*   Except as expressly set forth in the Authorized License,
*  
*   1. This program, including its structure, sequence and organization,
*      constitutes the valuable trade secrets of Broadcom, and you shall use
*      all reasonable efforts to protect the confidentiality thereof, and to
*      use this information only in connection with your use of Broadcom
*      integrated circuit products.
*  
*   2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*      AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*      WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*      RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*      ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*      FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*      COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*      TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*      PERFORMANCE OF THE SOFTWARE.
*  
*   3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*      ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*      INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*      WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*      IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*      OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*      SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*      SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*      LIMITED REMEDY.
* :>
*****************************************************************************
*
*    Filename: voiceDispatchRouting.c
*
****************************************************************************
*    Description:
*
*     This file implements API for call manager routing
*
****************************************************************************/

/* ---- Include Files ---------------------------------------------------- */

#include <assert.h>

#include <endpoint_api.h>
#include <cms.h>
#include <cms_util.h>
#include <cmslock.h>
#include <dal_voice.h>
#include <cmgrApi.h>

#include <voiceUtil.h>
#include <voiceDispatch.h>
#include <voiceDispatchRouting2.h>
#include <voiceDispatchPrivate.h>

/* ---- Private Macros --------------------------------------------------- */

#define DISP_MUTEX_ACQUIRE( mutex )                   \
{                                                     \
   BOS_STATUS  bosMutexStatus;                        \
   BOS_MUTEX*  tempmutex = &( mutex );                \
   bosMutexStatus = bosMutexAcquire( tempmutex );     \
   if( bosMutexStatus != BOS_STATUS_OK )              \
   {                                                  \
      DISP_LOGERROR(( "Failed to acquire DISP mutex - error code (%d)", bosMutexStatus ));   \
      assert( 0 );                                    \
   }                                                  \
}

#define DISP_MUTEX_RELEASE( mutex )                   \
{                                                     \
   BOS_STATUS  bosMutexStatus;                        \
   BOS_MUTEX*  tempmutex = &( mutex );                \
   bosMutexStatus = bosMutexRelease( tempmutex );     \
   if( bosMutexStatus != BOS_STATUS_OK )              \
   {                                                  \
      DISP_LOGERROR(( "Failed to release DISP mutex - error code (%d)", bosMutexStatus ));   \
      assert( 0 );                                    \
   }                                                  \
}

/* ---- Private Variables ------------------------------------------------ */

static CFGROUTINGTABLE dispRoutingTable[CMGRCFG_MAX_LINE_ASSOCIATIONS];
static BOS_UINT32      uRoutingTableLength = 0;

/* ---- Private Variables, Constants and Types --------------------------- */

typedef enum
{
   LINETYPE_SIP,
   LINETYPE_PSTN,
   LINETYPE_ISDN
} LINETYPE;

/* ---- Private Function Prototypes -------------------------------------- */

/* ---- Externed Variables ----------------------------------------------- */

extern BOS_MUTEX  dispMutex;

/* ---- Functions -------------------------------------------------------- */


/*****************************************************************************
**  FUNCTION:   dispInitRoutingTable
**
**  PURPOSE:    Initializes the SIP routing table configuration.
**
**  PARAMETERS: Nothing.
**
**  RETURNS:    Nothing.
**
**  NOTE:       Nothing.
**
******************************************************************************/
void dispInitRoutingTable( void )
{
   /* Acquire the dispatch lock */
   DISP_MUTEX_ACQUIRE( dispMutex );
   memset( dispRoutingTable, 0, CMGRCFG_MAX_LINE_ASSOCIATIONS * sizeof( CFGROUTINGTABLE ) );
   uRoutingTableLength = 0;
   /* Release the lock before updating */
   DISP_MUTEX_RELEASE( dispMutex );
   dispUpdateRoutingTable();
}


/*****************************************************************************
**  FUNCTION:   dispUpdateRoutingTable
**
**  PURPOSE:    Updates the SIP routing table configuration.
**
**  PARAMETERS: Nothing.
**
**  RETURNS:    Nothing.
**
**  NOTE:       This is called when a routing-specific change in MDM occurs.
**
******************************************************************************/
void dispUpdateRoutingTable( void )
{
   DAL_VOICE_PARMS parms;
   int vpInst, lineInst, j;
   int totalLines = 0, totalExt = 0, numInMap = 0;

   /* Acquire dispatch lock */
   DISP_MUTEX_ACQUIRE( dispMutex )

   /* Wipe the routing table */
   memset( dispRoutingTable, 0, CMGRCFG_MAX_LINE_ASSOCIATIONS * sizeof( CFGROUTINGTABLE ) );
   uRoutingTableLength = 0;

   /* Acquire Lock */
   voiceCmsAcquireLock();

   /* get first voice service */
   dalVoice_mapSpNumToSvcInst( 0,  &vpInst );
   parms.op[0] = vpInst;
   dalVoice_GetNumOfLine( &parms, &totalLines );
   dalVoice_GetNumOfExtension( &parms, &totalExt );
   dalVoice_GetNumIncomingMap( &parms, &numInMap );

   if (!dalVoice_InOutMapConsistencyCheck( &parms ))
   {
       DISP_LOGERROR(( "outgoing map does not match incoming map, updating..." ));
   }

   if( numInMap <= 0 || totalLines <= 0 || totalExt <= 0 )
   {
      DISP_LOGERROR(( "call control map = (%d), ext = (%d), line = (%d), can't generate routing table", numInMap, totalExt, totalLines ));
      voiceCmsReleaseLock();
      DISP_MUTEX_RELEASE( dispMutex )
      return; 
   }

   /* actived call control line */
   for( j=0; j < numInMap; j++)
   {
      CmsRet ret;
      char tmp[32];
      int  mapInst, type;
      int  extNum, extInst, cmLine, termId = -1;

      /* look up incoming map */
      parms.op[1] = j;
      if( dalVoice_mapIncomingMapNumToInst( &parms , &mapInst ) == CMSRET_SUCCESS)
      {
         /* check enable status */
         parms.op[1] = mapInst;
         memset(tmp, 0, sizeof(tmp));
         ret = dalVoice_GetIncomingMapEnable( &parms, tmp, sizeof(tmp));
         if( ret != CMSRET_SUCCESS || !strlen(tmp) || !convertStringToBool(tmp))
         {
            /* incoming map is disabled */
            DISP_LOGINFO(( "incoming map (%d) is disabled, not adding to routing table", j ));
            continue;
         }

         memset(tmp, 0, sizeof(tmp));
         ret = dalVoice_GetIncomingMapLineNum( &parms, tmp, sizeof(tmp));
         if( ret != CMSRET_SUCCESS ){
            continue;
         }
         else{
            cmLine = atoi(tmp);
         }

         memset(tmp, 0, sizeof(tmp));
         ret = dalVoice_GetIncomingMapExtNum( &parms, tmp, sizeof(tmp) );
         if( ret != CMSRET_SUCCESS ){
            continue;
         }
         else{
            extNum = atoi( tmp );
         }

         /* convert call control line number to instance id */
         dalVoice_mapAcntNumToLineInst( vpInst, cmLine, &lineInst );
         parms.op[1] = lineInst;

         /* check call control line enable status */
         memset(tmp, 0, sizeof(tmp));
         dalVoice_GetCallCtrlLineEnable( &parms, tmp, sizeof(tmp) );
         if( ret != CMSRET_SUCCESS || !strlen(tmp) || !convertStringToBool(tmp))
         {
            /* Line is disabled, do not add to routing table */
            DISP_LOGINFO(( "incoming map (%d) cc line (%d) is disabled, not adding to routing table", j, cmLine ));
            continue;
         }

         /* make sure extension is enabled */
         dalVoice_mapExtNumToExtInst( vpInst, extNum, &extInst  );
         parms.op[1] = extInst;
         dalVoice_GetCallCtrlExtEnable( &parms, tmp, sizeof(tmp) ); 
         if( !convertStringToBool( tmp ))
         {
            /* extension is disabled, do not add to routing table */
            DISP_LOGINFO(( "incoming map (%d) cc extension (%d) is disabled, not adding to routing table", j, extNum ));
            continue;
         }
        
         /* everything check ok */
         /* get extension associated device number and type */
         /* TODO: missing FXO device */
         dalVoice_GetCallCtrlExtAssocType( &parms, &type );
         switch(type){
            case TERMTYPE_FXS:
                {    
                    parms.op[1] = parms.op[2]; /* fxs instance id in op[2] */
                    dalVoice_mapPotsFxsInstToNum( &parms, &termId );
                    type = TERMTYPE_FXS;
                }
                break;
            default:
                type = TERMTYPE_UNKNOWN;
                break;
         }
         
         BOS_UINT32 uTerm = dispMapTermIdToTermNumInternal( termId, type );
         if( uTerm != DISPATCH_INVALID )
         {
            /* Never write past the end of the routing table */
            if( uRoutingTableLength >= CMGRCFG_MAX_LINE_ASSOCIATIONS )
            {
               DISP_LOGERROR(( "dispRoutingTable full (%u entries), "
                               "dropping remaining associations", uRoutingTableLength ));
               /* Nothing more can be added, stop processing incoming maps */
               break;
            }

            dispRoutingTable[ uRoutingTableLength ].uTerminal = uTerm;
            dispRoutingTable[ uRoutingTableLength ].uLine = cmLine;
            DISP_LOGINFO(( "update: dispRoutingTable[%u].uTerminal = %u, .uLine=%u", uRoutingTableLength, uTerm, cmLine ));

            uRoutingTableLength++;
         }
         else
         {
            DISP_LOGERROR(( "Terminal with Id %d of Type %d not in terminal table", termId, type  ));
         }
      }
   }

   /* Release Locks */
   voiceCmsReleaseLock();

   DISP_MUTEX_RELEASE( dispMutex );
}


/*****************************************************************************
**  FUNCTION:   dispGetRoutingTable
**
**  PURPOSE:    Gets the SIP routing table configuration.
**
**  PARAMETERS: Nothing.
**
**  RETURNS:    Pointer to memory holding newly-created routing table.
**
**  NOTE:       Nothing.
**
******************************************************************************/
CFGSIPCCTKROUTINGTABLE* dispGetRoutingTable( void )
{
   CFGSIPCCTKROUTINGTABLE* pRoutingTable;

   if ( !dispMutex )
   {
      return NULL;
   }

   pRoutingTable = cm_alloc( sizeof( CFGSIPCCTKROUTINGTABLE ) );

   pRoutingTable->pLineAssocTable = cm_alloc( CMGRCFG_MAX_LINE_ASSOCIATIONS * sizeof( CFGROUTINGTABLE ) );

   /* Acquire the dispatch lock */
   DISP_MUTEX_ACQUIRE( dispMutex );

   /* Copy in the local values */
   pRoutingTable->uLength = uRoutingTableLength;
   memcpy( pRoutingTable->pLineAssocTable, dispRoutingTable, CMGRCFG_MAX_LINE_ASSOCIATIONS * sizeof( CFGROUTINGTABLE ) );

   /* Release the dispatch lock */
   DISP_MUTEX_RELEASE( dispMutex );

   return pRoutingTable;
}


/*****************************************************************************
**  FUNCTION:   dispDelRoutingTable
**
**  PURPOSE:    Deletes a SIP routing table configuration.
**
**  PARAMETERS: ptr  - pointer to the routing table cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
void dispDelRoutingTable( void* ptr )
{
   CFGSIPCCTKROUTINGTABLE* pRoutingTable = ptr;
   assert( ptr );

   cm_free( pRoutingTable->pLineAssocTable );

   cm_free( pRoutingTable );
}

/*****************************************************************************
**  FUNCTION:   dispGetFxoRoutingList
**
**  PURPOSE:    Gets the FXO routing table configuration.
**
**  PARAMETERS: Pointer to empty string.
**
**  RETURNS:    Nothing.
**
**  NOTE:       Nothing.
**
******************************************************************************/
void dispGetFxoRoutingList( char* list )
{
    /* TODO: fxo device is attached to cc line side
    **       we should look up the routing table to find 
    **       associate extensions
    */
    return;
}

/*****************************************************************************
**  FUNCTION:   dispMapUserIdToSipNetwork
**
**  PURPOSE:    Maps a userId string to a TR104 SIP Network
**
**  PARAMETERS: (IN)  cmUserId  - the extension # of this user.
**              (OUT) vp        - pointer to the voice service instance
**              (OUT) network   - pointer to the SIP Network
**
**  RETURNS:    Nothing.
**
**  NOTE:       
**
******************************************************************************/
void dispMapUserIdToSipNetwork( const char* userId, int* vp, int* network )
{
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int  clientInst;
   CmsRet ret;

   *vp = CMGR_INVALID_HANDLE;
   *network = CMGR_INVALID_HANDLE;

   if( userId == NULL || strlen( userId ) == 0 )
   {
      DISP_LOGERROR(( "userId is empty!" ));
      return;
   }

   dispMapUserIdToSipClient( userId, vp, &clientInst );
   if( *vp > 0 && clientInst > 0 )
   {
      parms.op[0] = *vp;
      parms.op[1] = clientInst;
      /* Acquire Lock */
      voiceCmsAcquireLock();

      ret = dalVoice_GetSipClientNetworkAssoc(&parms);
      if( ret == CMSRET_SUCCESS )
      {
         *network = parms.op[2];
         DISP_LOGDEBUG(( "userId=[%s] maps to vp=%d, network=%d", userId, *vp, *network ));
      }

      voiceCmsReleaseLock();
   }
   return;
}

/*****************************************************************************
**  FUNCTION:   dispMapUserIdToVoipProfile
**
**  PURPOSE:    Maps a userId string to a TR104 Voice Profile
**
**  PARAMETERS: (IN)  cmUserId  - the extension # of this user.
**              (OUT) vp        - pointer to the voice service instance
**              (OUT) profile   - pointer to the voip profile
**
**  RETURNS:    Nothing.
**
**  NOTE:       
**
******************************************************************************/
void dispMapUserIdToVoipProfile( const char* userId, int* vp, int* profile )
{
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int  netInst;
   CmsRet ret;

   *vp = CMGR_INVALID_HANDLE;
   *profile = CMGR_INVALID_HANDLE;

   if( userId == NULL || strlen( userId ) == 0 )
   {
      DISP_LOGERROR(( "userId is empty!" ));
      return;
   }

   dispMapUserIdToSipNetwork( userId, vp, &netInst );
   if( *vp > 0 && netInst > 0 )
   {
      parms.op[0] = *vp;
      parms.op[1] = netInst;
      /* Acquire Lock */
      voiceCmsAcquireLock();

      ret = dalVoice_GetSipNetworkVoipProfileAssoc(&parms);
      if( ret == CMSRET_SUCCESS )
      {
         *profile = parms.op[2];
         DISP_LOGDEBUG(( "userId=[%s] maps to vp=%d, profile=%d", userId, *vp, *profile ));
      }

      voiceCmsReleaseLock();
   }
   return;
}

/*****************************************************************************
**  FUNCTION:   dispMapUserIdToCallFeature
**
**  PURPOSE:    Maps a userId string to a TR104 call feature
**
**  PARAMETERS: (IN)  cmUserId  - the extension # of this user.
**              (OUT) vp        - pointer to the voice service instance
**              (OUT) feature   - pointer to the call feature
**
**  RETURNS:    Nothing.
**
**  NOTE:       
**
******************************************************************************/
void dispMapUserIdToCallFeature( const char* userId, int* vp, int* feature )
{
   int i;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int  clientInst;
   CmsRet ret;
   int  numLine, lineInst, type;

   if( userId == NULL || strlen( userId ) == 0 || vp == NULL || feature == NULL )
   {
      DISP_LOGERROR(( "userId is empty!" ));
      return;
   }

   *vp = CMGR_INVALID_HANDLE;
   *feature = CMGR_INVALID_HANDLE;

   dispMapUserIdToSipClient(userId, vp, &clientInst);
   if( *vp == CMGR_INVALID_HANDLE || clientInst == CMGR_INVALID_HANDLE )
   {
      DISP_LOGERROR(( "can't find userId(%s) in mdm!", userId ));
      return;
   }

   parms.op[0] = *vp;

   /* Acquire Lock */
   voiceCmsAcquireLock();
   /* looking for call control line number */
   ret = dalVoice_GetNumOfLine( &parms, &numLine );
   voiceCmsReleaseLock();
   if( ret != CMSRET_SUCCESS || numLine <= 0 )
   {
      DISP_LOGERROR(( "no sip client configured!" ));
      return;
   }

   for( i=0; i < numLine; i++ )
   {
      parms.op[1] = i;
      voiceCmsAcquireLock();
      ret = dalVoice_mapAcntNumToLineInst ( *vp, i,  &lineInst );
      voiceCmsReleaseLock();
      if( ret != CMSRET_SUCCESS || lineInst <= 0 ){
         continue;
      }

      /* find call control line associate with SIP client, ignore FXO */
      parms.op[1] = lineInst;
      voiceCmsAcquireLock();
      ret = dalVoice_GetCallCtrlLineAssocType( &parms, &type );
      voiceCmsReleaseLock();
      if( ret == CMSRET_SUCCESS && type == TERMTYPE_SIP && parms.op[2] ==  clientInst )
      {
         /* find call control line associated feature set */
         parms.op[1] = lineInst;
         voiceCmsAcquireLock();
         ret = dalVoice_GetCcLineFeatureSetAssoc( &parms );
         voiceCmsReleaseLock();
         if( ret == CMSRET_SUCCESS)
         {
            *feature = parms.op[2];
            DISP_LOGDEBUG(( "userId=[%s] map to vp=%d, feature=%d", userId, *vp, *feature ));
         }
         else
         {
            DISP_LOGERROR(( "feature is not exist !" ));
         }

         /* we have found our match, break out of the loop */
         break;
      }
   }

   return;
}

/*****************************************************************************
**  FUNCTION:   dispMapUserIdToSipClient
**
**  PURPOSE:    Maps a user id ( in form of URI ) to a TR104 sip client instance
**
**  PARAMETERS: (IN)  cmUserId  - the extension # of this user.
**              (OUT) vp        - pointer to the voice profile instance id
**              (OUT) client    - pointer to the SIP client instance id
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
void dispMapUserIdToSipClient( const char* userId, int* vp, int* client )
{
   int i, totalClient;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int  clientInst;
   char tmpObj[MAX_TR104_OBJ_SIZE];
   char *at = NULL;
   CmsRet ret;

   if( userId == NULL || strlen( userId ) == 0 )
   {
      DISP_LOGERROR(( "userId is empty!" ));
      return;
   }

   /* Acquire Lock */
   voiceCmsAcquireLock();

   char *userIdCpy = strdup(userId);

   /* A '@' in the userId indicates that we are being passed a CCTKUserId ( i.e a SIP URI ) */
   if( strchr( userIdCpy, '@' ) )
   {
      at = strchr( userIdCpy, '@' );
      *at = '\0'; /* end the string */
   }

   *vp = CMGR_INVALID_HANDLE;
   *client = CMGR_INVALID_HANDLE;

   /* looking for first voice service */
   dalVoice_mapSpNumToSvcInst( 0 , vp);
   memset((void *)&parms, 0, sizeof(parms));
   
   parms.op[0] = *vp;
   ret = dalVoice_GetNumSipClient( &parms, &totalClient );
   if( ret != CMSRET_SUCCESS || totalClient <= 0 )
   {
      DISP_LOGERROR(( "no sip client configured!" ));
   }
   else
   {
      for( i=0; i < totalClient; i++ )
      {
         parms.op[1] = i;
         ret = dalVoice_mapAcntNumToClientInst ( &parms, &clientInst );
         if( ret != CMSRET_SUCCESS || clientInst <= 0 ){
            DISP_LOGINFO(( "sip client (%d) is not configured!", i ));
            continue;
         }

         parms.op[1] = clientInst;
         memset(tmpObj, 0, sizeof(tmpObj));
         ret = dalVoice_GetVlSipURIUser( &parms, (char*)tmpObj, sizeof(tmpObj) );
         if( ret == CMSRET_SUCCESS && strlen(tmpObj) )
         {
            if( !strcmp( tmpObj, userIdCpy ) ) /* If they match */
            {
               *client = clientInst;
               DISP_LOGDEBUG(( "userId=[%s] map to vp=%d, client=%d", userId, *vp, *client ));

               /* we have found our match, break out of the loop */
               break;
            }
         }
      }
   }

   free(userIdCpy);
   userIdCpy = NULL;

   /* Release Lock */
   voiceCmsReleaseLock();

   return;
}
