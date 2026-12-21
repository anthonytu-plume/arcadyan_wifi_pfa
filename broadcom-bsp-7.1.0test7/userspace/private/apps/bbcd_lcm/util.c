/***********************************************************************
 *
 *  Copyright (c) 2023  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:standard 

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

#define _GNU_SOURCE
#include <unistd.h>

#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include <arpa/inet.h> /* for inet_aton */

#include "os_defs.h"
#include "uuid.h"
#include "md5.h"

#include "util.h"


int str_has_suffix (const char *str, const char *suffix)
{
   int str_len;
   int suffix_len;

   if((NULL == str) || (NULL == suffix))
      return 0;

   str_len = strlen (str);
   suffix_len = strlen (suffix);

   if (str_len < suffix_len)
      return 0;

   return strcmp (str + str_len - suffix_len, suffix) == 0;
}

double get_time_in_mill(void)
{
   struct timeval  tv;
   gettimeofday(&tv, NULL);

   return (tv.tv_sec) * 1000 + (tv.tv_usec) / 1000 ;
}

int util_vercmp(const char *v1, const char *v2)
{
   int vnum1 = 0, vnum2 = 0;
   int vlen1 = 0, vlen2 = 0;
   int i = 0, j = 0, ret = 0;
   
   if (v1 == NULL || v2 == NULL)
   {
      return ret;
   }
   
   vlen1 = strlen(v1);
   vlen2 = strlen(v2);

   for (i = 0, j = 0;
        (i < vlen1 || j < vlen2);
        i++, j++)
   {
      while (i < vlen1 && v1[i] != '.')
      {
         vnum1 = vnum1 * 10 + (v1[i] - '0');
         i++;
      }           

      while (j < vlen2 && v2[j] != '.')
      {
         vnum2 = vnum2 * 10 + (v2[j] - '0');
         j++;
      }
           
      if (vnum1 > vnum2)
      {
         ret = 1;
         break;
      }

      if (vnum2 > vnum1)
      {
         ret = -1;
         break;
      }
           
      ret = vnum1 = vnum2 = 0;
   }
        
   return ret;
}

void util_sleep(unsigned int miseconds)
{
   usleep(miseconds);
}

int util_endian(void)
{
   volatile unsigned int i=0x01234567;
   return ((*((unsigned char*)(&i))) == 0x67)? ENDIAN_L : ENDIAN_B;
}

void util_show_walltime(void)
{
   char buffer[32];
   struct timeval tv;
   time_t curtime;

   gettimeofday(&tv, NULL);
   curtime = tv.tv_sec;

   strftime(buffer, 32, "%m-%d-%Y  %T.",localtime(&curtime));
   printf("    %s%ld\n",buffer,tv.tv_usec);
}

/* rfc4122 version 3: uuid is created
   with md5 using a name from NameSpace.
   Implementation is based on rfc4122
   "Appendix A - Sample Implementation"
 */
void util_generate_uuid_from_name
   (const char *name, unsigned int name_len,
    char *str_uuid, unsigned int str_uuid_len)
{
   unsigned char hash[UUID_LEN];
   MD5Context ctx;
   UUID uuid, net_nsid;
   /* 6ba7b810-9dad-11d1-80b4-00c04fd430c8 */
   UUID NameSpace_DNS =
   {
      0x6ba7b810,
      0x9dad,
      0x11d1,
      0x80, 0xb4,
      {0x00, 0xc0, 0x4f, 0xd4, 0x30, 0xc8}
   };

   /* put name space ID in network byte order so it hashes the same
      no matter what endian machine we're on */
   net_nsid = NameSpace_DNS;
   net_nsid.time_low = htonl(net_nsid.time_low);
   net_nsid.time_mid = htons(net_nsid.time_mid);
   net_nsid.time_hi_and_version = htons(net_nsid.time_hi_and_version);

   MD5Init(&ctx);
   MD5Update(&ctx, (u_char const *)&net_nsid, sizeof(UUID));
   MD5Update(&ctx, (u_char const *)name, name_len);
   MD5Final(hash, &ctx);

   /* the hash is in network byte order at this point */

   /* convert UUID to local byte order */
   memcpy(&uuid, hash, sizeof(UUID));
   uuid.time_low = ntohl(uuid.time_low);
   uuid.time_mid = ntohs(uuid.time_mid);
   uuid.time_hi_and_version = ntohs(uuid.time_hi_and_version);

   /* put in the variant and version bits */
   uuid.time_hi_and_version &= 0x0FFF;
   uuid.time_hi_and_version |= (3 << 12);
   uuid.clock_seq_hi_and_reserved &= 0x3F;
   uuid.clock_seq_hi_and_reserved |= 0x80;

   snprintf(str_uuid, str_uuid_len,
            "%8.8x-%4.4x-%4.4x-%2.2x%2.2x-%2.2x%2.2x%2.2x%2.2x%2.2x%2.2x",
            uuid.time_low, uuid.time_mid, uuid.time_hi_and_version,
            uuid.clock_seq_hi_and_reserved, uuid.clock_seq_low,
            (UINT8)uuid.node[0],(UINT8)uuid.node[1],(UINT8)uuid.node[2],
            (UINT8)uuid.node[3],(UINT8)uuid.node[4],(UINT8)uuid.node[5]);
}

CmsMsgHeader *build_msg_get_tbl(const char *tableName)
{
   int len = 0;
   CmsMsgHeader *msg = NULL;
   CmsModSwMsgType type = CMS_MSG_LCM_GET_TBL_FROM_DB_REQUEST;

   if (tableName == NULL)
   {
      cmsLog_error("Table name cannot be NULL");
      return msg;
   }

   len = sizeof(CmsMsgHeader) + sizeof(LcmGetTblFromDbRequest);
   msg = (CmsMsgHeader *)cmsMem_alloc(len, ALLOC_ZEROIZE);
   if (msg == NULL)
   {
      cmsLog_error("Failed to allocate %d bytes for msg 0x%x",
                   len, type);
      return msg;
   }

   msg->type = type;
   msg->src = MAKE_SPECIFIC_EID(gettid(), EID_BBCD);
   msg->dst = EID_LCM_MD;
   msg->flags_request = 1;
   msg->dataLength = sizeof(LcmGetTblFromDbRequest);
   if (tableName[0] != '\0')
   {
      LcmGetTblFromDbRequest *msgPayload = 
         (LcmGetTblFromDbRequest*)(msg + 1);
      strncpy(msgPayload->tableName, tableName,
              sizeof(msgPayload->tableName));
   }

   return msg;
}
