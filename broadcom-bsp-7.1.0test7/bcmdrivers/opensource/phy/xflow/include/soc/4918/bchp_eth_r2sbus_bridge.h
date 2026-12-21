/******************************************************************************
 * Copyright (C) 2025 Broadcom. The term "Broadcom" refers to Broadcom Inc. and/or its subsidiaries.
 *
 * <:label-BRCM:2025:DUAL/GPL:standard
 * 
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 * 
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 * 
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 * 
 * :>
 *
 * Manually modified based from 68375
 *
 *******************************************************************************/

#ifndef BCHP_ETH_R2SBUS_BRIDGE_H__
#define BCHP_ETH_R2SBUS_BRIDGE_H__

/***************************************************************************
 *ETH_R2SBUS_BRIDGE
 ***************************************************************************/
#define BCHP_ETH_R2SBUS_BRIDGE_SBUS_ID           0x83409000 /* [RW][32] SBUS ID Register */
#define BCHP_ETH_R2SBUS_BRIDGE_TIMEOUT           0x83409004 /* [RW][32] Timeout Register */
#define BCHP_ETH_R2SBUS_BRIDGE_TIMEOUT_STATUS    0x83409008 /* [RO][32] Timeout Status Register */
#define BCHP_ETH_R2SBUS_BRIDGE_DIRECT_WRITE_DATA_HIGH 0x83409010 /* [RW][32] Direct Write Access MSB Register */
#define BCHP_ETH_R2SBUS_BRIDGE_DIRECT_READ_DATA_HIGH 0x83409014 /* [RO][32] Direct Read Access MSB Register */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND 0x83409018 /* [RW][32] Indirect Bank0 Command Register */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND 0x8340901c /* [RW][32] Indirect Bank1 Command Register */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA0 0x83409020 /* [RW][32] Indirect Bank0 Write Data Register 0 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA1 0x83409024 /* [RW][32] Indirect Bank0 Write Data Register 1 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA2 0x83409028 /* [RW][32] Indirect Bank0 Write Data Register 2 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA3 0x8340902c /* [RW][32] Indirect Bank0 Write Data Register 3 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA4 0x83409030 /* [RW][32] Indirect Bank0 Write Data Register 4 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA5 0x83409034 /* [RW][32] Indirect Bank0 Write Data Register 5 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA6 0x83409038 /* [RW][32] Indirect Bank0 Write Data Register 6 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA7 0x8340903c /* [RW][32] Indirect Bank0 Write Data Register 7 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA8 0x83409040 /* [RW][32] Indirect Bank0 Write Data Register 8 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA9 0x83409044 /* [RW][32] Indirect Bank0 Write Data Register 9 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA10 0x83409048 /* [RW][32] Indirect Bank0 Write Data Register 10 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA11 0x8340904c /* [RW][32] Indirect Bank0 Write Data Register 11 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA12 0x83409050 /* [RW][32] Indirect Bank0 Write Data Register 12 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA13 0x83409054 /* [RW][32] Indirect Bank0 Write Data Register 13 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA14 0x83409058 /* [RW][32] Indirect Bank0 Write Data Register 14 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA15 0x8340905c /* [RW][32] Indirect Bank0 Write Data Register 15 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA16 0x83409060 /* [RW][32] Indirect Bank0 Write Data Register 16 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA17 0x83409064 /* [RW][32] Indirect Bank0 Write Data Register 17 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA0 0x83409070 /* [RO][32] Indirect Bank0 Read Data Register 0 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA1 0x83409074 /* [RO][32] Indirect Bank0 Read Data Register 1 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA2 0x83409078 /* [RO][32] Indirect Bank0 Read Data Register 2 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA3 0x8340907c /* [RO][32] Indirect Bank0 Read Data Register 3 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA4 0x83409080 /* [RO][32] Indirect Bank0 Read Data Register 4 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA5 0x83409084 /* [RO][32] Indirect Bank0 Read Data Register 5 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA6 0x83409088 /* [RO][32] Indirect Bank0 Read Data Register 6 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA7 0x8340908c /* [RO][32] Indirect Bank0 Read Data Register 7 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA8 0x83409090 /* [RO][32] Indirect Bank0 Read Data Register 8 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA9 0x83409094 /* [RO][32] Indirect Bank0 Read Data Register 9 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA10 0x83409098 /* [RO][32] Indirect Bank0 Read Data Register 10 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA11 0x8340909c /* [RO][32] Indirect Bank0 Read Data Register 11 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA12 0x834090a0 /* [RO][32] Indirect Bank0 Read Data Register 12 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA13 0x834090a4 /* [RO][32] Indirect Bank0 Read Data Register 13 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA14 0x834090a8 /* [RO][32] Indirect Bank0 Read Data Register 14 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA15 0x834090ac /* [RO][32] Indirect Bank0 Read Data Register 15 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA16 0x834090b0 /* [RO][32] Indirect Bank0 Read Data Register 16 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA17 0x834090b4 /* [RO][32] Indirect Bank0 Read Data Register 17 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA0 0x834090c0 /* [RW][32] Indirect Bank1 Write Data Register 0 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA1 0x834090c4 /* [RW][32] Indirect Bank1 Write Data Register 1 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA2 0x834090c8 /* [RW][32] Indirect Bank1 Write Data Register 2 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA3 0x834090cc /* [RW][32] Indirect Bank1 Write Data Register 3 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA4 0x834090d0 /* [RW][32] Indirect Bank1 Write Data Register 4 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA5 0x834090d4 /* [RW][32] Indirect Bank1 Write Data Register 5 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA6 0x834090d8 /* [RW][32] Indirect Bank1 Write Data Register 6 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA7 0x834090dc /* [RW][32] Indirect Bank1 Write Data Register 7 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA8 0x834090e0 /* [RW][32] Indirect Bank1 Write Data Register 8 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA9 0x834090e4 /* [RW][32] Indirect Bank1 Write Data Register 9 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA10 0x834090e8 /* [RW][32] Indirect Bank1 Write Data Register 10 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA11 0x834090ec /* [RW][32] Indirect Bank1 Write Data Register 11 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA12 0x834090f0 /* [RW][32] Indirect Bank1 Write Data Register 12 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA13 0x834090f4 /* [RW][32] Indirect Bank1 Write Data Register 13 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA14 0x834090f8 /* [RW][32] Indirect Bank1 Write Data Register 14 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA15 0x834090fc /* [RW][32] Indirect Bank1 Write Data Register 15 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA16 0x83409100 /* [RW][32] Indirect Bank1 Write Data Register 16 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA17 0x83409104 /* [RW][32] Indirect Bank1 Write Data Register 17 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA0 0x83409110 /* [RO][32] Indirect Bank1 Read Data Register 0 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA1 0x83409114 /* [RO][32] Indirect Bank1 Read Data Register 1 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA2 0x83409118 /* [RO][32] Indirect Bank1 Read Data Register 2 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA3 0x8340911c /* [RO][32] Indirect Bank1 Read Data Register 3 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA4 0x83409120 /* [RO][32] Indirect Bank1 Read Data Register 4 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA5 0x83409124 /* [RO][32] Indirect Bank1 Read Data Register 5 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA6 0x83409128 /* [RO][32] Indirect Bank1 Read Data Register 6 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA7 0x8340912c /* [RO][32] Indirect Bank1 Read Data Register 7 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA8 0x83409130 /* [RO][32] Indirect Bank1 Read Data Register 8 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA9 0x83409134 /* [RO][32] Indirect Bank1 Read Data Register 9 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA10 0x83409138 /* [RO][32] Indirect Bank1 Read Data Register 10 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA11 0x8340913c /* [RO][32] Indirect Bank1 Read Data Register 11 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA12 0x83409140 /* [RO][32] Indirect Bank1 Read Data Register 12 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA13 0x83409144 /* [RO][32] Indirect Bank1 Read Data Register 13 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA14 0x83409148 /* [RO][32] Indirect Bank1 Read Data Register 14 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA15 0x8340914c /* [RO][32] Indirect Bank1 Read Data Register 15 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA16 0x83409150 /* [RO][32] Indirect Bank1 Read Data Register 16 */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA17 0x83409154 /* [RO][32] Indirect Bank1 Read Data Register 17 */

