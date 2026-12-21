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

#ifndef _RDP_DRV_PROJ_CNTR_H_
#define _RDP_DRV_PROJ_CNTR_H_

#include "rdp_drv_cntr.h"
#include "rdd_runner_proj_defs.h"
#include "XRDP_AG.h"
#include "rdp_platform.h"
#include "rdpa_policer.h"

/******************************************************************************
  *
  * POLICER GROUP 0 :
  * --------------
  * Structure: 8B
  * Parameters: 8B
  *
  * Usage:
  *   Policer   | amount
  *   -------------------
  *   Double    | 80
  *
  *
*******************************************************************************/
#define CNPL_POLICER_NUM  RDPA_TM_MAX_POLICER
#define CNPL_POLICER_SIZE  8

/* POLICER GROUP 0: Double */
#define CNPL_POLICER_BASE_ADDR  (POLICER_BASE_ADDR)
#define CNPL_POLICER_END_ADDR  (CNPL_POLICER_BASE_ADDR + ((CNPL_POLICER_NUM * CNPL_POLICER_SIZE) >> 3))
#if (CHIP_VER >= RDP_GEN_100)
#define CNPL_POLICER_PARAM_BASE_ADDR 0
#else
#define CNPL_POLICER_PARAM_BASE_ADDR  (CNPL_POLICER_END_ADDR)
#endif
#define CNPL_POLICER_PARAM_END_ADDR  (CNPL_POLICER_PARAM_BASE_ADDR + ((CNPL_POLICER_NUM * CNPL_POLICER_SIZE) >> 3))

/* POLICER GROUP 2: Double flow control */
#if (CHIP_VER < RDP_GEN_100)
#define CNPL_POLICER_FLOW_CONTROL_NUM  rdpa_emac__num_of
#define CNPL_POLICER_FLOW_CONTROL_OFFSET  ( (CNPL_POLICER_NUM) - (CNPL_POLICER_FLOW_CONTROL_NUM) )
#define CNPL_POLICER_FLOW_CONTROL_BASE_ADDR  (CNPL_POLICER_BASE_ADDR + ((CNPL_POLICER_FLOW_CONTROL_OFFSET * CNPL_POLICER_SIZE) >> 3) )
#define CNPL_POLICER_FLOW_CONTROL_PARAM_BASE_ADDR (CNPL_POLICER_PARAM_BASE_ADDR + ((CNPL_POLICER_FLOW_CONTROL_OFFSET * CNPL_POLICER_SIZE) >> 3) )
#else
#define CNPL_POLICER_FLOW_CONTROL_NUM  8
#define CNPL_POLICER_MEM_GROUP_SIZE 64
#define CNPL_POLICER_MEM_GROUP_ACTIVE_FOR_POLICERS 3
#define CNPL_POLICER_MEM_GROUP_ACTIVE_FOR_FLOW_CONTROL 1
#define CNPL_POLICER_FLOW_CONTROL_OFFSET  (CNPL_POLICER_MEM_GROUP_SIZE * CNPL_POLICER_MEM_GROUP_ACTIVE_FOR_POLICERS)
#define CNPL_POLICER_FLOW_CONTROL_BASE_ADDR  (CNPL_POLICER_BASE_ADDR + ((CNPL_POLICER_FLOW_CONTROL_OFFSET * CNPL_POLICER_SIZE) >> 3) )
#define CNPL_POLICER_FLOW_CONTROL_PARAM_BASE_ADDR (CNPL_POLICER_PARAM_BASE_ADDR + ((CNPL_POLICER_FLOW_CONTROL_OFFSET * CNPL_POLICER_SIZE) >> 3) )
#define CNPL_POLICER_FLOW_GET_FLOW_CONTROL_INDEX(policer_index) (policer_index - CNPL_POLICER_FLOW_CONTROL_OFFSET)

/* Redwood's physical profile-select sizes to init */
#define CNPL_PLC_PROF_SEL_NUM   256
#define CNPL_PLC_PROFILES_NUM   1024
#endif

typedef enum
{
    NONE_CNTR_SUB_GROUP_ID,
    TCAM_CNTR_SUB_GROUP_ID,
    IPTV_CNTR_SUB_GROUP_ID,
    DEF_FLOW_CNTR_SUB_GROUP_ID,
} cntr_sub_group_id_t;


