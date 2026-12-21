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
#include <sys/time.h>
#include <unistd.h>
#include <inttypes.h>

#include "tr143_defs.h"
#include "tr143_private.h"
#include "genutil_bcmstdlib_s.h"
#ifdef BRCM_SPDTEST
#include "spdt_api.h"
#endif

extern struct timeval incremental_startTime;
extern bool forceStop;

static int ftpcmd(char *s1, char *s2, int sfd, FILE *fp, char *buf, int bufLen)
{
   fd_set fdset;
   struct timeval tm;
   int ret;

   cmsLog_debug("ftpcmd:buflen=%d", bufLen);

   if (s1)
   {
      if (!s2) s2="";
      fprintf(fp, "%s%s\r\n", s1, s2);
      fflush(fp);
   }

   FD_ZERO(&fdset);
   FD_SET(sfd, &fdset);
   tm.tv_sec = TR143_SESSION_TIMEOUT;
   tm.tv_usec = 0;

   ret = select(sfd + 1, &fdset, NULL, NULL, &tm);
   if ( ret <= 0 || !FD_ISSET(sfd, &fdset))
   {
       cmsLog_error("select time out");
       return -1;
   }

   do
   {
      if (fgets(buf, bufLen - 2, fp) == NULL)
      {
         cmsLog_error("fgets error");
         return -1;
      }

      cmsLog_debug("fgets:%s", buf);
   } while (!isdigit(buf[0]) || buf[3] != ' ');

   return atoi(buf);
}

static void set_sockaddr_port(struct sockaddr_storage *ss, uint16_t port)
{
   if (ss->ss_family == AF_INET6)
      ((struct sockaddr_in6 *)ss)->sin6_port = htons(port);
   else
      ((struct sockaddr_in *)ss)->sin_port = htons(port);
}

static int parse_epsv_port(const char *buf, uint16_t *port)
{
   const char *start;
   char *end;
   char delim;
   long val;

   if (!buf || !port)
      return -1;

   start = strchr(buf, '(');
   if (!start)
      return -1;

   start++;
   while (*start == ' ')
      start++;

   delim = *start;
   if (delim < 33 || delim > 126)
      return -1;

   if (*(start + 1) != delim || *(start + 2) != delim)
      return -1;

   start += 3;
   val = strtol(start, &end, 10);
   if (end == start || *end != delim || val <= 0 || val > 65535)
      return -1;

   *port = (uint16_t)val;
   return 0;
}

static int ftp_passive(int sfd, FILE *sfp, char *buf, int bufLen, uint16_t *port)
{
   if (server_addr.ss_family == AF_INET6)
   {
      if (ftpcmd("EPSV", NULL, sfd, sfp, buf, bufLen) != 229)
      {
         cmsLog_error("EPSV error");
         return -1;
      }
      if (parse_epsv_port(buf, port) != 0)
      {
         cmsLog_error("parse EPSV port error: %s", buf);
         return -1;
      }
   }
   else
   {
      int ret = ftpcmd("PASV", NULL, sfd, sfp, buf, bufLen);

      if (ret == 227)
      {
         char *s;
         int p;

         s = strrchr(buf, ',');
         if (s == NULL)
         {
            cmsLog_error("PASV parse error");
            return -1;
         }
         *s = 0;
         p = atoi(s + 1);
         s = strrchr(buf, ',');
         if (s == NULL)
         {
            cmsLog_error("PASV parse error");
            return -1;
         }
         p += atoi(s + 1) * 256;
         *port = (uint16_t)p;
      }
      else if (ftpcmd("EPSV", NULL, sfd, sfp, buf, bufLen) == 229)
      {
         if (parse_epsv_port(buf, port) != 0)
         {
            cmsLog_error("parse EPSV port error: %s", buf);
            return -1;
         }
      }
      else
      {
         cmsLog_error("PASV error");
         return -1;
      }
   }
   return 0;
}

