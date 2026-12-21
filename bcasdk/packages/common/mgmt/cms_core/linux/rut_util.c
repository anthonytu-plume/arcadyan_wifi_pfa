/***********************************************************************
 *
 *  Copyright (c) 2008  Broadcom Corporation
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
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <ctype.h>
#include <net/if.h>
#include <net/route.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <signal.h>
#include <netinet/in.h>
#include <arpa/inet.h>


#include "odl.h"
#include "cms_core.h"
#include "cms_qdm.h"
#include "cms_util.h"
#include "cms_msg.h"
#include "cms_msg_pubsub.h"
#include "cms_math.h"
#include "rut_util.h"
#include "rut_lan.h"
#include "rut_wan.h"
#include "rut_qos.h"
#include "prctl.h"
#include "cms_actionlog.h"

#ifdef SUPPORT_RDPA
#include "rdpactl_api.h"
#endif

CmsRet rut_validateObjects(const void *newObj, const void *currObj)
{

   cmsLog_debug("newObj=%p, currObj=%p\n", newObj, currObj);

   if (currObj == NULL && newObj == NULL)
   {
      cmsLog_error("Both obj are NULL");
      return CMSRET_INVALID_PARAM_VALUE;
   }

   return CMSRET_SUCCESS;
}

/* Helper function to detect stderr redirection to /dev/null */
static UBOOL8 isStderrRedirectedToNull(const char* cmd)
{
   if (!cmd) return FALSE;

   // Check for stderr redirection patterns
   if (cmsUtl_strstr(cmd, "2>/dev/null") ||
       cmsUtl_strstr(cmd, "2> /dev/null") ||
       cmsUtl_strstr(cmd, "&>/dev/null") ||
       cmsUtl_strstr(cmd, "&> /dev/null") ||
       (cmsUtl_strstr(cmd, ">/dev/null") && cmsUtl_strstr(cmd, "2>&1")) ||
       (cmsUtl_strstr(cmd, "> /dev/null") && cmsUtl_strstr(cmd, "2>&1")) ||
       (cmsUtl_strstr(cmd, "1>/dev/null") && cmsUtl_strstr(cmd, "2>&1")) ||
       (cmsUtl_strstr(cmd, "1> /dev/null") && cmsUtl_strstr(cmd, "2>&1"))) {
      return TRUE;
   }

   return FALSE;
}

static UBOOL8 isStdoutRedirectedToNull(const char* cmd)
{
   if (!cmd) return FALSE;

   // Check for stdout redirection patterns
   if (cmsUtl_strstr(cmd, ">/dev/null") ||
       cmsUtl_strstr(cmd, "> /dev/null") ||
       cmsUtl_strstr(cmd, "1> /dev/null") ||
       cmsUtl_strstr(cmd, "&>/dev/null") ||
       cmsUtl_strstr(cmd, "&> /dev/null"))
   {
      return TRUE;
   }

   return FALSE;
}

/* Enhanced function to remove redirection from command string */
static char* removeRedirection(const char* cmd)
{
   if (!cmd) return NULL;

   char* result = cmsMem_strdup(cmd);
   if (!result) return NULL;

   const char* patterns[] = {
      // Order matters - remove longer patterns first
      ">/dev/null 2>&1",
      "> /dev/null 2>&1",
      "2>&1 >/dev/null",
      "2>&1 > /dev/null",
      "1>/dev/null 2>&1",
      "1> /dev/null 2>&1",
      "2>&1 1>/dev/null",
      "2>&1 1> /dev/null",
      "&> /dev/null",
      "2> /dev/null",
      "1> /dev/null",
      "&>/dev/null",
      "2>/dev/null",
      "1>/dev/null",
      "> /dev/null",
      ">/dev/null",
      NULL
   };

   for (int i = 0; patterns[i]; i++) {
      char* pos = result;
      char* lookback;
      while ((pos = cmsUtl_strstr(pos, patterns[i])) != NULL) {
         // Check if this is a complete redirection (not part of a filename)
         char* start = pos;
         char* end = pos + strlen(patterns[i]);

         // Check if it's at the beginning or preceded by whitespace
         if (start > result && !isspace(*(start - 1))) {
            pos = end;
            continue;
         }

         // Check if it's at the end or followed by whitespace/end
         if (*end != '\0' && !isspace(*end)) {
            pos = end;
            continue;
         }

         // Remove the pattern
         memmove(start, end, strlen(end) + 1);

         // Trim spaces around the removal point
         lookback = start - 1;
         while (lookback > result && isspace(*lookback)) {
            --lookback;
         }
         if (lookback != start - 1) {
            memmove(lookback + 1, start, strlen(start) + 1);
            start = lookback + 1;
         }
         pos = start;
      }
   }

   // Trim trailing spaces
   char* end = result + strlen(result) - 1;
   while (end > result && isspace(*end)) {
      *end = '\0';
      end--;
   }

   return result;
}

/* Helper function to normalize command string by removing excess spaces */
static char* normalizeSpaces(const char* cmd)
{
   if (!cmd) return NULL;

   char* result = cmsMem_alloc(strlen(cmd) + 1, ALLOC_ZEROIZE);
   if (!result) return NULL;

   const char* src = cmd;
   char* dst = result;
   int in_space = 0;

   // Skip leading spaces
   while (*src && isspace(*src)) {
      src++;
   }

   // Copy characters, collapsing multiple spaces into single space
   while (*src) {
      if (isspace(*src)) {
         if (!in_space) {
            *dst++ = ' ';
            in_space = 1;
         }
      } else {
         *dst++ = *src;
         in_space = 0;
      }
      src++;
   }

   // Remove trailing space if any
   if (dst > result && *(dst-1) == ' ') {
      dst--;
   }

   *dst = '\0';
   return result;
}

/* Converts a commands string to an array of string to be used by execv and return
* the pointer to the array and fills the array size.
*
* CALLER NEEDS TO MAKE COPY OF cmdString and FREE THE ARRAY POINTER
*/
static char** strToArray(char* cmdString, char separator, SINT32 *arrayCount)
{
   char** retArray = NULL;
   SINT32 arrayLen=0;
   char* c=NULL;

   if (cmdString == NULL || separator == '\0')
   {
      /* Invalid parameters */
      cmsLog_error("Invalid param");
      return retArray;
   }

   /* First calculate number of array */
   c = cmdString;
   while (*c != '\0')
   {
      if (*c == separator)
      {
         arrayLen++;
         c++;
         /* skip extra space here */
         while (*c == separator)
         {
            c++;
         }
      }
      else
      {
         c++;
      }
   }

   arrayLen = arrayLen + 1;
   retArray = cmsMem_alloc((arrayLen + 1) * sizeof(*retArray), ALLOC_ZEROIZE);
   retArray[arrayLen] = NULL;

   /* Now parse the string again to fill in the array */
   c = cmdString;
   retArray[0] = cmdString;
   arrayLen = 1;

   while (*c != '\0')
   {
      if (*c == separator)
      {
         *c = '\0';
         c++;
         /* skip extra space here */
         while (*c == separator)
         {
            c++;
         }
         retArray[arrayLen++] = &c[0];
      }
      else
      {
         c++;
      }
   }

   if (arrayCount != NULL )
   {
      /* if last parameter in the retArray is "" (like from the calls from rutIpt_setupFirewallForDHCPv6,
      *  it should be removed.  Otherwise, execv will not run correctly.
      */
      if (arrayLen > 0 && !cmsUtl_strcmp(retArray[arrayLen-1], ""))
      {
         retArray[--arrayLen] = NULL;
         *arrayCount = arrayLen;
      }
      else
      {
         *arrayCount = arrayLen + 1;
      }
   }
   return retArray;
}


void rut_doSystemAction(const char* from, char *cmd)
{
   cmsLog_debug("%s -- %s", from, cmd);
   calLog_shell("%s\n", cmd);

   /* For last char is '&', do a system call so that the call will
   * not be blocked.
   */
   if (cmsUtl_strstr(cmd, "&"))
   {
      SINT32 strEnd = cmsUtl_strlen(cmd)-1;
      SINT32 i;

      /* skip trailing spaces */
      for (i=strEnd; i > 0; i--)
      {
         if (cmd[i] == ' ')
         {
            cmsLog_notice("skip end space");
            continue;
         }

         if (cmd[i] == '&')
         {
            int __unused_ret __attribute__((unused));
            cmsLog_notice("None blocking system call on %s ", cmd);
            __unused_ret = system(cmd);
            return;
         }
         break;
      }
   }

   /* For this two types of commands, use prctl_runCommandInShellBlocking which is a little faster than system()
   * 1). NOT redirect to /dev/null
   * 2). and other special char like single and double quotation mark, backticks, ampersand, wildcard, and parentheses and brackets
   */
   if (((cmsUtl_strstr(cmd, ">") && !cmsUtl_strstr(cmd, "/dev/null"))) ||
       (cmd[0] == '/') ||
       (cmsUtl_strstr(cmd, "?")) ||
       (cmsUtl_strstr(cmd, "??")) ||
       (cmsUtl_strstr(cmd, "'")) ||
       (cmsUtl_strstr(cmd, "\"")) ||
       (cmsUtl_strstr(cmd, "@")) ||
       (cmsUtl_strstr(cmd, "*")) ||
       (cmsUtl_strstr(cmd, ")")) ||
       (cmsUtl_strstr(cmd, "(")) ||
       (cmsUtl_strstr(cmd, "]")) ||
       (cmsUtl_strstr(cmd, "[")))
   {
      /* if there is any redirection, use the system call */
      cmsLog_notice("%s use prctl_runCommandInShellBlocking", cmd);
      prctl_runCommandInShellBlocking(cmd);
   }
   else
   {
      char **cmdArray=NULL;
      char cmdBuf[BUFLEN_1024]={0};
      SINT32 cmdCount;
      SINT32 pid;
      char programWithPath[BUFLEN_1024]={0};

      pid = fork ();
      if (pid != 0)
      {
         int status = 0;

         // Parent waits for child to exit.
         waitpid(pid, &status, 0);
         cmsLog_notice("execv exited with status = %d", status);
      }
      else
      {
          /* Normalize command string to handle multiple spaces in redirection patterns
           * e.g., "cmd  2>&1     >/dev/null" becomes "cmd 2>&1 >/dev/null"
           */
          char* normalized_cmd = normalizeSpaces(cmd);
          char* clean_cmd = NULL;

          /* Check if this is a redirection to /dev/null */
          if (normalized_cmd)
          {
              if (isStderrRedirectedToNull(normalized_cmd) || isStdoutRedirectedToNull(normalized_cmd))
              {
                  clean_cmd = removeRedirection(normalized_cmd);

                  if (isStderrRedirectedToNull(normalized_cmd))
                  {
                      if (!freopen("/dev/null", "w", stderr))
                      {
                          perror("Failed to open /dev/null!");
                          exit(1);
                      }
                  }

                  if (isStdoutRedirectedToNull(normalized_cmd))
                  {
                      if (!freopen("/dev/null", "w", stdout))
                      {
                          perror("Failed to open /dev/null!");
                          exit(1);
                      }
                  }
              }
              else
              {
                  clean_cmd = cmsMem_strdup(normalized_cmd);
              }

              if (!clean_cmd)
              {
                 cmsLog_error("Failed to remove redirection from command: %s", cmd);
                 cmsMem_free(normalized_cmd);
                 /* MUST use exit(1) instead of return in child process to prevent ghost processes */
                 exit(1);
              }
          }
          else
          {
              clean_cmd = cmsMem_strdup(cmd);
          }

          if (normalized_cmd) {
              cmsMem_free(normalized_cmd);
          }

          if (!clean_cmd) {
              cmsLog_error("Failed to process command: %s", cmd);
              /* MUST use exit(1) instead of return in child process to prevent ghost processes */
              exit(1);
          }

          cmsUtl_strncpy(cmdBuf, clean_cmd, sizeof(cmdBuf));
          cmsMem_free(clean_cmd);
          if ((cmdArray = strToArray(cmdBuf, ' ', &cmdCount)) == NULL)
          {
             cmsLog_error("Failed to parse string to array.");
             /* MUST use exit(1) instead of return in child process to prevent ghost processes */
             exit(1);
          }


         cmsUtl_strcpy(programWithPath, cmdArray[0]);

         cmsLog_notice("programWithPath %s", programWithPath);
         // instead of execv, use execvp so we search for the executable
         // using the system PATH env var.  Useful when porting this code
         // to other systems.
         execvp(programWithPath,  &cmdArray[0]);
         perror("execv");
         cmsLog_error("execv failed! --[%s]", cmd );
         cmsMem_free(cmdArray);
         exit(1);
      }

      /* 
       * Do NOT free cmdArray here.
       * cmdArray is allocated in the child process (after fork).
       * The parent process's cmdArray is always NULL.
       * When the child process exits or calls execvp, its memory is automatically reclaimed by the OS.
       * Calling free here in the parent process is essentially free(NULL) and logically incorrect.
       */
      // cmsMem_free(cmdArray);
   }
}


