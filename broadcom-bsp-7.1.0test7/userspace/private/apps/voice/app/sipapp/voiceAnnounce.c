/***************************************************************************
 *
 * <:copyright-BRCM:2019:proprietary:sip
 *
 *    Copyright (c) 2019 Broadcom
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
 *
 *    Filename: voiceAnnounce.c
 *
 ****************************************************************************
 *    Description:
 *
 *      Voice announcement functions
 *
 ****************************************************************************/

/* ---- Include Files ---------------------------------------- */

#include <string.h>
#include <time.h>
#include <stdlib.h>

#include <cms.h>
#include <cms_util.h>
#include <dal_voice.h>

#include <bosTask.h>

#include <voice.h>
#include <voiceCmInterface.h>
#include <voiceUtil.h>
#include <voiceDispatch.h>

#ifdef BRCM_PKTCBL_SUPPORT
#include <voicePktcbl.h>
#endif /* BRCM_PKTCBL_SUPPORT */

#include <vasapi.h>

#include <voiceAnnounce.h>

/* ---- Private Types -------------------------- */
/* Voice announcement map item (reason to filename) */
typedef struct {
   int reason;
   char szFileName[MAX_STR];
} ANNMAP;

/* Voice announcement TFTP download task arguments */
typedef struct {
   char szServerAddr[MAX_STR];   /* TFTP server IP address */
   char szFileName[MAX_STR];     /* File name to retrieve */
   int  reason;                  /* Voice announcement reason (ANNCERN_INFO) */
   int  retries;                 /* Number of TFTP retries */
   int  interval;                /* Interval (in seconds) before retry */
   BOS_BOOL bSetFromCfg;         /* Is TFTP triggered via SNMP config file? */
} ANNTFTPARGS;

/* ---- Private Macros ----------------------------- */

#define ANNOUNCE_MAP_SIZE 10
#define VOICE_ANN_TASK_NAME "VANN"
#define VOICE_ANN_TFTP_BIN_PATH "/usr/bin/tftp"
#define VOICE_ANN_CONFIG_FILENAME "voiceAnnCfg.txt"

#define MAX_FORMAT_LEN 64

/* ---- Private Variables -------------------------- */

/* Map announce reason to filename */
static ANNMAP gAnnounceMap[ANNOUNCE_MAP_SIZE];

/* Voice announcement TFTP bos task Id */
static BOS_TASK_ID gAnnounceTaskId = 0;

/* Flag to prevent TFTP download task from running simultaneously */
static BOS_BOOL gbIsAnnounceTftpDownloadTaskRunning = BOS_FALSE;

/* ---- Callback Declarations  ------------------------------------ */

void announceTftpDownloadTask(BOS_TASK_ARG arg);

/* ---- Private Function Declarations  ------------------------------------ */

static BOS_BOOL announceMapAdd( int reason, char *szFileName );
static BOS_BOOL announceMapGet( int reason, char *szFileName, BOS_UINT32 size );

static BOS_BOOL announceGetLocalFile( int reason, char *szFileName, BOS_UINT32 size );
static BOS_BOOL announcePlay( BOS_UINT32 uEp, int reason );

static void announceRemap( void );

#ifdef BRCM_PKTCBL_SUPPORT
static void announceSaveCurrentVersion( char *szFileName, char *szOperStatus, char *szAnnCtrl );
static void announceLoadCurrentVersion( char *szFileName, char *szOperStatus, char *szAnnCtrl );
#endif /* BRCM_PKTCBL_SUPPORT */

/* ---- Private Function Implementations  ------------------------------------ */

/*****************************************************************
**  FUNCTION:       announceMapAdd
**
**  PURPOSE:        Adds an entry to the voice announcement map
**                  (gAnnounceMap).
**
**  PARAMETERS:     reason     - voice announcement reason to add (ANNCERN_INFO)
**                  szFileName - The voice announcement file name.
**
**  RETURNS:        BOS_TRUE if entry was added to the map.
**                  BOS_FALSE otherwise.
**
*******************************************************************/
static BOS_BOOL announceMapAdd( int reason, char *szFileName )
{
   int emptyIndex = -1;

   /* Check to see if index already exists */
   for ( int i=0; i < ANNOUNCE_MAP_SIZE; i++ )
   {
      if ( gAnnounceMap[i].reason == reason )
      {
         /* Index exists, overwrite filename */
         memset( gAnnounceMap[i].szFileName, 0, sizeof(gAnnounceMap[i].szFileName) );
         snprintf( gAnnounceMap[i].szFileName, sizeof(gAnnounceMap[i].szFileName), "%s", szFileName );
         voiceLogInfo( "found reason=%x at index=%d.. modifying filename = [%s]",
                     reason, i, szFileName );
         return BOS_TRUE;
      }
      /* Check for empty index */
      else if ( gAnnounceMap[i].reason == -1 && emptyIndex == -1 )
      {
         emptyIndex = i;
      }
   }

   /* Index doesn't exist, find first empty slot and write filename */
   if ( emptyIndex != -1 && emptyIndex < ANNOUNCE_MAP_SIZE )
   {
      gAnnounceMap[emptyIndex].reason = reason;
      snprintf( gAnnounceMap[emptyIndex].szFileName, sizeof(gAnnounceMap[emptyIndex].szFileName), "%s", szFileName );
      voiceLogInfo( "adding reason=%x at empty index=%d.. adding = [%s]",
                  reason, emptyIndex, szFileName );
      return BOS_TRUE;
   }

   voiceLogErr( "no empty slots for reason=%x, szFileName=[%s] - returning BOS_FALSE",
                   reason, szFileName );
   return BOS_FALSE;
}

