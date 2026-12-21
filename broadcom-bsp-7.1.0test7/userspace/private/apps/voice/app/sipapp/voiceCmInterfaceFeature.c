/****************************************************************************
*
* <:copyright-BRCM:2011:proprietary:sip
* 
*    Copyright (c) 2011 Broadcom 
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
*****************************************************************************
*
*    Filename: voiceCmInterfaceFeature.c
*
****************************************************************************
*    Description:
*
*     This file implements API declaration for feature processing 
*     by the CCTK CMGR provisioning callback.
*     Use prefix vcmf for public API. vcmf = "voice call manager feature"
*
****************************************************************************/

/* ---- Include Files ---------------------------------------------------- */
#include <assert.h>
#include <cmslock.h>
#include <voiceLog.h>

#include <voiceCmInterfaceFeature.h>
#include <voiceCmInterface.h>
#include <voiceDispatchRouting.h>
#include <voiceUtil.h>


/* ---- Public Variables ------------------------------------------------- */


/* ---- Private Variables, Constants and Types --------------------------- */


/* ---- Private Function Prototypes -------------------------------------- */

/* ---- Functions -------------------------------------------------------- */


/*
*****************************************************************************
** FUNCTION:   vcmf_isFeatureActivated
**
** PURPOSE:    Determines whether the feature is activated (started) in MDM
**
** PARAMETERS: feature     (in)  feature code
**             user        (in)  ASCII string for the user
**
** RETURNS:    BOOL
**
*****************************************************************************
*/
BOS_BOOL vcmf_isFeatureActivated( DAL_VOICE_FEATURE_CODE feature, DAL_VOICE_PARMS* parms )
{
   int featureActivated;
   char tempObj[MAX_TR104_OBJ_SIZE] = {0};

   parms->op[2] = feature;
   dalVoice_GetVlCFFeatureStarted( parms, tempObj, MAX_TR104_OBJ_SIZE );
   featureActivated =  atoi( tempObj );

   CMINTFLOG_INFO(( "feature = %d activated = %d", feature, featureActivated ));

   return ( featureActivated ? BOS_TRUE : BOS_FALSE );
}


/*
*****************************************************************************
** FUNCTION:   vcmf_isFeatureAvailable
**
** PURPOSE:    Determines whether the feature is available (enabled) in MDM
**
** PARAMETERS: feature     (in)  feature code
**             user        (in)  ASCII string for the user
**
** RETURNS:    BOOL
**
*****************************************************************************
*/
BOS_BOOL vcmf_isFeatureAvailable( DAL_VOICE_FEATURE_CODE feature, DAL_VOICE_PARMS* parms )
{
   int featureAvailable;
   char tempObj[MAX_TR104_OBJ_SIZE] = {0};

   parms->op[2] = feature;
   dalVoice_GetVlCFFeatureEnabled( parms, tempObj, MAX_TR104_OBJ_SIZE );
   featureAvailable =  atoi( tempObj );

   CMINTFLOG_INFO(( "feature = %d available = %d", feature, featureAvailable ));

   return ( featureAvailable ? BOS_TRUE : BOS_FALSE );
}


/*****************************************************************************
**  FUNCTION:   vcmf_getCallFwd
**
**  PURPOSE:    Gets the call forwarding configuration
**
**  PARAMETERS: Nothing.
**
**  RETURNS:    CFGSIPCALLFWD structure
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
CFGSIPCALLFWD* vcmf_getCallFwd( char* user )
{
   CFGSIPCALLFWD* callFwd = NULL;
   DAL_VOICE_PARMS parms;
   int vpInst, lineInst, ep;

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   /* Allocate call fwd configuration */
   callFwd = cm_alloc( sizeof( CFGSIPCALLFWD ) );
   callFwd->Act.pcAdminStatInfo = cm_alloc( sizeof( BOS_UINT8 ) * MAX_TR104_OBJ_SIZE );
   callFwd->Act.pcOperStatInfo = cm_alloc( sizeof( BOS_UINT8 ) * MAX_TR104_OBJ_SIZE );
   callFwd->pcAUID = cm_alloc( sizeof( BOS_UINT8 ) * MAX_TR104_OBJ_SIZE );
   callFwd->pcFwdToDString = cm_alloc( sizeof( BOS_UINT8 ) * MAX_TR104_OBJ_SIZE );

   /* Setup default configuration (call forwarding ALL deactivated and not set by user) */
   callFwd->Act.bCfgStatus = BOS_FALSE;
   callFwd->bRingReminder = BOS_FALSE;
   callFwd->uSubDuration = 0;
   callFwd->bSpecialDialTone = BOS_FALSE;
   callFwd->bIgnoreCntCheck = BOS_FALSE;
   callFwd->uCount = 0;
   callFwd->bUsrSet = BOS_FALSE;
   callFwd->bUseFwdDString = BOS_TRUE;
   callFwd->pcFwdToUri = NULL;
   callFwd->bRSOnInitCfv = BOS_FALSE;

   /* Acquire lock */
   voiceCmsAcquireLock();

   /* If any callfeature has been started, set bUserSet */
   if ( (vcmf_isFeatureActivated( DAL_VOICE_FEATURE_CODE_FWD_BUSY,  &parms ) == BOS_TRUE) || 
        (vcmf_isFeatureActivated( DAL_VOICE_FEATURE_CODE_FWD_NOANS, &parms ) == BOS_TRUE) ||
        (vcmf_isFeatureActivated( DAL_VOICE_FEATURE_CODE_FWD_ALL,   &parms ) == BOS_TRUE)
      )
   {
      CMINTFLOG_DEBUG(( "set callFwd->bUsrSet = BOS_TRUE" ));
      callFwd->bUsrSet = BOS_TRUE;
   }
   
   /* Check if the FWD_ALL feature has been enabled */
   callFwd->Act.bCfgStatus = vcmf_isFeatureAvailable( DAL_VOICE_FEATURE_CODE_FWD_ALL, &parms );
         
   /* Get the call forwarding DString number */
   callFwd->pcFwdToDString[0] = '\0';
   dalVoice_GetVlCFCallFwdNum(&parms, (char *)callFwd->pcFwdToDString, MAX_TR104_OBJ_SIZE);

   CMINTFLOG_INFO(( "DString %s, Act.bCfgStatus: %d, bUsrSet: %d", 
      ((strlen((char*)callFwd->pcFwdToDString)>0) ? (char*)callFwd->pcFwdToDString:"(NULL)"),
      callFwd->Act.bCfgStatus,
      callFwd->bUsrSet ));

   /* Release lock */
   voiceCmsReleaseLock();

   return callFwd;
}


