/*
* <:copyright-BRCM:2011:proprietary:standard
* 
*    Copyright (c) 2011 Broadcom 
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
 * File Name  : common.c
 *
 * Description: Common APIs
 *
 ***************************************************************************/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <ctype.h>
#include <dirent.h>
#include <linux/if_addr.h>
#include <linux/if_vlan.h>
#include <bridgeutil.h>
#include "mcpd.h"
#include "common.h"
#include "bcmnet.h"
#include "sysutil_net.h"

extern t_MCPD_ROUTER mcpd_router;
extern t_MCPD_OBJ_TYPE mcpd_malloced_objs[MCPD_MAX_OBJ];
extern char mcpd_igmp_upstream_interface[BCM_MCAST_MAX_SRC_IF][IFNAMSIZ];
extern char mcpd_igmp_downstream_interface[BCM_MCAST_MAX_SRC_IF][IFNAMSIZ];
extern char mcpd_igmp_mcast_interface[BCM_MCAST_MAX_SRC_IF][IFNAMSIZ];
extern char mcpd_strict_wan_associations[BCM_MCAST_MAX_SRC_IF][IFNAMSIZ * 2 + 1];
#ifdef SUPPORT_MLD
extern char mcpd_mld_upstream_interface[BCM_MCAST_MAX_SRC_IF][IFNAMSIZ];
extern char mcpd_mld_downstream_interface[BCM_MCAST_MAX_SRC_IF][IFNAMSIZ];
extern char mcpd_mld_mcast_interface[BCM_MCAST_MAX_SRC_IF][IFNAMSIZ];
#endif
extern char mcpd_mcast_vlan[BCM_MCAST_MAX_SRC_IF][IFNAMSIZ + 6];

char mcpd_malloced_obj_names[MCPD_MAX_OBJ][24] = {{"IF_OBJ"},
                                                  {"INTERFACE_OBJ"},
                                                  {"IPV4_ADDR_OBJ"},
                                                  {"IPV6_ADDR_OBJ"},
                                                  {"IGMP_GRP_OBJ"},
                                                  {"IGMP_REP_OBJ"},
                                                  {"IGMP_SRC_OBJ"},
                                                  {"IGMP_SRC_REP_OBJ"},
                                                  {"IGMP_REP_SRC_OBJ"},
                                                  {"MLD_GRP_OBJ"},
                                                  {"MLD_REP_OBJ"},
                                                  {"MLD_SRC_OBJ"},
                                                  {"MLD_SRC_REP_OBJ"},
                                                  {"MLD_REP_SRC_OBJ"},
                                                  {"MCPD_EXCEPTION_OBJ"}};

void mcpd_init_mem_utility(void)
{
    int i;

    for(i = 0; i < MCPD_MAX_OBJ; i++)
	    mcpd_malloced_objs[i] = 0;

    return;
} /* mcpd_init_mem_utility */

void mcpd_display_mem_usage(FILE *stream)
{
    int i;

    fprintf(stream, "\nMCPD Object Memory Usage\n");
    for(i = 0; i < MCPD_MAX_OBJ; i++)
    {
        fprintf(stream, "%18s = %d\n", mcpd_malloced_obj_names[i],
                                       mcpd_malloced_objs[i]);
    }

    return;
} /* mcpd_init_mem_utility */

void *mcpd_alloc(int obj_type, int size)
{
    void *ptr = NULL;

    ptr = malloc(size);

    if(ptr)
	    mcpd_malloced_objs[obj_type]++;

    return ptr;
} /* mcpd_alloc */

void mcpd_free(int obj_type, void *ptr)
{
    if(ptr)
    {
        mcpd_malloced_objs[obj_type]--;
        free(ptr);
    }

    return;
} /* mcpd_free */

char * mcpd_ifindex_to_name(int sockfd, unsigned int ifindex, char *ifname)
{
    struct ifreq ifr;
    int status;

    memset(&ifr, 0, sizeof(struct ifreq));
    ifr.ifr_ifindex = ifindex;

    status = ioctl(sockfd, SIOCGIFNAME, &ifr);

    if (status < 0)
    {
        return NULL;
    }
    else
    {
        if(strlcpy(ifname,ifr.ifr_name,IFNAMSIZ) >= IFNAMSIZ)
            return NULL;
        else
            return ifname;
    }
} /* mcpd_ifindex_to_name */


int mcpd_ifname_to_index(int sockfd, unsigned int *ifindex, const char *ifname )
{
    struct ifreq ifr;

    if (NULL == ifname)
        return -1;

    memset(&ifr, 0, sizeof(struct ifreq));
    strlcpy(ifr.ifr_name, ifname, IFNAMSIZ);

    if (ioctl(sockfd, SIOCGIFINDEX, &ifr) < 0)
    {
        return -1;
    }

    *ifindex = ifr.ifr_ifindex;
    return 0;
}

t_MCPD_BOOL mcpd_is_wan_service_associated_with_bridge(t_MCPD_INTERFACE_OBJ *ifp_wan, t_MCPD_INTERFACE_OBJ *ifp_bridge)
{
  int i = 0;

  if (mcpd_router.igmp_config.strict_wan == 0) {
    return MCPD_TRUE;
  }

  for ( ; i < BCM_MCAST_MAX_SRC_IF ; i ++) {
    if ( ( mcpd_strict_wan_associations[i][0] != '\0' ) &&
         ( strstr(mcpd_strict_wan_associations[i], ifp_bridge->if_name)) && 
         ( strstr(mcpd_strict_wan_associations[i], ifp_wan->if_name)   ) ) {
      MCPD_TRACE(MCPD_TRC_INFO, "Yes: %s is assoc with %s", ifp_wan->if_name, ifp_bridge->if_name);
      return MCPD_TRUE;
    }
  }
  return MCPD_FALSE;
}

int mcpd_get_wan_mcast_config_vlan(char* if_name)
{
    int i = 0;
    char *pstr = NULL;
    int vlan = BCM_MCAST_INVALID_VID;

    for (i = 0; i < BCM_MCAST_MAX_SRC_IF; i++) 
    {
        if ((mcpd_mcast_vlan[i][0] != '\0') &&
            (strstr(mcpd_mcast_vlan[i], if_name) ||
             strstr(mcpd_mcast_vlan[i], "all"))) 
        {
            pstr = strstr(mcpd_mcast_vlan[i], ":");
            if (pstr)
            {
                pstr++;
                vlan = atoi(pstr);
                return vlan;
            }
        }
    }
    return vlan;
}

