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

/***************************************************************************
 * File Name  : fpictl_cmds.c
 * Description: Linux command line utility that controls the Broadcom
 *              BCM63xx Flow Provisioning Interface Module.
 ***************************************************************************/
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <netdb.h>  // for getaddrinfo
#include "fpictl.h"
#include "fpi_defs.h"
#include "fpictl_api.h"

void Usage(void);

int fpictlSetModeHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlGetModeHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlSetDefPrioHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlAddFlowHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlDelFlowHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlDelFlowByKeyHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlGetFlowHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlFlowTableHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlAddApMacHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlDelApMacHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlSetL2LkpHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlShowApMacHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlSetIpv6ExthdrForceTrapHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlSetLkpEnableHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlSetIpFragEnableHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlSetIpReasmEnableHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlAddIPsecTunHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlDelIPsecTunHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlDelIPsecTunByHdlHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlRemapIPsecTunHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlShowIPsecTunHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlStatusHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlStatHandler(POPTION_INFO pOptions, int nNumOptions);
int fpictlHelpHandler(POPTION_INFO pOptions, int nNumOptions);

const char *flow_mode_name[] = {
    "L2",
    "L3 + L4",
    NULL
};

char g_PgmName[PRG_NAME_LEN] = {0};

/*** File Scoped Globals. ***/
#define FPICTL_FLOW_KEY_FIELD_OPTON \
    /* below are classification fields */ \
    {"-key", "--mode", "--i", "--srcmac", "--dstmac", "--vtagnum", \
     "--ethtype", "--packet_priority", "--srcip", "--dstip", "--l4proto", \
     "--srcport", "--dstport", "--espflowtype", "--espspi", \
     "--use_outer_tunnel_handle", "--outer_tunnel_handle", \
     ""}

#define FPICTL_FLOW_KEY_CTXT_FIELD_OPTON \
    /* below are classification fields */ \
    {"-key", "--mode", "--i", "--srcmac", "--dstmac", "--vtagnum", \
     "--ethtype", "--packet_priority", "--srcip", "--dstip", "--l4proto", \
     "--srcport", "--dstport", "--espflowtype", "--espspi", \
     "--use_outer_tunnel_handle", "--outer_tunnel_handle", \
     "-context", "--drop", "--o", "--wl_user_priority", "--vtag_check_en", \
     "--vtag_check_val", "--8021q_prepend", "--8021q_remove", "--8021q_hdr", \
     "--ethmac_validate_en", "--srcmac_validate", "--dstmac_validate", \
     "--napt_en", "--dscp_rewrite", "--dscp", "--ip_frag_en", \
     "--gre_prepend", "--gre_remove", "--gre_mode", "--gre_hdr", \
     "--gre_encap_ip_hdr", "--gre_outer_l2size", "--gre_outer_l2hdr", \
     "--l2mesh_prepend", "--l2mesh_remove", "--l2mesh_l2size", \
     "--l2mesh_l2hdr", "--ignore_ip_df", "--parse_next_hdr", \
     "--egress_priority", "--max_ingress_pktsize", "--max_ip_pktsize", \
     ""}

#define FPICTL_IPSEC_TUNNEL_FIELD_OPTION \
    {"--dev", "--espspi", "--is_ipv6", "--is_us", "--ipv6_client", \
     ""}

#define FPICTL_IPSEC_TUNNEL_REMAP_OPTION \
    {"--dev", "--espspi", "--newspi", "--is_us", \
     ""}

COMMAND_INFO g_Cmds[] =
{
    {"status",       {""},                    fpictlStatusHandler},
    {"stat",         {"-clearonread"},        fpictlStatHandler},
    {"setmode",      {"-mode"},               fpictlSetModeHandler},
    {"getmode",      {""},                    fpictlGetModeHandler},
    {"setdefprio",   {"-prio"},               fpictlSetDefPrioHandler},
    {"addflow",      FPICTL_FLOW_KEY_CTXT_FIELD_OPTON, fpictlAddFlowHandler},
    {"delflow",      {"-handle"},             fpictlDelFlowHandler},
    {"delflowbykey", FPICTL_FLOW_KEY_FIELD_OPTON, fpictlDelFlowByKeyHandler},
    {"getflow",      {"-handle"},             fpictlGetFlowHandler},
    {"flowtable",    {""},                    fpictlFlowTableHandler},
    {"addapmac",     {"-mac"},                fpictlAddApMacHandler},
    {"delapmac",     {"-mac"},                fpictlDelApMacHandler},
    {"setl2lkp",     {"-enable", "-ethtype"}, fpictlSetL2LkpHandler},
    {"showapmac",    {""},                    fpictlShowApMacHandler},
    {"setlkpenable", {"-enable"},             fpictlSetLkpEnableHandler},
    {"setipfragenable", {"-enable"},          fpictlSetIpFragEnableHandler},
    {"setipreasmenable", {"-enable"},         fpictlSetIpReasmEnableHandler},
    {"addipsectun",  FPICTL_IPSEC_TUNNEL_FIELD_OPTION, fpictlAddIPsecTunHandler},
    {"delipsectun",  FPICTL_IPSEC_TUNNEL_FIELD_OPTION, fpictlDelIPsecTunHandler},
    {"delipsectunbyhdl",  {"-handle"},        fpictlDelIPsecTunByHdlHandler},
    {"remapipsectun",FPICTL_IPSEC_TUNNEL_REMAP_OPTION, fpictlRemapIPsecTunHandler},
    {"showipsectun", {""},                    fpictlShowIPsecTunHandler},
    {"help",         {""},                    fpictlHelpHandler},
    {"", {""}, NULL},
};

#define FPICTL_HELP_SETMODE \
        "\tfpictl setmode\n" \
        "\t\t-mode: 0 = L2 (performs L3+L4 lookup if DA MAC matches), 1 = L3+L4 (only)\n"

#define FPICTL_HELP_GETMODE \
        "\tfpictl getmode\n"

#define FPICTL_HELP_SETDEFPRIO \
        "\tfpictl setdefprio\n" \
        "\t\t-prio: 3 bit value\n"

#define FPICTL_HELP_FLOW_KEY \
        "\t\t-key: to indicate the following options are for key\n" \
        "\t\t\t--mode: 0 = L2, 1 = L3+L4\n" \
        "\t\t\t--i: ingress device, i.e, eth0\n" \
        "\t\t\t--srcmac: MAC address in x:x:x:x:x:x format\n" \
        "\t\t\t--dstmac: MAC address in x:x:x:x:x:x format\n" \
        "\t\t\t--ethtype: Ethernet Type\n" \
        "\t\t\t--vtagnum: number of VLAN tag\n" \
        "\t\t\t--packet_priority: priority associated to this packet\n" \
        "\t\t\t--srcip: Source IPv4/6 Address\n" \
        "\t\t\t--dstip: Destination IPv4/6 Address\n" \
        "\t\t\t--l4proto: such as TCP (6) or UDP (17)\n" \
        "\t\t\t--srcport: 16-bit L4 SRC Port\n" \
        "\t\t\t--dstport: 16-bit L4 DST Port\n" \
        "\t\t\t--use_outer_tunnel_handle: a tunnel inner flow that requires outer tunnel handle\n" \
        "\t\t\t--outer_tunnel_handle: 32-bit outer tunnel handle / flow ID\n" \
        "\t\t\t--espflowtype: enum\n" \
        "\t\t\t--espspi: 32-bit ESP SPI\n"

