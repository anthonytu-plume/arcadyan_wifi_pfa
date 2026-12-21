/***********************************************************************
 *
 *  Copyright (c) 2007  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:standard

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
 *
 ************************************************************************/

#include <sys/socket.h>
#include <sys/select.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef ECOS
#include "bcmThreads.h"

/* globals */
static cyg_handle_t dsldiagd_thread_handle;
static char dsldiagd_stack[THREAD_DSLDIAGD_STACK_SIZE];
static cyg_thread dsldiagd_thread;
#else
#include "bcmnet.h"
#endif

#ifdef SUPPORT_PHY_DIAG_DRV
#define BcmAdslCtl_GetSkbFd   BcmDiagCtl_GetSkbFd
#endif

extern void XdslConnectionCheck(void);
extern int BcmDiagGetTcpSocket(void);
extern int  BcmAdslCtl_GetDiagsSocket(void);
extern void BcmAdslCtl_ProcessDiagsFrames(int isTcp);
extern int  BcmAdslCtl_GetGdbSocket(void);
extern int  BcmAdslCtl_GetGdbTcpSocket(void);
extern int  BcmAdslCtl_GetSkbFd(void);
extern void BcmAdslCtl_ProcessGdbFrames(void);
extern void BcmAdslCtl_ProcessGdbTcpFrames(void);
extern void BcmAdslCtl_ProcessSkbFrames(void);
#ifndef SUPPORT_PHY_DIAG_DRV
extern int  BcmAdslCtl_DiagdGetPendingSkbData(void);
#endif
extern int  BcmAdslCtl_DiagdSendPendingSkbData(void);

//#define EOC_MSG_RD_WR_TEST
#ifdef EOC_MSG_RD_WR_TEST
extern CmsRet xdslCtl_OpenEocIntf(unsigned char lineId, int eocMsgType, char *pIfName);
#include <fcntl.h>      /* open */
#include "bcmadsl.h"

#define XDSL_NSF_EOC_FILE_NAME			"xdslNsfEocMsg0"
#define XDSL_NSF_EOC_PROC_FILE_NAME	"/proc/xdslNsfEocMsg0"
#define EOC_BUF_SIZE					1020
unsigned char nsfEocBuf[EOC_BUF_SIZE];
SINT32 gNsfEocFd = -1;
CmsRet nsfEocIntfOpened = CMSRET_INTERNAL_ERROR;

int BcmAdslCtl_GetNsfEocSocket(void)
{
	if(CMSRET_INTERNAL_ERROR == nsfEocIntfOpened)
		nsfEocIntfOpened = xdslCtl_OpenEocIntf(0, BCM_XDSL_NSF_EOC_MSG, XDSL_NSF_EOC_FILE_NAME);
	else {
		if(-1 == gNsfEocFd) {
			gNsfEocFd = open(XDSL_NSF_EOC_PROC_FILE_NAME, O_RDWR);
		}
	}
	return gNsfEocFd;
}

void BcmAdslCtl_ProcessNsfEocFrames(void)
{
	int byteWrite, bytesRead = read(gNsfEocFd,(void*)nsfEocBuf, EOC_BUF_SIZE);
	if(0 != bytesRead) {
		byteWrite = write(gNsfEocFd,(void*)nsfEocBuf, bytesRead);
	}
}

#define XDSL_DATAGRAM_EOC_FILE_NAME		"xdslDatagramEocMsg0"
#define XDSL_DATAGRAM_EOC_PROC_FILE_NAME	"/proc/xdslDatagramEocMsg0"
#define EOC_BUF_SIZE					1020
unsigned char datagramEocBuf[EOC_BUF_SIZE];
SINT32 gDatagramEocFd = -1;
CmsRet datagramEocIntfOpened = CMSRET_INTERNAL_ERROR;