CmsRet rut_doSystemActionWithTimeout(const char* from, char *cmd)
{
   CmsRet ret = CMSRET_SUCCESS;
   int rc = 0;

   cmsLog_debug("%s -- %s", from, cmd);
   calLog_shell("%s\n", cmd);

   cmsLog_debug("%s use prctl_runCommandInShellWithTimeout", cmd);
   rc = prctl_runCommandInShellWithTimeout(cmd);
   if (rc == -1)
   {
      ret = CMSRET_TIMED_OUT;
   }
   return ret;
}




CmsRet rut_getBCastFromIpSubnetMask(char* inIpStr, char* inSubnetMaskStr, char *outBcastStr)
{
   struct in_addr ip;
   struct in_addr subnetMask;
   struct in_addr bCast;
   CmsRet ret = CMSRET_SUCCESS;

   if (inIpStr == NULL || inSubnetMaskStr == NULL || outBcastStr == NULL)
   {
      return CMSRET_INVALID_ARGUMENTS;
   }

   ip.s_addr = inet_addr(inIpStr);
   subnetMask.s_addr = inet_addr(inSubnetMaskStr);
   bCast.s_addr = ip.s_addr | ~subnetMask.s_addr;
   strcpy(outBcastStr, inet_ntoa(bCast));

   return ret;

}


#if defined(DMP_BASELINE_1)
/*
 * These functions which deal with incrementing and decrementing number of
 * objects use TR98 objects in their switch statements so they are applicable
 * to Legacy TR98 mode and Hybrid TR98+TR181 mode.
 * TR181 objects will have their own set of count increment/decrement funcs.
 */

#ifdef DMP_DEVICEASSOCIATION_1
void rut_modifyNumManageableDevices(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_MANAGEMENT_SERVER,
                        MDMOID_MANAGEABLE_DEVICE,
                        iidStack,
                        delta);
}
#endif


void rut_modifyNumLanDev(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_IGD,
                        MDMOID_LAN_DEV,
                        iidStack,
                        delta);
}


void rut_modifyNumWanDev(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_IGD,
                        MDMOID_WAN_DEV,
                        iidStack,
                        delta);
}


void rut_modifyNumEthIntf(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_LAN_DEV,
                        MDMOID_LAN_ETH_INTF,
                        iidStack,
                        delta);
}

void rut_modifyNumUsbIntf(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_LAN_DEV,
                        MDMOID_LAN_USB_INTF,
                        iidStack,
                        delta);
}

void rut_modifyNumWlanConf(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_LAN_DEV,
                        MDMOID_LAN_WLAN,
                        iidStack,
                        delta);
}

void rut_modifyNumEponIntf(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_LAN_DEV,
                        MDMOID_LAN_EPON_INTF,
                        iidStack,
                        delta);
}

void rut_modifyNumLanIpIntf(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_LAN_HOST_CFG,
                        MDMOID_LAN_IP_INTF,
                        iidStack,
                        delta);
}


void rut_modifyNumLanHosts(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_LAN_HOSTS,
                        MDMOID_LAN_HOST_ENTRY,
                        iidStack,
                        delta);
}


void rut_modifyNumWanConn(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_WAN_DEV,
                        MDMOID_WAN_CONN_DEVICE,
                        iidStack,
                        delta);
}


void rut_modifyNumIpConn(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_WAN_CONN_DEVICE,
                        MDMOID_WAN_IP_CONN,
                        iidStack,
                        delta);
}


void rut_modifyNumPppConn(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_WAN_CONN_DEVICE,
                        MDMOID_WAN_PPP_CONN,
                        iidStack,
                        delta);
}


void rut_modifyNumIpPortMapping(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_WAN_IP_CONN,
                        MDMOID_WAN_IP_CONN_PORTMAPPING,
                        iidStack,
                        delta);
}



void rut_modifyNumPppPortMapping(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_WAN_PPP_CONN,
                        MDMOID_WAN_PPP_CONN_PORTMAPPING,
                        iidStack,
                        delta);
}


void rut_modifyNumL3Forwarding(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_L3_FORWARDING,
                        MDMOID_L3_FORWARDING_ENTRY,
                        iidStack,
                        delta);
}


#ifdef DMP_BRIDGING_1

void rut_modifyNumL2Bridging(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_L2_BRIDGING,
                        MDMOID_L2_BRIDGING_ENTRY,
                        iidStack,
                        delta);
}

void rut_modifyNumL2BridgingFilter(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_L2_BRIDGING,
                        MDMOID_L2_BRIDGING_FILTER,
                        iidStack,
                        delta);
}

void rut_modifyNumL2BridgingIntf(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_L2_BRIDGING,
                        MDMOID_L2_BRIDGING_INTF,
                        iidStack,
                        delta);
}

#endif /* DMP_BRIDGING_1 */


#ifdef DMP_QOS_1

void rut_modifyNumQMgmtQueue(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_Q_MGMT,
                        MDMOID_Q_MGMT_QUEUE,
                        iidStack,
                        delta);
}

void rut_modifyNumQMgmtPolicer(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_Q_MGMT,
                        MDMOID_Q_MGMT_POLICER,
                        iidStack,
                        delta);
}

void rut_modifyNumQMgmtClassification(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_Q_MGMT,
                        MDMOID_Q_MGMT_CLASSIFICATION,
                        iidStack,
                        delta);
}

#endif /* DMP_QOS_1 */

#ifdef DMP_PERIODICSTATSBASE_1
void rut_modifyNumSampleSets(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_PERIODIC_STAT,
                        MDMOID_SAMPLE_SET,
                        iidStack,
                        delta);
}

void rut_modifyNumParameters(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_SAMPLE_SET,
                        MDMOID_SAMPLE_PARAMETER,
                        iidStack,
                        delta);
}
#endif

void rut_modifyNumVendorConfigFiles(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_IGD_DEVICE_INFO,
                        MDMOID_VENDOR_CONFIG_FILE,
                        iidStack,
                        delta);
}