#define FPICTL_HELP_FLOW_CONTEXT \
        "\t\t-context: to indicate the following options are for context\n" \
        "\t\t\t--o: egress device, i.e, wl0\n" \
        "\t\t\t--wl_user_priority: 0-7, used for WLAN egress device\n" \
        "\t\t\t--drop: drop the flow\n" \
        "\t\t\t--parse_next_hdr: parse next header (used for tunnel outer flow)\n" \
        "\t\t\t--vtag_check_en: enable VTAG check on outer VLAN\n" \
        "\t\t\t--vtag_check_val: 12-bit VLAN_ID value for outer VLAN\n" \
        "\t\t\t--ethmac_validate_en: enable Ethernet MAC Addresses validation\n" \
        "\t\t\t--srcmac_validate: SRC MAC address for validation\n" \
        "\t\t\t--dstmac_validate: DST MAC address for validation\n" \
        "\t\t\t--8021q_remove: remove 8021Q header, it performs before " \
                            "--8021q_prepend to achieve replace capability\n" \
        "\t\t\t--8021q_prepend: prepend 8021Q header provided with --8021q_hdr\n" \
        "\t\t\t--8021q_hdr: 32-bit 8021Q header value\n" \
        "\t\t\t--napt_en: enable NAPT\n" \
        "\t\t\t--dscp_rewrite: Rewrite IP->DSCP\n" \
        "\t\t\t--dscp: 6-bit value used for rewrite IP->DSCP\n" \
        "\t\t\t--srcmac: MAC address in x:x:x:x:x:x format\n" \
        "\t\t\t--dstmac: MAC address in x:x:x:x:x:x format\n" \
        "\t\t\t--srcip: Source IPv4/6 Address\n" \
        "\t\t\t--dstip: Destination IPv4/6 Address\n" \
        "\t\t\t--srcport: 16-bit L4 SRC Port\n" \
        "\t\t\t--dstport: 16-bit L4 DST Port\n" \
        "\t\t\t--espspi: 32-bit ESP SPI\n" \
        "\t\t\t--ip_frag_en: Enable IP Fragmentation\n" \
        "\t\t\t--gre_prepend: perform GRE Prepend\n" \
        "\t\t\t--gre_remove: perform GRE Remove\n" \
        "\t\t\t--gre_mode: 0 = IPv4, 1 = IPv6\n" \
        "\t\t\t--gre_hdr: 32-bit GRE header value\n" \
        "\t\t\t--gre_encap_ip_hdr: encapsulating IP header, 20 bytes for " \
                            "IPv4, and 40 bytes for IPv6\n" \
        "\t\t\t--gre_outer_l2size: size of outer L2 header for GRE Prepend" \
                            "/Remove, usual sizes are 14, 18, and 22 bytes\n" \
        "\t\t\t--gre_outer_l2hdr: outer L2 header for GRE Prepend, size is " \
                            "provided from --gre_outer_l2_size.\n" \
        "\t\t\t--l2mesh_prepend: perform L2 Mesh Prepend\n" \
        "\t\t\t--l2mesh_remove: perform L2 Mesh Remove\n" \
        "\t\t\t--l2mesh_l2size: size of L2 header for L2 Mesh Prepend" \
                            "/Remove, usual size is 14\n" \
        "\t\t\t--l2mesh_l2hdr: outer L2 header, size is provided from " \
                            "--l2mesh_outer_l2size.\n" \
        "\t\t\t--egress_priority: 1-bit for WLAN, 3-bit for Queue of other interface\n" \
        "\t\t\t--max_ingress_pktsize\n" \
        "\t\t\t--max_ip_pktsize: used for IP fragmentation\n" \
        "\t\t\t--ignore_ip_df: ignore DF bit in IPv4 header for IP fragmentation\n"

#define FPICTL_HELP_ADDFLOW \
        "\tfpictl addflow\n" \
        FPICTL_HELP_FLOW_KEY \
        FPICTL_HELP_FLOW_CONTEXT

#define FPICTL_HELP_DELFLOW \
        "\tfpictl delflow\n" \
        "\t\t-handle: 32-bit handle value\n"

#define FPICTL_HELP_DELFLOWBYKEY \
        "\tfpictl delflowbykey\n" \
        FPICTL_HELP_FLOW_KEY

#define FPICTL_HELP_GETFLOW \
        "\tfpictl getflow\n" \
        "\t\t-handle: 32-bit handle value\n"

#define FPICTL_HELP_FLOWTABLE \
        "\tfpictl flowtable\n"

#define FPICTL_HELP_ADDAPMAC \
        "\tfpictl addapmac\n" \
        "\t\t-mac: MAC address in x:x:x:x:x:x format\n"

#define FPICTL_HELP_DELAPMAC \
        "\tfpictl delapmac\n" \
        "\t\t-mac: MAC address in x:x:x:x:x:x format\n"

#define FPICTL_HELP_SETL2LKP \
        "\tfpictl setl2lkp\n" \
        "\t\t-enable: enable L2 Lookup based on Ethernet Type\n" \
        "\t\t-ethtype: Ethernet Type for L2 Lookup\n"

#define FPICTL_HELP_SETLKPENABLE \
        "\tfpictl setlkpenable\n" \
        "\t\t-enable: enable HW Lookup\n"

#define FPICTL_HELP_SETIPFRAGENABLE \
        "\tfpictl setipfragenable\n" \
        "\t\t-enable: enable IP Fragmentation\n"

#define FPICTL_HELP_SETIPREASMENABLE \
        "\tfpictl setipreasmenable\n" \
        "\t\t-enable: enable IP Reassembly\n"

#define FPICTL_HELP_SHOWAPMAC \
        "\tfpictl showapmac\n"

#define FPICTL_HELP_ADDIPSECTUN \
        "\tfpictl addipsectun\n" \
        "\t\t--dev: tunnel device i.e, tunX\n" \
        "\t\t--espspi: 32-bit ESP SPI (in hex)\n" \
        "\t\t--is_ipv6: 0 for IPv4 1 for IPv6 family\n" \
        "\t\t--is_us: 0 for DS (decryption) 1 for US (encryption)\n" \
        "\t\t--ipv6_client: 1 for IPv6 client 0 for IPv4\n"

#define FPICTL_HELP_DELIPSECTUN \
        "\tfpictl delipsectun\n" \
        "\t\t--espspi: 32-bit ESP SPI (in hex)\n" \
        "\t\t--is_us: 0 for DS (decryption) 1 for US (encryption)\n"

#define FPICTL_HELP_DELIPSECTUNBYHDL \
        "\tfpictl delipsectunbyhdl\n" \
        "\t\t-handle: 32-bit handle value\n"

#define FPICTL_HELP_REMAPIPSECTUN \
        "\tfpictl remapipsectun\n" \
        "\t\t--espspi: 32-bit ESP SPI (in hex)\n" \
        "\t\t--newspi: new 32-bit ESP SPI (in hex)\n" \
        "\t\t--is_us: 0 for DS (decryption) 1 for US (encryption)\n"

#define FPICTL_HELP_SHOWIPSECTUN \
        "\tfpictl showipsectun\n"

#define FPICTL_HELP_STATUS \
        "\tfpictl status\n"

#define FPICTL_HELP_STAT \
        "\tfpictl stat\n" \
        "\t\t-clearonread: to set up clear-on-read for stat [optional]\n"

/*
 *------------------------------------------------------------------------------
 * Function Name: Usage
 * Description  : Displays the fpi usage
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
/* Note, the parser does not catch user mistake where IPv4 and IPv6 addresses
 * are used in the mix in key and context.  User is required to enter all IPv4
 * or IPv6 addresses */
void Usage(void)
{
    printf(
        "Flow Provisioning Interface Control Utility:\n\n"
        "::: Usage:\n\n"
        FPICTL_HELP_STATUS
        FPICTL_HELP_STAT
        FPICTL_HELP_SETMODE
        FPICTL_HELP_GETMODE
        FPICTL_HELP_SETDEFPRIO
        FPICTL_HELP_ADDFLOW
        FPICTL_HELP_DELFLOW
        FPICTL_HELP_DELFLOWBYKEY
        FPICTL_HELP_GETFLOW
        FPICTL_HELP_FLOWTABLE
        FPICTL_HELP_ADDAPMAC
        FPICTL_HELP_DELAPMAC
        FPICTL_HELP_SETL2LKP
        FPICTL_HELP_SETLKPENABLE
        FPICTL_HELP_SETIPFRAGENABLE
        FPICTL_HELP_SETIPREASMENABLE
        FPICTL_HELP_SHOWAPMAC
        FPICTL_HELP_ADDIPSECTUN
        FPICTL_HELP_DELIPSECTUN
        FPICTL_HELP_DELIPSECTUNBYHDL
        FPICTL_HELP_REMAPIPSECTUN
        FPICTL_HELP_SHOWIPSECTUN
        );

    return;
} /* Usage */

static int macAddressParser(char *macaddrStr, uint8_t *resultValue)
{
    if (sscanf(macaddrStr, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx%*c", &resultValue[0], &resultValue[1],
               &resultValue[2], &resultValue[3], &resultValue[4], &resultValue[5]) != 6)
    {
        fprintf(stderr, "invalid mac address '%s'\n", macaddrStr);
        return -1;
    }

    return 0;
}

