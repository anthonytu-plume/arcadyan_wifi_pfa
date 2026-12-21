/****************************************************************************
*
* <:copyright-BRCM:2013:proprietary:sip 
* 
*    Copyright (c) 2013 Broadcom 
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
*    Filename: voiceDispatch.c
*
****************************************************************************
*    Description:
*
*     This file contains voice's dispatch layer
*
*    Note:
*
*     DISPATCH LAYER CONSTRUCTS:
*     Terminal ID      : Id identifying the terminal. This Id may be repeated across different terminal types.
*     Terminal Number  : Global Terminal Number. Unique across all terminal types
*     Terminal Type    : Type of terminal FXS/FXO
*     Endpoint Id      : Endpoint number. Unique across all endpoint types
*     Static Terminals : Terminals which have a fixed endpoint assignment ( FXO/FXS/NOSIG )
*
****************************************************************************/


/* ---- Include Files ---------------------------------------- */
#include <assert.h>
#include <cms.h>
#include <cms_util.h>
#include <endpoint_api.h>
#include <dal_voice.h>

#include <voice.h>
#include <voiceCmInterface.h>
#include <voiceDispatch.h>
#include <voiceDispatchPrivate.h>
#include <voiceDispatchRouting.h>
#include <voiceUtil.h>

/* ---- Private Constants -------------------------- */
#define DISPATCH_DEBUG                    0
#define DISPATCH_DUMP_RTP_STATS           0
#define DISPATCH_MUTEX_NAME               "DISP_MUTEX"

/* ---- Private Macros ----------------------------- */
#define DISP_MUTEX_ACQUIRE( mutex, returnMutexStatus )         \
do                                                             \
{                                                              \
   BOS_STATUS  bosMutexStatus;                                 \
   BOS_MUTEX*  tempmutex = &( mutex );                         \
   bosMutexStatus = bosMutexAcquire( tempmutex );              \
   if( bosMutexStatus != BOS_STATUS_OK )                       \
   {                                                           \
      DISP_LOGERROR(( "Failed to acquire DISP mutex - error code (%d)", bosMutexStatus ));   \
      if(returnMutexStatus)                                    \
      {                                                        \
         return bosMutexStatus;                                \
      }                                                        \
      else                                                     \
      {                                                        \
         return DISPATCH_INVALID;                              \
      }                                                        \
   }                                                           \
} while( 0 )

#define DISP_MUTEX_RELEASE( mutex, returnMutexStatus )         \
do                                                             \
{                                                              \
   BOS_STATUS  bosMutexStatus;                                 \
   BOS_MUTEX*  tempmutex = &( mutex );                         \
   bosMutexStatus = bosMutexRelease( tempmutex );              \
   if( bosMutexStatus != BOS_STATUS_OK )                       \
   {                                                           \
      DISP_LOGERROR(( "Failed to release DISP mutex - error code (%d)", bosMutexStatus ));   \
      if(returnMutexStatus)                                    \
      {                                                        \
         return bosMutexStatus;                                \
      }                                                        \
      else                                                     \
      {                                                        \
         return DISPATCH_INVALID;                              \
      }                                                        \
   }                                                           \
} while( 0 )


/* ---- Private Types -------------------------- */
typedef struct
{
   char *cctkState;
   char *status;
} CCTK_STATE_TO_STATUS_MAP;

typedef struct
{
   EPTYPE epType;
   TERMTYPE termType;
} EPT_TO_TERM_TYPE_MAP;

typedef struct
{
   BOS_UINT32    uLineNo;
   char          LineStatus[DISPATCH_LINE_STATUS_SIZE];
   char          CallStatus[DISPATCH_LINE_STATUS_SIZE];
} DISPATCH_LINE_TABLE;

typedef struct
{
   TERMTYPE termType;
   char termTypStr[10];
} TERM_TYPE_STR_MAP;

/* ---- Private Variables ------------------------------------ */
static EPT_TO_TERM_TYPE_MAP dispEptTermTypeMap[] =
{
   { EPTYPE_FXS,        TERMTYPE_FXS      },
   { EPTYPE_PSTN,       TERMTYPE_FXO      },
   { EPTYPE_NOSIG,      TERMTYPE_NOSIG    },
   { DISPATCH_INVALID,  TERMTYPE_UNKNOWN  },
};

static TERM_TYPE_STR_MAP dispTermTypeStrMap[] =
{
   { TERMTYPE_FXS    , "FXS",    },
   { TERMTYPE_FXO    , "FXO",    },
   { TERMTYPE_NOSIG  , "NOSIG",  },
   { TERMTYPE_UNKNOWN, "UNKNOWN" },
};

static CCTK_STATE_TO_STATUS_MAP dispCallStatusMap[] =
{
   { MDMVS_IDLE   , MDMVS_IDLE,     },
   { MDMVS_RINGING, MDMVS_ALERTING, },
   { MDMVS_CALLING, MDMVS_DELIVERED,},
   { MDMVS_INCALL,  MDMVS_CONNECTED,},
   { MDMVS_HOLD,    MDMVS_CONNECTED,},
   { NULL, NULL }
};

BOS_MUTEX                        dispMutex = NULL;
DISPATCH_TERMINAL_MAP*           dispTermMap = NULL;
static DISPATCH_LINE_TABLE*      dispLineTable = NULL;
static VOICE_CALL_STATS_BLK*     dispCallStats = NULL;

/* ---- Private Function Declarations  ------------------------------------ */
static void       dispProcessTermListUpdate( char * termList, TERMTYPE termType );
static BOS_STATUS dispUpdateStaticEptAlloc( void );
static BOS_STATUS dispClearTermMap ( void );
static BOS_STATUS dispClearLineTable ( void );
static BOS_STATUS dispDumpTermMapInternal ( void );
static BOS_STATUS dispUpdateTermMapInternal( TERMTYPE termType );
static char*      getTermTypeStr( TERMTYPE termType );
static void       mapCctkCallStatus( char *CctkState, char *status, BOS_UINT32 maxLen );

/***********************************************************************************
** FUNCTION:   dispInit
**
** PURPOSE:    Initializes the Dispatch layer
**
** PARAMETERS: None
**
** RETURNS:    BOS_STATUS_ERR if failure.
**
** NOTE: Must be called before endpoint creation and callmanager initialization
***********************************************************************************/
BOS_STATUS dispInit( void )
{
   BOS_STATUS        bosCreateStatus = BOS_STATUS_OK;
   BOS_STATUS        ret = BOS_STATUS_OK;

   /* Create Mutex */
   bosCreateStatus = bosMutexCreate( DISPATCH_MUTEX_NAME, &dispMutex );
   if ( bosCreateStatus != BOS_STATUS_OK )
   {
      DISP_LOGERROR(( "Failed to create dispatch mutex with error code (%d)", bosCreateStatus ));
      bosMutexDestroy( &dispMutex );
      dispMutex = NULL;
      return( BOS_STATUS_ERR );
   }

   /* Allocate Terminal Map */
   dispTermMap = ( DISPATCH_TERMINAL_MAP * )cm_alloc( sizeof(DISPATCH_TERMINAL_MAP) * DISPATCH_MAX_TERMINALS );
   if( dispTermMap == NULL )
   {
      DISP_LOGERROR(( "Could not allocate Terminal Map Table" ));
      bosMutexDestroy( &dispMutex );
      dispMutex = NULL;
      return( BOS_STATUS_ERR );
   }

   /* Allocate Line Table */
   dispLineTable = ( DISPATCH_LINE_TABLE * )cm_alloc( sizeof(DISPATCH_LINE_TABLE) * DISPATCH_MAX_LINES );
   if( dispLineTable == NULL )
   {
      DISP_LOGERROR(( "Could not allocate Line Table" ));
      bosMutexDestroy( &dispMutex );
      dispMutex = NULL;
      return( BOS_STATUS_ERR );
   }

   /* Allocate Per-Line Call Stats */
   dispCallStats = ( VOICE_CALL_STATS_BLK * )cm_alloc( sizeof(VOICE_CALL_STATS_BLK) * DISPATCH_MAX_LINES );
   if( dispCallStats == NULL )
   {
      DISP_LOGERROR(( "Could not allocate Line Stats" ));
      bosMutexDestroy( &dispMutex );
      dispMutex = NULL;
      return( BOS_STATUS_ERR );
   }

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   /* Clear all entries in the map */
   dispClearTermMap();

   /* Clear all entries in line table */
   dispClearLineTable();

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   /* Clear the Line Stats table */
   dispClearAllRtpStats();

   /* Fill Terminal Map for all terminal types */
   ret = dispUpdateTermMap(TERMTYPE_UNKNOWN);

   /* Initialize the routing table. The routing table determines call direction and line-terminal
   ** preference. Incoming calls on a line are routing to appropriate terminals and outgoing calls
   ** are made on the preferred line according to this routing table. */
   dispInitRoutingTable();

   return (ret);
}

/***********************************************************************************
** FUNCTION:   dispPhyCreate( void )
**
** PURPOSE:    Creates the physical endpoints listed in the dispatch layer
**
** PARAMETERS: None.
**
** RETURNS:    BOS_STATUS_ERR on failure.
**
** NOTE:       Must be called after dispatch initialization.
***********************************************************************************/
BOS_STATUS dispPhyCreate( void )
{
   BOS_STATUS ret = BOS_STATUS_OK;
   int maxNumEps = vrgEndptGetNumEndpoints();

   for( int i = 0; i < maxNumEps; i++ )
   {
      EPSTATUS vrgRet = EPSTATUS_ERROR;

      vrgRet = vrgEndptCreate( i, i, &vrgEndptArchive[i] );
      if( vrgRet != EPSTATUS_SUCCESS )
      {
         DISP_LOGERROR(( "Error creating endpoint %d. vrgEndptCreate() returned %d", i, vrgRet ));
         ret = BOS_STATUS_ERR;
      }
   }

   return (ret);
}

/***********************************************************************************
** FUNCTION:   dispConfigure( void )
**
** PURPOSE:    Sets the initial configuration of the dispatch layer
**
** PARAMETERS: None
**
** RETURNS:    BOS_STATUS_ERR if failure.
**
** NOTE: Must be called after all endpoints have been created
***********************************************************************************/
BOS_STATUS dispConfigure( void )
{
   BOS_STATUS ret = BOS_STATUS_ERR;

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   /* Allocate resources for static terminals ( FXO/FXS/NOSIG ) */
   ret = dispUpdateStaticEptAlloc();

   /* Dump Term Map - Use internal function since we already have the mutex */
   dispDumpTermMapInternal();

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   return (ret);
}

/***********************************************************************************
** FUNCTION:   dispDeInit
**
** PURPOSE:    Deinitializes the dispatch layer
**
** PARAMETERS: None
**
** RETURNS:    BOS_STATUS_ERR on failure.
**
** NOTE:
***********************************************************************************/
BOS_STATUS dispDeInit( void )
{
   BOS_STATUS bosDestroyStatus;

   /* Set the line status to disabled */
   for( int i = 0 ; i < DISPATCH_MAX_LINES; i++ )
   {
      if( dispLineTable[i].uLineNo != DISPATCH_INVALID )
      {
         dispSetLineStatus(dispLineTable[i].uLineNo, MDMVS_DISABLED);
      }
   }

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   /* Free Table */
   cm_free(dispTermMap);
   dispTermMap = NULL;

   cm_free(dispLineTable);
   dispLineTable = NULL;

   cm_free(dispCallStats);
   dispCallStats = NULL;

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   /* Destroy Mutex */
   bosDestroyStatus = bosMutexDestroy( &dispMutex );
   if (bosDestroyStatus != BOS_STATUS_OK)
   {
      DISP_LOGERROR(( "Dispatch mutex failed with error code  (%d)", bosDestroyStatus));
   }
   dispMutex = NULL;

   return bosDestroyStatus;
}

