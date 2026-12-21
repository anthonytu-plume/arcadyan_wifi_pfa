/***********************************************************************
 *
 * Portions from GENAI: <Claude-Sonnet-4.5, Cursor>
 *
 *  Copyright (c) 2013  Broadcom Corporation
 *  All Rights Reserved
 *
 * <:label-BRCM:2013:proprietary:standard
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 * $Change: 111969 $
 ***********************************************************************/

#ifndef _IEEE1905_SOCKET_H_
#define _IEEE1905_SOCKET_H_

/*
 * IEEE1905 Socket
 */

#include <stdio.h>
#include <sys/socket.h>
#include <asm/types.h>
#include <linux/netlink.h>
#include <linux/if_packet.h>
#include <linux/if_ether.h>
#include <netinet/in.h>
#include <sys/un.h>
#include "ieee1905_defines.h"
#include "i5api.h"
#include "ieee1905_linkedlist.h"
#include "ieee1905_timer.h"
#include "ieee1905.h"
#if defined(USEBCMUSCHED)
#include "bcm_usched.h"
#endif /* USEBCMUSCHED */

#if (FD_SETSIZE < 64)
#define MAX_I5_SOCKETS FD_SETSIZE
#else
#define MAX_I5_SOCKETS 64
#endif

#define MAX_PATH_NAME 64
#define MAX_FREQ_BANDS 3

/* IEEE1905 definition of bands */
#define I5_FREQ_BAND_2G 0
#define I5_FREQ_BAND_5G 1
#define I5_FREQ_BAND_60 2

enum {
  i5_socket_type_ll = 0,
  i5_socket_type_bridge_ll,
  i5_socket_type_in_listen,
  i5_socket_type_json,
  i5_socket_type_netlink,
  i5_socket_type_udp,
  i5_socket_type_stream,
  i5_socket_type_raweth
};

/* _i5_socket_type flags */
#define I5_SOCKET_FLAG_LOOPBACK   0x01  /* Socket is for loopback interface */
#define I5_SOCKET_FLAG_BLOCKING   0x02  /* This socket is blocking state(STP) */
#define I5_SOCKET_FLAG_VLAN_DELETED 0x04  /* VLAN interface removed for the socket corresponding to
                                           * an deleted interface
                                           */
#define I5_SOCKET_FLAG_IFR_ETHERNET 0x08  /* Socket is for Ethernet interface */

/* Helper MACRO for _i5_socket_type flags */
#define I5_SOCKET_IS_LOOPBACK(flags)  ((flags) & I5_SOCKET_FLAG_LOOPBACK)
#define I5_SOCKET_IS_BLOCKING(flags)  ((flags) & I5_SOCKET_FLAG_BLOCKING)
#define I5_SOCKET_IS_VLAN_DELETED(flags)  ((flags) & I5_SOCKET_FLAG_VLAN_DELETED)
#define I5_SOCKET_IS_IFR_ETHERNET(flags)  ((flags) & I5_SOCKET_FLAG_IFR_ETHERNET)

/* Loopback IP address */
#define I5_SOCKET_LOOPBACK_IP	"127.0.0.1"

#define I5_VLAN_IFNAME_OFFSET 100

/* Size of the in-memory HLD authentication key (bytes).  32 = SHA-256 output.
 * Named explicitly so this shared header does not depend on <sha256.h>.
 * ieee1905_wlcfg.c enforces agreement with SHA256_DIGEST_LENGTH at compile
 * time via _Static_assert; update both if the digest algorithm ever changes.
 */
#define I5_HLD_AUTH_KEY_SIZE  32