/*****************************************************************
**  FUNCTION:       announceMapGet
**
**  PURPOSE:        Retrieves an entry from the voice announcement map
**                  (gAnnounceMap).
**
**  PARAMETERS:     reason     - voice announcement reason to lookup (ANNCERN_INFO)
**                  szFileName - buffer to receive the voice announcement file name
**                  size       - size of szFileName buffer
**
**  RETURNS:        BOS_TRUE if entry was retrieved from the map.
**                  BOS_FALSE otherwise (reason not found in map).
**
*******************************************************************/
static BOS_BOOL announceMapGet( int reason, char *szFileName, BOS_UINT32 size )
{
   if ( NULL == szFileName || size == 0 )
   {
      voiceLogErr( "invalid parameters" );
      return BOS_FALSE;
   }

   /* Check to see if index already exists */
   for ( int i=0; i < ANNOUNCE_MAP_SIZE; i++ )
   {
      if ( gAnnounceMap[i].reason == reason )
      {
         snprintf( szFileName, size, "%s", gAnnounceMap[i].szFileName );
         voiceLogInfo( "got reason=%x,[%s] at index=%d", reason, szFileName, i );
         return BOS_TRUE;
      }
   }

   voiceLogErr( "couldn't find reason=%x, returning BOS_FALSE", reason );
   return BOS_FALSE;
}


/*****************************************************************
**  FUNCTION:       announceGetLocalFile
**
**  PURPOSE:        Retrieves an entry from the voice announcement map
**                  (gAnnounceMap), given a reason.  The ANNCERSN_GLOBAL
**                  index is looked up first.  If that index does not exist,
**                  then reason index is retrieved.
**
**  PARAMETERS:     reason     - voice announcement reason to lookup (ANNCERN_INFO)
**                  szFileName - buffer to receive the voice announcement file name
**                  size       - size of szFileName buffer
**
**  RETURNS:        BOS_TRUE if entry was retrieved from the map.
**                  BOS_FALSE otherwise (reason not found in map).
**
*******************************************************************/
static BOS_BOOL announceGetLocalFile( int reason, char *szFileName, BOS_UINT32 size )
{
   BOS_BOOL bRet = BOS_FALSE;

   // Get Global file first

   // Look in map to find global index filename
   bRet = announceMapGet( ANNCERSN_GLOBAL, szFileName, size );

   if ( !bRet || szFileName[0] == '\0' )
   {
      // Get file at specified index.
      bRet = announceMapGet( reason, szFileName, size );
   }

   return bRet;
}

/*****************************************************************
**  FUNCTION:       announcePlay
**
**  PURPOSE:        Attempts to play a voice announcement file given a reason,
**                  to the specified endpoint.
**
**  PARAMETERS:     ep      - endpoint ID to play voice announcement on
**                  reason  - voice announcement reason to play (ANNCERN_INFO)
**
**  RETURNS:        BOS_TRUE if voice announcement was played
**                  BOS_FALSE otherwise
**
*******************************************************************/
static BOS_BOOL announcePlay( BOS_UINT32 uEp, int reason )
{
   BOS_BOOL bLocalFile = BOS_FALSE;
   char szFileName[MAX_STR] = {0};
   BOS_BOOL bRet = BOS_FALSE;

   bLocalFile = announceGetLocalFile( reason, szFileName, sizeof(szFileName) );

   if ( bLocalFile )
   {
      // stop re-order tone

      vrgEndptSignal( (ENDPT_STATE *)&vrgEndptArchive[ uEp ],       /* Pointer to the endpoint state object */
             -1,                                           /* VRG cnxId */
             EPSIG_REORDER,                                /* Signal */
             0,                                            /* For most signals: 1 on, 0 off. For CLID, a null-terminated string*/
             -1,                                           /* Duration - not used */
             -1,                                           /* Period - not used */
             -1 );                                         /* Repetition - not used */

      voiceLogInfo( "Attempting to open and play [%s] (reason=%x) at ep=%d",
                  szFileName, reason, uEp );
      if ( VAS_STATUS_SUCCESS == vasOpen( szFileName, uEp, uEp ) )
      {
         if ( VAS_STATUS_SUCCESS == vasPlay( (ENDPT_STATE *)(vrgEndptArchive), uEp ) )
         {
            voiceLogInfo( "Play [%s] (reason=%x) at ep=%d successful!",
                        szFileName, reason, uEp );
            bRet = BOS_TRUE;
         }
      }
   }

   return bRet;
}

