/****************************************************************************
*
* <:copyright-BRCM:2011:proprietary:voice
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
****************************************************************************
*  voiceLog.c
*
*  PURPOSE:
*
*     Logging implementation for tasks in voice process.
*
*  NOTES:
*
****************************************************************************/

#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <sys/time.h>
#include <string.h>
#include <voiceLog.h>
#include <endpoint_api.h>
#include <boardhal.h>
#include <bosLog.h>
#ifdef BRCM_VOICE_SRTP_SUPPORT
#include <secureMediaAPI.h>
#endif
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include <fcntl.h>      /* open */
#include <cms.h>
#include <cms_log.h>
#include <cms_util.h>
#include <dal_voice.h>
#include <cmslock.h>
#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */


typedef struct
{
   char* name;
   int   level;
} VOICE_LOG_MODULE;

/* This is the default list of modules and their logging levels.
 * Note that the list must be in the same order as the VOICE_MODULE enum.
 */
#define VOICE_LOG_MKLEVEL(name, level)    { name, level }
VOICE_LOG_MODULE logModules[VOICE_MODULE_MAX] = {
   VOICE_LOG_MKLEVEL( "general",  VOICE_LOGLEVEL_ERROR ),
   VOICE_LOG_MKLEVEL( "dsphal",   VOICE_LOGLEVEL_ERROR ),
   VOICE_LOG_MKLEVEL( "slicslac", VOICE_LOGLEVEL_ERROR ),
   VOICE_LOG_MKLEVEL( "cmgr",     VOICE_LOGLEVEL_ERROR ),
   VOICE_LOG_MKLEVEL( "disp",     VOICE_LOGLEVEL_ERROR ),
   VOICE_LOG_MKLEVEL( "sipcctk",  VOICE_LOGLEVEL_ERROR ),
   VOICE_LOG_MKLEVEL( "cmintf",   VOICE_LOGLEVEL_ERROR ),
   VOICE_LOG_MKLEVEL( "bos",      VOICE_LOGLEVEL_ERROR ),
   VOICE_LOG_MKLEVEL( "ept",      VOICE_LOGLEVEL_ERROR ),
   VOICE_LOG_MKLEVEL( "cms",      VOICE_LOGLEVEL_ERROR ),
   VOICE_LOG_MKLEVEL( "prov",     VOICE_LOGLEVEL_ERROR ),
   VOICE_LOG_MKLEVEL( "lhapi",    VOICE_LOGLEVEL_ERROR ),
   VOICE_LOG_MKLEVEL( "istw",     VOICE_LOGLEVEL_ERROR ),
   VOICE_LOG_MKLEVEL( "rtp",      VOICE_LOGLEVEL_ERROR ),
   VOICE_LOG_MKLEVEL( "srtp",     VOICE_LOGLEVEL_ERROR ),
};

#define COL_NORM  "\e[0m"
const char* voiceLogColor[] = {
   "\e[0;33;41m", /* Emerg    = Yellow text, red background */
   "\e[0;31;47m", /* Alert    = Red text, white background */
   "\e[0;33;1m",  /* Crit     = Yellow text bold */
   "\e[0;31m",    /* Error    = Red text */
   "\e[0;33m",    /* Warning  = Yellow text */
   "\e[0;36m",    /* Notice   = Cyan text */
   "\e[0;35m",    /* Info     = Purple text */
   "\e[0;32m",    /* Debug    = Green text */
   "",            /* Always */
};

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
/*****************************************************************************
* FUNCTION:    updateLoggingDestination
*
* PURPOSE:     Update voice log destination.
*
* PARAMETERS:  none
*
* RETURNS:     Nothing
*
* NOTE:
*****************************************************************************/
static void updateLoggingDestination(void)
{
   DAL_VOICE_PARMS parms;
   CmsRet ret;
   char tmpdest[16] = {0};

   parms.op[0] = parms.op[1] = 1;

   voiceCmsAcquireLock();
   ret = dalVoice_GetLoggingDestination(&parms, tmpdest, 16);
   voiceCmsReleaseLock();
   if ( ret != CMSRET_SUCCESS)
   {
      voiceLogErr("Get voice logging failed, ret=%d", ret);
   }
   else
   {
      voiceLogNotice( "Log destination %s", tmpdest );
      // Setting the cms log destination is only done for convenience.  A local
      // variable can be used to do the same thing.
      cmsLog_setDestination(cmsUtl_logDestinationStringToEnum(tmpdest));
   }
}
#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */

