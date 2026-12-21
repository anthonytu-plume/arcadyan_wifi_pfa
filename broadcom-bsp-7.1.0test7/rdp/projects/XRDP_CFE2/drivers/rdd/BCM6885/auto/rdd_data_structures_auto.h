/*
   Copyright (c) 2025 Broadcom
   All Rights Reserved

    <:label-BRCM:2025:DUAL/GPL:standard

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



/* This is an automated file. Do not edit its contents. */


#ifndef _RDD_DATA_STRUCTURES_AUTO_H_
#define _RDD_DATA_STRUCTURES_AUTO_H_

#define NUM_OF_RUNNER_CORES       1
#define INVALID_TABLE_ADDRESS         0xFFFFFF

#ifdef __clang__
    #define ALIGNMENT(x) __attribute__((align_value((x))))
    #else
    #define ALIGNMENT(x)
    #endif
    


/* >>>BB_DESTINATION_ENTRY_STRUCT */
typedef union
    {
    uint8_t word_8[4];
    uint16_t word_16[2];
    uint32_t word_32[1];
        struct {
        uint32_t	bb_destination	;
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(4))) BB_DESTINATION_ENTRY_STRUCT;

#define RDD_BB_DESTINATION_ENTRY_BB_DESTINATION_READ_G(r, g, idx)                                GROUP_MREAD_32((g), (idx)*sizeof(BB_DESTINATION_ENTRY_STRUCT), (r))
#define RDD_BB_DESTINATION_ENTRY_BB_DESTINATION_WRITE_G(v, g, idx)                               GROUP_MWRITE_32((g), (idx)*sizeof(BB_DESTINATION_ENTRY_STRUCT), (v))
#define RDD_BB_DESTINATION_ENTRY_BB_DESTINATION_READ_CORE(r, g, idx, core_id)                    CORE_MREAD_32((g), (idx)*sizeof(BB_DESTINATION_ENTRY_STRUCT), (r), core_id)
#define RDD_BB_DESTINATION_ENTRY_BB_DESTINATION_WRITE_CORE(v, g, idx, core_id)                   CORE_MWRITE_32((g), (idx)*sizeof(BB_DESTINATION_ENTRY_STRUCT), (v), core_id)
#define RDD_BB_DESTINATION_ENTRY_BB_DESTINATION_READ(r, p)                                       MREAD_32((uint8_t *)(p), (r))
#define RDD_BB_DESTINATION_ENTRY_BB_DESTINATION_WRITE(v, p)                                      MWRITE_32((uint8_t *)(p), (v))
/* <<<BB_DESTINATION_ENTRY_STRUCT */


/* >>>CPU_TX_DESCRIPTOR_STRUCT */
typedef union
    {
    uint8_t word_8[16];
    uint16_t word_16[8];
    uint32_t word_32[4];
    uint64_t dword_64[2];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
	/* Union WORD 0 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	valid               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	first_level_q       	:9	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	abs_data1           	:22	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
	/* Union WORD 1 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	abs_data0           	:18	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	packet_length       	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
	/* Union WORD 2 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	drop                	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	flag_1588           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	color               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	do_not_recycle      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	lan                 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	wan_flow_source_port	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	bn1_or_abs2_or_1588 	:18	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* This is a field union */
		};
		/* Sub Union 1 */
		struct{
        uint32_t	reservedSU1_drop              	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_flag_1588         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_color             	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_do_not_recycle    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_reserved1         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_lan               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_wan_flow_source_port	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	ssid                          	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of bn1_or_abs2_or_1588 union */
        uint32_t	fpm_fallback                  	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of bn1_or_abs2_or_1588 union */
        uint32_t	sbpm_copy                     	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of bn1_or_abs2_or_1588 union */
        uint32_t	bn1_first                     	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of bn1_or_abs2_or_1588 union */
		};
		/* Sub Union 2 */
		struct{
        uint32_t	reservedSU2_drop              	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_flag_1588         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_color             	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_do_not_recycle    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_reserved1         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_lan               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_wan_flow_source_port	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	_ssid                         	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of bn1_or_abs2_or_1588 union */
        uint32_t	_fpm_fallback                 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of bn1_or_abs2_or_1588 union */
        uint32_t	_sbpm_copy                    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of bn1_or_abs2_or_1588 union */
        uint32_t	abs2                          	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of bn1_or_abs2_or_1588 union */
		};
		/* Sub Union 3 */
		struct{
        uint32_t	reservedSU3_drop              	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_flag_1588         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_color             	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_do_not_recycle    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_reserved1         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_lan               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_wan_flow_source_port	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	data_1588                     	:18	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of bn1_or_abs2_or_1588 union */
		};
	};
	/* Union WORD 3 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	agg_pd              	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	target_mem_0        	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	abs                 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	payload_offset_or_abs_1	:11	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* This is a field union */
        uint32_t	buffer_number_0_or_abs_0	:18	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* This is a field union */
		};
		/* Sub Union 1 */
		struct{
        uint32_t	reservedSU1_agg_pd            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_target_mem_0      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_abs               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	sop                           	:11	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of payload_offset_or_abs_1 union */
        uint32_t	bn0_first                     	:18	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of buffer_number_0_or_abs_0 union */
		};
		/* Sub Union 2 */
		struct{
        uint32_t	reservedSU2_agg_pd            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_target_mem_0      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_abs               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	abs1                          	:11	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of payload_offset_or_abs_1 union */
        uint32_t	abs0                          	:18	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of buffer_number_0_or_abs_0 union */
		};
	};
#else
	/* Union WORD 0 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	abs_data1           	:22	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	first_level_q       	:9	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	valid               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
	/* Union WORD 1 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	packet_length       	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	abs_data0           	:18	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
	/* Union WORD 2 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	bn1_or_abs2_or_1588 	:18	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* This is a field union */
        uint32_t	wan_flow_source_port	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	lan                 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	do_not_recycle      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	color               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	flag_1588           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	drop                	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
		/* Sub Union 1 */
		struct{
        uint32_t	bn1_first                     	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of bn1_or_abs2_or_1588 union */
        uint32_t	sbpm_copy                     	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of bn1_or_abs2_or_1588 union */
        uint32_t	fpm_fallback                  	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of bn1_or_abs2_or_1588 union */
        uint32_t	ssid                          	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of bn1_or_abs2_or_1588 union */
        uint32_t	reservedSU1_wan_flow_source_port	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_lan               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_reserved1         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_do_not_recycle    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_color             	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_flag_1588         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_drop              	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
		/* Sub Union 2 */
		struct{
        uint32_t	abs2                          	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of bn1_or_abs2_or_1588 union */
        uint32_t	_sbpm_copy                    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of bn1_or_abs2_or_1588 union */
        uint32_t	_fpm_fallback                 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of bn1_or_abs2_or_1588 union */
        uint32_t	_ssid                         	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of bn1_or_abs2_or_1588 union */
        uint32_t	reservedSU2_wan_flow_source_port	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_lan               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_reserved1         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_do_not_recycle    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_color             	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_flag_1588         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_drop              	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
		/* Sub Union 3 */
		struct{
        uint32_t	data_1588                     	:18	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of bn1_or_abs2_or_1588 union */
        uint32_t	reservedSU3_wan_flow_source_port	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_lan               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_reserved1         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_do_not_recycle    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_color             	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_flag_1588         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_drop              	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
	/* Union WORD 3 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	buffer_number_0_or_abs_0	:18	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* This is a field union */
        uint32_t	payload_offset_or_abs_1	:11	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* This is a field union */
        uint32_t	abs                 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	target_mem_0        	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	agg_pd              	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
		/* Sub Union 1 */
		struct{
        uint32_t	bn0_first                     	:18	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of buffer_number_0_or_abs_0 union */
        uint32_t	sop                           	:11	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of payload_offset_or_abs_1 union */
        uint32_t	reservedSU1_abs               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_target_mem_0      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_agg_pd            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
		/* Sub Union 2 */
		struct{
        uint32_t	abs0                          	:18	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of buffer_number_0_or_abs_0 union */
        uint32_t	abs1                          	:11	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of payload_offset_or_abs_1 union */
        uint32_t	reservedSU2_abs               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_target_mem_0      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_agg_pd            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(8))) CPU_TX_DESCRIPTOR_STRUCT;

#define RDD_CPU_TX_DESCRIPTOR_VALID_READ_G(r, g, idx)                                               GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT), 7, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_VALID_WRITE_G(v, g, idx)                                              GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT), 7, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_VALID_READ_CORE(r, g, idx, core_id)                                   CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT), 7, 1, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_VALID_WRITE_CORE(v, g, idx, core_id)                                  CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT), 7, 1, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_VALID_READ(r, p)                                                      RDP_FIELD_MREAD_8((uint8_t *)(p), 7, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_VALID_WRITE(v, p)                                                     RDP_FIELD_MWRITE_8((uint8_t *)(p), 7, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_FIRST_LEVEL_Q_READ_G(r, g, idx)                                       GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT), 6, 9, (r))
#define RDD_CPU_TX_DESCRIPTOR_FIRST_LEVEL_Q_WRITE_G(v, g, idx)                                      GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT), 6, 9, (v))
#define RDD_CPU_TX_DESCRIPTOR_FIRST_LEVEL_Q_READ_CORE(r, g, idx, core_id)                           CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT), 6, 9, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_FIRST_LEVEL_Q_WRITE_CORE(v, g, idx, core_id)                          CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT), 6, 9, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_FIRST_LEVEL_Q_READ(r, p)                                              RDP_FIELD_MREAD_16((uint8_t *)(p), 6, 9, (r))
#define RDD_CPU_TX_DESCRIPTOR_FIRST_LEVEL_Q_WRITE(v, p)                                             RDP_FIELD_MWRITE_16((uint8_t *)(p), 6, 9, (v))
#define RDD_CPU_TX_DESCRIPTOR_ABS_DATA1_READ_G(r, g, idx)                                           GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 0, 0, 22, (r))
#define RDD_CPU_TX_DESCRIPTOR_ABS_DATA1_WRITE_G(v, g, idx)                                          GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 0, 0, 22, (v))
#define RDD_CPU_TX_DESCRIPTOR_ABS_DATA1_READ_CORE(r, g, idx, core_id)                               CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 0, 0, 22, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_ABS_DATA1_WRITE_CORE(v, g, idx, core_id)                              CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 0, 0, 22, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_ABS_DATA1_READ(r, p)                                                  RDP_FIELD_MREAD_32((uint8_t *)(p) + 0, 0, 22, (r))
#define RDD_CPU_TX_DESCRIPTOR_ABS_DATA1_WRITE(v, p)                                                 RDP_FIELD_MWRITE_32((uint8_t *)(p) + 0, 0, 22, (v))
#define RDD_CPU_TX_DESCRIPTOR_ABS_DATA0_READ_G(r, g, idx)                                           GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 4, 14, 18, (r))
#define RDD_CPU_TX_DESCRIPTOR_ABS_DATA0_WRITE_G(v, g, idx)                                          GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 4, 14, 18, (v))
#define RDD_CPU_TX_DESCRIPTOR_ABS_DATA0_READ_CORE(r, g, idx, core_id)                               CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 4, 14, 18, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_ABS_DATA0_WRITE_CORE(v, g, idx, core_id)                              CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 4, 14, 18, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_ABS_DATA0_READ(r, p)                                                  RDP_FIELD_MREAD_32((uint8_t *)(p) + 4, 14, 18, (r))
#define RDD_CPU_TX_DESCRIPTOR_ABS_DATA0_WRITE(v, p)                                                 RDP_FIELD_MWRITE_32((uint8_t *)(p) + 4, 14, 18, (v))
#define RDD_CPU_TX_DESCRIPTOR_PACKET_LENGTH_READ_G(r, g, idx)                                       GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 6, 0, 14, (r))
#define RDD_CPU_TX_DESCRIPTOR_PACKET_LENGTH_WRITE_G(v, g, idx)                                      GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 6, 0, 14, (v))
#define RDD_CPU_TX_DESCRIPTOR_PACKET_LENGTH_READ_CORE(r, g, idx, core_id)                           CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 6, 0, 14, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_PACKET_LENGTH_WRITE_CORE(v, g, idx, core_id)                          CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 6, 0, 14, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_PACKET_LENGTH_READ(r, p)                                              RDP_FIELD_MREAD_16((uint8_t *)(p) + 6, 0, 14, (r))
#define RDD_CPU_TX_DESCRIPTOR_PACKET_LENGTH_WRITE(v, p)                                             RDP_FIELD_MWRITE_16((uint8_t *)(p) + 6, 0, 14, (v))
#define RDD_CPU_TX_DESCRIPTOR_DROP_READ_G(r, g, idx)                                                GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 7, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_DROP_WRITE_G(v, g, idx)                                               GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 7, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_DROP_READ_CORE(r, g, idx, core_id)                                    CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 7, 1, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_DROP_WRITE_CORE(v, g, idx, core_id)                                   CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 7, 1, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_DROP_READ(r, p)                                                       RDP_FIELD_MREAD_8((uint8_t *)(p) + 8, 7, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_DROP_WRITE(v, p)                                                      RDP_FIELD_MWRITE_8((uint8_t *)(p) + 8, 7, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_FLAG_1588_READ_G(r, g, idx)                                           GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 6, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_FLAG_1588_WRITE_G(v, g, idx)                                          GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 6, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_FLAG_1588_READ_CORE(r, g, idx, core_id)                               CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 6, 1, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_FLAG_1588_WRITE_CORE(v, g, idx, core_id)                              CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 6, 1, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_FLAG_1588_READ(r, p)                                                  RDP_FIELD_MREAD_8((uint8_t *)(p) + 8, 6, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_FLAG_1588_WRITE(v, p)                                                 RDP_FIELD_MWRITE_8((uint8_t *)(p) + 8, 6, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_COLOR_READ_G(r, g, idx)                                               GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 5, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_COLOR_WRITE_G(v, g, idx)                                              GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 5, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_COLOR_READ_CORE(r, g, idx, core_id)                                   CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 5, 1, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_COLOR_WRITE_CORE(v, g, idx, core_id)                                  CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 5, 1, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_COLOR_READ(r, p)                                                      RDP_FIELD_MREAD_8((uint8_t *)(p) + 8, 5, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_COLOR_WRITE(v, p)                                                     RDP_FIELD_MWRITE_8((uint8_t *)(p) + 8, 5, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_DO_NOT_RECYCLE_READ_G(r, g, idx)                                      GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 4, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_DO_NOT_RECYCLE_WRITE_G(v, g, idx)                                     GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 4, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_DO_NOT_RECYCLE_READ_CORE(r, g, idx, core_id)                          CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 4, 1, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_DO_NOT_RECYCLE_WRITE_CORE(v, g, idx, core_id)                         CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 4, 1, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_DO_NOT_RECYCLE_READ(r, p)                                             RDP_FIELD_MREAD_8((uint8_t *)(p) + 8, 4, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_DO_NOT_RECYCLE_WRITE(v, p)                                            RDP_FIELD_MWRITE_8((uint8_t *)(p) + 8, 4, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_LAN_READ_G(r, g, idx)                                                 GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 2, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_LAN_WRITE_G(v, g, idx)                                                GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 2, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_LAN_READ_CORE(r, g, idx, core_id)                                     CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 2, 1, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_LAN_WRITE_CORE(v, g, idx, core_id)                                    CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 2, 1, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_LAN_READ(r, p)                                                        RDP_FIELD_MREAD_8((uint8_t *)(p) + 8, 2, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_LAN_WRITE(v, p)                                                       RDP_FIELD_MWRITE_8((uint8_t *)(p) + 8, 2, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_WAN_FLOW_SOURCE_PORT_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 2, 8, (r))
#define RDD_CPU_TX_DESCRIPTOR_WAN_FLOW_SOURCE_PORT_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 2, 8, (v))
#define RDD_CPU_TX_DESCRIPTOR_WAN_FLOW_SOURCE_PORT_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 2, 8, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_WAN_FLOW_SOURCE_PORT_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 2, 8, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_WAN_FLOW_SOURCE_PORT_READ(r, p)                                       RDP_FIELD_MREAD_16((uint8_t *)(p) + 8, 2, 8, (r))
#define RDD_CPU_TX_DESCRIPTOR_WAN_FLOW_SOURCE_PORT_WRITE(v, p)                                      RDP_FIELD_MWRITE_16((uint8_t *)(p) + 8, 2, 8, (v))
#define RDD_CPU_TX_DESCRIPTOR_BN1_OR_ABS2_OR_1588_READ_G(r, g, idx)                                 GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 0, 18, (r))
#define RDD_CPU_TX_DESCRIPTOR_BN1_OR_ABS2_OR_1588_WRITE_G(v, g, idx)                                GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 0, 18, (v))
#define RDD_CPU_TX_DESCRIPTOR_BN1_OR_ABS2_OR_1588_READ_CORE(r, g, idx, core_id)                     CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 0, 18, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_BN1_OR_ABS2_OR_1588_WRITE_CORE(v, g, idx, core_id)                    CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 0, 18, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_BN1_OR_ABS2_OR_1588_READ(r, p)                                        RDP_FIELD_MREAD_32((uint8_t *)(p) + 8, 0, 18, (r))
#define RDD_CPU_TX_DESCRIPTOR_BN1_OR_ABS2_OR_1588_WRITE(v, p)                                       RDP_FIELD_MWRITE_32((uint8_t *)(p) + 8, 0, 18, (v))
#define RDD_CPU_TX_DESCRIPTOR_SSID_READ_G(r, g, idx)                                                GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 14, 4, (r))
#define RDD_CPU_TX_DESCRIPTOR_SSID_WRITE_G(v, g, idx)                                               GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 14, 4, (v))
#define RDD_CPU_TX_DESCRIPTOR_SSID_READ_CORE(r, g, idx, core_id)                                    CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 14, 4, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_SSID_WRITE_CORE(v, g, idx, core_id)                                   CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 14, 4, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_SSID_READ(r, p)                                                       RDP_FIELD_MREAD_32((uint8_t *)(p) + 8, 14, 4, (r))
#define RDD_CPU_TX_DESCRIPTOR_SSID_WRITE(v, p)                                                      RDP_FIELD_MWRITE_32((uint8_t *)(p) + 8, 14, 4, (v))
#define RDD_CPU_TX_DESCRIPTOR_FPM_FALLBACK_READ_G(r, g, idx)                                        GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 5, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_FPM_FALLBACK_WRITE_G(v, g, idx)                                       GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 5, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_FPM_FALLBACK_READ_CORE(r, g, idx, core_id)                            CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 5, 1, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_FPM_FALLBACK_WRITE_CORE(v, g, idx, core_id)                           CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 5, 1, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_FPM_FALLBACK_READ(r, p)                                               RDP_FIELD_MREAD_8((uint8_t *)(p) + 10, 5, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_FPM_FALLBACK_WRITE(v, p)                                              RDP_FIELD_MWRITE_8((uint8_t *)(p) + 10, 5, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_SBPM_COPY_READ_G(r, g, idx)                                           GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 4, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_SBPM_COPY_WRITE_G(v, g, idx)                                          GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 4, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_SBPM_COPY_READ_CORE(r, g, idx, core_id)                               CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 4, 1, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_SBPM_COPY_WRITE_CORE(v, g, idx, core_id)                              CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 4, 1, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_SBPM_COPY_READ(r, p)                                                  RDP_FIELD_MREAD_8((uint8_t *)(p) + 10, 4, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_SBPM_COPY_WRITE(v, p)                                                 RDP_FIELD_MWRITE_8((uint8_t *)(p) + 10, 4, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_BN1_FIRST_READ_G(r, g, idx)                                           GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 0, 12, (r))
#define RDD_CPU_TX_DESCRIPTOR_BN1_FIRST_WRITE_G(v, g, idx)                                          GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 0, 12, (v))
#define RDD_CPU_TX_DESCRIPTOR_BN1_FIRST_READ_CORE(r, g, idx, core_id)                               CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 0, 12, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_BN1_FIRST_WRITE_CORE(v, g, idx, core_id)                              CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 0, 12, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_BN1_FIRST_READ(r, p)                                                  RDP_FIELD_MREAD_16((uint8_t *)(p) + 10, 0, 12, (r))
#define RDD_CPU_TX_DESCRIPTOR_BN1_FIRST_WRITE(v, p)                                                 RDP_FIELD_MWRITE_16((uint8_t *)(p) + 10, 0, 12, (v))
#define RDD_CPU_TX_DESCRIPTOR__SSID_READ_G(r, g, idx)                                               GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 14, 4, (r))
#define RDD_CPU_TX_DESCRIPTOR__SSID_WRITE_G(v, g, idx)                                              GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 14, 4, (v))
#define RDD_CPU_TX_DESCRIPTOR__SSID_READ_CORE(r, g, idx, core_id)                                   CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 14, 4, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR__SSID_WRITE_CORE(v, g, idx, core_id)                                  CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 14, 4, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR__SSID_READ(r, p)                                                      RDP_FIELD_MREAD_32((uint8_t *)(p) + 8, 14, 4, (r))
#define RDD_CPU_TX_DESCRIPTOR__SSID_WRITE(v, p)                                                     RDP_FIELD_MWRITE_32((uint8_t *)(p) + 8, 14, 4, (v))
#define RDD_CPU_TX_DESCRIPTOR__FPM_FALLBACK_READ_G(r, g, idx)                                       GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 5, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR__FPM_FALLBACK_WRITE_G(v, g, idx)                                      GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 5, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR__FPM_FALLBACK_READ_CORE(r, g, idx, core_id)                           CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 5, 1, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR__FPM_FALLBACK_WRITE_CORE(v, g, idx, core_id)                          CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 5, 1, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR__FPM_FALLBACK_READ(r, p)                                              RDP_FIELD_MREAD_8((uint8_t *)(p) + 10, 5, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR__FPM_FALLBACK_WRITE(v, p)                                             RDP_FIELD_MWRITE_8((uint8_t *)(p) + 10, 5, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR__SBPM_COPY_READ_G(r, g, idx)                                          GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 4, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR__SBPM_COPY_WRITE_G(v, g, idx)                                         GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 4, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR__SBPM_COPY_READ_CORE(r, g, idx, core_id)                              CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 4, 1, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR__SBPM_COPY_WRITE_CORE(v, g, idx, core_id)                             CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 4, 1, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR__SBPM_COPY_READ(r, p)                                                 RDP_FIELD_MREAD_8((uint8_t *)(p) + 10, 4, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR__SBPM_COPY_WRITE(v, p)                                                RDP_FIELD_MWRITE_8((uint8_t *)(p) + 10, 4, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_ABS2_READ_G(r, g, idx)                                                GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 0, 12, (r))
#define RDD_CPU_TX_DESCRIPTOR_ABS2_WRITE_G(v, g, idx)                                               GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 0, 12, (v))
#define RDD_CPU_TX_DESCRIPTOR_ABS2_READ_CORE(r, g, idx, core_id)                                    CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 0, 12, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_ABS2_WRITE_CORE(v, g, idx, core_id)                                   CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 10, 0, 12, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_ABS2_READ(r, p)                                                       RDP_FIELD_MREAD_16((uint8_t *)(p) + 10, 0, 12, (r))
#define RDD_CPU_TX_DESCRIPTOR_ABS2_WRITE(v, p)                                                      RDP_FIELD_MWRITE_16((uint8_t *)(p) + 10, 0, 12, (v))
#define RDD_CPU_TX_DESCRIPTOR_DATA_1588_READ_G(r, g, idx)                                           GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 0, 18, (r))
#define RDD_CPU_TX_DESCRIPTOR_DATA_1588_WRITE_G(v, g, idx)                                          GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 0, 18, (v))
#define RDD_CPU_TX_DESCRIPTOR_DATA_1588_READ_CORE(r, g, idx, core_id)                               CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 0, 18, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_DATA_1588_WRITE_CORE(v, g, idx, core_id)                              CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 8, 0, 18, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_DATA_1588_READ(r, p)                                                  RDP_FIELD_MREAD_32((uint8_t *)(p) + 8, 0, 18, (r))
#define RDD_CPU_TX_DESCRIPTOR_DATA_1588_WRITE(v, p)                                                 RDP_FIELD_MWRITE_32((uint8_t *)(p) + 8, 0, 18, (v))
#define RDD_CPU_TX_DESCRIPTOR_AGG_PD_READ_G(r, g, idx)                                              GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 7, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_AGG_PD_WRITE_G(v, g, idx)                                             GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 7, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_AGG_PD_READ_CORE(r, g, idx, core_id)                                  CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 7, 1, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_AGG_PD_WRITE_CORE(v, g, idx, core_id)                                 CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 7, 1, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_AGG_PD_READ(r, p)                                                     RDP_FIELD_MREAD_8((uint8_t *)(p) + 12, 7, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_AGG_PD_WRITE(v, p)                                                    RDP_FIELD_MWRITE_8((uint8_t *)(p) + 12, 7, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_TARGET_MEM_0_READ_G(r, g, idx)                                        GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 6, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_TARGET_MEM_0_WRITE_G(v, g, idx)                                       GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 6, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_TARGET_MEM_0_READ_CORE(r, g, idx, core_id)                            CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 6, 1, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_TARGET_MEM_0_WRITE_CORE(v, g, idx, core_id)                           CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 6, 1, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_TARGET_MEM_0_READ(r, p)                                               RDP_FIELD_MREAD_8((uint8_t *)(p) + 12, 6, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_TARGET_MEM_0_WRITE(v, p)                                              RDP_FIELD_MWRITE_8((uint8_t *)(p) + 12, 6, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_ABS_READ_G(r, g, idx)                                                 GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 5, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_ABS_WRITE_G(v, g, idx)                                                GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 5, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_ABS_READ_CORE(r, g, idx, core_id)                                     CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 5, 1, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_ABS_WRITE_CORE(v, g, idx, core_id)                                    CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 5, 1, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_ABS_READ(r, p)                                                        RDP_FIELD_MREAD_8((uint8_t *)(p) + 12, 5, 1, (r))
#define RDD_CPU_TX_DESCRIPTOR_ABS_WRITE(v, p)                                                       RDP_FIELD_MWRITE_8((uint8_t *)(p) + 12, 5, 1, (v))
#define RDD_CPU_TX_DESCRIPTOR_PAYLOAD_OFFSET_OR_ABS_1_READ_G(r, g, idx)                             GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 2, 11, (r))
#define RDD_CPU_TX_DESCRIPTOR_PAYLOAD_OFFSET_OR_ABS_1_WRITE_G(v, g, idx)                            GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 2, 11, (v))
#define RDD_CPU_TX_DESCRIPTOR_PAYLOAD_OFFSET_OR_ABS_1_READ_CORE(r, g, idx, core_id)                 CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 2, 11, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_PAYLOAD_OFFSET_OR_ABS_1_WRITE_CORE(v, g, idx, core_id)                CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 2, 11, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_PAYLOAD_OFFSET_OR_ABS_1_READ(r, p)                                    RDP_FIELD_MREAD_16((uint8_t *)(p) + 12, 2, 11, (r))
#define RDD_CPU_TX_DESCRIPTOR_PAYLOAD_OFFSET_OR_ABS_1_WRITE(v, p)                                   RDP_FIELD_MWRITE_16((uint8_t *)(p) + 12, 2, 11, (v))
#define RDD_CPU_TX_DESCRIPTOR_SOP_READ_G(r, g, idx)                                                 GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 2, 11, (r))
#define RDD_CPU_TX_DESCRIPTOR_SOP_WRITE_G(v, g, idx)                                                GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 2, 11, (v))
#define RDD_CPU_TX_DESCRIPTOR_SOP_READ_CORE(r, g, idx, core_id)                                     CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 2, 11, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_SOP_WRITE_CORE(v, g, idx, core_id)                                    CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 2, 11, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_SOP_READ(r, p)                                                        RDP_FIELD_MREAD_16((uint8_t *)(p) + 12, 2, 11, (r))
#define RDD_CPU_TX_DESCRIPTOR_SOP_WRITE(v, p)                                                       RDP_FIELD_MWRITE_16((uint8_t *)(p) + 12, 2, 11, (v))
#define RDD_CPU_TX_DESCRIPTOR_ABS1_READ_G(r, g, idx)                                                GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 2, 11, (r))
#define RDD_CPU_TX_DESCRIPTOR_ABS1_WRITE_G(v, g, idx)                                               GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 2, 11, (v))
#define RDD_CPU_TX_DESCRIPTOR_ABS1_READ_CORE(r, g, idx, core_id)                                    CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 2, 11, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_ABS1_WRITE_CORE(v, g, idx, core_id)                                   CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 2, 11, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_ABS1_READ(r, p)                                                       RDP_FIELD_MREAD_16((uint8_t *)(p) + 12, 2, 11, (r))
#define RDD_CPU_TX_DESCRIPTOR_ABS1_WRITE(v, p)                                                      RDP_FIELD_MWRITE_16((uint8_t *)(p) + 12, 2, 11, (v))
#define RDD_CPU_TX_DESCRIPTOR_BUFFER_NUMBER_0_OR_ABS_0_READ_G(r, g, idx)                            GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 0, 18, (r))
#define RDD_CPU_TX_DESCRIPTOR_BUFFER_NUMBER_0_OR_ABS_0_WRITE_G(v, g, idx)                           GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 0, 18, (v))
#define RDD_CPU_TX_DESCRIPTOR_BUFFER_NUMBER_0_OR_ABS_0_READ_CORE(r, g, idx, core_id)                CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 0, 18, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_BUFFER_NUMBER_0_OR_ABS_0_WRITE_CORE(v, g, idx, core_id)               CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 0, 18, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_BUFFER_NUMBER_0_OR_ABS_0_READ(r, p)                                   RDP_FIELD_MREAD_32((uint8_t *)(p) + 12, 0, 18, (r))
#define RDD_CPU_TX_DESCRIPTOR_BUFFER_NUMBER_0_OR_ABS_0_WRITE(v, p)                                  RDP_FIELD_MWRITE_32((uint8_t *)(p) + 12, 0, 18, (v))
#define RDD_CPU_TX_DESCRIPTOR_BN0_FIRST_READ_G(r, g, idx)                                           GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 0, 18, (r))
#define RDD_CPU_TX_DESCRIPTOR_BN0_FIRST_WRITE_G(v, g, idx)                                          GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 0, 18, (v))
#define RDD_CPU_TX_DESCRIPTOR_BN0_FIRST_READ_CORE(r, g, idx, core_id)                               CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 0, 18, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_BN0_FIRST_WRITE_CORE(v, g, idx, core_id)                              CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 0, 18, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_BN0_FIRST_READ(r, p)                                                  RDP_FIELD_MREAD_32((uint8_t *)(p) + 12, 0, 18, (r))
#define RDD_CPU_TX_DESCRIPTOR_BN0_FIRST_WRITE(v, p)                                                 RDP_FIELD_MWRITE_32((uint8_t *)(p) + 12, 0, 18, (v))
#define RDD_CPU_TX_DESCRIPTOR_ABS0_READ_G(r, g, idx)                                                GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 0, 18, (r))
#define RDD_CPU_TX_DESCRIPTOR_ABS0_WRITE_G(v, g, idx)                                               GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 0, 18, (v))
#define RDD_CPU_TX_DESCRIPTOR_ABS0_READ_CORE(r, g, idx, core_id)                                    CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 0, 18, (r), core_id)
#define RDD_CPU_TX_DESCRIPTOR_ABS0_WRITE_CORE(v, g, idx, core_id)                                   CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_TX_DESCRIPTOR_STRUCT) + 12, 0, 18, (v), core_id)
#define RDD_CPU_TX_DESCRIPTOR_ABS0_READ(r, p)                                                       RDP_FIELD_MREAD_32((uint8_t *)(p) + 12, 0, 18, (r))
#define RDD_CPU_TX_DESCRIPTOR_ABS0_WRITE(v, p)                                                      RDP_FIELD_MWRITE_32((uint8_t *)(p) + 12, 0, 18, (v))
/* <<<CPU_TX_DESCRIPTOR_STRUCT */


/* >>>PROCESSING_RX_DESCRIPTOR_STRUCT */
typedef union
    {
    uint8_t word_8[16];
    uint16_t word_16[8];
    uint32_t word_32[4];
    uint64_t dword_64[2];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
	/* Union WORD 0 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	requeue                         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	err_type                        	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	disp_bb_id                      	:9	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved2                       	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	is_gdx_rx                       	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	error                           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	ingress_cong                    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	cong_state                      	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	cong_ind                        	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	is_wan                          	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	source_port                     	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
	/* Union WORD 1 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	serial_num                      	:11	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	header_number_number_of_sbpm_bns	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	bn1_last                        	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
	/* Union WORD 2 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	pd_word2                        	; /* This is a field union */
		};
		/* Sub Union 1 */
		struct{
        uint32_t	reserved_3                                	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	rx_tx_sn_400g_reorder                     	:16	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	packet_length                             	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
		};
		/* Sub Union 2 */
		struct{
        uint32_t	pd_type                                   	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	ssid                                      	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	wlan_tid                                  	:3	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	reserved_32                               	:9	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	rsrv_plen                                 	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
		};
		/* Sub Union 3 */
		struct{
        uint32_t	reserved_33                               	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	rx_gdx_idx                                	:16	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	reserved_34                               	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
		};
	};
	/* Union WORD 3 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	pd_word3                        	; /* This is a field union */
		};
		/* Sub Union 1 */
		struct{
        uint32_t	reserved_4                                	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	ing_mcast_copy                            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	disp_viq                                  	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	ing_ch                                    	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	sop_offset                                	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	reserved1                                 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	bn0_first                                 	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
		};
		/* Sub Union 2 */
		struct{
        uint32_t	sop_fpm                                   	:10	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	qm_us_or_ds                               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	bn_fpm_pool                               	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	bn_fpm                                    	:19	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
		};
	};
#else
	/* Union WORD 0 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	source_port                     	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	is_wan                          	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	cong_ind                        	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	cong_state                      	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	ingress_cong                    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	error                           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	is_gdx_rx                       	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved2                       	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	disp_bb_id                      	:9	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	err_type                        	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	requeue                         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
	/* Union WORD 1 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	bn1_last                        	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	header_number_number_of_sbpm_bns	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	serial_num                      	:11	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
	/* Union WORD 2 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	pd_word2                        	; /* This is a field union */
		};
		/* Sub Union 1 */
		struct{
        uint32_t	packet_length                             	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	rx_tx_sn_400g_reorder                     	:16	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	reserved_3                                	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
		};
		/* Sub Union 2 */
		struct{
        uint32_t	rsrv_plen                                 	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	reserved_32                               	:9	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	wlan_tid                                  	:3	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	ssid                                      	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	pd_type                                   	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
		};
		/* Sub Union 3 */
		struct{
        uint32_t	reserved_34                               	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	rx_gdx_idx                                	:16	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	reserved_33                               	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
		};
	};
	/* Union WORD 3 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	pd_word3                        	; /* This is a field union */
		};
		/* Sub Union 1 */
		struct{
        uint32_t	bn0_first                                 	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	reserved1                                 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	sop_offset                                	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	ing_ch                                    	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	disp_viq                                  	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	ing_mcast_copy                            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	reserved_4                                	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
		};
		/* Sub Union 2 */
		struct{
        uint32_t	bn_fpm                                    	:19	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	bn_fpm_pool                               	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	qm_us_or_ds                               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	sop_fpm                                   	:10	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
		};
	};
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(8))) PROCESSING_RX_DESCRIPTOR_STRUCT;

#define RDD_PROCESSING_RX_DESCRIPTOR_REQUEUE_READ_G(r, g, idx)                                                         GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT), 7, 1, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_REQUEUE_WRITE_G(v, g, idx)                                                        GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT), 7, 1, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_REQUEUE_READ_CORE(r, g, idx, core_id)                                             CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT), 7, 1, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_REQUEUE_WRITE_CORE(v, g, idx, core_id)                                            CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT), 7, 1, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_REQUEUE_READ(r, p)                                                                RDP_FIELD_MREAD_8((uint8_t *)(p), 7, 1, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_REQUEUE_WRITE(v, p)                                                               RDP_FIELD_MWRITE_8((uint8_t *)(p), 7, 1, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_ERR_TYPE_READ_G(r, g, idx)                                                        GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT), 3, 4, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_ERR_TYPE_WRITE_G(v, g, idx)                                                       GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT), 3, 4, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_ERR_TYPE_READ_CORE(r, g, idx, core_id)                                            CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT), 3, 4, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_ERR_TYPE_WRITE_CORE(v, g, idx, core_id)                                           CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT), 3, 4, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_ERR_TYPE_READ(r, p)                                                               RDP_FIELD_MREAD_8((uint8_t *)(p), 3, 4, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_ERR_TYPE_WRITE(v, p)                                                              RDP_FIELD_MWRITE_8((uint8_t *)(p), 3, 4, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_DISP_BB_ID_READ_G(r, g, idx)                                                      GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT), 2, 9, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_DISP_BB_ID_WRITE_G(v, g, idx)                                                     GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT), 2, 9, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_DISP_BB_ID_READ_CORE(r, g, idx, core_id)                                          CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT), 2, 9, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_DISP_BB_ID_WRITE_CORE(v, g, idx, core_id)                                         CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT), 2, 9, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_DISP_BB_ID_READ(r, p)                                                             RDP_FIELD_MREAD_16((uint8_t *)(p), 2, 9, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_DISP_BB_ID_WRITE(v, p)                                                            RDP_FIELD_MWRITE_16((uint8_t *)(p), 2, 9, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_IS_GDX_RX_READ_G(r, g, idx)                                                       GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 7, 1, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_IS_GDX_RX_WRITE_G(v, g, idx)                                                      GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 7, 1, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_IS_GDX_RX_READ_CORE(r, g, idx, core_id)                                           CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 7, 1, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_IS_GDX_RX_WRITE_CORE(v, g, idx, core_id)                                          CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 7, 1, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_IS_GDX_RX_READ(r, p)                                                              RDP_FIELD_MREAD_8((uint8_t *)(p) + 2, 7, 1, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_IS_GDX_RX_WRITE(v, p)                                                             RDP_FIELD_MWRITE_8((uint8_t *)(p) + 2, 7, 1, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_ERROR_READ_G(r, g, idx)                                                           GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 6, 1, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_ERROR_WRITE_G(v, g, idx)                                                          GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 6, 1, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_ERROR_READ_CORE(r, g, idx, core_id)                                               CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 6, 1, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_ERROR_WRITE_CORE(v, g, idx, core_id)                                              CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 6, 1, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_ERROR_READ(r, p)                                                                  RDP_FIELD_MREAD_8((uint8_t *)(p) + 2, 6, 1, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_ERROR_WRITE(v, p)                                                                 RDP_FIELD_MWRITE_8((uint8_t *)(p) + 2, 6, 1, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_INGRESS_CONG_READ_G(r, g, idx)                                                    GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 5, 1, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_INGRESS_CONG_WRITE_G(v, g, idx)                                                   GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 5, 1, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_INGRESS_CONG_READ_CORE(r, g, idx, core_id)                                        CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 5, 1, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_INGRESS_CONG_WRITE_CORE(v, g, idx, core_id)                                       CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 5, 1, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_INGRESS_CONG_READ(r, p)                                                           RDP_FIELD_MREAD_8((uint8_t *)(p) + 2, 5, 1, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_INGRESS_CONG_WRITE(v, p)                                                          RDP_FIELD_MWRITE_8((uint8_t *)(p) + 2, 5, 1, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_CONG_STATE_READ_G(r, g, idx)                                                      GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 3, 2, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_CONG_STATE_WRITE_G(v, g, idx)                                                     GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 3, 2, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_CONG_STATE_READ_CORE(r, g, idx, core_id)                                          CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 3, 2, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_CONG_STATE_WRITE_CORE(v, g, idx, core_id)                                         CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 3, 2, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_CONG_STATE_READ(r, p)                                                             RDP_FIELD_MREAD_8((uint8_t *)(p) + 2, 3, 2, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_CONG_STATE_WRITE(v, p)                                                            RDP_FIELD_MWRITE_8((uint8_t *)(p) + 2, 3, 2, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_CONG_IND_READ_G(r, g, idx)                                                        GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 1, 2, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_CONG_IND_WRITE_G(v, g, idx)                                                       GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 1, 2, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_CONG_IND_READ_CORE(r, g, idx, core_id)                                            CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 1, 2, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_CONG_IND_WRITE_CORE(v, g, idx, core_id)                                           CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 1, 2, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_CONG_IND_READ(r, p)                                                               RDP_FIELD_MREAD_8((uint8_t *)(p) + 2, 1, 2, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_CONG_IND_WRITE(v, p)                                                              RDP_FIELD_MWRITE_8((uint8_t *)(p) + 2, 1, 2, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_IS_WAN_READ_G(r, g, idx)                                                          GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 0, 1, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_IS_WAN_WRITE_G(v, g, idx)                                                         GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 0, 1, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_IS_WAN_READ_CORE(r, g, idx, core_id)                                              CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 0, 1, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_IS_WAN_WRITE_CORE(v, g, idx, core_id)                                             CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 2, 0, 1, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_IS_WAN_READ(r, p)                                                                 RDP_FIELD_MREAD_8((uint8_t *)(p) + 2, 0, 1, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_IS_WAN_WRITE(v, p)                                                                RDP_FIELD_MWRITE_8((uint8_t *)(p) + 2, 0, 1, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_SOURCE_PORT_READ_G(r, g, idx)                                                     GROUP_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 3, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_SOURCE_PORT_WRITE_G(v, g, idx)                                                    GROUP_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 3, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_SOURCE_PORT_READ_CORE(r, g, idx, core_id)                                         CORE_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 3, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_SOURCE_PORT_WRITE_CORE(v, g, idx, core_id)                                        CORE_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 3, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_SOURCE_PORT_READ(r, p)                                                            MREAD_8((uint8_t *)(p) + 3, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_SOURCE_PORT_WRITE(v, p)                                                           MWRITE_8((uint8_t *)(p) + 3, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_SERIAL_NUM_READ_G(r, g, idx)                                                      GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 4, 5, 11, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_SERIAL_NUM_WRITE_G(v, g, idx)                                                     GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 4, 5, 11, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_SERIAL_NUM_READ_CORE(r, g, idx, core_id)                                          CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 4, 5, 11, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_SERIAL_NUM_WRITE_CORE(v, g, idx, core_id)                                         CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 4, 5, 11, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_SERIAL_NUM_READ(r, p)                                                             RDP_FIELD_MREAD_16((uint8_t *)(p) + 4, 5, 11, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_SERIAL_NUM_WRITE(v, p)                                                            RDP_FIELD_MWRITE_16((uint8_t *)(p) + 4, 5, 11, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 4, 14, 7, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 4, 14, 7, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 4, 14, 7, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 4, 14, 7, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_READ(r, p)                                       RDP_FIELD_MREAD_32((uint8_t *)(p) + 4, 14, 7, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_WRITE(v, p)                                      RDP_FIELD_MWRITE_32((uint8_t *)(p) + 4, 14, 7, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_BN1_LAST_READ_G(r, g, idx)                                                        GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 6, 0, 14, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_BN1_LAST_WRITE_G(v, g, idx)                                                       GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 6, 0, 14, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_BN1_LAST_READ_CORE(r, g, idx, core_id)                                            CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 6, 0, 14, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_BN1_LAST_WRITE_CORE(v, g, idx, core_id)                                           CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 6, 0, 14, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_BN1_LAST_READ(r, p)                                                               RDP_FIELD_MREAD_16((uint8_t *)(p) + 6, 0, 14, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_BN1_LAST_WRITE(v, p)                                                              RDP_FIELD_MWRITE_16((uint8_t *)(p) + 6, 0, 14, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_PD_WORD2_READ_G(r, g, idx)                                                        GROUP_MREAD_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_PD_WORD2_WRITE_G(v, g, idx)                                                       GROUP_MWRITE_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_PD_WORD2_READ_CORE(r, g, idx, core_id)                                            CORE_MREAD_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_PD_WORD2_WRITE_CORE(v, g, idx, core_id)                                           CORE_MWRITE_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_PD_WORD2_READ(r, p)                                                               MREAD_32((uint8_t *)(p) + 8, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_PD_WORD2_WRITE(v, p)                                                              MWRITE_32((uint8_t *)(p) + 8, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_RX_TX_SN_400G_REORDER_READ_G(r, g, idx)                                           GROUP_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_RX_TX_SN_400G_REORDER_WRITE_G(v, g, idx)                                          GROUP_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_RX_TX_SN_400G_REORDER_READ_CORE(r, g, idx, core_id)                               CORE_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_RX_TX_SN_400G_REORDER_WRITE_CORE(v, g, idx, core_id)                              CORE_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_RX_TX_SN_400G_REORDER_READ(r, p)                                                  MREAD_16((uint8_t *)(p) + 8, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_RX_TX_SN_400G_REORDER_WRITE(v, p)                                                 MWRITE_16((uint8_t *)(p) + 8, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_PACKET_LENGTH_READ_G(r, g, idx)                                                   GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 10, 0, 14, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_PACKET_LENGTH_WRITE_G(v, g, idx)                                                  GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 10, 0, 14, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_PACKET_LENGTH_READ_CORE(r, g, idx, core_id)                                       CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 10, 0, 14, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_PACKET_LENGTH_WRITE_CORE(v, g, idx, core_id)                                      CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 10, 0, 14, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_PACKET_LENGTH_READ(r, p)                                                          RDP_FIELD_MREAD_16((uint8_t *)(p) + 10, 0, 14, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_PACKET_LENGTH_WRITE(v, p)                                                         RDP_FIELD_MWRITE_16((uint8_t *)(p) + 10, 0, 14, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_PD_TYPE_READ_G(r, g, idx)                                                         GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, 6, 2, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_PD_TYPE_WRITE_G(v, g, idx)                                                        GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, 6, 2, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_PD_TYPE_READ_CORE(r, g, idx, core_id)                                             CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, 6, 2, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_PD_TYPE_WRITE_CORE(v, g, idx, core_id)                                            CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, 6, 2, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_PD_TYPE_READ(r, p)                                                                RDP_FIELD_MREAD_8((uint8_t *)(p) + 8, 6, 2, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_PD_TYPE_WRITE(v, p)                                                               RDP_FIELD_MWRITE_8((uint8_t *)(p) + 8, 6, 2, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_SSID_READ_G(r, g, idx)                                                            GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, 2, 4, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_SSID_WRITE_G(v, g, idx)                                                           GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, 2, 4, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_SSID_READ_CORE(r, g, idx, core_id)                                                CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, 2, 4, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_SSID_WRITE_CORE(v, g, idx, core_id)                                               CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, 2, 4, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_SSID_READ(r, p)                                                                   RDP_FIELD_MREAD_8((uint8_t *)(p) + 8, 2, 4, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_SSID_WRITE(v, p)                                                                  RDP_FIELD_MWRITE_8((uint8_t *)(p) + 8, 2, 4, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_WLAN_TID_READ_G(r, g, idx)                                                        GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, 7, 3, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_WLAN_TID_WRITE_G(v, g, idx)                                                       GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, 7, 3, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_WLAN_TID_READ_CORE(r, g, idx, core_id)                                            CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, 7, 3, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_WLAN_TID_WRITE_CORE(v, g, idx, core_id)                                           CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, 7, 3, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_WLAN_TID_READ(r, p)                                                               RDP_FIELD_MREAD_16((uint8_t *)(p) + 8, 7, 3, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_WLAN_TID_WRITE(v, p)                                                              RDP_FIELD_MWRITE_16((uint8_t *)(p) + 8, 7, 3, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_RSRV_PLEN_READ_G(r, g, idx)                                                       GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 10, 0, 14, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_RSRV_PLEN_WRITE_G(v, g, idx)                                                      GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 10, 0, 14, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_RSRV_PLEN_READ_CORE(r, g, idx, core_id)                                           CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 10, 0, 14, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_RSRV_PLEN_WRITE_CORE(v, g, idx, core_id)                                          CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 10, 0, 14, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_RSRV_PLEN_READ(r, p)                                                              RDP_FIELD_MREAD_16((uint8_t *)(p) + 10, 0, 14, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_RSRV_PLEN_WRITE(v, p)                                                             RDP_FIELD_MWRITE_16((uint8_t *)(p) + 10, 0, 14, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_RX_GDX_IDX_READ_G(r, g, idx)                                                      GROUP_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_RX_GDX_IDX_WRITE_G(v, g, idx)                                                     GROUP_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_RX_GDX_IDX_READ_CORE(r, g, idx, core_id)                                          CORE_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_RX_GDX_IDX_WRITE_CORE(v, g, idx, core_id)                                         CORE_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 8, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_RX_GDX_IDX_READ(r, p)                                                             MREAD_16((uint8_t *)(p) + 8, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_RX_GDX_IDX_WRITE(v, p)                                                            MWRITE_16((uint8_t *)(p) + 8, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_PD_WORD3_READ_G(r, g, idx)                                                        GROUP_MREAD_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_PD_WORD3_WRITE_G(v, g, idx)                                                       GROUP_MWRITE_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_PD_WORD3_READ_CORE(r, g, idx, core_id)                                            CORE_MREAD_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_PD_WORD3_WRITE_CORE(v, g, idx, core_id)                                           CORE_MWRITE_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_PD_WORD3_READ(r, p)                                                               MREAD_32((uint8_t *)(p) + 12, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_PD_WORD3_WRITE(v, p)                                                              MWRITE_32((uint8_t *)(p) + 12, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_ING_MCAST_COPY_READ_G(r, g, idx)                                                  GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 6, 1, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_ING_MCAST_COPY_WRITE_G(v, g, idx)                                                 GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 6, 1, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_ING_MCAST_COPY_READ_CORE(r, g, idx, core_id)                                      CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 6, 1, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_ING_MCAST_COPY_WRITE_CORE(v, g, idx, core_id)                                     CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 6, 1, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_ING_MCAST_COPY_READ(r, p)                                                         RDP_FIELD_MREAD_8((uint8_t *)(p) + 12, 6, 1, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_ING_MCAST_COPY_WRITE(v, p)                                                        RDP_FIELD_MWRITE_8((uint8_t *)(p) + 12, 6, 1, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_DISP_VIQ_READ_G(r, g, idx)                                                        GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 2, 4, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_DISP_VIQ_WRITE_G(v, g, idx)                                                       GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 2, 4, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_DISP_VIQ_READ_CORE(r, g, idx, core_id)                                            CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 2, 4, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_DISP_VIQ_WRITE_CORE(v, g, idx, core_id)                                           CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 2, 4, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_DISP_VIQ_READ(r, p)                                                               RDP_FIELD_MREAD_8((uint8_t *)(p) + 12, 2, 4, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_DISP_VIQ_WRITE(v, p)                                                              RDP_FIELD_MWRITE_8((uint8_t *)(p) + 12, 2, 4, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_ING_CH_READ_G(r, g, idx)                                                          GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 6, 4, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_ING_CH_WRITE_G(v, g, idx)                                                         GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 6, 4, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_ING_CH_READ_CORE(r, g, idx, core_id)                                              CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 6, 4, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_ING_CH_WRITE_CORE(v, g, idx, core_id)                                             CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 6, 4, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_ING_CH_READ(r, p)                                                                 RDP_FIELD_MREAD_16((uint8_t *)(p) + 12, 6, 4, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_ING_CH_WRITE(v, p)                                                                RDP_FIELD_MWRITE_16((uint8_t *)(p) + 12, 6, 4, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_SOP_OFFSET_READ_G(r, g, idx)                                                      GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 15, 7, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_SOP_OFFSET_WRITE_G(v, g, idx)                                                     GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 15, 7, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_SOP_OFFSET_READ_CORE(r, g, idx, core_id)                                          CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 15, 7, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_SOP_OFFSET_WRITE_CORE(v, g, idx, core_id)                                         CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 15, 7, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_SOP_OFFSET_READ(r, p)                                                             RDP_FIELD_MREAD_32((uint8_t *)(p) + 12, 15, 7, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_SOP_OFFSET_WRITE(v, p)                                                            RDP_FIELD_MWRITE_32((uint8_t *)(p) + 12, 15, 7, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_BN0_FIRST_READ_G(r, g, idx)                                                       GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 14, 0, 14, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_BN0_FIRST_WRITE_G(v, g, idx)                                                      GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 14, 0, 14, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_BN0_FIRST_READ_CORE(r, g, idx, core_id)                                           CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 14, 0, 14, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_BN0_FIRST_WRITE_CORE(v, g, idx, core_id)                                          CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 14, 0, 14, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_BN0_FIRST_READ(r, p)                                                              RDP_FIELD_MREAD_16((uint8_t *)(p) + 14, 0, 14, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_BN0_FIRST_WRITE(v, p)                                                             RDP_FIELD_MWRITE_16((uint8_t *)(p) + 14, 0, 14, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_SOP_FPM_READ_G(r, g, idx)                                                         GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 6, 10, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_SOP_FPM_WRITE_G(v, g, idx)                                                        GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 6, 10, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_SOP_FPM_READ_CORE(r, g, idx, core_id)                                             CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 6, 10, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_SOP_FPM_WRITE_CORE(v, g, idx, core_id)                                            CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 6, 10, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_SOP_FPM_READ(r, p)                                                                RDP_FIELD_MREAD_16((uint8_t *)(p) + 12, 6, 10, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_SOP_FPM_WRITE(v, p)                                                               RDP_FIELD_MWRITE_16((uint8_t *)(p) + 12, 6, 10, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_QM_US_OR_DS_READ_G(r, g, idx)                                                     GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 13, 5, 1, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_QM_US_OR_DS_WRITE_G(v, g, idx)                                                    GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 13, 5, 1, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_QM_US_OR_DS_READ_CORE(r, g, idx, core_id)                                         CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 13, 5, 1, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_QM_US_OR_DS_WRITE_CORE(v, g, idx, core_id)                                        CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 13, 5, 1, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_QM_US_OR_DS_READ(r, p)                                                            RDP_FIELD_MREAD_8((uint8_t *)(p) + 13, 5, 1, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_QM_US_OR_DS_WRITE(v, p)                                                           RDP_FIELD_MWRITE_8((uint8_t *)(p) + 13, 5, 1, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_BN_FPM_POOL_READ_G(r, g, idx)                                                     GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 13, 3, 2, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_BN_FPM_POOL_WRITE_G(v, g, idx)                                                    GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 13, 3, 2, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_BN_FPM_POOL_READ_CORE(r, g, idx, core_id)                                         CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 13, 3, 2, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_BN_FPM_POOL_WRITE_CORE(v, g, idx, core_id)                                        CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 13, 3, 2, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_BN_FPM_POOL_READ(r, p)                                                            RDP_FIELD_MREAD_8((uint8_t *)(p) + 13, 3, 2, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_BN_FPM_POOL_WRITE(v, p)                                                           RDP_FIELD_MWRITE_8((uint8_t *)(p) + 13, 3, 2, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_BN_FPM_READ_G(r, g, idx)                                                          GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 0, 19, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_BN_FPM_WRITE_G(v, g, idx)                                                         GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 0, 19, (v))
#define RDD_PROCESSING_RX_DESCRIPTOR_BN_FPM_READ_CORE(r, g, idx, core_id)                                              CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 0, 19, (r), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_BN_FPM_WRITE_CORE(v, g, idx, core_id)                                             CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(PROCESSING_RX_DESCRIPTOR_STRUCT) + 12, 0, 19, (v), core_id)
#define RDD_PROCESSING_RX_DESCRIPTOR_BN_FPM_READ(r, p)                                                                 RDP_FIELD_MREAD_32((uint8_t *)(p) + 12, 0, 19, (r))
#define RDD_PROCESSING_RX_DESCRIPTOR_BN_FPM_WRITE(v, p)                                                                RDP_FIELD_MWRITE_32((uint8_t *)(p) + 12, 0, 19, (v))
/* <<<PROCESSING_RX_DESCRIPTOR_STRUCT */


/* >>>PROCESSING_TX_DESCRIPTOR_STRUCT */
typedef union
    {
    uint8_t word_8[16];
    uint16_t word_16[8];
    uint32_t word_32[4];
    uint64_t dword_64[2];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
	/* Union WORD 0 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	requeue                         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	truncated                       	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	ecn_capable                     	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	dont_agg                        	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	multicast_first_copy            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	multicast_packet_copy           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	force_copy                      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	priority                        	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	color                           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	first_level_q                   	:15	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	mirror_packet                   	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	ing_port_id                     	:6	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
	/* Union WORD 1 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	serial_num                      	:11	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	header_number_number_of_sbpm_bns	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	bn1_last                        	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
	/* Union WORD 2 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	pd_word2                        	; /* This is a field union */
		};
		/* Sub Union 1 */
		struct{
        uint32_t	ingress_multicast_3rd                     	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	dont_inc_sn                               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	rx_tx_sn_400g_reorder                     	:16	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	packet_length                             	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
		};
		/* Sub Union 2 */
		struct{
        uint32_t	pd_type                                   	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	ssid                                      	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	wlan_tid                                  	:3	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	reserved_32                               	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	gdx_rx_dma_done                           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	rsrv_plen                                 	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
		};
	};
	/* Union WORD 3 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	pd_word3                        	; /* This is a field union */
		};
		/* Sub Union 1 */
		struct{
        uint32_t	drop                                      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	ing_mcast_copy                            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	disp_viq                                  	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	ing_ch                                    	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	sop                                       	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	headroom_select                           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	bn0_first                                 	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
		};
		/* Sub Union 2 */
		struct{
        uint32_t	sop_fpm                                   	:10	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	qm_us_or_ds                               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	bn_fpm_pool                               	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	bn_fpm_num                                	:19	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
		};
		/* Sub Union 3 */
		struct{
        uint32_t	reserved1                                 	:11	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	bn_fpm                                    	:21	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
		};
	};
#else
	/* Union WORD 0 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	ing_port_id                     	:6	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	mirror_packet                   	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	first_level_q                   	:15	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	color                           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	priority                        	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	force_copy                      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	multicast_packet_copy           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	multicast_first_copy            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	dont_agg                        	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	ecn_capable                     	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	truncated                       	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	requeue                         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
	/* Union WORD 1 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	bn1_last                        	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	header_number_number_of_sbpm_bns	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	serial_num                      	:11	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
	/* Union WORD 2 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	pd_word2                        	; /* This is a field union */
		};
		/* Sub Union 1 */
		struct{
        uint32_t	packet_length                             	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	rx_tx_sn_400g_reorder                     	:16	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	dont_inc_sn                               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	ingress_multicast_3rd                     	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
		};
		/* Sub Union 2 */
		struct{
        uint32_t	rsrv_plen                                 	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	gdx_rx_dma_done                           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	reserved_32                               	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	wlan_tid                                  	:3	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	ssid                                      	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
        uint32_t	pd_type                                   	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word2 union */
		};
	};
	/* Union WORD 3 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	pd_word3                        	; /* This is a field union */
		};
		/* Sub Union 1 */
		struct{
        uint32_t	bn0_first                                 	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	headroom_select                           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	sop                                       	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	ing_ch                                    	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	disp_viq                                  	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	ing_mcast_copy                            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	drop                                      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
		};
		/* Sub Union 2 */
		struct{
        uint32_t	bn_fpm_num                                	:19	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	bn_fpm_pool                               	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	qm_us_or_ds                               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	sop_fpm                                   	:10	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
		};
		/* Sub Union 3 */
		struct{
        uint32_t	bn_fpm                                    	:21	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
        uint32_t	reserved1                                 	:11	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of pd_word3 union */
		};
	};
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(8))) PROCESSING_TX_DESCRIPTOR_STRUCT;

#define RDD_PROCESSING_TX_DESCRIPTOR_REQUEUE_READ_G(r, g, idx)                                                         GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 7, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_REQUEUE_WRITE_G(v, g, idx)                                                        GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 7, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_REQUEUE_READ_CORE(r, g, idx, core_id)                                             CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 7, 1, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_REQUEUE_WRITE_CORE(v, g, idx, core_id)                                            CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 7, 1, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_REQUEUE_READ(r, p)                                                                RDP_FIELD_MREAD_8((uint8_t *)(p), 7, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_REQUEUE_WRITE(v, p)                                                               RDP_FIELD_MWRITE_8((uint8_t *)(p), 7, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_TRUNCATED_READ_G(r, g, idx)                                                       GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 6, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_TRUNCATED_WRITE_G(v, g, idx)                                                      GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 6, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_TRUNCATED_READ_CORE(r, g, idx, core_id)                                           CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 6, 1, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_TRUNCATED_WRITE_CORE(v, g, idx, core_id)                                          CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 6, 1, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_TRUNCATED_READ(r, p)                                                              RDP_FIELD_MREAD_8((uint8_t *)(p), 6, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_TRUNCATED_WRITE(v, p)                                                             RDP_FIELD_MWRITE_8((uint8_t *)(p), 6, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_ECN_CAPABLE_READ_G(r, g, idx)                                                     GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 5, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_ECN_CAPABLE_WRITE_G(v, g, idx)                                                    GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 5, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_ECN_CAPABLE_READ_CORE(r, g, idx, core_id)                                         CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 5, 1, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_ECN_CAPABLE_WRITE_CORE(v, g, idx, core_id)                                        CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 5, 1, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_ECN_CAPABLE_READ(r, p)                                                            RDP_FIELD_MREAD_8((uint8_t *)(p), 5, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_ECN_CAPABLE_WRITE(v, p)                                                           RDP_FIELD_MWRITE_8((uint8_t *)(p), 5, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_DONT_AGG_READ_G(r, g, idx)                                                        GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 4, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_DONT_AGG_WRITE_G(v, g, idx)                                                       GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 4, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_DONT_AGG_READ_CORE(r, g, idx, core_id)                                            CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 4, 1, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_DONT_AGG_WRITE_CORE(v, g, idx, core_id)                                           CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 4, 1, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_DONT_AGG_READ(r, p)                                                               RDP_FIELD_MREAD_8((uint8_t *)(p), 4, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_DONT_AGG_WRITE(v, p)                                                              RDP_FIELD_MWRITE_8((uint8_t *)(p), 4, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_MULTICAST_FIRST_COPY_READ_G(r, g, idx)                                            GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 3, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_MULTICAST_FIRST_COPY_WRITE_G(v, g, idx)                                           GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 3, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_MULTICAST_FIRST_COPY_READ_CORE(r, g, idx, core_id)                                CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 3, 1, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_MULTICAST_FIRST_COPY_WRITE_CORE(v, g, idx, core_id)                               CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 3, 1, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_MULTICAST_FIRST_COPY_READ(r, p)                                                   RDP_FIELD_MREAD_8((uint8_t *)(p), 3, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_MULTICAST_FIRST_COPY_WRITE(v, p)                                                  RDP_FIELD_MWRITE_8((uint8_t *)(p), 3, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_MULTICAST_PACKET_COPY_READ_G(r, g, idx)                                           GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 2, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_MULTICAST_PACKET_COPY_WRITE_G(v, g, idx)                                          GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 2, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_MULTICAST_PACKET_COPY_READ_CORE(r, g, idx, core_id)                               CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 2, 1, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_MULTICAST_PACKET_COPY_WRITE_CORE(v, g, idx, core_id)                              CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 2, 1, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_MULTICAST_PACKET_COPY_READ(r, p)                                                  RDP_FIELD_MREAD_8((uint8_t *)(p), 2, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_MULTICAST_PACKET_COPY_WRITE(v, p)                                                 RDP_FIELD_MWRITE_8((uint8_t *)(p), 2, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_FORCE_COPY_READ_G(r, g, idx)                                                      GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 1, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_FORCE_COPY_WRITE_G(v, g, idx)                                                     GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 1, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_FORCE_COPY_READ_CORE(r, g, idx, core_id)                                          CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 1, 1, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_FORCE_COPY_WRITE_CORE(v, g, idx, core_id)                                         CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 1, 1, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_FORCE_COPY_READ(r, p)                                                             RDP_FIELD_MREAD_8((uint8_t *)(p), 1, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_FORCE_COPY_WRITE(v, p)                                                            RDP_FIELD_MWRITE_8((uint8_t *)(p), 1, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_PRIORITY_READ_G(r, g, idx)                                                        GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 7, 2, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_PRIORITY_WRITE_G(v, g, idx)                                                       GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 7, 2, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_PRIORITY_READ_CORE(r, g, idx, core_id)                                            CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 7, 2, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_PRIORITY_WRITE_CORE(v, g, idx, core_id)                                           CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT), 7, 2, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_PRIORITY_READ(r, p)                                                               RDP_FIELD_MREAD_16((uint8_t *)(p), 7, 2, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_PRIORITY_WRITE(v, p)                                                              RDP_FIELD_MWRITE_16((uint8_t *)(p), 7, 2, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_COLOR_READ_G(r, g, idx)                                                           GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 1, 6, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_COLOR_WRITE_G(v, g, idx)                                                          GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 1, 6, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_COLOR_READ_CORE(r, g, idx, core_id)                                               CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 1, 6, 1, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_COLOR_WRITE_CORE(v, g, idx, core_id)                                              CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 1, 6, 1, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_COLOR_READ(r, p)                                                                  RDP_FIELD_MREAD_8((uint8_t *)(p) + 1, 6, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_COLOR_WRITE(v, p)                                                                 RDP_FIELD_MWRITE_8((uint8_t *)(p) + 1, 6, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_FIRST_LEVEL_Q_READ_G(r, g, idx)                                                   GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 0, 7, 15, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_FIRST_LEVEL_Q_WRITE_G(v, g, idx)                                                  GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 0, 7, 15, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_FIRST_LEVEL_Q_READ_CORE(r, g, idx, core_id)                                       CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 0, 7, 15, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_FIRST_LEVEL_Q_WRITE_CORE(v, g, idx, core_id)                                      CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 0, 7, 15, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_FIRST_LEVEL_Q_READ(r, p)                                                          RDP_FIELD_MREAD_32((uint8_t *)(p) + 0, 7, 15, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_FIRST_LEVEL_Q_WRITE(v, p)                                                         RDP_FIELD_MWRITE_32((uint8_t *)(p) + 0, 7, 15, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_MIRROR_PACKET_READ_G(r, g, idx)                                                   GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 3, 6, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_MIRROR_PACKET_WRITE_G(v, g, idx)                                                  GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 3, 6, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_MIRROR_PACKET_READ_CORE(r, g, idx, core_id)                                       CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 3, 6, 1, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_MIRROR_PACKET_WRITE_CORE(v, g, idx, core_id)                                      CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 3, 6, 1, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_MIRROR_PACKET_READ(r, p)                                                          RDP_FIELD_MREAD_8((uint8_t *)(p) + 3, 6, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_MIRROR_PACKET_WRITE(v, p)                                                         RDP_FIELD_MWRITE_8((uint8_t *)(p) + 3, 6, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_ING_PORT_ID_READ_G(r, g, idx)                                                     GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 3, 0, 6, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_ING_PORT_ID_WRITE_G(v, g, idx)                                                    GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 3, 0, 6, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_ING_PORT_ID_READ_CORE(r, g, idx, core_id)                                         CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 3, 0, 6, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_ING_PORT_ID_WRITE_CORE(v, g, idx, core_id)                                        CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 3, 0, 6, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_ING_PORT_ID_READ(r, p)                                                            RDP_FIELD_MREAD_8((uint8_t *)(p) + 3, 0, 6, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_ING_PORT_ID_WRITE(v, p)                                                           RDP_FIELD_MWRITE_8((uint8_t *)(p) + 3, 0, 6, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_SERIAL_NUM_READ_G(r, g, idx)                                                      GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 4, 5, 11, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_SERIAL_NUM_WRITE_G(v, g, idx)                                                     GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 4, 5, 11, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_SERIAL_NUM_READ_CORE(r, g, idx, core_id)                                          CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 4, 5, 11, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_SERIAL_NUM_WRITE_CORE(v, g, idx, core_id)                                         CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 4, 5, 11, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_SERIAL_NUM_READ(r, p)                                                             RDP_FIELD_MREAD_16((uint8_t *)(p) + 4, 5, 11, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_SERIAL_NUM_WRITE(v, p)                                                            RDP_FIELD_MWRITE_16((uint8_t *)(p) + 4, 5, 11, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 4, 14, 7, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 4, 14, 7, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 4, 14, 7, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 4, 14, 7, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_READ(r, p)                                       RDP_FIELD_MREAD_32((uint8_t *)(p) + 4, 14, 7, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_WRITE(v, p)                                      RDP_FIELD_MWRITE_32((uint8_t *)(p) + 4, 14, 7, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN1_LAST_READ_G(r, g, idx)                                                        GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 6, 0, 14, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN1_LAST_WRITE_G(v, g, idx)                                                       GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 6, 0, 14, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN1_LAST_READ_CORE(r, g, idx, core_id)                                            CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 6, 0, 14, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_BN1_LAST_WRITE_CORE(v, g, idx, core_id)                                           CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 6, 0, 14, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_BN1_LAST_READ(r, p)                                                               RDP_FIELD_MREAD_16((uint8_t *)(p) + 6, 0, 14, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN1_LAST_WRITE(v, p)                                                              RDP_FIELD_MWRITE_16((uint8_t *)(p) + 6, 0, 14, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_PD_WORD2_READ_G(r, g, idx)                                                        GROUP_MREAD_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_PD_WORD2_WRITE_G(v, g, idx)                                                       GROUP_MWRITE_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_PD_WORD2_READ_CORE(r, g, idx, core_id)                                            CORE_MREAD_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_PD_WORD2_WRITE_CORE(v, g, idx, core_id)                                           CORE_MWRITE_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_PD_WORD2_READ(r, p)                                                               MREAD_32((uint8_t *)(p) + 8, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_PD_WORD2_WRITE(v, p)                                                              MWRITE_32((uint8_t *)(p) + 8, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_INGRESS_MULTICAST_3RD_READ_G(r, g, idx)                                           GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 7, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_INGRESS_MULTICAST_3RD_WRITE_G(v, g, idx)                                          GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 7, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_INGRESS_MULTICAST_3RD_READ_CORE(r, g, idx, core_id)                               CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 7, 1, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_INGRESS_MULTICAST_3RD_WRITE_CORE(v, g, idx, core_id)                              CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 7, 1, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_INGRESS_MULTICAST_3RD_READ(r, p)                                                  RDP_FIELD_MREAD_8((uint8_t *)(p) + 8, 7, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_INGRESS_MULTICAST_3RD_WRITE(v, p)                                                 RDP_FIELD_MWRITE_8((uint8_t *)(p) + 8, 7, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_DONT_INC_SN_READ_G(r, g, idx)                                                     GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 6, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_DONT_INC_SN_WRITE_G(v, g, idx)                                                    GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 6, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_DONT_INC_SN_READ_CORE(r, g, idx, core_id)                                         CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 6, 1, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_DONT_INC_SN_WRITE_CORE(v, g, idx, core_id)                                        CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 6, 1, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_DONT_INC_SN_READ(r, p)                                                            RDP_FIELD_MREAD_8((uint8_t *)(p) + 8, 6, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_DONT_INC_SN_WRITE(v, p)                                                           RDP_FIELD_MWRITE_8((uint8_t *)(p) + 8, 6, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_RX_TX_SN_400G_REORDER_READ_G(r, g, idx)                                           GROUP_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_RX_TX_SN_400G_REORDER_WRITE_G(v, g, idx)                                          GROUP_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_RX_TX_SN_400G_REORDER_READ_CORE(r, g, idx, core_id)                               CORE_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_RX_TX_SN_400G_REORDER_WRITE_CORE(v, g, idx, core_id)                              CORE_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_RX_TX_SN_400G_REORDER_READ(r, p)                                                  MREAD_16((uint8_t *)(p) + 8, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_RX_TX_SN_400G_REORDER_WRITE(v, p)                                                 MWRITE_16((uint8_t *)(p) + 8, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_PACKET_LENGTH_READ_G(r, g, idx)                                                   GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 10, 0, 14, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_PACKET_LENGTH_WRITE_G(v, g, idx)                                                  GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 10, 0, 14, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_PACKET_LENGTH_READ_CORE(r, g, idx, core_id)                                       CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 10, 0, 14, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_PACKET_LENGTH_WRITE_CORE(v, g, idx, core_id)                                      CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 10, 0, 14, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_PACKET_LENGTH_READ(r, p)                                                          RDP_FIELD_MREAD_16((uint8_t *)(p) + 10, 0, 14, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_PACKET_LENGTH_WRITE(v, p)                                                         RDP_FIELD_MWRITE_16((uint8_t *)(p) + 10, 0, 14, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_PD_TYPE_READ_G(r, g, idx)                                                         GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 6, 2, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_PD_TYPE_WRITE_G(v, g, idx)                                                        GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 6, 2, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_PD_TYPE_READ_CORE(r, g, idx, core_id)                                             CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 6, 2, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_PD_TYPE_WRITE_CORE(v, g, idx, core_id)                                            CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 6, 2, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_PD_TYPE_READ(r, p)                                                                RDP_FIELD_MREAD_8((uint8_t *)(p) + 8, 6, 2, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_PD_TYPE_WRITE(v, p)                                                               RDP_FIELD_MWRITE_8((uint8_t *)(p) + 8, 6, 2, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_SSID_READ_G(r, g, idx)                                                            GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 2, 4, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_SSID_WRITE_G(v, g, idx)                                                           GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 2, 4, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_SSID_READ_CORE(r, g, idx, core_id)                                                CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 2, 4, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_SSID_WRITE_CORE(v, g, idx, core_id)                                               CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 2, 4, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_SSID_READ(r, p)                                                                   RDP_FIELD_MREAD_8((uint8_t *)(p) + 8, 2, 4, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_SSID_WRITE(v, p)                                                                  RDP_FIELD_MWRITE_8((uint8_t *)(p) + 8, 2, 4, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_WLAN_TID_READ_G(r, g, idx)                                                        GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 7, 3, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_WLAN_TID_WRITE_G(v, g, idx)                                                       GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 7, 3, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_WLAN_TID_READ_CORE(r, g, idx, core_id)                                            CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 7, 3, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_WLAN_TID_WRITE_CORE(v, g, idx, core_id)                                           CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 8, 7, 3, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_WLAN_TID_READ(r, p)                                                               RDP_FIELD_MREAD_16((uint8_t *)(p) + 8, 7, 3, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_WLAN_TID_WRITE(v, p)                                                              RDP_FIELD_MWRITE_16((uint8_t *)(p) + 8, 7, 3, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_GDX_RX_DMA_DONE_READ_G(r, g, idx)                                                 GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 10, 6, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_GDX_RX_DMA_DONE_WRITE_G(v, g, idx)                                                GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 10, 6, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_GDX_RX_DMA_DONE_READ_CORE(r, g, idx, core_id)                                     CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 10, 6, 1, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_GDX_RX_DMA_DONE_WRITE_CORE(v, g, idx, core_id)                                    CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 10, 6, 1, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_GDX_RX_DMA_DONE_READ(r, p)                                                        RDP_FIELD_MREAD_8((uint8_t *)(p) + 10, 6, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_GDX_RX_DMA_DONE_WRITE(v, p)                                                       RDP_FIELD_MWRITE_8((uint8_t *)(p) + 10, 6, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_RSRV_PLEN_READ_G(r, g, idx)                                                       GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 10, 0, 14, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_RSRV_PLEN_WRITE_G(v, g, idx)                                                      GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 10, 0, 14, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_RSRV_PLEN_READ_CORE(r, g, idx, core_id)                                           CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 10, 0, 14, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_RSRV_PLEN_WRITE_CORE(v, g, idx, core_id)                                          CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 10, 0, 14, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_RSRV_PLEN_READ(r, p)                                                              RDP_FIELD_MREAD_16((uint8_t *)(p) + 10, 0, 14, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_RSRV_PLEN_WRITE(v, p)                                                             RDP_FIELD_MWRITE_16((uint8_t *)(p) + 10, 0, 14, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_PD_WORD3_READ_G(r, g, idx)                                                        GROUP_MREAD_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_PD_WORD3_WRITE_G(v, g, idx)                                                       GROUP_MWRITE_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_PD_WORD3_READ_CORE(r, g, idx, core_id)                                            CORE_MREAD_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_PD_WORD3_WRITE_CORE(v, g, idx, core_id)                                           CORE_MWRITE_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_PD_WORD3_READ(r, p)                                                               MREAD_32((uint8_t *)(p) + 12, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_PD_WORD3_WRITE(v, p)                                                              MWRITE_32((uint8_t *)(p) + 12, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_DROP_READ_G(r, g, idx)                                                            GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 7, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_DROP_WRITE_G(v, g, idx)                                                           GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 7, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_DROP_READ_CORE(r, g, idx, core_id)                                                CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 7, 1, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_DROP_WRITE_CORE(v, g, idx, core_id)                                               CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 7, 1, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_DROP_READ(r, p)                                                                   RDP_FIELD_MREAD_8((uint8_t *)(p) + 12, 7, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_DROP_WRITE(v, p)                                                                  RDP_FIELD_MWRITE_8((uint8_t *)(p) + 12, 7, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_ING_MCAST_COPY_READ_G(r, g, idx)                                                  GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 6, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_ING_MCAST_COPY_WRITE_G(v, g, idx)                                                 GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 6, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_ING_MCAST_COPY_READ_CORE(r, g, idx, core_id)                                      CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 6, 1, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_ING_MCAST_COPY_WRITE_CORE(v, g, idx, core_id)                                     CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 6, 1, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_ING_MCAST_COPY_READ(r, p)                                                         RDP_FIELD_MREAD_8((uint8_t *)(p) + 12, 6, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_ING_MCAST_COPY_WRITE(v, p)                                                        RDP_FIELD_MWRITE_8((uint8_t *)(p) + 12, 6, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_DISP_VIQ_READ_G(r, g, idx)                                                        GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 2, 4, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_DISP_VIQ_WRITE_G(v, g, idx)                                                       GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 2, 4, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_DISP_VIQ_READ_CORE(r, g, idx, core_id)                                            CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 2, 4, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_DISP_VIQ_WRITE_CORE(v, g, idx, core_id)                                           CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 2, 4, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_DISP_VIQ_READ(r, p)                                                               RDP_FIELD_MREAD_8((uint8_t *)(p) + 12, 2, 4, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_DISP_VIQ_WRITE(v, p)                                                              RDP_FIELD_MWRITE_8((uint8_t *)(p) + 12, 2, 4, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_ING_CH_READ_G(r, g, idx)                                                          GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 6, 4, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_ING_CH_WRITE_G(v, g, idx)                                                         GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 6, 4, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_ING_CH_READ_CORE(r, g, idx, core_id)                                              CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 6, 4, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_ING_CH_WRITE_CORE(v, g, idx, core_id)                                             CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 6, 4, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_ING_CH_READ(r, p)                                                                 RDP_FIELD_MREAD_16((uint8_t *)(p) + 12, 6, 4, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_ING_CH_WRITE(v, p)                                                                RDP_FIELD_MWRITE_16((uint8_t *)(p) + 12, 6, 4, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_SOP_READ_G(r, g, idx)                                                             GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 15, 7, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_SOP_WRITE_G(v, g, idx)                                                            GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 15, 7, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_SOP_READ_CORE(r, g, idx, core_id)                                                 CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 15, 7, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_SOP_WRITE_CORE(v, g, idx, core_id)                                                CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 15, 7, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_SOP_READ(r, p)                                                                    RDP_FIELD_MREAD_32((uint8_t *)(p) + 12, 15, 7, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_SOP_WRITE(v, p)                                                                   RDP_FIELD_MWRITE_32((uint8_t *)(p) + 12, 15, 7, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_HEADROOM_SELECT_READ_G(r, g, idx)                                                 GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 14, 6, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_HEADROOM_SELECT_WRITE_G(v, g, idx)                                                GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 14, 6, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_HEADROOM_SELECT_READ_CORE(r, g, idx, core_id)                                     CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 14, 6, 1, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_HEADROOM_SELECT_WRITE_CORE(v, g, idx, core_id)                                    CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 14, 6, 1, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_HEADROOM_SELECT_READ(r, p)                                                        RDP_FIELD_MREAD_8((uint8_t *)(p) + 14, 6, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_HEADROOM_SELECT_WRITE(v, p)                                                       RDP_FIELD_MWRITE_8((uint8_t *)(p) + 14, 6, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN0_FIRST_READ_G(r, g, idx)                                                       GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 14, 0, 14, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN0_FIRST_WRITE_G(v, g, idx)                                                      GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 14, 0, 14, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN0_FIRST_READ_CORE(r, g, idx, core_id)                                           CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 14, 0, 14, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_BN0_FIRST_WRITE_CORE(v, g, idx, core_id)                                          CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 14, 0, 14, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_BN0_FIRST_READ(r, p)                                                              RDP_FIELD_MREAD_16((uint8_t *)(p) + 14, 0, 14, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN0_FIRST_WRITE(v, p)                                                             RDP_FIELD_MWRITE_16((uint8_t *)(p) + 14, 0, 14, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_SOP_FPM_READ_G(r, g, idx)                                                         GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 6, 10, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_SOP_FPM_WRITE_G(v, g, idx)                                                        GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 6, 10, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_SOP_FPM_READ_CORE(r, g, idx, core_id)                                             CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 6, 10, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_SOP_FPM_WRITE_CORE(v, g, idx, core_id)                                            CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 6, 10, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_SOP_FPM_READ(r, p)                                                                RDP_FIELD_MREAD_16((uint8_t *)(p) + 12, 6, 10, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_SOP_FPM_WRITE(v, p)                                                               RDP_FIELD_MWRITE_16((uint8_t *)(p) + 12, 6, 10, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_QM_US_OR_DS_READ_G(r, g, idx)                                                     GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 13, 5, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_QM_US_OR_DS_WRITE_G(v, g, idx)                                                    GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 13, 5, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_QM_US_OR_DS_READ_CORE(r, g, idx, core_id)                                         CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 13, 5, 1, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_QM_US_OR_DS_WRITE_CORE(v, g, idx, core_id)                                        CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 13, 5, 1, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_QM_US_OR_DS_READ(r, p)                                                            RDP_FIELD_MREAD_8((uint8_t *)(p) + 13, 5, 1, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_QM_US_OR_DS_WRITE(v, p)                                                           RDP_FIELD_MWRITE_8((uint8_t *)(p) + 13, 5, 1, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN_FPM_POOL_READ_G(r, g, idx)                                                     GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 13, 3, 2, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN_FPM_POOL_WRITE_G(v, g, idx)                                                    GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 13, 3, 2, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN_FPM_POOL_READ_CORE(r, g, idx, core_id)                                         CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 13, 3, 2, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_BN_FPM_POOL_WRITE_CORE(v, g, idx, core_id)                                        CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 13, 3, 2, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_BN_FPM_POOL_READ(r, p)                                                            RDP_FIELD_MREAD_8((uint8_t *)(p) + 13, 3, 2, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN_FPM_POOL_WRITE(v, p)                                                           RDP_FIELD_MWRITE_8((uint8_t *)(p) + 13, 3, 2, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN_FPM_NUM_READ_G(r, g, idx)                                                      GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 0, 19, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN_FPM_NUM_WRITE_G(v, g, idx)                                                     GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 0, 19, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN_FPM_NUM_READ_CORE(r, g, idx, core_id)                                          CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 0, 19, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_BN_FPM_NUM_WRITE_CORE(v, g, idx, core_id)                                         CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 0, 19, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_BN_FPM_NUM_READ(r, p)                                                             RDP_FIELD_MREAD_32((uint8_t *)(p) + 12, 0, 19, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN_FPM_NUM_WRITE(v, p)                                                            RDP_FIELD_MWRITE_32((uint8_t *)(p) + 12, 0, 19, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN_FPM_READ_G(r, g, idx)                                                          GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 0, 21, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN_FPM_WRITE_G(v, g, idx)                                                         GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 0, 21, (v))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN_FPM_READ_CORE(r, g, idx, core_id)                                              CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 0, 21, (r), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_BN_FPM_WRITE_CORE(v, g, idx, core_id)                                             CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(PROCESSING_TX_DESCRIPTOR_STRUCT) + 12, 0, 21, (v), core_id)
#define RDD_PROCESSING_TX_DESCRIPTOR_BN_FPM_READ(r, p)                                                                 RDP_FIELD_MREAD_32((uint8_t *)(p) + 12, 0, 21, (r))
#define RDD_PROCESSING_TX_DESCRIPTOR_BN_FPM_WRITE(v, p)                                                                RDP_FIELD_MWRITE_32((uint8_t *)(p) + 12, 0, 21, (v))
/* <<<PROCESSING_TX_DESCRIPTOR_STRUCT */


/* >>>BBH_TX_DESCRIPTOR_STRUCT */
typedef union
    {
    uint8_t word_8[8];
    uint16_t word_16[4];
    uint32_t word_32[2];
    uint64_t dword_64[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint32_t	pd_type            	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	fw_propietary      	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	timestamp          	:10	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	ecn_or_drop_is_aqm 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	mirror_indication  	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	packet_length      	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	drop_sop_offset_msb	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved_0         	:3	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	number_of_packets  	:6	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	qm_us_or_ds        	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved_1         	:6	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	sbn_or_fpm         	:15	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#else
        uint32_t	packet_length      	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	mirror_indication  	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	ecn_or_drop_is_aqm 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	timestamp          	:10	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	fw_propietary      	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	pd_type            	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	sbn_or_fpm         	:15	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved_1         	:6	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	qm_us_or_ds        	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	number_of_packets  	:6	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved_0         	:3	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	drop_sop_offset_msb	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(8))) BBH_TX_DESCRIPTOR_STRUCT;

#define RDD_BBH_TX_DESCRIPTOR_PD_TYPE_READ_G(r, g, idx)                                            GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT), 6, 2, (r))
#define RDD_BBH_TX_DESCRIPTOR_PD_TYPE_WRITE_G(v, g, idx)                                           GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT), 6, 2, (v))
#define RDD_BBH_TX_DESCRIPTOR_PD_TYPE_READ_CORE(r, g, idx, core_id)                                CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT), 6, 2, (r), core_id)
#define RDD_BBH_TX_DESCRIPTOR_PD_TYPE_WRITE_CORE(v, g, idx, core_id)                               CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT), 6, 2, (v), core_id)
#define RDD_BBH_TX_DESCRIPTOR_PD_TYPE_READ(r, p)                                                   RDP_FIELD_MREAD_8((uint8_t *)(p), 6, 2, (r))
#define RDD_BBH_TX_DESCRIPTOR_PD_TYPE_WRITE(v, p)                                                  RDP_FIELD_MWRITE_8((uint8_t *)(p), 6, 2, (v))
#define RDD_BBH_TX_DESCRIPTOR_FW_PROPIETARY_READ_G(r, g, idx)                                      GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT), 2, 4, (r))
#define RDD_BBH_TX_DESCRIPTOR_FW_PROPIETARY_WRITE_G(v, g, idx)                                     GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT), 2, 4, (v))
#define RDD_BBH_TX_DESCRIPTOR_FW_PROPIETARY_READ_CORE(r, g, idx, core_id)                          CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT), 2, 4, (r), core_id)
#define RDD_BBH_TX_DESCRIPTOR_FW_PROPIETARY_WRITE_CORE(v, g, idx, core_id)                         CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT), 2, 4, (v), core_id)
#define RDD_BBH_TX_DESCRIPTOR_FW_PROPIETARY_READ(r, p)                                             RDP_FIELD_MREAD_8((uint8_t *)(p), 2, 4, (r))
#define RDD_BBH_TX_DESCRIPTOR_FW_PROPIETARY_WRITE(v, p)                                            RDP_FIELD_MWRITE_8((uint8_t *)(p), 2, 4, (v))
#define RDD_BBH_TX_DESCRIPTOR_TIMESTAMP_READ_G(r, g, idx)                                          GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT), 0, 10, (r))
#define RDD_BBH_TX_DESCRIPTOR_TIMESTAMP_WRITE_G(v, g, idx)                                         GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT), 0, 10, (v))
#define RDD_BBH_TX_DESCRIPTOR_TIMESTAMP_READ_CORE(r, g, idx, core_id)                              CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT), 0, 10, (r), core_id)
#define RDD_BBH_TX_DESCRIPTOR_TIMESTAMP_WRITE_CORE(v, g, idx, core_id)                             CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT), 0, 10, (v), core_id)
#define RDD_BBH_TX_DESCRIPTOR_TIMESTAMP_READ(r, p)                                                 RDP_FIELD_MREAD_16((uint8_t *)(p), 0, 10, (r))
#define RDD_BBH_TX_DESCRIPTOR_TIMESTAMP_WRITE(v, p)                                                RDP_FIELD_MWRITE_16((uint8_t *)(p), 0, 10, (v))
#define RDD_BBH_TX_DESCRIPTOR_ECN_OR_DROP_IS_AQM_READ_G(r, g, idx)                                 GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 2, 7, 1, (r))
#define RDD_BBH_TX_DESCRIPTOR_ECN_OR_DROP_IS_AQM_WRITE_G(v, g, idx)                                GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 2, 7, 1, (v))
#define RDD_BBH_TX_DESCRIPTOR_ECN_OR_DROP_IS_AQM_READ_CORE(r, g, idx, core_id)                     CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 2, 7, 1, (r), core_id)
#define RDD_BBH_TX_DESCRIPTOR_ECN_OR_DROP_IS_AQM_WRITE_CORE(v, g, idx, core_id)                    CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 2, 7, 1, (v), core_id)
#define RDD_BBH_TX_DESCRIPTOR_ECN_OR_DROP_IS_AQM_READ(r, p)                                        RDP_FIELD_MREAD_8((uint8_t *)(p) + 2, 7, 1, (r))
#define RDD_BBH_TX_DESCRIPTOR_ECN_OR_DROP_IS_AQM_WRITE(v, p)                                       RDP_FIELD_MWRITE_8((uint8_t *)(p) + 2, 7, 1, (v))
#define RDD_BBH_TX_DESCRIPTOR_MIRROR_INDICATION_READ_G(r, g, idx)                                  GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 2, 6, 1, (r))
#define RDD_BBH_TX_DESCRIPTOR_MIRROR_INDICATION_WRITE_G(v, g, idx)                                 GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 2, 6, 1, (v))
#define RDD_BBH_TX_DESCRIPTOR_MIRROR_INDICATION_READ_CORE(r, g, idx, core_id)                      CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 2, 6, 1, (r), core_id)
#define RDD_BBH_TX_DESCRIPTOR_MIRROR_INDICATION_WRITE_CORE(v, g, idx, core_id)                     CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 2, 6, 1, (v), core_id)
#define RDD_BBH_TX_DESCRIPTOR_MIRROR_INDICATION_READ(r, p)                                         RDP_FIELD_MREAD_8((uint8_t *)(p) + 2, 6, 1, (r))
#define RDD_BBH_TX_DESCRIPTOR_MIRROR_INDICATION_WRITE(v, p)                                        RDP_FIELD_MWRITE_8((uint8_t *)(p) + 2, 6, 1, (v))
#define RDD_BBH_TX_DESCRIPTOR_PACKET_LENGTH_READ_G(r, g, idx)                                      GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 2, 0, 14, (r))
#define RDD_BBH_TX_DESCRIPTOR_PACKET_LENGTH_WRITE_G(v, g, idx)                                     GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 2, 0, 14, (v))
#define RDD_BBH_TX_DESCRIPTOR_PACKET_LENGTH_READ_CORE(r, g, idx, core_id)                          CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 2, 0, 14, (r), core_id)
#define RDD_BBH_TX_DESCRIPTOR_PACKET_LENGTH_WRITE_CORE(v, g, idx, core_id)                         CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 2, 0, 14, (v), core_id)
#define RDD_BBH_TX_DESCRIPTOR_PACKET_LENGTH_READ(r, p)                                             RDP_FIELD_MREAD_16((uint8_t *)(p) + 2, 0, 14, (r))
#define RDD_BBH_TX_DESCRIPTOR_PACKET_LENGTH_WRITE(v, p)                                            RDP_FIELD_MWRITE_16((uint8_t *)(p) + 2, 0, 14, (v))
#define RDD_BBH_TX_DESCRIPTOR_DROP_SOP_OFFSET_MSB_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 4, 7, 1, (r))
#define RDD_BBH_TX_DESCRIPTOR_DROP_SOP_OFFSET_MSB_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 4, 7, 1, (v))
#define RDD_BBH_TX_DESCRIPTOR_DROP_SOP_OFFSET_MSB_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 4, 7, 1, (r), core_id)
#define RDD_BBH_TX_DESCRIPTOR_DROP_SOP_OFFSET_MSB_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 4, 7, 1, (v), core_id)
#define RDD_BBH_TX_DESCRIPTOR_DROP_SOP_OFFSET_MSB_READ(r, p)                                       RDP_FIELD_MREAD_8((uint8_t *)(p) + 4, 7, 1, (r))
#define RDD_BBH_TX_DESCRIPTOR_DROP_SOP_OFFSET_MSB_WRITE(v, p)                                      RDP_FIELD_MWRITE_8((uint8_t *)(p) + 4, 7, 1, (v))
#define RDD_BBH_TX_DESCRIPTOR_NUMBER_OF_PACKETS_READ_G(r, g, idx)                                  GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 4, 6, 6, (r))
#define RDD_BBH_TX_DESCRIPTOR_NUMBER_OF_PACKETS_WRITE_G(v, g, idx)                                 GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 4, 6, 6, (v))
#define RDD_BBH_TX_DESCRIPTOR_NUMBER_OF_PACKETS_READ_CORE(r, g, idx, core_id)                      CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 4, 6, 6, (r), core_id)
#define RDD_BBH_TX_DESCRIPTOR_NUMBER_OF_PACKETS_WRITE_CORE(v, g, idx, core_id)                     CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 4, 6, 6, (v), core_id)
#define RDD_BBH_TX_DESCRIPTOR_NUMBER_OF_PACKETS_READ(r, p)                                         RDP_FIELD_MREAD_16((uint8_t *)(p) + 4, 6, 6, (r))
#define RDD_BBH_TX_DESCRIPTOR_NUMBER_OF_PACKETS_WRITE(v, p)                                        RDP_FIELD_MWRITE_16((uint8_t *)(p) + 4, 6, 6, (v))
#define RDD_BBH_TX_DESCRIPTOR_QM_US_OR_DS_READ_G(r, g, idx)                                        GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 5, 5, 1, (r))
#define RDD_BBH_TX_DESCRIPTOR_QM_US_OR_DS_WRITE_G(v, g, idx)                                       GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 5, 5, 1, (v))
#define RDD_BBH_TX_DESCRIPTOR_QM_US_OR_DS_READ_CORE(r, g, idx, core_id)                            CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 5, 5, 1, (r), core_id)
#define RDD_BBH_TX_DESCRIPTOR_QM_US_OR_DS_WRITE_CORE(v, g, idx, core_id)                           CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 5, 5, 1, (v), core_id)
#define RDD_BBH_TX_DESCRIPTOR_QM_US_OR_DS_READ(r, p)                                               RDP_FIELD_MREAD_8((uint8_t *)(p) + 5, 5, 1, (r))
#define RDD_BBH_TX_DESCRIPTOR_QM_US_OR_DS_WRITE(v, p)                                              RDP_FIELD_MWRITE_8((uint8_t *)(p) + 5, 5, 1, (v))
#define RDD_BBH_TX_DESCRIPTOR_SBN_OR_FPM_READ_G(r, g, idx)                                         GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 6, 0, 15, (r))
#define RDD_BBH_TX_DESCRIPTOR_SBN_OR_FPM_WRITE_G(v, g, idx)                                        GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 6, 0, 15, (v))
#define RDD_BBH_TX_DESCRIPTOR_SBN_OR_FPM_READ_CORE(r, g, idx, core_id)                             CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 6, 0, 15, (r), core_id)
#define RDD_BBH_TX_DESCRIPTOR_SBN_OR_FPM_WRITE_CORE(v, g, idx, core_id)                            CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(BBH_TX_DESCRIPTOR_STRUCT) + 6, 0, 15, (v), core_id)
#define RDD_BBH_TX_DESCRIPTOR_SBN_OR_FPM_READ(r, p)                                                RDP_FIELD_MREAD_16((uint8_t *)(p) + 6, 0, 15, (r))
#define RDD_BBH_TX_DESCRIPTOR_SBN_OR_FPM_WRITE(v, p)                                               RDP_FIELD_MWRITE_16((uint8_t *)(p) + 6, 0, 15, (v))
/* <<<BBH_TX_DESCRIPTOR_STRUCT */


/* >>>SBPM_ALLOC_REQUEST_STRUCT */
typedef union
    {
    uint8_t word_8[8];
    uint16_t word_16[4];
    uint32_t word_32[2];
    uint64_t dword_64[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint32_t	zero          	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	wakeup        	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved0     	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	task_num      	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1     	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	target_address	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved2     	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved3     	;
#else
        uint32_t	reserved2     	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	target_address	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1     	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	task_num      	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved0     	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	wakeup        	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	zero          	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved3     	;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(8))) SBPM_ALLOC_REQUEST_STRUCT;

#define RDD_SBPM_ALLOC_REQUEST_ZERO_READ_G(r, g, idx)                                          GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_ALLOC_REQUEST_STRUCT), 7, 1, (r))
#define RDD_SBPM_ALLOC_REQUEST_ZERO_WRITE_G(v, g, idx)                                         GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_ALLOC_REQUEST_STRUCT), 7, 1, (v))
#define RDD_SBPM_ALLOC_REQUEST_ZERO_READ_CORE(r, g, idx, core_id)                              CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_ALLOC_REQUEST_STRUCT), 7, 1, (r), core_id)
#define RDD_SBPM_ALLOC_REQUEST_ZERO_WRITE_CORE(v, g, idx, core_id)                             CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_ALLOC_REQUEST_STRUCT), 7, 1, (v), core_id)
#define RDD_SBPM_ALLOC_REQUEST_ZERO_READ(r, p)                                                 RDP_FIELD_MREAD_8((uint8_t *)(p), 7, 1, (r))
#define RDD_SBPM_ALLOC_REQUEST_ZERO_WRITE(v, p)                                                RDP_FIELD_MWRITE_8((uint8_t *)(p), 7, 1, (v))
#define RDD_SBPM_ALLOC_REQUEST_WAKEUP_READ_G(r, g, idx)                                        GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_ALLOC_REQUEST_STRUCT), 6, 1, (r))
#define RDD_SBPM_ALLOC_REQUEST_WAKEUP_WRITE_G(v, g, idx)                                       GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_ALLOC_REQUEST_STRUCT), 6, 1, (v))
#define RDD_SBPM_ALLOC_REQUEST_WAKEUP_READ_CORE(r, g, idx, core_id)                            CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_ALLOC_REQUEST_STRUCT), 6, 1, (r), core_id)
#define RDD_SBPM_ALLOC_REQUEST_WAKEUP_WRITE_CORE(v, g, idx, core_id)                           CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_ALLOC_REQUEST_STRUCT), 6, 1, (v), core_id)
#define RDD_SBPM_ALLOC_REQUEST_WAKEUP_READ(r, p)                                               RDP_FIELD_MREAD_8((uint8_t *)(p), 6, 1, (r))
#define RDD_SBPM_ALLOC_REQUEST_WAKEUP_WRITE(v, p)                                              RDP_FIELD_MWRITE_8((uint8_t *)(p), 6, 1, (v))
#define RDD_SBPM_ALLOC_REQUEST_TASK_NUM_READ_G(r, g, idx)                                      GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_ALLOC_REQUEST_STRUCT), 0, 4, (r))
#define RDD_SBPM_ALLOC_REQUEST_TASK_NUM_WRITE_G(v, g, idx)                                     GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_ALLOC_REQUEST_STRUCT), 0, 4, (v))
#define RDD_SBPM_ALLOC_REQUEST_TASK_NUM_READ_CORE(r, g, idx, core_id)                          CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_ALLOC_REQUEST_STRUCT), 0, 4, (r), core_id)
#define RDD_SBPM_ALLOC_REQUEST_TASK_NUM_WRITE_CORE(v, g, idx, core_id)                         CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_ALLOC_REQUEST_STRUCT), 0, 4, (v), core_id)
#define RDD_SBPM_ALLOC_REQUEST_TASK_NUM_READ(r, p)                                             RDP_FIELD_MREAD_8((uint8_t *)(p), 0, 4, (r))
#define RDD_SBPM_ALLOC_REQUEST_TASK_NUM_WRITE(v, p)                                            RDP_FIELD_MWRITE_8((uint8_t *)(p), 0, 4, (v))
#define RDD_SBPM_ALLOC_REQUEST_TARGET_ADDRESS_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(SBPM_ALLOC_REQUEST_STRUCT) + 0, 8, 12, (r))
#define RDD_SBPM_ALLOC_REQUEST_TARGET_ADDRESS_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(SBPM_ALLOC_REQUEST_STRUCT) + 0, 8, 12, (v))
#define RDD_SBPM_ALLOC_REQUEST_TARGET_ADDRESS_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(SBPM_ALLOC_REQUEST_STRUCT) + 0, 8, 12, (r), core_id)
#define RDD_SBPM_ALLOC_REQUEST_TARGET_ADDRESS_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(SBPM_ALLOC_REQUEST_STRUCT) + 0, 8, 12, (v), core_id)
#define RDD_SBPM_ALLOC_REQUEST_TARGET_ADDRESS_READ(r, p)                                       RDP_FIELD_MREAD_32((uint8_t *)(p) + 0, 8, 12, (r))
#define RDD_SBPM_ALLOC_REQUEST_TARGET_ADDRESS_WRITE(v, p)                                      RDP_FIELD_MWRITE_32((uint8_t *)(p) + 0, 8, 12, (v))
/* <<<SBPM_ALLOC_REQUEST_STRUCT */


/* >>>SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT */
typedef union
    {
    uint8_t word_8[8];
    uint16_t word_16[4];
    uint32_t word_32[2];
    uint64_t dword_64[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint32_t	mc_search      	:3	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	calc           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	sop_offset     	:10	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	plen           	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	packets_bns_msb	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	packets_bns_lsb	:3	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	second_bn_valid	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	second_bn      	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	head_bn        	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#else
        uint32_t	packets_bns_msb	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	plen           	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	sop_offset     	:10	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	calc           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	mc_search      	:3	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	head_bn        	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	second_bn      	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	second_bn_valid	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	packets_bns_lsb	:3	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(8))) SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT;

#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_MC_SEARCH_READ_G(r, g, idx)                                      GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT), 5, 3, (r))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_MC_SEARCH_WRITE_G(v, g, idx)                                     GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT), 5, 3, (v))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_MC_SEARCH_READ_CORE(r, g, idx, core_id)                          CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT), 5, 3, (r), core_id)
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_MC_SEARCH_WRITE_CORE(v, g, idx, core_id)                         CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT), 5, 3, (v), core_id)
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_MC_SEARCH_READ(r, p)                                             RDP_FIELD_MREAD_8((uint8_t *)(p), 5, 3, (r))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_MC_SEARCH_WRITE(v, p)                                            RDP_FIELD_MWRITE_8((uint8_t *)(p), 5, 3, (v))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_CALC_READ_G(r, g, idx)                                           GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT), 4, 1, (r))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_CALC_WRITE_G(v, g, idx)                                          GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT), 4, 1, (v))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_CALC_READ_CORE(r, g, idx, core_id)                               CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT), 4, 1, (r), core_id)
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_CALC_WRITE_CORE(v, g, idx, core_id)                              CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT), 4, 1, (v), core_id)
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_CALC_READ(r, p)                                                  RDP_FIELD_MREAD_8((uint8_t *)(p), 4, 1, (r))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_CALC_WRITE(v, p)                                                 RDP_FIELD_MWRITE_8((uint8_t *)(p), 4, 1, (v))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_SOP_OFFSET_READ_G(r, g, idx)                                     GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT), 2, 10, (r))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_SOP_OFFSET_WRITE_G(v, g, idx)                                    GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT), 2, 10, (v))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_SOP_OFFSET_READ_CORE(r, g, idx, core_id)                         CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT), 2, 10, (r), core_id)
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_SOP_OFFSET_WRITE_CORE(v, g, idx, core_id)                        CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT), 2, 10, (v), core_id)
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_SOP_OFFSET_READ(r, p)                                            RDP_FIELD_MREAD_16((uint8_t *)(p), 2, 10, (r))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_SOP_OFFSET_WRITE(v, p)                                           RDP_FIELD_MWRITE_16((uint8_t *)(p), 2, 10, (v))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_PLEN_READ_G(r, g, idx)                                           GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 0, 4, 14, (r))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_PLEN_WRITE_G(v, g, idx)                                          GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 0, 4, 14, (v))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_PLEN_READ_CORE(r, g, idx, core_id)                               CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 0, 4, 14, (r), core_id)
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_PLEN_WRITE_CORE(v, g, idx, core_id)                              CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 0, 4, 14, (v), core_id)
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_PLEN_READ(r, p)                                                  RDP_FIELD_MREAD_32((uint8_t *)(p) + 0, 4, 14, (r))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_PLEN_WRITE(v, p)                                                 RDP_FIELD_MWRITE_32((uint8_t *)(p) + 0, 4, 14, (v))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_MSB_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 3, 0, 4, (r))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_MSB_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 3, 0, 4, (v))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_MSB_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 3, 0, 4, (r), core_id)
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_MSB_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 3, 0, 4, (v), core_id)
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_MSB_READ(r, p)                                       RDP_FIELD_MREAD_8((uint8_t *)(p) + 3, 0, 4, (r))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_MSB_WRITE(v, p)                                      RDP_FIELD_MWRITE_8((uint8_t *)(p) + 3, 0, 4, (v))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_LSB_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 4, 5, 3, (r))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_LSB_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 4, 5, 3, (v))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_LSB_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 4, 5, 3, (r), core_id)
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_LSB_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 4, 5, 3, (v), core_id)
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_LSB_READ(r, p)                                       RDP_FIELD_MREAD_8((uint8_t *)(p) + 4, 5, 3, (r))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_LSB_WRITE(v, p)                                      RDP_FIELD_MWRITE_8((uint8_t *)(p) + 4, 5, 3, (v))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_VALID_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 4, 4, 1, (r))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_VALID_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 4, 4, 1, (v))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_VALID_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 4, 4, 1, (r), core_id)
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_VALID_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 4, 4, 1, (v), core_id)
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_VALID_READ(r, p)                                       RDP_FIELD_MREAD_8((uint8_t *)(p) + 4, 4, 1, (r))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_VALID_WRITE(v, p)                                      RDP_FIELD_MWRITE_8((uint8_t *)(p) + 4, 4, 1, (v))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_READ_G(r, g, idx)                                      GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 4, 14, 14, (r))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_WRITE_G(v, g, idx)                                     GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 4, 14, 14, (v))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_READ_CORE(r, g, idx, core_id)                          CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 4, 14, 14, (r), core_id)
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_WRITE_CORE(v, g, idx, core_id)                         CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 4, 14, 14, (v), core_id)
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_READ(r, p)                                             RDP_FIELD_MREAD_32((uint8_t *)(p) + 4, 14, 14, (r))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_WRITE(v, p)                                            RDP_FIELD_MWRITE_32((uint8_t *)(p) + 4, 14, 14, (v))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_HEAD_BN_READ_G(r, g, idx)                                        GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 6, 0, 14, (r))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_HEAD_BN_WRITE_G(v, g, idx)                                       GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 6, 0, 14, (v))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_HEAD_BN_READ_CORE(r, g, idx, core_id)                            CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 6, 0, 14, (r), core_id)
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_HEAD_BN_WRITE_CORE(v, g, idx, core_id)                           CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT) + 6, 0, 14, (v), core_id)
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_HEAD_BN_READ(r, p)                                               RDP_FIELD_MREAD_16((uint8_t *)(p) + 6, 0, 14, (r))
#define RDD_SBPM_FREE_WO_CONTEXT_REQUEST_HEAD_BN_WRITE(v, p)                                              RDP_FIELD_MWRITE_16((uint8_t *)(p) + 6, 0, 14, (v))
/* <<<SBPM_FREE_WO_CONTEXT_REQUEST_STRUCT */


/* >>>SBPM_CONNECT_REQUEST_STRUCT */
typedef union
    {
    uint8_t word_8[8];
    uint16_t word_16[4];
    uint32_t word_32[2];
    uint64_t dword_64[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint32_t	zero              	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	wakeup            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved0         	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	task_number       	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1         	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	target_address    	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved2         	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved3         	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	pointed_buffer_num	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	ack_only          	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	ack_request       	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	buffer_number     	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#else
        uint32_t	reserved2         	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	target_address    	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1         	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	task_number       	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved0         	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	wakeup            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	zero              	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	buffer_number     	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	ack_request       	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	ack_only          	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	pointed_buffer_num	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved3         	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(8))) SBPM_CONNECT_REQUEST_STRUCT;

#define RDD_SBPM_CONNECT_REQUEST_ZERO_READ_G(r, g, idx)                                              GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT), 7, 1, (r))
#define RDD_SBPM_CONNECT_REQUEST_ZERO_WRITE_G(v, g, idx)                                             GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT), 7, 1, (v))
#define RDD_SBPM_CONNECT_REQUEST_ZERO_READ_CORE(r, g, idx, core_id)                                  CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT), 7, 1, (r), core_id)
#define RDD_SBPM_CONNECT_REQUEST_ZERO_WRITE_CORE(v, g, idx, core_id)                                 CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT), 7, 1, (v), core_id)
#define RDD_SBPM_CONNECT_REQUEST_ZERO_READ(r, p)                                                     RDP_FIELD_MREAD_8((uint8_t *)(p), 7, 1, (r))
#define RDD_SBPM_CONNECT_REQUEST_ZERO_WRITE(v, p)                                                    RDP_FIELD_MWRITE_8((uint8_t *)(p), 7, 1, (v))
#define RDD_SBPM_CONNECT_REQUEST_WAKEUP_READ_G(r, g, idx)                                            GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT), 6, 1, (r))
#define RDD_SBPM_CONNECT_REQUEST_WAKEUP_WRITE_G(v, g, idx)                                           GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT), 6, 1, (v))
#define RDD_SBPM_CONNECT_REQUEST_WAKEUP_READ_CORE(r, g, idx, core_id)                                CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT), 6, 1, (r), core_id)
#define RDD_SBPM_CONNECT_REQUEST_WAKEUP_WRITE_CORE(v, g, idx, core_id)                               CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT), 6, 1, (v), core_id)
#define RDD_SBPM_CONNECT_REQUEST_WAKEUP_READ(r, p)                                                   RDP_FIELD_MREAD_8((uint8_t *)(p), 6, 1, (r))
#define RDD_SBPM_CONNECT_REQUEST_WAKEUP_WRITE(v, p)                                                  RDP_FIELD_MWRITE_8((uint8_t *)(p), 6, 1, (v))
#define RDD_SBPM_CONNECT_REQUEST_TASK_NUMBER_READ_G(r, g, idx)                                       GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT), 0, 4, (r))
#define RDD_SBPM_CONNECT_REQUEST_TASK_NUMBER_WRITE_G(v, g, idx)                                      GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT), 0, 4, (v))
#define RDD_SBPM_CONNECT_REQUEST_TASK_NUMBER_READ_CORE(r, g, idx, core_id)                           CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT), 0, 4, (r), core_id)
#define RDD_SBPM_CONNECT_REQUEST_TASK_NUMBER_WRITE_CORE(v, g, idx, core_id)                          CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT), 0, 4, (v), core_id)
#define RDD_SBPM_CONNECT_REQUEST_TASK_NUMBER_READ(r, p)                                              RDP_FIELD_MREAD_8((uint8_t *)(p), 0, 4, (r))
#define RDD_SBPM_CONNECT_REQUEST_TASK_NUMBER_WRITE(v, p)                                             RDP_FIELD_MWRITE_8((uint8_t *)(p), 0, 4, (v))
#define RDD_SBPM_CONNECT_REQUEST_TARGET_ADDRESS_READ_G(r, g, idx)                                    GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 0, 8, 12, (r))
#define RDD_SBPM_CONNECT_REQUEST_TARGET_ADDRESS_WRITE_G(v, g, idx)                                   GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 0, 8, 12, (v))
#define RDD_SBPM_CONNECT_REQUEST_TARGET_ADDRESS_READ_CORE(r, g, idx, core_id)                        CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 0, 8, 12, (r), core_id)
#define RDD_SBPM_CONNECT_REQUEST_TARGET_ADDRESS_WRITE_CORE(v, g, idx, core_id)                       CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 0, 8, 12, (v), core_id)
#define RDD_SBPM_CONNECT_REQUEST_TARGET_ADDRESS_READ(r, p)                                           RDP_FIELD_MREAD_32((uint8_t *)(p) + 0, 8, 12, (r))
#define RDD_SBPM_CONNECT_REQUEST_TARGET_ADDRESS_WRITE(v, p)                                          RDP_FIELD_MWRITE_32((uint8_t *)(p) + 0, 8, 12, (v))
#define RDD_SBPM_CONNECT_REQUEST_POINTED_BUFFER_NUM_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 4, 0, 14, (r))
#define RDD_SBPM_CONNECT_REQUEST_POINTED_BUFFER_NUM_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 4, 0, 14, (v))
#define RDD_SBPM_CONNECT_REQUEST_POINTED_BUFFER_NUM_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 4, 0, 14, (r), core_id)
#define RDD_SBPM_CONNECT_REQUEST_POINTED_BUFFER_NUM_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 4, 0, 14, (v), core_id)
#define RDD_SBPM_CONNECT_REQUEST_POINTED_BUFFER_NUM_READ(r, p)                                       RDP_FIELD_MREAD_16((uint8_t *)(p) + 4, 0, 14, (r))
#define RDD_SBPM_CONNECT_REQUEST_POINTED_BUFFER_NUM_WRITE(v, p)                                      RDP_FIELD_MWRITE_16((uint8_t *)(p) + 4, 0, 14, (v))
#define RDD_SBPM_CONNECT_REQUEST_ACK_ONLY_READ_G(r, g, idx)                                          GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 6, 7, 1, (r))
#define RDD_SBPM_CONNECT_REQUEST_ACK_ONLY_WRITE_G(v, g, idx)                                         GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 6, 7, 1, (v))
#define RDD_SBPM_CONNECT_REQUEST_ACK_ONLY_READ_CORE(r, g, idx, core_id)                              CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 6, 7, 1, (r), core_id)
#define RDD_SBPM_CONNECT_REQUEST_ACK_ONLY_WRITE_CORE(v, g, idx, core_id)                             CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 6, 7, 1, (v), core_id)
#define RDD_SBPM_CONNECT_REQUEST_ACK_ONLY_READ(r, p)                                                 RDP_FIELD_MREAD_8((uint8_t *)(p) + 6, 7, 1, (r))
#define RDD_SBPM_CONNECT_REQUEST_ACK_ONLY_WRITE(v, p)                                                RDP_FIELD_MWRITE_8((uint8_t *)(p) + 6, 7, 1, (v))
#define RDD_SBPM_CONNECT_REQUEST_ACK_REQUEST_READ_G(r, g, idx)                                       GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 6, 6, 1, (r))
#define RDD_SBPM_CONNECT_REQUEST_ACK_REQUEST_WRITE_G(v, g, idx)                                      GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 6, 6, 1, (v))
#define RDD_SBPM_CONNECT_REQUEST_ACK_REQUEST_READ_CORE(r, g, idx, core_id)                           CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 6, 6, 1, (r), core_id)
#define RDD_SBPM_CONNECT_REQUEST_ACK_REQUEST_WRITE_CORE(v, g, idx, core_id)                          CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 6, 6, 1, (v), core_id)
#define RDD_SBPM_CONNECT_REQUEST_ACK_REQUEST_READ(r, p)                                              RDP_FIELD_MREAD_8((uint8_t *)(p) + 6, 6, 1, (r))
#define RDD_SBPM_CONNECT_REQUEST_ACK_REQUEST_WRITE(v, p)                                             RDP_FIELD_MWRITE_8((uint8_t *)(p) + 6, 6, 1, (v))
#define RDD_SBPM_CONNECT_REQUEST_BUFFER_NUMBER_READ_G(r, g, idx)                                     GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 6, 0, 14, (r))
#define RDD_SBPM_CONNECT_REQUEST_BUFFER_NUMBER_WRITE_G(v, g, idx)                                    GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 6, 0, 14, (v))
#define RDD_SBPM_CONNECT_REQUEST_BUFFER_NUMBER_READ_CORE(r, g, idx, core_id)                         CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 6, 0, 14, (r), core_id)
#define RDD_SBPM_CONNECT_REQUEST_BUFFER_NUMBER_WRITE_CORE(v, g, idx, core_id)                        CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_CONNECT_REQUEST_STRUCT) + 6, 0, 14, (v), core_id)
#define RDD_SBPM_CONNECT_REQUEST_BUFFER_NUMBER_READ(r, p)                                            RDP_FIELD_MREAD_16((uint8_t *)(p) + 6, 0, 14, (r))
#define RDD_SBPM_CONNECT_REQUEST_BUFFER_NUMBER_WRITE(v, p)                                           RDP_FIELD_MWRITE_16((uint8_t *)(p) + 6, 0, 14, (v))
/* <<<SBPM_CONNECT_REQUEST_STRUCT */


/* >>>SBPM_MULTI_GET_NEXT_REQUEST_STRUCT */
typedef union
    {
    uint8_t word_8[8];
    uint16_t word_16[4];
    uint32_t word_32[2];
    uint64_t dword_64[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint32_t	zero             	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	wakeup           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved0        	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	task_num         	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1        	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	target_address   	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved2        	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	sm_id            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved3        	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint8_t	reserved4        	;
        uint32_t	num_of_successors	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reseved          	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	buffer_number    	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#else
        uint32_t	reserved3        	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	sm_id            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved2        	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	target_address   	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1        	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	task_num         	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved0        	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	wakeup           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	zero             	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	buffer_number    	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reseved          	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	num_of_successors	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint8_t	reserved4        	;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(8))) SBPM_MULTI_GET_NEXT_REQUEST_STRUCT;

#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_ZERO_READ_G(r, g, idx)                                             GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT), 7, 1, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_ZERO_WRITE_G(v, g, idx)                                            GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT), 7, 1, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_ZERO_READ_CORE(r, g, idx, core_id)                                 CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT), 7, 1, (r), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_ZERO_WRITE_CORE(v, g, idx, core_id)                                CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT), 7, 1, (v), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_ZERO_READ(r, p)                                                    RDP_FIELD_MREAD_8((uint8_t *)(p), 7, 1, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_ZERO_WRITE(v, p)                                                   RDP_FIELD_MWRITE_8((uint8_t *)(p), 7, 1, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_WAKEUP_READ_G(r, g, idx)                                           GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT), 6, 1, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_WAKEUP_WRITE_G(v, g, idx)                                          GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT), 6, 1, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_WAKEUP_READ_CORE(r, g, idx, core_id)                               CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT), 6, 1, (r), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_WAKEUP_WRITE_CORE(v, g, idx, core_id)                              CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT), 6, 1, (v), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_WAKEUP_READ(r, p)                                                  RDP_FIELD_MREAD_8((uint8_t *)(p), 6, 1, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_WAKEUP_WRITE(v, p)                                                 RDP_FIELD_MWRITE_8((uint8_t *)(p), 6, 1, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_TASK_NUM_READ_G(r, g, idx)                                         GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT), 0, 4, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_TASK_NUM_WRITE_G(v, g, idx)                                        GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT), 0, 4, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_TASK_NUM_READ_CORE(r, g, idx, core_id)                             CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT), 0, 4, (r), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_TASK_NUM_WRITE_CORE(v, g, idx, core_id)                            CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT), 0, 4, (v), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_TASK_NUM_READ(r, p)                                                RDP_FIELD_MREAD_8((uint8_t *)(p), 0, 4, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_TASK_NUM_WRITE(v, p)                                               RDP_FIELD_MWRITE_8((uint8_t *)(p), 0, 4, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_TARGET_ADDRESS_READ_G(r, g, idx)                                   GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 0, 8, 12, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_TARGET_ADDRESS_WRITE_G(v, g, idx)                                  GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 0, 8, 12, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_TARGET_ADDRESS_READ_CORE(r, g, idx, core_id)                       CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 0, 8, 12, (r), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_TARGET_ADDRESS_WRITE_CORE(v, g, idx, core_id)                      CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 0, 8, 12, (v), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_TARGET_ADDRESS_READ(r, p)                                          RDP_FIELD_MREAD_32((uint8_t *)(p) + 0, 8, 12, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_TARGET_ADDRESS_WRITE(v, p)                                         RDP_FIELD_MWRITE_32((uint8_t *)(p) + 0, 8, 12, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_SM_ID_READ_G(r, g, idx)                                            GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 3, 5, 1, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_SM_ID_WRITE_G(v, g, idx)                                           GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 3, 5, 1, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_SM_ID_READ_CORE(r, g, idx, core_id)                                CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 3, 5, 1, (r), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_SM_ID_WRITE_CORE(v, g, idx, core_id)                               CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 3, 5, 1, (v), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_SM_ID_READ(r, p)                                                   RDP_FIELD_MREAD_8((uint8_t *)(p) + 3, 5, 1, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_SM_ID_WRITE(v, p)                                                  RDP_FIELD_MWRITE_8((uint8_t *)(p) + 3, 5, 1, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_NUM_OF_SUCCESSORS_READ_G(r, g, idx)                                GROUP_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 5, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_NUM_OF_SUCCESSORS_WRITE_G(v, g, idx)                               GROUP_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 5, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_NUM_OF_SUCCESSORS_READ_CORE(r, g, idx, core_id)                    CORE_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 5, (r), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_NUM_OF_SUCCESSORS_WRITE_CORE(v, g, idx, core_id)                   CORE_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 5, (v), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_NUM_OF_SUCCESSORS_READ(r, p)                                       MREAD_8((uint8_t *)(p) + 5, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_NUM_OF_SUCCESSORS_WRITE(v, p)                                      MWRITE_8((uint8_t *)(p) + 5, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_RESEVED_READ_G(r, g, idx)                                          GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 6, 6, 2, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_RESEVED_WRITE_G(v, g, idx)                                         GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 6, 6, 2, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_RESEVED_READ_CORE(r, g, idx, core_id)                              CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 6, 6, 2, (r), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_RESEVED_WRITE_CORE(v, g, idx, core_id)                             CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 6, 6, 2, (v), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_RESEVED_READ(r, p)                                                 RDP_FIELD_MREAD_8((uint8_t *)(p) + 6, 6, 2, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_RESEVED_WRITE(v, p)                                                RDP_FIELD_MWRITE_8((uint8_t *)(p) + 6, 6, 2, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_BUFFER_NUMBER_READ_G(r, g, idx)                                    GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 6, 0, 14, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_BUFFER_NUMBER_WRITE_G(v, g, idx)                                   GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 6, 0, 14, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_BUFFER_NUMBER_READ_CORE(r, g, idx, core_id)                        CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 6, 0, 14, (r), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_BUFFER_NUMBER_WRITE_CORE(v, g, idx, core_id)                       CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REQUEST_STRUCT) + 6, 0, 14, (v), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_BUFFER_NUMBER_READ(r, p)                                           RDP_FIELD_MREAD_16((uint8_t *)(p) + 6, 0, 14, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REQUEST_BUFFER_NUMBER_WRITE(v, p)                                          RDP_FIELD_MWRITE_16((uint8_t *)(p) + 6, 0, 14, (v))
/* <<<SBPM_MULTI_GET_NEXT_REQUEST_STRUCT */


/* >>>SBPM_ALLOC_REPLY_STRUCT */
typedef union
    {
    uint8_t word_8[8];
    uint16_t word_16[4];
    uint32_t word_32[2];
    uint64_t dword_64[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint32_t	reserved0 	;
        uint32_t	reserved1 	:17	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	alloc_bn  	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	bn_valid  	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#else
        uint32_t	reserved0 	;
        uint32_t	bn_valid  	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	alloc_bn  	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1 	:17	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(8))) SBPM_ALLOC_REPLY_STRUCT;

#define RDD_SBPM_ALLOC_REPLY_ALLOC_BN_READ_G(r, g, idx)                                 GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_ALLOC_REPLY_STRUCT) + 6, 1, 14, (r))
#define RDD_SBPM_ALLOC_REPLY_ALLOC_BN_WRITE_G(v, g, idx)                                GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_ALLOC_REPLY_STRUCT) + 6, 1, 14, (v))
#define RDD_SBPM_ALLOC_REPLY_ALLOC_BN_READ_CORE(r, g, idx, core_id)                     CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_ALLOC_REPLY_STRUCT) + 6, 1, 14, (r), core_id)
#define RDD_SBPM_ALLOC_REPLY_ALLOC_BN_WRITE_CORE(v, g, idx, core_id)                    CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_ALLOC_REPLY_STRUCT) + 6, 1, 14, (v), core_id)
#define RDD_SBPM_ALLOC_REPLY_ALLOC_BN_READ(r, p)                                        RDP_FIELD_MREAD_16((uint8_t *)(p) + 6, 1, 14, (r))
#define RDD_SBPM_ALLOC_REPLY_ALLOC_BN_WRITE(v, p)                                       RDP_FIELD_MWRITE_16((uint8_t *)(p) + 6, 1, 14, (v))
#define RDD_SBPM_ALLOC_REPLY_BN_VALID_READ_G(r, g, idx)                                 GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_ALLOC_REPLY_STRUCT) + 7, 0, 1, (r))
#define RDD_SBPM_ALLOC_REPLY_BN_VALID_WRITE_G(v, g, idx)                                GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_ALLOC_REPLY_STRUCT) + 7, 0, 1, (v))
#define RDD_SBPM_ALLOC_REPLY_BN_VALID_READ_CORE(r, g, idx, core_id)                     CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_ALLOC_REPLY_STRUCT) + 7, 0, 1, (r), core_id)
#define RDD_SBPM_ALLOC_REPLY_BN_VALID_WRITE_CORE(v, g, idx, core_id)                    CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_ALLOC_REPLY_STRUCT) + 7, 0, 1, (v), core_id)
#define RDD_SBPM_ALLOC_REPLY_BN_VALID_READ(r, p)                                        RDP_FIELD_MREAD_8((uint8_t *)(p) + 7, 0, 1, (r))
#define RDD_SBPM_ALLOC_REPLY_BN_VALID_WRITE(v, p)                                       RDP_FIELD_MWRITE_8((uint8_t *)(p) + 7, 0, 1, (v))
/* <<<SBPM_ALLOC_REPLY_STRUCT */


/* >>>SBPM_CONNECT_REPLY_STRUCT */
typedef union
    {
    uint8_t word_8[8];
    uint16_t word_16[4];
    uint32_t word_32[2];
    uint64_t dword_64[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint32_t	reserved0 	;
        uint32_t	reserved1 	:31	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	ack       	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#else
        uint32_t	reserved0 	;
        uint32_t	ack       	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1 	:31	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(8))) SBPM_CONNECT_REPLY_STRUCT;

#define RDD_SBPM_CONNECT_REPLY_ACK_READ_G(r, g, idx)                                      GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_CONNECT_REPLY_STRUCT) + 7, 0, 1, (r))
#define RDD_SBPM_CONNECT_REPLY_ACK_WRITE_G(v, g, idx)                                     GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_CONNECT_REPLY_STRUCT) + 7, 0, 1, (v))
#define RDD_SBPM_CONNECT_REPLY_ACK_READ_CORE(r, g, idx, core_id)                          CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_CONNECT_REPLY_STRUCT) + 7, 0, 1, (r), core_id)
#define RDD_SBPM_CONNECT_REPLY_ACK_WRITE_CORE(v, g, idx, core_id)                         CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_CONNECT_REPLY_STRUCT) + 7, 0, 1, (v), core_id)
#define RDD_SBPM_CONNECT_REPLY_ACK_READ(r, p)                                             RDP_FIELD_MREAD_8((uint8_t *)(p) + 7, 0, 1, (r))
#define RDD_SBPM_CONNECT_REPLY_ACK_WRITE(v, p)                                            RDP_FIELD_MWRITE_8((uint8_t *)(p) + 7, 0, 1, (v))
/* <<<SBPM_CONNECT_REPLY_STRUCT */


/* >>>SBPM_MULTI_GET_NEXT_REPLY_STRUCT */
typedef union
    {
    uint8_t word_8[8];
    uint16_t word_16[4];
    uint32_t word_32[2];
    uint64_t dword_64[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint32_t	reserved4 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	nxt_bn_3  	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	vld3      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved5 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	nxt_bn_2  	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	vld2      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved6 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	nxt_bn_1  	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	vld1      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved7 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	nxt_bn_0  	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	vld0      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#else
        uint32_t	vld2      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	nxt_bn_2  	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved5 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	vld3      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	nxt_bn_3  	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved4 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	vld0      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	nxt_bn_0  	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved7 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	vld1      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	nxt_bn_1  	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved6 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(8))) SBPM_MULTI_GET_NEXT_REPLY_STRUCT;

#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_3_READ_G(r, g, idx)                                 GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT), 1, 14, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_3_WRITE_G(v, g, idx)                                GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT), 1, 14, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_3_READ_CORE(r, g, idx, core_id)                     CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT), 1, 14, (r), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_3_WRITE_CORE(v, g, idx, core_id)                    CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT), 1, 14, (v), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_3_READ(r, p)                                        RDP_FIELD_MREAD_16((uint8_t *)(p), 1, 14, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_3_WRITE(v, p)                                       RDP_FIELD_MWRITE_16((uint8_t *)(p), 1, 14, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD3_READ_G(r, g, idx)                                     GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 1, 0, 1, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD3_WRITE_G(v, g, idx)                                    GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 1, 0, 1, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD3_READ_CORE(r, g, idx, core_id)                         CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 1, 0, 1, (r), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD3_WRITE_CORE(v, g, idx, core_id)                        CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 1, 0, 1, (v), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD3_READ(r, p)                                            RDP_FIELD_MREAD_8((uint8_t *)(p) + 1, 0, 1, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD3_WRITE(v, p)                                           RDP_FIELD_MWRITE_8((uint8_t *)(p) + 1, 0, 1, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_2_READ_G(r, g, idx)                                 GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 2, 1, 14, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_2_WRITE_G(v, g, idx)                                GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 2, 1, 14, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_2_READ_CORE(r, g, idx, core_id)                     CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 2, 1, 14, (r), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_2_WRITE_CORE(v, g, idx, core_id)                    CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 2, 1, 14, (v), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_2_READ(r, p)                                        RDP_FIELD_MREAD_16((uint8_t *)(p) + 2, 1, 14, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_2_WRITE(v, p)                                       RDP_FIELD_MWRITE_16((uint8_t *)(p) + 2, 1, 14, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD2_READ_G(r, g, idx)                                     GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 3, 0, 1, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD2_WRITE_G(v, g, idx)                                    GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 3, 0, 1, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD2_READ_CORE(r, g, idx, core_id)                         CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 3, 0, 1, (r), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD2_WRITE_CORE(v, g, idx, core_id)                        CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 3, 0, 1, (v), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD2_READ(r, p)                                            RDP_FIELD_MREAD_8((uint8_t *)(p) + 3, 0, 1, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD2_WRITE(v, p)                                           RDP_FIELD_MWRITE_8((uint8_t *)(p) + 3, 0, 1, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_1_READ_G(r, g, idx)                                 GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 4, 1, 14, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_1_WRITE_G(v, g, idx)                                GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 4, 1, 14, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_1_READ_CORE(r, g, idx, core_id)                     CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 4, 1, 14, (r), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_1_WRITE_CORE(v, g, idx, core_id)                    CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 4, 1, 14, (v), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_1_READ(r, p)                                        RDP_FIELD_MREAD_16((uint8_t *)(p) + 4, 1, 14, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_1_WRITE(v, p)                                       RDP_FIELD_MWRITE_16((uint8_t *)(p) + 4, 1, 14, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD1_READ_G(r, g, idx)                                     GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 5, 0, 1, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD1_WRITE_G(v, g, idx)                                    GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 5, 0, 1, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD1_READ_CORE(r, g, idx, core_id)                         CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 5, 0, 1, (r), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD1_WRITE_CORE(v, g, idx, core_id)                        CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 5, 0, 1, (v), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD1_READ(r, p)                                            RDP_FIELD_MREAD_8((uint8_t *)(p) + 5, 0, 1, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD1_WRITE(v, p)                                           RDP_FIELD_MWRITE_8((uint8_t *)(p) + 5, 0, 1, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_0_READ_G(r, g, idx)                                 GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 6, 1, 14, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_0_WRITE_G(v, g, idx)                                GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 6, 1, 14, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_0_READ_CORE(r, g, idx, core_id)                     CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 6, 1, 14, (r), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_0_WRITE_CORE(v, g, idx, core_id)                    CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 6, 1, 14, (v), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_0_READ(r, p)                                        RDP_FIELD_MREAD_16((uint8_t *)(p) + 6, 1, 14, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_0_WRITE(v, p)                                       RDP_FIELD_MWRITE_16((uint8_t *)(p) + 6, 1, 14, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD0_READ_G(r, g, idx)                                     GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 7, 0, 1, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD0_WRITE_G(v, g, idx)                                    GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 7, 0, 1, (v))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD0_READ_CORE(r, g, idx, core_id)                         CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 7, 0, 1, (r), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD0_WRITE_CORE(v, g, idx, core_id)                        CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(SBPM_MULTI_GET_NEXT_REPLY_STRUCT) + 7, 0, 1, (v), core_id)
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD0_READ(r, p)                                            RDP_FIELD_MREAD_8((uint8_t *)(p) + 7, 0, 1, (r))
#define RDD_SBPM_MULTI_GET_NEXT_REPLY_VLD0_WRITE(v, p)                                           RDP_FIELD_MWRITE_8((uint8_t *)(p) + 7, 0, 1, (v))
/* <<<SBPM_MULTI_GET_NEXT_REPLY_STRUCT */


/* >>>BB_MSG_DEST_STRUCT */
typedef union
    {
    uint8_t word_8[4];
    uint16_t word_16[2];
    uint32_t word_32[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint16_t	reserved0     	;
        uint32_t	channel_number	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	bb_id         	:9	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#else
        uint32_t	bb_id         	:9	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	channel_number	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint16_t	reserved0     	;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(4))) BB_MSG_DEST_STRUCT;

#define RDD_BB_MSG_DEST_CHANNEL_NUMBER_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(BB_MSG_DEST_STRUCT) + 2, 1, 7, (r))
#define RDD_BB_MSG_DEST_CHANNEL_NUMBER_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(BB_MSG_DEST_STRUCT) + 2, 1, 7, (v))
#define RDD_BB_MSG_DEST_CHANNEL_NUMBER_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(BB_MSG_DEST_STRUCT) + 2, 1, 7, (r), core_id)
#define RDD_BB_MSG_DEST_CHANNEL_NUMBER_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(BB_MSG_DEST_STRUCT) + 2, 1, 7, (v), core_id)
#define RDD_BB_MSG_DEST_CHANNEL_NUMBER_READ(r, p)                                       RDP_FIELD_MREAD_8((uint8_t *)(p) + 2, 1, 7, (r))
#define RDD_BB_MSG_DEST_CHANNEL_NUMBER_WRITE(v, p)                                      RDP_FIELD_MWRITE_8((uint8_t *)(p) + 2, 1, 7, (v))
#define RDD_BB_MSG_DEST_BB_ID_READ_G(r, g, idx)                                         GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(BB_MSG_DEST_STRUCT) + 2, 0, 9, (r))
#define RDD_BB_MSG_DEST_BB_ID_WRITE_G(v, g, idx)                                        GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(BB_MSG_DEST_STRUCT) + 2, 0, 9, (v))
#define RDD_BB_MSG_DEST_BB_ID_READ_CORE(r, g, idx, core_id)                             CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(BB_MSG_DEST_STRUCT) + 2, 0, 9, (r), core_id)
#define RDD_BB_MSG_DEST_BB_ID_WRITE_CORE(v, g, idx, core_id)                            CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(BB_MSG_DEST_STRUCT) + 2, 0, 9, (v), core_id)
#define RDD_BB_MSG_DEST_BB_ID_READ(r, p)                                                RDP_FIELD_MREAD_16((uint8_t *)(p) + 2, 0, 9, (r))
#define RDD_BB_MSG_DEST_BB_ID_WRITE(v, p)                                               RDP_FIELD_MWRITE_16((uint8_t *)(p) + 2, 0, 9, (v))
/* <<<BB_MSG_DEST_STRUCT */


/* >>>DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_STRUCT */
typedef union
    {
    uint8_t word_8[4];
    uint16_t word_16[2];
    uint32_t word_32[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint32_t	reserved0    	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	serial_number	:11	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	bb_id        	:9	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#else
        uint32_t	bb_id        	:9	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	serial_number	:11	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved0    	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(4))) DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_STRUCT;

#define RDD_DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_SERIAL_NUMBER_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_STRUCT) + 0, 9, 11, (r))
#define RDD_DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_SERIAL_NUMBER_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_STRUCT) + 0, 9, 11, (v))
#define RDD_DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_SERIAL_NUMBER_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_STRUCT) + 0, 9, 11, (r), core_id)
#define RDD_DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_SERIAL_NUMBER_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_STRUCT) + 0, 9, 11, (v), core_id)
#define RDD_DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_SERIAL_NUMBER_READ(r, p)                                       RDP_FIELD_MREAD_32((uint8_t *)(p) + 0, 9, 11, (r))
#define RDD_DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_SERIAL_NUMBER_WRITE(v, p)                                      RDP_FIELD_MWRITE_32((uint8_t *)(p) + 0, 9, 11, (v))
#define RDD_DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_BB_ID_READ_G(r, g, idx)                                        GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_STRUCT) + 2, 0, 9, (r))
#define RDD_DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_BB_ID_WRITE_G(v, g, idx)                                       GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_STRUCT) + 2, 0, 9, (v))
#define RDD_DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_BB_ID_READ_CORE(r, g, idx, core_id)                            CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_STRUCT) + 2, 0, 9, (r), core_id)
#define RDD_DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_BB_ID_WRITE_CORE(v, g, idx, core_id)                           CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_STRUCT) + 2, 0, 9, (v), core_id)
#define RDD_DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_BB_ID_READ(r, p)                                               RDP_FIELD_MREAD_16((uint8_t *)(p) + 2, 0, 9, (r))
#define RDD_DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_BB_ID_WRITE(v, p)                                              RDP_FIELD_MWRITE_16((uint8_t *)(p) + 2, 0, 9, (v))
/* <<<DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_STRUCT */


/* >>>FPM_BBMSG_ALLOC_STRUCT */
typedef union
    {
    uint8_t word_8[8];
    uint16_t word_16[4];
    uint32_t word_32[2];
    uint64_t dword_64[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint32_t	reserved0 	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	task_id   	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1 	:23	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	fpmini_en 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved2 	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	burst_size	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	pool_num  	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved3 	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	wakeup    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved4 	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reply_addr	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#else
        uint32_t	fpmini_en 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1 	:23	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	task_id   	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved0 	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reply_addr	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved4 	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	wakeup    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved3 	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	pool_num  	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	burst_size	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved2 	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(8))) FPM_BBMSG_ALLOC_STRUCT;

#define RDD_FPM_BBMSG_ALLOC_TASK_ID_READ_G(r, g, idx)                                   GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT), 0, 4, (r))
#define RDD_FPM_BBMSG_ALLOC_TASK_ID_WRITE_G(v, g, idx)                                  GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT), 0, 4, (v))
#define RDD_FPM_BBMSG_ALLOC_TASK_ID_READ_CORE(r, g, idx, core_id)                       CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT), 0, 4, (r), core_id)
#define RDD_FPM_BBMSG_ALLOC_TASK_ID_WRITE_CORE(v, g, idx, core_id)                      CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT), 0, 4, (v), core_id)
#define RDD_FPM_BBMSG_ALLOC_TASK_ID_READ(r, p)                                          RDP_FIELD_MREAD_8((uint8_t *)(p), 0, 4, (r))
#define RDD_FPM_BBMSG_ALLOC_TASK_ID_WRITE(v, p)                                         RDP_FIELD_MWRITE_8((uint8_t *)(p), 0, 4, (v))
#define RDD_FPM_BBMSG_ALLOC_FPMINI_EN_READ_G(r, g, idx)                                 GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 3, 0, 1, (r))
#define RDD_FPM_BBMSG_ALLOC_FPMINI_EN_WRITE_G(v, g, idx)                                GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 3, 0, 1, (v))
#define RDD_FPM_BBMSG_ALLOC_FPMINI_EN_READ_CORE(r, g, idx, core_id)                     CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 3, 0, 1, (r), core_id)
#define RDD_FPM_BBMSG_ALLOC_FPMINI_EN_WRITE_CORE(v, g, idx, core_id)                    CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 3, 0, 1, (v), core_id)
#define RDD_FPM_BBMSG_ALLOC_FPMINI_EN_READ(r, p)                                        RDP_FIELD_MREAD_8((uint8_t *)(p) + 3, 0, 1, (r))
#define RDD_FPM_BBMSG_ALLOC_FPMINI_EN_WRITE(v, p)                                       RDP_FIELD_MWRITE_8((uint8_t *)(p) + 3, 0, 1, (v))
#define RDD_FPM_BBMSG_ALLOC_BURST_SIZE_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 4, 5, 4, (r))
#define RDD_FPM_BBMSG_ALLOC_BURST_SIZE_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 4, 5, 4, (v))
#define RDD_FPM_BBMSG_ALLOC_BURST_SIZE_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 4, 5, 4, (r), core_id)
#define RDD_FPM_BBMSG_ALLOC_BURST_SIZE_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 4, 5, 4, (v), core_id)
#define RDD_FPM_BBMSG_ALLOC_BURST_SIZE_READ(r, p)                                       RDP_FIELD_MREAD_16((uint8_t *)(p) + 4, 5, 4, (r))
#define RDD_FPM_BBMSG_ALLOC_BURST_SIZE_WRITE(v, p)                                      RDP_FIELD_MWRITE_16((uint8_t *)(p) + 4, 5, 4, (v))
#define RDD_FPM_BBMSG_ALLOC_POOL_NUM_READ_G(r, g, idx)                                  GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 5, 3, 2, (r))
#define RDD_FPM_BBMSG_ALLOC_POOL_NUM_WRITE_G(v, g, idx)                                 GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 5, 3, 2, (v))
#define RDD_FPM_BBMSG_ALLOC_POOL_NUM_READ_CORE(r, g, idx, core_id)                      CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 5, 3, 2, (r), core_id)
#define RDD_FPM_BBMSG_ALLOC_POOL_NUM_WRITE_CORE(v, g, idx, core_id)                     CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 5, 3, 2, (v), core_id)
#define RDD_FPM_BBMSG_ALLOC_POOL_NUM_READ(r, p)                                         RDP_FIELD_MREAD_8((uint8_t *)(p) + 5, 3, 2, (r))
#define RDD_FPM_BBMSG_ALLOC_POOL_NUM_WRITE(v, p)                                        RDP_FIELD_MWRITE_8((uint8_t *)(p) + 5, 3, 2, (v))
#define RDD_FPM_BBMSG_ALLOC_WAKEUP_READ_G(r, g, idx)                                    GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 5, 0, 1, (r))
#define RDD_FPM_BBMSG_ALLOC_WAKEUP_WRITE_G(v, g, idx)                                   GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 5, 0, 1, (v))
#define RDD_FPM_BBMSG_ALLOC_WAKEUP_READ_CORE(r, g, idx, core_id)                        CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 5, 0, 1, (r), core_id)
#define RDD_FPM_BBMSG_ALLOC_WAKEUP_WRITE_CORE(v, g, idx, core_id)                       CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 5, 0, 1, (v), core_id)
#define RDD_FPM_BBMSG_ALLOC_WAKEUP_READ(r, p)                                           RDP_FIELD_MREAD_8((uint8_t *)(p) + 5, 0, 1, (r))
#define RDD_FPM_BBMSG_ALLOC_WAKEUP_WRITE(v, p)                                          RDP_FIELD_MWRITE_8((uint8_t *)(p) + 5, 0, 1, (v))
#define RDD_FPM_BBMSG_ALLOC_REPLY_ADDR_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 6, 0, 12, (r))
#define RDD_FPM_BBMSG_ALLOC_REPLY_ADDR_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 6, 0, 12, (v))
#define RDD_FPM_BBMSG_ALLOC_REPLY_ADDR_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 6, 0, 12, (r), core_id)
#define RDD_FPM_BBMSG_ALLOC_REPLY_ADDR_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(FPM_BBMSG_ALLOC_STRUCT) + 6, 0, 12, (v), core_id)
#define RDD_FPM_BBMSG_ALLOC_REPLY_ADDR_READ(r, p)                                       RDP_FIELD_MREAD_16((uint8_t *)(p) + 6, 0, 12, (r))
#define RDD_FPM_BBMSG_ALLOC_REPLY_ADDR_WRITE(v, p)                                      RDP_FIELD_MWRITE_16((uint8_t *)(p) + 6, 0, 12, (v))
/* <<<FPM_BBMSG_ALLOC_STRUCT */


/* >>>FPM_BBMSG_MCAST_STRUCT */
typedef union
    {
    uint8_t word_8[8];
    uint16_t word_16[4];
    uint32_t word_32[2];
    uint64_t dword_64[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint32_t	reserved0    	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	task_id      	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1    	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	fpmini_token 	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved2    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	fpmini_enable	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	decrement_ctr	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	update_type  	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved3    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	mcast_value  	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved4    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	pool_num     	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	buffer_num   	:19	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#else
        uint32_t	fpmini_enable	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved2    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	fpmini_token 	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1    	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	task_id      	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved0    	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	buffer_num   	:19	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	pool_num     	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved4    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	mcast_value  	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved3    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	update_type  	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	decrement_ctr	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(8))) FPM_BBMSG_MCAST_STRUCT;

#define RDD_FPM_BBMSG_MCAST_TASK_ID_READ_G(r, g, idx)                                      GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT), 0, 4, (r))
#define RDD_FPM_BBMSG_MCAST_TASK_ID_WRITE_G(v, g, idx)                                     GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT), 0, 4, (v))
#define RDD_FPM_BBMSG_MCAST_TASK_ID_READ_CORE(r, g, idx, core_id)                          CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT), 0, 4, (r), core_id)
#define RDD_FPM_BBMSG_MCAST_TASK_ID_WRITE_CORE(v, g, idx, core_id)                         CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT), 0, 4, (v), core_id)
#define RDD_FPM_BBMSG_MCAST_TASK_ID_READ(r, p)                                             RDP_FIELD_MREAD_8((uint8_t *)(p), 0, 4, (r))
#define RDD_FPM_BBMSG_MCAST_TASK_ID_WRITE(v, p)                                            RDP_FIELD_MWRITE_8((uint8_t *)(p), 0, 4, (v))
#define RDD_FPM_BBMSG_MCAST_FPMINI_TOKEN_READ_G(r, g, idx)                                 GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 2, 2, 14, (r))
#define RDD_FPM_BBMSG_MCAST_FPMINI_TOKEN_WRITE_G(v, g, idx)                                GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 2, 2, 14, (v))
#define RDD_FPM_BBMSG_MCAST_FPMINI_TOKEN_READ_CORE(r, g, idx, core_id)                     CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 2, 2, 14, (r), core_id)
#define RDD_FPM_BBMSG_MCAST_FPMINI_TOKEN_WRITE_CORE(v, g, idx, core_id)                    CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 2, 2, 14, (v), core_id)
#define RDD_FPM_BBMSG_MCAST_FPMINI_TOKEN_READ(r, p)                                        RDP_FIELD_MREAD_16((uint8_t *)(p) + 2, 2, 14, (r))
#define RDD_FPM_BBMSG_MCAST_FPMINI_TOKEN_WRITE(v, p)                                       RDP_FIELD_MWRITE_16((uint8_t *)(p) + 2, 2, 14, (v))
#define RDD_FPM_BBMSG_MCAST_FPMINI_ENABLE_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 3, 0, 1, (r))
#define RDD_FPM_BBMSG_MCAST_FPMINI_ENABLE_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 3, 0, 1, (v))
#define RDD_FPM_BBMSG_MCAST_FPMINI_ENABLE_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 3, 0, 1, (r), core_id)
#define RDD_FPM_BBMSG_MCAST_FPMINI_ENABLE_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 3, 0, 1, (v), core_id)
#define RDD_FPM_BBMSG_MCAST_FPMINI_ENABLE_READ(r, p)                                       RDP_FIELD_MREAD_8((uint8_t *)(p) + 3, 0, 1, (r))
#define RDD_FPM_BBMSG_MCAST_FPMINI_ENABLE_WRITE(v, p)                                      RDP_FIELD_MWRITE_8((uint8_t *)(p) + 3, 0, 1, (v))
#define RDD_FPM_BBMSG_MCAST_DECREMENT_CTR_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 4, 7, 1, (r))
#define RDD_FPM_BBMSG_MCAST_DECREMENT_CTR_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 4, 7, 1, (v))
#define RDD_FPM_BBMSG_MCAST_DECREMENT_CTR_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 4, 7, 1, (r), core_id)
#define RDD_FPM_BBMSG_MCAST_DECREMENT_CTR_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 4, 7, 1, (v), core_id)
#define RDD_FPM_BBMSG_MCAST_DECREMENT_CTR_READ(r, p)                                       RDP_FIELD_MREAD_8((uint8_t *)(p) + 4, 7, 1, (r))
#define RDD_FPM_BBMSG_MCAST_DECREMENT_CTR_WRITE(v, p)                                      RDP_FIELD_MWRITE_8((uint8_t *)(p) + 4, 7, 1, (v))
#define RDD_FPM_BBMSG_MCAST_UPDATE_TYPE_READ_G(r, g, idx)                                  GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 4, 6, 1, (r))
#define RDD_FPM_BBMSG_MCAST_UPDATE_TYPE_WRITE_G(v, g, idx)                                 GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 4, 6, 1, (v))
#define RDD_FPM_BBMSG_MCAST_UPDATE_TYPE_READ_CORE(r, g, idx, core_id)                      CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 4, 6, 1, (r), core_id)
#define RDD_FPM_BBMSG_MCAST_UPDATE_TYPE_WRITE_CORE(v, g, idx, core_id)                     CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 4, 6, 1, (v), core_id)
#define RDD_FPM_BBMSG_MCAST_UPDATE_TYPE_READ(r, p)                                         RDP_FIELD_MREAD_8((uint8_t *)(p) + 4, 6, 1, (r))
#define RDD_FPM_BBMSG_MCAST_UPDATE_TYPE_WRITE(v, p)                                        RDP_FIELD_MWRITE_8((uint8_t *)(p) + 4, 6, 1, (v))
#define RDD_FPM_BBMSG_MCAST_MCAST_VALUE_READ_G(r, g, idx)                                  GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 4, 6, 7, (r))
#define RDD_FPM_BBMSG_MCAST_MCAST_VALUE_WRITE_G(v, g, idx)                                 GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 4, 6, 7, (v))
#define RDD_FPM_BBMSG_MCAST_MCAST_VALUE_READ_CORE(r, g, idx, core_id)                      CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 4, 6, 7, (r), core_id)
#define RDD_FPM_BBMSG_MCAST_MCAST_VALUE_WRITE_CORE(v, g, idx, core_id)                     CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 4, 6, 7, (v), core_id)
#define RDD_FPM_BBMSG_MCAST_MCAST_VALUE_READ(r, p)                                         RDP_FIELD_MREAD_16((uint8_t *)(p) + 4, 6, 7, (r))
#define RDD_FPM_BBMSG_MCAST_MCAST_VALUE_WRITE(v, p)                                        RDP_FIELD_MWRITE_16((uint8_t *)(p) + 4, 6, 7, (v))
#define RDD_FPM_BBMSG_MCAST_POOL_NUM_READ_G(r, g, idx)                                     GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 5, 3, 2, (r))
#define RDD_FPM_BBMSG_MCAST_POOL_NUM_WRITE_G(v, g, idx)                                    GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 5, 3, 2, (v))
#define RDD_FPM_BBMSG_MCAST_POOL_NUM_READ_CORE(r, g, idx, core_id)                         CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 5, 3, 2, (r), core_id)
#define RDD_FPM_BBMSG_MCAST_POOL_NUM_WRITE_CORE(v, g, idx, core_id)                        CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 5, 3, 2, (v), core_id)
#define RDD_FPM_BBMSG_MCAST_POOL_NUM_READ(r, p)                                            RDP_FIELD_MREAD_8((uint8_t *)(p) + 5, 3, 2, (r))
#define RDD_FPM_BBMSG_MCAST_POOL_NUM_WRITE(v, p)                                           RDP_FIELD_MWRITE_8((uint8_t *)(p) + 5, 3, 2, (v))
#define RDD_FPM_BBMSG_MCAST_BUFFER_NUM_READ_G(r, g, idx)                                   GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 4, 0, 19, (r))
#define RDD_FPM_BBMSG_MCAST_BUFFER_NUM_WRITE_G(v, g, idx)                                  GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 4, 0, 19, (v))
#define RDD_FPM_BBMSG_MCAST_BUFFER_NUM_READ_CORE(r, g, idx, core_id)                       CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 4, 0, 19, (r), core_id)
#define RDD_FPM_BBMSG_MCAST_BUFFER_NUM_WRITE_CORE(v, g, idx, core_id)                      CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(FPM_BBMSG_MCAST_STRUCT) + 4, 0, 19, (v), core_id)
#define RDD_FPM_BBMSG_MCAST_BUFFER_NUM_READ(r, p)                                          RDP_FIELD_MREAD_32((uint8_t *)(p) + 4, 0, 19, (r))
#define RDD_FPM_BBMSG_MCAST_BUFFER_NUM_WRITE(v, p)                                         RDP_FIELD_MWRITE_32((uint8_t *)(p) + 4, 0, 19, (v))
/* <<<FPM_BBMSG_MCAST_STRUCT */


/* >>>FPM_BBMSG_FREE_STRUCT */
typedef union
    {
    uint8_t word_8[8];
    uint16_t word_16[4];
    uint32_t word_32[2];
    uint64_t dword_64[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint32_t	reserved0      	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	task_num       	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1      	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	fpmini_token_id	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	fpmini_only    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	fpmini_en      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved2      	:10	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	wkup_enable    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	pool_num       	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	buffer_num     	:19	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#else
        uint32_t	fpmini_en      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	fpmini_only    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	fpmini_token_id	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1      	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	task_num       	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved0      	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	buffer_num     	:19	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	pool_num       	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	wkup_enable    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved2      	:10	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(8))) FPM_BBMSG_FREE_STRUCT;

#define RDD_FPM_BBMSG_FREE_TASK_NUM_READ_G(r, g, idx)                                       GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT), 0, 4, (r))
#define RDD_FPM_BBMSG_FREE_TASK_NUM_WRITE_G(v, g, idx)                                      GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT), 0, 4, (v))
#define RDD_FPM_BBMSG_FREE_TASK_NUM_READ_CORE(r, g, idx, core_id)                           CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT), 0, 4, (r), core_id)
#define RDD_FPM_BBMSG_FREE_TASK_NUM_WRITE_CORE(v, g, idx, core_id)                          CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT), 0, 4, (v), core_id)
#define RDD_FPM_BBMSG_FREE_TASK_NUM_READ(r, p)                                              RDP_FIELD_MREAD_8((uint8_t *)(p), 0, 4, (r))
#define RDD_FPM_BBMSG_FREE_TASK_NUM_WRITE(v, p)                                             RDP_FIELD_MWRITE_8((uint8_t *)(p), 0, 4, (v))
#define RDD_FPM_BBMSG_FREE_FPMINI_TOKEN_ID_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 2, 2, 14, (r))
#define RDD_FPM_BBMSG_FREE_FPMINI_TOKEN_ID_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 2, 2, 14, (v))
#define RDD_FPM_BBMSG_FREE_FPMINI_TOKEN_ID_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 2, 2, 14, (r), core_id)
#define RDD_FPM_BBMSG_FREE_FPMINI_TOKEN_ID_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 2, 2, 14, (v), core_id)
#define RDD_FPM_BBMSG_FREE_FPMINI_TOKEN_ID_READ(r, p)                                       RDP_FIELD_MREAD_16((uint8_t *)(p) + 2, 2, 14, (r))
#define RDD_FPM_BBMSG_FREE_FPMINI_TOKEN_ID_WRITE(v, p)                                      RDP_FIELD_MWRITE_16((uint8_t *)(p) + 2, 2, 14, (v))
#define RDD_FPM_BBMSG_FREE_FPMINI_ONLY_READ_G(r, g, idx)                                    GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 3, 1, 1, (r))
#define RDD_FPM_BBMSG_FREE_FPMINI_ONLY_WRITE_G(v, g, idx)                                   GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 3, 1, 1, (v))
#define RDD_FPM_BBMSG_FREE_FPMINI_ONLY_READ_CORE(r, g, idx, core_id)                        CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 3, 1, 1, (r), core_id)
#define RDD_FPM_BBMSG_FREE_FPMINI_ONLY_WRITE_CORE(v, g, idx, core_id)                       CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 3, 1, 1, (v), core_id)
#define RDD_FPM_BBMSG_FREE_FPMINI_ONLY_READ(r, p)                                           RDP_FIELD_MREAD_8((uint8_t *)(p) + 3, 1, 1, (r))
#define RDD_FPM_BBMSG_FREE_FPMINI_ONLY_WRITE(v, p)                                          RDP_FIELD_MWRITE_8((uint8_t *)(p) + 3, 1, 1, (v))
#define RDD_FPM_BBMSG_FREE_FPMINI_EN_READ_G(r, g, idx)                                      GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 3, 0, 1, (r))
#define RDD_FPM_BBMSG_FREE_FPMINI_EN_WRITE_G(v, g, idx)                                     GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 3, 0, 1, (v))
#define RDD_FPM_BBMSG_FREE_FPMINI_EN_READ_CORE(r, g, idx, core_id)                          CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 3, 0, 1, (r), core_id)
#define RDD_FPM_BBMSG_FREE_FPMINI_EN_WRITE_CORE(v, g, idx, core_id)                         CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 3, 0, 1, (v), core_id)
#define RDD_FPM_BBMSG_FREE_FPMINI_EN_READ(r, p)                                             RDP_FIELD_MREAD_8((uint8_t *)(p) + 3, 0, 1, (r))
#define RDD_FPM_BBMSG_FREE_FPMINI_EN_WRITE(v, p)                                            RDP_FIELD_MWRITE_8((uint8_t *)(p) + 3, 0, 1, (v))
#define RDD_FPM_BBMSG_FREE_WKUP_ENABLE_READ_G(r, g, idx)                                    GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 5, 5, 1, (r))
#define RDD_FPM_BBMSG_FREE_WKUP_ENABLE_WRITE_G(v, g, idx)                                   GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 5, 5, 1, (v))
#define RDD_FPM_BBMSG_FREE_WKUP_ENABLE_READ_CORE(r, g, idx, core_id)                        CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 5, 5, 1, (r), core_id)
#define RDD_FPM_BBMSG_FREE_WKUP_ENABLE_WRITE_CORE(v, g, idx, core_id)                       CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 5, 5, 1, (v), core_id)
#define RDD_FPM_BBMSG_FREE_WKUP_ENABLE_READ(r, p)                                           RDP_FIELD_MREAD_8((uint8_t *)(p) + 5, 5, 1, (r))
#define RDD_FPM_BBMSG_FREE_WKUP_ENABLE_WRITE(v, p)                                          RDP_FIELD_MWRITE_8((uint8_t *)(p) + 5, 5, 1, (v))
#define RDD_FPM_BBMSG_FREE_POOL_NUM_READ_G(r, g, idx)                                       GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 5, 3, 2, (r))
#define RDD_FPM_BBMSG_FREE_POOL_NUM_WRITE_G(v, g, idx)                                      GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 5, 3, 2, (v))
#define RDD_FPM_BBMSG_FREE_POOL_NUM_READ_CORE(r, g, idx, core_id)                           CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 5, 3, 2, (r), core_id)
#define RDD_FPM_BBMSG_FREE_POOL_NUM_WRITE_CORE(v, g, idx, core_id)                          CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 5, 3, 2, (v), core_id)
#define RDD_FPM_BBMSG_FREE_POOL_NUM_READ(r, p)                                              RDP_FIELD_MREAD_8((uint8_t *)(p) + 5, 3, 2, (r))
#define RDD_FPM_BBMSG_FREE_POOL_NUM_WRITE(v, p)                                             RDP_FIELD_MWRITE_8((uint8_t *)(p) + 5, 3, 2, (v))
#define RDD_FPM_BBMSG_FREE_BUFFER_NUM_READ_G(r, g, idx)                                     GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 4, 0, 19, (r))
#define RDD_FPM_BBMSG_FREE_BUFFER_NUM_WRITE_G(v, g, idx)                                    GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 4, 0, 19, (v))
#define RDD_FPM_BBMSG_FREE_BUFFER_NUM_READ_CORE(r, g, idx, core_id)                         CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 4, 0, 19, (r), core_id)
#define RDD_FPM_BBMSG_FREE_BUFFER_NUM_WRITE_CORE(v, g, idx, core_id)                        CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(FPM_BBMSG_FREE_STRUCT) + 4, 0, 19, (v), core_id)
#define RDD_FPM_BBMSG_FREE_BUFFER_NUM_READ(r, p)                                            RDP_FIELD_MREAD_32((uint8_t *)(p) + 4, 0, 19, (r))
#define RDD_FPM_BBMSG_FREE_BUFFER_NUM_WRITE(v, p)                                           RDP_FIELD_MWRITE_32((uint8_t *)(p) + 4, 0, 19, (v))
/* <<<FPM_BBMSG_FREE_STRUCT */


/* >>>FPM_BBMSG_REPLY_STRUCT */
typedef union
    {
    uint8_t word_8[8];
    uint16_t word_16[4];
    uint32_t word_32[2];
    uint64_t dword_64[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint32_t	reserved0       	;
        uint32_t	reserved1       	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	fpmini_above_thr	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	fpmini_reply    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	exclusive       	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	nack            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	ack             	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	pool_number     	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	buffer_num      	:19	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	valid           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#else
        uint32_t	reserved0       	;
        uint32_t	valid           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	buffer_num      	:19	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	pool_number     	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	ack             	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	nack            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	exclusive       	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	fpmini_reply    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	fpmini_above_thr	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1       	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(8))) FPM_BBMSG_REPLY_STRUCT;

#define RDD_FPM_BBMSG_REPLY_FPMINI_ABOVE_THR_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 4, 2, 1, (r))
#define RDD_FPM_BBMSG_REPLY_FPMINI_ABOVE_THR_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 4, 2, 1, (v))
#define RDD_FPM_BBMSG_REPLY_FPMINI_ABOVE_THR_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 4, 2, 1, (r), core_id)
#define RDD_FPM_BBMSG_REPLY_FPMINI_ABOVE_THR_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 4, 2, 1, (v), core_id)
#define RDD_FPM_BBMSG_REPLY_FPMINI_ABOVE_THR_READ(r, p)                                       RDP_FIELD_MREAD_8((uint8_t *)(p) + 4, 2, 1, (r))
#define RDD_FPM_BBMSG_REPLY_FPMINI_ABOVE_THR_WRITE(v, p)                                      RDP_FIELD_MWRITE_8((uint8_t *)(p) + 4, 2, 1, (v))
#define RDD_FPM_BBMSG_REPLY_FPMINI_REPLY_READ_G(r, g, idx)                                    GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 4, 1, 1, (r))
#define RDD_FPM_BBMSG_REPLY_FPMINI_REPLY_WRITE_G(v, g, idx)                                   GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 4, 1, 1, (v))
#define RDD_FPM_BBMSG_REPLY_FPMINI_REPLY_READ_CORE(r, g, idx, core_id)                        CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 4, 1, 1, (r), core_id)
#define RDD_FPM_BBMSG_REPLY_FPMINI_REPLY_WRITE_CORE(v, g, idx, core_id)                       CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 4, 1, 1, (v), core_id)
#define RDD_FPM_BBMSG_REPLY_FPMINI_REPLY_READ(r, p)                                           RDP_FIELD_MREAD_8((uint8_t *)(p) + 4, 1, 1, (r))
#define RDD_FPM_BBMSG_REPLY_FPMINI_REPLY_WRITE(v, p)                                          RDP_FIELD_MWRITE_8((uint8_t *)(p) + 4, 1, 1, (v))
#define RDD_FPM_BBMSG_REPLY_EXCLUSIVE_READ_G(r, g, idx)                                       GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 4, 0, 1, (r))
#define RDD_FPM_BBMSG_REPLY_EXCLUSIVE_WRITE_G(v, g, idx)                                      GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 4, 0, 1, (v))
#define RDD_FPM_BBMSG_REPLY_EXCLUSIVE_READ_CORE(r, g, idx, core_id)                           CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 4, 0, 1, (r), core_id)
#define RDD_FPM_BBMSG_REPLY_EXCLUSIVE_WRITE_CORE(v, g, idx, core_id)                          CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 4, 0, 1, (v), core_id)
#define RDD_FPM_BBMSG_REPLY_EXCLUSIVE_READ(r, p)                                              RDP_FIELD_MREAD_8((uint8_t *)(p) + 4, 0, 1, (r))
#define RDD_FPM_BBMSG_REPLY_EXCLUSIVE_WRITE(v, p)                                             RDP_FIELD_MWRITE_8((uint8_t *)(p) + 4, 0, 1, (v))
#define RDD_FPM_BBMSG_REPLY_NACK_READ_G(r, g, idx)                                            GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 5, 7, 1, (r))
#define RDD_FPM_BBMSG_REPLY_NACK_WRITE_G(v, g, idx)                                           GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 5, 7, 1, (v))
#define RDD_FPM_BBMSG_REPLY_NACK_READ_CORE(r, g, idx, core_id)                                CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 5, 7, 1, (r), core_id)
#define RDD_FPM_BBMSG_REPLY_NACK_WRITE_CORE(v, g, idx, core_id)                               CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 5, 7, 1, (v), core_id)
#define RDD_FPM_BBMSG_REPLY_NACK_READ(r, p)                                                   RDP_FIELD_MREAD_8((uint8_t *)(p) + 5, 7, 1, (r))
#define RDD_FPM_BBMSG_REPLY_NACK_WRITE(v, p)                                                  RDP_FIELD_MWRITE_8((uint8_t *)(p) + 5, 7, 1, (v))
#define RDD_FPM_BBMSG_REPLY_ACK_READ_G(r, g, idx)                                             GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 5, 6, 1, (r))
#define RDD_FPM_BBMSG_REPLY_ACK_WRITE_G(v, g, idx)                                            GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 5, 6, 1, (v))
#define RDD_FPM_BBMSG_REPLY_ACK_READ_CORE(r, g, idx, core_id)                                 CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 5, 6, 1, (r), core_id)
#define RDD_FPM_BBMSG_REPLY_ACK_WRITE_CORE(v, g, idx, core_id)                                CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 5, 6, 1, (v), core_id)
#define RDD_FPM_BBMSG_REPLY_ACK_READ(r, p)                                                    RDP_FIELD_MREAD_8((uint8_t *)(p) + 5, 6, 1, (r))
#define RDD_FPM_BBMSG_REPLY_ACK_WRITE(v, p)                                                   RDP_FIELD_MWRITE_8((uint8_t *)(p) + 5, 6, 1, (v))
#define RDD_FPM_BBMSG_REPLY_POOL_NUMBER_READ_G(r, g, idx)                                     GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 5, 4, 2, (r))
#define RDD_FPM_BBMSG_REPLY_POOL_NUMBER_WRITE_G(v, g, idx)                                    GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 5, 4, 2, (v))
#define RDD_FPM_BBMSG_REPLY_POOL_NUMBER_READ_CORE(r, g, idx, core_id)                         CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 5, 4, 2, (r), core_id)
#define RDD_FPM_BBMSG_REPLY_POOL_NUMBER_WRITE_CORE(v, g, idx, core_id)                        CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 5, 4, 2, (v), core_id)
#define RDD_FPM_BBMSG_REPLY_POOL_NUMBER_READ(r, p)                                            RDP_FIELD_MREAD_8((uint8_t *)(p) + 5, 4, 2, (r))
#define RDD_FPM_BBMSG_REPLY_POOL_NUMBER_WRITE(v, p)                                           RDP_FIELD_MWRITE_8((uint8_t *)(p) + 5, 4, 2, (v))
#define RDD_FPM_BBMSG_REPLY_BUFFER_NUM_READ_G(r, g, idx)                                      GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 4, 1, 19, (r))
#define RDD_FPM_BBMSG_REPLY_BUFFER_NUM_WRITE_G(v, g, idx)                                     GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 4, 1, 19, (v))
#define RDD_FPM_BBMSG_REPLY_BUFFER_NUM_READ_CORE(r, g, idx, core_id)                          CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 4, 1, 19, (r), core_id)
#define RDD_FPM_BBMSG_REPLY_BUFFER_NUM_WRITE_CORE(v, g, idx, core_id)                         CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 4, 1, 19, (v), core_id)
#define RDD_FPM_BBMSG_REPLY_BUFFER_NUM_READ(r, p)                                             RDP_FIELD_MREAD_32((uint8_t *)(p) + 4, 1, 19, (r))
#define RDD_FPM_BBMSG_REPLY_BUFFER_NUM_WRITE(v, p)                                            RDP_FIELD_MWRITE_32((uint8_t *)(p) + 4, 1, 19, (v))
#define RDD_FPM_BBMSG_REPLY_VALID_READ_G(r, g, idx)                                           GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 7, 0, 1, (r))
#define RDD_FPM_BBMSG_REPLY_VALID_WRITE_G(v, g, idx)                                          GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 7, 0, 1, (v))
#define RDD_FPM_BBMSG_REPLY_VALID_READ_CORE(r, g, idx, core_id)                               CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 7, 0, 1, (r), core_id)
#define RDD_FPM_BBMSG_REPLY_VALID_WRITE_CORE(v, g, idx, core_id)                              CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(FPM_BBMSG_REPLY_STRUCT) + 7, 0, 1, (v), core_id)
#define RDD_FPM_BBMSG_REPLY_VALID_READ(r, p)                                                  RDP_FIELD_MREAD_8((uint8_t *)(p) + 7, 0, 1, (r))
#define RDD_FPM_BBMSG_REPLY_VALID_WRITE(v, p)                                                 RDP_FIELD_MWRITE_8((uint8_t *)(p) + 7, 0, 1, (v))
/* <<<FPM_BBMSG_REPLY_STRUCT */


/* >>>DMA_COMMAND_DATA_STRUCT */
typedef union
    {
    uint8_t word_8[4];
    uint16_t word_16[2];
    uint32_t word_32[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
	/* Union WORD 0 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	payload_offset_sop	; /* This is a field union */
		};
		/* Sub Union 1 */
		struct{
        uint32_t	reserved0           	:6	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of payload_offset_sop union */
        uint32_t	ing_ch              	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of payload_offset_sop union */
        uint32_t	sop                 	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of payload_offset_sop union */
        uint32_t	bn                  	:15	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of payload_offset_sop union */
		};
		/* Sub Union 2 */
		struct{
        uint32_t	sop_fpm             	:10	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of payload_offset_sop union */
        uint32_t	reserved1           	:3	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of payload_offset_sop union */
        uint32_t	bn_fpm              	:19	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of payload_offset_sop union */
		};
	};
#else
	/* Union WORD 0 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	payload_offset_sop	; /* This is a field union */
		};
		/* Sub Union 1 */
		struct{
        uint32_t	bn                  	:15	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of payload_offset_sop union */
        uint32_t	sop                 	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of payload_offset_sop union */
        uint32_t	ing_ch              	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of payload_offset_sop union */
        uint32_t	reserved0           	:6	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of payload_offset_sop union */
		};
		/* Sub Union 2 */
		struct{
        uint32_t	bn_fpm              	:19	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of payload_offset_sop union */
        uint32_t	reserved1           	:3	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of payload_offset_sop union */
        uint32_t	sop_fpm             	:10	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of payload_offset_sop union */
		};
	};
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(4))) DMA_COMMAND_DATA_STRUCT;

#define RDD_DMA_COMMAND_DATA_PAYLOAD_OFFSET_SOP_READ_G(r, g, idx)                       GROUP_MREAD_32((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT), (r))
#define RDD_DMA_COMMAND_DATA_PAYLOAD_OFFSET_SOP_WRITE_G(v, g, idx)                      GROUP_MWRITE_32((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT), (v))
#define RDD_DMA_COMMAND_DATA_PAYLOAD_OFFSET_SOP_READ_CORE(r, g, idx, core_id)           CORE_MREAD_32((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT), (r), core_id)
#define RDD_DMA_COMMAND_DATA_PAYLOAD_OFFSET_SOP_WRITE_CORE(v, g, idx, core_id)          CORE_MWRITE_32((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT), (v), core_id)
#define RDD_DMA_COMMAND_DATA_PAYLOAD_OFFSET_SOP_READ(r, p)                              MREAD_32((uint8_t *)(p), (r))
#define RDD_DMA_COMMAND_DATA_PAYLOAD_OFFSET_SOP_WRITE(v, p)                             MWRITE_32((uint8_t *)(p), (v))
#define RDD_DMA_COMMAND_DATA_ING_CH_READ_G(r, g, idx)                                   GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT), 6, 4, (r))
#define RDD_DMA_COMMAND_DATA_ING_CH_WRITE_G(v, g, idx)                                  GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT), 6, 4, (v))
#define RDD_DMA_COMMAND_DATA_ING_CH_READ_CORE(r, g, idx, core_id)                       CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT), 6, 4, (r), core_id)
#define RDD_DMA_COMMAND_DATA_ING_CH_WRITE_CORE(v, g, idx, core_id)                      CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT), 6, 4, (v), core_id)
#define RDD_DMA_COMMAND_DATA_ING_CH_READ(r, p)                                          RDP_FIELD_MREAD_16((uint8_t *)(p), 6, 4, (r))
#define RDD_DMA_COMMAND_DATA_ING_CH_WRITE(v, p)                                         RDP_FIELD_MWRITE_16((uint8_t *)(p), 6, 4, (v))
#define RDD_DMA_COMMAND_DATA_SOP_READ_G(r, g, idx)                                      GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT) + 0, 15, 7, (r))
#define RDD_DMA_COMMAND_DATA_SOP_WRITE_G(v, g, idx)                                     GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT) + 0, 15, 7, (v))
#define RDD_DMA_COMMAND_DATA_SOP_READ_CORE(r, g, idx, core_id)                          CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT) + 0, 15, 7, (r), core_id)
#define RDD_DMA_COMMAND_DATA_SOP_WRITE_CORE(v, g, idx, core_id)                         CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT) + 0, 15, 7, (v), core_id)
#define RDD_DMA_COMMAND_DATA_SOP_READ(r, p)                                             RDP_FIELD_MREAD_32((uint8_t *)(p) + 0, 15, 7, (r))
#define RDD_DMA_COMMAND_DATA_SOP_WRITE(v, p)                                            RDP_FIELD_MWRITE_32((uint8_t *)(p) + 0, 15, 7, (v))
#define RDD_DMA_COMMAND_DATA_BN_READ_G(r, g, idx)                                       GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT) + 2, 0, 15, (r))
#define RDD_DMA_COMMAND_DATA_BN_WRITE_G(v, g, idx)                                      GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT) + 2, 0, 15, (v))
#define RDD_DMA_COMMAND_DATA_BN_READ_CORE(r, g, idx, core_id)                           CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT) + 2, 0, 15, (r), core_id)
#define RDD_DMA_COMMAND_DATA_BN_WRITE_CORE(v, g, idx, core_id)                          CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT) + 2, 0, 15, (v), core_id)
#define RDD_DMA_COMMAND_DATA_BN_READ(r, p)                                              RDP_FIELD_MREAD_16((uint8_t *)(p) + 2, 0, 15, (r))
#define RDD_DMA_COMMAND_DATA_BN_WRITE(v, p)                                             RDP_FIELD_MWRITE_16((uint8_t *)(p) + 2, 0, 15, (v))
#define RDD_DMA_COMMAND_DATA_SOP_FPM_READ_G(r, g, idx)                                  GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT), 6, 10, (r))
#define RDD_DMA_COMMAND_DATA_SOP_FPM_WRITE_G(v, g, idx)                                 GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT), 6, 10, (v))
#define RDD_DMA_COMMAND_DATA_SOP_FPM_READ_CORE(r, g, idx, core_id)                      CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT), 6, 10, (r), core_id)
#define RDD_DMA_COMMAND_DATA_SOP_FPM_WRITE_CORE(v, g, idx, core_id)                     CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT), 6, 10, (v), core_id)
#define RDD_DMA_COMMAND_DATA_SOP_FPM_READ(r, p)                                         RDP_FIELD_MREAD_16((uint8_t *)(p), 6, 10, (r))
#define RDD_DMA_COMMAND_DATA_SOP_FPM_WRITE(v, p)                                        RDP_FIELD_MWRITE_16((uint8_t *)(p), 6, 10, (v))
#define RDD_DMA_COMMAND_DATA_BN_FPM_READ_G(r, g, idx)                                   GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT) + 0, 0, 19, (r))
#define RDD_DMA_COMMAND_DATA_BN_FPM_WRITE_G(v, g, idx)                                  GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT) + 0, 0, 19, (v))
#define RDD_DMA_COMMAND_DATA_BN_FPM_READ_CORE(r, g, idx, core_id)                       CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT) + 0, 0, 19, (r), core_id)
#define RDD_DMA_COMMAND_DATA_BN_FPM_WRITE_CORE(v, g, idx, core_id)                      CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(DMA_COMMAND_DATA_STRUCT) + 0, 0, 19, (v), core_id)
#define RDD_DMA_COMMAND_DATA_BN_FPM_READ(r, p)                                          RDP_FIELD_MREAD_32((uint8_t *)(p) + 0, 0, 19, (r))
#define RDD_DMA_COMMAND_DATA_BN_FPM_WRITE(v, p)                                         RDP_FIELD_MWRITE_32((uint8_t *)(p) + 0, 0, 19, (v))
/* <<<DMA_COMMAND_DATA_STRUCT */


/* >>>CPU_RING_DESCRIPTOR_STRUCT */
typedef union
    {
    uint8_t word_8[16];
    uint16_t word_16[8];
    uint32_t word_32[4];
    uint64_t dword_64[2];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint32_t	size_of_entry    	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	number_of_entries	:11	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint16_t	interrupt_id     	;
        uint16_t	drop_counter     	;
        uint16_t	write_idx        	;
        uint32_t	base_addr_low    	;
        uint16_t	read_idx         	;
        uint8_t	reserved0        	;
        uint8_t	base_addr_high   	;
#else
        uint16_t	interrupt_id     	;
        uint32_t	number_of_entries	:11	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	size_of_entry    	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint16_t	write_idx        	;
        uint16_t	drop_counter     	;
        uint32_t	base_addr_low    	;
        uint8_t	base_addr_high   	;
        uint8_t	reserved0        	;
        uint16_t	read_idx         	;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(8))) CPU_RING_DESCRIPTOR_STRUCT;

#define RDD_CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_READ_G(r, g, idx)                                    GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT), 3, 5, (r))
#define RDD_CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_WRITE_G(v, g, idx)                                   GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT), 3, 5, (v))
#define RDD_CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_READ_CORE(r, g, idx, core_id)                        CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT), 3, 5, (r), core_id)
#define RDD_CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_WRITE_CORE(v, g, idx, core_id)                       CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT), 3, 5, (v), core_id)
#define RDD_CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_READ(r, p)                                           RDP_FIELD_MREAD_8((uint8_t *)(p), 3, 5, (r))
#define RDD_CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_WRITE(v, p)                                          RDP_FIELD_MWRITE_8((uint8_t *)(p), 3, 5, (v))
#define RDD_CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT), 0, 11, (r))
#define RDD_CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT), 0, 11, (v))
#define RDD_CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT), 0, 11, (r), core_id)
#define RDD_CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT), 0, 11, (v), core_id)
#define RDD_CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_READ(r, p)                                       RDP_FIELD_MREAD_16((uint8_t *)(p), 0, 11, (r))
#define RDD_CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_WRITE(v, p)                                      RDP_FIELD_MWRITE_16((uint8_t *)(p), 0, 11, (v))
#define RDD_CPU_RING_DESCRIPTOR_INTERRUPT_ID_READ_G(r, g, idx)                                     GROUP_MREAD_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 2, (r))
#define RDD_CPU_RING_DESCRIPTOR_INTERRUPT_ID_WRITE_G(v, g, idx)                                    GROUP_MWRITE_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 2, (v))
#define RDD_CPU_RING_DESCRIPTOR_INTERRUPT_ID_READ_CORE(r, g, idx, core_id)                         CORE_MREAD_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 2, (r), core_id)
#define RDD_CPU_RING_DESCRIPTOR_INTERRUPT_ID_WRITE_CORE(v, g, idx, core_id)                        CORE_MWRITE_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 2, (v), core_id)
#define RDD_CPU_RING_DESCRIPTOR_INTERRUPT_ID_READ(r, p)                                            MREAD_16((uint8_t *)(p) + 2, (r))
#define RDD_CPU_RING_DESCRIPTOR_INTERRUPT_ID_WRITE(v, p)                                           MWRITE_16((uint8_t *)(p) + 2, (v))
#define RDD_CPU_RING_DESCRIPTOR_DROP_COUNTER_READ_G(r, g, idx)                                     GROUP_MREAD_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 4, (r))
#define RDD_CPU_RING_DESCRIPTOR_DROP_COUNTER_WRITE_G(v, g, idx)                                    GROUP_MWRITE_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 4, (v))
#define RDD_CPU_RING_DESCRIPTOR_DROP_COUNTER_READ_CORE(r, g, idx, core_id)                         CORE_MREAD_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 4, (r), core_id)
#define RDD_CPU_RING_DESCRIPTOR_DROP_COUNTER_WRITE_CORE(v, g, idx, core_id)                        CORE_MWRITE_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 4, (v), core_id)
#define RDD_CPU_RING_DESCRIPTOR_DROP_COUNTER_READ(r, p)                                            MREAD_16((uint8_t *)(p) + 4, (r))
#define RDD_CPU_RING_DESCRIPTOR_DROP_COUNTER_WRITE(v, p)                                           MWRITE_16((uint8_t *)(p) + 4, (v))
#define RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_READ_G(r, g, idx)                                        GROUP_MREAD_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 6, (r))
#define RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_WRITE_G(v, g, idx)                                       GROUP_MWRITE_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 6, (v))
#define RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_READ_CORE(r, g, idx, core_id)                            CORE_MREAD_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 6, (r), core_id)
#define RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_WRITE_CORE(v, g, idx, core_id)                           CORE_MWRITE_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 6, (v), core_id)
#define RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_READ(r, p)                                               MREAD_16((uint8_t *)(p) + 6, (r))
#define RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_WRITE(v, p)                                              MWRITE_16((uint8_t *)(p) + 6, (v))
#define RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_READ_G(r, g, idx)                                    GROUP_MREAD_32((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 8, (r))
#define RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_WRITE_G(v, g, idx)                                   GROUP_MWRITE_32((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 8, (v))
#define RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_READ_CORE(r, g, idx, core_id)                        CORE_MREAD_32((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 8, (r), core_id)
#define RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_WRITE_CORE(v, g, idx, core_id)                       CORE_MWRITE_32((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 8, (v), core_id)
#define RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_READ(r, p)                                           MREAD_32((uint8_t *)(p) + 8, (r))
#define RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_WRITE(v, p)                                          MWRITE_32((uint8_t *)(p) + 8, (v))
#define RDD_CPU_RING_DESCRIPTOR_READ_IDX_READ_G(r, g, idx)                                         GROUP_MREAD_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 12, (r))
#define RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_G(v, g, idx)                                        GROUP_MWRITE_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 12, (v))
#define RDD_CPU_RING_DESCRIPTOR_READ_IDX_READ_CORE(r, g, idx, core_id)                             CORE_MREAD_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 12, (r), core_id)
#define RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_CORE(v, g, idx, core_id)                            CORE_MWRITE_16((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 12, (v), core_id)
#define RDD_CPU_RING_DESCRIPTOR_READ_IDX_READ(r, p)                                                MREAD_16((uint8_t *)(p) + 12, (r))
#define RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE(v, p)                                               MWRITE_16((uint8_t *)(p) + 12, (v))
#define RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_READ_G(r, g, idx)                                   GROUP_MREAD_8((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 15, (r))
#define RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_WRITE_G(v, g, idx)                                  GROUP_MWRITE_8((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 15, (v))
#define RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_READ_CORE(r, g, idx, core_id)                       CORE_MREAD_8((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 15, (r), core_id)
#define RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_WRITE_CORE(v, g, idx, core_id)                      CORE_MWRITE_8((g), (idx)*sizeof(CPU_RING_DESCRIPTOR_STRUCT) + 15, (v), core_id)
#define RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_READ(r, p)                                          MREAD_8((uint8_t *)(p) + 15, (r))
#define RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_WRITE(v, p)                                         MWRITE_8((uint8_t *)(p) + 15, (v))
/* <<<CPU_RING_DESCRIPTOR_STRUCT */


/* >>>PERIPHERALS_STS_STRUCT */
typedef union
    {
    uint8_t word_8[4];
    uint16_t word_16[2];
    uint32_t word_32[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint32_t	scheduler_debug           	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	next_thread_is_ready      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	next_thread_number        	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	current_thread_number     	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1                 	:3	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	timer_1_status            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	timer_0_status            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved2                 	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	ram_read_command_fifo_full	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	core_id                   	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	bb_message_pending        	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	bbtx_command_fifo_is_empty	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	bbtx_command_fifo_full    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	dma_command_fifo_full     	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#else
        uint32_t	dma_command_fifo_full     	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	bbtx_command_fifo_full    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	bbtx_command_fifo_is_empty	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	bb_message_pending        	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	core_id                   	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	ram_read_command_fifo_full	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved2                 	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	timer_0_status            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	timer_1_status            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1                 	:3	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	current_thread_number     	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	next_thread_number        	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	next_thread_is_ready      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	scheduler_debug           	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(4))) PERIPHERALS_STS_STRUCT;

#define RDD_PERIPHERALS_STS_SCHEDULER_DEBUG_READ_G(r, g, idx)                                           GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT), 3, 5, (r))
#define RDD_PERIPHERALS_STS_SCHEDULER_DEBUG_WRITE_G(v, g, idx)                                          GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT), 3, 5, (v))
#define RDD_PERIPHERALS_STS_SCHEDULER_DEBUG_READ_CORE(r, g, idx, core_id)                               CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT), 3, 5, (r), core_id)
#define RDD_PERIPHERALS_STS_SCHEDULER_DEBUG_WRITE_CORE(v, g, idx, core_id)                              CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT), 3, 5, (v), core_id)
#define RDD_PERIPHERALS_STS_SCHEDULER_DEBUG_READ(r, p)                                                  RDP_FIELD_MREAD_8((uint8_t *)(p), 3, 5, (r))
#define RDD_PERIPHERALS_STS_SCHEDULER_DEBUG_WRITE(v, p)                                                 RDP_FIELD_MWRITE_8((uint8_t *)(p), 3, 5, (v))
#define RDD_PERIPHERALS_STS_NEXT_THREAD_IS_READY_READ_G(r, g, idx)                                      GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT), 2, 1, (r))
#define RDD_PERIPHERALS_STS_NEXT_THREAD_IS_READY_WRITE_G(v, g, idx)                                     GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT), 2, 1, (v))
#define RDD_PERIPHERALS_STS_NEXT_THREAD_IS_READY_READ_CORE(r, g, idx, core_id)                          CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT), 2, 1, (r), core_id)
#define RDD_PERIPHERALS_STS_NEXT_THREAD_IS_READY_WRITE_CORE(v, g, idx, core_id)                         CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT), 2, 1, (v), core_id)
#define RDD_PERIPHERALS_STS_NEXT_THREAD_IS_READY_READ(r, p)                                             RDP_FIELD_MREAD_8((uint8_t *)(p), 2, 1, (r))
#define RDD_PERIPHERALS_STS_NEXT_THREAD_IS_READY_WRITE(v, p)                                            RDP_FIELD_MWRITE_8((uint8_t *)(p), 2, 1, (v))
#define RDD_PERIPHERALS_STS_NEXT_THREAD_NUMBER_READ_G(r, g, idx)                                        GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT), 5, 5, (r))
#define RDD_PERIPHERALS_STS_NEXT_THREAD_NUMBER_WRITE_G(v, g, idx)                                       GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT), 5, 5, (v))
#define RDD_PERIPHERALS_STS_NEXT_THREAD_NUMBER_READ_CORE(r, g, idx, core_id)                            CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT), 5, 5, (r), core_id)
#define RDD_PERIPHERALS_STS_NEXT_THREAD_NUMBER_WRITE_CORE(v, g, idx, core_id)                           CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT), 5, 5, (v), core_id)
#define RDD_PERIPHERALS_STS_NEXT_THREAD_NUMBER_READ(r, p)                                               RDP_FIELD_MREAD_16((uint8_t *)(p), 5, 5, (r))
#define RDD_PERIPHERALS_STS_NEXT_THREAD_NUMBER_WRITE(v, p)                                              RDP_FIELD_MWRITE_16((uint8_t *)(p), 5, 5, (v))
#define RDD_PERIPHERALS_STS_CURRENT_THREAD_NUMBER_READ_G(r, g, idx)                                     GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 1, 0, 5, (r))
#define RDD_PERIPHERALS_STS_CURRENT_THREAD_NUMBER_WRITE_G(v, g, idx)                                    GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 1, 0, 5, (v))
#define RDD_PERIPHERALS_STS_CURRENT_THREAD_NUMBER_READ_CORE(r, g, idx, core_id)                         CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 1, 0, 5, (r), core_id)
#define RDD_PERIPHERALS_STS_CURRENT_THREAD_NUMBER_WRITE_CORE(v, g, idx, core_id)                        CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 1, 0, 5, (v), core_id)
#define RDD_PERIPHERALS_STS_CURRENT_THREAD_NUMBER_READ(r, p)                                            RDP_FIELD_MREAD_8((uint8_t *)(p) + 1, 0, 5, (r))
#define RDD_PERIPHERALS_STS_CURRENT_THREAD_NUMBER_WRITE(v, p)                                           RDP_FIELD_MWRITE_8((uint8_t *)(p) + 1, 0, 5, (v))
#define RDD_PERIPHERALS_STS_TIMER_1_STATUS_READ_G(r, g, idx)                                            GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 2, 4, 1, (r))
#define RDD_PERIPHERALS_STS_TIMER_1_STATUS_WRITE_G(v, g, idx)                                           GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 2, 4, 1, (v))
#define RDD_PERIPHERALS_STS_TIMER_1_STATUS_READ_CORE(r, g, idx, core_id)                                CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 2, 4, 1, (r), core_id)
#define RDD_PERIPHERALS_STS_TIMER_1_STATUS_WRITE_CORE(v, g, idx, core_id)                               CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 2, 4, 1, (v), core_id)
#define RDD_PERIPHERALS_STS_TIMER_1_STATUS_READ(r, p)                                                   RDP_FIELD_MREAD_8((uint8_t *)(p) + 2, 4, 1, (r))
#define RDD_PERIPHERALS_STS_TIMER_1_STATUS_WRITE(v, p)                                                  RDP_FIELD_MWRITE_8((uint8_t *)(p) + 2, 4, 1, (v))
#define RDD_PERIPHERALS_STS_TIMER_0_STATUS_READ_G(r, g, idx)                                            GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 2, 3, 1, (r))
#define RDD_PERIPHERALS_STS_TIMER_0_STATUS_WRITE_G(v, g, idx)                                           GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 2, 3, 1, (v))
#define RDD_PERIPHERALS_STS_TIMER_0_STATUS_READ_CORE(r, g, idx, core_id)                                CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 2, 3, 1, (r), core_id)
#define RDD_PERIPHERALS_STS_TIMER_0_STATUS_WRITE_CORE(v, g, idx, core_id)                               CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 2, 3, 1, (v), core_id)
#define RDD_PERIPHERALS_STS_TIMER_0_STATUS_READ(r, p)                                                   RDP_FIELD_MREAD_8((uint8_t *)(p) + 2, 3, 1, (r))
#define RDD_PERIPHERALS_STS_TIMER_0_STATUS_WRITE(v, p)                                                  RDP_FIELD_MWRITE_8((uint8_t *)(p) + 2, 3, 1, (v))
#define RDD_PERIPHERALS_STS_RAM_READ_COMMAND_FIFO_FULL_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 2, 0, 1, (r))
#define RDD_PERIPHERALS_STS_RAM_READ_COMMAND_FIFO_FULL_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 2, 0, 1, (v))
#define RDD_PERIPHERALS_STS_RAM_READ_COMMAND_FIFO_FULL_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 2, 0, 1, (r), core_id)
#define RDD_PERIPHERALS_STS_RAM_READ_COMMAND_FIFO_FULL_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 2, 0, 1, (v), core_id)
#define RDD_PERIPHERALS_STS_RAM_READ_COMMAND_FIFO_FULL_READ(r, p)                                       RDP_FIELD_MREAD_8((uint8_t *)(p) + 2, 0, 1, (r))
#define RDD_PERIPHERALS_STS_RAM_READ_COMMAND_FIFO_FULL_WRITE(v, p)                                      RDP_FIELD_MWRITE_8((uint8_t *)(p) + 2, 0, 1, (v))
#define RDD_PERIPHERALS_STS_CORE_ID_READ_G(r, g, idx)                                                   GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 4, 4, (r))
#define RDD_PERIPHERALS_STS_CORE_ID_WRITE_G(v, g, idx)                                                  GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 4, 4, (v))
#define RDD_PERIPHERALS_STS_CORE_ID_READ_CORE(r, g, idx, core_id)                                       CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 4, 4, (r), core_id)
#define RDD_PERIPHERALS_STS_CORE_ID_WRITE_CORE(v, g, idx, core_id)                                      CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 4, 4, (v), core_id)
#define RDD_PERIPHERALS_STS_CORE_ID_READ(r, p)                                                          RDP_FIELD_MREAD_8((uint8_t *)(p) + 3, 4, 4, (r))
#define RDD_PERIPHERALS_STS_CORE_ID_WRITE(v, p)                                                         RDP_FIELD_MWRITE_8((uint8_t *)(p) + 3, 4, 4, (v))
#define RDD_PERIPHERALS_STS_BB_MESSAGE_PENDING_READ_G(r, g, idx)                                        GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 3, 1, (r))
#define RDD_PERIPHERALS_STS_BB_MESSAGE_PENDING_WRITE_G(v, g, idx)                                       GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 3, 1, (v))
#define RDD_PERIPHERALS_STS_BB_MESSAGE_PENDING_READ_CORE(r, g, idx, core_id)                            CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 3, 1, (r), core_id)
#define RDD_PERIPHERALS_STS_BB_MESSAGE_PENDING_WRITE_CORE(v, g, idx, core_id)                           CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 3, 1, (v), core_id)
#define RDD_PERIPHERALS_STS_BB_MESSAGE_PENDING_READ(r, p)                                               RDP_FIELD_MREAD_8((uint8_t *)(p) + 3, 3, 1, (r))
#define RDD_PERIPHERALS_STS_BB_MESSAGE_PENDING_WRITE(v, p)                                              RDP_FIELD_MWRITE_8((uint8_t *)(p) + 3, 3, 1, (v))
#define RDD_PERIPHERALS_STS_BBTX_COMMAND_FIFO_IS_EMPTY_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 2, 1, (r))
#define RDD_PERIPHERALS_STS_BBTX_COMMAND_FIFO_IS_EMPTY_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 2, 1, (v))
#define RDD_PERIPHERALS_STS_BBTX_COMMAND_FIFO_IS_EMPTY_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 2, 1, (r), core_id)
#define RDD_PERIPHERALS_STS_BBTX_COMMAND_FIFO_IS_EMPTY_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 2, 1, (v), core_id)
#define RDD_PERIPHERALS_STS_BBTX_COMMAND_FIFO_IS_EMPTY_READ(r, p)                                       RDP_FIELD_MREAD_8((uint8_t *)(p) + 3, 2, 1, (r))
#define RDD_PERIPHERALS_STS_BBTX_COMMAND_FIFO_IS_EMPTY_WRITE(v, p)                                      RDP_FIELD_MWRITE_8((uint8_t *)(p) + 3, 2, 1, (v))
#define RDD_PERIPHERALS_STS_BBTX_COMMAND_FIFO_FULL_READ_G(r, g, idx)                                    GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 1, 1, (r))
#define RDD_PERIPHERALS_STS_BBTX_COMMAND_FIFO_FULL_WRITE_G(v, g, idx)                                   GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 1, 1, (v))
#define RDD_PERIPHERALS_STS_BBTX_COMMAND_FIFO_FULL_READ_CORE(r, g, idx, core_id)                        CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 1, 1, (r), core_id)
#define RDD_PERIPHERALS_STS_BBTX_COMMAND_FIFO_FULL_WRITE_CORE(v, g, idx, core_id)                       CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 1, 1, (v), core_id)
#define RDD_PERIPHERALS_STS_BBTX_COMMAND_FIFO_FULL_READ(r, p)                                           RDP_FIELD_MREAD_8((uint8_t *)(p) + 3, 1, 1, (r))
#define RDD_PERIPHERALS_STS_BBTX_COMMAND_FIFO_FULL_WRITE(v, p)                                          RDP_FIELD_MWRITE_8((uint8_t *)(p) + 3, 1, 1, (v))
#define RDD_PERIPHERALS_STS_DMA_COMMAND_FIFO_FULL_READ_G(r, g, idx)                                     GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 0, 1, (r))
#define RDD_PERIPHERALS_STS_DMA_COMMAND_FIFO_FULL_WRITE_G(v, g, idx)                                    GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 0, 1, (v))
#define RDD_PERIPHERALS_STS_DMA_COMMAND_FIFO_FULL_READ_CORE(r, g, idx, core_id)                         CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 0, 1, (r), core_id)
#define RDD_PERIPHERALS_STS_DMA_COMMAND_FIFO_FULL_WRITE_CORE(v, g, idx, core_id)                        CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(PERIPHERALS_STS_STRUCT) + 3, 0, 1, (v), core_id)
#define RDD_PERIPHERALS_STS_DMA_COMMAND_FIFO_FULL_READ(r, p)                                            RDP_FIELD_MREAD_8((uint8_t *)(p) + 3, 0, 1, (r))
#define RDD_PERIPHERALS_STS_DMA_COMMAND_FIFO_FULL_WRITE(v, p)                                           RDP_FIELD_MWRITE_8((uint8_t *)(p) + 3, 0, 1, (v))
/* <<<PERIPHERALS_STS_STRUCT */


/* >>>CPU_RX_DESCRIPTOR_STRUCT */
typedef union
    {
    uint8_t word_8[17];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
	/* Union WORD 0 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	cpu_rx_data_ptr0_union  	; /* This is a field union */
		};
		/* Sub Union 1 */
		struct{
        uint32_t	host_buffer_data_ptr_low          	; /* Member of cpu_rx_data_ptr0_union union */
		};
		/* Sub Union 2 */
		struct{
        uint32_t	fpm_idx                           	:18	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of cpu_rx_data_ptr0_union union */
        uint32_t	reserved0                         	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of cpu_rx_data_ptr0_union union */
		};
		/* Sub Union 3 */
		struct{
        uint32_t	bn0                               	:18	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of cpu_rx_data_ptr0_union union */
        uint32_t	reserved9                         	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of cpu_rx_data_ptr0_union union */
		};
	};
	/* Union WORD 1 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	host_buffer_data_ptr_hi 	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1               	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	abs                     	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	plen                    	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	is_chksum_verified      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved2               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
	/* Union WORD 2 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	is_src_lan              	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	color                   	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	vport                   	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	cpu_rx_src_union        	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* This is a field union */
        uint32_t	data_offset             	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reason                  	:6	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
		/* Sub Union 1 */
		struct{
        uint32_t	reservedSU1_is_src_lan            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_color                 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_vport                 	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	wan_flow_id                       	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of cpu_rx_src_union union */
        uint32_t	reservedSU1_data_offset           	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_reason                	:6	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
		/* Sub Union 2 */
		struct{
        uint32_t	reservedSU2_is_src_lan            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_color                 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_vport                 	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved3                         	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of cpu_rx_src_union union */
        uint32_t	reservedSU2_data_offset           	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_reason                	:6	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
		/* Sub Union 3 */
		struct{
        uint32_t	reservedSU3_is_src_lan            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_color                 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_vport                 	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	ssid                              	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of cpu_rx_src_union union */
        uint32_t	reserved4                         	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of cpu_rx_src_union union */
        uint32_t	reservedSU3_data_offset           	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_reason                	:6	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
	/* Union WORD 3 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	is_exception            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	is_rx_offload           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	is_ucast                	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	mcast_tx_prio_union     	:13	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* This is a field union */
		};
		/* Sub Union 1 */
		struct{
        uint32_t	reservedSU1_is_exception          	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_is_rx_offload         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_is_ucast              	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	mcast_tx_prio                     	:3	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of mcast_tx_prio_union union */
        uint32_t	reserved5                         	:10	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of mcast_tx_prio_union union */
		};
		/* Sub Union 2 */
		struct{
        uint32_t	reservedSU2_is_exception          	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_is_rx_offload         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_is_ucast              	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved6                         	:3	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of mcast_tx_prio_union union */
        uint32_t	metadata_0                        	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of mcast_tx_prio_union union */
        uint32_t	reserved7                         	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of mcast_tx_prio_union union */
		};
		/* Sub Union 3 */
		struct{
        uint32_t	reservedSU3_is_exception          	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_is_rx_offload         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_is_ucast              	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	omci_enc_key_index                	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of mcast_tx_prio_union union */
        uint32_t	reserved8                         	:11	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of mcast_tx_prio_union union */
		};
	};
	/* Union WORD 4 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	wl_metadata             	:18	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
#else
	/* Union WORD 0 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	cpu_rx_data_ptr0_union  	; /* This is a field union */
		};
		/* Sub Union 1 */
		struct{
        uint32_t	host_buffer_data_ptr_low          	; /* Member of cpu_rx_data_ptr0_union union */
		};
		/* Sub Union 2 */
		struct{
        uint32_t	reserved0                         	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of cpu_rx_data_ptr0_union union */
        uint32_t	fpm_idx                           	:18	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of cpu_rx_data_ptr0_union union */
		};
		/* Sub Union 3 */
		struct{
        uint32_t	reserved9                         	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of cpu_rx_data_ptr0_union union */
        uint32_t	bn0                               	:18	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of cpu_rx_data_ptr0_union union */
		};
	};
	/* Union WORD 1 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	reserved2               	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	is_chksum_verified      	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	plen                    	:14	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	abs                     	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1               	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	host_buffer_data_ptr_hi 	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
	/* Union WORD 2 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	reason                  	:6	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	data_offset             	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	cpu_rx_src_union        	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* This is a field union */
        uint32_t	vport                   	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	color                   	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	is_src_lan              	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
		/* Sub Union 1 */
		struct{
        uint32_t	reservedSU1_reason                	:6	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_data_offset           	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	wan_flow_id                       	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of cpu_rx_src_union union */
        uint32_t	reservedSU1_vport                 	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_color                 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_is_src_lan            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
		/* Sub Union 2 */
		struct{
        uint32_t	reservedSU2_reason                	:6	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_data_offset           	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved3                         	:12	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of cpu_rx_src_union union */
        uint32_t	reservedSU2_vport                 	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_color                 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_is_src_lan            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
		/* Sub Union 3 */
		struct{
        uint32_t	reservedSU3_reason                	:6	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_data_offset           	:7	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved4                         	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of cpu_rx_src_union union */
        uint32_t	ssid                              	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of cpu_rx_src_union union */
        uint32_t	reservedSU3_vport                 	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_color                 	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_is_src_lan            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
	/* Union WORD 3 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	mcast_tx_prio_union     	:13	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* This is a field union */
        uint32_t	is_ucast                	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	is_rx_offload           	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	is_exception            	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
		/* Sub Union 1 */
		struct{
        uint32_t	reserved5                         	:10	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of mcast_tx_prio_union union */
        uint32_t	mcast_tx_prio                     	:3	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of mcast_tx_prio_union union */
        uint32_t	reservedSU1_is_ucast              	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_is_rx_offload         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU1_is_exception          	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
		/* Sub Union 2 */
		struct{
        uint32_t	reserved7                         	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of mcast_tx_prio_union union */
        uint32_t	metadata_0                        	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of mcast_tx_prio_union union */
        uint32_t	reserved6                         	:3	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of mcast_tx_prio_union union */
        uint32_t	reservedSU2_is_ucast              	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_is_rx_offload         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU2_is_exception          	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
		/* Sub Union 3 */
		struct{
        uint32_t	reserved8                         	:11	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of mcast_tx_prio_union union */
        uint32_t	omci_enc_key_index                	:2	__PACKING_ATTRIBUTE_FIELD_LEVEL__; /* Member of mcast_tx_prio_union union */
        uint32_t	reservedSU3_is_ucast              	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_is_rx_offload         	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reservedSU3_is_exception          	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
	/* Union WORD 4 */
	union{
		/* Sub Union 0 */
		struct{
        uint32_t	wl_metadata             	:18	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
		};
	};
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } CPU_RX_DESCRIPTOR_STRUCT;

#define RDD_CPU_RX_DESCRIPTOR_CPU_RX_DATA_PTR0_UNION_READ_G(r, g, idx)                                  GROUP_MREAD_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT), (r))
#define RDD_CPU_RX_DESCRIPTOR_CPU_RX_DATA_PTR0_UNION_WRITE_G(v, g, idx)                                 GROUP_MWRITE_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT), (v))
#define RDD_CPU_RX_DESCRIPTOR_CPU_RX_DATA_PTR0_UNION_READ_CORE(r, g, idx, core_id)                      CORE_MREAD_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT), (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_CPU_RX_DATA_PTR0_UNION_WRITE_CORE(v, g, idx, core_id)                     CORE_MWRITE_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT), (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_CPU_RX_DATA_PTR0_UNION_READ(r, p)                                         MREAD_32((uint8_t *)(p), (r))
#define RDD_CPU_RX_DESCRIPTOR_CPU_RX_DATA_PTR0_UNION_WRITE(v, p)                                        MWRITE_32((uint8_t *)(p), (v))
#define RDD_CPU_RX_DESCRIPTOR_HOST_BUFFER_DATA_PTR_LOW_READ_G(r, g, idx)                                GROUP_MREAD_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT), (r))
#define RDD_CPU_RX_DESCRIPTOR_HOST_BUFFER_DATA_PTR_LOW_WRITE_G(v, g, idx)                               GROUP_MWRITE_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT), (v))
#define RDD_CPU_RX_DESCRIPTOR_HOST_BUFFER_DATA_PTR_LOW_READ_CORE(r, g, idx, core_id)                    CORE_MREAD_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT), (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_HOST_BUFFER_DATA_PTR_LOW_WRITE_CORE(v, g, idx, core_id)                   CORE_MWRITE_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT), (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_HOST_BUFFER_DATA_PTR_LOW_READ(r, p)                                       MREAD_32((uint8_t *)(p), (r))
#define RDD_CPU_RX_DESCRIPTOR_HOST_BUFFER_DATA_PTR_LOW_WRITE(v, p)                                      MWRITE_32((uint8_t *)(p), (v))
#define RDD_CPU_RX_DESCRIPTOR_FPM_IDX_READ_G(r, g, idx)                                                 GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT), 14, 18, (r))
#define RDD_CPU_RX_DESCRIPTOR_FPM_IDX_WRITE_G(v, g, idx)                                                GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT), 14, 18, (v))
#define RDD_CPU_RX_DESCRIPTOR_FPM_IDX_READ_CORE(r, g, idx, core_id)                                     CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT), 14, 18, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_FPM_IDX_WRITE_CORE(v, g, idx, core_id)                                    CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT), 14, 18, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_FPM_IDX_READ(r, p)                                                        RDP_FIELD_MREAD_32((uint8_t *)(p), 14, 18, (r))
#define RDD_CPU_RX_DESCRIPTOR_FPM_IDX_WRITE(v, p)                                                       RDP_FIELD_MWRITE_32((uint8_t *)(p), 14, 18, (v))
#define RDD_CPU_RX_DESCRIPTOR_BN0_READ_G(r, g, idx)                                                     GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT), 14, 18, (r))
#define RDD_CPU_RX_DESCRIPTOR_BN0_WRITE_G(v, g, idx)                                                    GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT), 14, 18, (v))
#define RDD_CPU_RX_DESCRIPTOR_BN0_READ_CORE(r, g, idx, core_id)                                         CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT), 14, 18, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_BN0_WRITE_CORE(v, g, idx, core_id)                                        CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT), 14, 18, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_BN0_READ(r, p)                                                            RDP_FIELD_MREAD_32((uint8_t *)(p), 14, 18, (r))
#define RDD_CPU_RX_DESCRIPTOR_BN0_WRITE(v, p)                                                           RDP_FIELD_MWRITE_32((uint8_t *)(p), 14, 18, (v))
#define RDD_CPU_RX_DESCRIPTOR_HOST_BUFFER_DATA_PTR_HI_READ_G(r, g, idx)                                 GROUP_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 4, (r))
#define RDD_CPU_RX_DESCRIPTOR_HOST_BUFFER_DATA_PTR_HI_WRITE_G(v, g, idx)                                GROUP_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 4, (v))
#define RDD_CPU_RX_DESCRIPTOR_HOST_BUFFER_DATA_PTR_HI_READ_CORE(r, g, idx, core_id)                     CORE_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 4, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_HOST_BUFFER_DATA_PTR_HI_WRITE_CORE(v, g, idx, core_id)                    CORE_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 4, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_HOST_BUFFER_DATA_PTR_HI_READ(r, p)                                        MREAD_8((uint8_t *)(p) + 4, (r))
#define RDD_CPU_RX_DESCRIPTOR_HOST_BUFFER_DATA_PTR_HI_WRITE(v, p)                                       MWRITE_8((uint8_t *)(p) + 4, (v))
#define RDD_CPU_RX_DESCRIPTOR_ABS_READ_G(r, g, idx)                                                     GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 5, 0, 1, (r))
#define RDD_CPU_RX_DESCRIPTOR_ABS_WRITE_G(v, g, idx)                                                    GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 5, 0, 1, (v))
#define RDD_CPU_RX_DESCRIPTOR_ABS_READ_CORE(r, g, idx, core_id)                                         CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 5, 0, 1, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_ABS_WRITE_CORE(v, g, idx, core_id)                                        CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 5, 0, 1, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_ABS_READ(r, p)                                                            RDP_FIELD_MREAD_8((uint8_t *)(p) + 5, 0, 1, (r))
#define RDD_CPU_RX_DESCRIPTOR_ABS_WRITE(v, p)                                                           RDP_FIELD_MWRITE_8((uint8_t *)(p) + 5, 0, 1, (v))
#define RDD_CPU_RX_DESCRIPTOR_PLEN_READ_G(r, g, idx)                                                    GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 6, 2, 14, (r))
#define RDD_CPU_RX_DESCRIPTOR_PLEN_WRITE_G(v, g, idx)                                                   GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 6, 2, 14, (v))
#define RDD_CPU_RX_DESCRIPTOR_PLEN_READ_CORE(r, g, idx, core_id)                                        CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 6, 2, 14, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_PLEN_WRITE_CORE(v, g, idx, core_id)                                       CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 6, 2, 14, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_PLEN_READ(r, p)                                                           RDP_FIELD_MREAD_16((uint8_t *)(p) + 6, 2, 14, (r))
#define RDD_CPU_RX_DESCRIPTOR_PLEN_WRITE(v, p)                                                          RDP_FIELD_MWRITE_16((uint8_t *)(p) + 6, 2, 14, (v))
#define RDD_CPU_RX_DESCRIPTOR_IS_CHKSUM_VERIFIED_READ_G(r, g, idx)                                      GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 7, 1, 1, (r))
#define RDD_CPU_RX_DESCRIPTOR_IS_CHKSUM_VERIFIED_WRITE_G(v, g, idx)                                     GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 7, 1, 1, (v))
#define RDD_CPU_RX_DESCRIPTOR_IS_CHKSUM_VERIFIED_READ_CORE(r, g, idx, core_id)                          CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 7, 1, 1, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_IS_CHKSUM_VERIFIED_WRITE_CORE(v, g, idx, core_id)                         CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 7, 1, 1, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_IS_CHKSUM_VERIFIED_READ(r, p)                                             RDP_FIELD_MREAD_8((uint8_t *)(p) + 7, 1, 1, (r))
#define RDD_CPU_RX_DESCRIPTOR_IS_CHKSUM_VERIFIED_WRITE(v, p)                                            RDP_FIELD_MWRITE_8((uint8_t *)(p) + 7, 1, 1, (v))
#define RDD_CPU_RX_DESCRIPTOR_IS_SRC_LAN_READ_G(r, g, idx)                                              GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 7, 1, (r))
#define RDD_CPU_RX_DESCRIPTOR_IS_SRC_LAN_WRITE_G(v, g, idx)                                             GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 7, 1, (v))
#define RDD_CPU_RX_DESCRIPTOR_IS_SRC_LAN_READ_CORE(r, g, idx, core_id)                                  CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 7, 1, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_IS_SRC_LAN_WRITE_CORE(v, g, idx, core_id)                                 CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 7, 1, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_IS_SRC_LAN_READ(r, p)                                                     RDP_FIELD_MREAD_8((uint8_t *)(p) + 8, 7, 1, (r))
#define RDD_CPU_RX_DESCRIPTOR_IS_SRC_LAN_WRITE(v, p)                                                    RDP_FIELD_MWRITE_8((uint8_t *)(p) + 8, 7, 1, (v))
#define RDD_CPU_RX_DESCRIPTOR_COLOR_READ_G(r, g, idx)                                                   GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 6, 1, (r))
#define RDD_CPU_RX_DESCRIPTOR_COLOR_WRITE_G(v, g, idx)                                                  GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 6, 1, (v))
#define RDD_CPU_RX_DESCRIPTOR_COLOR_READ_CORE(r, g, idx, core_id)                                       CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 6, 1, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_COLOR_WRITE_CORE(v, g, idx, core_id)                                      CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 6, 1, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_COLOR_READ(r, p)                                                          RDP_FIELD_MREAD_8((uint8_t *)(p) + 8, 6, 1, (r))
#define RDD_CPU_RX_DESCRIPTOR_COLOR_WRITE(v, p)                                                         RDP_FIELD_MWRITE_8((uint8_t *)(p) + 8, 6, 1, (v))
#define RDD_CPU_RX_DESCRIPTOR_VPORT_READ_G(r, g, idx)                                                   GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 1, 5, (r))
#define RDD_CPU_RX_DESCRIPTOR_VPORT_WRITE_G(v, g, idx)                                                  GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 1, 5, (v))
#define RDD_CPU_RX_DESCRIPTOR_VPORT_READ_CORE(r, g, idx, core_id)                                       CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 1, 5, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_VPORT_WRITE_CORE(v, g, idx, core_id)                                      CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 1, 5, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_VPORT_READ(r, p)                                                          RDP_FIELD_MREAD_8((uint8_t *)(p) + 8, 1, 5, (r))
#define RDD_CPU_RX_DESCRIPTOR_VPORT_WRITE(v, p)                                                         RDP_FIELD_MWRITE_8((uint8_t *)(p) + 8, 1, 5, (v))
#define RDD_CPU_RX_DESCRIPTOR_CPU_RX_SRC_UNION_READ_G(r, g, idx)                                        GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 13, 12, (r))
#define RDD_CPU_RX_DESCRIPTOR_CPU_RX_SRC_UNION_WRITE_G(v, g, idx)                                       GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 13, 12, (v))
#define RDD_CPU_RX_DESCRIPTOR_CPU_RX_SRC_UNION_READ_CORE(r, g, idx, core_id)                            CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 13, 12, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_CPU_RX_SRC_UNION_WRITE_CORE(v, g, idx, core_id)                           CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 13, 12, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_CPU_RX_SRC_UNION_READ(r, p)                                               RDP_FIELD_MREAD_32((uint8_t *)(p) + 8, 13, 12, (r))
#define RDD_CPU_RX_DESCRIPTOR_CPU_RX_SRC_UNION_WRITE(v, p)                                              RDP_FIELD_MWRITE_32((uint8_t *)(p) + 8, 13, 12, (v))
#define RDD_CPU_RX_DESCRIPTOR_WAN_FLOW_ID_READ_G(r, g, idx)                                             GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 13, 12, (r))
#define RDD_CPU_RX_DESCRIPTOR_WAN_FLOW_ID_WRITE_G(v, g, idx)                                            GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 13, 12, (v))
#define RDD_CPU_RX_DESCRIPTOR_WAN_FLOW_ID_READ_CORE(r, g, idx, core_id)                                 CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 13, 12, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_WAN_FLOW_ID_WRITE_CORE(v, g, idx, core_id)                                CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 13, 12, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_WAN_FLOW_ID_READ(r, p)                                                    RDP_FIELD_MREAD_32((uint8_t *)(p) + 8, 13, 12, (r))
#define RDD_CPU_RX_DESCRIPTOR_WAN_FLOW_ID_WRITE(v, p)                                                   RDP_FIELD_MWRITE_32((uint8_t *)(p) + 8, 13, 12, (v))
#define RDD_CPU_RX_DESCRIPTOR_SSID_READ_G(r, g, idx)                                                    GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 5, 4, (r))
#define RDD_CPU_RX_DESCRIPTOR_SSID_WRITE_G(v, g, idx)                                                   GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 5, 4, (v))
#define RDD_CPU_RX_DESCRIPTOR_SSID_READ_CORE(r, g, idx, core_id)                                        CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 5, 4, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_SSID_WRITE_CORE(v, g, idx, core_id)                                       CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 8, 5, 4, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_SSID_READ(r, p)                                                           RDP_FIELD_MREAD_16((uint8_t *)(p) + 8, 5, 4, (r))
#define RDD_CPU_RX_DESCRIPTOR_SSID_WRITE(v, p)                                                          RDP_FIELD_MWRITE_16((uint8_t *)(p) + 8, 5, 4, (v))
#define RDD_CPU_RX_DESCRIPTOR_DATA_OFFSET_READ_G(r, g, idx)                                             GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 10, 6, 7, (r))
#define RDD_CPU_RX_DESCRIPTOR_DATA_OFFSET_WRITE_G(v, g, idx)                                            GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 10, 6, 7, (v))
#define RDD_CPU_RX_DESCRIPTOR_DATA_OFFSET_READ_CORE(r, g, idx, core_id)                                 CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 10, 6, 7, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_DATA_OFFSET_WRITE_CORE(v, g, idx, core_id)                                CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 10, 6, 7, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_DATA_OFFSET_READ(r, p)                                                    RDP_FIELD_MREAD_16((uint8_t *)(p) + 10, 6, 7, (r))
#define RDD_CPU_RX_DESCRIPTOR_DATA_OFFSET_WRITE(v, p)                                                   RDP_FIELD_MWRITE_16((uint8_t *)(p) + 10, 6, 7, (v))
#define RDD_CPU_RX_DESCRIPTOR_REASON_READ_G(r, g, idx)                                                  GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 11, 0, 6, (r))
#define RDD_CPU_RX_DESCRIPTOR_REASON_WRITE_G(v, g, idx)                                                 GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 11, 0, 6, (v))
#define RDD_CPU_RX_DESCRIPTOR_REASON_READ_CORE(r, g, idx, core_id)                                      CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 11, 0, 6, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_REASON_WRITE_CORE(v, g, idx, core_id)                                     CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 11, 0, 6, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_REASON_READ(r, p)                                                         RDP_FIELD_MREAD_8((uint8_t *)(p) + 11, 0, 6, (r))
#define RDD_CPU_RX_DESCRIPTOR_REASON_WRITE(v, p)                                                        RDP_FIELD_MWRITE_8((uint8_t *)(p) + 11, 0, 6, (v))
#define RDD_CPU_RX_DESCRIPTOR_IS_EXCEPTION_READ_G(r, g, idx)                                            GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 7, 1, (r))
#define RDD_CPU_RX_DESCRIPTOR_IS_EXCEPTION_WRITE_G(v, g, idx)                                           GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 7, 1, (v))
#define RDD_CPU_RX_DESCRIPTOR_IS_EXCEPTION_READ_CORE(r, g, idx, core_id)                                CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 7, 1, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_IS_EXCEPTION_WRITE_CORE(v, g, idx, core_id)                               CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 7, 1, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_IS_EXCEPTION_READ(r, p)                                                   RDP_FIELD_MREAD_8((uint8_t *)(p) + 12, 7, 1, (r))
#define RDD_CPU_RX_DESCRIPTOR_IS_EXCEPTION_WRITE(v, p)                                                  RDP_FIELD_MWRITE_8((uint8_t *)(p) + 12, 7, 1, (v))
#define RDD_CPU_RX_DESCRIPTOR_IS_RX_OFFLOAD_READ_G(r, g, idx)                                           GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 6, 1, (r))
#define RDD_CPU_RX_DESCRIPTOR_IS_RX_OFFLOAD_WRITE_G(v, g, idx)                                          GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 6, 1, (v))
#define RDD_CPU_RX_DESCRIPTOR_IS_RX_OFFLOAD_READ_CORE(r, g, idx, core_id)                               CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 6, 1, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_IS_RX_OFFLOAD_WRITE_CORE(v, g, idx, core_id)                              CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 6, 1, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_IS_RX_OFFLOAD_READ(r, p)                                                  RDP_FIELD_MREAD_8((uint8_t *)(p) + 12, 6, 1, (r))
#define RDD_CPU_RX_DESCRIPTOR_IS_RX_OFFLOAD_WRITE(v, p)                                                 RDP_FIELD_MWRITE_8((uint8_t *)(p) + 12, 6, 1, (v))
#define RDD_CPU_RX_DESCRIPTOR_IS_UCAST_READ_G(r, g, idx)                                                GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 5, 1, (r))
#define RDD_CPU_RX_DESCRIPTOR_IS_UCAST_WRITE_G(v, g, idx)                                               GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 5, 1, (v))
#define RDD_CPU_RX_DESCRIPTOR_IS_UCAST_READ_CORE(r, g, idx, core_id)                                    CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 5, 1, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_IS_UCAST_WRITE_CORE(v, g, idx, core_id)                                   CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 5, 1, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_IS_UCAST_READ(r, p)                                                       RDP_FIELD_MREAD_8((uint8_t *)(p) + 12, 5, 1, (r))
#define RDD_CPU_RX_DESCRIPTOR_IS_UCAST_WRITE(v, p)                                                      RDP_FIELD_MWRITE_8((uint8_t *)(p) + 12, 5, 1, (v))
#define RDD_CPU_RX_DESCRIPTOR_MCAST_TX_PRIO_UNION_READ_G(r, g, idx)                                     GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 0, 13, (r))
#define RDD_CPU_RX_DESCRIPTOR_MCAST_TX_PRIO_UNION_WRITE_G(v, g, idx)                                    GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 0, 13, (v))
#define RDD_CPU_RX_DESCRIPTOR_MCAST_TX_PRIO_UNION_READ_CORE(r, g, idx, core_id)                         CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 0, 13, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_MCAST_TX_PRIO_UNION_WRITE_CORE(v, g, idx, core_id)                        CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 0, 13, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_MCAST_TX_PRIO_UNION_READ(r, p)                                            RDP_FIELD_MREAD_16((uint8_t *)(p) + 12, 0, 13, (r))
#define RDD_CPU_RX_DESCRIPTOR_MCAST_TX_PRIO_UNION_WRITE(v, p)                                           RDP_FIELD_MWRITE_16((uint8_t *)(p) + 12, 0, 13, (v))
#define RDD_CPU_RX_DESCRIPTOR_MCAST_TX_PRIO_READ_G(r, g, idx)                                           GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 2, 3, (r))
#define RDD_CPU_RX_DESCRIPTOR_MCAST_TX_PRIO_WRITE_G(v, g, idx)                                          GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 2, 3, (v))
#define RDD_CPU_RX_DESCRIPTOR_MCAST_TX_PRIO_READ_CORE(r, g, idx, core_id)                               CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 2, 3, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_MCAST_TX_PRIO_WRITE_CORE(v, g, idx, core_id)                              CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 2, 3, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_MCAST_TX_PRIO_READ(r, p)                                                  RDP_FIELD_MREAD_8((uint8_t *)(p) + 12, 2, 3, (r))
#define RDD_CPU_RX_DESCRIPTOR_MCAST_TX_PRIO_WRITE(v, p)                                                 RDP_FIELD_MWRITE_8((uint8_t *)(p) + 12, 2, 3, (v))
#define RDD_CPU_RX_DESCRIPTOR_METADATA_0_READ_G(r, g, idx)                                              GROUP_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 5, 5, (r))
#define RDD_CPU_RX_DESCRIPTOR_METADATA_0_WRITE_G(v, g, idx)                                             GROUP_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 5, 5, (v))
#define RDD_CPU_RX_DESCRIPTOR_METADATA_0_READ_CORE(r, g, idx, core_id)                                  CORE_RDP_FIELD_MREAD_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 5, 5, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_METADATA_0_WRITE_CORE(v, g, idx, core_id)                                 CORE_RDP_FIELD_MWRITE_16((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 5, 5, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_METADATA_0_READ(r, p)                                                     RDP_FIELD_MREAD_16((uint8_t *)(p) + 12, 5, 5, (r))
#define RDD_CPU_RX_DESCRIPTOR_METADATA_0_WRITE(v, p)                                                    RDP_FIELD_MWRITE_16((uint8_t *)(p) + 12, 5, 5, (v))
#define RDD_CPU_RX_DESCRIPTOR_OMCI_ENC_KEY_INDEX_READ_G(r, g, idx)                                      GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 3, 2, (r))
#define RDD_CPU_RX_DESCRIPTOR_OMCI_ENC_KEY_INDEX_WRITE_G(v, g, idx)                                     GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 3, 2, (v))
#define RDD_CPU_RX_DESCRIPTOR_OMCI_ENC_KEY_INDEX_READ_CORE(r, g, idx, core_id)                          CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 3, 2, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_OMCI_ENC_KEY_INDEX_WRITE_CORE(v, g, idx, core_id)                         CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 12, 3, 2, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_OMCI_ENC_KEY_INDEX_READ(r, p)                                             RDP_FIELD_MREAD_8((uint8_t *)(p) + 12, 3, 2, (r))
#define RDD_CPU_RX_DESCRIPTOR_OMCI_ENC_KEY_INDEX_WRITE(v, p)                                            RDP_FIELD_MWRITE_8((uint8_t *)(p) + 12, 3, 2, (v))
#define RDD_CPU_RX_DESCRIPTOR_WL_METADATA_READ_G(r, g, idx)                                             GROUP_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 16, 30, 18, (r))
#define RDD_CPU_RX_DESCRIPTOR_WL_METADATA_WRITE_G(v, g, idx)                                            GROUP_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 16, 30, 18, (v))
#define RDD_CPU_RX_DESCRIPTOR_WL_METADATA_READ_CORE(r, g, idx, core_id)                                 CORE_RDP_FIELD_MREAD_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 16, 30, 18, (r), core_id)
#define RDD_CPU_RX_DESCRIPTOR_WL_METADATA_WRITE_CORE(v, g, idx, core_id)                                CORE_RDP_FIELD_MWRITE_32((g), (idx)*sizeof(CPU_RX_DESCRIPTOR_STRUCT) + 16, 30, 18, (v), core_id)
#define RDD_CPU_RX_DESCRIPTOR_WL_METADATA_READ(r, p)                                                    RDP_FIELD_MREAD_32((uint8_t *)(p) + 16, 30, 18, (r))
#define RDD_CPU_RX_DESCRIPTOR_WL_METADATA_WRITE(v, p)                                                   RDP_FIELD_MWRITE_32((uint8_t *)(p) + 16, 30, 18, (v))
/* <<<CPU_RX_DESCRIPTOR_STRUCT */

/* DDR */
/* PSRAM */
/* CORE_0 */

/* >>>SRAM_PD_FIFO */

#define RDD_SRAM_PD_FIFO_SIZE     16
typedef struct
{
	PROCESSING_TX_DESCRIPTOR_STRUCT	entry[ RDD_SRAM_PD_FIFO_SIZE ];
} SRAM_PD_FIFO_STRUCT;

extern uint32_t RDD_SRAM_PD_FIFO_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_SRAM_PD_FIFO_PTR(core_id)	( SRAM_PD_FIFO_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_SRAM_PD_FIFO_ADDRESS_ARR[core_id] ))

/* <<<SRAM_PD_FIFO */


/* >>>US_TM_BBH_TX_EGRESS_COUNTER_TABLE */

/* >>>BBH_TX_EGRESS_COUNTER_ENTRY_STRUCT */
typedef union
    {
    uint8_t word_8[8];
    uint16_t word_16[4];
    uint32_t word_32[2];
    uint64_t dword_64[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint32_t	counter   	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved0 	:24	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1 	;
#else
        uint32_t	reserved0 	:24	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	counter   	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	reserved1 	;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(8))) BBH_TX_EGRESS_COUNTER_ENTRY_STRUCT;

#define RDD_BBH_TX_EGRESS_COUNTER_ENTRY_COUNTER_READ_G(r, g, idx)                                  GROUP_MREAD_8((g), (idx)*sizeof(BBH_TX_EGRESS_COUNTER_ENTRY_STRUCT), (r))
#define RDD_BBH_TX_EGRESS_COUNTER_ENTRY_COUNTER_WRITE_G(v, g, idx)                                 GROUP_MWRITE_8((g), (idx)*sizeof(BBH_TX_EGRESS_COUNTER_ENTRY_STRUCT), (v))
#define RDD_BBH_TX_EGRESS_COUNTER_ENTRY_COUNTER_READ_CORE(r, g, idx, core_id)                      CORE_MREAD_8((g), (idx)*sizeof(BBH_TX_EGRESS_COUNTER_ENTRY_STRUCT), (r), core_id)
#define RDD_BBH_TX_EGRESS_COUNTER_ENTRY_COUNTER_WRITE_CORE(v, g, idx, core_id)                     CORE_MWRITE_8((g), (idx)*sizeof(BBH_TX_EGRESS_COUNTER_ENTRY_STRUCT), (v), core_id)
#define RDD_BBH_TX_EGRESS_COUNTER_ENTRY_COUNTER_READ(r, p)                                         MREAD_8((uint8_t *)(p), (r))
#define RDD_BBH_TX_EGRESS_COUNTER_ENTRY_COUNTER_WRITE(v, p)                                        MWRITE_8((uint8_t *)(p), (v))
/* <<<BBH_TX_EGRESS_COUNTER_ENTRY_STRUCT */


#define RDD_US_TM_BBH_TX_EGRESS_COUNTER_TABLE_SIZE     8
typedef struct
{
	BBH_TX_EGRESS_COUNTER_ENTRY_STRUCT	entry[ RDD_US_TM_BBH_TX_EGRESS_COUNTER_TABLE_SIZE ];
} US_TM_BBH_TX_EGRESS_COUNTER_TABLE_STRUCT;

extern uint32_t RDD_US_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_US_TM_BBH_TX_EGRESS_COUNTER_TABLE_PTR(core_id)	( US_TM_BBH_TX_EGRESS_COUNTER_TABLE_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_US_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR[core_id] ))

/* <<<US_TM_BBH_TX_EGRESS_COUNTER_TABLE */


/* >>>DIRECT_PROCESSING_PD_TABLE */

#define RDD_DIRECT_PROCESSING_PD_TABLE_SIZE     2
typedef struct
{
	PROCESSING_RX_DESCRIPTOR_STRUCT	entry[ RDD_DIRECT_PROCESSING_PD_TABLE_SIZE ];
} DIRECT_PROCESSING_PD_TABLE_STRUCT;

extern uint32_t RDD_DIRECT_PROCESSING_PD_TABLE_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_DIRECT_PROCESSING_PD_TABLE_PTR(core_id)	( DIRECT_PROCESSING_PD_TABLE_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_DIRECT_PROCESSING_PD_TABLE_ADDRESS_ARR[core_id] ))

/* <<<DIRECT_PROCESSING_PD_TABLE */


/* >>>CPU_RX_SCRATCHPAD */

/* >>>BYTES_4_STRUCT */
typedef union
    {
    uint8_t word_8[4];
    uint16_t word_16[2];
    uint32_t word_32[1];
        struct {
        uint32_t	bits      	;
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(4))) BYTES_4_STRUCT;

#define RDD_BYTES_4_BITS_READ_G(r, g, idx)                                GROUP_MREAD_32((g), (idx)*sizeof(BYTES_4_STRUCT), (r))
#define RDD_BYTES_4_BITS_WRITE_G(v, g, idx)                               GROUP_MWRITE_32((g), (idx)*sizeof(BYTES_4_STRUCT), (v))
#define RDD_BYTES_4_BITS_READ_CORE(r, g, idx, core_id)                    CORE_MREAD_32((g), (idx)*sizeof(BYTES_4_STRUCT), (r), core_id)
#define RDD_BYTES_4_BITS_WRITE_CORE(v, g, idx, core_id)                   CORE_MWRITE_32((g), (idx)*sizeof(BYTES_4_STRUCT), (v), core_id)
#define RDD_BYTES_4_BITS_READ(r, p)                                       MREAD_32((uint8_t *)(p), (r))
#define RDD_BYTES_4_BITS_WRITE(v, p)                                      MWRITE_32((uint8_t *)(p), (v))
/* <<<BYTES_4_STRUCT */


#define RDD_CPU_RX_SCRATCHPAD_SIZE     384
typedef struct
{
	BYTES_4_STRUCT	entry[ RDD_CPU_RX_SCRATCHPAD_SIZE ];
} CPU_RX_SCRATCHPAD_STRUCT;

extern uint32_t RDD_CPU_RX_SCRATCHPAD_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_CPU_RX_SCRATCHPAD_PTR(core_id)	( CPU_RX_SCRATCHPAD_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_CPU_RX_SCRATCHPAD_ADDRESS_ARR[core_id] ))

/* <<<CPU_RX_SCRATCHPAD */


/* >>>CPU_TX_SCRATCHPAD */

#define RDD_CPU_TX_SCRATCHPAD_SIZE     384
typedef struct
{
	BYTES_4_STRUCT	entry[ RDD_CPU_TX_SCRATCHPAD_SIZE ];
} CPU_TX_SCRATCHPAD_STRUCT;

extern uint32_t RDD_CPU_TX_SCRATCHPAD_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_CPU_TX_SCRATCHPAD_PTR(core_id)	( CPU_TX_SCRATCHPAD_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_CPU_TX_SCRATCHPAD_ADDRESS_ARR[core_id] ))

/* <<<CPU_TX_SCRATCHPAD */


/* >>>CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE */

#define RDD_CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_SIZE     3
typedef struct
{
	BYTES_4_STRUCT	entry[ RDD_CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_SIZE ];
} CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_STRUCT;

extern uint32_t RDD_CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_PTR(core_id)	( CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_ADDRESS_ARR[core_id] ))

/* <<<CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE */


/* >>>BBH_TX_BB_DESTINATION_TABLE */

#define RDD_BBH_TX_BB_DESTINATION_TABLE_SIZE     1
typedef struct
{
	BB_DESTINATION_ENTRY_STRUCT	entry;
} BBH_TX_BB_DESTINATION_TABLE_STRUCT;

extern uint32_t RDD_BBH_TX_BB_DESTINATION_TABLE_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_BBH_TX_BB_DESTINATION_TABLE_PTR(core_id)	( BBH_TX_BB_DESTINATION_TABLE_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_BBH_TX_BB_DESTINATION_TABLE_ADDRESS_ARR[core_id] ))

/* <<<BBH_TX_BB_DESTINATION_TABLE */


/* >>>CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE */

#define RDD_CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_SIZE     3
typedef struct
{
	BYTES_4_STRUCT	entry[ RDD_CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_SIZE ];
} CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_STRUCT;

extern uint32_t RDD_CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_PTR(core_id)	( CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_ADDRESS_ARR[core_id] ))

/* <<<CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE */


/* >>>TASK_IDX */

#define RDD_TASK_IDX_SIZE     1
typedef struct
{
	BYTES_4_STRUCT	entry;
} TASK_IDX_STRUCT;

extern uint32_t RDD_TASK_IDX_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_TASK_IDX_PTR(core_id)	( TASK_IDX_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_TASK_IDX_ADDRESS_ARR[core_id] ))

/* <<<TASK_IDX */


/* >>>CPU_RX_CFE_SRAM_COUNTERS */

/* >>>PACKETS_AND_BYTES_STRUCT */
typedef union
    {
    uint8_t word_8[8];
    uint16_t word_16[4];
    uint32_t word_32[2];
    uint64_t dword_64[1];
        struct {
        uint32_t	packets   	;
        uint32_t	bytes     	;
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(8))) PACKETS_AND_BYTES_STRUCT;

#define RDD_PACKETS_AND_BYTES_PACKETS_READ_G(r, g, idx)                                GROUP_MREAD_32((g), (idx)*sizeof(PACKETS_AND_BYTES_STRUCT), (r))
#define RDD_PACKETS_AND_BYTES_PACKETS_WRITE_G(v, g, idx)                               GROUP_MWRITE_32((g), (idx)*sizeof(PACKETS_AND_BYTES_STRUCT), (v))
#define RDD_PACKETS_AND_BYTES_PACKETS_READ_CORE(r, g, idx, core_id)                    CORE_MREAD_32((g), (idx)*sizeof(PACKETS_AND_BYTES_STRUCT), (r), core_id)
#define RDD_PACKETS_AND_BYTES_PACKETS_WRITE_CORE(v, g, idx, core_id)                   CORE_MWRITE_32((g), (idx)*sizeof(PACKETS_AND_BYTES_STRUCT), (v), core_id)
#define RDD_PACKETS_AND_BYTES_PACKETS_READ(r, p)                                       MREAD_32((uint8_t *)(p), (r))
#define RDD_PACKETS_AND_BYTES_PACKETS_WRITE(v, p)                                      MWRITE_32((uint8_t *)(p), (v))
#define RDD_PACKETS_AND_BYTES_BYTES_READ_G(r, g, idx)                                  GROUP_MREAD_32((g), (idx)*sizeof(PACKETS_AND_BYTES_STRUCT) + 4, (r))
#define RDD_PACKETS_AND_BYTES_BYTES_WRITE_G(v, g, idx)                                 GROUP_MWRITE_32((g), (idx)*sizeof(PACKETS_AND_BYTES_STRUCT) + 4, (v))
#define RDD_PACKETS_AND_BYTES_BYTES_READ_CORE(r, g, idx, core_id)                      CORE_MREAD_32((g), (idx)*sizeof(PACKETS_AND_BYTES_STRUCT) + 4, (r), core_id)
#define RDD_PACKETS_AND_BYTES_BYTES_WRITE_CORE(v, g, idx, core_id)                     CORE_MWRITE_32((g), (idx)*sizeof(PACKETS_AND_BYTES_STRUCT) + 4, (v), core_id)
#define RDD_PACKETS_AND_BYTES_BYTES_READ(r, p)                                         MREAD_32((uint8_t *)(p) + 4, (r))
#define RDD_PACKETS_AND_BYTES_BYTES_WRITE(v, p)                                        MWRITE_32((uint8_t *)(p) + 4, (v))
/* <<<PACKETS_AND_BYTES_STRUCT */


#define RDD_CPU_RX_CFE_SRAM_COUNTERS_SIZE     10
typedef struct
{
	PACKETS_AND_BYTES_STRUCT	entry[ RDD_CPU_RX_CFE_SRAM_COUNTERS_SIZE ];
} CPU_RX_CFE_SRAM_COUNTERS_STRUCT;

extern uint32_t RDD_CPU_RX_CFE_SRAM_COUNTERS_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_CPU_RX_CFE_SRAM_COUNTERS_PTR(core_id)	( CPU_RX_CFE_SRAM_COUNTERS_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_CPU_RX_CFE_SRAM_COUNTERS_ADDRESS_ARR[core_id] ))

/* <<<CPU_RX_CFE_SRAM_COUNTERS */


/* >>>CPU_RX_INTERRUPT_SCRATCH */

/* >>>BYTE_1_STRUCT */
typedef union
    {
    uint8_t word_8[1];
        struct {
        uint8_t	bits      	;
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } BYTE_1_STRUCT;

#define RDD_BYTE_1_BITS_READ_G(r, g, idx)                                GROUP_MREAD_8((g), (idx)*sizeof(BYTE_1_STRUCT), (r))
#define RDD_BYTE_1_BITS_WRITE_G(v, g, idx)                               GROUP_MWRITE_8((g), (idx)*sizeof(BYTE_1_STRUCT), (v))
#define RDD_BYTE_1_BITS_READ_CORE(r, g, idx, core_id)                    CORE_MREAD_8((g), (idx)*sizeof(BYTE_1_STRUCT), (r), core_id)
#define RDD_BYTE_1_BITS_WRITE_CORE(v, g, idx, core_id)                   CORE_MWRITE_8((g), (idx)*sizeof(BYTE_1_STRUCT), (v), core_id)
#define RDD_BYTE_1_BITS_READ(r, p)                                       MREAD_8((uint8_t *)(p), (r))
#define RDD_BYTE_1_BITS_WRITE(v, p)                                      MWRITE_8((uint8_t *)(p), (v))
/* <<<BYTE_1_STRUCT */


#define RDD_CPU_RX_INTERRUPT_SCRATCH_SIZE     8
typedef struct
{
	BYTE_1_STRUCT	entry[ RDD_CPU_RX_INTERRUPT_SCRATCH_SIZE ];
} CPU_RX_INTERRUPT_SCRATCH_STRUCT;

extern uint32_t RDD_CPU_RX_INTERRUPT_SCRATCH_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_CPU_RX_INTERRUPT_SCRATCH_PTR(core_id)	( CPU_RX_INTERRUPT_SCRATCH_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_CPU_RX_INTERRUPT_SCRATCH_ADDRESS_ARR[core_id] ))

/* <<<CPU_RX_INTERRUPT_SCRATCH */


/* >>>CPU_RX_INTERRUPT_ID_DDR_ADDR */

#define RDD_CPU_RX_INTERRUPT_ID_DDR_ADDR_SIZE     8
typedef struct
{
	BYTE_1_STRUCT	entry[ RDD_CPU_RX_INTERRUPT_ID_DDR_ADDR_SIZE ];
} CPU_RX_INTERRUPT_ID_DDR_ADDR_STRUCT;

extern uint32_t RDD_CPU_RX_INTERRUPT_ID_DDR_ADDR_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_CPU_RX_INTERRUPT_ID_DDR_ADDR_PTR(core_id)	( CPU_RX_INTERRUPT_ID_DDR_ADDR_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_CPU_RX_INTERRUPT_ID_DDR_ADDR_ADDRESS_ARR[core_id] ))

/* <<<CPU_RX_INTERRUPT_ID_DDR_ADDR */


/* >>>BBH_TX_RING_TABLE */

#define RDD_BBH_TX_RING_TABLE_SIZE     1
typedef struct
{
	BBH_TX_DESCRIPTOR_STRUCT	entry;
} BBH_TX_RING_TABLE_STRUCT;

extern uint32_t RDD_BBH_TX_RING_TABLE_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_BBH_TX_RING_TABLE_PTR(core_id)	( BBH_TX_RING_TABLE_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_BBH_TX_RING_TABLE_ADDRESS_ARR[core_id] ))

/* <<<BBH_TX_RING_TABLE */


/* >>>PKT_BUFFER_ALLOC_MAP_TABLE */

#define RDD_PKT_BUFFER_ALLOC_MAP_TABLE_SIZE     3
typedef struct
{
	BYTES_4_STRUCT	entry[ RDD_PKT_BUFFER_ALLOC_MAP_TABLE_SIZE ];
} PKT_BUFFER_ALLOC_MAP_TABLE_STRUCT;

extern uint32_t RDD_PKT_BUFFER_ALLOC_MAP_TABLE_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_PKT_BUFFER_ALLOC_MAP_TABLE_PTR(core_id)	( PKT_BUFFER_ALLOC_MAP_TABLE_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_PKT_BUFFER_ALLOC_MAP_TABLE_ADDRESS_ARR[core_id] ))

/* <<<PKT_BUFFER_ALLOC_MAP_TABLE */


/* >>>CPU_RX_LAST_READ_INDEX */

/* >>>BYTES_2_STRUCT */
typedef union
    {
    uint8_t word_8[2];
    uint16_t word_16[1];
        struct {
        uint16_t	bits      	;
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(2))) BYTES_2_STRUCT;

#define RDD_BYTES_2_BITS_READ_G(r, g, idx)                                GROUP_MREAD_16((g), (idx)*sizeof(BYTES_2_STRUCT), (r))
#define RDD_BYTES_2_BITS_WRITE_G(v, g, idx)                               GROUP_MWRITE_16((g), (idx)*sizeof(BYTES_2_STRUCT), (v))
#define RDD_BYTES_2_BITS_READ_CORE(r, g, idx, core_id)                    CORE_MREAD_16((g), (idx)*sizeof(BYTES_2_STRUCT), (r), core_id)
#define RDD_BYTES_2_BITS_WRITE_CORE(v, g, idx, core_id)                   CORE_MWRITE_16((g), (idx)*sizeof(BYTES_2_STRUCT), (v), core_id)
#define RDD_BYTES_2_BITS_READ(r, p)                                       MREAD_16((uint8_t *)(p), (r))
#define RDD_BYTES_2_BITS_WRITE(v, p)                                      MWRITE_16((uint8_t *)(p), (v))
/* <<<BYTES_2_STRUCT */


#define RDD_CPU_RX_LAST_READ_INDEX_SIZE     1
typedef struct
{
	BYTES_2_STRUCT	entry;
} CPU_RX_LAST_READ_INDEX_STRUCT;

extern uint32_t RDD_CPU_RX_LAST_READ_INDEX_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_CPU_RX_LAST_READ_INDEX_PTR(core_id)	( CPU_RX_LAST_READ_INDEX_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_CPU_RX_LAST_READ_INDEX_ADDRESS_ARR[core_id] ))

/* <<<CPU_RX_LAST_READ_INDEX */


/* >>>SRAM_DUMMY_STORE */

#define RDD_SRAM_DUMMY_STORE_SIZE     1
typedef struct
{
	BYTE_1_STRUCT	entry;
} SRAM_DUMMY_STORE_STRUCT;

extern uint32_t RDD_SRAM_DUMMY_STORE_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_SRAM_DUMMY_STORE_PTR(core_id)	( SRAM_DUMMY_STORE_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_SRAM_DUMMY_STORE_ADDRESS_ARR[core_id] ))

/* <<<SRAM_DUMMY_STORE */


/* >>>CPU_RX_BB_REPLY_ADDR_TABLE */

#define RDD_CPU_RX_BB_REPLY_ADDR_TABLE_SIZE     2
typedef struct
{
	BYTES_4_STRUCT	entry[ RDD_CPU_RX_BB_REPLY_ADDR_TABLE_SIZE ];
} CPU_RX_BB_REPLY_ADDR_TABLE_STRUCT;

extern uint32_t RDD_CPU_RX_BB_REPLY_ADDR_TABLE_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_CPU_RX_BB_REPLY_ADDR_TABLE_PTR(core_id)	( CPU_RX_BB_REPLY_ADDR_TABLE_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_CPU_RX_BB_REPLY_ADDR_TABLE_ADDRESS_ARR[core_id] ))

/* <<<CPU_RX_BB_REPLY_ADDR_TABLE */


/* >>>CPU_TX_CFE_SRAM_COUNTERS */

#define RDD_CPU_TX_CFE_SRAM_COUNTERS_SIZE     10
typedef struct
{
	PACKETS_AND_BYTES_STRUCT	entry[ RDD_CPU_TX_CFE_SRAM_COUNTERS_SIZE ];
} CPU_TX_CFE_SRAM_COUNTERS_STRUCT;

extern uint32_t RDD_CPU_TX_CFE_SRAM_COUNTERS_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_CPU_TX_CFE_SRAM_COUNTERS_PTR(core_id)	( CPU_TX_CFE_SRAM_COUNTERS_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_CPU_TX_CFE_SRAM_COUNTERS_ADDRESS_ARR[core_id] ))

/* <<<CPU_TX_CFE_SRAM_COUNTERS */


/* >>>CPU_TX_BB_REPLY_ADDR_TABLE */

#define RDD_CPU_TX_BB_REPLY_ADDR_TABLE_SIZE     2
typedef struct
{
	BYTES_4_STRUCT	entry[ RDD_CPU_TX_BB_REPLY_ADDR_TABLE_SIZE ];
} CPU_TX_BB_REPLY_ADDR_TABLE_STRUCT;

extern uint32_t RDD_CPU_TX_BB_REPLY_ADDR_TABLE_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_CPU_TX_BB_REPLY_ADDR_TABLE_PTR(core_id)	( CPU_TX_BB_REPLY_ADDR_TABLE_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_CPU_TX_BB_REPLY_ADDR_TABLE_ADDRESS_ARR[core_id] ))

/* <<<CPU_TX_BB_REPLY_ADDR_TABLE */


/* >>>DS_TM_BBH_TX_EGRESS_COUNTER_TABLE */

#define RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_SIZE     8
typedef struct
{
	BBH_TX_EGRESS_COUNTER_ENTRY_STRUCT	entry[ RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_SIZE ];
} DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_STRUCT;

extern uint32_t RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_PTR(core_id)	( DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR[core_id] ))

/* <<<DS_TM_BBH_TX_EGRESS_COUNTER_TABLE */


/* >>>DS_TM_BBH_TX_EGRESS_COUNTER_TABLE1 */

#define RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE1_SIZE     8
typedef struct
{
	BBH_TX_EGRESS_COUNTER_ENTRY_STRUCT	entry[ RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE1_SIZE ];
} DS_TM_BBH_TX_EGRESS_COUNTER_TABLE1_STRUCT;

extern uint32_t RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE1_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE1_PTR(core_id)	( DS_TM_BBH_TX_EGRESS_COUNTER_TABLE1_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE1_ADDRESS_ARR[core_id] ))

/* <<<DS_TM_BBH_TX_EGRESS_COUNTER_TABLE1 */


/* >>>DS_TM_BBH_TX_EGRESS_COUNTER_TABLE2 */

#define RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE2_SIZE     8
typedef struct
{
	BBH_TX_EGRESS_COUNTER_ENTRY_STRUCT	entry[ RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE2_SIZE ];
} DS_TM_BBH_TX_EGRESS_COUNTER_TABLE2_STRUCT;

extern uint32_t RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE2_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE2_PTR(core_id)	( DS_TM_BBH_TX_EGRESS_COUNTER_TABLE2_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE2_ADDRESS_ARR[core_id] ))

/* <<<DS_TM_BBH_TX_EGRESS_COUNTER_TABLE2 */


/* >>>REGISTERS_BUFFER */

#define RDD_REGISTERS_BUFFER_SIZE     32
typedef struct
{
	BYTES_4_STRUCT	entry[ RDD_REGISTERS_BUFFER_SIZE ];
} REGISTERS_BUFFER_STRUCT;

extern uint32_t RDD_REGISTERS_BUFFER_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_REGISTERS_BUFFER_PTR(core_id)	( REGISTERS_BUFFER_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_REGISTERS_BUFFER_ADDRESS_ARR[core_id] ))

/* <<<REGISTERS_BUFFER */


/* >>>RX_FLOW_TABLE */

/* >>>RX_FLOW_ENTRY_STRUCT */
typedef union
    {
    uint8_t word_8[2];
    uint16_t word_16[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint16_t	virtual_port	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint16_t	flow_dest   	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint16_t	exception   	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint16_t	reserved    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint16_t	cntr_id     	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#else
        uint16_t	cntr_id     	:8	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint16_t	reserved    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint16_t	exception   	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint16_t	flow_dest   	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint16_t	virtual_port	:5	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(2))) RX_FLOW_ENTRY_STRUCT;

#define RDD_RX_FLOW_ENTRY_VIRTUAL_PORT_READ_G(r, g, idx)                                GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(RX_FLOW_ENTRY_STRUCT), 3, 5, (r))
#define RDD_RX_FLOW_ENTRY_VIRTUAL_PORT_WRITE_G(v, g, idx)                               GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(RX_FLOW_ENTRY_STRUCT), 3, 5, (v))
#define RDD_RX_FLOW_ENTRY_VIRTUAL_PORT_READ_CORE(r, g, idx, core_id)                    CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(RX_FLOW_ENTRY_STRUCT), 3, 5, (r), core_id)
#define RDD_RX_FLOW_ENTRY_VIRTUAL_PORT_WRITE_CORE(v, g, idx, core_id)                   CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(RX_FLOW_ENTRY_STRUCT), 3, 5, (v), core_id)
#define RDD_RX_FLOW_ENTRY_VIRTUAL_PORT_READ(r, p)                                       RDP_FIELD_MREAD_8((uint8_t *)(p), 3, 5, (r))
#define RDD_RX_FLOW_ENTRY_VIRTUAL_PORT_WRITE(v, p)                                      RDP_FIELD_MWRITE_8((uint8_t *)(p), 3, 5, (v))
#define RDD_RX_FLOW_ENTRY_FLOW_DEST_READ_G(r, g, idx)                                   GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(RX_FLOW_ENTRY_STRUCT), 2, 1, (r))
#define RDD_RX_FLOW_ENTRY_FLOW_DEST_WRITE_G(v, g, idx)                                  GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(RX_FLOW_ENTRY_STRUCT), 2, 1, (v))
#define RDD_RX_FLOW_ENTRY_FLOW_DEST_READ_CORE(r, g, idx, core_id)                       CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(RX_FLOW_ENTRY_STRUCT), 2, 1, (r), core_id)
#define RDD_RX_FLOW_ENTRY_FLOW_DEST_WRITE_CORE(v, g, idx, core_id)                      CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(RX_FLOW_ENTRY_STRUCT), 2, 1, (v), core_id)
#define RDD_RX_FLOW_ENTRY_FLOW_DEST_READ(r, p)                                          RDP_FIELD_MREAD_8((uint8_t *)(p), 2, 1, (r))
#define RDD_RX_FLOW_ENTRY_FLOW_DEST_WRITE(v, p)                                         RDP_FIELD_MWRITE_8((uint8_t *)(p), 2, 1, (v))
#define RDD_RX_FLOW_ENTRY_EXCEPTION_READ_G(r, g, idx)                                   GROUP_RDP_FIELD_MREAD_8((g), (idx)*sizeof(RX_FLOW_ENTRY_STRUCT), 1, 1, (r))
#define RDD_RX_FLOW_ENTRY_EXCEPTION_WRITE_G(v, g, idx)                                  GROUP_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(RX_FLOW_ENTRY_STRUCT), 1, 1, (v))
#define RDD_RX_FLOW_ENTRY_EXCEPTION_READ_CORE(r, g, idx, core_id)                       CORE_RDP_FIELD_MREAD_8((g), (idx)*sizeof(RX_FLOW_ENTRY_STRUCT), 1, 1, (r), core_id)
#define RDD_RX_FLOW_ENTRY_EXCEPTION_WRITE_CORE(v, g, idx, core_id)                      CORE_RDP_FIELD_MWRITE_8((g), (idx)*sizeof(RX_FLOW_ENTRY_STRUCT), 1, 1, (v), core_id)
#define RDD_RX_FLOW_ENTRY_EXCEPTION_READ(r, p)                                          RDP_FIELD_MREAD_8((uint8_t *)(p), 1, 1, (r))
#define RDD_RX_FLOW_ENTRY_EXCEPTION_WRITE(v, p)                                         RDP_FIELD_MWRITE_8((uint8_t *)(p), 1, 1, (v))
#define RDD_RX_FLOW_ENTRY_CNTR_ID_READ_G(r, g, idx)                                     GROUP_MREAD_8((g), (idx)*sizeof(RX_FLOW_ENTRY_STRUCT) + 1, (r))
#define RDD_RX_FLOW_ENTRY_CNTR_ID_WRITE_G(v, g, idx)                                    GROUP_MWRITE_8((g), (idx)*sizeof(RX_FLOW_ENTRY_STRUCT) + 1, (v))
#define RDD_RX_FLOW_ENTRY_CNTR_ID_READ_CORE(r, g, idx, core_id)                         CORE_MREAD_8((g), (idx)*sizeof(RX_FLOW_ENTRY_STRUCT) + 1, (r), core_id)
#define RDD_RX_FLOW_ENTRY_CNTR_ID_WRITE_CORE(v, g, idx, core_id)                        CORE_MWRITE_8((g), (idx)*sizeof(RX_FLOW_ENTRY_STRUCT) + 1, (v), core_id)
#define RDD_RX_FLOW_ENTRY_CNTR_ID_READ(r, p)                                            MREAD_8((uint8_t *)(p) + 1, (r))
#define RDD_RX_FLOW_ENTRY_CNTR_ID_WRITE(v, p)                                           MWRITE_8((uint8_t *)(p) + 1, (v))
/* <<<RX_FLOW_ENTRY_STRUCT */


#define RDD_RX_FLOW_TABLE_SIZE     320
typedef struct
{
	RX_FLOW_ENTRY_STRUCT	entry[ RDD_RX_FLOW_TABLE_SIZE ];
} RX_FLOW_TABLE_STRUCT;

extern uint32_t RDD_RX_FLOW_TABLE_ADDRESS_ARR[NUM_OF_RUNNER_CORES];

#define RDD_RX_FLOW_TABLE_PTR(core_id)	( RX_FLOW_TABLE_STRUCT * )(DEVICE_ADDRESS( rdp_runner_core_addr[core_id] + RDD_RX_FLOW_TABLE_ADDRESS_ARR[core_id] ))

/* <<<RX_FLOW_TABLE */



/* >>>RDD_DISP_REOR_VIQ */
typedef enum
{
	DISP_REOR_VIQ_FIRST             = 0,
	DISP_REOR_VIQ_BBH_RX0_NORMAL    = 0,
	DISP_REOR_VIQ_BBH_RX1_NORMAL    = 1,
	DISP_REOR_VIQ_BBH_RX2_NORMAL    = 2,
	DISP_REOR_VIQ_BBH_RX3_NORMAL    = 3,
	DISP_REOR_VIQ_BBH_RX4_NORMAL    = 4,
	DISP_REOR_VIQ_BBH_RX5_NORMAL    = 5,
	DISP_REOR_VIQ_BBH_RX0_EXCL      = 6,
	DISP_REOR_VIQ_BBH_RX1_EXCL      = 7,
	DISP_REOR_VIQ_BBH_RX2_EXCL      = 8,
	DISP_REOR_VIQ_BBH_RX3_EXCL      = 9,
	DISP_REOR_VIQ_BBH_RX4_EXCL      = 10,
	DISP_REOR_VIQ_BBH_RX5_EXCL      = 11,
	DISP_REOR_VIQ_CPU_TX_EGRESS     = 12,
	DISP_REOR_VIQ_CPU_RX_COPY       = 13,
	DISP_REOR_VIQ_LAST              = 13
} rdd_disp_reor_viq;
/* <<<RDD_DISP_REOR_VIQ */


/* >>>RDD_IMAGE_0_CFE_CORE */
typedef enum
{
	IMAGE_0_CFE_CORE_FIRST           = 0,
	IMAGE_0_CFE_CORE_CPU_RX_THREAD_NUMBER = 0,
	IMAGE_0_CFE_CORE_CPU_TX_THREAD_NUMBER = 1,
	IMAGE_0_CFE_CORE_LAST            = 1
} rdd_cfe_core;
/* <<<RDD_IMAGE_0_CFE_CORE */


/* >>>RDD_CPU_IF_RDD */
typedef enum
{
	CPU_IF_RDD_FIRST      = 0,
	CPU_IF_RDD_DATA       = 0,
	CPU_IF_RDD_RECYCLE    = 1,
	CPU_IF_RDD_FEED       = 2,
	CPU_IF_RDD_LAST       = 2
} rdd_cpu_if_rdd;
/* <<<RDD_CPU_IF_RDD */


/* >>>RDD_FLOW_DEST */
typedef enum
{
	FLOW_DEST_FIRST      = 0,
	FLOW_DEST_ETH_ID     = 0,
	FLOW_DEST_IPTV_ID    = 1,
	FLOW_DEST_LAST       = 1
} rdd_flow_dest;
/* <<<RDD_FLOW_DEST */


/* >>>RDD_PACKET_BUFFER_POOL_TABLE_ADDR */
typedef enum
{
	PACKET_BUFFER_POOL_TABLE_ADDR_FIRST = 2707423232,
	PACKET_BUFFER_POOL_TABLE_ADDR_RX    = 2707423232,
	PACKET_BUFFER_POOL_TABLE_ADDR_TX    = 2707484672,
	PACKET_BUFFER_POOL_TABLE_ADDR_LAST  = 2707484672
} rdd_packet_buffer_pool_table_addr;
/* <<<RDD_PACKET_BUFFER_POOL_TABLE_ADDR */


/* >>>RDD_PACKET_BUFFER_START_TOKEN */
typedef enum
{
	PACKET_BUFFER_START_TOKEN_FIRST = 0,
	PACKET_BUFFER_START_TOKEN_RX    = 0,
	PACKET_BUFFER_START_TOKEN_TX    = 480,
	PACKET_BUFFER_START_TOKEN_LAST  = 480
} rdd_packet_buffer_start_token;
/* <<<RDD_PACKET_BUFFER_START_TOKEN */


/* >>>RDD_ACTION */
typedef enum
{
	ACTION_FIRST        = 0,
	ACTION_FORWARD      = 0,
	ACTION_TRAP         = 1,
	ACTION_DROP         = 2,
	ACTION_MULTICAST    = 3,
	ACTION_LAST         = 3
} rdd_action;
/* <<<RDD_ACTION */


/* >>>RDD_LAYER3_IPV6_HEADER */
typedef enum
{
	LAYER3_IPV6_HEADER_FIRST            = 8,
	LAYER3_IPV6_HEADER_SRC_IP_OFFSET    = 8,
	LAYER3_IPV6_HEADER_DST_IP_OFFSET    = 24,
	LAYER3_IPV6_HEADER_LAST             = 24
} rdd_layer3_ipv6_header;
/* <<<RDD_LAYER3_IPV6_HEADER */


/* >>>RDD_LAYER3_HEADER */
typedef enum
{
	LAYER3_HEADER_FIRST                  = 0,
	LAYER3_HEADER_TRAFIC_CLASS_OFFSET    = 0,
	LAYER3_HEADER_TOS_OFFSET             = 1,
	LAYER3_HEADER_FLAGS_OFFSET           = 6,
	LAYER3_HEADER_HOP_LIMIT_OFFSET       = 7,
	LAYER3_HEADER_TTL_OFFSET             = 8,
	LAYER3_HEADER_PROTOCOL_OFFSET        = 9,
	LAYER3_HEADER_IP_CHECKSUM_OFFSET     = 10,
	LAYER3_HEADER_SRC_IP_OFFSET          = 12,
	LAYER3_HEADER_DST_IP_OFFSET          = 16,
	LAYER3_HEADER_LAST                   = 16
} rdd_layer3_header;
/* <<<RDD_LAYER3_HEADER */


/* >>>RDD_LAYER4_HEADER */
typedef enum
{
	LAYER4_HEADER_FIRST                  = 0,
	LAYER4_HEADER_SRC_PORT_OFFSET        = 0,
	LAYER4_HEADER_ESP_SPI_OFFSET         = 0,
	LAYER4_HEADER_DST_PORT_OFFSET        = 2,
	LAYER4_HEADER_GRE_CALL_ID_OFFSET     = 6,
	LAYER4_HEADER_UDP_CHECKSUM_OFFSET    = 6,
	LAYER4_HEADER_TCP_FLAGS_OFFSET       = 13,
	LAYER4_HEADER_TCP_CHECKSUM_OFFSET    = 16,
	LAYER4_HEADER_LAST                   = 16
} rdd_layer4_header;
/* <<<RDD_LAYER4_HEADER */


/* >>>RDD_PARSER_L2_PROTOCOL */
typedef enum
{
	PARSER_L2_PROTOCOL_FIRST             = 1,
	PARSER_L2_PROTOCOL_PPPOE_D           = 1,
	PARSER_L2_PROTOCOL_PPPOE_S           = 2,
	PARSER_L2_PROTOCOL_USER_DEFINED_0    = 8,
	PARSER_L2_PROTOCOL_USER_DEFINED_1    = 9,
	PARSER_L2_PROTOCOL_USER_DEFINED_2    = 10,
	PARSER_L2_PROTOCOL_USER_DEFINED_3    = 11,
	PARSER_L2_PROTOCOL_ARP               = 12,
	PARSER_L2_PROTOCOL__1588             = 13,
	PARSER_L2_PROTOCOL__802_1X           = 14,
	PARSER_L2_PROTOCOL__802_1AG_CFM      = 15,
	PARSER_L2_PROTOCOL_MASK              = 15,
	PARSER_L2_PROTOCOL_LAST              = 15
} rdd_parser_l2_protocol;
/* <<<RDD_PARSER_L2_PROTOCOL */


/* >>>RDD_PARSER_L3_PROTOCOL */
typedef enum
{
	PARSER_L3_PROTOCOL_FIRST    = 0,
	PARSER_L3_PROTOCOL_OTHER    = 0,
	PARSER_L3_PROTOCOL_IPV4     = 1,
	PARSER_L3_PROTOCOL_IPV6     = 2,
	PARSER_L3_PROTOCOL_MASK     = 3,
	PARSER_L3_PROTOCOL_LAST     = 3
} rdd_parser_l3_protocol;
/* <<<RDD_PARSER_L3_PROTOCOL */


/* >>>RDD_PARSER_L4_PROTOCOL */
typedef enum
{
	PARSER_L4_PROTOCOL_FIRST             = 0,
	PARSER_L4_PROTOCOL_OTHER             = 0,
	PARSER_L4_PROTOCOL_TCP               = 1,
	PARSER_L4_PROTOCOL_UDP               = 2,
	PARSER_L4_PROTOCOL_IGMP              = 3,
	PARSER_L4_PROTOCOL_ICMP              = 4,
	PARSER_L4_PROTOCOL_ICMPV6            = 5,
	PARSER_L4_PROTOCOL_ESP               = 6,
	PARSER_L4_PROTOCOL_GRE               = 7,
	PARSER_L4_PROTOCOL_USER_DEFINED_0    = 8,
	PARSER_L4_PROTOCOL_USER_DEFINED_1    = 9,
	PARSER_L4_PROTOCOL_USER_DEFINED_2    = 10,
	PARSER_L4_PROTOCOL_USER_DEFINED_3    = 11,
	PARSER_L4_PROTOCOL_RESERVED          = 12,
	PARSER_L4_PROTOCOL_IPV6              = 13,
	PARSER_L4_PROTOCOL_AH                = 14,
	PARSER_L4_PROTOCOL_NOT_PARSED        = 15,
	PARSER_L4_PROTOCOL_MASK              = 15,
	PARSER_L4_PROTOCOL_LAST              = 15
} rdd_parser_l4_protocol;
/* <<<RDD_PARSER_L4_PROTOCOL */


/* >>>RDD_ACTION_ECN */
typedef enum
{
	ACTION_ECN_FIRST               = 0,
	ACTION_ECN_REMARKING_OFFSET    = 0,
	ACTION_ECN_REMARKING_WIDTH     = 2,
	ACTION_ECN_LAST                = 2
} rdd_action_ecn;
/* <<<RDD_ACTION_ECN */


/* >>>RDD_ACTION_DSCP */
typedef enum
{
	ACTION_DSCP_FIRST                             = 2,
	ACTION_DSCP_REMARKING_OFFSET                  = 2,
	ACTION_DSCP_REMARKING_TRAFFIC_CLASS_OFFSET    = 4,
	ACTION_DSCP_REMARKING_WIDTH                   = 6,
	ACTION_DSCP_REMARKING_TRAFFIC_CLASS_WIDTH     = 8,
	ACTION_DSCP_LAST                              = 8
} rdd_action_dscp;
/* <<<RDD_ACTION_DSCP */


/* >>>RDD_ACTION_OUTER */
typedef enum
{
	ACTION_OUTER_FIRST                         = 14,
	ACTION_OUTER_PBITS_REMARKING_VID_OFFSET    = 14,
	ACTION_OUTER_LAST                          = 14
} rdd_action_outer;
/* <<<RDD_ACTION_OUTER */


/* >>>RDD_ACTION_INNER */
typedef enum
{
	ACTION_INNER_FIRST                         = 18,
	ACTION_INNER_PBITS_REMARKING_VID_OFFSET    = 18,
	ACTION_INNER_LAST                          = 18
} rdd_action_inner;
/* <<<RDD_ACTION_INNER */


/* >>>RDD_ACTION_PBITS */
typedef enum
{
	ACTION_PBITS_FIRST                      = 2,
	ACTION_PBITS_REMARKING_DSCP_OFFSET      = 2,
	ACTION_PBITS_REMARKING_PACKET_WIDTH     = 3,
	ACTION_PBITS_REMARKING_DSCP_WIDTH       = 6,
	ACTION_PBITS_REMARKING_PACKET_OFFSET    = 13,
	ACTION_PBITS_LAST                       = 13
} rdd_action_pbits;
/* <<<RDD_ACTION_PBITS */


/* >>>RDD_ACTION_DS_LITE */
typedef enum
{
	ACTION_DS_LITE_FIRST   = 40,
	ACTION_DS_LITE_SIZE    = 40,
	ACTION_DS_LITE_LAST    = 40
} rdd_action_ds_lite;
/* <<<RDD_ACTION_DS_LITE */


/* >>>RDD_DS_ACTION_ID */
typedef enum
{
	DS_ACTION_ID_FIRST        = 0,
	DS_ACTION_ID_TRAP         = 0,
	DS_ACTION_ID_TTL          = 2,
	DS_ACTION_ID_DSCP         = 4,
	DS_ACTION_ID_NAT          = 5,
	DS_ACTION_ID_GRE          = 6,
	DS_ACTION_ID_OPBITS       = 7,
	DS_ACTION_ID_IPBITS       = 8,
	DS_ACTION_ID_DS_LITE      = 9,
	DS_ACTION_ID_PPPOE        = 10,
	DS_ACTION_ID_TOTAL_NUM    = 17,
	DS_ACTION_ID_LAST         = 17
} rdd_ds_action_id;
/* <<<RDD_DS_ACTION_ID */


/* >>>RDD_US_ACTION_ID */
typedef enum
{
	US_ACTION_ID_FIRST        = 0,
	US_ACTION_ID_TRAP         = 0,
	US_ACTION_ID_TTL          = 2,
	US_ACTION_ID_DSCP         = 4,
	US_ACTION_ID_NAT          = 5,
	US_ACTION_ID_GRE          = 6,
	US_ACTION_ID_OPBITS       = 7,
	US_ACTION_ID_IPBITS       = 8,
	US_ACTION_ID_DS_LITE      = 9,
	US_ACTION_ID_PPPOE        = 10,
	US_ACTION_ID_TOTAL_NUM    = 17,
	US_ACTION_ID_LAST         = 17
} rdd_us_action_id;
/* <<<RDD_US_ACTION_ID */


/* >>>RDD_RDD_VPORT */
typedef enum
{
	RDD_VPORT_FIRST     = 0,
	RDD_VPORT_ID_0      = 0,
	RDD_VPORT_ID_1      = 1,
	RDD_VPORT_ID_2      = 2,
	RDD_VPORT_ID_3      = 3,
	RDD_VPORT_ID_4      = 4,
	RDD_VPORT_ID_5      = 5,
	RDD_VPORT_ID_6      = 6,
	RDD_VPORT_ID_7      = 7,
	RDD_VPORT_ID_8      = 8,
	RDD_VPORT_ID_9      = 9,
	RDD_VPORT_ID_10     = 10,
	RDD_VPORT_ID_11     = 11,
	RDD_VPORT_ID_12     = 12,
	RDD_VPORT_ID_13     = 13,
	RDD_VPORT_ID_14     = 14,
	RDD_VPORT_ID_15     = 15,
	RDD_VPORT_ID_16     = 16,
	RDD_VPORT_ID_17     = 17,
	RDD_VPORT_ID_18     = 18,
	RDD_VPORT_ID_19     = 19,
	RDD_VPORT_ID_20     = 20,
	RDD_VPORT_ID_21     = 21,
	RDD_VPORT_ID_22     = 22,
	RDD_VPORT_ID_23     = 23,
	RDD_VPORT_ID_24     = 24,
	RDD_VPORT_ID_25     = 25,
	RDD_VPORT_ID_26     = 26,
	RDD_VPORT_ID_27     = 27,
	RDD_VPORT_ID_28     = 28,
	RDD_VPORT_ID_29     = 29,
	RDD_VPORT_ID_30     = 30,
	RDD_VPORT_ID_31     = 31,
	RDD_VPORT_ID_32     = 32,
	RDD_VPORT_ID_33     = 33,
	RDD_VPORT_ID_34     = 34,
	RDD_VPORT_ID_35     = 35,
	RDD_VPORT_ID_36     = 36,
	RDD_VPORT_ID_37     = 37,
	RDD_VPORT_ID_38     = 38,
	RDD_VPORT_ID_39     = 39,
	RDD_VPORT_ID_ANY    = 40,
	RDD_VPORT_LAST      = 40
} rdd_rdd_vport;
/* <<<RDD_RDD_VPORT */


/* >>>RDD_DSCP_TO */
typedef enum
{
	DSCP_TO_FIRST                 = 6,
	DSCP_TO_PBITS_SHIFT_OFFSET    = 6,
	DSCP_TO_LAST                  = 6
} rdd_dscp_to;
/* <<<RDD_DSCP_TO */


/* >>>RDD_RESOLUTION_CONTEXT */
typedef enum
{
	RESOLUTION_CONTEXT_FIRST                          = 0,
	RESOLUTION_CONTEXT_VIRTUAL_SRC_PORT_OFFSET        = 0,
	RESOLUTION_CONTEXT_GPE_HEADER_LENGTH_WIDTH        = 1,
	RESOLUTION_CONTEXT_GPE_DMA_OFFSET_WIDTH           = 1,
	RESOLUTION_CONTEXT_GPE_COMMAND_LIST_PTR_WIDTH     = 2,
	RESOLUTION_CONTEXT_GPE_HEADER_IH_PTR_WIDTH        = 2,
	RESOLUTION_CONTEXT_GPE_PACKET_DRR_PTR_WIDTH       = 4,
	RESOLUTION_CONTEXT_GPE_HEADER_LENGTH_OFFSET       = 6,
	RESOLUTION_CONTEXT_GPE_DMA_OFFSET_OFFSET          = 7,
	RESOLUTION_CONTEXT_GPE_COMMAND_LIST_PTR_OFFSET    = 8,
	RESOLUTION_CONTEXT_GPE_HEADER_IH_PTR_OFFSET       = 10,
	RESOLUTION_CONTEXT_GPE_PACKET_DRR_PTR_OFFSET      = 12,
	RESOLUTION_CONTEXT_LAST                           = 12
} rdd_resolution_context;
/* <<<RDD_RESOLUTION_CONTEXT */


/* >>>RDD_RNR */
typedef enum
{
	RNR_FIRST        = 0,
	RNR_CORE0_ID     = 0,
	RNR_CORE1_ID     = 1,
	RNR_CORE2_ID     = 2,
	RNR_CORE3_ID     = 3,
	RNR_CORE4_ID     = 4,
	RNR_CORE5_ID     = 5,
	RNR_CORE6_ID     = 6,
	RNR_CORE7_ID     = 7,
	RNR_CORE8_ID     = 8,
	RNR_CORE9_ID     = 9,
	RNR_CORE10_ID    = 10,
	RNR_CORE11_ID    = 11,
	RNR_CORE12_ID    = 12,
	RNR_CORE13_ID    = 13,
	RNR_CORE14_ID    = 14,
	RNR_CORE15_ID    = 15,
	RNR_CORE16_ID    = 16,
	RNR_CORE17_ID    = 17,
	RNR_CORE18_ID    = 18,
	RNR_CORE19_ID    = 19,
	RNR_CORE20_ID    = 20,
	RNR_CORE21_ID    = 21,
	RNR_CORE22_ID    = 22,
	RNR_CORE23_ID    = 23,
	RNR_CORE24_ID    = 24,
	RNR_CORE25_ID    = 25,
	RNR_CORE26_ID    = 26,
	RNR_CORE27_ID    = 27,
	RNR_LAST         = 27
} rdd_rnr;
/* <<<RDD_RNR */


/* >>>RDD_BB_ID */
typedef enum
{
	BB_ID_FIRST                                    = 0,
	BB_ID_CORE0_RUNNER0_HALF0_ID                   = 0,
	BB_ID_CORE1_RUNNER0_HALF0_ID                   = 1,
	BB_ID_CORE2_RUNNER0_HALF0_ID                   = 2,
	BB_ID_CORE3_RUNNER0_HALF0_ID                   = 3,
	BB_ID_CORE4_RUNNER0_HALF0_ID                   = 4,
	BB_ID_CORE5_RUNNER0_HALF0_ID                   = 5,
	BB_ID_CORE6_RUNNER0_HALF0_ID                   = 6,
	BB_ID_CORE7_RUNNER0_HALF0_ID                   = 7,
	BB_ID_CORE8_RUNNER0_HALF0_ID                   = 8,
	BB_ID_CORE9_RUNNER0_HALF0_ID                   = 9,
	BB_ID_CORE10_RUNNER0_HALF0_ID                  = 10,
	BB_ID_CORE11_RUNNER0_HALF0_ID                  = 11,
	BB_ID_CORE12_RUNNER0_HALF0_ID                  = 12,
	BB_ID_CORE13_RUNNER0_HALF0_ID                  = 13,
	BB_ID_CORE14_RUNNER0_HALF0_ID                  = 14,
	BB_ID_CORE15_RUNNER0_HALF0_ID                  = 15,
	BB_ID_CORE0_RUNNER1_HALF0_ID                   = 16,
	BB_ID_CORE1_RUNNER1_HALF0_ID                   = 17,
	BB_ID_CORE2_RUNNER1_HALF0_ID                   = 18,
	BB_ID_CORE3_RUNNER1_HALF0_ID                   = 19,
	BB_ID_CORE4_RUNNER1_HALF0_ID                   = 20,
	BB_ID_CORE5_RUNNER1_HALF0_ID                   = 21,
	BB_ID_CORE6_RUNNER1_HALF0_ID                   = 22,
	BB_ID_CORE7_RUNNER1_HALF0_ID                   = 23,
	BB_ID_CORE8_RUNNER1_HALF0_ID                   = 24,
	BB_ID_CORE9_RUNNER1_HALF0_ID                   = 25,
	BB_ID_CORE10_RUNNER1_HALF0_ID                  = 26,
	BB_ID_CORE11_RUNNER1_HALF0_ID                  = 27,
	BB_ID_CORE12_RUNNER1_HALF0_ID                  = 28,
	BB_ID_CORE13_RUNNER1_HALF0_ID                  = 29,
	BB_ID_CORE14_RUNNER1_HALF0_ID                  = 30,
	BB_ID_CORE15_RUNNER1_HALF0_ID                  = 31,
	BB_ID_CORE0_RUNNER2_HALF0_ID                   = 32,
	BB_ID_CORE1_RUNNER2_HALF0_ID                   = 33,
	BB_ID_CORE2_RUNNER2_HALF0_ID                   = 34,
	BB_ID_CORE3_RUNNER2_HALF0_ID                   = 35,
	BB_ID_CORE4_RUNNER2_HALF0_ID                   = 36,
	BB_ID_CORE5_RUNNER2_HALF0_ID                   = 37,
	BB_ID_CORE6_RUNNER2_HALF0_ID                   = 38,
	BB_ID_CORE7_RUNNER2_HALF0_ID                   = 39,
	BB_ID_CORE8_RUNNER2_HALF0_ID                   = 40,
	BB_ID_CORE9_RUNNER2_HALF0_ID                   = 41,
	BB_ID_CORE10_RUNNER2_HALF0_ID                  = 42,
	BB_ID_CORE11_RUNNER2_HALF0_ID                  = 43,
	BB_ID_CORE12_RUNNER2_HALF0_ID                  = 44,
	BB_ID_CORE13_RUNNER2_HALF0_ID                  = 45,
	BB_ID_CORE14_RUNNER2_HALF0_ID                  = 46,
	BB_ID_CORE15_RUNNER2_HALF0_ID                  = 47,
	BB_ID_CORE0_RUNNER3_HALF0_ID                   = 48,
	BB_ID_CORE1_RUNNER3_HALF0_ID                   = 49,
	BB_ID_CORE2_RUNNER3_HALF0_ID                   = 50,
	BB_ID_CORE3_RUNNER3_HALF0_ID                   = 51,
	BB_ID_CORE4_RUNNER3_HALF0_ID                   = 52,
	BB_ID_CORE5_RUNNER3_HALF0_ID                   = 53,
	BB_ID_CORE6_RUNNER3_HALF0_ID                   = 54,
	BB_ID_CORE7_RUNNER3_HALF0_ID                   = 55,
	BB_ID_CORE8_RUNNER3_HALF0_ID                   = 56,
	BB_ID_CORE9_RUNNER3_HALF0_ID                   = 57,
	BB_ID_CORE10_RUNNER3_HALF0_ID                  = 58,
	BB_ID_CORE11_RUNNER3_HALF0_ID                  = 59,
	BB_ID_CORE12_RUNNER3_HALF0_ID                  = 60,
	BB_ID_CORE13_RUNNER3_HALF0_ID                  = 61,
	BB_ID_CORE14_RUNNER3_HALF0_ID                  = 62,
	BB_ID_CORE15_RUNNER3_HALF0_ID                  = 63,
	BB_ID_TM0_EGRNNI0_EGRESS0_HALF0_ID             = 64,
	BB_ID_TM1_EGRNNI0_EGRESS0_HALF0_ID             = 65,
	BB_ID_TM0_EGRPON0_EGRESS0_HALF0_ID             = 66,
	BB_ID_TM1_EGRPON0_EGRESS0_HALF0_ID             = 67,
	BB_ID_TM0_EGRNNI0_EGRESS1_HALF0_ID             = 68,
	BB_ID_TM1_EGRNNI0_EGRESS1_HALF0_ID             = 69,
	BB_ID_TM0_EGRPON0_EGRESS1_HALF0_ID             = 70,
	BB_ID_TM1_EGRPON0_EGRESS1_HALF0_ID             = 71,
	BB_ID_GSU0_EGRNNI0_EGRESS0_HALF0_ID            = 72,
	BB_ID_GSU1_EGRNNI0_EGRESS0_HALF0_ID            = 73,
	BB_ID_GSU2_EGRNNI0_EGRESS0_HALF0_ID            = 74,
	BB_ID_GSU3_EGRNNI0_EGRESS0_HALF0_ID            = 75,
	BB_ID_GSU4_EGRNNI0_EGRESS0_HALF0_ID            = 76,
	BB_ID_GSU5_EGRNNI0_EGRESS0_HALF0_ID            = 77,
	BB_ID_GSU6_EGRNNI0_EGRESS0_HALF0_ID            = 78,
	BB_ID_GSU7_EGRNNI0_EGRESS0_HALF0_ID            = 79,
	BB_ID_GSU0_EGRPON0_EGRESS0_HALF0_ID            = 80,
	BB_ID_GSU1_EGRPON0_EGRESS0_HALF0_ID            = 81,
	BB_ID_GSU2_EGRPON0_EGRESS0_HALF0_ID            = 82,
	BB_ID_GSU3_EGRPON0_EGRESS0_HALF0_ID            = 83,
	BB_ID_GSU4_EGRPON0_EGRESS0_HALF0_ID            = 84,
	BB_ID_GSU5_EGRPON0_EGRESS0_HALF0_ID            = 85,
	BB_ID_GSU6_EGRPON0_EGRESS0_HALF0_ID            = 86,
	BB_ID_GSU7_EGRPON0_EGRESS0_HALF0_ID            = 87,
	BB_ID_GSU0_EGRNNI0_EGRESS1_HALF0_ID            = 88,
	BB_ID_GSU1_EGRNNI0_EGRESS1_HALF0_ID            = 89,
	BB_ID_GSU2_EGRNNI0_EGRESS1_HALF0_ID            = 90,
	BB_ID_GSU3_EGRNNI0_EGRESS1_HALF0_ID            = 91,
	BB_ID_GSU4_EGRNNI0_EGRESS1_HALF0_ID            = 92,
	BB_ID_GSU5_EGRNNI0_EGRESS1_HALF0_ID            = 93,
	BB_ID_GSU6_EGRNNI0_EGRESS1_HALF0_ID            = 94,
	BB_ID_GSU7_EGRNNI0_EGRESS1_HALF0_ID            = 95,
	BB_ID_GSU0_EGRPON0_EGRESS1_HALF0_ID            = 96,
	BB_ID_GSU1_EGRPON0_EGRESS1_HALF0_ID            = 97,
	BB_ID_GSU2_EGRPON0_EGRESS1_HALF0_ID            = 98,
	BB_ID_GSU3_EGRPON0_EGRESS1_HALF0_ID            = 99,
	BB_ID_GSU4_EGRPON0_EGRESS1_HALF0_ID            = 100,
	BB_ID_GSU5_EGRPON0_EGRESS1_HALF0_ID            = 101,
	BB_ID_GSU6_EGRPON0_EGRESS1_HALF0_ID            = 102,
	BB_ID_GSU7_EGRPON0_EGRESS1_HALF0_ID            = 103,
	BB_ID_BBHTX0_EGRNNI0_EGRESS0_HALF0_ID          = 104,
	BB_ID_BBHTX1_EGRNNI0_EGRESS0_HALF0_ID          = 105,
	BB_ID_BBHTX2_EGRNNI0_EGRESS0_HALF0_ID          = 106,
	BB_ID_BBHTX3_EGRNNI0_EGRESS0_HALF0_ID          = 107,
	BB_ID_BBHTX0_EGRPON0_EGRESS0_HALF0_ID          = 108,
	BB_ID_BBHTX0_EGRNNI0_EGRESS1_HALF0_ID          = 109,
	BB_ID_BBHTX1_EGRNNI0_EGRESS1_HALF0_ID          = 110,
	BB_ID_BBHTX2_EGRNNI0_EGRESS1_HALF0_ID          = 111,
	BB_ID_BBHTX3_EGRNNI0_EGRESS1_HALF0_ID          = 112,
	BB_ID_BBHTX0_EGRPON0_EGRESS1_HALF0_ID          = 113,
	BB_ID_ISBPM0_INGPIPE0_INGRESS0_HALF0_ID        = 114,
	BB_ID_DISPTASK0_INGPIPE0_INGRESS0_HALF0_ID     = 115,
	BB_ID_DISPREST0_INGPIPE0_INGRESS0_HALF0_ID     = 116,
	BB_ID_BBHRX0_INGPIPE0_INGRESS0_HALF0_ID        = 117,
	BB_ID_ISBPM0_INGPIPE1_INGRESS0_HALF0_ID        = 118,
	BB_ID_DISPTASK0_INGPIPE1_INGRESS0_HALF0_ID     = 119,
	BB_ID_DISPREST0_INGPIPE1_INGRESS0_HALF0_ID     = 120,
	BB_ID_BBHRX0_INGPIPE1_INGRESS0_HALF0_ID        = 121,
	BB_ID_ISBPM0_INGPIPE2_INGRESS0_HALF0_ID        = 122,
	BB_ID_DISPTASK0_INGPIPE2_INGRESS0_HALF0_ID     = 123,
	BB_ID_DISPREST0_INGPIPE2_INGRESS0_HALF0_ID     = 124,
	BB_ID_BBHRX0_INGPIPE2_INGRESS0_HALF0_ID        = 125,
	BB_ID_ISBPM0_INGPIPE3_INGRESS0_HALF0_ID        = 126,
	BB_ID_DISPTASK0_INGPIPE3_INGRESS0_HALF0_ID     = 127,
	BB_ID_DISPREST0_INGPIPE3_INGRESS0_HALF0_ID     = 128,
	BB_ID_BBHRX0_INGPIPE3_INGRESS0_HALF0_ID        = 129,
	BB_ID_ISBPM0_INGPIPE4_INGRESS0_HALF0_ID        = 130,
	BB_ID_DISPTASK0_INGPIPE4_INGRESS0_HALF0_ID     = 131,
	BB_ID_DISPREST0_INGPIPE4_INGRESS0_HALF0_ID     = 132,
	BB_ID_BBHRX0_INGPIPE4_INGRESS0_HALF0_ID        = 133,
	BB_ID_ISBPM0_INGPIPE0_INGRESS1_HALF0_ID        = 134,
	BB_ID_DISPTASK0_INGPIPE0_INGRESS1_HALF0_ID     = 135,
	BB_ID_DISPREST0_INGPIPE0_INGRESS1_HALF0_ID     = 136,
	BB_ID_BBHRX0_INGPIPE0_INGRESS1_HALF0_ID        = 137,
	BB_ID_ISBPM0_INGPIPE1_INGRESS1_HALF0_ID        = 138,
	BB_ID_DISPTASK0_INGPIPE1_INGRESS1_HALF0_ID     = 139,
	BB_ID_DISPREST0_INGPIPE1_INGRESS1_HALF0_ID     = 140,
	BB_ID_BBHRX0_INGPIPE1_INGRESS1_HALF0_ID        = 141,
	BB_ID_ISBPM0_INGPIPE2_INGRESS1_HALF0_ID        = 142,
	BB_ID_DISPTASK0_INGPIPE2_INGRESS1_HALF0_ID     = 143,
	BB_ID_DISPREST0_INGPIPE2_INGRESS1_HALF0_ID     = 144,
	BB_ID_BBHRX0_INGPIPE2_INGRESS1_HALF0_ID        = 145,
	BB_ID_ISBPM0_INGPIPE3_INGRESS1_HALF0_ID        = 146,
	BB_ID_DISPTASK0_INGPIPE3_INGRESS1_HALF0_ID     = 147,
	BB_ID_DISPREST0_INGPIPE3_INGRESS1_HALF0_ID     = 148,
	BB_ID_BBHRX0_INGPIPE3_INGRESS1_HALF0_ID        = 149,
	BB_ID_ISBPM0_INGPIPE4_INGRESS1_HALF0_ID        = 150,
	BB_ID_DISPTASK0_INGPIPE4_INGRESS1_HALF0_ID     = 151,
	BB_ID_DISPREST0_INGPIPE4_INGRESS1_HALF0_ID     = 152,
	BB_ID_BBHRX0_INGPIPE4_INGRESS1_HALF0_ID        = 153,
	BB_ID_CPBBHTX0_COPY0_HALF0_ID                  = 154,
	BB_ID_CPBBHTX1_COPY0_HALF0_ID                  = 155,
	BB_ID_CPBBHTX2_COPY0_HALF0_ID                  = 156,
	BB_ID_CPBBHTX3_COPY0_HALF0_ID                  = 157,
	BB_ID_CPBBHTX4_COPY0_HALF0_ID                  = 158,
	BB_ID_CPBBHTX5_COPY0_HALF0_ID                  = 159,
	BB_ID_CPBBHTX6_COPY0_HALF0_ID                  = 160,
	BB_ID_CPBBHTX7_COPY0_HALF0_ID                  = 161,
	BB_ID_CPBBHTX8_COPY0_HALF0_ID                  = 162,
	BB_ID_QMCOPY0_CMNCOPY0_COMMON0_HALF0_ID        = 164,
	BB_ID_REORDER0_CMNING0_COMMON0_HALF0_ID        = 165,
	BB_ID_REORDER1_CMNING0_COMMON0_HALF0_ID        = 166,
	BB_ID_QMING2_CMNEGR0_COMMON0_HALF0_ID          = 167,
	BB_ID_QMEGR0_CMNEGR0_COMMON0_HALF0_ID          = 168,
	BB_ID_ESBPM0_CMNEGR0_COMMON0_HALF0_ID          = 169,
	BB_ID_FPM0_CMNEGR0_COMMON0_HALF0_ID            = 170,
	BB_ID_ESBPM1_CMNEGR0_COMMON0_HALF0_ID          = 171,
	BB_ID_QMING1_CMNEGR0_COMMON0_HALF0_ID          = 172,
	BB_ID_QMING0_CMNING0_COMMON0_HALF0_ID          = 173,
	BB_ID_DISPARB0_CMNING0_COMMON0_HALF0_ID        = 174,
	BB_ID_DISPARB1_CMNING0_COMMON0_HALF0_ID        = 175,
	BB_ID_DISPARB2_CMNING0_COMMON0_HALF0_ID        = 176,
	BB_ID_DISPARB3_CMNING0_COMMON0_HALF0_ID        = 177,
	BB_ID_PDFIFO0_EGRNNI0_EGRESS0_HALF0_ID         = 179,
	BB_ID_PDFIFO0_EGRPON0_EGRESS0_HALF0_ID         = 180,
	BB_ID_PDFIFO0_EGRNNI0_EGRESS1_HALF0_ID         = 181,
	BB_ID_PDFIFO0_EGRPON0_EGRESS1_HALF0_ID         = 182,
	BB_ID_HASH_ICL0_ACCELERATORS0_HALF0_ID         = 183,
	BB_ID_HASH_FCL0_ACCELERATORS0_HALF0_ID         = 184,
	BB_ID_HASH_MAC0_ACCELERATORS0_HALF0_ID         = 185,
	BB_ID_HASH_MCAST0_ACCELERATORS0_HALF0_ID       = 186,
	BB_ID_XPE0_ACCELERATORS0_HALF0_ID              = 187,
	BB_ID_XPE1_ACCELERATORS0_HALF0_ID              = 188,
	BB_ID_XPE2_ACCELERATORS0_HALF0_ID              = 189,
	BB_ID_XPE3_ACCELERATORS0_HALF0_ID              = 190,
	BB_ID_CNPL_RX_CNT0_ACCELERATORS0_HALF0_ID      = 191,
	BB_ID_CNPL_ICL_CNT0_ACCELERATORS0_HALF0_ID     = 192,
	BB_ID_CNPL_FW_DBG0_ACCELERATORS0_HALF0_ID      = 193,
	BB_ID_CNPL_POLICERS0_ACCELERATORS0_HALF0_ID    = 194,
	BB_ID_TCAM0_ACCELERATORS0_HALF0_ID             = 195,
	BB_ID_TCAM1_ACCELERATORS0_HALF0_ID             = 196,
	BB_ID_TCAM2_ACCELERATORS0_HALF0_ID             = 197,
	BB_ID_TCAM3_ACCELERATORS0_HALF0_ID             = 198,
	BB_ID_BUFMNG0_CMNEGR0_COMMON0_HALF0_ID         = 199,
	BB_ID_ESBPM2_CMNEGR0_COMMON0_HALF0_ID          = 200,
	BB_ID_NATC0_ACCELERATORS0_HALF0_ID             = 201,
	BB_ID_NATC1_ACCELERATORS0_HALF0_ID             = 202,
	BB_ID_NATC2_ACCELERATORS0_HALF0_ID             = 203,
	BB_ID_NATC3_ACCELERATORS0_HALF0_ID             = 204,
	BB_ID_NATC4_ACCELERATORS0_HALF0_ID             = 205,
	BB_ID_NATC5_ACCELERATORS0_HALF0_ID             = 206,
	BB_ID_HASH_MCAST1_ACCELERATORS0_HALF0_ID       = 207,
	BB_ID_LAST                                     = 207
} rdd_bb_id;
/* <<<RDD_BB_ID */


/* >>>RDD_BBMSG_TYPE */
typedef enum
{
	BBMSG_TYPE_FIRST                                      = 0,
	BBMSG_TYPE_RUNNER_GSU_UPDATE_FIFO                     = 0,
	BBMSG_TYPE_RUNNER_GSU_PFC                             = 0,
	BBMSG_TYPE_RUNNER_SBPM_GET_NEXT_MULTI_MANUAL          = 0,
	BBMSG_TYPE_RUNNER_QM_PD_FIFO_CREDIT_FREE              = 0,
	BBMSG_TYPE_RUNNER_BBH_RX_FLOW_CONTROL                 = 0,
	BBMSG_TYPE_RUNNER_SBPM_ALLOC_MANUAL                   = 1,
	BBMSG_TYPE_RUNNER_FPM_ALLOC                           = 1,
	BBMSG_TYPE_RUNNER_BBHTX_PACKET_DESCRIPTOR             = 1,
	BBMSG_TYPE_RUNNER_QM_UPDATE_FIFO_CREDIT_FREE          = 1,
	BBMSG_TYPE_RUNNER_SBPM_MCAST_INC_MANUAL               = 2,
	BBMSG_TYPE_RUNNER_FPM_INCR                            = 2,
	BBMSG_TYPE_RUNNER_BBHTX_GHOST_DBR                     = 2,
	BBMSG_TYPE_RUNNER_SBPM_BUFFER_FREE_LIST               = 3,
	BBMSG_TYPE_RUNNER_FPM_FREE                            = 3,
	BBMSG_TYPE_RUNNER_BBHTX_ACK                           = 3,
	BBMSG_TYPE_RUNNER_SBPM_CONNECT_MANUAL                 = 4,
	BBMSG_TYPE_RUNNER_BBHTX_WR_PTR_UPDATE                 = 4,
	BBMSG_TYPE_RUNNER_SBPM_BUFFER_FREE_WITHOUT_CONTEXT    = 6,
	BBMSG_TYPE_RUNNER_REORDER_PD_WRITE                    = 8,
	BBMSG_TYPE_RUNNER_DISPATCHER_PD_WRITE                 = 10,
	BBMSG_TYPE_RUNNER_DISPATCHER_WAKEUP_PENDING           = 13,
	BBMSG_TYPE_RUNNER_REORDER_NEW_CONNECT                 = 15,
	BBMSG_TYPE_RUNNER_GSU_UPDATE_RL                       = 16,
	BBMSG_TYPE_RUNNER_GSU_TRANSMIT                        = 16,
	BBMSG_TYPE_RUNNER_GSU_UPDATE_AQM                      = 16,
	BBMSG_TYPE_RUNNER_GSU_FLUSH                           = 16,
	BBMSG_TYPE_RUNNER_GSU_FETCH_RL                        = 16,
	BBMSG_TYPE_RUNNER_GSU_FORCE_RL                        = 16,
	BBMSG_TYPE_RUNNER_SBPM_GET_NEXT_MULTI_AUTO            = 16,
	BBMSG_TYPE_RUNNER_SBPM_ALLOC_AUTO                     = 17,
	BBMSG_TYPE_RUNNER_FPM_ALLOC_AUTO                      = 17,
	BBMSG_TYPE_RUNNER_SBPM_MCAST_INC_AUTO                 = 18,
	BBMSG_TYPE_RUNNER_FPM_FREE_AUTO                       = 19,
	BBMSG_TYPE_RUNNER_SBPM_CONNECT_AUTO                   = 20,
	BBMSG_TYPE_RUNNER_DISPATCHER_PD_ACK_AUTO_TASK_ID      = 25,
	BBMSG_TYPE_LAST                                       = 25
} rdd_bbmsg_type;
/* <<<RDD_BBMSG_TYPE */


/* >>>RDD_SBPM */
typedef enum
{
	SBPM_FIRST                    = 16383,
	SBPM_INVALID_BUFFER_NUMBER    = 16383,
	SBPM_LAST                     = 16383
} rdd_sbpm;
/* <<<RDD_SBPM */


/* >>>RDD_FPM_POOL_ID */
typedef enum
{
	FPM_POOL_ID_FIRST = 0,
	FPM_POOL_ID_0    = 0,
	FPM_POOL_ID_1    = 1,
	FPM_POOL_ID_2    = 2,
	FPM_POOL_ID_3    = 3,
	FPM_POOL_ID_LAST = 3
} rdd_fpm_pool_id;
/* <<<RDD_FPM_POOL_ID */



/* Hardware defines */

/* >>>RDD_BB_DESTINATION_ENTRY */
#define BB_DESTINATION_ENTRY_BB_DESTINATION_F_OFFSET                         0
#define BB_DESTINATION_ENTRY_BB_DESTINATION_F_WIDTH                          32
#define BB_DESTINATION_ENTRY_BB_DESTINATION_ENTRY_OFFSET                     0
#define BB_DESTINATION_ENTRY_BB_DESTINATION_OFFSET                           0
#define BB_DESTINATION_ENTRY_BB_DESTINATION_WORD_OFFSET                      0
/* <<<RDD_BB_DESTINATION_ENTRY */


/* >>>RDD_CPU_TX_DESCRIPTOR */
#define CPU_TX_DESCRIPTOR_VALID_F_OFFSET                                  31
#define CPU_TX_DESCRIPTOR_VALID_F_WIDTH                                   1
#define CPU_TX_DESCRIPTOR_CPU_TX_DESCRIPTOR_OFFSET                        0
#define CPU_TX_DESCRIPTOR_VALID_OFFSET                                    0
#define CPU_TX_DESCRIPTOR_VALID_WORD_OFFSET                               0
#define CPU_TX_DESCRIPTOR_VALID_F_OFFSET_MOD8                             7
#define CPU_TX_DESCRIPTOR_VALID_F_OFFSET_MOD16                            15
#define CPU_TX_DESCRIPTOR_FIRST_LEVEL_Q_F_OFFSET                          22
#define CPU_TX_DESCRIPTOR_FIRST_LEVEL_Q_F_WIDTH                           9
#define CPU_TX_DESCRIPTOR_FIRST_LEVEL_Q_OFFSET                            0
#define CPU_TX_DESCRIPTOR_FIRST_LEVEL_Q_WORD_OFFSET                       0
#define CPU_TX_DESCRIPTOR_FIRST_LEVEL_Q_F_OFFSET_MOD16                    6
#define CPU_TX_DESCRIPTOR_ABS_DATA1_F_OFFSET                              0
#define CPU_TX_DESCRIPTOR_ABS_DATA1_F_WIDTH                               22
#define CPU_TX_DESCRIPTOR_ABS_DATA1_OFFSET                                0
#define CPU_TX_DESCRIPTOR_ABS_DATA1_WORD_OFFSET                           0
#define CPU_TX_DESCRIPTOR_ABS_DATA0_F_OFFSET                              14
#define CPU_TX_DESCRIPTOR_ABS_DATA0_F_WIDTH                               18
#define CPU_TX_DESCRIPTOR_ABS_DATA0_OFFSET                                4
#define CPU_TX_DESCRIPTOR_ABS_DATA0_WORD_OFFSET                           1
#define CPU_TX_DESCRIPTOR_PACKET_LENGTH_F_OFFSET                          0
#define CPU_TX_DESCRIPTOR_PACKET_LENGTH_F_WIDTH                           14
#define CPU_TX_DESCRIPTOR_PACKET_LENGTH_OFFSET                            6
#define CPU_TX_DESCRIPTOR_PACKET_LENGTH_WORD_OFFSET                       1
#define CPU_TX_DESCRIPTOR_PACKET_LENGTH_F_OFFSET_MOD16                    0
#define CPU_TX_DESCRIPTOR_DROP_F_OFFSET                                   31
#define CPU_TX_DESCRIPTOR_DROP_F_WIDTH                                    1
#define CPU_TX_DESCRIPTOR_DROP_OFFSET                                     8
#define CPU_TX_DESCRIPTOR_DROP_WORD_OFFSET                                2
#define CPU_TX_DESCRIPTOR_DROP_F_OFFSET_MOD8                              7
#define CPU_TX_DESCRIPTOR_DROP_F_OFFSET_MOD16                             15
#define CPU_TX_DESCRIPTOR_FLAG_1588_F_OFFSET                              30
#define CPU_TX_DESCRIPTOR_FLAG_1588_F_WIDTH                               1
#define CPU_TX_DESCRIPTOR_FLAG_1588_OFFSET                                8
#define CPU_TX_DESCRIPTOR_FLAG_1588_WORD_OFFSET                           2
#define CPU_TX_DESCRIPTOR_FLAG_1588_F_OFFSET_MOD8                         6
#define CPU_TX_DESCRIPTOR_FLAG_1588_F_OFFSET_MOD16                        14
#define CPU_TX_DESCRIPTOR_COLOR_F_OFFSET                                  29
#define CPU_TX_DESCRIPTOR_COLOR_F_WIDTH                                   1
#define CPU_TX_DESCRIPTOR_COLOR_OFFSET                                    8
#define CPU_TX_DESCRIPTOR_COLOR_WORD_OFFSET                               2
#define CPU_TX_DESCRIPTOR_COLOR_F_OFFSET_MOD8                             5
#define CPU_TX_DESCRIPTOR_COLOR_F_OFFSET_MOD16                            13
#define CPU_TX_DESCRIPTOR_DO_NOT_RECYCLE_F_OFFSET                         28
#define CPU_TX_DESCRIPTOR_DO_NOT_RECYCLE_F_WIDTH                          1
#define CPU_TX_DESCRIPTOR_DO_NOT_RECYCLE_OFFSET                           8
#define CPU_TX_DESCRIPTOR_DO_NOT_RECYCLE_WORD_OFFSET                      2
#define CPU_TX_DESCRIPTOR_DO_NOT_RECYCLE_F_OFFSET_MOD8                    4
#define CPU_TX_DESCRIPTOR_DO_NOT_RECYCLE_F_OFFSET_MOD16                   12
#define CPU_TX_DESCRIPTOR_LAN_F_OFFSET                                    26
#define CPU_TX_DESCRIPTOR_LAN_F_WIDTH                                     1
#define CPU_TX_DESCRIPTOR_LAN_OFFSET                                      8
#define CPU_TX_DESCRIPTOR_LAN_WORD_OFFSET                                 2
#define CPU_TX_DESCRIPTOR_LAN_F_OFFSET_MOD8                               2
#define CPU_TX_DESCRIPTOR_LAN_F_OFFSET_MOD16                              10
#define CPU_TX_DESCRIPTOR_WAN_FLOW_SOURCE_PORT_F_OFFSET                   18
#define CPU_TX_DESCRIPTOR_WAN_FLOW_SOURCE_PORT_F_WIDTH                    8
#define CPU_TX_DESCRIPTOR_WAN_FLOW_SOURCE_PORT_OFFSET                     8
#define CPU_TX_DESCRIPTOR_WAN_FLOW_SOURCE_PORT_WORD_OFFSET                2
#define CPU_TX_DESCRIPTOR_WAN_FLOW_SOURCE_PORT_F_OFFSET_MOD16             2
#define CPU_TX_DESCRIPTOR_BN1_OR_ABS2_OR_1588_F_OFFSET                    0
#define CPU_TX_DESCRIPTOR_BN1_OR_ABS2_OR_1588_F_WIDTH                     18
#define CPU_TX_DESCRIPTOR_BN1_OR_ABS2_OR_1588_OFFSET                      8
#define CPU_TX_DESCRIPTOR_BN1_OR_ABS2_OR_1588_WORD_OFFSET                 2
#define CPU_TX_DESCRIPTOR_AGG_PD_F_OFFSET                                 31
#define CPU_TX_DESCRIPTOR_AGG_PD_F_WIDTH                                  1
#define CPU_TX_DESCRIPTOR_AGG_PD_OFFSET                                   12
#define CPU_TX_DESCRIPTOR_AGG_PD_WORD_OFFSET                              3
#define CPU_TX_DESCRIPTOR_AGG_PD_F_OFFSET_MOD8                            7
#define CPU_TX_DESCRIPTOR_AGG_PD_F_OFFSET_MOD16                           15
#define CPU_TX_DESCRIPTOR_TARGET_MEM_0_F_OFFSET                           30
#define CPU_TX_DESCRIPTOR_TARGET_MEM_0_F_WIDTH                            1
#define CPU_TX_DESCRIPTOR_TARGET_MEM_0_OFFSET                             12
#define CPU_TX_DESCRIPTOR_TARGET_MEM_0_WORD_OFFSET                        3
#define CPU_TX_DESCRIPTOR_TARGET_MEM_0_F_OFFSET_MOD8                      6
#define CPU_TX_DESCRIPTOR_TARGET_MEM_0_F_OFFSET_MOD16                     14
#define CPU_TX_DESCRIPTOR_ABS_F_OFFSET                                    29
#define CPU_TX_DESCRIPTOR_ABS_F_WIDTH                                     1
#define CPU_TX_DESCRIPTOR_ABS_OFFSET                                      12
#define CPU_TX_DESCRIPTOR_ABS_WORD_OFFSET                                 3
#define CPU_TX_DESCRIPTOR_ABS_F_OFFSET_MOD8                               5
#define CPU_TX_DESCRIPTOR_ABS_F_OFFSET_MOD16                              13
#define CPU_TX_DESCRIPTOR_PAYLOAD_OFFSET_OR_ABS_1_F_OFFSET                18
#define CPU_TX_DESCRIPTOR_PAYLOAD_OFFSET_OR_ABS_1_F_WIDTH                 11
#define CPU_TX_DESCRIPTOR_PAYLOAD_OFFSET_OR_ABS_1_OFFSET                  12
#define CPU_TX_DESCRIPTOR_PAYLOAD_OFFSET_OR_ABS_1_WORD_OFFSET             3
#define CPU_TX_DESCRIPTOR_PAYLOAD_OFFSET_OR_ABS_1_F_OFFSET_MOD16          2
#define CPU_TX_DESCRIPTOR_BUFFER_NUMBER_0_OR_ABS_0_F_OFFSET               0
#define CPU_TX_DESCRIPTOR_BUFFER_NUMBER_0_OR_ABS_0_F_WIDTH                18
#define CPU_TX_DESCRIPTOR_BUFFER_NUMBER_0_OR_ABS_0_OFFSET                 12
#define CPU_TX_DESCRIPTOR_BUFFER_NUMBER_0_OR_ABS_0_WORD_OFFSET            3
/* <<<RDD_CPU_TX_DESCRIPTOR */


/* >>>RDD_PROCESSING_RX_DESCRIPTOR */
#define PROCESSING_RX_DESCRIPTOR_REQUEUE_F_OFFSET                                31
#define PROCESSING_RX_DESCRIPTOR_REQUEUE_F_WIDTH                                 1
#define PROCESSING_RX_DESCRIPTOR_PROCESSING_RX_DESCRIPTOR_OFFSET                 0
#define PROCESSING_RX_DESCRIPTOR_REQUEUE_OFFSET                                  0
#define PROCESSING_RX_DESCRIPTOR_REQUEUE_WORD_OFFSET                             0
#define PROCESSING_RX_DESCRIPTOR_REQUEUE_F_OFFSET_MOD8                           7
#define PROCESSING_RX_DESCRIPTOR_REQUEUE_F_OFFSET_MOD16                          15
#define PROCESSING_RX_DESCRIPTOR_ERR_TYPE_F_OFFSET                               27
#define PROCESSING_RX_DESCRIPTOR_ERR_TYPE_F_WIDTH                                4
#define PROCESSING_RX_DESCRIPTOR_ERR_TYPE_OFFSET                                 0
#define PROCESSING_RX_DESCRIPTOR_ERR_TYPE_WORD_OFFSET                            0
#define PROCESSING_RX_DESCRIPTOR_ERR_TYPE_F_OFFSET_MOD8                          3
#define PROCESSING_RX_DESCRIPTOR_ERR_TYPE_F_OFFSET_MOD16                         11
#define PROCESSING_RX_DESCRIPTOR_DISP_BB_ID_F_OFFSET                             18
#define PROCESSING_RX_DESCRIPTOR_DISP_BB_ID_F_WIDTH                              9
#define PROCESSING_RX_DESCRIPTOR_DISP_BB_ID_OFFSET                               0
#define PROCESSING_RX_DESCRIPTOR_DISP_BB_ID_WORD_OFFSET                          0
#define PROCESSING_RX_DESCRIPTOR_DISP_BB_ID_F_OFFSET_MOD16                       2
#define PROCESSING_RX_DESCRIPTOR_IS_GDX_RX_F_OFFSET                              15
#define PROCESSING_RX_DESCRIPTOR_IS_GDX_RX_F_WIDTH                               1
#define PROCESSING_RX_DESCRIPTOR_IS_GDX_RX_OFFSET                                2
#define PROCESSING_RX_DESCRIPTOR_IS_GDX_RX_WORD_OFFSET                           0
#define PROCESSING_RX_DESCRIPTOR_IS_GDX_RX_F_OFFSET_MOD8                         7
#define PROCESSING_RX_DESCRIPTOR_IS_GDX_RX_F_OFFSET_MOD16                        15
#define PROCESSING_RX_DESCRIPTOR_ERROR_F_OFFSET                                  14
#define PROCESSING_RX_DESCRIPTOR_ERROR_F_WIDTH                                   1
#define PROCESSING_RX_DESCRIPTOR_ERROR_OFFSET                                    2
#define PROCESSING_RX_DESCRIPTOR_ERROR_WORD_OFFSET                               0
#define PROCESSING_RX_DESCRIPTOR_ERROR_F_OFFSET_MOD8                             6
#define PROCESSING_RX_DESCRIPTOR_ERROR_F_OFFSET_MOD16                            14
#define PROCESSING_RX_DESCRIPTOR_INGRESS_CONG_F_OFFSET                           13
#define PROCESSING_RX_DESCRIPTOR_INGRESS_CONG_F_WIDTH                            1
#define PROCESSING_RX_DESCRIPTOR_INGRESS_CONG_OFFSET                             2
#define PROCESSING_RX_DESCRIPTOR_INGRESS_CONG_WORD_OFFSET                        0
#define PROCESSING_RX_DESCRIPTOR_INGRESS_CONG_F_OFFSET_MOD8                      5
#define PROCESSING_RX_DESCRIPTOR_INGRESS_CONG_F_OFFSET_MOD16                     13
#define PROCESSING_RX_DESCRIPTOR_CONG_STATE_F_OFFSET                             11
#define PROCESSING_RX_DESCRIPTOR_CONG_STATE_F_WIDTH                              2
#define PROCESSING_RX_DESCRIPTOR_CONG_STATE_OFFSET                               2
#define PROCESSING_RX_DESCRIPTOR_CONG_STATE_WORD_OFFSET                          0
#define PROCESSING_RX_DESCRIPTOR_CONG_STATE_F_OFFSET_MOD8                        3
#define PROCESSING_RX_DESCRIPTOR_CONG_STATE_F_OFFSET_MOD16                       11
#define PROCESSING_RX_DESCRIPTOR_CONG_IND_F_OFFSET                               9
#define PROCESSING_RX_DESCRIPTOR_CONG_IND_F_WIDTH                                2
#define PROCESSING_RX_DESCRIPTOR_CONG_IND_OFFSET                                 2
#define PROCESSING_RX_DESCRIPTOR_CONG_IND_WORD_OFFSET                            0
#define PROCESSING_RX_DESCRIPTOR_CONG_IND_F_OFFSET_MOD8                          1
#define PROCESSING_RX_DESCRIPTOR_CONG_IND_F_OFFSET_MOD16                         9
#define PROCESSING_RX_DESCRIPTOR_IS_WAN_F_OFFSET                                 8
#define PROCESSING_RX_DESCRIPTOR_IS_WAN_F_WIDTH                                  1
#define PROCESSING_RX_DESCRIPTOR_IS_WAN_OFFSET                                   2
#define PROCESSING_RX_DESCRIPTOR_IS_WAN_WORD_OFFSET                              0
#define PROCESSING_RX_DESCRIPTOR_IS_WAN_F_OFFSET_MOD8                            0
#define PROCESSING_RX_DESCRIPTOR_IS_WAN_F_OFFSET_MOD16                           8
#define PROCESSING_RX_DESCRIPTOR_SOURCE_PORT_F_OFFSET                            0
#define PROCESSING_RX_DESCRIPTOR_SOURCE_PORT_F_WIDTH                             8
#define PROCESSING_RX_DESCRIPTOR_SOURCE_PORT_OFFSET                              3
#define PROCESSING_RX_DESCRIPTOR_SOURCE_PORT_WORD_OFFSET                         0
#define PROCESSING_RX_DESCRIPTOR_SOURCE_PORT_F_OFFSET_MOD16                      0
#define PROCESSING_RX_DESCRIPTOR_SERIAL_NUM_F_OFFSET                             21
#define PROCESSING_RX_DESCRIPTOR_SERIAL_NUM_F_WIDTH                              11
#define PROCESSING_RX_DESCRIPTOR_SERIAL_NUM_OFFSET                               4
#define PROCESSING_RX_DESCRIPTOR_SERIAL_NUM_WORD_OFFSET                          1
#define PROCESSING_RX_DESCRIPTOR_SERIAL_NUM_F_OFFSET_MOD16                       5
#define PROCESSING_RX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_F_OFFSET       14
#define PROCESSING_RX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_F_WIDTH        7
#define PROCESSING_RX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_OFFSET         5
#define PROCESSING_RX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_WORD_OFFSET    1
#define PROCESSING_RX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_F_OFFSET_MOD8  6
#define PROCESSING_RX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_F_OFFSET_MOD16 14
#define PROCESSING_RX_DESCRIPTOR_BN1_LAST_F_OFFSET                               0
#define PROCESSING_RX_DESCRIPTOR_BN1_LAST_F_WIDTH                                14
#define PROCESSING_RX_DESCRIPTOR_BN1_LAST_OFFSET                                 6
#define PROCESSING_RX_DESCRIPTOR_BN1_LAST_WORD_OFFSET                            1
#define PROCESSING_RX_DESCRIPTOR_BN1_LAST_F_OFFSET_MOD16                         0
#define PROCESSING_RX_DESCRIPTOR_PD_WORD2_F_OFFSET                               0
#define PROCESSING_RX_DESCRIPTOR_PD_WORD2_F_WIDTH                                32
#define PROCESSING_RX_DESCRIPTOR_PD_WORD2_OFFSET                                 8
#define PROCESSING_RX_DESCRIPTOR_PD_WORD2_WORD_OFFSET                            2
#define PROCESSING_RX_DESCRIPTOR_PD_WORD3_F_OFFSET                               0
#define PROCESSING_RX_DESCRIPTOR_PD_WORD3_F_WIDTH                                32
#define PROCESSING_RX_DESCRIPTOR_PD_WORD3_OFFSET                                 12
#define PROCESSING_RX_DESCRIPTOR_PD_WORD3_WORD_OFFSET                            3
/* <<<RDD_PROCESSING_RX_DESCRIPTOR */


/* >>>RDD_PROCESSING_TX_DESCRIPTOR */
#define PROCESSING_TX_DESCRIPTOR_REQUEUE_F_OFFSET                                31
#define PROCESSING_TX_DESCRIPTOR_REQUEUE_F_WIDTH                                 1
#define PROCESSING_TX_DESCRIPTOR_PROCESSING_TX_DESCRIPTOR_OFFSET                 0
#define PROCESSING_TX_DESCRIPTOR_REQUEUE_OFFSET                                  0
#define PROCESSING_TX_DESCRIPTOR_REQUEUE_WORD_OFFSET                             0
#define PROCESSING_TX_DESCRIPTOR_REQUEUE_F_OFFSET_MOD8                           7
#define PROCESSING_TX_DESCRIPTOR_REQUEUE_F_OFFSET_MOD16                          15
#define PROCESSING_TX_DESCRIPTOR_TRUNCATED_F_OFFSET                              30
#define PROCESSING_TX_DESCRIPTOR_TRUNCATED_F_WIDTH                               1
#define PROCESSING_TX_DESCRIPTOR_TRUNCATED_OFFSET                                0
#define PROCESSING_TX_DESCRIPTOR_TRUNCATED_WORD_OFFSET                           0
#define PROCESSING_TX_DESCRIPTOR_TRUNCATED_F_OFFSET_MOD8                         6
#define PROCESSING_TX_DESCRIPTOR_TRUNCATED_F_OFFSET_MOD16                        14
#define PROCESSING_TX_DESCRIPTOR_ECN_CAPABLE_F_OFFSET                            29
#define PROCESSING_TX_DESCRIPTOR_ECN_CAPABLE_F_WIDTH                             1
#define PROCESSING_TX_DESCRIPTOR_ECN_CAPABLE_OFFSET                              0
#define PROCESSING_TX_DESCRIPTOR_ECN_CAPABLE_WORD_OFFSET                         0
#define PROCESSING_TX_DESCRIPTOR_ECN_CAPABLE_F_OFFSET_MOD8                       5
#define PROCESSING_TX_DESCRIPTOR_ECN_CAPABLE_F_OFFSET_MOD16                      13
#define PROCESSING_TX_DESCRIPTOR_DONT_AGG_F_OFFSET                               28
#define PROCESSING_TX_DESCRIPTOR_DONT_AGG_F_WIDTH                                1
#define PROCESSING_TX_DESCRIPTOR_DONT_AGG_OFFSET                                 0
#define PROCESSING_TX_DESCRIPTOR_DONT_AGG_WORD_OFFSET                            0
#define PROCESSING_TX_DESCRIPTOR_DONT_AGG_F_OFFSET_MOD8                          4
#define PROCESSING_TX_DESCRIPTOR_DONT_AGG_F_OFFSET_MOD16                         12
#define PROCESSING_TX_DESCRIPTOR_MULTICAST_FIRST_COPY_F_OFFSET                   27
#define PROCESSING_TX_DESCRIPTOR_MULTICAST_FIRST_COPY_F_WIDTH                    1
#define PROCESSING_TX_DESCRIPTOR_MULTICAST_FIRST_COPY_OFFSET                     0
#define PROCESSING_TX_DESCRIPTOR_MULTICAST_FIRST_COPY_WORD_OFFSET                0
#define PROCESSING_TX_DESCRIPTOR_MULTICAST_FIRST_COPY_F_OFFSET_MOD8              3
#define PROCESSING_TX_DESCRIPTOR_MULTICAST_FIRST_COPY_F_OFFSET_MOD16             11
#define PROCESSING_TX_DESCRIPTOR_MULTICAST_PACKET_COPY_F_OFFSET                  26
#define PROCESSING_TX_DESCRIPTOR_MULTICAST_PACKET_COPY_F_WIDTH                   1
#define PROCESSING_TX_DESCRIPTOR_MULTICAST_PACKET_COPY_OFFSET                    0
#define PROCESSING_TX_DESCRIPTOR_MULTICAST_PACKET_COPY_WORD_OFFSET               0
#define PROCESSING_TX_DESCRIPTOR_MULTICAST_PACKET_COPY_F_OFFSET_MOD8             2
#define PROCESSING_TX_DESCRIPTOR_MULTICAST_PACKET_COPY_F_OFFSET_MOD16            10
#define PROCESSING_TX_DESCRIPTOR_FORCE_COPY_F_OFFSET                             25
#define PROCESSING_TX_DESCRIPTOR_FORCE_COPY_F_WIDTH                              1
#define PROCESSING_TX_DESCRIPTOR_FORCE_COPY_OFFSET                               0
#define PROCESSING_TX_DESCRIPTOR_FORCE_COPY_WORD_OFFSET                          0
#define PROCESSING_TX_DESCRIPTOR_FORCE_COPY_F_OFFSET_MOD8                        1
#define PROCESSING_TX_DESCRIPTOR_FORCE_COPY_F_OFFSET_MOD16                       9
#define PROCESSING_TX_DESCRIPTOR_PRIORITY_F_OFFSET                               23
#define PROCESSING_TX_DESCRIPTOR_PRIORITY_F_WIDTH                                2
#define PROCESSING_TX_DESCRIPTOR_PRIORITY_OFFSET                                 0
#define PROCESSING_TX_DESCRIPTOR_PRIORITY_WORD_OFFSET                            0
#define PROCESSING_TX_DESCRIPTOR_PRIORITY_F_OFFSET_MOD8                          7
#define PROCESSING_TX_DESCRIPTOR_PRIORITY_F_OFFSET_MOD16                         7
#define PROCESSING_TX_DESCRIPTOR_COLOR_F_OFFSET                                  22
#define PROCESSING_TX_DESCRIPTOR_COLOR_F_WIDTH                                   1
#define PROCESSING_TX_DESCRIPTOR_COLOR_OFFSET                                    1
#define PROCESSING_TX_DESCRIPTOR_COLOR_WORD_OFFSET                               0
#define PROCESSING_TX_DESCRIPTOR_COLOR_F_OFFSET_MOD8                             6
#define PROCESSING_TX_DESCRIPTOR_COLOR_F_OFFSET_MOD16                            6
#define PROCESSING_TX_DESCRIPTOR_FIRST_LEVEL_Q_F_OFFSET                          7
#define PROCESSING_TX_DESCRIPTOR_FIRST_LEVEL_Q_F_WIDTH                           15
#define PROCESSING_TX_DESCRIPTOR_FIRST_LEVEL_Q_OFFSET                            0
#define PROCESSING_TX_DESCRIPTOR_FIRST_LEVEL_Q_WORD_OFFSET                       0
#define PROCESSING_TX_DESCRIPTOR_FIRST_LEVEL_Q_F_OFFSET_MOD16                    7
#define PROCESSING_TX_DESCRIPTOR_MIRROR_PACKET_F_OFFSET                          6
#define PROCESSING_TX_DESCRIPTOR_MIRROR_PACKET_F_WIDTH                           1
#define PROCESSING_TX_DESCRIPTOR_MIRROR_PACKET_OFFSET                            3
#define PROCESSING_TX_DESCRIPTOR_MIRROR_PACKET_WORD_OFFSET                       0
#define PROCESSING_TX_DESCRIPTOR_MIRROR_PACKET_F_OFFSET_MOD8                     6
#define PROCESSING_TX_DESCRIPTOR_MIRROR_PACKET_F_OFFSET_MOD16                    6
#define PROCESSING_TX_DESCRIPTOR_ING_PORT_ID_F_OFFSET                            0
#define PROCESSING_TX_DESCRIPTOR_ING_PORT_ID_F_WIDTH                             6
#define PROCESSING_TX_DESCRIPTOR_ING_PORT_ID_OFFSET                              3
#define PROCESSING_TX_DESCRIPTOR_ING_PORT_ID_WORD_OFFSET                         0
#define PROCESSING_TX_DESCRIPTOR_ING_PORT_ID_F_OFFSET_MOD8                       0
#define PROCESSING_TX_DESCRIPTOR_ING_PORT_ID_F_OFFSET_MOD16                      0
#define PROCESSING_TX_DESCRIPTOR_SERIAL_NUM_F_OFFSET                             21
#define PROCESSING_TX_DESCRIPTOR_SERIAL_NUM_F_WIDTH                              11
#define PROCESSING_TX_DESCRIPTOR_SERIAL_NUM_OFFSET                               4
#define PROCESSING_TX_DESCRIPTOR_SERIAL_NUM_WORD_OFFSET                          1
#define PROCESSING_TX_DESCRIPTOR_SERIAL_NUM_F_OFFSET_MOD16                       5
#define PROCESSING_TX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_F_OFFSET       14
#define PROCESSING_TX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_F_WIDTH        7
#define PROCESSING_TX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_OFFSET         5
#define PROCESSING_TX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_WORD_OFFSET    1
#define PROCESSING_TX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_F_OFFSET_MOD8  6
#define PROCESSING_TX_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_F_OFFSET_MOD16 14
#define PROCESSING_TX_DESCRIPTOR_BN1_LAST_F_OFFSET                               0
#define PROCESSING_TX_DESCRIPTOR_BN1_LAST_F_WIDTH                                14
#define PROCESSING_TX_DESCRIPTOR_BN1_LAST_OFFSET                                 6
#define PROCESSING_TX_DESCRIPTOR_BN1_LAST_WORD_OFFSET                            1
#define PROCESSING_TX_DESCRIPTOR_BN1_LAST_F_OFFSET_MOD16                         0
#define PROCESSING_TX_DESCRIPTOR_PD_WORD2_F_OFFSET                               0
#define PROCESSING_TX_DESCRIPTOR_PD_WORD2_F_WIDTH                                32
#define PROCESSING_TX_DESCRIPTOR_PD_WORD2_OFFSET                                 8
#define PROCESSING_TX_DESCRIPTOR_PD_WORD2_WORD_OFFSET                            2
#define PROCESSING_TX_DESCRIPTOR_PD_WORD3_F_OFFSET                               0
#define PROCESSING_TX_DESCRIPTOR_PD_WORD3_F_WIDTH                                32
#define PROCESSING_TX_DESCRIPTOR_PD_WORD3_OFFSET                                 12
#define PROCESSING_TX_DESCRIPTOR_PD_WORD3_WORD_OFFSET                            3
/* <<<RDD_PROCESSING_TX_DESCRIPTOR */


/* >>>RDD_BBH_TX_DESCRIPTOR */
#define BBH_TX_DESCRIPTOR_PD_TYPE_F_OFFSET                                30
#define BBH_TX_DESCRIPTOR_PD_TYPE_F_WIDTH                                 2
#define BBH_TX_DESCRIPTOR_BBH_TX_DESCRIPTOR_OFFSET                        0
#define BBH_TX_DESCRIPTOR_PD_TYPE_OFFSET                                  0
#define BBH_TX_DESCRIPTOR_PD_TYPE_WORD_OFFSET                             0
#define BBH_TX_DESCRIPTOR_PD_TYPE_F_OFFSET_MOD8                           6
#define BBH_TX_DESCRIPTOR_PD_TYPE_F_OFFSET_MOD16                          14
#define BBH_TX_DESCRIPTOR_FW_PROPIETARY_F_OFFSET                          26
#define BBH_TX_DESCRIPTOR_FW_PROPIETARY_F_WIDTH                           4
#define BBH_TX_DESCRIPTOR_FW_PROPIETARY_OFFSET                            0
#define BBH_TX_DESCRIPTOR_FW_PROPIETARY_WORD_OFFSET                       0
#define BBH_TX_DESCRIPTOR_FW_PROPIETARY_F_OFFSET_MOD8                     2
#define BBH_TX_DESCRIPTOR_FW_PROPIETARY_F_OFFSET_MOD16                    10
#define BBH_TX_DESCRIPTOR_TIMESTAMP_F_OFFSET                              16
#define BBH_TX_DESCRIPTOR_TIMESTAMP_F_WIDTH                               10
#define BBH_TX_DESCRIPTOR_TIMESTAMP_OFFSET                                0
#define BBH_TX_DESCRIPTOR_TIMESTAMP_WORD_OFFSET                           0
#define BBH_TX_DESCRIPTOR_TIMESTAMP_F_OFFSET_MOD16                        0
#define BBH_TX_DESCRIPTOR_ECN_OR_DROP_IS_AQM_F_OFFSET                     15
#define BBH_TX_DESCRIPTOR_ECN_OR_DROP_IS_AQM_F_WIDTH                      1
#define BBH_TX_DESCRIPTOR_ECN_OR_DROP_IS_AQM_OFFSET                       2
#define BBH_TX_DESCRIPTOR_ECN_OR_DROP_IS_AQM_WORD_OFFSET                  0
#define BBH_TX_DESCRIPTOR_ECN_OR_DROP_IS_AQM_F_OFFSET_MOD8                7
#define BBH_TX_DESCRIPTOR_ECN_OR_DROP_IS_AQM_F_OFFSET_MOD16               15
#define BBH_TX_DESCRIPTOR_MIRROR_INDICATION_F_OFFSET                      14
#define BBH_TX_DESCRIPTOR_MIRROR_INDICATION_F_WIDTH                       1
#define BBH_TX_DESCRIPTOR_MIRROR_INDICATION_OFFSET                        2
#define BBH_TX_DESCRIPTOR_MIRROR_INDICATION_WORD_OFFSET                   0
#define BBH_TX_DESCRIPTOR_MIRROR_INDICATION_F_OFFSET_MOD8                 6
#define BBH_TX_DESCRIPTOR_MIRROR_INDICATION_F_OFFSET_MOD16                14
#define BBH_TX_DESCRIPTOR_PACKET_LENGTH_F_OFFSET                          0
#define BBH_TX_DESCRIPTOR_PACKET_LENGTH_F_WIDTH                           14
#define BBH_TX_DESCRIPTOR_PACKET_LENGTH_OFFSET                            2
#define BBH_TX_DESCRIPTOR_PACKET_LENGTH_WORD_OFFSET                       0
#define BBH_TX_DESCRIPTOR_PACKET_LENGTH_F_OFFSET_MOD16                    0
#define BBH_TX_DESCRIPTOR_DROP_SOP_OFFSET_MSB_F_OFFSET                    31
#define BBH_TX_DESCRIPTOR_DROP_SOP_OFFSET_MSB_F_WIDTH                     1
#define BBH_TX_DESCRIPTOR_DROP_SOP_OFFSET_MSB_OFFSET                      4
#define BBH_TX_DESCRIPTOR_DROP_SOP_OFFSET_MSB_WORD_OFFSET                 1
#define BBH_TX_DESCRIPTOR_DROP_SOP_OFFSET_MSB_F_OFFSET_MOD8               7
#define BBH_TX_DESCRIPTOR_DROP_SOP_OFFSET_MSB_F_OFFSET_MOD16              15
#define BBH_TX_DESCRIPTOR_NUMBER_OF_PACKETS_F_OFFSET                      22
#define BBH_TX_DESCRIPTOR_NUMBER_OF_PACKETS_F_WIDTH                       6
#define BBH_TX_DESCRIPTOR_NUMBER_OF_PACKETS_OFFSET                        4
#define BBH_TX_DESCRIPTOR_NUMBER_OF_PACKETS_WORD_OFFSET                   1
#define BBH_TX_DESCRIPTOR_NUMBER_OF_PACKETS_F_OFFSET_MOD8                 6
#define BBH_TX_DESCRIPTOR_NUMBER_OF_PACKETS_F_OFFSET_MOD16                6
#define BBH_TX_DESCRIPTOR_QM_US_OR_DS_F_OFFSET                            21
#define BBH_TX_DESCRIPTOR_QM_US_OR_DS_F_WIDTH                             1
#define BBH_TX_DESCRIPTOR_QM_US_OR_DS_OFFSET                              5
#define BBH_TX_DESCRIPTOR_QM_US_OR_DS_WORD_OFFSET                         1
#define BBH_TX_DESCRIPTOR_QM_US_OR_DS_F_OFFSET_MOD8                       5
#define BBH_TX_DESCRIPTOR_QM_US_OR_DS_F_OFFSET_MOD16                      5
#define BBH_TX_DESCRIPTOR_SBN_OR_FPM_F_OFFSET                             0
#define BBH_TX_DESCRIPTOR_SBN_OR_FPM_F_WIDTH                              15
#define BBH_TX_DESCRIPTOR_SBN_OR_FPM_OFFSET                               6
#define BBH_TX_DESCRIPTOR_SBN_OR_FPM_WORD_OFFSET                          1
#define BBH_TX_DESCRIPTOR_SBN_OR_FPM_F_OFFSET_MOD16                       0
/* <<<RDD_BBH_TX_DESCRIPTOR */


/* >>>RDD_SBPM_ALLOC_REQUEST */
#define SBPM_ALLOC_REQUEST_ZERO_F_OFFSET                                   31
#define SBPM_ALLOC_REQUEST_ZERO_F_WIDTH                                    1
#define SBPM_ALLOC_REQUEST_SBPM_ALLOC_REQUEST_OFFSET                       0
#define SBPM_ALLOC_REQUEST_ZERO_OFFSET                                     0
#define SBPM_ALLOC_REQUEST_ZERO_WORD_OFFSET                                0
#define SBPM_ALLOC_REQUEST_ZERO_F_OFFSET_MOD8                              7
#define SBPM_ALLOC_REQUEST_ZERO_F_OFFSET_MOD16                             15
#define SBPM_ALLOC_REQUEST_WAKEUP_F_OFFSET                                 30
#define SBPM_ALLOC_REQUEST_WAKEUP_F_WIDTH                                  1
#define SBPM_ALLOC_REQUEST_WAKEUP_OFFSET                                   0
#define SBPM_ALLOC_REQUEST_WAKEUP_WORD_OFFSET                              0
#define SBPM_ALLOC_REQUEST_WAKEUP_F_OFFSET_MOD8                            6
#define SBPM_ALLOC_REQUEST_WAKEUP_F_OFFSET_MOD16                           14
#define SBPM_ALLOC_REQUEST_TASK_NUM_F_OFFSET                               24
#define SBPM_ALLOC_REQUEST_TASK_NUM_F_WIDTH                                4
#define SBPM_ALLOC_REQUEST_TASK_NUM_OFFSET                                 0
#define SBPM_ALLOC_REQUEST_TASK_NUM_WORD_OFFSET                            0
#define SBPM_ALLOC_REQUEST_TASK_NUM_F_OFFSET_MOD8                          0
#define SBPM_ALLOC_REQUEST_TASK_NUM_F_OFFSET_MOD16                         8
#define SBPM_ALLOC_REQUEST_TARGET_ADDRESS_F_OFFSET                         8
#define SBPM_ALLOC_REQUEST_TARGET_ADDRESS_F_WIDTH                          12
#define SBPM_ALLOC_REQUEST_TARGET_ADDRESS_OFFSET                           0
#define SBPM_ALLOC_REQUEST_TARGET_ADDRESS_WORD_OFFSET                      0
#define SBPM_ALLOC_REQUEST_TARGET_ADDRESS_F_OFFSET_MOD16                   8
/* <<<RDD_SBPM_ALLOC_REQUEST */


/* >>>RDD_SBPM_FREE_WO_CONTEXT_REQUEST */
#define SBPM_FREE_WO_CONTEXT_REQUEST_MC_SEARCH_F_OFFSET                              29
#define SBPM_FREE_WO_CONTEXT_REQUEST_MC_SEARCH_F_WIDTH                               3
#define SBPM_FREE_WO_CONTEXT_REQUEST_SBPM_FREE_WO_CONTEXT_REQUEST_OFFSET             0
#define SBPM_FREE_WO_CONTEXT_REQUEST_MC_SEARCH_OFFSET                                0
#define SBPM_FREE_WO_CONTEXT_REQUEST_MC_SEARCH_WORD_OFFSET                           0
#define SBPM_FREE_WO_CONTEXT_REQUEST_MC_SEARCH_F_OFFSET_MOD8                         5
#define SBPM_FREE_WO_CONTEXT_REQUEST_MC_SEARCH_F_OFFSET_MOD16                        13
#define SBPM_FREE_WO_CONTEXT_REQUEST_CALC_F_OFFSET                                   28
#define SBPM_FREE_WO_CONTEXT_REQUEST_CALC_F_WIDTH                                    1
#define SBPM_FREE_WO_CONTEXT_REQUEST_CALC_OFFSET                                     0
#define SBPM_FREE_WO_CONTEXT_REQUEST_CALC_WORD_OFFSET                                0
#define SBPM_FREE_WO_CONTEXT_REQUEST_CALC_F_OFFSET_MOD8                              4
#define SBPM_FREE_WO_CONTEXT_REQUEST_CALC_F_OFFSET_MOD16                             12
#define SBPM_FREE_WO_CONTEXT_REQUEST_SOP_OFFSET_F_OFFSET                             18
#define SBPM_FREE_WO_CONTEXT_REQUEST_SOP_OFFSET_F_WIDTH                              10
#define SBPM_FREE_WO_CONTEXT_REQUEST_SOP_OFFSET_OFFSET                               0
#define SBPM_FREE_WO_CONTEXT_REQUEST_SOP_OFFSET_WORD_OFFSET                          0
#define SBPM_FREE_WO_CONTEXT_REQUEST_SOP_OFFSET_F_OFFSET_MOD16                       2
#define SBPM_FREE_WO_CONTEXT_REQUEST_PLEN_F_OFFSET                                   4
#define SBPM_FREE_WO_CONTEXT_REQUEST_PLEN_F_WIDTH                                    14
#define SBPM_FREE_WO_CONTEXT_REQUEST_PLEN_OFFSET                                     0
#define SBPM_FREE_WO_CONTEXT_REQUEST_PLEN_WORD_OFFSET                                0
#define SBPM_FREE_WO_CONTEXT_REQUEST_PLEN_F_OFFSET_MOD16                             4
#define SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_MSB_F_OFFSET                        0
#define SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_MSB_F_WIDTH                         4
#define SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_MSB_OFFSET                          3
#define SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_MSB_WORD_OFFSET                     0
#define SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_MSB_F_OFFSET_MOD8                   0
#define SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_MSB_F_OFFSET_MOD16                  0
#define SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_LSB_F_OFFSET                        29
#define SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_LSB_F_WIDTH                         3
#define SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_LSB_OFFSET                          4
#define SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_LSB_WORD_OFFSET                     1
#define SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_LSB_F_OFFSET_MOD8                   5
#define SBPM_FREE_WO_CONTEXT_REQUEST_PACKETS_BNS_LSB_F_OFFSET_MOD16                  13
#define SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_VALID_F_OFFSET                        28
#define SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_VALID_F_WIDTH                         1
#define SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_VALID_OFFSET                          4
#define SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_VALID_WORD_OFFSET                     1
#define SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_VALID_F_OFFSET_MOD8                   4
#define SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_VALID_F_OFFSET_MOD16                  12
#define SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_F_OFFSET                              14
#define SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_F_WIDTH                               14
#define SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_OFFSET                                4
#define SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_WORD_OFFSET                           1
#define SBPM_FREE_WO_CONTEXT_REQUEST_SECOND_BN_F_OFFSET_MOD16                        14
#define SBPM_FREE_WO_CONTEXT_REQUEST_HEAD_BN_F_OFFSET                                0
#define SBPM_FREE_WO_CONTEXT_REQUEST_HEAD_BN_F_WIDTH                                 14
#define SBPM_FREE_WO_CONTEXT_REQUEST_HEAD_BN_OFFSET                                  6
#define SBPM_FREE_WO_CONTEXT_REQUEST_HEAD_BN_WORD_OFFSET                             1
#define SBPM_FREE_WO_CONTEXT_REQUEST_HEAD_BN_F_OFFSET_MOD16                          0
/* <<<RDD_SBPM_FREE_WO_CONTEXT_REQUEST */


/* >>>RDD_SBPM_CONNECT_REQUEST */
#define SBPM_CONNECT_REQUEST_ZERO_F_OFFSET                                   31
#define SBPM_CONNECT_REQUEST_ZERO_F_WIDTH                                    1
#define SBPM_CONNECT_REQUEST_SBPM_CONNECT_REQUEST_OFFSET                     0
#define SBPM_CONNECT_REQUEST_ZERO_OFFSET                                     0
#define SBPM_CONNECT_REQUEST_ZERO_WORD_OFFSET                                0
#define SBPM_CONNECT_REQUEST_ZERO_F_OFFSET_MOD8                              7
#define SBPM_CONNECT_REQUEST_ZERO_F_OFFSET_MOD16                             15
#define SBPM_CONNECT_REQUEST_WAKEUP_F_OFFSET                                 30
#define SBPM_CONNECT_REQUEST_WAKEUP_F_WIDTH                                  1
#define SBPM_CONNECT_REQUEST_WAKEUP_OFFSET                                   0
#define SBPM_CONNECT_REQUEST_WAKEUP_WORD_OFFSET                              0
#define SBPM_CONNECT_REQUEST_WAKEUP_F_OFFSET_MOD8                            6
#define SBPM_CONNECT_REQUEST_WAKEUP_F_OFFSET_MOD16                           14
#define SBPM_CONNECT_REQUEST_TASK_NUMBER_F_OFFSET                            24
#define SBPM_CONNECT_REQUEST_TASK_NUMBER_F_WIDTH                             4
#define SBPM_CONNECT_REQUEST_TASK_NUMBER_OFFSET                              0
#define SBPM_CONNECT_REQUEST_TASK_NUMBER_WORD_OFFSET                         0
#define SBPM_CONNECT_REQUEST_TASK_NUMBER_F_OFFSET_MOD8                       0
#define SBPM_CONNECT_REQUEST_TASK_NUMBER_F_OFFSET_MOD16                      8
#define SBPM_CONNECT_REQUEST_TARGET_ADDRESS_F_OFFSET                         8
#define SBPM_CONNECT_REQUEST_TARGET_ADDRESS_F_WIDTH                          12
#define SBPM_CONNECT_REQUEST_TARGET_ADDRESS_OFFSET                           0
#define SBPM_CONNECT_REQUEST_TARGET_ADDRESS_WORD_OFFSET                      0
#define SBPM_CONNECT_REQUEST_TARGET_ADDRESS_F_OFFSET_MOD16                   8
#define SBPM_CONNECT_REQUEST_POINTED_BUFFER_NUM_F_OFFSET                     16
#define SBPM_CONNECT_REQUEST_POINTED_BUFFER_NUM_F_WIDTH                      14
#define SBPM_CONNECT_REQUEST_POINTED_BUFFER_NUM_OFFSET                       4
#define SBPM_CONNECT_REQUEST_POINTED_BUFFER_NUM_WORD_OFFSET                  1
#define SBPM_CONNECT_REQUEST_POINTED_BUFFER_NUM_F_OFFSET_MOD16               0
#define SBPM_CONNECT_REQUEST_ACK_ONLY_F_OFFSET                               15
#define SBPM_CONNECT_REQUEST_ACK_ONLY_F_WIDTH                                1
#define SBPM_CONNECT_REQUEST_ACK_ONLY_OFFSET                                 6
#define SBPM_CONNECT_REQUEST_ACK_ONLY_WORD_OFFSET                            1
#define SBPM_CONNECT_REQUEST_ACK_ONLY_F_OFFSET_MOD8                          7
#define SBPM_CONNECT_REQUEST_ACK_ONLY_F_OFFSET_MOD16                         15
#define SBPM_CONNECT_REQUEST_ACK_REQUEST_F_OFFSET                            14
#define SBPM_CONNECT_REQUEST_ACK_REQUEST_F_WIDTH                             1
#define SBPM_CONNECT_REQUEST_ACK_REQUEST_OFFSET                              6
#define SBPM_CONNECT_REQUEST_ACK_REQUEST_WORD_OFFSET                         1
#define SBPM_CONNECT_REQUEST_ACK_REQUEST_F_OFFSET_MOD8                       6
#define SBPM_CONNECT_REQUEST_ACK_REQUEST_F_OFFSET_MOD16                      14
#define SBPM_CONNECT_REQUEST_BUFFER_NUMBER_F_OFFSET                          0
#define SBPM_CONNECT_REQUEST_BUFFER_NUMBER_F_WIDTH                           14
#define SBPM_CONNECT_REQUEST_BUFFER_NUMBER_OFFSET                            6
#define SBPM_CONNECT_REQUEST_BUFFER_NUMBER_WORD_OFFSET                       1
#define SBPM_CONNECT_REQUEST_BUFFER_NUMBER_F_OFFSET_MOD16                    0
/* <<<RDD_SBPM_CONNECT_REQUEST */


/* >>>RDD_SBPM_MULTI_GET_NEXT_REQUEST */
#define SBPM_MULTI_GET_NEXT_REQUEST_ZERO_F_OFFSET                                   31
#define SBPM_MULTI_GET_NEXT_REQUEST_ZERO_F_WIDTH                                    1
#define SBPM_MULTI_GET_NEXT_REQUEST_SBPM_MULTI_GET_NEXT_REQUEST_OFFSET              0
#define SBPM_MULTI_GET_NEXT_REQUEST_ZERO_OFFSET                                     0
#define SBPM_MULTI_GET_NEXT_REQUEST_ZERO_WORD_OFFSET                                0
#define SBPM_MULTI_GET_NEXT_REQUEST_ZERO_F_OFFSET_MOD8                              7
#define SBPM_MULTI_GET_NEXT_REQUEST_ZERO_F_OFFSET_MOD16                             15
#define SBPM_MULTI_GET_NEXT_REQUEST_WAKEUP_F_OFFSET                                 30
#define SBPM_MULTI_GET_NEXT_REQUEST_WAKEUP_F_WIDTH                                  1
#define SBPM_MULTI_GET_NEXT_REQUEST_WAKEUP_OFFSET                                   0
#define SBPM_MULTI_GET_NEXT_REQUEST_WAKEUP_WORD_OFFSET                              0
#define SBPM_MULTI_GET_NEXT_REQUEST_WAKEUP_F_OFFSET_MOD8                            6
#define SBPM_MULTI_GET_NEXT_REQUEST_WAKEUP_F_OFFSET_MOD16                           14
#define SBPM_MULTI_GET_NEXT_REQUEST_TASK_NUM_F_OFFSET                               24
#define SBPM_MULTI_GET_NEXT_REQUEST_TASK_NUM_F_WIDTH                                4
#define SBPM_MULTI_GET_NEXT_REQUEST_TASK_NUM_OFFSET                                 0
#define SBPM_MULTI_GET_NEXT_REQUEST_TASK_NUM_WORD_OFFSET                            0
#define SBPM_MULTI_GET_NEXT_REQUEST_TASK_NUM_F_OFFSET_MOD8                          0
#define SBPM_MULTI_GET_NEXT_REQUEST_TASK_NUM_F_OFFSET_MOD16                         8
#define SBPM_MULTI_GET_NEXT_REQUEST_TARGET_ADDRESS_F_OFFSET                         8
#define SBPM_MULTI_GET_NEXT_REQUEST_TARGET_ADDRESS_F_WIDTH                          12
#define SBPM_MULTI_GET_NEXT_REQUEST_TARGET_ADDRESS_OFFSET                           0
#define SBPM_MULTI_GET_NEXT_REQUEST_TARGET_ADDRESS_WORD_OFFSET                      0
#define SBPM_MULTI_GET_NEXT_REQUEST_TARGET_ADDRESS_F_OFFSET_MOD16                   8
#define SBPM_MULTI_GET_NEXT_REQUEST_SM_ID_F_OFFSET                                  5
#define SBPM_MULTI_GET_NEXT_REQUEST_SM_ID_F_WIDTH                                   1
#define SBPM_MULTI_GET_NEXT_REQUEST_SM_ID_OFFSET                                    3
#define SBPM_MULTI_GET_NEXT_REQUEST_SM_ID_WORD_OFFSET                               0
#define SBPM_MULTI_GET_NEXT_REQUEST_SM_ID_F_OFFSET_MOD8                             5
#define SBPM_MULTI_GET_NEXT_REQUEST_SM_ID_F_OFFSET_MOD16                            5
#define SBPM_MULTI_GET_NEXT_REQUEST_NUM_OF_SUCCESSORS_F_OFFSET                      16
#define SBPM_MULTI_GET_NEXT_REQUEST_NUM_OF_SUCCESSORS_F_WIDTH                       8
#define SBPM_MULTI_GET_NEXT_REQUEST_NUM_OF_SUCCESSORS_OFFSET                        5
#define SBPM_MULTI_GET_NEXT_REQUEST_NUM_OF_SUCCESSORS_WORD_OFFSET                   1
#define SBPM_MULTI_GET_NEXT_REQUEST_NUM_OF_SUCCESSORS_F_OFFSET_MOD16                0
#define SBPM_MULTI_GET_NEXT_REQUEST_RESEVED_F_OFFSET                                14
#define SBPM_MULTI_GET_NEXT_REQUEST_RESEVED_F_WIDTH                                 2
#define SBPM_MULTI_GET_NEXT_REQUEST_RESEVED_OFFSET                                  6
#define SBPM_MULTI_GET_NEXT_REQUEST_RESEVED_WORD_OFFSET                             1
#define SBPM_MULTI_GET_NEXT_REQUEST_RESEVED_F_OFFSET_MOD8                           6
#define SBPM_MULTI_GET_NEXT_REQUEST_RESEVED_F_OFFSET_MOD16                          14
#define SBPM_MULTI_GET_NEXT_REQUEST_BUFFER_NUMBER_F_OFFSET                          0
#define SBPM_MULTI_GET_NEXT_REQUEST_BUFFER_NUMBER_F_WIDTH                           14
#define SBPM_MULTI_GET_NEXT_REQUEST_BUFFER_NUMBER_OFFSET                            6
#define SBPM_MULTI_GET_NEXT_REQUEST_BUFFER_NUMBER_WORD_OFFSET                       1
#define SBPM_MULTI_GET_NEXT_REQUEST_BUFFER_NUMBER_F_OFFSET_MOD16                    0
/* <<<RDD_SBPM_MULTI_GET_NEXT_REQUEST */


/* >>>RDD_SBPM_ALLOC_REPLY */
#define SBPM_ALLOC_REPLY_ALLOC_BN_F_OFFSET                               1
#define SBPM_ALLOC_REPLY_ALLOC_BN_F_WIDTH                                14
#define SBPM_ALLOC_REPLY_ALLOC_BN_OFFSET                                 6
#define SBPM_ALLOC_REPLY_ALLOC_BN_WORD_OFFSET                            1
#define SBPM_ALLOC_REPLY_ALLOC_BN_F_OFFSET_MOD16                         1
#define SBPM_ALLOC_REPLY_BN_VALID_F_OFFSET                               0
#define SBPM_ALLOC_REPLY_BN_VALID_F_WIDTH                                1
#define SBPM_ALLOC_REPLY_BN_VALID_OFFSET                                 7
#define SBPM_ALLOC_REPLY_BN_VALID_WORD_OFFSET                            1
#define SBPM_ALLOC_REPLY_BN_VALID_F_OFFSET_MOD8                          0
#define SBPM_ALLOC_REPLY_BN_VALID_F_OFFSET_MOD16                         0
/* <<<RDD_SBPM_ALLOC_REPLY */


/* >>>RDD_SBPM_CONNECT_REPLY */
#define SBPM_CONNECT_REPLY_ACK_F_OFFSET                                    0
#define SBPM_CONNECT_REPLY_ACK_F_WIDTH                                     1
#define SBPM_CONNECT_REPLY_ACK_OFFSET                                      7
#define SBPM_CONNECT_REPLY_ACK_WORD_OFFSET                                 1
#define SBPM_CONNECT_REPLY_ACK_F_OFFSET_MOD8                               0
#define SBPM_CONNECT_REPLY_ACK_F_OFFSET_MOD16                              0
/* <<<RDD_SBPM_CONNECT_REPLY */


/* >>>RDD_SBPM_MULTI_GET_NEXT_REPLY */
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_3_F_OFFSET                               17
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_3_F_WIDTH                                14
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_3_OFFSET                                 0
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_3_WORD_OFFSET                            0
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_3_F_OFFSET_MOD16                         1
#define SBPM_MULTI_GET_NEXT_REPLY_VLD3_F_OFFSET                                   16
#define SBPM_MULTI_GET_NEXT_REPLY_VLD3_F_WIDTH                                    1
#define SBPM_MULTI_GET_NEXT_REPLY_VLD3_OFFSET                                     1
#define SBPM_MULTI_GET_NEXT_REPLY_VLD3_WORD_OFFSET                                0
#define SBPM_MULTI_GET_NEXT_REPLY_VLD3_F_OFFSET_MOD8                              0
#define SBPM_MULTI_GET_NEXT_REPLY_VLD3_F_OFFSET_MOD16                             0
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_2_F_OFFSET                               1
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_2_F_WIDTH                                14
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_2_OFFSET                                 2
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_2_WORD_OFFSET                            0
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_2_F_OFFSET_MOD16                         1
#define SBPM_MULTI_GET_NEXT_REPLY_VLD2_F_OFFSET                                   0
#define SBPM_MULTI_GET_NEXT_REPLY_VLD2_F_WIDTH                                    1
#define SBPM_MULTI_GET_NEXT_REPLY_VLD2_OFFSET                                     3
#define SBPM_MULTI_GET_NEXT_REPLY_VLD2_WORD_OFFSET                                0
#define SBPM_MULTI_GET_NEXT_REPLY_VLD2_F_OFFSET_MOD8                              0
#define SBPM_MULTI_GET_NEXT_REPLY_VLD2_F_OFFSET_MOD16                             0
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_1_F_OFFSET                               17
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_1_F_WIDTH                                14
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_1_OFFSET                                 4
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_1_WORD_OFFSET                            1
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_1_F_OFFSET_MOD16                         1
#define SBPM_MULTI_GET_NEXT_REPLY_VLD1_F_OFFSET                                   16
#define SBPM_MULTI_GET_NEXT_REPLY_VLD1_F_WIDTH                                    1
#define SBPM_MULTI_GET_NEXT_REPLY_VLD1_OFFSET                                     5
#define SBPM_MULTI_GET_NEXT_REPLY_VLD1_WORD_OFFSET                                1
#define SBPM_MULTI_GET_NEXT_REPLY_VLD1_F_OFFSET_MOD8                              0
#define SBPM_MULTI_GET_NEXT_REPLY_VLD1_F_OFFSET_MOD16                             0
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_0_F_OFFSET                               1
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_0_F_WIDTH                                14
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_0_OFFSET                                 6
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_0_WORD_OFFSET                            1
#define SBPM_MULTI_GET_NEXT_REPLY_NXT_BN_0_F_OFFSET_MOD16                         1
#define SBPM_MULTI_GET_NEXT_REPLY_VLD0_F_OFFSET                                   0
#define SBPM_MULTI_GET_NEXT_REPLY_VLD0_F_WIDTH                                    1
#define SBPM_MULTI_GET_NEXT_REPLY_VLD0_OFFSET                                     7
#define SBPM_MULTI_GET_NEXT_REPLY_VLD0_WORD_OFFSET                                1
#define SBPM_MULTI_GET_NEXT_REPLY_VLD0_F_OFFSET_MOD8                              0
#define SBPM_MULTI_GET_NEXT_REPLY_VLD0_F_OFFSET_MOD16                             0
/* <<<RDD_SBPM_MULTI_GET_NEXT_REPLY */


/* >>>RDD_BB_MSG_DEST */
#define BB_MSG_DEST_CHANNEL_NUMBER_F_OFFSET                         9
#define BB_MSG_DEST_CHANNEL_NUMBER_F_WIDTH                          7
#define BB_MSG_DEST_CHANNEL_NUMBER_OFFSET                           2
#define BB_MSG_DEST_CHANNEL_NUMBER_WORD_OFFSET                      0
#define BB_MSG_DEST_CHANNEL_NUMBER_F_OFFSET_MOD8                    1
#define BB_MSG_DEST_CHANNEL_NUMBER_F_OFFSET_MOD16                   9
#define BB_MSG_DEST_BB_ID_F_OFFSET                                  0
#define BB_MSG_DEST_BB_ID_F_WIDTH                                   9
#define BB_MSG_DEST_BB_ID_OFFSET                                    2
#define BB_MSG_DEST_BB_ID_WORD_OFFSET                               0
#define BB_MSG_DEST_BB_ID_F_OFFSET_MOD16                            0
/* <<<RDD_BB_MSG_DEST */


/* >>>RDD_DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST */
#define DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_SERIAL_NUMBER_F_OFFSET                          9
#define DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_SERIAL_NUMBER_F_WIDTH                           11
#define DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_SERIAL_NUMBER_OFFSET                            0
#define DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_SERIAL_NUMBER_WORD_OFFSET                       0
#define DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_SERIAL_NUMBER_F_OFFSET_MOD16                    9
#define DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_BB_ID_F_OFFSET                                  0
#define DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_BB_ID_F_WIDTH                                   9
#define DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_BB_ID_OFFSET                                    2
#define DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_BB_ID_WORD_OFFSET                               0
#define DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST_BB_ID_F_OFFSET_MOD16                            0
/* <<<RDD_DISPATCHER_SEND_PD_TO_REORDER_BB_MSG_DEST */


/* >>>RDD_FPM_BBMSG_ALLOC */
#define FPM_BBMSG_ALLOC_TASK_ID_F_OFFSET                                24
#define FPM_BBMSG_ALLOC_TASK_ID_F_WIDTH                                 4
#define FPM_BBMSG_ALLOC_TASK_ID_OFFSET                                  0
#define FPM_BBMSG_ALLOC_TASK_ID_WORD_OFFSET                             0
#define FPM_BBMSG_ALLOC_TASK_ID_F_OFFSET_MOD8                           0
#define FPM_BBMSG_ALLOC_TASK_ID_F_OFFSET_MOD16                          8
#define FPM_BBMSG_ALLOC_FPMINI_EN_F_OFFSET                              0
#define FPM_BBMSG_ALLOC_FPMINI_EN_F_WIDTH                               1
#define FPM_BBMSG_ALLOC_FPMINI_EN_OFFSET                                3
#define FPM_BBMSG_ALLOC_FPMINI_EN_WORD_OFFSET                           0
#define FPM_BBMSG_ALLOC_FPMINI_EN_F_OFFSET_MOD8                         0
#define FPM_BBMSG_ALLOC_FPMINI_EN_F_OFFSET_MOD16                        0
#define FPM_BBMSG_ALLOC_BURST_SIZE_F_OFFSET                             21
#define FPM_BBMSG_ALLOC_BURST_SIZE_F_WIDTH                              4
#define FPM_BBMSG_ALLOC_BURST_SIZE_OFFSET                               4
#define FPM_BBMSG_ALLOC_BURST_SIZE_WORD_OFFSET                          1
#define FPM_BBMSG_ALLOC_BURST_SIZE_F_OFFSET_MOD8                        5
#define FPM_BBMSG_ALLOC_BURST_SIZE_F_OFFSET_MOD16                       5
#define FPM_BBMSG_ALLOC_POOL_NUM_F_OFFSET                               19
#define FPM_BBMSG_ALLOC_POOL_NUM_F_WIDTH                                2
#define FPM_BBMSG_ALLOC_POOL_NUM_OFFSET                                 5
#define FPM_BBMSG_ALLOC_POOL_NUM_WORD_OFFSET                            1
#define FPM_BBMSG_ALLOC_POOL_NUM_F_OFFSET_MOD8                          3
#define FPM_BBMSG_ALLOC_POOL_NUM_F_OFFSET_MOD16                         3
#define FPM_BBMSG_ALLOC_WAKEUP_F_OFFSET                                 16
#define FPM_BBMSG_ALLOC_WAKEUP_F_WIDTH                                  1
#define FPM_BBMSG_ALLOC_WAKEUP_OFFSET                                   5
#define FPM_BBMSG_ALLOC_WAKEUP_WORD_OFFSET                              1
#define FPM_BBMSG_ALLOC_WAKEUP_F_OFFSET_MOD8                            0
#define FPM_BBMSG_ALLOC_WAKEUP_F_OFFSET_MOD16                           0
#define FPM_BBMSG_ALLOC_REPLY_ADDR_F_OFFSET                             0
#define FPM_BBMSG_ALLOC_REPLY_ADDR_F_WIDTH                              12
#define FPM_BBMSG_ALLOC_REPLY_ADDR_OFFSET                               6
#define FPM_BBMSG_ALLOC_REPLY_ADDR_WORD_OFFSET                          1
#define FPM_BBMSG_ALLOC_REPLY_ADDR_F_OFFSET_MOD16                       0
/* <<<RDD_FPM_BBMSG_ALLOC */


/* >>>RDD_FPM_BBMSG_MCAST */
#define FPM_BBMSG_MCAST_TASK_ID_F_OFFSET                                24
#define FPM_BBMSG_MCAST_TASK_ID_F_WIDTH                                 4
#define FPM_BBMSG_MCAST_TASK_ID_OFFSET                                  0
#define FPM_BBMSG_MCAST_TASK_ID_WORD_OFFSET                             0
#define FPM_BBMSG_MCAST_TASK_ID_F_OFFSET_MOD8                           0
#define FPM_BBMSG_MCAST_TASK_ID_F_OFFSET_MOD16                          8
#define FPM_BBMSG_MCAST_FPMINI_TOKEN_F_OFFSET                           2
#define FPM_BBMSG_MCAST_FPMINI_TOKEN_F_WIDTH                            14
#define FPM_BBMSG_MCAST_FPMINI_TOKEN_OFFSET                             2
#define FPM_BBMSG_MCAST_FPMINI_TOKEN_WORD_OFFSET                        0
#define FPM_BBMSG_MCAST_FPMINI_TOKEN_F_OFFSET_MOD16                     2
#define FPM_BBMSG_MCAST_FPMINI_ENABLE_F_OFFSET                          0
#define FPM_BBMSG_MCAST_FPMINI_ENABLE_F_WIDTH                           1
#define FPM_BBMSG_MCAST_FPMINI_ENABLE_OFFSET                            3
#define FPM_BBMSG_MCAST_FPMINI_ENABLE_WORD_OFFSET                       0
#define FPM_BBMSG_MCAST_FPMINI_ENABLE_F_OFFSET_MOD8                     0
#define FPM_BBMSG_MCAST_FPMINI_ENABLE_F_OFFSET_MOD16                    0
#define FPM_BBMSG_MCAST_DECREMENT_CTR_F_OFFSET                          31
#define FPM_BBMSG_MCAST_DECREMENT_CTR_F_WIDTH                           1
#define FPM_BBMSG_MCAST_DECREMENT_CTR_OFFSET                            4
#define FPM_BBMSG_MCAST_DECREMENT_CTR_WORD_OFFSET                       1
#define FPM_BBMSG_MCAST_DECREMENT_CTR_F_OFFSET_MOD8                     7
#define FPM_BBMSG_MCAST_DECREMENT_CTR_F_OFFSET_MOD16                    15
#define FPM_BBMSG_MCAST_UPDATE_TYPE_F_OFFSET                            30
#define FPM_BBMSG_MCAST_UPDATE_TYPE_F_WIDTH                             1
#define FPM_BBMSG_MCAST_UPDATE_TYPE_OFFSET                              4
#define FPM_BBMSG_MCAST_UPDATE_TYPE_WORD_OFFSET                         1
#define FPM_BBMSG_MCAST_UPDATE_TYPE_F_OFFSET_MOD8                       6
#define FPM_BBMSG_MCAST_UPDATE_TYPE_F_OFFSET_MOD16                      14
#define FPM_BBMSG_MCAST_MCAST_VALUE_F_OFFSET                            22
#define FPM_BBMSG_MCAST_MCAST_VALUE_F_WIDTH                             7
#define FPM_BBMSG_MCAST_MCAST_VALUE_OFFSET                              4
#define FPM_BBMSG_MCAST_MCAST_VALUE_WORD_OFFSET                         1
#define FPM_BBMSG_MCAST_MCAST_VALUE_F_OFFSET_MOD8                       6
#define FPM_BBMSG_MCAST_MCAST_VALUE_F_OFFSET_MOD16                      6
#define FPM_BBMSG_MCAST_POOL_NUM_F_OFFSET                               19
#define FPM_BBMSG_MCAST_POOL_NUM_F_WIDTH                                2
#define FPM_BBMSG_MCAST_POOL_NUM_OFFSET                                 5
#define FPM_BBMSG_MCAST_POOL_NUM_WORD_OFFSET                            1
#define FPM_BBMSG_MCAST_POOL_NUM_F_OFFSET_MOD8                          3
#define FPM_BBMSG_MCAST_POOL_NUM_F_OFFSET_MOD16                         3
#define FPM_BBMSG_MCAST_BUFFER_NUM_F_OFFSET                             0
#define FPM_BBMSG_MCAST_BUFFER_NUM_F_WIDTH                              19
#define FPM_BBMSG_MCAST_BUFFER_NUM_OFFSET                               4
#define FPM_BBMSG_MCAST_BUFFER_NUM_WORD_OFFSET                          1
/* <<<RDD_FPM_BBMSG_MCAST */


/* >>>RDD_FPM_BBMSG_FREE */
#define FPM_BBMSG_FREE_TASK_NUM_F_OFFSET                               24
#define FPM_BBMSG_FREE_TASK_NUM_F_WIDTH                                4
#define FPM_BBMSG_FREE_TASK_NUM_OFFSET                                 0
#define FPM_BBMSG_FREE_TASK_NUM_WORD_OFFSET                            0
#define FPM_BBMSG_FREE_TASK_NUM_F_OFFSET_MOD8                          0
#define FPM_BBMSG_FREE_TASK_NUM_F_OFFSET_MOD16                         8
#define FPM_BBMSG_FREE_FPMINI_TOKEN_ID_F_OFFSET                        2
#define FPM_BBMSG_FREE_FPMINI_TOKEN_ID_F_WIDTH                         14
#define FPM_BBMSG_FREE_FPMINI_TOKEN_ID_OFFSET                          2
#define FPM_BBMSG_FREE_FPMINI_TOKEN_ID_WORD_OFFSET                     0
#define FPM_BBMSG_FREE_FPMINI_TOKEN_ID_F_OFFSET_MOD16                  2
#define FPM_BBMSG_FREE_FPMINI_ONLY_F_OFFSET                            1
#define FPM_BBMSG_FREE_FPMINI_ONLY_F_WIDTH                             1
#define FPM_BBMSG_FREE_FPMINI_ONLY_OFFSET                              3
#define FPM_BBMSG_FREE_FPMINI_ONLY_WORD_OFFSET                         0
#define FPM_BBMSG_FREE_FPMINI_ONLY_F_OFFSET_MOD8                       1
#define FPM_BBMSG_FREE_FPMINI_ONLY_F_OFFSET_MOD16                      1
#define FPM_BBMSG_FREE_FPMINI_EN_F_OFFSET                              0
#define FPM_BBMSG_FREE_FPMINI_EN_F_WIDTH                               1
#define FPM_BBMSG_FREE_FPMINI_EN_OFFSET                                3
#define FPM_BBMSG_FREE_FPMINI_EN_WORD_OFFSET                           0
#define FPM_BBMSG_FREE_FPMINI_EN_F_OFFSET_MOD8                         0
#define FPM_BBMSG_FREE_FPMINI_EN_F_OFFSET_MOD16                        0
#define FPM_BBMSG_FREE_WKUP_ENABLE_F_OFFSET                            21
#define FPM_BBMSG_FREE_WKUP_ENABLE_F_WIDTH                             1
#define FPM_BBMSG_FREE_WKUP_ENABLE_OFFSET                              5
#define FPM_BBMSG_FREE_WKUP_ENABLE_WORD_OFFSET                         1
#define FPM_BBMSG_FREE_WKUP_ENABLE_F_OFFSET_MOD8                       5
#define FPM_BBMSG_FREE_WKUP_ENABLE_F_OFFSET_MOD16                      5
#define FPM_BBMSG_FREE_POOL_NUM_F_OFFSET                               19
#define FPM_BBMSG_FREE_POOL_NUM_F_WIDTH                                2
#define FPM_BBMSG_FREE_POOL_NUM_OFFSET                                 5
#define FPM_BBMSG_FREE_POOL_NUM_WORD_OFFSET                            1
#define FPM_BBMSG_FREE_POOL_NUM_F_OFFSET_MOD8                          3
#define FPM_BBMSG_FREE_POOL_NUM_F_OFFSET_MOD16                         3
#define FPM_BBMSG_FREE_BUFFER_NUM_F_OFFSET                             0
#define FPM_BBMSG_FREE_BUFFER_NUM_F_WIDTH                              19
#define FPM_BBMSG_FREE_BUFFER_NUM_OFFSET                               4
#define FPM_BBMSG_FREE_BUFFER_NUM_WORD_OFFSET                          1
/* <<<RDD_FPM_BBMSG_FREE */


/* >>>RDD_FPM_BBMSG_REPLY */
#define FPM_BBMSG_REPLY_FPMINI_ABOVE_THR_F_OFFSET                       26
#define FPM_BBMSG_REPLY_FPMINI_ABOVE_THR_F_WIDTH                        1
#define FPM_BBMSG_REPLY_FPMINI_ABOVE_THR_OFFSET                         4
#define FPM_BBMSG_REPLY_FPMINI_ABOVE_THR_WORD_OFFSET                    1
#define FPM_BBMSG_REPLY_FPMINI_ABOVE_THR_F_OFFSET_MOD8                  2
#define FPM_BBMSG_REPLY_FPMINI_ABOVE_THR_F_OFFSET_MOD16                 10
#define FPM_BBMSG_REPLY_FPMINI_REPLY_F_OFFSET                           25
#define FPM_BBMSG_REPLY_FPMINI_REPLY_F_WIDTH                            1
#define FPM_BBMSG_REPLY_FPMINI_REPLY_OFFSET                             4
#define FPM_BBMSG_REPLY_FPMINI_REPLY_WORD_OFFSET                        1
#define FPM_BBMSG_REPLY_FPMINI_REPLY_F_OFFSET_MOD8                      1
#define FPM_BBMSG_REPLY_FPMINI_REPLY_F_OFFSET_MOD16                     9
#define FPM_BBMSG_REPLY_EXCLUSIVE_F_OFFSET                              24
#define FPM_BBMSG_REPLY_EXCLUSIVE_F_WIDTH                               1
#define FPM_BBMSG_REPLY_EXCLUSIVE_OFFSET                                4
#define FPM_BBMSG_REPLY_EXCLUSIVE_WORD_OFFSET                           1
#define FPM_BBMSG_REPLY_EXCLUSIVE_F_OFFSET_MOD8                         0
#define FPM_BBMSG_REPLY_EXCLUSIVE_F_OFFSET_MOD16                        8
#define FPM_BBMSG_REPLY_NACK_F_OFFSET                                   23
#define FPM_BBMSG_REPLY_NACK_F_WIDTH                                    1
#define FPM_BBMSG_REPLY_NACK_OFFSET                                     5
#define FPM_BBMSG_REPLY_NACK_WORD_OFFSET                                1
#define FPM_BBMSG_REPLY_NACK_F_OFFSET_MOD8                              7
#define FPM_BBMSG_REPLY_NACK_F_OFFSET_MOD16                             7
#define FPM_BBMSG_REPLY_ACK_F_OFFSET                                    22
#define FPM_BBMSG_REPLY_ACK_F_WIDTH                                     1
#define FPM_BBMSG_REPLY_ACK_OFFSET                                      5
#define FPM_BBMSG_REPLY_ACK_WORD_OFFSET                                 1
#define FPM_BBMSG_REPLY_ACK_F_OFFSET_MOD8                               6
#define FPM_BBMSG_REPLY_ACK_F_OFFSET_MOD16                              6
#define FPM_BBMSG_REPLY_POOL_NUMBER_F_OFFSET                            20
#define FPM_BBMSG_REPLY_POOL_NUMBER_F_WIDTH                             2
#define FPM_BBMSG_REPLY_POOL_NUMBER_OFFSET                              5
#define FPM_BBMSG_REPLY_POOL_NUMBER_WORD_OFFSET                         1
#define FPM_BBMSG_REPLY_POOL_NUMBER_F_OFFSET_MOD8                       4
#define FPM_BBMSG_REPLY_POOL_NUMBER_F_OFFSET_MOD16                      4
#define FPM_BBMSG_REPLY_BUFFER_NUM_F_OFFSET                             1
#define FPM_BBMSG_REPLY_BUFFER_NUM_F_WIDTH                              19
#define FPM_BBMSG_REPLY_BUFFER_NUM_OFFSET                               4
#define FPM_BBMSG_REPLY_BUFFER_NUM_WORD_OFFSET                          1
#define FPM_BBMSG_REPLY_VALID_F_OFFSET                                  0
#define FPM_BBMSG_REPLY_VALID_F_WIDTH                                   1
#define FPM_BBMSG_REPLY_VALID_OFFSET                                    7
#define FPM_BBMSG_REPLY_VALID_WORD_OFFSET                               1
#define FPM_BBMSG_REPLY_VALID_F_OFFSET_MOD8                             0
#define FPM_BBMSG_REPLY_VALID_F_OFFSET_MOD16                            0
/* <<<RDD_FPM_BBMSG_REPLY */


/* >>>RDD_DMA_COMMAND_DATA */
#define DMA_COMMAND_DATA_PAYLOAD_OFFSET_SOP_F_OFFSET                     0
#define DMA_COMMAND_DATA_PAYLOAD_OFFSET_SOP_F_WIDTH                      32
#define DMA_COMMAND_DATA_PAYLOAD_OFFSET_SOP_OFFSET                       0
#define DMA_COMMAND_DATA_PAYLOAD_OFFSET_SOP_WORD_OFFSET                  0
/* <<<RDD_DMA_COMMAND_DATA */


/* >>>RDD_CPU_RING_DESCRIPTOR */
#define CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_F_OFFSET                          27
#define CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_F_WIDTH                           5
#define CPU_RING_DESCRIPTOR_CPU_RING_DESCRIPTOR_OFFSET                      0
#define CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_OFFSET                            0
#define CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_WORD_OFFSET                       0
#define CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_F_OFFSET_MOD8                     3
#define CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_F_OFFSET_MOD16                    11
#define CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_F_OFFSET                      16
#define CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_F_WIDTH                       11
#define CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_OFFSET                        0
#define CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_WORD_OFFSET                   0
#define CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_F_OFFSET_MOD16                0
#define CPU_RING_DESCRIPTOR_INTERRUPT_ID_F_OFFSET                           0
#define CPU_RING_DESCRIPTOR_INTERRUPT_ID_F_WIDTH                            16
#define CPU_RING_DESCRIPTOR_INTERRUPT_ID_OFFSET                             2
#define CPU_RING_DESCRIPTOR_INTERRUPT_ID_WORD_OFFSET                        0
#define CPU_RING_DESCRIPTOR_DROP_COUNTER_F_OFFSET                           16
#define CPU_RING_DESCRIPTOR_DROP_COUNTER_F_WIDTH                            16
#define CPU_RING_DESCRIPTOR_DROP_COUNTER_OFFSET                             4
#define CPU_RING_DESCRIPTOR_DROP_COUNTER_WORD_OFFSET                        1
#define CPU_RING_DESCRIPTOR_WRITE_IDX_F_OFFSET                              0
#define CPU_RING_DESCRIPTOR_WRITE_IDX_F_WIDTH                               16
#define CPU_RING_DESCRIPTOR_WRITE_IDX_OFFSET                                6
#define CPU_RING_DESCRIPTOR_WRITE_IDX_WORD_OFFSET                           1
#define CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_F_OFFSET                          0
#define CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_F_WIDTH                           32
#define CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_OFFSET                            8
#define CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_WORD_OFFSET                       2
#define CPU_RING_DESCRIPTOR_READ_IDX_F_OFFSET                               16
#define CPU_RING_DESCRIPTOR_READ_IDX_F_WIDTH                                16
#define CPU_RING_DESCRIPTOR_READ_IDX_OFFSET                                 12
#define CPU_RING_DESCRIPTOR_READ_IDX_WORD_OFFSET                            3
#define CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_F_OFFSET                         0
#define CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_F_WIDTH                          8
#define CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_OFFSET                           15
#define CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_WORD_OFFSET                      3
#define CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_F_OFFSET_MOD16                   0
/* <<<RDD_CPU_RING_DESCRIPTOR */


/* >>>RDD_PERIPHERALS_STS */
#define PERIPHERALS_STS_SCHEDULER_DEBUG_F_OFFSET                        27
#define PERIPHERALS_STS_SCHEDULER_DEBUG_F_WIDTH                         5
#define PERIPHERALS_STS_PERIPHERALS_STS_OFFSET                          0
#define PERIPHERALS_STS_SCHEDULER_DEBUG_OFFSET                          0
#define PERIPHERALS_STS_SCHEDULER_DEBUG_WORD_OFFSET                     0
#define PERIPHERALS_STS_SCHEDULER_DEBUG_F_OFFSET_MOD8                   3
#define PERIPHERALS_STS_SCHEDULER_DEBUG_F_OFFSET_MOD16                  11
#define PERIPHERALS_STS_NEXT_THREAD_IS_READY_F_OFFSET                   26
#define PERIPHERALS_STS_NEXT_THREAD_IS_READY_F_WIDTH                    1
#define PERIPHERALS_STS_NEXT_THREAD_IS_READY_OFFSET                     0
#define PERIPHERALS_STS_NEXT_THREAD_IS_READY_WORD_OFFSET                0
#define PERIPHERALS_STS_NEXT_THREAD_IS_READY_F_OFFSET_MOD8              2
#define PERIPHERALS_STS_NEXT_THREAD_IS_READY_F_OFFSET_MOD16             10
#define PERIPHERALS_STS_NEXT_THREAD_NUMBER_F_OFFSET                     21
#define PERIPHERALS_STS_NEXT_THREAD_NUMBER_F_WIDTH                      5
#define PERIPHERALS_STS_NEXT_THREAD_NUMBER_OFFSET                       0
#define PERIPHERALS_STS_NEXT_THREAD_NUMBER_WORD_OFFSET                  0
#define PERIPHERALS_STS_NEXT_THREAD_NUMBER_F_OFFSET_MOD8                5
#define PERIPHERALS_STS_NEXT_THREAD_NUMBER_F_OFFSET_MOD16               5
#define PERIPHERALS_STS_CURRENT_THREAD_NUMBER_F_OFFSET                  16
#define PERIPHERALS_STS_CURRENT_THREAD_NUMBER_F_WIDTH                   5
#define PERIPHERALS_STS_CURRENT_THREAD_NUMBER_OFFSET                    1
#define PERIPHERALS_STS_CURRENT_THREAD_NUMBER_WORD_OFFSET               0
#define PERIPHERALS_STS_CURRENT_THREAD_NUMBER_F_OFFSET_MOD8             0
#define PERIPHERALS_STS_CURRENT_THREAD_NUMBER_F_OFFSET_MOD16            0
#define PERIPHERALS_STS_TIMER_1_STATUS_F_OFFSET                         12
#define PERIPHERALS_STS_TIMER_1_STATUS_F_WIDTH                          1
#define PERIPHERALS_STS_TIMER_1_STATUS_OFFSET                           2
#define PERIPHERALS_STS_TIMER_1_STATUS_WORD_OFFSET                      0
#define PERIPHERALS_STS_TIMER_1_STATUS_F_OFFSET_MOD8                    4
#define PERIPHERALS_STS_TIMER_1_STATUS_F_OFFSET_MOD16                   12
#define PERIPHERALS_STS_TIMER_0_STATUS_F_OFFSET                         11
#define PERIPHERALS_STS_TIMER_0_STATUS_F_WIDTH                          1
#define PERIPHERALS_STS_TIMER_0_STATUS_OFFSET                           2
#define PERIPHERALS_STS_TIMER_0_STATUS_WORD_OFFSET                      0
#define PERIPHERALS_STS_TIMER_0_STATUS_F_OFFSET_MOD8                    3
#define PERIPHERALS_STS_TIMER_0_STATUS_F_OFFSET_MOD16                   11
#define PERIPHERALS_STS_RAM_READ_COMMAND_FIFO_FULL_F_OFFSET             8
#define PERIPHERALS_STS_RAM_READ_COMMAND_FIFO_FULL_F_WIDTH              1
#define PERIPHERALS_STS_RAM_READ_COMMAND_FIFO_FULL_OFFSET               2
#define PERIPHERALS_STS_RAM_READ_COMMAND_FIFO_FULL_WORD_OFFSET          0
#define PERIPHERALS_STS_RAM_READ_COMMAND_FIFO_FULL_F_OFFSET_MOD8        0
#define PERIPHERALS_STS_RAM_READ_COMMAND_FIFO_FULL_F_OFFSET_MOD16       8
#define PERIPHERALS_STS_CORE_ID_F_OFFSET                                4
#define PERIPHERALS_STS_CORE_ID_F_WIDTH                                 4
#define PERIPHERALS_STS_CORE_ID_OFFSET                                  3
#define PERIPHERALS_STS_CORE_ID_WORD_OFFSET                             0
#define PERIPHERALS_STS_CORE_ID_F_OFFSET_MOD8                           4
#define PERIPHERALS_STS_CORE_ID_F_OFFSET_MOD16                          4
#define PERIPHERALS_STS_BB_MESSAGE_PENDING_F_OFFSET                     3
#define PERIPHERALS_STS_BB_MESSAGE_PENDING_F_WIDTH                      1
#define PERIPHERALS_STS_BB_MESSAGE_PENDING_OFFSET                       3
#define PERIPHERALS_STS_BB_MESSAGE_PENDING_WORD_OFFSET                  0
#define PERIPHERALS_STS_BB_MESSAGE_PENDING_F_OFFSET_MOD8                3
#define PERIPHERALS_STS_BB_MESSAGE_PENDING_F_OFFSET_MOD16               3
#define PERIPHERALS_STS_BBTX_COMMAND_FIFO_IS_EMPTY_F_OFFSET             2
#define PERIPHERALS_STS_BBTX_COMMAND_FIFO_IS_EMPTY_F_WIDTH              1
#define PERIPHERALS_STS_BBTX_COMMAND_FIFO_IS_EMPTY_OFFSET               3
#define PERIPHERALS_STS_BBTX_COMMAND_FIFO_IS_EMPTY_WORD_OFFSET          0
#define PERIPHERALS_STS_BBTX_COMMAND_FIFO_IS_EMPTY_F_OFFSET_MOD8        2
#define PERIPHERALS_STS_BBTX_COMMAND_FIFO_IS_EMPTY_F_OFFSET_MOD16       2
#define PERIPHERALS_STS_BBTX_COMMAND_FIFO_FULL_F_OFFSET                 1
#define PERIPHERALS_STS_BBTX_COMMAND_FIFO_FULL_F_WIDTH                  1
#define PERIPHERALS_STS_BBTX_COMMAND_FIFO_FULL_OFFSET                   3
#define PERIPHERALS_STS_BBTX_COMMAND_FIFO_FULL_WORD_OFFSET              0
#define PERIPHERALS_STS_BBTX_COMMAND_FIFO_FULL_F_OFFSET_MOD8            1
#define PERIPHERALS_STS_BBTX_COMMAND_FIFO_FULL_F_OFFSET_MOD16           1
#define PERIPHERALS_STS_DMA_COMMAND_FIFO_FULL_F_OFFSET                  0
#define PERIPHERALS_STS_DMA_COMMAND_FIFO_FULL_F_WIDTH                   1
#define PERIPHERALS_STS_DMA_COMMAND_FIFO_FULL_OFFSET                    3
#define PERIPHERALS_STS_DMA_COMMAND_FIFO_FULL_WORD_OFFSET               0
#define PERIPHERALS_STS_DMA_COMMAND_FIFO_FULL_F_OFFSET_MOD8             0
#define PERIPHERALS_STS_DMA_COMMAND_FIFO_FULL_F_OFFSET_MOD16            0
/* <<<RDD_PERIPHERALS_STS */


/* >>>RDD_CPU_RX_DESCRIPTOR */
#define CPU_RX_DESCRIPTOR_CPU_RX_DATA_PTR0_UNION_F_OFFSET                 0
#define CPU_RX_DESCRIPTOR_CPU_RX_DATA_PTR0_UNION_F_WIDTH                  32
#define CPU_RX_DESCRIPTOR_CPU_RX_DATA_PTR0_UNION_OFFSET                   0
#define CPU_RX_DESCRIPTOR_CPU_RX_DATA_PTR0_UNION_WORD_OFFSET              0
#define CPU_RX_DESCRIPTOR_HOST_BUFFER_DATA_PTR_HI_F_OFFSET                24
#define CPU_RX_DESCRIPTOR_HOST_BUFFER_DATA_PTR_HI_F_WIDTH                 8
#define CPU_RX_DESCRIPTOR_HOST_BUFFER_DATA_PTR_HI_OFFSET                  4
#define CPU_RX_DESCRIPTOR_HOST_BUFFER_DATA_PTR_HI_WORD_OFFSET             1
#define CPU_RX_DESCRIPTOR_HOST_BUFFER_DATA_PTR_HI_F_OFFSET_MOD16          8
#define CPU_RX_DESCRIPTOR_ABS_F_OFFSET                                    16
#define CPU_RX_DESCRIPTOR_ABS_F_WIDTH                                     1
#define CPU_RX_DESCRIPTOR_ABS_OFFSET                                      5
#define CPU_RX_DESCRIPTOR_ABS_WORD_OFFSET                                 1
#define CPU_RX_DESCRIPTOR_ABS_F_OFFSET_MOD8                               0
#define CPU_RX_DESCRIPTOR_ABS_F_OFFSET_MOD16                              0
#define CPU_RX_DESCRIPTOR_PLEN_F_OFFSET                                   2
#define CPU_RX_DESCRIPTOR_PLEN_F_WIDTH                                    14
#define CPU_RX_DESCRIPTOR_PLEN_OFFSET                                     6
#define CPU_RX_DESCRIPTOR_PLEN_WORD_OFFSET                                1
#define CPU_RX_DESCRIPTOR_PLEN_F_OFFSET_MOD16                             2
#define CPU_RX_DESCRIPTOR_IS_CHKSUM_VERIFIED_F_OFFSET                     1
#define CPU_RX_DESCRIPTOR_IS_CHKSUM_VERIFIED_F_WIDTH                      1
#define CPU_RX_DESCRIPTOR_IS_CHKSUM_VERIFIED_OFFSET                       7
#define CPU_RX_DESCRIPTOR_IS_CHKSUM_VERIFIED_WORD_OFFSET                  1
#define CPU_RX_DESCRIPTOR_IS_CHKSUM_VERIFIED_F_OFFSET_MOD8                1
#define CPU_RX_DESCRIPTOR_IS_CHKSUM_VERIFIED_F_OFFSET_MOD16               1
#define CPU_RX_DESCRIPTOR_IS_SRC_LAN_F_OFFSET                             31
#define CPU_RX_DESCRIPTOR_IS_SRC_LAN_F_WIDTH                              1
#define CPU_RX_DESCRIPTOR_IS_SRC_LAN_OFFSET                               8
#define CPU_RX_DESCRIPTOR_IS_SRC_LAN_WORD_OFFSET                          2
#define CPU_RX_DESCRIPTOR_IS_SRC_LAN_F_OFFSET_MOD8                        7
#define CPU_RX_DESCRIPTOR_IS_SRC_LAN_F_OFFSET_MOD16                       15
#define CPU_RX_DESCRIPTOR_COLOR_F_OFFSET                                  30
#define CPU_RX_DESCRIPTOR_COLOR_F_WIDTH                                   1
#define CPU_RX_DESCRIPTOR_COLOR_OFFSET                                    8
#define CPU_RX_DESCRIPTOR_COLOR_WORD_OFFSET                               2
#define CPU_RX_DESCRIPTOR_COLOR_F_OFFSET_MOD8                             6
#define CPU_RX_DESCRIPTOR_COLOR_F_OFFSET_MOD16                            14
#define CPU_RX_DESCRIPTOR_VPORT_F_OFFSET                                  25
#define CPU_RX_DESCRIPTOR_VPORT_F_WIDTH                                   5
#define CPU_RX_DESCRIPTOR_VPORT_OFFSET                                    8
#define CPU_RX_DESCRIPTOR_VPORT_WORD_OFFSET                               2
#define CPU_RX_DESCRIPTOR_VPORT_F_OFFSET_MOD8                             1
#define CPU_RX_DESCRIPTOR_VPORT_F_OFFSET_MOD16                            9
#define CPU_RX_DESCRIPTOR_CPU_RX_SRC_UNION_F_OFFSET                       13
#define CPU_RX_DESCRIPTOR_CPU_RX_SRC_UNION_F_WIDTH                        12
#define CPU_RX_DESCRIPTOR_CPU_RX_SRC_UNION_OFFSET                         8
#define CPU_RX_DESCRIPTOR_CPU_RX_SRC_UNION_WORD_OFFSET                    2
#define CPU_RX_DESCRIPTOR_CPU_RX_SRC_UNION_F_OFFSET_MOD16                 13
#define CPU_RX_DESCRIPTOR_DATA_OFFSET_F_OFFSET                            6
#define CPU_RX_DESCRIPTOR_DATA_OFFSET_F_WIDTH                             7
#define CPU_RX_DESCRIPTOR_DATA_OFFSET_OFFSET                              10
#define CPU_RX_DESCRIPTOR_DATA_OFFSET_WORD_OFFSET                         2
#define CPU_RX_DESCRIPTOR_DATA_OFFSET_F_OFFSET_MOD8                       6
#define CPU_RX_DESCRIPTOR_DATA_OFFSET_F_OFFSET_MOD16                      6
#define CPU_RX_DESCRIPTOR_REASON_F_OFFSET                                 0
#define CPU_RX_DESCRIPTOR_REASON_F_WIDTH                                  6
#define CPU_RX_DESCRIPTOR_REASON_OFFSET                                   11
#define CPU_RX_DESCRIPTOR_REASON_WORD_OFFSET                              2
#define CPU_RX_DESCRIPTOR_REASON_F_OFFSET_MOD8                            0
#define CPU_RX_DESCRIPTOR_REASON_F_OFFSET_MOD16                           0
#define CPU_RX_DESCRIPTOR_IS_EXCEPTION_F_OFFSET                           31
#define CPU_RX_DESCRIPTOR_IS_EXCEPTION_F_WIDTH                            1
#define CPU_RX_DESCRIPTOR_IS_EXCEPTION_OFFSET                             12
#define CPU_RX_DESCRIPTOR_IS_EXCEPTION_WORD_OFFSET                        3
#define CPU_RX_DESCRIPTOR_IS_EXCEPTION_F_OFFSET_MOD8                      7
#define CPU_RX_DESCRIPTOR_IS_EXCEPTION_F_OFFSET_MOD16                     15
#define CPU_RX_DESCRIPTOR_IS_RX_OFFLOAD_F_OFFSET                          30
#define CPU_RX_DESCRIPTOR_IS_RX_OFFLOAD_F_WIDTH                           1
#define CPU_RX_DESCRIPTOR_IS_RX_OFFLOAD_OFFSET                            12
#define CPU_RX_DESCRIPTOR_IS_RX_OFFLOAD_WORD_OFFSET                       3
#define CPU_RX_DESCRIPTOR_IS_RX_OFFLOAD_F_OFFSET_MOD8                     6
#define CPU_RX_DESCRIPTOR_IS_RX_OFFLOAD_F_OFFSET_MOD16                    14
#define CPU_RX_DESCRIPTOR_IS_UCAST_F_OFFSET                               29
#define CPU_RX_DESCRIPTOR_IS_UCAST_F_WIDTH                                1
#define CPU_RX_DESCRIPTOR_IS_UCAST_OFFSET                                 12
#define CPU_RX_DESCRIPTOR_IS_UCAST_WORD_OFFSET                            3
#define CPU_RX_DESCRIPTOR_IS_UCAST_F_OFFSET_MOD8                          5
#define CPU_RX_DESCRIPTOR_IS_UCAST_F_OFFSET_MOD16                         13
#define CPU_RX_DESCRIPTOR_MCAST_TX_PRIO_UNION_F_OFFSET                    16
#define CPU_RX_DESCRIPTOR_MCAST_TX_PRIO_UNION_F_WIDTH                     13
#define CPU_RX_DESCRIPTOR_MCAST_TX_PRIO_UNION_OFFSET                      12
#define CPU_RX_DESCRIPTOR_MCAST_TX_PRIO_UNION_WORD_OFFSET                 3
#define CPU_RX_DESCRIPTOR_MCAST_TX_PRIO_UNION_F_OFFSET_MOD16              0
#define CPU_RX_DESCRIPTOR_WL_METADATA_F_OFFSET                            30
#define CPU_RX_DESCRIPTOR_WL_METADATA_F_WIDTH                             18
#define CPU_RX_DESCRIPTOR_WL_METADATA_OFFSET                              12
#define CPU_RX_DESCRIPTOR_WL_METADATA_WORD_OFFSET                         3
/* <<<RDD_CPU_RX_DESCRIPTOR */

#endif /* _RDD_DATA_STRUCTURES_AUTO_H_ */
