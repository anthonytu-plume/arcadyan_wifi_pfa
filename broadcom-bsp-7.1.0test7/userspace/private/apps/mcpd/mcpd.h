/*
* <:copyright-BRCM:2006:proprietary:standard
*
*    Copyright (c) 2006 Broadcom
*    All Rights Reserved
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
:>
*/
/***************************************************************************
 * File Name  : mcpd.h
 *
 * Description:
 *
 ***************************************************************************/
#ifndef __MCPD_H__
#define __MCPD_H__

//#define MCPD_DEBUG

#include <stdio.h>
#include <bcmtypes.h>
#include <net/if.h>
#include <netinet/in.h>
#include <bcm_mcast_api.h>
#if defined(CONFIG_BCM_OVS_MCAST)
#include <mcpd_ovs.h>
#endif
#include "genutil_bcmstdlib_s.h"

// All debug logging unified to a simplied version of bcm_ulog built into mcpd.
// See mcpd_ulog.c
typedef enum mcpd_trace_level
{
    MCPD_TRC_ERR=1,
    MCPD_TRC_LOG=2,
    MCPD_TRC_INFO=3,
} t_MCPD_TRACE_LEVEL;

extern t_MCPD_TRACE_LEVEL ulogLevel;
extern void mcpd_ulog(t_MCPD_TRACE_LEVEL level, const char *funcName, unsigned int lineNum, const char *pFmt, ... );

#define MCPD_TRACE(level, args...)  mcpd_ulog(level, __FUNCTION__, __LINE__, ##args)


