/***********************************************************************
 *
 *
<:copyright-BRCM:2025:proprietary:standard

   Copyright (c) 2025 Broadcom 
   All Rights Reserved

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
#include <sys/types.h>
#include <unistd.h>
#include <errno.h>
#include <string.h> // for strlen()
#include <arpa/inet.h> // for ntohs()
#include "voice_md_util.h"
#include "dhcp_config_key.h" // for dhcpEncryptCfgFile()
#include "bcm_ulog.h" // for bcmuLog_xxx logging

#define MAX_STR 256
#define MAX_DHCP_OPTION_LEN 2048
#define FQDN_TYPE 0

/* ---- Private Constants -------------------------- */

static const char *cxcProvDhcpOptionsPrefix = "var";
static const char cxcProvDhcpV4OptionsFilePath[]   = "/%s/udhcpc/%s/option.env";
static const char cxcProvDhcpV4Option122FilePath[] = "/%s/udhcpc/%s/option122.out";
static const char cxcProvDhcpV6Option17FilePath[]  = "/%s/udhcp6c/%s/option17.out";
static const char cxcProvDhcpV6Option24FilePath[]  = "/%s/udhcp6c/%s/option24.out";
static const char cxcProvDhcpV6Option39FilePath[]  = "/%s/udhcp6c/%s/option39.out";

/* ---- Private Types -------------------------- */

/* ---- Private Function Prototypes -------------------------- */

/* ---- Private Variables ------------------------------------ */

/* ---- Private Functions ------------------------------------ */

/****************************************************************************
 ** FUNCTION:    parseFqdnFormat
 **
 ** PURPOSE:     Parse FQDN format from buffer.
 **
 ** PARAMETERS:  buf      (in)   Buffer to read FQDN formatted data
 **              bufLen   (in)   Length of FQDN formatted data
 **              fqdn     (out)  FQDN string (NULL terminated)
 **              fqdnLen  (in)   length of fqdn buffer
 **
 ** RETURNS:     None
 **
 ****************************************************************************/
static void parseFqdnFormat(const char *buf, int bufLen, char *fqdn, int fqdnLen)
{
    int i, subLen = 0;
    int len = (bufLen <= fqdnLen) ? bufLen : fqdnLen;   /* Use the smaller of the two */

    bcmuLog_debug("bufLen(%d), fqdnLen(%d)", bufLen, fqdnLen);

    if (!buf || !fqdn)
    {
        bcmuLog_error("Invalid input, buf(%p), fqdn(%p)", buf, fqdn);
        return;
    }

    /* Convert FQDN format to string
     * FQDN format:
     *  | len | value | len | value | ...
     *  eg. my.fqdn.com => 02 6D 79 04 66 71 64 6E 03 63 6F 6D  00
     *                    |   my   |     fqdn     |    com    | (optional)
     */
    for (i = 0; i < len; i++)
    {
        if (0 == subLen)
        {
            /* Store new length and replace with '.' */
            subLen = (unsigned char)buf[i];
            if (0 == subLen)
            {
                fqdn[(i > 0) ? (i - 1) : 0] = '\0';
            }
            else
            {
                if (i != 0)
                {
                    fqdn[i - 1] = '.';
                }
            }
        }
        else
        {
            fqdn[i - 1] = buf[i];
            subLen--;
        }
    }
    fqdn[(i > 0) ? (i - 1) : 0] = '\0';
}

/****************************************************************************
 ** FUNCTION:    getSubOptionDHCPv6
 **
 ** PURPOSE:     Get any specified sub-option data from DHCPv6 sub-option.
 **
 ** PARAMETERS:  subData      (in)   all of sub-option TLV
 **              subDataLen   (in)   total len of subData
 **              dstCode      (in)   target sub-option code
 **              outData      (out)  out sub-option data if found
 **              outDataMax   (in)   max outData buffer len
 **              outLen       (out)  number of bytes written to outData
 **
 ** RETURNS:     1 - found,  0 - not found
 **
 ****************************************************************************/
