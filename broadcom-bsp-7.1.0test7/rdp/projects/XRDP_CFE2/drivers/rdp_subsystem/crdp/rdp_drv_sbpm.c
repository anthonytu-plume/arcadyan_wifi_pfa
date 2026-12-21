/*
    <:copyright-BRCM:2015:DUAL/GPL:standard
    
       Copyright (c) 2015 Broadcom 
       All Rights Reserved
    
    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:
    
       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.
    
    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.
    
    :>
*/

#include "rdp_subsystem_common.h"
#include "rdp_drv_sbpm.h"
#include "rdp_common.h"
#include "xrdp_autogens.h"
#include "hw_defs.h"
#include "rdp_drv_bbh_rx.h"  /* For BBH_RX_REPROCESSING */
#include "fw_defs_auto.h"    /* For BB_ID_* and SBPM_INVALID_BUFFER_NUMBER */
#ifdef __UBOOT__
#include <linux/delay.h>     /* For udelay */
#ifdef CONFIG_GPL_RDP_GEN
#include "access_logging.h"  /* For ACCESS_LOG */
#endif
#endif

#define SBPM_MAX_NUM_OF_ITERS 100
#define SBPM_ING_MAX_NUM_OF_BNS 2048
#define SBPM__EGR_MAX_NUM_OF_BNS 8192
#define INVALID_SBPM_14BITS_MAX_VAL_ ((1U<<14)-1)
#define SCAN_LINKED_LIST_MAX_NUM_OF_CHUNKS  200

#ifndef MIN
#define MIN(a, b) ((a) >= (b) ? (b) : (a))
#endif

#define BDMF_FALSE 0
#define BDMF_TRUE 1


static bdmf_error_t drv_sbpm_alloc_single_fill(sbpm_type_e sbpm_type, uint8_t sbpm_id, uint32_t size, uint32_t headroom, uint8_t *data, uint16_t *bn);
static bdmf_error_t drv_sbpm_connect_single(sbpm_type_e sbpm_type, uint8_t sbpm_id, int16_t bn, uint16_t next_bn);

static bdmf_error_t _drv_sbpm_free_list(sbpm_type_e sbpm_type, uint8_t sbpm_id, uint16_t head_bn, uint8_t num_bns);

bdmf_error_t drv_sbpm_init(void)
{
    uint32_t sbpm_index;
    /*uint32_t bb_id; */
    bdmf_error_t rc = BDMF_ERR_OK;

    for (sbpm_index = 0; sbpm_index < NUM_OF_SBPM_INGRESS; sbpm_index++)
    {      
        rc = rc ? rc : ag_drv_crdp_ing_sbpm_regs_gl_trsh_set(sbpm_index, ING_GL_TRSH, 10);
        rc = rc ? rc : ag_drv_crdp_ing_sbpm_regs_gl_excl_high_trsh_set(sbpm_index, ING_GL_EXCL_HIGH_TRSH, 10);
        rc = rc ? rc : ag_drv_crdp_ing_sbpm_regs_gl_excl_med_trsh_set(sbpm_index, ING_GL_EXCL_MED_TRSH, 10);
        rc = rc ? rc : ag_drv_crdp_ing_sbpm_regs_gl_excl_low_trsh_set(sbpm_index, ING_GL_EXCL_LOW_TRSH, 10);
        rc = rc ? rc : ag_drv_crdp_ing_sbpm_regs_init_free_list_set(sbpm_index, SBPM_INIT_OFFSET_ING, 1, 0, 0);
        BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: _sbpm_init ingress. index: %d\n", sbpm_index);
    }

    rc = rc ? rc : ag_drv_crdp_ing_sbpm_regs_excl_mask_set(0, BB_ID_DISPREST0_INGPIPE0_INGRESS0_HALF0_ID);
    rc = rc ? rc : ag_drv_crdp_ing_sbpm_regs_excl_mask_set(1, BB_ID_DISPREST0_INGPIPE1_INGRESS0_HALF0_ID);
    rc = rc ? rc : ag_drv_crdp_ing_sbpm_regs_excl_mask_set(2, BB_ID_DISPREST0_INGPIPE2_INGRESS0_HALF0_ID);

    for (sbpm_index = 0; sbpm_index < NUM_OF_SBPM_EGRESS; sbpm_index++)
    {
        rc = rc ? rc : ag_drv_crdp_ds_cmn_sbpm_regs_init_free_list_set(sbpm_index, SBPM_INIT_OFFSET_EGR, 1, 0, 0);
        rc = rc ? rc : ag_drv_crdp_ds_cmn_sbpm_regs_gl_trsh_set(sbpm_index, DS_CMN_GL_TRSH, 10);
        rc = rc ? rc : ag_drv_crdp_ds_cmn_sbpm_regs_gl_excl_high_trsh_set(sbpm_index, DS_CMN_EXCL_HIGH_TRSH, 10);
        rc = rc ? rc : ag_drv_crdp_ds_cmn_sbpm_regs_gl_excl_med_trsh_set(sbpm_index, DS_CMN_EXCL_MED_TRSH, 10);
        rc = rc ? rc : ag_drv_crdp_ds_cmn_sbpm_regs_gl_excl_low_trsh_set(sbpm_index, DS_CMN_EXCL_LOW_TRSH, 10);
        rc = rc ? rc : ag_drv_crdp_ds_cmn_sbpm_regs_cfg_bn_size_set(sbpm_index, 2);
        BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: _sbpm_init egress. index: %d\n", sbpm_index);
    }

    rc = rc ? rc : ag_drv_crdp_ds_cmn_sbpm_regs_excl_mask_set(0, BB_ID_QMING1_CMNEGR0_COMMON0_HALF0_ID);
    return rc;
}

