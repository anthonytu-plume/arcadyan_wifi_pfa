/***********************************************************************
 *
 *  Copyright (c) 2020  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:standard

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

#ifdef DMP_X_BROADCOM_COM_PPTPNS_2

#include "odl.h"
#include "cms_core.h"
#include "cms_util.h"
#include "rcl.h"
#include "rut_util.h"
#include "rut2_util.h"
#include "rut2_pptpns.h"
#include <stdio.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

const char *pptpdServerFolder  = "/var/run/pptpd";
const char *pptpdServerConfFile  = "/var/run/pptpd/pptpd-server.conf";
const char *pptpdServerPppOptionFile = "/var/run/pptpd/server-ppp-options.pptpd";
const char *pptpdServerPidFile  = "/var/run/pptpd/pptpd-server.pid";
const char *pptpdServerSecrets  = "/var/run/pptpd/pptp-secrets";


#define PPTP_MTU 1444
#define PPTP_MRU 1444
#define PPTP_LCP_ECHO_FAIL 4
#define PPTP_LCP_ECHO_INTERVAL 30

CmsRet rutPptpNS_start_dev2(Dev2PppInterfacePptpNsObject *newObj)
{
   UINT32 remoteIp = 0;
   unsigned char byte3;
   char pptpNsCmd[BUFLEN_1024];
   FILE *fp_sec, *fp_conf;
   struct stat st;
   CmsRet ret = CMSRET_SUCCESS;
   int ppp_verbose = newObj->enableDebugPptpns ? 5 : 0;

   /* create /var/run/pptpd folder for accel-pppd config + secrets */
   /* coverity[toctou] */
   if (stat(pptpdServerFolder, &st) == -1) {
      if (mkdir(pptpdServerFolder, 0700)) {
         fprintf(stderr, "/var/run/pptpd: unable to create folder\n");
         return CMSRET_INTERNAL_ERROR;
      }
   }

   if (inet_addr(newObj->pptpnsLocalIp) == INADDR_NONE)
   {
      fprintf(stderr, "pptpns: illegal pptpnsLocalIp \"%s\"\n", newObj->pptpnsLocalIp);
      return CMSRET_INTERNAL_ERROR;
   }

   /* accel-pppd main config (path kept as pptpd-server.conf for compatibility) */
   fp_conf = fopen(pptpdServerConfFile, "w");
   if (fp_conf == NULL) {
      fprintf(stderr, "%s: unable to open file\n", pptpdServerConfFile);
      return CMSRET_INTERNAL_ERROR;
   }

   fprintf(fp_conf, "# Generated for accel-pppd (PPTP NS). Not for legacy pptpd.\n");

   /*
    * libpptp.so needs symbol connlimit_check from libconnlimit.so. In [modules],
    * list connlimit before pptp so dlopen order resolves the symbol (same as
    * accel-ppp-server-from-pptpd.conf). The separate [connlimit] options section
    * may appear anywhere in the file; it does not control load order.
    */
   fprintf(fp_conf, "[modules]\n");
   fprintf(fp_conf, "connlimit\n");
   fprintf(fp_conf, "pptp\n");
   fprintf(fp_conf, "chap-secrets\n");
   fprintf(fp_conf, "ippool\n");
   fprintf(fp_conf, "cli\n");
   if (newObj->enablePAP)
      fprintf(fp_conf, "auth_pap\n");
   if (newObj->enableCHAP)
      fprintf(fp_conf, "auth_chap_md5\n");
   if (newObj->enableMSCHAP)
      fprintf(fp_conf, "auth_mschap_v1\n");
   if (newObj->enableMSCHAPv2)
      fprintf(fp_conf, "auth_mschap_v2\n");
   fprintf(fp_conf, "\n");

   fprintf(fp_conf, "[ppp]\n");
   fprintf(fp_conf, "ipv4=require\n");
   fprintf(fp_conf, "ipv6=deny\n");
   fprintf(fp_conf, "mtu=%d\n", PPTP_MTU);
   fprintf(fp_conf, "mru=%d\n", PPTP_MRU);
   fprintf(fp_conf, "min-mtu=1280\n");
   fprintf(fp_conf, "lcp-echo-interval=%d\n", PPTP_LCP_ECHO_INTERVAL);
   fprintf(fp_conf, "lcp-echo-failure=%d\n", PPTP_LCP_ECHO_FAIL);
   fprintf(fp_conf, "ccp=0\n");
   fprintf(fp_conf, "mppe=deny\n");
   fprintf(fp_conf, "accomp=deny\n");
   fprintf(fp_conf, "pcomp=deny\n");
   fprintf(fp_conf, "verbose=%d\n", ppp_verbose);
   fprintf(fp_conf, "\n");

   fprintf(fp_conf, "[pptp]\n");
   fprintf(fp_conf, "ip-pool=pptp_remote_pool\n");
   fprintf(fp_conf, "ifname=pptp%%d\n");
   fprintf(fp_conf, "verbose=%d\n", ppp_verbose);
   fprintf(fp_conf, "\n");

   fprintf(fp_conf, "[ip-pool]\n");
   fprintf(fp_conf, "gw-ip-address=%s\n", newObj->pptpnsLocalIp);
   /*
    * accel-ppp conf parser splits options at the first '='. A bare line like
    *   192.168.50.2-254,name=pptp_remote_pool
    * is parsed as name "192.168.50.2-254,name" which breaks ippool sscanf and
    * can trigger add_range() -> _exit(). Use tunnel= so the range stays in val.
    */
   if ((remoteIp = inet_addr(newObj->peerEndIp)) == INADDR_NONE)
   {
      fprintf(stderr, "illegal remote ip address\n");
      fclose(fp_conf);
      return CMSRET_INTERNAL_ERROR;
   }
   byte3 = ntohl(remoteIp) & 0xFF;
   {
      unsigned int o1, o2, o3, o4;

      if (sscanf(newObj->peerSatrtIp, "%u.%u.%u.%u", &o1, &o2, &o3, &o4) != 4 ||
          o1 > 255 || o2 > 255 || o3 > 255 || o4 > 255)
      {
         fprintf(stderr, "illegal peer start ip address\n");
         fclose(fp_conf);
         return CMSRET_INTERNAL_ERROR;
      }
      /* byte3 is unsigned char: always <= 255; do not compare to 255 (-Wtype-limits). */
      if (byte3 < o4)
      {
         fprintf(stderr, "illegal remote pool range (end last octet < start)\n");
         fclose(fp_conf);
         return CMSRET_INTERNAL_ERROR;
      }
   }
   fprintf(fp_conf, "tunnel=%s-%u,name=pptp_remote_pool\n",
           newObj->peerSatrtIp, (unsigned) byte3);
   fprintf(fp_conf, "\n");

   fprintf(fp_conf, "[client-ip-range]\n");
   fprintf(fp_conf, "disable\n");
   fprintf(fp_conf, "\n");

   fprintf(fp_conf, "[chap-secrets]\n");
   fprintf(fp_conf, "chap-secrets=%s\n", pptpdServerSecrets);
   fprintf(fp_conf, "gw-ip-address=%s\n", newObj->pptpnsLocalIp);
   fprintf(fp_conf, "\n");

   fprintf(fp_conf, "[cli]\n");
   fprintf(fp_conf, "tcp=127.0.0.1:2001\n");
   fprintf(fp_conf, "\n");

   fclose(fp_conf);

   /* write out pptp-secrets file (accel-ppp chap-secrets module) */
   fp_sec = fopen(pptpdServerSecrets, "w");
   if (fp_sec == NULL) {
      fprintf(stderr, "%s: unable to open file\n", pptpdServerSecrets);
      return CMSRET_INTERNAL_ERROR;
   }
   fprintf(fp_sec, "# Secrets for authentication\n");
   fprintf(fp_sec, "# client    server    secret    IP addresses\n");
   fprintf(fp_sec, "%s * %s *\n", newObj->username, newObj->password);

   fclose(fp_sec);

   /* -d: daemonize so rut_doSystemAction returns after parent exits (like legacy pptpd). */
   snprintf(pptpNsCmd, sizeof(pptpNsCmd),
            "accel-pppd -d -c %s -p %s",
            pptpdServerConfFile, pptpdServerPidFile);
   rut_doSystemAction(__FUNCTION__, pptpNsCmd);

   return ret;
}