/***********************************************************************************
** FUNCTION:   mapTermTypeToEptType
**
** PURPOSE:    Maps terminal types to endpoint types
**
** PARAMETERS: termType - terminal type
**
** RETURNS:    mapped endpoint type.
**
** NOTE:
***********************************************************************************/
TERMTYPE mapEptTypeToTermType( EPTYPE epType )
{
   int i = 0;
   for(i = 0; dispEptTermTypeMap[i].epType != DISPATCH_INVALID; i++)
   {
      if( dispEptTermTypeMap[i].epType == epType )
      {
         return dispEptTermTypeMap[i].termType;
      }
   }
   return DISPATCH_INVALID;
}

/***********************************************************************************
** FUNCTION:   mapEptTypeToTermType
**
** PURPOSE:    maps endpoint types to terminal types
**
** PARAMETERS: epType - endpoint type
**
** RETURNS:    mapped terminal type
**
** NOTE:
***********************************************************************************/
EPTYPE mapTermTypeToEptType( TERMTYPE termType )
{
   int i = 0;
   for(i = 0; dispEptTermTypeMap[i].termType != TERMTYPE_UNKNOWN; i++ )
   {
      if( dispEptTermTypeMap[i].termType == termType )
      {
         return dispEptTermTypeMap[i].epType;
      }
   }
   return DISPATCH_INVALID;
}

/***********************************************************************************
** FUNCTION:   dispUpdateTermMap
**
** PURPOSE:    Api function which updates the terminal map by retrieving latest terminal lists from MDM
**
** PARAMETERS: termType - Set to TERMTYPE_UNKNOWN if all terminals need update else set to specific type
**
** RETURNS:    BOS_STATUS_ERR if failure.
**
** NOTE: Note this must be called after dispatch layer has been initialized and configured
***********************************************************************************/
BOS_STATUS dispUpdateTermMap( TERMTYPE termType )
{
   BOS_STATUS ret = BOS_STATUS_OK;

   /* Aquire Lock */
   voiceCmsAcquireLock();

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   ret = dispUpdateTermMapInternal(termType);

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   /* Release Lock */
   voiceCmsReleaseLock();

   return ret;

}

/***********************************************************************************
** FUNCTION:   dispUpdateTermMapInternal
**
** PURPOSE:    Internal function which updates the terminal map by retrieving latest terminal lists from MDM
**
** PARAMETERS: termType - Set to TERMTYPE_UNKNOWN if all terminals need update else set to specific type
**
** RETURNS:    BOS_STATUS_ERR if failure.
**
** NOTE: Note this must be called after dispatch layer has been initialized and configured
**       Mutex and cmslock must be taken before this internal function is called
***********************************************************************************/
static BOS_STATUS dispUpdateTermMapInternal( TERMTYPE termType  )
{
   BOS_STATUS ret = BOS_STATUS_OK;
   char termList[ MAX_STR ];
   DAL_VOICE_PARMS parms;
   TERMTYPE termTypeIterator;

   /*
    * The order is important here and should not be changed. The following logic    *
    * result in a table which looks like the following :                            *
    *               +----------------+
    *               |                |
    *               | FXS Terminals  |
    *               |                |
    *               +----------------+
    *               |                |
    *               | NOSIG Terminals|
    *               |                |
    *               +----------------+
    *               |                |
    *               | FXO Terminals  |
    *               |                |
    *               +----------------+
    */

   /* Set iterator based on whether termType has been specified or not */
   if( termType == TERMTYPE_UNKNOWN )
   {
      termTypeIterator = TERMTYPE_FXS;
   }
   else
   {
      /* Set it to specified termType */
      termTypeIterator = termType;
   }

   /* Update dispatch table */
   for( ; termTypeIterator < TERMTYPE_UNKNOWN; termTypeIterator++ )
   {
      /* Clear termlist */
      memset( termList, 0, sizeof( termList ) );
      parms.op[0] = 1;

      switch(termTypeIterator)
      {
         case TERMTYPE_FXS :
         {
            dalVoice_GetCallCtrlExtFxsList(&parms, termList, MAX_STR );
            DISP_LOGINFO(( "FXS Terminal List  : %s", termList ));
         }
         break;

         case TERMTYPE_FXO :
         {
            dalVoice_GetCallCtrlLineFxoList(&parms, termList, MAX_STR );
            DISP_LOGINFO(( "FXO Terminal List  : %s", termList ));
         }
         break;

         default:
         break;
      }

      /* Process terminal list */
      dispProcessTermListUpdate( termList, termTypeIterator);

      if( termTypeIterator == termType )
      {
         /* Break out of loop if only need to update a specific list */
         break;
      }
   }

   /* Dump Term Map */
   dispDumpTermMapInternal();

   return ret;
}

/***********************************************************************************
** FUNCTION:   dispDumpTermMap
**
** PURPOSE:    Api dunction dumps the terminal mapping table
**
** PARAMETERS: None
**
** RETURNS:    BOS_STATUS_ERR on failure.
**
** NOTE: Note this must be called after dispatch layer has been initialized and configured
***********************************************************************************/
BOS_STATUS dispDumpTermMap ( void )
{
   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   /* Call Internal function */
   dispDumpTermMapInternal();

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   return BOS_STATUS_OK;
}

/***********************************************************************************
** FUNCTION:   dispDumpTermMapInternal
**
** PURPOSE:    Internal function which dumps the terminal mapping table
**
** PARAMETERS: None
**
** RETURNS:    BOS_STATUS_ERR on failure.
**
** NOTE: Note this must be called after dispatch layer has been initialized and configured.
**       Mutex must have been taken before this function is called
***********************************************************************************/
static BOS_STATUS dispDumpTermMapInternal ( void )
{
#if DISPATCH_DEBUG
   int i = 0;

   DISP_LOGDEBUG(("Dispatch Terminal Mapping Table:"));
   DISP_LOGDEBUG(("---------------------------------------------"));

   /* Go through map table */
   for( i = 0; i < DISPATCH_MAX_TERMINALS; i++ )
   {
      DISP_LOGDEBUG(("TermNo:%-03d TermType:%-4s TermId:%-03d EptIdx:%03d EptRes:%03d Cid1:%03X St1:%X Cid2:%03X St2:%X",
                     ((dispTermMap[i].uTermNo == DISPATCH_INVALID) ? -1 : dispTermMap[i].uTermNo),
                     getTermTypeStr(dispTermMap[i].type),
                     ((dispTermMap[i].uTermId == DISPATCH_INVALID) ? -1 : dispTermMap[i].uTermId),
                     ((dispTermMap[i].uEpIdx == DISPATCH_INVALID) ? -1 : dispTermMap[i].uEpIdx),
                     ((dispTermMap[i].uEpRes == DISPATCH_INVALID) ? -1 : dispTermMap[i].uEpRes),
                     dispTermMap[i].uCid[0],
                     dispTermMap[i].state[0],
                     dispTermMap[i].uCid[1],
                     dispTermMap[i].state[1] ));
   }

#endif /* DISPATCH_DEBUG */
   return BOS_STATUS_OK;
}


/***********************************************************************************
** FUNCTION:   dispMapTermNumToTermId
**
** PURPOSE:    Maps the a system wide terminal number to a specific terminal id
**
** PARAMETERS: termNo - System wide terminal number
**
** RETURNS:    interface specific terminal id.
**
** NOTE:
***********************************************************************************/
BOS_UINT32 dispMapTermNumToTermId ( BOS_UINT32 termNo )
{
   BOS_UINT32 ret;

   DISP_MUTEX_ACQUIRE( dispMutex, 0 );
   ret = dispMapTermNumToTermIdInternal( termNo );
   DISP_MUTEX_RELEASE( dispMutex, 0 );

   return ret;
}

/***********************************************************************************
** FUNCTION:   dispMapTermNumToTermIdInternal
**
** PURPOSE:    Maps the a system wide terminal number to a specific terminal id
**
** PARAMETERS: termNo - System wide terminal number
**
** RETURNS:    interface specific terminal id.
**
** NOTE:       This function assumes the dispatch mutex is already held
***********************************************************************************/
BOS_UINT32 dispMapTermNumToTermIdInternal ( BOS_UINT32 termNo )
{
   int i=0;
   BOS_UINT32 tempTermId;

   /* Go through map table and return terminal Id */
   for( i = 0; i < DISPATCH_MAX_TERMINALS && dispTermMap[ i ].uTermNo != termNo; i++ );

   if( i < DISPATCH_MAX_TERMINALS )
   {
      /* Found matching terminal No, return terminal Id */
      tempTermId = dispTermMap[i].uTermId;
      return ( tempTermId );
   }

   /* No match found, return invalid handle */
   return (DISPATCH_INVALID);
}

/***********************************************************************************
** FUNCTION:   dispMapTermNumToEndptId
**
** PURPOSE:    Returns the id of the endpoint assigned to a specific terminal number
**
** PARAMETERS: termNo - System wide terminal number
**
** RETURNS:    Assigned endpoint id.
**
** NOTE:
***********************************************************************************/
BOS_UINT32 dispMapTermNumToEndptId ( BOS_UINT32 termNo )
{
   BOS_UINT32 ret;

   DISP_MUTEX_ACQUIRE( dispMutex, 0 );
   ret = dispMapTermNumToEndptIdInternal( termNo );
   DISP_MUTEX_RELEASE( dispMutex, 0 );

   return ret;
}

/***********************************************************************************
** FUNCTION:   dispMapTermNumToEndptIdInternal
**
** PURPOSE:    Returns the id of the endpoint assigned to a specific terminal number
**
** PARAMETERS: termNo - System wide terminal number
**
** RETURNS:    Assigned endpoint id.
**
** NOTE:       This function assumes the dispatch mutex is already held
***********************************************************************************/
BOS_UINT32 dispMapTermNumToEndptIdInternal ( BOS_UINT32 termNo )
{
   int i = 0;
   BOS_UINT32 tempEpIdx;

   /* Go through map table and return endpoint id */
   for( i = 0; i < DISPATCH_MAX_TERMINALS && dispTermMap[ i ].uTermNo != termNo; i++ );

   if( i < DISPATCH_MAX_TERMINALS )
   {
      /* Found matching terminal No, return endpoint id */
      tempEpIdx = dispTermMap[i].uEpIdx;
      return ( tempEpIdx );
   }

   /* No match found, return invalid handle */
   return (DISPATCH_INVALID);
}

/***********************************************************************************
** FUNCTION:   dispMapTermIdToEndptId
**
** PURPOSE:    Returns the id of the endpoint assigned to a specific terminal id and type
**
** PARAMETERS: termId - terminal id, terminalType - terminalType
**
** RETURNS:    Assigned endpoint id.
**
** NOTE:
***********************************************************************************/
BOS_UINT32 dispMapTermIdToEndptId ( BOS_UINT32 termId, TERMTYPE terminalType )
{
   BOS_UINT32 ret;

   DISP_MUTEX_ACQUIRE( dispMutex, 0 );
   ret = dispMapTermIdToEndptIdInternal( termId, terminalType );
   DISP_MUTEX_RELEASE( dispMutex, 0 );

   return ret;
}

