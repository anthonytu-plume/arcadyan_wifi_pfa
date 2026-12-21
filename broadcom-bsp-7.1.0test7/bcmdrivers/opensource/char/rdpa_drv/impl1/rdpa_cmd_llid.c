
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

/*
 *******************************************************************************
 * File Name  : rdpa_cmd_llid.c
 *
 * Description: 
 *
 *******************************************************************************
 */

#include <linux/module.h>
#include <linux/jiffies.h>
#include <linux/delay.h>
#include <linux/bcm_log.h>
#include "bcmtypes.h"
#include "bcmnet.h"
#include "rdpa_types.h"
#include "rdpa_api.h"
#include "rdpa_ag_port.h"
#include "rdpa_drv.h"
#include "rdpa_cmd_llid.h"
#include "rdpa_cmd_misc.h"
#if defined(CONFIG_BCM_PON) || defined(CONFIG_BCM963158) || defined(CONFIG_BCM96813)
#include <rdpa_epon.h>
#include "rdpa_ag_epon.h"
#endif

#define __BDMF_LOG__

#define CMD_LLID_LOG_ID_RDPA_CMD_DRV BCM_LOG_ID_RDPA_CMD_DRV
#define CMD_LLID_CTC_CTRL_INDEX      0

/*
ctc_dyn: 2 llids. llid 0 to control queue. data queues  0~7  on  llid 1.
ctc: 8 llids. llid 0 to control queue. data queues  0~7 on  llid 1~7.
*/
#define CMD_LLID_CTC_DYN_LINK_NUM    2
#define CMD_LLID_CTC_LINK_NUM        8 