/******************************************************************************
  *
  * CNTR GROUP 0 :
  * --------------
  * GEN < 62  Structure: 4B+4B+2B 
  * GEN >= 62 Structure: 2B for drops
  * Usage:
  *   Counter   | amount
  *   -------------------
  *   RX GEM    | 128
  *   RX vport  | PROJ_DEFS_NUMBER_OF_VPORTS
  *
  *
*******************************************************************************/
/* extra counter allocated for invalid */
#define CNTR0_CNTR_NUM  (128 + PROJ_DEFS_NUMBER_OF_VPORTS + 1)
#define RX_FLOW_COUNTERS_NUM (CNTR0_CNTR_NUM - 1)
#define RX_FLOW_CNTR_GROUP_INVLID_CNTR (RX_FLOW_COUNTERS_NUM-1)

#if (CHIP_VER < RDP_GEN_62) 
/* CNPL GROUP 0: 4B + 4B (valid bytes, valid packets) */
/* in new GEN this CNPL group is not needed, given by HW*/
#define CNTR0_CNPL0_BASE_ADDR 0
#define CNTR0_CNPL0_CNTR_SIZE 2
#define CNTR0_CNPL0_CNTR_TYPE 1
#define CNTR0_CNPL0_ADDR_SIZE (((CNTR0_CNTR_NUM * (1 << CNTR0_CNPL0_CNTR_SIZE) * (1 << CNTR0_CNPL0_CNTR_TYPE)) + 7) >> 3)

/* CNPL GROUP 1: 2B (drop packets) */
#define CNTR0_CNPL1_CNTR_SIZE 1
#define CNTR0_CNPL1_CNTR_TYPE 0
#define CNTR0_CNPL1_ADDR_SIZE (((CNTR0_CNTR_NUM * (1 << CNTR0_CNPL1_CNTR_SIZE) * (1 << CNTR0_CNPL1_CNTR_TYPE)) + 7) >> 3)

#else

/* CNPL GROUP 0: 2B (drop packets) */
#define CNTR0_CNPL0_CNTR_SIZE 1
#define CNTR0_CNPL0_CNTR_TYPE 0
#define CNTR0_CNPL0_ADDR_SIZE (((CNTR0_CNTR_NUM * (1 << CNTR0_CNPL0_CNTR_SIZE) * (1 << CNTR0_CNPL0_CNTR_TYPE)) + 7) >> 3)
#endif



/******************************************************************************
  *
  * CNTR GROUP 1 :
  * --------------
  * Structure: 4B+4B
  *
  * Usage:
  *   Counter                   | amount
  *   -------------------
  *   TX GEM                    | 128
  *   TX vport                  | PROJ_DEFS_NUMBER_OF_VPORTS
  *   pathstat packet_hit/byte  | 32 (in UFC PATHSTAT in a separate group)
  *
  *
*******************************************************************************/
/* extra counter allocated for invalid */



#if !defined(RDP_UFC)
#define CNTR1_CNTR_NUM_INTERNAL  (128 + PROJ_DEFS_NUMBER_OF_VPORTS + 32 + 1)
#else
#define CNTR1_CNTR_NUM_INTERNAL  (128 + PROJ_DEFS_NUMBER_OF_VPORTS + 1)
#endif

#if (CHIP_VER >= RDP_GEN_62) 
/* in new gen it used for OMCI only 1 counter for OMCI pass*/
#define CNTR1_CNTR_NUM  (16 + 1) 
#else
#define CNTR1_CNTR_NUM CNTR1_CNTR_NUM_INTERNAL
#endif

#define TX_FLOW_COUNTERS_NUM (CNTR1_CNTR_NUM_INTERNAL - 1)
#define TX_FLOW_CNTR_GROUP_INVLID_CNTR (TX_FLOW_COUNTERS_NUM - 1)

/* CNPL GROUP :4B + 4B (valid bytes, valid packets) */
#define CNTR1_CNPL0_CNTR_SIZE 2
#define CNTR1_CNPL0_CNTR_TYPE 1
#define CNTR1_CNPL0_ADDR_SIZE (((CNTR1_CNTR_NUM * (1 << CNTR1_CNPL0_CNTR_SIZE) * (1 << CNTR1_CNPL0_CNTR_TYPE)) + 7) >> 3)

