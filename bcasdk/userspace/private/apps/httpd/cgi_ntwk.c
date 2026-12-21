/***********************************************************************
 *
 *  Copyright (c) 2000-2010  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2011:proprietary:standard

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
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/syslog.h>
#include <sys/stat.h>
#include <net/if_arp.h>
#include <net/route.h>
#include "cgi_cmd.h"
#include "cgi_ntwk.h"
#include "cgi_main.h"
#include "syscall.h"
#include "sysdiag.h"
#include "httpd.h"
//mwang #include "bcmadsl.h"
#include "cgi_util.h"
#include "cms_dal.h"
#include "cms_seclog.h"
#include "cms_qdm.h"
#include "prctl.h"
#include "cms_image.h"
#include "trxbus.h"

extern void cgiFormLayer3IfName(char *L3IfName);

#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
extern CmsImageTransferStats imageTransferStats;
#endif

void cgiArpAdd(char *query, FILE *fs) {
   int sts = 0, i = 0;
   char ipAddr[BUFLEN_40];
   char macAddr[BUFLEN_40];
   /* The coverity set default stack size to 1KB, it is configurable.
    * To avoid the error, just ignore it here.*/
   /* coverity[stack_use_local_overflow] */   
   char cmd[WEB_BUF_SIZE_MAX*2];
   char msg[WEB_BUF_SIZE_MAX];
   struct arpreq req;
   struct sockaddr sa;
   struct sockaddr_in *addr = (struct sockaddr_in*)&sa;
   unsigned char *ptr = NULL, *mac = NULL, *mac1 = NULL;
   int sockfd = 0;

   ipAddr[0] = '\0'; macAddr[0] = '\0'; cmd[0] = '\0'; msg[0] = '\0';

   cgiGetValueByName(query, "arpAddr", ipAddr);
   cgiGetValueByName(query, "arpMac", macAddr);

   addr->sin_family = AF_INET;
   addr->sin_port = 0;
   if ( inet_aton(ipAddr, &addr->sin_addr) != 0 ) {
      memcpy((char *)&req.arp_pa, (char *)&sa, sizeof(struct sockaddr));
      bzero((char*)&sa,sizeof(struct sockaddr));
      ptr = (unsigned char *)sa.sa_data;
      mac = (unsigned char *)macAddr;
      for ( i = 0; i < 6; i++ ) {
         *ptr = (unsigned char)(strtol((char*)mac,(char**)&mac1,16));
         mac1++;
         ptr++;
         mac = mac1;
      }
      sa.sa_family = ARPHRD_ETHER;
      memcpy((char *)&req.arp_ha, (char *)&sa, sizeof(struct sockaddr));
      req.arp_flags = ATF_PERM;
      req.arp_dev[0] = '\0';

      if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
         cmsUtl_strcpy(msg, "Error in create socket");
         sts = -1;
      } else {
         if (ioctl(sockfd, SIOCSARP, &req) < 0) {
            cmsUtl_strcpy(msg, "Error in SIOCSARP");
            sts = -1;
         }
      }
      if ( sockfd >= 0 )
         close(sockfd);
   } else {
      cmsUtl_strcpy(msg, "Invalid IP address");
      sts = -1;
   }

   if ( sts != 0 ) {
      sprintf(cmd, "Configure ARP for %s failed. " \
                   "Status: %s.", ipAddr, msg);
      cgiWriteMessagePage(fs, "ARP Add Error", cmd, NULL);
   } else
      cgiArpView(query, fs);
}