/***********************************************************************************
** FUNCTION:   dispMapTermIdToEndptIdInternal
**
** PURPOSE:    Returns the id of the endpoint assigned to a specific terminal id and type
**
** PARAMETERS: termId - terminal id, terminalType - terminalType
**
** RETURNS:    Assigned endpoint id.
**
** NOTE:       This function assumes the dispatch mutex is already held
***********************************************************************************/
BOS_UINT32 dispMapTermIdToEndptIdInternal ( BOS_UINT32 termId, TERMTYPE terminalType )
{
   int i = 0;
   BOS_UINT32 tempEpIdx;

   /* Go through map table and return endpoint id */
   for( i = 0; i < DISPATCH_MAX_TERMINALS && 
         (dispTermMap[i].uTermId != termId || dispTermMap[i].type != terminalType); i++ );

   if( i < DISPATCH_MAX_TERMINALS )
   {
      /* Found matching terminal Id, return endpoint id */
      tempEpIdx = dispTermMap[i].uEpIdx;
      return ( tempEpIdx );
   }

   /* No match found, return invalid handle */
   return (DISPATCH_INVALID);
}


/***********************************************************************************
** FUNCTION:  dispMapTermIdToTermNum
**
** PURPOSE:    Maps a terminal id and terminal type to a system wide terminal number
**
** PARAMETERS: termId - terminal id, terminalType - terminalType
**
** RETURNS:    terminal number.
**
** NOTE:
***********************************************************************************/
BOS_UINT32 dispMapTermIdToTermNum ( BOS_UINT32 termId, TERMTYPE terminalType )
{
   BOS_UINT32 ret;

   DISP_MUTEX_ACQUIRE( dispMutex, 0 );
   ret = dispMapTermIdToTermNumInternal( termId, terminalType );
   DISP_MUTEX_RELEASE( dispMutex, 0 );

   return ret;
}

/***********************************************************************************
** FUNCTION:   dispMapTermIdToTermNumInternal
**
** PURPOSE:    Maps a terminal id and terminal type to a system wide terminal number
**
** PARAMETERS: termId - terminal id, terminalType - terminalType
**
** RETURNS:    terminal number.
**
** NOTE:       This function assumes the dispatch mutex is already held
***********************************************************************************/
BOS_UINT32 dispMapTermIdToTermNumInternal ( BOS_UINT32 termId, TERMTYPE terminalType )
{
   int i = 0;
   BOS_UINT32 tempTermNo;

   /* Go through map table and return terminal number Number */
   for( i = 0; i < DISPATCH_MAX_TERMINALS &&
         (dispTermMap[i].uTermId != termId || dispTermMap[i].type != terminalType); i++ );

   if( i < DISPATCH_MAX_TERMINALS )
   {
      /* Found matching terminal Id, return terminal number */
      tempTermNo = dispTermMap[i].uTermNo;
      return ( tempTermNo );
   }

   /* No match found, return invalid handle */
   return (DISPATCH_INVALID);
}

/***********************************************************************************
** FUNCTION:  dispMapEndptIdToTermNum
**
** PURPOSE:    Finds the assigned terminal for a specific endpoint id
**
** PARAMETERS: endptId - endpoint id
**
** RETURNS:    returns system wide terminal number for the specific assigned terminal
**
** NOTE:
***********************************************************************************/
BOS_UINT32 dispMapEndptIdToTermNum ( BOS_UINT32 endptId )
{
   BOS_UINT32 ret;

   DISP_MUTEX_ACQUIRE( dispMutex, 0 );
   ret = dispMapEndptIdToTermNumInternal( endptId );
   DISP_MUTEX_RELEASE( dispMutex, 0 );

   return ret;
}

/***********************************************************************************
** FUNCTION:  dispMapEndptIdToTermNumInternal
**
** PURPOSE:    Finds the assigned terminal for a specific endpoint id
**
** PARAMETERS: endptId - endpoint id
**
** RETURNS:    returns system wide terminal number for the specific assigned terminal
**
** NOTE:       This function assumes the dispatch mutex is already held
***********************************************************************************/
BOS_UINT32 dispMapEndptIdToTermNumInternal ( BOS_UINT32 endptId )
{
   int i = 0;
   BOS_UINT32 tempTermNo;

   /* Go through map table and return terminal for matching endpoint id */
   for( i = 0; i < DISPATCH_MAX_TERMINALS && dispTermMap[ i ].uEpIdx != endptId; i++ );

   if( i < DISPATCH_MAX_TERMINALS )
   {
      /* Found matching endpoint Id, return terminal number */
      tempTermNo = dispTermMap[i].uTermNo;
      return ( tempTermNo );
   }

   /* No match found, return invalid handle */
   return (DISPATCH_INVALID);
}

/***********************************************************************************
** FUNCTION:   mapTermNumToTermType
**
** PURPOSE:    Maps a terminal number to a terminal type
**
** PARAMETERS: termNo - System wide terminal number
**
** RETURNS:    mapped terminal type
**
** NOTE:
***********************************************************************************/
TERMTYPE mapTermNumToTermType ( BOS_UINT32 termNo )
{
   TERMTYPE ret;

   DISP_MUTEX_ACQUIRE( dispMutex, 0 );
   ret = mapTermNumToTermTypeInternal( termNo );
   DISP_MUTEX_RELEASE( dispMutex, 0 );

   return ret;
}

/***********************************************************************************
** FUNCTION:   mapTermNumToTermTypeInternal
**
** PURPOSE:    Maps a terminal number to a terminal type
**
** PARAMETERS: termNo - System wide terminal number
**
** RETURNS:    mapped terminal type
**
** NOTE:       This function assumes the dispatch mutex is already held
***********************************************************************************/
TERMTYPE mapTermNumToTermTypeInternal ( BOS_UINT32 termNo )
{
   int i = 0;
   TERMTYPE tempTermType;

   /* Go through map table and return terminal type */
   for( i = 0; i < DISPATCH_MAX_TERMINALS && dispTermMap[ i ].uTermNo != termNo; i++ );

   if( i < DISPATCH_MAX_TERMINALS )
   {
      /* Found matching terminal No, terminal type */
      tempTermType = dispTermMap[i].type;
      return ( tempTermType );
   }

   /* No match found, return invalid handle */
   return (DISPATCH_INVALID);
}

/***********************************************************************************
** FUNCTION:  dispProcessTermListUpdate
**
** PURPOSE:    Processses a new terminal list for a particular terminal type
**
** PARAMETERS: termList - list of terminal ids sep by a ',' , termType - terminalType
**
** RETURNS:    Nothing
**
** NOTE: This function updates the terminal map.
**       Mutex must be aquired prior to calling this function
***********************************************************************************/
static void dispProcessTermListUpdate( char * termList, TERMTYPE termType )
{
   BOS_UINT32 * termIdArray = NULL;
   int numTerm = 0;
   int i = 0, j = 0;
   char * termIdString = NULL;
   char * termListPtr = termList;
   char * pRemaining = NULL;
   BOS_BOOL found = BOS_FALSE;
   BOS_UINT32 firstEmptySlotIdx = DISPATCH_INVALID;

   /* Allocate array to hold terminal IDs */
   termIdArray = (BOS_UINT32 * )cm_alloc( sizeof(BOS_UINT32) * DISPATCH_MAX_TERMINALS );

   /* Tokenize list, convert to integers, for each element loop through it */
   while( (termIdString = strtok_r(termListPtr, ",", &pRemaining)) != NULL )
   {
      termIdArray[numTerm] = atoi(termIdString);
      numTerm++;
      termListPtr = NULL;
   }

   /* Remove Old Entries - Compare old Map to new list, and remove entries which are not present in new list*/
   for( ; i < DISPATCH_MAX_TERMINALS; i++ )
   {
      found = BOS_FALSE;

      /* Ignore empty slots in the term map */
      if( dispTermMap[i].type != TERMTYPE_UNKNOWN )
      {
         /* Iterate through the new list to see if we can find a matching terminal */
         for( j = 0; j < numTerm; j++ )
         {
            if( (dispTermMap[i].uTermId == termIdArray[j]) && (dispTermMap[i].type == termType ))
            {
               found = BOS_TRUE;
               break;
            }
         }

         /* If matching terminal from the old map was not found in the new list, and its of *
          * the same terminal type as the new list we must delete it from the map */
         if( !found && (dispTermMap[i].type == termType) )
         {
            dispTermMap[i].uTermNo = DISPATCH_INVALID;
            dispTermMap[i].uTermId = DISPATCH_INVALID;
            dispTermMap[i].type = TERMTYPE_UNKNOWN;
            dispTermMap[i].uEpIdx = DISPATCH_INVALID;
            dispTermMap[i].uEpRes = DISPATCH_INVALID;
            for( j = 0; j < DISPATCH_NUM_CALLS_PER_TERM; j++ )
            {
               dispTermMap[i].uCid[j] = DISPATCH_INVALID;
               dispTermMap[i].uLine[j] = DISPATCH_INVALID;
               dispTermMap[i].state[j] = CALL_INACTIVE;
            }
            DISP_LOGINFO(( "DeAssigning TerminalNo:%d ", i));
         }
      }
   }

   /* Add New Entries - Compare New list to old map, and add entries which are not present in map */
   for( i = 0; i < numTerm; i++ )
   {
      found = BOS_FALSE;
      firstEmptySlotIdx = DISPATCH_INVALID;

      /* Iterate through the old map to see if we can find a matching terminal */
      for( j = 0; j < DISPATCH_MAX_TERMINALS; j++ )
      {
         /* Check if matching terminal ID was found */
         if( (termIdArray[i] == dispTermMap[j].uTermId) && (dispTermMap[j].type == termType ))
         {
            found = BOS_TRUE;
            break;
         }
         else if( (firstEmptySlotIdx == DISPATCH_INVALID) && dispTermMap[j].type == TERMTYPE_UNKNOWN )
         {
            /* Keep track of first empty slot */
            firstEmptySlotIdx = j;
         }
      }

      /* If terminal was not found in the old map, add new terminal to first empty slot */
      if( !found )
      {
         /* Check if we came across an empty slot in the map table */
         if( firstEmptySlotIdx != DISPATCH_INVALID )
         {
            dispTermMap[ firstEmptySlotIdx ].uTermNo = firstEmptySlotIdx;
            dispTermMap[ firstEmptySlotIdx ].uTermId = termIdArray[i];
            dispTermMap[ firstEmptySlotIdx ].type = termType;
            dispTermMap[ firstEmptySlotIdx ].uEpIdx = DISPATCH_INVALID;
            dispTermMap[ firstEmptySlotIdx ].uEpRes = DISPATCH_INVALID;
            for( j = 0; j < DISPATCH_NUM_CALLS_PER_TERM; j++ )
            {
               dispTermMap[ firstEmptySlotIdx ].uCid[ j ] = DISPATCH_INVALID;
               dispTermMap[ firstEmptySlotIdx ].uLine[ j ] = DISPATCH_INVALID;
               dispTermMap[ firstEmptySlotIdx ].state[ j ] = CALL_INACTIVE;
            }
            DISP_LOGINFO(( "Assigning TerminalNo:%d to %s Terminal with termId:%d", firstEmptySlotIdx, getTermTypeStr(termType), termIdArray[i] ));
         }
         else
         {
            /* Error Case, basically means that we are trying to add more *
             * terminals but map is full. Just inform user and do nothing */
            DISP_LOGERROR(( "Dispatch Terminal Map is FULL!! Cannot add %s Terminal termId: %d.", getTermTypeStr(termType), termIdArray[i] ));
         }
      }
   }

   /* Free terminal array */
   cm_free(termIdArray);
   return;
}