static int getSubOptionDHCPv6(const char *subData, int subDataLen, uint16_t dstCode,
                                   char *outData, int outDataMax, int *outLen)
{
    const char *buffPtr, *endPtr;
    uint16_t subCode, subLen;

    bcmuLog_debug("dstCode(%d), subDataLen(%d)", dstCode, subDataLen);

    *outLen = 0;

    buffPtr = subData;
    endPtr = &subData[subDataLen - 1]; /* Point to the last character */

    /* walk through all sub-option */
    while (buffPtr <= endPtr - 3) /* Account for tag and length read */
    {
        /* Read tag */
        subCode = ntohs(*((uint16_t *)(buffPtr)));
        buffPtr += sizeof(uint16_t);

        /* Read length */
        subLen = ntohs(*((uint16_t *)(buffPtr)));
        buffPtr += sizeof(uint16_t);

        if ((buffPtr + subLen - 1 <= endPtr) && (dstCode == subCode))
        {
            *outLen = subLen < outDataMax ? subLen : outDataMax;
            memcpy(outData, buffPtr, *outLen);
            return 1;
        }
        buffPtr += subLen;
    }

    return 0;
}

/****************************************************************************
 ** FUNCTION:     parseDHCPv6Option17
 **
 ** PURPOSE:      parse DHCPv6 option 17 sub-options TLV to obtain tftp Server Addr and
 **               tftp File name
 **
 ** PARAMETERS:   buffer          (in)   pointer to entire DHCPv6 option 17
 **               len             (in)   option 17 total len
 **               tftpServer      (out)  pointer to tftpServer buffer
 **               tftpServerLen   (in)   tftpServer buffer  len
 **               tftpFile        (out)  pointer to tftpFile buffer
 **               tftpFileLen     (in)   tftpFile buffer len
 **               provServer      (out)  pointer to provServer buffer
 **               provServerLen   (in)   provServer buffer len
 **               syslogServer    (out)  pointer to syslogServer buffer
 **               syslogServerLen (in)   syslogServer buffer len
 **
 ** RETURNS:      0 - successful,  others - fail.
 **
 ****************************************************************************/
static int parseDHCPv6Option17(const char *buffer, int len,
                               char *tftpServer, int tftpServerLen,
                               char *tftpFile, int tftpFileLen,
                               char *provServer, int provServerLen,
                               char *syslogServer, int syslogServerLen)
{
#define SUB_OPTION_TFTP_SERVER_ADDR  32
#define SUB_OPTION_CFG_FILE_NAME     33
#define SUB_OPTION_SYSLOG_SERVER     34
#define SUB_OPTION_CABLELABS_CONFIG  2171
#define ELEMENT_PROV_SERVER          3

    int offset = 0, subDataLen = 0, tmpLen = 0;
    char tmpBuff[MAX_STR] = {0};
    struct in6_addr in6Addr = {0};

    bcmuLog_debug("Entry");

    if (!len || !buffer || !tftpServer || !tftpServerLen || !tftpFile || !tftpFileLen
        || !provServer || !provServerLen || !syslogServer || !syslogServerLen)
    {
        bcmuLog_error("Invalid input");
        return -1;
    }

    offset += sizeof(uint16_t); /* skip option code */
    offset += sizeof(uint16_t); /* skip option code len */
    offset += sizeof(uint32_t); /* skip  enterprise id */
    subDataLen = len - offset;

    if (!getSubOptionDHCPv6(&buffer[offset], subDataLen,
                            SUB_OPTION_TFTP_SERVER_ADDR, tmpBuff,
                            sizeof(tmpBuff), &tmpLen))
    {
        bcmuLog_notice("get sub-option %d failed", SUB_OPTION_TFTP_SERVER_ADDR);
    }
    else
    {
        memcpy(&in6Addr.s6_addr, tmpBuff, sizeof(in6Addr.s6_addr));
        inet_ntop(AF_INET6, &in6Addr, tftpServer, tftpServerLen);
        bcmuLog_debug("found tftpServer = [%s]", tftpServer);
    }

    if (!getSubOptionDHCPv6(&buffer[offset], subDataLen,
                            SUB_OPTION_CFG_FILE_NAME, tftpFile, tftpFileLen,
                            &tmpLen))
    {
        bcmuLog_notice("get sub-option %d failed", SUB_OPTION_CFG_FILE_NAME);
    }
    else
    {
        bcmuLog_debug("found tftpFile = [%s]", tftpFile);
    }

    if (!getSubOptionDHCPv6(&buffer[offset], subDataLen,
                            SUB_OPTION_SYSLOG_SERVER, tmpBuff, sizeof(tmpBuff),
                            &tmpLen))
    {
        bcmuLog_notice("get sub-option %d failed", SUB_OPTION_SYSLOG_SERVER);
    }
    else
    {
        memset(&in6Addr, 0, sizeof(in6Addr));
        memcpy(&in6Addr.s6_addr, tmpBuff, sizeof(in6Addr.s6_addr));
        inet_ntop(AF_INET6, &in6Addr, syslogServer, syslogServerLen);
        bcmuLog_debug("found syslogServer = [%s]", syslogServer);
    }

    if (!getSubOptionDHCPv6(&buffer[offset], subDataLen,
                            SUB_OPTION_CABLELABS_CONFIG, tmpBuff,
                            sizeof(tmpBuff), &tmpLen))
    {
        bcmuLog_notice("get sub-option %d failed", SUB_OPTION_CABLELABS_CONFIG);
    }
    else
    {
        char tmpBuff2[MAX_STR] = {0};

        /* Parse elements */
        if (!getSubOptionDHCPv6(tmpBuff, tmpLen, ELEMENT_PROV_SERVER,
                                tmpBuff2, sizeof(tmpBuff2), &tmpLen))
        {
            bcmuLog_notice("get element %d failed", ELEMENT_PROV_SERVER);
        }
        else if (FQDN_TYPE == tmpBuff2[0])
        {
            parseFqdnFormat(tmpBuff2 + sizeof(uint8_t), /* Skip type code */
                            tmpLen - sizeof(uint8_t),   /* Skip type code */
                            provServer, provServerLen);
            bcmuLog_debug("found provServer = [%s]", provServer);
        }
    }

    return 0;
}

