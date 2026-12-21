/*
* <:copyright-BRCM:2024:proprietary:gpon
* 
*    Copyright (c) 2024 Broadcom 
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
#ifndef __HSP_PLOAM_H_INCLUDED__
#define __HSP_PLOAM_H_INCLUDED__

#ifdef __cplusplus
extern "C"
{
#endif

#include <packing.h>
#include "bcm_ploam_api.h"

/* Please Notice: The file supported for little endian byte orderying only! */

/************************** C O N S T A N T S ********************************/
/* Broadcast ONU-ID */
// #define BROADCAST_ONU_ID        ((uint16_t) 1023)
#define HSP_BROADCAST_ONU_ID        ((uint16_t) 0x3FF)
#define MSA_25GS_BROADCAST_ONU_ID   ((uint16_t) 0x3FC)
/* No ONU-ID assigned */
#define HSP_NO_ONU_ID_ASSIGNED_YET  BROADCAST_ONU_ID
#define HSP_MAX_VALID_ONU_ID        ((uint16_t) 1019) 
#define HSP_ONU_ID_IN_RANGE(v)      ((ASSERT_UNSIGNED(v)) <= HSP_MAX_VALID_ONU_ID)
/* PLOAM data size */
#define PLOAM_DATA_SIZE             (36) 
/* MIC size */
#define PLOAM_MIC_SIZE              (8)
/* DS MIC Direction code */
#define DS_PLOAM_MIC_CDIR           (0x01)
/* US MIC Direction code */
#define US_PLOAM_MIC_CDIR           (0x02)

#define SERIAL_NUMBER_FIELD_SIZE    (8)

/* Downstream message IDs */
#define DS_BURST_PROFILE_MESSAGE_ID              ((uint8_t)0x01)
#define DS_ASSIGN_ONU_ID_MESSAGE_ID              ((uint8_t)0x03)
#define DS_RANGING_TIME_MESSAGE_ID               ((uint8_t)0x04)
#define DS_DEACTIVATE_ONU_ID_MESSAGE_ID          ((uint8_t)0x05)
#define DS_DISABLE_SERIAL_NUMBER_MESSAGE_ID      ((uint8_t)0x06)
#define DS_REQUEST_REGISTRATION_MESSAGE_ID       ((uint8_t)0x09)
#define DS_ASSIGN_ALLOC_ID_MESSAGE_ID            ((uint8_t)0x0A)
#define DS_KEY_CONTROL_MESSAGE_ID                ((uint8_t)0x0D)
#define DS_SLEEP_ALLOW_MESSAGE_ID                ((uint8_t)0x12)
#define DS_CALIBRATION_REQUEST_MESSAGE_ID        ((uint8_t)0x13)
#define DS_ADJUST_TX_WAVELENGTH_MESSAGE_ID       ((uint8_t)0x14)
#define DS_TUNING_CONTROL_MESSAGE_ID             ((uint8_t)0x15)
#define DS_SYSTEM_PROFILE_MESSAGE_ID             ((uint8_t)0x17)
#define DS_CHANNEL_PROFILE_MESSAGE_ID            ((uint8_t)0x18)
#define DS_PROTECTION_CONTROL_MESSAGE_ID         ((uint8_t)0x19)
#define DS_CHANGE_POWER_LEVEL_MESSAGE_ID         ((uint8_t)0x1A)
#define DS_POWER_CONSUMPTION_INQUIRE_MESSAGE_ID  ((uint8_t)0x1B)
#define DS_REBOOT_MESSAGE_ID                     ((uint8_t)0x1D)
#define DS_BONDED_CHANNEL_STATUS_MESSAGE_ID      ((uint8_t)0x1E)
#define DS_GET_SET_ONU_CAPABILITIES_MESSAGE_ID   ((uint8_t)0x1F)


/* Upstream message IDs */
#define US_SERIAL_NUMBER_ONU_MESSAGE_ID          ((uint8_t)0x01)
#define US_REGISTRATION_MESSAGE_ID               ((uint8_t)0x02)
#define US_KEY_REPORT_MESSAGE_ID                 ((uint8_t)0x05)
#define US_ACKNOWLEDGE_MESSAGE_ID                ((uint8_t)0x09)
#define US_SLEEP_REQUEST_MESSAGE_ID              ((uint8_t)0x10)
#define US_TUNING_RESPONSE_MESSAGE_ID            ((uint8_t)0x1A)
#define US_POWER_CONSUMPTION_REPORT_MESSAGE_ID   ((uint8_t)0x1B)
#define US_BONDED_CHANNEL_RESPONSE_MESSAGE_ID    ((uint8_t)0x1D)
#define US_GET_SET_ONU_CAPABILITIES_MESSAGE_ID   ((uint8_t)0x1E)