void rut_modifyNumGeneric(MdmObjectId ancestorOid,
                          MdmObjectId decendentOid,
                          const InstanceIdStack *iidStack,
                          SINT32 delta)
{
   InstanceIdStack ancestorIidStack = *iidStack;
   void *mdmObj=NULL;
   UINT32 *num;
   CmsRet ret;

   if (mdmShmCtx->inMdmInit)
   {
      /*
       * During system startup, we might have loaded from a config file.
       * The config file already contains the correct count of these objects.
       * So don't update the count in the parent object.
       */
      cmsLog_debug("don't update count in oid %d for new object oid %d (delta=%d)",
                   ancestorOid, decendentOid, delta);
      return;
   }

   ret = cmsObj_getAncestorFlags(ancestorOid, decendentOid, &ancestorIidStack, OGF_NO_VALUE_UPDATE, (void **) &mdmObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not find ancestor obj %d (decendent oid %d) iidStack=%s",
                   ancestorOid, decendentOid,
                   cmsMdm_dumpIidStack(iidStack));
      return;
   }

   switch (decendentOid)
   {
#ifdef DMP_DEVICEASSOCIATION_1
   case MDMOID_MANAGEABLE_DEVICE:
      num = &(((_ManagementServerObject *) mdmObj)->manageableDeviceNumberOfEntries);
      break;
#endif

   case MDMOID_LAN_DEV:
      num = &(((_IGDObject *) mdmObj)->LANDeviceNumberOfEntries);
      break;

   case MDMOID_WAN_DEV:
      num = &(((_IGDObject *) mdmObj)->WANDeviceNumberOfEntries);
      break;

   case MDMOID_LAN_ETH_INTF:
      num = &(((_LanDevObject *) mdmObj)->LANEthernetInterfaceNumberOfEntries);
      break;

   case MDMOID_LAN_USB_INTF:
      num = &(((_LanDevObject *) mdmObj)->LANUSBInterfaceNumberOfEntries);
      break;
#ifdef DMP_X_BROADCOM_COM_EPON_1
   case MDMOID_LAN_EPON_INTF:
      num = &(((_LanDevObject *) mdmObj)->X_BROADCOM_COM_LANEponInterfaceNumberOfEntries);
      break;
#endif
   case MDMOID_LAN_WLAN:
      num = &(((_LanDevObject *) mdmObj)->LANWLANConfigurationNumberOfEntries);
      break;

   case MDMOID_LAN_IP_INTF:
      num = &(((_LanHostCfgObject *) mdmObj)->IPInterfaceNumberOfEntries);
      break;

   case MDMOID_LAN_HOST_ENTRY:
      num = &(((_LanHostsObject *) mdmObj)->hostNumberOfEntries);
      break;

   case MDMOID_WAN_CONN_DEVICE:
      num = &(((_WanDevObject *) mdmObj)->WANConnectionNumberOfEntries);
      break;

   case MDMOID_WAN_IP_CONN:
      num = &(((_WanConnDeviceObject *) mdmObj)->WANIPConnectionNumberOfEntries);
      break;

   case MDMOID_WAN_PPP_CONN:
      num = &(((_WanConnDeviceObject *) mdmObj)->WANPPPConnectionNumberOfEntries);
      break;

   case MDMOID_WAN_IP_CONN_PORTMAPPING:
      num = &(((_WanIpConnObject *) mdmObj)->portMappingNumberOfEntries);
      break;

   case MDMOID_WAN_PPP_CONN_PORTMAPPING:
      num = &(((_WanPppConnObject *) mdmObj)->portMappingNumberOfEntries);
      break;

   case MDMOID_L3_FORWARDING_ENTRY:
      num = &(((_L3ForwardingObject *) mdmObj)->forwardNumberOfEntries);
      break;

#ifdef DMP_BRIDGING_1
   case MDMOID_L2_BRIDGING_ENTRY:
      num = &(((_L2BridgingObject *) mdmObj)->bridgeNumberOfEntries);
      break;

   case MDMOID_L2_BRIDGING_FILTER:
      num = &(((_L2BridgingObject *) mdmObj)->filterNumberOfEntries);
      break;

   case MDMOID_L2_BRIDGING_INTF:
      num = &(((_L2BridgingObject *) mdmObj)->availableInterfaceNumberOfEntries);
      break;
#endif

#ifdef DMP_QOS_1
   case MDMOID_Q_MGMT_QUEUE:
      num = &(((_QMgmtObject *) mdmObj)->queueNumberOfEntries);
      break;

   case MDMOID_Q_MGMT_POLICER:
      num = &(((_QMgmtObject *) mdmObj)->policerNumberOfEntries);
      break;

   case MDMOID_Q_MGMT_CLASSIFICATION:
      num = &(((_QMgmtObject *) mdmObj)->classificationNumberOfEntries);
      break;
#endif

#ifdef DMP_PERIODICSTATSBASE_1
   case MDMOID_SAMPLE_SET:
      num = &(((_PeriodicStatObject *) mdmObj)->sampleSetNumberOfEntries);
      break;


   case MDMOID_SAMPLE_PARAMETER:
      num = &(((_SampleSetObject *) mdmObj)->parameterNumberOfEntries);
      break;
#endif

   case MDMOID_VENDOR_CONFIG_FILE:
      num = &(((_IGDDeviceInfoObject *) mdmObj)->vendorConfigFileNumberOfEntries);
      break;

      /* these are device2 objects that applies to both TR98 and TR181 */
#ifdef DMP_DEVICE2_XMPPBASIC_1
   case MDMOID_DEV2_XMPP_CONN:
      num = &(((Dev2XmppObject*) mdmObj)->connectionNumberOfEntries);
      break;
#endif
#ifdef DMP_DEVICE2_XMPPADVANCED_1
   case MDMOID_DEV2_XMPP_CONN_SERVER:
      num = &(((Dev2XmppConnObject*) mdmObj)->serverNumberOfEntries);
      break;
#endif

#ifdef DMP_DEVICE2_SM_BASELINE_1
   case MDMOID_EXEC_ENV:
      num = &(((_SwModulesObject *) mdmObj)->execEnvNumberOfEntries);
      break;

   case MDMOID_DU:
      num = &(((_SwModulesObject *) mdmObj)->deploymentUnitNumberOfEntries);
      break;

   case MDMOID_EU:
      num = &(((_SwModulesObject *) mdmObj)->executionUnitNumberOfEntries);
      break;

   case MDMOID_BUS_OBJECT_PATH:
      num = &(((_BusObject *) mdmObj)->objectPathNumberOfEntries);
      break;

   case MDMOID_BUS_INTERFACE:
      num = &(((_BusObjectPathObject *) mdmObj)->interfaceNumberOfEntries);
      break;

   case MDMOID_BUS_METHOD:
      num = &(((_BusInterfaceObject *) mdmObj)->methodNumberOfEntries);
      break;

   case MDMOID_BUS_SIGNAL:
      num = &(((_BusInterfaceObject *) mdmObj)->signalNumberOfEntries);
      break;

   case MDMOID_BUS_PROPERTY:
      num = &(((_BusInterfaceObject *) mdmObj)->propertyNumberOfEntries);
      break;

   case MDMOID_BUS_CLIENT_PRIVILEGE:
      num = &(((_BusClientObject *) mdmObj)->privilegeNumberOfEntries);
      break;
#endif

#ifdef DMP_X_BROADCOM_COM_CONTAINER_1
   case MDMOID_CONTAINER_INFO:
      num = &(((_ContainerObject *) mdmObj)->containerNumberOfEntries);
      break;
#endif


#ifdef DMP_DEVICE2_ETHLAG_1
   case MDMOID_LA_G:
      num = &(((Dev2EthernetObject *) mdmObj)->LAGNumberOfEntries);
      break;
#endif

#ifdef DMP_X_BROADCOM_COM_CABLEDIAGNOSTICS_1
   case MDMOID_DEV2_CABLE_DIAG_PER_INTERFACE_RESULT:
      num = &(((Dev2CableDiagObject *) mdmObj)->perInterfaceResultNumberOfEntries);
      break;
#endif


   default:
      cmsLog_error("cannot handle oid %d", decendentOid);
      cmsObj_free(&mdmObj);
      return;
   }

   if ((delta < 0) &&
       (((UINT32) (delta * -1)) > *num))
   {
      cmsLog_error("underflow detected for %s %s, delta=%d num=%d",
                   mdm_oidToGenericPath(ancestorOid),
                   cmsMdm_dumpIidStack(&ancestorIidStack),
                   delta, *num);
   }
   else
   {
      *num += delta;

      if ((ret = cmsObj_set(mdmObj, &ancestorIidStack)) != CMSRET_SUCCESS)
      {
         cmsLog_error("set on %s %s failed, ret=%d",
                      mdm_oidToGenericPath(ancestorOid),
                      cmsMdm_dumpIidStack(&ancestorIidStack),
                      ret);
      }
   }

   cmsObj_free(&mdmObj);

   return;
}

#endif  /* DMP_BASELINE_1 */




UINT32 rut_sendMsgToOmcid(CmsMsgType msgType, void *msgData, UINT32 msgDataLen)
{
   UBOOL8 event=FALSE;
   UBOOL8 request=TRUE;
   UBOOL8 getReply=FALSE;
   UINT32 wordData=0;

   return (rut_sendMsgCommon(EID_OMCID, msgType, wordData,
                             event, request, getReply,
                             msgData, msgDataLen));
}


UINT32 rut_sendMsgToSmd(CmsMsgType msgType, UINT32 wordData,
                        const void *msgData, UINT32 msgDataLen)
{
   UBOOL8 event=FALSE;
   UBOOL8 request=TRUE;
   UBOOL8 getReply=TRUE;

   return (rut_sendMsgCommon(EID_SMD, msgType, wordData,
                             event, request, getReply,
                             msgData, msgDataLen));
}


UINT32 rut_sendEventMsgToSmd(CmsMsgType msgType, UINT32 wordData,
                             const void *msgData, UINT32 msgDataLen)
{
   UBOOL8 event=TRUE;
   UBOOL8 request=FALSE;
   UBOOL8 getReply=FALSE;

   return (rut_sendMsgCommon(EID_SMD, msgType, wordData,
                             event, request, getReply,
                             msgData, msgDataLen));
}


CmsRet rut_sendMsgToSsk(CmsMsgType msgType, UINT32 wordData,
                        const void *msgData, UINT32 msgDataLen)
{
   UBOOL8 event=FALSE;
   UBOOL8 request=TRUE;
   UBOOL8 getReply=FALSE;

   return ((CmsRet) rut_sendMsgCommon(EID_SSK, msgType, wordData,
                                     event, request, getReply,
                                     msgData, msgDataLen));
}


CmsRet rut_sendEventMsgToSsk(CmsMsgType msgType, UINT32 wordData,
                             const void *msgData, UINT32 msgDataLen)
{
   UBOOL8 event=TRUE;
   UBOOL8 request=FALSE;
   UBOOL8 getReply=FALSE;

   return ((CmsRet) rut_sendMsgCommon(EID_SSK, msgType, wordData,
                                     event, request, getReply,
                                     msgData, msgDataLen));
}


CmsRet rut_sendKeyValueEventToSysDirectory(const char *key, const char *value)
{
   UBOOL8 event=TRUE;
   UBOOL8 request=FALSE;
   UBOOL8 getReply=FALSE;
   UINT32 msgType=CMS_MSG_PUBLISH_EVENT;
   UINT32 wordData=PUBSUB_EVENT_KEY_VALUE;
   UINT32 valueLen=1;  // if null value, still include null term char.
   UINT32 msgDataLen=0;
   PubSubKeyValueMsgBody *msgData=NULL;
   CmsRet ret=CMSRET_INVALID_ARGUMENTS;

   if (key == NULL)
   {
      cmsLog_error("Null key");
      return CMSRET_INVALID_ARGUMENTS;
   }

   cmsLog_debug("Entered: key=%s value=%s", key, value);

   if (value != NULL)
   {
      valueLen += strlen(value);
   }
   msgDataLen = sizeof(PubSubKeyValueMsgBody) + valueLen;
   msgData = (PubSubKeyValueMsgBody *) cmsMem_alloc(msgDataLen, ALLOC_ZEROIZE);
   if (msgData == NULL)
   {
      cmsLog_error("Alloc of %d bytes failed", msgDataLen);
      return CMSRET_RESOURCE_EXCEEDED;
   }
   snprintf(msgData->key, sizeof(msgData->key), "%s", key);
   msgData->valueLen = valueLen;
   if (valueLen > 1)
   {
      memcpy((char *)(msgData+1), value, valueLen);
   }

   ret = rut_sendMsgCommon(EID_SYSMGMT_MD, msgType, wordData,
                           event, request, getReply,
                           (void *) msgData, msgDataLen);

   CMSMEM_FREE_BUF_AND_NULL_PTR(msgData);

   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("send failed, ret=%d", ret);
   }
   return ret;
}


