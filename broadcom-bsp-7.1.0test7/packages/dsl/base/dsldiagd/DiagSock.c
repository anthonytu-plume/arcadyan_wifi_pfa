/***********************************************************************
 *
 *  Copyright (c) 2007  Broadcom Corporation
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

/*******************************************************************
 * LogSock.c
 *
 *	Description:
 *		Client/Server common functions for DSL LOG file support
 *
 * $Revision: 1.16 $
 *
 * $Id: DiagSock.c,v 1.16 2004/04/16 22:48:22 ilyas Exp $
 *
 * $Log: DiagSock.c,v $
 * Revision 1.16  2004/04/16 22:48:22  ilyas
 * Made compile in Linux
 *
 * Revision 1.15  2004/04/16 22:29:05  ilyas
 * Made proxy service work on board
 *
 * Revision 1.14  2004/04/14 18:37:31  ilyas
 * Makde compile for Linux and VxWorks
 *
 * Revision 1.13  2003/10/07 05:06:34  ilyas
 * Added support for Win32 overlapped IO.
 * Fixed connection resumption on board reset
 *
 * Revision 1.12  2003/09/03 19:45:11  ilyas
 * To refuse connection with older protocol versions
 *
 * Revision 1.11  2003/09/02 23:37:20  ilyas
 * To make work with modified client version for TMM
 *
 * Revision 1.10  2003/08/14 22:04:04  ilyas
 * Added support for proxy over TCP socket
 *
 * Revision 1.9  2003/08/07 23:49:20  ilyas
 * Implemented DslDiags proxy for remote debugging
 *
 * Revision 1.8  2003/05/21 19:26:14  ilyas
 * Removed unused #includes. Check return code from WSAStartup (for WinCE)
 *
 * Revision 1.7  2002/07/15 22:06:45  ilyas
 * Improved Diag connection establishement by re-sending connect packet if
 * the message of incorrect size was received
 *
 * Revision 1.6  2002/07/03 22:29:43  ilyas
 * Added test commands, parsing of command arguments and gracefull terination
 *
 * Revision 1.5  2002/04/02 22:56:39  ilyas
 * Support DIAG connection at any time; BERT commands
 *
 * Revision 1.4  2002/02/27 21:09:47  ilyas
 * Implemented timeout for ClientInit
 *
 * Revision 1.3  2002/02/08 04:51:00  ilyas
 * Added features to support LOG file recording over sockets
 *
 * Revision 1.2  2002/01/22 00:00:02  ilyas
 * Added support for Eye and log data
 *
 * Revision 1.1  2002/01/18 03:28:14  ilyas
 * Added socket support to get data out from DSL
 *
 ******************************************************************/

//#define DBG_PRINTF_ENABLED

#if !defined(TARG_OS_RTEMS)
#include "DiagSock.h"
#include <stdio.h>
#include <unistd.h>
#else
#include <stdio.h>
#include <unistd.h>
#include "DiagSock.h"
#endif
#include "bcm_boardctl.h"

#include <netinet/tcp.h> // TCP_NODELAY

#ifndef FALSE
#define	FALSE	0
#endif

#ifndef TRUE
#define	TRUE	1
#endif