UINT32 rutPptpNS_read_pid(const char *path)
{
    UINT32 pid;
    struct stat st;
    FILE *fp;

    fp = fopen(path, "r");
    if (!fp)
        return 0;

    if (fstat(fileno(fp), &st) != 0) 
    {
        fclose(fp);
        return 0;
    }

    if (fscanf(fp, "%u", &pid) != 1) 
    {
        fclose(fp);
        cmsLog_error("fscanf pid from pptpdServerPidFile (%s) error", path);
        return 0;
    }

    fclose(fp);
    return pid;
}

CmsRet rutPptpNS_stop_dev2(Dev2PppInterfacePptpNsObject *currObj)
{
    CmsRet ret = CMSRET_SUCCESS;  
    UINT32 pptpdServerPid   = 0;
    int retVal = 0;
    char cmdline[BUFLEN_128] = {0};   
 
    pptpdServerPid = rutPptpNS_read_pid(pptpdServerPidFile);
    if (pptpdServerPid > 0)
    {
        /* stop accel-pppd (same pid file path as legacy pptpd) */
        snprintf(cmdline, sizeof(cmdline), "kill -TERM %d 2> /dev/null", pptpdServerPid);
        rut_doSystemAction( __FUNCTION__, cmdline);
    }
    else
    {
        cmsLog_error("unable to read pid from pptpdServerPidFile");
        ret = CMSRET_INTERNAL_ERROR;
        return ret;
    }


    /* stop_dev2 removes configuration files, but pptpdServerPppOptionFile is no longer used/created in accel-ppp */
    retVal = remove(pptpdServerPidFile);
    if (retVal != 0)
    {
        cmsLog_error("unable to remove pptpdServerPidFile");
    }  
  
    retVal = remove(pptpdServerConfFile);
    if (retVal != 0)
    {
        cmsLog_error("unable to remove pptpdServerConfFile");
    }
    
    retVal = remove(pptpdServerSecrets);
    if (retVal != 0)
    {
        cmsLog_error("unable to remove pptpdServerSecrets");
    }

   return ret;
}

#endif /* DMP_X_BROADCOM_COM_PPTPNS_2 */