UINT32 rut_sendMsgCommon(CmsEntityId dst, CmsMsgType msgType, UINT32 wordData,
                       UBOOL8 event, UBOOL8 request, UBOOL8 getReply,
                       const void *msgData, UINT32 msgDataLen)
{
   UINT32 ret;
   CmsMsgHeader *msg;
   char *data;
   void *msgBuf;
   void *msgHandle = cmsMdm_getThreadMsgHandle();

   cmsLog_debug("dst=0x%" PRIx64 " msgType=0x%x wordData=0x%x event=%d request=%d len=%d",
                 dst, msgType, wordData, event, request, msgDataLen);

   if (!event && !request)
   {
      cmsLog_error("Either event or request must be set!");
      return CMSRET_INVALID_ARGUMENTS;
   }

   if (event && request)
   {
      cmsLog_error("event and request cannot both be set!");
      return CMSRET_INVALID_ARGUMENTS;
   }

   if (getReply && !request)
   {
       cmsLog_error("getReply can only be set for cms request only!");
       return CMSRET_INVALID_ARGUMENTS;
   }

   /* for msg with user data */
   if (msgData != NULL && msgDataLen != 0)
   {
      msgBuf = cmsMem_alloc(sizeof(CmsMsgHeader) + msgDataLen, ALLOC_ZEROIZE);
   }
   else
   {
      msgBuf = cmsMem_alloc(sizeof(CmsMsgHeader), ALLOC_ZEROIZE);
   }

   if (msgBuf == NULL)
   {
      cmsLog_error("message allocation failed");
      return CMSRET_INTERNAL_ERROR;
   }

   msg = (CmsMsgHeader *)msgBuf;

   /* initialize some common fields */
   msg->src = cmsMsg_getHandleEid(msgHandle);
   msg->dst = dst;
   msg->flags_request = request;
   msg->flags_event = event;
   msg->type = msgType;
   msg->wordData = wordData;

   if (msgData != NULL && msgDataLen != 0)
   {
      data = (char *) (msg + 1);
      msg->dataLength = msgDataLen;
      memcpy(data, msgData, msgDataLen);
   }

   if (getReply)
   {
      cmsLog_debug("calling sendAndGetReply for msg 0x%x to 0x%" PRIx64,
                    msgType, dst);
      /*
       * Note that for RESTART_PPP and RESTART_DHCP msg, the returned
       * value is the pid of the newly started process, not a CmsRet code.
       */
      ret = cmsMsg_sendAndGetReply(msgHandle, msg);
   }
   else
   {
      cmsLog_debug("calling send for msg 0x%x to 0x%" PRIx64, msgType, dst);
      ret = cmsMsg_send(msgHandle, msg);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msgBuf);

   cmsLog_debug("Exit, ret=%d", ret);
   return ret;
}