/***********************************************************************************
** FUNCTION:  dispClearLineTable
**
** PURPOSE:    Clears the line table
**
** PARAMETERS: None
**
** RETURNS:    BOS_STATUS_ERR on failure
**
** NOTE: This function must be called after dispatch layer initialization
***********************************************************************************/
static BOS_STATUS dispClearLineTable ( void )
{
   int i;

   /* Go through map table */
   for( i = 0 ; i < DISPATCH_MAX_LINES; i++ )
   {
      dispLineTable[i].uLineNo = DISPATCH_INVALID;
      snprintf( dispLineTable[i].LineStatus,
                sizeof(dispLineTable[i].LineStatus),
                "%s",
                MDMVS_DISABLED );

      snprintf( dispLineTable[i].CallStatus,
                sizeof(dispLineTable[i].CallStatus),
                "%s",
                MDMVS_IDLE );
   }

   return BOS_STATUS_OK;
}

/***********************************************************************************
** FUNCTION:  dispClearTermMap
**
** PURPOSE:    Clears the terminal map
**
** PARAMETERS: None
**
** RETURNS:    BOS_STATUS_ERR on failure
**
** NOTE: This function must be called after dispatch layer initialization
***********************************************************************************/
static BOS_STATUS dispClearTermMap ( void )
{
   int i, j;

   /* Go through map table */
   for( i = 0 ; i < DISPATCH_MAX_TERMINALS; i++ )
   {
      dispTermMap[i].uTermNo = DISPATCH_INVALID;
      dispTermMap[i].uTermId = DISPATCH_INVALID;
      dispTermMap[i].type    = TERMTYPE_UNKNOWN;
      dispTermMap[i].uEpIdx  = DISPATCH_INVALID;
      dispTermMap[i].uEpRes  = DISPATCH_INVALID;
      for( j = 0; j < DISPATCH_NUM_CALLS_PER_TERM; j++ )
      {
         dispTermMap[ i ].uCid[ j ] = DISPATCH_INVALID;
         dispTermMap[ i ].uLine[ j ] = DISPATCH_INVALID;
         dispTermMap[ i ].state[ j ] = CALL_INACTIVE;
      }
   }

   return BOS_STATUS_OK;
}

/***********************************************************************************
** FUNCTION:   dispGetFxoTerm
**
** PURPOSE:    Gets the FXO terminal number, if it exists
**
** PARAMETERS: Nothing.
**
** RETURNS:    DISPATCH_INVALID on failure, terminal number on success
**
** NOTE:
***********************************************************************************/
BOS_UINT32 dispGetFxoTerm()
{
   int i;
   BOS_UINT32 uTerm = DISPATCH_INVALID;

   DISP_MUTEX_ACQUIRE( dispMutex, 0 );

   for( i = 0 ; i < DISPATCH_MAX_TERMINALS && dispTermMap[i].type != TERMTYPE_FXO; i++ );
   if( i < DISPATCH_MAX_TERMINALS )
   {
      uTerm = dispTermMap[i].uTermNo;
   }

   DISP_MUTEX_RELEASE( dispMutex, 0 );

   return uTerm;
}


/***********************************************************************************
** FUNCTION:  dispSetLineStatus
**
** PURPOSE:    Sets the line state
**
** PARAMETERS: lineNo, line State
**
** RETURNS:    BOS_STATUS_ERR on failure
**
** NOTE: This function must be called after dispatch layer initialization
***********************************************************************************/
BOS_STATUS dispSetLineStatus ( BOS_UINT32 lineNo, char * state )
{
   int i, vpInst, lineInst, type;
   BOS_UINT32 foundLine = DISPATCH_INVALID;
   BOS_STATUS status = BOS_STATUS_ERR;
   DAL_VOICE_PARMS parms; /* Used for dal functions */

   if ( !dispMutex )
   {
      return BOS_STATUS_ERR;
   }

   DISP_LOGINFO(( "line 0x%08X status %s", lineNo, state ));

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   /* Go through map table */
   for( i = 0 ; i < DISPATCH_MAX_LINES; i++ )
   {
      /* Keep track of the first free line that we found */
      if( dispLineTable[i].uLineNo == DISPATCH_INVALID && foundLine == DISPATCH_INVALID )
      {
         foundLine = i;
      }

      /* Overwrite freeline if found a match */
      if( lineNo == dispLineTable[i].uLineNo )
      {
         foundLine = i;
         break;
      }
   }

   if( foundLine != DISPATCH_INVALID )
   {
      dispLineTable[foundLine].uLineNo = lineNo;
      snprintf( dispLineTable[foundLine].LineStatus,
                sizeof(dispLineTable[foundLine].LineStatus),
                "%s",
                state );
      status = BOS_STATUS_OK;
   }
   else
   {
      DISP_LOGERROR(( "ERROR! Cannot find matching line in line table for lineNo %d", lineNo ));
      status = BOS_STATUS_ERR;
   }

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   voiceCmsAcquireLock();

   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   dalVoice_mapAcntNumToLineInst( vpInst, lineNo, &lineInst );

   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   dalVoice_GetCallCtrlLineAssocType(  &parms, &type );
   parms.op[1] = parms.op[2]; /* parms.op[2] is return value of associated sip client instance*/
   parms.op[2] = 0;

   dalVoice_SetSipClientStatus( &parms, state);

   voiceCmsReleaseLock();

   return status;
}

/***********************************************************************************
** FUNCTION:  dispGetLineStatus
**
** PURPOSE:    Gets the line state
**
** PARAMETERS: lineNo, <out> State, <in> maxLen (size of state buffer)
**
** RETURNS:    BOS_STATUS_ERR on failure
**
** NOTE: This function must be called after dispatch layer initialization
***********************************************************************************/
BOS_STATUS dispGetLineStatus ( BOS_UINT32 lineNo, char * state, BOS_UINT32 maxLen )
{
   int i;
   BOS_STATUS status = BOS_STATUS_ERR;

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   /* Go through map table */
   for( i = 0; i < DISPATCH_MAX_LINES && lineNo != dispLineTable[i].uLineNo; i++ );

   if( i < DISPATCH_MAX_LINES )
   {
      snprintf( state, maxLen, "%s", dispLineTable[i].LineStatus );
      status = BOS_STATUS_OK;
   }
   else
   {
      DISP_LOGERROR(( "ERROR! Cannot find matching line in line table for lineNo %d", lineNo ));
      status = BOS_STATUS_ERR;
   }

   DISP_MUTEX_RELEASE( dispMutex, 1 );
   
   DISP_LOGDEBUG(( "line %u status %s", lineNo, state ));

   return status;
}

/***********************************************************************************
** FUNCTION:  dispSetCallStatus
**
** PURPOSE:    Sets the call status on a given line
**
** PARAMETERS: lineNo, <out> state
**
** RETURNS:    BOS_STATUS_ERR on failure
**
** NOTE: This function must be called after dispatch layer initialization
***********************************************************************************/
BOS_STATUS dispSetCallStatus ( BOS_UINT32 lineNo, char * state )
{
   int i, vpInst, lineInst;
   BOS_UINT32 foundLine = DISPATCH_INVALID;
   BOS_STATUS status = BOS_STATUS_ERR;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   char  ccStatus[DISPATCH_LINE_STATUS_SIZE];

   DISP_LOGINFO(( "call status %s", state ));

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   /* Go through map table */
   for( i = 0 ; i < DISPATCH_MAX_LINES; i++ )
   {
      /* Keep track of the first free line that we found */
      if( dispLineTable[i].uLineNo == DISPATCH_INVALID && foundLine == DISPATCH_INVALID )
      {
         foundLine = i;
      }

      /* Overwrite freeline if found a match */
      if( lineNo == dispLineTable[i].uLineNo )
      {
         foundLine = i;
         break;
      }
   }

   if( foundLine != DISPATCH_INVALID )
   {
      dispLineTable[foundLine].uLineNo = lineNo;
      snprintf( dispLineTable[foundLine].CallStatus,
                sizeof(dispLineTable[foundLine].CallStatus),
                "%s",
                state );
      status = BOS_STATUS_OK;
   }
   else
   {
      DISP_LOGERROR(( "ERROR! Cannot find matching line in line table for lineNo %d", lineNo ));
      status = BOS_STATUS_ERR;
   }

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   memset( ccStatus, 0, sizeof(ccStatus));
   mapCctkCallStatus( state, ccStatus, sizeof(ccStatus) );

   DISP_LOGDEBUG(( "map state %s to status %s", state, ccStatus ));
   voiceCmsAcquireLock();

   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   dalVoice_mapAcntNumToLineInst( vpInst, lineNo, &lineInst );

   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   dalVoice_SetCallCtrlLineCallStatus( &parms, ccStatus);

   voiceCmsReleaseLock();

   return status;
}


/***********************************************************************************
** FUNCTION:  dispGetCallStatus
**
** PURPOSE:    Gets the call status on a given line
**
** PARAMETERS: lineNo, <out> state, <in> maxLen (size of state buffer)
**
** RETURNS:    BOS_STATUS_ERR on failure
**
** NOTE: This function must be called after dispatch layer initialization
***********************************************************************************/
BOS_STATUS dispGetCallStatus ( BOS_UINT32 lineNo, char * state, BOS_UINT32 maxLen )
{
   int i;
   BOS_STATUS status = BOS_STATUS_ERR;

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   /* Go through map table */
   for( i = 0; i < DISPATCH_MAX_LINES && lineNo != dispLineTable[i].uLineNo; i++ );

   if( i < DISPATCH_MAX_LINES )
   {
      snprintf( state, maxLen, "%s", dispLineTable[i].CallStatus );
      status = BOS_STATUS_OK;
   }
   else
   {
      DISP_LOGERROR(( "ERROR! Cannot find matching line in line table for lineNo %d", lineNo ));
      status = BOS_STATUS_ERR;
   }

   DISP_MUTEX_RELEASE( dispMutex, 1 );
   
   DISP_LOGDEBUG(( "call status %s", state ));

   return status;
}

/***********************************************************************************
** FUNCTION:  dispAllLinesIdle
**
** PURPOSE:    Checks if all lines are idle (i.e. no active calls)
**
** PARAMETERS: none
**
** RETURNS:    BOS_TRUE if all lines are idle, BOS_FALSE otherwise
**
** NOTE: This function must be called after dispatch layer initialization
***********************************************************************************/
BOS_BOOL dispAllLinesIdle(void)
{
   int i;
   BOS_BOOL retVal = BOS_TRUE;

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   /* Go through map table */
   for( i = 0; i < DISPATCH_MAX_LINES; i++ )
   {
      if (strcmp(dispLineTable[i].CallStatus, MDMVS_IDLE))
      {
         retVal = BOS_FALSE;
      }
   }

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   return retVal;
}