/******************************************************************************
  *
  * CNTR GROUP 2 :
  * --------------
  * Structure: 4B
  *
  * Usage:
  *   Counter   | amount
  *   -------------------
  *   TCAM /    |  PROJ_DEFS_NUMBER_OF_IC_COUNTERS
  * *******************************************************************************/
#define CNTR2_CNTR_NUM_WITHOUT_VLAN  (PROJ_DEFS_NUMBER_OF_IC_COUNTERS + 1)
/* CNPL GROUP : 4B (valid packets) */
#define CNTR2_CNPL0_CNTR_SIZE 2
#define CNTR2_CNPL0_CNTR_TYPE 0 
#define CNTR2_CNPL0_ADDR_SIZE_WITHOUT_VLAN (((CNTR2_CNTR_NUM_WITHOUT_VLAN * (1 << CNTR2_CNPL0_CNTR_SIZE) * (1 << CNTR2_CNPL0_CNTR_TYPE)) + 7) >> 3)




/******************************************************************************
  *
  * CNTR GROUP 3 :
  * --------------
  * Structure: 2B
  *
  * Usage:
  *   Counter   | amount
  *   -------------------
  *   VARIOUS   | DSL_XRDP:112  XRDP:117  RDP_UFC:135
  *
*******************************************************************************/
#if defined (RDP_UFC)
#define CNTR3_CNTR_NUM  (COUNTER_LAST_INDEX+2) /* should be COUNTER_LAST +2 */
#elif defined(DSL_XRDP)
#define CNTR3_CNTR_NUM  112 /* should be COUNTER_LAST +2 */
#else
#define CNTR3_CNTR_NUM  (COUNTER_LAST_INDEX+2) /* should be COUNTER_LAST +2 */
#endif


/* CNPL GROUP : 2B (packets) */
#define CNTR3_CNPL0_CNTR_SIZE 1
#define CNTR3_CNPL0_CNTR_TYPE 0
#define CNTR3_CNPL0_ADDR_SIZE (((CNTR3_CNTR_NUM * (1 << CNTR3_CNPL0_CNTR_SIZE) * (1 << CNTR3_CNPL0_CNTR_TYPE)) + 7) >> 3)

/******************************************************************************
  *
  * CNTR GROUP 4 :
  * --------------
  * Structure: 4B
  *
  * Usage:
  *   Counter   | amount
  *   -------------------
  *   GENERAL   | 68
  *
*******************************************************************************/
#define CNTR4_CNTR_NUM  68


/* CNPL GROUP : 4B (packets) */
#define CNTR4_CNPL0_CNTR_SIZE 2
#define CNTR4_CNPL0_CNTR_TYPE 0
#define CNTR4_CNPL0_ADDR_SIZE (((CNTR4_CNTR_NUM * (1 << CNTR4_CNPL0_CNTR_SIZE) * (1 << CNTR4_CNPL0_CNTR_TYPE)) + 7) >> 3)

/******************************************************************************
  *
  * CNTR GROUP 5 :
  * --------------
  * Structure: 4B+4B
  *
  * Usage:
  *   Counter   | amount
  *   -------------------
  *   TX QUEUE  | 256 (us_tx then ds_tx queues)
  *
  *
*******************************************************************************/
#if (CHIP_VER < RDP_GEN_62) 
#define CNTR5_CNTR_NUM QM_QUEUE_MAX_DYNAMIC_QUANTITY
#else
/* in new gen no need, give it 1 for calculation to work*/
#define CNTR5_CNTR_NUM  (1)
#endif

/* CNPL GROUP : 4B + 4B (valid bytes, valid packets) */
#define CNTR5_CNPL0_CNTR_SIZE 2
#define CNTR5_CNPL0_CNTR_TYPE 1
#define CNTR5_CNPL0_ADDR_SIZE (((CNTR5_CNTR_NUM * (1 << CNTR5_CNPL0_CNTR_SIZE) * (1 << CNTR5_CNPL0_CNTR_TYPE)) + 7) >> 3)

/******************************************************************************
  *
  * CNTR GROUP 6 :
  * --------------
  * Structure: 4B, not clear on read
  *
  * Usage: SYNC_CTR_GROUP - CPU RING , DHD CPU RING, dhd_FPM IN USE
  *
*******************************************************************************/