int BcmAdslCtl_GetDatagramEocSocket(void)
{
	if(CMSRET_INTERNAL_ERROR == datagramEocIntfOpened)
		datagramEocIntfOpened = xdslCtl_OpenEocIntf(0, BCM_XDSL_DATAGRAM_EOC_MSG, XDSL_DATAGRAM_EOC_FILE_NAME);
	else {
		if(-1 == gDatagramEocFd) {
			gDatagramEocFd = open(XDSL_DATAGRAM_EOC_PROC_FILE_NAME, O_RDWR);
		}
	}
	return gDatagramEocFd;
}

void BcmAdslCtl_ProcessDatagramEocFrames(void)
{
	int byteWrite, bytesRead = read(gDatagramEocFd,(void*)datagramEocBuf, EOC_BUF_SIZE);
	if(0 != bytesRead) {
		byteWrite = write(gDatagramEocFd,(void*)datagramEocBuf, bytesRead);
	}
}
#endif  /* EOC_MSG_RD_WR_TEST */

#include <errno.h>
#include <signal.h>

#define PID_FILE "/var/run/dsldiagd.pid"
#define PID_STR_SIZE 32

static int gPid_fd = -1;

static void cleanup_pid_file(void)
{
   if (gPid_fd >= 0) {
      close(gPid_fd);
      gPid_fd = -1;
   }
   unlink(PID_FILE);
}

/* * Priority = (Facility * 8) + Severity
 * Facility 1 (LOG_USER) + Severity 3 (LOG_ERR)  = <11>
 * Facility 1 (LOG_USER) + Severity 6 (LOG_INFO) = <14>
 */
#define MSG_SIGPIPE "<11>dsldiagd: CAUGHT FATAL SIGPIPE!\n"
#define MSG_SIGSEGV "<11>dsldiagd: CAUGHT FATAL SIGSEGV!\n"
#define MSG_UNKNOWN "<11>dsldiagd: CAUGHT UNKNOWN FATAL SIGNAL!\n"
#define MSG_GRACEFUL "<14>dsldiagd: Graceful shutdown via SIGTERM/SIGINT\n"

static void debug_fatal_signal_handler(int sig)
{
   int fd = open("/dev/kmsg", O_WRONLY);
   if (fd >= 0) {
      if (sig == SIGPIPE) {
         write(fd, MSG_SIGPIPE, sizeof(MSG_SIGPIPE) - 1);
      } else if (sig == SIGSEGV) {
         write(fd, MSG_SIGSEGV, sizeof(MSG_SIGSEGV) - 1);
      } else {
         write(fd, MSG_UNKNOWN, sizeof(MSG_UNKNOWN) - 1);
      }
      close(fd);
   }

   _exit(128 + sig); 
}

static void cleanup_signal_handler(int sig)
{
   int fd = open("/dev/kmsg", O_WRONLY);
   if (fd >= 0) {
      write(fd, MSG_GRACEFUL, sizeof(MSG_GRACEFUL) - 1);
      close(fd);
   }

   cleanup_pid_file();

   _exit(0);
}

static SINT32 check_single_instance(void)
{
   int fd;
   struct flock lock;
   char pid_str[PID_STR_SIZE];
   ssize_t bytes_read;

   fd = open(PID_FILE, O_CREAT | O_RDWR, 0644);
   if (fd < 0) {
      printf("Cannot open PID file %s: %s\n", PID_FILE, strerror(errno));
      return -1;
   }

   lock.l_type = F_WRLCK;
   lock.l_whence = SEEK_SET;
   lock.l_start = 0;
   lock.l_len = 0;

   if (fcntl(fd, F_SETLK, &lock) < 0) {
      if (errno == EACCES || errno == EAGAIN) {
         bytes_read = read(fd, pid_str, sizeof(pid_str) - 1);
         if (bytes_read > 0) {
            pid_str[bytes_read] = '\0';
            // Remove newline if present
            if (pid_str[bytes_read - 1] == '\n')
              pid_str[bytes_read - 1] = '\0';
            printf("Another instance is already running (PID: %s)\n", pid_str);
         } else {
            printf("Another instance is already running\n");
         }
         close(fd);
         return -1;
      }
      printf("Cannot lock PID file: %s\n", strerror(errno));
      close(fd);
      return -1;
   }

   gPid_fd = fd;
   return 0;
}