#ifdef BRCM_SPDTEST
int spdt_ftpUploadDiag(testParams_t *testParams, connectionResult_t *connResult)
{
   struct sockaddr_storage addr = {};
   spdt_conn_params_t params = {};
   FILE *sfp = NULL;
   int sfd;
   char buf[16384];
   char *filename;
   char connUri[BUFLEN_256] = {};
   char connFilename[BUFLEN_256] = {0};
   int errCode = Complete;
   uint8_t stream_idx = 0;
   uint16_t port = 0;
   unsigned long long fileLength = testFileLength;
   spdt_tx_params_t tx_params = {};
   spdt_stat_t spd_stat = {};
   tcp_spdt_rep_t *spd_report;

   cmsLog_notice("\nFTP upload with %s offloading enabled:\n", diag_offload_mode ? "HW" : "SW");

   if (tcpspeedtest_setup(SPDT_FTP, &stream_idx))
   {
      cmsLog_error("TCPSPEEDTEST init error");
      return Error_InitConnectionFailed;
   }

   // make a copy for re-entries
   strlcpy(connUri, uri, sizeof(connUri));

   if (server_port == 0) server_port = 21;

   memcpy(&addr, &server_addr, sizeof(server_addr));
   set_sockaddr_port(&addr, server_port);
   gettimeofday(&connResult->TCPOpenRequestTime, NULL);
   sfd = open_conn_socket(&addr, connResult->ipAddr,sizeof(connResult->ipAddr));
   gettimeofday(&connResult->TCPOpenResponseTime, NULL);
   if (sfd <= 0 || ((sfp = fdopen(sfd, "r+")) == NULL))
   {
      cmsLog_error("[%d]Initialize connection failed", connResult->index);
      return Error_InitConnectionFailed;
   }

   if (ftpcmd(NULL, NULL, sfd, sfp, buf, sizeof(buf)) != 220)
   {
      cmsLog_error("server ready error");
      errCode = Error_InitConnectionFailed;
      goto errOut2;
   }

   switch(ftpcmd("USER ", "anonymous", sfd, sfp, buf, sizeof(buf))) {
   case 230:
      break;
   case 331:
      if (ftpcmd("PASS ", "anonymous", sfd, sfp, buf, sizeof(buf)) == 230) break;
      cmsLog_error("auth-pass error");
      errCode = Error_LoginFailed;
      goto errOut2;
   default:
      cmsLog_error("auth-user error");
      errCode = Error_PasswordRequestFailed;
      goto errOut2;
   }

   if (ftpcmd("TYPE I", NULL, sfd, sfp, buf, sizeof(buf)) != 200)
   {
      cmsLog_error("transfer mode error");
      errCode = Error_NoTransferMode;
      goto errOut2;
   }

   if (ftp_passive(sfd, sfp, buf, sizeof(buf), &port) != 0)
   {
      errCode = Error_NoPASV;
      goto errOut2;
   }
   set_sockaddr_port(&addr, port);
   memcpy(&params.server_addr, &addr, sizeof(params.server_addr));
   params.tos = dscp << 2;
   params.force_swoffl_mode = (diag_offload_mode == SW_OFFLOAD_MODE) ? 1 : 0;

   if (spdt_connect(stream_idx, SPDT_DIR_TX, &params))
   {
      cmsLog_error("[%u]open data socket error", stream_idx);
      errCode = Error_NoResponse;
      goto errOut2;
   }

   if ((filename = strrchr(connUri, '/')) != NULL)
   {
      *filename = '\0';
      filename++;
      if (connUri[0] != '\0' && ftpcmd("CWD ", connUri, sfd, sfp, buf, sizeof(buf)) != 250) 
      {
         cmsLog_error("CWD to %s error", connUri);
         errCode = Error_NoCWD;
         goto errOut1;
      }
   }
   else
      filename = connUri;

   // Note: when test with multiple thread, the same filename would cause upload 
   // rejected or blocked by server. In such cases, we add postfix with filename
   if (connResult->index != -1)
   {
      int ret = snprintf(connFilename, sizeof(connFilename), "%s_%d", filename, connResult->index);
      if (ret >= sizeof(connFilename))
      {
         fprintf(stderr, "Warning: connFilename was truncated.\n");
         goto errOut1;
      }
   }
   else
      strlcpy(connFilename, filename, sizeof(connFilename));

   connResult->TotalBytesReceivedBegin = connResult->TotalBytesSentBegin = 0;
   gettimeofday(&connResult->ROMTime, NULL);
   if (ftpcmd("STOR ", connFilename, sfd, sfp, buf, sizeof(buf)) > 150)
   {
      cmsLog_error("STOR error");
      errCode = Error_NoSTOR;
      goto errOut1;
   }

   cmsLog_debug("start transmision");

   tx_params.proto.tcp.size = fileLength;
   if (spdt_send_start(stream_idx, &tx_params))
   {
      cmsLog_error("[%u]upload error", stream_idx);
      errCode = Error_TransferFailed;
      goto errOut1;
   }

   gettimeofday(&connResult->BOMTime, NULL);

   if (spdt_stats_get(stream_idx, SPDT_STATS_GET_BLOCKING_END_OF_TEST, &spd_stat))
   {
      cmsLog_error("[%u]FTP Speed report error", stream_idx);
      errCode = Error_TransferFailed;
      goto errOut1;
   }
   spd_report = &(spd_stat.proto_ext.tcp_speed_rep);

   if (TCPSPDTEST_GENL_CMD_STATUS_OK == spd_report->status || TCPSPDTEST_GENL_CMD_STATUS_INTERRUPTED == spd_report->status ||
         TCPSPDTEST_GENL_CMD_STATUS_ERR == spd_report->status)
   {
      connResult->TestBytes = spd_report->num_bytes;
      connResult->TotalBytesSentEnd = spd_report->num_bytes;
      connResult->TotalBytesReceivedEnd = 0;
      connResult->BOMTime.tv_sec = spd_report->msg.tr143_ts[SPDT_TR143_TS_REPORT_BOM_TIME].tv_sec;
      connResult->BOMTime.tv_usec = spd_report->msg.tr143_ts[SPDT_TR143_TS_REPORT_BOM_TIME].tv_usec;
      connResult->EOMTime.tv_sec = spd_report->msg.tr143_ts[SPDT_TR143_TS_REPORT_EOM_TIME].tv_sec;
      connResult->EOMTime.tv_usec = spd_report->msg.tr143_ts[SPDT_TR143_TS_REPORT_EOM_TIME].tv_usec;

      if (TCPSPDTEST_GENL_CMD_STATUS_ERR == spd_report->status)
            errCode = Error_TransferFailed;

      cmsLog_notice("[%u]Upload completed %s with %" PRIu64 " bytes at %u ms GoodPut=%d Mbps", stream_idx,
         TCPSPDTEST_GENL_CMD_STATUS_OK == spd_report->status ? "OK" : "BAD", spd_report->num_bytes,
         spd_report->time_ms, spd_report->rate);
   }

   cmsLog_debug("[%u]end transmision", stream_idx);

   spdt_disconnect(stream_idx);
   sleep(1);
   if (ftpcmd(NULL, NULL, sfd, sfp, buf, sizeof(buf)) != 226)
   {
      cmsLog_error("read file send ok error");
      errCode = Error_TransferFailed;
   }

   ftpcmd("QUIT", NULL, sfd, sfp, buf, sizeof(buf));

   goto errOut2;

errOut1:
   spdt_disconnect(stream_idx);
errOut2:
   spdt_uninit(stream_idx);
   g_stream_active[stream_idx] = 0;

   if (sfp)
      fclose(sfp);
   else if (-1 != sfd)
      close(sfd);

   cmsLog_debug("[%u]return errCode:%d", stream_idx, errCode);
   return errCode;
}