/* TODO - implement host actions for spd test*/
bdmf_error_t drv_sbpm_alloc_and_connect_next_bn(uint32_t size, uint32_t headroom, uint8_t *data, uint16_t next_bn,
    bdmf_boolean inc_next_mc_counter, uint16_t *bn)
{
    BDMF_TRACE_ERR("[warning] crdp drv_sbpm_alloc_and_connect_next_bn implementation missing\n");
    return 0;
}

bdmf_error_t drv_sbpm_alloc_list(sbpm_type_e sbpm_type, uint32_t size, uint32_t headroom, uint8_t *data,
    uint16_t *bn0, uint16_t *bn1, uint8_t *bns_num)
{
    uint16_t head_bn = SBPM_INVALID_BUFFER_NUMBER, new_bn, curr_bn;
    int rc = 0, _size, sbpm_buf_size_wo_headroom;
    uint8_t _bns_num = 1;
    uint8_t sbpm_id = BBH_RX_REPROCESSING; /* Default for ingress */

    _size = (int)size;
    sbpm_buf_size_wo_headroom = SBPM_BUF_SIZE - headroom;

    /* Allocate first; then in loop, copy and allocate next as long as needed. */
    rc = drv_sbpm_alloc_single_fill(sbpm_type, sbpm_id, _size, headroom, data, &head_bn);
    if (rc)
        goto error;
    if (_size <= sbpm_buf_size_wo_headroom)
    {
        /* We are done, short packet */
        new_bn = head_bn; /* Last BN = head BN */
        goto exit;
    }

    for (_size -= sbpm_buf_size_wo_headroom, data += sbpm_buf_size_wo_headroom, curr_bn = head_bn;
        _size > 0;
        _size -= SBPM_BUF_SIZE, data += SBPM_BUF_SIZE, curr_bn = new_bn)
    {
        rc = drv_sbpm_alloc_single_fill(sbpm_type, sbpm_id, _size, 0, data, &new_bn);
        if (rc)
            goto error;
        rc = drv_sbpm_connect_single(sbpm_type, sbpm_id, curr_bn, new_bn);
        if (rc)
        {
            drv_sbpm_free_list_num_bns(new_bn, 1);
            goto error;
        }
        _bns_num++;
    }

exit:

    if (bn0)
        *bn0 = head_bn;
    if (bn1)
        *bn1 = new_bn;
    if (bns_num)
        *bns_num = _bns_num;
    return 0;

error:
    if (head_bn != SBPM_INVALID_BUFFER_NUMBER)
        drv_sbpm_free_list_num_bns(head_bn, _bns_num);

    if (bn0)
        *bn0 = SBPM_INVALID_BUFFER_NUMBER;
    if (bn1)
        *bn1 = SBPM_INVALID_BUFFER_NUMBER;
    if (bns_num)
        *bns_num = 0;
    return rc;
}