void rut_sendReloadMsgToDhcpd(void)
{
   CmsMsgHeader msg=EMPTY_MSG_HEADER;
   void *msgHandle = cmsMdm_getThreadMsgHandle();
   CmsRet ret;

   if (qdmIpIntf_isAllBridgeWanServiceLocked())
   {
      cmsLog_debug("All bridge configuration and no need to send msg to dhcpd");
      return;
   }

   if (rutLan_isDhcpdEnabled() == FALSE)
   {
      cmsLog_debug("dhcpd is disabled and dhcpd will not be launched");
      return;
   }


   msg.type = CMS_MSG_DHCPD_RELOAD;
   msg.src = cmsMsg_getHandleEid(msgHandle);
   msg.dst = EID_DHCPD;
   msg.flags_event = 1;

   /*  NOTE: if dhcpd is not in the system, it will be launched to receive this message */
   if ((ret = cmsMsg_send(msgHandle, &msg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not send DHCPD_RELOAD msg to dhcpd, ret=%d", ret);
   }
   else
   {
      cmsLog_debug("CMS_MSG_DHCPD_RELOAD sent successfully");
   }

   return;
}


// This function should be inside rut_wan, rut_dsl, or rut_ppp but due to
// various ifdef problems, it has to be made globally available.
CmsRet rutDsl_configPPPoA(const char *cmdLineIn, const char *baseIfName, SINT32 *pppPid)
{
   SINT32 pid=CMS_INVALID_PID;
   CmsRet ret=CMSRET_SUCCESS;
   char cmdLine[BUFLEN_256]={0};

   cmsUtl_strlcpy(cmdLine, cmdLineIn, sizeof(cmdLine));

   cmsLog_debug("pppoe string=%s on base interface %s", cmdLine, baseIfName);

   pid = rut_sendMsgToSmd(CMS_MSG_START_APP, EID_PPP, cmdLine, strlen(cmdLine)+1);
   if (pid == CMS_INVALID_PID)
   {
      cmsLog_error("Failed to start pppoe.");
      ret = CMSRET_INTERNAL_ERROR;
   }
   else
   {
      cmsLog_debug("Restart pppoe msg sent, new pppoe pid=%d", pid);
      *pppPid =pid;
   }

   cmsLog_debug("ret %d, pppPid %d", ret, *pppPid);
   return ret;
}


UBOOL8 rut_getIfAddr(const char *devname, char* ip)
{
   SINT32 skfd;
   struct ifreq intf;
   char *ptr;
   UBOOL8 ret = FALSE;

   if ((skfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
   {
      return ret;
   }

   cmsUtl_strlcpy(intf.ifr_name, devname, sizeof(intf.ifr_name));

   if (ioctl(skfd, SIOCGIFADDR, &intf) != -1)
   {
      if ((ptr = inet_ntoa(((struct sockaddr_in *)(&(intf.ifr_dstaddr)))->sin_addr)) != NULL)
      {
         strcpy(ip, ptr);
         ret = TRUE;
      }
   }
   close(skfd);

   return ret;
}


UBOOL8 rut_getIfMask(const char *devname, char* ip)
{
   SINT32  skfd;
   UBOOL8  ret = FALSE;
   struct ifreq intf;
   char *ptr;

   if ((skfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
   {
      return ret;
   }

   cmsUtl_strlcpy(intf.ifr_name, devname, sizeof(intf.ifr_name));

   if (ioctl(skfd, SIOCGIFNETMASK, &intf) != -1)
   {
      if ((ptr = inet_ntoa(((struct sockaddr_in *)(&(intf.ifr_netmask)))->sin_addr)) != NULL)
      {
         strcpy(ip, ptr);
         ret = TRUE;
      }
   }
   close(skfd);

   return ret;
}

UBOOL8 rut_getIfSubnet(const char *devname, char* ipSubnet)
{
   char *ptr;
   char ipaddr[BUFLEN_32], netmask[BUFLEN_32];
   struct in_addr ip, mask, subnet;
   UBOOL8 ret = FALSE;

   memset(&ip, 0, sizeof(ip));
   memset(&mask, 0, sizeof(mask));
   memset(&subnet, 0, sizeof(subnet));

   if (rut_getIfAddr(devname, ipaddr) && rut_getIfMask(devname, netmask))
   {
      if (inet_aton(ipaddr, &ip) && inet_aton(netmask, &mask))
      {
         subnet.s_addr = ip.s_addr & mask.s_addr;
         if ((ptr = inet_ntoa(subnet)) != NULL)
         {
            strcpy(ipSubnet, ptr);
            ret = TRUE;
         }
      }
   }

   return ret;
}


UBOOL8 rut_getIfDestAddr(char *devname, char* ip)
{
   SINT32 skfd;
   UBOOL8 ret = FALSE;
   struct ifreq intf;
   char *ptr;

   if ((skfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
   {
     return ret;
   }

   cmsUtl_strlcpy(intf.ifr_name, devname, sizeof(intf.ifr_name));

   if (ioctl(skfd, SIOCGIFDSTADDR, &intf) != -1)
   {
      if ((ptr = inet_ntoa(((struct sockaddr_in *)(&(intf.ifr_dstaddr)))->sin_addr)) != NULL)
      {
         strcpy(ip,ptr);
         ret = TRUE;
      }
   }
   close(skfd);

   return ret;
}


CmsRet rut_getIfStatusHwaddr(const char *devname, char *statusStr, char *hwAddr)
{
   int socketFd = 0;
   struct ifreq ifr;
   CmsRet ret = CMSRET_SUCCESS;

   if (devname == NULL)
   {
      cmsLog_error("devname is NULL");
      ret = CMSRET_INTERNAL_ERROR;
   }
   else
   {
      if ((socketFd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
      {
         cmsLog_error("Cannot create socket to the NET kernel");
         ret = CMSRET_INTERNAL_ERROR;
      }
      else
      {
         cmsUtl_strncpy(ifr.ifr_name, devname, IFNAMSIZ);
         /* Get the flags from kernel NET */
         /* IFF_UP flag */
         if (ioctl(socketFd, SIOCGIFFLAGS, &ifr) != -1)
         {
            if (ifr.ifr_flags & IFF_UP)
            {
               snprintf(statusStr, BUFLEN_16, MDMVS_UP);
            }
         }

         /* IFHWADDR flag */
         if (ioctl(socketFd, SIOCGIFHWADDR, &ifr) != -1)
         {
            cmsUtl_macNumToStr((UINT8 *) ifr.ifr_hwaddr.sa_data, hwAddr);
         }

         cmsLog_debug("Devname=%s, statusStr = %s, hwAddr=%s", devname, statusStr, hwAddr);
         close(socketFd);
      }
   }

   return ret;
}


#if defined(DMP_BASELINE_1)
/*
 * This function is doing a search in the TR98 style data model, so
 * this is used only in Legacy TR98 and Hybrid TR98+TR181.
 */
UBOOL8 rut_isAnyNatEnabled_igd(void)
{
   UBOOL8 enabled = FALSE;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   _WanPppConnObject *pppConn = NULL;
   _WanIpConnObject *ipConn = NULL;

   while ((enabled == FALSE) &&
          (cmsObj_getNextFlags(MDMOID_WAN_PPP_CONN, &iidStack, OGF_NO_VALUE_UPDATE, (void **) &pppConn) == CMSRET_SUCCESS))
   {
      enabled = pppConn->NATEnabled;
      cmsObj_free((void **) &pppConn);
   }

   INIT_INSTANCE_ID_STACK(&iidStack);
   while ((enabled == FALSE) &&
          (cmsObj_getNextFlags(MDMOID_WAN_IP_CONN, &iidStack, OGF_NO_VALUE_UPDATE, (void **) &ipConn) == CMSRET_SUCCESS))
   {
      enabled = ipConn->NATEnabled;
      cmsObj_free((void **) &ipConn);
   }

   return enabled;

}

#endif  /* DMP_BASELINE_1 */



void rut_getDefaultGatewayInterfaceName(char *ifcName)
{
   char col[11][BUFLEN_32];
   char line[BUFLEN_128];
   int count = 0;
   FILE* fsRoute = NULL;

   if (ifcName == NULL)
   {
      return;
   }

   ifcName[0] = '\0';

   if ((fsRoute = fopen("/proc/net/route", "r")) == NULL)
   {
      cmsLog_error("No route table found?");
      return;
   }

   while (fgets(line, sizeof(line), fsRoute))
   {
      /* read pass header line */
      if (count++ < 1)
      {
         continue;
      }
      sscanf(line, "%s %s %s %s %s %s %s %s %s %s %s",
             col[0], col[1], col[2], col[3], col[4], col[5],
             col[6], col[7], col[8], col[9], col[10]);
      /* if destination && mask are 0 then it's default gateway */
      if (cmsUtl_strcmp(col[1], "00000000") == 0 && cmsUtl_strcmp(col[7], "00000000") == 0)
      {
         cmsUtl_strlcpy(ifcName, col[0], IFNAMSIZ);
         break;
      }
   }

   fclose(fsRoute);

   cmsLog_debug("Default gateway=%s", ifcName);

}



#if defined(DMP_BASELINE_1)
/*
 * This function is doing a search in the TR98 style data model, so
 * this is used only in Legacy TR98 and Hybrid TR98+TR181.
 */

UBOOL8 rut_isWanInterfaceNatEnable_igd(const char *ifcName)
{
   UBOOL8 enable = FALSE;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   WanPppConnObject *pppConn = NULL;
   WanIpConnObject *ipConn = NULL;

   cmsLog_debug("Enter, ifcName=%s", ifcName);

   while ((enable == FALSE) &&
          (cmsObj_getNextFlags(MDMOID_WAN_PPP_CONN, &iidStack, OGF_NO_VALUE_UPDATE, (void **) &pppConn) == CMSRET_SUCCESS))
   {
      if (pppConn->NATEnabled && cmsUtl_strcmp(ifcName, pppConn->X_BROADCOM_COM_IfName) == 0)
      {
         enable = TRUE;
      }
      cmsObj_free((void **) &pppConn);
   }

   INIT_INSTANCE_ID_STACK(&iidStack);
   while ((enable == FALSE) &&
          (cmsObj_getNextFlags(MDMOID_WAN_IP_CONN, &iidStack, OGF_NO_VALUE_UPDATE, (void **) &ipConn) == CMSRET_SUCCESS))
   {
      if (ipConn->NATEnabled && cmsUtl_strcmp(ifcName, ipConn->X_BROADCOM_COM_IfName) == 0)
      {
         enable = TRUE;
      }
      cmsObj_free((void **) &ipConn);
   }

   return enable;

}


UBOOL8 rut_isWanInterfaceBridged(const char *ifcName)
{
   UBOOL8 isBridged = FALSE;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   WanIpConnObject *ipConn = NULL;

   cmsLog_debug("Enter, ifcName=%s", ifcName);

   while ((isBridged == FALSE) &&
          (cmsObj_getNextFlags(MDMOID_WAN_IP_CONN, &iidStack, OGF_NO_VALUE_UPDATE, (void **) &ipConn) == CMSRET_SUCCESS))
   {
      if (cmsUtl_strcmp(ipConn->X_BROADCOM_COM_IfName, ifcName) == 0 &&
          cmsUtl_strcmp(ipConn->connectionType, MDMVS_IP_BRIDGED) == 0)
      {
         isBridged = TRUE;
      }
      cmsObj_free((void **) &ipConn);
   }

   return isBridged;

}

#endif  /* DMP_BASELINE_1 */


UBOOL8 rut_isApplicationRunning(CmsEntityId eid)
{
   UBOOL8 isAppRunning = FALSE;
   AppStatusQueryMsgBody msgBody;

   cmsLog_debug("Enter");
   msgBody.eid = eid;
   if (rut_sendMsgToSmd(CMS_MSG_IS_APP_RUNNING, 0, &msgBody, sizeof(msgBody)) == CMSRET_SUCCESS)
   {
      isAppRunning = TRUE;
   }

   cmsLog_debug("App. with eid 0x%" PRIx64 " status = %d", eid, isAppRunning);

   return isAppRunning;

}


UBOOL8 rut_isApplicationActive(CmsEntityId eid)
{
   UBOOL8 isAppActive = FALSE;
   AppStatusQueryMsgBody msgBody;

   cmsLog_debug("Enter");
   msgBody.eid = eid;
   if (rut_sendMsgToSmd(CMS_MSG_IS_APP_ACTIVE, 0, &msgBody, sizeof(msgBody)) == CMSRET_SUCCESS)
   {
      isAppActive = TRUE;
   }

   cmsLog_debug("App. with eid 0x%" PRIx64 " status = %d", eid, isAppActive);

   return isAppActive;

}


void rut_activateDmzRule(void)
{
#ifdef DMP_BASELINE_1
   /* this implementation is currently a TR98 feature only */
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   SecDmzHostCfgObject *dmzCfg = NULL;

   if (cmsObj_get(MDMOID_SEC_DMZ_HOST_CFG, &iidStack, 0, (void **) &dmzCfg) != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to get SecDmzHostCfgObject");
      return;
   }

   cmsObj_set(dmzCfg, &iidStack);
   cmsObj_free((void **) &dmzCfg);
#endif /* DMP_BASELINE_1 */

   return;
}



#if defined(DMP_BASELINE_1)
/*
 * This function is doing a search in the TR98 style data model, so
 * this is used only in Legacy TR98 and Hybrid TR98+TR181.
 */
CmsRet rut_intfnameToFullPath(const char *intfname, UBOOL8 layer2, char **mdmPath)
{
   InstanceIdStack iidStack;
   MdmObjectId oid;
   void *mdmObj = NULL;
   CmsRet ret;

#ifdef BRCM_WLAN
   int wl_index=0;
   char wlifname[8] = { 0 };
   if(sscanf(intfname,"wds%d",&wl_index) == 1)
       snprintf(wlifname,8,"wl%d",wl_index);
#endif

   if (IS_EMPTY_STRING(intfname))
   {
      cmsLog_error("invalid argument. intfname=0x%x", (uintptr_t)intfname);
      return CMSRET_INVALID_ARGUMENTS;
   }

   cmsLog_debug("Looking for %s layer2=%d", intfname, layer2);

   /*
    * First look for the interface on the LAN side.
    */
   if (strstr(intfname, ETH_IFC_STR) != NULL)
   {
      oid = MDMOID_LAN_ETH_INTF;
   }
   else if (!cmsUtl_strncmp(intfname, BRIDGE_IFC_STR, strlen(BRIDGE_IFC_STR)))
   {
      oid = MDMOID_LAN_IP_INTF;
   }
#ifdef BRCM_WLAN
   else if (wlifname[0] || strstr(intfname, WLAN_IFC_STR) != NULL)
   {
      oid = MDMOID_WL_VIRT_INTF_CFG;
   }
#endif
#ifdef DMP_X_BROADCOM_COM_GPONWAN_1
   else if (strstr(intfname, GPON_IFC_STR) != NULL && !rut_isWanTypeEpon())
   {
      oid = MDMOID_WAN_GPON_LINK_CFG;
   }
#endif
#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
   else if (strstr(intfname, EPON_IFC_STR) != NULL && rut_isWanTypeEpon())
   {
      if (layer2)
      {
         oid = MDMOID_WAN_EPON_LINK_CFG;
      }
      else
      {
         oid = MDMOID_WAN_IP_CONN;
      }
   }
#endif
   else if (strstr(intfname, USB_IFC_STR) != NULL)
   {
      oid = MDMOID_LAN_USB_INTF;
   }
   else if (strstr(intfname, ATM_IFC_STR)  != NULL ||
            strstr(intfname, IPOA_IFC_STR) != NULL)
   {
      oid = MDMOID_WAN_IP_CONN;
#ifdef DMP_X_BROADCOM_COM_ADSLWAN_1
      if (layer2)
      {
         oid = MDMOID_WAN_DSL_LINK_CFG;
      }
#endif
   }
   else if (strstr(intfname, PTM_IFC_STR) != NULL)
   {
      oid = MDMOID_WAN_IP_CONN;
#ifdef DMP_X_BROADCOM_COM_PTMWAN_1
      if (layer2)
      {
         oid = MDMOID_WAN_PTM_LINK_CFG;
      }
#endif
   }
   else if (strstr(intfname, PPP_IFC_STR) != NULL)
   {
      oid = MDMOID_WAN_PPP_CONN;
   }
   else
   {
      cmsLog_error("invalid intfname: %s", intfname);
      return CMSRET_INVALID_ARGUMENTS;
   }

   INIT_INSTANCE_ID_STACK(&iidStack);
   while ((ret = cmsObj_getNextFlags(oid, &iidStack, OGF_NO_VALUE_UPDATE, (void **) &mdmObj)) == CMSRET_SUCCESS)
   {
      char *mdmIfName;

      switch (oid)
      {
      case MDMOID_LAN_ETH_INTF:
         mdmIfName = ((LanEthIntfObject *)mdmObj)->X_BROADCOM_COM_IfName;
         break;
      case MDMOID_LAN_IP_INTF:
         mdmIfName = ((LanIpIntfObject *)mdmObj)->X_BROADCOM_COM_IfName;
         break;
#ifdef BRCM_WLAN
      case MDMOID_WL_VIRT_INTF_CFG:
         mdmIfName = ((WlVirtIntfCfgObject *)mdmObj)->wlIfcname;
         break;
#endif
      case MDMOID_LAN_USB_INTF:
         mdmIfName = ((LanUsbIntfObject *)mdmObj)->X_BROADCOM_COM_IfName;
         break;
#ifdef DMP_X_BROADCOM_COM_ADSLWAN_1
      case MDMOID_WAN_DSL_LINK_CFG:
         mdmIfName = ((WanDslLinkCfgObject *)mdmObj)->X_BROADCOM_COM_IfName;
         break;
#endif
#ifdef DMP_X_BROADCOM_COM_PTMWAN_1
      case MDMOID_WAN_PTM_LINK_CFG:
         mdmIfName = ((WanPtmLinkCfgObject *)mdmObj)->X_BROADCOM_COM_IfName;
         break;
#endif
      case MDMOID_WAN_IP_CONN:
         mdmIfName = ((WanIpConnObject *)mdmObj)->X_BROADCOM_COM_IfName;
         break;
#ifdef DMP_X_BROADCOM_COM_GPONWAN_1
      case MDMOID_WAN_GPON_LINK_CFG:
         mdmIfName = ((WanGponLinkCfgObject*)mdmObj)->ifName;
         break;
#endif
#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
      case MDMOID_WAN_EPON_LINK_CFG:
         mdmIfName = ((WanEponLinkCfgObject*)mdmObj)->ifName;
         break;
#endif

      default:
         mdmIfName = ((WanPppConnObject *)mdmObj)->X_BROADCOM_COM_IfName;
         break;
      }


#ifdef BRCM_WLAN
      if (cmsUtl_strcmp(mdmIfName, wlifname[0]?wlifname:intfname) == 0)
#else
      if (cmsUtl_strcmp(mdmIfName, intfname) == 0)
#endif
      {
         MdmPathDescriptor pathDesc;

         pathDesc.oid = oid;
         pathDesc.iidStack = iidStack;
         pathDesc.paramName[0] = '\0';

         if ((ret = cmsMdm_pathDescriptorToFullPath(&pathDesc, mdmPath)) != CMSRET_SUCCESS)
         {
            cmsLog_error("cmsMdm_pathDescriptorToFullPath returns error. ret=%d", ret);
         }
         cmsObj_free(&mdmObj);
         return ret;
      }
      cmsObj_free(&mdmObj);
   }


   if (ret != CMSRET_NO_MORE_INSTANCES && ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsObj_getNext returns error. ret=%d", ret);
   }
   else if (ret == CMSRET_NO_MORE_INSTANCES)
   {
#if defined (DMP_ETHERNETWAN_1) || \
   defined (DMP_X_BROADCOM_COM_GPONWAN_1) || defined (DMP_X_BROADCOM_COM_EPONWAN_1)
      /* Now look for interface on the WAN side */
      /* intfname could be a wanEthernet interface */
      oid = 0; /* invalid oid */
      if (strstr(intfname, ETH_IFC_STR) != NULL)
      {
         if (layer2)
         {
#ifdef DMP_ETHERNETWAN_1
            oid = MDMOID_WAN_ETH_INTF;
#endif
         }
         else
         {
            oid = MDMOID_WAN_IP_CONN;
         }
      }
      else if (strstr(intfname, GPON_IFC_STR) != NULL && !rut_isWanTypeEpon())
      {
         if (layer2)
         {
            oid = MDMOID_WAN_GPON_LINK_CFG;
         }
         else
         {
            oid = MDMOID_WAN_IP_CONN;
         }
      }
      else if (strstr(intfname, EPON_IFC_STR) != NULL && rut_isWanTypeEpon())
      {
         if (layer2)
         {
            oid = MDMOID_WAN_EPON_LINK_CFG;
         }
         else
         {
            oid = MDMOID_WAN_IP_CONN;
         }
      }

      if (oid != 0)
      {
         INIT_INSTANCE_ID_STACK(&iidStack);
         while ((ret = cmsObj_getNextFlags(oid, &iidStack, OGF_NO_VALUE_UPDATE, (void **) &mdmObj)) == CMSRET_SUCCESS)
         {
            char *mdmIfName;

            switch (oid)
            {
#ifdef DMP_ETHERNETWAN_1
            case MDMOID_WAN_ETH_INTF:
               mdmIfName = ((WanEthIntfObject *)mdmObj)->X_BROADCOM_COM_IfName;
               break;
#endif
#if defined (DMP_X_BROADCOM_COM_GPONWAN_1)
            case MDMOID_WAN_GPON_LINK_CFG:
               mdmIfName = ((WanGponLinkCfgObject *)mdmObj)->ifName;
               break;
#endif
#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
            case MDMOID_WAN_EPON_LINK_CFG:
               mdmIfName = ((WanEponLinkCfgObject*)mdmObj)->ifName;
               break;
#endif

            default:
               mdmIfName = ((WanIpConnObject *)mdmObj)->X_BROADCOM_COM_IfName;
               break;
            }

            if (cmsUtl_strcmp(mdmIfName, intfname) == 0)
            {
               MdmPathDescriptor pathDesc;

               pathDesc.oid = oid;
               pathDesc.iidStack = iidStack;
               pathDesc.paramName[0] = '\0';

               if ((ret = cmsMdm_pathDescriptorToFullPath(&pathDesc, mdmPath)) != CMSRET_SUCCESS)
               {
                  cmsLog_error("cmsMdm_pathDescriptorToFullPath returns error. ret=%d", ret);
               }
               cmsObj_free(&mdmObj);

               return ret;
            }
            cmsObj_free(&mdmObj);
         }
#if defined (DMP_X_BROADCOM_COM_GPONWAN_1) || defined (DMP_X_BROADCOM_COM_EPONWAN_1)
         if ((oid == MDMOID_WAN_IP_CONN) && (ret == CMSRET_NO_MORE_INSTANCES))
         {
            char *mdmIfName;
            oid = MDMOID_WAN_PPP_CONN;
            INIT_INSTANCE_ID_STACK(&iidStack);
            while ((ret = cmsObj_getNextFlags(oid, &iidStack, OGF_NO_VALUE_UPDATE, (void **)&mdmObj)) == CMSRET_SUCCESS)
            {
                mdmIfName = ((WanPppConnObject *)mdmObj)->X_BROADCOM_COM_IfName;
                if (cmsUtl_strcmp(mdmIfName, intfname) == 0)
                {
                   MdmPathDescriptor pathDesc;

                   pathDesc.oid = oid;
                   pathDesc.iidStack = iidStack;
                   pathDesc.paramName[0] = '\0';

                   if ((ret = cmsMdm_pathDescriptorToFullPath(&pathDesc, mdmPath)) != CMSRET_SUCCESS)
                   {
                      cmsLog_error("cmsMdm_pathDescriptorToFullPath returns error. ret=%d", ret);
                   }
                   cmsObj_free(&mdmObj);

                   return ret;
                }
                cmsObj_free(&mdmObj);
            }
         }
#endif
         if (ret != CMSRET_NO_MORE_INSTANCES && ret != CMSRET_SUCCESS)
         {
            cmsLog_error("cmsObj_getNext returns error. ret=%d", ret);
         }
         else if (ret == CMSRET_NO_MORE_INSTANCES)
         {
            cmsLog_error("intfname %s does not exist", intfname);
         }
      }
      else
#endif
         cmsLog_debug("Could not find %s layer2=%d", intfname, layer2);
   }  /* #ifdef ETHWAN, GPONWAN, or EPONWAN */

   return ret;

}  /* End of rut_intfnameToFullPath() */

CmsRet rut_fullPathToIntfname(const char *mdmPath, char *intfname)
{
   MdmPathDescriptor pathDesc;
   void *mdmObj = NULL;
   CmsRet ret;

   if (IS_EMPTY_STRING(mdmPath) || intfname == NULL)
   {
      cmsLog_error("invalid argument. mdmPath=0x%x intfname=0x%x", (uintptr_t)mdmPath, (uintptr_t)intfname);
      return CMSRET_INVALID_ARGUMENTS;
   }

   intfname[0] = '\0';

   if (mdmPath[strlen(mdmPath)-1] == '.')
   {
      ret = cmsMdm_fullPathToPathDescriptor(mdmPath, &pathDesc);
   }
   else
   {
      char intfFullPath[BUFLEN_512];

      /* add a dot at the end to indicate that the path is an object path */
      snprintf(intfFullPath, sizeof(intfFullPath), "%s.", mdmPath);
      ret = cmsMdm_fullPathToPathDescriptor(intfFullPath, &pathDesc);
   }
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMdm_fullPathToPathDescriptor returns error. ret=%d", ret);
      return ret;
   }

   /* get the interface object */
   if ((ret = cmsObj_get(pathDesc.oid, &pathDesc.iidStack, OGF_NO_VALUE_UPDATE, &mdmObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsObj_get returns error. ret=%d", ret);
      return ret;
   }

   switch (pathDesc.oid)
   {
   case MDMOID_LAN_ETH_INTF:
      cmsUtl_strlcpy(intfname, ((LanEthIntfObject *)mdmObj)->X_BROADCOM_COM_IfName, CMS_IFNAME_LENGTH);
      break;
   case MDMOID_LAN_IP_INTF:
      cmsUtl_strlcpy(intfname, ((_LanIpIntfObject *)mdmObj)->X_BROADCOM_COM_IfName, CMS_IFNAME_LENGTH);
      break;
#ifdef BRCM_WLAN
   case MDMOID_WL_VIRT_INTF_CFG:
      cmsUtl_strlcpy(intfname, ((WlVirtIntfCfgObject *)mdmObj)->wlIfcname, CMS_IFNAME_LENGTH);
      break;
#endif
   case MDMOID_LAN_USB_INTF:
      cmsUtl_strlcpy(intfname, ((LanUsbIntfObject *)mdmObj)->X_BROADCOM_COM_IfName, CMS_IFNAME_LENGTH);
      break;

#ifdef DMP_X_BROADCOM_COM_GPONWAN_1
   case MDMOID_WAN_GPON_LINK_CFG:
      cmsUtl_strlcpy(intfname, ((WanGponLinkCfgObject *)mdmObj)->ifName, CMS_IFNAME_LENGTH);
      break;
#endif

#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
   case MDMOID_WAN_EPON_LINK_CFG:
      cmsUtl_strlcpy(intfname, ((WanEponLinkCfgObject *)mdmObj)->ifName, CMS_IFNAME_LENGTH);
      break;
#endif

#ifdef DMP_ETHERNETWAN_1
   case MDMOID_WAN_ETH_INTF:
      cmsUtl_strlcpy(intfname, ((WanEthIntfObject *)mdmObj)->X_BROADCOM_COM_IfName, CMS_IFNAME_LENGTH);
      break;
#endif
#ifdef DMP_X_BROADCOM_COM_ADSLWAN_1
   case MDMOID_WAN_DSL_LINK_CFG:
      cmsUtl_strlcpy(intfname, ((WanDslLinkCfgObject *)mdmObj)->X_BROADCOM_COM_IfName, CMS_IFNAME_LENGTH);
      break;
#endif
#ifdef DMP_X_BROADCOM_COM_PTMWAN_1
   case MDMOID_WAN_PTM_LINK_CFG:
      cmsUtl_strlcpy(intfname, ((WanPtmLinkCfgObject *)mdmObj)->X_BROADCOM_COM_IfName, CMS_IFNAME_LENGTH);
      break;
#endif
   case MDMOID_WAN_IP_CONN:
      cmsUtl_strlcpy(intfname, ((WanIpConnObject *)mdmObj)->X_BROADCOM_COM_IfName, CMS_IFNAME_LENGTH);
      break;
   case MDMOID_WAN_PPP_CONN:
      cmsUtl_strlcpy(intfname, ((WanPppConnObject *)mdmObj)->X_BROADCOM_COM_IfName, CMS_IFNAME_LENGTH);
      break;
#ifdef DMP_X_BROADCOM_COM_DEV2_IPV6_1
   case MDMOID_DEV2_IP_INTERFACE:
      cmsUtl_strlcpy(intfname, ((Dev2IpInterfaceObject *)mdmObj)->name, CMS_IFNAME_LENGTH);
      break;
#endif
#ifdef DMP_WIFILAN_1
    case MDMOID_LAN_WLAN:
      cmsUtl_strlcpy(intfname, ((LanWlanObject *)mdmObj)->X_BROADCOM_COM_IfName, CMS_IFNAME_LENGTH);
      break;
#endif
   default:
      cmsLog_error("Invalid interface: %s", mdmPath);
      return CMSRET_INVALID_ARGUMENTS;
   }
   cmsObj_free(&mdmObj);

   return ret;

}  /* End of rut_fullPathToIntfname() */

/* these applies to TR98 and TR181 */
void rutUtil_modifyNumXmppConnServer_igd(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_DEV2_XMPP_CONN, MDMOID_DEV2_XMPP_CONN_SERVER, iidStack, delta);
}

void rutUtil_modifyNumXmppConn_igd(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_DEV2_XMPP, MDMOID_DEV2_XMPP_CONN, iidStack, delta);
}

#ifdef DMP_X_BROADCOM_COM_CONTAINER_1
void rutUtil_modifyNumContainerEntry_igd(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_CONTAINER, MDMOID_CONTAINER_INFO, iidStack, delta);
}
#endif  /* DMP_X_BROADCOM_COM_CONTAINER_1 */

#ifdef DMP_DEVICE2_SM_BASELINE_1
void rutUtil_modifyNumExecEnvEntry_igd(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_SW_MODULES, MDMOID_EXEC_ENV, iidStack, delta);
}

void rutUtil_modifyNumDeploymentUnitEntry_igd(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_SW_MODULES, MDMOID_DU, iidStack, delta);
}

void rutUtil_modifyNumExecutionUnitEntry_igd(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_SW_MODULES, MDMOID_EU, iidStack, delta);
}

void rutUtil_modifyNumBusObjectPathEntry_igd(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_BUS, MDMOID_BUS_OBJECT_PATH, iidStack, delta);
}

void rutUtil_modifyNumBusInterfaceEntry_igd(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_BUS_OBJECT_PATH, MDMOID_BUS_INTERFACE, iidStack, delta);
}

void rutUtil_modifyNumBusMethodEntry_igd(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_BUS_INTERFACE, MDMOID_BUS_METHOD, iidStack, delta);
}

void rutUtil_modifyNumBusSignalEntry_igd(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_BUS_INTERFACE, MDMOID_BUS_SIGNAL, iidStack, delta);
}

void rutUtil_modifyNumBusPropertyEntry_igd(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_BUS_INTERFACE, MDMOID_BUS_PROPERTY, iidStack, delta);
}