/***************************************************************************
 *SBUS_ID - SBUS ID Register
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: SBUS_ID :: reserved0 [31:16] */
#define BCHP_ETH_R2SBUS_BRIDGE_SBUS_ID_reserved0_MASK              0xffff0000u
#define BCHP_ETH_R2SBUS_BRIDGE_SBUS_ID_reserved0_SHIFT             16

/* ETH_R2SBUS_BRIDGE :: SBUS_ID :: cmic_id [15:08] */
#define BCHP_ETH_R2SBUS_BRIDGE_SBUS_ID_cmic_id_MASK                0x0000ff00u
#define BCHP_ETH_R2SBUS_BRIDGE_SBUS_ID_cmic_id_SHIFT               8
#define BCHP_ETH_R2SBUS_BRIDGE_SBUS_ID_cmic_id_DEFAULT             0x00000000

/* ETH_R2SBUS_BRIDGE :: SBUS_ID :: port_id [07:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_SBUS_ID_port_id_MASK                0x000000ffu
#define BCHP_ETH_R2SBUS_BRIDGE_SBUS_ID_port_id_SHIFT               0
#define BCHP_ETH_R2SBUS_BRIDGE_SBUS_ID_port_id_DEFAULT             0x00000000

/***************************************************************************
 *TIMEOUT - Timeout Register
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: TIMEOUT :: reserved0 [31:16] */
#define BCHP_ETH_R2SBUS_BRIDGE_TIMEOUT_reserved0_MASK              0xffff0000u
#define BCHP_ETH_R2SBUS_BRIDGE_TIMEOUT_reserved0_SHIFT             16