void cgiArpRemove(char *query, FILE *fs) {
   int sts = 0;
   char ipAddr[BUFLEN_40];
   /* The coverity set default stack size to 1KB, it is configurable.
    * To avoid the error, just ignore it here.*/
   /* coverity[stack_use_local_overflow] */   
   char cmd[WEB_BUF_SIZE_MAX*2];
   char msg[WEB_BUF_SIZE_MAX];
   struct arpreq req;
   struct sockaddr sa;
   struct sockaddr_in *addr = (struct sockaddr_in*)&sa;
   int sockfd = 0;

   ipAddr[0] = '\0'; cmd[0] = '\0'; msg[0] = '\0';

   cgiGetValueByName(query, "arpAddr", ipAddr);

   addr->sin_family = AF_INET;
   addr->sin_port = 0;
   if ( inet_aton(ipAddr, &addr->sin_addr) != 0 ) {
      memcpy((char *)&req.arp_pa, (char *)&sa, sizeof(struct sockaddr));
      bzero((char*)&sa, sizeof(struct sockaddr));
      sa.sa_family = ARPHRD_ETHER;
      memcpy((char *)&req.arp_ha, (char *)&sa, sizeof(struct sockaddr));
      req.arp_flags = ATF_PERM;
      req.arp_dev[0] = '\0';

      if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
         cmsUtl_strcpy(msg, "Error in create socket");
         sts = -1;
      } else {
         if (ioctl(sockfd, SIOCDARP, &req) < 0) {
            cmsUtl_strcpy(msg, "Error in SIOCDARP");
            sts = -1;
         }
      }
      if ( sockfd >= 0 )
         close(sockfd);
   } else {
      cmsUtl_strcpy(msg, "Invalid IP address");
      sts = -1;
   }

   if ( sts != 0 ) {
      sprintf(cmd, "Remove ARP for %s failed. " \
                   "Status: %s.", ipAddr, msg);
      cgiWriteMessagePage(fs, "ARP Remove Error", cmd, NULL);
   } else
      cgiArpView(query, fs);

}

void cgiArpView(char *query __attribute__((unused)), FILE *fs)
{
   char col[6][32];
   char line[512];
   int count = 0;

   writeNtwkHeader(fs);
   fprintf(fs, "<b>Device Info -- ARP</b><br><br>\n");
   fprintf(fs, "<table border='1' cellpadding='4' cellspacing='0'>\n");
   // write headers
   fprintf(fs, "   <tr>\n");
   fprintf(fs, "      <td class='hd'>IP address</td>\n");
   fprintf(fs, "      <td class='hd'>Flags</td>\n");
   fprintf(fs, "      <td class='hd'>HW Address</td>\n");
   fprintf(fs, "      <td class='hd'>Device</td>\n");
   fprintf(fs, "   </tr>\n");
   // write body
   FILE* fsArp = fopen("/proc/net/arp", "r");
   if ( fsArp != NULL ) {
      while ( fgets(line, sizeof(line), fsArp) ) {
         // read pass header line
         if ( count++ < 1 ) continue;

         sscanf(line, "%s %s %s %s %s %s",
            col[0], col[1], col[2], col[3], col[4], col[5]);

         fprintf(fs, "   <tr>\n");
         fprintf(fs, "      <td>%s</td>\n", col[0]);

         if ( cmsUtl_strcmp(col[2], "0x0") == 0 )
            fprintf(fs, "      <td>Incomplete</td>\n");
         else if ( cmsUtl_strcmp(col[2], "0x6") == 0 )
            fprintf(fs, "      <td>Permanent</td>\n");
         else if ( cmsUtl_strcmp(col[2], "0xa") == 0 ||
                   cmsUtl_strcmp(col[2], "0xA") == 0 )
            fprintf(fs, "      <td>Publish</td>\n");
         else
            fprintf(fs, "      <td>Complete</td>\n");

         fprintf(fs, "      <td>%s</td>\n", col[3]);
         fprintf(fs, "      <td>%s</td>\n", col[5]);
         fprintf(fs, "   </tr>\n");
      }
      fclose(fsArp);
   }
   fprintf(fs, "</table><br>\n");
   fprintf(fs, "</form>\n");
   fprintf(fs, "</blockquote>\n");
   fprintf(fs, "</body>\n");
   fprintf(fs, "</html>\n");

   fflush(fs);
}

void writeNtwkHeader(FILE *fs) {
   fprintf(fs, "<html><head>\n");
   fprintf(fs, "<link rel=stylesheet href='stylemain.css' type='text/css'>\n");
   fprintf(fs, "<link rel=stylesheet href='colors.css' type='text/css'>\n");
   fprintf(fs, "<meta HTTP-EQUIV='Pragma' CONTENT='no-cache'>\n");
   fprintf(fs, "<title></title>\n</head>\n<body>\n<blockquote>\n<form>\n");
}

