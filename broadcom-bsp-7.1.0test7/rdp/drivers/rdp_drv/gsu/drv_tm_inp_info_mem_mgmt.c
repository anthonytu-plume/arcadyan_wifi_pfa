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


/*****************************************************************************/
/*                                                                           */
/* Include files                                                             */
/*                                                                           */
/*****************************************************************************/
/* #include <string.h> */
#include "drv_tm_common.h"
#include "drv_tm_inp_info_mem_mgmt.h"
#include "rdp_platform.h"
#include "GSU_contexts.h"
#ifndef ONU
#include "drv_tm_util.h"
#endif

/* #define DRV_TM_INPUTINFO_DBG */

uint8_t regularType2SegLabel[4]       = {INP4_EMPTY  ,INP4_SEG_4P ,INP4_SEG_12P ,INP4_SEG_28P };
uint8_t regularType2SegType[4]        = {INP0_SEG_IDX,INP4_SEG_IDX,INP12_SEG_IDX,INP28_SEG_IDX};
uint8_t segLength[NB_INP4_SEG_TYPE+1] = {1,2,4,12,28,16,0};
uint8_t segLabel[NB_INP4_SEG_TYPE+1]  = {INP4_SEG_1P,INP4_SEG_2P,INP4_SEG_4P,INP4_SEG_12P,INP4_SEG_28P,INP4_SEG_16P,INP4_EMPTY};

#ifdef DRV_TM_INPUTINFO_DBG
uint8_t nb_change_max = 0;
#endif

extern dev_log_id drv_tm_mem_mgmt_log_id;

void input_info_segment_release(tm_tree_inputInfoMem_status *input_info_status, uint16_t seg_ptr, int seg_length)
{
    /* Provided argument must address complete 4-inp segments */
    assert(((seg_ptr & 0x3) == 0) && ((seg_length & 0x3) == 0));

    memset(&input_info_status->status4inp[seg_ptr >> 2], INP4_EMPTY, (seg_length >> 2));
};

void input_info_segment_change_type(tm_tree_inputInfoMem_status *input_info_status, uint16_t seg_ptr, int seg_length, uint8_t seg_label)
{
    uint8_t *status4inp = &input_info_status->status4inp[seg_ptr >> 2];
    int     i;

    /* Provided argument must address complete 4-inp segments */
    assert(((seg_ptr & 0x3) == 0) && ((seg_length & 0x3) == 0));

    for (i = 0; i < (seg_length >> 2); i++)
        status4inp[i] = seg_label | (status4inp[i] & INP4_BITMAP_MASK);
};

/*****************************************************************************************************************/
/* Initialize and reset inputInfoStatus structure                                                                */
/* size        : Size in [byte] of the reserved HW InputInfo memory space                                        */
/*             : The memory size is floored to a multiple of 4 InputInfo entry size (4*sizeof(gsu_input_info_t)) */
/*             : and stored in [InputInfo] unit in <size> fields of tm_tree_inputInfoMem_status structure.       */
/* status4inp  : Pointer to occupancy bitmap - 4 InputInfo per uint8_t - specific format                         */
/*****************************************************************************************************************/
void initInputInfoMemory(tm_tree_inputInfoMem_status *inputInfoStatus, uint8_t *status4inp)
{
    memset(inputInfoStatus,0,sizeof(tm_tree_inputInfoMem_status));
    inputInfoStatus->status4inp = status4inp;

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_mem_mgmt_log_id, "initInputInfoMemory: memSize = %5d [InputInfo] = %5d bytes\n",inputInfoStatus->size,(uint32_t)inputInfoStatus->size*sizeof(gsu_input_info_t)); */
}

void resetInputInfoMemory(tm_tree_inputInfoMem_status *inputInfoStatus, uint32_t size)
{
    int i;

    /* Convert size in [Input_info] - Must be multiple of 4 */
    size /= sizeof(gsu_input_info_t);
    size &= ~0x3;

    /* reset inputInfoStatus and status4inp bitmap */
    inputInfoStatus->size       = size;
    inputInfoStatus->end4inpPtr = 0;
    for (i = 0; i < NB_INP4_SEG_TYPE; i++)
        inputInfoStatus->freeInpPtr[i] = 0;

    memset(inputInfoStatus->status4inp ,0, inputInfoStatus->size>>2);
}