/* ETH_R2SBUS_BRIDGE :: TIMEOUT :: timeout_cnt [15:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_TIMEOUT_timeout_cnt_MASK            0x0000ffffu
#define BCHP_ETH_R2SBUS_BRIDGE_TIMEOUT_timeout_cnt_SHIFT           0
#define BCHP_ETH_R2SBUS_BRIDGE_TIMEOUT_timeout_cnt_DEFAULT         0x00000000

/***************************************************************************
 *TIMEOUT_STATUS - Timeout Status Register
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: TIMEOUT_STATUS :: reserved0 [31:03] */
#define BCHP_ETH_R2SBUS_BRIDGE_TIMEOUT_STATUS_reserved0_MASK       0xfffffff8u
#define BCHP_ETH_R2SBUS_BRIDGE_TIMEOUT_STATUS_reserved0_SHIFT      3

/* ETH_R2SBUS_BRIDGE :: TIMEOUT_STATUS :: status [02:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_TIMEOUT_STATUS_status_MASK          0x00000007u
#define BCHP_ETH_R2SBUS_BRIDGE_TIMEOUT_STATUS_status_SHIFT         0
#define BCHP_ETH_R2SBUS_BRIDGE_TIMEOUT_STATUS_status_DEFAULT       0x00000000

/***************************************************************************
 *DIRECT_WRITE_DATA_HIGH - Direct Write Access MSB Register
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: DIRECT_WRITE_DATA_HIGH :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_DIRECT_WRITE_DATA_HIGH_data_MASK    0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_DIRECT_WRITE_DATA_HIGH_data_SHIFT   0
#define BCHP_ETH_R2SBUS_BRIDGE_DIRECT_WRITE_DATA_HIGH_data_DEFAULT 0x00000000

/***************************************************************************
 *DIRECT_READ_DATA_HIGH - Direct Read Access MSB Register
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: DIRECT_READ_DATA_HIGH :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_DIRECT_READ_DATA_HIGH_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_DIRECT_READ_DATA_HIGH_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_DIRECT_READ_DATA_HIGH_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT0_COMMAND - Indirect Bank0 Command Register
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_COMMAND :: start_busy [31:31] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_start_busy_MASK   0x80000000u
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_start_busy_SHIFT  31
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_start_busy_DEFAULT 0x00000000

/* ETH_R2SBUS_BRIDGE :: INDIRECT0_COMMAND :: err [30:30] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_err_MASK          0x40000000u
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_err_SHIFT         30
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_err_DEFAULT       0x00000000

/* ETH_R2SBUS_BRIDGE :: INDIRECT0_COMMAND :: nack [29:29] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_nack_MASK         0x20000000u
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_nack_SHIFT        29
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_nack_DEFAULT      0x00000000

/* ETH_R2SBUS_BRIDGE :: INDIRECT0_COMMAND :: acc_type [28:28] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_acc_type_MASK     0x10000000u
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_acc_type_SHIFT    28
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_acc_type_DEFAULT  0x00000000

/* ETH_R2SBUS_BRIDGE :: INDIRECT0_COMMAND :: read [27:27] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_read_MASK         0x08000000u
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_read_SHIFT        27
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_read_DEFAULT      0x00000000

/* ETH_R2SBUS_BRIDGE :: INDIRECT0_COMMAND :: dlen [26:20] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_dlen_MASK         0x07f00000u
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_dlen_SHIFT        20
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_dlen_DEFAULT      0x00000000

/* ETH_R2SBUS_BRIDGE :: INDIRECT0_COMMAND :: mem_sel [19:17] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_mem_sel_MASK      0x000e0000u
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_mem_sel_SHIFT     17
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_mem_sel_DEFAULT   0x00000000

/* ETH_R2SBUS_BRIDGE :: INDIRECT0_COMMAND :: mem_id [16:12] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_mem_id_MASK       0x0001f000u
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_mem_id_SHIFT      12
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_mem_id_DEFAULT    0x00000000

/* ETH_R2SBUS_BRIDGE :: INDIRECT0_COMMAND :: index [11:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_index_MASK        0x00000fffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_index_SHIFT       0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_COMMAND_index_DEFAULT     0x00000000

/***************************************************************************
 *INDIRECT1_COMMAND - Indirect Bank1 Command Register
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_COMMAND :: start_busy [31:31] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_start_busy_MASK   0x80000000u
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_start_busy_SHIFT  31
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_start_busy_DEFAULT 0x00000000

/* ETH_R2SBUS_BRIDGE :: INDIRECT1_COMMAND :: err [30:30] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_err_MASK          0x40000000u
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_err_SHIFT         30
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_err_DEFAULT       0x00000000

/* ETH_R2SBUS_BRIDGE :: INDIRECT1_COMMAND :: nack [29:29] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_nack_MASK         0x20000000u
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_nack_SHIFT        29
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_nack_DEFAULT      0x00000000

/* ETH_R2SBUS_BRIDGE :: INDIRECT1_COMMAND :: acc_type [28:28] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_acc_type_MASK     0x10000000u
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_acc_type_SHIFT    28
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_acc_type_DEFAULT  0x00000000

/* ETH_R2SBUS_BRIDGE :: INDIRECT1_COMMAND :: read [27:27] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_read_MASK         0x08000000u
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_read_SHIFT        27
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_read_DEFAULT      0x00000000

/* ETH_R2SBUS_BRIDGE :: INDIRECT1_COMMAND :: dlen [26:20] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_dlen_MASK         0x07f00000u
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_dlen_SHIFT        20
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_dlen_DEFAULT      0x00000000

/* ETH_R2SBUS_BRIDGE :: INDIRECT1_COMMAND :: mem_sel [19:17] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_mem_sel_MASK      0x000e0000u
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_mem_sel_SHIFT     17
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_mem_sel_DEFAULT   0x00000000

/* ETH_R2SBUS_BRIDGE :: INDIRECT1_COMMAND :: mem_id [16:12] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_mem_id_MASK       0x0001f000u
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_mem_id_SHIFT      12
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_mem_id_DEFAULT    0x00000000

/* ETH_R2SBUS_BRIDGE :: INDIRECT1_COMMAND :: index [11:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_index_MASK        0x00000fffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_index_SHIFT       0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_COMMAND_index_DEFAULT     0x00000000

/***************************************************************************
 *INDIRECT0_WRITE_DATA0 - Indirect Bank0 Write Data Register 0
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_WRITE_DATA0 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA0_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA0_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA0_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT0_WRITE_DATA1 - Indirect Bank0 Write Data Register 1
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_WRITE_DATA1 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA1_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA1_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA1_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT0_WRITE_DATA2 - Indirect Bank0 Write Data Register 2
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_WRITE_DATA2 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA2_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA2_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA2_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT0_WRITE_DATA3 - Indirect Bank0 Write Data Register 3
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_WRITE_DATA3 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA3_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA3_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA3_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT0_WRITE_DATA4 - Indirect Bank0 Write Data Register 4
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_WRITE_DATA4 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA4_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA4_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA4_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT0_WRITE_DATA5 - Indirect Bank0 Write Data Register 5
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_WRITE_DATA5 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA5_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA5_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA5_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT0_WRITE_DATA6 - Indirect Bank0 Write Data Register 6
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_WRITE_DATA6 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA6_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA6_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA6_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT0_WRITE_DATA7 - Indirect Bank0 Write Data Register 7
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_WRITE_DATA7 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA7_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA7_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA7_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT0_WRITE_DATA8 - Indirect Bank0 Write Data Register 8
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_WRITE_DATA8 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA8_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA8_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA8_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT0_WRITE_DATA9 - Indirect Bank0 Write Data Register 9
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_WRITE_DATA9 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA9_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA9_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA9_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT0_WRITE_DATA10 - Indirect Bank0 Write Data Register 10
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_WRITE_DATA10 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA10_data_MASK    0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA10_data_SHIFT   0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA10_data_DEFAULT 0x00000000

/***************************************************************************
 *INDIRECT0_WRITE_DATA11 - Indirect Bank0 Write Data Register 11
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_WRITE_DATA11 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA11_data_MASK    0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA11_data_SHIFT   0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA11_data_DEFAULT 0x00000000

/***************************************************************************
 *INDIRECT0_WRITE_DATA12 - Indirect Bank0 Write Data Register 12
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_WRITE_DATA12 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA12_data_MASK    0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA12_data_SHIFT   0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA12_data_DEFAULT 0x00000000

/***************************************************************************
 *INDIRECT0_WRITE_DATA13 - Indirect Bank0 Write Data Register 13
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_WRITE_DATA13 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA13_data_MASK    0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA13_data_SHIFT   0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA13_data_DEFAULT 0x00000000

/***************************************************************************
 *INDIRECT0_WRITE_DATA14 - Indirect Bank0 Write Data Register 14
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_WRITE_DATA14 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA14_data_MASK    0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA14_data_SHIFT   0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA14_data_DEFAULT 0x00000000

/***************************************************************************
 *INDIRECT0_WRITE_DATA15 - Indirect Bank0 Write Data Register 15
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_WRITE_DATA15 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA15_data_MASK    0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA15_data_SHIFT   0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA15_data_DEFAULT 0x00000000

/***************************************************************************
 *INDIRECT0_WRITE_DATA16 - Indirect Bank0 Write Data Register 16
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_WRITE_DATA16 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA16_data_MASK    0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA16_data_SHIFT   0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA16_data_DEFAULT 0x00000000

/***************************************************************************
 *INDIRECT0_WRITE_DATA17 - Indirect Bank0 Write Data Register 17
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_WRITE_DATA17 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA17_data_MASK    0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA17_data_SHIFT   0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_WRITE_DATA17_data_DEFAULT 0x00000000

/***************************************************************************
 *INDIRECT0_READ_DATA0 - Indirect Bank0 Read Data Register 0
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_READ_DATA0 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA0_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA0_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA0_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT0_READ_DATA1 - Indirect Bank0 Read Data Register 1
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_READ_DATA1 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA1_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA1_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA1_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT0_READ_DATA2 - Indirect Bank0 Read Data Register 2
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_READ_DATA2 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA2_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA2_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA2_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT0_READ_DATA3 - Indirect Bank0 Read Data Register 3
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_READ_DATA3 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA3_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA3_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA3_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT0_READ_DATA4 - Indirect Bank0 Read Data Register 4
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_READ_DATA4 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA4_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA4_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA4_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT0_READ_DATA5 - Indirect Bank0 Read Data Register 5
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_READ_DATA5 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA5_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA5_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA5_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT0_READ_DATA6 - Indirect Bank0 Read Data Register 6
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_READ_DATA6 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA6_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA6_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA6_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT0_READ_DATA7 - Indirect Bank0 Read Data Register 7
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_READ_DATA7 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA7_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA7_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA7_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT0_READ_DATA8 - Indirect Bank0 Read Data Register 8
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_READ_DATA8 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA8_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA8_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA8_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT0_READ_DATA9 - Indirect Bank0 Read Data Register 9
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_READ_DATA9 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA9_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA9_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA9_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT0_READ_DATA10 - Indirect Bank0 Read Data Register 10
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_READ_DATA10 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA10_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA10_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA10_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT0_READ_DATA11 - Indirect Bank0 Read Data Register 11
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_READ_DATA11 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA11_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA11_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA11_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT0_READ_DATA12 - Indirect Bank0 Read Data Register 12
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_READ_DATA12 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA12_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA12_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA12_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT0_READ_DATA13 - Indirect Bank0 Read Data Register 13
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_READ_DATA13 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA13_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA13_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA13_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT0_READ_DATA14 - Indirect Bank0 Read Data Register 14
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_READ_DATA14 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA14_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA14_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA14_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT0_READ_DATA15 - Indirect Bank0 Read Data Register 15
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_READ_DATA15 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA15_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA15_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA15_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT0_READ_DATA16 - Indirect Bank0 Read Data Register 16
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_READ_DATA16 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA16_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA16_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA16_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT0_READ_DATA17 - Indirect Bank0 Read Data Register 17
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT0_READ_DATA17 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA17_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA17_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT0_READ_DATA17_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT1_WRITE_DATA0 - Indirect Bank1 Write Data Register 0
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_WRITE_DATA0 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA0_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA0_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA0_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT1_WRITE_DATA1 - Indirect Bank1 Write Data Register 1
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_WRITE_DATA1 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA1_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA1_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA1_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT1_WRITE_DATA2 - Indirect Bank1 Write Data Register 2
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_WRITE_DATA2 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA2_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA2_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA2_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT1_WRITE_DATA3 - Indirect Bank1 Write Data Register 3
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_WRITE_DATA3 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA3_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA3_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA3_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT1_WRITE_DATA4 - Indirect Bank1 Write Data Register 4
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_WRITE_DATA4 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA4_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA4_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA4_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT1_WRITE_DATA5 - Indirect Bank1 Write Data Register 5
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_WRITE_DATA5 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA5_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA5_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA5_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT1_WRITE_DATA6 - Indirect Bank1 Write Data Register 6
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_WRITE_DATA6 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA6_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA6_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA6_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT1_WRITE_DATA7 - Indirect Bank1 Write Data Register 7
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_WRITE_DATA7 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA7_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA7_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA7_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT1_WRITE_DATA8 - Indirect Bank1 Write Data Register 8
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_WRITE_DATA8 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA8_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA8_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA8_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT1_WRITE_DATA9 - Indirect Bank1 Write Data Register 9
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_WRITE_DATA9 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA9_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA9_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA9_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT1_WRITE_DATA10 - Indirect Bank1 Write Data Register 10
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_WRITE_DATA10 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA10_data_MASK    0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA10_data_SHIFT   0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA10_data_DEFAULT 0x00000000

/***************************************************************************
 *INDIRECT1_WRITE_DATA11 - Indirect Bank1 Write Data Register 11
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_WRITE_DATA11 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA11_data_MASK    0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA11_data_SHIFT   0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA11_data_DEFAULT 0x00000000

/***************************************************************************
 *INDIRECT1_WRITE_DATA12 - Indirect Bank1 Write Data Register 12
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_WRITE_DATA12 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA12_data_MASK    0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA12_data_SHIFT   0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA12_data_DEFAULT 0x00000000

/***************************************************************************
 *INDIRECT1_WRITE_DATA13 - Indirect Bank1 Write Data Register 13
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_WRITE_DATA13 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA13_data_MASK    0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA13_data_SHIFT   0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA13_data_DEFAULT 0x00000000

/***************************************************************************
 *INDIRECT1_WRITE_DATA14 - Indirect Bank1 Write Data Register 14
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_WRITE_DATA14 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA14_data_MASK    0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA14_data_SHIFT   0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA14_data_DEFAULT 0x00000000

/***************************************************************************
 *INDIRECT1_WRITE_DATA15 - Indirect Bank1 Write Data Register 15
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_WRITE_DATA15 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA15_data_MASK    0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA15_data_SHIFT   0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA15_data_DEFAULT 0x00000000

/***************************************************************************
 *INDIRECT1_WRITE_DATA16 - Indirect Bank1 Write Data Register 16
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_WRITE_DATA16 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA16_data_MASK    0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA16_data_SHIFT   0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA16_data_DEFAULT 0x00000000

/***************************************************************************
 *INDIRECT1_WRITE_DATA17 - Indirect Bank1 Write Data Register 17
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_WRITE_DATA17 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA17_data_MASK    0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA17_data_SHIFT   0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_WRITE_DATA17_data_DEFAULT 0x00000000

/***************************************************************************
 *INDIRECT1_READ_DATA0 - Indirect Bank1 Read Data Register 0
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_READ_DATA0 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA0_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA0_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA0_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT1_READ_DATA1 - Indirect Bank1 Read Data Register 1
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_READ_DATA1 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA1_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA1_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA1_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT1_READ_DATA2 - Indirect Bank1 Read Data Register 2
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_READ_DATA2 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA2_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA2_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA2_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT1_READ_DATA3 - Indirect Bank1 Read Data Register 3
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_READ_DATA3 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA3_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA3_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA3_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT1_READ_DATA4 - Indirect Bank1 Read Data Register 4
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_READ_DATA4 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA4_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA4_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA4_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT1_READ_DATA5 - Indirect Bank1 Read Data Register 5
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_READ_DATA5 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA5_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA5_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA5_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT1_READ_DATA6 - Indirect Bank1 Read Data Register 6
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_READ_DATA6 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA6_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA6_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA6_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT1_READ_DATA7 - Indirect Bank1 Read Data Register 7
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_READ_DATA7 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA7_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA7_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA7_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT1_READ_DATA8 - Indirect Bank1 Read Data Register 8
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_READ_DATA8 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA8_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA8_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA8_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT1_READ_DATA9 - Indirect Bank1 Read Data Register 9
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_READ_DATA9 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA9_data_MASK      0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA9_data_SHIFT     0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA9_data_DEFAULT   0x00000000

/***************************************************************************
 *INDIRECT1_READ_DATA10 - Indirect Bank1 Read Data Register 10
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_READ_DATA10 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA10_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA10_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA10_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT1_READ_DATA11 - Indirect Bank1 Read Data Register 11
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_READ_DATA11 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA11_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA11_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA11_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT1_READ_DATA12 - Indirect Bank1 Read Data Register 12
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_READ_DATA12 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA12_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA12_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA12_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT1_READ_DATA13 - Indirect Bank1 Read Data Register 13
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_READ_DATA13 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA13_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA13_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA13_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT1_READ_DATA14 - Indirect Bank1 Read Data Register 14
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_READ_DATA14 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA14_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA14_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA14_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT1_READ_DATA15 - Indirect Bank1 Read Data Register 15
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_READ_DATA15 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA15_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA15_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA15_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT1_READ_DATA16 - Indirect Bank1 Read Data Register 16
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_READ_DATA16 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA16_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA16_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA16_data_DEFAULT  0x00000000

/***************************************************************************
 *INDIRECT1_READ_DATA17 - Indirect Bank1 Read Data Register 17
 ***************************************************************************/
/* ETH_R2SBUS_BRIDGE :: INDIRECT1_READ_DATA17 :: data [31:00] */
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA17_data_MASK     0xffffffffu
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA17_data_SHIFT    0
#define BCHP_ETH_R2SBUS_BRIDGE_INDIRECT1_READ_DATA17_data_DEFAULT  0x00000000

#endif /* #ifndef BCHP_ETH_R2SBUS_BRIDGE_H__ */

/* End of File */