/*****************************************************************************
**  FUNCTION:   vcmr_getCallFwdBusy
**
**  PURPOSE:    Gets the "busy" call forward config
**
**  PARAMETERS: Nothing.
**
**  RETURNS:    CFGSIPCALLFWDBUSY structure
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
CFGSIPCALLFWDBUSY* vcmr_getCallFwdBusy( char* user )
{
   CFGSIPCALLFWDBUSY* callFwd = NULL;
   DAL_VOICE_PARMS parms;
   int vpInst, lineInst, ep;

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   /* Allocate call fwd configuration */
   callFwd = cm_alloc( sizeof( CFGSIPCALLFWDBUSY ) );
   callFwd->Act.pcAdminStatInfo = cm_alloc( sizeof( BOS_UINT8 ) * MAX_TR104_OBJ_SIZE );
   callFwd->Act.pcOperStatInfo = cm_alloc( sizeof( BOS_UINT8 ) * MAX_TR104_OBJ_SIZE );

   /* Setup default configuration (call forwarding on BUSY deactivated) */
   callFwd->Act.bCfgStatus = BOS_FALSE;

   /* Acquire lock */
   voiceCmsAcquireLock();

   /* 
   ** In this function we enable Act.bCfgStatus only 
   ** if call forwarding on BUSY or call forwarding ALL
   ** is enabled and activated (since CF ALL is a superset of CF BUSY) 
   */

   if ( ((vcmf_isFeatureActivated( DAL_VOICE_FEATURE_CODE_FWD_BUSY, &parms ) == BOS_TRUE) &&
         (vcmf_isFeatureAvailable( DAL_VOICE_FEATURE_CODE_FWD_BUSY, &parms ) == BOS_TRUE))
        ||
        ((vcmf_isFeatureActivated( DAL_VOICE_FEATURE_CODE_FWD_ALL, &parms ) == BOS_TRUE) &&
         (vcmf_isFeatureAvailable( DAL_VOICE_FEATURE_CODE_FWD_ALL, &parms ) == BOS_TRUE))
      )
   {
      CMINTFLOG_DEBUG(( "set callFwd->Act.bCfgStatus = BOS_TRUE" ));
      callFwd->Act.bCfgStatus = BOS_TRUE;
   }

   CMINTFLOG_INFO(( "Act.bCfgStatus: %d", callFwd->Act.bCfgStatus ));

   /* Release lock */
   voiceCmsReleaseLock();

   return callFwd;
}