int updateFreeInputInfoPointers(tm_tree_inputInfoMem_status *inputInfoStatus)
{
    /*************************************************************/
    /* end4inpPtr must have meaningful values even if not exact: */
    /* This means:                                               */
    /*    Effective end4inpPtr    <= inputInfoStatus->end4inpPtr */
    /*************************************************************/
    uint16_t  end4inpPtr    = inputInfoStatus->end4inpPtr;
    uint16_t  endInpPtr     = inputInfoStatus->size;
    uint8_t  *status4inpPtr = inputInfoStatus->status4inp;
    uint16_t  freeSegPtr[NB_INP4_SEG_TYPE];
    uint16_t  freeSegLength[NB_INP4_SEG_TYPE];
    uint8_t   ptrToFind;
    uint8_t   status4inp;
    int       errorCode;
    int       inpIdx;
    int       startIdx;
    int       stopIdx;
    int       length;
    int       i;

    bcmos_bool completed = BCMOS_FALSE;

    errorCode = TM_INP_INFO_NO_ERROR;

    for (i=0;i<NB_INP4_SEG_TYPE;i++)
    {
        freeSegPtr[i]    = NO_DATA;
        freeSegLength[i] = NO_DATA;
    }

    inpIdx     = 0;
    status4inp = *status4inpPtr;
    ptrToFind  = (1<<(NB_INP4_SEG_TYPE+1))-1;     /* 1<<NB_INP4_SEG_TYPE : look for updated end4inpPtr */

    while (ptrToFind && (errorCode==NO_ERROR))
    {
        /* Look for the first empty 4-inp segment starting from inpIdx */
        while ( (                         ((status4inp&INP4_STATUS_MASK) != INP4_EMPTY)                                                      ) &&
                ( ((ptrToFind&0x1)==0) || ((status4inp&INP4_STATUS_MASK) != INP4_SEG_1P) || ((status4inp&INP4_BITMAP_MASK) == 0xF)           ) &&
                ( ((ptrToFind&0x2)==0) || ((status4inp&INP4_STATUS_MASK) != INP4_SEG_2P) || (((status4inp&0xC)!=0) && ((status4inp&0x3)!=0)) )
              )
        {
            inpIdx += 4;
            if (inpIdx >= endInpPtr)      /* Vector end reached */
            {
                completed = BCMOS_TRUE;
                break;
            }

            status4inpPtr++;
            status4inp = *status4inpPtr;
        }

        /* Stop loop if search completed */
        if (completed)
            break;

        startIdx = inpIdx;

        if (((status4inp&INP4_STATUS_MASK) == INP4_SEG_1P) ||
            ((status4inp&INP4_STATUS_MASK) == INP4_SEG_2P)
           )
        {
            /* 4-inp block reserved for 1- or 2-inp segment allocation. */
            /* There is at least one InputInfo connected.               */
            /* Length of the segment to look for                        */

            int lUnit = ((status4inp&INP4_STATUS_MASK) == INP4_SEG_1P) ? segLength[0] : segLength[1];

            i = 0;
            while (status4inp&(((1<<lUnit)-1)<<i))
                i += lUnit;

            if (lUnit==1)
            {
                if ((status4inp&INP4_BITMAP_MASK) == 0x2)
                {
                    i      = 2;
                    length = 2;
                }
                else
                {
                    length = MIN(4-i,3);
                    while (status4inp&(((1<<length)-1)<<i))
                        length--;
                }
            }
            else
                length = lUnit;

            if (ptrToFind & lUnit)
            {
                if (length < freeSegLength[lUnit-1])
                {
                    freeSegPtr[lUnit-1]    = startIdx+i;
                    freeSegLength[lUnit-1] = length;
                    if (length == lUnit)
                        ptrToFind &= ~lUnit;
                }
            }

            inpIdx += 4;
            if (inpIdx >= endInpPtr)      /* Range end reached */
            {
                completed = BCMOS_TRUE;
                break;
            }

            status4inpPtr++;
            status4inp = *status4inpPtr;
        }
        else
        {
            /* Un-allocated 4-inp block */
            /* Look for the first non-empty 4-inp segment starting from inpIdx */
            if (startIdx == end4inpPtr)
            {
                inpIdx    = endInpPtr;
                completed = BCMOS_TRUE;
            }
            else
            {
                while ((status4inp&INP4_STATUS_MASK) == INP4_EMPTY)
                {
                    inpIdx += 4;
                    if (inpIdx >= endInpPtr)  /* Range end reached */
                    {
                        completed = BCMOS_TRUE;
                        break;
                    }

                    status4inpPtr++;
                    status4inp = *status4inpPtr;
                }
            }
            stopIdx = inpIdx;

            /* Free input segment identified: [startIdx:stopIdx] */
            length  = stopIdx-startIdx;

            /* Update end4inpPtr */
            if (stopIdx == endInpPtr)
            {
                end4inpPtr = startIdx;
                ptrToFind &= ~(1<<NB_INP4_SEG_TYPE);
            }

            /* Update freeInpPtr[i] */
            i = 0;
            while (ptrToFind && (i<NB_INP4_SEG_TYPE))
            {
                if ((length >= segLength[i]) && (length < freeSegLength[i]))
                {
                    freeSegPtr[i]    = startIdx;
                    freeSegLength[i] = length;
                    if (length == segLength[i])
                        ptrToFind &= ~(1<<i);
                }
                i++;
            }

            if (completed)
                break;
        }
    }
  
    /* Update end4inpPtr pointer */
    inputInfoStatus->end4inpPtr = end4inpPtr;

    for (i=0;i<NB_INP4_SEG_TYPE;i++)
        inputInfoStatus->freeInpPtr[i] = freeSegPtr[i];

#ifdef DRV_TM_INPUTINFO_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_mem_mgmt_log_id, "updateFreeInputInfoPointers   : status4inp Ptr[end4inp:start16inp] = [ %4d %4d]  -  freeSegPtr[1:2:4:12:28:16] = [ %4d %4d %4d %4d %4d %4d ]  length = [ %4d %4d %4d %4d %4d %4d ]\n",inputInfoStatus->end4inpPtr,endInpPtr,
             inputInfoStatus->freeInpPtr[0],inputInfoStatus->freeInpPtr[1],inputInfoStatus->freeInpPtr[2],inputInfoStatus->freeInpPtr[3],inputInfoStatus->freeInpPtr[4],inputInfoStatus->freeInpPtr[5],
             freeSegLength[0],freeSegLength[1],freeSegLength[2],freeSegLength[3],freeSegLength[4],freeSegLength[5]);