static int ipAddressParser(char *ipaddrStr, uint32_t *resultValue, uint8_t *is_ipv6)
{
    struct addrinfo hints = {};
    struct addrinfo *res;
    int rc = 0;

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    rc = getaddrinfo(ipaddrStr, NULL, &hints, &res);
    if (rc != 0)
    {
        fprintf(stderr, "Failure to parse address '%s' : %s (%d)\n", ipaddrStr,
                gai_strerror(rc), rc);
        return rc;
    }

    if (res == NULL)
    {
        fprintf(stderr, "No host found for '%s'\n", ipaddrStr);
        return -1;
    }

    if (res->ai_family == AF_INET6)
    {
        struct sockaddr_in6 *sa6 = (struct sockaddr_in6 *)res->ai_addr;
        struct in6_addr *in6 = &sa6->sin6_addr;

        *is_ipv6 = 1;
        memcpy(resultValue, in6->s6_addr, 16);
        resultValue[0] = ntohl(resultValue[0]);
        resultValue[1] = ntohl(resultValue[1]);
        resultValue[2] = ntohl(resultValue[2]);
        resultValue[3] = ntohl(resultValue[3]);
    }
    else if (res->ai_family == AF_INET)
    {
        struct sockaddr_in *sa4 = (struct sockaddr_in *)res->ai_addr;
        struct in_addr *in4 = &sa4->sin_addr;
        *is_ipv6 = 0;
        resultValue[0] = ntohl(in4->s_addr);
    }
    else
    {
        fprintf(stderr, "address not IPv4/6 '%s'\n", ipaddrStr);
        rc = -1;
    }

    freeaddrinfo(res);
    return rc;
}

static int fpictlParmsCheck(POPTION_INFO pOptions)
{
    if (pOptions->nNumParms != 1) {
        if (pOptions->nNumParms == 0)
            fprintf(stderr, "%s: No Parameter is provided.\n", g_PgmName);
        else
            fprintf(stderr, "%s: Incorrect Parameter is provided %s.\n",
                    g_PgmName, pOptions->pParms[1]);
        return FPICTL_INVALID_OPTION;
    }
    return 0;
}

static int fpictlParseFlowKeyField(POPTION_INFO pOptions, int nNumOptions,
                                   fpictl_data_t *fpi)
{
    fpi_key_t *key_ptr = &fpi->flow.key;
    char *end_ptr;
    int option_read = 0;
    int rc;

    /* default key->mode to an invalid number for error catching */
    key_ptr->mode = fpi_mode_num;

    while (nNumOptions) {
        if (!strcmp(pOptions->pOptName, "--mode")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            key_ptr->mode = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (key_ptr->mode < fpi_mode_l2) ||
                (key_ptr->mode > fpi_mode_l3l4))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--i")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            strncpy(key_ptr->l2_key.ingress_device_name, pOptions->pParms[0],
                   IFNAMSIZ - 1);
            key_ptr->l2_key.ingress_device_name[IFNAMSIZ - 1] = '\0';
        } else if (!strcmp(pOptions->pOptName, "--srcmac")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (key_ptr->mode == fpi_mode_l2)
                rc = macAddressParser(pOptions->pParms[0], key_ptr->l2_key.src_mac);
            else
                return FPICTL_INVALID_OPTION;

            if (rc)
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--dstmac")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (key_ptr->mode == fpi_mode_l2)
                rc = macAddressParser(pOptions->pParms[0], key_ptr->l2_key.dst_mac);
            else
                return FPICTL_INVALID_OPTION;

            if (rc)
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--ethtype")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (key_ptr->mode == fpi_mode_l2)
                key_ptr->l2_key.eth_type = strtoul(pOptions->pParms[0], &end_ptr, 0);
            else
                return FPICTL_INVALID_OPTION;

            if (rc)
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--vtagnum")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (key_ptr->mode == fpi_mode_l2)
                key_ptr->l2_key.vtag_num = strtol(pOptions->pParms[0], &end_ptr, 0);
            else if (key_ptr->mode == fpi_mode_l3l4)
                key_ptr->l3l4_key.vtag_num = strtol(pOptions->pParms[0], &end_ptr, 0);
            else
                return FPICTL_INVALID_OPTION;

            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--packet_priority")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (key_ptr->mode == fpi_mode_l2)
                key_ptr->l2_key.packet_priority = strtol(pOptions->pParms[0], &end_ptr, 0);
            else if (key_ptr->mode == fpi_mode_l3l4)
                key_ptr->l3l4_key.packet_priority = strtol(pOptions->pParms[0], &end_ptr, 0);
            else
                return FPICTL_INVALID_OPTION;

            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--srcip")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (key_ptr->mode != fpi_mode_l3l4)
                return FPICTL_INVALID_OPTION;

            rc = ipAddressParser(pOptions->pParms[0], key_ptr->l3l4_key.src_ip,
                                 &key_ptr->l3l4_key.is_ipv6);
            if (rc)
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--dstip")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (key_ptr->mode != fpi_mode_l3l4)
                return FPICTL_INVALID_OPTION;

            rc = ipAddressParser(pOptions->pParms[0], key_ptr->l3l4_key.dst_ip,
                                 &key_ptr->l3l4_key.is_ipv6);
            if (rc)
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--l4proto")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (key_ptr->mode != fpi_mode_l3l4)
                return FPICTL_INVALID_OPTION;

            key_ptr->l3l4_key.l4_proto = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--srcport")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (key_ptr->mode != fpi_mode_l3l4)
                return FPICTL_INVALID_OPTION;

            key_ptr->l3l4_key.src_port = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--dstport")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (key_ptr->mode != fpi_mode_l3l4)
                return FPICTL_INVALID_OPTION;

            key_ptr->l3l4_key.dst_port = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--espflowtype")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (key_ptr->mode != fpi_mode_l3l4)
                return FPICTL_INVALID_OPTION;

            key_ptr->l3l4_key.esp_flow_type = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]) ||
                (key_ptr->l3l4_key.esp_flow_type <= ESP_IGNORE) ||
                (key_ptr->l3l4_key.esp_flow_type >= ESP_FLOWTYPE_MAX))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--espspi")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (key_ptr->mode != fpi_mode_l3l4)
                return FPICTL_INVALID_OPTION;

            key_ptr->l3l4_key.esp_spi = strtoul(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--use_outer_tunnel_handle")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            key_ptr->use_outer_tunnel_handle = strtoul(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

            if (key_ptr->use_outer_tunnel_handle)
                key_ptr->use_outer_tunnel_handle = 1;
        } else if (!strcmp(pOptions->pOptName, "--outer_tunnel_handle")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (key_ptr->use_outer_tunnel_handle == 0) {
                fprintf(stderr, "%s:use_outer_tunnel_handle is not enabled\n",
                        g_PgmName);
                return FPICTL_INVALID_OPTION;
            }

            key_ptr->outer_tunnel_handle = (fpi_flow_handle_t)strtoul(
                                pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "-context")) {
            return option_read;
        } else {
            fprintf( stderr, "%s: invalid option [%s]\n",
                     g_PgmName, pOptions->pOptName );
            return FPICTL_INVALID_OPTION;
        }

        nNumOptions--;
        option_read++;
        pOptions++;
    }

    if (key_ptr->mode == fpi_mode_l3l4) {
        if (key_ptr->l3l4_key.esp_flow_type == ESP_US_FWD ||
            key_ptr->l3l4_key.esp_flow_type == ESP_US_FWD_UDP) {
            strncpy(key_ptr->l3l4_key.ingress_device_name, "spu_us_dummy",
                    IFNAMSIZ - 1);
            key_ptr->l3l4_key.ingress_device_name[IFNAMSIZ - 1] = '\0';
        }
    }

    return option_read;
}