#define CNTR6_CNTR_NUM  22

/* CNPL GROUP : 4B (single counter for lock) */
#define CNTR6_CNPL0_CNTR_SIZE 2
#define CNTR6_CNPL0_CNTR_TYPE 0
#define CNTR6_CNPL0_ADDR_SIZE (((CNTR6_CNTR_NUM * (1 << CNTR6_CNPL0_CNTR_SIZE) * (1 << CNTR6_CNPL0_CNTR_TYPE)) + 7) >> 3)


/******************************************************************************
  *
  * CNTR GROUP 7 :
  * --------------
  * Structure: 2B
  *
  * Usage: CPU RX METERS DROPS
  *   Counter   | amount
  *   -------------------
  *   DROP      | 32
  *
*******************************************************************************/
#define CNTR7_CNPL0_CNTR_SIZE 1
#define CNTR7_CNPL0_CNTR_TYPE 0

#if (CHIP_VER < RDP_GEN_100) && !defined(CPU_METER_BY_POLICER)
#define CNTR7_CNTR_NUM  RDD_CPU_RX_METER_TABLE_SIZE
#define CNTR7_CNPL0_ADDR_SIZE (((CNTR7_CNTR_NUM * (1 << CNTR7_CNPL0_CNTR_SIZE) * (1 << CNTR7_CNPL0_CNTR_TYPE)) + 7) >> 3)
#else
#define CNTR7_CNTR_NUM 0
#define CNTR7_CNPL0_ADDR_SIZE 0
#endif
/* CNPL GROUP : 2B (packets) */

/******************************************************************************
  *
  * CNTR GROUP 8 :
  * --------------
  * Structure: (4B+4B) green
  *            (4B+4B) yellow
  *            (4B+4B) red
  * Usage:
  *   Counter   | amount
  *   -------------------
  *   color     | 80 or 256 depend on platform
  *
  *
*******************************************************************************/
#if (CHIP_VER < RDP_GEN_100)
#define CNTR8_CNTR_NUM  CNPL_POLICER_NUM
#else
#define CNTR8_CNTR_NUM  2 
#endif

/* CNPL GROUP : 4B + 4B (valid bytes, valid packets) */
#define CNTR8_CNPL0_CNTR_SIZE 2
#define CNTR8_CNPL0_CNTR_TYPE 1
#define CNTR8_CNPL0_ADDR_SIZE (((CNTR8_CNTR_NUM * (1 << CNTR8_CNPL0_CNTR_SIZE) * (1 << CNTR8_CNPL0_CNTR_TYPE)) + 7) >> 3)

/* CNPL GROUP : 4B + 4B (valid bytes, valid packets) */
#define CNTR8_CNPL1_CNTR_SIZE 2
#define CNTR8_CNPL1_CNTR_TYPE 1
#define CNTR8_CNPL1_ADDR_SIZE (((CNTR8_CNTR_NUM * (1 << CNTR8_CNPL1_CNTR_SIZE) * (1 << CNTR8_CNPL1_CNTR_TYPE)) + 7) >> 3)

/* CNPL GROUP : 4B + 4B (drop packets. drop bytes) */
#define CNTR8_CNPL2_CNTR_SIZE 2
#define CNTR8_CNPL2_CNTR_TYPE 1
#define CNTR8_CNPL2_ADDR_SIZE (((CNTR8_CNTR_NUM * (1 << CNTR8_CNPL2_CNTR_SIZE) * (1 << CNTR8_CNPL2_CNTR_TYPE)) + 7) >> 3)

#if defined(RDP_UFC)
/******************************************************************************
  *
  * CNTR GROUP 9 :
  * --------------
  * Structure: 4B+4B
  *
  * Usage: PATHSTAT COUNTERS (packet_hit and packet_byte)
  *   Counter   | amount
  *   -------------------
  *   pathstat packet_hit/byte       | 64
  *
*******************************************************************************/
#if (CHIP_VER < RDP_GEN_62) 
#define CNTR9_CNTR_NUM  64
#else
/* in new gen no need, give it 1 for calculation to work*/
#define CNTR9_CNTR_NUM  (1)
#endif