static int mcpd_check_interface_proto_type(t_MCPD_INTERFACE_OBJ *ifp, 
                                              t_MCPD_PROTO_TYPE proto_type)
{
    if (proto_type == MCPD_PROTO_IGMP)
    {
        return (ifp->proto_enable & MCPD_IPV4_MCAST_ENABLE);
    }
#ifdef SUPPORT_MLD    
    else if (proto_type == MCPD_PROTO_MLD)
    {
        return (ifp->proto_enable & MCPD_IPV6_MCAST_ENABLE);
    }
#endif
    return 0;
}

static int mcpd_addr_is_unspecified(t_MCPD_INTERFACE_OBJ *ifp, 
                                              t_MCPD_PROTO_TYPE proto_type)
{
    if (proto_type == MCPD_PROTO_IGMP)
    {
        return (ifp->if_addr.s_addr == 0);
    }
#ifdef SUPPORT_MLD     
    else if (proto_type == MCPD_PROTO_MLD)
    {
        return IN6_IS_ADDR_UNSPECIFIED(&ifp->if_addr6);
    }
#endif
    return 1;
}

void mcpd_get_wan_if_vlans(t_MCPD_INTERFACE_OBJ *ifp_in,
                           t_MCPD_PROTO_TYPE proto_type,
                           int vids[])
{
   t_MCPD_INTERFACE_OBJ *ifp = NULL;
   UINT32 idx = 0;
   int i, exists;

   /* Null safety guard for downstream interface pointer */
   if (!ifp_in)
       return;

   for(ifp = mcpd_router.interfaces; ifp; ifp = ifp->next)
   {
       if ((ifp->if_dir == MCPD_UPSTREAM) && mcpd_check_interface_proto_type(ifp, proto_type))
       {
           exists = 0;

           if((ifp_in->if_type & MCPD_IF_TYPE_ROUTED) &&
              (ifp->if_type & MCPD_IF_TYPE_ROUTED) &&
              (ifp->if_index != 0) &&
              (!mcpd_addr_is_unspecified(ifp, proto_type)) &&
              (mcpd_is_wan_service_associated_with_bridge(ifp, ifp_in) == MCPD_TRUE))
           {
               exists = 1;
           }

           if((ifp_in->if_type & MCPD_IF_TYPE_BRIDGED) &&
              (ifp->if_type & MCPD_IF_TYPE_BRIDGED) &&
              (MCPD_TRUE == mcpd_is_bridge_member(ifp_in->if_name, ifp->if_index)))
           {
               exists = 1;
           }

           if (exists && (ifp->vid != BCM_MCAST_INVALID_VID))
           {
               /* Deduplicate VLAN IDs before inserting into array */
               for (i = 0; i < (int)idx; i++)
               {
                   if (vids[i] == ifp->vid)
                   {
                       exists = 0;
                       break;
                   }
               }

               if (exists)
               {
                   /* Array bounds check BEFORE write to prevent buffer overflow */
                   if (idx >= BCM_MCAST_MAX_SRC_IF)
                   {
                       MCPD_TRACE(MCPD_TRC_ERR,
                           "mcpd_get_wan_if_vlans: exceeded BCM_MCAST_MAX_SRC_IF (%d) "
                           "active upstream WAN VLANs for %s; VLAN %d and any "
                           "further WAN VLANs will be ignored in admission control",
                           BCM_MCAST_MAX_SRC_IF, ifp_in->if_name, ifp->vid);
                       MCPD_ASSERT(0);
                       break;
                   }
                   vids[idx++] = ifp->vid;
               }
           }
       }
   }
}

void mcpd_update_wan_info(t_MCPD_INTERFACE_OBJ *ifp_in, 
                                    t_MCPD_PROTO_TYPE proto_type,
                                    t_MCPD_RET_CODE admitted,
                                    int admit_vlan,
                                    t_MCPD_WAN_INFO_ARRAY wan_info)
{
   t_MCPD_INTERFACE_OBJ *ifp = NULL;
   UINT32 idx = 0;

   for(ifp = mcpd_router.interfaces; ifp; ifp = ifp->next)
   {                           
       if ((ifp->if_dir == MCPD_UPSTREAM) && mcpd_check_interface_proto_type(ifp, proto_type))
       {               
           /* add entries for routed and bridge upstream interfaces 
              according to the downstream interface type */
           if((ifp_in->if_type & MCPD_IF_TYPE_ROUTED) &&
              (ifp->if_type & MCPD_IF_TYPE_ROUTED) &&
              (ifp->if_index != 0) &&
              (!mcpd_addr_is_unspecified(ifp, proto_type)) &&
              (mcpd_is_wan_service_associated_with_bridge(ifp, ifp_in) == MCPD_TRUE))
           {
                /*admission_required not set, or admission_control checking passed*/
               if (admitted != MCPD_RET_GENERR)
               {
                    wan_info[idx].ifi = ifp->if_index;
                    wan_info[idx].if_ops = MCPD_IF_TYPE_ROUTED;
                    wan_info[idx].mcast_vlan = mcpd_get_wan_mcast_config_vlan(ifp->if_name);
                    /*wan mcast vlan not set*/
                    if (wan_info[idx].mcast_vlan == BCM_MCAST_INVALID_VID)
                    {
                        if (admitted == MCPD_RET_OK)
                        {
                            wan_info[idx].mcast_vlan = admit_vlan;
                        }
                    }
                   
                    MCPD_TRACE(MCPD_TRC_INFO, "WAN name=%s, proto_type=%d, admitted=%d, mcast_vlan=%x",
                                              ifp->if_name, proto_type, admitted, wan_info[idx].mcast_vlan);
               }
               
               idx++;
               if(idx >= BCM_MCAST_MAX_SRC_IF) 
               {
                   MCPD_ASSERT(0);
                   break;
               }
           }

           if((ifp_in->if_type & MCPD_IF_TYPE_BRIDGED) &&
              (ifp->if_type & MCPD_IF_TYPE_BRIDGED) &&
              (MCPD_TRUE == mcpd_is_bridge_member(ifp_in->if_name, ifp->if_index)))
           {
                /*admission_required not set, or admission_control is passed*/
               if (admitted != MCPD_RET_GENERR)
               {
                    wan_info[idx].ifi = ifp->if_index;
                    wan_info[idx].if_ops = MCPD_IF_TYPE_BRIDGED;
                    wan_info[idx].mcast_vlan = mcpd_get_wan_mcast_config_vlan(ifp->if_name);
                    /*wan mcast vlan not set*/
                    if (wan_info[idx].mcast_vlan == BCM_MCAST_INVALID_VID)
                    {
                        if (admitted == MCPD_RET_OK)
                        {
                            wan_info[idx].mcast_vlan = admit_vlan;
                        }
                    }

                    MCPD_TRACE(MCPD_TRC_INFO, "WAN name=%s, proto_type=%d, admitted=%d, mcast_vlan=%x",
                                              ifp->if_name, proto_type, admitted, wan_info[idx].mcast_vlan);
               }
               
               idx++;
               if(idx >= BCM_MCAST_MAX_SRC_IF) 
               {
                   MCPD_ASSERT(0);
                   break;
               }
           }
       }
   }
}