static SINT32 lock_pid_file(void)
{
   struct flock lock;
   int new_fd;

   // Close the inherited file descriptor
   if (gPid_fd >= 0) {
      close(gPid_fd);
      gPid_fd = -1;
   }

   // Reopen the file
   new_fd = open(PID_FILE, O_CREAT | O_RDWR, 0644);
   if (new_fd < 0) {
      printf("Cannot reopen PID file: %s\n", strerror(errno));
      return -1;
   }

   // Acquire lock with new file descriptor
   lock.l_type = F_WRLCK;
   lock.l_whence = SEEK_SET;
   lock.l_start = 0;
   lock.l_len = 0;

   // Use blocking lock which will wait for the parent process to release its lock before reacquiring it.
   if (fcntl(new_fd, F_SETLKW, &lock) < 0) {
      printf("Cannot acquire lock: %s\n", strerror(errno));
      close(new_fd);
      return -1;
   }

   gPid_fd = new_fd;

   return 0;
}

static void update_pid_file(void)
{
   char pid_str[PID_STR_SIZE];
   int result;

   if (gPid_fd >= 0) {
      result = ftruncate(gPid_fd, 0);
      if (result < 0)
         printf("WARNING: ftruncate failed: %s\n", strerror(errno));
      snprintf(pid_str, sizeof(pid_str), "%d\n", getpid());
      pid_str[sizeof(pid_str) - 1] = '\0';
      if (write(gPid_fd, pid_str, strlen(pid_str)) < 0)
         printf("WARNING: write to pid file failed: %s\n", strerror(errno));
      fsync(gPid_fd);
      printf("PID written: %s", pid_str);
   }
}

