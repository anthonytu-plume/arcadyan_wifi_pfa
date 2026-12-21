/*
* <:copyright-BRCM:2025:proprietary:gpon
* 
*    Copyright (c) 2025 Broadcom 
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


#include "ru.h"
#include "HSP_BLOCKS.h"

#if RU_INCLUDE_FIELD_DB
/******************************************************************************
 * Field: HSP_RX_RECORDING_TRIG_FIRST_TRIG
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_TRIG_FIRST_TRIG_FIELD =
{
    "FIRST_TRIG",
#if RU_INCLUDE_DESC
    "first_trig",
    "Trigger for the first segment recorded",
#endif
    HSP_RX_RECORDING_TRIG_FIRST_TRIG_FIELD_MASK,
    0,
    HSP_RX_RECORDING_TRIG_FIRST_TRIG_FIELD_WIDTH,
    HSP_RX_RECORDING_TRIG_FIRST_TRIG_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_TRIG_NEXT_TRIG
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_TRIG_NEXT_TRIG_FIELD =
{
    "NEXT_TRIG",
#if RU_INCLUDE_DESC
    "next_trig",
    "Trigger for additional segments (applicable if segment size < memory size)",
#endif
    HSP_RX_RECORDING_TRIG_NEXT_TRIG_FIELD_MASK,
    0,
    HSP_RX_RECORDING_TRIG_NEXT_TRIG_FIELD_WIDTH,
    HSP_RX_RECORDING_TRIG_NEXT_TRIG_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_TRIG_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_TRIG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_RECORDING_TRIG_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_RECORDING_TRIG_RESERVED0_FIELD_WIDTH,
    HSP_RX_RECORDING_TRIG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_TRIG_TRIG_DELAY
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_TRIG_TRIG_DELAY_FIELD =
{
    "TRIG_DELAY",
#if RU_INCLUDE_DESC
    "trig_delay",
    "Delay recording start for a set number of words (applies to all triggers)."
    "If trig_delay=0 it means no delay."
    "If trig_delay=1 it means 1 cycle delay."
    "...",
#endif
    HSP_RX_RECORDING_TRIG_TRIG_DELAY_FIELD_MASK,
    0,
    HSP_RX_RECORDING_TRIG_TRIG_DELAY_FIELD_WIDTH,
    HSP_RX_RECORDING_TRIG_TRIG_DELAY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_MEM_DATA_DATA
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_MEM_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "Data",
    "Data",
#endif
    HSP_RX_RECORDING_MEM_DATA_DATA_FIELD_MASK,
    0,
    HSP_RX_RECORDING_MEM_DATA_DATA_FIELD_WIDTH,
    HSP_RX_RECORDING_MEM_DATA_DATA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_CFG_STOP
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_CFG_STOP_FIELD =
{
    "STOP",
#if RU_INCLUDE_DESC
    "RCD_STOP_ON_MAP_END",
    "Whether to stop on map end or to stop when memory is full."
    ""
    "If asserted, only one map (that is, bandwidth allocation structures from a single frame) will be recorded and the recording will be stopped at the end of the first map (first frame) after recording enable (*)."
    ""
    "This field can be changed during runtime."
    ""
    "(*) Actually, at the start of the following frame in which MAC is at synchronized state.",
#endif
    HSP_RX_RECORDING_CFG_STOP_FIELD_MASK,
    0,
    HSP_RX_RECORDING_CFG_STOP_FIELD_WIDTH,
    HSP_RX_RECORDING_CFG_STOP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_CFG_FILT
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_CFG_FILT_FIELD =
{
    "FILT",
#if RU_INCLUDE_DESC
    "RCD_FILT",
    "Alloc-ID filter selection. Cannot be changed when the recorder is active.",
#endif
    HSP_RX_RECORDING_CFG_FILT_FIELD_MASK,
    0,
    HSP_RX_RECORDING_CFG_FILT_FIELD_WIDTH,
    HSP_RX_RECORDING_CFG_FILT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_CFG_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_CFG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_RECORDING_CFG_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_RECORDING_CFG_RESERVED0_FIELD_WIDTH,
    HSP_RX_RECORDING_CFG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_CFG_SPEC
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_CFG_SPEC_FIELD =
{
    "SPEC",
#if RU_INCLUDE_DESC
    "RCD_SPEC",
    "Configurable alloc id to record the access which are directed to."
    ""
    "Used only when rcd_filt mode is single",
#endif
    HSP_RX_RECORDING_CFG_SPEC_FIELD_MASK,
    0,
    HSP_RX_RECORDING_CFG_SPEC_FIELD_WIDTH,
    HSP_RX_RECORDING_CFG_SPEC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_CFG_RESERVED1
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_CFG_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_RECORDING_CFG_RESERVED1_FIELD_MASK,
    0,
    HSP_RX_RECORDING_CFG_RESERVED1_FIELD_WIDTH,
    HSP_RX_RECORDING_CFG_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_EN_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_EN_EN_FIELD =
{
    "EN",
#if RU_INCLUDE_DESC
    "bwrcd_en",
    "Record enable strobe."
    ""
    "The recording will start at the next frame after assertion and will continue until recording is done or zero is written."
    ""
    "Reading this bit indicates the status of the recorder."
    ""
    "Note that the recorder is not turned off when the module is disabled (recording is paused and continues after synchronization is reacquired; interrupt is only generated when the next valid frame is received).",
#endif
    HSP_RX_RECORDING_EN_EN_FIELD_MASK,
    0,
    HSP_RX_RECORDING_EN_EN_FIELD_WIDTH,
    HSP_RX_RECORDING_EN_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_EN_BWEST_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_EN_BWEST_EN_FIELD =
{
    "BWEST_EN",
#if RU_INCLUDE_DESC
    "bwest_en",
    "BW estimation enable strobe."
    ""
    "BW estimation feature accumulate the grant size for N frames according to the filter configured in BWEST_CFG.FLIT. Where N is the number of frames configured in BWEST_CFG.NFRM"
    "When the process is done a status bit is set in status register."
    ""
    "The accumulation can be stop when setting this bit to zero."
    ""
    "Reading this bit indicates the status of the recorder."
    ""
    "(*) Using number of frames (each frame is 125usec) and the accumulated grant size the BW could be calculated.",
#endif
    HSP_RX_RECORDING_EN_BWEST_EN_FIELD_MASK,
    0,
    HSP_RX_RECORDING_EN_BWEST_EN_FIELD_WIDTH,
    HSP_RX_RECORDING_EN_BWEST_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_EN_HLEND_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_EN_HLEND_EN_FIELD =
{
    "HLEND_EN",
#if RU_INCLUDE_DESC
    "hlend_en",
    "HLend record enable"
    ""
    "HLend recording will start at the next frame after assertion and and will record 32 HLend headers."
    "When recording is done a status bit is set in status register."
    ""
    "Reading this bit indicates the status of the recorder.",
#endif
    HSP_RX_RECORDING_EN_HLEND_EN_FIELD_MASK,
    0,
    HSP_RX_RECORDING_EN_HLEND_EN_FIELD_WIDTH,
    HSP_RX_RECORDING_EN_HLEND_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_EN_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_EN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_RECORDING_EN_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_RECORDING_EN_RESERVED0_FIELD_WIDTH,
    HSP_RX_RECORDING_EN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_EN_CLR_STATUS
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_EN_CLR_STATUS_FIELD =
{
    "CLR_STATUS",
#if RU_INCLUDE_DESC
    "clr_status",
    "clears all status bits."
    "write 1 to clear.",
#endif
    HSP_RX_RECORDING_EN_CLR_STATUS_FIELD_MASK,
    0,
    HSP_RX_RECORDING_EN_CLR_STATUS_FIELD_WIDTH,
    HSP_RX_RECORDING_EN_CLR_STATUS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_EN_RESERVED1
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_EN_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_RECORDING_EN_RESERVED1_FIELD_MASK,
    0,
    HSP_RX_RECORDING_EN_RESERVED1_FIELD_WIDTH,
    HSP_RX_RECORDING_EN_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_STATUS_DONE
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_STATUS_DONE_FIELD =
{
    "DONE",
#if RU_INCLUDE_DESC
    "bwrcd_done",
    "Recording done. The SW may start reading the results."
    ""
    "Will be self cleared when the SW restarts the recording.",
#endif
    HSP_RX_RECORDING_STATUS_DONE_FIELD_MASK,
    0,
    HSP_RX_RECORDING_STATUS_DONE_FIELD_WIDTH,
    HSP_RX_RECORDING_STATUS_DONE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_STATUS_OOM
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_STATUS_OOM_FIELD =
{
    "OOM",
#if RU_INCLUDE_DESC
    "bwrcd_out_of_mem",
    "Not enough memory for a single frame (only when configured to stop at end of frame)",
#endif
    HSP_RX_RECORDING_STATUS_OOM_FIELD_MASK,
    0,
    HSP_RX_RECORDING_STATUS_OOM_FIELD_WIDTH,
    HSP_RX_RECORDING_STATUS_OOM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_STATUS_EMPTY
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "bwrcd_empty",
    "Indicates no access was recorded. Used in order to distinguish between empty and full.",
#endif
    HSP_RX_RECORDING_STATUS_EMPTY_FIELD_MASK,
    0,
    HSP_RX_RECORDING_STATUS_EMPTY_FIELD_WIDTH,
    HSP_RX_RECORDING_STATUS_EMPTY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_STATUS_LAST_PTR
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_STATUS_LAST_PTR_FIELD =
{
    "LAST_PTR",
#if RU_INCLUDE_DESC
    "bwrcd_last_ptr",
    "Points to the last word address which was recorded. Indicates how many entries are valid in the RAM (from 0 to the pointer)."
    ""
    "This is word (128bits) address. Use the following equation to convert to byte address:"
    ""
    "byte_address_decimal = 16 * word_address_decimal + 8"
    ""
    ""
    "Please note:"
    "The HW stores up to 2 allocation in the same word address."
    "If number of recorded allocations is an odd number then last word address will contain only 1 valid allocation, the non-valid allocation will be zero value (64 bit zero)."
    ""
    "word address 0 :"
    "contains allocation number 1 at start offset byte address 0x0"
    "contains allocation number 2 at start offset byte address 0x8"
    ""
    "word address 1 :"
    "contains allocation number 3 at start offset byte address 0x10"
    "contains allocation number 4 at start offset byte address 0x18"
    ""
    "word address 2 :"
    "contains allocation number 5 at start offset byte address 0x20"
    "contains allocation number 6 at start offset byte address 0x28"
    ""
    "..."
    ""
    "word address 511 :"
    "contains allocation number 1023 at start offset byte address 0x1FF0"
    "contains allocation number 1024 at start offset byte address 0x1FF8"
    "",
#endif
    HSP_RX_RECORDING_STATUS_LAST_PTR_FIELD_MASK,
    0,
    HSP_RX_RECORDING_STATUS_LAST_PTR_FIELD_WIDTH,
    HSP_RX_RECORDING_STATUS_LAST_PTR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_STATUS_BWEST_DONE
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_STATUS_BWEST_DONE_FIELD =
{
    "BWEST_DONE",
#if RU_INCLUDE_DESC
    "bwest_done",
    "Indicates that BW estimation is done."
    ""
    "The SW may start reading the results."
    ""
    "Will be self cleared when the SW restarts the BW estimation."
    "",
#endif
    HSP_RX_RECORDING_STATUS_BWEST_DONE_FIELD_MASK,
    0,
    HSP_RX_RECORDING_STATUS_BWEST_DONE_FIELD_WIDTH,
    HSP_RX_RECORDING_STATUS_BWEST_DONE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_STATUS_BWEST_GOV
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_STATUS_BWEST_GOV_FIELD =
{
    "BWEST_GOV",
#if RU_INCLUDE_DESC
    "bwest_gov",
    "This bit indicates that BW estimation grant size accumulation is overflow."
    "It is  self clear when SW restart a new BW estimation."
    "",
#endif
    HSP_RX_RECORDING_STATUS_BWEST_GOV_FIELD_MASK,
    0,
    HSP_RX_RECORDING_STATUS_BWEST_GOV_FIELD_WIDTH,
    HSP_RX_RECORDING_STATUS_BWEST_GOV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_STATUS_HLEND_DONE
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_STATUS_HLEND_DONE_FIELD =
{
    "HLEND_DONE",
#if RU_INCLUDE_DESC
    "hlend_done",
    "Indicates that HLend recording is done."
    ""
    "The SW may start reading the results."
    ""
    "Will be self cleared when the SW restarts the recording."
    "",
#endif
    HSP_RX_RECORDING_STATUS_HLEND_DONE_FIELD_MASK,
    0,
    HSP_RX_RECORDING_STATUS_HLEND_DONE_FIELD_WIDTH,
    HSP_RX_RECORDING_STATUS_HLEND_DONE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_STATUS_HLEND_LAST_PTR
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_STATUS_HLEND_LAST_PTR_FIELD =
{
    "HLEND_LAST_PTR",
#if RU_INCLUDE_DESC
    "hlend_last_ptr",
    "Points to the last address which was recorded. Indicates how many entries are valid in the RAM (from 0 to the pointer).",
#endif
    HSP_RX_RECORDING_STATUS_HLEND_LAST_PTR_FIELD_MASK,
    0,
    HSP_RX_RECORDING_STATUS_HLEND_LAST_PTR_FIELD_WIDTH,
    HSP_RX_RECORDING_STATUS_HLEND_LAST_PTR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_STATUS_HLEND_EMPTY
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_STATUS_HLEND_EMPTY_FIELD =
{
    "HLEND_EMPTY",
#if RU_INCLUDE_DESC
    "hlend_empty",
    "HLend recorder memory empty indication."
    "When set it indicates that HLend recorder memory is empty.",
#endif
    HSP_RX_RECORDING_STATUS_HLEND_EMPTY_FIELD_MASK,
    0,
    HSP_RX_RECORDING_STATUS_HLEND_EMPTY_FIELD_WIDTH,
    HSP_RX_RECORDING_STATUS_HLEND_EMPTY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_STATUS_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_STATUS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_RECORDING_STATUS_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_RECORDING_STATUS_RESERVED0_FIELD_WIDTH,
    HSP_RX_RECORDING_STATUS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_BWEST_CFG_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_BWEST_CFG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_RECORDING_BWEST_CFG_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_RECORDING_BWEST_CFG_RESERVED0_FIELD_WIDTH,
    HSP_RX_RECORDING_BWEST_CFG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_BWEST_CFG_FILT
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_BWEST_CFG_FILT_FIELD =
{
    "FILT",
#if RU_INCLUDE_DESC
    "EST_FILT",
    "Alloc-ID filter selection. Cannot be changed when the BW estimation is active.",
#endif
    HSP_RX_RECORDING_BWEST_CFG_FILT_FIELD_MASK,
    0,
    HSP_RX_RECORDING_BWEST_CFG_FILT_FIELD_WIDTH,
    HSP_RX_RECORDING_BWEST_CFG_FILT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_BWEST_CFG_RESERVED1
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_BWEST_CFG_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_RECORDING_BWEST_CFG_RESERVED1_FIELD_MASK,
    0,
    HSP_RX_RECORDING_BWEST_CFG_RESERVED1_FIELD_WIDTH,
    HSP_RX_RECORDING_BWEST_CFG_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_BWEST_CFG_SPEC
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_BWEST_CFG_SPEC_FIELD =
{
    "SPEC",
#if RU_INCLUDE_DESC
    "EST_SPEC",
    "Configurable alloc id for BW estimation the access which are directed to."
    ""
    "Used only when est_filt mode is single",
#endif
    HSP_RX_RECORDING_BWEST_CFG_SPEC_FIELD_MASK,
    0,
    HSP_RX_RECORDING_BWEST_CFG_SPEC_FIELD_WIDTH,
    HSP_RX_RECORDING_BWEST_CFG_SPEC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_BWEST_CFG_NFRM
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_BWEST_CFG_NFRM_FIELD =
{
    "NFRM",
#if RU_INCLUDE_DESC
    "EST_NUM_FRAMES",
    "Number of frames for BW estimation."
    "The counter would count NFRM+1 frames. Which is equal to (NFRM+1)*125usec time window."
    "Meaning setting this field to 0 the counter would count 1 frame, setting it to 1 the counter would count 2 frames and so on."
    "This allows to count up to 256 frames which is 32msec time window.",
#endif
    HSP_RX_RECORDING_BWEST_CFG_NFRM_FIELD_MASK,
    0,
    HSP_RX_RECORDING_BWEST_CFG_NFRM_FIELD_WIDTH,
    HSP_RX_RECORDING_BWEST_CFG_NFRM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_BWEST_CFG_RESERVED2
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_BWEST_CFG_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_RECORDING_BWEST_CFG_RESERVED2_FIELD_MASK,
    0,
    HSP_RX_RECORDING_BWEST_CFG_RESERVED2_FIELD_WIDTH,
    HSP_RX_RECORDING_BWEST_CFG_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_RECORDING_BWEST_GRANTSIZE_ACC_VALUE
 ******************************************************************************/