/* go through all services
 * Is the service a WAN service associated with the bridge?
 * Does the WAN service have IGMP enabled?
 * As long as there is one IGMP-enabled WAN service which is a member of the bridge --> SUCCESS
 */
t_MCPD_BOOL mcpd_is_bridge_associated_with_proxy_wan_service (t_MCPD_INTERFACE_OBJ *ifp_bridge, int proto)
{
  t_MCPD_INTERFACE_OBJ *ifp_wan = mcpd_router.interfaces;
  int proxyFlag = 0;

  if (proto == MCPD_PROTO_IGMP) {
    proxyFlag = MCPD_IGMP_PROXY_ENABLE;
  }
#ifdef SUPPORT_MLD
  else if (proto == MCPD_PROTO_MLD) {
    proxyFlag = MCPD_MLD_PROXY_ENABLE;
  }
#endif
  else {
    return MCPD_FALSE;
  }

  for ( ; ifp_wan; ifp_wan = ifp_wan->next)
  {
    
    if ((ifp_wan->if_dir & MCPD_UPSTREAM) &&
        (ifp_wan->if_type & MCPD_IF_TYPE_ROUTED) &&
        ( mcpd_is_wan_service_associated_with_bridge (ifp_wan, ifp_bridge) == MCPD_TRUE) &&
        ( ifp_wan->proto_enable & proxyFlag) ) {
      MCPD_TRACE(MCPD_TRC_INFO, "Yes: %s is %s Proxy enabled and assoc with %s", ifp_wan->if_name, 
                                                                                 (proto == MCPD_PROTO_IGMP) ? "IGMP" : "MLD",
                                                                                 ifp_bridge->if_name);
      return MCPD_TRUE;
    }
  }
  
  MCPD_TRACE(MCPD_TRC_INFO, "No: Bridge %s has no %s Proxy enabled WAN services", ifp_bridge->if_name,
                                                                                  (proto == MCPD_PROTO_IGMP) ? "IGMP" : "MLD");
  return MCPD_FALSE;
}

/* Query is allowed only if proxy is enabled on the WAN service */
t_MCPD_BOOL mcpd_is_query_allowed(t_MCPD_INTERFACE_OBJ *ifp,
                                  t_MCPD_PROTO_TYPE prototype)
{
   enum e_multicast_query_mode eQueryMode = mcpd_get_mcast_query_mode();

   if ((eQueryMode == MULTICAST_QUERY_MODE_ROUTED &&
        mcpd_is_bridge_associated_with_proxy_wan_service(ifp, prototype)) ||
       (eQueryMode == MULTICAST_QUERY_MODE_ALL))
   {
       return MCPD_TRUE;
   }
   return MCPD_FALSE;
}

int mcpd_mcast_interface_lookup(char *s, t_MCPD_PROTO_TYPE proto)
{
    int interface;
    for (interface = 0; interface < BCM_MCAST_MAX_SRC_IF; interface++)
    {
        if ( proto != MCPD_PROTO_MLD )
        {
            if (0 == strncmp(s, mcpd_igmp_mcast_interface[interface], IFNAMSIZ))
            {
               return MCPD_TRUE;
            }
        }
#ifdef SUPPORT_MLD
        if ( proto != MCPD_PROTO_IGMP )
        {
            if (0 == strncmp(s, mcpd_mld_mcast_interface[interface], IFNAMSIZ))
            {
               return MCPD_TRUE;
            }
        }
#endif
    }
    return MCPD_FALSE;

} /* mcpd_mcast_interface_lookup */

int mcpd_upstream_interface_lookup(char *s, t_MCPD_PROTO_TYPE proto)
{
    int interface;
    for (interface = 0; interface < BCM_MCAST_MAX_SRC_IF; interface++)
    {
        if ( proto != MCPD_PROTO_MLD )
        {
            if (0 == strncmp(s, mcpd_igmp_upstream_interface[interface], IFNAMSIZ))
            {
               return MCPD_TRUE;
            }
        }
#ifdef SUPPORT_MLD
        if ( proto != MCPD_PROTO_IGMP )
        {
            if (0 == strncmp(s, mcpd_mld_upstream_interface[interface], IFNAMSIZ))
            {
               return MCPD_TRUE;
            }
        }
#endif
    }
    return MCPD_FALSE;
} /* mcpd_upstream_interface_lookup */

int mcpd_downstream_interface_lookup(char *s, t_MCPD_PROTO_TYPE proto)
{
    int interface;
    for (interface = 0; interface < BCM_MCAST_MAX_SRC_IF; interface++)
    {
        if ( proto != MCPD_PROTO_MLD )
        {
            if (0 == strncmp(s, mcpd_igmp_downstream_interface[interface], IFNAMSIZ))
            {
               return MCPD_TRUE;
            }
        }
#ifdef SUPPORT_MLD
        if ( proto != MCPD_PROTO_IGMP )
        {
            if (0 == strncmp(s, mcpd_mld_downstream_interface[interface], IFNAMSIZ))
            {
               return MCPD_TRUE;
            }
        }
#endif
    }
    return MCPD_FALSE;
} /* mcpd_downstream_interface_lookup */


