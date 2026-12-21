/*
* <:copyright-BRCM:2013:DUAL/GPL:standard
* 
*    Copyright (c) 2013 Broadcom 
*    All Rights Reserved
* 
* Unless you and Broadcom execute a separate written software license
* agreement governing use of this software, this software is licensed
* to you under the terms of the GNU General Public License version 2
* (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
* with the following added to such license:
* 
*    As a special exception, the copyright holders of this software give
*    you permission to link this software with independent modules, and
*    to copy and distribute the resulting executable under terms of your
*    choice, provided that you also meet, for each linked independent
*    module, the terms and conditions of the license of that module.
*    An independent module is a module which is not derived from this
*    software.  The special exception does not apply to any modifications
*    of the software.
* 
* Not withstanding the above, under no circumstances may you combine
* this software in any way with any other Broadcom software provided
* under a license other than the GPL, without Broadcom's express prior
* written consent.
* 
* :>
*/

#include "rdpa_types.h"
#include "rdpa_api.h"
#include "rdpa_mw_arch.h"
#include "rdpa_mw_blog_parse.h"
#include "rdpa_mw_qos.h"
#include "bcm_util_func.h"


#if defined(CONFIG_BLOG)
int rdpa_mw_set_mcast_dscp_remark = -1;
EXPORT_SYMBOL(rdpa_mw_set_mcast_dscp_remark);




bdmf_object_handle blog_parse_ingress_port_get(Blog_t *blog)
{
  return rdpa_mw_get_port_object_by_dev_dir(BLOG_RX_DEV_P(blog), RDPA_DIR_RX);
}
EXPORT_SYMBOL(blog_parse_ingress_port_get);

bdmf_object_handle blog_parse_egress_port_get(Blog_t *blog)
{
  return rdpa_mw_get_port_object_by_dev_dir(BLOG_TX_DEV_P(blog), RDPA_DIR_TX);
}
EXPORT_SYMBOL(blog_parse_egress_port_get);
#endif