void rutUtil_modifyNumBusClientPrivilegeEntry_igd(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_BUS_CLIENT, MDMOID_BUS_CLIENT_PRIVILEGE, iidStack, delta);
}


#ifdef DMP_DEVICE2_ETHLAG_1
void rutUtil_modifyNumEthLag_igd(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_DEV2_ETHERNET,  MDMOID_LA_G, iidStack, delta);
}
#endif /* DMP_DEVICE2_ETHLAG_1 */


#ifdef DMP_X_BROADCOM_COM_CABLEDIAGNOSTICS_1
void rutUtil_modifyNumPerInterfaceResult_igd(const InstanceIdStack *iidStack, SINT32 delta)
{
   rut_modifyNumGeneric(MDMOID_DEV2_CABLE_DIAG, MDMOID_DEV2_CABLE_DIAG_PER_INTERFACE_RESULT, iidStack, delta);
}
#endif /* DMP_X_BROADCOM_COM_CABLEDIAGNOSTICS_1 */
#endif  /* DMP_DEVICE2_SM_BASELINE_1 */
#endif  /* DMP_BASELINE_1 */



CmsRet rut_setIfState(char *ifName, UBOOL8 up)
{
    int sockfd = 0;
    struct ifreq ifr;
    CmsRet ret = CMSRET_SUCCESS;

    if (ifName == NULL)
    {
        cmsLog_error("Cannot bring up NULL interface");
        ret = CMSRET_INTERNAL_ERROR;
    }
    else
    {
        /* Create a channel to the NET kernel. */
        if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
        {
            cmsLog_error("Cannot create socket to the NET kernel");
            ret = CMSRET_INTERNAL_ERROR;
        }
        else
        {
            memset(&ifr, 0, sizeof(ifr));
            cmsUtl_strlcpy(ifr.ifr_name, ifName, sizeof(ifr.ifr_name));
            // get interface flags
            if (ioctl(sockfd, SIOCGIFFLAGS, &ifr) != -1)
            {
                if (up)
                    ifr.ifr_flags |= IFF_UP;
                else
                    ifr.ifr_flags &= (~IFF_UP);

                if (ioctl(sockfd, SIOCSIFFLAGS, &ifr) < 0)
                {
                    cmsLog_error("ioctl SIOCSIFFLAGS failed, ifName=%s up=%d",
                                 ifName, up);
                    ret = CMSRET_INTERNAL_ERROR;
                }
            }
            else
            {
                cmsLog_error("ioctl SIOCGIFFLAGS failed, ifName=%s up=%d",
                             ifName, up);
                ret = CMSRET_INTERNAL_ERROR;
            }

            close(sockfd);
        }
    }

    return ret;
}