#endif

    return errorCode;
}

int get_free_input_info_segment(tm_tree_inputInfoMem_status *input_info_status, uint16_t *seg_ptr, int seg_type, tm_extra_inp_info_ptr_state *current_extra_ptr_state, int *new_inp4_seg, tm_input_info_mem_change *input_info_mem_change)
{
    /****************************************************************************************************************************************/
    /* The function returns the start pointer <*seg_ptr> of a new free Input Info segment request of type <seg_type>                        */
    /* If request satisfied, it updates the internal Input Info memory status                                                               */
    /* Logging of original state is also implemented in order to revert modifications if needed                                             */
    /* Inputs:                                                                                                                              */
    /*     *input_info_status       : Pointer to internal tm_tree_inputInfoMem_status structure                                             */
    /*      seg_type                : Type of requested Input Info segment                                                                  */
    /*     *current_extra_ptr_state : State of the extra inp_info_ptr table  prior to local modifications (needed for potential cmd revert) */
    /*     *input_info_mem_change   : Pointer where to log Input Info status prior to local modifications (needed for potential cmd revert) */
    /* Outputs:                                                                                                                             */
    /*     *seg_ptr                 : Pointer to the start of the requested Input Info segment                                              */
    /*     *new_inp4_seg            : Accumulate number of newly allocated Input Info 4-inp segments (debug only)                           */
    /****************************************************************************************************************************************/
    int                          change_idx      =  input_info_mem_change->nb_change;
    tm_extra_inp_info_ptr_state *extra_ptr_state = &input_info_mem_change->mem_state[change_idx].extra_ptr_state;
    tm_mem_byte_segment         *mem_segment     = &input_info_mem_change->mem_state[change_idx].mem_segment;

    uint8_t *status4inp = input_info_status->status4inp;
    uint8_t  seg_length = segLength[seg_type];
    uint8_t  seg_label  = segLabel[seg_type];
    int      new_seg    = 0;
    int      i;

    *seg_ptr = input_info_status->freeInpPtr[seg_type];
    if (*seg_ptr == NO_DATA)
        return TM_INP_INFO_NO_MEMORY_ERROR;

    status4inp += *seg_ptr >> 2;
    seg_length += *seg_ptr & 0x3;

    /* Log current Input Info Memory status and make potential modifications */
    if (current_extra_ptr_state != NULL)
        memcpy(extra_ptr_state, current_extra_ptr_state, sizeof(tm_extra_inp_info_ptr_state));
    else
        extra_ptr_state->inp_info_ptr_idx = NO_DATA;
    mem_segment->offset = (*seg_ptr >> 2);
    mem_segment->length = ((seg_length + 3) >> 2);

    if (*status4inp == INP4_EMPTY)
        new_seg = ((seg_length + 3) >> 2);
    *new_inp4_seg += new_seg;

    for (i = 0; i < ((seg_length + 3) >> 2); i++)
    {
        mem_segment->data[i] = status4inp[i];
        status4inp[i] |= seg_label;
    }

    /* Increment number of Input Info memory backup segments */
    input_info_mem_change->nb_change = change_idx + 1;
#ifdef DRV_TM_INPUTINFO_DBG
    if (input_info_mem_change->nb_change > nb_change_max)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_mem_mgmt_log_id, "get_free_input_info_segment   : nb_change_max = %2d --> %2d\n",nb_change_max,input_info_mem_change->nb_change);
        nb_change_max = input_info_mem_change->nb_change;
    }

    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_mem_mgmt_log_id, "get_free_input_info_segment   : [*segPtr:segType:lg ] = [ %4d : %1d : %4d ] - status4inp[ %4d : %4d ][ %4d ] = 0x%2x --> 0x%2x  -  new_seg = %2d [4inp]\n",
               *seg_ptr,seg_type,segLength[seg_type],(*seg_ptr >> 2),(*seg_ptr >> 2) + ((seg_length + 3) >> 2) - 1,*seg_ptr >> 2,mem_segment->data[0],status4inp[0],new_seg);
