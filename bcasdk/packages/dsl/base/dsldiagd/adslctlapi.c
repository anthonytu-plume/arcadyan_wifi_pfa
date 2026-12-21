/*****************************************************************************
 *
 *  Copyright (c) 2000-2001  Broadcom Corporation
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

#if defined(SUPPORT_DSL) || defined(SUPPORT_PHY_DIAG_DRV)

/*
 * This whole file should get moved to a separate app called dsldiagd.
 * For now, only compile it for DSL systems. 
 */


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <net/if_arp.h>
#include <sys/types.h>
#include <sys/socket.h>

#ifndef __ECOS
#include "syscall.h"
#endif
#ifdef SUPPORT_PHY_DIAG_DRV
#include "bcm_retcodes.h"
#include "BcmDiagDrv.h"
#include "ethswctl_api.h"
#define DIAG_DEV_NAME   "/dev/bcmphydiag"
#else
#include "devctl_adsl.h"
#endif

//**************************************************************************
//
//		DslDiag Socket support
//
//**************************************************************************

#include "DiagSock.h"
#define	MAX_LOG_TIME	512

SOCKET			diagLibSockTcp = -1;
SOCKET			diagSockTcp = -1;
int			diagSockIsTcp = 0;
SOCKET			diagLibSock = -1;
SOCKET			diagSock = -1;
struct sockaddr	diagSrcAddr;
int				diagSrcAddrLen;
int				diagDataMap;
int				diagLogTime = MAX_LOG_TIME;
/**
   GDB's tcp connectivity:
   Atm. we ('socket' and 'bind') a listening socket which is kept in gdbTcpLibSock
   Once we recieve a client connect request (gdb front-end connecting to dsldiagd),
   we 'accept' it on a new socket kept in gdbSockTcp
   ,note that gdbTcpLibSock and gdbSockTcp are two separate sockets
 */
SOCKET			gdbLibSock = -1;
SOCKET			gdbTcpLibSock = -1;
SOCKET			gdbSock = -1;
SOCKET			gdbSockTcp = -1;
int				gdbSockIsTcp = 0;
struct sockaddr	gdbSrcAddr;
int				gdbSrcAddrLen;
int				gdbDataMap;
int				gdbLogTime = MAX_LOG_TIME;

int skbFd = -1;

#define	SYS_CMD_LEN	256

void XdslConnectionCheck(void);
int BcmDiagGetTcpSocket(void);
int BcmAdslCtl_GetDiagsSocket(void);
void BcmAdslCtl_ProcessDiagsFrames(int isTcp);
int BcmAdslCtl_GetGdbSocket(void);
int BcmAdslCtl_GetGdbTcpSocket(void);
#ifdef SUPPORT_PHY_DIAG_DRV
int BcmDiagCtl_GetSkbFd(void);
#else
int BcmAdslCtl_GetSkbFd(void);
#endif
void BcmAdslCtl_ProcessGdbFrames(void);
void BcmAdslCtl_ProcessGdbTcpFrames(void);
void BcmAdslCtl_ProcessSkbFrames(void);
#ifndef SUPPORT_PHY_DIAG_DRV
int  BcmAdslCtl_DiagdGetPendingSkbData(void);
#endif
int  BcmAdslCtl_DiagdSendPendingSkbData(void);
static int DiagConnect(int isTcp);
static int GdbConnect(DiagProtoFrame *diagCmd, int bTcp);
static void DiagProcessCommands(int isTcp);
static void GdbProcessCommands(int bTcp);
static void SkbProcessMessages();
#ifndef SUPPORT_PHY_DIAG_DRV
static int  DiagdGetPendingSkbData(void);
#endif
static int  DiagdSendPendingSkbData(void);

void XdslConnectionCheck(void)
{
	DiagProcessCommands(0);
	if ((SOCKET)-1 == diagLibSockTcp)
		DiagProcessCommands(1);
	GdbProcessCommands(0);
	// at the moment
	// it makes sense to call this only when there's no listening socket open
	if (gdbTcpLibSock==-1)
		GdbProcessCommands(1);
}

#define DIAGGETCONNECTINFO_WIOCTL
#ifdef DIAGGETCONNECTINFO_WIOCTL
static int DiagGetConnectInfo(int ipAddr, DiagConnectInfo *pDiagConnectInfo)
{
	int s, res = 0;
	struct arpreq areq;
	struct sockaddr_in *sin;
	
	memset((void*)&areq, 0, sizeof(areq));

	sin = (struct sockaddr_in*)&areq.arp_pa;
	sin->sin_family = AF_INET;
	sin->sin_addr.s_addr = ipAddr;

	sin = (struct sockaddr_in*)&areq.arp_ha;
	sin->sin_family = ARPHRD_ETHER;

	strncpy(areq.arp_dev, "br0", 15);
	
	if ( (s=socket(AF_INET, SOCK_DGRAM, 0))>=0 ) {
		if ( ioctl(s, SIOCGARP, (caddr_t)&areq)>=0 ) {
			memcpy( pDiagConnectInfo->macAddr, areq.arp_ha.sa_data, 6 );
			strncpy(pDiagConnectInfo->devName, areq.arp_dev, sizeof(pDiagConnectInfo->devName)-1);
			res = 1;
#if 0
			{
				char	*pIpAddrStr, buf[16];
				pIpAddrStr = inet_ntop(AF_INET, &ipAddr, buf, sizeof(buf));
				printf("%s: (NEW) ipAddr = %s, macAddr = %02x:%02x:%02x:%02x:%02x:%02x, devName = %s\n", __FUNCTION__,
				   pIpAddrStr, pDiagConnectInfo->macAddr[0], pDiagConnectInfo->macAddr[1], pDiagConnectInfo->macAddr[2],
				   pDiagConnectInfo->macAddr[3], pDiagConnectInfo->macAddr[4], pDiagConnectInfo->macAddr[5], pDiagConnectInfo->devName);
			}
#endif
		}
		close(s);
	}
	else {
		perror("socket() error.");
		printf("%s:%d\n",__FUNCTION__,__LINE__);
	}

	return res;
}
#else // else for #ifdef DIAGGETCONNECTINFO_WIOCTL
static int DiagGetConnectInfo(int ipAddr, DiagConnectInfo *pDiagConnectInfo)
{
	int	i, iMac[6], res = 0;
	char	*pToken, *pLast, line[SYS_CMD_LEN], tokenSeperator[] = " \n";
	FILE	*fs = NULL;
	struct in_addr	in;
	char	*pIpAddrStr, buf[16];
	
	in.s_addr = ipAddr;
	pIpAddrStr = inet_ntop(AF_INET, &in, buf, sizeof(buf));
	if(NULL == pIpAddrStr)
		return res;
	
	system("cat /proc/net/arp > /var/arp_table");
	fs = fopen("/var/arp_table", "r");
	if (NULL == fs)
		return res;
	
	/* IP address     HW type     Flags     HW address     Mask     Device */
	while ( fgets(line, SYS_CMD_LEN, fs) != NULL ) {
		pToken = strtok_r(line, tokenSeperator, &pLast);
		if(NULL == pToken)
			goto getout;
		
		if(0 != strcmp(pToken, pIpAddrStr))
			continue;
		
		/* HW address */
		for(i=0; i < 3; i++) {
			pToken = strtok_r(NULL, tokenSeperator, &pLast);
			if(NULL == pToken)
				goto getout;
		}
		sscanf(pToken, "%x:%x:%x:%x:%x:%x", &iMac[0], &iMac[1], &iMac[2], &iMac[3], &iMac[4], &iMac[5]);
		for(i=0;i<6;i++)
			pDiagConnectInfo->macAddr[i] = (unsigned char)iMac[i];
		
		/* Device */
		for(i=0; i < 2; i++) {
			pToken = strtok_r(NULL, tokenSeperator, &pLast);
			if(NULL == pToken)
				goto getout;
		}
		strncpy(pDiagConnectInfo->devName, pToken, sizeof(pDiagConnectInfo->devName)-1);
#if 0
		printf("%s: ipAddr = %s, macAddr = %02x:%02x:%02x:%02x:%02x:%02x, devName = %s\n", __FUNCTION__,
			pIpAddrStr, pDiagConnectInfo->macAddr[0], pDiagConnectInfo->macAddr[1], pDiagConnectInfo->macAddr[2],
			pDiagConnectInfo->macAddr[3], pDiagConnectInfo->macAddr[4], pDiagConnectInfo->macAddr[5], pDiagConnectInfo->devName);
#endif
		res =1;
		break;
	}

getout:
	fclose(fs);
	system("rm /var/arp_table");
	
	return res;
}
#endif // end of #ifdef DIAGGETCONNECTINFO_WIOCTL #else

