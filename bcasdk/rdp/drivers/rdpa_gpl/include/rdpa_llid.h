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


#ifndef _RDPA_LLID_H_
#define _RDPA_LLID_H_

/** Max number of L1 data queues per LLID, excluding the management queue */
#define RDPA_EPON_LLID_QUEUES       8

/** Max number of PHY LLIDs */
#ifdef BCM6846
#define RDPA_EPON_MAX_LLID      8
#else
#define RDPA_EPON_MAX_LLID      32
#endif
#define RDPA_EPON_MAX_PHY_LLID      RDPA_EPON_MAX_LLID

#define RDPA_EPON_CONTROL_QUEUE_ID  121
#define RDPA_EPON_CTRL_CH_INDEX     0

typedef enum
{
    rdpa_llid_control_only,                 
    rdpa_llid_data_only,            
    rdpa_llid_mix           
} rdpa_llid_type;

/* llid object private data */
typedef struct {
    bdmf_index index;                           /* LLID index */
    bdmf_boolean control_enable;                /* enable control channel */
    bdmf_boolean data_enable;                   /* enable control channel */
    int16_t channel;                            /* channel index */
    bdmf_object_handle egress_tm;               /* egress_tm object handle */
    bdmf_index ds_def_flow;                     /* llid downstream default flow configuration index*/
    bdmf_boolean fec_overhead;                  /* fec overhead for ghost reporting */
    bdmf_boolean sci_overhead;                  /* sci overhead for ghost reporting */
    bdmf_boolean q_802_1ae;                     /* 802.1AE overhead for ghost reporting */
    bdmf_object_handle pbit_to_q;               /* linked pbit to queue table */
    int8_t link_index;                          /* link index */
    rdpa_llid_type type;                        /* llid type */
} llid_drv_priv_t;

/** @} end of llid Doxygen group */

/** mapping from L1 to L2 epon channels */
typedef struct
{
    uint8_t l1_channel_data; /**< L1 data channel */
    uint8_t l1_channel_control; /**< L1 control channel */
} epon_l2_l1_map;

#endif /* _RDPA_LLID_H_ */
