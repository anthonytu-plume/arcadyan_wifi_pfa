/***********************************************************************
 *
 *  Copyright (c) 2010  Broadcom Corporation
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

#ifdef DMP_X_ITU_ORG_GPON_1	/* aka SUPPORT_OMCI */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <ctype.h>
#include <sys/stat.h>
#include <sys/time.h>

#include "cms.h"
#include "cms_msg.h"
#include "cms_util.h"
#include "cgi_omci.h"
#include "cgigpon_wrap.h"
#include "omcicust_defs.h"


// globals
UINT8 cgiOmciRawMsgInProgress = 0;
omciPacket rawPacket;
UINT16 rawPacketcnt = 0;
omci_raw_buffer_row_t omci_raw_buffer[OMCI_RAW_BUFFER_SIZE];
UINT16 omci_raw_buffer_wptr = 0;
UINT16 omci_raw_buffer_rptr = 0;


// Main entry for OMCI raw message interface
void cgiOmciRaw(char *query, FILE *fs)
{
    UINT8 *msg = NULL;
    char buf[4000] = {0};
    UINT32 bsize;
    char *hexStrBuf = NULL;

    if (sscanf(query, "send=%3960s", buf) == 1)
    {
        if (CMSRET_SUCCESS == cmsUtl_hexStringToBinaryBuf(buf, &msg, &bsize))
        {
            if (bsize >= OMCI_PACKET_A_HDR_SIZE)
            {
                if (cgiOmci_sendRawToOmcid(msg, bsize) == CMSRET_SUCCESS)
                {
                    fprintf(fs, "OK\n");
                }
                else
                {
                    fprintf(fs, "ERROR\n");
                }
            }
        }
        CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
    }
    else if (strcmp(query, "get") == 0)
    {
        cgiOmci_convertOmciRowsToHexString(&hexStrBuf);
        if (hexStrBuf != NULL)
        {
            fprintf(fs, "%s\n", hexStrBuf);
            CMSMEM_FREE_BUF_AND_NULL_PTR(hexStrBuf);
        }
    }
}

#if !defined(OMCI_RAW_MSG_SUPPORT)

CmsRet cgiOmci_sendRawToOmcid(
  UINT8 *rawmsg __attribute__((unused)),
  UINT16 rawmsgLen __attribute__((unused)))
{
    cmsLog_error("OMCI raw command mode is disabled in release builds.");
    return CMSRET_REQUEST_DENIED;
}

#else /* OMCI_RAW_MSG_SUPPORT */

CmsRet cgiOmci_sendRawToOmcid(UINT8 *rawmsg, UINT16 rawmsgLen)
{
    char buf[sizeof(CmsMsgHeader) + sizeof(omciPacket)] = {0};
    CmsMsgHeader *msg = (CmsMsgHeader*)buf;
    omciPacket *packet = (omciPacket*)(msg + 1);
    CmsRet ret = CMSRET_SUCCESS;

    if (rawmsgLen > sizeof(omciPacket))
    {
        cmsLog_error("Invalid rawmsgLen %d (max %zu)",
          rawmsgLen, sizeof(omciPacket));
        return CMSRET_INVALID_ARGUMENTS;
    }

    memcpy(packet, rawmsg, rawmsgLen);

    if ((packet->devId != OMCI_PACKET_DEV_ID_A) &&
      (packet->devId != OMCI_PACKET_DEV_ID_B))
    {
        cmsLog_error("cgiOmci_sendRawToOmcid: reject devId=%d",
          packet->devId);
        return CMSRET_INVALID_ARGUMENTS;
    }

    if ((packet->devId == OMCI_PACKET_DEV_ID_B) &&
      (OMCI_NTOHS(&packet->B.msgLen) > OMCI_PACKET_B_MSG_SIZE_MAX))
    {
        cmsLog_error("cgiOmci_sendRawToOmcid: reject B.msgLen=%u",
          OMCI_NTOHS(&packet->B.msgLen));
        return CMSRET_INVALID_ARGUMENTS;
    }

    omciReqMsgInit(msg);
    msg->sequenceNumber = 1;

    //numMsgRx = 0;
    cgiOmciRawMsgInProgress = 1;

    cgiOmci_addCrc(packet, cgiOmci_getEid());

    if ((ret = cmsMsg_send(msgHandle, msg)) != CMSRET_SUCCESS)
    {
        cmsLog_error("Could not send out CMS_MSG_OMCI_COMMAND_REQUEST "
          "with msgType=%d, ret=%d",
          packet->msgType, ret);
    }
    else
    {
        cmsLog_debug("Sent CMS_MSG_OMCI_COMMAND_REQUEST with msgType = %d",
          packet->msgType);
    }

    return ret;
}

#endif /* OMCI_RAW_MSG_SUPPORT */

void cgiOmci_queueRawPacket(omciPacket *packet)
{
    memcpy(&omci_raw_buffer[omci_raw_buffer_wptr].packet, packet,
      sizeof(omciPacket));
    gettimeofday(&omci_raw_buffer[omci_raw_buffer_wptr].timestamp, NULL);
    omci_raw_buffer_wptr = (omci_raw_buffer_wptr + 1) % OMCI_RAW_BUFFER_SIZE;
    if (omci_raw_buffer_wptr == omci_raw_buffer_rptr)
    {
        omci_raw_buffer_rptr =
          (omci_raw_buffer_rptr + 1) % OMCI_RAW_BUFFER_SIZE;
    }
}

/* Convert OMCI buffer rows (raw OMCI message + timestamp) into hexstring. */
void cgiOmci_convertOmciRowsToHexString(char **bufPP)
{
    UINT8 *msg = NULL;
    char *buf = NULL;
    int i;
    int n;
    int numpackets;
    omci_raw_buffer_row_t *row;
    char *cur;
    char *end;
    UINT32 hexBufLen;

    numpackets = ((int)omci_raw_buffer_wptr - (int)omci_raw_buffer_rptr +
      OMCI_RAW_BUFFER_SIZE) % OMCI_RAW_BUFFER_SIZE;

    /*
     * Respond to HTTP client even if numpackets = 0, the process may not
     * have the chance to check the response from OMCID yet at this point.
     */
    hexBufLen = sizeof(omci_raw_buffer_row_t) * numpackets * 3 + 128;
    buf = cmsMem_alloc(hexBufLen, ALLOC_ZEROIZE);
    if (buf == NULL)
    {
        cmsLog_error("cmsMem_alloc(%u) failed", hexBufLen);
        return;
    }

    *bufPP = buf;

    cur = buf;
    end = buf + hexBufLen;

    cur += snprintf(cur, end - cur, "%d:\n", numpackets);
    for (n = 0; n < numpackets; n++)
    {
        int len;

        row = &omci_raw_buffer[omci_raw_buffer_rptr];
        omci_raw_buffer_rptr = (omci_raw_buffer_rptr + 1) % OMCI_RAW_BUFFER_SIZE;
        len = OMCI_PACKET_SIZE(&row->packet);
        msg = (UINT8*)&row->packet;
        cur += snprintf(cur, end-cur, "%d.%03d:", (SINT32)(row->timestamp.tv_sec),
          (SINT32)(row->timestamp.tv_usec / 1000));
        for (i = 0; i < len; i++)
        {
            cur += snprintf(cur, end-cur, "%02x", msg[i] & 0xff);
        }
        cur += snprintf(cur, end-cur, "\n");
    }
    cur += snprintf(cur, end-cur, "\n");
}

#endif //DMP_X_ITU_ORG_GPON_1