/* CNPL GROUP : 4B + 4B (packet_hit, packet_bytes) */
#define CNTR9_CNPL0_CNTR_SIZE 2
#define CNTR9_CNPL0_CNTR_TYPE 1
#define CNTR9_CNPL0_ADDR_SIZE (((CNTR9_CNTR_NUM * (1 << CNTR9_CNPL0_CNTR_SIZE) * (1 << CNTR9_CNPL0_CNTR_TYPE)) + 7) >> 3)

#else
/******************************************************************************
  *
  * CNTR GROUP 9 :
  * --------------
  * Structure: 4B
  *
  * Usage: FLOW CTRL COUNTERS
  *   Counter   | amount
  *   -------------------
  *   ingress packets bytes per emac  | 8
  *+
  * * Usage: MULTICAST BROADCAST COUNTERS 4
  *   Counter   | amount
  *   -------------------
  *   rx mcast packets       | 1 for WAN only 
  *   rx broadcast packets   | 1
  *   tx mcast packets       | 1
  *   tx broadcast packets   | 1
  *
*******************************************************************************/

#define CNTR9_CNTR_NUM  8


/* CNPL GROUP 14: 4B (bytes) */
#define CNTR9_CNPL0_CNTR_SIZE 2
#define CNTR9_CNPL0_CNTR_TYPE 0
#define CNTR9_CNPL0_ADDR_SIZE (((CNTR9_CNTR_NUM * (1 << CNTR9_CNPL0_CNTR_SIZE) * (1 << CNTR9_CNPL0_CNTR_TYPE)) + 7) >> 3)
#endif

/******************************************************************************
  *
  * CNTR GROUP 10 :
  * --------------
  * Structure: 2B/4B
  *
  * Usage: DHD
  *   Counter   | amount
  *   -------------------
  *   DHD_DROP   | 110
  *
*******************************************************************************/
#define CNTR10_CNTR_NUM  110

/* CNPL GROUP : 2B/4B (packets) */
#if !defined(RDP_UFC)
#define CNTR10_CNPL0_CNTR_SIZE 1
#else
#define CNTR10_CNPL0_CNTR_SIZE 2
#endif

#define CNTR10_CNPL0_CNTR_TYPE 0
#define CNTR10_CNPL0_ADDR_SIZE (((CNTR10_CNTR_NUM * (1 << CNTR10_CNPL0_CNTR_SIZE) * (1 << CNTR10_CNPL0_CNTR_TYPE)) + 7) >> 3)

#define CNTR10_CNPL0_ADDR_SIZE_EMPTY (((1 * (1 << CNTR10_CNPL0_CNTR_SIZE) * (1 << CNTR10_CNPL0_CNTR_TYPE)) + 7) >> 3)

#if !defined(RDP_UFC)
/******************************************************************************
  *
  * CNTR GROUP 11 :
  * --------------
  * Structure: 4B+4B
  *
  * Usage:
  *   Counter   | amount
  *   -------------------
  *   vlan rx   | SFU :128, on 6858 SFU 256
  *
*******************************************************************************/

#define CNTR11_CNTR_NUM (RDPA_MAX_VLANS)

#define CNTR11_CNPL0_CNTR_SIZE 2
#define CNTR11_CNPL0_CNTR_TYPE 1
#define CNTR11_CNPL0_ADDR_SIZE (((CNTR11_CNTR_NUM * (1 << CNTR11_CNPL0_CNTR_SIZE) * (1 << CNTR11_CNPL0_CNTR_TYPE)) + 7) >> 3)
#define CNTR11_CNPL0_ADDR_SIZE_EMPTY (((1 * (1 << CNTR11_CNPL0_CNTR_SIZE) * (1 << CNTR11_CNPL0_CNTR_TYPE)) + 7) >> 3)

#endif

/******************************************************************************
  *
  * CNTR GROUP 12 (GROUP 11 in RDP_UFC) :
  * --------------
  * Structure: NATC group 4+4
  *
  * Usage:
  *   Counter   | amount
  *   -------------------
  *   IPTV      | 1024 + 1 (RDD_IPTV_DDR_CONTEXT_TABLE_SIZE)
  *
*******************************************************************************/
#if defined(RDP_UFC)
#define CNTR11_CNTR_NUM (RDD_IPTV_DDR_CONTEXT_TABLE_SIZE + 1)
#else
#define CNTR12_CNTR_NUM (RDD_IPTV_DDR_CONTEXT_TABLE_SIZE + 1)
#endif