static void parseStrVal(char *info, char *var, char *val, int len)
{
   char *pChar = NULL;
   int i = 0;

   pChar = strstr(info, var);
   if ( pChar == NULL ) return;

   // move pass the variable string in line
   pChar += strlen(var);

   // Remove spaces from beginning of value string
   while ( *pChar != '\0' && isspace((int)*pChar) != 0 )
      pChar++;

   // get data until end of line, or comma, or space char
   for ( i = 0;
         i < len && *pChar != '\0' &&
         *pChar != ',' && isspace((int)*pChar) == 0;
         i++, pChar++ )
      val[i] = *pChar;
   val[i] = '\0';
} // parseStrVal

static int DiagGetDefaultGateway(int srvIpAddr) 
{
	int	gwIpAddr = 0, ret;
	char	line[SYS_CMD_LEN];
	char	gwIpStr[32];
	FILE	*fs = NULL;
	
	ret = system("route -n > /var/adslgw");
	if (ret == -1) {
		fprintf(stderr, "Failed to run \"route -n\"\n");
		return 0;
	}

	fs = fopen("/var/adslgw", "r");
	if (fs == NULL)
		return 0;

	gwIpStr[0] = 0;
	while ( fgets(line, SYS_CMD_LEN, fs) != NULL ) {
		parseStrVal(line, "default", gwIpStr, sizeof(gwIpStr)-1);
		gwIpAddr = inet_addr(gwIpStr);
		if (gwIpAddr == -1)
			gwIpAddr = 0;
		if (gwIpAddr != 0) {
			printf ("GW=%s\n", gwIpStr);
			break;
		}
		gwIpStr[0] = 0;
	}

	if( 0 == gwIpAddr ) {
		char	dstIpStr[32], maskStr[32], *pChar;
		int	dstIpAddr, maskVal;
		unsigned int i;

		rewind(fs);
		while ( fgets(line, SYS_CMD_LEN, fs) != NULL ) {
			pChar = &line[0];

			// Remove spaces from the beginning of line
			while ( *pChar != '\0' && isspace((int)*pChar) != 0 )
				pChar++;
			// get dstIpAddr until end of line, or comma, or space char
			for ( i = 0; i < sizeof(dstIpStr) && *pChar != '\0' && *pChar != ',' && isspace((int)*pChar) == 0; i++, pChar++ )
				dstIpStr[i] = *pChar;
			dstIpStr[i] = '\0';
			dstIpAddr = inet_addr(dstIpStr);
			if ( -1 == dstIpAddr ) {
				gwIpAddr = 0;
				continue;
			}
			// Remove spaces from the beginning of line
			while ( *pChar != '\0' && isspace((int)*pChar) != 0 )
				pChar++;
			// get gwIpAddr until a comma, or space char
			for ( i = 0; i < sizeof(gwIpStr) && *pChar != '\0' && *pChar != ',' && isspace((int)*pChar) == 0; i++, pChar++ )
				gwIpStr[i] = *pChar;
			gwIpStr[i] = '\0';
			gwIpAddr = inet_addr(gwIpStr);
			
			if ( -1 == gwIpAddr ) {
				gwIpAddr = 0;
				continue;
			}

			// Remove spaces from the beginning of line
			while ( *pChar != '\0' && isspace((int)*pChar) != 0 )
				pChar++;
			// get maskVal until a comma, or space char
			for ( i = 0; i < sizeof(maskStr) && *pChar != '\0' && *pChar != ',' && isspace((int)*pChar) == 0; i++, pChar++ )
				maskStr[i] = *pChar;
			maskStr[i] = '\0';
			maskVal = inet_addr(maskStr);
			
			if( (-1 == maskVal) || ((dstIpAddr & maskVal) != (srvIpAddr & maskVal)) ) {
				gwIpAddr = 0;
				continue;
			}
			else	 {
				printf ("GW=%s\n", gwIpStr);
				break;
			}
		}
	}

	fclose(fs);
	ret = system("rm /var/adslgw");
	if (ret == -1)
		fprintf(stderr, "Failed to remove /var/adslgw\n");
	
	return gwIpAddr;
}