#if defined(OMCI_TR69_DUAL_STACK)
CmsRet rut_isGponIpHostInterface(char *ifname,
                                 UINT32 *meId)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   BcmOmciRtdIpHostConfigDataExtObject *bcmIpHost = NULL;
   UBOOL8 found = FALSE;
   CmsRet ret;

   // Nested locks are allowed, but there must be an equal number of unlocks.
   ret = cmsLck_acquireLockWithTimeout(6*MSECS_IN_SEC);
   if (ret != CMSRET_SUCCESS)
      return ret;

   ret = CMSRET_OBJECT_NOT_FOUND;

#ifdef DMP_X_BROADCOM_COM_IPV6_1
   BcmOmciRtdIpv6HostConfigDataExtObject *bcmIpv6Host = NULL;
   while(!found &&
         cmsObj_getNext(MDMOID_BCM_OMCI_RTD_IPV6_HOST_CONFIG_DATA_EXT,
                               &iidStack, (void **) &bcmIpv6Host) == CMSRET_SUCCESS)
   {
       if (cmsUtl_strcmp(bcmIpv6Host->interfaceName, ifname) == 0)
       {
           found = TRUE;
           ret = CMSRET_SUCCESS;
           if (meId)
               *meId = bcmIpv6Host->managedEntityId;
       }
       cmsObj_free((void **) &bcmIpv6Host);
   }

    INIT_INSTANCE_ID_STACK(&iidStack);
#endif    // DMP_X_BROADCOM_COM_IPV6_1

   while(!found &&
         cmsObj_getNext(MDMOID_BCM_OMCI_RTD_IP_HOST_CONFIG_DATA_EXT,
                               &iidStack, (void **) &bcmIpHost) == CMSRET_SUCCESS)
   {
       if (cmsUtl_strcmp(bcmIpHost->interfaceName, ifname) == 0)
       {
           found = TRUE;
           ret = CMSRET_SUCCESS;
           if (meId)
               *meId = bcmIpHost->managedEntityId;
       }
       cmsObj_free((void **) &bcmIpHost);
   }

   cmsLck_releaseLock();

   return ret;
}
#else
CmsRet rut_isGponIpHostInterface(char *ifname __attribute__((unused)),
                                 UINT32 *meId __attribute__((unused)))
{
   return CMSRET_OBJECT_NOT_FOUND;
}
#endif

UBOOL8 rut_isWanTypeEpon(void)
{
#ifdef SUPPORT_RDPA
    if (rdpactl_has_rdpa_port_type_epon(NULL))
        return TRUE;

#endif /* SUPPORT_RDPA */
    return FALSE;
}

void getIfnameByAlias(char *alias, char *ifname, int size)
{
#ifdef DMP_DEVICE2_BASELINE_1
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2IpInterfaceObject *ipIntfObj = NULL;
   UBOOL8 found = FALSE;

   if (alias == NULL || ifname == NULL)
      return;

   while (!found && cmsObj_getNextFlags(MDMOID_DEV2_IP_INTERFACE, &iidStack,
                                OGF_NO_VALUE_UPDATE,
                                (void **)&ipIntfObj) == CMSRET_SUCCESS)
   {
      if (!cmsUtl_strcmp(ipIntfObj->alias, alias))
      {
         cmsUtl_strncpy(ifname, ipIntfObj->name, size);
         found = TRUE;
      }
      cmsObj_free((void **) &ipIntfObj);
   }
#else
    (void)(alias);
    (void)(ifname);
    (void)(size);
#endif
}