#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
/******************************************************************************
  *
  * CNTR GROUP 12 :
  * --------------
  * Structure: 4B
  *
  * Usage:
  *   Counter   | amount
  *   -------------------
  *   LAG hash   | 256
  *
*******************************************************************************/
#define CNTR12_CNTR_NUM  257


/* CNPL GROUP : 4B (packets) */
#define CNTR12_CNPL0_CNTR_SIZE 2
#define CNTR12_CNPL0_CNTR_TYPE 0
#define CNTR12_CNPL0_ADDR_SIZE (((CNTR12_CNTR_NUM * (1 << CNTR12_CNPL0_CNTR_SIZE) * (1 << CNTR12_CNPL0_CNTR_TYPE)) + 7) >> 3)

#endif

#if defined(CONFIG_RUNNER_FPI)
/******************************************************************************
  *
  * CNTR GROUP 12 :
  * --------------
  * Structure: 4B
  *
  * Usage:
  *   Counter   | amount
  *   -------------------
  *   IP ID     | PROJ_DEFS_NUMBER_OF_IP_ID_COUNTERS (currently set to 32)
  *
*******************************************************************************/
#define CNTR12_CNTR_NUM  PROJ_DEFS_NUMBER_OF_IP_ID_COUNTERS


/* CNPL GROUP : 4B (packets) */
#define CNTR12_CNPL0_CNTR_SIZE 2
#define CNTR12_CNPL0_CNTR_TYPE 0
#define CNTR12_CNPL0_ADDR_SIZE (((CNTR12_CNTR_NUM * (1 << CNTR12_CNPL0_CNTR_SIZE) * (1 << CNTR12_CNPL0_CNTR_TYPE)) + 7) >> 3)

#endif

/******************************************************************************
  *
  * CNTR GROUP 13 :
  * --------------
  * Structure: (4B+4B)
  *
  * Usage:
  *   Counter    | amount
  *   -------------------
  *   FW policer | 80
  *
  *  Please notice - these counters use the same memory of CNPL_POLICER - base address is CNPL_POLICER_PARAM_BASE_ADDR where the policers configuration located
  *  It must be 8 byte type (4B+4B) - as we define the hw policer.
*******************************************************************************/
#if !defined(HW_POLICER_ONLY)
    #define CNTR13_CNTR_NUM  80
#else
    #define CNTR13_CNTR_NUM  1
#endif


/* CNPL GROUP : 4B + 4B (valid bytes, valid packets) */
#define CNTR13_CNPL0_CNTR_SIZE 2
#define CNTR13_CNPL0_CNTR_TYPE 1
#define CNTR13_CNPL0_ADDR_SIZE (((CNTR13_CNTR_NUM * (1 << CNTR13_CNPL0_CNTR_SIZE) * (1 << CNTR13_CNPL0_CNTR_TYPE)) + 7) >> 3)

/******************************************************************************
*******************************************************************************/

#if (CHIP_VER < RDP_GEN_100) /* CRDP-TODO SWBCACPE-71780 */
#define CNPL_MEMORY_END_ADDR (CNPL_MEMORY_DATA_REG_RAM_CNT * 4)
#define CNTR_END_ADDR ((CNPL_MEMORY_END_ADDR >> 3) - CNTR_POLICERS_SIZE)
#define POLICER_BASE_ADDR  (CNTR_END_ADDR)
#else
#define CNPL_MEMORY_END_ADDR (2560 * 8) /* 20MB(2560 entries) */
#define CNTR_END_ADDR (CNPL_MEMORY_END_ADDR >> 3)
#define POLICER_BASE_ADDR  (0)
#endif
#define CNTR_POLICERS_SIZE (((CNPL_POLICER_NUM * CNPL_POLICER_SIZE) >> 3) * 2 )

#define TCAM_DEF_CNTR_GROUP_INVLID_CNTR rdp_drv_proj_cntr_get_tcam_def_invalid_id()


bdmf_error_t rdp_drv_proj_cntr_init(void);
uint32_t rdp_drv_proj_cntr_get_tcam_def_invalid_id(void);

#endif