int LogRecvUntilBufFilled(SOCKET s, char* bufp, int count, int msTimeout, int *pAbort)
{
	int				res, flags = 0;
	fd_set			readfds, exceptfds;
	struct timeval		tv_timeout;

	tv_timeout.tv_sec = msTimeout/1000;
	tv_timeout.tv_usec = (msTimeout%1000)*1000;
	FD_ZERO(&readfds);
	FD_ZERO(&exceptfds);
	FD_SET(s, &readfds);
	FD_SET(s, &exceptfds);
	
	res = select(s+1, &readfds, NULL, &exceptfds, &tv_timeout);
	if (LOG_SOCKET_ERROR(res)) {
		DbgPrintf (("LogRecvUntilBufFilled: select failed. Error = %d\n", LOG_SOCKET_ERRCODE() ));
		return res;
	}
	
	if (res == 0)
		return 0;	/* timeout */

	res = recv(s, bufp, count, flags);
	if (res == 0)
		return LOG_TCP_EOF;

	if((res < count) && (0 != msTimeout)) {
		int readCnt=res;

		while(readCnt < count) {
			if(readCnt) {
				FD_ZERO(&readfds);
				FD_ZERO(&exceptfds);
				FD_SET(s, &readfds);
				FD_SET(s, &exceptfds);
				res =  select(s+1, &readfds, NULL, &exceptfds, &tv_timeout);
				if (LOG_SOCKET_ERROR(res))
					return -1;
				if ((res == 0) || (TRUE == *pAbort))
					return 0;
			}
			res = recv(s, bufp+readCnt, count -readCnt, flags);
			if (LOG_SOCKET_ERROR(res))
				return -1;
			if (res == 0)
				return LOG_TCP_EOF;
			readCnt += res;
		}
		res = readCnt;
	}

	return res;
}

static int lRecvWithTimeout(SOCKET s, void* bufp, int count, struct sockaddr *pSndAddr, int msTimeout, int bTcp, int flags)
{
	struct sockaddr		sndAddr;
	int					sndAddrLen, res;
	fd_set				readfds, exceptfds;
	struct timeval		tv_timeout;

	tv_timeout.tv_sec	= msTimeout/1000;
	tv_timeout.tv_usec	= (msTimeout%1000)*1000;

	FD_ZERO(&readfds);
	FD_ZERO(&exceptfds);
	FD_SET(s, &readfds);
	FD_SET(s, &exceptfds);

	res =  select(s+1, &readfds, NULL, &exceptfds, &tv_timeout);
	if (LOG_SOCKET_ERROR(res)) {
		DbgPrintf (("select failed. Error = %d\n", LOG_SOCKET_ERRCODE() ));
		return -1;
	}
	if (res == 0)
		return 0;	/* timeout */

	if (bTcp) {
		res = recvfrom(s, bufp, count, flags, NULL, NULL);
	}
	else {
		if (NULL == pSndAddr)
			pSndAddr = &sndAddr;
		sndAddrLen = sizeof(sndAddr);
		res = recvfrom(s, bufp, count, flags, pSndAddr, (socklen_t *)&sndAddrLen);
	}

	if (LOG_SOCKET_ERROR(res)) {
		res = LOG_SOCKET_ERRCODE();
#ifdef _MSC_VER
		if (WSAEMSGSIZE == res)
			return 0;
		if (WSAECONNRESET == res) {
			Sleep(msTimeout);
			return 0;
		}

		DbgPrintf (("Can't read from socket. Error = %d\n", res));
#endif
		return -1;
	}

	if (bTcp && res == 0)
		return LOG_TCP_EOF;

	return res;
}

int LogRecvWithTimeout(SOCKET s, void* bufp, int count, struct sockaddr *pSndAddr, int msTimeout, int bTcp)
{
	return lRecvWithTimeout(s, bufp, count, pSndAddr, msTimeout, bTcp, 0);
}