void cgiLogView(char *query __attribute__((unused)), FILE *fs) {
   char data[WEB_BUF_SIZE_MAX], line[WEB_BUF_SIZE_MAX];
   char severity[WEB_BUF_SIZE_MAX];
   int levelSev = 0, levelDsp = 0;
   int readPtr = BCM_SYSLOG_FIRST_READ;
   int entries=0;

   fprintf(fs, "<html><head>\n");
   fprintf(fs, "<link rel=stylesheet href='stylemain.css' type='text/css'>\n");
   fprintf(fs, "<link rel=stylesheet href='colors.css' type='text/css'>\n");
   fprintf(fs, "<meta HTTP-EQUIV='Pragma' CONTENT='no-cache'>\n");
   fprintf(fs, "<title></title>\n");
   fprintf(fs, "</head>\n");
   fprintf(fs, "<center>\n<form>\n");
   fprintf(fs, "<b>System Log</b><br><br>\n");
   fprintf(fs, "<table border='1' cellpadding='1' cellspacing='0'>\n");
   // write headers
   fprintf(fs, "   <tr align='center'>\n");
   fprintf(fs, "      <td class='hd'>Date/Time</td>\n");
   fprintf(fs, "      <td class='hd'>Facility</td>\n");
   fprintf(fs, "      <td class='hd'>Severity</td>\n");
   fprintf(fs, "      <td class='hd'>Message</td>\n");
   fprintf(fs, "   </tr>\n");

   // get log display level
   levelDsp = glbWebVar.logDisplay; 

   // write body
   while ((readPtr != BCM_SYSLOG_READ_BUFFER_ERROR) &&
           (readPtr != BCM_SYSLOG_READ_BUFFER_END)) {

    if ( entries++ > 500) {
        break;
    }
      readPtr = cmsLog_readPartial(readPtr, line);
      if ( readPtr == BCM_SYSLOG_READ_BUFFER_ERROR )
           break;

      // do not parse when line is empty
      if ( line[0] == '\0' ) continue;

      // get severity level of the log entry
      cgiGetLogData(line, severity, CGI_LOG_SEVERITY);
      levelSev = cgiGetLogSeverityLevel(severity);
      // do not display entry that has severity level higher than display level
      if ( levelSev > levelDsp ) continue;

      switch ( levelSev ) {
         case LOG_EMERG:
            fprintf(fs, "   <tr style='background-color: #ff3300'>\n");
            break;
         case LOG_ALERT:
            fprintf(fs, "   <tr style='background-color: #ff0066'>\n");
            break;
         case LOG_CRIT:
            fprintf(fs, "   <tr style='background-color: #ff6600'>\n");
            break;
         case LOG_ERR:
            fprintf(fs, "   <tr style='background-color: yellow'>\n");
            break;
         case LOG_WARNING:
            fprintf(fs, "   <tr style='background-color: #ffff66'>\n");
            break;
         case LOG_NOTICE:
            fprintf(fs, "   <tr>\n");
            break;
         case LOG_INFO:
            fprintf(fs, "   <tr>\n");
            break;
         case LOG_DEBUG:
            fprintf(fs, "   <tr style='background-color: silver'>\n");
            break;
         default:
            fprintf(fs, "   <tr style='background-color: gray'>\n");
            break;
      }

      cgiGetLogData(line, data, CGI_LOG_DATE_TIME);
      fprintf(fs, "      <td>");
      cgiWriteHtmlEncoded(fs, data);
      fprintf(fs, "</td>\n");

      cgiGetLogData(line, data, CGI_LOG_FACILITY);
      fprintf(fs, "      <td>");
      cgiWriteHtmlEncoded(fs, data);
      fprintf(fs, "</td>\n");

      fprintf(fs, "      <td>");
      cgiWriteHtmlEncoded(fs, severity);
      fprintf(fs, "</td>\n");

      cgiGetLogData(line, data, CGI_LOG_MESSAGE);
      fprintf(fs, "      <td>");
      cgiWriteHtmlEncoded(fs, data);
      fprintf(fs, "</td>\n");
      fprintf(fs, "   </tr>\n");
   }

   fprintf(fs, "</table>\n");
   fprintf(fs, "<p align='center'>\n");
   fprintf(fs, "<input type='button' onClick='location.href=\"logview.cmd\"' value='Refresh'>\n");
   fprintf(fs, "<input type='button' onClick='window.close()' value='Close'>\n");
   fprintf(fs, "</form>\n</center>\n</body>\n</html>\n");
   fflush(fs);
}