/***********************************************************************************
** FUNCTION:  dispUpdateStaticEptAlloc
**
** PURPOSE:    Assigns endpoints to all static terminals
**
** PARAMETERS: None
**
** RETURNS:    BOS_STATUS_ERR on FAILURE
**
** NOTE: This function must be called after dispatch layer initialization. Mutex must be taken beforehand
***********************************************************************************/
static BOS_STATUS dispUpdateStaticEptAlloc( void )
{
   /* Since this can only happen once at bootup, we can make certain assumptions here *
    * (1) All static terminals dont have any assigned endpoints                       *
    * (2) All FXS terminals appear together and before the FXO terminals in the term  *
    *     map                                                                         */
   int i,j;

   /* Iterate through the list of created endpoints, and assign
    * all to their respective terminals */
   for( i = 0; i < vrgEndptGetNumEndpoints(); i++ )
   {
      for( j = 0; j < DISPATCH_MAX_TERMINALS; j++ )
      {
         /* If terminal type is not unknown and it has an invalid current      *
          * ept id and its type matches the endpt type, make the association rightaway */
         if( ( dispTermMap[j].type != TERMTYPE_UNKNOWN ) &&
             ( dispTermMap[j].uEpIdx == DISPATCH_INVALID ) &&
             ( dispTermMap[j].type == mapEptTypeToTermType(vrgEndptArchive[i].endptType) ) )
         {
            DISP_LOGINFO(( "Assigning Ept:%d to TerminalId:%d TermType:%d", vrgEndptArchive[i].lineId, dispTermMap[j].uTermId, dispTermMap[j].type ));
            dispTermMap[j].uEpIdx = vrgEndptArchive[i].lineId;

            /* Only one assignment is allowed; Skip to the next endpoint */
            break;
         }
      }
   }

   return BOS_STATUS_OK;
}

/***********************************************************************************
** FUNCTION:   dispProcessCallNew
**
** PURPOSE:    Assign a call-id to a terminal
**
** PARAMETERS: termNo - terminal number
**             uCid   - Call id of this call
**             uLine  - Line id of this call
**
** RETURNS:    BOS_STATUS_ERR on failure.
***********************************************************************************/
BOS_STATUS dispProcessCallNew( BOS_UINT32 termNo, BOS_UINT32 uCid, BOS_UINT32 uLine )
{
   BOS_UINT32 i, j;
   BOS_BOOL bFound = BOS_FALSE;
   DISP_LOGDEBUG(( "Enter" ));

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   /* Dump Term Map - Use internal function since we already have the mutex */
   dispDumpTermMapInternal();
   for( i = 0; i < DISPATCH_MAX_TERMINALS && dispTermMap[ i ].uTermNo != termNo; i++ );
   if( i == DISPATCH_MAX_TERMINALS )
   {
      DISP_LOGERROR(( "Error: dispTermMap full, DISPATCH_MAX_TERMINALS=%u, termNo=%u, uCid=0x%08x, uLine=%u",
         DISPATCH_MAX_TERMINALS, termNo, uCid, uLine ));
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return BOS_STATUS_ERR;
   }

   /* If there exists a call-id already for this terminal, don't assign a new
   ** call id.
   */
   for( j = 0; j < DISPATCH_NUM_CALLS_PER_TERM; j++ )
   {
      if( dispTermMap[ i ].uCid[ j ] != DISPATCH_INVALID &&
          dispTermMap[ i ].uCid[ j ] == uCid )
      {
         dispTermMap[ i ].uLine[ j ] = uLine;
         bFound = BOS_TRUE;

         DISP_LOGINFO(( "Found cid [%X] term [%X] index [%d] state [%d]", uCid, i, j,dispTermMap[ i ].state[ j ] ));
         break;
      }
   }

   /* If none existed, assign one now */
   if( bFound == BOS_FALSE )
   {
      for( j = 0 ; j < DISPATCH_NUM_CALLS_PER_TERM; j++ )
      {
         if ( dispTermMap[ i ].uCid[ j ] == DISPATCH_INVALID )
         {
            DISP_LOGINFO(( "Assign cid [%X] to term [%X] index [%d]", uCid, i, j ));

            dispTermMap[ i ].uCid[ j ] = uCid;
            dispTermMap[ i ].uLine[ j ] = uLine;
            dispTermMap[ i ].state[ j ] = CALL_INACTIVE;
            bFound = BOS_TRUE;
            break;
         }
      }
   }

   if( bFound == BOS_FALSE )
   {
      DISP_LOGERROR(( "No free space for new call-id [%X]! Something went wrong!", uCid ));
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return BOS_STATUS_ERR;
   }

   /* Dump Term Map - Use internal function since we already have the mutex */
   dispDumpTermMapInternal();

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   return BOS_STATUS_OK;
}

/***********************************************************************************
** FUNCTION:   dispProcessIncoming
**
** PURPOSE:    Reserve an endpoint if necessary for this call
**
** PARAMETERS: termNo - terminal number
**             uCid   - Call id of this call
**
** RETURNS:    BOS_STATUS_ERR on failure.
***********************************************************************************/
BOS_STATUS dispProcessIncoming( BOS_UINT32 termNo, BOS_UINT32 uCid )
{
   BOS_UINT32 i, j, k;

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );
   for( i = 0; i < DISPATCH_MAX_TERMINALS && dispTermMap[ i ].uTermNo != termNo; i++ );
   if( i == DISPATCH_MAX_TERMINALS )
   {
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return BOS_STATUS_ERR;
   }

   /* Dump Term Map - Use internal function since we already have the mutex */
   dispDumpTermMapInternal();

   /* If an endpoint is already reserved */
   if( dispTermMap[i].uEpRes != DISPATCH_INVALID )
   {
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return BOS_STATUS_OK;
   }

   /* If an endpoint is already assigned, use that endpoint. */
   if( dispTermMap[ i ].uEpIdx != DISPATCH_INVALID )
   {
      /* Dump Term Map - Use internal function since we already have the mutex */
      dispDumpTermMapInternal();
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return BOS_STATUS_OK;
   }

   /* If any other terminal with the same cid has a reserved ep and no
   ** assigned ep, use that reserved ep.
   */
   for( j = 0; j < DISPATCH_MAX_TERMINALS ; j++ )
   {
      for( k = 0; k < DISPATCH_NUM_CALLS_PER_TERM ; k++ )
      {
         if ( dispTermMap[ j ].uCid[ k ] == uCid &&
              dispTermMap[ j ].uEpIdx == DISPATCH_INVALID &&
              dispTermMap[ j ].uEpRes != DISPATCH_INVALID )
         {
            dispTermMap[ i ].uEpRes = dispTermMap[ j ].uEpRes;
            /* Dump Term Map - Use internal function since we already have the mutex */
            dispDumpTermMapInternal();
            DISP_MUTEX_RELEASE( dispMutex, 1 );
            return BOS_STATUS_OK;
         }
      }
   }

   DISP_MUTEX_RELEASE( dispMutex, 1 );
   return BOS_STATUS_ERR;
}

/***********************************************************************************
** FUNCTION:   dispProcessIncomingEnd
**
** PURPOSE:    Unreserve an endpoint if necessary for this call
**
** PARAMETERS: termNo - terminal number
**             uCid   - Call id of this call
**
** RETURNS:    BOS_STATUS_ERR on failure.
***********************************************************************************/
BOS_STATUS dispProcessIncomingEnd( BOS_UINT32 termNo, BOS_UINT32 uCid )
{
   BOS_UINT32 i, j;

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   /* Dump Term Map - Use internal function since we already have the mutex */
   dispDumpTermMapInternal();
   for( i = 0; i < DISPATCH_MAX_TERMINALS && dispTermMap[ i ].uTermNo != termNo; i++ );
   if( i == DISPATCH_MAX_TERMINALS )
   {
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return BOS_STATUS_ERR;
   }

   for( j = 0 ; j < DISPATCH_NUM_CALLS_PER_TERM ; j++ )
   {
      /* Only unassign if call is not active i.e session has not been established
      ** If session has been established or muted, only a sesssion delete will
      ** unassign the cid. This handles the scenario where a session creation
      ** happens before a callwaiting/ringing end
      */
      if( (dispTermMap[ i ].uCid[ j ] == uCid) && (dispTermMap[ i ].state[ j ] == CALL_INACTIVE) )
      {
         DISP_LOGINFO(( "UnAssign cid 0x%X term %d index %d state %d", uCid, i, j,dispTermMap[ i ].state[ j ] ));
         dispTermMap[ i ].uCid[ j ] = DISPATCH_INVALID;
         dispTermMap[ i ].uLine[ j ] = DISPATCH_INVALID;
         dispTermMap[ i ].state[ j ] = CALL_INACTIVE;
         break;
      }
   }

   /* Dump Term Map - Use internal function since we already have the mutex */
   dispDumpTermMapInternal();
   DISP_MUTEX_RELEASE( dispMutex, 1 );

   return BOS_STATUS_OK;
}

/***********************************************************************************
** FUNCTION:   dispProcessOnhook
**
** PURPOSE:    Unassign an endpoint if there is no call id for this terminal. If a
**             call id exists, we rely on session deletion to unassign the endpt.
**
** PARAMETERS: termNo - terminal number
**
** RETURNS:    BOS_STATUS_ERR on failure.
***********************************************************************************/
BOS_STATUS dispProcessOnhook( BOS_UINT32 termNo )
{
   BOS_UINT32 i, j;
   BOS_UINT32 uCount = 0;

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   /* Dump Term Map - Use internal function since we already have the mutex */
   dispDumpTermMapInternal();
   for( i = 0; i < DISPATCH_MAX_TERMINALS && dispTermMap[ i ].uTermNo != termNo; i++ );
   if( i == DISPATCH_MAX_TERMINALS )
   {
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return BOS_STATUS_ERR;
   }

   /* If we have less no more call-ids and an assigned endpoint, we need to
   ** remove the assignment. Otherwise, we let session deletion take care of
   ** removing the endpoint assignment.
   */
   for( j = 0 ; j < DISPATCH_NUM_CALLS_PER_TERM ; j++ )
   {
      if( dispTermMap[ i ].uCid[ j ] != DISPATCH_INVALID )
      {
         uCount++;
         break;
      }
   }

   /* Dump Term Map - Use internal function since we already have the mutex */
   dispDumpTermMapInternal();

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   return BOS_STATUS_OK;
}

/***********************************************************************************
** FUNCTION:   dispProcessOffhook
**
** PURPOSE:    Reserve and/or assign an endpoint if necessary for this call
**
** PARAMETERS: termNo - terminal number
**
** RETURNS:    BOS_STATUS_ERR on failure.
***********************************************************************************/
BOS_STATUS dispProcessOffhook( BOS_UINT32 termNo )
{
   BOS_UINT32 i;

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   /* Dump Term Map - Use internal function since we already have the mutex */
   dispDumpTermMapInternal();
   for( i = 0; i < DISPATCH_MAX_TERMINALS && dispTermMap[ i ].uTermNo != termNo; i++ );
   if( i == DISPATCH_MAX_TERMINALS )
   {
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return BOS_STATUS_ERR;
   }

   /* If we already have an assigned endpoint and no reserved endpoint,
   ** do nothing */
   if( dispTermMap[ i ].uEpIdx != DISPATCH_INVALID &&
       dispTermMap[ i ].uEpRes == DISPATCH_INVALID )
   {
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return BOS_STATUS_OK;
   }
   /* If we have no assigned endpoint, but we have a reserved endpoint, set
   ** the assigned to the reserved and remove the reserved. */
   if( dispTermMap[ i ].uEpIdx == DISPATCH_INVALID &&
            dispTermMap[ i ].uEpRes != DISPATCH_INVALID )
   {
      dispTermMap[ i ].uEpIdx = dispTermMap[ i ].uEpRes;
      dispTermMap[ i ].uEpRes = DISPATCH_INVALID;
   }
   /* If we have an assigned and a reserved endpoint, then simply remove
   ** the reserved endpoint.
   */
   else if( dispTermMap[ i ].uEpIdx != DISPATCH_INVALID &&
            dispTermMap[ i ].uEpRes != DISPATCH_INVALID )
   {
      assert( dispTermMap[ i ].uEpIdx == dispTermMap[ i ].uEpRes );

      dispTermMap[ i ].uEpRes = DISPATCH_INVALID;
   }

   /* Dump Term Map - Use internal function since we already have the mutex */
   dispDumpTermMapInternal();

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   return BOS_STATUS_OK;
}

