/***********************************************************************
 *
 * <:copyright-BRCM:2011:DUAL/GPL:standard
 * 
 *    Copyright (c) 2011 Broadcom 
 *    All Rights Reserved
 * 
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 * 
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 * 
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 * 
 * :>
 *
 ************************************************************************/

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>

#include "cms_msg.h"
#include "cms_mem.h"
#include "bcm_fsutils.h"
#include "cms_log.h"
#include "cms_strconv.h"

#define MAX_ADDITIONAL_DATA_LEN  4096
#define MAX_RETRIES              1000


typedef struct {
   int          verbose;
   int          flag_request;
   int          flag_response;
   int          flag_event;
   int          timeout_ms;
   int          retries;
   int          targetPid;
   int          msg_type;
   int          wordData;
   char        *additionalData;
   uint64_t     dest_eid;
} SendCmsMsgOpts;


static void usage(void)
{
   printf("usage: send_cms_msg [-v] [-r|-o|-e] [-c component_name] [-d wordData] [-D additional data] [-t timeout] [-y try] [-p pid] message_id dest_eid\n");
   printf("       -[r|o|e]: request, response, or event.  If not specified, default to request.\n");
   printf("       -t: if request, amount of time in ms to wait for response.  If not specified, block indefinitely waiting for response.\n");
   printf("       -y: if a request and timeout is specified, number of times to try request/response.  Default is 1.\n");
   printf("       -D: additional data to add to the body of the CMS message. It must be ascii, and it has to be quoted if including spaces\n");
   exit(-1);
}


static CmsMsgHeader *build_msg(const SendCmsMsgOpts *opts, int *allocLen)
{
   int additionalDataLen = 0;
   char *buf;
   CmsMsgHeader *msg;

   if (opts->additionalData)
   {
      additionalDataLen = cmsUtl_strlen(opts->additionalData) + 1;
      if (additionalDataLen > MAX_ADDITIONAL_DATA_LEN)
      {
         cmsLog_error("additionalData too long (%d bytes, max %d)",
                      additionalDataLen, MAX_ADDITIONAL_DATA_LEN);
         return NULL;
      }
   }

   *allocLen = sizeof(CmsMsgHeader) + additionalDataLen;

   if ((buf = cmsMem_alloc(*allocLen, ALLOC_ZEROIZE)) == NULL)
   {
      cmsLog_error("failed to allocate %d bytes for msg 0x%x", *allocLen, opts->msg_type);
      return NULL;
   }

   msg = (CmsMsgHeader *) buf;

   msg->type = opts->msg_type;
   msg->src = MAKE_SPECIFIC_EID(getpid(), EID_SEND_CMS_MSG);
   msg->dst = (opts->targetPid == -1) ? opts->dest_eid
                                      : MAKE_SPECIFIC_EID(opts->targetPid, opts->dest_eid);
   msg->wordData = opts->wordData;
   msg->dataLength = additionalDataLen;

   if (additionalDataLen > 0)
   {
      memcpy((char *)(msg + 1), opts->additionalData, additionalDataLen);
   }

   return msg;
}


/** Build and send a CMS request, then wait for the reply via responseFd.
 *
 * Uses cmsMsg_sendAndGetReply()/cmsMsg_sendAndGetReplyWithTimeout() which
 * properly set flags_useResponseFd and receive the response on responseFd.
 */
static CmsRet send_request_and_get_reply(void *msgHandle, const SendCmsMsgOpts *opts)
{
   int allocLen;
   CmsMsgHeader *msg;
   CmsRet ret;

   msg = build_msg(opts, &allocLen);
   if (msg == NULL)
      return CMSRET_RESOURCE_EXCEEDED;

   if (msg->dataLength > MAX_ADDITIONAL_DATA_LEN)
   {
      cmsMem_free(msg);
      return CMSRET_INVALID_ARGUMENTS;
   }

   msg->flags_request = 1;

   if (opts->timeout_ms)
   {
      ret = cmsMsg_sendAndGetReplyWithTimeout(msgHandle, msg, (UINT32)opts->timeout_ms);
   }
   else
   {
      ret = cmsMsg_sendAndGetReply(msgHandle, msg);
   }

   if (opts->verbose)
   {
      if (ret == CMSRET_SUCCESS)
      {
         printf("send_cms_msg: got successful reply (wordData=0x%x)\n", msg->wordData);
      }
      else
      {
         printf("send_cms_msg: request failed (ret=%d)\n", ret);
      }
   }

   cmsMem_free(msg);
   return ret;
}


/** Build and send a CMS event or response message (no reply expected). */
static CmsRet send_msg_only(void *msgHandle, const SendCmsMsgOpts *opts)
{
   int allocLen;
   CmsMsgHeader *msg;
   CmsRet ret;

   msg = build_msg(opts, &allocLen);
   if (msg == NULL)
      return CMSRET_RESOURCE_EXCEEDED;

   if (msg->dataLength > MAX_ADDITIONAL_DATA_LEN)
   {
      cmsMem_free(msg);
      return CMSRET_INVALID_ARGUMENTS;
   }

   msg->flags_response = opts->flag_response;
   msg->flags_event = opts->flag_event;

   ret = cmsMsg_send(msgHandle, msg);

   cmsMem_free(msg);
   return ret;
}