#ifdef ECOS
SINT32 dsldiagd_main( void * optArgs )
#else
SINT32 main(SINT32 argc __attribute__((unused)), char *argv[] __attribute__((unused)))
#endif
{
   SINT32 exitCode=0;
   SINT32 n, maxFd=0;
   fd_set readFdsMaster, readFds;
   fd_set errorFdsMaster, errorFds;
   UBOOL8 keepLooping=TRUE;
   int pid;
   struct timeval tv;
   SINT32 diagFd, diagFdTcp, gdbFd, gdbTcpFd, skbFd;
#ifdef EOC_MSG_RD_WR_TEST
   SINT32 nsfEocFd, datagramEocFd;
#endif

   if (check_single_instance() < 0)
      return -1;

   pid = fork();
   if (pid < 0)
   {
      printf("Can not fork dsldiagd! \n");
      cleanup_pid_file();
      return -1;
   }
   else if (pid > 0)
   {
      /* parent process */
      exit(0);
   }
   setsid();

   /* Lock pid file for the child process */
   if (lock_pid_file() < 0) {
      cleanup_pid_file();
      return -1;
   }

   /* Update PID file with child's PID */
   update_pid_file();

   /* Register cleanup */
   atexit(cleanup_pid_file);
   signal(SIGTERM, cleanup_signal_handler);
   signal(SIGINT, cleanup_signal_handler);

   signal(SIGPIPE, SIG_IGN);
   signal(SIGSEGV, debug_fatal_signal_handler);


   /* set up all the fd stuff for select */
   FD_ZERO(&readFdsMaster);
   FD_ZERO(&errorFdsMaster);

   tv.tv_sec = 0;
   tv.tv_usec = 500;
   
   while (keepLooping)
   {
      readFds = readFdsMaster;
      errorFds = errorFdsMaster;
      maxFd = 0;
#ifdef EOC_MSG_RD_WR_TEST
      if ((nsfEocFd = BcmAdslCtl_GetNsfEocSocket()) > -1) {
         FD_SET(nsfEocFd, &readFds);
         maxFd = (nsfEocFd > maxFd) ? nsfEocFd: maxFd;
      }
      if ((datagramEocFd = BcmAdslCtl_GetDatagramEocSocket()) > -1) {
         FD_SET(datagramEocFd, &readFds);
         maxFd = (datagramEocFd > maxFd) ? datagramEocFd: maxFd;
      }
#endif
      if ((diagFdTcp = BcmDiagGetTcpSocket()) > -1) {
         FD_SET(diagFdTcp, &readFds);
         maxFd = (diagFdTcp > maxFd) ? diagFdTcp: maxFd;
      }
      if ((diagFd = BcmAdslCtl_GetDiagsSocket()) > -1) {
         FD_SET(diagFd, &readFds);
         maxFd = (diagFd > maxFd) ? diagFd: maxFd;
      }
      if ((gdbFd = BcmAdslCtl_GetGdbSocket()) > -1) {
         FD_SET(gdbFd, &readFds);
         maxFd = (gdbFd > maxFd) ? gdbFd: maxFd;
      }
      if ((gdbTcpFd = BcmAdslCtl_GetGdbTcpSocket()) > -1) {
         FD_SET(gdbTcpFd, &readFds);
         maxFd = (gdbTcpFd > maxFd) ? gdbTcpFd: maxFd;
      }
      if ((skbFd = BcmAdslCtl_GetSkbFd()) > -1) {
         FD_SET(skbFd, &readFds);
         maxFd = (skbFd > maxFd) ? skbFd: maxFd;
      }

      if(0 != maxFd)
         n = select(maxFd+1, &readFds, NULL, &errorFds, &tv);
      else
         n = 0;

      if (n < 0)
      {
         /* interrupted by signal or something, continue */
         continue;
      }

      if ( 0 == n )
      {
         tv.tv_sec = 0;
         tv.tv_usec = 500;
         // Note: for TCP, this method also 'accept's a client's connection
         XdslConnectionCheck();
      }

#ifdef EOC_MSG_RD_WR_TEST
      if ((nsfEocFd > -1) && (FD_ISSET(nsfEocFd,&readFds)))
         BcmAdslCtl_ProcessNsfEocFrames();
      if ((datagramEocFd > -1) && (FD_ISSET(datagramEocFd,&readFds)))
         BcmAdslCtl_ProcessDatagramEocFrames();
#endif
      if ((diagFdTcp > -1) && (FD_ISSET(diagFdTcp,&readFds)))
         BcmAdslCtl_ProcessDiagsFrames(1);
      if ((diagFd > -1) && (FD_ISSET(diagFd,&readFds)))
         BcmAdslCtl_ProcessDiagsFrames(0);
      if ((gdbFd > -1) && (FD_ISSET(gdbFd,&readFds)))
         BcmAdslCtl_ProcessGdbFrames();
      if ((gdbTcpFd > -1) && (FD_ISSET(gdbTcpFd,&readFds)))
         BcmAdslCtl_ProcessGdbTcpFrames();
      if ((skbFd > -1) && (FD_ISSET(skbFd,&readFds)))
         BcmAdslCtl_ProcessSkbFrames();

   }

   return exitCode;
}

#ifdef ECOS
int dsldiagd_start(void *arg)
{
   /* priority, 0 being the highest, 31 being the lowest */

	cyg_thread_create(THREAD_DSLDIAGD_PRIORITY,
                     (cyg_thread_entry_t *)dsldiagd_main,
                     (cyg_addrword_t)arg,
                     THREAD_DSLDIAGD_NAME,
                     (void *)&dsldiagd_stack[0],
                     THREAD_DSLDIAGD_STACK_SIZE,
                     &dsldiagd_thread_handle,
                     &dsldiagd_thread);
	cyg_thread_resume(dsldiagd_thread_handle);
	/* Make sure param is copied */
	cyg_thread_delay(2);
   return 0;
}
#endif