#endif
    assert(input_info_mem_change->nb_change < INPUT_INFO_MEM_CHANGE_MAX);

    /*******************************************************************************/
    /* Update end4inpPtr and free pointers depending on the requested segment type */
    /*******************************************************************************/
    /* 4-inp segment(s) assigned at bottom side of the memory ==> Update end4inpPtr */
    input_info_status->end4inpPtr = MAX(input_info_status->end4inpPtr,(*seg_ptr + segLength[seg_type] + 3) & 0xFFFC);
    updateFreeInputInfoPointers(input_info_status);

    return TM_INP_INFO_NO_ERROR;
}

int connectInputInfo(tm_tree_inputInfoMem_status *inputInfoStatus, uint16_t *segPtr, int segType, int idx, tm_extra_inp_info_ptr_state *current_extra_ptr_state, int *new_inp4_seg, tm_input_info_mem_change *input_info_mem_change)
{
    /* Connect <idx> input from <segType> inputInfo segment starting from <*segPtr>             */
    /* If (*segPtr == NO_DATA) , a new segment must be allocated; Address fed back in <*segPtr> */
    uint16_t                     memSize         = inputInfoStatus->size;
    uint8_t                     *status4inp      = inputInfoStatus->status4inp;
    int                          length          = segLength[segType];
    int                          change_idx      = input_info_mem_change->nb_change;
    tm_extra_inp_info_ptr_state *extra_ptr_state = &input_info_mem_change->mem_state[change_idx].extra_ptr_state;
    tm_mem_byte_segment         *mem_segment     = &input_info_mem_change->mem_state[change_idx].mem_segment;
    bcmos_bool                   updateStatus    = BCMOS_FALSE;
    uint16_t                     inp_info_ptr    = *segPtr;
    int                          new_seg         = 0;
    int                          i;

#ifdef DRV_TM_INPUTINFO_DBG
    uint8_t   status4inpDbg;
    int       tmpDbg;
    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_mem_mgmt_log_id, "connectInputInfo              : [*segPtr:segType:idx] = [ %4d : %1d : %4d ] - Begin\n",*segPtr,segType,idx); */