/*****************************************************************************/
/*                                                                           */
/* Downstream messages                                                       */
/*                                                                           */
/*****************************************************************************/

/*****************************************************************************/
/* Profile                                                                   */
/*****************************************************************************/
#define DELIMITER_MAX_LENGTH            8
#define PREAMBLE_MAX_LENGTH             8
#define PREAMBLE_MAX_LENGTH_4BIT_MULT   16
#define PON_TAG_SIZE                    8

/**
 * @brief upstream line rates
 */
typedef enum {
    _US_RATE_MIN_ = 0,
    _US_RATE_12_5G_ = _US_RATE_MIN_,
    _US_RATE_25G_,
    _US_RATE_50G_,
    _US_RATE_MAX_ = _US_RATE_50G_,
    _US_SIZE_ /*End Sentinel*/
} us_rate_types_t;

/**
 * @brief downstream line rates
 */
typedef enum {
    _DS_RATE_MIN_ = 0,
    _DS_RATE_10G_ = _US_RATE_MIN_,
    _DS_RATE_25G_,
    _DS_RATE_50G_,
    _DS_RATE_MAX_ = _DS_RATE_50G_,
    _DS_SIZE_ /*End Sentinel*/
} ds_rate_types_t;

typedef struct
{
    uint8_t index: 2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t us_rate_applicability: 2 __PACKING_ATTRIBUTE_FIELD_LEVEL__; /*{_US_RATE_12_5G_, _US_RATE_25G_, _US_RATE_50G_}*/
    uint8_t reserved: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t version:  3 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_PROFILE_CONTROL_1;
typedef struct
{
    uint8_t fec_indication:  1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t cross:           1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved:        2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t zbc_psbu_seg_id: 2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t psbu_seg_num:    2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_PROFILE_CONTROL_2;
typedef struct
{
    uint8_t length: 2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 6 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_delimiter_length_in_octets;

/**
 * @brief to determine hsp_preamble_descriptor type
 */
typedef enum {
    __HPPT_PREDEFINED = 0x00,
    __HPPT_CUSTOMIZED
} hsp_preamble_patern_type_t;

typedef struct
{
    uint8_t length    : 5 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved  : 2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t type      : 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_preamble_descriptor;
/**
 * @brief Set of predefined PRBS values
 */
typedef enum {
    __HPPP_PRBS7 = 0x07, 
    __HPPP_PRBS8,
    __HPPP_PRBS9,
    __HPPP_PRBS10,
    __HPPP_PRBS11,
    __HPPP_PRBS12,
    __HPPP_PRBS13,
    __HPPP_PRBS14,
    __HPPP_PRBS15,
} hsp_predefined_pattern_point_t;

/*
 * G.9804.2 Table 11-5, Preamble pattern (octets 19-26), predefined case wire layout:
 *   Byte 0: RRRR PPPP  (R = reserved, PPPP = PRBS codepoint, bits[3:0])
 *   Byte 1: seed MSB
 *   Byte 2: seed LSB
 *   Bytes 3-7: 0x00 padding
 *
 * Fields must be ordered prbs-first so that LE bitfield packing places prbs in
 * byte 0 bits[3:0] and seed in bytes 1-2.  Seed bytes are big-endian on the wire;
 * use ntohs() when reading the seed value.
 */
typedef struct
{
    uint64_t prbs     : 4  __PACKING_ATTRIBUTE_FIELD_LEVEL__;  /* byte 0 bits[3:0] – PPPP codepoint  */
    uint64_t reserved : 4  __PACKING_ATTRIBUTE_FIELD_LEVEL__;  /* byte 0 bits[7:4] – RRRR             */
    uint64_t seed     : 16 __PACKING_ATTRIBUTE_FIELD_LEVEL__;  /* bytes 1-2, big-endian on wire        */
    uint64_t padding  : 40 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_predefined_pattern;

typedef union 
{
    hsp_predefined_pattern predefined          __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t customized [ PREAMBLE_MAX_LENGTH ] __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_preamble_pattern;

typedef struct
{
    HSP_DS_PROFILE_CONTROL_1 control                 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_DS_PROFILE_CONTROL_2 control2                __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_delimiter_length_in_octets delimiter_ctrl    __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    uint8_t delimiter [ DELIMITER_MAX_LENGTH ]       __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    hsp_preamble_descriptor preamble_descriptor      __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    uint16_t preamble_word_count                     __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    hsp_preamble_pattern preamble_pattern            __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t pon_tag [ PON_TAG_SIZE ]                 __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    uint8_t downstream_pon_id[ 4 ]                   __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;  /* not aligned, network order */
    uint8_t onu_rssi_min                             __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t onu_rssi_max                             __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_BURST_PROFILE_PLOAM;

/*****************************************************************************/
/* Assign ONU-ID                                                             */
/*****************************************************************************/
typedef struct
{
    uint8_t rate: 2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved:  6 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_us_line_rate_indicator;

typedef enum {
    __AFT_NOT_EVALUATED = 0x0,
    __AFT_IDLE,
    __AFT_SUCCESSFUL,
    __AFT_COLLISION
} allocation_feedback_type_t;

typedef struct {
    uint8_t detailed_feedback: 2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t major_level_feedback: 2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 3 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t continuation_flag: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_allocation_feedback;

typedef struct
{
    uint16_t assigned_onu_id     __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    uint8_t serial_number [ SERIAL_NUMBER_FIELD_SIZE ] __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    hsp_us_line_rate_indicator nominal_line_rate_indicator __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    uint16_t alloc_id __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    hsp_allocation_feedback allocation_feedback __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    uint8_t padding [ 22 ]   __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_ASSIGN_ONU_ID_PLOAM;

/*****************************************************************************/
/* Ranging time                                                              */
/*****************************************************************************/

#define P_ABSOLUTE       ( 1 )
#define P_RELATIVE       ( 0 )
#define SIGN_POSITIVE    ( 0 )
#define SIGN_NEGATIVE    ( 1 )
#define delay_for_current_wavelength 0
#define delay_for_specified_wavelength_pair 1

typedef struct
{
    uint8_t absolute_or_relative  : 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    uint8_t sign                  : 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    uint8_t is_current_wavelength : 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    uint8_t reserved              : 5 __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_hsp_ds_ranging_time_control;

#define DS_EQUALIZATION_DELAY_FIELD_SIZE ( 4 )

typedef struct
{
    hsp_hsp_ds_ranging_time_control options __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t equalization_delay[DS_EQUALIZATION_DELAY_FIELD_SIZE] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t ds_pon_id[4] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t us_pon_id[4] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t padding[23] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_RANGING_TIME_PLOAM;


/*****************************************************************************/
/* Deactivate ONU-ID                                                         */
/*****************************************************************************/
typedef struct
{
    uint8_t padding [ 36 ] __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_DEACTIVATE_ONU_ID_PLOAM ;


/*****************************************************************************/
/* Disable serial number                                                     */
/*****************************************************************************/
#define SERIAL_NUMBER_UNICAST_DISABLE   0xFF
#define SERIAL_NUMBER_UNICAST_ENABLE    0x00
#define SERIAL_NUMBER_BROADCAST_DISABLE 0x0F
#define SERIAL_NUMBER_BROADCAST_ENABLE  0xF0
#define SERIAL_NUMBER_DISCOVERY_DISABLE 0x3F

typedef struct
{
    uint8_t control __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t serial_number[SERIAL_NUMBER_FIELD_SIZE] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t padding[27]  __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_DISABLE_SERIAL_NUMBER_PLOAM;

/*****************************************************************************/
/* Request registration message                                              */
/*****************************************************************************/
typedef struct
{
    uint8_t padding [ 36 ] __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_REQUEST_REGISTRATION_PLOAM ;


/*****************************************************************************/
/* Assign Alloc-ID                                                           */
/*****************************************************************************/
#define ALLOC_TYPE_XGEM     1 
#define ALLOC_TYPE_DEALLOC  255
#define ALLOC_ID_MIN_ASSIGN 1024

typedef struct
{
    uint16_t alloc_id : 14 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved  : 2  __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_ALLOC_ID;

typedef struct
{
    union
    {
        HSP_DS_ALLOC_ID alloc_id __PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint16_t alloc_16; //y0el:TODO: check why we need it
    };
    uint8_t alloc_id_type                   __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t alloc_id_scope[2]               __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t contention_based_func_id        __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t contention_based_func_params[8] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t padding[22]                 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_ASSIGN_ALLOC_ID_PLOAM;


/*****************************************************************************/
/* key control                                                               */
/*****************************************************************************/
#define KEY_CONTROL_GENERATE_NEW_KEY     0
#define KEY_CONTROL_CONFIRM_EXISTING_KEY 1
#define KEY_INDEX_FIRST_KEY              1
#define KEY_INDEX_SECOND_KEY             2

typedef struct
{
    uint8_t control: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 7  __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_key_control_flag;

typedef struct
{
    uint8_t index: 2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 6  __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_key;

typedef struct
{
    uint8_t reserved           __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    hsp_key_control_flag control_flag __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    hsp_key key_index              __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    uint8_t key_length         __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    uint8_t random_num_x [16]  __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    uint8_t random_num_y [16]  __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_KEY_CONTROL_PLOAM;

typedef struct
{
    uint8_t sleep_allowed: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 7  __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_sleep_allow_control_flag;

typedef struct
{
    hsp_sleep_allow_control_flag control __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t padding[35] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_SLEEP_ALLOW_PLOAM;


/*****************************************************************************/
/* Calibration Request message                                               */
/*****************************************************************************/
typedef struct
{
    uint8_t vendor_id[4] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t vssn[4] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t current_pon_id[4] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t correlation_tag[2] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t target_ds_pon_id[4] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t target_us_pon_id[4] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t padding[14] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_CALIBRATION_REQUEST_PLOAM;


/*****************************************************************************/
/* Adjust Tx Wavelength message                                              */
/*****************************************************************************/
#define adjust_tx_to_lower_frequency 0
#define adjust_tx_to_higher_frequency 1

typedef struct
{
    uint8_t direction: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 7  __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_tx_frequency_adjust_direction;

typedef struct
{
    uint8_t vendor_id[4] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t vssn[4] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t current_pon_id[4] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t correlation_tag[2] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_tx_frequency_adjust_direction frequency_adjust_direction __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t frequency_adjust_size[2] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t padding[19] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_ADJUST_TX_WAVELENGTH_PLOAM;


/*****************************************************************************/
/* Tuning_Control message                                                    */
/*****************************************************************************/
#define operation_code_request 0x00
#define operation_code_complete_d 0x01

#define rollback_available_when_tuning_fails 1
#define no_rollback_available_when_tuning_fails 0

typedef struct
{
    uint8_t flag: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 7 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_rollback;

typedef struct
{
    uint8_t flag: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 7 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_calibration;

typedef struct
{
    uint8_t operation_code __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint16_t scheduled_sfc    __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_rollback rollback __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint32_t target_ds_pon_id    __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint32_t target_us_pon_id __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_calibration calibration __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t padding[23] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_TUNING_CONTROL_PLOAM;


/*****************************************************************************/
/* System Profile message                                                    */
/*****************************************************************************/
#define ptp_wdm_us_operation_wavelength_band_expanded_spectrum 0
#define ptp_wdm_us_operation_wavelength_band_shared_spectrum 1
#define twdm_us_operation_wavelength_wide_band 0
#define twdm_us_operation_wavelength_reduced_band 1
#define twdm_us_operation_wavelength_narrow_band 2

#define amcc_use_flag_not_available 0
#define amcc_use_flag_available 1
#define amcc_min_calibration_accuracy_in_band_protected 1
#define amcc_min_calibration_accuracy_in_band_uncalibrated 1
#define amcc_min_calibration_accuracy_in_band_loose 2
#define amcc_min_calibration_accuracy_in_band_sufficient 3

#define min_calibration_accuracy_for_activation_sufficient 0
#define min_calibration_accuracy_for_activation_loose 1

typedef struct
{
    uint8_t reserved: 4 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t version: 4 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_system_profile_version;

typedef struct
{
    uint8_t twdm: 2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved1: 2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t ptp_wdm: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved0: 3 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_us_operation_wavelength_bands;

typedef struct
{
    uint8_t ch_profile_num: 4 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 4 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_twdm_profile_channel_count;

typedef struct
{
    uint8_t min_calibration_accuracy_for_activation_for_in_band: 2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved2: 4 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved1: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved0: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_twdm_amcc_control;


typedef struct
{
    uint8_t ng2sys_id[3] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_system_profile_version version __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_us_operation_wavelength_bands us_operation_wave_band __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_twdm_profile_channel_count twdm_channel_count __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t channel_spacing_twdm __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t us_mse_twdm __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t fsr_twdm[2] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_twdm_amcc_control amcc_control __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t loose_calibration_bound_twdm __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t ptp_reserved[8] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t padding[16] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_SYSTEM_PROFILE_PLOAM;


/*****************************************************************************/
/* Channel Profile message                                                    */
/*****************************************************************************/
#define this_channel_indicator_channel_profile_pertains_to_another 0
#define this_channel_indicator_channel_profile_pertains_to_tx_twdm 1
#define void_indicator_descriptor_valid 0
#define void_indicator_descriptor_ignored 1

#define ds_freq_offset_unknown 128

#define ds_tc_layer_line_rate_10Gbps 0
#define ds_tc_layer_line_rate_2_5Gbps 1
#define ds_line_code_nrz 0

#define sn_grants_not_offered 0
#define sn_grants_offered 1

typedef struct
{
    uint8_t us_void_indicator: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t ds_void_indicator: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t this_channel_indicator: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t index: 4 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_channel_profile_control_twdm;

typedef struct
{
    uint8_t reserved: 4 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t profile_version: 4 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_channel_profile_version;

typedef struct
{
    uint8_t ds_line_code: 4 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t ds_fec: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t ds_tc_layer_line_rate: 2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_channel_profile_ds_rate;

typedef struct
{
    uint8_t index: 4 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 4 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_hsp_channel_partition_index;

typedef struct
{
    uint8_t channel_id: 4 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 4 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_assigned_us_wavelength_channel_id;

typedef struct
{
    uint8_t type_b_support: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t type_a_support: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 6 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_channel_profile_optical_link_type;

typedef struct
{
    uint8_t reserved1: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t nominal_line_rate_12_5G: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t nominal_line_rate_25G: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t nominal_line_rate_50G: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 4 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_us_nominal_line_rate;

typedef struct
{
    uint8_t level: 4 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 4 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_default_attenuation;

typedef struct
{
    hsp_channel_profile_control_twdm control __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_channel_profile_version version __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint32_t pon_id __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t ds_freq_offset __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_channel_profile_ds_rate ds_rate __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_hsp_channel_partition_index channel_partition __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint32_t default_response_channel __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t sn_grand_type_ind __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint32_t amcc_win_spec __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_assigned_us_wavelength_channel_id uwlch_id __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint32_t us_freq __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_channel_profile_optical_link_type optical_link_type __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_us_nominal_line_rate us_rate __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_default_attenuation default_onu_attenuation __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t response_threshold __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t cloned_configuration __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t padding[8] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_CHANNEL_PROFILE_PLOAM;


#define amcc_type_inidication_transparent 0
#define amcc_type_inidication_transcoded 1
#define engaged_flag_channel_available 0
#define engaged_flag_channel_onu_paired 1
#define protection_flag_generic 0
#define protection_flag_used_for_protection 0

/*****************************************************************************/
/* Protection control message                                                */
/*****************************************************************************/
#define HSP_PROTECTION_CONTROL_RESERVED_BYTES 27
typedef struct
{
    uint32_t protect_ds_pon_id __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint32_t protect_us_pon_id __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t enable_flag __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t padding[HSP_PROTECTION_CONTROL_RESERVED_BYTES] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_PROTECTION_CONTROL_PLOAM;


/*****************************************************************************/
/* Power Level message                                                       */
/*****************************************************************************/
#define operation_type_direct_attenuation_level 0
#define operation_type_decrease_attenuation_level 1
#define operation_type_increase_attenuation_level 2
#define operation_type_request_current_attenuation_level 3

typedef struct
{
    uint8_t type: 2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 6 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_operation_type_attenuation;

typedef struct
{
    hsp_operation_type_attenuation operation_type __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t attenuation __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t padding[34] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_CHANGE_POWER_LEVEL_PLOAM;


/*****************************************************************************/
/* Power Consumption message                                                 */
/*****************************************************************************/
typedef struct
{
    uint8_t padding[36] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_POWER_CONSUMPTION_INQUIRE_PLOAM;


/*****************************************************************************/
/* Reboot ONU message                                                        */
/*****************************************************************************/
typedef struct
{
    uint8_t serial_number [ SERIAL_NUMBER_FIELD_SIZE ]   __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    PON_REBOOT_PLOAM_FLAGS reboot_ploam_flags            __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t padding[24]                                  __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_REBOOT_PLOAM;

#define BONDED_CHANNEL_STATUS_WLCH_LENGTH    8
#define BONDED_CHANNEL_STATUS_PADDING_LENGTH 27
/*****************************************************************************/
/* Bonded Channel message                                                    */
/*****************************************************************************/
typedef struct
{
    uint8_t instruction_correlation_id __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t wlch_status [BONDED_CHANNEL_STATUS_WLCH_LENGTH] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t padding [BONDED_CHANNEL_STATUS_PADDING_LENGTH] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_BONDED_CHANNEL_STATUS_PLOAM, HSP_US_BONDED_CHANNEL_STATUS_PLOAM;


/*****************************************************************************/
/* Get + Set Capabilities message                                            */
/*****************************************************************************/
typedef struct
{
    uint8_t set       : 1  __PACKING_ATTRIBUTE_FIELD_LEVEL__; /* 0 - get, 1 - set*/
    uint8_t reserved  : 7  __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_operation_code;


typedef struct
{
    uint8_t padding[34] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_GET_SET_ONU_CAPABILITIES_FIELDS_SFI0;

typedef struct 
{
    uint16_t fec_code              : 2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint16_t reserved1             : 6 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint16_t shortened_columns_num : 6 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint16_t reserved              : 2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ set_feature_parameters_t;


typedef struct
{
    uint16_t scheduled_sfi __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    set_feature_parameters_t set_feature_params __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t padding[30] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_GET_SET_ONU_CAPABILITIES_FIELDS_SFI1;

typedef struct
{
    hsp_operation_code operation_code __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t sfi __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    union 
    {
        HSP_DS_GET_SET_ONU_CAPABILITIES_FIELDS_SFI0 sfi_0 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
        HSP_DS_GET_SET_ONU_CAPABILITIES_FIELDS_SFI1 sfi_1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    } __PACKING_ATTRIBUTE_STRUCT_END__;
    
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_GET_SET_ONU_CAPABILITIES_PLOAM;

/*****************************************************************************/
/*                                                                           */
/* Upstream messages                                                         */
/*                                                                           */
/*****************************************************************************/

/*****************************************************************************/
/* Serial number ONU                                                         */
/*****************************************************************************/
#define RANDOM_DELAY_FIELD_SIZE  ( 4 )
#define DEFAULT_US_SN_ONU_PLOAM_SEQUENCE_NUM  ( 0x00 )

#define ACT_DBG_PLOAM                 "/data/act_dbg_ploam"
#define ACT_DBG_O                     "/data/act_dbg_o_state"
#define ACT_DBG_O17                   'A'
#define ACT_DBG_O2345689              'B'
#define ACT_DBG_PLOAM_FACT            0b0000
#define ACT_DBG_PLOAM_DEACT_O23       0b0001
#define ACT_DBG_PLOAM_DEACT_O4        0b0010
#define ACT_DBG_PLOAM_DEACT_O5PLUS    0b0011
#define ACT_DBG_PLOAM_CALIB_O23       0b0100
#define ACT_DBG_PLOAM_FROM_O7         0b0101
#define ACT_DBG_PLOAM_LODS_O23        0b0110
#define ACT_DBG_PLOAM_LODS_O4         0b0111
#define ACT_DBG_PLOAM_TOZ             0b1000
#define ACT_DBG_PLOAM_TO1             0b1001
#define ACT_DBG_PLOAM_TO2             0b1010
#define ACT_DBG_PLOAM_TO4             0b1011
#define ACT_DBG_PLOAM_TO5             0b1100
#define ACT_DBG_PLOAM_POWER           0b1101  /* also crash and reboot.  not applied to O1 */

typedef struct 
{
    uint8_t scan:           1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t channel_change: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved:       2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t debug:          4 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_activation_debug_info_t;


typedef struct
{
    uint8_t serial_number[SERIAL_NUMBER_FIELD_SIZE] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t random_delay[RANDOM_DELAY_FIELD_SIZE] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t correlation_tag[2] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint32_t current_ds_pon_id __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint32_t current_us_pon_id __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t calibration_record_status[8] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t tuning_granularity __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t step_tuning_time __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_us_nominal_line_rate us_line_rate_capability __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t attenuation __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t power_level_capabilty __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_activation_debug_info_t activation_debug_info __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_US_SERIAL_NUMBER_ONU_PLOAM;


/*****************************************************************************/
/* Registration                                                              */
/*****************************************************************************/
#define REGISTRATION_ID_FIELD_SIZE ( 36 )

typedef struct
{
    uint8_t registration_id[REGISTRATION_ID_FIELD_SIZE] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_US_REGISTRATION_PLOAM;


/*****************************************************************************/
/* Key report                                                                */
/*****************************************************************************/
#define KEY_REPROT_TYPE_NEW_KEY      0 
#define KEY_REPROT_TYPE_EXISTING_KEY 1 
#define KEY_REPROT_INDEX_FIRST_KEY   1 
#define KEY_REPROT_INDEX_SECOND_KEY  2 
#define FRAGMENT_NUMBER_MAX_VALUE    7 
#define KEY_FRAGMENT_FIELD_SIZE      32

typedef struct
{
    uint8_t type: 1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 7 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_key_report_type;

typedef struct
{
    uint8_t index: 2 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 6 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_key_report_index;

typedef struct
{
    uint8_t frag_num: 3 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved: 5 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_fragment_num;

typedef struct
{
    hsp_key_report_type report_type __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_key_report_index key_index       __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_fragment_num fragment_number __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t key_fragment[KEY_FRAGMENT_FIELD_SIZE] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_US_KEY_REPORT_PLOAM;

/*****************************************************************************/
/* Acknowledge                                                               */
/*****************************************************************************/
typedef enum
{
    __ACK_MSG_OK                            = 0,
    __ACK_MSG_NO_MESSAGE                       ,
    __ACK_MSG_BUSY                             ,
    __ACK_MSG_UNKNOWN_MESSAGE_TYPE             ,
    __ACK_MSG_PARAMETER_ERROR                  ,
    __ACK_MSG_PROCESSING_ERROR                 ,
    __ACK_MSG_UNSOLICITED_INDICATION_ERROR     ,
    __ACK_MSG_OPERATION_NOT_SUPPORTED_ERROR    ,
} ack_msg_completion_code_t;

typedef struct
{
    uint8_t completion_code __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t attenuation __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t power_levelling_capability __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint16_t busy_alloc_id __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t padding[31] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_US_ACKNOWLEDGE_PLOAM;

/*****************************************************************************/
/* Sleep request                                                             */
/*****************************************************************************/
#define SLEEP_REQUEST_AWAKE  0
#define SLEEP_REQUEST_DOZE   1
#define SLEEP_REQUEST_SLEEP  2
#define SLEEP_REQUEST_WSLEEP 3 
#define DEFAULT_US_SLEEP_REQUEST_PLOAM_SEQUENCE_NUM  0x0

typedef struct
{
    uint8_t activity_level     __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
    uint8_t padding [ 35 ] __PACKING_ATTRIBUTE_FIELD_LEVEL__ ;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_US_SLEEP_REQUEST_PLOAM;


/*****************************************************************************/
/* Tuning Response                                                           */
/*****************************************************************************/
#define operation_code_ack 0
#define operation_code_nack 1
#define operation_code_complete_u 3
#define operation_code_rollback 4

#define response_ack 0x0000
#define response_complete_u 0x0000 
#define response_nack_int_sfc 0x0001
#define response_nack_ds_albl 0x0002
#define response_nack_ds_void 0x0004
#define response_nack_ds_part 0x0008
#define response_nack_ds_tunr 0x0010
#define response_nack_ds_lnrt 0x0020
#define response_nack_ds_lncd 0x0040
#define response_nack_us_albl 0x0080
#define response_nack_us_void 0x0100
#define response_nack_us_tunr 0x0200
#define response_nack_us_clbr 0x0400
#define response_nack_us_lktp 0x0800
#define response_nack_us_lnrt 0x1000
#define response_nack_us_lncd 0x2000
#define response_rollback_com_ds 0x0001  
#define response_rollback_ds_albl 0x0002  
#define response_rollback_ds_lktp 0x0004  
#define response_rollback_us_albl 0x0008  
#define response_rollback_us_void 0x0010  
#define response_rollback_us_tunr 0x0020  
#define response_rollback_us_lktp 0x0040  
#define response_rollback_us_lnrt 0x0080  
#define response_rollback_us_lncd 0x0100  

typedef struct
{
    uint8_t operation_code __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint16_t response_code __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t vendor_id[4] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t vssn[4] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint16_t correlation_tag __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint32_t pon_id __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_assigned_us_wavelength_channel_id uwlch_id __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t calibration_record_status[8] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t tuning_granularity __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t one_step_tuning_time __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    hsp_us_nominal_line_rate us_line_rate __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t attenuation __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t power_leveling_capability __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t padding[5] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_US_TUNING_RESPONSE_PLOAM;


/*****************************************************************************/
/* Power Consumption Report message                                          */
/*****************************************************************************/
typedef struct
{
    uint8_t twdm_wavelength_channel __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t power_consumption_associated_twdm[2] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_power_consumption_per_channel;

typedef struct
{
    hsp_power_consumption_per_channel power_per_channel[8] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ hsp_power_consumptions;

typedef struct
{
    hsp_power_consumptions power_consumption __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t padding[12] __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_US_POWER_CONSUMPTION_REPORT_PLOAM;

/*****************************************************************************/
/* Get + Set Capabilities message                                            */
/*****************************************************************************/
#define ONU_CAPS_OPERATION_CODE_REPORT     0x00
#define ONU_CAPS_OPERATION_CODE_ACK        0x01
#define ONU_CAPS_OPERATION_CODE_NACK       0x02
#define ONU_CAPS_OPERATION_CODE_COMPLETED  0x03
#define ONU_CAPS_OPERATION_CODE_FAIL       0x04

#define ONU_CAPS_RESPONSE_OK                              0x0000
#define ONU_CAPS_RESPONSE_NACK_SFC_TOO_EARLY              0x0001
#define ONU_CAPS_RESPONSE_NACK_UNSUPPORTED_FEATURE        0x0002
#define ONU_CAPS_RESPONSE_NACK_BUSY                       0x0004

typedef struct
{
    uint8_t high_throughput_code :1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t high_margin_code :1 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t reserved :6 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} fec_type_codes_t;

typedef struct
{
    uint8_t operation_code __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint16_t response_code __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    fec_type_codes_t fec_codes __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t caps [32]       __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_US_GET_SET_ONU_CAPABILITIES_PLOAM;

/*****************************************************************************/
/*                                                                           */
/* Messaages unions                                                          */
/*                                                                           */
/*****************************************************************************/

/*****************************************************************************/
/* Downstream                                                                */
/*****************************************************************************/
typedef union
{
    HSP_DS_BURST_PROFILE_PLOAM             burst_profile                      __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_DS_ASSIGN_ONU_ID_PLOAM             assign_onu_id                      __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_DS_RANGING_TIME_PLOAM              ranging_time                       __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_DS_DEACTIVATE_ONU_ID_PLOAM         deactivate_onu_id                  __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_DS_DISABLE_SERIAL_NUMBER_PLOAM     disable_serial_number              __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_DS_REQUEST_REGISTRATION_PLOAM      request_registration               __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_DS_ASSIGN_ALLOC_ID_PLOAM           assign_alloc_id                    __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_DS_KEY_CONTROL_PLOAM               key_control                        __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_DS_SLEEP_ALLOW_PLOAM               sleep_allow                        __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_DS_CALIBRATION_REQUEST_PLOAM       calibration_request                __PACKING_ATTRIBUTE_FIELD_LEVEL__; 
    HSP_DS_ADJUST_TX_WAVELENGTH_PLOAM      adjust_tx_wavelength               __PACKING_ATTRIBUTE_FIELD_LEVEL__; 
    HSP_DS_TUNING_CONTROL_PLOAM            tuning_control                     __PACKING_ATTRIBUTE_FIELD_LEVEL__; 
    HSP_DS_SYSTEM_PROFILE_PLOAM            system_profile                     __PACKING_ATTRIBUTE_FIELD_LEVEL__; 
    HSP_DS_CHANNEL_PROFILE_PLOAM           channel_profile                    __PACKING_ATTRIBUTE_FIELD_LEVEL__; 
    HSP_DS_PROTECTION_CONTROL_PLOAM        protection_control                 __PACKING_ATTRIBUTE_FIELD_LEVEL__; 
    HSP_DS_CHANGE_POWER_LEVEL_PLOAM        change_power_level                 __PACKING_ATTRIBUTE_FIELD_LEVEL__; 
    HSP_DS_POWER_CONSUMPTION_INQUIRE_PLOAM power_consumption                  __PACKING_ATTRIBUTE_FIELD_LEVEL__; 
    HSP_DS_REBOOT_PLOAM                    reboot                             __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_DS_BONDED_CHANNEL_STATUS_PLOAM     bonded_channel                     __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_DS_GET_SET_ONU_CAPABILITIES_PLOAM  gset_caps                          __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t                                unknown_message[PLOAM_DATA_SIZE]   __PACKING_ATTRIBUTE_FIELD_LEVEL__; 
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_DS_MESSAGE;

typedef struct
{
    uint16_t                               onu_id                             __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t                                message_id                         __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t                                sequence_number                    __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_DS_MESSAGE                         message                            __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t                                mic[PLOAM_MIC_SIZE]                __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ __attribute__((aligned(8))) HSP_DS_PLOAM; 


/*****************************************************************************/
/* Upstream                                                                  */
/*****************************************************************************/
typedef union
{
    HSP_US_SERIAL_NUMBER_ONU_PLOAM        serial_number_onu                  __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_US_REGISTRATION_PLOAM             registration                       __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_US_KEY_REPORT_PLOAM               key_report                         __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_US_ACKNOWLEDGE_PLOAM              acknowledge                        __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_US_SLEEP_REQUEST_PLOAM            sleep_request                      __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_US_TUNING_RESPONSE_PLOAM          tuning_response                    __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_US_POWER_CONSUMPTION_REPORT_PLOAM power_consumption_report           __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_US_BONDED_CHANNEL_STATUS_PLOAM    bonded_channel_response            __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_US_GET_SET_ONU_CAPABILITIES_PLOAM gset_caps_response                 __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t                               unknown_message[PLOAM_DATA_SIZE]   __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_US_MESSAGE;

typedef struct
{
    uint16_t                              onu_id                             __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t                               message_id                         __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t                               sequence_number                    __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    HSP_US_MESSAGE                        message                            __PACKING_ATTRIBUTE_FIELD_LEVEL__;
    uint8_t                               mic[PLOAM_MIC_SIZE]                __PACKING_ATTRIBUTE_FIELD_LEVEL__;
} __PACKING_ATTRIBUTE_STRUCT_END__ __attribute__((aligned(8))) HSP_US_PLOAM;


/*****************************************************************************/
/* Combined                                                                  */
/*****************************************************************************/
typedef union
{
    HSP_DS_PLOAM downstream;
    HSP_US_PLOAM upstream;
} __PACKING_ATTRIBUTE_STRUCT_END__ HSP_PLOAM;

#ifdef __cplusplus
}
#endif

#endif /* !__HSP_PLOAM_H_INCLUDED__ */