/*****************************************************************
**  FUNCTION:       announceRemap
**
**  PURPOSE:        Upon voice announcement initialization, attempts
**                  to establish the mapping of the voice announcement
**                  reason to the local file (if it exists).
**
**  PARAMETERS:     None.
**
**  RETURNS:        None.
**
*******************************************************************/
static void announceRemap(void)
{
   /* If there is a file listed in "CurrentVersion", and the file exists in
    * local file system, then re-map the reason to the file.
    */
   char szCurrentVersion[MAX_STR] = {0};
   DAL_VOICE_PARMS parms = {0};
   int vpInst = -1, nwInst = -1;

   /* Get CurrentVersion */
   voiceCmsAcquireLock();

   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   parms.op[0] = vpInst;
   parms.op[1] = 0;
   dalVoice_mapNetworkNumToInst( &parms, &nwInst );
   parms.op[1] = nwInst;
   dalVoice_GetVoiceAnnouncementCurrentVersion( &parms, szCurrentVersion, sizeof(szCurrentVersion) );

   voiceCmsReleaseLock();

#ifdef BRCM_PKTCBL_SUPPORT
   /* Attempt to load the saved voice announcement CurrentVersion from the
    * text file, since voice rebooting clears TR104v2 configs.
    */
   if ( szCurrentVersion[0] == '\0' )
   {
      char szOperStatus[MAX_STR] = {0};
      char szAnnCtrl[MAX_STR] = {0};
      announceLoadCurrentVersion( szCurrentVersion, szOperStatus, szAnnCtrl );

      voiceCmsAcquireLock();
      if ( szCurrentVersion[0] != '\0' )
      {
         dalVoice_SetVoiceAnnouncementCurrentVersion( &parms, szCurrentVersion );
      }
      if ( szOperStatus[0] != '\0' )
      {
         dalVoice_SetVoiceAnnouncementOperStatus( &parms, szOperStatus );
      }
      if ( szAnnCtrl[0] != '\0' )
      {
         dalVoice_SetVoiceAnnouncementCtrl( &parms, szAnnCtrl );
      }
      voiceCmsReleaseLock();
   }
#endif /* BRCM_PKTCBL_SUPPORT */

   if ( szCurrentVersion[0] != '\0' )
   {
      /* See if file exists in local file system */
      char szLocalFilePath[MAX_STR] = {0};
      FILE *file = NULL;

      if ( snprintf( szLocalFilePath, sizeof(szLocalFilePath), "%s%s",
                     VAS_DIR_PATH, szCurrentVersion ) >= (int)sizeof(szLocalFilePath) )
      {
         voiceLogErr( "CurrentVersion too long, ignoring [%s]", szCurrentVersion );
      }
      else
      {
         voiceLogInfo( "Attempting to open CurrentVersion = [%s]", szCurrentVersion );
         file = fopen( szLocalFilePath, "r" );
      }
      if ( file != NULL )
      {
         /* File exists, add file to map. */
         fclose( file );

         announceMapAdd( ANNCERSN_GLOBAL, szCurrentVersion );
      }
   }
}

#ifdef BRCM_PKTCBL_SUPPORT
/*****************************************************************
**  FUNCTION:       announceSaveCurrentVersion
**
**  PURPOSE:        Upon successful voice announcement TFTP download,
**                  save the voice announcement configs to a local
**                  text file. In PKTCBL builds, the TR104v2 network
**                  configs are cleared. This helps to reload these
**                  voice announcement configs. Please see
**                  announceLoadCurrentVersion().
**
**  PARAMETERS:     szFileName   - string containing the FileName to save
**                  szOperStatus - string containing the OperStatus to save
**                  szAnnCtrl    - string containing the AnnounceCtrl to save
**
**  RETURNS:        None.
**
*******************************************************************/
static void announceSaveCurrentVersion( char *szFileName, char *szOperStatus, char *szAnnCtrl )
{
   char szLocalFilePath[MAX_STR] = {0};
   FILE *file = NULL;

   snprintf( szLocalFilePath, sizeof(szLocalFilePath), "%s%s", VAS_DIR_PATH, VOICE_ANN_CONFIG_FILENAME );

   file = fopen( szLocalFilePath, "w" );
   if ( file != NULL )
   {
      fprintf( file, "%s\n%s\n%s\n", szFileName, szOperStatus, szAnnCtrl );

      fclose( file );
   }
}

