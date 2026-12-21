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
#ifndef __HSP_GENERAL_H__
#define __HSP_GENERAL_H__


#ifdef __cplusplus
extern "C"
{
#endif

#define BITS_PER_NIBBLE  ( 4 )
#define BYTES_PER_WORD   ( 4 )
#define BITS_PER_WORD    ( 32 )


/****************************************************************************/
/**                                                                        **/
/** Include files                                                          **/
/**                                                                        **/
/****************************************************************************/

/******************************************************************************/
/* This type defines the general error codes returned by the various ONUXG    */
/* functions                                                                  */
/******************************************************************************/
#ifndef HSP_RETURNED_STATUS_DEFINED
#define HSP_RETURNED_STATUS_DEFINED


  typedef uint32_t  HSP_ERROR ;

/* No errors or faults */
#define HSP_NO_ERROR                                       ( ( HSP_ERROR ) 0 )
/* Rx Module is not disabled */                                                              
#define HSP_ERROR_RX_NOT_DISABLED                          ( ( HSP_ERROR ) 1 )
/* Illegal XGEM Frame size */                                                   
#define HSP_ERROR_ILLEGAL_XGEM_FRAME_SIZE                  ( ( HSP_ERROR ) 2 )
/* ONU is not disabled */                                                   
#define HSP_ERROR_ONU_NOT_DISABLED                         ( ( HSP_ERROR ) 3 )
/* Illegal Alloc id index */                                                   
#define HSP_ERROR_ILLEGAL_ALLOC_ID_INDEX                   ( ( HSP_ERROR ) 4 )
/* xgem_flow_not_disabled */                                                   
#define HSP_ERROR_XGEM_FLOW_NOT_DISABLED                   ( ( HSP_ERROR ) 5 )
/* xgem_flow_id_out_of_range */                                             
#define HSP_ERROR_XGEM_FLOW_ID_OUT_OF_RANGE                ( ( HSP_ERROR ) 6 )
/* encryption_key_num_out_of_range */                                         
#define HSP_ERROR_ENCRYPTION_KEY_NUM_OUT_OF_RANGE          ( ( HSP_ERROR ) 7 )
/* encryption_key_type_out_of_range */                                         
#define HSP_ERROR_ENCRYPTION_KEY_ONU_TYPE_OUT_OF_RANGE     ( ( HSP_ERROR ) 8 )
/* encryption_key_still_valid */                                         
#define HSP_ERROR_ENCRYPTION_KEY_STILL_VALID               ( ( HSP_ERROR ) 9 )
/* onu_id_index_out_of_range */                                         
#define HSP_ERROR_ONU_ID_INDEX_OUT_OF_RANGE                ( ( HSP_ERROR ) 10 )
/* TCONT id_out_of_range */                                             
#define HSP_ERROR_TCONT_ID_OUT_OF_RANGE                    ( ( HSP_ERROR ) 11 )
/* bw_recorder_not_disabled */                                                   
#define HSP_ERROR_BW_RECORDER_NOT_DISABLED                 ( ( HSP_ERROR ) 12 )
/* TCONT has no counter associated */                        
#define HSP_ERROR_TCONT_HAS_NO_COUNTER_ASSOCIATED          ( ( HSP_ERROR ) 13 )
/* Illegal_data_setup_pattern_len  */                        
#define HSP_ERROR_ILLEGAL_DATA_SETUP_PATTERN_LEN           ( ( HSP_ERROR ) 14 )
/* Illegal_data_hold_pattern_len  */                         
#define HSP_ERROR_ILLEGAL_DATA_HOLD_PATTERN_LEN            ( ( HSP_ERROR ) 15 )
/* Illegal_queue id  */                                      
#define HSP_ERROR_ILLEGAL_QUEUE_ID                         ( ( HSP_ERROR ) 16 )
/* onu_id out_of_range */                                         
#define HSP_ERROR_ONU_ID_OUT_OF_RANGE                      ( ( HSP_ERROR ) 17 )
/* ploam_type out_of_range */                                         
#define HSP_ERROR_PLOAM_TYPE_OUT_OF_RANGE                  ( ( HSP_ERROR ) 18 )
/* tx_fifo_group_index out_of_range */                                         
#define HSP_ERROR_TX_FIFO_GROUP_INDEX_OUT_OF_RANGE         ( ( HSP_ERROR ) 19 )
/* tx_fifo_queue_index out_of_range */                                         
#define HSP_ERROR_TX_FIFO_QUEUE_INDEX_OUT_OF_RANGE         ( ( HSP_ERROR ) 20 )
/* queue_size_is_out_of_range */                                         
#define HSP_ERROR_QUEUE_SIZE_IS_OUT_OF_RANGE               ( ( HSP_ERROR ) 21 )
/* queue_base_address_is_not_aligned */                                         
#define HSP_ERROR_QUEUE_BASE_ADDRESS_IS_NOT_ALIGNED        ( ( HSP_ERROR ) 22 )
/* queue size_is_not_aligned */                                         
#define HSP_ERROR_QUEUE_SIZE_IS_NOT_ALIGNED                ( ( HSP_ERROR ) 23 )
/* total_queues_size_is_out_of_range */                                         
#define HSP_ERROR_TOTAL_QUEUES_SIZE_IS_OUT_OF_RANGE        ( ( HSP_ERROR ) 24 )
/* Tx Module is not disabled */                                                              
#define HSP_ERROR_TX_NOT_DISABLED                          ( ( HSP_ERROR ) 25 )
/* burst_profile_id_is_out_of_range */                                                              
#define HSP_ERROR_BURST_PROFILE_ID_IS_OUT_OF_RANGE         ( ( HSP_ERROR ) 26 )
/* bw_record_index  is_out_of_range */                                                              
#define HSP_ERROR_BW_RECORD_INDEX_IS_OUT_OF_RANGE          ( ( HSP_ERROR ) 27 )
/* The unit ID is not defined */                             
#define HSP_ERROR_UNKNOWN_UNIT_ID                          ( ( HSP_ERROR ) 28 )
/* the GPIO ID is out of range */                            
#define HSP_ERROR_GPIO_ID_OUT_OF_RANGE                     ( ( HSP_ERROR ) 29 )
/* the GPIO value is out of range */                         
#define HSP_ERROR_GPIO_VALUE_OUT_OF_RANGE                  ( ( HSP_ERROR ) 30 )
/* the ethernet interface type is unknown */                 
#define HSP_ERROR_UNKNOWN_ETHER_INTERFACE_TYPE             ( ( HSP_ERROR ) 31 )
/* the PON serdes type is unknown */                         
#define HSP_ERROR_UNKNOWN_PON_SERDES_TYPE                  ( ( HSP_ERROR ) 32 )
/* unknown_intterupt_register */                             
#define HSP_ERROR_UNKNOWN_INTERRUPT_REGISTER               ( ( HSP_ERROR ) 33 )
/* interrupt_register_is_read_only */                        
#define HSP_ERROR_INTERRUPT_REGISTER_IS_READ_ONLY          ( ( HSP_ERROR ) 34 )
/* clear_register_is_not_allowed */                          
#define HSP_ERROR_CLEAR_REGISTER_IS_NOT_ALLOWED            ( ( HSP_ERROR ) 35 )
/* the pointer passed is null */                             
#define HSP_ERROR_NULL_POINTER                             ( ( HSP_ERROR ) 36 )
/* the flow id is out of range */                            
#define HSP_ERROR_FLOW_ID_OUT_OF_RANGE                     ( ( HSP_ERROR ) 37 )
/* Write MDIO fail */
#define HSP_ERROR_WRITE_MDIO_FAIL                          ( ( HSP_ERROR ) 38 )
/* Read MDIO fail */                                         
#define HSP_ERROR_READ_MDIO_FAIL                           ( ( HSP_ERROR ) 39 )
/* Ranging_word_delay_is_out_of_range*/                      
#define HSP_ERROR_TX_RANGING_WORD_DELAY_IS_OUT_OF_RANGE    ( ( HSP_ERROR ) 40 )
/* Ranging_framw_delay_is_out_of_range*/                                         
#define HSP_ERROR_TX_RANGING_FRAME_DELAY_IS_OUT_OF_RANGE   ( ( HSP_ERROR ) 41 )
/* Ranging_bit_delay_is_out_of_range*/                                           
#define HSP_ERROR_TX_RANGING_BIT_DELAY_IS_OUT_OF_RANGE     ( ( HSP_ERROR ) 42 )
/* TX_timeline_offset_is_out_of_range*/                                          
#define HSP_ERROR_TX_TIMELINE_OFFSET_IS_OUT_OF_RANGE       ( ( HSP_ERROR ) 43 )
/* TX_preamble_length is_out_of_range*/                                          
#define HSP_ERROR_TX_PREAMBLE_LEN_IS_OUT_OF_RANGE          ( ( HSP_ERROR ) 44 )
/* TX_preamble_total length is_out_of_range*/                                    
#define HSP_ERROR_TX_PREAMBLE_TOTLA_LEN_IS_OUT_OF_RANGE    ( ( HSP_ERROR ) 45 )
/* TX_preamble_repeat is_out_of_range*/                                          
#define HSP_ERROR_TX_PREAMBLE_REPEAT_IS_OUT_OF_RANGE       ( ( HSP_ERROR ) 46 )
/* TX_Delimiter_length is_out_of_range*/                                         
#define HSP_ERROR_TX_DELIMITER_LEN_IS_OUT_OF_RANGE         ( ( HSP_ERROR ) 47 )
/* error originate by  the OS */                                                
#define HSP_ERROR_OS_ERROR                                 ( ( HSP_ERROR ) 48 )
/* MIC ERROR */                                         
#define HSP_ERROR_MIC_ERROR                                ( ( HSP_ERROR ) 49 )
/* ILLEGEL_PACKET_SIZE */                                         
#define HSP_ERROR_ILLEGEL_PACKET_SIZE                      ( ( HSP_ERROR ) 50 )
/* Decryption error */                                         
#define HSP_ERROR_DECRYPTION_ERROR                         ( ( HSP_ERROR ) 51 )
/* TX_PLOAM_BUFFER_IS_FULL */                                         
#define HSP_ERROR_TX_PLOAM_BUFFER_IS_FULL                  ( ( HSP_ERROR ) 52 )
/* TCONT_IS_ALREADY_CONFIGURED */                                         
#define HSP_ERROR_TCONT_IS_ALREADY_CONFIGURED              ( ( HSP_ERROR ) 53 )
/* ALLOC_ID_IS_ALREADY_CONFIGURED */                                         
#define HSP_ERROR_ALLOC_ID_IS_ALREADY_CONFIGURED           ( ( HSP_ERROR ) 54 )
/* XGEM_FLOW_ID_IS_ALREADY_CONFIGURED */                                         
#define HSP_ERROR_XGEM_FLOW_ID_IS_ALREADY_CONFIGURED       ( ( HSP_ERROR ) 55 )
/* XGEM_PORT_IS_ALREADY_CONFIGURED */                                         
#define HSP_ERROR_XGEM_PORT_ID_IS_ALREADY_CONFIGURED       ( ( HSP_ERROR ) 56 )
/* ALLOC_ALREADY_ASSIGN_TO_ANOTHER_TCONT */                                         
#define HSP_ERROR_ALLOC_ALREADY_ASSIGN_TO_ANOTHER_TCONT    ( ( HSP_ERROR ) 57 )
/* INVALID_STATE */                                                              
#define HSP_ERROR_INVALID_STATE                            ( ( HSP_ERROR ) 58 )
/* TCONT_TABLE_IS_FULL */                                                        
#define HSP_ERROR_TX_TCONT_TABLE_IS_FULL                   ( ( HSP_ERROR ) 59 )
/* alloc_id_out_of_range */                                             
#define HSP_ERROR_ALLOC_ID_OUT_OF_RANGE                    ( ( HSP_ERROR ) 60 )
/* XGEM_PORT_ID_out_of_range */                                             
#define HSP_ERROR_XGEM_PORT_ID_OUT_OF_RANGE                ( ( HSP_ERROR ) 61 )
/* FLOW_ID_IS_NOT_CONFIGURED */                                             
#define HSP_ERROR_FLOW_ID_IS_NOT_CONFIGURED                ( ( HSP_ERROR ) 62 )
/* TCONT_ID_IS_NOT_CONFIGURED */                                             
#define HSP_ERROR_TCONT_ID_IS_NOT_CONFIGURED               ( ( HSP_ERROR ) 63 )


/* the software is not initialized */
#define HSP_ERROR_SOFTWARE_NOT_INITIALIZED                 ( ( HSP_ERROR ) 100 )
/* the software was already initialized */
#define HSP_ERROR_SOFTWARE_ALREADY_INITIALIZED             ( ( HSP_ERROR ) 101 )
/* the device was already initialized */
#define HSP_ERROR_DEVICE_ALREAD_INITIALIZED                ( ( HSP_ERROR ) 102 )
/* the device version is not for ONU */
#define HSP_ERROR_DEVICE_VERSION_IS_NOT_ONU                ( ( HSP_ERROR ) 103 )
/* the PLL250 is not locked */
#define HSP_ERROR_DEVICE_PLL_250_NOT_LOCKED                ( ( HSP_ERROR ) 104 )
/* the PLL78 is not locked */
#define HSP_ERROR_DEVICE_PLL_78_NOT_LOCKED                 ( ( HSP_ERROR ) 105 )
/* the Link is not initialized */
#define HSP_ERROR_LINK_NOT_INITIALIZED                     ( ( HSP_ERROR ) 106 )
/* the Link is already active */
#define HSP_ERROR_LINK_IS_ALREADY_ACTIVE                   ( ( HSP_ERROR ) 107 )
/* the Link is not inactive */
#define HSP_ERROR_LINK_IS_NOT_INACTIVE                     ( ( HSP_ERROR ) 108 )
/* the Link is not active */
#define HSP_ERROR_LINK_IS_NOT_ACTIVE                       ( ( HSP_ERROR ) 109 )
/* led_index_is_illegal */
#define HSP_ERROR_LED_INDEX_IS_ILLEGAL                     ( ( HSP_ERROR ) 110 )


/* TM US TCONT descriptor is out of range */                      
#define HSP_ERROR_TM_US_TCONT_DES_IS_OUT_OF_RANGE          ( ( HSP_ERROR ) 200 )
/* TM US TCONT queue is out of range */                         
#define HSP_ERROR_TM_US_QUEUE_DES_IS_OUT_OF_RANGE          ( ( HSP_ERROR ) 201 )
/* TM US TCONT buffer descriptor is out of range */                          
#define HSP_ERROR_TM_US_BD_IS_OUT_OF_RANGE                 ( ( HSP_ERROR ) 202 )
/* the tm ds egress queue is out of range */                 
#define HSP_ERROR_TM_DS_EGRESS_Q_IDX_OUT_OF_RANGE          ( ( HSP_ERROR ) 203 )
/* the tm us buffer pointer is out of range */               
#define HSP_ERROR_TM_US_DBUF_BUFFER_IS_OUT_OF_RANGE        ( ( HSP_ERROR ) 204 )
/* the tm us dbuff word pointer is out of range */           
#define HSP_ERROR_TM_US_DBUF_WORD_IS_OUT_OF_RANGE          ( ( HSP_ERROR ) 205 )
/* the tm us lookup table pointer is out of range */         
#define HSP_ERROR_TM_US_LOOKUP_TABLE_ID_IS_OUT_OF_RANGE    ( ( HSP_ERROR ) 206 )
/* the tm DS queue can only be read by the HW */             
#define HSP_ERROR_TM_DS_QUEUE_READ_NOT_ALLOWED             ( ( HSP_ERROR ) 207 )
/* the tm DS queue is empty*/                                
#define HSP_ERROR_TM_DS_QUEUE_IS_EMPTY                     ( ( HSP_ERROR ) 208 )
/* There are no free DB in the TM US*/                       
#define HSP_ERROR_TM_US_NO_FREE_BD                         ( ( HSP_ERROR ) 209 )
/* the CPU should not write to this queue */                                         
#define HSP_ERROR_TM_US_QUEUE_WRITE_NOT_ALLOWED            ( ( HSP_ERROR ) 210 )
/* TM DS queue write not allowed */                                         
#define HSP_ERROR_TM_US_TCONT_IS_NOT_DISABLED              ( ( HSP_ERROR ) 211 )
/* TM congestion assert threshold is_out_of_range*/          
#define HSP_ERROR_TM_CONGESTION_ASSERT_TH_IS_OUT_OF_RANGE  ( ( HSP_ERROR ) 212 )
/* TM congestion negate threshold is_out_of_range*/          
#define HSP_ERROR_TM_CONGESTION_NEGATE_TH_IS_OUT_OF_RANGE  ( ( HSP_ERROR ) 213 )
/* TM DS queue is too full */                                         
#define HSP_ERROR_TM_DS_QUEUE_NOT_ENOUGH_FREE_SPACE        ( ( HSP_ERROR ) 214 )
/* TM DS queue write not allowed */                                         
#define HSP_ERROR_TM_DS_QUEUE_WRITE_NOT_ALLOWED            ( ( HSP_ERROR ) 215 )
/* TM US command register is not ready */                                         
#define HSP_ERROR_TM_US_COMMAND_REGISTER_NOT_READY         ( ( HSP_ERROR ) 216 )
/* tm_flow_is_already_configured */                                         
#define HSP_ERROR_TM_FLOW_IS_ALREADY_CONFIGURED            ( ( HSP_ERROR ) 217 )
/* tm_flow_is_not_configured*/                                         
#define HSP_ERROR_TM_FLOW_IS_NOT_CONFIGURED                ( ( HSP_ERROR ) 218 )
/* burst_profile_for_another_line_rate */                                                              
#define HSP_ERROR_INCOMPATIBLE_BURST_PROFILE               ( ( HSP_ERROR ) 219 )


#endif

/******************************************************************************/
/* ONU id value type.                                                   */
/******************************************************************************/
// #ifndef HSP_UNICAST_ONU_ID_DEFINED
// #define HSP_UNICAST_ONU_ID_DEFINED

typedef uint32_t HSP_ONU_ID ;

///////////////////////////////////y0el:Not in use, hence TBR, consult with Akiva
// #define HSP_UNICAST_ONU_ID_LOW          ( ( HSP_ONU_ID ) 0 )
// #define HSP_UNICAST_ONU_ID_HIGH         ( ( HSP_ONU_ID ) 1022 )
// #define HSP_UNICAST_HSP_ONU_ID_IN_RANGE(v) ( (v) >=HSP_UNICAST_ONU_ID_LOW && (v) <=HSP_UNICAST_ONU_ID_HIGH )

// #define HSP_ONU_ID_LOW          ( ( HSP_ONU_ID ) 0 )
// #define HSP_ONU_ID_HIGH         ( ( HSP_ONU_ID ) 1023 ) 
// #define HSP_HSP_ONU_ID_IN_RANGE(v) ( (v) >= HSP_ONU_ID_LOW && (v) <= HSP_ONU_ID_HIGH )

// #endif




/******************************************************************************/
/* PLOAM buffer index.                                                                 */
/******************************************************************************/
#ifndef HSP_PLOAM_TYPE_DEFINED
#define HSP_PLOAM_TYPE_DEFINED

typedef uint32_t HSP_PLOAM_TYPE ;

/* PLOAM_TYPE_NORMAL  */
#define HSP_PLOAM_TYPE_NORMAL         ( ( HSP_PLOAM_TYPE ) 0 )
/* PLOAM_TYPE_REGISTRATION  */
#define HSP_PLOAM_TYPE_REGISTRATION   ( ( HSP_PLOAM_TYPE ) 1 )
/* PLOAM_TYPE_IDLE     */
#define HSP_PLOAM_TYPE_IDLE_OR_SN     ( ( HSP_PLOAM_TYPE ) 2 )

#define HSP_PLOAM_TYPE_LOW    ( HSP_PLOAM_TYPE_NORMAL )
#define HSP_PLOAM_TYPE_HIGH   ( HSP_PLOAM_TYPE_IDLE_OR_SN )

#define HSP_PLOAM_TYPE_IN_RANGE(v) ( (ASSERT_UNSIGNED(v)) <= HSP_PLOAM_TYPE_HIGH )

#endif /* HSP_PLOAM_TYPE_DEFINED */




/******************************************************************************/
/* TX fifo queue index.                                                                 */
/******************************************************************************/
#ifndef HSP_TX_FIFO_QUEUE_INDEX_DEFINED
#define HSP_TX_FIFO_QUEUE_INDEX_DEFINED

typedef uint32_t HSP_TX_FIFO_QUEUE_INDEX ;

/* TX_FIFO_QUEUE_INDEX 0  */
#define HSP_TX_FIFO_QUEUE_INDEX_0   ( ( HSP_TX_FIFO_QUEUE_INDEX ) 0 )
/* TX_FIFO_QUEUE_INDEX 1  */
#define HSP_TX_FIFO_QUEUE_INDEX_1   ( ( HSP_TX_FIFO_QUEUE_INDEX ) 1 )
/* TX_FIFO_QUEUE_INDEX 2  */
#define HSP_TX_FIFO_QUEUE_INDEX_2   ( ( HSP_TX_FIFO_QUEUE_INDEX ) 2 )
/* TX_FIFO_QUEUE_INDEX 3  */
#define HSP_TX_FIFO_QUEUE_INDEX_3   ( ( HSP_TX_FIFO_QUEUE_INDEX ) 3 )
/* TX_FIFO_QUEUE_INDEX 4  */
#define HSP_TX_FIFO_QUEUE_INDEX_4   ( ( HSP_TX_FIFO_QUEUE_INDEX ) 4 )
/* TX_FIFO_QUEUE_INDEX 5  */
#define HSP_TX_FIFO_QUEUE_INDEX_5   ( ( HSP_TX_FIFO_QUEUE_INDEX ) 5 )
/* TX_FIFO_QUEUE_INDEX 6  */
#define HSP_TX_FIFO_QUEUE_INDEX_6   ( ( HSP_TX_FIFO_QUEUE_INDEX ) 6 )
/* TX_FIFO_QUEUE_INDEX 7  */
#define HSP_TX_FIFO_QUEUE_INDEX_7   ( ( HSP_TX_FIFO_QUEUE_INDEX ) 7 )


#define HSP_TX_FIFO_QUEUE_INDEX_LOW          ( HSP_TX_FIFO_QUEUE_INDEX_0 )
#define HSP_TX_FIFO_QUEUE_INDEX_HIGH         ( HSP_TX_FIFO_QUEUE_INDEX_7 )

#define HSP_TX_FIFO_QUEUE_INDEX_IN_RANGE(v) ( (v) >= HSP_TX_FIFO_QUEUE_INDEX_LOW && (v) <= HSP_TX_FIFO_QUEUE_INDEX_HIGH )

#endif /* HSP_TX_FIFO_QUEUE_INDEX_DEFINED */


/******************************************************************************/
/* DBR source.                                                                 */
/******************************************************************************/
#ifndef HSP_DBR_SRC_DEFINED
#define HSP_DBR_SRC_DEFINED

typedef uint32_t HSP_DBR_SRC ;

/* DBR_SRC_HW   */
#define HSP_DBR_SRC_HW   ( ( HSP_DBR_SRC ) 0 )
/* ODBR_SRC_SW   */
#define HSP_DBR_SRC_SW   ( ( HSP_DBR_SRC ) 1 )

#define HSP_DBR_SRC_LOW     ( HSP_DBR_SRC_HW )
#define HSP_DBR_SRC_HIGH    ( HSP_DBR_SRC_SW )

#define HSP_DBR_SRC_IN_RANGE(v) ( (v) >= HSP_DBR_SRC_LOW && (v) <= HSP_DBR_SRC_HIGH )

#endif /* HSP_DBR_SRC_DEFINED */

/******************************************************************************/
/* This type defines the MIC key structure                                    */
/******************************************************************************/

#define HSP_KEY_PARAMS     ( 4 )

/* Index 0 is for the LSB key bytes */
/* Index 3 is for the MSB key bytes */
typedef struct
{
    uint32_t key [ HSP_KEY_PARAMS ] ;
} HSP_KEY ;

/******************************************************************************/
/* This type defines the MIC accelerator key types                            */
/******************************************************************************/

typedef enum
{
    TM_MIC_OMCI_IK,      
    TM_MIC_K1,              
    TM_MIC_K2              

} HSP_TM_MIC_KEY_TYPE ;

/******************************************************************************/
/* Encryption key number .                                                           */
/******************************************************************************/
#ifndef HSP_ENCRYP_DATA_KEY_NUM_DEFINED
#define HSP_ENCRYP_DATA_KEY_NUM_DEFINED

typedef uint32_t HSP_ENCRYP_DATA_KEY_NUM ;

#define HSP_ENCRYP_DATA_KEY_NUM_KEY_1_UNICAST_ONU_1   ( ( HSP_ENCRYP_DATA_KEY_NUM ) 0 )
#define HSP_ENCRYP_DATA_KEY_NUM_KEY_2_UNICAST_ONU_1   ( ( HSP_ENCRYP_DATA_KEY_NUM ) 1 )
#define HSP_ENCRYP_DATA_KEY_NUM_KEY_1_UNICAST_ONU_2   ( ( HSP_ENCRYP_DATA_KEY_NUM ) 2 )
#define HSP_ENCRYP_DATA_KEY_NUM_KEY_2_UNICAST_ONU_2   ( ( HSP_ENCRYP_DATA_KEY_NUM ) 3 )
#define HSP_ENCRYP_DATA_KEY_NUM_KEY_1_MULTICAST       ( ( HSP_ENCRYP_DATA_KEY_NUM ) 0 )
#define HSP_ENCRYP_DATA_KEY_NUM_KEY_2_MULTICAST       ( ( HSP_ENCRYP_DATA_KEY_NUM ) 1 )

#define HSP_ENCRYP_DATA_KEY_NUM_LOW             ( HSP_ENCRYP_DATA_KEY_NUM_KEY_1_UNICAST_ONU_1 )
#define HSP_ENCRYP_DATA_KEY_NUM_HIGH            ( HSP_ENCRYP_DATA_KEY_NUM_KEY_2_MULTICAST )
#define HSP_ENCRYP_DATA_KEY_NUM_IN_RANGE(v)    ( (v) >= HSP_ENCRYP_DATA_KEY_NUM_LOW && (v) <= HSP_ENCRYP_DATA_KEY_NUM_HIGH )    


#define HSP_UNICAST_ENCRYPTION_KEY_NUM_LOW             ( HSP_ENCRYP_DATA_KEY_NUM_KEY_1_UNICAST_ONU_1 )
#define HSP_UNICAAT_ENCRYPTION_KEY_NUM_HIGH            ( HSP_ENCRYP_DATA_KEY_NUM_KEY_2_UNICAST_ONU_2 )
#define HSP_UNICAST_ENCRYPTION_KEY_NUM_IN_RANGE(v)    ( (v) >=HSP_UNICAST_ENCRYPTION_KEY_NUM_LOW && (v) <= HSP_UNICAAT_ENCRYPTION_KEY_NUM_HIGH )    


/** encryption key type. */
typedef enum
{
    HSP_ENCRYPTION_KEY_TYPE__BEGIN = 0,
    HSP_ENCRYPTION_KEY_TYPE_AES_128 = 0, /**< aes_128. */
    HSP_ENCRYPTION_KEY_TYPE_AES_256 = 1, /**< aes_256. */
    HSP_ENCRYPTION_KEY_TYPE_SM4 = 2, /**< sm4. */
    HSP_ENCRYPTION_KEY_TYPE_CAMELLIA_128 = 3, /**< camellia_128. */
    HSP_ENCRYPTION_KEY_TYPE_CAMELLIA_256 = 4, /**< camellia_256. */
    HSP_ENCRYPTION_KEY_TYPE__NUM_OF, /**< Constant to use for sizing arrays - note that enum may have holes. */
} hsp_encryption_key_type;

#endif

/******************************************************************************/
/*  PLOAM key load status                                     */
/******************************************************************************/
#ifndef HSP_PLOAM_KEY_LOAD_STATUS_DEFINED
#define HSP_PLOAM_KEY_LOAD_STATUS_DEFINED

typedef uint32_t HSP_PLOAM_KEY_LOAD_STATUS ;

#define HSP_PLOAM_KEY_LOAD_STATUS_LOADED         ( ( HSP_PLOAM_KEY_LOAD_STATUS ) 0 )
#define HSP_PLOAM_KEY_LOAD_STATUS_NEED_TO_LOAD   ( ( HSP_PLOAM_KEY_LOAD_STATUS ) 1 )

#endif /* HSP_PLOAM_KEY_LOAD_STATUS_DEFINED */



/******************************************************************************/
/* This type defines the T-CONT queue                                         */
/******************************************************************************/
#ifndef HSP_TCONT_QUEUE_ID_DEFINED
#define HSP_TCONT_QUEUE_ID_DEFINED

typedef uint32_t HSP_TCONT_QUEUE_ID ;

#define HSP_TCONT_QUEUE_ID_LOW               ( ( HSP_TCONT_QUEUE_ID ) 0 )
#define HSP_TCONT_QUEUE_ID_HIGH              ( ( HSP_TCONT_QUEUE_ID ) 7 )

#define HSP_TCONT_QUEUE_ID_IN_RANGE(v)       ( (v) >= HSP_TCONT_QUEUE_ID_LOW && (v) <= HSP_TCONT_QUEUE_ID_HIGH )

#endif /* HSP_TCONT_QUEUE_ID_DEFINED */






/******************************************************************************/
/* BW recording mode                                                          */
/******************************************************************************/
#ifndef HSP_BW_RECORD_MODE_DEFINED
#define HSP_BW_RECORD_MODE_DEFINED

typedef uint32_t HSP_BW_RECORD_MODE;

#define HSP_BW_RECORD_MODE_ALL             ((HSP_BW_RECORD_MODE) 0)
#define HSP_BW_RECORD_MODE_SINGLE_SPECIFIC ((HSP_BW_RECORD_MODE) 2)

#define HSP_BW_RECORD_MODE_IN_RANGE(v) (v == HSP_BW_RECORD_MODE_ALL || v == HSP_BW_RECORD_MODE_SINGLE_SPECIFIC)

#endif


/******************************************************************************/
/* BW record index .                                                           */
/******************************************************************************/
#ifndef HSP_BW_RECORD_INDEX_DEFINED
#define HSP_BW_RECORD_INDEX_DEFINED

typedef uint32_t HSP_BW_RECORD_INDEX ;

#define HSP_BW_RECORD_INDEX_LOW               ( ( HSP_BW_RECORD_INDEX ) 0 )
#define HSP_BW_RECORD_INDEX_HIGH              ( ( HSP_BW_RECORD_INDEX ) 511 )

#define HSP_BW_RECORD_INDEX_IN_RANGE(v)       ( (v) >= HSP_BW_RECORD_INDEX_LOW && (v) <= HSP_BW_RECORD_INDEX_HIGH )

#endif/* HSP_BW_RECORD_INDEX_DEFINED */

/******************************************************************************/
/* DV setup pattern source                                                    */
/******************************************************************************/
#ifndef HSP_DV_SETUP_PATTERN_SRC_DEFINED
#define HSP_DV_SETUP_PATTERN_SRC_DEFINED

typedef uint32_t HSP_DV_SETUP_PATTERN_SRC ;

#define HSP_DV_SETUP_PATTERN_SRC_DV_CONIF          ( ( HSP_DV_SETUP_PATTERN_SRC ) 0 )
#define HSP_DV_SETUP_PATTERN_SRC_DV_SETUP_PAT_REG  ( ( HSP_DV_SETUP_PATTERN_SRC ) 1 )

#endif/* HSP_DV_SETUP_PATTERN_SRC_DEFINED */

/******************************************************************************/
/* DV hold pattern source                                                    */
/******************************************************************************/
#ifndef HSP_DV_HOLD_PATTERN_SRC_DEFINED
#define HSP_DV_HOLD_PATTERN_SRC_DEFINED

typedef uint32_t HSP_DV_HOLD_PATTERN_SRC ;

#define HSP_DV_HOLD_PATTERN_SRC_DV_CONIF         ( ( HSP_DV_HOLD_PATTERN_SRC ) 0 )
#define HSP_DV_HOLD_PATTERN_SRC_DV_HOLD_PAT_REG  ( ( HSP_DV_HOLD_PATTERN_SRC ) 1 )

#endif/* HSP_DV_HOLD_PATTERN_SRC_DEFINED */


/******************************************************************************/
/* Data pattern type                                                          */
/******************************************************************************/
#ifndef HSP_DATA_PATTERN_TYPE_DEFINED
#define HSP_DATA_PATTERN_TYPE_DEFINED

typedef uint32_t HSP_DATA_PATTERN_TYPE ;

#define HSP_DATA_PATTERN_TYPE_DATA_PATTERN_REG    ( ( HSP_DATA_PATTERN_TYPE ) 0 )
#define HSP_DATA_PATTERN_TYPE_PRBS_GENERATOR      ( ( HSP_DATA_PATTERN_TYPE ) 1 )

#endif/* HSP_DATA_PATTERN_TYPE_DEFINED */

/******************************************************************************/
/* Default stack size                                                         */
/******************************************************************************/
#define DEFAULT_STACK_SIZE                        ( 0x4000 )
#define HSP_XGPON_FRAME_LEN_OFFSET                ( 24 )
#define HSP_XGPON_FRAME_LEN_BLOCK                 ( 248 )
#define HSP_MAX_ALLOC_AT_ENABLE1_REGISTER         ( 32 )
#define HSP_MAX_NUM_OF_RANGING_ALLOC_IDS          ( 4 )
#define HSP_NUM_OF_TCONT_AT_ALLOC_INDEX_ARRAY     ( 4 )
#define HSP_NUM_OF_CONFIGURABLE_COUNTERS          ( 4 )
#define HSP_NUM_OF_TCONT_WITH_PREDIFEIND_COUNTERS ( 8 )
#define HSP_NUM_OF_WORDS_AT_ENCRYPTION_KEY        ( 4 )
#define HSP_PLOAM_LEN_FOR_MIC_CALACULATION        ( 41 ) /* PLOAM len for mic calculation */
#define HSP_PLOAM_LEN_IN_BYTES_NO_MIC             ( 40 ) /* PLOAM len in bytes w/o MIC */
#define HSP_PLOAM_LEN_IN_BYTES_WITH_MIC           ( 48 ) /* PLOAM len in bytes including MIC */
#define HSP_PLOAM_LEN_IN_BYTES_WITH_SPC_AND_MIC   ( 56 ) /* PLOAM len in bytes including SPC and MIC */
#define HSP_MAX_CPU_PACKET_SIZE                   ( 2048 )


#define OMCI_MIC_SIZE                               ( 4 )
#define OMCI_MAX_SIZE_WITH_NO_MIC                   ( HSP_MAX_CPU_PACKET_SIZE - OMCI_MIC_SIZE )
#define OMCI_MIN_SIZE_WITH_NO_MIC                   ( BL_MIN_OMCI_PACKET_SIZE_WITHOUT_MIC )
#define HSP_OMCI_DIR_DS                           1
#define HSP_OMCI_DIR_US                           2


#define HSP_DEFAULT_PLOAM_KEY_WORD_1               ( 0x55555555 )
#define HSP_DEFAULT_PLOAM_KEY_WORD_2               ( 0x55555555 )
#define HSP_DEFAULT_PLOAM_KEY_WORD_3               ( 0x55555555 )
#define HSP_DEFAULT_PLOAM_KEY_WORD_4               ( 0x55555555 )

#define HSP_DEFAULT_CMAC_K2_KEY_WORD_1             ( 0x504c4f41 )
#define HSP_DEFAULT_CMAC_K2_KEY_WORD_2             ( 0x4d496e74 )
#define HSP_DEFAULT_CMAC_K2_KEY_WORD_3             ( 0x65677274 )
#define HSP_DEFAULT_CMAC_K2_KEY_WORD_4             ( 0x794b6579 )


#define HSP_DEFAULT_KEY_SIZE                       ( 16 )
#define HSP_AES_128_KEY_SIZE                       HSP_DEFAULT_KEY_SIZE
#define HSP_AES_256_KEY_SIZE                       ( 32 )
#define HSP_CMAC_DATA_IN_MAX_SIZE                  ( 70 ) /* TBD */

/* Word-index shift into the 8-word (0..7) encryption key register array.
 * AES-128 keys are only 4 words, so they are written into the upper half
 * (registers 4..7); every other key type needs the full 0..7 range. */
static inline uint8_t hsp_encryption_key_reg_shift(hsp_encryption_key_type key_type)
{
    switch (key_type)
    {
    case HSP_ENCRYPTION_KEY_TYPE_AES_128:
        return HSP_NUM_OF_WORDS_AT_ENCRYPTION_KEY;
    case HSP_ENCRYPTION_KEY_TYPE_AES_256:
    case HSP_ENCRYPTION_KEY_TYPE_SM4:
    case HSP_ENCRYPTION_KEY_TYPE_CAMELLIA_128:
    case HSP_ENCRYPTION_KEY_TYPE_CAMELLIA_256:
    default:
        return 0;
    }
}
#define HSP_ENCRYPTION_KEY_REG_SHIFT(key_type)  hsp_encryption_key_reg_shift(key_type)

#define HSP_DEFAULT_ALLOC_ID_INDEX                39

#define HSP_DEFAULT_XGEM_FLOW                     ( 0 )
#define HSP_DEFAULT_TCONT_ID                      ( HSP_TRAFFIC_TCONT_ID_HIGH )
#define HSP_SN_ALLOC_ID_INDEX                     ( 0 )
#define HSP_DUMMY_TCONT_ID_VALUE                  ( HSP_TRAFFIC_TCONT_ID_HIGH ) 
#define HSP_SN_TX_TCONT_ID_VALUE                  (38)
#define HSP_SN_ALLOC_ID                           ( 0x3FF )
#define HSP_DEFAULT_RX_ONU_ID_VALUE               ( 0 )
#define HSP_DEFAULT_TX_ONU_INDEX_0_ONU_ID_VALUE   ( 0x60 )   /* For Sim */
#define HSP_DEFAULT_TX_ONU_INDEX_1_ONU_ID_VALUE   ( 0x224 )  /* For Sim */
#define HSP_DEFAULT_TX_ONU_INDEX_2_ONU_ID_VALUE   ( 0x14C )  /* For Sim */

#define HSP_EXP_PSYNC_MS                          ( 0xc5e51840 )
#define HSP_EXP_PSYNC_LS                          ( 0xfd59bb49 )
#define HSP_PON_ID_CONSIST_MASK_MSB               ( 0x5EA1F )
#define HSP_PON_ID_CONSIST_MASK_LSB               ( 0x59CC7FAC )
#define HSP_DESIRED_PHASE_DIFF                    ( 0x61 )

#define HSP_FEC_STRONG                            ( 2 )
#define HSP_FEC_WEAK                              ( 1 )

#define HSP_PSYNC_TOL_IN_SYNC                     ( 0x4 )
#define HSP_PSYNC_TOL_OTHER                       ( 0x1 )

/* For simulation only  */
#define HSP_SIM_ONU_1_ID                          ( 0x190 )
#define HSP_SIM_ONU_2_ID                          ( 0x310 )
#define HSP_SIM_ONU_3_ID                          ( 0x0 )

#define HSP_PROP_ACCESS_ALLOC_ID                  ( 0x135B )
#define HSP_LAST_FLOW_MASK                        ( 0xFFFF ) //from HSP simulation

#define HSP_ALLOC_ID_4_REC                        ( 0x1E6A )

/* TX params */
#define HSP_MIN_RESPONSE_TIME                     ( 35 ) /* uSec */
#define HSP_MAX_DAT_SETUP_HOLD_REGS               ( 4 )
#define HSP_MAX_DAT_SETUP_PATTERN_LEN             ( 4 )  /* in 32 bits words*/
#define HSP_MAX_DAT_HOLD_PATTERN_LEN              ( 4 )  /* in 32 bits words*/
#define HSP_DEFAULT_DV_SETUP_LEN                  ( 4 )
#define HSP_DEFAULT_DV_HOLD_LEN                   ( 4 )
#define HSP_DEFAULT_DATA_PATTERN_REG              ( 0xaaaaaaaa )
#define HSP_DEFAULT_DV_SETUP_PATTERN              ( 0xffffffff )
#define HSP_DEFAULT_DV_HOLD_PATTERN               ( 0xffffff00 )
#define HSP_DEFAULT_DATA_SETUP_PATTERN            ( 0x0 )
#define HSP_DEFAULT_DATA_HOLD_PATTERN             ( 0x0 )


#define HSP_TX_WORD_DELAY                         ( 0x60 )
#define HSP_TX_FRAME_DELAY                        ( 0 )
#define HSP_TX_BIT_DELAY                          ( 0 )

#define HSP_MAX_TX_QUEUE_SIZE                     ( 1<<13 )  /* 2^13 = 8k */
#define HSP_MAX_TOTAL_TX_QUEUES_SIZE              ( 20 * (1<<10) )/* 20k */
#define HSP_TX_QUEUES_PER_GROUP                   ( 8 )
#define HSP_LINES_PER_GROUP                       ( 6400 )
#define HSP_TX_GROUP_COUNTERS                     ( 4 )
#define HSP_TX_GROUP_TCONT_8_TO_TCONT_15          ( 0 )
#define HSP_TX_GROUP_TCONT_16_TO_TCONT_23         ( 1 )
#define HSP_TX_GROUP_TCONT_24_TO_TCONT_31         ( 2 )
#define HSP_TX_GROUP_TCONT_32_TO_TCONT_39         ( 3 )

#define HSP_TX_TCONT_PD_SIZE_TCONT_0_7                          ( 512 )
/* 
    Descriptors per the queue group 
    (8 queues in a group)  
*/
#define HSP_TX_TCONT_PD_SIZE_TCONT_8_39                         ( 72 )
/* 
   Size of TX queue in bytes 
   Conversion into 64 byte lines will be done by the code
   on the fly
*/
#define HSP_TX_TCONT_FRONT_END_SIZE_TCONT_0_7                   32768
/* 
    Size of the queue group 
    (8 queues in a group) in bytes 
*/
#define HSP_TX_TCONT_FRONT_END_SIZE_TCONT_8_15                  4608 
#define HSP_TX_TCONT_FRONT_END_SIZE_TCONT_16_23                 4608 
#define HSP_TX_TCONT_FRONT_END_SIZE_TCONT_24_31                 4608 
#define HSP_TX_TCONT_FRONT_END_SIZE_TCONT_32_39                 4608 

#define HSP_TX_DEFAULT_TCONT_TO_GROUP_0            ( 0x6 )
#define HSP_TX_DEFAULT_TCONT_TO_GROUP_1            ( 0x14 )
#define HSP_TX_DEFAULT_TCONT_TO_GROUP_2            ( 0x23 )
#define HSP_TX_DEFAULT_TCONT_TO_GROUP_3            ( 0x17 )

#define HSP_RX_SYNC_FRAME_LENGTH                   ( 0x2F760 )

/* LDPC Codeword length definitions (in bits) */
#define LDPC_CW_LEN_ITU_HSP_50G                    ( 17280 )  /* ITU-T G.9804 (50G-PON) */
#define LDPC_CW_LEN_25GSPON_DS                     ( 17132 )  /* 25GS-PON Downstream */
#define LDPC_CW_LEN_25GSPON_US                     ( 17152 )  /* 25GS-PON Upstream */
#define LDPC_INFO_BITS                             ( 14592 )  /* Information bits (all codes) */

/* LDPC Codewords per frame for different modes */
#define HSP_RX_FEC_LDPC_CW_50G                     ( 0x168 )  /* 360 CWs/frame - 50G HSP */
#define HSP_RX_FEC_LDPC_CW_25G_MSA                 ( 0xB6 )   /* 182 CWs/frame - 25GS-PON MSA */

#define HSP_RX_XGEM_DATA_LENGTH                    ( 0x2813F )

#define HSP_RX_DEFAULT_TCONT_TO_GROUP_0            ( 1 )
#define HSP_RX_DEFAULT_TCONT_TO_GROUP_1            ( 2 )
#define HSP_RX_DEFAULT_TCONT_TO_GROUP_2            ( 3 )
#define HSP_RX_DEFAULT_TCONT_TO_GROUP_3            ( HSP_SN_TCONT_ID_VALUE )
#define HSP_RX_CONG_ASSERT_THR                     ( 0x3f )


#define HSP_TX_DEFAULT_XGEM_PYLD_MIN_LEN_VALUE     ( 0x8 )
#define HSP_TX_DEFAULT_LOOPBACK_QUEUE              ( HSP_DUMMY_TCONT_ID_VALUE - 1 )
#define HSP_TX_DEFAULT_XGEM_HEADER_OPTIONS         ( 0x0 )
#define HSP_TX_DEFAULT_US_LINE_RATE                hsp_get_us_rate_idx(HSP_MODE_25G)

#define HSP_TX_50G_TIMELINE_OFFSET                 ( 16015 )
#define HSP_TX_25G_TIMELINE_OFFSET                 ( 0x5eec )
#define HSP_TX_12_5G_TIMELINE_OFFSET               ( 0x2F76 )
#define HSP_TX_DEFAULT_TIMELINE_OFFSET             HSP_TX_25G_TIMELINE_OFFSET

#define HSP_TX_DEFAULT_FRAME_LENGTH_MINUS_1_VALUE  ( 0x17baf )
#define HSP_TX_DEFAULT_IDLE_XGEM_PYLD_LEN_VALUE    ( 8 )
#define HSP_TX_CFG_AND_CMD_PLM_0_STAT_OCCUPY_MAX_VALUE ( 0x4 )
#define HSP_ROGUE_LEVEL_TIME_WINDOW                ( 1000000 )
#define HSP_ROGUE_DIFF_TIME_WINDOW                 ( 100 )
#define HSP_LPBK_Q_NUM                             ( 5 )

#define HSP_DFLT_XGEM_HDR_OPTIONS                  ( 0x0 )

#define HSP_US_RATE_50G                           ( 49766400 )
#define HSP_US_RATE_25G                           ( 24883200 )
#define HSP_US_RATE_12_5G                         ( 12441600 )


#define HSP_US_TDM_BASE_FRAME_LENGTH_BYTES        ( 15625 )

#define HSP_US_PHI_0                              ( 4 )
#define HSP_US_PHI_1                              ( 2 )
#define HSP_US_PHI_2                              ( 1 )

#define HSP_US_TDM_50G_FRAME_LENGTH_BYTES         ( 777600 ) /* ( 15625 * 49.7664 ) */
#define HSP_US_TDM_25G_FRAME_LENGTH_BYTES         ( 388800 ) /* ( 15625 * 24.8832 ) */
#define HSP_US_TDM_12_5G_FRAME_LENGTH_BYTES       ( 194400 ) /* ( 15625 * 12.4416 ) */

#define HSP_US_TDM_50G_FRAME_LENGTH_WORDS         ( HSP_US_TDM_50G_FRAME_LENGTH_BYTES   / BYTES_PER_WORD )
#define HSP_US_TDM_25G_FRAME_LENGTH_WORDS         ( HSP_US_TDM_25G_FRAME_LENGTH_BYTES   / BYTES_PER_WORD )
#define HSP_US_TDM_12_5G_FRAME_LENGTH_WORDS       ( HSP_US_TDM_12_5G_FRAME_LENGTH_BYTES / BYTES_PER_WORD )


#define HSP_US_TDM_50G_FRAME_LENGTH_BITS          ( HSP_US_TDM_50G_FRAME_LENGTH_BYTES   * 8 )
#define HSP_US_TDM_25G_FRAME_LENGTH_BITS          ( HSP_US_TDM_25G_FRAME_LENGTH_BYTES   * 8 )
#define HSP_US_TDM_12_5G_FRAME_LENGTH_BITS        ( HSP_US_TDM_12_5G_FRAME_LENGTH_BYTES * 8 )

#define HSP_MAX_FLOW_ID_MASK_LEN                  ( ( 1<<16 ) - 1 )/* 16 bits of mask */
#define HSP_MAX_TIMELINE_OFFSET                   ( ( 1<<7 ) - 1 ) /* 7 bits of offset */


#define HSP_MAX_NUM_OF_TCONT_IDS                  ( HSP_TCONT_ID_HIGH + 1 )
#define HSP_MAX_NUM_OF_TRAFFIC_TCONT_IDS          ( HSP_TRAFFIC_TCONT_ID_HIGH + 1 )
#define HSP_MAX_NUM_OF_XGEM_FLOW_IDS              ( HSP_RX_FLOW_NUMBER ) /* Value comes from RX registers file */

#define HSP_SUFFICIENT_CALIBRATION                ( 0x03 )
#define HSP_SUFFICIENT_CALIBRATION_DE             (HSP_SUFFICIENT_CALIBRATION << 4) | HSP_SUFFICIENT_CALIBRATION

#define FEC_TYPE_MSA_LDPC_DFT                    ( 0x0 )
#define FEC_TYPE_RS_248_216                      ( 0x1 )
#define FEC_TYPE_HSP_LDPC                        ( 0x2 )

#if ( defined ( USE_SHELL ) )
void hsp_print_error_code ( SHELL_SESSION_DTE * xi_session_ptr, ONUXG_ERROR xi_error );
#endif /* USE_SHELL */

#ifdef __cplusplus
}
#endif


#endif/* __HSP_GENERAL_H__ */

