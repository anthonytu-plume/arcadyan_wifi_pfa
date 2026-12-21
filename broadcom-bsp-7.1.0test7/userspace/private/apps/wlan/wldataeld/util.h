/***********************************************************************
 *
 *  Copyright (c) 2020  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:standard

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

#ifndef __UTIL_H__
#define __UTIL_H__

#include "debug.h"
#include <string.h>
#include "os_defs.h"


/* #define RET_SUCCESS (1) */
#define RET_OK   (1)
#define RET_NOT_FOUND   (2)
#define RET_FAIL (0)

#ifndef MAC_LEN
#define MAC_LEN (6)       /* Byte count */
#endif

#ifndef MAC_STR_LEN
#define MAC_STR_LEN (17)  /* String xx:xx:xx:xx:xx:xx count */
#endif

#define MACBYTE_PER_CHARPTR(mac_byte) \
	(unsigned char *)&((mac_byte)[0]), \
	(unsigned char *)&((mac_byte)[1]), \
	(unsigned char *)&((mac_byte)[2]), \
	(unsigned char *)&((mac_byte)[3]), \
	(unsigned char *)&((mac_byte)[4]), \
	(unsigned char *)&((mac_byte)[5])


#define MACBYTE_PER_CHAR(mac_byte) \
	(unsigned char)((mac_byte)[0]), \
	(unsigned char)((mac_byte)[1]), \
	(unsigned char)((mac_byte)[2]), \
	(unsigned char)((mac_byte)[3]), \
	(unsigned char)((mac_byte)[4]), \
	(unsigned char)((mac_byte)[5])


#define TO_STR(X) #X
#define ENUM_TO_SPECFIC_STR(X, Y) [(X)] = (Y)
#define ENUM_TO_STR(X) ENUM_TO_SPECFIC_STR(X, TO_STR(X))

#undef MAX
#ifndef MAX
#define MAX(X, Y) (((X) >= (Y)) ? (X) : (Y))
#endif

#define SOCKET_TIMEOUT 60
#define INVALID_SOCKET	-1
#define MAX_READ_BUFFER	1448

int util_gettid(void);
int util_runcli(char *cli_cmd, void *outbuf, int outbuf_len);
void util_get_curr_timestamp(char* buf, int size);
int util_etoa(char *str, const unsigned char *n);
void util_close_socket(int *sockfd);
int util_connect_to_server(char *straddrs, unsigned int nport);
unsigned int util_socket_send_data(int sockfd, char *data, unsigned int len);
int util_socket_recv_data(int sockfd, char **data);

#endif /* __UTIL_H__ */