/*****************************************************************
**  FUNCTION:       announceLoadCurrentVersion
**
**  PURPOSE:        Load the voice announcement configs from a local
**                  text file saved via announceSaveCurrentVersion().
**                  In PKTCBL builds, the TR104v2 network
**                  configs are cleared. This helps to reload these
**                  voice announcement configs. Please see
**                  announceSaveCurrentVersion().
**
**  PARAMETERS:     szFileName   - buffer to load the FileName
**                  szOperStatus - buffer to load the OperStatus
**                  szAnnCtrl    - buffer to load the AnnounceCtrl
**                  NOTE: It is assumed that the input string buffers
**                  are of sufficient size, because fscanf does no
**                  size checking.
**
**  RETURNS:        None.
**
*******************************************************************/
static void announceLoadCurrentVersion( char *szFileName, char *szOperStatus, char *szAnnCtrl )
{
   char szLocalFilePath[MAX_STR] = {0};
   FILE *file = NULL;

   snprintf( szLocalFilePath, sizeof(szLocalFilePath), "%s%s", VAS_DIR_PATH, VOICE_ANN_CONFIG_FILENAME );

   file = fopen( szLocalFilePath, "r" );
   if ( file != NULL )
   {
      const int EXPECTED_ITEMS = 3;
      char szFmt[MAX_FORMAT_LEN] = {0};
      snprintf( szFmt, sizeof(szFmt), "%%%ds\n%%%ds\n%%%ds", (int)(MAX_STR-1), (int)(MAX_STR-1), (int)(MAX_STR-1) );
      int count = fscanf( file, szFmt, szFileName, szOperStatus, szAnnCtrl );
      if ( count == EOF )
      {
         voiceLogErr( "file szLocalFilePath=[%s] EOF", szLocalFilePath );
      }
      else if ( count != EXPECTED_ITEMS )
      {
         voiceLogErr( "file szLocalFilePath=[%s] successfully matched %d items, %d expected",
            szLocalFilePath, count, EXPECTED_ITEMS );
      }
      if ( count != EXPECTED_ITEMS )
      {
         /* Don't let the caller apply partially loaded values. */
         szFileName[0] = '\0';
         szOperStatus[0] = '\0';
         szAnnCtrl[0] = '\0';
      }

      fclose( file );
   }
}
#endif /* BRCM_PKTCBL_SUPPORT */

/*****************************************************************
**  FUNCTION:       voiceAnnounceMapInit
**
**  PURPOSE:        Clears and initializes the voice announcement map.
**
**  PARAMETERS:     none.
**
**  RETURNS:        none.
**
*******************************************************************/
void voiceAnnounceMapInit(void)
{
   voiceLogDebug( "Initializing voice announcement map" );
   for ( int i=0 ; i < ANNOUNCE_MAP_SIZE; i++ )
   {
      /* reason of -1 = empty slot */
      gAnnounceMap[i].reason = -1;
      memset( gAnnounceMap[i].szFileName, 0, sizeof(gAnnounceMap[i].szFileName) );
   }

   /* Try to re-map an existing voice announcement file. */
   announceRemap();
}