unsigned short mcpd_in_cksum(unsigned short *addr, unsigned int len)
{
    unsigned int nleft = len;
    unsigned int sum = 0;
    unsigned short *w = addr;
    unsigned short sum16 = 0;

    while (nleft > 1) {
        sum += *w++;
        nleft -= 2;
    }
    if (nleft == 1) {
        *(unsigned char*)(&sum16) = *(unsigned char*)w;
        sum += sum16;
    }

    // Fold 32-bit sum to 16 bits
    while (sum >> 16) {
        sum = (sum >> 16) + (sum & 0xffff);
    }
    sum16 = (unsigned short)(sum & 0xFFFF);
    return ~sum16;
} /*mcpd_in_cksum */

static char *mcpd_get_name(char *p)
{
    /* Extract <name> from nul-terminated string
     * format <  name>: after leading whitespace.
     * NULL is returned if ':' is not found or name 
     * is larger than IFNAMSIZ
     */
    char *nameend;
    char *namestart = p;

    /* move past initial whitespace */
    while ((*namestart == ' ') || (*namestart == '\t'))
    {
        namestart++;
    }
    
    nameend = namestart;
    while(*nameend && !(*nameend == ':' || isspace(*nameend)) )
    {
        nameend++;
    }

    if (*nameend == ':')
    {
        if( (nameend - namestart) > IFNAMSIZ)
        {
            return NULL;
        }
        *nameend = '\0';
        return namestart;
    }
    else
    {
        return NULL;
    }
}

static int read_sysfs_vlan_id(const char *ifname)
{
    char sys_path[256];
    FILE *fp;
    int vid = -1;

    snprintf(sys_path, sizeof(sys_path), "/sys/class/net/%s/vlan_id", ifname);
    fp = fopen(sys_path, "r");
    if (fp)
    {
        if (fscanf(fp, "%d", &vid) == 1)
        {
            fclose(fp);
            if (vid >= 0 && vid < MCPD_UNTAGGED_VID)
            {
                return vid;
            }
        }
        else
        {
            fclose(fp);
        }
    }
    return -1;
}

static int mcpd_check_vlan_device(int sockfd, const char *ifname)
{
    struct vlan_ioctl_args vlan_args;
    int vid;

    if (!ifname || *ifname == '\0')
    {
        return -1;
    }

    /* 1. Query SIOCGIFVLAN ioctl GET_VLAN_VID_CMD */
    memset(&vlan_args, 0, sizeof(vlan_args));
    vlan_args.cmd = GET_VLAN_VID_CMD;
    strlcpy(vlan_args.device1, ifname, sizeof(vlan_args.device1));
    if (ioctl(sockfd, SIOCGIFVLAN, &vlan_args) == 0)
    {
        vid = vlan_args.u.VID;
        if (vid >= 0 && vid < MCPD_UNTAGGED_VID)
        {
            return vid;
        }
    }

    /* 2. Read /sys/class/net/<ifname>/vlan_id */
    vid = read_sysfs_vlan_id(ifname);
    if (vid >= 0)
    {
        return vid;
    }

    return -1;
}

#define MCPD_MAX_VLAN_SEARCH_DEPTH 3

static int mcpd_get_vlan_id_recursive(int sockfd, const char *ifname, int depth)
{
    char sys_path[256];
    DIR *dir;
    struct dirent *entry;
    int vid;

    if (!ifname || *ifname == '\0' || depth > MCPD_MAX_VLAN_SEARCH_DEPTH)
    {
        return -1;
    }

    /* 1. Check if this interface itself is a VLAN device */
    vid = mcpd_check_vlan_device(sockfd, ifname);
    if (vid >= 0)
    {
        return vid;
    }

    /* 2. Bridge interfaces represent L2/L3 bridges. Their sysfs lower_* entries
     * are member ports (e.g. veip0.v.100 attached to br0), not stacked protocol
     * encapsulation layers. Do not recurse into member ports of a bridge.
     */
    if (mcpd_is_bridge((char *)ifname))
    {
        return -1;
    }

    /* 2. Traverse parent (lower) devices in sysfs.
     * Handles stacked interfaces (e.g. PPP over VLAN or PPP over Ethernet over VLAN)
     * by checking the parent interface, and if needed, the parent's parent interface.
     */
    snprintf(sys_path, sizeof(sys_path), "/sys/class/net/%s", ifname);
    dir = opendir(sys_path);
    if (dir != NULL)
    {
        while ((entry = readdir(dir)) != NULL)
        {
            if (strncmp(entry->d_name, "lower_", 6) == 0)
            {
                const char *lower_ifname = entry->d_name + 6;

                vid = mcpd_get_vlan_id_recursive(sockfd, lower_ifname, depth + 1);
                if (vid >= 0)
                {
                    closedir(dir);
                    return vid;
                }
            }
        }
        closedir(dir);
    }

    return -1;
}

int mcpd_get_vlan_id_from_ifname(int sockfd, const char *ifname)
{
    int vid;
    int close_sock = 0;

    if (!ifname || *ifname == '\0')
    {
        return MCPD_UNTAGGED_VID;
    }

    if (sockfd < 0)
    {
        sockfd = socket(PF_INET, SOCK_DGRAM, 0);
        if (sockfd < 0)
        {
            return MCPD_UNTAGGED_VID;
        }
        close_sock = 1;
    }

    vid = mcpd_get_vlan_id_recursive(sockfd, ifname, 0);

    if (close_sock)
    {
        close(sockfd);
    }

    return (vid >= 0) ? vid : MCPD_UNTAGGED_VID;
}