int spdt_ftpDownloadDiag(testParams_t *testParams, connectionResult_t *connResult)
{
   struct sockaddr_storage addr = {};
   spdt_conn_params_t params = {};
   FILE *sfp = NULL;
   int sfd;
   char *filename, buf[16384];
   uint64_t filesize;
   int size_code = 0;
   int errCode = Complete;
   uint8_t stream_idx = 0;
   uint16_t port = 0;
   spdt_rx_params_t rx_params = {};
   spdt_stat_t spd_stat = {};
   tcp_spdt_rep_t *spd_report;

   cmsLog_notice("\nFTP download with %s offloading enabled:\n", diag_offload_mode ? "HW" : "SW");

   if (tcpspeedtest_setup(SPDT_FTP, &stream_idx))
   {
      cmsLog_error("TCPSPEEDTEST init error");
      return Error_InitConnectionFailed;
   }

   if (server_port == 0) server_port = 21;
   filename = (uri[0] == '/') ? &uri[1] : uri;

   memcpy(&addr, &server_addr, sizeof(server_addr));
   set_sockaddr_port(&addr, server_port);
   gettimeofday(&connResult->TCPOpenRequestTime, NULL);
   sfd = open_conn_socket(&addr, connResult->ipAddr,sizeof(connResult->ipAddr));
   gettimeofday(&connResult->TCPOpenResponseTime, NULL);
   if (sfd <= 0 || ((sfp = fdopen(sfd, "r+")) == NULL)) 
   {
      cmsLog_error("[%d]Initialize connection failed", connResult->index);
      errCode = Error_InitConnectionFailed;
      goto errOut2;
   }

   if (ftpcmd(NULL, NULL, sfd, sfp, buf, sizeof(buf)) != 220)
   {
      cmsLog_error("server ready error");
      errCode = Error_InitConnectionFailed;
      goto errOut2;
   }

   switch(ftpcmd("USER ", "anonymous", sfd, sfp, buf, sizeof(buf))) {
   case 230:
      break;
   case 331:
      if (ftpcmd("PASS ", "anonymous", sfd, sfp, buf, sizeof(buf)) == 230) break;
      cmsLog_error("auth-pass error");
      errCode = Error_LoginFailed;
      goto errOut2;
   default:
      cmsLog_error("auth-user error");
      errCode = Error_PasswordRequestFailed;
      goto errOut2;
   }

   if (ftpcmd("TYPE I", NULL, sfd, sfp, buf, sizeof(buf)) != 200)
   {
      cmsLog_error("transfer mode error");
      errCode = Error_NoTransferMode;
      goto errOut2;
   }

   size_code = ftpcmd("SIZE ", filename, sfd, sfp, buf, sizeof(buf));
   if (size_code != 213)
   {
      if (size_code <= 0)
      {
         cmsLog_error("SIZE command failed: no response (%d)", size_code);
         errCode = Error_NoResponse;
      }
      else
      {
         cmsLog_error("SIZE command failed with response: %d (%s)", size_code, buf);
         errCode = Error_Other;
      }
      goto errOut2;
   }
   if (safe_strtoull(buf + 4, &filesize))
   {
      cmsLog_error("SIZE parse error: %s", buf);
      errCode = Error_IncorrectSize;
      goto errOut2;
   }

   if (ftp_passive(sfd, sfp, buf, sizeof(buf), &port) != 0)
   {
      errCode = Error_NoPASV;
      goto errOut2;
   }
   set_sockaddr_port(&addr, port);
   memcpy(&params.server_addr, &addr, sizeof(params.server_addr));
   params.tos = dscp << 2;
   params.force_swoffl_mode = (diag_offload_mode == SW_OFFLOAD_MODE) ? 1 : 0;

   if (spdt_connect(stream_idx, SPDT_DIR_RX, &params))
   {
      cmsLog_error("[%u]open data socket error", stream_idx);
      errCode = Error_NoResponse;
      goto errOut2;
   }

   connResult->TotalBytesReceivedBegin = connResult->TotalBytesSentBegin = 0;

   rx_params.proto.tcp.size = filesize;
   rx_params.proto.tcp.file_name = "";
   if (spdt_recv_start(stream_idx, &rx_params))
   {
      cmsLog_error("[%u]download error", stream_idx);
      errCode = Error_TransferFailed;
      goto errOut1;
   }

   gettimeofday(&connResult->ROMTime, NULL);
   if (ftpcmd("RETR ", filename, sfd, sfp, buf, sizeof(buf)) > 150)
   {
      cmsLog_error("RETR error");
      errCode = Error_Timeout;
      goto errOut1;
   }

   cmsLog_debug("RETR sent");

   cmsLog_debug("[%u]start data transfer", stream_idx);

   if (spdt_stats_get(stream_idx, SPDT_STATS_GET_BLOCKING_END_OF_TEST, &spd_stat))
   {
      cmsLog_error("[%u]FTP Speed report error", stream_idx);
      errCode = Error_TransferFailed;
      goto errOut1;

   }
   spd_report = &(spd_stat.proto_ext.tcp_speed_rep);

   if (TCPSPDTEST_GENL_CMD_STATUS_OK == spd_report->status || TCPSPDTEST_GENL_CMD_STATUS_INTERRUPTED == spd_report->status ||
         TCPSPDTEST_GENL_CMD_STATUS_ERR == spd_report->status)
   {
      connResult->TestBytes = spd_report->num_bytes;
      connResult->TotalBytesReceivedEnd = spd_report->num_bytes;
      connResult->TotalBytesSentEnd = 0;
      connResult->BOMTime.tv_sec = spd_report->msg.tr143_ts[SPDT_TR143_TS_REPORT_BOM_TIME].tv_sec;
      connResult->BOMTime.tv_usec = spd_report->msg.tr143_ts[SPDT_TR143_TS_REPORT_BOM_TIME].tv_usec;
      connResult->EOMTime.tv_sec = spd_report->msg.tr143_ts[SPDT_TR143_TS_REPORT_EOM_TIME].tv_sec;
      connResult->EOMTime.tv_usec = spd_report->msg.tr143_ts[SPDT_TR143_TS_REPORT_EOM_TIME].tv_usec;

      if (TCPSPDTEST_GENL_CMD_STATUS_ERR == spd_report->status)
            errCode = Error_TransferFailed;

      cmsLog_notice("[%u]Download completed %s with %" PRIu64 " bytes at %u ms GoodPut=%d Mbps", stream_idx,
         TCPSPDTEST_GENL_CMD_STATUS_OK == spd_report->status ? "OK" : "BAD", spd_report->num_bytes,
         spd_report->time_ms, spd_report->rate);
   }

   cmsLog_debug("[%u]end data transfer", stream_idx);

   if (ftpcmd(NULL, NULL, sfd, sfp, buf, sizeof(buf)) != 226)
   {
      cmsLog_error("read file send ok error");
   }

   ftpcmd("QUIT", NULL, sfd, sfp, buf, sizeof(buf));

errOut1:
   spdt_disconnect(stream_idx);

errOut2:
   spdt_uninit(stream_idx);
   g_stream_active[stream_idx] = 0;
   
   if (sfp)
      fclose(sfp);
   else if (sfd != -1)
      close(sfd);

   cmsLog_debug("[%u]return errCode:%d", stream_idx, errCode);
   return errCode;
}
#endif //#ifdef BRCM_SPDTEST

