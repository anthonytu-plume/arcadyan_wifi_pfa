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
 * File Name  : hwfctl_cmds.c
 * Description: Linux command line utility that controls the Broadcom
 *              HW Firewall.
 ***************************************************************************/

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/ioctl.h>

//#include "hwfctl_api.h"
#include "hwfctl.h"
#include "hwf_ioctl.h"

void Usage(void* hdl);

int  hwfCtlStatusHandler(POPTION_INFO pOptions, int nNumOptions);
int  hwfCtlEnableHandler(POPTION_INFO pOptions, int nNumOptions);
int  hwfCtlDisableHandler(POPTION_INFO pOptions, int nNumOptions);
int  hwfCtlShowHandler(POPTION_INFO pOptions, int nNumOptions);
int  hwfCtlConfigHandler(POPTION_INFO pOptions, int nNumOptions);
int  hwfCtlResetStatsHandler(POPTION_INFO pOptions, int nNumOptions);
int  hwfCtlVserverConfigHandler(POPTION_INFO pOptions, int nNumOptions);
int  hwfCtlRatelimitersConfigHandler(POPTION_INFO pOptions, int nNumOptions);
int  hwfCtlHostsConfigHandler(POPTION_INFO pOptions, int nNumOptions);
int  hwfCtlDumpHandler(POPTION_INFO pOptions, int nNumOptions);
int  hwfCtlDebugHandler(POPTION_INFO pOptions, int nNumOptions);


char g_PgmName[PGM_NAME_LEN] = {0};

/*** File Scoped Globals. ***/
COMMAND_INFO g_Cmds[] =
{
    {"status",      {""},                       hwfCtlStatusHandler},
    {"enable",      {"--vserver-lookup", "--wan-miss-ratelimit", "--lan-conn-limit", ""}, hwfCtlEnableHandler},
    {"disable",     {"--vserver-lookup", "--wan-miss-ratelimit", "--lan-conn-limit", ""}, hwfCtlDisableHandler},
    {"show",       	{"vserver", "flows", "ratelimiters",
                     "hosts", "stats", ""}, hwfCtlShowHandler},
    {"config",      {"vserver", "hosts", "ratelimiters", ""}, hwfCtlConfigHandler},

    {"debug",       {""},      hwfCtlDebugHandler},
    {""}
};

COMMAND_INFO g_ConfigSubCmds[] =
{
    {"vserver",      {"--add","--delete", "--update", "--dstip", "--dstport", "--l4proto", "--ratelimiter", ""}, hwfCtlVserverConfigHandler},
    {"ratelimiters", {"--add","--delete", "--update", "--rate", "--burst", "--type", ""}, hwfCtlRatelimitersConfigHandler},
    {"hosts",        {"--default-max-conn", "--default-conn-rate", "--default-burst", "--allow-dynamic-hosts",
                      "--limit-subnets", "--add-allowed-subnet", "--delete-allowed-subnet", "--nohost-pkt-rate",
                      "--after-max-conn-rate", "--add", "--delete", "--update", "--ipaddr", "--max-conn", 
                      "--conn-rate", "--burst", ""}, hwfCtlHostsConfigHandler},
    {""}
};



/*
 *------------------------------------------------------------------------------
 * Function Name: hwfctl_open
 * Description  : Opens the HW Firewall Interface device.
 * Returns      : device handle if successsful or -1 if error
 *------------------------------------------------------------------------------
 */