typedef struct _i5_socket_type {
  i5_ll_listitem ll;
  int sd;
  void (*process)(struct _i5_socket_type *psock);
  int type;
  unsigned char flags;  /* Bit flags of type I5_SOCKET_FLAG_XXX */
  timer_elem_type *ptmr;
  union {
    struct {
      struct sockaddr_ll      sa;
      unsigned char           mac_address[ETH_ALEN];
      char                    ifname[I5_MAX_IFNAME];
      unsigned int            options;
      void (*notify)(struct _i5_socket_type *psock, unsigned char oper_status);
      timer_elem_type        *pnltmr;
      timer_elem_type        *pSTPStateChangeTmr;
      timer_elem_type         *pProcessNetLinkEventTmr; /* Process Netlink Event timer */
      unsigned char           oper_status;  /* Last Oper status from netlink */
      int                     ifi_index;  /* Last interface index from netlink */
      unsigned int            discoveryRetryPeriod;
      struct _i5_socket_type *pMetricSock;
      struct _i5_socket_type *pLldpProtoSock;
      unsigned short          hystBwMbps;
      unsigned char           hystBandwidthDataValid;
      void                   *pInterfaceCtx;
    } sll;
    struct {
      struct sockaddr_in sa;
    } sinl;
    struct {
      FILE *fp;
      int isGet;
    } sinr;
    struct {
      struct sockaddr_nl sa;
    } snl;
    struct {
      struct sockaddr_un sa;
    } sun;
  } u;
} i5_socket_type;

typedef struct {
  timer_elem_type               *timer;
  unsigned int                   count;
} secStatusStruct;

typedef struct  {
  timer_elem_type    *ptmr;
  i5_socket_type     *psock;
  union {
    struct {
      int           macAddrSet;
      unsigned char plcDevMac[MAC_ADDR_LEN];
    };
  };
} controlSockStruct;

typedef struct i5_wps_wscKey_ {
    unsigned char *pub_key;
    unsigned short pub_len;
    unsigned char *priv_key;
    unsigned short priv_len;
} i5_wps_wscKey;

typedef struct {
  i5_ll_listitem ll;
  unsigned char *m2;
  unsigned int m2_len;
} i5_wsc_m2_type;

/* List of VLAN IDs */
typedef struct {
  dll_t node;                 /* self referencial (next,prev) pointers of type dll_t */
  unsigned short vlan_id;     /* VLAN ID */
  char br_name[I5_MAX_IFNAME]; /* Bridge Name where the VLAN interface is added */
} i5_vlan_id_node;

/*  Flags for i5_vlan_ifr_node structure */
#define I5_VLAN_IFR_FLAGS_DELETING          I5_BIT(0)  /* VLAN interface is getting removed */
#define I5_VLAN_IFR_FLAGS_PRIM_VLAN_CREATED I5_BIT(1)  /* Primary VLAN exists */

/* List of VLAN interfaces created */
typedef struct {
  dll_t node;                 /* self referencial (next,prev) pointers of type dll_t */
  unsigned char flags;        /* Flags of type I5_VLAN_IFR_FLAGS_XXX */
  char ifname[I5_MAX_IFNAME]; /* Interface Name for which the VLAN is created */
  char br_name[I5_MAX_IFNAME]; /* Bridge Name where the VLAN interface is added */
  char vlan_ifname[I5_MAX_VLAN_IFNAME]; /* VLAN interface name */
  bool hwStpDisabled;         /* HW STP disabled for this interface */
  unsigned short prim_vlan_id;  /* Primary VLAN ID created on this interface */
  timer_elem_type *ptmrAddPrimVlanIfr;  /* Timer created for adding primary vlan interfaces */
  ieee1905_glist_t vlan_id_list;  /* List of i5_vlan_id_node type objects. Secondary VLANs created
                                   * on this interface
                                   */
} i5_vlan_ifr_node;

/* Structure to store Information after creation of M1 */
typedef struct i5_m1_stored_data
{
  unsigned char *m1; /* M1 Message created by Agent */
  int m1_len; /* Length of M1 Message created by Agent */
  unsigned char m1_nonce[16]; /* Nounce in M1 Message created by Agent */
  unsigned char m1_mac[MAC_ADDR_LEN]; /* MAC in M1 Message created by Agent */
} i5_m1_stored_data_t;

/* Structure to hold the dpp config objects received from dpp config response data */
typedef struct {
  dll_t node;                 /* self referencial (next,prev) pointers of type dll_t */
  unsigned char  is_processed;  /* wbd_slave processed the BSS or not */
  unsigned char  InterfaceId[MAC_ADDR_LEN]; /* Unique MAC address of Interface object */
  ieee1905_glist_t client_bssinfo_list; /* List of type ieee1905_client_bssinfo_type */
} i5_dpp_config_objs_t;

#ifdef MULTIAP_PLUGFEST
/* Structure to hold the message types to be buffered */
typedef struct {
  dll_t node;
  unsigned short message_type;  /* IEEE1905 message type */
} i5_message_types_list_t;