int default_ftpUploadDiag(testParams_t *testParams __attribute__((unused)), connectionResult_t *connResult)
{
   struct sockaddr_storage addr = {};
   FILE *sfp;
   int sfd, dfd;
   /* The coverity set default stack size to 1KB, it is configurable.
    * To avoid error when user doesn't specific it, just ingore the error here.*/
   /* coverity[stack_use_local_overflow] */
   char buf[16384];
   char *filename;
   char connUri[BUFLEN_256] = {0};
   char connFilename[BUFLEN_256] = {0};
   int errCode = Complete;
   uint16_t port = 0;
   unsigned long long fileLength = testFileLength;

   cmsLog_notice("\nFTP upload without offloading:\n");

   // make a copy for re-entries
   strlcpy(connUri, uri, sizeof(connUri));

   if (server_port == 0) server_port = 21;

   memcpy(&addr, &server_addr, sizeof(server_addr));
   set_sockaddr_port(&addr, server_port);
   gettimeofday(&connResult->TCPOpenRequestTime, NULL);
   sfd = open_conn_socket(&addr, connResult->ipAddr,sizeof(connResult->ipAddr));
   gettimeofday(&connResult->TCPOpenResponseTime, NULL);
   if (sfd <= 0 || ((sfp = fdopen(sfd, "r+")) == NULL))
   {
      cmsLog_error("[%d]Initialize connection failed", connResult->index);
      if (sfd > 0) close(sfd);
      return Error_InitConnectionFailed;
   }

   if (ftpcmd(NULL, NULL, sfd, sfp, buf, sizeof(buf)) != 220)
   {
      cmsLog_error("server ready error");
      errCode = Error_NoRouteToHost;
      goto errOut2;
   }

   switch(ftpcmd("USER ", "anonymous", sfd, sfp, buf, sizeof(buf))) {
   case 230:
      break;
   case 331:
      if (ftpcmd("PASS ", "anonymous", sfd, sfp, buf, sizeof(buf)) == 230) break;
      cmsLog_error("auth-pass error");
      errCode = Error_LoginFailed;
      goto errOut2;
   default:
      cmsLog_error("auth-user error");
      errCode = Error_PasswordRequestFailed;
      goto errOut2;
   }

   if (ftpcmd("TYPE I", NULL, sfd, sfp, buf, sizeof(buf)) != 200)
   {
      cmsLog_error("transfer mode error");
      errCode = Error_NoTransferMode;
      goto errOut2;
   }

   if (ftp_passive(sfd, sfp, buf, sizeof(buf), &port) != 0)
   {
      errCode = Error_NoPASV;
      goto errOut2;
   }
   set_sockaddr_port(&addr, port);

   dfd = open_conn_socket(&addr, NULL, 0);
   if (dfd <= 0)
   {
      cmsLog_error("[%d]open data socket error", connResult->index);
      errCode = Error_NoResponse;
      goto errOut2;
   }

   if ((filename = strrchr(connUri, '/')) != NULL)
   {
      *filename = '\0';
      filename++;
      if (connUri[0] != '\0' && ftpcmd("CWD ", connUri, sfd, sfp, buf, sizeof(buf)) != 250) 
      {
         cmsLog_error("CWD to %s error", connUri);
         errCode = Error_NoCWD;
         goto errOut1;
      }
   }
   else
      filename = connUri;

   strlcpy(connFilename, filename ,sizeof(connFilename));

   gettimeofday(&connResult->ROMTime, NULL);
   if (ftpcmd("STOR ", connFilename, sfd, sfp, buf, sizeof(buf)) > 150)
   {
      cmsLog_error("STOR error");
      errCode = Error_NoSTOR;
      goto errOut1;
   }


   if (create_diagfile())
   {
      errCode = Error_Internal;
      close(dfd);
      goto errOut2;
   }

   cmsLog_notice("start transmision at %s", if_name);

   get_if_stats(&connResult->TotalBytesReceivedBegin, &connResult->TotalBytesSentBegin, &connResult->TotalPacketsReceivedBegin, &connResult->TotalPacketsSentBegin);

   gettimeofday(&connResult->BOMTime, NULL);

   incremental_startTime = connResult->BOMTime;
   // Set alarm for incremental result collection if measurement interval is configured
   if (time_based_test_measurement_interval > 0)
   {
      alarm(time_based_test_measurement_interval);
   }

   /* Use time-based or file-size based sending */
   if (time_based_test_duration > 0)
   {
      unsigned long long sentBytes = 0;
      if (send_diagfile_timebased(dfd, &sentBytes) < 0)
      {
         cmsLog_error("send file (time-based) failed");
         errCode = Error_TransferFailed;
         delete_diagfile();
         goto errOut1;
      }
      connResult->TestBytes += sentBytes;
   }
   else
   {
      if (send_diagfile(dfd, &fileLength) < 0)
      {
         cmsLog_error("send file failed");
         errCode = Error_TransferFailed;
         delete_diagfile();
         goto errOut1;
      }

      if (forceStop && fileLength)
      {
         // if user stops upload, calculate total uploaded length
         fileLength = testFileLength - fileLength;
         connResult->TestBytes += fileLength;
      }
      else
      {
         connResult->TestBytes += testFileLength;
      }
   }

   connResult->forceStop = forceStop;
   gettimeofday(&connResult->EOMTime, NULL);

   cmsLog_notice("end transmision\n");
   delete_diagfile();
   close(dfd);

   sleep(1); // wait a second and let driver update counters into net device
   get_if_stats(&connResult->TotalBytesReceivedEnd, &connResult->TotalBytesSentEnd, &connResult->TotalPacketsReceivedEnd, &connResult->TotalPacketsSentEnd);

   cmsLog_debug("before uploading RxBytes:%" PRIu64 ", TxBytes:%" PRIu64 ", RxPackets:%" PRIu64 ", TxPackets:%" PRIu64, connResult->TotalBytesReceivedBegin, connResult->TotalBytesSentBegin,
                                                                         connResult->TotalPacketsReceivedBegin, connResult->TotalPacketsSentBegin);

   cmsLog_debug("finish uploading RxBytes:%" PRIu64 ", TxBytes:%" PRIu64 ", RxPackets:%" PRIu64 ", TxPackets:%" PRIu64, connResult->TotalBytesReceivedEnd, connResult->TotalBytesSentEnd,
                                                                         connResult->TotalPacketsReceivedEnd, connResult->TotalPacketsSentEnd);

   cmsLog_debug("[DIFF]RxBytes:%" PRId64 " TxBytes:%" PRId64 " RxPackets:%" PRId64 " TxPackets:%" PRId64,
                connResult->TotalBytesReceivedEnd - connResult->TotalBytesReceivedBegin,
                connResult->TotalBytesSentEnd - connResult->TotalBytesSentBegin,
                connResult->TotalPacketsReceivedEnd - connResult->TotalPacketsReceivedBegin,
                connResult->TotalPacketsSentEnd - connResult->TotalPacketsSentBegin);

   generate_report(connResult, 1);

   if (ftpcmd(NULL, NULL, sfd, sfp, buf, sizeof(buf)) != 226)
   {
      cmsLog_error("read file send ok error");
      errCode = Error_TransferFailed;
   }

   ftpcmd("QUIT", NULL, sfd, sfp, buf, sizeof(buf));
   goto errOut2;

errOut1:
   close(dfd);
errOut2:
   fclose(sfp);
   cmsLog_debug("return errCode:%d", errCode);
   return errCode;
}

