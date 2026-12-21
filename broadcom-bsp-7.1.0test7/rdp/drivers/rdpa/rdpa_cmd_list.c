/*
* <:copyright-BRCM:2020-2020:proprietary:standard
*
*    Copyright (c) 2020-2020 Broadcom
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


/* Function: update_rdd_context_command_list()
 * Description: Function to keep logic of moving command list from RDPA to RDD flow context
 *              Shared across ucast, L2_ucast and mcast */ 

#include "rdd.h"
#include "rdd_fw_defs.h"
#include "bdmf_data_types.h"
#include "rdpa_cmd_list.h"
#include <rdpa_api.h>

#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
#if CHIP_VER >= RDP_GEN_100
#define SECOND_CMD_LIST_MAX_LEN 80
#endif
#endif

int rdpa_cmd_list_update_context(cmd_list_update_params_t *p, int *overflow)
{
    uint32_t rdpa_cmd_list_len = p->rdpa_cmd_list_len;
#if CHIP_VER >= RDP_GEN_60
    uint32_t rdpa_cmd_list_data_len = p->rdpa_cmd_list_data_len;
    uint32_t rdd_cmd_list_offset = p->rdd_cmd_list_offset;
#endif
    uint32_t rdpa_cmd_list_offset = 0, max_size;
    uint8_t *cntxt_ptr = p->rdd_cmd_list_p;

    /* Check if context needs to be split into two flows */
    if (p->rdpa_cmd_list_len > p->rdd_cmd_list_max_size)
    {
#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
#if CHIP_VER >= RDP_GEN_60
        uint32_t cmd_list_8B_align_end_offset = p->rdd_cmd_list_max_size & (~0x7);

        /* Optional: Add logic here to protect against XPE instructions > rdd_cmd_list_max_size */
        if (*overflow)
        {
            /* Second flow contains only the XPE instructions i.e. zero data */
            if (p->rdpa_cmd_list_data_len > p->rdd_cmd_list_max_size)
            {
                rdpa_cmd_list_len = rdpa_cmd_list_len - cmd_list_8B_align_end_offset;
                rdpa_cmd_list_offset = cmd_list_8B_align_end_offset;
                rdpa_cmd_list_data_len = rdpa_cmd_list_data_len - cmd_list_8B_align_end_offset;
            }
            else
            {
                rdpa_cmd_list_len -= rdpa_cmd_list_data_len;
                rdpa_cmd_list_offset = rdpa_cmd_list_data_len;
                rdpa_cmd_list_data_len = 0;
            }
            rdd_cmd_list_offset = p->rdd_cmd_list1_offset;
            cntxt_ptr = p->rdd_cmd_list1_p;
        }
        else
        {
#if CHIP_VER >= RDP_GEN_100
            uint32_t rdpa_2nd_cmd_list_len = rdpa_cmd_list_len - cmd_list_8B_align_end_offset;

            if (rdpa_2nd_cmd_list_len > SECOND_CMD_LIST_MAX_LEN)
                BDMF_TRACE_RET(BDMF_ERR_RANGE, "cmd list length (%d) is too long\n", rdpa_cmd_list_len);
#endif
            /* First flow contains only the data i.e. zero XPE instructions.
             * But if the data is not a multiple of 8, one undefined word will
             * be copied to instruction memory.  Therefore, first flow must be data */
            if (p->rdpa_cmd_list_data_len > p->rdd_cmd_list_max_size)
            {
                /* end of classification result should be alighned to 8 for the next natc result*/
                rdpa_cmd_list_len = cmd_list_8B_align_end_offset;
                rdpa_cmd_list_data_len = cmd_list_8B_align_end_offset;
            }
            else
                rdpa_cmd_list_len = rdpa_cmd_list_data_len;
        }
#else /* GPE */
        if (*overflow)
        {
            /* First flow contains the max size that can fit */
            rdpa_cmd_list_len = p->rdd_cmd_list_max_size;
        }
        else
        {
            /* Second flow contains the remaining */
            rdpa_cmd_list_len = rdpa_cmd_list_len - p->rdd_cmd_list_max_size;
            rdpa_cmd_list_offset = p->rdd_cmd_list_max_size;
        }
#endif
#else
        BUG();
#endif
    }
    
    p->rdd_cmd_list_len_32 = (rdpa_cmd_list_len + 3) >> 2;
#if CHIP_VER >= RDP_GEN_60
    p->rdd_q_bytes_cnt = (rdpa_cmd_list_data_len + rdd_cmd_list_offset) >> 2;
#endif

    if (p->spdsvc)
    {
        /* SpdSvc overloads the command list with STREAM..... pattern
         * Even though the command list size is ZERO, copy everything */
        memcpy(p->rdd_cmd_list_p, p->rdpa_cmd_list_p + rdpa_cmd_list_offset, p->rdd_cmd_list_max_size);
    }
    else if (p->tunnel_header)
    {
        /* Tunnel flow overloads command list with regular data
         * no need to set cmd_list field */ 
        return 0;
    }
    else
    {
        /* TODO/Figure-out: Still a mystery as why below could have any issues;
         * For RGEN6, we are forced to copy command list in multiple of 8Bytes 
         * We MUST only be required to copy the RDPA cmd list as per rdpa_cmd_list_len 
         * and set the other bytes as all zeros. 
         */
        /* ALWAYS copy multiple of 8Bytes
         * Note: rdpa_cmd_list_len may change below, so use with caution afterwards */
        /*rdpa_cmd_list_len = ((rdpa_cmd_list_len + 7) >> 2) << 2;*/
        rdpa_cmd_list_len = p->rdd_cmd_list_len_32 << 2;
        /* Copy only the relevant data */
        memcpy(cntxt_ptr, p->rdpa_cmd_list_p + rdpa_cmd_list_offset, rdpa_cmd_list_len);
        /* Set remaining to zero */
#if CHIP_VER >= RDP_GEN_60
        if ((p->rdpa_cmd_list_len > p->rdd_cmd_list_max_size) && ((*overflow)))
            max_size = 116;
        else
#endif        
            max_size = p->rdd_cmd_list_max_size;
        memset(cntxt_ptr+rdpa_cmd_list_len, 0, max_size-rdpa_cmd_list_len);
    }

    if (p->rdpa_cmd_list_len > p->rdd_cmd_list_max_size)
    {
        /* Flip the overflow bit */
        *overflow ^= 1;
    }
    return 0;
}