static int hwfctl_open(void)
{
    int nFd = open(HWF_DRV_DEV_NAME, O_RDWR);
    if (nFd == -1) {
        fprintf(stderr, "open <%s> error no %d\n",
                HWF_DEV_NAME, errno);
        return -1;
    }
    return nFd;
} /* hwfctl_open */
/*
 *------------------------------------------------------------------------------
 * Function Name: hwfctl_ioctl
 * Description  : Ioctls into HW Firewall passing the IOCTL command, 
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
static int hwfctl_ioctl(hwfctl_ioctl_t ioctl_cmd, void *arg)
{
    int devFd, ret = -1;

    if ((devFd = hwfctl_open()) == -1)
        return -1;

    if ((ret = ioctl(devFd, ioctl_cmd, (uintptr_t)arg)) == -1)
        fprintf(stderr, "hwfctl_ioctl <%d> error\n", ioctl_cmd);

    close(devFd);
    return ret;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: Usage
 * Description  : Displays the hwf usage
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
void Usage(void *hdl)
{
    if (!hdl) printf( 
        " Hardware Firewall Control Utility:\n\n"
        "::: Usage:\n\n"

        "       hwf status\n"
        "       hwf enable                       - Enable HW Firewall\n"
        "       hwf enable --vserver-lookup      - Enable Vserver/3tuple classification \n"
        "       hwf enable --lan-conn-limit      - Enable Connection limit/ratelimit on LAN\n"
        //"       hwf enable --wan-miss-ratelimit  - Enable ratelimit on WAN miss traffic\n"
        "       hwf disable                      - Disable HW Firewall\n"
        "       hwf disable --vserver-lookup     - Disable Vserver/3tuple classification \n"
        "       hwf disable --lan-conn-limit     - Disable Conn limit/ratelimit on LAN\n"
        //"       hwf disable --wan-miss-ratelimit - Disable ratelimit on WAN miss traffic\n"
		);

    if (!hdl || hdl == hwfCtlShowHandler) printf( 
        "       hwf show <subsys>\n"
        "           hwf show hosts        - Show LAN Hosts.\n"
        "           hwf show vserver      - Show virtual servers <id>.\n"
        "           hwf show ratelimiters  - Show rate limiters \n"
        "           hwf show stats        - Show statistics\n");

    if (!hdl || hdl == hwfCtlConfigHandler) printf( 
        "       hwf config <subsys>  <args>\n"
        "           hwf config hosts [--default-max-conn <u32>] [--default-conn-rate <u32>] [--default-burst <u32>]\n"
        "                            [--allow-dynamic-hosts <0/1> ] [--limit-subnets <0/1> ][--add-allowed-subnet <addr/u8>]\n"
        "                            [--delete-allowed-subnet <addr/u8>][--nohost-pkt-rate <u32>][--after-max-conn-rate <u32>]\n"
        "           hwf config hosts --add --ipaddr <addr> --max-conn <u32> --conn-rate <u32> --burst <u32> \n"
        "           hwf config hosts --update --ipaddr <addr> [--max-conn <u32>] [--conn-rate <u32>] [--burst <u32>] \n"
        "           hwf config hosts --delete --ipaddr <addr> \n"
        "           hwf config vserver --add <name> --dstip <addr> --dstport <u16> --l4proto <u16> [--ratelimiter <name >]\n"
        "           hwf config vserver --update <name> --dstip <addr> --dstport <u16> --l4proto <u16> [--ratelimiter <name >]  \n"
        "           hwf config vserver --delete <name> \n"

        "           hwf config ratelimiters --add <name> --rate <u32> --burst <u32> --type <u8> \n"
        "                type : 1 - vserver, 2 - wan_miss_all \n"
        "           hwf config ratelimiters --update <name> --rate <u32> --burst <u32> \n"
        "           hwf config ratelimiters --delete <name> \n");

#if defined(CC_CONFIG_HWF_DEBUG)
    if (!hdl || hdl == hwfCtlDebugHandler) printf( 
        "       hwf debug\n"
        "                      [ --ctl-lvl    <0..2> ]\n"
        "                    | [ --drv-lvl    <0..2> ]\n\n");
#endif

    return;
} /* Usage */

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
        if(!strcmp(ipaddrStr, "0.0.0.0"))
        {
          fprintf(stderr, "IP Address '%s' not supported\n", ipaddrStr);
          return -1;
        }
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