static int fpictlParseFlowContextField(POPTION_INFO pOptions, int nNumOptions,
                                       fpictl_data_t *fpi)
{
    fpi_context_t *context_ptr = &fpi->flow.context;
    char *end_ptr;
    int rc, temp_val, option_read = 0, len, i;
    char temp_char[3] = {'\0','\0','\0'};
    uint8_t dummy_is_ipv6 = 0;

    while (nNumOptions) {
        if (!strcmp(pOptions->pOptName, "--o")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            strncpy(context_ptr->egress_device_name, pOptions->pParms[0],
                    IFNAMSIZ - 1);
            context_ptr->egress_device_name[IFNAMSIZ - 1] = '\0';
        } else if (!strcmp(pOptions->pOptName, "--drop")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            context_ptr->drop = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

            if (context_ptr->drop)
                context_ptr->drop = 1;
        } else if (!strcmp(pOptions->pOptName, "--parse_next_hdr")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            context_ptr->parse_next_hdr = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

            if (context_ptr->parse_next_hdr)
                context_ptr->parse_next_hdr = 1;
        } else if (!strcmp(pOptions->pOptName, "--wl_user_priority")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            context_ptr->wl_user_priority = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]) ||
                (context_ptr->wl_user_priority > 7))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--vtag_check_en")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            temp_val = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

            if (temp_val)
                context_ptr->vtag_check = 1;
            else
                context_ptr->vtag_check = 0;
        } else if (!strcmp(pOptions->pOptName, "--vtag_check_val")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (context_ptr->vtag_check == 0) {
                fprintf(stderr, "%s:vtag check is not enabled\n", g_PgmName);
                return FPICTL_INVALID_OPTION;
            }

            temp_val = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]) ||
                (temp_val < 0) || (temp_val > FPI_VLAN_TAG_MAX))
                return FPICTL_INVALID_OPTION;

            context_ptr->vtag_value = temp_val;
        } else if (!strcmp(pOptions->pOptName, "--8021q_prepend")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            temp_val = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

            if (temp_val)
                context_ptr->vlan_8021q_prepend = 1;
            else
                context_ptr->vlan_8021q_prepend = 0;
        } else if (!strcmp(pOptions->pOptName, "--8021q_remove")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            temp_val = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

            if (temp_val)
                context_ptr->vlan_8021q_remove = 1;
            else
                context_ptr->vlan_8021q_remove = 0;
        } else if (!strcmp(pOptions->pOptName, "--8021q_hdr")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (context_ptr->vlan_8021q_prepend == 0) {
                fprintf(stderr, "%s:8021Q prepend is not enabled.\n",
                        g_PgmName);
                return FPICTL_INVALID_OPTION;
            }

            context_ptr->vlan_8021q_hdr = strtoul(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--ethmac_validate_en")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            temp_val = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

            if (temp_val)
                context_ptr->eth_mac_valid_en = 1;
            else
                context_ptr->eth_mac_valid_en = 0;
        } else if (!strcmp(pOptions->pOptName, "--srcmac_validate")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (context_ptr->eth_mac_valid_en == 0) {
                fprintf(stderr, "%s:Ethernet MAC Validate not enabled\n",
                        g_PgmName);
                return FPICTL_INVALID_OPTION;
            }

            rc = macAddressParser(pOptions->pParms[0],
                                  context_ptr->src_mac_valid);
            if (rc)
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--dstmac_validate")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (context_ptr->eth_mac_valid_en == 0) {
                fprintf(stderr, "%s:Ethernet MAC Validate not enabled\n",
                        g_PgmName);
                return FPICTL_INVALID_OPTION;
            }

            rc = macAddressParser(pOptions->pParms[0],
                                  context_ptr->dst_mac_valid);
            if (rc)
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--napt_en")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            context_ptr->napt_enable = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

            if (context_ptr->napt_enable)
                context_ptr->napt_enable = 1;
        } else if (!strcmp(pOptions->pOptName, "--srcmac")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            rc = macAddressParser(pOptions->pParms[0], context_ptr->src_mac);
            if (rc)
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--dstmac")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            rc = macAddressParser(pOptions->pParms[0], context_ptr->dst_mac);
            if (rc)
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--srcip")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            rc = ipAddressParser(pOptions->pParms[0], context_ptr->src_ip,
                                 &dummy_is_ipv6);
            if (rc)
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--dstip")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            rc = ipAddressParser(pOptions->pParms[0], context_ptr->dst_ip,
                                 &dummy_is_ipv6);
            if (rc)
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--srcport")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            context_ptr->src_port = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--dstport")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            context_ptr->dst_port = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--ip_frag_en")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            temp_val = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

            if (temp_val)
                context_ptr->ip_frag_en = 1;
            else
                context_ptr->ip_frag_en = 0;
        } else if (!strcmp(pOptions->pOptName, "--espspi")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;
            context_ptr->esp_spi = strtoul(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--dscp_rewrite")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            temp_val = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

            if (temp_val)
                context_ptr->dscp_rewrite = 1;
            else
                context_ptr->dscp_rewrite = 0;
        } else if (!strcmp(pOptions->pOptName, "--dscp")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (context_ptr->dscp_rewrite == 0) {
                fprintf(stderr, "%s:DSCP rewrite is not enabled\n", g_PgmName);
                return FPICTL_INVALID_OPTION;
            }

            temp_val = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]) ||
                (temp_val < 0) || (temp_val > FPI_DSCP_MAX))
                return FPICTL_INVALID_OPTION;

            context_ptr->dscp = temp_val;
        } else if (!strcmp(pOptions->pOptName, "--gre_prepend")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            temp_val = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

            if (temp_val)
                context_ptr->gre.prepend = 1;
            else
                context_ptr->gre.prepend = 0;
        } else if (!strcmp(pOptions->pOptName, "--gre_remove")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            temp_val = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

            if (temp_val)
                context_ptr->gre.remove = 1;
            else
                context_ptr->gre.remove = 0;
        } else if (!strcmp(pOptions->pOptName, "--gre_mode")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            temp_val = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

            if ((temp_val >= 0) &&
                (temp_val < fpi_grehdr_mode_num))
                context_ptr->gre.mode = temp_val;
            else
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--gre_hdr")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (context_ptr->gre.prepend == 0) {
                fprintf(stderr, "%s:GRE prepend is not enabled.\n",
                        g_PgmName);
                return FPICTL_INVALID_OPTION;
            }

            context_ptr->gre.gre_hdr = strtoul(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--gre_encap_ip_hdr")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (context_ptr->gre.prepend == 0) {
                fprintf(stderr, "%s:GRE Prepend is not enabled.\n", g_PgmName);
                return FPICTL_INVALID_OPTION;
            }
            len = strlen(pOptions->pParms[0]);
            /* each 2 characters = 1 byte, i.e., 20 byte IPv4Hdr = 40 strlen */
            if ((len != 40) && (len != 80)) {
                fprintf(stderr, "%s:Invalid header size %d (vs 20 or 40).\n",
                        g_PgmName, len);
                return FPICTL_INVALID_OPTION;
            }
            for (i = 0; i < (len >> 1); i++) {
                temp_char[0] = pOptions->pParms[0][i << 1];
                temp_char[1] = pOptions->pParms[0][(i << 1) + 1];
                context_ptr->gre.encap_ip_hdr[i] = strtol(temp_char, &end_ptr, 16);
            }
        } else if (!strcmp(pOptions->pOptName, "--gre_outer_l2size")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            context_ptr->gre.outer_l2hdr_size =
                        strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--gre_outer_l2hdr")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (context_ptr->gre.prepend == 0) {
                fprintf(stderr, "%s:GRE Prepend is not enabled.\n", g_PgmName);
                return FPICTL_INVALID_OPTION;
            }

            if (context_ptr->gre.outer_l2hdr_size == 0) {
                fprintf(stderr, "%s:GRE outer L2Hdr size is not set yet.\n",
                        g_PgmName);
                return FPICTL_INVALID_OPTION;
            }

            len = strlen(pOptions->pParms[0]);
            /* each 2 characters = 1 byte, */
            if (len != (context_ptr->gre.outer_l2hdr_size * 2)) {
                fprintf(stderr, "%s:Invalid string length for header %d (vs %d).\n",
                        g_PgmName, len, context_ptr->gre.outer_l2hdr_size * 2);
                return FPICTL_INVALID_OPTION;
            }

            for (i = 0; i < (len >> 1); i++) {
                temp_char[0] = pOptions->pParms[0][i << 1];
                temp_char[1] = pOptions->pParms[0][(i << 1) + 1];
                context_ptr->gre.outer_l2hdr[i] = strtol(temp_char, &end_ptr, 16);
            }
        } else if (!strcmp(pOptions->pOptName, "--l2mesh_prepend")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            temp_val = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

            if (temp_val)
                context_ptr->l2mesh.prepend = 1;
            else
                context_ptr->l2mesh.prepend = 0;
        } else if (!strcmp(pOptions->pOptName, "--l2mesh_remove")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            temp_val = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

            if (temp_val)
                context_ptr->l2mesh.remove = 1;
            else
                context_ptr->l2mesh.remove = 0;
        } else if (!strcmp(pOptions->pOptName, "--l2mesh_l2size")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            context_ptr->l2mesh.l2hdr_size =
                        strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--l2mesh_l2hdr")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            if (context_ptr->l2mesh.prepend == 0) {
                fprintf(stderr, "%s:L2 Mesh Prepend is not enabled.\n",
                        g_PgmName);
                return FPICTL_INVALID_OPTION;
            }

            if (context_ptr->l2mesh.l2hdr_size == 0) {
                fprintf(stderr, "%s:GRE outer L2Hdr size is not set yet.\n",
                        g_PgmName);
                return FPICTL_INVALID_OPTION;
            }

            len = strlen(pOptions->pParms[0]);
            /* each 2 characters = 1 byte, */
            if (len != (context_ptr->l2mesh.l2hdr_size * 2)) {
                fprintf(stderr, "%s:Invalid string length for header %d (vs %d).\n",
                        g_PgmName, len, context_ptr->l2mesh.l2hdr_size * 2);
                return FPICTL_INVALID_OPTION;
            }

            for (i = 0; i < (len >> 1); i++) {
                temp_char[0] = pOptions->pParms[0][i << 1];
                temp_char[1] = pOptions->pParms[0][(i << 1) + 1];
                context_ptr->l2mesh.l2hdr[i] = strtol(temp_char, &end_ptr, 16);
            }
        } else if (!strcmp(pOptions->pOptName, "--egress_priority")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            context_ptr->egress_priority = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

            context_ptr->egress_priority &= 0x7;
        } else if (!strcmp(pOptions->pOptName, "--max_ingress_pktsize")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            context_ptr->max_ingress_packet_size =
                        strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--max_ip_pktsize")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            context_ptr->max_ip_packet_size =
                        strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;
        } else if (!strcmp(pOptions->pOptName, "--ignore_ip_df")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;
            context_ptr->ignore_ip_df =
                        strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;
        } else {
            fprintf(stderr, "%s: invalid option [%s]\n",
                    g_PgmName, pOptions->pOptName);
            return FPICTL_INVALID_OPTION;
        }

        nNumOptions--;
        option_read++;
        pOptions++;
    }
    /* set up egress device for SPU crypto flows */
    if (fpi->flow.key.mode == fpi_mode_l3l4) {
        if (fpi->flow.key.l3l4_key.esp_flow_type == ESP_US_UDP ||
            fpi->flow.key.l3l4_key.esp_flow_type == ESP_US)
            strncpy(context_ptr->egress_device_name, "spu_us_dummy", IFNAMSIZ - 1);
        else if (fpi->flow.key.l3l4_key.esp_flow_type == ESP_DS_UDP ||
                 fpi->flow.key.l3l4_key.esp_flow_type == ESP_DS)
            strncpy(context_ptr->egress_device_name, "spu_ds_dummy", IFNAMSIZ - 1);
        context_ptr->egress_device_name[IFNAMSIZ - 1] = '\0';
    }
    return option_read;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: SetModeHandler
 * Description  : Processes the Flow Provisioning Interface Set mode command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlSetModeHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int mode;
    char *end_ptr;
    int rc;

    if (nNumOptions != 1) {
        fprintf(stderr, "%s:Invalid number of option\n", g_PgmName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_SETMODE);
        return FPICTL_INVALID_OPTION;
    }

    if (!strcmp(pOptions->pOptName, "-mode")) {
        mode = strtol(pOptions->pParms[0], &end_ptr, 0);
        if ((errno != 0) || (end_ptr == pOptions->pParms[0]) ||
            (mode >= fpi_mode_num)) {
            fprintf(stderr, "%s: invalid mode value %d\n",
                    g_PgmName, mode);
            return FPICTL_INVALID_OPTION;
        }

        rc = bcm_fpictl_set_mode((fpi_mode_t)mode);
        if (rc) {
            fprintf(stderr,
                    "%s:Failed to set mode to %s (%d) for Flow "
                    "Provisioning Interface\n",
                    g_PgmName, flow_mode_name[mode], mode);
            return rc;
        }

        fprintf(stdout, "%s:Successfully set mode to %s (%d)\n",
                g_PgmName, flow_mode_name[mode], mode);
    } else {
        fprintf(stderr, "%s:Invalid option [%s]\n",
                g_PgmName, pOptions->pOptName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_SETMODE);
        return FPICTL_INVALID_OPTION;
    }

    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: GetModeHandler
 * Description  : Get and display the mode for Flow Provisioning API.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlGetModeHandler(POPTION_INFO pOptions, int nNumOptions)
{
    fpi_mode_t mode;
    int rc;

    if (nNumOptions != 0) {
        fprintf(stderr, "%s:Invalid number of option\n", g_PgmName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_GETMODE);
        return FPICTL_INVALID_OPTION;
    }

    rc = bcm_fpictl_get_mode(&mode);
    if (rc) {
        fprintf(stderr, "%s:Failed to get mode for Flow "
                "Provisioning Interface\n", g_PgmName);
        return rc;
    }


    fprintf(stdout, "BCM Flow Provisioning Interface: mode: %s (%d)\n",
            flow_mode_name[mode], mode);
    return rc;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: SetDefPrioHandler
 * Description  : Processes the Flow Provisioning Interface Set default priority command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlSetDefPrioHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int prio;
    char *end_ptr;
    int rc;

    if (nNumOptions != 1) {
        fprintf(stderr, "%s:Invalid number of option\n", g_PgmName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_SETDEFPRIO);
        return FPICTL_INVALID_OPTION;
    }

    if (!strcmp(pOptions->pOptName, "-prio")) {
        rc = fpictlParmsCheck(pOptions);
        if (rc)
            return rc;

        prio = strtol(pOptions->pParms[0], &end_ptr, 0);
        if ((errno != 0) || (end_ptr == pOptions->pParms[0]) ||
            (prio >= 8) || (prio < 0)) {
            fprintf(stderr, "%s: invalid prio value %d\n",
                    g_PgmName, prio);
            return FPICTL_INVALID_OPTION;
        }

        rc = bcm_fpictl_set_default_priority((uint8_t)prio);
        if (rc) {
            fprintf(stderr,
                    "%s:Failed to set default priority to %d for Flow "
                    "Provisioning Interface\n",
                    g_PgmName, prio);
            return rc;
        }

        fprintf(stdout, "%s:Successfully set default priority to %d\n",
                g_PgmName, prio);
    } else {
        fprintf(stderr, "%s:Invalid option [%s]\n",
                g_PgmName, pOptions->pOptName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_SETDEFPRIO);
        return FPICTL_INVALID_OPTION;
    }

    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: AddFlowHandler
 * Description  : Processes the Flow Provisioning Interface add flow command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlAddFlowHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int rc = 0;
    int f_key = 0;
    fpictl_data_t fpidata;

    if (nNumOptions == 0) {
        fprintf(stderr, "%s: No options specified\n", g_PgmName);
        rc = FPICTL_INVALID_OPTION;
        goto add_flow_err_print_usage;
    }

    memset(&fpidata, 0x0, sizeof(fpictl_data_t));
    while (nNumOptions) {
        if (!strcmp(pOptions->pOptName, "-key")) {
            if (pOptions->nNumParms != 0) {
                fprintf(stderr, "%s: Incorrect Parameter is provided %s.\n",
                        g_PgmName, pOptions->pParms[0]);
                rc = FPICTL_INVALID_OPTION;
                goto add_flow_err_print_usage;
            }

            nNumOptions--;
            pOptions++;
            rc = fpictlParseFlowKeyField(pOptions, nNumOptions, &fpidata);
            if (rc < 0)
                return rc;

            /* move forward by (rc - 1), it will later move another
             * 1 to reach next option "-context" */
            rc--;
            nNumOptions -= rc;
            pOptions += rc;
            f_key = 1;
        } else if (!strcmp(pOptions->pOptName, "-context")) {
            if (f_key == 0) {
                fprintf(stderr, "%s:please provide options in "
                        "-key -> -context order\n",
                        g_PgmName);
                rc = FPICTL_INVALID_OPTION;
                goto add_flow_err_print_usage;
            }

            if (pOptions->nNumParms != 0) {
                fprintf(stderr, "%s: Incorrect Parameter is provided %s.\n",
                        g_PgmName, pOptions->pParms[0]);
                rc = FPICTL_INVALID_OPTION;
                goto add_flow_err_print_usage;
            }

            nNumOptions--;
            pOptions++;
            rc = fpictlParseFlowContextField(pOptions, nNumOptions, &fpidata);
            if (rc < 0)
                goto add_flow_err_print_usage;

            /* move forward by (rc - 1), it will later move another
             * 1 to reach next option, which is the end */
            rc--;
            nNumOptions -= rc;
            pOptions += rc;
        } else {
            fprintf(stderr, "%s:Invalid option %s is detected.  Please "
                    "provide options in -key -> -context order\n",
                    g_PgmName, pOptions->pOptName);
            rc = FPICTL_INVALID_OPTION;
            goto add_flow_err_print_usage;
        }

        nNumOptions--;
        pOptions++;
    }

    rc = bcm_fpictl_add_flow(&fpidata);
    if (rc != 0)
        return rc;

    if (fpidata.rc)
        fprintf(stdout, "%s:Failed to add flow: %s (rc=%d)\n", g_PgmName,
                bcm_fpictl_err_message(fpidata.rc), fpidata.rc);
    else
        fprintf(stdout, "%s:Successfully add flow with handle 0x%x\n",
                g_PgmName, (uint32_t)fpidata.handle);
    return rc;

add_flow_err_print_usage:

    fprintf(stderr, "Usage:\n" FPICTL_HELP_ADDFLOW);

    return rc;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: DelFlowHandler
 * Description  : Processes the Flow Provisioning Interface delete flow command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlDelFlowHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int rc = 0;
    char *end_ptr;
    uint32_t handle;

    if (nNumOptions != 1) {
        fprintf(stderr, "%s:Invalid number of option\n", g_PgmName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_DELFLOW);
        return FPICTL_INVALID_OPTION;
    }

    if (!strcmp(pOptions->pOptName, "-handle")) {
        handle = strtoul(pOptions->pParms[0], &end_ptr, 0);
        if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

        rc = bcm_fpictl_delete_flow_by_handle((fpi_flow_handle_t)handle);
        if (rc) {
            fprintf(stderr, "%s:Failed to delete flow with handle 0x%x\n",
                    g_PgmName, handle);
            return rc;
        }

        fprintf(stdout, "%s:Successfully delete flow with handle 0x%x\n",
                g_PgmName, handle);
    } else {
        fprintf(stderr, "%s:Invalid option [%s]\n",
                g_PgmName, pOptions->pOptName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_DELFLOW);
        return FPICTL_INVALID_OPTION;
    }

    return rc;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: DelFlowHandler
 * Description  : Processes the Flow Provisioning Interface delete flow by
 *                key command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlDelFlowByKeyHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int rc = 0;
    fpictl_data_t fpidata;

    if (nNumOptions == 0) {
        fprintf(stderr, "%s: No options specified\n", g_PgmName);
        rc = FPICTL_INVALID_OPTION;
        goto del_flow_err_print_usage;
    }

    memset(&fpidata, 0x0, sizeof(fpictl_data_t));
    while (nNumOptions) {
        if (!strcmp(pOptions->pOptName, "-key")) {
            if (pOptions->nNumParms != 0) {
                fprintf(stderr, "%s: Incorrect Parameter is provided %s.\n",
                        g_PgmName, pOptions->pParms[0]);
                return FPICTL_INVALID_OPTION;
            }

            nNumOptions--;
            pOptions++;
            rc = fpictlParseFlowKeyField(pOptions, nNumOptions, &fpidata);
            if (rc < 0)
                return rc;

            /* move forward by (rc - 1), it will later move another
             * 1 to reach next option "-context" */
            rc--;
            nNumOptions -= rc;
            pOptions += rc;
        } else {
            fprintf(stderr, "%s:Invalid option %s is detected.  Please "
                    "provide options in -key order\n",
                    pOptions->pOptName, g_PgmName);
            rc = FPICTL_INVALID_OPTION;
            goto del_flow_err_print_usage;
        }

        nNumOptions--;
        pOptions++;
    }

    rc = bcm_fpictl_delete_flow_by_key(&fpidata);
    if (rc) {
        fprintf(stderr, "%s:Failed to delete flow with key\n", g_PgmName);
        return rc;
    }
    fprintf(stdout, "%s:Successfully delete flow with key\n", g_PgmName);

    return rc;

del_flow_err_print_usage:

    fprintf(stderr, "Usage:\n" FPICTL_HELP_DELFLOWBYKEY);

    return rc;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: GetFlowHandler
 * Description  : Get and Display Flow for Flow Provisioning Interface.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlGetFlowHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int rc = 0;
    char *end_ptr;
    uint32_t handle;

    if (nNumOptions != 1) {
        fprintf(stderr, "%s:Invalid number of option\n", g_PgmName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_GETFLOW);
        return FPICTL_INVALID_OPTION;
    }

    if (!strcmp(pOptions->pOptName, "-handle")) {
        rc = fpictlParmsCheck(pOptions);
        if (rc)
            return rc;

        handle = strtoul(pOptions->pParms[0], &end_ptr, 0);
        if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

        rc = bcm_fpictl_dump_flow((fpi_flow_handle_t)handle);
        if (rc) {
            fprintf(stderr, "%s:Failed to get flow with handle 0x%x\n",
                    g_PgmName, handle);
            return rc;
        }

        fprintf(stdout, "%s:Successfully get flow with handle 0x%x\n",
                g_PgmName, handle);
    } else {
        fprintf(stderr, "%s:Invalid option [%s]\n",
                g_PgmName, pOptions->pOptName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_GETFLOW);
        return FPICTL_INVALID_OPTION;
    }

    return rc;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: FlowTableHandler
 * Description  : Display all the flows for the Flow Provisioning Interface.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlFlowTableHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int rc = 0;

    if (nNumOptions > 0) {
        fprintf(stderr, "%s:Too many options specified\n", g_PgmName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_FLOWTABLE);
        return FPICTL_INVALID_OPTION;
    }

    rc = bcm_fpictl_dump_flowtbl();
    if (rc)
        fprintf(stderr, "%s:Failed to dump all the flows for Flow "
                "Provisioning Interface\n", g_PgmName);

    return rc;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: AddAPMacHandler
 * Description  : Add AP MAC address
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlAddApMacHandler(POPTION_INFO pOptions, int nNumOptions)
{
    uint8_t mac[ETH_ALEN];
    int rc;

    if (nNumOptions != 1) {
        fprintf(stderr, "%s:Invalid number of option\n", g_PgmName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_ADDAPMAC);
        return FPICTL_INVALID_OPTION;
    }

    if (!strcmp(pOptions->pOptName, "-mac")) {
        rc = fpictlParmsCheck(pOptions);
        if (rc)
            return rc;

        rc = macAddressParser(pOptions->pParms[0], mac);
        if (rc)
            return FPICTL_INVALID_OPTION;

        rc = bcm_fpictl_add_ap_mac(mac);
        if (rc) {
            fprintf(stderr, "%s:Failed to add AP MAC address "
                    "(%02x:%02x:%02x:%02x:%02x:%02x)\n", g_PgmName,
                    mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
            return rc;
        }
        fprintf(stdout, "%s:Successfully add AP MAC address "
                "(%02x:%02x:%02x:%02x:%02x:%02x)\n", g_PgmName,
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    } else {
        fprintf(stderr, "%s:Invalid option [%s]\n",
                g_PgmName, pOptions->pOptName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_ADDAPMAC);
        return FPICTL_INVALID_OPTION;
    }

    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: DelAPMacHandler
 * Description  : Delete AP MAC address
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlDelApMacHandler(POPTION_INFO pOptions, int nNumOptions)
{
    uint8_t mac[ETH_ALEN];
    int rc;

    if (nNumOptions != 1) {
        fprintf(stderr, "%s:Invalid number of option\n", g_PgmName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_DELAPMAC);
        return FPICTL_INVALID_OPTION;
    }

    if (!strcmp(pOptions->pOptName, "-mac")) {
        rc = fpictlParmsCheck(pOptions);
        if (rc)
            return rc;

        rc = macAddressParser(pOptions->pParms[0], mac);
        if (rc)
            return FPICTL_INVALID_OPTION;

        rc = bcm_fpictl_delete_ap_mac(mac);
        if (rc) {
            fprintf(stderr, "%s:Failed to del AP MAC address "
                    "(%02x:%02x:%02x:%02x:%02x:%02x)\n", g_PgmName,
                    mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
            return rc;
        }
        fprintf(stdout, "%s:Successfully del AP MAC address "
                "(%02x:%02x:%02x:%02x:%02x:%02x)\n", g_PgmName,
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    } else {
        fprintf(stderr, "%s:Invalid option [%s]\n",
                g_PgmName, pOptions->pOptName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_DELAPMAC);
        return FPICTL_INVALID_OPTION;
    }

    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: SetL2LkpHandler
 * Description  : Set L2 Lookup on Ethernet Type
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlSetL2LkpHandler(POPTION_INFO pOptions, int nNumOptions)
{
    uint8_t enable = 0, f_enable = 0;
    uint16_t ethtype = 0;
    int option_read = 0;
    char *end_ptr;
    int rc;

    if ((nNumOptions < 1) || (nNumOptions > 2)) {
        fprintf(stderr, "%s:Invalid number of option\n", g_PgmName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_SETL2LKP);
        return FPICTL_INVALID_OPTION;
    }

    while (nNumOptions) {
        if (!strcmp(pOptions->pOptName, "-enable")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            enable = strtol(pOptions->pParms[0], &end_ptr, 0);

            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

            if (enable != 0)
                enable = 1;
            f_enable = 1;
        } else if (!strcmp(pOptions->pOptName, "-ethtype")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            ethtype = strtoul(pOptions->pParms[0], &end_ptr, 0);

            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;
        } else {
            fprintf(stderr, "%s:Invalid option [%s]\n",
                    g_PgmName, pOptions->pOptName);
            fprintf(stderr, "Usage:\n" FPICTL_HELP_SETL2LKP);
            return FPICTL_INVALID_OPTION;
        }

        nNumOptions--;
        option_read++;
        pOptions++;
    }

    if ((f_enable == 0) && (ethtype != 0)) {
        f_enable = 1;
        enable = 1;
        option_read++;
    }

    if ((enable != 0) && (option_read != 2)) {
        fprintf(stderr, "%s:Invalid option [%s]\n",
                g_PgmName, pOptions->pOptName);
        return FPICTL_INVALID_OPTION;
    }

    rc = bcm_fpictl_set_l2lkp_on_etype(enable, ethtype);
    if (rc)
        fprintf(stderr, "%s:Failed to set L2Lookup EtherType: enable: %d, "
                "EtherType 0x%04x\n", g_PgmName, enable, ethtype);
    else
        fprintf(stdout, "%s:Successfully set L2Lookup EtherType: enable: %d, "
                "EtherType 0x%04x\n", g_PgmName, enable, ethtype);
    return rc;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: ShowAPMacHandler
 * Description  : Display all AP MAC addresses
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlShowApMacHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int rc = 0;

    if (nNumOptions > 0) {
        fprintf(stderr, "%s:Too many options specified\n", g_PgmName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_SHOWAPMAC);
        return FPICTL_INVALID_OPTION;
    }

    rc = bcm_fpictl_dump_ap_mac();
    if (rc)
        fprintf(stderr, "%s:Failed to dump the AP MAC address\n", g_PgmName);

    return rc;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: SetLkpEnableHandler
 * Description  : Set HW Lookup Enable
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlSetLkpEnableHandler(POPTION_INFO pOptions, int nNumOptions)
{
    uint8_t enable = 0;
    char *end_ptr;
    int rc;

    if (nNumOptions != 1) {
        fprintf(stderr, "%s:Invalid number of option\n", g_PgmName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_SETLKPENABLE);
        return FPICTL_INVALID_OPTION;
    }

    if (!strcmp(pOptions->pOptName, "-enable")) {
        rc = fpictlParmsCheck(pOptions);
        if (rc)
            return rc;

        enable = strtol(pOptions->pParms[0], &end_ptr, 0);

        if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
            return FPICTL_INVALID_OPTION;

        if (enable != 0)
            enable = 1;

        rc = bcm_fpictl_set_lkp_enable(enable);
        if (rc)
            fprintf(stderr, "%s:Failed to set HW Lookup Enable: enable: %d\n",
                    g_PgmName, enable);
        else
            fprintf(stdout, "%s:Successfully set HW Lookup Enable: enable: %d\n",
                    g_PgmName, enable);
    } else {
        fprintf(stderr, "%s:Invalid option [%s]\n",
                g_PgmName, pOptions->pOptName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_SETLKPENABLE);
        return FPICTL_INVALID_OPTION;
    }

    return rc;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: SetIpFragEnableHandler
 * Description  : Set HW Lookup Enable
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlSetIpFragEnableHandler(POPTION_INFO pOptions, int nNumOptions)
{
    uint8_t enable = 0;
    char *end_ptr;
    int rc;

    if (nNumOptions != 1) {
        fprintf(stderr, "%s:Invalid number of option\n", g_PgmName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_SETIPFRAGENABLE);
        return FPICTL_INVALID_OPTION;
    }

    if (!strcmp(pOptions->pOptName, "-enable")) {
        rc = fpictlParmsCheck(pOptions);
        if (rc)
            return rc;

        enable = strtol(pOptions->pParms[0], &end_ptr, 0);

        if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
            return FPICTL_INVALID_OPTION;

        if (enable != 0)
            enable = 1;

        rc = bcm_fpictl_set_ip_frag_enable(enable);
        if (rc)
            fprintf(stderr, "%s:Failed to set IP Fragmentation Enable: "
                    "enable: %d\n", g_PgmName, enable);
        else
            fprintf(stdout, "%s:Successfully set IP Fragmentation Enable: "
                    "enable: %d\n", g_PgmName, enable);
    } else {
        fprintf(stderr, "%s:Invalid option [%s]\n",
                g_PgmName, pOptions->pOptName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_SETIPFRAGENABLE);
        return FPICTL_INVALID_OPTION;
    }

    return rc;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: SetIpReasmEnableHandler
 * Description  : Set HW Lookup Enable
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlSetIpReasmEnableHandler(POPTION_INFO pOptions, int nNumOptions)
{
    uint8_t enable = 0;
    char *end_ptr;
    int rc;

    if (nNumOptions != 1) {
        fprintf(stderr, "%s:Invalid number of option\n", g_PgmName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_SETIPREASMENABLE);
        return FPICTL_INVALID_OPTION;
    }

    if (!strcmp(pOptions->pOptName, "-enable")) {
        rc = fpictlParmsCheck(pOptions);
        if (rc)
            return rc;

        enable = strtol(pOptions->pParms[0], &end_ptr, 0);

        if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
            return FPICTL_INVALID_OPTION;

        if (enable != 0)
            enable = 1;

        rc = bcm_fpictl_set_ip_reasm_enable(enable);
        if (rc)
            fprintf(stderr, "%s:Failed to set IP Reassembly Enable: "
                    "enable: %d\n", g_PgmName, enable);
        else
            fprintf(stdout, "%s:Successfully set IP Reassembly Enable: "
                    "enable: %d\n", g_PgmName, enable);
    } else {
        fprintf(stderr, "%s:Invalid option [%s]\n",
                g_PgmName, pOptions->pOptName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_SETIPREASMENABLE);
        return FPICTL_INVALID_OPTION;
    }

    return rc;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: AddIPsecTunHandler
 * Description  : Processes the Flow Provisioning Interface add IPsec tunnel.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlAddIPsecTunHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = 0;
    char *end_ptr;
    fpictl_data_t fpidata;

    if (nNumOptions == 0) {
        fprintf(stderr, "%s: No options specified\n", g_PgmName);
        nRet = FPICTL_INVALID_OPTION;
        goto add_ipsec_tun_err_print_usage;
    }

    memset(&fpidata, 0x0, sizeof(fpictl_data_t));
    while (nNumOptions) {

        if (!strcmp(pOptions->pOptName, "--dev")) {
            strncpy(fpidata.ipsec_tun.tun_dev_name, pOptions->pParms[0],
                    IFNAMSIZ - 1);
            fpidata.ipsec_tun.tun_dev_name[IFNAMSIZ - 1] = '\0';
        } else if (!strcmp(pOptions->pOptName, "--espspi")) {
            fpidata.ipsec_tun.esp_spi = strtoul(pOptions->pParms[0], &end_ptr, 16);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0])) {
                fprintf(stderr, "%s: cannot handle espspi\n", g_PgmName);
                nRet = FPICTL_INVALID_OPTION;
                goto add_ipsec_tun_err_print_usage;
            }
        } else if (!strcmp(pOptions->pOptName, "--is_ipv6")) {
            fpidata.ipsec_tun.is_ipv6 = strtoul(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0])) {
                fprintf(stderr, "%s: cannot handle is_ipv6\n", g_PgmName);
                nRet = FPICTL_INVALID_OPTION;
                goto add_ipsec_tun_err_print_usage;
            }
        } else if (!strcmp(pOptions->pOptName, "--is_us")) {
            fpidata.ipsec_tun.is_us = strtoul(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0])) {
                fprintf(stderr, "%s: cannot handle is_us\n", g_PgmName);
                nRet = FPICTL_INVALID_OPTION;
                goto add_ipsec_tun_err_print_usage;
            }
        } else if (!strcmp(pOptions->pOptName, "--ipv6_client")) {
            fpidata.ipsec_tun.ipv6_client = strtoul(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0])) {
                fprintf(stderr, "%s: cannot handle ipv6_client\n", g_PgmName);
                nRet = FPICTL_INVALID_OPTION;
                goto add_ipsec_tun_err_print_usage;
            }
        } else {
            fprintf(stderr,"unknown option %s\n", pOptions->pParms[0]);
        }

        nNumOptions--;
        pOptions++;
    }

    nRet = bcm_fpictl_add_ipsec_tunnel(&fpidata);
    if (nRet != 0)
        return nRet;

    if (fpidata.rc)
        fprintf(stdout, "%s:Failed to add ipsec tunnel: %s (rc %d)\n",
                g_PgmName, bcm_fpictl_err_message(fpidata.rc), fpidata.rc);
    else
        fprintf(stdout, "%s:Successfully add tunnel with handle 0x%x\n",
                g_PgmName, (uint32_t)fpidata.handle);
    return nRet;

add_ipsec_tun_err_print_usage:

    fprintf(stderr, "Usage:\n" FPICTL_HELP_ADDIPSECTUN);

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: DelIPsecTunHandler
 * Description  : Processes the Flow Provisioning Interface delete IPsec tunnel.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlDelIPsecTunHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = 0;
    char *end_ptr;
    fpictl_data_t fpidata;

    if (nNumOptions == 0) {
        fprintf(stderr, "%s: No options specified\n", g_PgmName);
        nRet = FPICTL_INVALID_OPTION;
        goto del_ipsec_tun_err_print_usage;
    }

    memset(&fpidata, 0x0, sizeof(fpictl_data_t));
    while (nNumOptions) {

        if (!strcmp(pOptions->pOptName, "--dev")) {
            strncpy(fpidata.ipsec_tun.tun_dev_name, pOptions->pParms[0],
                    IFNAMSIZ - 1);
            fpidata.ipsec_tun.tun_dev_name[IFNAMSIZ - 1] = '\0';
        } else if (!strcmp(pOptions->pOptName, "--espspi")) {
            fpidata.ipsec_tun.esp_spi = strtoul(pOptions->pParms[0], &end_ptr, 16);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0])) {
                nRet = FPICTL_INVALID_OPTION;
                goto del_ipsec_tun_err_print_usage;
            }
        } else if (!strcmp(pOptions->pOptName, "--is_ipv6")) {
            fpidata.ipsec_tun.is_ipv6 = strtoul(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0])) {
                nRet = FPICTL_INVALID_OPTION;
                goto del_ipsec_tun_err_print_usage;
            }
        } else if (!strcmp(pOptions->pOptName, "--is_us")) {
            fpidata.ipsec_tun.is_us = strtoul(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0])) {
                nRet = FPICTL_INVALID_OPTION;
                goto del_ipsec_tun_err_print_usage;
            }
        }

        nNumOptions--;
        pOptions++;
    }

    nRet = bcm_fpictl_delete_ipsec_tunnel(&fpidata);
    if (nRet != 0)
        return nRet;

    if (fpidata.rc)
        fprintf(stdout, "%s:Failed to delete ipsec tunnel: %s (rc %d)\n",
                g_PgmName, bcm_fpictl_err_message(fpidata.rc), fpidata.rc);
    else
        fprintf(stdout, "%s:Successfully delete ipsec tunnel\n", g_PgmName);

    return nRet;