/*****************************************************************
**  FUNCTION:       voiceAnnounceCheck
**
**  PURPOSE:        Triggers an attempt (if voice announcement parameters
**                  are valid) to download a voice announcement via
**                  TFTP.
**
**  PARAMETERS:     uTerminal - Physical terminal ID (pUsr->uPhys) from
**                              call manager
**                  uLine     - Line ID (pCctkAccntTemp->uHdl) from
**                              call manager
**
**  RETURNS:        BOS_TRUE if voice announcement was enabled
**                  BOS_FALSE otherwise.
**
*******************************************************************/
BOS_BOOL voiceAnnounceCheck( BOS_UINT32 uTerminal, BOS_UINT32 uLine )
{
   BOS_UINT32 uEp = dispMapTermNumToEndptId( uTerminal );
   char szBits[MAX_STR] = {0};
   char szStatus[MAX_STR] = {0};
   char szEnable[MAX_STR] = {0};
   DAL_VOICE_PARMS parms = {0};
   BOS_BOOL bAnnPlayed = BOS_FALSE;
   BOS_BOOL bEnabled = BOS_FALSE;
   int vpInst = -1, nwInst = -1, lineInst = -1, type = -1;

   /* Check for invalid endpoint id */
   if ( DISPATCH_INVALID == uEp )
   {
      return BOS_FALSE;
   }

   /* Get AnnouncementCtrl (string of bits) */
   voiceCmsAcquireLock();

   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   parms.op[0] = vpInst;
   parms.op[1] = 0;
   dalVoice_mapNetworkNumToInst( &parms, &nwInst );
   parms.op[1] = nwInst;
   dalVoice_GetVoiceAnnouncementCtrl( &parms, szBits, sizeof(szBits) );

   /* Get SIP client status from line number */
   dalVoice_mapAcntNumToLineInst( vpInst, uLine, &lineInst );

   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   dalVoice_GetCallCtrlLineAssocType(  &parms, &type );
   parms.op[1] = parms.op[2]; /* parms.op[2] is return value of associated sip client instance*/
   parms.op[2] = 0;

   dalVoice_GetSipClientStatus( &parms, szStatus, sizeof(szStatus) );
   dalVoice_GetVlEnable( &parms, szEnable, sizeof(szEnable) );

   voiceCmsReleaseLock();

   voiceLogDebug( "szBits=[%s], uTerminal=%u, uEp=%d, szStatus=[%s], sip client szEnable=[%s]",
               szBits, uTerminal, uEp, szStatus, szEnable );

   // Get line admin status  (annceCtrl & ANNCECTRL_ONENDPTDISABLED) - play ANNCERSN_DISABLED
   if ( 1 == cmsUtl_BITSGetBit( szBits, ANNCECTRL_ONENDPTDISABLED ) )
   {
      voiceLogDebug( "ANNCECTRL_ONENDPTDISABLED flag set" );

      /* If line has been disabled, or status is disabled, play announcement. */
      if ( ( BOS_FALSE == convertStringToBool( szEnable ) )
        || ( 0 == strncmp( MDMVS_DISABLED, szStatus, sizeof(szStatus) ) ) )
      {
         bEnabled = BOS_TRUE;
         bAnnPlayed = announcePlay( uEp, ANNCERSN_DISABLED );
         if ( !bAnnPlayed )
         {
            voiceLogErr( "voice announcement ANNCERSN_DISABLED play error" );
         }
      }
   }
   // Get line admin status  (annceCtrl & ANNCECTRL_ONENDPTDISCONNECTED) - play ANNCERSN_DISCONNECTED
   else if ( 1 == cmsUtl_BITSGetBit( szBits, ANNCECTRL_ONENDPTDISCONNECTED ) )
   {
      voiceLogDebug( "ANNCECTRL_ONENDPTDISCONNECTED flag set" );

      /* Check to see if status is not "UP".  If so, play announcement. */
      if ( ( 0 != strncmp( MDMVS_UP, szStatus, sizeof(szStatus) ) ) )
      {
         bEnabled = BOS_TRUE;
         bAnnPlayed = announcePlay( uEp, ANNCERSN_DISCONNECTED );
         if ( !bAnnPlayed )
         {
            voiceLogErr( "voice announcement ANNCERSN_DISCONNECTED play error" );
         }
      }
   }

   // ?? Get operational status ( annceCtrl & ANNCECTRL_ONRFLOSS ) - play ANNCERSN_NOT_OPERATIONAL


   // Unprovisioned? (annceCtrl & ANNCECTRL_UNPROVISIONED) - play ANNCERSN_UNPROVISIONED

   voiceLogDebug( "returning %u", bEnabled );
   return bEnabled;
}

