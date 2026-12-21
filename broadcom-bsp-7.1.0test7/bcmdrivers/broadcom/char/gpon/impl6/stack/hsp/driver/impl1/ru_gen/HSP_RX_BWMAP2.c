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
 * Field: HSP_RX_BWMAP2_TRFC_ALLOCID_VALUE
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_TRFC_ALLOCID_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "Alloc-ID for traffic",
#endif
    HSP_RX_BWMAP2_TRFC_ALLOCID_VALUE_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_TRFC_ALLOCID_VALUE_FIELD_WIDTH,
    HSP_RX_BWMAP2_TRFC_ALLOCID_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_TRFC_ALLOCID_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_TRFC_ALLOCID_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP2_TRFC_ALLOCID_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_TRFC_ALLOCID_RESERVED0_FIELD_WIDTH,
    HSP_RX_BWMAP2_TRFC_ALLOCID_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_TRFC_ALLOCID_EN3_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_TRFC_ALLOCID_EN3_EN_FIELD =
{
    "EN",
#if RU_INCLUDE_DESC
    "Enable",
    "Enables #41-#72. Bit 0 enables comparator #41, bit 31 enables comparator #72."
    ""
    "0 = disable (access dropped)"
    "1 = enable",
#endif
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN3_EN_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN3_EN_FIELD_WIDTH,
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN3_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_TRFC_ALLOCID_EN4_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_TRFC_ALLOCID_EN4_EN_FIELD =
{
    "EN",
#if RU_INCLUDE_DESC
    "Enable",
    "Enables #73-#104. Bit 0 enables comparator #73, bit 31 enables comparator #104."
    ""
    "0 = disable (access dropped)"
    "1 = enable",
#endif
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN4_EN_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN4_EN_FIELD_WIDTH,
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN4_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_TRFC_ALLOCID_EN5_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_TRFC_ALLOCID_EN5_EN_FIELD =
{
    "EN",
#if RU_INCLUDE_DESC
    "Enable",
    "Enables #105-#136. Bit 0 enables comparator #105, bit 31 enables comparator #136."
    ""
    "0 = disable (access dropped)"
    "1 = enable",
#endif
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN5_EN_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN5_EN_FIELD_WIDTH,
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN5_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_TRFC_ALLOCID_EN6_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_TRFC_ALLOCID_EN6_EN_FIELD =
{
    "EN",
#if RU_INCLUDE_DESC
    "Enable",
    "Enables #137-#160. Bit 0 enables comparator #137, bit 23 enables comparator #160."
    ""
    "0 = disable"
    "1 = enable",
#endif
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN6_EN_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN6_EN_FIELD_WIDTH,
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN6_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_TRFC_ALLOCID_EN6_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_TRFC_ALLOCID_EN6_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN6_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN6_RESERVED0_FIELD_WIDTH,
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN6_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A0_INT
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A0_INT_FIELD =
{
    "A0_INT",
#if RU_INCLUDE_DESC
    "A0_INT",
    "Interrupt associated with ALLOC_ID 0",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A0_INT_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A0_INT_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A0_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A1_INT
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A1_INT_FIELD =
{
    "A1_INT",
#if RU_INCLUDE_DESC
    "A1_INT",
    "Interrupt associated with ALLOC_ID 1",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A1_INT_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A1_INT_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A1_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A2_INT
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A2_INT_FIELD =
{
    "A2_INT",
#if RU_INCLUDE_DESC
    "A2_INT",
    "Interrupt associated with ALLOC_ID 2",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A2_INT_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A2_INT_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A2_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A3_INT
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A3_INT_FIELD =
{
    "A3_INT",
#if RU_INCLUDE_DESC
    "A3_INT",
    "Interrupt associated with ALLOC_ID 3",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A3_INT_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A3_INT_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A3_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A4_INT
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A4_INT_FIELD =
{
    "A4_INT",
#if RU_INCLUDE_DESC
    "A4_INT",
    "Interrupt associated with ALLOC_ID 4",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A4_INT_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A4_INT_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A4_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A5_INT
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A5_INT_FIELD =
{
    "A5_INT",
#if RU_INCLUDE_DESC
    "A5_INT",
    "Interrupt associated with ALLOC_ID 5",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A5_INT_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A5_INT_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A5_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A6_INT
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A6_INT_FIELD =
{
    "A6_INT",
#if RU_INCLUDE_DESC
    "A6_INT",
    "Interrupt associated with ALLOC_ID 6",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A6_INT_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A6_INT_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A6_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A7_INT
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A7_INT_FIELD =
{
    "A7_INT",
#if RU_INCLUDE_DESC
    "A7_INT",
    "Interrupt associated with ALLOC_ID 7",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A7_INT_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A7_INT_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A7_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A8_INT
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A8_INT_FIELD =
{
    "A8_INT",
#if RU_INCLUDE_DESC
    "A8_INT",
    "Interrupt associated with ALLOC_ID 8",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A8_INT_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A8_INT_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A8_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A9_INT
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A9_INT_FIELD =
{
    "A9_INT",
#if RU_INCLUDE_DESC
    "A9_INT",
    "Interrupt associated with ALLOC_ID 9",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A9_INT_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A9_INT_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A9_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A10_INT
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A10_INT_FIELD =
{
    "A10_INT",
#if RU_INCLUDE_DESC
    "A10_INT",
    "Interrupt associated with ALLOC_ID 10",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A10_INT_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A10_INT_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A10_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A11_INT
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A11_INT_FIELD =
{
    "A11_INT",
#if RU_INCLUDE_DESC
    "A11_INT",
    "Interrupt associated with ALLOC_ID 11",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A11_INT_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A11_INT_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A11_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A12_INT
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A12_INT_FIELD =
{
    "A12_INT",
#if RU_INCLUDE_DESC
    "A12_INT",
    "Interrupt associated with ALLOC_ID 12",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A12_INT_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A12_INT_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A12_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A13_INT
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A13_INT_FIELD =
{
    "A13_INT",
#if RU_INCLUDE_DESC
    "A13_INT",
    "Interrupt associated with ALLOC_ID 13",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A13_INT_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A13_INT_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A13_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A14_INT
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A14_INT_FIELD =
{
    "A14_INT",
#if RU_INCLUDE_DESC
    "A14_INT",
    "Interrupt associated with ALLOC_ID 14",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A14_INT_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A14_INT_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A14_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A15_INT
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A15_INT_FIELD =
{
    "A15_INT",
#if RU_INCLUDE_DESC
    "A15_INT",
    "Interrupt associated with ALLOC_ID 15",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A15_INT_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A15_INT_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A15_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_EN1_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_EN1_EN_FIELD =
{
    "EN",
#if RU_INCLUDE_DESC
    "Enable",
    "Enables #1-#32. Bit 0 enables comparator #1, bit 31 enables comparator #32."
    ""
    "0 = disable"
    "1 = enable",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_EN1_EN_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_EN1_EN_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_EN1_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_EN2_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_EN2_EN_FIELD =
{
    "EN",
#if RU_INCLUDE_DESC
    "Enable",
    "Enables #33-#40. Bit 0 enables comparator #33, bit 7 enables comparator #40."
    ""
    "0 = disable"
    "1 = enable",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_EN2_EN_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_EN2_EN_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_EN2_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_EN2_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_EN2_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_EN2_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_EN2_RESERVED0_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_EN2_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_EN3_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_EN3_EN_FIELD =
{
    "EN",
#if RU_INCLUDE_DESC
    "Enable",
    "Enables #41-#72. Bit 0 enables comparator #41, bit 31 enables comparator #72."
    ""
    "0 = disable"
    "1 = enable",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_EN3_EN_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_EN3_EN_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_EN3_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_EN4_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_EN4_EN_FIELD =
{
    "EN",
#if RU_INCLUDE_DESC
    "Enable",
    "Enables #73-#104. Bit 0 enables comparator #73, bit 31 enables comparator #104."
    ""
    "0 = disable"
    "1 = enable",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_EN4_EN_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_EN4_EN_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_EN4_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_EN5_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_EN5_EN_FIELD =
{
    "EN",
#if RU_INCLUDE_DESC
    "Enable",
    "Enables #105-#136. Bit 0 enables comparator #105, bit 31 enables comparator #136."
    ""
    "0 = disable"
    "1 = enable",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_EN5_EN_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_EN5_EN_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_EN5_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_EN6_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_EN6_EN_FIELD =
{
    "EN",
#if RU_INCLUDE_DESC
    "Enable",
    "Enables #137-#160. Bit 0 enables comparator #137, bit 23 enables comparator #160."
    ""
    "0 = disable"
    "1 = enable",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_EN6_EN_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_EN6_EN_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_EN6_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_ALLOCID_INT_EN6_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_ALLOCID_INT_EN6_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_EN6_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_ALLOCID_INT_EN6_RESERVED0_FIELD_WIDTH,
    HSP_RX_BWMAP2_ALLOCID_INT_EN6_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A0_TNUM
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A0_TNUM_FIELD =
{
    "A0_TNUM",
#if RU_INCLUDE_DESC
    "A0_TNUM",
    "TCONT number associated to ALLOC_ID 0",
#endif
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A0_TNUM_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A0_TNUM_FIELD_WIDTH,
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A0_TNUM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED0_FIELD_WIDTH,
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A1_TNUM
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A1_TNUM_FIELD =
{
    "A1_TNUM",
#if RU_INCLUDE_DESC
    "A1_TNUM",
    "TCONT number associated to ALLOC_ID 1",
#endif
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A1_TNUM_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A1_TNUM_FIELD_WIDTH,
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A1_TNUM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED1
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED1_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED1_FIELD_WIDTH,
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A2_TNUM
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A2_TNUM_FIELD =
{
    "A2_TNUM",
#if RU_INCLUDE_DESC
    "A2_TNUM",
    "TCONT number associated to ALLOC_ID 2",
#endif
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A2_TNUM_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A2_TNUM_FIELD_WIDTH,
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A2_TNUM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED2
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED2_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED2_FIELD_WIDTH,
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A3_TNUM
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A3_TNUM_FIELD =
{
    "A3_TNUM",
#if RU_INCLUDE_DESC
    "A3_TNUM",
    "TCONT number associated to ALLOC_ID 3",
#endif
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A3_TNUM_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A3_TNUM_FIELD_WIDTH,
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A3_TNUM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED3
 ******************************************************************************/
const ru_field_rec HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED3_FIELD =
{
    "RESERVED3",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED3_FIELD_MASK,
    0,
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED3_FIELD_WIDTH,
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: HSP_RX_BWMAP2_TRFC_ALLOCID
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP2_TRFC_ALLOCID_FIELDS[] =
{
    &HSP_RX_BWMAP2_TRFC_ALLOCID_VALUE_FIELD,
    &HSP_RX_BWMAP2_TRFC_ALLOCID_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP2_TRFC_ALLOCID_REG = 
{
    "TRFC_ALLOCID",
#if RU_INCLUDE_DESC
    "TRAFFIC_ALLOC_ID %i Register",
    "Alloc-IDs associated with traffic. Passed to TX unit for transmission or tuning interrupt.",
#endif
    HSP_RX_BWMAP2_TRFC_ALLOCID_REG_OFFSET,
    HSP_RX_BWMAP2_TRFC_ALLOCID_REG_RAM_CNT,
    4,
    279,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_BWMAP2_TRFC_ALLOCID_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP2_TRFC_ALLOCID_EN3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP2_TRFC_ALLOCID_EN3_FIELDS[] =
{
    &HSP_RX_BWMAP2_TRFC_ALLOCID_EN3_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP2_TRFC_ALLOCID_EN3_REG = 
{
    "TRFC_ALLOCID_EN3",
#if RU_INCLUDE_DESC
    "TRAFFIC_ALLOC_ID_ENABLE3 Register",
    "Enable/disable the Alloc-ID comparators #41-72 (for TX)",
#endif
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN3_REG_OFFSET,
    0,
    0,
    280,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN3_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP2_TRFC_ALLOCID_EN4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP2_TRFC_ALLOCID_EN4_FIELDS[] =
{
    &HSP_RX_BWMAP2_TRFC_ALLOCID_EN4_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP2_TRFC_ALLOCID_EN4_REG = 
{
    "TRFC_ALLOCID_EN4",
#if RU_INCLUDE_DESC
    "TRAFFIC_ALLOC_ID_ENABLE4 Register",
    "Enable/disable the Alloc-ID comparators #73-104 (for TX)",
#endif
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN4_REG_OFFSET,
    0,
    0,
    281,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN4_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP2_TRFC_ALLOCID_EN5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP2_TRFC_ALLOCID_EN5_FIELDS[] =
{
    &HSP_RX_BWMAP2_TRFC_ALLOCID_EN5_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP2_TRFC_ALLOCID_EN5_REG = 
{
    "TRFC_ALLOCID_EN5",
#if RU_INCLUDE_DESC
    "TRAFFIC_ALLOC_ID_ENABLE5 Register",
    "Enable/disable the Alloc-ID comparators #105-136 (for TX)",
#endif
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN5_REG_OFFSET,
    0,
    0,
    282,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN5_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP2_TRFC_ALLOCID_EN6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP2_TRFC_ALLOCID_EN6_FIELDS[] =
{
    &HSP_RX_BWMAP2_TRFC_ALLOCID_EN6_EN_FIELD,
    &HSP_RX_BWMAP2_TRFC_ALLOCID_EN6_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP2_TRFC_ALLOCID_EN6_REG = 
{
    "TRFC_ALLOCID_EN6",
#if RU_INCLUDE_DESC
    "TRAFFIC_ALLOC_ID_ENABLE6 Register",
    "Enable/disable the Alloc-ID comparators #137-160 (for TX)",
#endif
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN6_REG_OFFSET,
    0,
    0,
    283,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_BWMAP2_TRFC_ALLOCID_EN6_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP2_ALLOCID_INT_ASSOC
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_FIELDS[] =
{
    &HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A0_INT_FIELD,
    &HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A1_INT_FIELD,
    &HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A2_INT_FIELD,
    &HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A3_INT_FIELD,
    &HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A4_INT_FIELD,
    &HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A5_INT_FIELD,
    &HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A6_INT_FIELD,
    &HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A7_INT_FIELD,
    &HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A8_INT_FIELD,
    &HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A9_INT_FIELD,
    &HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A10_INT_FIELD,
    &HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A11_INT_FIELD,
    &HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A12_INT_FIELD,
    &HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A13_INT_FIELD,
    &HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A14_INT_FIELD,
    &HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_A15_INT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_REG = 
{
    "ALLOCID_INT_ASSOC",
#if RU_INCLUDE_DESC
    "ALLOC_ID_TO_INT_ASSOCIATION %i Register",
    "A vector that defines which interrupt is asserted when the corresponding ALLOC_ID is received."
    "For each ALLOC_ID, there are 2 bits  for configuring the associated interrupt. The least significant bits in the first register define the interrupt for the first ALLOC_ID, while the most significant bits of the last register in the array defines the interrupt for the last ALLOC_ID.",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_REG_OFFSET,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_REG_RAM_CNT,
    4,
    284,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    16,
    HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP2_ALLOCID_INT_EN1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP2_ALLOCID_INT_EN1_FIELDS[] =
{
    &HSP_RX_BWMAP2_ALLOCID_INT_EN1_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP2_ALLOCID_INT_EN1_REG = 
{
    "ALLOCID_INT_EN1",
#if RU_INCLUDE_DESC
    "ALLOCID_INT_ENABLE1 Register",
    "Enable/disable the Alloc-ID comparators #1-32 (for interrupt generation)",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_EN1_REG_OFFSET,
    0,
    0,
    285,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_BWMAP2_ALLOCID_INT_EN1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP2_ALLOCID_INT_EN2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP2_ALLOCID_INT_EN2_FIELDS[] =
{
    &HSP_RX_BWMAP2_ALLOCID_INT_EN2_EN_FIELD,
    &HSP_RX_BWMAP2_ALLOCID_INT_EN2_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP2_ALLOCID_INT_EN2_REG = 
{
    "ALLOCID_INT_EN2",
#if RU_INCLUDE_DESC
    "ALLOCID_INT_ENABLE2 Register",
    "Enable/disable the Alloc-ID comparators #33-40 (for interrupt generation)",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_EN2_REG_OFFSET,
    0,
    0,
    286,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_BWMAP2_ALLOCID_INT_EN2_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP2_ALLOCID_INT_EN3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP2_ALLOCID_INT_EN3_FIELDS[] =
{
    &HSP_RX_BWMAP2_ALLOCID_INT_EN3_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP2_ALLOCID_INT_EN3_REG = 
{
    "ALLOCID_INT_EN3",
#if RU_INCLUDE_DESC
    "ALLOCID_INT_ENABLE3 Register",
    "Enable/disable the Alloc-ID comparators #41-72 (for interrupt generation)",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_EN3_REG_OFFSET,
    0,
    0,
    287,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_BWMAP2_ALLOCID_INT_EN3_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP2_ALLOCID_INT_EN4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP2_ALLOCID_INT_EN4_FIELDS[] =
{
    &HSP_RX_BWMAP2_ALLOCID_INT_EN4_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP2_ALLOCID_INT_EN4_REG = 
{
    "ALLOCID_INT_EN4",
#if RU_INCLUDE_DESC
    "ALLOCID_INT_ENABLE4 Register",
    "Enable/disable the Alloc-ID comparators #73-104 (for interrupt generation)",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_EN4_REG_OFFSET,
    0,
    0,
    288,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_BWMAP2_ALLOCID_INT_EN4_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP2_ALLOCID_INT_EN5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP2_ALLOCID_INT_EN5_FIELDS[] =
{
    &HSP_RX_BWMAP2_ALLOCID_INT_EN5_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP2_ALLOCID_INT_EN5_REG = 
{
    "ALLOCID_INT_EN5",
#if RU_INCLUDE_DESC
    "ALLOCID_INT_ENABLE5 Register",
    "Enable/disable the Alloc-ID comparators #105-136 (for interrupt generation)",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_EN5_REG_OFFSET,
    0,
    0,
    289,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_BWMAP2_ALLOCID_INT_EN5_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP2_ALLOCID_INT_EN6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP2_ALLOCID_INT_EN6_FIELDS[] =
{
    &HSP_RX_BWMAP2_ALLOCID_INT_EN6_EN_FIELD,
    &HSP_RX_BWMAP2_ALLOCID_INT_EN6_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP2_ALLOCID_INT_EN6_REG = 
{
    "ALLOCID_INT_EN6",
#if RU_INCLUDE_DESC
    "ALLOCID_INT_ENABLE6 Register",
    "Enable/disable the Alloc-ID comparators #137-160 (for interrupt generation)",
#endif
    HSP_RX_BWMAP2_ALLOCID_INT_EN6_REG_OFFSET,
    0,
    0,
    290,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_BWMAP2_ALLOCID_INT_EN6_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_BWMAP2_TRFC_TCNT_ASSOC
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_FIELDS[] =
{
    &HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A0_TNUM_FIELD,
    &HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED0_FIELD,
    &HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A1_TNUM_FIELD,
    &HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED1_FIELD,
    &HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A2_TNUM_FIELD,
    &HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED2_FIELD,
    &HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_A3_TNUM_FIELD,
    &HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_RESERVED3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_REG = 
{
    "TRFC_TCNT_ASSOC",
#if RU_INCLUDE_DESC
    "ALLOC_ID_TO_TCONT_ASSOCIATION %i Register",
    "A vector that defines which TCONT is associated to each one of the ALLOC_ID which are configured in the TRFC_ALLOC_ID CONF register."
    "For each ALLOC_ID, there are 6 bits dedicated for configuring the associated queue number. The least significant byte in the first register defines the tcont for alloc-id #41, while the most significant byte of the last register in the array defines the tcont for alloc-id #160.",
#endif
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_REG_OFFSET,
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_REG_RAM_CNT,
    4,
    291,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: HSP_RX_BWMAP2
 ******************************************************************************/
static const ru_reg_rec *HSP_RX_BWMAP2_REGS[] =
{
    &HSP_RX_BWMAP2_TRFC_ALLOCID_REG,
    &HSP_RX_BWMAP2_TRFC_ALLOCID_EN3_REG,
    &HSP_RX_BWMAP2_TRFC_ALLOCID_EN4_REG,
    &HSP_RX_BWMAP2_TRFC_ALLOCID_EN5_REG,
    &HSP_RX_BWMAP2_TRFC_ALLOCID_EN6_REG,
    &HSP_RX_BWMAP2_ALLOCID_INT_ASSOC_REG,
    &HSP_RX_BWMAP2_ALLOCID_INT_EN1_REG,
    &HSP_RX_BWMAP2_ALLOCID_INT_EN2_REG,
    &HSP_RX_BWMAP2_ALLOCID_INT_EN3_REG,
    &HSP_RX_BWMAP2_ALLOCID_INT_EN4_REG,
    &HSP_RX_BWMAP2_ALLOCID_INT_EN5_REG,
    &HSP_RX_BWMAP2_ALLOCID_INT_EN6_REG,
    &HSP_RX_BWMAP2_TRFC_TCNT_ASSOC_REG,
};

unsigned long HSP_RX_BWMAP2_ADDRS[] =
{
    0x802c0900,
};

const ru_block_rec HSP_RX_BWMAP2_BLOCK = 
{
    "HSP_RX_BWMAP2",
    HSP_RX_BWMAP2_ADDRS,
    1,
    13,
    HSP_RX_BWMAP2_REGS
};

/* End of file HSP_RX_BWMAP2.c */
