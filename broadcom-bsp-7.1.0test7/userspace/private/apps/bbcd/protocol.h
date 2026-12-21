/***********************************************************************
 *
 *  Copyright (c) 2019  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2014:proprietary:standard 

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

#ifndef __HEADER_PROTOCOL__
#define __HEADER_PROTOCOL__

#define PROTOCOL_VERSION      0x01   /*version 0.1*/

/*Result. error code 2 bytes long; the 31bit is flag,
* which shows that if targets provides additional 
* error message*/
typedef enum
{
   RESULT_OK = 0,
   RESULT_ERROR,            /*genetic error. unknown reason*/
   
   RESULT_EMEM,              /*short of memory*/

   /*Header check*/
   RESULT_EVER = 0x10,  /*version mismathc between server and client*/
   RESULT_ESESSION,        /*TBD: may be used in tasklet*/
   
   /*Error happens during packet or payload check*/
   RESULT_EPKT,                /*received invalid packet: length not match; without necessary payload*/
   RESULT_ECMD,               /*command not support*/
   RESULT_ETARGET,       /*target not support*/
   RESULT_EPRAM,            /*Packet is OK. further check in handler, for example, invalid json string in payload*/
   
   RESULT_EINTERNAL,   /*caused by targets or submodule. detailed error
                             * message may be carried in payload*/
   RESULT_EBBCD,              /*bbcd (client or protocol, not targets) internal error*/
   RESULT_ESUPPORT,    /*Not implemented yet*/
}ResultCode;

typedef enum
{
   PACKET_REQUEST = 0,
   PACKET_REPLY,
   PACKET_NOTIY,
   PACKET_HELLO,
   PACKET_MAX
}PacketType;

typedef enum
{
   PAYLOAD_TEXT = 0,
   PAYLOAD_BINARY,
   PAYLOAD_MAX
}PayloadType;

#define TARGET_INVALID   ((unsigned char)0xFF)

/*The PacketHeader structure is used by both sptool and the client.
* the debug tool client is used to encode the request packet. and sptool
* uses this to decoing the received packet. please keep this structure
* being changed synchronously
* How to encode/decode packet header: 
*/
typedef struct __attribute__((__packed__)) _PacketHeader {
   unsigned char version;              /*0x10: means ver1.0*/
   unsigned char status;   
   unsigned char target;
   unsigned char command;
   unsigned char msg_type;           /*0:request, 1: reply*/
   unsigned char payload_type;   /*0: text; 1: binary */
   unsigned int payload_len;   /*index 10, 11*/
   
   unsigned char reserved[6];
}PacketHeader;

typedef struct _BBCRequest
{
   PacketHeader  rx_header;
   unsigned char *rx_buf;        /*Request from client: header + payload*/
   unsigned char *rx_payload;    /*only payload*/
   size_t rx_received;

   unsigned char *tx_buf;        /*Reply to the client: header + payload if any*/
   size_t tx_len;
}BBCRequest;

/**
* tasklet for one client. it will be triggered in target
* TBD: maybe the tasklet produces result that need to transfered remotely
*/
typedef int (*protocol_tasklet)(unsigned char **tx_buf, int *tx_len, int *type, void * cl);

/*
* handle request message
* Parameters:
*  @command (IN):       command code 
*  @payload (IN):          buffer to hold payload. 
*  @request (IN):          request context
*
* Return: 
*  0: handled; -1: not handled
*/
typedef int (*BBCRequest_handler)(int command,  \
         unsigned char *payload,   \
         void *request);

/*
* handle protocol message
* Parameters:
*  @command (IN):      command code 
*  @payload (IN):         buffer to hold payload. 
*
* Return: result code
*/
typedef int (*BBCRequest_checker)(int command,  unsigned char *payload);
         
typedef void * (*target_handler)(void *reques, int* res, unsigned char *payload);

void protocol_init(void);

void protocol_target_register(unsigned int target_id, 
      char *name,
      BBCRequest_handler handler,
      BBCRequest_checker checker);

/**
* process incoming message
* Parameters:
*  @request (IN): request to handle
* Return:
*  0: OK; -1: failed
*/
int protocol_request_process(BBCRequest *request);

/*Set reply payload.
* Parameter:
*  @request (IN):       context of request
*  @result_code (IN): as the name
*  @reply (IN):          buffer to hold reply contents
*  @reply_len (IN):    length of buffer
*  @type(IN):            reply type, text or binary
*
* Return:
*  0: handled; -1: not handled
*/
int protocol_reply_set(void *request, int result_code, 
         unsigned char *reply, 
         int reply_len, 
         int type);

unsigned char * protocol_txbuf_alloc(int len);
void protocol_txbuf_free(unsigned char *txbuf);

/**
* Parsing request which includes request header and maybe partial payload
* Parameters:
*  @request (IN):  pointer to hold BBCRequest structure
*  @rawData (IN): the first segment of request packet
*  @len (IN):        length of comming packet
* Return:
*  0: OK; -1: failed (TBD)
*/
int protocol_request_parse(BBCRequest * request, unsigned char *rawData, int len);

unsigned char protocol_target_get(void *request);
/**
* do task
* @rx_header: received packet header
* @rx_buf: received payload buffer
* @tx_header: composed tx packet header
* @tx_buf: buffer to hold palyoad to tx
* @tx_len: length of tx packet
*/
int protocol_do_task(BBCRequest *request, protocol_tasklet tasklet);

void protocol_rxbuf_free(unsigned char *rxbuf);


/*Set notify payload.
* Parameter:
*  @request (IN):       context of request
*  @reply (IN):          buffer to hold reply contents
*  @reply_len (IN):    length of buffer
*  @type(IN):            reply type, text or binary
*
* Return:
*  0: handled; -1: not handled
*/
int protocol_notify_set(void *notify,  
         unsigned char *reply, 
         int reply_len, 
         int type);

#define protocol_set_target(target, hbuf) ({hbuf[2]=target;})

#if 0
#define RESULT_CODE(msg, code)    \
({                                                      \
   (msg? ((1 << 15) |code) : code);    \
})

#define GET_CODE(code)    \
({                            \
   code & 0xFF;   \
})

#define ERROR_HANDLED(code)    \
({                                  \
   !!(code >> 15);   \
})

#define PAYLOAD_LEN(request) \
({                                                      \
   (request->rx_received - sizeof(PacketHeader));    \
})
#endif

#endif