static SkbDiagFrameData skbdata;
#ifndef SUPPORT_PHY_DIAG_DRV
static int DiagdGetPendingSkbData(void)
{
	int retval =0;
	BcmRet ret = BCMADSL_STATUS_SUCCESS;
	char oidStr[] = { 123 }; /* kOidAdslDiagdSkb */
	volatile long len = sizeof(SkbDiagFrameData);

	//printf("%s\n", __FUNCTION__);

	skbdata.frameLen = sizeof(DiagProtoFrame);
	skbdata.target = -1;

	ret = xdslCtl_GetObjectValue(/*lineId=*/ 0, oidStr, sizeof(oidStr), (char*)&skbdata, (long*)&len);
	if ( BCMRET_SUCCESS != ret )
	{
		fprintf(stderr, "%s: xdslCtl_GetObjectValue error\n", __FUNCTION__);
	}
	else {
#if 1
		if ( len ) {
			if ( (len - skbdata.frameLen) != (sizeof(SkbDiagFrameData)-sizeof(DiagProtoFrame)) ) {
				fprintf(stderr, "%s: Warning: len mismatch (%u != %u)\n", __FUNCTION__, (unsigned int)skbdata.frameLen, (unsigned int)len );
				skbdata.frameLen = (len<sizeof(DiagProtoFrame))?len:sizeof(DiagProtoFrame);
			}
		}
		else
			skbdata.frameLen = 0;
#endif
		retval = skbdata.frameLen;
		// this print can hog the system, should be used only for debugging
		//printf("%s: skb diag frame len = %d\n", __FUNCTION__, retval);
	}
	return retval;
}
#endif

static int DiagdSendPendingSkbData(void)
{
	void *pData;
	size_t dataLen;
	static int targetErrMsg = 1;
	int retval =0;

	if ( skbdata.frameLen ) {
		SOCKET sockfd = -1;
		const struct sockaddr *dest_addr = NULL;
		socklen_t addrlen = 0;

		if ( skbdata.target==DIAG_SKB_REROUTE_DATA ) {
			if(diagSockIsTcp) {
				PrefixLenStruct *pPrefixLen = (PrefixLenStruct *)&skbdata;
				pPrefixLen->lenComplement = ~pPrefixLen->len;
				sockfd = diagSockTcp;
				pData = (void *)pPrefixLen;
				dataLen = pPrefixLen->len + sizeof(PrefixLenStruct);
				
			}
			else {
				sockfd = diagSock;
				dest_addr = &diagSrcAddr;
				addrlen = diagSrcAddrLen;
				pData = &skbdata.diagFrame;
				dataLen = skbdata.frameLen;
			}
		}
		else if ( skbdata.target==GDB_SKB_REROUTE_DATA ) {
			pData = &skbdata.diagFrame;
			dataLen = skbdata.frameLen;
			if ( gdbSockIsTcp )
				sockfd = gdbSockTcp;
			else {
				sockfd = gdbSock;
				dest_addr = &gdbSrcAddr;
				addrlen = gdbSrcAddrLen;
			}
		}
		else {
			if ( targetErrMsg ) {
				fprintf(stderr, "%s: unknown target\n", __FUNCTION__);
				targetErrMsg--;
			}
			return retval;
		}
		
		if ( sockfd == -1 ) {
			//fprintf(stderr, "%s: inval. sockfd\n", __FUNCTION__);
			return retval;
		}

		retval = sendto( sockfd , pData, dataLen, 0, dest_addr, addrlen);
		if ( retval < 0 ) {
			fprintf(stderr, "%s: sendto error\n", __FUNCTION__);
			if (sockfd == diagSockTcp) {
				close(diagSockTcp);
				diagSockTcp = -1;
			} else if (sockfd == gdbSockTcp) {
				close(gdbSockTcp);
				gdbSockTcp = -1;
			}
			retval = 0;
		}
	}

	return retval;
}

#ifdef SUPPORT_PHY_DIAG_DRV

#ifdef SUPPORT_ETHSWCTL
static int DiagdProcessDiagCmd(DiagProtoFrame *diagCmd, int diagBufLen)
{
   DiagDebugData *pDbgCmd, *pDbgRsp;
   CmdBufStruct  cmdBuf;
   unsigned char lineId;
   struct   emac_stats stats;
   uint64   *pData64;
   void     *pData;
   size_t   dataLen;
   SOCKET   sockfd = -1;
   const struct sockaddr *dest_addr = NULL;
   socklen_t addrlen = 0;
   int   ret, res = 0;
   char  ifname[] = "eth6";

   if (diagCmd->diagHdr.logCommmand == LOG_CMD_DEBUG) {
      pDbgCmd = (DiagDebugData *) diagCmd->diagData;
      if ((pDbgCmd->cmd != DIAG_DEBUG_CMD_SRDS_GET_EMAC_CNTR) &&
         (pDbgCmd->cmd != DIAG_DEBUG_CMD_SRDS_CLRS_EMAC_CNTR))
         return res;
      res = 1; // Indicate the command is handled
      if ((unsigned int)-1 != pDbgCmd->param2)
         snprintf(ifname, sizeof(ifname), "eth%d", pDbgCmd->param2 & 7);
      else {
         lineId = (diagCmd->diagHdr.logPartyId & DIAG_PARTY_LINEID_MASK) >> DIAG_PARTY_LINEID_SHIFT;
         printf("%s: API to get EMAC counters for core%d is needed!\n", __FUNCTION__, lineId);
         return res;
      }

      if (pDbgCmd->cmd == DIAG_DEBUG_CMD_SRDS_CLRS_EMAC_CNTR) {
         bcm_stat_clear_emac_by_name(ifname, 0);
         return res;
      }

      cmdBuf.diagHdr = diagCmd->diagHdr;
      cmdBuf.diagHdr.logPartyId |= LOG_PARTY_CLIENT;
      pDbgRsp = (DiagDebugData *) &cmdBuf.cmdData;
      pDbgRsp->cmd = DIAG_DEBUG_CMD_READ_MEM;
      pDbgRsp->cmdId = CMDID_READ_MEM_64BITS;
      pDbgRsp->param1 = pDbgCmd->param1;
      pDbgRsp->param2 = (27 + 24) * 8; // Tx + Rx counters
      dataLen = sizeof(LogProtoHeader) + sizeof(DiagDebugData) + pDbgRsp->param2;

      ret = bcm_stat_get_emac_by_name(ifname, &stats, 0);
      if (ret != 0) {
         switch (ret) {
            case BCM_E_NOT_FOUND:
               fprintf(stderr, "Interface %s not found\n", ifname);
               break;
            case BCM_E_UNAVAIL:
               fprintf(stderr, "Statistics not available for %s\n", ifname);
               break;
            default:
               fprintf(stderr, "Error %d getting stats for %s\n", ret, ifname);
               break;
         }
         return res;
      }

      pData64 = (uint64 *) pDbgRsp->diagData;
      *pData64++ = stats.tx_unicast_packet;
      *pData64++ = stats.tx_multicast_packet;
      *pData64++ = stats.tx_broadcast_packet;
      *pData64++ = stats.tx_error;
      *pData64++ = stats.tx_byte;
      *pData64++ = stats.tx_fragments_frame;
      *pData64++ = stats.tx_total_collision;
      *pData64++ = stats.tx_single_collision;
      *pData64++ = stats.tx_multiple_collision;
      *pData64++ = stats.tx_deferral_packet;
      *pData64++ = stats.tx_late_collision;
      *pData64++ = stats.tx_excessive_collision;
      *pData64++ = stats.tx_pause_control_frame;
      *pData64++ = stats.tx_excessive_deferral_packet;
      *pData64++ = stats.tx_jabber_frame;
      *pData64++ = stats.tx_fcs_error;
      *pData64++ = stats.tx_control_frame;
      *pData64++ = stats.tx_oversize_frame;
      *pData64++ = stats.tx_undersize_frame;
      *pData64++ = stats.tx_underrun;
      *pData64++ = stats.tx_frame_64;
      *pData64++ = stats.tx_frame_65_127;
      *pData64++ = stats.tx_frame_128_255;
      *pData64++ = stats.tx_frame_256_511;
      *pData64++ = stats.tx_frame_512_1023;
      *pData64++ = stats.tx_frame_1024_1518;
      *pData64++ = stats.tx_frame_1519_mtu;

      *pData64++ = stats.rx_unicast_packet;
      *pData64++ = stats.rx_multicast_packet;
      *pData64++ = stats.rx_broadcast_packet;
      *pData64++ = stats.rx_byte;
      *pData64++ = stats.rx_jabber;
      *pData64++ = stats.rx_alignment_error;
      *pData64++ = stats.rx_fcs_error;
      *pData64++ = stats.rx_fragments;
      *pData64++ = stats.rx_oversize_packet;
      *pData64++ = stats.rx_undersize_packet;
      *pData64++ = stats.rx_pause_control_frame;
      *pData64++ = stats.rx_overflow;
      *pData64++ = stats.rx_control_frame;
      *pData64++ = stats.rx_unknown_opcode;
      *pData64++ = stats.rx_frame_length_error;
      *pData64++ = stats.rx_code_error;
      *pData64++ = stats.rx_carrier_sense_error;
      *pData64++ = stats.rx_frame_64;
      *pData64++ = stats.rx_frame_65_127;
      *pData64++ = stats.rx_frame_128_255;
      *pData64++ = stats.rx_frame_256_511;
      *pData64++ = stats.rx_frame_512_1023;
      *pData64++ = stats.rx_frame_1024_1518;
      *pData64 = stats.rx_frame_1519_mtu;

      if(diagSockIsTcp) {
         PrefixLenStruct *pPrefixLen = &cmdBuf.prefixLen;
         pData = (void *)pPrefixLen;
         pPrefixLen->len = dataLen;
         pPrefixLen->lenComplement = ~pPrefixLen->len;
         dataLen = pPrefixLen->len + sizeof(PrefixLenStruct);
         sockfd = diagSockTcp;
      }
      else {
         pData = &cmdBuf.diagHdr;
         dest_addr = &diagSrcAddr;
         addrlen = diagSrcAddrLen;
         sockfd = diagSock;
      }

      ret = sendto( sockfd , pData, dataLen, 0, dest_addr, addrlen);
      if (ret < 0) {
         fprintf(stderr, "%s: sendto error!\n", __FUNCTION__);
         if (sockfd == diagSockTcp) {
            close(diagSockTcp);
            diagSockTcp = -1;
         }
      }
   }

   return res;
}
#endif

