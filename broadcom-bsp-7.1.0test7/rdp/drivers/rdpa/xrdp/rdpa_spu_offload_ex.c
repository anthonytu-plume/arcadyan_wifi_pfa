/*
* <:copyright-BRCM:2020:proprietary:standard
* 
*    Copyright (c) 2020 Broadcom 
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
* :>
*/


/*
 * rdpa_spu_offload_ex.c
 * RDPA SPU Offloading interface
 */
#include <bdmf_dev.h>
#include <rdpa_api.h>
#include <rdpa_cpu_ex.h>
#include "rdpa_int.h"
#include "rdp_drv_xpm.h"
#include <rdd.h>
#include "rdp_drv_spu.h"
#include "rdd_scheduling.h"

void rdpa_spu_set_pd_ring(rdpa_spu_pd_ring_info_t *info)
{
    uint32_t addr_lo, addr_hi;
    addr_lo = (uint32_t)info->bd_base;
    addr_hi = (uint32_t)(info->bd_base >> 32);
    RDD_SPU_OFFLOAD_PARAMS_RING_BD_BASE_LO_WRITE_G(addr_lo, RDD_SPU_OFFLOAD_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPU_OFFLOAD_PARAMS_RING_BD_BASE_HI_WRITE_G(addr_hi, RDD_SPU_OFFLOAD_PARAMS_TABLE_ADDRESS_ARR, 0);

    RDD_SPU_RESPONSE_PARAMS_RING_BD_BASE_LO_WRITE_G(addr_lo, RDD_SPU_RESPONSE_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPU_RESPONSE_PARAMS_RING_BD_BASE_HI_WRITE_G(addr_hi, RDD_SPU_RESPONSE_PARAMS_TABLE_ADDRESS_ARR, 0);

    RDD_SPU_OFFLOAD_PARAMS_DOORBELL_REG_WRITE_G(info->doorbell_reg, RDD_SPU_OFFLOAD_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPU_OFFLOAD_PARAMS_WRITE_IDX_WRITE_G(0, RDD_SPU_OFFLOAD_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPU_OFFLOAD_PARAMS_SHADOW_READ_IDX_WRITE_G(0, RDD_SPU_OFFLOAD_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPU_RESPONSE_PARAMS_RING_RD_IDX_WRITE_G(0, RDD_SPU_RESPONSE_PARAMS_TABLE_ADDRESS_ARR, 0);
 
    addr_lo = (uint32_t)info->rd_idx_ddr_addr;
    addr_hi = (uint32_t)(info->rd_idx_ddr_addr >> 32);
    RDD_SPU_OFFLOAD_PARAMS_READ_IDX_DDR_ADDR_LO_WRITE_G(addr_lo, RDD_SPU_OFFLOAD_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPU_OFFLOAD_PARAMS_READ_IDX_DDR_ADDR_HI_WRITE_G(addr_hi, RDD_SPU_OFFLOAD_PARAMS_TABLE_ADDRESS_ARR, 0);

    RDD_SPU_RESPONSE_PARAMS_READ_IDX_DDR_ADDR_LO_WRITE_G(addr_lo, RDD_SPU_RESPONSE_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPU_RESPONSE_PARAMS_READ_IDX_DDR_ADDR_HI_WRITE_G(addr_hi, RDD_SPU_RESPONSE_PARAMS_TABLE_ADDRESS_ARR, 0);

    addr_lo = (uint32_t)info->cmpl_base;
    addr_hi = (uint32_t)(info->cmpl_base >> 32);
    RDD_SPU_RESPONSE_PARAMS_CMPL_BASE_LO_WRITE_G(addr_lo, RDD_SPU_RESPONSE_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPU_RESPONSE_PARAMS_CMPL_BASE_HI_WRITE_G(addr_hi, RDD_SPU_RESPONSE_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPU_RESPONSE_PARAMS_CMPL_WR_PTR_REG_WRITE_G(info->cmpl_wr_ptr_reg, RDD_SPU_RESPONSE_PARAMS_TABLE_ADDRESS_ARR, 0);

    RDD_SPU_RESPONSE_PARAMS_CMPL_RD_OFFSET_WRITE_G(0, RDD_SPU_RESPONSE_PARAMS_TABLE_ADDRESS_ARR, 0);
}

void rdpa_spu_crypto_session_base_set(uint64_t seq_base_addr, uint64_t prepend_base_addr)
{
    uint32_t addr_lo, addr_hi;

    addr_lo = (uint32_t)seq_base_addr;
    addr_hi = (uint32_t)(seq_base_addr >> 32);

    RDD_SPU_RESPONSE_PARAMS_SESSION_INFO_BASE_LO_WRITE_G(addr_lo, RDD_SPU_RESPONSE_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPU_RESPONSE_PARAMS_SESSION_INFO_BASE_HI_WRITE_G(addr_hi, RDD_SPU_RESPONSE_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPU_OFFLOAD_PARAMS_SESSION_INFO_BASE_LO_WRITE_G(addr_lo, RDD_SPU_OFFLOAD_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPU_OFFLOAD_PARAMS_SESSION_INFO_BASE_HI_WRITE_G(addr_hi, RDD_SPU_OFFLOAD_PARAMS_TABLE_ADDRESS_ARR, 0);

    addr_lo = (uint32_t)prepend_base_addr;
    addr_hi = (uint32_t)(prepend_base_addr >> 32);
    RDD_SPU_OFFLOAD_PARAMS_PREPEND_BASE_LO_WRITE_G(addr_lo, RDD_SPU_OFFLOAD_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPU_OFFLOAD_PARAMS_PREPEND_BASE_HI_WRITE_G(addr_hi, RDD_SPU_OFFLOAD_PARAMS_TABLE_ADDRESS_ARR, 0);


    /* allow CPU TX to QM_QUEUE_SPU_REQUEST */
    rdd_set_queue_enable(QM_QUEUE_SPU_REQUEST, 1);
    rdd_qm_queue_to_tx_flow_tbl_cfg(QM_QUEUE_SPU_REQUEST, rdpa_dir_ds, rdpa_port_cpu);
}

void rdpa_crypto_session_info_set(rdpa_crypto_session_info_t *session)
{
    CRYPTO_SESSION_PARAMS_STRUCT crypto_session;
    int session_id = session->session_id;

    /* create the packet descriptor for keys of the session */
    crypto_session.spu_fixed_hdr_pd_lo = (uint32_t)session->key_buf_dma_addr;
    crypto_session.addr_hi = (uint32_t)(session->key_buf_dma_addr >> 32);
    crypto_session.type = 2; /* SRC PD type */
    crypto_session.len = session->key_size;

    RDD_CRYPTO_SESSION_PARAMS_IS_ESN_WRITE_G(session->is_esn, RDD_CRYPTO_SESSION_PARAMS_TABLE_ADDRESS_ARR, session_id);
    RDD_CRYPTO_SESSION_PARAMS_ESP_O_UDP_WRITE_G(session->esp_o_udp, RDD_CRYPTO_SESSION_PARAMS_TABLE_ADDRESS_ARR, session_id);
    RDD_CRYPTO_SESSION_PARAMS_IS_GCM_WRITE_G(session->is_gcm, RDD_CRYPTO_SESSION_PARAMS_TABLE_ADDRESS_ARR, session_id);
    RDD_CRYPTO_SESSION_PARAMS_TRANSPORT_MODE_WRITE_G(session->transport_mode, RDD_CRYPTO_SESSION_PARAMS_TABLE_ADDRESS_ARR, session_id);
    RDD_CRYPTO_SESSION_PARAMS_IPV6_WRITE_G(session->ipv6, RDD_CRYPTO_SESSION_PARAMS_TABLE_ADDRESS_ARR, session_id);
    RDD_CRYPTO_SESSION_PARAMS_INNER_IPV6_WRITE_G(session->inner_ipv6, RDD_CRYPTO_SESSION_PARAMS_TABLE_ADDRESS_ARR, session_id);
    RDD_CRYPTO_SESSION_PARAMS_DIGEST_SIZE_WRITE_G(session->digest_size, RDD_CRYPTO_SESSION_PARAMS_TABLE_ADDRESS_ARR, session_id);
    RDD_CRYPTO_SESSION_PARAMS_IV_SIZE_WRITE_G(session->iv_size, RDD_CRYPTO_SESSION_PARAMS_TABLE_ADDRESS_ARR, session_id);
    RDD_CRYPTO_SESSION_PARAMS_SPU_FIXED_HDR_PD_HI_WRITE_G(swap4bytes(crypto_session.spu_fixed_hdr_pd_hi), RDD_CRYPTO_SESSION_PARAMS_TABLE_ADDRESS_ARR, session_id);
    RDD_CRYPTO_SESSION_PARAMS_SPU_FIXED_HDR_PD_LO_WRITE_G(swap4bytes(crypto_session.spu_fixed_hdr_pd_lo), RDD_CRYPTO_SESSION_PARAMS_TABLE_ADDRESS_ARR, session_id);
}

void rdpa_spu_databuf_recycle(uint32_t plen, void *buffer_ptr)
{
    uint32_t token_id = drv_xpm_buffer_virt_to_id(buffer_ptr);
    drv_xpm_free_buffer(plen, token_id);
}

int rdpa_spu_resp_wakeup_information_get(rdpa_spu_resp_wakeup_info_t *info)
{
    rdp_drv_spu_resp_wakeup_information_get(info);
    return 1;
}

int rdpa_spu_set_cpu_irq(struct bdmf_object *mo, int idx)
{
    cpu_drv_priv_t *cpu_data = (cpu_drv_priv_t *)bdmf_obj_data(mo);
    uint8_t rdd_ring_idx;
    uint8_t rdd_intr_idx;

    rdd_ring_idx = cpu_rdd_rxq_idx_get(cpu_data, idx);
    rdd_intr_idx = cpu_rdd_intr_idx_get(cpu_data, idx);

    printk("cpu ring got %d intr %d\n", rdd_ring_idx, rdd_intr_idx);

    RDD_SPU_OFFLOAD_PARAMS_IRQ_ID_WRITE_G(rdd_intr_idx, RDD_SPU_OFFLOAD_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPU_RESPONSE_PARAMS_IRQ_ID_WRITE_G(rdd_intr_idx, RDD_SPU_RESPONSE_PARAMS_TABLE_ADDRESS_ARR, 0);

    return 0;
}

void rdpa_spu_offload_pkt(rdpa_spu_offload_stat_t *stat)
{
    uint32_t request, complete;
    uint16_t icv, cmpl, seqno;

    RDD_SPU_OFFLOAD_PARAMS_REQID_READ_G(request, RDD_SPU_OFFLOAD_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPU_RESPONSE_PARAMS_CMPL_COUNT_READ_G(complete, RDD_SPU_RESPONSE_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPU_RESPONSE_PARAMS_ICV_ERROR_READ_G(icv, RDD_SPU_RESPONSE_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPU_RESPONSE_PARAMS_CMPL_ERR_READ_G(cmpl, RDD_SPU_RESPONSE_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPU_RESPONSE_PARAMS_SEQNO_ERR_READ_G(seqno, RDD_SPU_RESPONSE_PARAMS_TABLE_ADDRESS_ARR, 0);

    stat->num_request = request;
    stat->num_completed = complete;
    stat->icv_error = icv;
    stat->cmpl_error = cmpl;
    stat->seqno_error = seqno;
}

#if defined(CONFIG_RUNNER_FPI)
void rdpa_spu_offload_tunnel_mapping(uint32_t tun_id, int32_t session_id)
{
    uint8_t val;
    if (session_id < 0)
        val = 0xFF;
    else
        val = (uint8_t)session_id;

    RDD_SPU_FPI_TUNNEL_MAPPING_WRITE_G(val, RDD_SPU_FPI_TUNNEL_TABLE_ADDRESS_ARR, 0, tun_id);
}
#endif