const ru_field_rec HSP_RX_RECORDING_BWEST_GRANTSIZE_ACC_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "VALUE",
    "BW estimation grant size value",
#endif
    HSP_RX_RECORDING_BWEST_GRANTSIZE_ACC_VALUE_FIELD_MASK,
    0,
    HSP_RX_RECORDING_BWEST_GRANTSIZE_ACC_VALUE_FIELD_WIDTH,
    HSP_RX_RECORDING_BWEST_GRANTSIZE_ACC_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: HSP_RX_RECORDING_TRIG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_RECORDING_TRIG_FIELDS[] =
{
    &HSP_RX_RECORDING_TRIG_FIRST_TRIG_FIELD,
    &HSP_RX_RECORDING_TRIG_NEXT_TRIG_FIELD,
    &HSP_RX_RECORDING_TRIG_RESERVED0_FIELD,
    &HSP_RX_RECORDING_TRIG_TRIG_DELAY_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_RECORDING_TRIG_REG = 
{
    "TRIG",
#if RU_INCLUDE_DESC
    "LLRCD_TRIG Register",
    "Trigger configuration (recording starts when trigger condition is met)",
#endif
    HSP_RX_RECORDING_TRIG_REG_OFFSET,
    0,
    0,
    369,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    HSP_RX_RECORDING_TRIG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_RECORDING_MEM_DATA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_RECORDING_MEM_DATA_FIELDS[] =
{
    &HSP_RX_RECORDING_MEM_DATA_DATA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_RECORDING_MEM_DATA_REG = 
{
    "MEM_DATA",
#if RU_INCLUDE_DESC
    "DATA Register",
    "Data",
#endif
    HSP_RX_RECORDING_MEM_DATA_REG_OFFSET,
    HSP_RX_RECORDING_MEM_DATA_REG_RAM_CNT,
    4,
    370,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_RECORDING_MEM_DATA_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_RECORDING_CFG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_RECORDING_CFG_FIELDS[] =
{
    &HSP_RX_RECORDING_CFG_STOP_FIELD,
    &HSP_RX_RECORDING_CFG_FILT_FIELD,
    &HSP_RX_RECORDING_CFG_RESERVED0_FIELD,
    &HSP_RX_RECORDING_CFG_SPEC_FIELD,
    &HSP_RX_RECORDING_CFG_RESERVED1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_RECORDING_CFG_REG = 
{
    "CFG",
#if RU_INCLUDE_DESC
    "BWRCD_CFG Register",
    "Configuration of the BWmap recording mechanism:"
    ""
    "Which allocs to record, when to stop, etc."
    "",
#endif
    HSP_RX_RECORDING_CFG_REG_OFFSET,
    0,
    0,
    371,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    HSP_RX_RECORDING_CFG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_RECORDING_EN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_RECORDING_EN_FIELDS[] =
{
    &HSP_RX_RECORDING_EN_EN_FIELD,
    &HSP_RX_RECORDING_EN_BWEST_EN_FIELD,
    &HSP_RX_RECORDING_EN_HLEND_EN_FIELD,
    &HSP_RX_RECORDING_EN_RESERVED0_FIELD,
    &HSP_RX_RECORDING_EN_CLR_STATUS_FIELD,
    &HSP_RX_RECORDING_EN_RESERVED1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_RECORDING_EN_REG = 
{
    "EN",
#if RU_INCLUDE_DESC
    "BWRCD_EN Register",
    "Record enable and all status clear",
#endif
    HSP_RX_RECORDING_EN_REG_OFFSET,
    0,
    0,
    372,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    6,
    HSP_RX_RECORDING_EN_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_RECORDING_STATUS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_RECORDING_STATUS_FIELDS[] =
{
    &HSP_RX_RECORDING_STATUS_DONE_FIELD,
    &HSP_RX_RECORDING_STATUS_OOM_FIELD,
    &HSP_RX_RECORDING_STATUS_EMPTY_FIELD,
    &HSP_RX_RECORDING_STATUS_LAST_PTR_FIELD,
    &HSP_RX_RECORDING_STATUS_BWEST_DONE_FIELD,
    &HSP_RX_RECORDING_STATUS_BWEST_GOV_FIELD,
    &HSP_RX_RECORDING_STATUS_HLEND_DONE_FIELD,
    &HSP_RX_RECORDING_STATUS_HLEND_LAST_PTR_FIELD,
    &HSP_RX_RECORDING_STATUS_HLEND_EMPTY_FIELD,
    &HSP_RX_RECORDING_STATUS_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_RECORDING_STATUS_REG = 
{
    "STATUS",
#if RU_INCLUDE_DESC
    "BWRCD_STATUS Register",
    "Status indications",
#endif
    HSP_RX_RECORDING_STATUS_REG_OFFSET,
    0,
    0,
    373,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    10,
    HSP_RX_RECORDING_STATUS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_RECORDING_BWEST_CFG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_RECORDING_BWEST_CFG_FIELDS[] =
{
    &HSP_RX_RECORDING_BWEST_CFG_RESERVED0_FIELD,
    &HSP_RX_RECORDING_BWEST_CFG_FILT_FIELD,
    &HSP_RX_RECORDING_BWEST_CFG_RESERVED1_FIELD,
    &HSP_RX_RECORDING_BWEST_CFG_SPEC_FIELD,
    &HSP_RX_RECORDING_BWEST_CFG_NFRM_FIELD,
    &HSP_RX_RECORDING_BWEST_CFG_RESERVED2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_RECORDING_BWEST_CFG_REG = 
{
    "BWEST_CFG",
#if RU_INCLUDE_DESC
    "BWEST_CFG Register",
    "Configuration of the BW estimation mechanism:"
    ""
    "Which allocs to record, when to stop, etc."
    "",
#endif
    HSP_RX_RECORDING_BWEST_CFG_REG_OFFSET,
    0,
    0,
    374,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    6,
    HSP_RX_RECORDING_BWEST_CFG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_RECORDING_BWEST_GRANTSIZE_ACC
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_RECORDING_BWEST_GRANTSIZE_ACC_FIELDS[] =
{
    &HSP_RX_RECORDING_BWEST_GRANTSIZE_ACC_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_RECORDING_BWEST_GRANTSIZE_ACC_REG = 
{
    "BWEST_GRANTSIZE_ACC",
#if RU_INCLUDE_DESC
    "BWEST_GRANTSIZE_ACC Register",
    "BW estimation grant size accumulation value.",
#endif
    HSP_RX_RECORDING_BWEST_GRANTSIZE_ACC_REG_OFFSET,
    0,
    0,
    375,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_RECORDING_BWEST_GRANTSIZE_ACC_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: HSP_RX_RECORDING
 ******************************************************************************/
static const ru_reg_rec *HSP_RX_RECORDING_REGS[] =
{
    &HSP_RX_RECORDING_TRIG_REG,
    &HSP_RX_RECORDING_MEM_DATA_REG,
    &HSP_RX_RECORDING_CFG_REG,
    &HSP_RX_RECORDING_EN_REG,
    &HSP_RX_RECORDING_STATUS_REG,
    &HSP_RX_RECORDING_BWEST_CFG_REG,
    &HSP_RX_RECORDING_BWEST_GRANTSIZE_ACC_REG,
};

unsigned long HSP_RX_RECORDING_ADDRS[] =
{
    0x802c1fd4,
};

const ru_block_rec HSP_RX_RECORDING_BLOCK = 
{
    "HSP_RX_RECORDING",
    HSP_RX_RECORDING_ADDRS,
    1,
    7,
    HSP_RX_RECORDING_REGS
};

/* End of file HSP_RX_RECORDING.c */