BcmRet Bcm_DiagProcessCommandFrame(DiagProtoFrame *diagCmd, int diagBufLen)
{
   int                 fd;
   DIAGDRV_DIAG        Arg;
   BcmRet nRet = BCMRET_SUCCESS;
   UINT8 lineId = (diagCmd->diagHdr.logPartyId & DIAG_PARTY_LINEID_MASK) >> DIAG_PARTY_LINEID_SHIFT;

#ifdef SUPPORT_ETHSWCTL
   if(DiagdProcessDiagCmd(diagCmd, diagBufLen))
      return nRet;
#endif

   fd = open(DIAG_DEV_NAME, O_RDWR);
   if( fd == -1 )
   {
     nRet = BCMRET_INTERNAL_ERROR;
   }
   else
   {
      Arg.bvStatus = BCMDIAG_STATUS_SUCCESS;
      Arg.diagCmd = diagCmd->diagHdr.logCommmand;
      Arg.diagCmd |= (((diagCmd->diagHdr.logPartyId & DIAG_PARTY_TYPE_MASK) >> DIAG_PARTY_TYPE_SHIFT) << DIAG_TYPE_SHIFT);
      Arg.diagCmd |= ENCODE_COREID(lineId);

      if (LOG_CMD_CONNECT != diagCmd->diagHdr.logCommmand)
      {
         if (LOG_CMD_DISCONNECT != diagCmd->diagHdr.logCommmand) {
            Arg.diagMap = (unsigned long) diagCmd->diagData;
            Arg.srvIpAddr = *(short *)diagCmd->diagHdr.logProtoId;
         }
         else {
            Arg.diagMap = diagCmd->diagHdr.logPartyId & 0xFF;
            Arg.srvIpAddr = *((int *)diagCmd->diagData);
         }
         Arg.logTime = diagBufLen - sizeof(LogProtoHeader);
      }
      else
      {
#define SRVIPADDR_LOCALHOST_IP      0x0100007F // 127.0.0.1
         // To enable skb rerouting via procfs
         // 1. set SKB_REROUTE_ENABLE to 1
         // 2. set USE_DEV_TRANSMIT to 0 in BcmDiagDrv.h
#define SKB_REROUTE_ENABLE 1
#define SKB_REROUTE_FORCED (SKB_REROUTE_ENABLE && 0) // to enable, toggle '0' to '1'
#define SKB_REROUTE_FORCED_GDB ((!SKB_REROUTE_FORCED) && (SKB_REROUTE_ENABLE && 0)) // to enable, disable SKB_REROUTE_FORCED and toggle '0' to '1'

         int do_reroute = 0; // must be initialized
         
         int * pConnect = (int *) diagCmd->diagData;
         Arg.diagMap   = pConnect[0];
         Arg.logTime   = pConnect[1];
         Arg.srvIpAddr = pConnect[2];
         Arg.gwIpAddr  = pConnect[3];

#if defined(SKB_REROUTE_ENABLE) && SKB_REROUTE_ENABLE
#if defined(SKB_REROUTE_FORCED_GDB) && SKB_REROUTE_FORCED_GDB
         do_reroute = (Arg.diagMap & DIAG_DATA_GDB_ID);
#elif defined(SKB_REROUTE_FORCED) && SKB_REROUTE_FORCED
         do_reroute = 1;
#else
         do_reroute = pConnect[4];
#endif
         if (do_reroute)
         {
            /**
             * We are preserving srvIpAddr in gwIpAddr
             * so srvIpAddr would indicate that 
             * we want to do skb reroute through ioctl and not DEV_TRANSMIT
             */
            Arg.gwIpAddr = Arg.srvIpAddr;
            Arg.srvIpAddr = 0;
         }
#endif // end of #if defined(SKB_REROUTE_ENABLE) && SKB_REROUTE_ENABLE
      }
      
      ioctl( fd, DIAGIOCTL_DIAG_COMMAND, &Arg );
      close(fd);
      if (Arg.bvStatus != BCMDIAG_STATUS_SUCCESS)
      {
         nRet = BCMRET_INTERNAL_ERROR;
      }
   }
   
   return( nRet );
}