/****************************************************************************
 ** FUNCTION:     parseDHCPv4Option122
 **
 ** PURPOSE:      parse DHCPv4 option 122 sub-options TLV.
 **
 ** PARAMETERS:   buffer          (in)   pointer to entire DHCPv4 option 122
 **               len             (in)   option 122 total len
 **               provServer      (out)  pointer to provServer buffer
 **               provServerLen   (in)   provServer buffer len
 **
 ** RETURNS:      0 - successful,  others - fail.
 **
 ** NOTES:        Format of the option is a string of sub-options.
 **               Ex. <opt code: 122><len><suboption 3><suboption 6>
 **
 **               Sub-option 3:
 **                0  1  2  3  4  5  6  7  8  9  10 11 12 13 14 15 bytes
 **               |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
 **                ^  ^  ^  < FQDN format of length N - 1 >
 **                |  |  |
 **                |  |  Type (00 for FQDN)
 **                |  Length (N)
 **                Option (03)
 **
 **               Sub-option 6:
 **                0  1  2  3  4  5  6  7  8  9  10 11 12 13 14 15 bytes
 **               |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |
 **                ^  ^  < FQDN format of length N >
 **                |  |
 **                |  Length (N)
 **                Option (06)
 **
 **               Example:
 **                03 21 00 (Sub-option 3, length 33 bytes, FQDN type)
 **                  0e 6470652d6368692d353035373339 03 737973 07 636f6d63617374 03 6e6574 00
 **                  (FQDN string: "dpe-ash-505343.sys.comcast.net")
 **                06 09 (Sub-option 6, length 9 bytes)
 **                  05 4241534943 01 31 00
 **                  (FQDN string: "BASIC.1")
 **
 ****************************************************************************/
static int parseDHCPv4Option122(const char *buffer, int len,
                                char *provServer, int provServerLen)
{
#define SUB_OPTION_PROV_SERVER  3
#define MIN_SUB_OPTION_LEN 5

    int offset = 0, tmpLen = 0;

    bcmuLog_debug("Entry");

    if (len < MIN_SUB_OPTION_LEN || !buffer || !provServer || !provServerLen)
    {
        bcmuLog_error("Invalid input, buffer(%p), len(%d), provServer(%p), "
                      "provServerLen(%d)",
                      buffer, len, provServer, provServerLen);
        return -1;
    }

    offset += sizeof(uint8_t); /* skip option code 122 */
    offset += sizeof(uint8_t); /* skip option len */

    // Find prov server option code
    do {
        if (buffer[offset] == SUB_OPTION_PROV_SERVER)
        {
            break;
        }

        // Skip to the next suboption
        offset += sizeof(uint8_t); /* skip option code */
        tmpLen = buffer[offset];
        offset += sizeof(uint8_t); /* skip option code len */
        offset += tmpLen;
    }
    while (offset < len);

    // Only handle for FQDN format for now
    if (buffer[offset] == SUB_OPTION_PROV_SERVER && buffer[offset + 2] == FQDN_TYPE)
    {
        parseFqdnFormat(buffer + offset + 3,      /* Skip to the fqdn */
                        buffer[offset + 1] - 1,   /* Skip type code */
                        provServer, provServerLen);
    }

    bcmuLog_debug("provServer(%s)", provServer);

    return 0;
}