#endif

    if ((idx<0) || (idx >= length))
        return TM_INP_INFO_INPUT_IDX_ERROR;

    if (*segPtr == NO_DATA)
    {
        /* Log current Input Info Memory status and make segment allocation */
        if (get_free_input_info_segment(inputInfoStatus, segPtr, segType, current_extra_ptr_state, &new_seg, input_info_mem_change))
            return TM_INP_INFO_NO_MEMORY_ERROR;
        updateStatus = BCMOS_TRUE;
    }
    else
    {
        if (*segPtr >= memSize)
            return TM_INP_INFO_OUT_OF_MEMORY_ERROR;
    }
    *new_inp4_seg += new_seg;

    status4inp += *segPtr >> 2;
    length     += *segPtr & 0x3;
    idx        += *segPtr & 0x3;
#ifdef DRV_TM_INPUTINFO_DBG
    tmpDbg        = *segPtr >> 2;
    status4inpDbg = status4inp[idx>>2];;
#endif

    /* Sanity check */
    if ((*segPtr & 0x3) && (((*status4inp & INP4_STATUS_MASK) != segLabel[segType]) || (*status4inp & (1<<idx))))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_mem_mgmt_log_id, "connectInputInfo              : Connect 4-inp segment: segPtr = 0x%8x  [type:idx] = [%1d:%3d]  -  status4inp = 0x%02x  -  ALARM 4-inp segment incompatible with request\n",(uint16_t)(*segPtr),segType,idx,*status4inp);
        *segPtr = inp_info_ptr;             /* Revert potential new segment assignment */
        return TM_INP_INFO_CONNECTION_ERROR;
    }

    /* Check all 4-inp block modifications are valid */
    for (i=0;i<((length+3)>>2);i++)
    {
        if ((status4inp[i] & INP4_STATUS_MASK) && ((status4inp[i] & INP4_STATUS_MASK) != segLabel[segType]))
        {
            /* Once a segment type has been defined, it can not change */
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_mem_mgmt_log_id, "connectInputInfo              : Connect 4-inp segment: segPtr = %4d  [type:idx] = [%1d:%3d]  -  status4inp[%4d/4][cur:req] = [ 0x%2x : 0x%2x ]  -  ALARM 4-inp segment status can not change\n",(uint16_t)(*segPtr),segType,idx,((uint16_t)(*segPtr)+(i<<2)),*status4inp,segLabel[segType]);
            *segPtr = inp_info_ptr;           /* Revert potential new segment assignment */
            return TM_INP_INFO_CONNECTION_ERROR;
        }
    }

    /* Log current Input Info Memory status and make modifications now that all validations are done */
    if (!updateStatus)
    {
        memcpy(extra_ptr_state, current_extra_ptr_state, sizeof(tm_extra_inp_info_ptr_state));
        mem_segment->offset = (*segPtr >> 2);
        mem_segment->length = ((length+3)>>2);

        for (i=0;i<((length+3)>>2);i++)
            mem_segment->data[i] = status4inp[i];
    }

#ifdef DRV_TM_INPUTINFO_DBG
    for (i=0;i<((length+3)>>2);i++)
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_mem_mgmt_log_id, "connectInputInfo              : [*segPtr:segType:idx] = [ %4d : %1d : %4d ] - status4inp[ %4d : %4d ][ %4d ] = 0x%2x\n",*segPtr,segType,idx,tmpDbg,tmpDbg+((length-1)>>2),tmpDbg+i,status4inp[i]);
#endif

    /* Mark <idx> input as connected */
    status4inp  += (idx>>2);
    *status4inp |= (1<<(idx&3));