#endif	// SUPPORT_PHY_DIAG_DRV

/***************************************************************************
 * Function Name: DiagConnect
 * Description  : Tries to connect to Diag server via sockets
 * Returns      : socket handle if successsful or -1 if error
 ***************************************************************************/
static int DiagConnect(int isTcp)
{
	int	port;
	int	*pData;
	DiagProtoFrame	*pDiagCmd, diagCmd;
	SOCKET *pLibSock, *pSock;
	
	if(isTcp) {
		pLibSock = &diagLibSockTcp;
		pSock = &diagSockTcp;
		port = DIAG_PORT_TCP;
	}
	else {
		pLibSock = &diagLibSock;
		pSock = &diagSock;
		port = LOG_FILE_PORT;
	}

	*pSock = LogClientInit(pLibSock, port, &diagSrcAddr, &diagSrcAddrLen, &diagDataMap, 0, isTcp);
	if (*pSock != -1) {
		int	cmdFrameLen;
		
		if (diagDataMap & DIAG_DATA_LOG_TIME) {
			diagLogTime = ((diagDataMap >> 8) & 0xFF00) | (diagDataMap >> 24);
			diagDataMap &= (~DIAG_DATA_LOG_TIME & 0xFF);
		}
		else
			diagLogTime = MAX_LOG_TIME;

		diagCmd.diagHdr.logCommmand = LOG_CMD_CONNECT;
		diagCmd.diagHdr.logPartyId = 0;
		*(short *)diagCmd.diagHdr.logProtoId = 0;
		pData = (int *)diagCmd.diagData;
		pData[0] = diagDataMap;
		port = ntohs(((struct sockaddr_in *) &diagSrcAddr)->sin_port);
		if (port != LOG_FILE_PORT)
			pData[0] |= (port << 16);
		pData[1] = diagLogTime;
		pData[2] = *((int *)&diagSrcAddr.sa_data[2]);
#ifdef __ECOS
		pData[3] = (int) diagSock;
#else
		pData[3] = DiagGetDefaultGateway(*((int *)&diagSrcAddr.sa_data[2]));
#endif
		pData[4] = isTcp ? 1: 0;	// Indicate skb reroute for TCP connection
#ifdef LOG_CMD_DIAG_CONNECT_INFO
		pDiagCmd = (DiagProtoFrame *)&pData[5];
		memset((void *)pDiagCmd->diagData, 0, sizeof(DiagConnectInfo));
		if(DiagGetConnectInfo(pData[2], (DiagConnectInfo *)pDiagCmd->diagData) ||
			((0 != pData[3]) && DiagGetConnectInfo(pData[3], (DiagConnectInfo *)pDiagCmd->diagData))) {
			LogProtoHeader *diaghdr = &(pDiagCmd->diagHdr);
			diaghdr->logCommmand = LOG_CMD_DIAG_CONNECT_INFO;
			diaghdr->logPartyId = 0;
			*(short *)diaghdr->logProtoId = 0;
			cmdFrameLen = sizeof(LogProtoHeader) + sizeof(DiagConnectInfo);
#ifdef SUPPORT_PHY_DIAG_DRV
			Bcm_DiagProcessCommandFrame(pDiagCmd, cmdFrameLen);
#else
			xdslCtl_DiagProcessCommandFrame(0, (void *)pDiagCmd, cmdFrameLen);
#endif
		}
#endif
		cmdFrameLen = sizeof(LogProtoHeader) + (sizeof(int) * 5);
#ifdef SUPPORT_PHY_DIAG_DRV
		Bcm_DiagProcessCommandFrame(&diagCmd, cmdFrameLen);
#else
		xdslCtl_DiagProcessCommandFrame(0, (void *)&diagCmd, cmdFrameLen);
#endif
	}

	return *pSock;
}