/***********************************************************************************
** FUNCTION:   dispProcessSesDelete
**
** PURPOSE:    Unassign an endpoint if necessary for this call
**
** PARAMETERS: termNo - terminal number
**             uCid   - Call id of this call
**
** RETURNS:    BOS_STATUS_ERR on failure.
**
** NOTES:      Session deletion assumes that an endpoint is assigned.
***********************************************************************************/
BOS_STATUS dispProcessSesDelete( BOS_UINT32 termNo, BOS_UINT32 uCid )
{
   BOS_UINT32 i, j;
   BOS_UINT32 uCount = 0;
   DISP_LOGDEBUG(( "Enter, termNo(%u), uCid(%u)", termNo, uCid ));

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );
   /* Dump Term Map - Use internal function since we already have the mutex */
   dispDumpTermMapInternal();
   for( i = 0; i < DISPATCH_MAX_TERMINALS && dispTermMap[ i ].uTermNo != termNo; i++ );
   if( i == DISPATCH_MAX_TERMINALS )
   {
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return BOS_STATUS_ERR;
   }
   
   /* Session deletion processing should remove the call-id associated with this terminal.
   ** The only time the endpoint is unassigned is during on-hook processing.
   */
   for( j = 0; j < DISPATCH_NUM_CALLS_PER_TERM; j++ )
   {
      if ( dispTermMap[ i ].uCid[ j ] == uCid )
      {
         DISP_LOGINFO(( "UnAssign cid 0x%X term %d index %d", uCid, i, j ));

         dispTermMap[ i ].uCid[ j ] = DISPATCH_INVALID;
         dispTermMap[ i ].uLine[ j ] = DISPATCH_INVALID;
         dispTermMap[ i ].state[ j ] = CALL_INACTIVE;
      }
   }

   /* Count the number of valid call ids for this terminal */
   for( j = 0; j < DISPATCH_NUM_CALLS_PER_TERM; j++ )
   {
      if ( dispTermMap[ i ].uCid[ j ] != DISPATCH_INVALID )
      {
         uCount++;
      }
   }

   /* Dump Term Map - Use internal function since we already have the mutex */
   dispDumpTermMapInternal();

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   return BOS_STATUS_OK;
}

/***********************************************************************************
** FUNCTION:   dispProcessSesCreate
**
** PURPOSE:    Assign an endpoint to a terminal if necessary for this call
**
** PARAMETERS: termNo - terminal number
**             uCid   - Call id of this call
**             uLine  - Line id of this call
**
** RETURNS:    BOS_STATUS_ERR on failure.
**
** NOTES:      Session creation assumes that an endpoint is assigned.
***********************************************************************************/
BOS_STATUS dispProcessSesCreate( BOS_UINT32 termNo, BOS_UINT32 uCid, BOS_UINT32 uLine )
{
   int vpInst = 0, fxsInst = 0; /* Maps CM<->MDM lines */
   char tempObj[MAX_STR] = { 0 };
   DAL_VOICE_PARMS parms = { 0 };
   CmsRet ret;
   BOS_BOOL bFaxDetection;
   BOS_UINT32 uDtmfMinPlayout;
   BOS_UINT32 uTermId = dispMapTermNumToTermId( termNo );

   DISP_LOGINFO(( "termNo(0x%X), uCid(0x%X), uLine(0x%X), uTermId(%d)",
                  termNo, uCid, uLine, uTermId ));

   /* Configure DAL params for FXS */
   voiceCmsAcquireLock();
   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   parms.op[0] = vpInst;
   parms.op[1] = uTermId;
   dalVoice_mapPotsFxsNumToInst( &parms, &fxsInst );
   parms.op[1] = fxsInst;
   voiceCmsReleaseLock();

   /* Get configuration */
   memset(tempObj, 0, sizeof(tempObj));
   voiceCmsAcquireLock();
   ret = dalVoice_GetEndPntDtmfMinPlayout(&parms, tempObj, sizeof(tempObj));
   voiceCmsReleaseLock();
   uDtmfMinPlayout = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                       ? atoi( tempObj )
                       : 0 );

   memset(tempObj, 0, sizeof(tempObj));
   voiceCmsAcquireLock();
   ret = dalVoice_GetEndPntFaxDetection(&parms, tempObj, sizeof(tempObj));
   voiceCmsReleaseLock();
   bFaxDetection = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                     ? convertStringToBool( tempObj )
                     : BOS_FALSE );

   DISP_LOGDEBUG(( "uDtmfMinPlayout(%u), bFaxDetection(%u)", uDtmfMinPlayout, bFaxDetection ));

   /* Configure relevant endpoint parameters */
   int iEprovFaxDetect = 0;
   UINT32 uEprovDtmfPlayout = 0;
   EPSTATUS epRet;
   BOS_BOOL bWrite = BOS_FALSE;

   epRet = vrgEndptProvGet(termNo, EPPROV_FaxDetection, &iEprovFaxDetect, sizeof(iEprovFaxDetect));
   if (epRet != EPSTATUS_SUCCESS)
   {
      DISP_LOGINFO(( "Could not read EPPROV_FaxDetection, %d", epRet ));
      bWrite = BOS_TRUE;
   }
   if (bWrite || iEprovFaxDetect != bFaxDetection)
   {
      iEprovFaxDetect = bFaxDetection;
      /* This provisioning item is read on vrgEndptCreateConnection() which is after this point. */
      epRet = vrgEndptProvSet(termNo, EPPROV_FaxDetection, &iEprovFaxDetect, sizeof(iEprovFaxDetect));
      if (epRet != EPSTATUS_SUCCESS)
      {
         DISP_LOGERROR(( "Could not write EPPROV_FaxDetection, %d", epRet ));
      }
   }

   bWrite = BOS_FALSE;
   epRet = vrgEndptProvGet(termNo, EPPROV_DTMFPlayout, &uEprovDtmfPlayout, sizeof(uEprovDtmfPlayout));
   if (epRet != EPSTATUS_SUCCESS)
   {
      DISP_LOGINFO(( "Could not read EPPROV_DTMFPlayout, %d", epRet ));
      bWrite = BOS_TRUE;
   }
   if (bWrite || uEprovDtmfPlayout != uDtmfMinPlayout)
   {
      uEprovDtmfPlayout = uDtmfMinPlayout;
      epRet = vrgEndptProvSet(termNo, EPPROV_DTMFPlayout, &uEprovDtmfPlayout, sizeof(uEprovDtmfPlayout));
      if (epRet != EPSTATUS_SUCCESS)
      {
         DISP_LOGERROR(( "Could not write EPPROV_DTMFPlayout, %d", epRet ));
      }
      else
      {
         BOS_UINT32 eptId = dispMapTermNumToEndptId( termNo );
         if ( eptId != DISPATCH_INVALID )
         {
            /* Need to also update the DSP so calling EPSIG_UPDATE_DTMFPLAYOUT signal as well. */
            DISP_LOGDEBUG(( "Sending EPSIG_UPDATE_DTMFPLAYOUT, eptId=%u", eptId ));

            vrgEndptSignal( (ENDPT_STATE *)&vrgEndptArchive[ eptId ],   /* Pointer to the endpoint state object */
                            -1,                                         /* VRG cnxId */
                            EPSIG_UPDATE_DTMFPLAYOUT,                   /* Signal */
                            0,                                          /* Signal Value - not used */
                            -1,                                         /* Duration - not used */
                            -1,                                         /* Period - not used */
                            -1 );                                       /* Repetition - not used */
         }
      }
   }

   BOS_UINT32 i, j;

   /* Make sure the call id is assigned to the terminal */
   if( dispProcessCallNew( termNo, uCid, uLine ) != BOS_STATUS_OK )
   {
      DISP_LOGERROR(( "Unable to assign cid [%X]", uCid ));
      return BOS_STATUS_ERR;
   }

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   /* Dump Term Map - Use internal function since we already have the mutex */
   dispDumpTermMapInternal();
   for( i = 0; i < DISPATCH_MAX_TERMINALS && dispTermMap[ i ].uTermNo != termNo; i++ );
   if( i == DISPATCH_MAX_TERMINALS )
   {
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return BOS_STATUS_ERR;
   }

   /* Find the call id associated with this terminal.
   */
   for( j = 0; j < DISPATCH_NUM_CALLS_PER_TERM; j++ )
   {
      if( dispTermMap[ i ].uCid[ j ] != DISPATCH_INVALID && dispTermMap[ i ].uCid[ j ] == uCid )
      {
         dispTermMap[ i ].uLine[ j ] = uLine;
         dispTermMap[ i ].state[ j ] = CALL_ACTIVE;

         /* If there was a reserved ep for this terminal, clear
         ** reservation since now ept will have been assigned */
         if( (dispTermMap[ i ].uEpRes != DISPATCH_INVALID) && (dispTermMap[ j ].uEpIdx != DISPATCH_INVALID) )
         {
            dispTermMap[ i ].uEpRes = DISPATCH_INVALID;
         }

         DISP_LOGINFO(( "cid [%X] term [%X] index [%d] state [%d]", uCid, i, j,dispTermMap[ i ].state[ j ] ));

         /* Dump Term Map - Use internal function since we already have the mutex */
         dispDumpTermMapInternal();

         DISP_MUTEX_RELEASE( dispMutex, 1 );

         return BOS_STATUS_OK;
      }
   }

   DISP_LOGERROR(("No free space for new call-id [%X]! Something went wrong!", uCid ));
   DISP_MUTEX_RELEASE( dispMutex, 1 );

   return BOS_STATUS_ERR;
}

/***********************************************************************************
** FUNCTION:   dispGetReservedEndpt
**
** PURPOSE:    Find the reserved endpoint for this terminal
**
** PARAMETERS: termNo - terminal number
**
** RETURNS:    DISPATCH_INVALID.
***********************************************************************************/
BOS_UINT32 dispGetReservedEndpt( BOS_UINT32 termNo )
{
   BOS_UINT32 i;
   BOS_UINT32 tempEpIdx;

   DISP_MUTEX_ACQUIRE( dispMutex, 0 );
   for( i = 0; i < DISPATCH_MAX_TERMINALS && dispTermMap[ i ].uTermNo != termNo; i++ );
   if( i == DISPATCH_MAX_TERMINALS )
   {
      DISP_MUTEX_RELEASE( dispMutex, 0 );
      return BOS_STATUS_ERR;
   }

   /* If an endpoint is already Reserverd, use that endpoint. */
   if( dispTermMap[ i ].uEpRes != DISPATCH_INVALID )
   {
      tempEpIdx = dispTermMap[ i ].uEpRes;
      DISP_MUTEX_RELEASE( dispMutex, 0 );
      return tempEpIdx;
   }
   else if( dispTermMap[ i ].uEpIdx != DISPATCH_INVALID )
   {
      tempEpIdx = dispTermMap[ i ].uEpIdx;
      DISP_MUTEX_RELEASE( dispMutex, 0 );
      return tempEpIdx;
   }

   DISP_MUTEX_RELEASE( dispMutex, 0 );

   return DISPATCH_INVALID;
}