char *epon_voice_wan_name(void)
{
   static char voiceIfname[BUFLEN_32] = {0};

   if (strlen(voiceIfname) == 0)
   {
      getIfnameByAlias(EPON_EMTA_IF_ALIAS, voiceIfname, sizeof(voiceIfname));
   }

   return voiceIfname;
}

char *epon_epta_wan_name(void)
{
   static char eptaIfname[BUFLEN_32] = {0};

   if (strlen(eptaIfname) == 0)
   {
      getIfnameByAlias(EPON_EPTA_IF_ALIAS, eptaIfname, sizeof(eptaIfname));
   }

   return eptaIfname;
}

UINT32 rut_getTr69cConnReqPort (CmsExtendEntityIndex eeId)
{
   if (CMS_EE_INDEX_2 == eeId)
   {
      return TR69C_2_CONN_REQ_PORT;
   }
   else /* default */
   {
      return TR69C_CONN_REQ_PORT;
   }
}

/*
 * Send a Tr69 config changed events(e.g. ACS_CONFIG_CHANGED) msg to smd with source configId,
 * then forwarded to registered process.
 */
CmsRet rut_sendTr69ConfigChangedMsgToSmd(const char *configId, CmsMsgType type, UINT32 wordData)
{
   CmsMsgHeader *msgHdr;
   char *dataPtr = NULL;
   UINT32 dataLen = 0;
   void *msgHandle = cmsMdm_getThreadMsgHandle();

   if (configId != NULL)
   {
      dataLen = strlen(configId) + 1;
      cmsLog_debug("configId=%s", configId);
   }

   msgHdr = (CmsMsgHeader *) cmsMem_alloc(sizeof(CmsMsgHeader) + dataLen, ALLOC_ZEROIZE);
   if (msgHdr == NULL)
   {
      if (configId != NULL)
         cmsLog_error("message header allocation failed, len of configId=%zu", strlen(configId));
      return CMSRET_INTERNAL_ERROR;
   }

   msgHdr->type = type;
   msgHdr->src = cmsMsg_getHandleEid(msgHandle);
   msgHdr->dst = EID_SMD;
   msgHdr->wordData = wordData;
   msgHdr->flags_event = 1;
   msgHdr->dataLength = dataLen;
   if (configId != NULL)
   {
      dataPtr = (char *) (msgHdr+1);
      cmsUtl_strlcpy(dataPtr, configId, dataLen);
   }

   if (cmsMsg_send(msgHandle, msgHdr) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not send out 0x%x event msg! configId=%s", type, configId);
   }
   else
   {
      cmsLog_debug("Send out 0x%x event msg, configId=%s", type, configId);
   }

   cmsMem_free(msgHdr);

   return CMSRET_SUCCESS;
}

int rut_isDeviceFound(const char *devName)
{
   int count = 0;
   char *pChar = NULL;
   char line[BUFLEN_512], buf[BUFLEN_512];
   char *pcDevNameStart;

   /* getstats put device statistics into this file, read the stats */
   /* Be sure to read the page with the extended stats */
   FILE* fs = fopen("/proc/net/dev", "r");
   if ( fs == NULL )
   {
      return 0;
   }

   // find interface
   // Reserve one byte for inserting a space separator (if needed)
   while ( fgets(line, sizeof(line)-1, fs) )
   {
      /* read pass 2 header lines */
      if ( count++ < 2 )
      {
         continue;
      }

      /* normally line will have the following example value
       * "eth0: 19140785 181329 0 0 0 0 0 0 372073009 454948 0 0 0 0 0 0"
       * but when the number is too big then line will have the following example value
       * "eth0:19140785 181329 0 0 0 0 0 0 372073009 454948 0 0 0 0 0 0"
       * so to make the parsing correctly, the following codes are added
       * to insert space between ':' and number
       */
      pChar = strchr(line, ':');
      if ( pChar != NULL )
      {
         pChar++;
      }
      if ( pChar != NULL && isdigit(*pChar) )
      {
         cmsUtl_strlcpy(buf, pChar, sizeof(buf));
         *pChar = ' ';
         cmsUtl_strlcpy(++pChar, buf, strlen(buf)+1);
      }

      /* Find and test the interface name to see if it's the one we want.
         If so, then store statistic values.      */
      pcDevNameStart = strstr(line, devName);
      if ( (pcDevNameStart != NULL) && *(pcDevNameStart + strlen(devName)) == ':' )
      {
          fclose(fs);
          return 1;
      }
   }

   fclose(fs);
   return 0;
}

void rut_configIpv4RpFilter(const char *intfName, int value)
{
   char cmd[BUFLEN_128];

   snprintf(cmd, sizeof(cmd), "echo %d > /proc/sys/net/ipv4/conf/%s/rp_filter", value, intfName);
   rut_doSystemAction("rut_configIpv4RpFilter", cmd);
}

CmsRet mdm_setForcedActiveNotification(const char *fullpath)
{
   MdmPathDescriptor pathDesc;
   MdmNodeAttributes nodeAttr;
   CmsRet ret=CMSRET_SUCCESS;

   INIT_PATH_DESCRIPTOR(&pathDesc);
   if ((ret = cmsMdm_fullPathToPathDescriptor(fullpath, &pathDesc)) != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMdm_fullPathToPathDescriptor failed for %s",fullpath);
      return ret;
   }
   memset(&nodeAttr,0,sizeof(nodeAttr));
   nodeAttr.notification = NDA_TR69_ACTIVE_NOTIFICATION;
   nodeAttr.notificationChange = 1;
   if ((ret = mdm_setParamAttributes(&pathDesc, &nodeAttr, 0)) != CMSRET_SUCCESS)
   {
      cmsLog_error("mdm_setParamAttributes failed for %s",fullpath);
      return ret;
   }
   return ret;
}

void get_shell_outputbuffer(char * cmd, char * out, int len)
{
    FILE * fp;
    char   buf[BUFLEN_512] = { 0 };
    char line_buff[BUFLEN_128] = { 0 };

    fp = popen(cmd, "r");

    if (fp)
    {
        while( fgets(line_buff, sizeof(line_buff), fp) != NULL )
        {
            if( (strlen(buf) + strlen(line_buff)) < BUFLEN_512 )
                strcat( buf, line_buff );
            else
                cmsLog_debug("shell output overflow");
        }
        cmsUtl_strlcpy(out, buf, len);
        pclose(fp);
    }
}

int is_PppIntf_exist(char *pppifname)
{
   char cmdStr[BUFLEN_128] = { 0 };
   char buf[BUFLEN_512] = {0};
   char *delim = "\n";
   char *pch, *last = NULL;

   snprintf(cmdStr, sizeof(cmdStr), "%s %s", SYSTEM_LS_CMD, SYSTEM_VIRTUAL_NETDEV_PATH);
   get_shell_outputbuffer(cmdStr, buf, sizeof(buf));
   pch = strtok_r(buf, delim, &last);
   while (pch != NULL)
   {
      if(!strcmp(pch, pppifname))
         return 1;

      pch = strtok_r(NULL, delim, &last);
   }
   return 0;
}

int getUnusedIntfindex(char *intfPrefix)
{
   int startNum = 0;
   int endNum = 10;
   char intf[16] = { 0 };
   while (startNum < endNum)
   {
      snprintf(intf, sizeof(intf), "%s%d", intfPrefix, startNum);
      if(!is_PppIntf_exist(intf))
         return startNum;
      startNum++;
   }
   return -1;
}

// check if interface(ex, eth7) is usb-ethernet
// This might not work correctly in 5.15 kernel, see sysUtl_isInterfaceUSB
UBOOL8 isIntf_USB(char * IntfName)
{
   FILE * fp = NULL;
   UBOOL8 ret = FALSE;
   char cmd[BUFLEN_128] = { 0 };

   snprintf(cmd, sizeof(cmd), "find /sys/bus/usb/devices/usb*/ -name %s 2>/dev/null", IntfName);
   fp = popen(cmd, "r");
   if (fp)
   {
        char line_buff[BUFLEN_128] = { 0 };

        if( fgets(line_buff, sizeof(line_buff), fp) != NULL )
        {
            cmsLog_notice(" %s is usb device\n", IntfName);
            ret = TRUE;
        }
        pclose(fp);
   }
   return ret;
}

UBOOL8 rut_ensureModuleLoaded(const char *moduleName)
{
   char path[BUFLEN_128];
   char cmd[BUFLEN_128];

   if (cmsUtl_strlen(moduleName) == 0)
   {
      return FALSE;
   }

   snprintf(path, sizeof(path), "/sys/module/%s", moduleName);

   /* 1. If module is already loaded, return TRUE immediately */
   if (access(path, F_OK) == 0)
   {
      return TRUE;
   }

   /* 2. Try modprobe to load the module */
   cmsLog_notice("Module '%s' not present, trying to modprobe...", moduleName);
   snprintf(cmd, sizeof(cmd), "modprobe %s 2>/dev/null", moduleName);
   rut_doSystemAction("rut_module", cmd);

   /* 3. Check again if module is present */
   if (access(path, F_OK) == 0)
   {
      cmsLog_notice("Module '%s' successfully loaded via modprobe.", moduleName);
      return TRUE;
   }

   cmsLog_error("Failed to load module '%s' via modprobe!", moduleName);
   return FALSE;
}

void rut_stopKsmbd(void)
{
   FILE *fp = fopen("/var/run/ksmbd.lock", "r");

   if (fp != NULL)
   {
      int pid = 0;

      if (fscanf(fp, "%d", &pid) == 1 && pid > 1)
      {
         /* Check if the process recorded in the lock file is actually alive */
         if (kill(pid, 0) == 0)
         {
            char cmd[BUFLEN_128];
            int retries = 20;

            snprintf(cmd, sizeof(cmd), "ksmbd.control --shutdown");
            rut_doSystemAction("storage:useraccount", cmd);
            while (retries-- > 0 && kill(pid, 0) == 0)
            {
               usleep(20000);
            }

            if (kill(pid, 0) == 0)
            {
               cmsLog_error("ksmbd.mountd failed to stop within timeout, force killing...");
               snprintf(cmd, sizeof(cmd), "killall -9 ksmbd.mountd 2>/dev/null");
               rut_doSystemAction("storage:useraccount", cmd);
               usleep(10000);
            }
         }
      }
      fclose(fp);
   }
   unlink("/var/run/ksmbd.lock");
}