static void DiagProcessCommands(int isTcp)
{
	struct sockaddr		srvIpAddr;
	int			res;
	CmdBufStruct		diagCmd;
	int		byteFlush, bJustConnected = 0, pAbortFlag = 0;
#ifndef SUPPORT_PHY_DIAG_DRV
	unsigned char			lineId;
#endif
	SOCKET *pSock = isTcp ? &diagSockTcp: &diagSock;

	while (1) {
		if (*pSock == -1) {
			*pSock = DiagConnect(isTcp);
			if (*pSock == -1)
				break;
			else
				bJustConnected = 1;
			diagSockIsTcp = isTcp;
		}
		if(isTcp) {
			res = LogRecvUntilBufFilled(*pSock, (void *)&diagCmd.prefixLen, PREFIX_LEN_STRUCT_SIZE, 0, &pAbortFlag);
			if (res == LOG_TCP_EOF) {
				closesocket(*pSock);
				*pSock = (SOCKET)-1;
				continue;
			}
			if((0 == res) || LOG_SOCKET_ERROR(res)) {
				if(0 == res)
					break;
				else {
					fprintf(stderr,"FATAL: %s LogRecvUntilBufFilled failed getting prefixLen, error_code %d\n", __FUNCTION__, LOG_SOCKET_ERRCODE());
					closesocket(*pSock);
					*pSock = (SOCKET)-1;
					continue;
				}
			}
			if (res < PREFIX_LEN_STRUCT_SIZE) {
				res = LogRecvUntilBufFilled(*pSock, (char *)&diagCmd.prefixLen+res, PREFIX_LEN_STRUCT_SIZE-res, 10, &pAbortFlag);
				if (res == LOG_TCP_EOF) {
					closesocket(*pSock);
					*pSock = (SOCKET)-1;
					continue;
				}
				if(LOG_SOCKET_ERROR(res) || (res != PREFIX_LEN_STRUCT_SIZE)) {
					if(LOG_SOCKET_ERROR(res)) {
						fprintf(stderr,"FATAL: %s LogRecvUntilBufFilled failed getting prefixLen, error_code %d\n", __FUNCTION__, LOG_SOCKET_ERRCODE());
						closesocket(*pSock);
						*pSock = (SOCKET)-1;
					}
					else {
						// coverity[overrun-buffer-arg] we intentionally read data into diagHdr and then into the next field cmdData
						byteFlush = LogRecvUntilBufFilled(*pSock, (char *)&diagCmd.diagHdr, LOG_MAX_BUF_SIZE, 0, &pAbortFlag);
						fprintf(stderr,"WARNING: %s LogRecvUntilBufFilled received invalid prefixLen, received %d byte, flushed %d bytes\n",
							__FUNCTION__, res, byteFlush);
					}
					continue;
				}
			}
			/* Validate the prefixLen packet before retrieving the complete diagFrame */
			if( ((uint16_t)-1 != (diagCmd.prefixLen.len + diagCmd.prefixLen.lenComplement)) || (diagCmd.prefixLen.len > LOG_MAX_BUF_SIZE) ) {
				/* Invalid prefix length, flush the received data */
				// coverity[overrun-buffer-arg] we intentionally read data into diagHdr and then into the next field cmdData
				byteFlush = LogRecvUntilBufFilled(*pSock, (char *)&diagCmd.diagHdr, LOG_MAX_BUF_SIZE, 0, &pAbortFlag);
				fprintf(stderr,"WARNING: %s LogRecvUntilBufFilled failed prefixLen check: len=0x%04x, ~len=0x%04x, flushed %d bytes\n",
					__FUNCTION__, diagCmd.prefixLen.len, diagCmd.prefixLen.lenComplement, byteFlush);
				continue;
			}
			// coverity[overrun-buffer-arg] we intentionally read data into diagHdr and then into the next field cmdData
			res = LogRecvUntilBufFilled(*pSock, (char *)&diagCmd.diagHdr, (int)diagCmd.prefixLen.len, 50, &pAbortFlag);
			if (res == LOG_TCP_EOF) {
				closesocket(*pSock);
				*pSock = (SOCKET)-1;
				continue;
			}
			if((res != (int)diagCmd.prefixLen.len) && !LOG_SOCKET_ERROR(res)) {
				// coverity[overrun-buffer-arg] we intentionally read data into diagHdr and then into the next field cmdData
				byteFlush = LogRecvUntilBufFilled(*pSock, (char *)&diagCmd.diagHdr, LOG_MAX_BUF_SIZE, 0, &pAbortFlag);
				fprintf(stderr,"WARNING: %s: LogRecvUntilBufFilled failed to get a complete diagFrame: rcvLen=%d, expectLen=%d, flushed %d bytes\n",
					__FUNCTION__, res, diagCmd.prefixLen.len, byteFlush);
				continue;
			}
		}
		else {
			// coverity[overrun-buffer-arg] we intentionally read data into diagHdr and then into the next field cmdData
			res = LogRecvWithTimeout(*pSock, (char *)&diagCmd.diagHdr, LOG_MAX_BUF_SIZE, &srvIpAddr, 0, 0);
		}
		
		if (LOG_SOCKET_ERROR(res)) {
			closesocket(*pSock);
			*pSock = -1;
			if(!isTcp)
				diagLibSock = -1;
			continue;
		}

		if (res == 0)	/* timeout */
			break;

#if 0
		printf ("DiagCmd received: len=%d, protoid=%c%c, cmd=%d\n", res,
			diagCmd.diagHdr.logProtoId[0], diagCmd.diagHdr.logProtoId[1], diagCmd.diagHdr.logCommmand);
#endif
		if ((res < (int)sizeof(LogProtoHeader)) || ((diagCmd.diagHdr.logPartyId & DIAG_PARTY_ID_MASK) != LOG_PARTY_SERVER) ||
			(*(short *)diagCmd.diagHdr.logProtoId != *(short *)LOG_PROTO_ID))
			continue;
		
		if (LOG_CMD_CONNECT != diagCmd.diagHdr.logCommmand) {
			if(LOG_CMD_DISCONNECT != diagCmd.diagHdr.logCommmand)
				*(short *)diagCmd.diagHdr.logProtoId = isTcp ? 0: (short)htonl(*(int *)&srvIpAddr.sa_data[2]);
			else
				*((int *)diagCmd.cmdData) = isTcp ? 0: *((int *)&srvIpAddr.sa_data[2]);
#ifdef SUPPORT_PHY_DIAG_DRV
			Bcm_DiagProcessCommandFrame((DiagProtoFrame *)&diagCmd.diagHdr, res);
#else
			lineId = (diagCmd.diagHdr.logPartyId & DIAG_PARTY_LINEID_MASK) >> DIAG_PARTY_LINEID_SHIFT;
			xdslCtl_DiagProcessCommandFrame(lineId, (void *)&diagCmd.diagHdr, res);
#endif
			if(isTcp && (LOG_CMD_DISCONNECT == diagCmd.diagHdr.logCommmand)) {
				closesocket(*pSock);
				*pSock = (SOCKET)-1;
				break;
			}
		}
		else {
			if (!bJustConnected)
				*pSock = -1;
		}
	}
}

static volatile int first_gdb_connect = 1;
static volatile int client_id = 0;
static volatile int core_num = 0;

/***************************************************************************
 * Function Name: GdbConnect
 * Description  : Tries to connect to GDB via sockets
 * Returns      : socket handle if successsful or -1 if error
 ***************************************************************************/
static int GdbConnect(DiagProtoFrame *diagCmd __attribute__((unused)), int bTcp)
{
	int	port;
	SOCKET *ptrSock, *ptrConnSocket;
	
	if (bTcp) {
		ptrSock = &gdbTcpLibSock;
		ptrConnSocket = &gdbSockTcp;
		port = GDB_PORT_TCP;
	}
	else {
		ptrSock = &gdbLibSock;
		ptrConnSocket = &gdbSock;
		port = GDB_PORT;
	}
	
	*ptrConnSocket = LogClientInit(ptrSock, port, &gdbSrcAddr, &gdbSrcAddrLen, &gdbDataMap, 0, bTcp);
	return *ptrConnSocket;
}