/***********************************************************************************
** FUNCTION:   dispSetCallState
**
** PURPOSE:    Set the call state of a particular call
**
** PARAMETERS: uTerminal  - terminal id
**             uCid       - call id
**             state      - new call state
**
** RETURNS:    BOS_STATUS_OK on success, BOS_STATUS_ERR otherwise.
***********************************************************************************/
BOS_STATUS dispSetCallState( BOS_UINT32 uTerminal, BOS_UINT32 uCid, DISPATCH_CALL_STATE state )
{
   BOS_UINT32 i, j;
   BOS_BOOL bFound = BOS_FALSE;
   DISP_LOGDEBUG(( "Enter, setting cid [%X] to state %d for terminal %d",
         uCid, state, uTerminal ));

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   for( i = 0; i < DISPATCH_MAX_TERMINALS && dispTermMap[ i ].uTermNo != uTerminal; i++ );
   if( i == DISPATCH_MAX_TERMINALS )
   {
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return BOS_STATUS_ERR;
   }

   /* If there exists a call-id already for this terminal, don't assign a new
   ** call id.
   */
   for( j = 0; j < DISPATCH_NUM_CALLS_PER_TERM; j++ )
   {
      if( dispTermMap[ i ].uCid[ j ] != DISPATCH_INVALID &&
          dispTermMap[ i ].uCid[ j ] == uCid )
      {
         bFound = BOS_TRUE;
         /* Set the new state */
         dispTermMap[ i ].state[ j ] = state;
         break;
      }

      DISP_LOGINFO(( "list cid 0x%X term %d index %d ", dispTermMap[i].uCid[j], i, j ));
   }

   if( bFound == BOS_FALSE )
   {
      DISP_LOGERROR(( "No call-id [%X] for terminal [%X]!", uCid, uTerminal ));
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return BOS_STATUS_ERR;
   }

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   return BOS_STATUS_OK;
}

/***********************************************************************************
** FUNCTION:   dispGetActiveLine
**
** PURPOSE:    Gets the line for the active call on a particular terminal.
**
** PARAMETERS: uTerminal  - terminal id
**
** RETURNS:    Line ID on success, DISPATCH_INVALID otherwise.
***********************************************************************************/
BOS_UINT32 dispGetActiveLine( BOS_UINT32 uTerminal )
{
   BOS_UINT32 i, j;
   BOS_UINT32 uRet = DISPATCH_INVALID;

   DISP_MUTEX_ACQUIRE( dispMutex, 0 );

   for( i = 0; i < DISPATCH_MAX_TERMINALS && dispTermMap[ i ].uTermNo != uTerminal; i++ );
   if( i == DISPATCH_MAX_TERMINALS )
   {
      DISP_MUTEX_RELEASE( dispMutex, 0 );
      return DISPATCH_INVALID;
   }

   /* If there exists a call-id already for this terminal, don't assign a new
   ** call id.
   */
   for( j = 0; j < DISPATCH_NUM_CALLS_PER_TERM; j++ )
   {
      if( dispTermMap[ i ].uCid[ j ] != DISPATCH_INVALID &&
          dispTermMap[ i ].uLine[ j ] != DISPATCH_INVALID &&
          dispTermMap[ i ].state[ j ] == CALL_ACTIVE )
      {
         uRet = dispTermMap[ i ].uLine[ j ];
         DISP_MUTEX_RELEASE( dispMutex, 0 );
         return uRet;
      }
   }

   DISP_MUTEX_RELEASE( dispMutex, 0 );
   return DISPATCH_INVALID;
}

/***********************************************************************************
** FUNCTION:   dispGetActiveCall
**
** PURPOSE:    Gets the first active call on a particular terminal.
**
** PARAMETERS: uTerminal  - terminal id
**
** RETURNS:    Call ID on success, DISPATCH_INVALID otherwise.
***********************************************************************************/
BOS_UINT32 dispGetActiveCall( BOS_UINT32 uTerminal )
{
   BOS_UINT32 i, j, uCid;
   BOS_BOOL bFound = BOS_FALSE;

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   for( i = 0; i < DISPATCH_MAX_TERMINALS && dispTermMap[ i ].uTermNo != uTerminal; i++ );
   if( i == DISPATCH_MAX_TERMINALS )
   {
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return DISPATCH_INVALID;
   }

   /* If an active call with a valid call-id exists, return it
   */
   for( j = 0; j < DISPATCH_NUM_CALLS_PER_TERM; j++ )
   {
      if( dispTermMap[ i ].uCid[ j ] != DISPATCH_INVALID &&
          dispTermMap[ i ].state[ j ] == CALL_ACTIVE )
      {
         uCid = dispTermMap[ i ].uCid[ j ];
         bFound = BOS_TRUE;
         break;
      }
   }

   if( bFound == BOS_FALSE )
   {
      DISP_LOGERROR(( "No active call for terminal [%X]!", uTerminal ));
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return DISPATCH_INVALID;
   }

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   DISP_LOGDEBUG(( "Active call with cid [%X] found for terminal [%X]", uCid, uTerminal ));

   return uCid;
}


/***********************************************************************************
** FUNCTION:   dispGetInactiveCall
**
** PURPOSE:    Gets the first inactive call on a particular terminal.
**
** PARAMETERS: uTerminal  - terminal id
**
** RETURNS:    Call ID on success, DISPATCH_INVALID otherwise.
***********************************************************************************/
BOS_UINT32 dispGetInactiveCall( BOS_UINT32 uTerminal )
{
   BOS_UINT32 i, j, uCid;
   BOS_BOOL bFound = BOS_FALSE;

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   dispDumpTermMapInternal();
   for( i = 0; i < DISPATCH_MAX_TERMINALS && dispTermMap[ i ].uTermNo != uTerminal; i++ );
   if( i == DISPATCH_MAX_TERMINALS )
   {
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return DISPATCH_INVALID;
   }

   /* If an active call with a valid call-id exists, return it
   */
   for( j = 0; j < DISPATCH_NUM_CALLS_PER_TERM; j++ )
   {
      if( dispTermMap[ i ].uCid[ j ] != DISPATCH_INVALID &&
          dispTermMap[ i ].state[ j ] != CALL_ACTIVE )
      {
         uCid = dispTermMap[ i ].uCid[ j ];
         bFound = BOS_TRUE;
         break;
      }
   }

   if( bFound == BOS_FALSE )
   {
      DISP_LOGERROR(( "No inactive call for terminal [%X]!", uTerminal ));
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return DISPATCH_INVALID;
   }

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   DISP_LOGDEBUG(( "Inactive call with cid [%X] found for terminal [%X]", uCid, uTerminal ));

   return uCid;
}

/***********************************************************************************
** FUNCTION:   getTermTypeStr
**
** PURPOSE:    Returns string representation of terminaltype.
**
** PARAMETERS: termType - Terminal type to lookup.
**
** RETURNS:    pointer to string representation.
** NOTE:
***********************************************************************************/
static char * getTermTypeStr( TERMTYPE termType )
{
   int i = 0;
   for( i = 0; dispTermTypeStrMap[i].termType != TERMTYPE_UNKNOWN; i++ )
   {
      if( dispTermTypeStrMap[i].termType == termType )
      {
         break;
      }
   }
   return( &dispTermTypeStrMap[i].termTypStr[0] );
}


/***********************************************************************************
** FUNCTION:   dispUpdateRtpStats
**
** PURPOSE:    Updates the RTP statistics for a given session.
**
** PARAMETERS: uLine       - The line for which to save the stats
**             epRtpStats* - RTP statistics queried from the endpoint
**
** RETURNS:    BOS_STATUS_ERR on failure.
** NOTE:
***********************************************************************************/
BOS_STATUS dispUpdateRtpStats( BOS_UINT32 uLine, EPZCNXSTATS* epRtpStats )
{
   int i, vpInst, lineInst;
   BOS_STATUS status = BOS_STATUS_ERR;
   DAL_VOICE_PARMS parms; /* Used for dal functions */

   if( epRtpStats == NULL )
   {
      DISP_LOGERROR(( "Expected stats, received NULL." ));
      return BOS_STATUS_ERR;
   }

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   /* Go through map table */
   for( i = 0; i < DISPATCH_MAX_LINES && uLine != dispLineTable[ i ].uLineNo; i++ );

   if( i < DISPATCH_MAX_LINES )
   {
      dispCallStats[i].packetsSent                        += epRtpStats->txpkts;
      dispCallStats[i].packetsReceived                    += epRtpStats->rxpkts;
      dispCallStats[i].bytesSent                          += epRtpStats->txbytes;
      dispCallStats[i].bytesReceived                      += epRtpStats->rxbytes;
      dispCallStats[i].packetsLost                        += epRtpStats->lost;
      //dispCallStats[i].incomingCallsReceived;
      //dispCallStats[i].incomingCallsAnswered;
      //dispCallStats[i].incomingCallsConnected;
      //dispCallStats[i].incomingCallsFailed;
      //dispCallStats[i].outgoingCallsAttempted;
      //dispCallStats[i].outgoingCallsAnswered;
      //dispCallStats[i].outgoingCallsConnected;
      //dispCallStats[i].outgoingCallsFailed;
      //dispCallStats[i].receivePacketLossRate;
      //dispCallStats[i].farEndPacketLossRate;
      dispCallStats[i].receiveInterarrivalJitter           = epRtpStats->jitter;
      //dispCallStats[i].farEndInterarrivalJitter;
      dispCallStats[i].roundTripDelay                      = epRtpStats->latency;
      dispCallStats[i].averageReceiveInterarrivalJitter    = epRtpStats->jbAvg;
      dispCallStats[i].peakReceiveInterarrivalJitter       = epRtpStats->peakJitter;
      //dispCallStats[i].averageFarEndInterarrivalJitter;
      //dispCallStats[i].averageRoundTripDelay;
      dispCallStats[i].jbOverruns                         += epRtpStats->overRuns;
      dispCallStats[i].jbUnderruns                        += epRtpStats->underRuns;
#if DISPATCH_DUMP_RTP_STATS
      DISP_LOGINFO(( "Dumping RTP stats for line 0x%X", uLine ));
      DISP_LOGINFO(( "packetsSent:                      %u", dispCallStats[i].packetsSent ));
      DISP_LOGINFO(( "packetsReceived:                  %u", dispCallStats[i].packetsReceived ));
      DISP_LOGINFO(( "bytesSent:                        %u", dispCallStats[i].bytesSent ));
      DISP_LOGINFO(( "bytesReceived:                    %u", dispCallStats[i].bytesReceived ));
      DISP_LOGINFO(( "packetsLost:                      %u", dispCallStats[i].packetsLost ));
      DISP_LOGINFO(( "receiveInterarrivalJitter:        %u", dispCallStats[i].receiveInterarrivalJitter ));
      DISP_LOGINFO(( "roundTripDelay:                   %u", dispCallStats[i].roundTripDelay ));
      DISP_LOGINFO(( "averageReceiveInterarrivalJitter: %u", dispCallStats[i].averageReceiveInterarrivalJitter ));
#endif /* DISPATCH_DUMP_RTP_STATS */
   }
   else
   {
      DISP_LOGERROR(( "Unable to find line with id 0x%X", uLine ));
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return BOS_STATUS_ERR;
   }

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   voiceCmsAcquireLock();

   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   dalVoice_mapAcntNumToLineInst( vpInst, uLine, &lineInst );

   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   dalVoice_SetCcLineStatsRtpPacketSent( &parms, dispCallStats[i].packetsSent );
   dalVoice_SetCcLineStatsRtpPacketRecv( &parms, dispCallStats[i].packetsReceived );
   dalVoice_SetCcLineStatsRtpBytesSent( &parms, dispCallStats[i].bytesSent );
   dalVoice_SetCcLineStatsRtpBytesRecv( &parms, dispCallStats[i].bytesReceived );
   dalVoice_SetCcLineStatsRtpPacketLost( &parms, dispCallStats[i].packetsLost );

   /* Set DSP items */
   dalVoice_SetCcLineStatsJbUnderrun( &parms, dispCallStats[i].jbUnderruns );
   dalVoice_SetCcLineStatsJbOverrun( &parms, dispCallStats[i].jbOverruns );

   voiceCmsReleaseLock();

   return status;
}