static bdmf_error_t _drv_sbpm_free_list(sbpm_type_e sbpm_type, uint8_t sbpm_id, uint16_t head_bn, uint8_t num_bns)
{
    bdmf_error_t rc;
    unsigned int num_of_iters;

    rc = ag_drv_crdp_ing_sbpm_regs_bn_free_without_contxt_reg1_set(sbpm_id, 0, 0, 0);
    if (rc)
        return rc;
    rc = ag_drv_crdp_ing_sbpm_regs_bn_free_without_contxt_reg2_set(sbpm_id, head_bn, num_bns);
    if (rc)
        return rc;
    for (num_of_iters = 0; num_of_iters < SBPM_MAX_NUM_OF_ITERS; num_of_iters++)
    {
        crdp_ing_sbpm_regs_bn_free_without_contxt_rply reply;
        rc = ag_drv_crdp_ing_sbpm_regs_bn_free_without_contxt_rply_get(sbpm_id, &reply);

        if (rc)
            return rc;
        if (reply.rdy)
            break;
    }
    if (num_of_iters == SBPM_MAX_NUM_OF_ITERS)
        return BDMF_ERR_INTERNAL;

    return rc;
}

bdmf_error_t drv_sbpm_free_list_num_bns(uint16_t head_bn, uint8_t num_bns)
{
    return _drv_sbpm_free_list(SBPM_TYPE_INGRESS, BBH_RX_REPROCESSING, head_bn, num_bns);
}

bdmf_error_t drv_sbpm_free_egress(uint16_t head_bn)
{
    return _drv_sbpm_free_list(SBPM_TYPE_EGRESS, BBH_RX_REPROCESSING, head_bn, 1);
}

bdmf_error_t drv_sbpm_free_ingress(uint16_t head_bn)
{
    return _drv_sbpm_free_list(SBPM_TYPE_INGRESS, BBH_RX_REPROCESSING, head_bn, 1);
}

bdmf_error_t drv_sbpm_free_list(sbpm_type_e sbpm_type, uint16_t head_bn)
{
    uint8_t sbpm_id = BBH_RX_REPROCESSING; /* Default for ingress */
    return _drv_sbpm_free_list(sbpm_type, sbpm_id, head_bn, 1);
}

/* Implementation functions copied from crdp driver */
static bdmf_error_t drv_sbpm_alloc_single_internal(sbpm_type_e sbpm_type, uint8_t sbpm_id, uint16_t *bn, uint16_t sbpm_invalid_num)
{
    bdmf_error_t rc;
    int num_of_iters;
    crdp_ing_sbpm_regs_bn_alloc_rply regs_bn_alloc_rply_ing;
    crdp_ds_cmn_sbpm_regs_bn_alloc_rply regs_bn_alloc_rply_egr;
    bdmf_boolean alloc_bn_valid;
    bdmf_boolean rdy;
    uint16_t sa = 0;

    *bn = sbpm_invalid_num;

    rc = (sbpm_type == SBPM_TYPE_INGRESS ? 
         ag_drv_crdp_ing_sbpm_regs_bn_alloc_set(sbpm_id, sa):
         ag_drv_crdp_ds_cmn_sbpm_regs_bn_alloc_set(sbpm_id, sa));

    BDMF_TRACE_RET_IF_COND(rc , rc, "drv_sbpm_alloc_single_internal failed: sbpm id %d, err %d\n", sbpm_id, rc);

    for (num_of_iters = 0; num_of_iters < SBPM_MAX_NUM_OF_ITERS; num_of_iters++)
    {
        if (sbpm_type == SBPM_TYPE_INGRESS)
        {
            rc = ag_drv_crdp_ing_sbpm_regs_bn_alloc_rply_get(sbpm_id, &regs_bn_alloc_rply_ing);

            alloc_bn_valid = regs_bn_alloc_rply_ing.alloc_bn_valid;
            rdy = regs_bn_alloc_rply_ing.rdy;
        }
        else
        {
            rc = ag_drv_crdp_ds_cmn_sbpm_regs_bn_alloc_rply_get(sbpm_id, &regs_bn_alloc_rply_egr);

            alloc_bn_valid = regs_bn_alloc_rply_egr.alloc_bn_valid;
            rdy = regs_bn_alloc_rply_egr.rdy;
        }

        if (rdy && alloc_bn_valid)
            break;

#ifdef __UBOOT__
#ifdef CONFIG_GPL_RDP_GEN
        ACCESS_LOG(ACCESS_LOG_OP_SLEEP, 0, 10, 0);
#endif
        udelay(10);
#else
        bdmf_usleep(10);
#endif
    }

    if (num_of_iters < SBPM_MAX_NUM_OF_ITERS)
    {
        *bn = (sbpm_type == SBPM_TYPE_INGRESS ?  
               regs_bn_alloc_rply_ing.alloc_bn : regs_bn_alloc_rply_egr.alloc_bn);
    }
    else
        rc = BDMF_ERR_INTERNAL;

    return rc;
}