/* Structure to hold the TLV type */
typedef struct {
  dll_t node;
  unsigned char type; /* TLV type */
} i5_tlv_types_list_t;

/* Structure to hold the message type, message identifier and the list of TLVs */
typedef struct {
  dll_t node;
  unsigned short message_type;  /* IEEE1905 message type */
  unsigned short message_identifier;  /* IEEE1905 message identifier */
  ieee1905_glist_t tlvs_list; /* List of type i5_tlv_types_list_t */
} i5_buffered_messages_t;
#endif /* MULTIAP_PLUGFEST */

typedef struct {
  unsigned int          flags;  /* Flags of type I5_CONFIG_FLAG_XXX */
  unsigned int          self_flags; /* Flags of type I5_SELF_FLAG_XXX or I5_CFG_SELF_FLAG_XXX */
  unsigned int          nv_flags; /* Flags of type I5_NV_FLAG_XXX */
  unsigned char         i5_mac_address[ETH_ALEN];
  char                  friendlyName[I5_DEVICE_FRIENDLY_NAME_LEN];
  unsigned char         socketRemovedFlag;
  i5_socket_type        i5_socket_list;
  int                   num_i5_sockets;
  unsigned short        last_message_identifier;
  controlSockStruct     plc_control_socket;
  char                  freqBandEnable[MAX_FREQ_BANDS];
  char                  jsonLegacyDisplayEnabled;
  secStatusStruct       ptmrSecStatus;
  unsigned int          deviceWatchdogTimeoutMsec;
  int                   running;
  int                   networkTopEnabled;
  unsigned int          topologyQueryTimeoutMsec; /* Timeout for topology query */
  unsigned int          topologyQueryRetries; /* Number of times topology query to be retried */
  unsigned int          msgRtryTimeoutMsec; /* Tiemout to retry a message */
  unsigned int          msgRtryCnt;  /* Number of times a message to be retried */
#ifdef MULTIAP
  ieee1905_call_bks_t   cbs;  /* Callbacks needs to be called */
  ieee1905_policy_config policyConfig;	/* Config for different policies */
  ieee1905_glist_t client_bssinfo_list; /* List of type ieee1905_client_bssinfo_type */
  ieee1905_glist_t err_code_list;	/* List of ieee1905_err_code_list type objects */
  ieee1905_glist_t dpp_config_resp_str_list; /* List of type ieee1905_dpp_config_resp_type_t */
  ieee1905_glist_t dpp_config_objs_list; /* List of type i5_dpp_config_objs_t */
  i5_m1_stored_data_t stored_m1_data; /* Agent stores M1 Message and its data */
  i5_wps_wscKey		*keys; /* Own Public Private Key Pair for this i5_config */
  i5_wsc_m2_type m2_list; /* one or more WSC M2 and zero or one M8 */
  unsigned char m2_count;
  ieee1905_client_bssinfo_type *bsta_info;  /* bSTA credentials received from controller */
  timer_elem_type *ptmrApSearch;  /* Timer created for Auto Configuration Search */
  timer_elem_type *ptmrWSCOrConfigReq;  /* Timer created for AP Auto configuration M1/M2 or BSS
                                         * configuration request
                                         */
  timer_elem_type *ptmrRemoveStaleNeighbors;  /* Timer created for removing stale neighbors */
  unsigned char curWSCMac[MAC_ADDR_LEN]; /* Current wireless interface for which the M1 has sent */
  unsigned int discovery_timeout; /* Timeout for sending the topology/bridge discovery messages */
  unsigned char m1_max_timeout; /* M1 Timeout maximum value */
  unsigned short process_netlink_event_timeout;  /* Timeout in ms to process netlink event */
  unsigned char device_mode;  /* Tells whether device supports agent, controller or both. This
                               * is got from multiap_mode NVRAM. Use I5_CONFIG_FLAG_CONTROLLER
                               * and I5_CONFIG_FLAG_AGENT for checking
                               */
  unsigned int n_wsc_m1_timeout; /* Number of WSC M1 timeout occurrences */
  unsigned int n_wsc_m1_timeout_thld; /* WSC M1 timeout threshold to fallback to AutoConfigSearch,
                                       * When the map_wsc_m1_timeout_thld nvram is set to a value
                                       * greater than 0, this feature is enabled. Default is 0.
                                       */
  unsigned short vlan_ether_type; /* VLAN ether type */
  unsigned short vid_offset; /* VLAN ID to VLAN ifname suffix offset */
  ieee1905_glist_t vlan_ifr_list; /* List of i5_vlan_ifr_node type objects */
  time_t ap_cap_collection_time;  /* AP Capability Collection time */
  unsigned char map_profile;  /* MultiAP Profile */
  unsigned char ctrl_autoconfig_msg_count; /* autoconfig search msgs sent by controller at bootup */
  char *dpp_config_req_obj;		/* JSON encoded dpp config request object */
  unsigned int dpp_config_req_obj_len;	/* length of dpp config request object */
  ieee1905_glist_t rsn_params_obj_list;	/* List of i5_rsn_params_obj_t type objects */
#ifdef MULTIAP_PLUGFEST
  ieee1905_glist_t buffer_message_types;  /* List of type i5_message_types_list_t */
  ieee1905_glist_t buffered_messages; /* List of type i5_buffered_messages_t */
#endif /* MULTIAP_PLUGFEST */
#endif /* MULTIAP */
  unsigned char selfLinkMetricTimeout; /* Timeout in sec to Automatically get link metrics */
#if defined(USEBCMUSCHED)
  bcm_usched_handle	*usched_hdl;		/* Handle to Micro Scheduler Module */
#endif /* USEBCMUSCHED */
  unsigned int	map_max_agent_count;	/*  Max agent onboard count */
  unsigned int  map_stp_bridge_prio;	/* STP bridge priority of controller agent */
  ieee1905_glist_t hld_port_protocol_set;  /* List of type ieee1905_hld_port_list_t */
  unsigned char *g_tlv_buf; /* Allocate a buffer and keep it. This will be used to hold TLV data
                             * before insertion. This is done to avoid malloc and free in TLV
                             * insert functions.
                             */
  unsigned short g_tlv_buf_sz; /* I5_MESSAGE_MAX_TLV_SIZE */
  unsigned char map_cert_level;  /* EasyMesh certificaiton version to be tested */
  ieee1905_glist_t ctrl_bsta_mld_confs;	/* List of i5_ctrl_bsta_mld_conf_t type objects */
  unsigned int searchControllerTimeoutMsec; /* timeout in msec for agent to search controller */
  uint8 chan_6gl_boundry;	/* 20 Mhz channel boundary for 6gl */
  uint8 chan_6gh_boundry;	/* 20 Mhz channel boundary for 6gh */
  unsigned char master_shared_key[I5_HLD_AUTH_KEY_SIZE];	/* Master shared key: HMAC key used to
                                                                 * authenticate HLD and NVRAM-set vendor
                                                                 * messages between controller and agents
                                                                 */
} i5_config_type;

