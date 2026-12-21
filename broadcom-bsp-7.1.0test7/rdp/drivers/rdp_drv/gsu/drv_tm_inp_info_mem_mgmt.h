/*
* <:copyright-BRCM:2014:proprietary:standard
*
*    Copyright (c) 2014 Broadcom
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

#ifndef TM_INPUTINFO_MEMORY_MGMT_H
#define TM_INPUTINFO_MEMORY_MGMT_H


/* #define DRV_TM_INPUTINFO_DBG */

#define INP4_STATUS_SHIFT               4
#define INP4_STATUS_MASK                (0xF<<INP4_STATUS_SHIFT)
#define INP4_EMPTY                      (0x0<<INP4_STATUS_SHIFT)        /* 4b0000 */
#define INP4_SEG_1P                     (0x1<<INP4_STATUS_SHIFT)        /* 4b0001 */
#define INP4_SEG_2P                     (0x2<<INP4_STATUS_SHIFT)        /* 4b0010 */
#define INP4_SEG_4P                     (0x3<<INP4_STATUS_SHIFT)        /* 4b0011 */
#define INP4_SEG_12P                    (0x4<<INP4_STATUS_SHIFT)        /* 4b01xx - xx : idx (0:2) of the current 4-inp segment in the 12-inp segment */
#define INP4_SEG_28P                    (0x8<<INP4_STATUS_SHIFT)        /* 4b1xxx - xxx: idx (0:6) of the current 4-inp segment in the 28-inp segment */
#define INP4_SEG_16P                    INP4_SEG_4P                     /* 4b0011 - Consists in 4 4-input segemnts */

#define INP4_BITMAP_MASK                0xF

#define NB_INP4_SEG_TYPE                6                               /* Corresponding to the 6 segment lengths of 1, 2, 4, 12 , 28 inputs (bottom memory) and 16 inputs (top memory) */
#define INP1_SEG_IDX                    0                               /* The  1-inp segment index */
#define INP2_SEG_IDX                    1                               /* The  2-inp segment index */
#define INP4_SEG_IDX                    2                               /* The  4-inp segment index */
#define INP12_SEG_IDX                   3                               /* The 12-inp segment index */
#define INP28_SEG_IDX                   4                               /* The 28-inp segment index */
#define INP16_SEG_IDX                   (NB_INP4_SEG_TYPE-1)            /* The 16-inp segment is the last idx of all segment dependant vectors */
#define INP0_SEG_IDX                    NB_INP4_SEG_TYPE                /* The  0-inp segment index - it is a dummy segment type only used in segLength[] and segLabel[] definitions */

extern uint8_t regularType2SegLabel[];
extern uint8_t regularType2SegType[];

/*******************************************************************************************************************/
/* Structure to represent the InputInfo Memory state                                                               */
/* Used by the InputInfo memory management functions                                                               */
/*                                                                                                                 */
/* All pointers and size are in InputInfo size unit (6bytes) and relative to the vport HW input info base address. */
/*******************************************************************************************************************/
typedef struct tm_tree_inputInfoMem_status
{
    uint16_t      size;                                   /* Size in InputInfo size unit of the reserved HW InputInfo memory space - Must be multiple of 4. */
    uint16_t      freeInpPtr[NB_INP4_SEG_TYPE];           /* First pointer to a free x-input segment in inputInfo memory                                    */                                                          
    uint16_t      end4inpPtr;                             /* Pointer to the next 4-inp segment after the last one assigned (in memory space).               */
                                                          /* Starting from that pointer there are not more 4-inp segment assigned.                          */
    uint8_t      *status4inp;                             /* b7-4: 4-inp block status ; b3-0: Connection bitmap - Pointer to a vector of (size>>2) size.    */
} tm_tree_inputInfoMem_status;

void initInputInfoMemory           (tm_tree_inputInfoMem_status *inputInfoStatus  , uint8_t *status4inp);
void resetInputInfoMemory          (tm_tree_inputInfoMem_status *inputInfoStatus  , uint32_t size);
void input_info_segment_release    (tm_tree_inputInfoMem_status *input_info_status, uint16_t seg_ptr , int seg_length);
void input_info_segment_change_type(tm_tree_inputInfoMem_status *input_info_status, uint16_t seg_ptr , int seg_length, uint8_t seg_type);
int  updateFreeInputInfoPointers   (tm_tree_inputInfoMem_status *inputInfoStatus);
int  connectInputInfo              (tm_tree_inputInfoMem_status *inputInfoStatus  , uint16_t *segPtr , int segType , int idx, tm_extra_inp_info_ptr_state *current_extra_ptr_state, int *new_inp4_seg, tm_input_info_mem_change *input_info_mem_change);
int  disconnectInputInfo           (tm_tree_inputInfoMem_status *inputInfoStatus, uint16_t *segPtr, int segType, int idx, int nb, tm_extra_inp_info_ptr_state *current_extra_ptr_state, int *new_inp4_seg, tm_input_info_mem_change *input_info_mem_change);
int  get_free_input_info_segment   (tm_tree_inputInfoMem_status *input_info_status, uint16_t *seg_ptr, int seg_type,          tm_extra_inp_info_ptr_state *current_extra_ptr_state, int *new_inp4_seg, tm_input_info_mem_change *input_info_mem_change);
#endif