static bdmf_error_t drv_sbpm_alloc_single_fill(sbpm_type_e sbpm_type, uint8_t sbpm_id, uint32_t size, uint32_t headroom, uint8_t *data, uint16_t *bn)
{
    int rc;
    psram_mem_ipsram_memory_data _data = {};

    rc = drv_sbpm_alloc_single_internal(sbpm_type, sbpm_id, bn, SBPM_INVALID_BUFFER_NUMBER);
    if (rc)
       return rc;

    memcpy((uint8_t *)(&_data) + headroom, data, MIN(size, SBPM_BUF_SIZE - headroom));
    /* PSRAM_IPSRAM_2_RESP1 is same memory as PSRAM_IPSRAM_2 but provides access from ARM */
    return ag_drv_psram_mem_ipsram_memory_data_set(PSRAM_IPSRAM_2_RESP1, *bn, &_data);
}

static bdmf_error_t drv_sbpm_connect_single(sbpm_type_e sbpm_type, uint8_t sbpm_id, int16_t bn, uint16_t next_bn)
{
    bdmf_error_t rc;
    int num_of_iters;
    bdmf_boolean connect_ack, busy, rdy;

    rc = (sbpm_type == SBPM_TYPE_INGRESS ? 
         ag_drv_crdp_ing_sbpm_regs_bn_connect_set(sbpm_id, bn, BDMF_TRUE /*ack_req*/, next_bn) :
         ag_drv_crdp_ds_cmn_sbpm_regs_bn_connect_set(sbpm_id, bn, BDMF_TRUE /*ack_req*/, next_bn));
    BDMF_TRACE_RET_IF_COND(rc , rc, "drv_sbpm_connect_single failed: connect_set. sbpm id %d, reply get err %d\n", sbpm_id, rc);

    for (num_of_iters = 0; num_of_iters < SBPM_MAX_NUM_OF_ITERS; num_of_iters++)
    {
        rc = (sbpm_type == SBPM_TYPE_INGRESS ? 
            ag_drv_crdp_ing_sbpm_regs_bn_connect_rply_get(sbpm_id, &connect_ack, &busy, &rdy) :
            ag_drv_crdp_ds_cmn_sbpm_regs_bn_connect_rply_get(sbpm_id, &connect_ack, &busy, &rdy));

        BDMF_TRACE_RET_IF_COND(rc , rc, "drv_sbpm_connect_single failed: rply_get. sbpm id %d, reply get err %d\n", sbpm_id, rc);

        if (rdy && connect_ack)
            break;

#ifdef __UBOOT__
#ifdef CONFIG_GPL_RDP_GEN
        ACCESS_LOG(ACCESS_LOG_OP_SLEEP, 0, 10, 0);
#endif
        udelay(10);
#else
        bdmf_usleep(10);
#endif
    }

    if (num_of_iters == SBPM_MAX_NUM_OF_ITERS)
        return BDMF_ERR_INTERNAL;

    return BDMF_ERR_OK;
}