/*****************************************************************
**  FUNCTION:       voiceAnnounceTftpUpdate
**
**  PURPOSE:        Triggers an attempt (if voice announcement parameters
**                  are valid) to download a voice announcement via
**                  TFTP.
**
**  PARAMETERS:     bSetFromCfg - BOS_TRUE if triggered from SNMP
**                                config file.
**                              - BOS_FALSE if not.
**
**  RETURNS:        none.
**
*******************************************************************/
void voiceAnnounceTftpUpdate( BOS_BOOL bSetFromCfg )
{
   BOS_STATUS status;

   //  Check for valid:
   //    AdminStatus, FileName, ServerAddressType, ServerAddress
   DAL_VOICE_PARMS parms = {0};
   int vpInst = -1, nwInst = -1;
   char szAdminStatus[MAX_STR] = {0};
   char szFileName[MAX_STR] = {0};
   char szServerAddrType[MAX_STR] = {0};
   char szServerAddr[MAX_STR] = {0};
   unsigned int addrLength = 0;
   BOS_IP_ADDRESS bosIpAddr;
   CmsRet ret = CMSRET_SUCCESS;
   ANNTFTPARGS *pTftpArgs = NULL;

   voiceCmsAcquireLock();

   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   parms.op[0] = vpInst;
   parms.op[1] = 0;
   dalVoice_mapNetworkNumToInst( &parms, &nwInst );
   parms.op[1] = nwInst;

   dalVoice_GetVoiceAnnouncementAdminStatus( &parms, szAdminStatus, sizeof(szAdminStatus) );
   dalVoice_GetVoiceAnnouncementFileName( &parms, szFileName, sizeof(szFileName) );
   dalVoice_GetVoiceAnnouncementServerAddrType( &parms, szServerAddrType, sizeof(szServerAddrType) );
   dalVoice_GetVoiceAnnouncementServerAddr( &parms, szServerAddr, sizeof(szServerAddr) );

   voiceCmsReleaseLock();

   voiceLogDebug( "bSetFromCfg=%u, szAdminStatus=[%s], szFileName=[%s], szServerAddrType=[%s], szServerAddr=[%s]",
                bSetFromCfg, szAdminStatus, szFileName, szServerAddrType, szServerAddr );

#ifdef BRCM_PKTCBL_SUPPORT
   /* Since rebooting of voice app clears TR104v2 configs, to re-populate the
    * voice announcement configs, save them to a text file.
    * This text file is read upon voiceAnnounceMapInit(), and the configs applied.
    */
   char szAnnCtrl[MAX_STR] = {0};
   char szOperStatus[MAX_STR] = {0};
   char szCurrentVersion[MAX_STR] = {0};

   voiceCmsAcquireLock();
   dalVoice_GetVoiceAnnouncementOperStatus( &parms, szOperStatus, sizeof(szOperStatus) );
   dalVoice_GetVoiceAnnouncementCtrl( &parms, szAnnCtrl, sizeof(szAnnCtrl) );
   dalVoice_GetVoiceAnnouncementCurrentVersion( &parms, szCurrentVersion, sizeof(szCurrentVersion) );
   voiceCmsReleaseLock();

   announceSaveCurrentVersion( szCurrentVersion, szOperStatus, szAnnCtrl );
#endif /* BRCM_PKTCBL_SUPPORT */

   /* Validate voice announcement entries */
   if ( 0 == strncasecmp( szAdminStatus, MDMVS_IGNOREPROVISIONINGUPGRADE, sizeof(szAdminStatus) ) )
   {
      /* This code segment executes at multiple steps during voice announcement setup, so it's valid to
       *  be in this segment in multiple cases even when admin status is not set and update does not 
       *  proceed yet. Provide a debug statement for debugging purposes only
       */
      voiceLogDebug( "Announce update failed. Admin status prevents update." );
      return;
   }

   if ( !strlen(szFileName) )
   {
      voiceLogErr( "Announcement update failed to parse filename." );
      return;
   }

   if ( 0 == strncasecmp( szServerAddrType, MDMVS_IPV4, sizeof(szServerAddrType) ) )
   {
      addrLength = 4;
   }
   else if ( 0 == strncasecmp( szServerAddrType, MDMVS_IPV6, sizeof(szServerAddrType) ) )
   {
      addrLength = 16;
   }
   else
   {
      voiceLogErr( "Announcement update failed to parse IP address type." );
      return;
   }

   if( bosIpAddrCreateFromNumU8( (BOS_UINT8*)szServerAddr, addrLength, &bosIpAddr ) != BOS_STATUS_OK )
   {
      voiceLogErr( "Announcement update failed to parse IP address." );
      return;
   }

   if( bosIpAddrIsZero( &bosIpAddr ) )
   {
      voiceLogErr( "Announcement update parsed IP address is zero." );
      return;
   }

   /* Validation passed */

   if ( !gbIsAnnounceTftpDownloadTaskRunning )
   {
      /* Set operStatus to "InProgress" */
      voiceCmsAcquireLock();

      dalVoice_mapSpNumToVpInst( 0, &vpInst );
      parms.op[0] = vpInst;
      parms.op[1] = 0;
      dalVoice_mapNetworkNumToInst( &parms, &nwInst );
      parms.op[1] = nwInst;
      ret = dalVoice_SetVoiceAnnouncementOperStatus( &parms, MDMVS_INPROGRESS );

      voiceCmsReleaseLock();

      if ( CMSRET_SUCCESS != ret )
      {
         voiceLogErr( "Announcement update cannot update operStatus to InProgress." );
         return;
      }

      /* Populate args to be passed into tftp download task. Task takes possession of the structure,
      ** and is responsible for freeing the memory.
      */
      pTftpArgs = cm_alloc( sizeof(ANNTFTPARGS) );
      if ( !pTftpArgs )
      {
         voiceLogErr( "Announcement update cannot allocate tftp args." );
         return;
      }

      snprintf( pTftpArgs->szServerAddr, sizeof(pTftpArgs->szServerAddr), "%s", szServerAddr );
      snprintf( pTftpArgs->szFileName, sizeof(pTftpArgs->szFileName), "%s", szFileName );
      pTftpArgs->bSetFromCfg = bSetFromCfg;

      /* Only use global reason */
      pTftpArgs->reason = ANNCERSN_GLOBAL;

      if ( ANNCERSN_GLOBAL == pTftpArgs->reason )
      {
         pTftpArgs->retries = 5;
         pTftpArgs->interval = 60;
      }
      else
      {
         pTftpArgs->retries = -1;
         pTftpArgs->interval = 3600;
      }

      // start tftp download task
      voiceLogInfo( "Attempting to start TFTP download task..." );
      gAnnounceTaskId = 0;
      BOS_TASK_EXTENDED_ARG argument = {0};
      argument.affinity = BOS_TASK_AFFINITY_ALL_TP;
      argument.argument = (BOS_TASK_ARG)pTftpArgs;
      status = bosTaskCreateEx( VOICE_ANN_TASK_NAME,
                                (4 * 1024),
                                MTA_TASK_DATA,
                                0,
                                announceTftpDownloadTask,
                                0,
                                &argument,
                                &gAnnounceTaskId );
      if ( status != BOS_STATUS_OK )
      {
         voiceLogErr( "Error creating task - returning - EXIT" );
         cm_free(pTftpArgs);
         return;
      }
   }
   else
   {
      /* TFTP task is already running and is pending result. */
      voiceLogInfo( "TFTP task already running." );
   }
}