/******************************************************************************
* FUNCTION:   voiceLogExternal
*
* PURPOSE:    Print logs to external interfaces if configured to do so.
*
* PARAMETERS: pFmt       - String of output format
*             varArgList - List of arguments
*             level      - log level
*
* RETURNS:    None
*
* NOTE:       This function is called by voiceVLog() directly.  Therefore, you
*             cannot call voiceLog or cmsLog trace functions in this function
*             because it will create an infinite loop.
*****************************************************************************/
static void voiceLogExternal(const char *pFmt, va_list varArgList, VOICE_LOGLEVEL level)
{
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
   char *logBuf = NULL;
   size_t bufSize;
   CmsLogDestination lgdest = cmsLog_getDestination();
   FILE *stream = NULL;

   if (LOG_DEST_SYSLOG != lgdest && LOG_DEST_TELNET != lgdest)
   {
      /* Nothing to be done here */
      return;
   }

   stream = open_memstream(&logBuf, &bufSize);
   if (stream == NULL)
   {
      printf("%s: Error: failed to open memory stream!\n", __FUNCTION__);
      return;
   }

   switch(lgdest)
   {
     case LOG_DEST_SYSLOG:
     {
        /* use of openlog is optional, so just call syslog */
        vfprintf(stream, pFmt, varArgList);
        fflush (stream);
        syslog(level, "%s", logBuf);
     }
     break;
     case LOG_DEST_TELNET:
     {
         int logTelnetFd = -1;
         /* CPE use ptyp0 as the first pesudo terminal */
         logTelnetFd = open("/dev/ttyp0", O_RDWR);

         if(logTelnetFd != -1)
         {
            vfprintf(stream, pFmt, varArgList);
            fflush (stream);

            if (0 > write(logTelnetFd, logBuf, strlen(logBuf)))
            {
               printf("%s: Error: write to telnet fd failed\n", __FUNCTION__);
            }
            if (0 > write(logTelnetFd, "\n", strlen("\n")))
            {
               printf("%s: Error: write to telnet fd failed(2)\n", __FUNCTION__);
            }

            close(logTelnetFd);
         }
      }
      break;

      default:
         printf("%s: Error: logdestination '0x%X' is not supported!\n",
                __FUNCTION__, lgdest);
         break;
   }

   fclose (stream);
   free(logBuf);
#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */
}

/******************************************************************************
* FUNCTION:   voiceSetLogLevel
*
* PURPOSE:    set log level on the module
*
* PARAMETERS: None
*
* RETURNS:    None
*****************************************************************************/
void voiceSetLogLevel( VOICE_MODULE module, VOICE_LOGLEVEL level )
{
   if(module < VOICE_MODULE_MAX && module >= 0 && level <= VOICE_LOGLEVEL_ALWAYS)
   {
       logModules[module].level = level;
   }
}

