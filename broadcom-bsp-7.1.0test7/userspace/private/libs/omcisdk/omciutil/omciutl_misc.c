/***********************************************************************
 *
 *  Copyright (c) 2018 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:omcid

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

/*****************************************************************************
*    Description:
*
*      OMCI common utility APIs.
*      APIs in this file may be used by an external process.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <fcntl.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <ctype.h>
#include <string.h>

#include "omciutl_cmn.h"
#include "omciutl_local.h"


/* ---- Private Constants and Types --------------------------------------- */

#define MAX_OPTS        16
#define MAX_DUMP_WIDTH  32


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

static FILE *fsDebug = NULL;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omciUtl_isBufEmpty
*  PURPOSE:   Check whether the given buffer is empty.
*  PARAMETERS:
*      bufP - pointer to the buffer.
*      len - buffer length.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omciUtl_isBufEmpty(UINT8 *bufP, UINT32 len)
{
    if (bufP == NULL)
    {
        printf("bufP is NULL\n");
        return TRUE;
    }

    while (len--)
    {
        if (*bufP++) return FALSE;
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_removeTrailingSpace
*  PURPOSE:   Remove trailing spaces from a string.
*  PARAMETERS:
*      strP - pointer to a string.
*  RETURNS:
*      String with trailing space removed.
*  NOTES:
*      None.
*****************************************************************************/
char *omciUtl_removeTrailingSpace(char *strP)
{
    char *tailP = NULL;
    size_t len = 0;

    if (strP == NULL)
    {
        return NULL;
    }

    len = strlen(strP);

    if (len > 0)
    {
        tailP = strP + len - 1;

        while (tailP >= strP && isspace((unsigned char)*tailP))
        {
            tailP--;
        }

        tailP[1] = 0x0;
    }

    return strP;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_isValidIfName
*  PURPOSE:   Validate interface name string to prevent OS shell command
*             injection and buffer overflows when interface names are passed
*             into shell utilities (e.g., via salSystemAction/system() in sed,
*             ifconfig, ip, or nft commands).
*  PARAMETERS:
*      ifNameP - pointer to the interface name string.
*  RETURNS:
*      UBOOL8 - TRUE if interface name is safe and valid, FALSE otherwise.
*  NOTES:
*      Enforces strict whitelisting:
*      1. Rejects NULL pointers and empty strings ("").
*      2. Checks length to prevent buffer overflows.
*      3. Strictly permits only alphanumeric characters, '-', '_', '.', and ':'
*         (for VLAN/sub-interfaces), blocking shell metacharacters (';', '\'',
*         '"', '$()', '`', '|', '&', '\n', etc.) and sed delimiters ('/').
*****************************************************************************/
UBOOL8 omciUtl_isValidIfName(const char *ifNameP)
{
    const char *p = NULL;

    if ((ifNameP == NULL) || (*ifNameP == '\0'))
    {
        return FALSE;
    }

    /* Check length against OMCI_IFNAME_LEN. */
    if (strlen(ifNameP) >= OMCI_IFNAME_LEN)
    {
        return FALSE;
    }

    for (p = ifNameP; *p != '\0'; p++)
    {
        /* Allow strictly alphanumeric, '-', '_', '.', and ':'. */
        if (!isalnum((unsigned char)*p) &&
          *p != '-' && *p != '_' && *p != '.' && *p != ':')
        {
            return FALSE;
        }
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_dumpMem
*  PURPOSE:   Function to dump memory.
*  PARAMETERS:
*      pBuf - pointer to the buffer to be printed.
*      len - buffer length.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_dumpMem(unsigned char *pBuf, int len)
{
    char buf[BUFLEN_128] = {0};
    UINT16 offset = 0, wrote = 0, max = sizeof(buf);
    int i;

    if (pBuf == NULL)
    {
        printf("pBuf is NULL\n");
        return;
    }

    for (i = 0; i < len; i++)
    {
        if (i % 4 == 0)
        {
            if (offset != 0)
            {
                omciutl_print("%s", buf);
                offset = 0;
            }

            wrote = snprintf(&buf[offset], max - offset, "\n0x%04X: ", i);
            offset += wrote;
        }

        wrote = snprintf(&buf[offset], max - offset, "%02X ", *pBuf++);
        offset += wrote;
    }

    if (offset != 0)
    {
        omciutl_print("%s", buf);
    }

    omciutl_print("\n\n");
}

/*****************************************************************************
*  FUNCTION:  omciUtl_dumpMemToFile
*  PURPOSE:   Function to dump memory.
*  PARAMETERS:
*      fs - file stream.
*      pBuf - pointer to the buffer to be printed.
*      len - buffer length.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_dumpMemToFile(FILE *fs, unsigned char *pBuf, int len)
{
    int i;

    if ((fs == NULL) || (pBuf == NULL))
    {
        printf("Invalid argument, fs=%p, pBuf=%p\n", fs, pBuf);
        return;
    }

    for (i = 0; i < len; i++)
    {
        if (i % 4 == 0)
        {
            fprintf(fs, "\n0x%04X: ", i);
        }
        fprintf(fs, "%02X ", *pBuf++);
    }
    fprintf(fs, "\n\n");
}

/*****************************************************************************
*  FUNCTION:  omciUtl_dumpPacketDetailed
*  PURPOSE:   Function to dump OMCI packet.
*  PARAMETERS:
*      pPacket - pointer to OMCI packet.
*      len - OMCI packet length.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_dumpPacketDetailed(omciPacket *pPacket, int len)
{
    UINT16 tcId;
    UINT16 meClass;
    UINT16 meInst;

    if (pPacket == NULL)
    {
        printf("pPacket is NULL\n");
        return;
    }

    tcId = OMCI_PACKET_TC_ID(pPacket);
    meClass = OMCI_PACKET_ME_CLASS(pPacket);
    meInst = OMCI_PACKET_ME_INST(pPacket);

    omciutl_print("Length         : %d\n\n", len);

    omciutl_print("Transaction ID : 0x%02X%02X\n", pPacket->tcId[0], pPacket->tcId[1]);
    omciutl_print("      Priority : 0x%04X\n", OMCI_PACKET_PRIORITY(pPacket));
    omciutl_print("          TcId : 0x%04X\n", tcId);

    omciutl_print("Message Type   : 0x%02X\n", pPacket->msgType);
    omciutl_print("            DB : 0x%02X\n", OMCI_PACKET_DB(pPacket));
    omciutl_print("            AR : 0x%02X\n", OMCI_PACKET_AR(pPacket));
    omciutl_print("            AK : 0x%02X\n", OMCI_PACKET_AK(pPacket));

    omciutl_print("Device ID      : 0x%02X\n", pPacket->devId);

    omciutl_print("ME Class       : %05d (0x%04X)\n", meClass, meClass);
    omciutl_print("ME Instance    : %05d (0x%04X)\n", meInst, meInst);

    omciutl_print("\nHeader  :");
    omciUtl_dumpMem((unsigned char *)(pPacket), OMCI_PACKET_A_HDR_SIZE);

    omciutl_print("Message :");
    omciUtl_dumpMem((unsigned char *)(OMCI_PACKET_MSG(pPacket)),
      OMCI_PACKET_A_MSG_SIZE);

    if (OMCI_CHECK_DEV_ID_B(pPacket))
    {
        omciutl_print("MIC :");
        omciUtl_dumpMem((unsigned char *)OMCI_PACKET_CRC(pPacket),
          OMCI_PACKET_MIC_SIZE);
    }
    else
    {
        omciutl_print("Trailer :");
        omciUtl_dumpMem((unsigned char *)(pPacket->A.trailer),
          OMCI_PACKET_A_TRAILER_SIZE);
    }
}

/*****************************************************************************
*  FUNCTION:  omciUtl_dumpPacketDetailedToFile
*  PURPOSE:   Function to dump OMCI packet.
*  PARAMETERS:
*      fs - file stream.
*      pPacket - pointer to OMCI packet.
*      len - OMCI packet length.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_dumpPacketDetailedToFile(FILE *fs, omciPacket *pPacket, int len)
{
    UINT16 tcId;
    UINT16 meClass;
    UINT16 meInst;

    if ((fs == NULL) || (pPacket == NULL))
    {
        printf("Invalid argument, fs=%p, pPacket=%p\n", fs, pPacket);
        return;
    }

    tcId = OMCI_PACKET_TC_ID(pPacket);
    meClass = OMCI_PACKET_ME_CLASS(pPacket);
    meInst = OMCI_PACKET_ME_INST(pPacket);

    fprintf(fs, "Length         : %d\n\n", len);

    fprintf(fs, "Transaction ID : 0x%02X%02X\n", pPacket->tcId[0],
      pPacket->tcId[1]);
    fprintf(fs, "      Priority : 0x%04X\n", OMCI_PACKET_PRIORITY(pPacket));
    fprintf(fs, "          TcId : 0x%04X\n", tcId);

    fprintf(fs, "Message Type   : 0x%02X\n", pPacket->msgType);
    fprintf(fs, "            DB : 0x%02X\n", OMCI_PACKET_DB(pPacket));
    fprintf(fs, "            AR : 0x%02X\n", OMCI_PACKET_AR(pPacket));
    fprintf(fs, "            AK : 0x%02X\n", OMCI_PACKET_AK(pPacket));

    fprintf(fs, "Device ID      : 0x%02X\n", pPacket->devId);

    fprintf(fs, "ME Class       : %05d (0x%04X)\n", meClass, meClass);
    fprintf(fs, "ME Instance    : %05d (0x%04X)\n", meInst, meInst);

    fprintf(fs, "\nHeader  :");
    omciUtl_dumpMemToFile(fs, (unsigned char *)(pPacket),
      OMCI_PACKET_A_HDR_SIZE);

    fprintf(fs, "Message :");
    omciUtl_dumpMemToFile(fs, (unsigned char *)(OMCI_PACKET_MSG(pPacket)),
      OMCI_PACKET_A_MSG_SIZE);

    if (OMCI_CHECK_DEV_ID_B(pPacket))
    {
        fprintf(fs, "MIC :");
        omciUtl_dumpMemToFile(fs, (unsigned char *)OMCI_PACKET_CRC(pPacket),
          OMCI_PACKET_MIC_SIZE);
    }
    else
    {
        fprintf(fs, "Trailer :");
        omciUtl_dumpMemToFile(fs, (unsigned char *)(pPacket->A.trailer),
          OMCI_PACKET_A_TRAILER_SIZE);
    }
}

/*****************************************************************************
*  FUNCTION:  omciUtl_dumpMemWidth
*  PURPOSE:   Function to dump memory.
*  PARAMETERS:
*      pBuf - pointer to the buffer to be printed.
*      len - buffer length.
*      width - dump width.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_dumpMemWidth(unsigned char *pBuf, int len, int width)
{
    char buf[BUFLEN_128] = {0};
    UINT16 offset = 0, wrote = 0, max = sizeof(buf);
    int i;

    if (pBuf == NULL)
    {
        printf("pBuf is NULL\n");
        return;
    }

    if (width > MAX_DUMP_WIDTH)
    {
        printf("Do not handle width=%d, max=%d\n", width, MAX_DUMP_WIDTH);
        return;
    }

    for (i = 0; i < len; i++)
    {
        if (i % width == 0)
        {
            if (offset != 0)
            {
                omciutl_print("%s", buf);
                offset = 0;
            }

            wrote = snprintf(&buf[offset], max - offset, "\n0x%04X: ", i);
            offset += wrote;
        }

        wrote = snprintf(&buf[offset], max - offset, "%02X ", *pBuf++);
        offset += wrote;

        if ((i + 1) % 4 == 0)
        {
            wrote = snprintf(&buf[offset], max - offset, " ");
            offset += wrote;
        }
    }

    if (offset != 0)
    {
        omciutl_print("%s", buf);
    }
}

/*****************************************************************************
*  FUNCTION:  omciUtl_dumpMemWidthToFile
*  PURPOSE:   Function to dump memory.
*  PARAMETERS:
*      fs - file stream.
*      pBuf - pointer to the buffer to be printed.
*      len - buffer length.
*      width - dump width.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_dumpMemWidthToFile(FILE *fs, unsigned char *pBuf, int len,
  int width)
{
    int i;

    if ((fs == NULL) || (pBuf == NULL))
    {
        printf("Invalid argument, fs=%p, pBuf=%p\n", fs, pBuf);
        return;
    }

    for (i = 0; i < len; i++)
    {
        if (i % width == 0)
        {
            fprintf(fs, "\n0x%04X: ", i);
        }
        fprintf(fs, "%02X ", *pBuf++);
        if ((i + 1) % 4 == 0)
        {
            fprintf(fs, " ");
        }
    }
}

/*****************************************************************************
*  FUNCTION:  omciUtl_dumpPacket
*  PURPOSE:   Function to dump OMCI packet.
*  PARAMETERS:
*      pPacket - pointer to OMCI packet.
*      len - OMCI packet length.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_dumpPacket(omciPacket *pPacket, int len)
{
    UINT16 tcId;
    UINT16 meClass;
    UINT16 meInst;
    char resultBuf[BUFLEN_64] = {0};
    const char *msgNameP = NULL;

    if (pPacket == NULL)
    {
        printf("pPacket is NULL\n");
        return;
    }

    if (len < OMCI_PACKET_B_HDR_SIZE)
    {
        omciutl_print("Invalid message len %d, minimum %d\n\n",
          len, OMCI_PACKET_B_HDR_SIZE);
        return;
    }

    msgNameP = omciUtl_getOmciMsgName(OMCI_PACKET_MT(pPacket));
    tcId = OMCI_PACKET_TC_ID(pPacket);
    meClass = OMCI_PACKET_ME_CLASS(pPacket);
    meInst = OMCI_PACKET_ME_INST(pPacket);

    omciutl_print("Transaction ID <0x%02X%02X> : Prio <%d>, tcId <%d>\n",
      pPacket->tcId[0], pPacket->tcId[1], OMCI_PACKET_PRIORITY(pPacket), tcId);

    omciutl_print("Message Type <0x%02X> : DB <0x%02X>, "
      "AR <0x%02X>, AK <0x%02X>, MT <%d> <%s>\n",
      pPacket->msgType, OMCI_PACKET_DB(pPacket), OMCI_PACKET_AR(pPacket),
      OMCI_PACKET_AK(pPacket), OMCI_PACKET_MT(pPacket), msgNameP);

    omciutl_print("Device ID <0x%02X>\n", pPacket->devId);

    omciutl_print("ME Class <%d>, Instance <%d>\n", meClass, meInst);

    (void)snprintf(resultBuf, sizeof(resultBuf), "<Result:%d>",
      OMCI_PACKET_MSG(pPacket)[0]);

    if (OMCI_CHECK_DEV_ID_B(pPacket))
    {
        omciUtl_dumpMemWidth((unsigned char *)(pPacket),
          OMCI_PACKET_B_HDR_SIZE, OMCI_PACKET_B_HDR_SIZE);
    }
    else
    {
        omciUtl_dumpMemWidth((unsigned char *)(pPacket),
          OMCI_PACKET_A_HDR_SIZE, OMCI_PACKET_A_HDR_SIZE);
    }

    if (OMCI_CHECK_DEV_ID_A(pPacket))
    {
        omciUtl_dumpMemWidth((unsigned char *)(OMCI_PACKET_MSG(pPacket)),
          OMCI_PACKET_A_MSG_SIZE, 16);
        omciUtl_dumpMemWidth((unsigned char *)(pPacket->A.trailer),
          OMCI_PACKET_A_TRAILER_SIZE, OMCI_PACKET_A_TRAILER_SIZE);
    }
    else
    {
        omciUtl_dumpMemWidth((unsigned char *)(OMCI_PACKET_MSG(pPacket)),
          len - OMCI_PACKET_B_HDR_SIZE, 16);
    }
    omciutl_print("\n\n");
}

/*****************************************************************************
*  FUNCTION:  omciUtl_dumpPacketToFile
*  PURPOSE:   Function to dump OMCI packet.
*  PARAMETERS:
*      fs - file stream.
*      pPacket - pointer to OMCI packet.
*      len - OMCI packet length.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_dumpPacketToFile(FILE *fs, omciPacket *pPacket, int len)
{
    UINT16 tcId;
    UINT16 meClass;
    UINT16 meInst;
    char resultBuf[BUFLEN_64] = {0};
    const char *msgNameP = NULL;

    if ((fs == NULL) || (pPacket == NULL))
    {
        printf("Invalid argument, fs=%p, pPacket=%p\n", fs, pPacket);
        return;
    }

    if (len < OMCI_PACKET_B_HDR_SIZE)
    {
        fprintf(fs, "Invalid message len %d, minimum %d\n\n",
          len, OMCI_PACKET_B_HDR_SIZE);
        return;
    }

    msgNameP = omciUtl_getOmciMsgName(OMCI_PACKET_MT(pPacket));
    tcId = OMCI_PACKET_TC_ID(pPacket);
    meClass = OMCI_PACKET_ME_CLASS(pPacket);
    meInst = OMCI_PACKET_ME_INST(pPacket);

    fprintf(fs, "Transaction ID <0x%02X%02X> : Prio <%d>, tcId <%d>\n",
      pPacket->tcId[0], pPacket->tcId[1],
      OMCI_PACKET_PRIORITY(pPacket), tcId);

    fprintf(fs, "Message Type <0x%02X> : DB <0x%02X>, "
      "AR <0x%02X>, AK <0x%02X>, MT <%d> <%s>\n",
      pPacket->msgType, OMCI_PACKET_DB(pPacket), OMCI_PACKET_AR(pPacket),
      OMCI_PACKET_AK(pPacket), OMCI_PACKET_MT(pPacket), msgNameP);

    fprintf(fs, "Device ID <0x%02X>\n", pPacket->devId);

    fprintf(fs, "ME Class <%d>, Instance <%d>\n", meClass, meInst);

    (void)snprintf(resultBuf, sizeof(resultBuf), "<Result:%d>",
      OMCI_PACKET_MSG(pPacket)[0]);

    omciUtl_dumpMemWidthToFile(fs, (unsigned char *)(pPacket),
        OMCI_PACKET_A_HDR_SIZE, OMCI_PACKET_A_HDR_SIZE);
    omciUtl_dumpMemWidthToFile(fs, (unsigned char *)(OMCI_PACKET_MSG(pPacket)),
        OMCI_PACKET_A_MSG_SIZE, 16);
    omciUtl_dumpMemWidthToFile(fs, (unsigned char *)(pPacket->A.trailer),
        OMCI_PACKET_A_TRAILER_SIZE, OMCI_PACKET_A_TRAILER_SIZE);
    fprintf(fs, "\n\n");
}

/*****************************************************************************
*  FUNCTION:  omciUtl_printHash
*  PURPOSE:   Print the hash result.
*  PARAMETERS:
*      noteP - a note string.
*      msgP - pointer to message to be printed.
*      msgLen - message length.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_printHash(char *noteP, UINT8 *msgP, UINT32 msgLen)
{
    UINT32 i;

    if ((noteP == NULL) || (msgP == NULL))
    {
        printf("Invalid argument, noteP=%p, msgP=%p\n", noteP, msgP);
        return;
    }

    omciutl_print("%s", noteP);

    for (i = 0; i < msgLen; i++)
    {
        omciutl_print("%02x", msgP[i]);
        if ((i % 4) == 3)
        {
            omciutl_print(" ");
        }
    }

    omciutl_print("\n");
}

/*****************************************************************************
*  FUNCTION:  omciUtl_HexToAscii
*  PURPOSE:   Convert hex string to ascii string.
*  PARAMETERS:
*      string - pointer to ascii string.
*      binString - pointer to hex string.
*      len - buffer length.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet omciUtl_HexToAscii(char *string, const char *binString, int len)
{
    char buf[3] = {0};
    int i;

    if ((string == NULL) || (binString == NULL))
    {
        printf("Invalid argument, string=%p, binString=%p\n",
          string, binString);
        return BCMRET_INVALID_ARGUMENTS;
    }

    if (len % 2)
    {
        omciutl_error("String must have an even number of chars (len=%d)",
          len);
        return BCMRET_INVALID_ARGUMENTS;
    }

    for (i = 0; i < len; i += 2)
    {
        (void)snprintf(buf, sizeof(buf), "%02X", binString[i/2] & 0xFF);
        string[i]   = buf[0];
        string[i+1] = buf[1];
    }

    /* set terminating null character */
    string[len] = '\0';

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_AsciiToHex
*  PURPOSE:   Convert ascii string to hex string.
*  PARAMETERS:
*      binString - pointer to hex string.
*      string - pointer to ascii string.
*      len - buffer length.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet omciUtl_AsciiToHex(char *binString, const char *string, int len)
{
    char buf[3] = {0};
    int i;

    if ((string == NULL) || (binString == NULL))
    {
        printf("Invalid argument, string=%p, binString=%p\n",
          string, binString);
        return BCMRET_INVALID_ARGUMENTS;
    }

    if (len % 2)
    {
        omciutl_error("String must have an even number of chars (len=%d)",
          len);
        return BCMRET_INVALID_ARGUMENTS;
    }

    errno = 0;
    for (i = 0; i < len; i += 2)
    {
        buf[0] = string[i];
        buf[1] = string[i + 1];

        binString[i/2] = (char)strtoul(buf, (char **)NULL, 16);
        if (errno)
        {
            omciutl_error("%s: %s", strerror(errno), buf);
            return BCMRET_INVALID_ARGUMENTS;
        }
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omciUtil_ioctlWrap
*  PURPOSE:   ioctl wrapper.
*  PARAMETERS:
*      fd - file descriptor.
*      req - ioctl req.
*      argp - pointer to ioctl argument.
*  RETURNS:
*      return code.
*  NOTES:
*      None.
*****************************************************************************/
int omciUtil_ioctlWrap(int fd, int req, void *argp)
{
    int rc;

    rc = ioctl(fd, req, argp);
    return rc;
}

/*****************************************************************************
*  FUNCTION:  omciUtil_getPortType
*  PURPOSE:   Get ETH UNI port type (ONT|RG) from the given bitmap.
*  PARAMETERS:
*      port - 0-based ETH port OAM index.
*      typesAll - ETH port type bitmap.
*  RETURNS:
*      OmciEthPortType.
*  NOTES:
*      None.
*****************************************************************************/
OmciEthPortType omciUtil_getPortType(UINT8 port, UINT32 typesAll)
{
    OmciEthPortType portType = OMCI_ETH_PORT_TYPE_NONE;

    if (port < OMCI_PHY_ETH_PORT_MAX)
    {
        portType = omciGetEthPortType(typesAll, port);
    }
    else
    {
        omciutl_error("Invalid ETH port=%d, set to type ONT", port);
        portType = OMCI_ETH_PORT_TYPE_ONT;
    }

    return portType;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_openDebugFile
*  PURPOSE:   Open debug file.
*  PARAMETERS:
*      None.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet omciUtl_openDebugFile(void)
{
    BcmRet ret = BCMRET_SUCCESS;
    int r;

    omciUtl_closeDebugFile();

    /* If OMCI_VAR_DIR directory does not exist then create it. */
    r = mkdir(OMCI_VAR_DIR, 0777);
    if ((r < 0) && (errno != EEXIST))
    {
        omciutl_error("mkdir failed, r=%d, errno=%d", r, errno);
        return BCMRET_OPEN_FILE_ERROR;
    }

    if ((fsDebug = fopen(OMCI_DEBUG_FILE_NAME, "w")) == NULL)
    {
        omciutl_error("Failed to open %s for write", OMCI_DEBUG_FILE_NAME);
        ret = BCMRET_OPEN_FILE_ERROR;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_closeDebugFile
*  PURPOSE:   Close debug file.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_closeDebugFile(void)
{
    if (fsDebug != NULL)
    {
        fclose(fsDebug);
        fsDebug = NULL;
    }
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getOmciDebugFile
*  PURPOSE:   Get debug file descriptor.
*  PARAMETERS:
*      None.
*  RETURNS:
*      File descriptor.
*  NOTES:
*      None.
*****************************************************************************/
FILE *omciUtl_getOmciDebugFile(void)
{
    return fsDebug;
}

/*****************************************************************************
*  FUNCTION:  lookupDebugCmd
*  PURPOSE:   Look up the debug command from the command table.
*  PARAMETERS:
*      funcNameP - function name.
*      funcPtr - function pointer.
*      cmdTableP - pointer to the debug command table.
*      tableSize - debug command table size.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void lookupDebugCmd(char *funcNameP, OmciDebugFunc *funcPtr,
  OmciDebugCmd *cmdTableP, UINT32 tableSize)
{
    UINT32 idx;

    if ((funcNameP == NULL) || (funcPtr == NULL) || (cmdTableP == NULL))
    {
        printf("Invalid argument, funcNameP=%p, funcPtr=%p, cmdTableP=%p\n",
          funcNameP, funcPtr, cmdTableP);
        return;
    }

    *funcPtr = NULL;

    for (idx = 0; idx < tableSize; idx++)
    {
        if (strcasecmp(funcNameP, cmdTableP[idx].funcName) == 0)
        {
            *funcPtr = (OmciDebugFunc)cmdTableP[idx].funcPtr;
            return;
        }
    }
}

/*****************************************************************************
*  FUNCTION:  omciUtl_ddi
*  PURPOSE:   OMCI Developer Debug Interface call.
*  PARAMETERS:
*      cmdLen - debug command len.
*      cmdP - debug command string.
*      cmdTableP - pointer to the debug command table.
*      tableSize - debug command table size.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_ddi(UINT32 cmdLen, UINT8 *cmdP, OmciDebugCmd *cmdTableP,
  UINT32 tableSize)
{
    char cmdLine[OMCI_DEBUG_MSG_DATA_LEN_MAX + 1] = {0};
    SINT32 argc = 0;
    char *argv[MAX_OPTS] = {NULL};
    char *argvP = NULL;
    uintptr_t args[MAX_OPTS] = {0};
    char *last = NULL;
    int tokenLen;
    OmciDebugFunc funcPtr = NULL;

    if ((cmdP == NULL) || (cmdTableP == NULL))
    {
        printf("Invalid argument, cmdP=%p, cmdTableP=%p\n",
          cmdP, cmdTableP);
        return;
    }

    if (cmdLen > OMCI_DEBUG_MSG_DATA_LEN_MAX)
    {
        omciutl_error("Oversized command, len=%u, max=%u",
          cmdLen, OMCI_DEBUG_MSG_DATA_LEN_MAX);
        return;
    }

    (void)snprintf(cmdLine, sizeof(cmdLine), "%s", cmdP);
    /* In case cmdP is not terminated properly. */
    cmdLine[cmdLen] = '\0';

    memset(&args, 0x0, sizeof(args));

    argv[0] = strtok_r(cmdLine, " ", &last);

    /* First argument is function name. */
    if (argv[0] != NULL)
    {
        for (argc = 1; argc < MAX_OPTS; argc++)
        {
            argv[argc] = strtok_r(NULL, " ", &last);
            if (argv[argc] == NULL)
            {
                break;
            }

            argvP = argv[argc];
            if ((argvP[0] == '0') && ((argvP[1] == 'x') || (argvP[1] == 'X')))
            {
                /* Argument in Hex. */
                args[argc] = (uintptr_t)strtoul(&argvP[0], (char**)NULL, 16);
            }
            else if (argvP[0] == '"')
            {
                /* Argument in string. */
                tokenLen = strlen(argvP);
                argvP[tokenLen - 1] = 0;
                args[argc] = (uintptr_t)&argvP[1];
            }
            else
            {
                /* Argument in decimal. */
                args[argc] = (uintptr_t)atoi(&argvP[0]);
            }
        }

        funcPtr = NULL;
        lookupDebugCmd(argv[0], &funcPtr, cmdTableP, tableSize);

        if (funcPtr != NULL)
        {
            funcPtr(args[1], args[2], args[3], args[4], args[5], args[6],
              args[7], args[8], args[9], args[10], args[11], args[12],
              args[13], args[14], args[15]);
        }
        else
        {
            omciutl_print("Unsupported function: %s\n", argv[0]);
        }
    }
    else
    {
        omciutl_print("\nInvalid format.\n");
    }
}

/*****************************************************************************
*  FUNCTION:  omciUtl_redirectOutput
*  PURPOSE:   Redirect standard output or error to a file.
*  PARAMETERS:
*      outFd - stdout or stderr file descriptor.
*      fileNameP - file name where the stdout or stderr is redirected to.
*  RETURNS:
*      Saved original outFd on success, < 0 otherwise.
*  NOTES:
*      None.
*****************************************************************************/
int omciUtl_redirectOutput(int outFd, char *fileNameP)
{
    int savedFd = -1;
    int fd = 0;
    int rc = 0;

    if (((outFd != STDOUT_FILENO) && (outFd != STDERR_FILENO)) ||
      (fileNameP == NULL))
    {
        omciutl_error("Invalid argument, outFd=%d, fileNameP=%p\n",
          outFd, fileNameP);
        return (-1);
    }

    /* Save the original file descriptor. */
    savedFd = (outFd == STDOUT_FILENO) ?
      dup(STDOUT_FILENO) : dup(STDERR_FILENO);
    if (savedFd == -1)
    {
        omciutl_error("dup(%d) failed", outFd);
        return (-1);
    }

    /* Open the file for redirection. */
    fd = open(fileNameP, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd == -1)
    {
        omciutl_error("open failed");
        close(savedFd);
        return (-1);
    }

    /* Redirect outFd to the file. */
    rc = (outFd == STDOUT_FILENO)?
      dup2(fd, STDOUT_FILENO) : dup2(fd, STDERR_FILENO);
    if (rc == -1)
    {
        omciutl_error("dup2(%d) failed", outFd);
        close(fd);
        close(savedFd);
        return (-1);
    }

    close(fd);
    return savedFd;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_restoreOutput
*  PURPOSE:   Restore redirected output back to stdout or stderr.
*  PARAMETERS:
*      outFd - stdout or stderr file descriptor.
*      savedFd - saved original outFd.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_restoreOutput(int outFd, int savedFd)
{
    if (((outFd != STDOUT_FILENO) && (outFd != STDERR_FILENO)) || (savedFd < 0))
    {
        omciutl_error("Invalid argument, outFd=%d, savedFd=%d\n",
          outFd, savedFd);
        return;
    }

    (outFd == STDOUT_FILENO) ? (void)fflush(stdout) : (void)fflush(stderr);
    if (dup2(savedFd, outFd) == -1)
    {
        omciutl_error("dup2() failed to restore %d\n", outFd);
    }

    close(savedFd);
}

#ifdef SUPPORT_NF_TABLES
/*****************************************************************************
*  FUNCTION:  omciUtl_removeNftRulesByComment
*  PURPOSE:   Delete nft rules using comment string as key.
*  PARAMETERS:
*      familyTableNameP - table name.
*      chainNameP - chain name.
*      commentP - unique comment string used when the rule is created.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_removeNftRulesByComment(const char *familyTableNameP,
  const char *chainNameP, const char *commentP)
{
    FILE *fp = NULL;
    char cmd[BUFLEN_512] = {0};
    char line[BUFLEN_512] = {0};
    char *subsP = NULL;
    int handle;

    snprintf(cmd, sizeof(cmd), " nft -a list chain %s %s 2>/dev/null",
      familyTableNameP, chainNameP);

    fp = popen(cmd, "r");
    if (fp)
    {
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            if (strstr(line, commentP))
            {
                subsP = strstr(line, "#");
                if (subsP != NULL)
                {
                    sscanf(subsP, "# handle %d", &handle);

                    /* nft delete rule by handle. */
                    snprintf(cmd, sizeof(cmd),
                      "nft 'delete rule %s %s handle %d' 2>/dev/null",
                      familyTableNameP, chainNameP, handle);
                    if (system(cmd) < 0)
                    {
                        omciutl_error("system(%s) failed", cmd);
                    }
                }
            }
        }

        (void)pclose(fp);
    }
}
#endif /* SUPPORT_NF_TABLES */