static void GdbClientSelect(DiagProtoFrame *diagCmd, int bTcp, int client_id, int core_num)
{
	int	port;
	int	*pData;
	DiagProtoFrame *pDiagCmd;
	int	cmdFrameLen;

	gdbSockIsTcp = bTcp;
		
	if (gdbDataMap & DIAG_DATA_LOG_TIME) {
		gdbLogTime = ((gdbDataMap >> 8) & 0xFF00) | (gdbDataMap >> 24);
		gdbDataMap &= (~DIAG_DATA_LOG_TIME & 0xFF);
	}
	else
		gdbLogTime = MAX_LOG_TIME;
		
	diagCmd->diagHdr.logCommmand = LOG_CMD_CONNECT;
	diagCmd->diagHdr.logPartyId = (client_id << DIAG_PARTY_TYPE_SHIFT) |
		(core_num << DIAG_PARTY_LINEID_SHIFT);
	pData = (int *)diagCmd->diagData;
	pData[0] = gdbDataMap;
	port = ntohs(((struct sockaddr_in *) &gdbSrcAddr)->sin_port);
	pData[0] |= (port << 16);
	pData[0] |= DIAG_DATA_GDB_ID;
	pData[1] = gdbLogTime;
	pData[2] = *((int *)&gdbSrcAddr.sa_data[2]);
	pData[3] = DiagGetDefaultGateway(*((int *)&gdbSrcAddr.sa_data[2]));
	pData[4] = bTcp ? 1: 0;	// Indicate skb reroute for TCP connection
#ifdef LOG_CMD_DIAG_CONNECT_INFO
	pDiagCmd = (DiagProtoFrame *)&pData[5];
	memset((void *)pDiagCmd->diagData, 0, sizeof(DiagConnectInfo));
	if(DiagGetConnectInfo(pData[2], (DiagConnectInfo *)pDiagCmd->diagData) ||
	   ((0 != pData[3]) && DiagGetConnectInfo(pData[3], (DiagConnectInfo *)pDiagCmd->diagData))) {
		LogProtoHeader *diaghdr = &(pDiagCmd->diagHdr);
		diaghdr->logCommmand = LOG_CMD_DIAG_CONNECT_INFO;
		diaghdr->logPartyId = (client_id << DIAG_PARTY_TYPE_SHIFT) |
			(core_num << DIAG_PARTY_LINEID_SHIFT);
		*(short *)diaghdr->logProtoId = 0;
		cmdFrameLen = sizeof(LogProtoHeader) + sizeof(DiagConnectInfo);
#ifdef SUPPORT_PHY_DIAG_DRV
		Bcm_DiagProcessCommandFrame(pDiagCmd, cmdFrameLen);
#else
		xdslCtl_DiagProcessCommandFrame(0, (void *)pDiagCmd, cmdFrameLen);
#endif
	} else {
		printf("%s: DiagGetConnectInfo returned FALSE\n",__FUNCTION__);
		fflush(stdout);
	}
#endif
	cmdFrameLen = sizeof(LogProtoHeader) + (sizeof(int) * 5);
#ifdef SUPPORT_PHY_DIAG_DRV
	Bcm_DiagProcessCommandFrame(diagCmd, cmdFrameLen);
#else
	xdslCtl_DiagProcessCommandFrame(0, (void *)diagCmd, cmdFrameLen);
#endif
}     

static void GdbProcessCommands(int bTcp)
{
	static int			gdbDetaching = 0;
	static int			gdbKilling = 0;
	struct sockaddr		srvIpAddr;
	int					res;
	DiagProtoFrame		gdbCmd;
	int			bJustConnected = 0;
	int                     justReconnected = 0;
	char                    gdbConnectPack[] = "$qSupported#37";
	char                    gdbKillPack[] = "$k#6b";
	char                    gdbDetachPack[] = "$D#44";
	/* char                    gdbAttachPack[] = "$a#61"; */
	char                    gdbClientPack[] = "$j";
	SOCKET *ptrConnSocket = bTcp?&gdbSockTcp:&gdbSock;
    
	while (1) {
		if (*ptrConnSocket == -1) {
			*ptrConnSocket = GdbConnect(&gdbCmd, bTcp);
			if (*ptrConnSocket == -1)
				break;
			else
				bJustConnected = 1;
		} else if (gdbKilling || (bTcp && gdbDetaching)) {
			printf("*** GDB socket killed\n");
			gdbKilling = 0;
			if (bTcp) {
				if (*ptrConnSocket != -1)
					closesocket(*ptrConnSocket);
				gdbDetaching = 0;
			}
			*ptrConnSocket = -1;
			first_gdb_connect = 1;
			continue;
		}

		res = LogRecvWithTimeout(*ptrConnSocket, (void *)&gdbCmd.diagData[0], sizeof(gdbCmd.diagData), &srvIpAddr, 0, bTcp);
		if (bTcp && (res == LOG_TCP_EOF)) {
			if (*ptrConnSocket != -1) {
				closesocket(*ptrConnSocket);
				*ptrConnSocket = -1;
			}
			first_gdb_connect = 1;
			continue;
		}
		if (LOG_SOCKET_ERROR(res)) {
			if (bTcp ) {
				if (gdbTcpLibSock!=-1) {
					closesocket(gdbTcpLibSock);
					gdbTcpLibSock = -1;
				}
				if (*ptrConnSocket!=-1)
					closesocket(*ptrConnSocket);
			}
			else {
				gdbLibSock = -1;
			}
			*ptrConnSocket = -1;
			first_gdb_connect = 1;
			continue;
		}

		if (res == 0)	/* timeout */
			break;

		//printf("***GdbProcessCommands::GdbCmd=%s connSock=%d bJustConnected=%d first_gdb_connect=%d\n", (char *)&gdbCmd.diagData, *ptrConnSocket, bJustConnected, first_gdb_connect);
		if (first_gdb_connect) {
			if (!strncmp((char *)&gdbCmd.diagData, gdbClientPack, 2)) {
				char *gdb_packet = (char *)&gdbCmd.diagData;
				client_id = *(gdb_packet+2) - '0';
				core_num = *(gdb_packet+3) - '0';
				//printf("***%s:client_id=%d core_num=%d\n", __FUNCTION__,client_id, core_num);
				first_gdb_connect = 0;
				GdbClientSelect(&gdbCmd, bTcp, client_id, core_num);
			}
			else
				continue;
		}
		if ((!strncmp((char *)&gdbCmd.diagData, gdbConnectPack, sizeof(gdbConnectPack)-1)
			 /*|| !strncmp((char *)&gdbCmd.diagData, gdbAttachPack, sizeof(gdbAttachPack)-1)*/) 
			&& bJustConnected == 0 && justReconnected == 0) {
			printf("*** GDB socket reconnected\n");
			justReconnected = 1;
			if (bTcp && (*ptrConnSocket!=-1))
				closesocket(*ptrConnSocket);
			*ptrConnSocket = -1;
			first_gdb_connect = 1;
		}
		else /*if (bJustConnected == 0)*/ {
			if ((gdbDetaching != 0)) {
				if (bTcp                       || 
					( (bTcp == 0)      && ('+' == *(char *)&gdbCmd.diagData))) {
					gdbDetaching = 0;
					printf("*** GDB socket disconnected \n");
					if (bTcp && (*ptrConnSocket!=-1))
						closesocket(*ptrConnSocket);
					*ptrConnSocket = -1;
					first_gdb_connect = 1;
					break;
				} 
			}
			gdbCmd.diagHdr.logCommmand = LOG_CMD_GDB;
			gdbCmd.diagHdr.logProtoId[0]= 0;
			gdbCmd.diagHdr.logProtoId[1]= 0;
			gdbCmd.diagHdr.logPartyId = (client_id << DIAG_PARTY_TYPE_SHIFT) |
				(core_num << DIAG_PARTY_LINEID_SHIFT);
			res += sizeof(LogProtoHeader);
#ifdef SUPPORT_PHY_DIAG_DRV
			Bcm_DiagProcessCommandFrame(&gdbCmd, res);
#else
			xdslCtl_DiagProcessCommandFrame(0, (void *)&gdbCmd, res);
#endif
#if 1
			if (!strncmp((char *)&gdbCmd.diagData, gdbDetachPack, sizeof(gdbDetachPack)-1)) {
				printf("*** GDB socket detaching \n");
				gdbDetaching = 1;
				break;
			}
			if (!strncmp((char *)&gdbCmd.diagData, gdbKillPack, sizeof(gdbKillPack)-1)) {
				printf("*** GDB socket killing\n");
				gdbKilling = 1;
				break;
			}
#endif
		}
	}
}