int LogListen(SOCKET s, struct sockaddr *pSndAddr, int msTimeout)
{
	struct sockaddr		sndAddr;
	int					sndAddrLen, res;
	fd_set				readfds, exceptfds;
	struct timeval		tv_timeout;

	do {
		res = listen(s, 1);
		if (LOG_SOCKET_ERROR(res)) {
			res = LOG_SOCKET_ERRCODE();
#ifdef _MSC_VER
			if (WSAEMSGSIZE == res)
				return 0;
			if (WSAECONNRESET == res)
				continue;

			DbgPrintf (("Can't listen on socket. Error = %d\n", res));
#endif
			return -1;
		}
		tv_timeout.tv_sec	= msTimeout/1000;
		tv_timeout.tv_usec	= (msTimeout%1000)*1000;

		FD_ZERO(&readfds);
		FD_ZERO(&exceptfds);
		FD_SET(s, &readfds);
		FD_SET(s, &exceptfds);

		res =  select(s+1, &readfds, NULL, &exceptfds, &tv_timeout);
		if (LOG_SOCKET_ERROR(res)) {
			DbgPrintf (("select failed. Error = %d\n", LOG_SOCKET_ERRCODE() ));
			return -1;
		}
#if 1 || defined(_MSC_VER)
		if (res == 0)
			return 0;	/* timeout */
#endif
		if (NULL == pSndAddr)
			pSndAddr = &sndAddr;
		sndAddrLen = sizeof(sndAddr);
		res = accept(s, pSndAddr, (socklen_t *)&sndAddrLen);
		if (LOG_SOCKET_ERROR(res)) {
			int err = LOG_SOCKET_ERRCODE();
			DbgPrintf (("accept failed. Error = %d\n", err ));

			// if LogListen returns -1, LogClientInit would close everything
			// but if we return 0, it would treat it as a timeout (i.e. it won't be closing sockets)
			// so, in case when we use non-blocking TCP connection, we want just that
			if ( (err == EAGAIN) || (err == EWOULDBLOCK) ) // expecting the fact that the TCP sockets we use are non-blocking
				return 0;
			return -1;
		}
#ifdef _MSC_VER
		closesocket (s);
#endif
	} while (0);

	{
		int flags, flagsLen, ret;
#if 0
		flags =1;
		tmp = setsockopt(res, IPPROTO_TCP, TCP_NODELAY, (void*)&flags, sizeof(flags) );
		if(LOG_SOCKET_ERROR(tmp)) {
			DbgPrintf(("Warning: failed to set TCP_NODELAY\n"));
		}
#endif
		flags =0;
		flagsLen = 4;
		ret = getsockopt(res, IPPROTO_TCP, TCP_NODELAY, (void*)&flags, (socklen_t*)&flagsLen);
		if (LOG_SOCKET_ERROR(ret)) {
			DbgPrintf (("getsockopt failed. Error = %d\n", LOG_SOCKET_ERRCODE()));
		}
		else if(!flags)
			fprintf(stderr,"Warning: tcp socket(accept) TCP_NODELAY not set\n");
	}
	
	return res;
}

int LogConnect(SOCKET s, struct sockaddr *remAddr, int *pAbortFlag)
{
	int		addrLen, res;

	addrLen = sizeof(*remAddr);
	do {
		res = connect(s, remAddr, addrLen);
		if (LOG_SOCKET_ERROR(res)) {
			res = LOG_SOCKET_ERRCODE();
			if ((LOG_SOCKET_TIMEDOUT != res) && (LOG_SOCKET_CON_REFUSED != res)) {
				DbgPrintf (("Can't connect to socket. Error = %d\n", res ));
				return -1;
			}
			if (*pAbortFlag)
				return -1;
		}
	} while (0 != res);

	return s;
}

typedef struct _LogProtoHeaderExt {
	unsigned char	logProtoId[2];
	unsigned char	logPartyId;
	unsigned char	logCommmand;
	unsigned int	data32;
#if defined(CONFIG_BCM963146) || defined(CONFIG_BCM96813) || defined(CONFIG_BCM968375)
	unsigned int	chipId;
	unsigned char	diagClientLE;
#endif
} LogProtoHeaderExt;

