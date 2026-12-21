/****************************************************************************
*
* <:copyright-BRCM:2000:proprietary:voice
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
*    Filename: signalHandler.c
*
****************************************************************************
*    Description:
*
*     Implements functions related to the signal exception handler.
*
****************************************************************************/

/* ---- Include Files ---------------------------------------------------- */

#include <sys/types.h>
#include <unistd.h>
#include <string.h>

#include <signalHandler.h>
#include <voiceLog.h>

/* ---- Public Variables ------------------------------------------------- */
/* ---- Private Constants and Types -------------------------------------- */
/* ---- Private Variables ------------------------------------------------ */
/* ---- Private Function Prototypes -------------------------------------- */

static void logFile(char *fileName);

/* ---- Functions -------------------------------------------------------- */

/*
*****************************************************************************
** FUNCTION:   signalRegisterHandler
**
** PURPOSE:    Registers signal handler for the application
**
** PARAMETERS: handler     (in)  Signal handler passed by the application.
**
** RETURNS:
**
** NOTE:
**
** *****************************************************************************
*/
void signalRegisterHandler( SIGNAL_HANDLER handler )
{
   struct sigaction sa;

   sa.sa_sigaction = handler;
   sigemptyset(&sa.sa_mask);
   sa.sa_flags = SA_SIGINFO;

   sigaction( SIGINT ,  &sa,  NULL );     /* Interrupt (ANSI).  */
   sigaction( SIGILL ,  &sa,  NULL );     /* Illegal instruction (ANSI).  */
   sigaction( SIGTRAP,  &sa,  NULL );     /* Trace trap (POSIX).  */
#ifdef SIGEMT
   sigaction( SIGEMT,   &sa,  NULL );
#endif
   sigaction( SIGFPE ,  &sa,  NULL );     /* Floating-point exception (ANSI).  */
   sigaction( SIGBUS,   &sa,  NULL );     /* BUS error (4.2 BSD).  */
   sigaction( SIGSEGV,  &sa,  NULL );     /* Segmentation violation (ANSI).  */
   sigaction( SIGSYS,   &sa,  NULL );
   sigaction( SIGALRM,  &sa,  NULL );     /* Alarm clock (POSIX).  */
   sigaction( SIGCHLD,  &sa,  NULL );     /* Child status has changed (POSIX).  */
   sigaction( SIGUSR1,  &sa,  NULL );     /* User-defined signal 1 (POSIX).  */
   sigaction( SIGUSR2,  &sa,  NULL );     /* User-defined signal 2 (POSIX).  */
   sigaction( SIGIO,    &sa,  NULL );     /* I/O now possible (4.2 BSD).  */

   /* Ignore these signals */
   signal(SIGPIPE, SIG_IGN);
   signal(SIGCONT, SIG_IGN);
}


/*
*****************************************************************************
** FUNCTION:   signalPrintInfo
**
** PURPOSE:    Get info about the signal that occurred.
**
** PARAMETERS: sig         (in)  Signal number
**             siginfo     (in)  Siginfo structure that was passed to the handler
**
** RETURNS:
**
** NOTE:       This function should only be called from the signal handler.
**
** *****************************************************************************
*/
void signalPrintInfo( int sig, siginfo_t* siginfo )
{
   char cmd[256];
   int pid;

   /* No need to print signal info when a voice stop is issued */
   if ( sig == SIGUSR1 )
   {
      voiceLogNotice("VOICE received signal %d specifically used for shutting down voice...", sig);
      return;
   }

   memset (cmd, 0, sizeof(cmd));
   pid = getpid();

   voiceLogCrit("------------------------------------------------------------");
   voiceLogCrit("    *** Received signal %d on thread with PID %d", sig, pid );
   voiceLogCrit("    *** siginfo->si_signo   = %d", siginfo->si_signo );
   voiceLogCrit("    *** siginfo->si_errno   = %d", siginfo->si_errno );
   voiceLogCrit("    *** siginfo->si_code    = %d", siginfo->si_code );
   voiceLogCrit("    *** siginfo->si_pid     = %d", siginfo->si_pid );
   voiceLogCrit("    *** siginfo->si_addr    = 0x%08p", siginfo->si_addr );
   voiceLogCrit("    *** siginfo->si_status  = 0x%08x", (unsigned int)siginfo->si_status );
   voiceLogCrit("------------------------------------------------------------");

   voiceLogInfo("/proc/%d/stat : ", pid);
   snprintf(cmd, sizeof(cmd), "/proc/%d/stat", pid);
   logFile(cmd);
   voiceLogInfo("");

   voiceLogInfo("/proc/%d/status : ", pid);
   snprintf(cmd, sizeof(cmd), "/proc/%d/status", pid);
   logFile(cmd);
   voiceLogInfo("");

   voiceLogInfo("/proc/%d/maps : ", pid);
   snprintf(cmd, sizeof(cmd), "/proc/%d/maps", pid);
   logFile(cmd);
   voiceLogInfo("");

   if ( sig == SIGILL  || sig == SIGABRT || sig == SIGFPE  || sig == SIGSEGV ||
        sig == SIGPIPE || sig == SIGINT  || sig == SIGKILL || sig == SIGBUS  ||
        sig == SIGXCPU || sig == SIGXFSZ || sig == SIGINT  || sig == SIGSTOP )
   {
      signal(sig, SIG_DFL);
   }
}

/******************************************************************************
** FUNCTION:   logFile
**
** PURPOSE:    Reads the contents of a specific file and prints the output to
**             the console.
**
** PARAMETERS: fileName      (in)  Name of the file to be read
**
** RETURNS:    Nothing
******************************************************************************/
static void logFile(char *fileName)
{
   FILE *fd;
   char line[1024];

   /* Open the specified file */
   if ( !(fd = fopen(fileName, "r")) )
   {
      voiceLogErr("Failed to open %s", fileName);
      return;
   }

   /* Read the file until END OF FILE */
   while( fgets(line, sizeof(line), fd) )
   {
      voiceLogInfo("%s", line);
   }

   fclose(fd);
}