static void SkbProcessMessages()
{
	if (skbFd != -1) {
		int readret;
		while (0 < (readret = read(skbFd, (void*)&skbdata, sizeof(skbdata)))) {
			if(skbdata.frameLen == (readret - sizeof(PrefixLenStruct)))
				DiagdSendPendingSkbData();
			else
				fprintf(stderr, "%s -> Error: Invalid msgLen, readret=%d frameLen=%d\n",__FUNCTION__,readret, skbdata.frameLen);
			skbdata.frameLen = 0;
		}
	}
}

//***************************************************************************
// Function Name: BcmAdslCtl_GetGdbSocket
// Description  : Get GDB connection socket
// Returns      : none.
//***************************************************************************/
int  BcmAdslCtl_GetGdbSocket(void)
{
	return gdbLibSock;
}

//***************************************************************************
// Function Name: BcmAdslCtl_GetGdbTcpSocket
// Description  : Get GDB connection TCP socket
// Returns      : none.
//***************************************************************************/
int  BcmAdslCtl_GetGdbTcpSocket(void)
{
	return ((gdbTcpLibSock==-1)||(gdbSockTcp==-1))?gdbTcpLibSock:gdbSockTcp;
}

#ifdef SUPPORT_PHY_DIAG_DRV

//*****************************************************************************
// Function Name: BcmDiagCtl_GetSkbFd
// Description  : Get file descriptor for retrieving skb messages throuh procfs
// Returns      : none.
//*****************************************************************************/
#define DIAG_PROC_SKB_IFACE_NAME "diagSkbMsg"
static BcmRet bcmDiag_OpenProcIntf(int procMsgType, char *pIfName)
{
   int               fd;
   DIAGDRV_PROC_IF   Arg;
   BcmRet nRet = BCMRET_SUCCESS;
   
   Arg.bvStatus = BCMDIAG_STATUS_ERROR;
   fd = open(DIAG_DEV_NAME, O_RDWR);
   if( -1 == fd )
   {
      nRet = BCMRET_INTERNAL_ERROR;
   }
   else
   {
      Arg.procMsgType = procMsgType;
      Arg.ifName = pIfName;
      Arg.ifNameLen = strlen(pIfName);
      ioctl( fd, DIAGIOCTL_OPEN_PROCIF, &Arg );
      close(fd);
      if (Arg.bvStatus != BCMDIAG_STATUS_SUCCESS)
      {
         nRet = BCMRET_INTERNAL_ERROR;
      }
   }
   return( nRet );
}

int  BcmDiagCtl_GetSkbFd(void)
{
   if ( skbFd==-1 ) {
      static BcmRet ifret = BCMRET_INTERNAL_ERROR;
      if (ifret!=BCMRET_SUCCESS)
         ifret = bcmDiag_OpenProcIntf(BCM_DIAG_PROC_SKB_MSG, DIAG_PROC_SKB_IFACE_NAME);
      if (ifret==BCMRET_SUCCESS)
         skbFd = open("/proc/" DIAG_PROC_SKB_IFACE_NAME , O_RDONLY|O_NONBLOCK);
   }
   return skbFd;
}

#else

//***************************************************************************
// Function Name: BcmAdslCtl_GetSkbFd
// Description  : Get file descriptor for skb messages
// Returns      : none.
//***************************************************************************/
#define SKB_IFACE_PROC_NAME "xdslSkbMsg0"
int  BcmAdslCtl_GetSkbFd(void)
{
	if ( skbFd==-1 ) {
		static BcmRet ifret = BCMRET_INTERNAL_ERROR;
		if (ifret!=BCMRET_SUCCESS)
			ifret = xdslCtl_OpenEocIntf(0, BCM_XDSL_SKB_EOC_MSG, SKB_IFACE_PROC_NAME);
		if (ifret==BCMRET_SUCCESS)
			skbFd = open("/proc/" SKB_IFACE_PROC_NAME , O_RDONLY|O_NONBLOCK);
	}
	return skbFd;
}

#endif	// SUPPORT_PHY_DIAG_DRV

//***************************************************************************
// Function Name: BcmAdslCtl_ProcessGdbFrames
// Description  : Processes received frames from GDB
// Returns      : none.
//***************************************************************************/
void BcmAdslCtl_ProcessGdbFrames(void)
{
	GdbProcessCommands(0);
}

//***************************************************************************
// Function Name: BcmAdslCtl_ProcessGdbTcpFrames
// Description  : Processes received frames from GDB
// Returns      : none.
//***************************************************************************/
void BcmAdslCtl_ProcessGdbTcpFrames(void)
{
	GdbProcessCommands(1);
}

//***************************************************************************
// Function Name: BcmAdslCtl_ProcessSkbFrames
// Description  : Processes skb frames from the driver
// Returns      : none.
//***************************************************************************/
void BcmAdslCtl_ProcessSkbFrames(void)
{
	SkbProcessMessages();
}

int BcmDiagGetTcpSocket(void)
{
	return ((-1 != diagSockTcp) ? diagSockTcp: diagLibSockTcp);
}

//***************************************************************************
// Function Name: BcmAdslCtl_GetDiagsSocket
// Description  : Get DslDiags connection socket
// Returns      : none.
//***************************************************************************/
int  BcmAdslCtl_GetDiagsSocket(void)
{
	return diagLibSock;
}

//***************************************************************************
// Function Name: BcmAdslCtl_ProcessDiagsFrames
// Description  : Processes received frames from DslDiags
// Returns      : none.
//***************************************************************************/
void BcmAdslCtl_ProcessDiagsFrames(int isTcp)
{
	DiagProcessCommands(isTcp);
}

#ifndef SUPPORT_PHY_DIAG_DRV
//***************************************************************************
// Function Name: BcmAdslCtl_DiagdGetPendingSkbData
// Description  : Read any pending data from diagd's pending skb
// Returns      : none.
//***************************************************************************/
int BcmAdslCtl_DiagdGetPendingSkbData(void)
{
	return DiagdGetPendingSkbData();
}
#endif

int BcmAdslCtl_DiagdSendPendingSkbData(void)
{
	return DiagdSendPendingSkbData();
}

#endif /* defined(SUPPORT_DSL) || defined(SUPPORT_PHY_DIAG_DRV) */