void cgiGetLogData(char *line, char *data, int field){
   char date[4], times[9];
   char *dot = NULL, *cp = NULL;
#if defined(DMP_TIME_1) || defined(DMP_DEVICE2_TIME_1) 
   char month[4];
#else
   static char months[12][4] =
      { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
   static int daysOfMonth[12] =
      { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
   int days = 0, i = 0, j = 0;
#endif

   if ( line == NULL ) return;
   data[0] = '\0';

   switch (field) {
      case CGI_LOG_DATE_TIME:
#if defined(DMP_TIME_1) || defined(DMP_DEVICE2_TIME_1) 
        strncpy(month,line,3);
        month[3] = '\0';
            strncpy(date,&line[4],2);
        date[2] = '\0';
        strncpy(times, &line[7],8);
            times[8] = '\0';
        sprintf(data, "%s %s %s", month,date,times);
#else
            // format of date/time as follow: "Jan  1 00:00:00"
            // need to convert to "1st day 00:00:00"
            strncpy(date, line, 3);
            date[3] = '\0';
            for ( i = 0; i < 12; i++ ) {
                if ( cmsUtl_strcmp(months[i], date) == 0 )
                   break;
            }
            if ( i < 12 ) {
                for ( j = 0; j < i; j++ )
                   days += daysOfMonth[j];
            }
            strncpy(date, &line[4], 2);
            date[2] = '\0';
            days += atoi(date);
            strncpy(times, &line[7], 8);
            times[8] = '\0';
            switch (days) {
               case 1:
                  sprintf(data, "%dst day %s", days, times);
                  break;
               case 2:
                  sprintf(data, "%dnd day %s", days, times);
                  break;
               case 3:
                  sprintf(data, "%drd day %s", days, times);
                  break;
               default:
                  sprintf(data, "%dth day %s", days, times);
                  break;
            }
#endif
         break;
      case CGI_LOG_FACILITY:
         dot = strchr(&line[16], '.');
         if ( dot != NULL ) {
            for ( cp = (dot - 1); cp != NULL && *cp !=  ' ' ; cp-- )
               ;
            if ( ++cp != NULL ) {
               strncpy(data, cp, dot - cp);
               data[dot - cp] = '\0';
            }
         }
         break;
      case CGI_LOG_SEVERITY:
         dot = strchr(&line[16], '.');
         if ( dot != NULL ) {
            for ( cp = (dot + 1); cp != NULL && *cp !=  ' ' ; cp++ )
               ;
            if ( cp != NULL ) {
               dot++;
               strncpy(data, dot, cp - dot);
               data[cp - dot] = '\0';
            }
         }
         break;
      case CGI_LOG_MESSAGE:
         dot = strchr(&line[16], '.');
         if ( dot != NULL ) {
            for ( cp = (dot + 1); cp != NULL && *cp !=  ' ' ; cp++ )
               ;
            if ( ++cp != NULL )
               cmsUtl_strcpy(data, cp);
         }
         break;
      default:
         data[0] = '\0';
         break;
   }
}


int cgiGetLogSeverityLevel(char *severity) {
   int i = 0;
   char severityTbl[8][32] = {
      "emerg",
      "alert",
      "crit",
      "err",
      "warn",
      "notice",
      "info",
      "debug"
                             };

   for ( i = 0; i < 8; i++ )
      if ( strstr(severityTbl[i], severity)  != NULL )
         break;

   return i;
}

void cgiAdslCfgTestMode(char *query, FILE *fs) {
   char mode[BUFLEN_40];
   extern int glbAdslTestMode;

   cgiGetValueByName(query, "adslTestMode", mode);
   glbAdslTestMode = atoi(mode);

   switch ( glbAdslTestMode ) {
      case 4:
         prctl_runCommandInShellBlocking("adslctl connection --L3");
         break;
      case 3:
         prctl_runCommandInShellBlocking("adslctl connection --noretrain");
         break;
      case 2:
         prctl_runCommandInShellBlocking("adslctl connection --medley");
         break;
      case 1:
         prctl_runCommandInShellBlocking("adslctl connection --reverb");
         break;
      default:
         prctl_runCommandInShellBlocking("adslctl connection --up");
         break;
   }

   do_ej("/webs/adslcfgadv.html", fs);
}

void cgiAdslCfgTones(char *query, FILE *fs) {
   extern char glbAdslTestTones[257];
   unsigned char toneMap[32]={0};
   char cmd[BUFLEN_256*3], map[BUFLEN_256];
   char xmtMap[BUFLEN_256], rcvMap[BUFLEN_256];
   int i = 0, j = 0, k = 0;

   cgiGetValueByName(query, "adslTestTones", glbAdslTestTones);

   for ( i = 0, k = 0; i < 256; i++, k++ ) {
      if ( (i != 0) && (i % 8) == 0 ) {
         j++;
         k = 0;
      }
      if ( glbAdslTestTones[i] == '1' )
         switch ( k ) {
         case 0:
            toneMap[j] |= 0x01;
            break;
         case 1:
            toneMap[j] |= 0x02;
            break;
         case 2:
            toneMap[j] |= 0x04;
            break;
         case 3:
            toneMap[j] |= 0x08;
            break;
         case 4:
            toneMap[j] |= 0x10;
            break;
         case 5:
            toneMap[j] |= 0x20;
            break;
         case 6:
            toneMap[j] |= 0x40;
            break;
         case 7:
            toneMap[j] |= 0x80;
            break;
         }
      else
         switch ( k ) {
         case 0:
            toneMap[j] &= 0xFE;
            break;
         case 1:
            toneMap[j] &= 0xFD;
            break;
         case 2:
            toneMap[j] &= 0xFB;
            break;
         case 3:
            toneMap[j] &= 0xF7;
            break;
         case 4:
            toneMap[j] &= 0xEF;
            break;
         case 5:
            toneMap[j] &= 0xDF;
            break;
         case 6:
            toneMap[j] &= 0xBF;
            break;
         case 7:
            toneMap[j] &= 0x7F;
            break;
         }
   }

   // make xmtMap
   cmsUtl_strcpy(xmtMap, "0x");
   for ( i = 0; i < 4; i++ ) {
      sprintf(map, "%02x", toneMap[i]);
      cmsUtl_strcat(xmtMap, map);
   }

   //make rcvMap
   cmsUtl_strcpy(rcvMap, "0x");
   for ( i = 4; i < 32; i++ ) {
      sprintf(map, "%02x", toneMap[i]);
      cmsUtl_strcat(rcvMap, map);
   }

   // execute "adslctl connection --tones" command
   sprintf(cmd, "adslctl connection --tones 0 32 %s 32 224 %s",
           xmtMap, rcvMap);
   prctl_runCommandInShellBlocking(cmd);

   do_ej("/webs/adslcfgtone.html", fs);
}

void cgiGetEnblFirewallForWeb(char *varValue)
{
   /* Currently, always return firewall enabled for IP filter. */
   
   UBOOL8 b = TRUE;

#ifdef notUsed
   if ((b = dalWan_isAnyFirewallEnabled()) == FALSE)
   {
      b = dalLan_isAnyFirewallEnabled();
   }
#endif /* notUsed */

   if (b)
      cmsUtl_strcpy(varValue, "1");
   else
      cmsUtl_strcpy(varValue, "0");
}

void cgiGetPppIpExtensionForWeb(char *varValue)
{
   if (dalWan_isPPPIpExtension())
      cmsUtl_strcpy(varValue, "1");
   else
      cmsUtl_strcpy(varValue, "0");
}


void cgiConfigDnsInterfacesList(char *filename __attribute__((unused)))
{

   cmsLog_debug("Enter. glbWebVar->defaultGatewayList=%s", glbWebVar.dnsIfcsList);

   dalRt_setDefaultGatewayList(glbWebVar.defaultGatewayList);

   glbSaveConfigNeeded = TRUE;
}


void cgiGetDnsInterfacesList(char *varValue)
{
   char savedDnsIfcsList[CMS_MAX_DNSIFNAME * CMS_IFNAME_LENGTH]={0};

   dalDns_getIpvxDnsIfNameList(CMS_AF_SELECT_IPV4, savedDnsIfcsList);

   /* If go back button is pressed and list is modified, need to use
   * the one in glbWebVar->dnsIfcsList
   */
   if (savedDnsIfcsList[0] != '\0')
   {
      if (cmsUtl_strcmp(glbWebVar.dnsIfcsList, savedDnsIfcsList))
      {
         cmsUtl_strcpy(varValue, glbWebVar.dnsIfcsList);
      }
      else
      {
         cmsUtl_strcpy(varValue, savedDnsIfcsList);
      }
   }
   else
   {
      cmsUtl_strcpy(varValue, "&nbsp");
   }

}

void cgiGetDnsStaticIp(char *staticDns1, char *staticDns2, UBOOL8 isIPv4)
{
   char savedDnsStaticIps[CMS_MAX_ACTIVE_DNS_IP * CMS_IPADDR_LENGTH]={0};
   char dns1[CMS_IPADDR_LENGTH]={0};
   char dns2[CMS_IPADDR_LENGTH]={0};
   SINT32 dnsLen=0;

   if (staticDns1)
   {
      cmsUtl_strcpy(staticDns1, "&nbsp");
   }
   if (staticDns2)
   {
      cmsUtl_strcpy(staticDns2, "&nbsp");
   }

   qdmDns_getStaticIpvxDnsServersLocked(isIPv4 ? CMS_AF_SELECT_IPV4 : CMS_AF_SELECT_IPV6, savedDnsStaticIps);

   /* If go back button is pressed and list is modified, need to use
   * the one in glbWebVar->dnsIfcsList
   */
   if (savedDnsStaticIps[0] != '\0')
   {
      cmsUtl_parseDNS(savedDnsStaticIps, dns1, dns2, isIPv4);
         
      if (staticDns1 && dns1[0] != '\0')
      {
         dnsLen =  sizeof(dns1) - 1;
         strncpy(staticDns1, dns1, dnsLen);
         staticDns1[dnsLen] = '\0';
      }
      else if (staticDns2 && dns2[0] != '\0')
      {
        dnsLen =  sizeof(dns2) - 1;
        strncpy(staticDns2, dns2, dnsLen);
        staticDns2[dnsLen] = '\0';
      }
   }

}


void cgiGetActiveDnsIp(char *activeDns1, char *activeDns2, UBOOL8 isIPv4)
{
   char savedDnsStaticIps[CMS_MAX_ACTIVE_DNS_IP * CMS_IPADDR_LENGTH]={0};
   char dns1[CMS_IPADDR_LENGTH]={0};
   char dns2[CMS_IPADDR_LENGTH]={0};
   UINT32 ipvx;

   if (activeDns1)
   {
     cmsUtl_strcpy(activeDns1, "&nbsp");
   }
   else if (activeDns2)
   {
     cmsUtl_strcpy(activeDns2, "&nbsp");
   }

   ipvx = isIPv4? CMS_AF_SELECT_IPV4:CMS_AF_SELECT_IPV6;

   if (qdmDns_getStaticIpvxDnsServersLocked(ipvx, savedDnsStaticIps))
   {
      if (savedDnsStaticIps[0] != '\0')
      {
         cmsUtl_parseDNS(savedDnsStaticIps, dns1, dns2, isIPv4);
      }
   }
   else
   {
      qdmDns_getActiveIpvxDnsIpLocked(ipvx, dns1, dns2);
   }

   if (activeDns1 && dns1[0] != '\0')
   {
     /* hopefully caller has passed in a big enough buffer */
      cmsUtl_strcpy(activeDns1, dns1);
   }
   else if (activeDns2 && dns2[0] != '\0')
   {
     cmsUtl_strcpy(activeDns2, dns2);
   }
}


void cgiConfigDns(char *filename __attribute__((unused)))
{

#ifdef DMP_X_BROADCOM_COM_IPV6_1
   /* deprecated proprietary Broadcom IPv6 */
   cmsLog_debug("dns6Type=%s dns6Ifc=%s, dns6Pri=%s, dns6Sec=%s",
                glbWebVar.dns6Type, glbWebVar.dns6Ifc, glbWebVar.dns6Pri, glbWebVar.dns6Sec);

   cmsDal_setDns6Info_igd(glbWebVar.dns6Type, glbWebVar.dns6Ifc, glbWebVar.dns6Pri, glbWebVar.dns6Sec);
#endif

#ifdef DMP_X_BROADCOM_COM_DEV2_IPV6_1
   /* Hybrid IPv6 using TR181 */
   if (!cmsUtl_strcmp(glbWebVar.dns6Type, MDMVS_DHCP))
   {
      /* current WebUI inputs only a single intf for IPv6 IfNameList */
      dalDns_deleteAllStaticIpvxDnsServers(CMS_AF_SELECT_IPV6);
      dalDns_setIpvxDnsIfNameList(CMS_AF_SELECT_IPV6, glbWebVar.dns6Ifc);
   }
   else if (!cmsUtl_strcmp(glbWebVar.dns6Type, MDMVS_STATIC))
   {
      dalDns_setStaticIpvxDnsServers(CMS_AF_SELECT_IPV6, glbWebVar.dns6Pri, glbWebVar.dns6Sec);
   }
   else
   {
      cmsLog_error("Invalid Ipv6 dns6Type %s", glbWebVar.dns6Type);
   }
#endif

   cmsLog_debug("Enter. glbWebVar->dnsIfcsList=%s, dns1=%s, dns2=%s",
                 glbWebVar.dnsIfcsList,
                 glbWebVar.dnsPrimary, glbWebVar.dnsSecondary);

   if (cmsUtl_strcmp(glbWebVar.dnsIfcsList, ""))
   {
      /*
       * If we want to use DnsIfNameList, we must delete any static DNS
       * servers because static DNS servers have higher precedence.
       */
      dalDns_deleteAllStaticIpvxDnsServers(CMS_AF_SELECT_IPV4);
      dalDns_setIpvxDnsIfNameList(CMS_AF_SELECT_IPV4, glbWebVar.dnsIfcsList);
   }
   else if (cmsUtl_strcmp(glbWebVar.dnsPrimary, "0.0.0.0"))
   {
      /* primary has to be non "0.0.0.0" , but secondary can be "0.0.0.0" */
      dalDns_setStaticIpvxDnsServers(CMS_AF_SELECT_IPV4, glbWebVar.dnsPrimary, glbWebVar.dnsSecondary);
   }
      
   glbSaveConfigNeeded = TRUE;
}


/** Send the config file out through this file handle.
 */
void cgiBackupSettings(char *query __attribute__((unused)), FILE *fs)
{
   UINT32 cfgBufLen = 0;
   char *cfgBuf = NULL;
   CmsRet ret;
   CmsSecurityLogData logData = EMPTY_CMS_SECURITY_LOG_DATA;


#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
    memset(&imageTransferStats,0,sizeof(CmsImageTransferStats));
    imageTransferStats.startTime = time(NULL);
    imageTransferStats.isDownload = FALSE;
#endif

   if ((ret = cmsMgm_readConfigFlashToBufEx(&cfgBuf, 0)) != CMSRET_SUCCESS)
   {
      cmsLog_error("failed to read config flash into buf, ret=%d", ret);
   }
   else
   {
      UINT32 count;

      cfgBufLen = strlen(cfgBuf) + 1;
      count = fwrite(cfgBuf, 1, cfgBufLen, fs);

#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
      imageTransferStats.fileSize = count;
      imageTransferStats.fileType = CMS_IMAGE_FORMAT_XML_CFG;
#endif

      if (count != cfgBufLen)
      {
#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
         imageTransferStats.faultCode = CMSRET_INTERNAL_ERROR;
         cmsUtl_strcpy(imageTransferStats.faultStr,"Write of config file failed.");
#endif
         cmsLog_error("write of config file failed, count=%u cfgBufLen=%u", count, cfgBufLen);
      }
#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
      else
      {
         imageTransferStats.faultCode = CMSRET_SUCCESS;
      }
#endif
   }

#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
   imageTransferStats.completeTime = time(NULL);
   cmsImg_sendAutonomousTransferCompleteMsg(msgHandle,&imageTransferStats);
#endif

   CMSLOG_SEC_SET_PORT(&logData, HTTPD_PORT);
   CMSLOG_SEC_SET_APP_NAME(&logData, "HTTP");
   CMSLOG_SEC_SET_USER(&logData, &glbWebVar.curUserName[0]);
   CMSLOG_SEC_SET_SRC_IP(&logData, &glbWebVar.pcIpAddr[0]);
   cmsLog_security(LOG_SECURITY_AUTH_RESOURCES, &logData, "Back up configuration settings");
   
   cmsMem_free(cfgBuf);
   return;
}


void cgiSmtcSettings(char *query __attribute__((unused)), FILE *fs)
{
   struct stat st;

   fprintf(fs, "<html><head>\n");
   fprintf(fs, "<link rel=stylesheet href='stylemain.css' type='text/css'>\n");
   fprintf(fs, "<link rel=stylesheet href='colors.css' type='text/css'>\n");
   fprintf(fs, "<meta HTTP-EQUIV='Pragma' CONTENT='no-cache'>\n");
   fprintf(fs, "<script language=\"javascript\">\n");
   fprintf(fs, "<!-- hide\n\n");
   fprintf(fs, "function backupClick() {\n");
   fprintf(fs, "  var link = document.createElement('a');\n");
   fprintf(fs, "  link.style.display = 'none';\n");
   fprintf(fs, "  document.body.appendChild(link);\n");

   fprintf(fs, "  link.setAttribute('download', 'smtc_calibration');\n");
   fprintf(fs, "  link.setAttribute('href', 'smtcbackupcalibration.conf');\n");
   fprintf(fs, "  link.click();\n");

   fprintf(fs, "  document.body.removeChild(link);\n");
   fprintf(fs, "}\n");

   fprintf(fs, "// done hiding -->\n");
   fprintf(fs, "</script>\n");
   fprintf(fs, "<title></title>\n</head>\n<body>\n<blockquote>\n");
   fprintf(fs, "<b>Settings - SMTC</b><br>\n");
   fprintf(fs, "<br>\n");

   fprintf(fs, "Backup SMTC calibration file on your PC.<br>\n");
   if (stat(SMTC_CALIBRATION_FILE_PATH, &st) || st.st_size == 0)
   {
      fprintf(fs, "<b>WARNING!!!  SMTC calibration file %s is missing or empty!</b>\n", SMTC_CALIBRATION_FILE_PATH);
   }
   fprintf(fs, "<p align=\"center\"><input type='button' value='Backup SMTC calibration file' onClick='backupClick()'></p>\n");

   fprintf(fs, "</blockquote>\n");
   fprintf(fs, "</body>\n");
   fprintf(fs, "</html>\n");

   fflush(fs);
}

/** Send the PMD calibration file out through this file handle.
 */
#define READ_BUF_SIZE (256)

static void cgiBackupFile(char *backup_file_path, FILE *fs)
{
   FILE *pmd_calibration_file;

   CmsSecurityLogData logData = EMPTY_CMS_SECURITY_LOG_DATA;

#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
    memset(&imageTransferStats,0,sizeof(CmsImageTransferStats));
    imageTransferStats.startTime = time(NULL);
    imageTransferStats.isDownload = FALSE;
#endif

   pmd_calibration_file = fopen(backup_file_path, "r");
   if (NULL == pmd_calibration_file)
   {
      cmsLog_error("failed to open the %s file, errno=%d, %s", backup_file_path, errno, strerror(errno));
   }
   else
   {
      UINT32 write_count, read_count, bytes_read, bytes_written;
      char calibration_data[READ_BUF_SIZE];

      read_count = write_count = 0;
      do
      {
         bytes_read = fread(calibration_data, 1, READ_BUF_SIZE, pmd_calibration_file);
         read_count += bytes_read;
         if (0 < bytes_read)
         {
            bytes_written = fwrite(calibration_data, 1, bytes_read, fs);
            write_count += bytes_written;
         }
         else
         {
            bytes_written = 0;
         }
      } while (0 < bytes_written);

#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
      imageTransferStats.fileSize = write_count;
      imageTransferStats.fileType = CMS_IMAGE_FORMAT_BROADCOM;
#endif

      if (read_count != write_count)
      {
#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
         imageTransferStats.faultCode = CMSRET_INTERNAL_ERROR;
         sprintf(imageTransferStats.faultStr, "Write of %s backup file failed.", backup_file_path);
#endif
         cmsLog_error("write of %s backup file failed, write_count=%u read_count=%u", backup_file_path, write_count,
            read_count);
      }
#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
      else
      {
         imageTransferStats.faultCode = CMSRET_SUCCESS;
      }
#endif
      fclose(pmd_calibration_file);
   }

#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
   imageTransferStats.completeTime = time(NULL);
   cmsImg_sendAutonomousTransferCompleteMsg(msgHandle,&imageTransferStats);
#endif

   CMSLOG_SEC_SET_PORT(&logData, HTTPD_PORT);
   CMSLOG_SEC_SET_APP_NAME(&logData, "HTTP");
   CMSLOG_SEC_SET_USER(&logData, &glbWebVar.curUserName[0]);
   CMSLOG_SEC_SET_SRC_IP(&logData, &glbWebVar.pcIpAddr[0]);
   cmsLog_security(LOG_SECURITY_AUTH_RESOURCES, &logData, backup_file_path);
}

void cgiBackupSmtcCalibration(char *query __attribute__((unused)), FILE *fs)
{
  cgiBackupFile(SMTC_CALIBRATION_FILE_PATH, fs);
}

