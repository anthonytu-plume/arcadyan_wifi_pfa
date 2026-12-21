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
 * Field: HSP_RX_BWMAP_TRFC_ALLOCID_VALUE
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_TRFC_ALLOCID_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "Alloc-ID for traffic",
#endif
    HSP_RX_BWMAP_TRFC_ALLOCID_VALUE_FIELD_MASK,
    0,
    HSP_RX_BWMAP_TRFC_ALLOCID_VALUE_FIELD_WIDTH,
    HSP_RX_BWMAP_TRFC_ALLOCID_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_TRFC_ALLOCID_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_TRFC_ALLOCID_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP_TRFC_ALLOCID_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_BWMAP_TRFC_ALLOCID_RESERVED0_FIELD_WIDTH,
    HSP_RX_BWMAP_TRFC_ALLOCID_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_RNGNG_ALLOCID_VALUE
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_RNGNG_ALLOCID_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "Alloc-ID for ranging",
#endif
    HSP_RX_BWMAP_RNGNG_ALLOCID_VALUE_FIELD_MASK,
    0,
    HSP_RX_BWMAP_RNGNG_ALLOCID_VALUE_FIELD_WIDTH,
    HSP_RX_BWMAP_RNGNG_ALLOCID_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_RNGNG_ALLOCID_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_RNGNG_ALLOCID_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP_RNGNG_ALLOCID_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_BWMAP_RNGNG_ALLOCID_RESERVED0_FIELD_WIDTH,
    HSP_RX_BWMAP_RNGNG_ALLOCID_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_TRFC_ALLOCID_EN1_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_TRFC_ALLOCID_EN1_EN_FIELD =
{
    "EN",
#if RU_INCLUDE_DESC
    "Enable",
    "Enables #1-#32. Bit 0 enables comparator #1, bit 31 enables comparator #32."
    ""
    "0 = disable (access dropped)"
    "1 = enable",
#endif
    HSP_RX_BWMAP_TRFC_ALLOCID_EN1_EN_FIELD_MASK,
    0,
    HSP_RX_BWMAP_TRFC_ALLOCID_EN1_EN_FIELD_WIDTH,
    HSP_RX_BWMAP_TRFC_ALLOCID_EN1_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_TRFC_ALLOCID_EN2_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_TRFC_ALLOCID_EN2_EN_FIELD =
{
    "EN",
#if RU_INCLUDE_DESC
    "Enable",
    "Enables #33-#40. Bit 0 enables comparator #33, bit 7 enables comparator #40."
    ""
    "0 = disable"
    "1 = enable",
#endif
    HSP_RX_BWMAP_TRFC_ALLOCID_EN2_EN_FIELD_MASK,
    0,
    HSP_RX_BWMAP_TRFC_ALLOCID_EN2_EN_FIELD_WIDTH,
    HSP_RX_BWMAP_TRFC_ALLOCID_EN2_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_TRFC_ALLOCID_EN2_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_TRFC_ALLOCID_EN2_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP_TRFC_ALLOCID_EN2_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_BWMAP_TRFC_ALLOCID_EN2_RESERVED0_FIELD_WIDTH,
    HSP_RX_BWMAP_TRFC_ALLOCID_EN2_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_RNGNG_ALLOCID_EN_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_RNGNG_ALLOCID_EN_EN_FIELD =
{
    "EN",
#if RU_INCLUDE_DESC
    "Enable",
    "Bit 0 enables comparator #1, bit 3 enables comparator #4."
    ""
    "0 = disable"
    "1 = enable",
#endif
    HSP_RX_BWMAP_RNGNG_ALLOCID_EN_EN_FIELD_MASK,
    0,
    HSP_RX_BWMAP_RNGNG_ALLOCID_EN_EN_FIELD_WIDTH,
    HSP_RX_BWMAP_RNGNG_ALLOCID_EN_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_RNGNG_ALLOCID_EN_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_RNGNG_ALLOCID_EN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP_RNGNG_ALLOCID_EN_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_BWMAP_RNGNG_ALLOCID_EN_RESERVED0_FIELD_WIDTH,
    HSP_RX_BWMAP_RNGNG_ALLOCID_EN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A0_TNUM
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A0_TNUM_FIELD =
{
    "A0_TNUM",
#if RU_INCLUDE_DESC
    "A0_TNUM",
    "TCONT number associated to ALLOC_ID 0",
#endif
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A0_TNUM_FIELD_MASK,
    0,
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A0_TNUM_FIELD_WIDTH,
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A0_TNUM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED0_FIELD_WIDTH,
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A1_TNUM
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A1_TNUM_FIELD =
{
    "A1_TNUM",
#if RU_INCLUDE_DESC
    "A1_TNUM",
    "TCONT number associated to ALLOC_ID 1",
#endif
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A1_TNUM_FIELD_MASK,
    0,
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A1_TNUM_FIELD_WIDTH,
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A1_TNUM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED1
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED1_FIELD_MASK,
    0,
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED1_FIELD_WIDTH,
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A2_TNUM
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A2_TNUM_FIELD =
{
    "A2_TNUM",
#if RU_INCLUDE_DESC
    "A2_TNUM",
    "TCONT number associated to ALLOC_ID 2",
#endif
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A2_TNUM_FIELD_MASK,
    0,
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A2_TNUM_FIELD_WIDTH,
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A2_TNUM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED2
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED2_FIELD_MASK,
    0,
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED2_FIELD_WIDTH,
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A3_TNUM
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A3_TNUM_FIELD =
{
    "A3_TNUM",
#if RU_INCLUDE_DESC
    "A3_TNUM",
    "TCONT number associated to ALLOC_ID 3",
#endif
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A3_TNUM_FIELD_MASK,
    0,
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A3_TNUM_FIELD_WIDTH,
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A3_TNUM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED3
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED3_FIELD =
{
    "RESERVED3",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED3_FIELD_MASK,
    0,
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED3_FIELD_WIDTH,
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A0_TNUM
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A0_TNUM_FIELD =
{
    "RNG_A0_TNUM",
#if RU_INCLUDE_DESC
    "RNG_A0_TNUM",
    "TCONT number associated to ranging ALLOC_ID 0",
#endif
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A0_TNUM_FIELD_MASK,
    0,
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A0_TNUM_FIELD_WIDTH,
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A0_TNUM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED0_FIELD_WIDTH,
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A1_TNUM
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A1_TNUM_FIELD =
{
    "RNG_A1_TNUM",
#if RU_INCLUDE_DESC
    "RNG_A1_TNUM",
    "TCONT number associated to ranging ALLOC_ID 1",
#endif
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A1_TNUM_FIELD_MASK,
    0,
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A1_TNUM_FIELD_WIDTH,
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A1_TNUM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED1
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED1_FIELD_MASK,
    0,
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED1_FIELD_WIDTH,
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A2_TNUM
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A2_TNUM_FIELD =
{
    "RNG_A2_TNUM",
#if RU_INCLUDE_DESC
    "RNG_A2_TNUM",
    "TCONT number associated to ranging ALLOC_ID 2",
#endif
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A2_TNUM_FIELD_MASK,
    0,
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A2_TNUM_FIELD_WIDTH,
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A2_TNUM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED2
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED2_FIELD_MASK,
    0,
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED2_FIELD_WIDTH,
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A3_TNUM
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A3_TNUM_FIELD =
{
    "RNG_A3_TNUM",
#if RU_INCLUDE_DESC
    "RNG_A3_TNUM",
    "TCONT number associated to ranging ALLOC_ID 3",
#endif
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A3_TNUM_FIELD_MASK,
    0,
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A3_TNUM_FIELD_WIDTH,
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A3_TNUM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED3
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED3_FIELD =
{
    "RESERVED3",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED3_FIELD_MASK,
    0,
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED3_FIELD_WIDTH,
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_BWCNT_ASSOC_CNT9_ASSOC
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_BWCNT_ASSOC_CNT9_ASSOC_FIELD =
{
    "CNT9_ASSOC",
#if RU_INCLUDE_DESC
    "CNT9_ASSOC",
    "To which TCONT to associate counter 9",
#endif
    HSP_RX_BWMAP_BWCNT_ASSOC_CNT9_ASSOC_FIELD_MASK,
    0,
    HSP_RX_BWMAP_BWCNT_ASSOC_CNT9_ASSOC_FIELD_WIDTH,
    HSP_RX_BWMAP_BWCNT_ASSOC_CNT9_ASSOC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED0_FIELD_WIDTH,
    HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_BWCNT_ASSOC_CNT10_ASSOC
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_BWCNT_ASSOC_CNT10_ASSOC_FIELD =
{
    "CNT10_ASSOC",
#if RU_INCLUDE_DESC
    "CNT10_ASSOC",
    "To which TCONT to associate counter 10",
#endif
    HSP_RX_BWMAP_BWCNT_ASSOC_CNT10_ASSOC_FIELD_MASK,
    0,
    HSP_RX_BWMAP_BWCNT_ASSOC_CNT10_ASSOC_FIELD_WIDTH,
    HSP_RX_BWMAP_BWCNT_ASSOC_CNT10_ASSOC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED1
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED1_FIELD_MASK,
    0,
    HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED1_FIELD_WIDTH,
    HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_BWCNT_ASSOC_CNT11_ASSOC
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_BWCNT_ASSOC_CNT11_ASSOC_FIELD =
{
    "CNT11_ASSOC",
#if RU_INCLUDE_DESC
    "CNT11_ASSOC",
    "To which TCONT to associate counter 11",
#endif
    HSP_RX_BWMAP_BWCNT_ASSOC_CNT11_ASSOC_FIELD_MASK,
    0,
    HSP_RX_BWMAP_BWCNT_ASSOC_CNT11_ASSOC_FIELD_WIDTH,
    HSP_RX_BWMAP_BWCNT_ASSOC_CNT11_ASSOC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED2
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED2_FIELD_MASK,
    0,
    HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED2_FIELD_WIDTH,
    HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_BWCNT_ASSOC_CNT12_ASSOC
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_BWCNT_ASSOC_CNT12_ASSOC_FIELD =
{
    "CNT12_ASSOC",
#if RU_INCLUDE_DESC
    "CNT12_ASSOC",
    "To which TCONT to associate counter 12",
#endif
    HSP_RX_BWMAP_BWCNT_ASSOC_CNT12_ASSOC_FIELD_MASK,
    0,
    HSP_RX_BWMAP_BWCNT_ASSOC_CNT12_ASSOC_FIELD_WIDTH,
    HSP_RX_BWMAP_BWCNT_ASSOC_CNT12_ASSOC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED3
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED3_FIELD =
{
    "RESERVED3",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED3_FIELD_MASK,
    0,
    HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED3_FIELD_WIDTH,
    HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: HSP_RX_BWMAP_TRFC_ALLOCID
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP_TRFC_ALLOCID_FIELDS[] =
{
    &HSP_RX_BWMAP_TRFC_ALLOCID_VALUE_FIELD,
    &HSP_RX_BWMAP_TRFC_ALLOCID_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP_TRFC_ALLOCID_REG = 
{
    "TRFC_ALLOCID",
#if RU_INCLUDE_DESC
    "TRAFFIC_ALLOC_ID %i Register",
    "Alloc-IDs associated with traffic (#1-#40). Passed to TX unit for transmission.",
#endif
    HSP_RX_BWMAP_TRFC_ALLOCID_REG_OFFSET,
    HSP_RX_BWMAP_TRFC_ALLOCID_REG_RAM_CNT,
    4,
    243,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_BWMAP_TRFC_ALLOCID_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP_RNGNG_ALLOCID
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP_RNGNG_ALLOCID_FIELDS[] =
{
    &HSP_RX_BWMAP_RNGNG_ALLOCID_VALUE_FIELD,
    &HSP_RX_BWMAP_RNGNG_ALLOCID_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP_RNGNG_ALLOCID_REG = 
{
    "RNGNG_ALLOCID",
#if RU_INCLUDE_DESC
    "RANGING_ALLOC_ID %i Register",
    "Alloc-IDs associated with non-traffic information (such as ranging). Passed to TX unit for transmission.",
#endif
    HSP_RX_BWMAP_RNGNG_ALLOCID_REG_OFFSET,
    HSP_RX_BWMAP_RNGNG_ALLOCID_REG_RAM_CNT,
    4,
    244,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_BWMAP_RNGNG_ALLOCID_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP_TRFC_ALLOCID_EN1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP_TRFC_ALLOCID_EN1_FIELDS[] =
{
    &HSP_RX_BWMAP_TRFC_ALLOCID_EN1_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP_TRFC_ALLOCID_EN1_REG = 
{
    "TRFC_ALLOCID_EN1",
#if RU_INCLUDE_DESC
    "TRAFFIC_ALLOC_ID_ENABLE1 Register",
    "Enable/disable the Alloc-ID comparators #1-32 (for TX)",
#endif
    HSP_RX_BWMAP_TRFC_ALLOCID_EN1_REG_OFFSET,
    0,
    0,
    245,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_BWMAP_TRFC_ALLOCID_EN1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP_TRFC_ALLOCID_EN2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP_TRFC_ALLOCID_EN2_FIELDS[] =
{
    &HSP_RX_BWMAP_TRFC_ALLOCID_EN2_EN_FIELD,
    &HSP_RX_BWMAP_TRFC_ALLOCID_EN2_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP_TRFC_ALLOCID_EN2_REG = 
{
    "TRFC_ALLOCID_EN2",
#if RU_INCLUDE_DESC
    "TRAFFIC_ALLOC_ID_ENABLE2 Register",
    "Enable/disable the Alloc-ID comparators #33-40 (for TX)",
#endif
    HSP_RX_BWMAP_TRFC_ALLOCID_EN2_REG_OFFSET,
    0,
    0,
    246,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_BWMAP_TRFC_ALLOCID_EN2_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP_RNGNG_ALLOCID_EN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP_RNGNG_ALLOCID_EN_FIELDS[] =
{
    &HSP_RX_BWMAP_RNGNG_ALLOCID_EN_EN_FIELD,
    &HSP_RX_BWMAP_RNGNG_ALLOCID_EN_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP_RNGNG_ALLOCID_EN_REG = 
{
    "RNGNG_ALLOCID_EN",
#if RU_INCLUDE_DESC
    "RANGING_ALLOC_ID_ENABLE Register",
    "Enable/disable the ranging Alloc-ID comparators",
#endif
    HSP_RX_BWMAP_RNGNG_ALLOCID_EN_REG_OFFSET,
    0,
    0,
    247,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_BWMAP_RNGNG_ALLOCID_EN_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP_TRFC_TCNT_ASSOC
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP_TRFC_TCNT_ASSOC_FIELDS[] =
{
    &HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A0_TNUM_FIELD,
    &HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED0_FIELD,
    &HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A1_TNUM_FIELD,
    &HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED1_FIELD,
    &HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A2_TNUM_FIELD,
    &HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED2_FIELD,
    &HSP_RX_BWMAP_TRFC_TCNT_ASSOC_A3_TNUM_FIELD,
    &HSP_RX_BWMAP_TRFC_TCNT_ASSOC_RESERVED3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP_TRFC_TCNT_ASSOC_REG = 
{
    "TRFC_TCNT_ASSOC",
#if RU_INCLUDE_DESC
    "ALLOC_ID_TO_TCONT_ASSOCIATION %i Register",
    "A vector that defines which TCONT is associated to each one of the ALLOC_ID which are configured in the TRFC_ALLOC_ID CONF register."
    "For each ALLOC_ID, there are 6 bits dedicated for configuring the associated queue number. The least significant byte in the first register defines the tcont for alloc-id #1, while the most significant byte of the last register in the array defines the tcont for alloc-id #40.",
#endif
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_REG_OFFSET,
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_REG_RAM_CNT,
    4,
    248,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    HSP_RX_BWMAP_TRFC_TCNT_ASSOC_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP_RNGNG_TCNT_ASSOC
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_FIELDS[] =
{
    &HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A0_TNUM_FIELD,
    &HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED0_FIELD,
    &HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A1_TNUM_FIELD,
    &HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED1_FIELD,
    &HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A2_TNUM_FIELD,
    &HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED2_FIELD,
    &HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RNG_A3_TNUM_FIELD,
    &HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_RESERVED3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_REG = 
{
    "RNGNG_TCNT_ASSOC",
#if RU_INCLUDE_DESC
    "RANGING_ID_TO_TCONT_ASSOCIATION Register",
    "A vector that defines which TCONT is associated to each one of the ALLOC_ID which are configured in the RNGNG_ALLOC_ID CONF register."
    "For each ALLOC_ID, there are 6 bits dedicated for configuring the associated queue number. The least significant byte defines the tcont for ranging alloc-id #1, while the most significant byte defines the tcont for ranging alloc-id #4.",
#endif
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_REG_OFFSET,
    0,
    0,
    249,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP_BWCNT_ASSOC
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP_BWCNT_ASSOC_FIELDS[] =
{
    &HSP_RX_BWMAP_BWCNT_ASSOC_CNT9_ASSOC_FIELD,
    &HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED0_FIELD,
    &HSP_RX_BWMAP_BWCNT_ASSOC_CNT10_ASSOC_FIELD,
    &HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED1_FIELD,
    &HSP_RX_BWMAP_BWCNT_ASSOC_CNT11_ASSOC_FIELD,
    &HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED2_FIELD,
    &HSP_RX_BWMAP_BWCNT_ASSOC_CNT12_ASSOC_FIELD,
    &HSP_RX_BWMAP_BWCNT_ASSOC_RESERVED3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP_BWCNT_ASSOC_REG = 
{
    "BWCNT_ASSOC",
#if RU_INCLUDE_DESC
    "BANDWIDTH_COUNTERS_ASSOCIATION Register",
    "There is a set of 4 counters in the PM section which accumulate the accesses of a certain TCONT."
    "Each counter can be associated with any of the 40 TCONTs.",
#endif
    HSP_RX_BWMAP_BWCNT_ASSOC_REG_OFFSET,
    0,
    0,
    250,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    HSP_RX_BWMAP_BWCNT_ASSOC_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: HSP_RX_BWMAP
 ******************************************************************************/
static const ru_reg_rec *HSP_RX_BWMAP_REGS[] =
{
    &HSP_RX_BWMAP_TRFC_ALLOCID_REG,
    &HSP_RX_BWMAP_RNGNG_ALLOCID_REG,
    &HSP_RX_BWMAP_TRFC_ALLOCID_EN1_REG,
    &HSP_RX_BWMAP_TRFC_ALLOCID_EN2_REG,
    &HSP_RX_BWMAP_RNGNG_ALLOCID_EN_REG,
    &HSP_RX_BWMAP_TRFC_TCNT_ASSOC_REG,
    &HSP_RX_BWMAP_RNGNG_TCNT_ASSOC_REG,
    &HSP_RX_BWMAP_BWCNT_ASSOC_REG,
};

unsigned long HSP_RX_BWMAP_ADDRS[] =
{
    0x802c0100,
};

const ru_block_rec HSP_RX_BWMAP_BLOCK = 
{
    "HSP_RX_BWMAP",
    HSP_RX_BWMAP_ADDRS,
    1,
    8,
    HSP_RX_BWMAP_REGS
};

/* End of file HSP_RX_BWMAP.c */