#if defined(__BDMF_LOG__)
#define CMD_LLID_LOG_ERROR(fmt, args...)                                             \
    do {                                                                           \
        if (bdmf_global_trace_level >= bdmf_trace_level_error)                     \
            bdmf_trace("ERR: %s#%d: " fmt "\n", __FUNCTION__, __LINE__, ## args);  \
    } while(0)
#define CMD_LLID_LOG_INFO(fmt, args...)                                              \
    do {                                                                           \
        if (bdmf_global_trace_level >= bdmf_trace_level_info)                      \
            bdmf_trace("INF: %s#%d: " fmt "\n", __FUNCTION__, __LINE__, ## args);  \
    } while(0)
#define CMD_LLID_LOG_DEBUG(fmt, args...)                                             \
    do {                                                                           \
        if (bdmf_global_trace_level >= bdmf_trace_level_debug)                     \
            bdmf_trace("DBG: %s#%d: " fmt "\n", __FUNCTION__, __LINE__, ## args);  \
    } while(0)
#else
#define CMD_LLID_LOG_ERROR(fmt, arg...) BCM_LOG_ERROR(fmt, arg...)
#define CMD_LLID_LOG_INFO(fmt, arg...)  BCM_LOG_INFO(fmt, arg...)
#define CMD_LLID_LOG_DEBUG(fmt, arg...) BCM_LOG_DEBUG(fmt, arg...)
#endif

/*******************************************************************************/
/* static routines Functions                                                   */
/*******************************************************************************/

static bdmf_error_t rdpa_cmd_llid_tm_set(bdmf_object_handle llid_obj,
                                         rdpa_epon_mode epon_mode,
                                         uint8_t llid_index)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    bdmf_object_handle egress_tm = NULL;
    BDMF_MATTR_ALLOC(tm_mattrs, rdpa_egress_tm_drv());

    rdpa_egress_tm_level_set(tm_mattrs, rdpa_tm_level_queue); 
    rdpa_egress_tm_mode_set(tm_mattrs, rdpa_tm_sched_sp);

    if (epon_mode == rdpa_epon_dpoe)
    {
        rdpa_egress_tm_mode_set(tm_mattrs, rdpa_tm_sched_sp_wrr);
        rdpa_egress_tm_num_queues_set(tm_mattrs, 16);
        rdpa_egress_tm_num_sp_elements_set(tm_mattrs, 8);
        rdpa_egress_tm_rl_rate_mode_set(tm_mattrs, rdpa_tm_rl_dual_rate);
    }
    
    if ((rc = bdmf_new_and_set(rdpa_egress_tm_drv(), llid_obj, tm_mattrs, &egress_tm)))
    {
        CMD_LLID_LOG_ERROR("bdmf_new_and_set() tm failed: link(%u) rc(%d)", llid_index, rc);
        goto exit;
    }

    if ((rc = rdpa_llid_egress_tm_set(llid_obj, egress_tm)))
    {
        CMD_LLID_LOG_ERROR("rdpa_llid_egress_tm_set() failed: link(%u) rc(%d)", llid_index, rc);
        goto exit;
    } 

exit:
    BDMF_MATTR_FREE(tm_mattrs);

    return rc;
}


static bdmf_error_t rdpa_cmd_llid_control_queue_set(bdmf_object_handle llid_obj)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    rdpa_tm_queue_cfg_t queue_cfg = {};
    bdmf_object_handle egress_tm = NULL;

    if ((rc = rdpa_llid_egress_tm_get(llid_obj, &egress_tm)))
    {
        CMD_LLID_LOG_ERROR("rdpa_llid_type_set() failed: rc(%d)", rc);
        return rc;
    }
    
    memset(&queue_cfg, 0, sizeof(queue_cfg));
    queue_cfg.queue_id           = RDPA_EPON_CONTROL_QUEUE_ID;
    queue_cfg.drop_alg           = rdpa_tm_drop_alg_dt;
    queue_cfg.drop_threshold     = 16384;/*  256 * 64  */
    queue_cfg.weight             = 0;
    queue_cfg.high_class.min_threshold = 0; 
    queue_cfg.high_class.max_threshold = 0; 
    queue_cfg.low_class.min_threshold = 0; 
    queue_cfg.low_class.max_threshold = 0; 

    if ((rc = rdpa_egress_tm_queue_cfg_set(egress_tm, 0, &queue_cfg)))
    {
        CMD_LLID_LOG_ERROR("rdpa_egress_tm_queue_cfg_set() failed: rc(%d)",rc);
        return rc;
    }
    return rc;
}


static bdmf_error_t rdpa_cmd_llid_attr_set(bdmf_object_handle llid_obj,
                                                 rdpa_llid_type llid_type,
                                                 uint8_t llid_index)
{
    bdmf_error_t rc = BDMF_ERR_OK;

    if((rc = rdpa_llid_type_set(llid_obj, llid_type)))
    {
        CMD_LLID_LOG_ERROR("rdpa_llid_type_set() failed: link(%u) rc(%d)", llid_index, rc);
        return rc;
    }

    if((rc = rdpa_llid_link_index_set(llid_obj, llid_index)))
    {
        CMD_LLID_LOG_ERROR("rdpa_llid_type_set() failed: link(%u) rc(%d)", llid_index, rc);
        return rc;
    }
    
    if (llid_type != rdpa_llid_data_only)
    {
        if((rc = rdpa_llid_control_enable_set(llid_obj, 1)))
        {
            CMD_LLID_LOG_ERROR("rdpa_llid_control_enable_set() failed: link(%u) rc(%d)", llid_index, rc);
            return rc;
        }
    }

    return rc;
}

static int rdpa_cmd_llid_new(rdpa_drv_ioctl_llid_t *llid)
{
    bdmf_object_handle llid_obj = NULL;
    bdmf_object_handle port_obj = NULL;    
    rdpa_port_tm_cfg_t tm_cfg;
    bdmf_error_t rc = BDMF_ERR_OK;
    rdpa_llid_type llid_type = rdpa_llid_mix;
    int ret = 0;
    int llid_index = 0;
    
    BDMF_MATTR_ALLOC(link_attrs, rdpa_llid_drv());

    port_obj = get_rdpa_epon_port_obj();
    if (!port_obj)
    {
        CMD_LLID_LOG_ERROR("rdpa_port_get FAILED: rc(%d)", rc);
        ret = RDPA_DRV_NEW_LLID_ALLOC;
        goto out_free;
    }

    if ((rc = rdpa_port_tm_cfg_get(port_obj, &tm_cfg)))
    {
        CMD_LLID_LOG_ERROR("rdpa_port_tm_cfg_get FAILED rc=%d", rc);
        ret = RDPA_DRV_NEW_LLID_ALLOC;
        bdmf_put(port_obj);
        goto out_free;
    }
    bdmf_put(port_obj);

    if (tm_cfg.sched != NULL)
    {
        if ((rc = rdpa_llid_egress_tm_set(link_attrs, tm_cfg.sched)))
        {
            CMD_LLID_LOG_ERROR("rdpa_llid_egress_tm_set() failed: rc(%d)", rc);
            ret = RDPA_DRV_NEW_LLID_ALLOC;
            goto out_free;
        }
    }

    if (llid->epon_mode == rdpa_epon_dpoe)
    { 
        rdpa_llid_index_set(link_attrs, llid->llid_index);
        if ((rc = bdmf_new_and_set(rdpa_llid_drv(), NULL, link_attrs, &llid_obj))) 
        {
            CMD_LLID_LOG_ERROR("bdmf_new_and_set() llid failed: llid(%u) rc(%d)", llid->llid_index, rc);
            ret = RDPA_DRV_NEW_LLID_ALLOC;
            goto out_free;
        }

        if ((rc = rdpa_cmd_llid_tm_set(llid_obj, llid->epon_mode, llid->llid_index)))
        {
            CMD_LLID_LOG_ERROR("rdpa_cmd_llid_tm_set() failed: llid(%u) rc(%d)", llid->llid_index, rc);
            ret = RDPA_DRV_NEW_LLID_ALLOC;
            goto out_free;
        }

        if ((rc = rdpa_cmd_llid_control_queue_set(llid_obj)))
        {
            CMD_LLID_LOG_ERROR("rdpa_cmd_llid_tm_queue_set() failed: llid(%u) rc(%d)", llid->llid_index, rc);
            ret = RDPA_DRV_NEW_LLID_ALLOC;
            goto out_free;
        }
        
        if((rc = rdpa_cmd_llid_attr_set(llid_obj, rdpa_llid_mix, llid->llid_index)))
        {
            CMD_LLID_LOG_ERROR("rdpa_llid_type_set() failed: link(%u) rc(%d)", llid->llid_index, rc);
            ret = RDPA_DRV_LLID_CTRL_EN_SET;
            goto out_free;
        }
    }
    else if ((llid->epon_mode == rdpa_epon_ctc) || (llid->epon_mode == rdpa_epon_cuc))
    {
        /* ctc: 8 llids. llid 0 to control queue. llid 1~7 to data queues  0~7 on .*/
        for (llid_index = 0; llid_index < CMD_LLID_CTC_LINK_NUM; llid_index++)
        {
            /*1, create both control and data llid */
            rdpa_llid_index_set(link_attrs, llid_index);
            if ((rc = bdmf_new_and_set(rdpa_llid_drv(), NULL, link_attrs, &llid_obj))) 
            {
                CMD_LLID_LOG_ERROR("bdmf_new_and_set() llid failed: llid(%u) rc(%d)", llid->llid_index, rc);
                ret = RDPA_DRV_NEW_LLID_ALLOC;
                goto out_free;
            }
            
            /*2, create both control and data llid tm */
            if ((rc = rdpa_cmd_llid_tm_set(llid_obj, llid->epon_mode, llid_index)))
            {
                CMD_LLID_LOG_ERROR("rdpa_cmd_llid_tm_set() failed: llid(%u) rc(%d)", llid->llid_index, rc);
                ret = RDPA_DRV_NEW_LLID_ALLOC;
                goto out_free;
            }
            
            /* 3, set queue on control llid tm
             * tmctl will set queue on data llid tm
             */
            if (llid_index == CMD_LLID_CTC_CTRL_INDEX)
            {
                if ((rc = rdpa_cmd_llid_control_queue_set(llid_obj)))
                {
                    CMD_LLID_LOG_ERROR("rdpa_cmd_llid_tm_queue_set() failed: llid(%u) rc(%d)", llid->llid_index, rc);
                    ret = RDPA_DRV_NEW_LLID_ALLOC;
                    goto out_free;
                }
                
                llid_type = rdpa_llid_control_only;
            }
            else
            {
                llid_type = rdpa_llid_data_only;
            }

            /*4, set llid attr. */
            if((rc = rdpa_cmd_llid_attr_set(llid_obj, llid_type, CMD_LLID_CTC_CTRL_INDEX)))
            {
                CMD_LLID_LOG_ERROR("rdpa_llid_type_set() failed: llid(%u) rc(%d)", llid_index, rc);
                ret = RDPA_DRV_LLID_CTRL_EN_SET;
                goto out_free;
            }
        }
    }
    else if ((llid->epon_mode == rdpa_epon_ctc_dyn) || (llid->epon_mode == rdpa_epon_cuc_dyn))
    {
        /* ctc_dyn: 2 llids. llid 0 to control queue.  llid 1 to data queues  0~7.*/
        for (llid_index = 0; llid_index < CMD_LLID_CTC_DYN_LINK_NUM; llid_index++)
        {
            /*1, create both control and data llid */
            rdpa_llid_index_set(link_attrs, llid_index);
            if ((rc = bdmf_new_and_set(rdpa_llid_drv(), NULL, link_attrs, &llid_obj))) 
            {
                CMD_LLID_LOG_ERROR("bdmf_new_and_set() llid failed: llid(%u) rc(%d)", llid->llid_index, rc);
                ret = RDPA_DRV_NEW_LLID_ALLOC;
                goto out_free;
            }

            /* 2, set tm.
             * only set tm and queue on control llid. 
             * tmctl will set tm and queue on data llid
             */
            if (llid_index == CMD_LLID_CTC_CTRL_INDEX)
            {
                if ((rc = rdpa_cmd_llid_tm_set(llid_obj, llid->epon_mode, llid_index)))
                {
                    CMD_LLID_LOG_ERROR("rdpa_cmd_llid_tm_set() failed: llid(%u) rc(%d)", llid->llid_index, rc);
                    ret = RDPA_DRV_NEW_LLID_ALLOC;
                    goto out_free;
                }
                
                if ((rc = rdpa_cmd_llid_control_queue_set(llid_obj)))
                {
                    CMD_LLID_LOG_ERROR("rdpa_cmd_llid_tm_queue_set() failed: llid(%u) rc(%d)", llid->llid_index, rc);
                    ret = RDPA_DRV_NEW_LLID_ALLOC;
                    goto out_free;
                }
                                    
                llid_type = rdpa_llid_control_only;
            }
            else
            {
                llid_type = rdpa_llid_data_only;
            }
            
            /*3, set llid attr. */
            if((rc = rdpa_cmd_llid_attr_set(llid_obj, llid_type, CMD_LLID_CTC_CTRL_INDEX)))
            {
                CMD_LLID_LOG_ERROR("rdpa_llid_type_set() failed: llid(%u) rc(%d)", llid_index, rc);
                ret = RDPA_DRV_LLID_CTRL_EN_SET;
                goto out_free;
            }
        }
    }

out_free:
    BDMF_MATTR_FREE(link_attrs);
    return ret;
}

/*******************************************************************************
 *
 * Function: rdpa_cmd_llid_ioctl
 *
 * IOCTL interface to the RDPA LLID API.
 *
 *******************************************************************************/
int rdpa_cmd_llid_ioctl(unsigned long arg)
{
    rdpa_drv_ioctl_llid_t *userLlid_p = (rdpa_drv_ioctl_llid_t *)arg;
    rdpa_drv_ioctl_llid_t llid;
    int ret = 0;

    if (copy_from_user(&llid, userLlid_p, sizeof(rdpa_drv_ioctl_llid_t)))
    {
        pr_debug("%s:%d: copy_from_user failed", __FUNCTION__, __LINE__ );
        return RDPA_DRV_ERROR;
    }

    CMD_LLID_LOG_DEBUG("RDPA LLID CMD(%d)", llid.cmd);

    bdmf_lock();

    switch(llid.cmd)
    {
        case RDPA_IOCTL_LLID_CMD_NEW: 
        {
            if ((llid.epon_mode != rdpa_epon_ctc) &&
                (llid.epon_mode != rdpa_epon_ctc_dyn) &&
                (llid.epon_mode != rdpa_epon_cuc) &&
                (llid.epon_mode != rdpa_epon_cuc_dyn) &&
                (llid.epon_mode != rdpa_epon_dpoe))
            {
                ret = RDPA_DRV_UNSUPPORTED;
            }
            else
            {
                ret = rdpa_cmd_llid_new(&llid);
            }

            break;
        }
        
        default:
        {
            CMD_LLID_LOG_ERROR("Invalid IOCTL cmd %d", llid.cmd);
            ret = RDPA_DRV_ERROR;
            break;
        }
    }

    bdmf_unlock();

    if (copy_to_user(userLlid_p, &llid, sizeof(rdpa_drv_ioctl_llid_t)))
    {
        pr_debug("%s:%d: copy_to_user failed", __FUNCTION__, __LINE__ );
        ret = RDPA_DRV_ERROR;
    }

    return ret;
}

/*******************************************************************************
 *
 * Function: rdpa_cmd_llid_init
 *
 * Initializes the RDPA LLID API.
 *
 *******************************************************************************/
void rdpa_cmd_llid_init(void)
{
    CMD_LLID_LOG_DEBUG("RDPA LLID INIT");
}