#define MCPD_ASSERT(x)                                                  \
                       do                                               \
                       {                                                \
                          if(x)                                         \
                          {                                             \
                             /* Do Nothing */                           \
                          }                                             \
                          else                                          \
                          {                                             \
                             fprintf(stderr,                            \
                              " MCPD assert (%s) at %s:%d %s()\n",      \
                                #x , __FILE__, __LINE__, __func__);     \
                          }                                             \
                       } while (0)
/* when this is defined MCPD will associate a downstream interfaces with all
   routed interfaces and all bridged upstream interfaces that are part of
   the dowstream interface
   when this is not defined, MCPD will associate a downstream interface with
   all bridged interfaces that are part of the downstream interface. If no
   there are no bridged upstream interfaces in the dowsatream interface then
   the downstream interface will be associated with all routed upstream
   interfaces */
#define MCPD_ASSOCIATE_DS_TO_ALL_UP

/******************************************************************************
 *
 *                           GLOBAL DEFINITIONS
 *
 *****************************************************************************/
#ifndef BCM_MCAST_UNTAGGED_VID
#define BCM_MCAST_UNTAGGED_VID 4096
#endif

#ifndef MCPD_UNTAGGED_VID
#define MCPD_UNTAGGED_VID BCM_MCAST_UNTAGGED_VID
#endif

#define _MLD_PATH_PROCNET_IFINET6           "/proc/net/if_inet6"
#define _PATH_PROCNET_DEV                   "/proc/net/dev"

// Ugh, also defined in rut_multicast.h
#define MCPD_CONFIG_FILE  "/var/mcpd.conf"

#define CLI_MAX_BUF_SZ       256

#define MCPD_FMODE_INCLUDE   1
#define MCPD_FMODE_EXCLUDE   0

#define MCPD_DOWNSTREAM      1
#define MCPD_UPSTREAM        2

#define MCPD_MFC_ADD          0x10
#define MCPD_MFC_DEL          0x20

#define MCPD_SNOOP_IN_ADD         BCM_MCAST_SNOOP_IN_ADD
#define MCPD_SNOOP_IN_CLEAR       BCM_MCAST_SNOOP_IN_CLEAR
#define MCPD_SNOOP_EX_ADD         BCM_MCAST_SNOOP_EX_ADD
#define MCPD_SNOOP_EX_CLEAR       BCM_MCAST_SNOOP_EX_CLEAR

#define MCPD_IPV4_ADDR_SIZE  4
#define MCPD_IPV6_ADDR_SIZE  16

#define MAX_PORTS            24
/* Max WAN/source interfaces: use BCM_MCAST_MAX_SRC_IF from bcm_mcast.h. */

#define MAX_PATH_LENGTH      256

#define MSECS_IN_SEC  1000
#define USECS_IN_MSEC 1000

typedef enum
{
    MCPD_FALSE = 0,
    MCPD_TRUE  = 1,
} t_MCPD_BOOL;

typedef enum mcpd_obj_type
{
    MCPD_IF_OBJ=0,
    MCPD_INTERFACE_OBJ,
    MCPD_IPV4_ADDR_OBJ,
    MCPD_IPV6_ADDR_OBJ,
    MCPD_IGMP_GRP_OBJ,
    MCPD_IGMP_REP_OBJ,
    MCPD_IGMP_SRC_OBJ,
    MCPD_IGMP_SRC_REP_OBJ,
    MCPD_IGMP_REP_SRC_OBJ,
    MCPD_MLD_GRP_OBJ,
    MCPD_MLD_REP_OBJ,
    MCPD_MLD_SRC_OBJ,
    MCPD_MLD_SRC_REP_OBJ,
    MCPD_MLD_REP_SRC_OBJ,
    MCPD_EXCEPTION_OBJ,
    MCPD_MAX_OBJ,
} t_MCPD_OBJ_TYPE;

typedef enum mcpd_ret_code
{
    MCPD_RET_OK       = 0,
    MCPD_RET_GENERR   = 1,
    MCPD_RET_MEMERR   = 2,
    MCPD_RET_ACCEPT   = 3,
    MCPD_RET_DROP     = 4,
    MCPD_RET_EQUQL    = 5,
    MCPD_RET_LESSER   = 6,
    MCPD_RET_GREATER  = 7
} t_MCPD_RET_CODE;

typedef enum mcpd_proto_type
{
    MCPD_PROTO_IGMP = 0,
    MCPD_PROTO_MLD  = 1,
    MCPD_PROTO_MAX  = 2,
} t_MCPD_PROTO_TYPE;

typedef enum mcpd_if_status
{
    MCPD_IF_STATUS_DOWN = 0,
    MCPD_IF_STATUS_UP   = 1
} t_MCPD_IF_STATUS;

typedef enum mcpd_admission_type
{
    MCPD_ADMISSION_JOIN = 0,
    MCPD_ADMISSION_RE_JOIN,
    MCPD_ADMISSION_LEAVE
} t_MCPD_ADMISSION_TYPE;

/*
FLOOD_TYPE_ALL:
Do action to all LAN ports includ the port which really received the IGMP.

FLOOD_TYPE_OTHERS:
Do action to the other LAN ports, won't to the port which really received the IGMP.
*/
typedef enum e_flood_type
{
    FLOOD_TYPE_ALL    = 0,
    FLOOD_TYPE_OTHERS = 1,   /* only update flooding status on other ports */
} t_MCPD_FLOOD_TYPE;

/* Definition for interface info object */
typedef struct t_mcpd_ifinfo_obj
{
    char                      name[IFNAMSIZ];
    short                     index;
    int                       iftype;
    struct sockaddr_in        addr;
    struct sockaddr_in6       addr6;
    struct t_mcpd_ifinfo_obj *next;
} t_MCPD_IFINFO_OBJ;

/* Definition for multicast source object */
typedef struct mcpd_src_obj
{
    UINT8                    *addr;   /* source ip addr */
    int                       fmode;  /* filter mode */
    struct mcpd_src_rep_obj  *srep;   /* ptr to source reporter */
    struct mcpd_group_obj    *gp;
    struct mcpd_src_obj      *next;
} t_MCPD_SRC_OBJ;

/* Definition for multicast reporter object */
typedef struct mcpd_rep_obj
{
    void                     *parent_group;
    UINT8                     version;
    UINT8                    *addr;
    UINT16                    rep_ifi;
    UINT16                    lan_tci;
    struct mcpd_rep_src_obj  *rsrc;
    struct mcpd_rep_obj      *next;
} t_MCPD_REP_OBJ;

/* Definition for multicast source reporter object */
typedef struct mcpd_src_rep_obj
{
    t_MCPD_REP_OBJ             *rep;
    struct mcpd_src_rep_obj    *next;
} t_MCPD_SRC_REP_OBJ;

/* Definition for multicast reporter source object */
typedef struct mcpd_rep_src_obj
{
    t_MCPD_SRC_OBJ            *src;
    struct mcpd_rep_src_obj   *next;
} t_MCPD_REP_SRC_OBJ;

/* Definition for multicast group object */
typedef struct mcpd_group_obj
{
    UINT8                     *addr;
    int                        fmode;
    int                        version;
    t_MCPD_REP_OBJ            *members;
    t_MCPD_SRC_OBJ            *in_sources;
    t_MCPD_SRC_OBJ            *ex_sources;
    int                        v2_host_prsnt_timer;
    int                        v1_host_prsnt_timer;
    int                        leaveQueriesLeft;
    struct mcpd_interface_obj *ifp;
    struct mcpd_group_obj     *next;
    t_MCPD_RET_CODE            admitted;   /*admission control result of OMCI*/
    int                        admit_vlan; /*admitted vlan of OMCI*/
} t_MCPD_GROUP_OBJ;

typedef struct t_igmp_proxy_obj
{
    t_MCPD_GROUP_OBJ            *groups;
    int                          version;
    int                          is_querier;
    int                          query_interval;
    int                          query_resp_interval;
    int                          gmi;        /* group membership interval */
    int                          other_querier_present_interval;
    int                          oqp;    /* other querier present */
    int                          rv;   /* robustness variable */
    int                          ti_qi;  /* timer: query interval */
    int                          igmpi_comp_v1_timer;
    int                          igmpi_comp_v2_timer;
} t_IGMP_PROXY_OBJ;

#ifdef SUPPORT_MLD
typedef struct t_mld_proxy_obj
{
    t_MCPD_GROUP_OBJ            *groups;
    struct mcpd_membership_db   *membership_db;
    int                          version;
    int                          is_querier;
    int                          query_interval;
    int                          query_resp_interval;
    int                          gmi;        /* group membership interval */
    int                          other_querier_present_interval;
    int                          oqp;    /* other querier present */
    int                          rv;   /* robustness variable */
    int                          ti_qi;  /* timer: query interval */
    int                          mld_comp_v1_timer;
} t_MLD_PROXY_OBJ;
#endif

#define MCPD_MAX_UPSTREAM_SSM_SRS   24

enum e_multicast_group_mode {
    MULTICAST_MODE_IANA = 0,
    MULTICAST_MODE_FIRST_IN,
    MULTICAST_MODE_INVALID
};

enum e_multicast_query_mode {
    MULTICAST_QUERY_MODE_ROUTED = 0,
    MULTICAST_QUERY_MODE_ALL,
    MULTICAST_QUERY_MODE_INVALID
};
enum e_multicast_query_mode mcpd_get_mcast_query_mode(void);
#define MULTICAST_DEFAULT_QUERY_MODE MULTICAST_QUERY_MODE_ALL

/* MULTICAST_MODE_IANA -
 *       IANA officially limits SSM addresses to
 *           232.x.x.x for IPV4
 *           FF3x::/32 for IPV6
 * Users wishing to ignore the IANA limits should change the #define below to:
 *
 * MULTICAST_MODE_FIRST_IN
 * In that case, the IANA limits are disabled and each multicast group will be
 * determined to be ASM or SSM based on the first Join Report
 * Once defined as ASM, MCPD will reject SSM reports for that group
 * Once defined as SSM, MCPD will reject ASM reports for that group
 * If all reporters Leave the group, the group is free to be reassigned as
 * SSM or ASM based on the next Join report.
 */
#define IANA_MULTICAST_DEFAULT_GROUP_MODE MULTICAST_MODE_IANA

enum e_multicast_admission_filter_mode {
    MULTICAST_ADMISSION_FILTER_MODE_OFF = 0,
    MULTICAST_ADMISSION_FILTER_MODE_ON,
    MULTICAST_ADMISSION_FILTER_MODE_ON_WITH_FILTER,
};
#define MULTICAST_DEFAULT_ADMISSION_FILTER_MODE MULTICAST_ADMISSION_FILTER_MODE_OFF

enum e_multicast_type {
    MULTICAST_TYPE_ASM = 0,
    MULTICAST_TYPE_SSM,
    MULTICAST_TYPE_BOTH, /* INCLUDE with no sources - valid for both SSM and ASM */
    MULTICAST_TYPE_UNK
};

typedef t_BCM_MCAST_WAN_INFO_ARRAY t_MCPD_WAN_INFO_ARRAY;
typedef t_BCM_MCAST_PKT_INFO t_MCPD_PKT_INFO;

typedef struct mcpd_igmp_addr_obj
{
    struct in_addr addr;
    struct mcpd_igmp_addr_obj *next;
} t_MCPD_IGMP_ADDR_OBJ;

/* igmp upstream SSM filter Definition */
typedef struct mcpd_igmp_upstream_ssm
{
    struct in_addr group;
    int fmode;
    int numsources;
    struct in_addr sources[MCPD_MAX_UPSTREAM_SSM_SRS];
} t_MCPD_IGMP_UPSTREAM_SSM;

#ifdef SUPPORT_MLD
typedef struct mcpd_mld_addr_obj
{
    struct in_addr addr;
    struct mcpd_mld_addr_obj *next;
} t_MCPD_MLD_ADDR_OBJ;

typedef struct mcpd_mld_upstream_ssm
{
    struct in6_addr group;
    int fmode;
    int numsources;
    struct in6_addr sources[MCPD_MAX_UPSTREAM_SSM_SRS];
} t_MCPD_MLD_UPSTREAM_SSM;
#endif

/* interface Definition */
typedef struct mcpd_interface_obj
{
    struct in_addr               if_addr;
#ifdef SUPPORT_MLD
    struct in6_addr              if_addr6;
#endif
    char                         if_name[IFNAMSIZ];
    UINT16                       if_index;
#define MCPD_IF_TYPE_UNKWN      BCM_MCAST_IF_UNKNOWN
#define MCPD_IF_TYPE_BRIDGED    BCM_MCAST_IF_BRIDGED
#define MCPD_IF_TYPE_ROUTED     BCM_MCAST_IF_ROUTED
    int                          if_type;
    int                          if_dir; /*interface type:upstream/downstream*/
    int                          vid;
    UBOOL8                       vid_resolved;
    struct sch_query            *sch_group_query;
    struct mcpd_interface_obj   *next;
    short                        setFlag;
#define MCPD_IGMP_PROXY_ENABLE     0x00000001
#define MCPD_IGMP_SNOOPING_ENABLE  0x00000010
#define MCPD_MLD_PROXY_ENABLE      0x00000100
#define MCPD_MLD_SNOOPING_ENABLE   0x00001000
#define MCPD_IPV4_MCAST_ENABLE     0x00010000
#define MCPD_IPV6_MCAST_ENABLE     0x00100000
    UINT32                       proto_enable;
    t_IGMP_PROXY_OBJ             igmp_proxy;
    unsigned short               vifi;
    int                          audit_done;
#ifdef SUPPORT_MLD
    t_MLD_PROXY_OBJ              mld_proxy;
    unsigned short               mifi;
#endif
} t_MCPD_INTERFACE_OBJ;

typedef struct {
    char brPortName[IFNAMSIZ];
    int port_ifi;
    UINT8 maxGroupsForPort;
} t_MCPD_PORT_MAX_GROUP;

typedef struct mcpd_filter_exception {
    struct mcpd_filter_exception *next;
    struct in6_addr address;
    struct in6_addr mask;
} t_MCPD_FILTER_EXCEPTION;

typedef struct mcpd_igmp_config
{
    UINT8                     default_version;
    UINT32                    query_interval;        /* seconds */
    UINT32                    query_resp_interval;   /* tenths of a second */
    UINT32                    lmqi;                  /* last-member-query-interval, (tenths of a second) */
    UINT32                    robust_val;            /* igmp-robustness-value, also last-member-query-count */
    UINT32                    other_querier_present_interval; /* seconds */
    UINT32                    querier;
    UINT32                    max_groups;
    UINT32                    max_sources;
    UINT32                    max_members;
    UINT8                     fast_leave_enable;
    UINT8                     strict_wan;
    UINT32                    startup_query_interval; /* seconds */
    UINT32                    startup_query_count;
    UINT8                     admission_required;
    UINT8                     admission_bridging_filter;
    t_MCPD_FILTER_EXCEPTION*  filter_list;
    UINT8                     flood_enable;  /* flood multicast data to all ports which under same bridge */
    UINT8                     enable_rtpseq_test_flag; /* This flag is used for debug/testing purposes only */
} t_MCPD_IGMP_CONFIG;

typedef struct mcpd_mld_config
{
    UINT8                     default_version;
    UINT32                    query_interval;          /* seconds */
    UINT32                    query_resp_interval;     /* tenths of a second */
    UINT32                    lmqi;                    /* last-member-query-interval , (tenths of a second) */
    UINT32                    robust_val;              /* mld-robustness-value */
    UINT32                    other_querier_present_interval; /* seconds */
    UINT32                    querier;
    UINT32                    max_groups;
    UINT32                    max_sources;
    UINT32                    max_members;
    UINT8                     fast_leave_enable;
    UINT8                     strict_wan;
    UINT8                     admission_required;
    UINT8                     admission_bridging_filter;
    t_MCPD_FILTER_EXCEPTION*  filter_list;
    UINT8                     flood_enable;  /* flood multicast data to all ports which under same bridge */
} t_MCPD_MLD_CONFIG;

typedef t_MCPD_RET_CODE (*func_cmp)(UINT8 const *, UINT8 const *);
typedef t_MCPD_RET_CODE (*func_chg_mfc)(UINT8 *, UINT8 *);
typedef t_MCPD_RET_CODE (*func_update_snooping_info)(t_MCPD_INTERFACE_OBJ *,
                                                     t_MCPD_GROUP_OBJ *,
                                                     t_MCPD_REP_OBJ *,
                                                     UINT8 *,
                                                     int,
                                                     t_MCPD_PKT_INFO *);
typedef t_MCPD_RET_CODE (*func_update_flooding_info)(t_MCPD_INTERFACE_OBJ *,
                                                     t_MCPD_GROUP_OBJ *,
                                                     t_MCPD_REP_OBJ *,
                                                     UINT8 *,
                                                     int,
                                                     t_MCPD_PKT_INFO *,
                                                     t_MCPD_FLOOD_TYPE);
typedef t_MCPD_RET_CODE (*func_update_rep_tmr)(t_MCPD_REP_OBJ *);
typedef t_MCPD_RET_CODE (*func_update_src_tmr)(t_MCPD_SRC_OBJ *);
typedef t_MCPD_RET_CODE (*func_krnl_update_ssm_filters)(t_MCPD_INTERFACE_OBJ *,
                                                       t_MCPD_GROUP_OBJ *,
                                                       UINT8 *,
                                                       t_MCPD_PKT_INFO *);
typedef void (*func_membership_query)(t_MCPD_INTERFACE_OBJ *,
                                      t_MCPD_GROUP_OBJ *,
                                      UINT8 *,
                                      unsigned short numsrc);
typedef t_MCPD_RET_CODE (*func_update_upstream_ssm)(t_MCPD_GROUP_OBJ *,
                                                    UINT8 *);
typedef t_MCPD_RET_CODE (*func_admission_control)(int msg_type,
                                                  int rxdev_ifi,
                                                  UINT8 *gp,
                                                  UINT8 *src,
                                                  UINT8 *rep,
                                                  unsigned short lan_tci,
                                                  const int *wan_vlans,
                                                  UINT8 rep_proto_ver,
                                                  int *p_data);
typedef t_MCPD_RET_CODE (*func_krnl_drop_membership)(t_MCPD_INTERFACE_OBJ *,
                                                     t_MCPD_GROUP_OBJ *);

#if defined(CONFIG_BCM_OVS_MCAST)
typedef struct mcpd_ovs_stats
{
    int hdr_length_mismatch;
    int data_length_mismatch;
    int msg_count;
    int msgtype_err;
    int datalen_err;
    int recv_errors;
    int partial_reads;
}t_mcpd_ovs_stats;

typedef struct mcpd_ovs_info_struct
{
    int sock_ovs;
    int sock_ovs_con;
    char *msg_data_buf;
    int sock_ovs_hi_prio;
    int sock_ovs_hi_prio_con;
    char *hi_prio_msg_data_buf;
    t_ovs_mcpd_brcfg_info brcfg;
    t_mcpd_ovs_stats stats;
    int tx_sock;
}t_mcpd_ovs_info;
#endif

typedef struct t_mcpd_router
{
    char                      config_file[MAX_PATH_LENGTH];
    t_MCPD_INTERFACE_OBJ     *interfaces;
    int                       sock_nl;
    char                     *sock_buff;
    int                       sock_igmp;
    int                       sock_ctl;
    int                       sock_ctl_con;
    t_MCPD_IGMP_CONFIG        igmp_config;
    unsigned int              vifiBits;
#ifdef SUPPORT_MLD
    int                       sock_mld;
    t_MCPD_MLD_CONFIG         mld_config;
    unsigned int              mifiBits;
#endif
#if defined(CONFIG_BCM_OVS_MCAST)
    t_mcpd_ovs_info           ovs_info;
#endif
    t_MCPD_PORT_MAX_GROUP     max_group_port_list[MAX_PORTS];
    func_cmp                  cmp_ip_obj_func[MCPD_PROTO_MAX];
    func_chg_mfc              chg_mfc_func[MCPD_PROTO_MAX];
    func_update_snooping_info update_snooping_info_func[MCPD_PROTO_MAX];
    func_update_flooding_info update_flooding_info_func[MCPD_PROTO_MAX];
    func_update_rep_tmr       update_rep_tmr_func[MCPD_PROTO_MAX];
    func_update_src_tmr       update_src_tmr_func[MCPD_PROTO_MAX];
    func_krnl_update_ssm_filters krnl_update_ssm_filters_func[MCPD_PROTO_MAX];
    func_membership_query     membership_query_func[MCPD_PROTO_MAX];
    func_update_upstream_ssm  update_upstream_ssm_func[MCPD_PROTO_MAX];
    func_admission_control    admission_control_func[MCPD_PROTO_MAX];
    func_krnl_drop_membership krnl_drop_membership_func[MCPD_PROTO_MAX];
} t_MCPD_ROUTER;

#define MCPD_ALLOC(x, y) mcpd_alloc(x, y)
#define MCPD_FREE(x, y)  mcpd_free(x, y)

#if defined(CONFIG_BCM_OVS_MCAST)
/* Drain the OVS to MCPD hi priority queue */
#define OVS_MCPD_HI_PRIO_RECV      0
#define OVS_MCPD_HI_PRIO_DRAIN     1

extern int ovs_mcpd_mcast_report_recvd;
int mcpd_ovs_hi_prio_socket_accept(void);
int mcpd_ovs_hi_prio_socket_receive(int drain);
int mcpd_ovs_hi_prio_input_run(int drain);
#endif
#endif /* __MCPD_H__ */