/*****************************************************************************
**  FUNCTION:   vcmr_getCallFwdNoAns
**
**  PURPOSE:    Gets the "No answer" call forward config
**
**  PARAMETERS: Nothing.
**
**  RETURNS:    CFGSIPCALLFWDNOANS structure
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
CFGSIPCALLFWDNOANS* vcmr_getCallFwdNoAns( char* user )
{
   CFGSIPCALLFWDNOANS* callFwd = NULL;
   DAL_VOICE_PARMS parms;
   int vpInst, lineInst, ep;

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   /* Allocate call fwd configuration */
   callFwd = cm_alloc( sizeof( CFGSIPCALLFWDNOANS ) );
   callFwd->Act.pcAdminStatInfo = cm_alloc( sizeof( BOS_UINT8 ) * MAX_TR104_OBJ_SIZE );
   callFwd->Act.pcOperStatInfo = cm_alloc( sizeof( BOS_UINT8 ) * MAX_TR104_OBJ_SIZE );

   /* Setup default configuration (call forwarding on NO ANSWER deactivated) */
   callFwd->Act.bCfgStatus = BOS_FALSE;

   /* Acquire lock */
   voiceCmsAcquireLock();

   /* 
   ** In this function we enable Act.bCfgStatus only 
   ** if call forwarding on NO ANSWER or call forwarding ALL
   ** is enabled and activated (since CF ALL is a superset of CF NO ANSWER) 
   */

   if ( ((vcmf_isFeatureActivated( DAL_VOICE_FEATURE_CODE_FWD_NOANS, &parms ) == BOS_TRUE) &&
         (vcmf_isFeatureAvailable( DAL_VOICE_FEATURE_CODE_FWD_NOANS, &parms ) == BOS_TRUE))
        ||
        ((vcmf_isFeatureActivated( DAL_VOICE_FEATURE_CODE_FWD_ALL, &parms ) == BOS_TRUE) &&
         (vcmf_isFeatureAvailable( DAL_VOICE_FEATURE_CODE_FWD_ALL, &parms ) == BOS_TRUE))
      )
   {
      CMINTFLOG_DEBUG(( "set callFwd->Act.bCfgStatus = BOS_TRUE" ));
      callFwd->Act.bCfgStatus = BOS_TRUE;
   }

   CMINTFLOG_INFO(( "Act.bCfgStatus: %d", callFwd->Act.bCfgStatus ));

   /* Release lock */
   voiceCmsReleaseLock();

   return callFwd;
}


/*****************************************************************************
**  FUNCTION:   vcmr_setCallFwd
**
**  PURPOSE:    Sets a call forwarding configuration. This function can only be used to 
**              set call forwarding number by means of a keypad entry. Setting of call 
**              forward scenarios enable status is not allowed from this function
**
**  PARAMETERS: ptr  - pointer to the codeclist cfg object.
**
**  RETURNS:    BOS_STATUS.
**
**  NOTE:
**
******************************************************************************/
BOS_STATUS vcmr_setCallFwd( CFGSIPCALLFWD* callFwd, char* user )
{
   DAL_VOICE_PARMS parms;
   int vpInst, lineInst, ep,i;
   char oldFwdToDString[MAX_TR104_OBJ_SIZE];
   char tempObj[MAX_TR104_OBJ_SIZE] = {0};

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to locate user %s", (user == NULL) ? "(null)" : user ));
      return BOS_STATUS_ERR;
   }
   
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   /* Acquire lock */
   voiceCmsAcquireLock();
    
   if ( callFwd->bUsrSet == 1 )
   {
      snprintf( tempObj, sizeof(tempObj), "1" );
   }
   else
   {
      snprintf( tempObj, sizeof(tempObj), "0" );
   }

   /* Set all callfeatures as started, the callfeature that actually gets
    * gets used will be depend on which callfeature has been enabled */
   for( i=DAL_VOICE_FEATURE_CODE_FWD_NOANS; i<=DAL_VOICE_FEATURE_CODE_FWD_ALL; i++ )
   {
      parms.op[2] = i;
      dalVoice_SetVlCFFeatureStarted( &parms, tempObj );
   }
   
   /* Update callfwd number if required */
   dalVoice_GetVlCFCallFwdNum(&parms, (char*)oldFwdToDString, MAX_TR104_OBJ_SIZE);
   if ( strncmp( oldFwdToDString, (char*)callFwd->pcFwdToDString, MAX_TR104_OBJ_SIZE ) != 0 )
   {
      /* Call forwarding number change --> update MDM */
      dalVoice_SetVlCFCallFwdNum(&parms, (char *)callFwd->pcFwdToDString);
   }

   CMINTFLOG_INFO(( "CF:%s FwdToDString: %s", tempObj, callFwd->pcFwdToDString ));

   /* Release lock */
   voiceCmsReleaseLock();

   return BOS_STATUS_OK;
}

/*****************************************************************************
**  FUNCTION:   vcmr_delCallFwd
**
**  PURPOSE:    Deletes a call forwarding configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object
**
**  RETURNS:    Nothing.
**
**  NOTE:       The function deallocates the dynamic memory
**              previously allocated in vcmf_getCallFwd
**
******************************************************************************/
void vcmr_delCallFwd( void* ptr )
{
   CFGSIPCALLFWD* callFwd = ptr;
   assert( ptr );

   cm_free( callFwd->Act.pcAdminStatInfo );
   cm_free( callFwd->Act.pcOperStatInfo );
   cm_free( callFwd->pcAUID );
   cm_free( callFwd->pcFwdToDString );

   cm_free( callFwd );
}


/*****************************************************************************
**  FUNCTION:   vcmr_delCallFwdBusyNoAns
**
**  PURPOSE:    Deletes a call fwd configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:       The function deallocates the dynamic memory
**              previously allocated in vcmr_getCallFwdBusy or vcmr_getCallFwdNoAns
**
******************************************************************************/
void vcmr_delCallFwdBusyNoAns( void* ptr )
{
   CFGSIPCALLFWD* callFwd = ptr;
   assert( ptr );

   cm_free( callFwd->Act.pcAdminStatInfo );
   cm_free( callFwd->Act.pcOperStatInfo );
   cm_free( callFwd );
}

