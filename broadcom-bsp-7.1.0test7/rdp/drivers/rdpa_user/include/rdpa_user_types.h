// <:copyright-BRCM:2013:DUAL/GPL:standard
// 
//    Copyright (c) 2013 Broadcom 
//    All Rights Reserved
// 
// Unless you and Broadcom execute a separate written software license
// agreement governing use of this software, this software is licensed
// to you under the terms of the GNU General Public License version 2
// (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
// with the following added to such license:
// 
//    As a special exception, the copyright holders of this software give
//    you permission to link this software with independent modules, and
//    to copy and distribute the resulting executable under terms of your
//    choice, provided that you also meet, for each linked independent
//    module, the terms and conditions of the license of that module.
//    An independent module is a module which is not derived from this
//    software.  The special exception does not apply to any modifications
//    of the software.
// 
// Not withstanding the above, under no circumstances may you combine
// this software in any way with any other Broadcom software provided
// under a license other than the GPL, without Broadcom's express prior
// written consent.
// 
// :>

#ifndef _RDPA_USER_TYPES_H_
#define _RDPA_USER_TYPES_H_

#include <bdmf_interface.h>
#include <rdpa_types.h>
#include <rdpa_config.h>

#include <rdpa_system.h>
#include <rdpa_port.h>
#include <rdpa_cpu_basic.h>
#include <rdpa_cpu.h>
#include <rdpa_ingress_class_basic.h>
#include <rdpa_ingress_class.h>
#include <rdpa_tcont.h>
#include <rdpa_llid.h>
#include <rdpa_mllid.h>
#include <rdpa_egress_tm.h>
#include <rdpa_gem.h>
#include <rdpa_filter.h>
#include <rdpa_rate_limit.h>
#if !defined(BCM_DSL_XRDP) && !defined(RDP_UFC)
#include <rdpa_ip_class.h>
#endif


#include <rdpa_qos_mapper.h>
#include <rdpa_tm.h>
#if defined(CONFIG_BCM_SPDSVC_SUPPORT) || defined(CONFIG_BCM_SPDTEST)
#include <rdpa_spdsvc.h>
#endif
#if defined(BCM_DSL_XRDP) || defined(RDP_UFC)
#include <rdpa_ucast.h>
#include <rdpa_mcast.h>
#include <rdpa_l2_ucast.h>
#if defined(CONFIG_BCM963158) || defined(CONFIG_BCM963146)
#include <rdpa_xtm.h>
#include <rdpa_xtmchannel.h>
#include <rdpa_xtmflow.h>
#endif
#else
#include <rdpa_iptv.h>
#endif /* BCM_DSL_XRDP */

#include <rdpa_dhd_helper.h>

#if defined(CONFIG_BCM_SPDSVC_SUPPORT) || defined(CONFIG_BCM_SPDTEST)
#include <rdpa_udpspdtest.h>
#endif

#if (defined(BCM_PON) || defined(CONFIG_BCM_PON) || defined(CONFIG_BCM963158) || defined(CONFIG_BCM96813))
#include <rdpa_mcast_whitelist.h>
#endif

#endif /* _RDPA_USER_TYPES_H_ */