/* Helper function to get next BN - ingress only for crdp */
static uint16_t drv_sbpm_get_next_bn(uint16_t bn)
{
    uint16_t next_bn = SBPM_INVALID_BUFFER_NUMBER;
    bdmf_error_t rc;
    int num_of_iters;
    bdmf_boolean reply_busy, reply_bn_valid, reply_rdy;
    uint16_t reply_next_bn;

    /* For crdp, only ingress SBPM */
    rc = ag_drv_crdp_ing_sbpm_regs_get_next_set(0, bn);
    if (rc)
        return SBPM_INVALID_BUFFER_NUMBER;

    for (num_of_iters = 0; num_of_iters < SBPM_MAX_NUM_OF_ITERS; num_of_iters++)
    {
        rc = ag_drv_crdp_ing_sbpm_regs_get_next_rply_get(0, &reply_bn_valid, &reply_next_bn, &reply_busy, &reply_rdy);
        if (rc)
            return SBPM_INVALID_BUFFER_NUMBER;

        if (reply_rdy)
        {
            if (reply_bn_valid)
                next_bn = reply_next_bn;
            break;
        }
#ifdef __UBOOT__
#ifdef CONFIG_GPL_RDP_GEN
        ACCESS_LOG(ACCESS_LOG_OP_SLEEP, 0, 10, 0);
#endif
        udelay(10);
#else
        bdmf_usleep(10);
#endif
    }
    return next_bn;
}

/* Helper function to copy single SBPM to buffer */
static void drv_sbpm_copy_single(psram_mem_ipsram_memory_data *memory_data, int first,
                          uint8_t *dest_buffer, uint32_t *dest_index)
{
    int i = 0;
    uint32_t swapped;

    if (first)
    {
        /* Skip headroom in first sbpm header */
        i = 5;
        swapped = ((memory_data->memory_data[4]>>24)&0xff) |
                  ((memory_data->memory_data[4]<<8)&0xff0000) |
                  ((memory_data->memory_data[4]>>8)&0xff00) |
                  ((memory_data->memory_data[4]<<24)&0xff000000);
        dest_buffer[*dest_index + 1] = swapped& 0xff;
        dest_buffer[*dest_index] = (swapped>>8)& 0xff;
        *dest_index +=2;
    }

    for (; i < 32; i++)
    {
        swapped = ((memory_data->memory_data[i]>>24)&0xff) |
                  ((memory_data->memory_data[i]<<8)&0xff0000) |
                  ((memory_data->memory_data[i]>>8)&0xff00) |
                  ((memory_data->memory_data[i]<<24)&0xff000000);

        dest_buffer[*dest_index + 3] = swapped& 0xff;
        dest_buffer[*dest_index + 2] = (swapped >> 8)& 0xff;
        dest_buffer[*dest_index + 1] = (swapped >> 16) & 0xff;
        dest_buffer[*dest_index] = (swapped >> 24) & 0xff;
        *dest_index += 4;
    }
}

/* Copy list of SBPM buffers to destination buffer */
bdmf_error_t drv_sbpm_copy_list(uint16_t bn, uint8_t *dest_buffer)
{
    uint16_t next_bn;
    int i;
    uint32_t dest_index = 0;
    psram_mem_ipsram_memory_data memory_data;

    /* Get first buffer - use PSRAM_IPSRAM_2_RESP1 for ARM access */
    if (ag_drv_psram_mem_ipsram_memory_data_get(PSRAM_IPSRAM_2_RESP1, bn, &memory_data))
        return BDMF_ERR_INTERNAL;

    drv_sbpm_copy_single(&memory_data, 1, &dest_buffer[0], &dest_index);

    /* Copy remaining buffers in the list */
    for (i = 0; i < SBPM_MAX_NUM_OF_BNS; i++)
    {
        next_bn = drv_sbpm_get_next_bn(bn);
        if (next_bn == SBPM_INVALID_BUFFER_NUMBER)
        {
            break;
        }
        bn = next_bn;
        if (ag_drv_psram_mem_ipsram_memory_data_get(PSRAM_IPSRAM_2_RESP1, bn, &memory_data))
            return BDMF_ERR_INTERNAL;
        drv_sbpm_copy_single(&memory_data, 0, &dest_buffer[0], &dest_index);
    }
    
    if (i == SBPM_MAX_NUM_OF_BNS)
    {
        BDMF_TRACE_ERR("BAD LIST ALLOCATED, STOP SCANNING...., original bn is %d\n", bn);
        return BDMF_ERR_INTERNAL;
    }
    return BDMF_ERR_OK;
}