/******************************************************************************
* FUNCTION:   updateVoiceLogLevel
*
* PURPOSE:    Retreives loglevel settings from MDM and applies them to voice
*
* PARAMETERS: None
*
* RETURNS:    None
*****************************************************************************/
void updateVoiceLogLevel( void )
{
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
   CmsRet  ret;
   DAL_VOICE_PARMS args;
   CmsLogLevel cmsLevel = LOG_LEVEL_ERR;
   unsigned int i;
   char mdmLogLevel[BUFLEN_24];
   char logLevels[MAX_TR104_OBJ_SIZE];
   char tmp[128];

   /* Configure the log destination */
   updateLoggingDestination();

   voiceCmsAcquireLock();
   ret = dalVoice_mapSpNumToVpInst( 0, &args.op[0] );
   voiceCmsReleaseLock();

   if (CMSRET_SUCCESS != ret )
      return;

   memset(logLevels, 0, sizeof(logLevels));
   /* Get each individual module's log level - use default if not set */
   for(i = 0; i < VOICE_MODULE_MAX; i++)
   {
      memset(mdmLogLevel, 0, sizeof(mdmLogLevel));
      memset(tmp, 0, sizeof(tmp));

      voiceCmsAcquireLock();
      /* the return string contains log level range 0-7, the value
       * following kernel printk definition as following
       *
       * KERN_EMERG   "0"  Emergency messages, system is about to crash or is unstable
       * KERN_ALERT   "1"  Something bad happened and action must be taken immediately
       * KERN_CRIT    "2"  A critical condition occurred like a serious hardware/software failure
       * KERN_ERR     "3"  An error condition, often used by drivers to indicate difficulties with the hardware
       * KERN_WARNING "4"  A warning, meaning nothing serious by itself but might indicate problems
       * KERN_NOTICE  "5"  Nothing serious, but notably nevertheless. Often used to report security events.
       * KERN_INFO    "6"  Informational message e.g. startup information at driver initialization
       * KERN_DEBUG   "7"
       */
      ret = dalVoice_GetModuleLoggingLevel( &args, logModules[i].name, mdmLogLevel, BUFLEN_24 );
      voiceCmsReleaseLock();

      /* Update the local loglevel if mdm loglevel is not empty */
      if(ret == CMSRET_SUCCESS && strlen(mdmLogLevel))
      {
         /* range for voice logging level is 0-8,
          * CLI only maps to levels 0-7 (can't choose "ALWAYS" from CLI).
          *
          * VOICE_LOGLEVEL_EMERG   =  0,
          * VOICE_LOGLEVEL_ALERT   =  1,
          * VOICE_LOGLEVEL_CRIT    =  2,
          * VOICE_LOGLEVEL_ERROR   =  3,
          * VOICE_LOGLEVEL_WARNING =  4,
          * VOICE_LOGLEVEL_NOTICE  =  5,
          * VOICE_LOGLEVEL_INFO    =  6,
          * VOICE_LOGLEVEL_DEBUG   =  7,
          * VOICE_LOGLEVEL_ALWAYS  =  8
          */
         logModules[i].level = atoi(mdmLogLevel);
      }
      else
      {
         logModules[i].level = VOICE_LOGLEVEL_ERROR;
      }

      /* Extra module specific processing */
      if(i == VOICE_MODULE_CMS)
      {
         switch(logModules[i].level)
         {
            case VOICE_LOGLEVEL_INFO:
            case VOICE_LOGLEVEL_DEBUG:
               cmsLevel = LOG_LEVEL_DEBUG;
               break;

            case VOICE_LOGLEVEL_WARNING:
            case VOICE_LOGLEVEL_NOTICE:
               cmsLevel = LOG_LEVEL_NOTICE;
               break;

            default:
               cmsLevel = LOG_LEVEL_ERR;
               break;
         }
         /* range for cmsLog level 3, 5, 7
          *  ERR     3
          *  NOTICE  5
          *  DEBUG   7
          */
         cmsLog_setLevel(cmsLevel);
      }
      else if(i == VOICE_MODULE_DSPHAL)
      {
         /* range for dsphal log level is 1-7, 
          * directly mapping from cli level except 0.
          *
          *  NOT USED 0
          *  ALERT   1
          *  CRIT    2
          *  ERR     3
          *  WARNING 4
          *  NOTICE  5
          *  INFO    6
          *  DEBUG   7
          */
         boardHalDsphalSetLogLevel(atoi(mdmLogLevel));
      }
      else if(i == VOICE_MODULE_SLICSLAC)
      {
         /* range for boardhal slic/slac log level is 1-7
          * directly mapping from cli level except 0.
          *
          *  NOT USED 0
          *  ALERT   1
          *  CRIT    2
          *  ERR     3
          *  WARNING 4
          *  NOTICE  5
          *  INFO    6
          *  DEBUG   7
          */
         boardHalSsSetLogLevel(atoi(mdmLogLevel));
      }
#ifdef BRCM_VOICE_SRTP_SUPPORT      
      else if(i == VOICE_MODULE_SRTP)
      {
         SMAPI_SetLoggingConfig(atoi(mdmLogLevel));
      }
#endif      

      /* range for mdm loglevel string is 0-7, 
       * when back mapping from local voice log level 0 - 8,
       * taken account that level VOICE_LOGLEVEL_ALWAYS is
       * equivalent to DEBUG
       *
       * we are using following mapping
       *    VOICE_LOGLEVEL_EMERG    0 <=>  KNL_EMERG,
       *    VOICE_LOGLEVEL_ALERT    1 <=>  KNL_ALERT,
       *    VOICE_LOGLEVEL_CRIT     2 <=>  KNL_CRIT,
       *    VOICE_LOGLEVEL_ERROR    3 <=>  KNL_ERROR,
       *    VOICE_LOGLEVEL_WARNING  4 <=>  KNL_WARNING,
       *    VOICE_LOGLEVEL_NOTICE   5 <=>  KNL_NOTICE,
       *    VOICE_LOGLEVEL_INFO     6 <=>  KNL_INFO,
       *    VOICE_LOGLEVEL_DEBUG    7 <=>  KNL_DEBUG,
       *    VOICE_LOGLEVEL_ALWAYS   8 <=>  KNL_DEBUG
       */
      sprintf(tmp, "%s%s=%d", i ? "," : "", logModules[i].name,
              (logModules[i].level == 8) ? 7 : (logModules[i].level));

      strncat(logLevels, tmp, strlen(tmp));
   }

   /* Save the new list in MDM to make sure things are clean */
   voiceCmsAcquireLock();
   dalVoice_SetModuleLoggingLevels( &args, logLevels );
   voiceCmsReleaseLock();
#else
   int i;

   for(i = 0; i < VOICE_MODULE_MAX; i++)
   {
      logModules[i].level = VOICE_LOGLEVEL_ERROR;
   }
#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */
}