/****************************************************************************
 ** FUNCTION:    parseDHCPv4Options
 **
 ** PURPOSE:     Parse DHCPv4 env file to obtain DHCP parameters.
 **
 ** PARAMETERS:  buffer           (in/out)pointer to DHCPv4 env file (NULL
 **                                       terminated) - buffer may be modified
 **              tftpServer       (out)   pointer to tftpServer buffer
 **              tftpServerLen    (in)    tftpServer buffer len
 **              tftpFile         (out)   pointer to tftpFile buffer
 **              tftpFileLen      (in)    tftpFile buffer len
 **              provServer       (out)   pointer to provServer buffer
 **              provServerLen    (in)    provServer buffer len
 **              domain           (out)   pointer to domain buffer
 **              domainLen        (in)    domain buffer len
 **              syslogServer     (out)   pointer to syslogServer buffer
 **              syslogServerLen  (in)    syslogServer buffer len
 **              hostname         (out)   pointer to hostname buffer
 **              hostnameLen      (in)    hostname buffer len
 **
 ** RETURNS:     0 - successful,  others - fail.
 **
 ****************************************************************************/
static int parseDHCPv4Options(char *buffer,
                              char *tftpServer, int tftpServerLen,
                              char *tftpFile, int tftpFileLen,
                              char *provServer, int provServerLen,
                              char *domain, int domainLen,
                              char *syslogServer, int syslogServerLen,
                              char *hostname, int hostnameLen)
{
#define DHCP_FIELD_NEXT_SERVER_IP_ADDRESS   "siaddr"
#define DHCP_FIELD_SERVER_HOST_NAME         "sname"
#define DHCP_FIELD_BOOT_FILE_NAME           "boot_file"
#define DHCP_OPTION_7_LOG_SERVER            "logsvr"
#define DHCP_OPTION_12_HOST_NAME            "hostname"
#define DHCP_OPTION_15_DOMAIN_NAME          "domain"

    char *pLine = NULL, *pTag = NULL, *pValue = NULL;
    char *saveptrBuffer = NULL, *saveptrLine = NULL;

    bcmuLog_debug("Entry");

    pLine = strtok_r(buffer, "\n", &saveptrBuffer);

    while (NULL != pLine)
    {
        bcmuLog_debug("pLine: %s", pLine);

        pTag = strtok_r(pLine, "=", &saveptrLine);
        pValue = strtok_r(NULL, "=", &saveptrLine);

        if (NULL != pValue)
        {
            if (tftpServer && !strncmp(pTag, DHCP_FIELD_NEXT_SERVER_IP_ADDRESS,
                                       sizeof(DHCP_FIELD_NEXT_SERVER_IP_ADDRESS)))
            {
                snprintf(tftpServer, tftpServerLen, "%s", pValue);
                bcmuLog_debug("found tag=[%s], tftpserver value=[%s]", DHCP_FIELD_NEXT_SERVER_IP_ADDRESS, pValue);
            }
            else if (provServer && !strncmp(pTag, DHCP_FIELD_SERVER_HOST_NAME,
                                            sizeof(DHCP_FIELD_SERVER_HOST_NAME)))
            {
                snprintf(provServer, provServerLen, "%s", pValue);
                bcmuLog_debug("found tag=[%s], provServer value=[%s]", DHCP_FIELD_SERVER_HOST_NAME, pValue);
            }
            else if (tftpFile && !strncmp(pTag, DHCP_FIELD_BOOT_FILE_NAME,
                                          sizeof(DHCP_FIELD_BOOT_FILE_NAME)))
            {
                snprintf(tftpFile, tftpFileLen, "%s", pValue);
                bcmuLog_debug("found tag=[%s], tftpFile value=[%s]", DHCP_FIELD_BOOT_FILE_NAME, pValue);
            }
            else if (syslogServer && !strncmp(pTag, DHCP_OPTION_7_LOG_SERVER,
                                              sizeof(DHCP_OPTION_7_LOG_SERVER)))
            {
                snprintf(syslogServer, syslogServerLen, "%s", pValue);
                bcmuLog_debug("found tag=[%s], syslogServer value=[%s]", DHCP_OPTION_7_LOG_SERVER, pValue);
            }
            else if (hostname && !strncmp(pTag, DHCP_OPTION_12_HOST_NAME,
                                      sizeof(DHCP_OPTION_12_HOST_NAME)))
            {
                snprintf(hostname, hostnameLen, "%s", pValue);
                bcmuLog_debug("found tag=[%s], hostname value=[%s]", DHCP_OPTION_12_HOST_NAME, pValue);
            }
            else if (domain && !strncmp(pTag, DHCP_OPTION_15_DOMAIN_NAME,
                                        sizeof(DHCP_OPTION_15_DOMAIN_NAME)))
            {
                snprintf(domain, domainLen, "%s", pValue);
                bcmuLog_debug("found tag=[%s], domain value=[%s]", DHCP_OPTION_15_DOMAIN_NAME, pValue);
            }
        }

        /* Get next line */
        pLine = strtok_r(NULL, "\n", &saveptrBuffer);
    }

    return 0;
}