int main(int argc, char **argv)
{
   int c;
   int t = 0;
   int exitCode = 0;
   char *compName = NULL;
   const char *busName = NULL;
   void *msgHandle = NULL;
   CmsRet ret;

   SendCmsMsgOpts opts;
   memset(&opts, 0, sizeof(opts));
   opts.flag_request = 1;
   opts.retries = 1;
   opts.targetPid = -1;

   while ((c = getopt(argc, argv, "c:d:D:vroep:t:y:")) != -1)
   {
      switch(c) {
      case 'v':
         opts.verbose = 1;
         break;

      case 'r':
         opts.flag_request = 1;
         opts.flag_response = 0;
         opts.flag_event = 0;
         break;

      case 'o':
         opts.flag_request = 0;
         opts.flag_response = 1;
         opts.flag_event = 0;
         break;

      case 'e':
         opts.flag_request = 0;
         opts.flag_response = 0;
         opts.flag_event = 1;
         break;

      case 'p':
         opts.targetPid = atoi(optarg);
         break;

      case 't':
         opts.timeout_ms = atoi(optarg);
         if (opts.timeout_ms < 0)
         {
            printf("Invalid timeout value %d: must be >= 0\n", opts.timeout_ms);
            exit(-1);
         }
         break;

      case 'y':
         opts.retries = atoi(optarg);
         if (opts.retries < 1 || opts.retries > MAX_RETRIES)
         {
            printf("Invalid retry count %d: must be 1-%d\n", opts.retries, MAX_RETRIES);
            exit(-1);
         }
         break;

      case 'c':
         compName = optarg;
         break;

      case 'd':
         opts.wordData = strtoul(optarg, NULL, 0);
         break;

      case 'D':
         opts.additionalData = optarg;
         break;

      default:
         usage();
      }
   }

   if (optind+2 != argc)
   {
      usage();
   }

   if (compName == NULL)
   {
      busName = SMD_MESSAGE_ADDR;
   }
   else
   {
      busName = cmsMsg_componentNameToBusName(compName);
      if (busName == NULL)
      {
         printf("Unsupported or unrecognized busName, compName is %s", compName);
         exit(-1);
      }
   }

   if (opts.retries != 1)
   {
      if (opts.flag_request == 0 || opts.timeout_ms == 0)
      {
         printf("Try is only valid for request msg with timeout.\n");
         exit(-1);
      }
   }

   opts.msg_type = strtoul(argv[optind], NULL, 0);
   opts.dest_eid = strtoul(argv[optind+1], NULL, 0);

   if (opts.verbose)
   {
      printf("flag_request=%d\n", opts.flag_request);
      printf("flag_response=%d\n", opts.flag_response);
      printf("flag_event=%d\n", opts.flag_event);
      printf("pid=%d\n", opts.targetPid);
      printf("timeout_ms=%d\n", opts.timeout_ms);
      printf("msg_type=0x%x\n", opts.msg_type);
      printf("dest_eid=0x%" PRIx64 "\n", opts.dest_eid);
      printf("wordData=%d (0x%x)\n", opts.wordData, opts.wordData);
      printf("busName %s\n", busName);
      printf("additionalData=%s\n", (opts.additionalData) ? opts.additionalData : "NULL");
   }

   while (t++ < opts.retries)
   {
      if (msgHandle == NULL)
      {
         ret = cmsMsg_initOnBusWithTimeout(EID_SEND_CMS_MSG, EIF_MULTIPLE_INSTANCES,
                                           busName, 5000, &msgHandle);
         if (ret != CMSRET_SUCCESS)
         {
            if (!bcmUtl_isShutdownInProgress())
            {
               printf("send_cms_msg: could not initialize CMS msg handle (ret=%d)\n", ret);
               exitCode = -1;
            }
            continue;
         }
      }

      exitCode = 0;

      if (opts.flag_request)
      {
         ret = send_request_and_get_reply(msgHandle, &opts);
         if (ret != CMSRET_SUCCESS)
         {
            if (!bcmUtl_isShutdownInProgress())
            {
               printf("send_cms_msg: send_request_and_get_reply failed (ret=%d)\n", ret);
               exitCode = -1;
            }
         }
         else
         {
            break;
         }
      }
      else
      {
         ret = send_msg_only(msgHandle, &opts);
         if (ret != CMSRET_SUCCESS)
         {
            if (!bcmUtl_isShutdownInProgress())
            {
               printf("send_cms_msg: send failed (ret=%d)\n", ret);
               exitCode = -1;
            }
         }
      }
   }

   cmsMsg_cleanup(&msgHandle);

   exit(exitCode);
}