VOICE_LOGLEVEL voiceGetLogLevel(VOICE_MODULE module)
{
   return (module < VOICE_MODULE_MAX && module >= 0) ? logModules[module].level : 0;
}

void voiceVLog( VOICE_MODULE module, VOICE_LOGLEVEL level, const char* func, const char* format, va_list varArgList )
{
   struct timeval tm;
   char fmt[512];
   gettimeofday(&tm, NULL);

   if( level <= voiceGetLogLevel(module)
       || level == VOICE_LOGLEVEL_ALWAYS )
   {
      struct tm *tm_ptr;
      int len;

      tm_ptr = gmtime( &tm.tv_sec );
      snprintf(fmt,
               sizeof(fmt) - 6,
               "%02d:%02d:%02d.%03d [%s]%s:%s %s",
               tm_ptr->tm_hour,
               tm_ptr->tm_min,
               tm_ptr->tm_sec,
               (unsigned int)(tm.tv_usec/1000),
               logModules[module].name,
               (func ? func : ""),
               voiceLogColor[level],
               format);

      len = strlen(fmt);
      if(len > 2 && fmt[len-1] == '\n')
         fmt[len-1] = '\0';

      strcat(fmt, COL_NORM "\n");
 
      /* Always write to standard output*/
      vprintf(fmt, varArgList);
      fflush(stdout);

      /* Write to external output if necessary */
      voiceLogExternal(fmt, varArgList, level);
   }
}

void voiceLog( VOICE_MODULE module, VOICE_LOGLEVEL level, const char* func, const char* format, ... )
{
   va_list varArgList;

   va_start (varArgList, format);
   voiceVLog( module, level, func, format, varArgList );
   va_end (varArgList);
}

void extBosLog(BOS_LOGLEVEL loglevel, const char* func, const char* fmt, ...)
{
   va_list varArgList;
   VOICE_LOGLEVEL voiceLevel = VOICE_LOGLEVEL_ERROR;

   switch (loglevel)
   {
      case BOS_LOGLEVEL_ALWAYS:  voiceLevel = VOICE_LOGLEVEL_ALWAYS;  break;
      case BOS_LOGLEVEL_EMERG:   voiceLevel = VOICE_LOGLEVEL_EMERG;   break;
      case BOS_LOGLEVEL_CRIT:    voiceLevel = VOICE_LOGLEVEL_CRIT;    break;
      case BOS_LOGLEVEL_ALERT:   voiceLevel = VOICE_LOGLEVEL_ALERT;   break;
      case BOS_LOGLEVEL_ERROR:   voiceLevel = VOICE_LOGLEVEL_ERROR;   break;
      case BOS_LOGLEVEL_WARNING: voiceLevel = VOICE_LOGLEVEL_WARNING; break;
      case BOS_LOGLEVEL_NOTICE:  voiceLevel = VOICE_LOGLEVEL_NOTICE;  break;
      case BOS_LOGLEVEL_INFO:    voiceLevel = VOICE_LOGLEVEL_INFO;    break;
      case BOS_LOGLEVEL_DEBUG:   voiceLevel = VOICE_LOGLEVEL_DEBUG;   break;
      default:
         voiceLevel = VOICE_LOGLEVEL_ERROR;
         break;
   }

   va_start (varArgList, fmt);
   voiceVLog(VOICE_MODULE_BOS, voiceLevel, func, fmt, varArgList);
   va_end (varArgList);
}