del_ipsec_tun_err_print_usage:

    fprintf(stderr, "Usage:\n" FPICTL_HELP_DELIPSECTUN);

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: DelIPsecTunbyHdlHandler
 * Description  : Processes the Flow Provisioning Interface delete IPsec tunnel by handle.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlDelIPsecTunByHdlHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int rc = 0;
    char *end_ptr;
    uint32_t handle;

    if (nNumOptions != 1) {
        fprintf(stderr, "%s:Invalid number of option\n", g_PgmName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_DELIPSECTUNBYHDL);
        return FPICTL_INVALID_OPTION;
    }

    if (!strcmp(pOptions->pOptName, "-handle")) {
        handle = strtoul(pOptions->pParms[0], &end_ptr, 0);
        if ((errno != 0) || (end_ptr == pOptions->pParms[0])) {
            fprintf(stderr, "Usage:\n" FPICTL_HELP_DELIPSECTUNBYHDL);
            return FPICTL_INVALID_OPTION;
        }

        rc = bcm_fpictl_delete_ipsec_tunnel_by_handle(handle);
        if (rc) {
            fprintf(stderr, "%s:Failed to delete ipsec tunnel with handle 0x%x\n",
                    g_PgmName, handle);
            return rc;
        }

        fprintf(stdout, "%s:Successfully delete ipsec tunnel with handle 0x%x\n",
                g_PgmName, handle);
    } else {
        fprintf(stderr, "%s:Invalid option [%s]\n",
                g_PgmName, pOptions->pOptName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_DELIPSECTUNBYHDL);
        return FPICTL_INVALID_OPTION;
    }

    return rc;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: RemapIPsecTunHandler
 * Description  : Processes the Flow Provisioning Interface delete IPsec tunnel.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlRemapIPsecTunHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = 0;
    char *end_ptr;
    fpictl_data_t fpidata;

    if (nNumOptions == 0) {
        fprintf(stderr, "%s: No options specified\n", g_PgmName);
        nRet = FPICTL_INVALID_OPTION;
        goto remap_ipsec_tun_err_print_usage;
    }

    memset(&fpidata, 0x0, sizeof(fpictl_data_t));
    while (nNumOptions) {

        if (!strcmp(pOptions->pOptName, "--dev")) {
            strncpy(fpidata.ipsec_tun.tun_dev_name, pOptions->pParms[0],
                    IFNAMSIZ - 1);
            fpidata.ipsec_tun.tun_dev_name[IFNAMSIZ - 1] = '\0';
        } else if (!strcmp(pOptions->pOptName, "--espspi")) {
            fpidata.ipsec_tun.esp_spi = strtoul(pOptions->pParms[0], &end_ptr, 16);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0])) {
                nRet = FPICTL_INVALID_OPTION;
                goto remap_ipsec_tun_err_print_usage;
            }
        } else if (!strcmp(pOptions->pOptName, "--newspi")) {
            fpidata.ipsec_tun.new_spi = strtoul(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0])) {
                nRet = FPICTL_INVALID_OPTION;
                goto remap_ipsec_tun_err_print_usage;
            }
        } else if (!strcmp(pOptions->pOptName, "--is_us")) {
            fpidata.ipsec_tun.is_us = strtoul(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0])) {
                nRet = FPICTL_INVALID_OPTION;
                goto remap_ipsec_tun_err_print_usage;
            }
        }

        nNumOptions--;
        pOptions++;
    }

    nRet = bcm_fpictl_remap_ipsec_tunnel(&fpidata);
    if (nRet != 0)
        return nRet;

    if (fpidata.rc)
        fprintf(stdout, "%s:Failed to remap ipsec tunnel: %s (rc %d)\n",
                g_PgmName, bcm_fpictl_err_message(fpidata.rc), fpidata.rc);
    else
        fprintf(stdout, "%s:Successfully remap ipsec tunnel\n", g_PgmName);

    return nRet;