#ifdef DRV_TM_INPUTINFO_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_mem_mgmt_log_id, "connectInputInfo              : [*segPtr:segType:idx] = [ %4d : %1d : %4d ] - status4inp[ %4d : %4d ][ %4d ] = 0x%2x --> 0x%2x  -  new_seg = %2d [4inp]\n",*segPtr,segType,idx,tmpDbg,tmpDbg+((length-1)>>2),tmpDbg+(idx>>2),status4inpDbg,*status4inp,new_seg);
#endif

    if (updateStatus)
    {
        /*******************************************************************************/
        /* Update end4inpPtr and free pointers depending on the connected segment type */
        /*******************************************************************************/
        /* 4-inp segment(s) assigned at bottom side of the memory ==> Update end4inpPtr */
        inputInfoStatus->end4inpPtr = MAX(inputInfoStatus->end4inpPtr,(*segPtr+segLength[segType]+3)&0xFFFC);
        updateFreeInputInfoPointers(inputInfoStatus);
    }
    else
    {
        /* Increment number of Input Info memory backup segments */
        input_info_mem_change->nb_change = change_idx + 1;
#ifdef DRV_TM_INPUTINFO_DBG
        if (input_info_mem_change->nb_change > nb_change_max)
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_mem_mgmt_log_id, "connectInputInfo              : nb_change_max = %2d --> %2d\n",nb_change_max,input_info_mem_change->nb_change);
            nb_change_max = input_info_mem_change->nb_change;
        }
#endif
        assert(input_info_mem_change->nb_change < INPUT_INFO_MEM_CHANGE_MAX);
    }

    return TM_INP_INFO_NO_ERROR;
}

int disconnectInputInfo(tm_tree_inputInfoMem_status *inputInfoStatus, uint16_t *segPtr, int segType, int idx, int nb, tm_extra_inp_info_ptr_state *current_extra_ptr_state, int *new_inp4_seg, tm_input_info_mem_change *input_info_mem_change)
{
    /* Disconnect [idx:(idx+nb-1)] inputs from <segType> inputInfo segment starting from <*segPtr> */
    /* If no input remains connected, de-allocate the complete segment, freeing some memory space        */
    uint16_t                     memSize         =  inputInfoStatus->size;
    uint8_t                     *status4inp      =  inputInfoStatus->status4inp;
    int                          length          =  segLength[segType];
    int                          change_idx      =  input_info_mem_change->nb_change;
    tm_extra_inp_info_ptr_state *extra_ptr_state = &input_info_mem_change->mem_state[change_idx].extra_ptr_state;
    tm_mem_byte_segment         *mem_segment     = &input_info_mem_change->mem_state[change_idx].mem_segment;
    bcmos_bool                   noConnection;
    bcmos_bool                   deAllocate;
    int                          new_seg         = 0;
    int                          idx_start;
    int                          idx_stop;
    int                          i;

#ifdef DRV_TM_INPUTINFO_DBG
    uint8_t   status4inpDbg;
    int       tmpDbg;
    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_mem_mgmt_log_id, "disconnectInputInfo           : [*segPtr:segType:idx:nb] = [ %4d : %1d : %4d : %4d ] - Begin\n",*segPtr,segType,idx,nb); */
#endif

    if ((*segPtr == NO_DATA) || (segType == INP0_SEG_IDX) || (nb == 0))
        return TM_INP_INFO_NO_ERROR;    /* Nothing to do - Segment not allocated */
    else if ((*segPtr+length) > memSize)
        return TM_INP_INFO_OUT_OF_MEMORY_ERROR;

    if ((idx<0) || ((idx+nb-1) >= length))
        return TM_INP_INFO_INPUT_IDX_ERROR;

    status4inp += *segPtr >> 2;
    length     += *segPtr & 0x3;
    idx        += *segPtr & 0x3;
    idx_start   = idx;
    idx_stop    = idx + nb;
#ifdef DRV_TM_INPUTINFO_DBG
    tmpDbg        = *segPtr >> 2;
    status4inpDbg = status4inp[idx>>2];;
