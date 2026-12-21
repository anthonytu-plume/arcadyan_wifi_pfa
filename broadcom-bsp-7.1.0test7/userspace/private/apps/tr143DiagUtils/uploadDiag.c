/***********************************************************************
 *
 *  Copyright (c) 2012-2013  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2013:proprietary:standard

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


#include <stdio.h>
#include <pthread.h>
#include <stdlib.h>
#include <strings.h>
#include <sys/time.h>
#include <signal.h>

#include "tr143_defs.h"
#include "cms_msg.h"
#include "genutil_bcmstdlib_s.h"


static void *conn_Fcn(void *data)
{
   int ret;
   connectionResult_t *connResult = (connectionResult_t *)data;

   ret = run_diagnostic(testParams_g, connResult);
   connResult->state = ret;
   return NULL;
}

static void print_usage(const char *prog_name)
{
   printf("Usage: %s [OPTIONS]\n", prog_name);
   printf("\n");
   printf("TR-143 Upload Diagnostics Tool\n");
   printf("\n");
   printf("Options:\n");
   printf("  -i <interface>     Network interface name (e.g., eth0)\n");
   printf("  -c <connections>   Number of concurrent connections (1-%d, -1 to disable per-connection result)\n", TR143_MAX_CONNECTION);
   printf("  -d <dscp>          DSCP value (0-63) for packet marking\n");
   printf("  -u <url>           Upload URL (HTTP or FTP format)\n");
   printf("  -l <length>        File length in bytes (for file-size based test)\n");
   printf("  -D <level>         Log level (3=ERR, 5=NOTICE, 7=DEBUG)\n");
   printf("  -N                 BDK mode\n");
   printf("  -m                 Enable CMS notification\n");
#ifdef BRCM_SPDTEST
   printf("  -H [s]             Enable offload mode (HW or SW with 's' option)\n");
#endif
   printf("  -T <duration>      Time-based test duration in seconds (0-999, 0=file-size based)\n");
   printf("  -I <interval>      Time-based measurement interval in seconds (0-999)\n");
   printf("  -O <offset>        Time-based measurement offset in seconds (0-255)\n");
   printf("  -h, -?             Show this help message\n");
   printf("\n");
   printf("Examples:\n");
   printf("  %s -u http://server/upload -i eth0 -l 1048576\n", prog_name);
   printf("  %s -u ftp://server/upload -c 4 -T 60\n", prog_name);
   printf("\n");
   printf("Note: For time-based test (-T > 0), -l option is ignored.\n");
   printf("      For file-size based test (-T = 0), -l option is required.\n");
   printf("\n");
}

int main (int argc, char *argv[])
{
   int ret, ch;
   int connections = -1;
   char *endptr = NULL;
   const char cleanUpCmd[1024] = "rm -f " TR143_UPLOAD_RESULT_FILE"*";
#ifdef BRCM_SPDTEST
   const char optstring[] = "i:c:d:u:l:D:T:I:O:NH::mh";
#else
   const char optstring[] = "i:c:d:u:l:D:T:I:O:Nmh";
#endif

   signal(SIGALRM, getIncrementalResult);
   signal(SIGUSR2, sigusr2Handler);

   diag_offload_mode = NO_OFFLOAD;
   tr143_result_fname=TR143_UPLOAD_RESULT_FILE;

   cmsLog_init(EID_UPLOAD_DIAG);

   if (system(cleanUpCmd) == -1) cmsLog_error("Failed to run cleanUpCmd");

   cmsLog_debug("upload diag start ......");

   memset(if_name, 0, sizeof(if_name));
   while ((ch = getopt(argc, argv, optstring)) != -1)
   {
      switch (ch) {
      case 'i':
         if ( optarg )
            strlcpy(if_name, optarg, sizeof(if_name));
         break;
      case 'c':
         if ( optarg )
            connections = atoi(optarg);
         break;
      case 'd':
         if ( optarg )
            dscp = atoi(optarg);
         break;
      case 'u':
         if ( optarg )
            url = optarg;
         break;
      case 'l':
         if ( optarg )
             testFileLength = strtoull(optarg, &endptr, 0);
         break;
      case 'D':
         if ( optarg )
            cmsLog_setLevel(atoi(optarg));
         break;
      case 'H':
         diag_offload_mode = HW_OFFLOAD_MODE;
         if ( optarg )
         {
            if ( optarg[0] == 's')
                diag_offload_mode = SW_OFFLOAD_MODE;
         }
         break;
      case 'N':
         isBdkMode = 1;
         break;
      case 'm':
         cmsNotify = 1;
         break;
      case 'T':
         if ( optarg )
            time_based_test_duration = atoi(optarg);
         break;
      case 'I':
         if ( optarg )
            time_based_test_measurement_interval = atoi(optarg);
         break;
      case 'O':
         if ( optarg )
            time_based_test_measurement_offset = atoi(optarg);
         break;
      case 'h':
         print_usage(argv[0]);
         return 0;
      case '?':
         if ( optarg )
            cmsLog_error("Unknown option: %c", optopt);
         cleanup_and_notify(Error_Other, EID_UPLOAD_DIAG);
         return -1;
      }
   }

   if (isBdkMode)
   {
      dstEid = EID_DIAG_SSK;
      ret = cmsMsg_initOnBus(EID_UPLOAD_DIAG, 0, DIAG_MSG_BUS, &msgHandle);
   }
   else
   {
      dstEid = EID_SSK;
      ret = cmsMsg_init(EID_UPLOAD_DIAG, &msgHandle);
   }
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not initialize CMS msg bus, ret=%d", ret);
      cleanup_and_notify(Error_InitConnectionFailed, EID_UPLOAD_DIAG);
      exit(-1);
   }

   ret = setupconfig();
   if (ret < 0)
   {
      cmsLog_error("setup config error");
      if (ret == TR143_RESOLVE_HOSTNAME_ERROR)
         cleanup_and_notify(Error_CannotResolveHostName, EID_UPLOAD_DIAG);
      else
         cleanup_and_notify(Error_InitConnectionFailed, EID_UPLOAD_DIAG);
      return 0;
   }

   if (strcasecmp(proto, "http") == 0)
   {
       testParams_g.type = HTTP_TEST;
   }
   else if (strcasecmp(proto, "ftp") == 0)
   {
       testParams_g.type = FTP_TEST;
   }
   else
   {
      cmsLog_error("unsupported protocol: %s", proto);
      cleanup_and_notify(Error_Other, EID_UPLOAD_DIAG);
      return 0;
   }
   testParams_g.direction = UPLOAD_TEST;

   if (connections > TR143_MAX_CONNECTION)
   {
      cleanup_and_notify(Error_InitConnectionFailed, EID_UPLOAD_DIAG);
   }
   else if (connections == -1)  // disable per-connection result
   {
      ret = run_diagnostic(testParams_g, 0);
      cleanup_and_notify(ret, EID_UPLOAD_DIAG);
   }
   else
   {
      int i;
      pthread_t connThreads[TR143_MAX_CONNECTION];
      connectionResult_t perConnectionResults[TR143_MAX_CONNECTION] = {{0}};
      connectionResult_t diagResult = {0};

      for (i = 0 ; i < connections ; i++)
      {
         // create thread for each connection test
         memset(&perConnectionResults[i], 0, sizeof(connectionResult_t));
         perConnectionResults[i].index = i;
         if (pthread_create(&connThreads[i], NULL, conn_Fcn, (void *)&perConnectionResults[i]) != 0)
            continue;
      }

      sleep(1);

      // wait for every connection test exit
      for (i = 0 ; i < connections ; i++)
         pthread_join(connThreads[i], NULL);

      // Record per connection result
      for (i = 0 ; i < connections; i++)
      {
         // create perConnectionResult instance
         add_connection_result(&perConnectionResults[i], i);

         cmsLog_debug("Result of Connection[%d]:\n\tTestBytes:%8llu\n\tRxBytesBeging:%8llu\n\tRxBytesEnd:%8llu\n\tTxBytesBegin:%8llu\n\tTxBytesEnd:%8llu", i, 
                               perConnectionResults[i].TestBytes, perConnectionResults[i].TotalBytesReceivedBegin, perConnectionResults[i].TotalBytesReceivedEnd,
                               perConnectionResults[i].TotalBytesSentBegin, perConnectionResults[i].TotalBytesSentEnd);

         // calculate rx/tx statistics per connection for offload modes.
         if (diag_offload_mode != NO_OFFLOAD)
         {
            diagstats.TotalBytesReceived += (perConnectionResults[i].TotalBytesReceivedEnd - perConnectionResults[i].TotalBytesReceivedBegin);
            diagstats.TotalBytesSent += (perConnectionResults[i].TotalBytesSentEnd - perConnectionResults[i].TotalBytesSentBegin);
         }

         if (i == 0)
         {
            memcpy(&diagResult, &perConnectionResults[0], sizeof(connectionResult_t));
            continue;
         }

         // find the earliest ROMTime
         if (compare_timestamp(diagResult.ROMTime, perConnectionResults[i].ROMTime) > 0)
            diagResult.ROMTime = perConnectionResults[i].ROMTime;

         // find the earliest BOMTime and IP layer statistics
         if (compare_timestamp(diagResult.BOMTime, perConnectionResults[i].BOMTime) > 0)
         {
            diagResult.BOMTime = perConnectionResults[i].BOMTime;
            diagResult.TotalBytesReceivedBegin = perConnectionResults[i].TotalBytesReceivedBegin;
            diagResult.TotalBytesSentBegin = perConnectionResults[i].TotalBytesSentBegin;
         }

         // find the latest EOMTime and IP layer statistics
         if (compare_timestamp(diagResult.EOMTime, perConnectionResults[i].EOMTime) < 0)
         {
            diagResult.EOMTime = perConnectionResults[i].EOMTime;
            diagResult.TotalBytesReceivedEnd = perConnectionResults[i].TotalBytesReceivedEnd;
            diagResult.TotalBytesSentEnd = perConnectionResults[i].TotalBytesSentEnd;
         }

         // find the latest TCPOpenRequestTime
         if (compare_timestamp(diagResult.TCPOpenRequestTime, perConnectionResults[i].TCPOpenRequestTime) < 0)
            diagResult.TCPOpenRequestTime = perConnectionResults[i].TCPOpenRequestTime;

         // find the latest TCPOpenResponseTime
         if (compare_timestamp(diagResult.TCPOpenResponseTime, perConnectionResults[i].TCPOpenResponseTime) < 0)
            diagResult.TCPOpenResponseTime = perConnectionResults[i].TCPOpenResponseTime;

         diagResult.TestBytes += perConnectionResults[i].TestBytes;
      }

      // fill up UploadDiagnostics
      cmsTms_getXSIDateTimeMicroseconds(diagResult.TCPOpenRequestTime.tv_sec,
                                        diagResult.TCPOpenRequestTime.tv_usec,
                                        diagstats.TCPOpenRequestTime,
                                        sizeof(diagstats.TCPOpenRequestTime));
      cmsTms_getXSIDateTimeMicroseconds(diagResult.TCPOpenResponseTime.tv_sec,
                                        diagResult.TCPOpenResponseTime.tv_usec,
                                        diagstats.TCPOpenResponseTime,
                                        sizeof(diagstats.TCPOpenResponseTime));
      cmsTms_getXSIDateTimeMicroseconds(diagResult.ROMTime.tv_sec,
                                        diagResult.ROMTime.tv_usec,
                                        diagstats.ROMTime,
                                        sizeof(diagstats.ROMTime));
      cmsTms_getXSIDateTimeMicroseconds(diagResult.BOMTime.tv_sec,
                                        diagResult.BOMTime.tv_usec,
                                        diagstats.BOMTime,
                                        sizeof(diagstats.BOMTime));
      cmsTms_getXSIDateTimeMicroseconds(diagResult.EOMTime.tv_sec,
                                        diagResult.EOMTime.tv_usec,
                                        diagstats.EOMTime,
                                        sizeof(diagstats.EOMTime));
      diagstats.TestBytes = diagResult.TestBytes;

      // Calculate the total rx/tx bytes counter for no offload mode
      if (diag_offload_mode == NO_OFFLOAD)
      {
         diagstats.TotalBytesReceived = diagResult.TotalBytesReceivedEnd - diagResult.TotalBytesReceivedBegin;
         diagstats.TotalBytesSent = diagResult.TotalBytesSentEnd - diagResult.TotalBytesSentBegin;
      }

      cleanup_and_notify(diagResult.state, EID_UPLOAD_DIAG);
   }
   return 0;
}