extern i5_config_type i5_config;

i5_socket_type *i5SocketStreamNew(unsigned short port, void(* process)(i5_socket_type *));
void i5SocketDumpSockets(void);
i5_socket_type *i5SocketNew(int sd, int socket_type, void (*process)(i5_socket_type *));
void i5SocketNetlink(void);
int i5SocketClose(i5_socket_type *psock);
void i5SocketMain(void);
void i5SocketInit(int supServiceFlag);
void i5SocketDeinit(void);
i5_socket_type *i5SocketFindDevSocketByType( unsigned int socketType );
i5_socket_type *i5SocketFindDevSocketByIndex( unsigned int ifindex );
i5_socket_type *i5SocketFindDevSocketByName( const char *ifname );
i5_socket_type *i5SocketFindDevSocketByAddr( unsigned char *macAddr, i5_socket_type *pifstart );
i5_socket_type *i5SocketFindUdpSocketByProcess( void *process );

char *i5SocketGetIfName(i5_socket_type *psock);
int   i5SocketGetIfIndex(i5_socket_type *psock);
unsigned char *i5SocketGetAddress(i5_socket_type *psock);

/* Closes the socket */
void i5SocketCloseSockFD(int *sockfd);
/* Read "length" bytes of "data" from non-blocking socket */
unsigned int i5SocketRecvData(i5_socket_type *psock, unsigned char *data, unsigned int length);
/* Connects to the server given the IP address and port number */
int i5SocketConnectToServer(char* straddrs, unsigned int nport);
/* Sends the data to socket */
unsigned int i5SocketSendData(int sockfd, char *data, unsigned int len);

#endif