/****************************************************************************
 ** FUNCTION:    getOptionsFileData
 **
 ** PURPOSE:     Get options file data, decrypt, and store in buffer.
 **
 ** PARAMETERS:  buf      (out)  Buffer to store file data
 **              bufLen   (in)   Length of buffer
 **              filepath (in)   filepath string
 **              ifName   (in)   interface name string
 **
 ** RETURNS:     Length of bytes stored to buffer.
 **
 ****************************************************************************/
static int getOptionsFileData(char *buf, int bufLen, const char *filepath, const char *ifName)
{
    FILE *f = NULL;
    int len = 0;
    char fullFilePath[MAX_STR] = {0};

    if ( filepath == NULL || ifName == NULL )
    {
        bcmuLog_error( "filepath or ifName is NULL" );
        return 0;
    }

    /* Build file path */
    snprintf(fullFilePath, sizeof(fullFilePath), filepath, cxcProvDhcpOptionsPrefix, ifName);

    /* Parse DHCP Options file */
    f = fopen(fullFilePath, "r");
    if (f != NULL)
    {
        len = fread(buf, 1, bufLen, f);
        fclose(f);

        bcmuLog_debug("fullFilePath(%s) read %d bytes", fullFilePath, len);

        /* decrypt file */
        dhcpEncryptCfgFile(buf, len, BRCM_DHCP_CONFIG_KEY);
    }
    else
    {
        // Not all options are expected to be present
        bcmuLog_notice("cannot open fullFilePath(%s) or file does not exist",
                       fullFilePath);
        return 0;
    }

    return len;
}

/****************************************************************************
* FUNCTION:   fillDhcpOptionsV4
*
* PURPOSE:    Fill the DHCPv4 options portion of the BcmVoiceSysInterfaceInfoType
*             structure if the information is available.
*
* PARAMETERS: pIfInfo - Pointer to the BcmVoiceSysInterfaceInfoType structure
*
* RETURNS:    None
*
* NOTES:      This function relies on the temporary dhcp options file in the
*             system.  DNS options are not filled as that is provided
*             externally.
*
****************************************************************************/
static void fillDhcpOptionsV4(BcmVoiceSysInterfaceInfoType *pIfInfo)
{
    int len;
    char buffer[MAX_DHCP_OPTION_LEN+1] = {0};

    bcmuLog_debug("Entry");

    len = getOptionsFileData(buffer, MAX_DHCP_OPTION_LEN,
                             cxcProvDhcpV4OptionsFilePath, pIfInfo->intfName);
    if (len)
    {
        buffer[len] = '\0';

        parseDHCPv4Options(buffer,
                           pIfInfo->v4NextServerIp, sizeof(pIfInfo->v4NextServerIp),
                           pIfInfo->v4BootFileName, sizeof(pIfInfo->v4BootFileName),
                           pIfInfo->v4ServerHostName, sizeof(pIfInfo->v4ServerHostName),
                           pIfInfo->v4DomainName, sizeof(pIfInfo->v4DomainName),
                           pIfInfo->v4LogServerIp, sizeof(pIfInfo->v4LogServerIp),
                           pIfInfo->v4HostName, sizeof(pIfInfo->v4HostName));
    }

    /* OPTION 122 - CableLabs Client Configuration (RFC 3495) */
    memset(buffer, 0, sizeof(buffer));
    len = getOptionsFileData(buffer, sizeof(buffer),
                             cxcProvDhcpV4Option122FilePath, pIfInfo->intfName);
    if (len)
    {
        /* Overwrite with option 122 if available */
        parseDHCPv4Option122(buffer, len, pIfInfo->v4ProvServer, sizeof(pIfInfo->v4ProvServer));
        bcmuLog_debug("option 122 provServer = [%s]", pIfInfo->v4ProvServer);
    }
}