remap_ipsec_tun_err_print_usage:

    fprintf(stderr, "Usage:\n" FPICTL_HELP_REMAPIPSECTUN);

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: ShowIPsecTunHandler
 * Description  : Display all added IPsec tunnels
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlShowIPsecTunHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = 0;

    if (nNumOptions > 0) {
        fprintf(stderr, "%s:Too many options specified\n", g_PgmName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_SHOWIPSECTUN);
        return FPICTL_INVALID_OPTION;
    }

    nRet = bcm_fpictl_dump_ipsec_tunnel();
    if (nRet)
        fprintf(stderr, "%s:Failed to dump the IPsec tunnels\n", g_PgmName);

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: StatusHandler
 * Description  : Display the status info
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlStatusHandler(POPTION_INFO pOptions, int nNumOptions)
{
    if (nNumOptions > 0) {
        fprintf(stderr, "%s:Too many options specified\n", g_PgmName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_STATUS);
        return FPICTL_INVALID_OPTION;
    }

    return bcm_fpictl_dump_status();
}

/*
 *------------------------------------------------------------------------------
 * Function Name: StatHandler
 * Description  : Display the global statistics
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlStatHandler(POPTION_INFO pOptions, int nNumOptions)
{
    uint8_t enable = 0;
    char *end_ptr;
    int rc;

    if (nNumOptions > 1) {
        fprintf(stderr, "%s:Too many options specified\n", g_PgmName);
        fprintf(stderr, "Usage:\n" FPICTL_HELP_STAT);
        return FPICTL_INVALID_OPTION;
    } else if (nNumOptions == 1) {
        if (!strcmp(pOptions->pOptName, "-clearonread")) {
            rc = fpictlParmsCheck(pOptions);
            if (rc)
                return rc;

            enable = strtol(pOptions->pParms[0], &end_ptr, 0);
            if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
                return FPICTL_INVALID_OPTION;

            if (enable != 0)
                enable = 1;

            rc = bcm_fpictl_set_gbl_stat_clr_on_rd_enable(enable);
            if (rc)
                fprintf(stderr, "%s:Failed to set stat Clear-on-Read: enable: %d\n",
                        g_PgmName, enable);
            else
                fprintf(stdout, "%s:Successfully set stat Clear-on-Read: enable: %d\n",
                        g_PgmName, enable);
            return rc;
        } else {
            fprintf(stderr, "%s:Invalid option [%s]\n",
                    g_PgmName, pOptions->pOptName);
            fprintf(stderr, "Usage:\n" FPICTL_HELP_STAT);
            return FPICTL_INVALID_OPTION;
        }
    }

    return bcm_fpictl_dump_global_stat();
}

/*
 *------------------------------------------------------------------------------
 * Function Name: HelpHandler
 * Description  : Display the big help menu
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int fpictlHelpHandler(POPTION_INFO pOptions, int nNumOptions)
{
    Usage();

    return 0;
}