t_MCPD_IFINFO_OBJ *mcpd_get_ifinfo(short flags, short unflags)
{
    char *p;
    t_MCPD_IFINFO_OBJ *ifp, *ifprev, *list;
    struct sockaddr *psa;
    struct ifreq ifr;
    int sockfd;
    int err;
#ifdef SUPPORT_MLD
    int sockfd6;
    struct sockaddr_in6 psa6;
    int err6;
#endif /* SUPPORT_MLD */
    int wan_bridge_if;
    FILE *fh;
    char line[512];
    unsigned int ifIndex;
    int haveRoutedInterface = 0;

    sockfd = socket(PF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
    {
        MCPD_TRACE(MCPD_TRC_ERR, "can't open ipv4 socket");
        return NULL;
    }

#ifdef SUPPORT_MLD
    sockfd6 = socket(PF_INET6, SOCK_DGRAM, 0);
    if (sockfd6 < 0)
    {
        MCPD_TRACE(MCPD_TRC_ERR, "can't open ipv6 socket");
        close(sockfd);
        return NULL;
    }
#endif

    fh = fopen(_PATH_PROCNET_DEV, "r");
    if (NULL == fh)
    {
        MCPD_TRACE(MCPD_TRC_ERR, "unable to get interface list");
        close(sockfd);
#ifdef SUPPORT_MLD
        close(sockfd6);
#endif
        return NULL;
    }

    list = ifp = ifprev = NULL;
    while ( fgets(line, sizeof(line), fh) ) 
    {
        p = mcpd_get_name(line);
        if (NULL == p)
        {
            continue;
        }

        if (mcpd_ifname_to_index(sockfd, &ifIndex, p) < 0 )
        {
            continue;
        }
        wan_bridge_if = MCPD_FALSE;

        /* not a downstream interface and not a mcast source interface - ignore */
        if((mcpd_downstream_interface_lookup(p, MCPD_PROTO_MAX) == MCPD_FALSE) &&
            (mcpd_mcast_interface_lookup(p, MCPD_PROTO_MAX) == MCPD_FALSE))
        {
            continue;
        }
        
        memset(&ifr, 0, sizeof(struct ifreq));
        strlcpy(ifr.ifr_name, p, IFNAMSIZ);
        err = ioctl(sockfd, SIOCGIFADDR, (void*)&ifr);
        psa = &ifr.ifr_ifru.ifru_addr;
#ifdef SUPPORT_MLD
        memset(&psa6, 0, sizeof(struct sockaddr_in6));
        err6 = mcpd_get_ipv6_addr_by_ifidx(ifIndex, &psa6);
        if (err6 < 0)
            MCPD_TRACE(MCPD_TRC_LOG, "error can't get ip addr by idx = %d", ifIndex);
#endif

        /*it is mcast interface which configed in mcpd.conf*/
        if (mcpd_mcast_interface_lookup(p, MCPD_PROTO_MAX) == MCPD_TRUE)
        {
           if ( ((err < 0) || (psa->sa_family != AF_INET))
#ifdef SUPPORT_MLD
                && ((err6 < 0) || (psa6.sin6_family != AF_INET6))
#endif
              )
           {
              if (MCPD_TRUE == mcpd_wan_is_bridge_member(ifIndex))
              {
                 short ifflags = mcpd_get_interface_flags(p);
                 if ( ifflags & IFF_RUNNING )
                 {
                     wan_bridge_if = MCPD_TRUE;
                 }
                 else
                 {
                     continue;
                 }
              }
              else 
              {
                 continue;
              }
               
           }
           else
           {
              /* WAN interface with either a V4 or V6 IP must be
                 listed as an mcast interface for MCPD to learn it */
              if ( ( MCPD_FALSE == mcpd_mcast_interface_lookup(p, MCPD_PROTO_MAX)) &&
                   ( MCPD_FALSE == mcpd_upstream_interface_lookup(p, MCPD_PROTO_MAX)) )
              {
                 continue;
              }
              haveRoutedInterface = 1;
           }
        }
        else /*it is snooping interface which configed in mcpd.conf*/
        {
           if ( 0 == mcpd_is_bridge(p))
           {
               continue;
           }
           wan_bridge_if = mcpd_bridge_includes_wan_interface(p);
        }

        err = ioctl(sockfd, SIOCGIFFLAGS, (void*)&ifr);
        if (err == -1)
        {
            continue;
        }

        if (((ifr.ifr_flags & flags) != flags) ||
            ((ifr.ifr_flags & unflags) != 0))
        {
            continue;
        }

        ifp = (t_MCPD_IFINFO_OBJ *) malloc(sizeof(*ifp));
        if (ifp)
        {
            memset(ifp, 0, sizeof(t_MCPD_IFINFO_OBJ));
            ifp->index = ifIndex;
            strlcpy(ifp->name, ifr.ifr_name, IFNAMSIZ);
            memcpy(&ifp->addr, psa, sizeof(*psa));
#ifdef SUPPORT_MLD
            memcpy(&ifp->addr6, &psa6, sizeof(struct sockaddr_in6));
#endif
            if(wan_bridge_if == MCPD_TRUE ||
               haveRoutedInterface == 0)
            {
                ifp->iftype = MCPD_IF_TYPE_BRIDGED;
            }
            else
            {
               ifp->iftype = MCPD_IF_TYPE_ROUTED;
            }

            ifp->next = NULL;

            if (list == NULL)
                list = ifp;

            if (ifprev != NULL)
                ifprev->next = ifp;

            ifprev = ifp;
        }
    }

#if defined(MCPD_ASSOCIATE_DS_TO_ALL_UP)
    for(ifp = list; ifp != NULL; ifp = ifp->next)
    {   
       /* downstream interface needs to be associated
          with a routed interface if a routed upstream interface 
          is present */
       if (mcpd_downstream_interface_lookup(ifp->name, MCPD_PROTO_MAX))
       {
          if (haveRoutedInterface)
          {
              ifp->iftype |= MCPD_IF_TYPE_ROUTED;
          }
       }
    }
#endif

    close(sockfd);
#ifdef SUPPORT_MLD
    close(sockfd6);
#endif
    fclose(fh);

    return list;
} /* mcpd_get_ifinfo */

void mcpd_free_ifinfo(t_MCPD_IFINFO_OBJ *ifl)
{
    t_MCPD_IFINFO_OBJ *ifp = ifl;

    while (ifp)
    {
        ifl = ifp;
        ifp = ifp->next;
        free(ifl);
    }

    return;
} /* mcpd_free_ifinfo */

void mcpd_display_interface_list(FILE *stream)
{
    t_MCPD_IFINFO_OBJ *if_info_list, *ifp;
    struct sockaddr_in *sa_addr;
    char ip_str[INET_ADDRSTRLEN];
#ifdef SUPPORT_MLD
    struct sockaddr_in6 *sa_addr6;
    char ip6_str[INET6_ADDRSTRLEN];
#endif

    if (!stream)
        return;

    fprintf(stream, "\nMCPD Interface List Info\n");
    if_info_list = mcpd_get_ifinfo(IFF_MULTICAST, IFF_LOOPBACK);
    if (!if_info_list)
    {
        fprintf(stream, "  No interface found\n");
        return;
    }

    for (ifp = if_info_list; ifp != NULL; ifp = ifp->next)
    {
        int vid = mcpd_get_vlan_id_from_ifname(-1, ifp->name);
        if (vid < 0)
        {
            vid = MCPD_UNTAGGED_VID;
        }

        sa_addr = (struct sockaddr_in *)&ifp->addr;
        inet_ntop(AF_INET, &sa_addr->sin_addr, ip_str, sizeof(ip_str));

#ifdef SUPPORT_MLD
        sa_addr6 = (struct sockaddr_in6 *)&ifp->addr6;
        inet_ntop(AF_INET6, &sa_addr6->sin6_addr, ip6_str, sizeof(ip6_str));

        fprintf(stream, "  Interface: %-15s Index: %-3d VID: %-4d Type: %-7s IPv4: %-15s IPv6: %s\n",
                ifp->name,
                ifp->index,
                vid,
                (ifp->iftype & MCPD_IF_TYPE_ROUTED) ? "Routed" : "Bridged",
                ip_str,
                ip6_str);
#else
        fprintf(stream, "  Interface: %-15s Index: %-3d VID: %-4d Type: %-7s IPv4: %s\n",
                ifp->name,
                ifp->index,
                vid,
                (ifp->iftype & MCPD_IF_TYPE_ROUTED) ? "Routed" : "Bridged",
                ip_str);
#endif
    }

    mcpd_free_ifinfo(if_info_list);
}

short mcpd_get_interface_flags(char *ifname)
{
    struct ifreq ifr;
    int sockfd, err;

    sockfd = socket(PF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
        return -1;

    strlcpy(ifr.ifr_name, ifname, IFNAMSIZ);
    
    err = ioctl(sockfd, SIOCGIFFLAGS, (void*)&ifr);

    close(sockfd);

    if (err == -1)
        return -1;

    return ifr.ifr_flags;
} /* mcpd_get_interface_flags */

short mcpd_set_interface_flags(char *ifname, short flags)
{
    struct ifreq ifr;
    int sockfd, err;

    sockfd = socket(PF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
         return -1;

    strlcpy(ifr.ifr_name, ifname, IFNAMSIZ);
    ifr.ifr_flags = flags;

    err = ioctl(sockfd, SIOCSIFFLAGS, (void*)&ifr);

    close(sockfd);

    if (err == -1)
        return -1;

    return 0;
} /* mcpd_set_interface_flags */

int mcpd_get_interface_mtu(char *ifname)
{
    struct ifreq ifr;
    int sockfd, err;

    sockfd = socket(PF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
        return -1;

    strlcpy(ifr.ifr_name, ifname, IFNAMSIZ);
    
    err = ioctl(sockfd, SIOCGIFMTU, (void*)&ifr);

    close(sockfd);

    if (err == -1)
        return -1;

    return ifr.ifr_mtu;
} /* mcpd_get_interface_mtu */

int mcpd_is_valid_ipaddr(char *ifname)
{
    struct sockaddr *psa;
    struct ifreq ifr;
    int sockfd;
    int err;
    struct sockaddr_in *psin;

    sockfd = socket(PF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
        return MCPD_FALSE;

    strlcpy(ifr.ifr_name, ifname, IFNAMSIZ);
    
    err = ioctl(sockfd, SIOCGIFADDR, (void*)&ifr);
    psa = &ifr.ifr_ifru.ifru_addr;

    if (err == -1 || psa->sa_family != AF_INET || psa->sa_family != PF_INET)
    {
        MCPD_TRACE(MCPD_TRC_LOG, "can't get Addr");
        close(sockfd);
        return MCPD_FALSE;
    }
    close(sockfd);

    psin = (struct sockaddr_in *)psa;

    if(0 == psin->sin_addr.s_addr)
        return MCPD_FALSE;
    else
        return MCPD_TRUE;
} /* mcpd_is_valid_ipaddr */

/** Get all WAN interfaces in the bridge
 *
 * @param *brName         (IN) Bridge
 *
 * @param ifindices[]     (OUT) WAN If Indices array
 * 
 * @param wancnt          (OUT) Number of WAN ifindices
 * 
 * @return 0 - Success, -1 - Otherwise
 *
 */
int mcpd_get_bridge_wan_interfaces(char *brname, 
                                   int ifindices[], 
                                   unsigned int *wancnt)
{
    int rt;

    rt = br_util_get_bridge_wan_interfaces(brname, ifindices, wancnt);
#if defined(CONFIG_BCM_OVS_MCAST)
   if (rt || wancnt == 0) 
   {
       /* Check if this is a OVS bridge and the WAN interface is
          part of ovs bridge */
       rt = mcpd_ovs_get_bridge_wan_interfaces(brname, ifindices, wancnt);
   }
#endif
   return rt;
}

/** Check if the input bridge contains a WAN interface
 *
 * @param *brName         (IN) Bridge
 *
 * @return TRUE - Bridge contains WAN interface
 *         FALSE - Bridge does not contain WAN interface
 *
 */
int mcpd_bridge_includes_wan_interface(char *brname)
{
   int          ifindices[BRIDGE_MAX_IFS];
   unsigned int wancnt = BRIDGE_MAX_IFS;
   char         ifname[IFNAMSIZ];
   int          rt;
   unsigned int wanidx;

   rt = mcpd_get_bridge_wan_interfaces(brname, ifindices, &wancnt);

   if ((0 == rt) && (wancnt > 0 ))
   {
      for ( wanidx = 0; wanidx < wancnt; wanidx++ )
      {
         int i;
         if (NULL == mcpd_ifindex_to_name(mcpd_router.sock_igmp, ifindices[wanidx], ifname))
         {
            continue;
         }

         /* if the bridge port is listed as a proxy interface then ignore it */
         for(i = 0; i < BCM_MCAST_MAX_SRC_IF; i++)
         {
            /* proxy enabled. so routed interface ex: ppp part of bridge */
            if(0 == strncmp(ifname, mcpd_igmp_upstream_interface[i], IFNAMSIZ))
            {
                break;
            }
         }
         if (i < BCM_MCAST_MAX_SRC_IF)
         {
            continue;
         }

#ifdef SUPPORT_MLD
         for(i = 0; i < BCM_MCAST_MAX_SRC_IF; i++)
         {
            if (strlen(mcpd_mld_upstream_interface[i]) > 1) 
            {
               if(0 == strncmp(ifname, 
                               mcpd_mld_upstream_interface[i], IFNAMSIZ))
               {
                  break;
               }
            }
         }
         if (i < BCM_MCAST_MAX_SRC_IF)
         {
            continue;
         }
#endif
         /* if the bridge port has a valid ip address ignore it */
         if(MCPD_TRUE == mcpd_is_valid_ipaddr(ifname)) 
         {
            continue;
         }

         /* WAN bridge found */
         return MCPD_TRUE;
      }
   }
   return MCPD_FALSE;
} /* mcpd_bridge_includes_wan_interface */

/** Check if the ifindex belongs to any of the bridges
 *  in the input array
 *
 * @param *ifindex         (IN) Port Ifindex
 * 
 * @param brifindices[]    (IN) Array of bridge ifindices
 * 
 * @param numbr            (IN) number of bridges in array
 *   
 * @return TRUE  - ifindex belongs to one of the input bridges
 *         FALSE - ifindex does not belong to any of the input
 *                 bridges
 *
 */
int mcpd_is_ifindex_bridge_member(int brifindices[], int numbr, int ifindex)
{
    int bridx;
    char         brname[IFNAMSIZ];
    int          ret = MCPD_FALSE;

    for ( bridx = 0; bridx < numbr; bridx++ )
    {
        if (NULL == mcpd_ifindex_to_name(mcpd_router.sock_igmp, brifindices[bridx], brname))
        {
            MCPD_TRACE(MCPD_TRC_ERR, "Error retrieving name for ifindex %d",
                       brifindices[bridx]);
            continue;
        }

        ret = mcpd_is_bridge_member(brname, ifindex);
        if ( ret == MCPD_TRUE )
        {
            break;
        }
    }
    return ret;
}

/** Check if the input wan ifindex belongs to any bridge
 *
 * @param *ifindex         (IN) WAN Ifindex
 * 
 * @return TRUE  - WAN belongs to a bridge
 *         FALSE - WAN does not belong to a bridge
 *
 */
int mcpd_wan_is_bridge_member(int ifindex)
{
   int          ifindices[BCM_MCAST_MAX_SRC_IF];
   unsigned int numbr = BCM_MCAST_MAX_SRC_IF;
   int          rt;
   int          membership_found = MCPD_FALSE;

   rt = br_util_get_bridges(ifindices, &numbr);

   if ( (0 == rt) && (numbr > 0) )
   {
       membership_found = mcpd_is_ifindex_bridge_member(ifindices, numbr, ifindex);
   }

#if defined(CONFIG_BCM_OVS_MCAST)
   if (!membership_found) 
   {
       /* Check if ifindex is part of OvS bridges */
       numbr = 0;
       rt = mcpd_ovs_get_bridges(ifindices, &numbr);

       if ( (0 == rt) && (numbr > 0) )
       {
           membership_found = mcpd_is_ifindex_bridge_member(ifindices, numbr, ifindex);
       }
   }
#endif

   return membership_found;
} /* mcpd_wan_is_bridge_member */

/** Get all the ports in the bridge
 *
 * @param *brName         (IN) Bridge
 * 
 * @param ifindices[]     (OUT) port ifindices array
 * 
 * @param num             (OUT) number of ports
 *   
 * @return 0 - Success, -1 - Otherwise
 *
 */
int mcpd_get_bridge_members(char *brName, 
                            int ifindices[], 
                            unsigned int *numprt)
{
   int rt;

   rt = br_util_get_bridge_port_interfaces(brName, ifindices, numprt);
#if defined(CONFIG_BCM_OVS_MCAST)
   if (rt || *numprt == 0) 
   {
       /* Check if this is a OvS bridge. If then get OvS bridge members */
       rt = mcpd_ovs_get_bridge_port_interfaces(brName, ifindices, numprt);
   }
#endif
   return rt;
}

/** Check if the port belongs to the bridge
 *
 * @param *brName         (IN) Bridge
 * 
 * @param *ifIndex        (IN) port ifindex
 *  
 * @return TRUE - Port belongs to the bridge
 *         FALSE - Port does not belong to the bridge
 *
 */
int mcpd_is_bridge_member(char *brName, int ifIndex)
{
   int          ifindices[BRIDGE_MAX_IFS];
   unsigned int numprt = BRIDGE_MAX_IFS;
   int          rt;
   unsigned int prtidx;

   rt = mcpd_get_bridge_members(brName, ifindices, &numprt);

   if ( (0 == rt) && (numprt > 0) )
   {
      for( prtidx = 0; prtidx < numprt; prtidx++ )
      {
         if (ifIndex == ifindices[prtidx])
         {
            return MCPD_TRUE;
         }
      }
   }
   return MCPD_FALSE;
} /* mcpd_is_bridge_member */


/** Check if the input interface is a bridge
 *
 * @param *ifname         (IN) Interface name
 * 
 * @return TRUE - Interface is a bridge
 *         FALSE - Interface is not a bridge
 *
 */
int mcpd_is_bridge(char *ifname)
{
#if defined(CONFIG_BCM_OVS_MCAST)
   return (br_util_is_bridge(ifname) || mcpd_is_ovs_bridge(ifname, NULL));
#else
   return (br_util_is_bridge(ifname));
#endif
}

void mcpd_config_bridge_to_igmp_dowstreamif(void)
{
	unsigned int numbr = BCM_MCAST_MAX_SRC_IF;
	int i = 0;
	int rt;
	int ifindices[BCM_MCAST_MAX_SRC_IF];
	char brname[IFNAMSIZ]; 
	
	rt = br_util_get_bridges(ifindices, &numbr);

	if ( (rt == 0) && (numbr > 0) )
	{
		for (i = 0; i < numbr; i++)
		{		
			if (NULL == mcpd_ifindex_to_name(mcpd_router.sock_igmp, ifindices[i], brname))
			{
				MCPD_TRACE(MCPD_TRC_ERR, "Error retrieving name for ifindex %d", ifindices[i]);
				continue;
			}
			else
			{
				strlcpy(mcpd_igmp_downstream_interface[i], brname, IFNAMSIZ);
			}
		}
	}
}

#ifdef SUPPORT_MLD
void mcpd_config_bridge_to_mld_dowstreamif(void)
{
	unsigned int numbr = BCM_MCAST_MAX_SRC_IF;
	int i = 0;
	int rt;
	int ifindices[BCM_MCAST_MAX_SRC_IF];
	char brname[IFNAMSIZ]; 
	
	rt = br_util_get_bridges(ifindices, &numbr);

	if ( (rt == 0) && (numbr > 0) )
	{
		for (i = 0; i < numbr; i++)
		{
			if (NULL == mcpd_ifindex_to_name(mcpd_router.sock_igmp, ifindices[i], brname))
			{
				MCPD_TRACE(MCPD_TRC_ERR, "Error retrieving name for ifindex %d", ifindices[i]);
				continue;
			}
			else
			{
				strlcpy(mcpd_mld_downstream_interface[i], brname, IFNAMSIZ);
			}
		}
	}
}

void mcpd_print_ipv6_addr(struct in6_addr *addr6, FILE *stream)
{
    fprintf(stream, "\n\t%04x:%04x:%04x:%04x:%04x:%04x:%04x:%04x\n", 
            ntohs(addr6->s6_addr16[0]), ntohs(addr6->s6_addr16[1]),
            ntohs(addr6->s6_addr16[2]), ntohs(addr6->s6_addr16[3]),
            ntohs(addr6->s6_addr16[4]), ntohs(addr6->s6_addr16[5]),
            ntohs(addr6->s6_addr16[6]), ntohs(addr6->s6_addr16[7]));

    return;
} /* mld_print_ipv6_addr */

int mcpd_check_ipv6_dad_status(int if_index)
{
    FILE *f;
    char addr6p[8][5];
    char devname[21];
    int if_idx, scope, plen, dad_status;
    int status = -1;

    f = fopen(_MLD_PATH_PROCNET_IFINET6, "r");
    if (f != NULL)
    {
        while(fscanf(f, "%4s%4s%4s%4s%4s%4s%4s%4s %x %x %x %x %20s\n",
                      addr6p[0], addr6p[1], addr6p[2], addr6p[3], addr6p[4],
                      addr6p[5], addr6p[6], addr6p[7], &if_idx, &plen, &scope,
                      &dad_status, devname) != EOF)
        {
            /* check only link local address */
            if( (if_index == if_idx) && (0x20 & scope))
            {
                if ((IFA_F_TENTATIVE & dad_status) == 0)
                {
                    status = 0;
                    break;
                }
            }
        }
        fclose(f);
    }

    return status;
}

static char *mcpd_get_prefix_interface(char *p)
{
    /* Extract <name> from nul-terminated string
     * format <  prefix-interface name> after leading whitespace.
     * NULL is returned if 'prefix-interface' is not found or name
     * is larger than IFNAMSIZ
     */
    char *nameend, *namestart;
    char *statement = "prefix-interface";

    namestart = strstr(p, statement);
    if (!namestart)
    {
        return NULL;
    }

    /* move past rest whitespace */
    namestart += strlen(statement);
    while ((*namestart == ' ') || (*namestart == '\t'))
    {
        namestart++;
    }
    
    nameend = namestart;
    while(*nameend && !isspace(*nameend) )
    {
        nameend++;
    }

    if( (nameend - namestart) > IFNAMSIZ)
    {
        return NULL;
    }
    *nameend = '\0';
    return namestart;
}

int mcpd_get_ipv6_addr_by_ifidx(int if_index, struct sockaddr_in6 *saddr6)
{
    FILE *f;
    char addr6p[8][5];
    char addr6[40], devname[21], ifname[21];
    struct sockaddr_in6 sap;
    int if_idx, scope, plen, dad_status;
    int status = -1;

    f = fopen(_MLD_PATH_PROCNET_IFINET6, "r");
    if (f != NULL)
    {
        while(fscanf(f, "%4s%4s%4s%4s%4s%4s%4s%4s %x %x %x %x %20s\n",
                      addr6p[0], addr6p[1], addr6p[2], addr6p[3], addr6p[4],
                      addr6p[5], addr6p[6], addr6p[7], &if_idx, &plen, &scope,
                      &dad_status, devname) != EOF)
        {
            /* ignore link local address */
            if( (if_index == if_idx) && (0 == (0x20 & scope)))
            {
                snprintf(addr6, sizeof(addr6), "%s:%s:%s:%s:%s:%s:%s:%s",
                        addr6p[0], addr6p[1], addr6p[2], addr6p[3],
                        addr6p[4], addr6p[5], addr6p[6], addr6p[7]);

                memset(&sap, 0, sizeof(struct sockaddr_in6));
                if( inet_pton(AF_INET6, addr6, (struct sockaddr *) &sap.sin6_addr) <= 0 )
                    printf("Invalid addr6=%s", addr6);                    
                sap.sin6_family = AF_INET6;
                memcpy(saddr6, &sap, sizeof(struct sockaddr_in6));
                status = 0;
                break;
            }
        }
        fclose(f);
    }

    /* If there is no address associated with WAN interface, use the delegated address from brX */
    if ((status == -1) &&
        (if_indextoname(if_index, ifname) != NULL) &&
        (mcpd_upstream_interface_lookup(ifname, MCPD_PROTO_MAX) == MCPD_TRUE))
    {
        char dhcp6cConfFile[64], line[128], *p;

        snprintf(dhcp6cConfFile, sizeof(dhcp6cConfFile), "/var/dhcp6c_%s.conf", ifname);
        if ((f = fopen(dhcp6cConfFile, "r")) != NULL)
        {
            while ( fgets(line, sizeof(line), f) )
            {
                p = mcpd_get_prefix_interface(line);
                if (NULL == p)
                {
                    continue;
                }

                status = mcpd_get_ipv6_addr_by_ifidx(if_nametoindex(p), saddr6);
                if (0 == status)
                {
                    break;
                }
            }
            fclose(f);
        }
    }

    return status;
} /* mcpd_get_ipv6_addr_by_ifidx */
#endif

#ifdef MCPD_DEBUG
void mcpd_dump_buf(char *buf, int len)
{
    int i;

    puts("==========================MCPD START================================");

    for(i =0; i < len; i++)
    {
        printf("%02x", (unsigned char)buf[i]);
        if(!((i+1)%2))
            printf(" ");
        if(!((i+1)%16))
            printf("\n");
    }
    printf("\n");

    puts("==========================MCPD END==================================");

    return;
} /* mcpd_dump_buf */
#else
void mcpd_dump_buf(char *buf __attribute__((unused)), int len __attribute__((unused)))
{
    return;
}
#endif /* MCPD_DEBUG */