SOCKET LogClientInit(
	SOCKET			*pSock, 
	int				port, 
	struct sockaddr *srvIpAddr, 
	int				*srvIpAddrLen, 
	int				*pDiagData, 
	int				toMs, 
	int				bTcp)
{
	struct sockaddr_in	saLocal;
	LogProtoHeaderExt	logHeader;
	char				gdbBuff[1400];
	int					res, bufSize, resLen;
	int					isGdbPort = ( (port == GDB_PORT) || (port == GDB_PORT_TCP) );
	SOCKET				connSocket = -1;

	if (-1 == *pSock) {
		if (LOG_SOCKET_INIT() != 0) {
			DbgPrintf (("%s: Can't initialize socket library\n", __FUNCTION__));
			return -1;
		}

		*pSock = socket(AF_INET, bTcp ? (SOCK_STREAM|O_NONBLOCK) : SOCK_DGRAM, 0);
		if (LOG_SOCKET_INVALID(*pSock)) {
			res = LOG_SOCKET_ERRCODE();
			DbgPrintf (("%s: Can't open socket. Error = %d\n", __FUNCTION__, res));
			return -1;
		}

		saLocal.sin_family = AF_INET;
		saLocal.sin_port   = htons(port);
		saLocal.sin_addr.s_addr = 0;

		res = bind (*pSock, (struct sockaddr *) &saLocal, sizeof(saLocal));
		if (LOG_SOCKET_ERROR(res)) {
			res = LOG_SOCKET_ERRCODE();
			DbgPrintf (("%s: Can't bind to socket. Error = %d\n", __FUNCTION__, res));
			closesocket (*pSock);
			*pSock = -1;
			return -1;
		}

		if (bTcp) {
			int flags, tmp;
			flags =1;
			tmp = setsockopt(*pSock, IPPROTO_TCP, TCP_NODELAY, (void*)&flags, sizeof(flags) );
			if(LOG_SOCKET_ERROR(tmp))
				fprintf(stderr,"%s: Failed to set TCP_NODELAY. Error = %d\n", __FUNCTION__, LOG_SOCKET_ERRCODE());
			flags =0;
			tmp = 4;
			res = getsockopt(*pSock, IPPROTO_TCP, TCP_NODELAY, (void* )&flags, (socklen_t*)&tmp);
			if (LOG_SOCKET_ERROR(res))
				fprintf(stderr,"%s: getsockopt( TCP_NODELAY) failed. Error = %d\n", __FUNCTION__, LOG_SOCKET_ERRCODE());
			else if(!flags)
				fprintf(stderr,"%s: Warning: tcp socket(listen) TCP_NODELAY is not set\n", __FUNCTION__);
			
		}
		else {
			bufSize = LOG_MAX_BUF_SIZE;
			res = setsockopt(*pSock, SOL_SOCKET, SO_SNDBUF, (char *)&bufSize, sizeof(bufSize));
			if (LOG_SOCKET_ERROR(res)) {
				DbgPrintf (("%s: Can't set buffer size. Error = %d\n", __FUNCTION__));
				closesocket (*pSock);
				*pSock = -1;
				return -1;
			}
#if 1 && defined(IPPROTO_UDP) && defined(UDP_NOCHECKSUM)
			bufSize = 0;
			setsockopt(*pSock, IPPROTO_UDP, UDP_NOCHECKSUM, (char *)&bufSize, sizeof(bufSize));
#endif
		}
	}

	/* Note: for TCP, listening and connection sockets are different */
	if (-1 != *pSock) {
		if (bTcp) {
			res = LogListen(*pSock, srvIpAddr, toMs);
			if (LOG_SOCKET_ERROR(res)) {
				DbgPrintf (("%s: LogListen failed. Error = %d\n", __FUNCTION__, LOG_SOCKET_ERRCODE()));
				closesocket (*pSock);
				*pSock = -1;
				return -1;
			}
			
			if (res == 0) {
				//DbgPrintf (("%s: LogListen() timeout\n", __FUNCTION__));
#ifdef _MSC_VER
				closesocket (*pSock);
				*pSock = -1;
#endif
				return -1;
			}
			
#ifdef _MSC_VER
			*pSock = res;
#endif
			connSocket = res;
		}
		else {
			connSocket = *pSock;
		}
	}

	/* get packet from LOG server */

	*srvIpAddrLen = sizeof(*srvIpAddr);

	if ( isGdbPort )
		res = lRecvWithTimeout(connSocket, (char *) &gdbBuff, sizeof(gdbBuff), srvIpAddr, toMs, bTcp, MSG_PEEK);
	else
		res = LogRecvWithTimeout(connSocket, (char *) &logHeader, sizeof(LogProtoHeader), srvIpAddr, ((0==toMs) && bTcp) ? 50: toMs, bTcp);

	if (LOG_SOCKET_ERROR(res)) {
		DbgPrintf (("%s: LogRecvWithTimeout() Error = %d\n", __FUNCTION__, LOG_SOCKET_ERRCODE()));
		closesocket (connSocket);
		if(!bTcp)
			*pSock = -1;
		return -1;
	}

	/* leave the socket open (if timeout or invalid message) */

	if (res == 0) {
		//DbgPrintf (("%s: LogRecvWithTimeout() timeout\n", __FUNCTION__));
#ifdef _MSC_VER
		closesocket (*pSock);
		*pSock = -1;
		return -1;
#else
		if (!bTcp)
			connSocket = -1;
		return connSocket;
#endif
	}

	if (!isGdbPort) {
		if ((res < (int)sizeof(LogProtoHeader)) || ((logHeader.logPartyId & DIAG_PARTY_ID_MASK_EX) != LOG_PARTY_SERVER_EX) ||
			(*(short *)logHeader.logProtoId != *(short *)LOG_PROTO_ID) || (logHeader.logCommmand != LOG_CMD_CONNECT)) {
			DbgPrintf (("%s: Invalid message received\n", __FUNCTION__));
			closesocket(connSocket);
			if (!bTcp)
				*pSock = -1;
			return -1;
		}
		*pDiagData = logHeader.logPartyId & (DIAG_DATA_MASK | DIAG_LOCK_SESSION);
		if (*pDiagData & DIAG_DATA_LOG_TIME)
			*pDiagData |= (*(short *)logHeader.logProtoId) << 16;

		DbgPrintf (("%s: Connected to LOG server\n", __FUNCTION__));
		logHeader.logPartyId = 0x40 | LOG_PARTY_CLIENT;

		resLen = sizeof(logHeader);
		logHeader.data32 = 0x11223344;
#if defined(CONFIG_BCM963146) || defined(CONFIG_BCM96813) || defined(CONFIG_BCM968375)
		logHeader.chipId = (unsigned int)-1;
		devCtl_getChipId(&logHeader.chipId);
		logHeader.diagClientLE = 1;
		printf("*** chipId=0x%X ***\n", logHeader.chipId);
#endif
		if (bTcp)
			res = sendto(connSocket, (char *)&logHeader, resLen, 0, NULL, 0);
		else
			res = sendto(*pSock, (char *)&logHeader, resLen, 0, srvIpAddr, *srvIpAddrLen);

		if (LOG_SOCKET_ERROR(res)) {
			DbgPrintf (("Can't write to socket. Error = %d\n", LOG_SOCKET_ERRCODE() ));
			closesocket(connSocket);
			if (!bTcp)
				*pSock = -1;
			return -1;
		}
		if (res < resLen) {
			DbgPrintf (("Too few bytes (%d) written\n", res));
			closesocket (connSocket);
			if (!bTcp)
				*pSock = -1;
			return -1;
		}
	}

#ifdef DBG_PRINTF_ENABLED
	/* some info */
	bufSize = 0;
	resLen = sizeof(bufSize);
	res = getsockopt(connSocket, SOL_SOCKET, SO_SNDBUF, (char *)&bufSize, (socklen_t *)&resLen);
	if (!LOG_SOCKET_ERROR(res))
		DbgPrintf (("%s: %s Socket xmt buffer size=%d\n", __FUNCTION__, bTcp ? "TCP": "UDP", bufSize));
	
	bufSize = 0;
	resLen = sizeof(bufSize);
	res = getsockopt(connSocket, SOL_SOCKET, SO_RCVBUF, (char *)&bufSize, (socklen_t *)&resLen);
	if (!LOG_SOCKET_ERROR(res))
		DbgPrintf (("%s: %s Socket rcv buffer size=%d\n", __FUNCTION__, bTcp ? "TCP": "UDP", bufSize));
#endif

	return connSocket;
}