/*****************************************************************
**  FUNCTION:       announceTftpDownloadTask
**
**  PURPOSE:        BOS Task function used to download the voice
**                  announcement file via TFTP from a remote server.
**
**  PARAMETERS:     arg - (ANNTFTPARGS*) arguments containing info
**                        on the TFTP server.
**
**  RETURNS:        none.
**
*******************************************************************/
void announceTftpDownloadTask(BOS_TASK_ARG arg)
{
   ANNTFTPARGS *pTftpArgs = (ANNTFTPARGS *)arg;
   int nRetries = -1;
   int nSysRet = -1;
   BOS_BOOL bTftpSuccess = BOS_FALSE;

   if (!pTftpArgs)
   {
      return;
   }
   if ( gbIsAnnounceTftpDownloadTaskRunning )
   {
      voiceLogInfo( "TFTP download task is already running. Returning." );
      return;
   }

   gbIsAnnounceTftpDownloadTaskRunning = BOS_TRUE;

   nRetries = pTftpArgs->retries;

   char szLocalFilePath[MAX_STR] = {0};
   char szTftpCmd[MAX_STR] = {0};

   /* Reject tftp params containing shell metacharacters (CWE-78) */
   if ( !voiceUtilCheckValidShellString( pTftpArgs->szServerAddr )
       || !voiceUtilCheckValidShellString( pTftpArgs->szFileName ) )
   {
      voiceLogErr( "Reject unsafe TFTP param szServerAddr=[%s], szFileName=[%s]",
                   pTftpArgs->szServerAddr,
                   pTftpArgs->szFileName );
      cm_free( pTftpArgs );
      gbIsAnnounceTftpDownloadTaskRunning = BOS_FALSE;
      return;
   }

   if ( snprintf( szLocalFilePath, sizeof(szLocalFilePath), "%s%s",
                  VAS_DIR_PATH, pTftpArgs->szFileName ) >= (int)sizeof(szLocalFilePath) )
   {
      /* Skip the retry loop; fall through to report OperStatus=Failed. */
      voiceLogErr( "Reject TFTP param: szFileName too long [%s]", pTftpArgs->szFileName );
      nRetries = 0;
   }

   voiceLogInfo( "nRetries = %d, interval=%d", nRetries, pTftpArgs->interval );
   voiceLogInfo( "START TFTP DOWNLOAD from [%s]  get filename=[%s], localpath=[%s]",
               pTftpArgs->szServerAddr, pTftpArgs->szFileName, szLocalFilePath );

   while ( nRetries != 0 )
   {
      /* Create TFTP GET command */
      int szTftpCmdLen = snprintf( szTftpCmd, sizeof(szTftpCmd),
                                   "%s -g -r %s -l %s %s",
                                   VOICE_ANN_TFTP_BIN_PATH,
                                   pTftpArgs->szFileName,
                                   szLocalFilePath,
                                   pTftpArgs->szServerAddr );
      if ( szTftpCmdLen < 0 || szTftpCmdLen >= sizeof(szTftpCmd) )
      {
         voiceLogErr( "error line=%u snprintf truncation attempt to write %d into buf size=%zu",
                      __LINE__,
                      szTftpCmdLen,
                      sizeof(szTftpCmd) );
         /* Never run a truncated command; every retry would build the same one. */
         break;
      }

      /* Remove old file (if it exists) */
      if ( 0 == remove( szLocalFilePath ) )
      {
         voiceLogInfo( "Removed old file [%s]", szLocalFilePath );
      }

      /* Execute TFTP GET */
      voiceLogInfo( "TFTP calling [%s], nRetries = %d", szTftpCmd, nRetries );
      nSysRet = system( szTftpCmd );
      if ( -1 == nSysRet )
      {
         voiceLogErr( "TFTP error, -1" );
         bTftpSuccess = BOS_FALSE;
      }
      else
      {
         nSysRet = WEXITSTATUS( nSysRet );
         if ( nSysRet != 0 )
         {
            voiceLogErr( "TFTP error, returned %d", nSysRet );
            bTftpSuccess = BOS_FALSE;
         }
         else
         {
            voiceLogErr( "TFTP successfully retrieved file." );

            /* Add newly downloaded file to list */
            announceMapAdd( pTftpArgs->reason, pTftpArgs->szFileName );
            bTftpSuccess = BOS_TRUE;
            break;
         }
      }

      /* TFTP attempt failed, wait for next retry. */
      if ( nRetries > 0 )
      {
         nRetries--;
      }
      if ( nRetries != 0 )
      {
         voiceLogErr( "ERROR: failed to retrieve file from TFTP server. Re-queueing request "
                      "for %d seconds from now.", pTftpArgs->interval );
         sleep( pTftpArgs->interval );
      }
      else
      {
         voiceLogErr( "ERROR - failed to retrieve file from TFTP server. Retries exhausted. "
                      "Terminating TFTP attempts." );
         break;
      }
   }

   /* Whether pass or fail, set admin status to IgnoreProvisioningUpgrade. */
   DAL_VOICE_PARMS parms = {0};
   int vpInst = -1, nwInst = -1;

   voiceCmsAcquireLock();

   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   parms.op[0] = vpInst;
   parms.op[1] = 0;
   dalVoice_mapNetworkNumToInst( &parms, &nwInst );
   parms.op[1] = nwInst;

   dalVoice_SetVoiceAnnouncementAdminStatus( &parms, MDMVS_IGNOREPROVISIONINGUPGRADE );

   /* Set oper status depending on TFTP outcome. */
   if ( !bTftpSuccess )
   {
      dalVoice_SetVoiceAnnouncementOperStatus( &parms, MDMVS_FAILED );
   }
   else
   {
      if ( pTftpArgs->bSetFromCfg )
      {
         dalVoice_SetVoiceAnnouncementOperStatus( &parms, MDMVS_COMPLETEFROMPROVISIONING );
      }
      else
      {
         dalVoice_SetVoiceAnnouncementOperStatus( &parms, MDMVS_COMPLETEFROMMGT );
      }

      /* Update the CurrentVersion with the File Name. */
      dalVoice_SetVoiceAnnouncementCurrentVersion( &parms, pTftpArgs->szFileName );

#ifdef BRCM_PKTCBL_SUPPORT
      /* Since rebooting of voice app clears TR104v2 configs, to re-populate the
       * voice announcement configs, save them to a text file.
       * This text file is read upon voiceAnnounceMapInit(), and the configs applied.
       */
      char szAnnCtrl[MAX_STR] = {0};
      char szOperStatus[MAX_STR] = {0};
      dalVoice_GetVoiceAnnouncementOperStatus( &parms, szOperStatus, sizeof(szOperStatus) );
      dalVoice_GetVoiceAnnouncementCtrl( &parms, szAnnCtrl, sizeof(szAnnCtrl) );
      announceSaveCurrentVersion( pTftpArgs->szFileName, szOperStatus, szAnnCtrl );
#endif /* BRCM_PKTCBL_SUPPORT */
   }

   voiceCmsReleaseLock();

   cm_free(pTftpArgs);

   gbIsAnnounceTftpDownloadTaskRunning = BOS_FALSE;

   voiceLogInfo( "Task complete" );
}
