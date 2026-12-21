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
#include <voiceDispatchRouting.h>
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

static LINETYPE   getLineType( DAL_VOICE_PARMS * parms );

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
   int vpInst, lineInst;
   unsigned int maxFxsEpt, maxFxoEpt, numEndpt;
   int cmLine, totalLines;
   char fxsList[ MAX_TR104_OBJ_SIZE ];
   char fxoList[ MAX_TR104_OBJ_SIZE ];
   char tempObj[MAX_TR104_OBJ_SIZE];
   int tableFull = 0;

   /* Get Max endpoints */
   maxFxoEpt  = vrgEndptGetNumFxoEndpoints();
   numEndpt = vrgEndptGetNumEndpoints();
   if ( maxFxoEpt >= numEndpt )
   {
      maxFxsEpt = 0;
   }
   else
   {
      maxFxsEpt = numEndpt - maxFxoEpt;
   }

   /* Acquire dispatch lock */
   DISP_MUTEX_ACQUIRE( dispMutex )

   /* Wipe the routing table */
   memset( dispRoutingTable, 0, CMGRCFG_MAX_LINE_ASSOCIATIONS * sizeof( CFGROUTINGTABLE ) );
   uRoutingTableLength = 0;

   /* Acquire Lock */
   voiceCmsAcquireLock();

   dalVoice_GetTotalNumLines( &totalLines );

   for( cmLine=0; cmLine < totalLines && !tableFull; cmLine++ )
   {
      dalVoice_mapCmLineToVpInstLineInst( cmLine, &vpInst, &lineInst );

      parms.op[0] = vpInst;
      parms.op[1] = lineInst;

      char* currentList = NULL;
      TERMTYPE currentType = TERMTYPE_FXS;

      memset( fxsList, 0, MAX_TR104_OBJ_SIZE * sizeof( char ) );
      memset( fxoList, 0, MAX_TR104_OBJ_SIZE * sizeof( char ) );

      /* Get line enabled status */
      memset( tempObj, 0, sizeof(tempObj) );
      dalVoice_GetVlEnable( &parms, tempObj, MAX_TR104_OBJ_SIZE );

      if( !atoi( tempObj ) )
      {
         /* Line is disabled, donot add to routing table */
         DISP_LOGINFO(( "cmLine %d Vp %d Vl %d disabled in MDM, not adding to routing table", cmLine, vpInst, lineInst ));
         continue;
      }

      if( maxFxoEpt > 0 && getLineType( &parms ) == LINETYPE_PSTN )
      {
         /* FXO handsets can connect only to PSTN Lines */
         dalVoice_GetVlFxoPhyReferenceList( &parms, (char*)&fxoList[0], MAX_TR104_OBJ_SIZE );
      }
      else
      {
         /* Not a PSTN line, can connect to FXS */
         if( maxFxsEpt > 0 )
         {
            /* Get the physical reference list (FXS/FXO terminals) */
            dalVoice_GetVlPhyReferenceList( &parms, (char*)&fxsList[0], MAX_TR104_OBJ_SIZE );
         }
      }

      /* Iterate through all known terminal types */
      for( currentType = TERMTYPE_FXS; currentType != TERMTYPE_UNKNOWN && !tableFull; currentType++ )
      {
         char* pBegin = NULL;
         char* pComma = NULL;
         currentList = NULL;

         /* Find the corresponding list */
         switch( currentType )
         {
            case TERMTYPE_FXS:
            {
               currentList = fxsList;
            }
            break;

            case TERMTYPE_FXO:
            {
               currentList = fxoList;
            }

            default:
            break;
         }

         /* pBegin is the beginning of the current part */
         pBegin = currentList;
         /* pComma is the instance of the next comma */
         while( pBegin )
         {
            pComma = strchr( pBegin, ',' );
            /* End the string at the comma */
            if( pComma )
            {
               *(pComma) = '\0';
            }

            /* If pBegin is valid, add it to the table */
            if( strlen( pBegin ) > 0 )
            {
               BOS_UINT32 uTerm = dispMapTermIdToTermNumInternal( atoi( pBegin ), currentType );
               if( uTerm != DISPATCH_INVALID )
               {
                  /* Never write past the end of the routing table */
                  if( uRoutingTableLength >= CMGRCFG_MAX_LINE_ASSOCIATIONS )
                  {
                     DISP_LOGERROR(( "dispRoutingTable full (%u entries), "
                                     "dropping remaining associations", uRoutingTableLength ));
                     /* Nothing more can be added, stop processing */
                     tableFull = 1;
                     break;
                  }

                  dispRoutingTable[ uRoutingTableLength ].uTerminal = uTerm;
                  dispRoutingTable[ uRoutingTableLength ].uLine = cmLine;
                  DISP_LOGINFO(( "update: dispRoutingTable[%u].uTerminal = %u, .uLine = %u", uRoutingTableLength, uTerm, cmLine ));
                  
                  uRoutingTableLength++;
               }
               else
               {
                  DISP_LOGINFO(( "Terminal with Id %s of Type %d not in dispatchTable", pBegin, currentType  ));
               }
            }

            /* If a comma was found, try to find the next comma */
            if( pComma )
            {
               /* Start the next token just after the current comma */
               pBegin = (char*)(pComma + 1);
            }
            /* Else, this is the end of the list */
            else
            {
               pBegin = NULL;
               pComma = NULL;
            }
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
   DAL_VOICE_PARMS parms = { 0 };
   int vpInst, lineInst, epInst;
   char tempObj[MAX_TR104_OBJ_SIZE];
   char* pTerm;
   char* pDelim;
   BOS_UINT32 uFxoTerm;

   if ( NULL == list )
   {
      DISP_LOGERROR(( "list is NULL!" ));
      return;
   }

   uFxoTerm = dispGetFxoTerm();
   if( uFxoTerm == DISPATCH_INVALID )
   {
      /* If the fxo terminal couldn't be found */
      DISP_LOGERROR(( "Unable to find Fxo terminal" ));
      return;
   }

   /* Map the terminal to a VP VL */
   snprintf( tempObj, MAX_TR104_OBJ_SIZE, "%u", uFxoTerm );
   dispMapCmUserToVPVL( tempObj, &vpInst, &lineInst, &epInst );

   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      DISP_LOGERROR(( "Unable to find VP VL! Aborting." ));
      return;
   }

   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   /* Get the FXS list */
   memset( tempObj, 0, MAX_TR104_OBJ_SIZE * sizeof( char ) );

   /* Acquire CMS Lock */
   voiceCmsAcquireLock();

   /* Get the physical reference list (FXS/FXO terminals) */
   dalVoice_GetVlPhyReferenceList( &parms, tempObj, MAX_TR104_OBJ_SIZE );

   /* Release CMS Lock */
   voiceCmsReleaseLock();

   /* Iterate through the list, replacing the FXS phy references with mapped terminal numbers */
   pTerm = tempObj;
   while( pTerm != NULL )
   {
      char tmp[3];
      unsigned int termNum;
      pDelim = strchr( pTerm, ',' );
      if( pDelim != NULL )
      {
         *pDelim = '\0';
      }

      termNum = dispMapTermIdToTermNum( atoi( pTerm ), TERMTYPE_FXS );
      snprintf( tmp, 3, "%u", termNum );
      strcat( list, (char*)&tmp[0] );
      strcat( list, "," );

      if( pDelim == NULL )
      {
         pTerm = NULL;
      }
      else
      {
         pTerm = pDelim + 1;
      }
   }

   DISP_LOGDEBUG(( "list = [%s]", list ));
}


/*****************************************************************************
**  FUNCTION:   dispMapCmUserToVPVL
**
**  PURPOSE:    Maps a CallManager user to a TR104 Voice Line/Voice Profile
**
**  PARAMETERS: (IN)  cmUserId  - the extension # of this user.
**              (OUT) vp        - pointer to the voice profile instance id
**              (OUT) line      - pointer to the line instance id
**              (OUT) ep        - pointer to the endpoint number
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
void dispMapCmUserToVPVL( const char* pCmUserId, int* vp, int* line, int* ep )
{
   int i, cmLine, totalLines;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, lineInst; /* Maps CM<->MDM lines */
   char tempObj[MAX_TR104_OBJ_SIZE];
   char* at = NULL;
   BOS_BOOL sipURI = BOS_FALSE;
   BOS_UINT32 uTerminal = CMGR_INVALID_HANDLE;
   BOS_UINT32 uCmLine = DISPATCH_INVALID;
   char* cmUserId = cm_alloc( strlen(pCmUserId)+1 );
   strcpy(cmUserId, pCmUserId); 

   /* Initialize vp and line to CMGR_INVALID_HANDLE */
   *vp = CMGR_INVALID_HANDLE;
   *line = CMGR_INVALID_HANDLE;

   /* A '@' in the cmUserId indicates that we are being passed a CCTKUserId ( i.e a SIP URI ) */
   if( strchr( cmUserId, '@' ) )
   {
      at = strchr( cmUserId, '@' );
      *at = '\0'; /* end the string */
      sipURI = BOS_TRUE;
   }
   else
   {
      /* Since there was no '@' in the cmUserId, we are being passed a CMGRUserId
      ** which represents the terminal no.
      */

      /* 1. Check if terminal has an active call on a line. If yes then use that line to lookup vp, vl */
      uCmLine = dispGetActiveLine( atoi( cmUserId ) );
      if( uCmLine == CMGR_INVALID_HANDLE )
      {
         uCmLine = DISPATCH_INVALID;
      }
      uTerminal = (unsigned int)atoi( cmUserId );

      /* 2. If no active calls for the terminal, use first line this terminal is routed to for vp, vl lookup */
      if( uCmLine == DISPATCH_INVALID )
      {
         /* If the user has no active line, search through the routing table to find
         ** the first line associted to this user.
         */
         CFGSIPCCTKROUTINGTABLE* pRoutingTable = dispGetRoutingTable();
         if( pRoutingTable == NULL )
         {
            DISP_LOGERROR(( "No routing table found!" ));
            cm_free( cmUserId );
            return;
         }
         for( i = 0; i < pRoutingTable->uLength; i++ )
         {
            /* NOTE: Return the first line with matching terminal attachment */
            if( pRoutingTable->pLineAssocTable[ i ].uTerminal == uTerminal )
            {
               uCmLine = pRoutingTable->pLineAssocTable[ i ].uLine;
               break;
            }
         }
         /* Free the routing table */
         dispDelRoutingTable( pRoutingTable );
      }
      if( uCmLine != DISPATCH_INVALID )
      {
         *ep = uTerminal; /* Return the terminal as the endpoint */
      }
      else
      {
         /* No line found for user */
         cm_free( cmUserId );
         return;
      }
   }

   /* Acquire Lock */
   voiceCmsAcquireLock();

   dalVoice_GetTotalNumLines( &totalLines );

   /* Iterate through all the lines in the system to get matching cm line */
   for( cmLine=0; cmLine < totalLines; cmLine++ )
   {

      dalVoice_mapCmLineToVpInstLineInst( cmLine, &vpInst, &lineInst );

      parms.op[0] = vpInst;
      parms.op[1] = lineInst;

      /* If we were passed a SIP URI, look up the line's URI
      ** and try to match it.
      */
      if( sipURI == BOS_TRUE )
      {
         memset( tempObj, 0, sizeof(tempObj) );
         dalVoice_GetVlSipURI( &parms, tempObj, MAX_TR104_OBJ_SIZE );
         if( !strcmp( tempObj, cmUserId ) ) /* If they match */
         {
            *line = lineInst;
            *vp = vpInst;
            DISP_LOGDEBUG(( "found cmUserId: cmUserId=[%s] maps to vp=%d, line=%d, ep=%d", cmUserId, *vp, *line, *ep ));

            /* we have found our match, break out of the loop */
            break;
         }
      }
      /* Otherwise, assume we have a line ID */
      else
      {
         /* If this is the line id */
         if( cmLine == uCmLine )
         {
            *line = lineInst;
            *vp = vpInst;
            DISP_LOGDEBUG(( "found cmLine=%d: cmUserId=[%s] maps to vp=%d, line=%d, ep=%d", cmLine, cmUserId, *vp, *line, *ep ));

            /* we have found our match, break out of the loop */
            break;
         }
      }
   }

   cm_free( cmUserId );
   cmUserId = NULL;

   /* Release Lock */
   voiceCmsReleaseLock();

}


/*****************************************************************************
**  FUNCTION:   getLineType
**
**  PURPOSE:    Returns the type of the line requested
**
**  PARAMETERS: parms    - pointer to a DAL_VOICE_PARMS object containing proper
**                         line and vp instance ids
**
**  RETURNS:    LINETYPE.
******************************************************************************/
static LINETYPE getLineType( DAL_VOICE_PARMS * parms )
{
   char phyType[MAX_TR104_OBJ_SIZE];
   dalVoice_GetVlAssociatedNonFxsPhyType(parms, &phyType[0], MAX_TR104_OBJ_SIZE );
   if( !strcmp( phyType, MDMVS_FXO ))
   {
      return LINETYPE_PSTN;
   }
   else
   {
      return LINETYPE_SIP;
   }
}