/****************************************************************************
* FUNCTION:   fillDhcpOptionsV6
*
* PURPOSE:    Fill the DHCPv6 options portion of the BcmVoiceSysInterfaceInfoType
*             structure if the information is available.
*
* PARAMETERS: pIfInfo - Pointer to the BcmVoiceSysInterfaceInfoType structure
*
* RETURNS:    None
*
* NOTES:      This function relies on the temporary dhcp options file in the
*             system.  DNS options are not filled as that is provided
*             externally.
*
****************************************************************************/
static void fillDhcpOptionsV6(BcmVoiceSysInterfaceInfoType *pIfInfo)
{
    int len, subLen;
    char buffer[MAX_DHCP_OPTION_LEN] = {0};
    char *pStr;

    bcmuLog_debug("Entry");

    /* OPTION 17 - Vendor-specific Information */
    len = getOptionsFileData(buffer, sizeof(buffer),
                             cxcProvDhcpV6Option17FilePath, pIfInfo->intfName);
    if (len)
    {
        parseDHCPv6Option17(buffer, len,
                            pIfInfo->v6TftpServerIp, sizeof(pIfInfo->v6TftpServerIp),
                            pIfInfo->v6TftpFileName, sizeof(pIfInfo->v6TftpFileName),
                            pIfInfo->v6ProvServerIp, sizeof(pIfInfo->v6ProvServerIp),
                            pIfInfo->v6SyslogServerIp, sizeof(pIfInfo->v6SyslogServerIp));
    }

    /* OPTION 24 - Domain Search List */
    len = getOptionsFileData(buffer, sizeof(buffer),
                             cxcProvDhcpV6Option24FilePath, pIfInfo->intfName);
    if (len)
    {
        subLen = ntohs(*(uint16_t *)(buffer + sizeof(uint16_t))); /* store data length */
        pStr = buffer + sizeof(uint16_t) + sizeof(uint16_t); /* skip option code and size */
        parseFqdnFormat(pStr, subLen, pIfInfo->v6DomainName, sizeof(pIfInfo->v6DomainName));
        bcmuLog_debug("option 24 domain = [%s]", pIfInfo->v6DomainName);
    }

    /* OPTION 39 - Client FQDN */
    len = getOptionsFileData(buffer, sizeof(buffer),
                             cxcProvDhcpV6Option39FilePath, pIfInfo->intfName);
    if (len)
    {
        subLen = ntohs(*(uint16_t *)(buffer + sizeof(uint16_t))); /* store data length */
        pStr = buffer + sizeof(uint16_t) + sizeof(uint16_t); /* skip option code and size */
        parseFqdnFormat(pStr + sizeof(uint8_t),     /* Skip reserved byte */
                        subLen - sizeof(uint8_t),   /* Skip reserved byte */
                        pIfInfo->v6ClientFqdn, sizeof(pIfInfo->v6ClientFqdn));
        bcmuLog_debug("option 39 fqdn = [%s]", pIfInfo->v6ClientFqdn);
    }
}

/* ---- External Functions ------------------------------------ */

void voiceMdUtilFillDhcpOptions(BcmVoiceSysInterfaceInfoType *pIfInfo)
{
   fillDhcpOptionsV4(pIfInfo);
   fillDhcpOptionsV6(pIfInfo);
}