#endif
  
    /* Check <idx> input is connected when nb==1, meaning we explicitely want to disconnect one single connection */
    if ((nb == 1) && ((status4inp[idx>>2] & (1<<(idx&0x3))) == 0))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_mem_mgmt_log_id, "disconnectInputInfo           : Disconnect 4-inp segment: segPtr = 0x%8x  [type:idx] = [%1d:%3d]  -  status4inp = %x2x  -  ALARM idx input not connected\n",(uint16_t)(*segPtr),segType,idx,status4inp[idx>>2]);
        return TM_INP_INFO_CONNECTION_ERROR;
    }

    /* Log current Input Info Memory status and make modifications now that all validations are done */
    memcpy(extra_ptr_state, current_extra_ptr_state, sizeof(tm_extra_inp_info_ptr_state));
    mem_segment->offset = (*segPtr >> 2);
    mem_segment->length = ((length+3)>>2);
    for (i=0;i<((length+3)>>2);i++)
    {
        mem_segment->data[i] = status4inp[i];
        status4inp[i]       &= ~((1 << MIN(idx_stop,4)) - (1 << MIN(idx_start,4)));
        idx_start            = (idx_start > 4) ? idx_start - 4 : 0;
        idx_stop             = (idx_stop  > 4) ? idx_stop  - 4 : 0;
    }

    /* Increment number of Input Info memory backup segments */
    input_info_mem_change->nb_change = change_idx + 1;
#ifdef DRV_TM_INPUTINFO_DBG
    if (input_info_mem_change->nb_change > nb_change_max)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_mem_mgmt_log_id, "disconnectInputInfo           : nb_change_max = %2d --> %2d\n",nb_change_max,input_info_mem_change->nb_change);
        nb_change_max = input_info_mem_change->nb_change;
    }
#endif
    assert(input_info_mem_change->nb_change < INPUT_INFO_MEM_CHANGE_MAX);

    /* Check if the segment has still some connection and if 4-inp segments can be de-allocated */
    noConnection = (status4inp[0] & ((1<<MIN(length,4))-(1<<(*segPtr&0x3)))) ? BCMOS_FALSE : BCMOS_TRUE;
    deAllocate   = (status4inp[0] & INP4_BITMAP_MASK                       ) ? BCMOS_FALSE : BCMOS_TRUE;
    for (i=1;i<((length+3)>>2);i++)
    {
        if (status4inp[i] & INP4_BITMAP_MASK)
            noConnection = BCMOS_FALSE;
    }
    deAllocate &= noConnection;

    if (deAllocate)
    {
        new_seg = -((length+3)>>2);
        for (i=0;i<((length+3)>>2);i++)
            status4inp[i] = INP4_EMPTY;

        *new_inp4_seg += new_seg;

#ifdef DRV_TM_INPUTINFO_DBG
        for (i=0;i<((length+3)>>2);i++)
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_mem_mgmt_log_id, "disconnectInputInfo           : [*segPtr:segType:idx] = [ %4d : %1d : %4d ] - status4inp[ %4d : %4d ][ %4d ] = 0x%2x\n",*segPtr,segType,idx,tmpDbg,tmpDbg+((length-1)>>2),tmpDbg+i,status4inp[i]);
#endif
    }

    /**************************************************************************************************/
    /* Update end4inpPtr and free pointers depending on the disconnected segment type                 */
    /* 1- and 2-inp segments can free usable segments even if the complete 4-inp segment is not empty */
    /**************************************************************************************************/
    if (deAllocate || (segType == INP1_SEG_IDX) || (segType == INP2_SEG_IDX))
        updateFreeInputInfoPointers(inputInfoStatus);    /* 4-inp segment(s) de-assigned at bottom side of memory */

#ifdef DRV_TM_INPUTINFO_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_mem_mgmt_log_id, "disconnectInputInfo           : [*segPtr:segType:idx] = [ %4d : %1d : %4d ] - status4inp[ %4d : %4d ][ %4d ] = 0x%2x --> 0x%2x  -  new_seg = %2d [4inp]\n",*segPtr,segType,idx,tmpDbg,tmpDbg+((length-1)>>2),tmpDbg+(idx>>2),status4inpDbg,status4inp[idx>>2],new_seg);
#endif

    if (noConnection)
        *segPtr = NO_DATA;  /* Return pointer as no connection anymore */

    return TM_INP_INFO_NO_ERROR;
}