int default_ftpDownloadDiag(testParams_t *testParams, connectionResult_t *connResult)
{
   struct sockaddr_storage addr = {};
   FILE *sfp;
   int sfd, dfd;
   /* coverity[stack_use_local_overflow] */
   char *filename, buf[16384];
   uint64_t filesize;
   int size_code = 0;
   int n, errCode = Complete;
   uint16_t port = 0;
   int firstRead = 1;
   uint64_t buflen = sizeof(buf);
   void *bufptr = buf;

   cmsLog_notice("\nFTP download without offloading:\n");

   if (server_port == 0) server_port = 21;
   filename =  (uri[0] == '/') ? &uri[1] : uri;

   memcpy(&addr, &server_addr, sizeof(server_addr));
   set_sockaddr_port(&addr, server_port);
   gettimeofday(&connResult->TCPOpenRequestTime, NULL);
   sfd = open_conn_socket(&addr, connResult->ipAddr,sizeof(connResult->ipAddr));
   gettimeofday(&connResult->TCPOpenResponseTime, NULL);
   if (sfd <= 0 || ((sfp = fdopen(sfd, "r+")) == NULL))
   {
      cmsLog_error("[%d]Initialize connection failed", connResult->index);
      if (sfd > 0) close(sfd);
      return Error_InitConnectionFailed;
   }

   if (ftpcmd(NULL, NULL, sfd, sfp, buf, sizeof(buf)) != 220)
   {
      cmsLog_error("server ready error");
      errCode = Error_NoRouteToHost;
      goto errOut2;
   }

   switch(ftpcmd("USER ", "anonymous", sfd, sfp, buf, sizeof(buf))) {
   case 230:
      break;
   case 331:
      if (ftpcmd("PASS ", "anonymous", sfd, sfp, buf, sizeof(buf)) == 230) break;
      cmsLog_error("auth-pass error");
      errCode = Error_LoginFailed;
      goto errOut2;
   default:
      cmsLog_error("auth-user error");
      errCode = Error_PasswordRequestFailed;
      goto errOut2;
   }

   if (ftpcmd("TYPE I", NULL, sfd, sfp, buf, sizeof(buf)) != 200)
   {
      cmsLog_error("transfer mode error");
      errCode = Error_NoTransferMode;
      goto errOut2;
   }

   if (ftp_passive(sfd, sfp, buf, sizeof(buf), &port) != 0)
   {
      errCode = Error_NoPASV;
      goto errOut2;
   }
   set_sockaddr_port(&addr, port);
   dfd = open_conn_socket(&addr, NULL, 0);
   if (dfd <= 0)
   {
      cmsLog_error("[%d]open data socket error", connResult->index);
      errCode = Error_NoResponse;
      goto errOut2;
   }
   if(testParams->discardData)
   {
       set_sockopt_discard(dfd, 1);
   }

   /* For time-based test, skip SIZE check or use a dummy value */
   if (time_based_test_duration > 0)
   {
      filesize = UINT64_MAX; /* Use max value for time-based test */
      cmsLog_notice("Time-based test: skipping SIZE check");
   }
   else
   {
      size_code = ftpcmd("SIZE ", filename, sfd, sfp, buf, sizeof(buf));
      if (size_code != 213)
      {
         if (size_code <= 0)
         {
            cmsLog_error("SIZE command failed: no response (%d)", size_code);
            errCode = Error_NoResponse;
         }
         else
         {
            cmsLog_error("SIZE command failed with response: %d (%s)", size_code, buf);
            errCode = Error_Other;
         }
         goto errOut1;
      }
      if (safe_strtoull(buf + 4, &filesize))
      {
         cmsLog_error("SIZE parse error: %s", buf);
         errCode = Error_IncorrectSize;
         goto errOut1;
      }
   }

   get_if_stats(&connResult->TotalBytesReceivedBegin, &connResult->TotalBytesSentBegin, &connResult->TotalPacketsReceivedBegin, &connResult->TotalPacketsSentBegin);
   gettimeofday(&connResult->ROMTime, NULL);

   if (ftpcmd("RETR ", filename, sfd, sfp, buf, sizeof(buf)) > 150)
   {
      cmsLog_error("RETR error");
      errCode = Error_Timeout;
      goto errOut1;
   }

   cmsLog_notice("RETR sent");

   set_sockopt_nocopy(dfd);

   cmsLog_notice("start data transfer");

   incremental_startTime = connResult->ROMTime;
   // Set alarm for incremental result collection if measurement interval is configured
   if (time_based_test_measurement_interval > 0)
   {
      alarm(time_based_test_measurement_interval);
   }

   if(testParams->discardData)
   {
       bufptr = NULL;
       buflen = 128 * 1024; 
   }

   /* Time-based or file-size based download */
   if (time_based_test_duration > 0)
   {
      struct timeval startTime, currentTime;
      int64_t elapsed_sec = 0;
      int64_t elapsed_usec = 0;
      int measurement_interval_elapsed = 0;
      struct timeval measurement_start_time;

      gettimeofday(&startTime, NULL);
      if (time_based_test_measurement_offset > 0)
      {
         measurement_start_time = startTime;
         measurement_start_time.tv_sec += time_based_test_measurement_offset;
      }
      else
      {
         measurement_start_time = startTime;
      }

      cmsLog_notice("Time-based FTP download started, duration=%d seconds", time_based_test_duration);

      while (!forceStop)
      {
         gettimeofday(&currentTime, NULL);
         elapsed_sec = currentTime.tv_sec - startTime.tv_sec;
         elapsed_usec = currentTime.tv_usec - startTime.tv_usec;
         
         if (elapsed_usec < 0)
         {
            elapsed_sec--;
            elapsed_usec += 1000000;
         }

         /* Check if test duration has been reached */
         if (elapsed_sec >= time_based_test_duration)
         {
            cmsLog_notice("Time-based test duration reached");
            break;
         }

         /* Handle measurement interval if configured */
         if (time_based_test_measurement_interval > 0)
         {
            struct timeval measurement_current;
            int64_t measurement_elapsed_sec;
            gettimeofday(&measurement_current, NULL);
            measurement_elapsed_sec = measurement_current.tv_sec - measurement_start_time.tv_sec;
            
            if (measurement_elapsed_sec >= time_based_test_measurement_interval)
            {
               if (!measurement_interval_elapsed)
               {
                  cmsLog_debug("Measurement interval reached, collecting incremental result");
                  measurement_interval_elapsed = 1;
                  measurement_start_time = measurement_current;
                  measurement_start_time.tv_sec += time_based_test_measurement_interval;
               }
            }
            else
            {
               measurement_interval_elapsed = 0;
            }
         }

         /* Try to read data */
         n = recv(dfd, bufptr, buflen, MSG_TRUNC);
         if (n > 0)
         {
            if (firstRead)
            {
               gettimeofday(&connResult->BOMTime, NULL);
               firstRead = 0;
            }

            connResult->TestBytes += n;
            incremental_rxcnt = connResult->TestBytes;
         }
         else if (n == 0)
         {
            /* Connection closed by server */
            cmsLog_notice("Connection closed by server during time-based test");
            break;
         }
         else
         {
            /* Timeout or error - continue checking time */
            if (errno == EAGAIN || errno == EWOULDBLOCK)
            {
               usleep(10000); /* Sleep 10ms to avoid busy loop */
               continue;
            }
            cmsLog_error("file read error, %d", n);
            errCode = n<0 ? Error_Timeout : Error_TransferFailed;
            goto errOut1;
         }
      }

      cmsLog_notice("Time-based FTP download ended: read=%" PRIu64 " bytes, elapsed=%" PRId64 ".%06ld seconds", 
                    (uint64_t)connResult->TestBytes, elapsed_sec, elapsed_usec);
   }
   else
   {
      /* File-size based download */
      while (filesize > 0 && !forceStop)
      {
         /* bufptr is null pointer for zero copy */
         /* coverity[var_deref_model] */
         n= recv(dfd, bufptr, (filesize > buflen)?buflen:filesize, MSG_TRUNC);
         if (n<=0)
         {
            cmsLog_error("file read error, %d", n);
            errCode = n<0 ? Error_Timeout : Error_TransferFailed;
            goto errOut1;
         }

         if (firstRead)
         {
            gettimeofday(&connResult->BOMTime, NULL);
            firstRead = 0;
         }

         connResult->TestBytes += n;
         incremental_rxcnt = connResult->TestBytes;
         filesize -= n;
      }
   }

   // Download accomplished.
   gettimeofday(&connResult->EOMTime, NULL);

   cmsLog_notice("end data transfer");

   get_if_stats(&connResult->TotalBytesReceivedEnd, &connResult->TotalBytesSentEnd, &connResult->TotalPacketsReceivedEnd, &connResult->TotalPacketsSentEnd);
   close(dfd);

   cmsLog_debug("before downloading Rx:%" PRIu64 ", Tx:%" PRIu64 ", RxP:%" PRIu64 ", TxP:%" PRIu64, connResult->TotalBytesReceivedBegin, connResult->TotalBytesSentBegin,
                                                                         connResult->TotalPacketsReceivedBegin, connResult->TotalPacketsSentBegin);

   cmsLog_debug("finish downloading Rx:%" PRIu64 ", Tx:%" PRIu64 ", RxP:%" PRIu64 ", TxP:%" PRIu64, connResult->TotalBytesReceivedEnd, connResult->TotalBytesSentEnd,
                                                                         connResult->TotalPacketsReceivedEnd, connResult->TotalPacketsSentEnd);

   cmsLog_debug("[DIFF]RxBytes:%" PRId64 " TxBytes:%" PRId64 " RxPackets:%" PRId64 " TxPackets:%" PRId64,
                connResult->TotalBytesReceivedEnd - connResult->TotalBytesReceivedBegin,
                connResult->TotalBytesSentEnd - connResult->TotalBytesSentBegin,
                connResult->TotalPacketsReceivedEnd - connResult->TotalPacketsReceivedBegin,
                connResult->TotalPacketsSentEnd - connResult->TotalPacketsSentBegin);

   generate_report(connResult, 0);

   if (ftpcmd(NULL, NULL, sfd, sfp, buf, sizeof(buf)) != 226)
   {
      cmsLog_error("read file send ok error");
   }

   ftpcmd("QUIT", NULL, sfd, sfp, buf, sizeof(buf));
   goto errOut2;

errOut1:
   close(dfd);
errOut2:
   fclose(sfp);
   cmsLog_debug("return errCode:%d", errCode);
   return errCode;
}
