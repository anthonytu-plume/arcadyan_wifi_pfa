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
#include <dal_voice.h>

#include <voiceCmInterfaceFeature.h>
#include <voiceCmInterface.h>
#include <voiceDispatchRouting2.h>
#include <voiceUtil.h>

/* ---- Public Variables ------------------------------------------------- */


/* ---- Private Variables, Constants and Types --------------------------- */
#define MAX_STR                           191

/* define the default DSTINFO */
static const BOS_UINT8 DFLT_DSTINFO[] = "EST5EDT4,M3.2.0/02:00,M11.1.0/02:00";

/*Structures for parsing TZ info*/
typedef struct {
    BOS_BOOL bJulian;
    BOS_SINT32 sMonth;
    BOS_SINT32 sWeek;
    BOS_SINT32 sWday;
    BOS_SINT32 sYday;
    BOS_SINT32 sTime;
}MIBTZRULE;

typedef struct {
    BOS_SINT32 sStdOffset /*seconds*/;
    BOS_SINT32 sDstOffset /*seconds*/;
    MIBTZRULE  tzStart;
    MIBTZRULE  tzStop;
}MIBTZINFO;

typedef enum
{
   MIB_MONTH_JAN = 0,
   MIB_MONTH_FEB,
   MIB_MONTH_MAR,
   MIB_MONTH_APRIL,
   MIB_MONTH_MAY,
   MIB_MONTH_JUNE,
   MIB_MONTH_JULY,
   MIB_MONTH_AUG,
   MIB_MONTH_SEP,
   MIB_MONTH_OCT,
   MIB_MONTH_NOV,
   MIB_MONTH_DEC
}MIB_MONTH;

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
   featureActivated =  convertStringToBool( tempObj );

   CMINTFLOG_DEBUG(( "feature = %d activated = %d", feature, featureActivated ));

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
   featureAvailable = convertStringToBool( tempObj );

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
   int vpInst, featInst;
   char tempObj[MAX_STR] = { 0 };
   CmsRet ret;

   if( user == NULL || !strlen(user))
       return NULL;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   parms.op[0] = vpInst;
   parms.op[1] = featInst;

   /* Allocate call fwd configuration */
   callFwd = cm_alloc( sizeof( CFGSIPCALLFWD ) );
   callFwd->Act.pcAdminStatInfo = cm_alloc( sizeof( BOS_UINT8 ) * MAX_TR104_OBJ_SIZE );
   callFwd->Act.pcOperStatInfo = cm_alloc( sizeof( BOS_UINT8 ) * MAX_TR104_OBJ_SIZE );
   callFwd->pcAUID = cm_alloc( sizeof( BOS_UINT8 ) * MAX_TR104_OBJ_SIZE );
   callFwd->pcFwdToDString = cm_alloc( sizeof( BOS_UINT8 ) * MAX_TR104_OBJ_SIZE );

   /* Setup default configuration (call forwarding ALL deactivated and not set by user) */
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
   dalVoice_GetVlCFCallFwdNum(&parms, (char *)callFwd->pcFwdToDString, MAX_TR104_OBJ_SIZE);

   /* Get the call forwarding ring reminder flag */
   ret = dalVoice_GetCallFwdRingReminder(&parms, tempObj, sizeof(tempObj));
   callFwd->bRingReminder = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                              ? convertStringToBool(tempObj)
                              : BOS_FALSE );

   /* Get the call forwarding subscription duration */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetCallFwdSubDuration(&parms, tempObj, sizeof(tempObj));
   callFwd->uSubDuration = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                              ? atoi( tempObj )
                              : 0 );

   /* Get the call forwarding AUID */
   dalVoice_GetCallFwdAUID(&parms, (char *)callFwd->pcAUID, MAX_TR104_OBJ_SIZE);
   if ( callFwd->pcAUID[0] != '\0' )
   {
      if ( !voiceUtilMakeQuotedString( (char*)callFwd->pcAUID, MAX_TR104_OBJ_SIZE ) )
      {
          CMINTFLOG_ERROR(( "Could not make callFwd AUID into quoted string.  pcAUID=[%s]",
            (char*)callFwd->pcAUID ));
      }
   }

   /* Get the call forwarding special dial tone */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetCallFwdSpDialTone(&parms, tempObj, sizeof(tempObj));
   callFwd->bSpecialDialTone = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                                 ? convertStringToBool(tempObj)
                                 : BOS_FALSE );

   /* Get the call forwarding ring spash on first CFV NOTIFY flag */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetRingSplashOnInitCfv(&parms, tempObj, sizeof(tempObj));
   callFwd->bRSOnInitCfv = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                              ? convertStringToBool(tempObj)
                              : BOS_FALSE );

   /* Release lock */
   voiceCmsReleaseLock();

   CMINTFLOG_INFO(( "DString %s, Act.bCfgStatus: %d, bUsrSet: %d", 
        ((strlen((char*)callFwd->pcFwdToDString)>0) ? (char*)callFwd->pcFwdToDString:"(NULL)"), 
        callFwd->Act.bCfgStatus,
        callFwd->bUsrSet ));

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
   int vpInst, featInst;

   if( user == NULL || !strlen(user))
       return NULL;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   parms.op[0] = vpInst;
   parms.op[1] = featInst;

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
   int vpInst, featInst;

   if( user == NULL || !strlen(user))
       return NULL;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   parms.op[0] = vpInst;
   parms.op[1] = featInst;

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
   char oldFwdToDString[MAX_TR104_OBJ_SIZE] = {0};
   char tempObj[MAX_TR104_OBJ_SIZE] = {0};
   int vpInst, featInst, i;

   if( user == NULL || !strlen(user))
      return BOS_STATUS_ERR;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return BOS_STATUS_ERR;
   }

   parms.op[0] = vpInst;
   parms.op[1] = featInst;

   /* Acquire lock */
   voiceCmsAcquireLock();
    
   if ( callFwd->bUsrSet == 1 )
   {
      snprintf( tempObj, sizeof(tempObj), "yes" );
   }
   else
   {
      snprintf( tempObj, sizeof(tempObj), "no" );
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

/****************************************************************************
** FUNCTION:   mibIsLeapYear
**
** PURPOSE:   Determine if year given is a leap year.
**
** PARAMETERS:  year - in
**
** RETURNS:    BOS_TRUE if leap year
**             BOS_FALSE if not.
**
*****************************************************************************/
static BOS_BOOL  mibIsLeapYear (BOS_SINT32 year)
{
    if (((!year%4)&&(year%100))||(!year%400))
    {
       return BOS_TRUE;
    }
    else
    {
       return BOS_FALSE;
    }
}

/****************************************************************************
** FUNCTION:   mibTZCalculateStartingDay
**
** PURPOSE:   Determine the day of the week the current month started on
**
** PARAMETERS:  now - current broken down time
**              uWDay - day of the week from rule
**
** RETURNS:    day of the week
**
******************************************************************************/
static BOS_UINT32 mibTZCalculateStartingDay (struct tm *now)
{
   /*Determine which day of the week this month started on using the algorithm
   for corresponding centuries, years, months.*/

   BOS_UINT32 uCentury = 6; /*The 21st century started on a Saturday*/
   BOS_UINT32 uYearLastTwo = now->tm_year%100; /*year*/
   BOS_UINT32 uYear = uYearLastTwo/4; /*last two digits of year divided by 4*/
   BOS_UINT32 uMonths;
   BOS_UINT32 uDayOne = 1; /*Add a one for first day of the month*/

   switch (now->tm_mon)
   {
      case MIB_MONTH_JAN:
      {
         if (mibIsLeapYear(now->tm_year))
         {
            uMonths = 6;
         }
         else
         {
            uMonths = 0;
         }
      }
      break;
      case MIB_MONTH_FEB:
      {
         if (mibIsLeapYear(now->tm_year))
         {
            uMonths = 2;
         }
         else
         {
            uMonths = 3;
         }
      }
      break;
      case MIB_MONTH_MAR:
      case MIB_MONTH_NOV:
      {
         uMonths = 3;
      }
      break;
      case MIB_MONTH_APRIL:
      case MIB_MONTH_JULY:
      {
         uMonths = 6;
      }
      break;
      case MIB_MONTH_SEP:
      case MIB_MONTH_DEC:
      {
         uMonths = 5;
      }
      break;
      case MIB_MONTH_MAY:
      {
         uMonths = 1;
      }
      break;
      case MIB_MONTH_JUNE:
      {
         uMonths = 4;
      }
      break;
      case MIB_MONTH_AUG:
      {
         uMonths = 2;
      }
      break;
      case MIB_MONTH_OCT:
      {
         uMonths = 0;
      }
      break;
      default:
         uMonths = 0;
         break;
   }


   /*Add all these offsets together to the day of the month
     and take the modulo 7 of that number to get the day of the
     week the month started on*/
   return ((uCentury+uYearLastTwo+uYear+uMonths+uDayOne)%7);


}

/****************************************************************************
** FUNCTION:   mibTZCalculateWeek
**
** PURPOSE:   Determine the week of the current day for TZ rule comparison.
**            week is the number of times a given day of the week has ocurred
**            in the current month
**
** PARAMETERS:  now - current broken down time
**
** RETURNS:    week
**
******************************************************************************/
static BOS_SINT32 mibTZCalculateWeek (struct tm *now)
{
   BOS_SINT32 uWeek;

   /*If the day of the month is evenly divisible by 7, it has occurred
     exactly that many times in the month.
     If not, then add 1 to the result*/
   if (now->tm_mday%7 == 0)
   {
      uWeek = now->tm_mday/7;
   }
   else
   {
      uWeek = now->tm_mday/7 + 1;
   }

   return uWeek;
}

/****************************************************************************
** FUNCTION:   mibTZIsGreaterThanRule
**
** PURPOSE:   Determine if broken down time provided is greater than the time
**            in the TZ rule
**
** PARAMETERS:  now - current broken down time
**              pInfo - rule to compare against
**
** RETURNS:    BOS_TRUE if leap year
**             BOS_FALSE if not.
**
*****************************************************************************/
static BOS_BOOL mibTZIsGreaterThanRule(struct tm *now, MIBTZRULE *pInfo)
{
    BOS_SINT32 week;
    BOS_SINT32 lastday=0;
    time_t time_now;
    BOS_SINT32 seconds_now=0;
    struct tm  temp_tm;

    /*if we are not using Julian based calendars*/
    if (pInfo->sYday == -1)
    {
            if (now->tm_mon == (pInfo->sMonth - 1))
            {

                week =  mibTZCalculateWeek (now);

                if (pInfo->sWeek == 5)
                {
                    /*Determine if this last weekday of the month, ie. last monday*/
                    /*Add seven days to the time and see if the month changes...*/
                    bosTimeMkTime ( now, &time_now );
                    time_now = time_now + 7*24*3600;
                    bosTimeGetLocalTime ( &time_now, &temp_tm );
                    if (temp_tm.tm_mon > now->tm_mon)
                    {
                        lastday = 1;
                    }
                }


                if ((week == pInfo->sWeek)||((pInfo->sWeek == 5)&&(lastday)))
                {
                    /*same month, week/occurence - check the day*/
                    if (now->tm_wday == pInfo->sWday)
                    {
                        /*same month, week, day - Check the time*/
                        seconds_now = now->tm_hour*3600 + now->tm_min*60 + now->tm_sec;
                        if (seconds_now > pInfo->sTime)
                        {
                            return BOS_TRUE;
                        }
                        else
                        {
                            return BOS_FALSE;
                        }
                    }
                    else
                    {
                        if (now->tm_wday > pInfo->sWday)
                        {
                            BOS_UINT32 uStartDoW = mibTZCalculateStartingDay (now);
                           /*
                            * We need to check what day the month started on so
                            * we don't switch early.
                            * For example, if the month started on a tuesday, but the rule to switch is
                            * on the first Sunday.  We don't want to switch on the first tuesday,
                            * but do want to switch on the first Monday.
                            */
                            if (uStartDoW == 0)
                            {
                               /* if month started on Sunday, then we will always be greater in time
                               ** than the day of the first week of the month
                               */
                               return BOS_TRUE;
                            }
                            if (now->tm_wday < (int)uStartDoW)
                            {
                               /*This day of the week is greater than the switch day, but less than
                                the day of the first week of the month, so it means we are
                                greater in time than the rule*/
                                return BOS_TRUE;
                            }
                            else
                            {
                               /*This day of the week is greater or equal to the first day of
                                 the week, so we are less in time than the rule.*/
                               return BOS_FALSE;
                            }
                        }
                        else
                        {
                            return BOS_FALSE;
                        }
                    }
                }
                else
                {

                    if (week > pInfo->sWeek)
                    {
                        return BOS_TRUE;
                    }
                    else
                    {
                        return BOS_FALSE;
                    }
                }

            }
            else
            {
                if (now->tm_mon > (pInfo->sMonth - 1))
                {
                    return BOS_TRUE;
                }
                else
                {
                    return BOS_FALSE;
                }
            }
    }
    else /*Julian calendar*/
    {
        if (pInfo->bJulian)
        {

            /*Change to 0th based*/
            pInfo->sYday = pInfo->sYday - 1;

            /*If this is a leap year, add 1 for a day after Feb.29th*/
            if (mibIsLeapYear(now->tm_year))
            {
                if (pInfo->sYday >= 59)
                {
                    pInfo->sYday = pInfo->sYday + 1;
                }
            }

        }

        if (now->tm_yday == pInfo->sYday)
        {
            seconds_now = now->tm_hour*3600 + now->tm_min*60 + now->tm_sec;
            if (seconds_now > pInfo->sTime)
            {
                return BOS_TRUE;
            }
            else
            {
                return BOS_FALSE;
            }
        }
        else
        {
            if (now->tm_yday > pInfo->sYday)
            {
                return BOS_TRUE;
            }
            else
            {
                return BOS_FALSE;
            }
        }
    }
}

/****************************************************************************
** FUNCTION:   mibChkOffsetFormat
**
** PURPOSE:   Checks offset string only contains numbers and is no more
**            than 2 in length
**
** PARAMETERS:  pcStr - in
** RETURNS:    0 if format is incorrect
**             1 if format is correct
**
*****************************************************************************/
static BOS_SINT32 mibChkOffsetFormat(BOS_UINT8 *pcStr)
{
   BOS_SINT32 i = 0;


   if (pcStr)
   {
      if (strlen((char *)pcStr) > 2)
      {
         voiceLogDebug("mibChkOffsetFormat: too long %zu", strlen((char *)pcStr));
         return 0;
      }
      while (*(pcStr+i))
      {
        if (!isdigit(*(pcStr+i)))
        {
           voiceLogDebug("mibChkOffsetFormat: not digit");
           return 0;
        }
        i++;
      }
      return 1;
   }
   return 0;
}

/****************************************************************************
** FUNCTION:   mibParseTZOffset
**
** PURPOSE:   Parses the offset string for std and dst in the TZ string
**
** PARAMETERS:  pcStr - in
**              pInfo - structure to hold data
**
** RETURNS:    0 if format is incorrect
**             1 if format is correct
**
*****************************************************************************/
static BOS_SINT32 mibParseTZOffset( BOS_UINT8 *pcStr, BOS_SINT32 *psStdOffset)
{
    BOS_UINT8 cTempstr[8];
    BOS_UINT8 cHours[8];
    BOS_UINT8 cMinutes[8];
    BOS_UINT8 cSeconds[8];
    BOS_SINT32 sHours=0;
    BOS_SINT32 sMinutes=0;
    BOS_SINT32 sSeconds=0;
    BOS_SINT32 rc =0;

    memset (cHours, 0, sizeof(cHours));
    memset (cSeconds, 0, sizeof(cSeconds));
    memset (cMinutes, 0, sizeof(cMinutes));

    if (pcStr)
    {

        rc = strSScanf((char *)pcStr, "%2[0-9]%[:]%2[0-9]%[:]%2[0-9]", cHours, cTempstr, cMinutes, cTempstr, cSeconds);
        if (rc)
        {
            if (strlen((char *)cHours))
            {
               /*Check that we have proper format for each parameter*/
               if (!mibChkOffsetFormat(cHours))
               {
                  voiceLogDebug("mibParseTZOffset - cHours incorrect");
                  return 0;
               }
               sHours = atoi((char *)cHours);
            }
            else
            {
               voiceLogDebug("mibParseTZOffset - cHours empty");
               return 0;
            }

            if (strlen((char *)cMinutes))
            {
               /*Check that we have proper format for each parameter*/
               if (!mibChkOffsetFormat(cMinutes))
               {
                  voiceLogDebug("mibParseTZOffset - cMinutes incorrect");
                  return 0;
               }
               sMinutes = atoi((char *)cMinutes);
            }

            if (strlen((char *)cSeconds))
            {
               /*Check that we have proper format for each parameter*/
               if (!mibChkOffsetFormat(cSeconds))
               {
                  voiceLogDebug("mibParseTZOffset - cSeconds incorrect");
                  return 0;
               }
               sSeconds = atoi((char *)cSeconds);
            }

            *psStdOffset = (sHours)*3600 + (sMinutes)*60 + (sSeconds);
        }
    }
    else
    {
        rc = 0;
    }
    return rc;

}
/****************************************************************************
** FUNCTION:   mibParseTZDstRuleTime
**
** PURPOSE:   Parses the dst zone rules
**
** PARAMETERS:  pcStr - in - pointer to rule
**              pInfo - structure to hold data
**
** RETURNS:    0 if error
**             1 if correct
**
*****************************************************************************/
static BOS_SINT32 mibParseTZDstRuleTime( BOS_UINT8 *pcStr, MIBTZRULE *pInfo)
{
    BOS_UINT8 pcTempstr[8];
    BOS_UINT8 *pChr;
    BOS_SINT32 rc =0;

    if (!pcStr)
    {
        return 0;
    }

    pInfo->bJulian = BOS_FALSE;

    if (*pcStr == 'M')
    {

       /*First check for day month year form*/
       rc = strSScanf((char *)pcStr, "%[M]%2d%[.]%2d%[.]%2d", pcTempstr, (int *)&pInfo->sMonth, pcTempstr,
                      (int *)&pInfo->sWeek, pcTempstr, (int *)&pInfo->sWday);
       if (rc == 6)
       {
           if ((pInfo->sMonth < 1)||(pInfo->sMonth > 12)||(pInfo->sWeek < 1) || (pInfo->sWeek > 5) || (pInfo->sWday < 0) || (pInfo->sWday > 6))
           {
                   return 0;
           }
           else
           {
               /*Indicates to further logic that the date is not Julian form*/
               pInfo->sYday = -1;
           }
       }
       else
       {
         return 0;
       }

    }
    else if (*pcStr == 'J')
    {
        rc = strSScanf((char *)pcStr, "[J]%d", (int *)&pInfo->sYday);
         if (rc)
         {
             if((pInfo->sYday < 1)||(pInfo->sYday > 365))
             {
                 return 0;
             }
             /*Indicates use of 1 base Julian day*/
             pInfo->bJulian = BOS_TRUE;

         }
         else
         {
             rc = strSScanf((char *)pcStr, "%d", (int *)&pInfo->sYday);
             if (rc)
             {
                 if((pInfo->sYday < 0)|| (pInfo->sYday > 365))
                 {
                    return 0;
                 }
             }
         }
    }
    else
    {
      return 0;
    }

    if (rc)
    {
        /*parse the time offset part of the rule if present.
          If no time present in the rule, assume 2 hours past midnight*/
        pChr = (BOS_UINT8 *)strpbrk((char *)pcStr, "/");
        if (pChr)
        {
            pChr++;
            if (!mibParseTZOffset( pChr, &pInfo->sTime))
            {
                pInfo->sTime = 7200;
            }
        }
        else
        {
            pInfo->sTime = 7200;
        }

    }
    return rc;
}

/****************************************************************************
** FUNCTION:   mibParseTZDstRules
**
** PURPOSE:   Parses the dst zone rules
**
** PARAMETERS:  pcStr - in - pointer to rules str
**              pInfo - structure to hold data
**
** RETURNS:    0 if error
**             1 if correct
**
*****************************************************************************/
static BOS_SINT32 mibParseTZDstRules( BOS_UINT8 *pcStr, MIBTZINFO *pInfo)
{
    BOS_UINT8 *pComma = NULL, *pOffset = NULL;

    /*Must contain date for start and end if alternate timezone included*/
    if (!pcStr)
    {
        return 0;
    }

    /*There must also be two rules*/
    pOffset = pcStr;
    /*Parse rules for start and end*/
    pComma = (BOS_UINT8 *)strpbrk((char *)pcStr, ",");
    if (pComma)
    {
        *pComma = '\0';
    }
    else
    {
        /*Must be two rules*/
        return 0;
    }

    /*parse first rule*/
    if (mibParseTZDstRuleTime( pOffset, &pInfo->tzStart))
    {
        /*Found rule, advance pointer*/
        pComma++;
        pOffset = pComma;
        /*parse second rule*/
        if (!mibParseTZDstRuleTime( pOffset, &pInfo->tzStop))
        {
            return 0;
        }

    }
    else
    {
            return 0;
    }
    return 1;

}
/****************************************************************************
** FUNCTION:   mibParseTZDstOffset
**
** PURPOSE:   Parses the dst zone and offset in the TZ string
**
** PARAMETERS:  pcStr - in
**              pInfo - structure to hold data
**
** RETURNS:    NULL if error
**             valid pointer if correct
**
*****************************************************************************/
static BOS_UINT8* mibParseTZDstOffset( BOS_UINT8 *pcStr, MIBTZINFO *pInfo)
{
    BOS_UINT8 c;
    BOS_UINT8 *pcZone = NULL;
    BOS_SINT32 sWestOfGMT;
    BOS_SINT32 sStdOffset;

    /*Look for timezone str - read until we hit a capital letter, >, or null*/
    c = *pcStr;
    while (1)
    {
        if ((c == '\0')||((c >= 'A') && (c <= 'Z')))
        {
            break;
        }
        pcStr++;
        c = *pcStr;
    }

    if (c == '\0')
    {
        /*no alternative timezone (ie no daylight savings) - populate the same as the standard timezone*/
        pInfo->sDstOffset = pInfo->sStdOffset;
    }
    else
    {
        /*Skip past the rest of the letters*/
           /*Look for a number, or +, - sign to see how to parse the offser substr.
          Format can be either <std offset> or std offset.  offset is [+|-]hh[:mm:[ss]]*/
        pcZone = (BOS_UINT8 *)strpbrk((char *)pcStr, "1234567890+-");
        if (pcZone == NULL)
        {
            /*There is no offset specified for alternate zone, assume 1 hour
              ahead of standard offset.*/
            pInfo->sDstOffset = pInfo->sStdOffset + 3600;
        }
        else if ((pcZone - pcStr) < 3 )
        {
            /*DST zone name is invalid format*/
            return NULL;
        }
        else
        {
            pcStr = pcZone;
            sWestOfGMT = 1;
            if (*pcStr == '+')
            {
                pcStr++;
            }
            else if (*pcStr == '-')
            {
                sWestOfGMT = 0;
                pcStr++;
            }
            if ( !mibParseTZOffset( pcStr, &sStdOffset))
            {
                /*Error parsing this offset, return an error*/
                return NULL;
            }
            else
            {
                /*apply sign to offset and store*/
                if (sWestOfGMT)
                {
                    pInfo->sDstOffset = -sStdOffset;
                }
                else
                {
                    pInfo->sDstOffset = sStdOffset;
                }
            }
        }
    }
    return pcStr;

}
/****************************************************************************
** FUNCTION:   mibParseTZZoneString
**
** PURPOSE:   Parses the std and dst zones and offset in the TZ string
**
** PARAMETERS:  pcStr - in
**              pInfo - structure to hold data
**
** RETURNS:    NULL if error
**             valid pointer if correct
**
*****************************************************************************/
static BOS_UINT8* mibParseTZStdOffset( BOS_UINT8 *pcStr, MIBTZINFO *pInfo)
{
    BOS_UINT8 *pOffset;
    BOS_SINT32 sWestOfGMT=1;
    BOS_SINT32 sStdOffset;

    /*Look for a number, or +, - sign to see how to parse the offser substr.
      Format can be either <std offset> or std offset.  offset is [+|-]hh[:mm:[ss]]*/
    pOffset = (BOS_UINT8 *)strpbrk((char *)pcStr, "1234567890+-");
    if ((pOffset == NULL)||(pOffset-pcStr < 3))
    {
        /*Format is incorrect*/
        voiceLogDebug("mibParseTZStdOffset - Format incorrect");
        return NULL;
    }

    if (*pOffset == '+')
    {
        pOffset++;
    }
    else if (*pOffset == '-')
    {
        sWestOfGMT = 0;
        pOffset++;
    }


    if ( !mibParseTZOffset( pOffset, &sStdOffset))
    {
        /*Error parsing this offset, return an error*/
        return NULL;
    }
    else
    {
        /*apply sign to offset and store*/
        if (sWestOfGMT)
        {
            pInfo->sStdOffset = -sStdOffset;
        }
        else
        {
            pInfo->sStdOffset = sStdOffset;
        }
    }
    return pOffset;

}


/****************************************************************************
** FUNCTION:   mibDivideTZStr
**
** PURPOSE:   Divides TZ string into zone and rules
**
** PARAMETERS:  pcStr - in
**              **
** RETURNS:    pointer to "rules" part of TZ
**             NULL if no rules are present.
**
**
*****************************************************************************/
static BOS_UINT8  *mibDivideTZStr( BOS_UINT8 *pcStr)
{
    BOS_UINT8 *pRules;
    /*We are looking for the first comma. It divides the two parts of the TZ string*/
    pRules = (BOS_UINT8 *)strpbrk((char *)pcStr, ",");
    if (pRules)
    {
        *pRules = '\0';
        pRules++;
    }
    return pRules;


}

/****************************************************************************
** FUNCTION:   mibParseTZ
**
** PURPOSE:   Parses TZ string into MIBTZINFO structure
**
** PARAMETERS:  pcTZ - in
**
** RETURNS:    0 if format is correct
**             1 if format is incorrect
**
*****************************************************************************/
static int mibParseTZ( BOS_UINT8 *pcStr, MIBTZINFO *pInfo)
{
    BOS_UINT8 cSubstr[256] = { 0 };
    BOS_UINT8 *pZones = NULL, *pRules = NULL;
    BOS_UINT8 *pOffset = NULL;

    /*Verify format according to TZ string rules*/
    /*std offset dst [offset],start[/time],end[/time]*/
    snprintf( (char*)cSubstr, sizeof(cSubstr), "%s", (char*)pcStr );

#if MIB_CFG_MIB_DST_INFO_NO_OFFSET
    /*
      Special case where this MIB is allowed to contain only the
      DST switch over rules. In this case, we will try the "rules only" format
      first, and then try standard format that contains an offset
    */

    /*Get CM DHCP Option 2 to use in place of std offset*/
    BOS_SINT32 sDhcpToDOffset = MtaApi_GetUtcTimeOffset();
    BOS_UINT8  cRulesStr[256] = { 0 };
    memcpy(cRulesStr, cSubstr, sizeof(cRulesStr));
    cRulesStr[sizeof(cRulesStr)-1] = '\0';

    pRules = &cRulesStr[0];
    if (mibParseTZDstRules( pRules, pInfo))
    {
       /* DST switch over rules parsed correctly fill in the rest of
         the values */
       /*CM DHCP option 2 for standard offset*/
       pInfo->sStdOffset = sDhcpToDOffset;

       /*DST Offset default is one hour ahead of std*/
       pInfo->sDstOffset = pInfo->sStdOffset + 3600;
       return 0;
    }
    /*We did not detect the "rules only" format so attempt to parse as normal*/
#endif

    /*Pull out timezones and rules substr*/
    pRules = mibDivideTZStr( cSubstr);
    pZones = &cSubstr[0];

    /*parse STD and offset*/
    if (pZones)
    {
      pOffset = mibParseTZStdOffset(pZones, pInfo);
    }
    else
    {
      voiceLogDebug("mibParseTZ - Bad input");
      return 1;
    }

    /*parse DST and offset*/
    if (pOffset)
    {
      mibParseTZDstOffset( pOffset, pInfo);
    }
    else
    {
      voiceLogDebug("mibParseTZ - Bad DST offset");
      return 1;
    }

    /*Parse the rules*/
    if (pRules == NULL)
    {
       voiceLogInfo("mibParseTZ - No rules provided!  Setting to default");
       snprintf( (char *)cSubstr, sizeof(cSubstr), "%s", (char *)DFLT_DSTINFO );
       /* rules are not provided.  hardcode it to the default*/
       pRules = mibDivideTZStr(&cSubstr[0]);
    }

    if (!mibParseTZDstRules( pRules, pInfo))
    {
      voiceLogDebug("mibParseTZ - Bad Rules");
      return 1;
    }
    return 0;

}

/****************************************************************************
** FUNCTION:   mibApplyTzRule
**
** PURPOSE:   Apply TZ to the current time
**
** PARAMETERS:  pInfo - TZ information to use
**
** RETURNS:  Amount of offset to apply to local time in seconds for daylight
**           savings.
**
*****************************************************************************/
static BOS_SINT32 mibApplyTZRule(MIBTZINFO *pInfo)
{
    time_t now, now_dst;
    struct tm now_tm;
    struct tm now_tm_dst;
    BOS_SINT32 offset = 0;

    /*Use current time for comparing against move forward time*/
    now = time(NULL);

    bosTimeGetLocalTime ( &now, &now_tm );

    /*Add the DST offset for comparing against fall back time*/
    now_dst = now + pInfo->sDstOffset - pInfo->sStdOffset;
    bosTimeGetLocalTime ( &now_dst, &now_tm_dst );

    /*Check if we should be in DST mode*/
    if ( (mibTZIsGreaterThanRule(&now_tm, &pInfo->tzStart))&&(!mibTZIsGreaterThanRule(&now_tm_dst, &pInfo->tzStop)))
    {
        /*We are in DST mode.  Take the dst offset (in terms of distance from GMT)
          and subtract the std offset to find how far ahead (from GMT) DST time is from STD.*/
        offset = pInfo->sDstOffset - pInfo->sStdOffset;
    }
    voiceLogDebug("mibApplyTZRule - offset=%d", offset);
    return offset;

}

/////////////////////////////////////////////////////////////////////////////////
// FUNCTION:   MtaApi_GetUtcTimeOffset()
//
// PURPOSE:    Called by EMTA to retrieve the time offset from
//             Coordinated Universal Time.  Units in seconds.
//             Obtained from the CM DHCP process.
//
// PARAMETERS: none
//
// RETURNS:    offset in seconds
/////////////////////////////////////////////////////////////////////////////////
static int MtaApi_GetUtcTimeOffset( void )
{
   return 0;
}

void convertDSTInfoToTimeAdj(const char *pStr, BOS_SINT32 *pTimeAdj, BOS_SINT32 *pDSTTimeAdj)
{
   if (pTimeAdj && pDSTTimeAdj)
   {
      /* Reset output */
      *pTimeAdj = 0;
      *pDSTTimeAdj = 0;

      if (pStr && strlen(pStr))
      {
         MIBTZINFO tZInfo = { 0 };
         if (!mibParseTZ((BOS_UINT8 *)pStr, &tZInfo))
         {
            /*Return the delta (offset) in minutes*/
            *pDSTTimeAdj = (mibApplyTZRule(&tZInfo))/60;
            /*  Since CMGR does not have knowledge of utc
             ** time, sTimeAdj will be the net adjustment based on the utc offset and
             ** the standard offset provided in the pktcEUERSTCIDDisDSTInfo rule.
            */
            *pTimeAdj = tZInfo.sStdOffset/60 - (MtaApi_GetUtcTimeOffset()/60);
         }
      }
   }
}