static int diagSrvAbortInit = FALSE;

#ifdef _MSC_VER
SOCKET LogServerInit (
	unsigned long	ipAddr, 
	int				port, 
	int				portSearch,
	int				sendIntervalMs,
	int				toMs, 
	int				diagDataMap, 
	int				logTime,
	int				bTcp,
	int				rcvBufSize)
#else
SOCKET LogServerInit (
	unsigned long	ipAddr, 
	int				port __attribute__((unused)), 
	int				portSearch __attribute__((unused)),
	int				sendIntervalMs,
	int				toMs, 
	int				diagDataMap, 
	int				logTime,
	int				bTcp,
	int				rcvBufSize)
#endif
{
	SOCKET				fd;
	struct sockaddr_in	saLocal;
	struct sockaddr		clIpAddr;
	int					clIpAddrLen;
	LogProtoHeader		logHeaderRcv, logHeaderSnd;
	int					res, bufSize, resLen;
#ifdef _MSC_VER
	int					rcvPort = port;
#endif
   int dummy;

	diagSrvAbortInit = FALSE;
//   LOG_SOCKET_INIT();
	dummy = LOG_SOCKET_INIT(); /* to remove compiler warning */
	if (dummy) {
		DbgPrintf (("LOG_SOCKET_INIT() returns %d\n", dummy));
	}

#ifdef _MSC_VER
	fd = WSASocket(AF_INET, bTcp ? SOCK_STREAM : SOCK_DGRAM, 0, NULL, 0, WSA_FLAG_OVERLAPPED);
#else
	fd = socket(AF_INET, bTcp ? SOCK_STREAM : SOCK_DGRAM, 0);
#endif
	if (LOG_SOCKET_INVALID(fd)) {
		res = LOG_SOCKET_ERRCODE();
		DbgPrintf (("Can't open socket. Error = %d\n", res));
		return -1;
	}

	saLocal.sin_family = AF_INET;
	saLocal.sin_port   = htons(port);
	saLocal.sin_addr.s_addr = 0;

	do {
		res = bind (fd, (struct sockaddr *) &saLocal, sizeof(saLocal));
		if (LOG_SOCKET_ERROR(res)) {
			res = LOG_SOCKET_ERRCODE();

#ifdef _MSC_VER
			if ((WSAEADDRINUSE == res) && (portSearch != 0)) {
				rcvPort = portSearch++;
				saLocal.sin_port = htons(rcvPort);
				continue;
			}
#endif

			DbgPrintf (("Can't bind to socket. Error = %d\n", res));
			closesocket(fd);
			return -1;
		}

		bufSize = LOG_MAX_BUF_SIZE;
		res = setsockopt(fd, SOL_SOCKET, SO_SNDBUF, (char *)&bufSize, sizeof(bufSize));
		if (LOG_SOCKET_ERROR(res)) {
			DbgPrintf (("Can't set buffer size\n"));
			closesocket(fd);
			return -1;
		}
		break;
	} while (1);

#if 1
	/* some info */
	bufSize = 0;
	resLen  = sizeof(bufSize);
	res = getsockopt(fd, SOL_SOCKET, SO_SNDBUF, (char *)&bufSize, (socklen_t *)&resLen);
	if (!LOG_SOCKET_ERROR(res)) {
		DbgPrintf (("Socket xmt buffer size = %d\n", bufSize));
	}
	bufSize = 0;
	resLen  = sizeof(bufSize);
	res = getsockopt(fd, SOL_SOCKET, SO_RCVBUF, (char *)&bufSize, (socklen_t *)&resLen);
	if (!LOG_SOCKET_ERROR(res)) {
		DbgPrintf (("Socket rcv buffer size = %d\n", bufSize));
	}
	if (bufSize < rcvBufSize) {
		int resVal = 0;
		bufSize = rcvBufSize + 0x1000;
		do {
			bufSize -= 0x1000;
			res = setsockopt(fd, SOL_SOCKET, SO_RCVBUF, (char *)&bufSize, sizeof(bufSize));
			if (LOG_SOCKET_ERROR(res))
				continue;
			res = getsockopt(fd, SOL_SOCKET, SO_RCVBUF, (char *)&resVal, (socklen_t *)&resLen);
			if (LOG_SOCKET_ERROR(res))
				continue;
		} while (resVal != bufSize);
	}
#endif

	clIpAddrLen = sizeof(clIpAddr);
	clIpAddr.sa_family = AF_INET;
	((struct sockaddr_in *) &clIpAddr)->sin_addr.s_addr = ipAddr;
	((struct sockaddr_in *) &clIpAddr)->sin_port = htons(port);

	if (bTcp) {
		res = LogConnect(fd, &clIpAddr, &diagSrvAbortInit);
		if (LOG_SOCKET_ERROR(res)) {
			res = LOG_SOCKET_ERRCODE();
			DbgPrintf (("Can't connect to socket. Error = %d\n", res ));
			closesocket(fd);
			return -1;
		}
		fd = res;
	}
	else {
#if 1 && defined(IPPROTO_UDP) && defined(UDP_NOCHECKSUM)
		bufSize = 0;
		setsockopt(fd, IPPROTO_UDP, UDP_NOCHECKSUM, (char *)&bufSize, sizeof(bufSize));
#endif
	}

	/* send packets until we get response from LOG client */

	if ((logTime != 0) && (diagDataMap & DIAG_DATA_LOG)) {
		*(short *)logHeaderSnd.logProtoId = logTime & 0xFFFF;
		diagDataMap |= DIAG_DATA_LOG_TIME;
	}
	else
		*(short *)logHeaderSnd.logProtoId = *(short *) LOG_PROTO_ID;
	logHeaderSnd.logPartyId = DIAG_DATA_EX | LOG_PARTY_SERVER | diagDataMap;
	logHeaderSnd.logCommmand = (char)LOG_CMD_CONNECT;


	do {
		if (diagSrvAbortInit) {
			closesocket(fd);
			return -1;
		}

		if (bTcp)
			res = send(fd, (char *)&logHeaderSnd, sizeof(logHeaderSnd), 0);
		else
			res = sendto(fd, (char *)&logHeaderSnd, sizeof(logHeaderSnd), 0, &clIpAddr, clIpAddrLen);
		if (LOG_SOCKET_ERROR(res)) {
			DbgPrintf (("Can't write to socket. Error = %d\n", LOG_SOCKET_ERRCODE() ));
			closesocket(fd);
			return -1;
		}
		if (res < (int)sizeof(logHeaderSnd)) {
			DbgPrintf (("Too few bytes (%d) written\n", res));
			closesocket(fd);
			return -1;
		}

		res = LogRecvWithTimeout(fd, &logHeaderRcv, sizeof(logHeaderRcv), NULL, sendIntervalMs, bTcp);
		if (res < 0) {
			DbgPrintf (("LogRecvWithTimeout failed\n"));
			closesocket(fd);
			return -1;
		}

		if (toMs >= 0) {
			toMs -= sendIntervalMs;
			if (toMs <= 0) {
				DbgPrintf (("Timeout: toMs = %d\n", toMs));
				closesocket(fd);
				return -1;
			}
		}

		if (res == 0) 
			continue;

		if ((res < (int)sizeof(logHeaderRcv)) || ((logHeaderRcv.logPartyId & ~0x40) != LOG_PARTY_CLIENT) ||
			(*(short *)logHeaderRcv.logProtoId != *(short *) LOG_PROTO_ID) || (logHeaderRcv.logCommmand != LOG_CMD_CONNECT)) {
			DbgPrintf (("Invalid message received\n"));
			closesocket(fd);
			return -1;
		}
	} while (0 == res);

	DbgPrintf (("Connected to LOG client\n"));
	return fd;
}

void LogServerAbortInit (void)
{
	diagSrvAbortInit = TRUE;
}