/***********************************************************************************
** FUNCTION:   dispClearRtpStats
**
** PURPOSE:    Clear RTP and call statistics for a given line.
**
** PARAMETERS: uLine     - (in)  The line on which to clear the stats (0-based)
**
** RETURNS:    BOS_STATUS_ERR on failure.
** NOTE:
***********************************************************************************/
BOS_STATUS dispClearRtpStats( BOS_UINT32 uLine )
{
   int i, vpInst = 0, lineInst = 0;
   DAL_VOICE_PARMS parms;

   if (!dispMutex)
   {
      DISP_LOGERROR(( "Dispatch not yet initialized" ));
      return BOS_STATUS_ERR;
   }

   /* Clear line stats locally */
   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   if (dispLineTable && dispCallStats)
   {
      /* Go through map table */
      for( i = 0; i < DISPATCH_MAX_LINES && uLine != dispLineTable[i].uLineNo; i++ );

      if( i < DISPATCH_MAX_LINES )
      {
         memset( &dispCallStats[i], 0, sizeof(VOICE_CALL_STATS_BLK) );
      }
   }

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   /* Clear line stats in MDM */
   voiceCmsAcquireLock();

   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   dalVoice_mapAcntNumToLineInst( vpInst, uLine, &lineInst );

   parms.op[0] = vpInst;
   parms.op[1] = lineInst;
   dalVoice_ResetCcLineStats( &parms );

   /* Release Lock */
   voiceCmsReleaseLock();

   return BOS_STATUS_OK;
}

/***********************************************************************************
** FUNCTION:   dispClearRtpStatsLineInst
**
** PURPOSE:    Clear RTP and call statistics for a given line instance.
**
** PARAMETERS: uLineInst  - (in)  The line on which to clear the stats (lineInst)
**
** RETURNS:    BOS_STATUS_ERR on failure.
** NOTE:
***********************************************************************************/
BOS_STATUS dispClearRtpStatsLineInst( BOS_UINT32 uLineInst )
{
   int vpInst = 0, acntNum = 0;
   CmsRet ret;

   /* Get MDM lock */
   voiceCmsAcquireLock();

   /* Map line instance to account number */
   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   ret = dalVoice_mapLineInstToAcntNum ( vpInst, (int)uLineInst, &acntNum );

   /* Release Lock */
   voiceCmsReleaseLock();

   if ( CMSRET_SUCCESS != ret )
   {
      return BOS_STATUS_ERR;
   }
   else
   {
      return dispClearRtpStats( (BOS_UINT32)acntNum );
   }
}

/***********************************************************************************
** FUNCTION:   dispClearAllRtpStats
**
** PURPOSE:    Clear RTP and call statistics for all lines.
**
** PARAMETERS: None.
**
** RETURNS:    BOS_STATUS_ERR on failure.
** NOTE:
***********************************************************************************/
BOS_STATUS dispClearAllRtpStats( void )
{
   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   memset( dispCallStats, 0, sizeof(VOICE_CALL_STATS_BLK) * DISPATCH_MAX_LINES );

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   return BOS_STATUS_OK;
}


/***********************************************************************************
** FUNCTION:   dispGetRtpStats
**
** PURPOSE:    Get the RTP statistics for a given line.
**
** PARAMETERS: uLine     - (in)  The line on which to retreive the stats
**             pRtpStats - (out) Pointer to an empty RTP stats output struct
**
** RETURNS:    BOS_STATUS_ERR on failure.
** NOTE:
***********************************************************************************/
BOS_STATUS dispGetRtpStats( BOS_UINT32 uLine, VOICE_CALL_STATS_BLK* pRtpStats )
{
   int i;
   BOS_STATUS status = BOS_STATUS_ERR;

   if( pRtpStats == NULL )
   {
      DISP_LOGERROR(( "Expected RTP stats pointer, received NULL." ));
      return BOS_STATUS_ERR;
   }

   memset( pRtpStats, 0, sizeof(VOICE_CALL_STATS_BLK) );

   if (!dispMutex)
   {
      DISP_LOGERROR(( "Dispatch not yet initialized" ));
      return BOS_STATUS_ERR;
   }

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   if (dispLineTable && dispCallStats)
   {
      /* Go through map table */
      for( i = 0; i < DISPATCH_MAX_LINES && uLine != dispLineTable[i].uLineNo; i++ );

      if( i < DISPATCH_MAX_LINES )
      {
         /* Copy the stats in */
         memcpy( pRtpStats, &(dispCallStats[i]), sizeof(VOICE_CALL_STATS_BLK) );
#if DISPATCH_DUMP_RTP_STATS
         DISP_LOGINFO(( "Dumping RTP stats for line 0x%X", uLine ));
         DISP_LOGINFO(( "packetsSent:                      %u", dispCallStats[i].packetsSent ));
         DISP_LOGINFO(( "packetsReceived:                  %u", dispCallStats[i].packetsReceived ));
         DISP_LOGINFO(( "bytesSent:                        %u", dispCallStats[i].bytesSent ));
         DISP_LOGINFO(( "bytesReceived:                    %u", dispCallStats[i].bytesReceived ));
         DISP_LOGINFO(( "packetsLost:                      %u", dispCallStats[i].packetsLost ));
         DISP_LOGINFO(( "receiveInterarrivalJitter:        %u", dispCallStats[i].receiveInterarrivalJitter ));
         DISP_LOGINFO(( "roundTripDelay:                   %u", dispCallStats[i].roundTripDelay ));
         DISP_LOGINFO(( "averageReceiveInterarrivalJitter: %u", dispCallStats[i].averageReceiveInterarrivalJitter ));
#endif /* DISPATCH_DUMP_RTP_STATS */
         status = BOS_STATUS_OK;
      }
      else
      {
         DISP_LOGERROR(( "Unable to find line with id 0x%X", uLine ));
         status = BOS_STATUS_ERR;
      }
   }

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   return status;
}

/**********************************************************************************
** FUNCTION:   dispUpdateCdrStats
**
** PURPOSE:    Updates the CDR statistics for a given session.
**
** PARAMETERS: uLine       - The line for which to save the stats
**             cdrStats  - CDR statistics queried from the endpoint
**
** RETURNS:    BOS_STATUS_ERR on failure.
** NOTE:
***********************************************************************************/
BOS_STATUS dispUpdateCdrStats( BOS_UINT32 uLine, VOICE_CALL_STATS_BLK cdrStats )
{
   int i, vpInst, lineInst;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   BOS_STATUS status = BOS_STATUS_ERR;

   if (!dispMutex)
   {
      DISP_LOGERROR(( "Dispatch not yet initialized" ));
      return BOS_STATUS_ERR;
   }

   DISP_MUTEX_ACQUIRE( dispMutex, 1 );

   /* Go through map table */
   for( i = 0; i < DISPATCH_MAX_LINES && uLine != dispLineTable[i].uLineNo; i++ );

   if( i < DISPATCH_MAX_LINES )
   {
      dispCallStats[i].incomingCallsReceived  += cdrStats.incomingCallsReceived;
      dispCallStats[i].incomingCallsAnswered  += cdrStats.incomingCallsAnswered;
      dispCallStats[i].incomingCallsConnected += cdrStats.incomingCallsConnected;
      dispCallStats[i].incomingCallsFailed    += cdrStats.incomingCallsFailed;
      dispCallStats[i].incomingCallsDropped   += cdrStats.incomingCallsDropped;
      dispCallStats[i].incomingTotalCallTime  += cdrStats.incomingTotalCallTime;
      dispCallStats[i].outgoingCallsAttempted += cdrStats.outgoingCallsAttempted;
      dispCallStats[i].outgoingCallsAnswered  += cdrStats.outgoingCallsAnswered;
      dispCallStats[i].outgoingCallsConnected += cdrStats.outgoingCallsConnected;
      dispCallStats[i].outgoingCallsFailed    += cdrStats.outgoingCallsFailed;
      dispCallStats[i].outgoingCallsDropped   += cdrStats.outgoingCallsDropped;
      dispCallStats[i].outgoingTotalCallTime  += cdrStats.outgoingTotalCallTime;
   }
   else
   {
      DISP_LOGERROR(( "Unable to find line with id 0x%X", uLine ));
      DISP_MUTEX_RELEASE( dispMutex, 1 );
      return BOS_STATUS_ERR;
   }

   DISP_MUTEX_RELEASE( dispMutex, 1 );

   voiceCmsAcquireLock();

   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   dalVoice_mapAcntNumToLineInst( vpInst, uLine, &lineInst );

   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   dalVoice_SetCcLineStatsInCallRecv( &parms, dispCallStats[i].incomingCallsReceived );
   dalVoice_SetCcLineStatsInCallConn( &parms, dispCallStats[i].incomingCallsConnected );
   dalVoice_SetCcLineStatsInCallFailed( &parms, dispCallStats[i].incomingCallsFailed );
   dalVoice_SetCcLineStatsInCallDrop( &parms, dispCallStats[i].incomingCallsDropped );
   dalVoice_SetCcLineStatsInTotalCallTime( &parms, dispCallStats[i].incomingTotalCallTime );

   dalVoice_SetCcLineStatsOutCallAttempt( &parms, dispCallStats[i].outgoingCallsAttempted );
   dalVoice_SetCcLineStatsOutCallConn( &parms, dispCallStats[i].outgoingCallsConnected );
   dalVoice_SetCcLineStatsOutCallFailed( &parms, dispCallStats[i].outgoingCallsFailed );
   dalVoice_SetCcLineStatsOutCallDrop( &parms, dispCallStats[i].outgoingCallsDropped );
   dalVoice_SetCcLineStatsOutTotalCallTime( &parms, dispCallStats[i].outgoingTotalCallTime );

   voiceCmsReleaseLock();

   return status;
}

/**********************************************************************************
** FUNCTION:   mapCctkCallStatus
**
** PURPOSE:    map CCTK call status to TR104 call status
**
** PARAMETERS: state     - CCTK call state
**                         idle/ringing/calling/incall/hold
**             ccStatus  - TR104 call status
**                         idle/dialing/delivered/connected/disconnected/alerting
**             maxLen    - max length of the ccStatus buffer
**
** RETURNS:    BOS_STATUS_ERR on failure.
** NOTE:
***********************************************************************************/
static void mapCctkCallStatus( char *state, char *ccStatus, BOS_UINT32 maxLen )
{
    int  i;

    for( i = 0; dispCallStatusMap[i].cctkState != NULL; i++ )
    {
        if( !strcasecmp( dispCallStatusMap[i].cctkState, state ) )
        {
            snprintf( ccStatus, maxLen, "%s", dispCallStatusMap[i].status );
            return;
        } 
    }

    snprintf( ccStatus, maxLen, "%s", MDMVS_IDLE );
}