static int subnetParser(char *subnetStr, subnet_t* subnet)
{
    int rc = 0;
    char* addrStr;
    char* prefix_str;

    addrStr = strtok(subnetStr, "/");
    prefix_str = strtok(NULL, "/");

    rc = ipAddressParser(addrStr, subnet->addr, &subnet->is_ipv6);
    if (rc)
      return rc;

    if (prefix_str)
      subnet->prefix_len = (uint8_t)atoi(prefix_str);

    if(((uint8_t *)(subnet->addr))[3] == 0) {
      /* First octet cannot be 0 */
      fprintf( stderr, "Invalid subnet address. First octet cannot be 0 \n");
      return -1;
    }

    if ( (subnet->prefix_len == 0) ||
         (subnet->prefix_len > 128) ||
         (!subnet->is_ipv6 && subnet->prefix_len > 32) )
    {
      /* For IPv4, valid range of prefix length is from 1 to 32 */
      /* For IPv6, valid range of prefix length is from 1 to 128 */
      fprintf( stderr, "Invalid subnet prefix length \n");
      return -1;
    }

    return rc;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: hwfCtlStatusHandler
 * Description  : Processes the HWF  status command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int hwfCtlStatusHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = 0;
    hwfctl_data_t hwfctl_data = {};
	
	hwfctl_data.subsys = hwfctl_subsys_system;
	hwfctl_data.op = hwfctl_op_status;
	
	nRet = hwfctl_ioctl(hwfctl_ioctl_sys, (void *)&hwfctl_data);
    if ( nRet != HWFCTL_SUCCESS )
        fprintf( stderr, "%s: failed to get HW Firewall status\n", g_PgmName );
    else
	{
		printf( 
				"\tHW Firewall  :\t%s\n",
				hwfctl_data.info.config.hwf_enable ? "Enabled" : "Disabled");

		if (hwfctl_data.info.config.hwf_enable) {
			printf(
					"\tExpectations/Virtual Server Classification :\t%s \n",
					hwfctl_data.info.config.expect_lookup_enable ? "Enabled" : "Disabled");
#if 0
			printf(
					"\tWAN Miss Traffic Rate limiting :\t%s \n",
					hwfctl_data.info.config.wan_miss_ratelimit? "Enabled" : "Disabled");
#endif
			printf(
					"\tConnection Limiting per LAN Host :\t%s \n",
					hwfctl_data.info.config.lan_ct_limit? "Enabled" : "Disabled");
		}
	}
		
    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: hwfCtlEnableHandler
 * Description  : Processes the HWF enable command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int hwfCtlEnableHandler(POPTION_INFO pOptions, int nNumOptions)
{
	int nRet = HWFCTL_SUCCESS;

	hwfctl_data_t hwfctl_data = {};
	char statusstr[100] ="";

	hwfctl_data.subsys = hwfctl_subsys_system;
	hwfctl_data.op = hwfctl_op_set;

	if ( nNumOptions == 0 )
	{
		hwfctl_data.info.valid.hwf_enable = 1;
		hwfctl_data.info.config.hwf_enable = 1;
		sprintf(statusstr,"%s", "Broadcom HW Firewall");

	} else if(( nNumOptions == 1 )) {
		if (!strcmp(pOptions->pOptName, "--lan-conn-limit")) {
			hwfctl_data.subsys = hwfctl_subsys_system;
			hwfctl_data.op = hwfctl_op_set;
			hwfctl_data.info.valid.lan_ct_limit = 1;
			hwfctl_data.info.config.lan_ct_limit = 1;
			sprintf(statusstr,"%s", "Broadcom HW Firewall LAN Connection Limit");
		} 
		else if (!strcmp(pOptions->pOptName, "--wan-miss-ratelimit")) {
			hwfctl_data.subsys = hwfctl_subsys_system;
			hwfctl_data.op = hwfctl_op_set;
			hwfctl_data.info.valid.wan_miss_ratelimit = 1;
			hwfctl_data.info.config.wan_miss_ratelimit = 1;
			sprintf(statusstr,"%s", "Broadcom HW Firewall WAN Miss Traffic Ratelimit");
		} 
		else if (!strcmp(pOptions->pOptName, "--vserver-lookup")) {
			hwfctl_data.subsys = hwfctl_subsys_system;
			hwfctl_data.op = hwfctl_op_set;
			hwfctl_data.info.valid.expect_lookup_enable = 1;
			hwfctl_data.info.config.expect_lookup_enable = 1;
			sprintf(statusstr,"%s", "Broadcom HW Firewall Expectations/Vserver Classification");
		} 
		else
		{
			fprintf( stderr, "%s: invalid option [%s]\n",
					g_PgmName, pOptions->pOptName );
			Usage(NULL);
			return HWFCTL_INVALID_OPTION;
		}
	} 
	else {
		fprintf( stderr, "%s: incorrect number of parameters\n", g_PgmName );
		return HWFCTL_INVALID_OPTION;
	}

	nRet = hwfctl_ioctl(hwfctl_ioctl_sys, (void *)&hwfctl_data);
	if ( nRet != HWFCTL_SUCCESS )
		fprintf( stderr, "%s: failed to Enable %s\n", g_PgmName, statusstr );
	else
		fprintf(stdout, "%s Enabled\n", statusstr);

	return nRet;
}
/*
 *------------------------------------------------------------------------------
 * Function Name: DisableHandler
 * Description  : Processes the HWF disable command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int hwfCtlDisableHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = HWFCTL_SUCCESS;
    hwfctl_data_t hwfctl_data = {};
	char statusstr[100] ="";
	
	hwfctl_data.subsys = hwfctl_subsys_system;
	hwfctl_data.op = hwfctl_op_set;
	if ( nNumOptions == 0 )
	{
		hwfctl_data.info.valid.hwf_enable = 1;
		hwfctl_data.info.config.hwf_enable = 0;
		sprintf(statusstr,"%s", "Broadcom HW Firewall");

	} else if(( nNumOptions == 1 )) {
		if (!strcmp(pOptions->pOptName, "--lan-conn-limit")) {
			hwfctl_data.subsys = hwfctl_subsys_system;
			hwfctl_data.op = hwfctl_op_set;
			hwfctl_data.info.valid.lan_ct_limit = 1;
			hwfctl_data.info.config.lan_ct_limit = 0;
			sprintf(statusstr,"%s", "Broadcom HW Firewall LAN Connection Limit");
		} 
		else if (!strcmp(pOptions->pOptName, "--wan-miss-ratelimit")) {
			hwfctl_data.subsys = hwfctl_subsys_system;
			hwfctl_data.op = hwfctl_op_set;
			hwfctl_data.info.valid.wan_miss_ratelimit = 1;
			hwfctl_data.info.config.wan_miss_ratelimit = 0;
			sprintf(statusstr,"%s", "Broadcom HW Firewall WAN Miss Traffic Ratelimit");
		} 
		else if (!strcmp(pOptions->pOptName, "--vserver-lookup")) {
			hwfctl_data.subsys = hwfctl_subsys_system;
			hwfctl_data.op = hwfctl_op_set;
			hwfctl_data.info.valid.expect_lookup_enable = 1;
			hwfctl_data.info.config.expect_lookup_enable = 0;
			sprintf(statusstr,"%s", "Broadcom HW Firewall Expectations/Vserver Classification");
		} 
		else
		{
			fprintf( stderr, "%s: invalid option [%s]\n",
					g_PgmName, pOptions->pOptName );
			Usage(NULL);
			return HWFCTL_INVALID_OPTION;
		}
	} 
	else {
		fprintf( stderr, "%s: incorrect number of parameters\n", g_PgmName );
		return HWFCTL_INVALID_OPTION;
	}

	nRet = hwfctl_ioctl(hwfctl_ioctl_sys, (void *)&hwfctl_data);
	if ( nRet != HWFCTL_SUCCESS )
		fprintf( stderr, "%s: failed to enable %s \n", g_PgmName, statusstr );
	else
		fprintf(stdout, "%s Disabled\n", statusstr);
    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: HwfCtlShowHandler
 * Description  : Processes the HWF show command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int hwfCtlShowHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = HWFCTL_SUCCESS;

    if ((nNumOptions == 1) && (pOptions->nNumParms == 0))
    {
        while ( nNumOptions )
        {
            if (!strcmp( pOptions->pOptName, "hosts"))
            {
				system("cat /proc/hwf/hosts");
            }
            else if (!strcmp( pOptions->pOptName, "vserver"))
            {
				system("cat /proc/hwf/vservers");
            }
            else if (!strcmp( pOptions->pOptName, "ratelimiters"))
            {
				system("cat /proc/hwf/ratelimiters");
            }
            else if (!strcmp( pOptions->pOptName, "stats" ))
            {
				system("cat /proc/hwf/stats");
            }
            else
            {
                fprintf( stderr, "%s: invalid option [%s]\n",
                         g_PgmName, pOptions->pOptName );
                Usage(hwfCtlShowHandler);
                return HWFCTL_INVALID_OPTION;
            }

            nNumOptions--;
            pOptions++;
        }
    } 
    else
    {
		fprintf( stderr, "%s: incorrect number of parameters\n", g_PgmName );
		return HWFCTL_INVALID_OPTION;
    }

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: hwfCtlConfigHandler
 * Description  : Processes the HWF config command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int hwfCtlConfigHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = HWFCTL_SUCCESS;

    if ( nNumOptions == 0 )
    {
        fprintf( stderr, "%s: No options specified\n", g_PgmName );
        Usage(hwfCtlConfigHandler);
        return HWFCTL_INVALID_OPTION;
    }
    else if ( nNumOptions > 1 )
    {
        fprintf( stderr, "%s: Too many options specified\n", g_PgmName );
        Usage(hwfCtlConfigHandler);
        return HWFCTL_INVALID_OPTION;
    }
    else if ( !strcmp( pOptions->pOptName, "--hosts") )
    {
    }
    else if ( !strcmp( pOptions->pOptName, "--vserver") )
    {
	}

	//nRet = hwfctl_ioctl(hwfctl_ioctl_sys, (void *)&hwfctl_data);
    if ( nRet != HWFCTL_SUCCESS )
        fprintf( stderr, "%s: failed to configure HW Firewall \n", g_PgmName );

    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: hwfCtlResetStatsHandler
 * Description  : Processes the HWF config command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int hwfCtlResetStatsHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = HWFCTL_SUCCESS;

	//nRet = hwfctl_ioctl(hwfctl_ioctl_sys, (void *)&hwfctl_data);
    if ( nRet != HWFCTL_SUCCESS )
        fprintf( stderr, "%s: failed to reset HW Firewall stats\n", g_PgmName );
    else
        printf("Broadcom HW Firewall  Reset Stats.\n");
    return nRet;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: hwfCtlVserverConfigHandler
 * Description  : TBD.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int hwfCtlVserverConfigHandler(POPTION_INFO pOptions, int nNumOptions)
{
	int nRet = 0, rc;
	hwfctl_data_t hwfctl_data = {};
	char *end_ptr;
	int namelen;
	int countMandatoryOpt;

	hwfctl_data.subsys = hwfctl_subsys_vserver; 

	if ( !strcmp( pOptions->pOptName, "--add") || !strcmp( pOptions->pOptName, "--update") )
	{
		if (!strcmp( pOptions->pOptName, "--add"))
			hwfctl_data.op = hwfctl_op_add;
		else
			hwfctl_data.op = hwfctl_op_update_by_name; 

		namelen = strnlen(pOptions->pParms[0], HWF_MAX_KEY_NAME_LEN);
		if ((namelen > 0) && (namelen < HWF_MAX_KEY_NAME_LEN))
			strncpy(hwfctl_data.vserver.name, pOptions->pParms[0], namelen);
		else {
			fprintf( stderr, "%s: invalid name len [%s] max allowed=%d\n",
					g_PgmName, pOptions->pParms[0], HWF_MAX_KEY_NAME_LEN);
			return HWFCTL_INVALID_OPTION;
		}

		nNumOptions--;
		pOptions++;
		countMandatoryOpt = 3;

		while (nNumOptions) {
			if (!strcmp(pOptions->pOptName, "--dstip")) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				rc = ipAddressParser(pOptions->pParms[0], hwfctl_data.vserver.dst_ip,
						&hwfctl_data.vserver.is_ipv6);
				if (rc)
					return HWFCTL_INVALID_OPTION;
				countMandatoryOpt--;
			} else if (!strcmp(pOptions->pOptName, "--dstport")) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				hwfctl_data.vserver.dst_port = strtol(pOptions->pParms[0], &end_ptr, 0);
				if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
					return HWFCTL_INVALID_OPTION;
				countMandatoryOpt--;
			} else if (!strcmp(pOptions->pOptName, "--l4proto")) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				hwfctl_data.vserver.l4_proto = strtol(pOptions->pParms[0], &end_ptr, 0);
				if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
					return HWFCTL_INVALID_OPTION;
				countMandatoryOpt--;
			} else if (!strcmp(pOptions->pOptName, "--ratelimiter")) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				namelen = strnlen(pOptions->pParms[0], HWF_MAX_KEY_NAME_LEN);
				if ((namelen > 0) && (namelen < HWF_MAX_KEY_NAME_LEN))
					strncpy(hwfctl_data.vserver.ratelimiter_name, pOptions->pParms[0], namelen);
				else {
					fprintf( stderr, "%s: invalid name len [%s] max allowed=%d\n",
							g_PgmName, pOptions->pParms[0], HWF_MAX_KEY_NAME_LEN);
					goto error_exit;
				}
			} else {
				fprintf( stderr, "%s: invalid option [%s]\n",
						g_PgmName, pOptions->pOptName );
				goto error_exit;
			}

			nNumOptions--;
			pOptions++;
		}

		if(countMandatoryOpt)
			goto error_exit;
	}
	else if ( !strcmp( pOptions->pOptName, "--delete"))
	{
		countMandatoryOpt = 0;
		
		if (nNumOptions != countMandatoryOpt + 1)
			goto error_exit;
		if(pOptions->nNumParms != 1) {
			fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
			goto error_exit;
		}
		hwfctl_data.op = hwfctl_op_del_by_name; 

		namelen = strnlen(pOptions->pParms[0], HWF_MAX_KEY_NAME_LEN);
		if ((namelen > 0) && (namelen < HWF_MAX_KEY_NAME_LEN))
			strncpy(hwfctl_data.vserver.name, pOptions->pParms[0], namelen);
		else {
			fprintf( stderr, "%s: invalid name len [%s] max allowed=%d\n",
					g_PgmName, pOptions->pParms[0], HWF_MAX_KEY_NAME_LEN);
			goto error_exit;
		}
	} else {
		fprintf( stderr, "%s: invalid option [%s]\n",
				g_PgmName, pOptions->pOptName );
		goto error_exit;
	}

	nRet = hwfctl_ioctl(hwfctl_ioctl_sys, (void *)&hwfctl_data);
	return(nRet);
error_exit:
		Usage(hwfCtlConfigHandler);
		return HWFCTL_INVALID_OPTION;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: hwfCtlHostsConfigHandler
 * Description  : TBD.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int hwfCtlHostsConfigHandler(POPTION_INFO pOptions, int nNumOptions)
{
	int nRet = 0, rc;
	hwfctl_data_t hwfctl_data = {};
	char *end_ptr;
	int countMandatoryOpt;

	if ( nNumOptions == 0 )
	{
		Usage(hwfCtlConfigHandler);
		return(0);
	}

	hwfctl_data.subsys = hwfctl_subsys_hosts; 

	if ( !strcmp( pOptions->pOptName, "--add") || !strcmp( pOptions->pOptName, "--update") )
	{
		if (!strcmp( pOptions->pOptName, "--add"))
			hwfctl_data.op = hwfctl_op_add;
		else
			hwfctl_data.op = hwfctl_op_update; 

		nNumOptions--;
		pOptions++;
		countMandatoryOpt = 4;

		while (nNumOptions) {
			if (!strcmp(pOptions->pOptName, "--ipaddr")) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				rc = ipAddressParser(pOptions->pParms[0], hwfctl_data.hosts.ipaddr,
						&hwfctl_data.hosts.is_ipv6);
				if (rc)
					return HWFCTL_INVALID_OPTION;
				countMandatoryOpt--;
			} else if (!strcmp(pOptions->pOptName, "--max-conn")) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				hwfctl_data.hosts.ct_max = strtol(pOptions->pParms[0], &end_ptr, 0);
				if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
					return HWFCTL_INVALID_OPTION;
				countMandatoryOpt--;
			} else if (!strcmp(pOptions->pOptName, "--conn-rate")) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				hwfctl_data.hosts.ct_rate = strtol(pOptions->pParms[0], &end_ptr, 0);
				if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
					return HWFCTL_INVALID_OPTION;
				countMandatoryOpt--;
			} else if (!strcmp(pOptions->pOptName, "--burst")) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				hwfctl_data.hosts.ct_burst = strtol(pOptions->pParms[0], &end_ptr, 0);
				if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
					return HWFCTL_INVALID_OPTION;
				countMandatoryOpt--;
			} else {
				fprintf( stderr, "%s: invalid option [%s]\n",
						g_PgmName, pOptions->pOptName );
				goto error_exit;
			}

			nNumOptions--;
			pOptions++;
		}
		
		if(countMandatoryOpt)
			goto error_exit;
	}

	else if ( !strcmp( pOptions->pOptName, "--delete"))
	{
		hwfctl_data.op = hwfctl_op_del; 

		nNumOptions--;
		pOptions++;

		if (nNumOptions && !strcmp(pOptions->pOptName, "--ipaddr")) {
			if(pOptions->nNumParms != 1) {
				fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
				goto error_exit;
			}
			rc = ipAddressParser(pOptions->pParms[0], hwfctl_data.hosts.ipaddr,
					&hwfctl_data.hosts.is_ipv6);
			if (rc)
				return HWFCTL_INVALID_OPTION;
			nNumOptions--;
		} else {
			goto error_exit;
		}

		if(nNumOptions)
			goto error_exit;
	} 
	
	else if ( !strcmp( pOptions->pOptName, "--default-max-conn")
			|| !strcmp( pOptions->pOptName, "--default-conn-rate") 
			|| !strcmp( pOptions->pOptName, "--default-burst") 
			|| !strcmp( pOptions->pOptName, "--after-max-conn-rate") 
			|| !strcmp( pOptions->pOptName, "--nohost-pkt-rate") 
			|| !strcmp( pOptions->pOptName, "--allow-dynamic-hosts")
			|| !strcmp( pOptions->pOptName, "--limit-subnets")
			|| !strcmp( pOptions->pOptName, "--add-allowed-subnet")
			|| !strcmp( pOptions->pOptName, "--delete-allowed-subnet") )
	{
		hwfctl_data.op = hwfctl_op_set; 

		if ((nNumOptions < 1) || (nNumOptions > 6))
		{
			Usage(hwfCtlConfigHandler);
			return(0);
		}

		while (nNumOptions) {

			if (!strcmp(pOptions->pOptName, "--default-max-conn")) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				hwfctl_data.info.hosts_default_ct_max = strtol(pOptions->pParms[0], &end_ptr, 0);
				if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
					return HWFCTL_INVALID_OPTION;
			} else if (!strcmp(pOptions->pOptName, "--default-conn-rate")) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				hwfctl_data.info.hosts_default_ct_rate = strtol(pOptions->pParms[0], &end_ptr, 0);
				if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
					return HWFCTL_INVALID_OPTION;
			} else if (!strcmp(pOptions->pOptName, "--default-burst")) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				hwfctl_data.info.hosts_default_ct_burst = strtol(pOptions->pParms[0], &end_ptr, 0);
				if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
					return HWFCTL_INVALID_OPTION;
			} else if (!strcmp(pOptions->pOptName, "--after-max-conn-rate") && (pOptions->nNumParms == 1)) {
				hwfctl_data.info.after_max_ct_rate = strtol(pOptions->pParms[0], &end_ptr, 0);
				if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
					return HWFCTL_INVALID_OPTION;
				hwfctl_data.info.valid.after_max_ct_rate = 1;
			} else if (!strcmp(pOptions->pOptName, "--nohost-pkt-rate")) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				hwfctl_data.info.nohost_pkt_rate = strtol(pOptions->pParms[0], &end_ptr, 0);
				if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
					return HWFCTL_INVALID_OPTION;
				hwfctl_data.info.valid.nohost_pkt_rate = 1;
			} else if (!strcmp(pOptions->pOptName, "--allow-dynamic-hosts")) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				hwfctl_data.info.config.allow_dynamic_hosts = strtol(pOptions->pParms[0], &end_ptr, 0) ? 1 : 0;
				if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
					return HWFCTL_INVALID_OPTION;
				hwfctl_data.info.valid.allow_dynamic_hosts = 1;
			} else if (!strcmp(pOptions->pOptName, "--limit-subnets")) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				hwfctl_data.info.config.limit_subnets = strtol(pOptions->pParms[0], &end_ptr, 0) ? 1 : 0;
				if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
					return HWFCTL_INVALID_OPTION;
				hwfctl_data.info.valid.limit_subnets = 1;
			} else if (!strcmp(pOptions->pOptName, "--add-allowed-subnet")) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				rc = subnetParser(pOptions->pParms[0], &hwfctl_data.info.allowed_subnets[0]);
				if (rc)
					return HWFCTL_INVALID_OPTION;
				hwfctl_data.info.valid.add_allowed_subnet = 1;
			} else if (!strcmp(pOptions->pOptName, "--delete-allowed-subnet")) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				rc = subnetParser(pOptions->pParms[0], &hwfctl_data.info.allowed_subnets[0]);
				if (rc)
					return HWFCTL_INVALID_OPTION;
				hwfctl_data.info.valid.delete_allowed_subnet = 1;
			}  else {
				fprintf( stderr, "%s: invalid option [%s]\n",
						g_PgmName, pOptions->pOptName );
				goto error_exit;
			}

			nNumOptions--;
			pOptions++;
		}

	} else {
		fprintf( stderr, "%s: invalid option [%s]\n",
				g_PgmName, pOptions->pOptName );
		goto error_exit;
	}
		
	nRet = hwfctl_ioctl(hwfctl_ioctl_sys, (void *)&hwfctl_data);
	return(nRet);

error_exit:
	Usage(hwfCtlConfigHandler);
	return HWFCTL_INVALID_OPTION;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: hwfCtlRatelimitersConfigHandler
 * Description  : TBD.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int hwfCtlRatelimitersConfigHandler(POPTION_INFO pOptions, int nNumOptions)
{
	int nRet = 0;
	hwfctl_data_t hwfctl_data = {};
	char *end_ptr;
	int namelen;
	uint32_t type;
	int countMandatoryOptAdd = 3;
	int countMandatoryOptUpdate = 2;
	int countMandatoryOpt;

	if ( nNumOptions == 0 )
	{
		Usage(hwfCtlConfigHandler);
		return(0);
	}
	
	hwfctl_data.subsys = hwfctl_subsys_ratelimiters; 

	if ( !strcmp( pOptions->pOptName, "--add") || !strcmp( pOptions->pOptName, "--update") )
	{
		if (!strcmp(pOptions->pOptName, "--add")) {
			hwfctl_data.op = hwfctl_op_add;
			countMandatoryOpt = countMandatoryOptAdd;
		}
		else if (!strcmp(pOptions->pOptName, "--update")) {
			hwfctl_data.op = hwfctl_op_update;
			countMandatoryOpt = countMandatoryOptUpdate;
		}

		namelen = strnlen(pOptions->pParms[0], HWF_MAX_KEY_NAME_LEN);
		if ((namelen > 0) && (namelen < HWF_MAX_KEY_NAME_LEN))
			strncpy(hwfctl_data.ratelimiter.name, pOptions->pParms[0], namelen);
		else {
			fprintf( stderr, "%s: invalid name len [%s] max allowed=%d\n",
					g_PgmName, pOptions->pParms[0], HWF_MAX_KEY_NAME_LEN);
			return HWFCTL_INVALID_OPTION;
		}

		nNumOptions--;
		pOptions++;

		while (nNumOptions) {
			if (!strcmp(pOptions->pOptName, "--rate")) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				hwfctl_data.ratelimiter.rate = strtoul(pOptions->pParms[0], &end_ptr, 0);
				if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
					return HWFCTL_INVALID_OPTION;
				countMandatoryOpt--;
			} else if (!strcmp(pOptions->pOptName, "--burst")) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				hwfctl_data.ratelimiter.burst = strtoul(pOptions->pParms[0], &end_ptr, 0);
				if ((errno != 0) || (end_ptr == pOptions->pParms[0]))
					return HWFCTL_INVALID_OPTION;
				countMandatoryOpt--;
			} else if (!strcmp(pOptions->pOptName, "--type")
					&& (hwfctl_data.op == hwfctl_op_add)) {
				if(pOptions->nNumParms != 1) {
					fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
					goto error_exit;
				}
				type = strtoul(pOptions->pParms[0], &end_ptr, 0);
				if ((errno != 0) || (end_ptr == pOptions->pParms[0])
					|| (type >= hwfctl_ratelimit_type_max)) {

					fprintf( stderr, "%s: invalid ratelimiter type [%d]\n",
							g_PgmName, type);
					return HWFCTL_INVALID_OPTION;
				}
				
				hwfctl_data.ratelimiter.type = type; 
				countMandatoryOpt--;
			} else {
				fprintf( stderr, "%s: invalid option [%s]\n",
						g_PgmName, pOptions->pOptName );
				goto error_exit;
			}

			nNumOptions--;
			pOptions++;
		}

		if (countMandatoryOpt)
			goto error_exit;
	}
	else if ( !strcmp( pOptions->pOptName, "--delete"))
	{
		countMandatoryOpt = 0;

		if (nNumOptions != countMandatoryOpt + 1)
			goto error_exit;
		if(pOptions->nNumParms != 1) {
			fprintf( stderr, "Invalid number of parameters with option '%s'\n",pOptions->pOptName);
			goto error_exit;
		}

		hwfctl_data.op = hwfctl_op_del_by_name; 

		namelen = strnlen(pOptions->pParms[0], HWF_MAX_KEY_NAME_LEN);
		if ((namelen > 0) && (namelen < HWF_MAX_KEY_NAME_LEN))
			strncpy(hwfctl_data.ratelimiter.name, pOptions->pParms[0], namelen);
		else {
			fprintf( stderr, "%s: invalid name len [%s] max allowed=%d\n",
					g_PgmName, pOptions->pParms[0], HWF_MAX_KEY_NAME_LEN);
			goto error_exit;
		}
	} else {
		fprintf( stderr, "%s: invalid option [%s]\n",
				g_PgmName, pOptions->pOptName );
		goto error_exit;
	}

	nRet = hwfctl_ioctl(hwfctl_ioctl_sys, (void *)&hwfctl_data);
	return(nRet);

error_exit:
		Usage(hwfCtlConfigHandler);
		return HWFCTL_INVALID_OPTION;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: hwfCtlDebugHandler
 * Description  : Processes the HWF debug command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int  hwfCtlDebugHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = HWFCTL_SUCCESS;

#if defined(CC_CONFIG_HWF_DEBUG)
    /* Brain dead parser ... using cut-n-paste ... yukky ... but no time */
    while ( nNumOptions )
    {
        int level;

        if ( pOptions->nNumParms != 1 )
        {
           fprintf( stderr, "%s: did not specify debug level.\n", g_PgmName );
           Usage(hwfCtlDebugHandler);
           return HWFCTL_INVALID_OPTION;
        }

        level = atoi( pOptions->pParms[0] );

        if ( !strcmp( pOptions->pOptName, "--drv") )
            //nRet = hwfCtlDebug( HWF_DBG_DRV_LAYER, level );
        else
        {
            fprintf( stderr, "%s: invalid option [%s]\n",
                     g_PgmName, pOptions->pOptName );
            Usage(hwfCtlDebugHandler);
            return HWFCTL_INVALID_OPTION;
        }
        nNumOptions--;
        pOptions++;

		nRet = hwfctl_ioctl(hwfctl_ioctl_sys, (void *)&hwfctl_data);
        if ( nRet != HWFCTL_SUCCESS )
            fprintf( stderr, "%s: failed debug request\n", g_PgmName );
    }
#endif
    return nRet;
}
