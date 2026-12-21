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

#ifndef BCHP_ESEC_GENERAL_H__
#define BCHP_ESEC_GENERAL_H__

/***************************************************************************
 *ESEC_GENERAL
 ***************************************************************************/
#define BCHP_ESEC_GENERAL_ESEC_EGRESS_MTU_FOR_MGMT_PKT 0x8a2a8004 /* [RW][32] Egress MTU for all egress management packets Register */
#define BCHP_ESEC_GENERAL_ESEC_CTRL              0x8a2a800c /* [RW][32] Global egress control Register */
#define BCHP_ESEC_GENERAL_ESEC_PN_THD            0x8a2a8014 /* [RW][32] Threshold for triggering Egress Soft PN expiration event with non-XPN cipher suite Register */
#define BCHP_ESEC_GENERAL_ESEC_XPN_THD           0x8a2a8018 /* [RW][64] Threshold for triggering Egress Soft PN expiration event with XPN cipher suite Register */
#define BCHP_ESEC_GENERAL_ESEC_SVTAG_ETYPE       0x8a2a8024 /* [RW][32] The Ethertype for SVTAG (custom L2 header) Register */
#define BCHP_ESEC_GENERAL_ESEC_VXLANSEC_DEST_PORT_NO 0x8a2a802c /* [RW][32] TCP/UDP Destination Port Number for VXLANSEC Register */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_KEY_REG0 0x8a2a8030 /* [RW][64] FIPS/Override Key Register */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_KEY_REG1 0x8a2a8038 /* [RW][64] FIPS/Override Key Register */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_KEY_REG2 0x8a2a8040 /* [RW][64] FIPS/Override Key Register */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_KEY_REG3 0x8a2a8048 /* [RW][64] FIPS/Override Key Register */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_IV_REG0  0x8a2a8050 /* [RW][64] FIPS IV Register */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_IV_REG1  0x8a2a805c /* [RW][32] FIPS IV Register */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_DATA_REG0    0x8a2a8060 /* [RW][64] FIPS data Register */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_DATA_REG1    0x8a2a8068 /* [RW][64] FIPS data Register */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL  0x8a2a8074 /* [RW][32] FIPS/Override control Register */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_ENC_DATA_REG0 0x8a2a8078 /* [RO][64] FIPS encrypted data Register */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_ENC_DATA_REG1 0x8a2a8080 /* [RO][64] FIPS encrypted data Register */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_ICV_REG0     0x8a2a8088 /* [RO][64] FIPS ICV Register */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_ICV_REG1     0x8a2a8090 /* [RO][64] FIPS ICV Register */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_STATUS       0x8a2a809c /* [RW][32] FIPS status registers: This register will have status signals for the FIPS. Register */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE       0x8a2a80a4 /* [RW][32] Egress interrupt enable register for each interrupt-source and each FIFO-type Register */
#define BCHP_ESEC_GENERAL_ESEC_IDF_INTR          0x8a2a80ac /* [RO][32] Egress input-data FIFO interrupt status Register */
#define BCHP_ESEC_GENERAL_ESEC_ICF_INTR          0x8a2a80b4 /* [RO][32] Egress input-control FIFO interrupt status Register */
#define BCHP_ESEC_GENERAL_ESEC_ODF_INTR          0x8a2a80bc /* [RO][32] Egress output-data FIFO interrupt status Register */
#define BCHP_ESEC_GENERAL_ESEC_TAG_FIFO_INTR     0x8a2a80c4 /* [RO][32] Egress tag-FIFO interrupt status Register */
#define BCHP_ESEC_GENERAL_ESEC_CW_FIFO_INTR      0x8a2a80cc /* [RO][32] Egress CW FIFO interrupt status Register */
#define BCHP_ESEC_GENERAL_ESEC_SC_TABLE_ECC_STATUS 0x8a2a80d4 /* [RW][32] Egress SC table ECC status Register */
#define BCHP_ESEC_GENERAL_ESEC_SA_TABLE_ECC_STATUS 0x8a2a80dc /* [RW][32] Egress SA table ECC status Register */
#define BCHP_ESEC_GENERAL_ESEC_HASH_TABLE_ECC_STATUS 0x8a2a80e4 /* [RW][32] Egress Hash table ECC status Register */
#define BCHP_ESEC_GENERAL_ESEC_ERROR_INTR_STATUS 0x8a2a80ec /* [RW][32] Placeholder register for logging the egress pipeline error events Register */
#define BCHP_ESEC_GENERAL_ESEC_ERROR_INTR_ENABLE 0x8a2a80f4 /* [RW][32] Interrupt enable register for the egress pipeline error events Register */
#define BCHP_ESEC_GENERAL_ESEC_SPARE             0x8a2a80f8 /* [RW][64] Egress Spare Register */

#define BCHP_ESEC_GENERAL_ESEC_ETYPE_MAX_LEN     0x8a2a8104 /* [RW][32] Programmable length value for EII packets Register */
#define BCHP_ESEC_GENERAL_ESEC_TPID_0            0x8a2a8108 /* [RW][64] TPID 4 values for VLAN Register */
#define BCHP_ESEC_GENERAL_ESEC_TPID_1            0x8a2a8114 /* [RW][32] TPID 5th value for VLAN Register */
#define BCHP_ESEC_GENERAL_ESEC_MPLS_ETYPE        0x8a2a8118 /* [RW][64] MPLS Ether Type values Register */
#define BCHP_ESEC_GENERAL_ESEC_PBB_TPID          0x8a2a8124 /* [RW][32] PBB Packet TPID values Register */
#define BCHP_ESEC_GENERAL_ESEC_NIV_ETYPE         0x8a2a812c /* [RW][32] VNTAG Ether Type Register */
#define BCHP_ESEC_GENERAL_ESEC_IPV4_ETYPE        0x8a2a8134 /* [RW][32] IPV4 Ether Type Register */
#define BCHP_ESEC_GENERAL_ESEC_IPV6_ETYPE        0x8a2a813c /* [RW][32] IPV6 Ether Type Register */
#define BCHP_ESEC_GENERAL_ESEC_PTP_ETYPE         0x8a2a8144 /* [RW][32] PTP Ether Type Register */
#define BCHP_ESEC_GENERAL_ESEC_PE_ETYPE          0x8a2a814c /* [RW][32] ETAG Ether Type Register */
#define BCHP_ESEC_GENERAL_ESEC_UDP_PROTOCOL      0x8a2a8154 /* [RW][32] IP protocol value for UDP Register */
#define BCHP_ESEC_GENERAL_ESEC_TCP_PROTOCOL      0x8a2a815c /* [RW][32] IP protocol value for TCP Register */

#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_DA_0 0x8a2a8160 /* [RW][64] Configurable MAC DA-0 for checking of Rudimentary Management Packet Register */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_DA_1 0x8a2a8168 /* [RW][64] Configurable MAC DA-0 for checking of Rudimentary Management Packet Register */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_DA_2 0x8a2a8170 /* [RW][64] Configurable MAC DA-0 for checking of Rudimentary Management Packet Register */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_DA_3 0x8a2a8178 /* [RW][64] Configurable MAC DA-0 for checking of Rudimentary Management Packet Register */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_DA_4 0x8a2a8180 /* [RW][64] Configurable MAC DA-0 for checking of Rudimentary Management Packet Register */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_DA_5 0x8a2a8188 /* [RW][64] Configurable MAC DA-0 for checking of Rudimentary Management Packet Register */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_DA_6 0x8a2a8190 /* [RW][64] Configurable MAC DA-0 for checking of Rudimentary Management Packet Register */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_DA_7 0x8a2a8198 /* [RW][64] Configurable MAC DA-0 for checking of Rudimentary Management Packet Register */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_ETYPE_0 0x8a2a81a0 /* [RW][64] Configurable EtherType register 0 for checking of Rudimentary Management Packet Register */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_ETYPE_1 0x8a2a81a8 /* [RW][64] Configurable EtherType register 0 for checking of Rudimentary Management Packet Register */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_RANGE_LOW 0x8a2a81b0 /* [RW][64] Programmable DA Address Range (LOWER Limit) for checking of Rudimentary Management Packet Register */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_RANGE_HIGH 0x8a2a81b8 /* [RW][64] Programmable DA Address Range (HIGHER Limit) for checking of Rudimentary Management Packet Register */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_ETYPE_1ST 0x8a2a81c0 /* [RW][64] sets of DA and etherType for checking of Rudimentary Management Packet Register */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_ETYPE_2ND 0x8a2a81c8 /* [RW][64] sets of DA and etherType for checking of Rudimentary Management Packet Register */

#define BCHP_ESEC_GENERAL_ESEC_PTP_DEST_PORT_NO  0x8a2a81d4 /* [RW][32] TCP/UDP Destination Port Number for PTP Register */
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A 0x8a2a81d8 /* [RW][64] SC CAM BIST Configuration register for Bank A (512X160) Register */
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_STATUS_A 0x8a2a81e4 /* [RO][32] SC CAM BIST Status for Bank A (512X160) Register */
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_B 0x8a2a81e8 /* [RW][64] SC CAM BIST Configuration register for Bank B (512X160) Register */
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_STATUS_B 0x8a2a81f4 /* [RO][32] SC CAM BIST Status for Bank B (512X160) Register */
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_C 0x8a2a81f8 /* [RW][64] SC CAM BIST Configuration register for Bank C (512X160) Register */
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_STATUS_C 0x8a2a8204 /* [RO][32] SC CAM BIST Status for Bank C (512X160) Register */
#define BCHP_ESEC_GENERAL_ESEC_SER_CONTROL       0x8a2a820c /* [RW][32] MACSEC SER Control Register */
#define BCHP_ESEC_GENERAL_ESEC_PCF_INTR          0x8a2a8214 /* [RO][32] Egress input-control FIFO interrupt status Register */
#define BCHP_ESEC_GENERAL_ESEC_PDF_INTR          0x8a2a821c /* [RO][32] Egress input-control FIFO interrupt status Register */
#define BCHP_ESEC_GENERAL_ESEC_SC_MAP_ECC_STATUS 0x8a2a8224 /* [RW][32] Egress SC MAP table ECC status Register */
#define BCHP_ESEC_GENERAL_ESEC_SER_SCAN_CONFIG   0x8a2a8228 /* [RW][64] eparser Tcam Ser Engine config Register */
#define BCHP_ESEC_GENERAL_ESEC_SER_SCAN_STATUS   0x8a2a8234 /* [RO][32] eparser Tcam Ser Engine Status Register */
#define BCHP_ESEC_GENERAL_ESEC_SCTCAM_SER_STATUS 0x8a2a8238 /* [RW][64] eparser SC TCAM Ser Status Register */

#define BCHP_ESEC_GENERAL_ESEC_EGRESS_MTU_FOR_MGMT_PKT_WIDTH    32/* [RW][32] Egress MTU for all egress management packets Register */
#define BCHP_ESEC_GENERAL_ESEC_PN_THD_WIDTH                     32         /* [RW][32] Threshold for triggering Egress Soft PN expiration event with non-XPN cipher suite Register */
#define BCHP_ESEC_GENERAL_ESEC_XPN_THD_WIDTH                    64         /* [RW][64] Threshold for triggering Egress Soft PN expiration event with XPN cipher suite Register */
#define BCHP_ESEC_GENERAL_ESEC_VXLANSEC_DEST_PORT_NO_WIDTH      32 /* [RW][32] TCP/UDP Destination Port Number for VXLANSEC Register */
#define BCHP_ESEC_GENERAL_ESEC_SVTAG_ETYPE_WIDTH                32 /* [RW][32] The Ethertype for SVTAG (custom L2 header) Register */
/***************************************************************************
 *ESEC_EGRESS_MTU_FOR_MGMT_PKT - Egress MTU for all egress management packets Register
 ***************************************************************************/
#define BCHP_ESEC_GENERAL_ESEC_EGRESS_MTU_FOR_MGMT_PKT_NUM_FLDS  1
#define MGMT_MTU_fld                                             0

/* ESEC_GENERAL :: ESEC_EGRESS_MTU_FOR_MGMT_PKT :: reserved0 [31:14] */
#define BCHP_ESEC_GENERAL_ESEC_EGRESS_MTU_FOR_MGMT_PKT_reserved0_MASK 0xffffc000u
#define BCHP_ESEC_GENERAL_ESEC_EGRESS_MTU_FOR_MGMT_PKT_reserved0_SHIFT 14

/* ESEC_GENERAL :: ESEC_EGRESS_MTU_FOR_MGMT_PKT :: MGMT_MTU [13:00] */
#define BCHP_ESEC_GENERAL_ESEC_EGRESS_MTU_FOR_MGMT_PKT_MGMT_MTU_MASK 0x00003fffu
#define BCHP_ESEC_GENERAL_ESEC_EGRESS_MTU_FOR_MGMT_PKT_MGMT_MTU_SHIFT 0
#define BCHP_ESEC_GENERAL_ESEC_EGRESS_MTU_FOR_MGMT_PKT_MGMT_MTU_DEFAULT 0x000005ea

/***************************************************************************
 *ESEC_CTRL - Global egress control Register
 ***************************************************************************/
#define BCHP_ESEC_GENERAL_ESEC_CTRL_WIDTH                       32
#define BCHP_ESEC_GENERAL_ESEC_CTRL_NUM_FLDS                    6
#define BCHP_ESEC_GENERAL_ESEC_CTRL_SCTCAM_CATCH_ALL_fld 5
#define BCHP_ESEC_GENERAL_ESEC_CTRL_EP_VX_SRC_SEL_fld 4
#define BCHP_ESEC_GENERAL_ESEC_CTRL_EPARSER_EN_fld 3
#define BCHP_ESEC_GENERAL_ESEC_CTRL_USE_TYPE_LEN_FIELD_FOR_LLC_SNAP_FIXED_PARSER_fld 2
#define BCHP_ESEC_GENERAL_ESEC_CTRL_RSVD_fld 1
#define BCHP_ESEC_GENERAL_ESEC_CTRL_OutOctetsMibIEEE_fld 0

/* ESEC_GENERAL :: ESEC_CTRL :: reserved0 [31:06] */
#define BCHP_ESEC_GENERAL_ESEC_CTRL_reserved0_MASK                 0xffffffc0u
#define BCHP_ESEC_GENERAL_ESEC_CTRL_reserved0_SHIFT                6

/* ESEC_GENERAL :: ESEC_CTRL :: SCTCAM_CATCH_ALL [05:05] */
#define BCHP_ESEC_GENERAL_ESEC_CTRL_SCTCAM_CATCH_ALL_MASK          0x00000020u
#define BCHP_ESEC_GENERAL_ESEC_CTRL_SCTCAM_CATCH_ALL_SHIFT         5
#define BCHP_ESEC_GENERAL_ESEC_CTRL_SCTCAM_CATCH_ALL_DEFAULT       0x00000000

/* ESEC_GENERAL :: ESEC_CTRL :: EP_VX_SRC_SEL [04:04] */
#define BCHP_ESEC_GENERAL_ESEC_CTRL_EP_VX_SRC_SEL_MASK             0x00000010u
#define BCHP_ESEC_GENERAL_ESEC_CTRL_EP_VX_SRC_SEL_SHIFT            4
#define BCHP_ESEC_GENERAL_ESEC_CTRL_EP_VX_SRC_SEL_DEFAULT          0x00000000

/* ESEC_GENERAL :: ESEC_CTRL :: EPARSER_EN [03:03] */
#define BCHP_ESEC_GENERAL_ESEC_CTRL_EPARSER_EN_MASK                0x00000008u
#define BCHP_ESEC_GENERAL_ESEC_CTRL_EPARSER_EN_SHIFT               3
#define BCHP_ESEC_GENERAL_ESEC_CTRL_EPARSER_EN_DEFAULT             0x00000000

/* ESEC_GENERAL :: ESEC_CTRL :: USE_TYPE_LEN_FIELD_FOR_LLC_SNAP_FIXED_PARSER [02:02] */
#define BCHP_ESEC_GENERAL_ESEC_CTRL_USE_TYPE_LEN_FIELD_FOR_LLC_SNAP_FIXED_PARSER_MASK          0x00000004u
#define BCHP_ESEC_GENERAL_ESEC_CTRL_USE_TYPE_LEN_FIELD_FOR_LLC_SNAP_FIXED_PARSER_SHIFT         2
#define BCHP_ESEC_GENERAL_ESEC_CTRL_USE_TYPE_LEN_FIELD_FOR_LLC_SNAP_FIXED_PARSER_DEFAULT       0x00000000

/* ESEC_GENERAL :: ESEC_CTRL :: RSVD [01:01] */
#define BCHP_ESEC_GENERAL_ESEC_CTRL_RSVD_MASK                      0x00000002u
#define BCHP_ESEC_GENERAL_ESEC_CTRL_RSVD_SHIFT                     1

/* ESEC_GENERAL :: ESEC_CTRL :: OutOctetsMibIEEE [00:00] */
#define BCHP_ESEC_GENERAL_ESEC_CTRL_OutOctetsMibIEEE_MASK          0x00000001u
#define BCHP_ESEC_GENERAL_ESEC_CTRL_OutOctetsMibIEEE_SHIFT         0
#define BCHP_ESEC_GENERAL_ESEC_CTRL_OutOctetsMibIEEE_DEFAULT       0x00000001

/***************************************************************************
 *ESEC_PN_THD - Threshold for triggering Egress Soft PN expiration event with non-XPN cipher suite Register
 ***************************************************************************/
#define BCHP_ESEC_GENERAL_ESEC_PN_THD_NUM_FLDS  1
#define PN_EXPIRE_THD_fld                       0

/* ESEC_GENERAL :: ESEC_PN_THD :: PN_EXPIRE_THD [31:00] */
#define BCHP_ESEC_GENERAL_ESEC_PN_THD_PN_EXPIRE_THD_MASK           0xffffffffu
#define BCHP_ESEC_GENERAL_ESEC_PN_THD_PN_EXPIRE_THD_SHIFT          0
#define BCHP_ESEC_GENERAL_ESEC_PN_THD_PN_EXPIRE_THD_DEFAULT        0xf0000000

/***************************************************************************
 *ESEC_XPN_THD - Threshold for triggering Egress Soft PN expiration event with XPN cipher suite Register
 ***************************************************************************/
#define BCHP_ESEC_GENERAL_ESEC_XPN_THD_NUM_FLDS  1
#define XPN_EXPIRE_THD_fld                       0

/* ESEC_GENERAL :: ESEC_XPN_THD :: XPN_EXPIRE_THD [63:00] */
#define BCHP_ESEC_GENERAL_ESEC_XPN_THD_XPN_EXPIRE_THD_MASK         BCHP_UINT64_C(0xffffffff, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_XPN_THD_XPN_EXPIRE_THD_SHIFT        0
#define BCHP_ESEC_GENERAL_ESEC_XPN_THD_XPN_EXPIRE_THD_DEFAULT      -1152921504606846976

/***************************************************************************
 *ESEC_SVTAG_ETYPE - The Ethertype for SVTAG (custom L2 header) Register
 ***************************************************************************/
#define BCHP_ESEC_GENERAL_ESEC_SVTAG_ETYPE_NUM_FLDS     2
#define ESETYPE_MASK_fld                                  1
#define ESETYPE_fld                                       0

/* ESEC_GENERAL :: ESEC_SVTAG_ETYPE :: reserved0 [31:16] */
#define BCHP_ESEC_GENERAL_ESEC_SVTAG_ETYPE_reserved0_MASK          0xffff0000u
#define BCHP_ESEC_GENERAL_ESEC_SVTAG_ETYPE_reserved0_SHIFT         16

/* ESEC_GENERAL :: ESEC_SVTAG_ETYPE :: ETYPE_MASK [15:08] */
#define BCHP_ESEC_GENERAL_ESEC_SVTAG_ETYPE_ETYPE_MASK_MASK         0x0000ff00u
#define BCHP_ESEC_GENERAL_ESEC_SVTAG_ETYPE_ETYPE_MASK_SHIFT        8
#define BCHP_ESEC_GENERAL_ESEC_SVTAG_ETYPE_ETYPE_MASK_DEFAULT      0x000000ff

/* ESEC_GENERAL :: ESEC_SVTAG_ETYPE :: ETYPE [07:00] */
#define BCHP_ESEC_GENERAL_ESEC_SVTAG_ETYPE_ETYPE_MASK              0x000000ffu
#define BCHP_ESEC_GENERAL_ESEC_SVTAG_ETYPE_ETYPE_SHIFT             0
#define BCHP_ESEC_GENERAL_ESEC_SVTAG_ETYPE_ETYPE_DEFAULT           0x000000ff

/***************************************************************************
 *ESEC_VXLANSEC_DEST_PORT_NO - TCP/UDP Destination Port Number for VXLANSEC Register
 ***************************************************************************/
#define BCHP_ESEC_GENERAL_ESEC_VXLANSEC_DEST_PORT_NO_NUM_FLDS  1
#define DEST_PORT_NO_fld                       0

/* ESEC_GENERAL :: ESEC_VXLANSEC_DEST_PORT_NO :: reserved0 [31:16] */
#define BCHP_ESEC_GENERAL_ESEC_VXLANSEC_DEST_PORT_NO_reserved0_MASK 0xffff0000u
#define BCHP_ESEC_GENERAL_ESEC_VXLANSEC_DEST_PORT_NO_reserved0_SHIFT 16

/* ESEC_GENERAL :: ESEC_VXLANSEC_DEST_PORT_NO :: DEST_PORT_NO [15:00] */
#define BCHP_ESEC_GENERAL_ESEC_VXLANSEC_DEST_PORT_NO_DEST_PORT_NO_MASK 0x0000ffffu
#define BCHP_ESEC_GENERAL_ESEC_VXLANSEC_DEST_PORT_NO_DEST_PORT_NO_SHIFT 0
#define BCHP_ESEC_GENERAL_ESEC_VXLANSEC_DEST_PORT_NO_DEST_PORT_NO_DEFAULT 0x00000000

/***************************************************************************
 *ESEC_FIPS_OVR_KEY_REG0 - FIPS/Override Key Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_FIPS_OVR_KEY_REG0 :: FIPS_OVR_KEY [63:00] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_KEY_REG0_FIPS_OVR_KEY_MASK BCHP_UINT64_C(0xffffffff, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_KEY_REG0_FIPS_OVR_KEY_SHIFT 0
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_KEY_REG0_FIPS_OVR_KEY_DEFAULT 0

/***************************************************************************
 *ESEC_FIPS_OVR_KEY_REG1 - FIPS/Override Key Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_FIPS_OVR_KEY_REG1 :: FIPS_OVR_KEY [63:00] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_KEY_REG1_FIPS_OVR_KEY_MASK BCHP_UINT64_C(0xffffffff, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_KEY_REG1_FIPS_OVR_KEY_SHIFT 0
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_KEY_REG1_FIPS_OVR_KEY_DEFAULT 0

/***************************************************************************
 *ESEC_FIPS_OVR_KEY_REG2 - FIPS/Override Key Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_FIPS_OVR_KEY_REG2 :: FIPS_OVR_KEY [63:00] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_KEY_REG2_FIPS_OVR_KEY_MASK BCHP_UINT64_C(0xffffffff, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_KEY_REG2_FIPS_OVR_KEY_SHIFT 0
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_KEY_REG2_FIPS_OVR_KEY_DEFAULT 0

/***************************************************************************
 *ESEC_FIPS_OVR_KEY_REG3 - FIPS/Override Key Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_FIPS_OVR_KEY_REG3 :: FIPS_OVR_KEY [63:00] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_KEY_REG3_FIPS_OVR_KEY_MASK BCHP_UINT64_C(0xffffffff, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_KEY_REG3_FIPS_OVR_KEY_SHIFT 0
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_KEY_REG3_FIPS_OVR_KEY_DEFAULT 0

/***************************************************************************
 *ESEC_FIPS_OVR_IV_REG0 - FIPS IV Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_FIPS_OVR_IV_REG0 :: FIPS_OVR_IV [63:00] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_IV_REG0_FIPS_OVR_IV_MASK   BCHP_UINT64_C(0xffffffff, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_IV_REG0_FIPS_OVR_IV_SHIFT  0
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_IV_REG0_FIPS_OVR_IV_DEFAULT 0

/***************************************************************************
 *ESEC_FIPS_OVR_IV_REG1 - FIPS IV Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_FIPS_OVR_IV_REG1 :: FIPS_OVR_IV [31:00] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_IV_REG1_FIPS_OVR_IV_MASK   0xffffffffu
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_IV_REG1_FIPS_OVR_IV_SHIFT  0
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_IV_REG1_FIPS_OVR_IV_DEFAULT 0x00000000

/***************************************************************************
 *ESEC_FIPS_DATA_REG0 - FIPS data Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_FIPS_DATA_REG0 :: FIPS_DATA [63:00] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_DATA_REG0_FIPS_DATA_MASK       BCHP_UINT64_C(0xffffffff, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_FIPS_DATA_REG0_FIPS_DATA_SHIFT      0
#define BCHP_ESEC_GENERAL_ESEC_FIPS_DATA_REG0_FIPS_DATA_DEFAULT    0

/***************************************************************************
 *ESEC_FIPS_DATA_REG1 - FIPS data Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_FIPS_DATA_REG1 :: FIPS_DATA [63:00] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_DATA_REG1_FIPS_DATA_MASK       BCHP_UINT64_C(0xffffffff, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_FIPS_DATA_REG1_FIPS_DATA_SHIFT      0
#define BCHP_ESEC_GENERAL_ESEC_FIPS_DATA_REG1_FIPS_DATA_DEFAULT    0

/***************************************************************************
 *ESEC_FIPS_OVR_CONTROL - FIPS/Override control Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_FIPS_OVR_CONTROL :: reserved0 [31:12] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_reserved0_MASK     0xfffff000u
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_reserved0_SHIFT    12

/* ESEC_GENERAL :: ESEC_FIPS_OVR_CONTROL :: FIPS_PAD_INFO [11:08] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_PAD_INFO_MASK 0x00000f00u
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_PAD_INFO_SHIFT 8
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_PAD_INFO_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_FIPS_OVR_CONTROL :: FIPS_DATA_AVAILABLE [07:07] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_DATA_AVAILABLE_MASK 0x00000080u
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_DATA_AVAILABLE_SHIFT 7
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_DATA_AVAILABLE_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_FIPS_OVR_CONTROL :: FIPS_AUTH [06:06] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_AUTH_MASK     0x00000040u
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_AUTH_SHIFT    6
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_AUTH_DEFAULT  0x00000001

/* ESEC_GENERAL :: ESEC_FIPS_OVR_CONTROL :: FIPS_CONF [05:05] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_CONF_MASK     0x00000020u
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_CONF_SHIFT    5
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_CONF_DEFAULT  0x00000000

/* ESEC_GENERAL :: ESEC_FIPS_OVR_CONTROL :: FIPS_VM [04:04] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_VM_MASK       0x00000010u
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_VM_SHIFT      4
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_VM_DEFAULT    0x00000000

/* ESEC_GENERAL :: ESEC_FIPS_OVR_CONTROL :: FIPS_END [03:03] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_END_MASK      0x00000008u
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_END_SHIFT     3
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_END_DEFAULT   0x00000000

/* ESEC_GENERAL :: ESEC_FIPS_OVR_CONTROL :: FIPS_START [02:02] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_START_MASK    0x00000004u
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_START_SHIFT   2
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_START_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_FIPS_OVR_CONTROL :: FIPS_KEY_TYPE [01:01] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_KEY_TYPE_MASK 0x00000002u
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_KEY_TYPE_SHIFT 1
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_KEY_TYPE_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_FIPS_OVR_CONTROL :: FIPS_EN [00:00] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_EN_MASK       0x00000001u
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_EN_SHIFT      0
#define BCHP_ESEC_GENERAL_ESEC_FIPS_OVR_CONTROL_FIPS_EN_DEFAULT    0x00000000

/***************************************************************************
 *ESEC_FIPS_ENC_DATA_REG0 - FIPS encrypted data Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_FIPS_ENC_DATA_REG0 :: FIPS_ENC_DATA [63:00] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_ENC_DATA_REG0_FIPS_ENC_DATA_MASK BCHP_UINT64_C(0xffffffff, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_FIPS_ENC_DATA_REG0_FIPS_ENC_DATA_SHIFT 0
#define BCHP_ESEC_GENERAL_ESEC_FIPS_ENC_DATA_REG0_FIPS_ENC_DATA_DEFAULT 0

/***************************************************************************
 *ESEC_FIPS_ENC_DATA_REG1 - FIPS encrypted data Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_FIPS_ENC_DATA_REG1 :: FIPS_ENC_DATA [63:00] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_ENC_DATA_REG1_FIPS_ENC_DATA_MASK BCHP_UINT64_C(0xffffffff, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_FIPS_ENC_DATA_REG1_FIPS_ENC_DATA_SHIFT 0
#define BCHP_ESEC_GENERAL_ESEC_FIPS_ENC_DATA_REG1_FIPS_ENC_DATA_DEFAULT 0

/***************************************************************************
 *ESEC_FIPS_ICV_REG0 - FIPS ICV Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_FIPS_ICV_REG0 :: FIPS_ICV [63:00] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_ICV_REG0_FIPS_ICV_MASK         BCHP_UINT64_C(0xffffffff, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_FIPS_ICV_REG0_FIPS_ICV_SHIFT        0
#define BCHP_ESEC_GENERAL_ESEC_FIPS_ICV_REG0_FIPS_ICV_DEFAULT      0

/***************************************************************************
 *ESEC_FIPS_ICV_REG1 - FIPS ICV Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_FIPS_ICV_REG1 :: FIPS_ICV [63:00] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_ICV_REG1_FIPS_ICV_MASK         BCHP_UINT64_C(0xffffffff, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_FIPS_ICV_REG1_FIPS_ICV_SHIFT        0
#define BCHP_ESEC_GENERAL_ESEC_FIPS_ICV_REG1_FIPS_ICV_DEFAULT      0

/***************************************************************************
 *ESEC_FIPS_STATUS - FIPS status registers: This register will have status signals for the FIPS. Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_FIPS_STATUS :: reserved0 [31:02] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_STATUS_reserved0_MASK          0xfffffffcu
#define BCHP_ESEC_GENERAL_ESEC_FIPS_STATUS_reserved0_SHIFT         2

/* ESEC_GENERAL :: ESEC_FIPS_STATUS :: VALID_ICV [01:01] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_STATUS_VALID_ICV_MASK          0x00000002u
#define BCHP_ESEC_GENERAL_ESEC_FIPS_STATUS_VALID_ICV_SHIFT         1
#define BCHP_ESEC_GENERAL_ESEC_FIPS_STATUS_VALID_ICV_DEFAULT       0x00000000

/* ESEC_GENERAL :: ESEC_FIPS_STATUS :: VALID_DATA [00:00] */
#define BCHP_ESEC_GENERAL_ESEC_FIPS_STATUS_VALID_DATA_MASK         0x00000001u
#define BCHP_ESEC_GENERAL_ESEC_FIPS_STATUS_VALID_DATA_SHIFT        0
#define BCHP_ESEC_GENERAL_ESEC_FIPS_STATUS_VALID_DATA_DEFAULT      0x00000000

/***************************************************************************
 *ESEC_INTR_ENABLE - Egress interrupt enable register for each interrupt-source and each FIFO-type Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: reserved0 [31:29] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_reserved0_MASK          0xe0000000u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_reserved0_SHIFT         29

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: SC_MAP_DOUBLE_BIT_ERR [28:28] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_SC_MAP_DOUBLE_BIT_ERR_MASK 0x10000000u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_SC_MAP_DOUBLE_BIT_ERR_SHIFT 28
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_SC_MAP_DOUBLE_BIT_ERR_DEFAULT 0x00000001

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: SC_MAP_SINGLE_BIT_ERR [27:27] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_SC_MAP_SINGLE_BIT_ERR_MASK 0x08000000u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_SC_MAP_SINGLE_BIT_ERR_SHIFT 27
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_SC_MAP_SINGLE_BIT_ERR_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: PCF_OVERFLOW [26:26] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_PCF_OVERFLOW_MASK 0x04000000u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_PCF_OVERFLOW_SHIFT 26
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_PCF_OVERFLOW_DEFAULT 0x00000001

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: PCF_DOUBLE_BIT_ERR [25:25] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_PCF_DOUBLE_BIT_ERR_MASK 0x02000000u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_PCF_DOUBLE_BIT_ERR_SHIFT 25
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_PCF_DOUBLE_BIT_ERR_DEFAULT 0x00000001

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: PCF_SINGLE_BIT_ERR [24:24] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_PCF_SINGLE_BIT_ERR_MASK 0x01000000u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_PCF_SINGLE_BIT_ERR_SHIFT 24
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_PCF_SINGLE_BIT_ERR_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: PDF_OVERFLOW [23:23] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_PDF_OVERFLOW_MASK 0x00800000u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_PDF_OVERFLOW_SHIFT 23
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_PDF_OVERFLOW_DEFAULT 0x00000001

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: PDF_DOUBLE_BIT_ERR [22:22] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_PDF_DOUBLE_BIT_ERR_MASK 0x00400000u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_PDF_DOUBLE_BIT_ERR_SHIFT 22
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_PDF_DOUBLE_BIT_ERR_DEFAULT 0x00000001

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: PDF_SINGLE_BIT_ERR [21:21] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_PDF_SINGLE_BIT_ERR_MASK 0x00200000u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_PDF_SINGLE_BIT_ERR_SHIFT 21
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_PDF_SINGLE_BIT_ERR_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: HASH_TABLE_DOUBLE_BIT_ERR [20:20] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_HASH_TABLE_DOUBLE_BIT_ERR_MASK 0x00100000u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_HASH_TABLE_DOUBLE_BIT_ERR_SHIFT 20
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_HASH_TABLE_DOUBLE_BIT_ERR_DEFAULT 0x00000001

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: HASH_TABLE_SINGLE_BIT_ERR [19:19] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_HASH_TABLE_SINGLE_BIT_ERR_MASK 0x00080000u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_HASH_TABLE_SINGLE_BIT_ERR_SHIFT 19
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_HASH_TABLE_SINGLE_BIT_ERR_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: SA_TABLE_DOUBLE_BIT_ERR [18:18] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_SA_TABLE_DOUBLE_BIT_ERR_MASK 0x00040000u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_SA_TABLE_DOUBLE_BIT_ERR_SHIFT 18
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_SA_TABLE_DOUBLE_BIT_ERR_DEFAULT 0x00000001

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: SA_TABLE_SINGLE_BIT_ERR [17:17] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_SA_TABLE_SINGLE_BIT_ERR_MASK 0x00020000u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_SA_TABLE_SINGLE_BIT_ERR_SHIFT 17
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_SA_TABLE_SINGLE_BIT_ERR_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: SC_TABLE_DOUBLE_BIT_ERR [16:16] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_SC_TABLE_DOUBLE_BIT_ERR_MASK 0x00010000u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_SC_TABLE_DOUBLE_BIT_ERR_SHIFT 16
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_SC_TABLE_DOUBLE_BIT_ERR_DEFAULT 0x00000001

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: SC_TABLE_SINGLE_BIT_ERR [15:15] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_SC_TABLE_SINGLE_BIT_ERR_MASK 0x00008000u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_SC_TABLE_SINGLE_BIT_ERR_SHIFT 15
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_SC_TABLE_SINGLE_BIT_ERR_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: CW_FIFO_OVERFLOW [14:14] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_CW_FIFO_OVERFLOW_MASK   0x00004000u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_CW_FIFO_OVERFLOW_SHIFT  14
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_CW_FIFO_OVERFLOW_DEFAULT 0x00000001

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: CW_FIFO_DOUBLE_BIT_ERR [13:13] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_CW_FIFO_DOUBLE_BIT_ERR_MASK 0x00002000u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_CW_FIFO_DOUBLE_BIT_ERR_SHIFT 13
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_CW_FIFO_DOUBLE_BIT_ERR_DEFAULT 0x00000001

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: CW_FIFO_SINGLE_BIT_ERR [12:12] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_CW_FIFO_SINGLE_BIT_ERR_MASK 0x00001000u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_CW_FIFO_SINGLE_BIT_ERR_SHIFT 12
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_CW_FIFO_SINGLE_BIT_ERR_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: TAG_FIFO_OVERFLOW [11:11] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_TAG_FIFO_OVERFLOW_MASK  0x00000800u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_TAG_FIFO_OVERFLOW_SHIFT 11
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_TAG_FIFO_OVERFLOW_DEFAULT 0x00000001

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: TAG_FIFO_DOUBLE_BIT_ERR [10:10] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_TAG_FIFO_DOUBLE_BIT_ERR_MASK 0x00000400u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_TAG_FIFO_DOUBLE_BIT_ERR_SHIFT 10
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_TAG_FIFO_DOUBLE_BIT_ERR_DEFAULT 0x00000001

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: TAG_FIFO_SINGLE_BIT_ERR [09:09] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_TAG_FIFO_SINGLE_BIT_ERR_MASK 0x00000200u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_TAG_FIFO_SINGLE_BIT_ERR_SHIFT 9
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_TAG_FIFO_SINGLE_BIT_ERR_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: ODF_OVERFLOW [08:08] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_ODF_OVERFLOW_MASK       0x00000100u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_ODF_OVERFLOW_SHIFT      8
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_ODF_OVERFLOW_DEFAULT    0x00000001

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: ODF_DOUBLE_BIT_ERR [07:07] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_ODF_DOUBLE_BIT_ERR_MASK 0x00000080u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_ODF_DOUBLE_BIT_ERR_SHIFT 7
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_ODF_DOUBLE_BIT_ERR_DEFAULT 0x00000001

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: ODF_SINGLE_BIT_ERR [06:06] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_ODF_SINGLE_BIT_ERR_MASK 0x00000040u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_ODF_SINGLE_BIT_ERR_SHIFT 6
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_ODF_SINGLE_BIT_ERR_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: ICF_OVERFLOW [05:05] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_ICF_OVERFLOW_MASK       0x00000020u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_ICF_OVERFLOW_SHIFT      5
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_ICF_OVERFLOW_DEFAULT    0x00000001

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: ICF_DOUBLE_BIT_ERR [04:04] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_ICF_DOUBLE_BIT_ERR_MASK 0x00000010u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_ICF_DOUBLE_BIT_ERR_SHIFT 4
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_ICF_DOUBLE_BIT_ERR_DEFAULT 0x00000001

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: ICF_SINGLE_BIT_ERR [03:03] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_ICF_SINGLE_BIT_ERR_MASK 0x00000008u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_ICF_SINGLE_BIT_ERR_SHIFT 3
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_ICF_SINGLE_BIT_ERR_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: IDF_OVERFLOW [02:02] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_IDF_OVERFLOW_MASK       0x00000004u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_IDF_OVERFLOW_SHIFT      2
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_IDF_OVERFLOW_DEFAULT    0x00000001

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: IDF_DOUBLE_BIT_ERR [01:01] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_IDF_DOUBLE_BIT_ERR_MASK 0x00000002u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_IDF_DOUBLE_BIT_ERR_SHIFT 1
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_IDF_DOUBLE_BIT_ERR_DEFAULT 0x00000001

/* ESEC_GENERAL :: ESEC_INTR_ENABLE :: IDF_SINGLE_BIT_ERR [00:00] */
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_IDF_SINGLE_BIT_ERR_MASK 0x00000001u
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_IDF_SINGLE_BIT_ERR_SHIFT 0
#define BCHP_ESEC_GENERAL_ESEC_INTR_ENABLE_IDF_SINGLE_BIT_ERR_DEFAULT 0x00000000

/***************************************************************************
 *ESEC_IDF_INTR - Egress input-data FIFO interrupt status Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_IDF_INTR :: reserved0 [31:04] */
#define BCHP_ESEC_GENERAL_ESEC_IDF_INTR_reserved0_MASK             0xfffffff0u
#define BCHP_ESEC_GENERAL_ESEC_IDF_INTR_reserved0_SHIFT            4

/* ESEC_GENERAL :: ESEC_IDF_INTR :: PER_PORT_STATUS [03:00] */
#define BCHP_ESEC_GENERAL_ESEC_IDF_INTR_PER_PORT_STATUS_MASK       0x0000000fu
#define BCHP_ESEC_GENERAL_ESEC_IDF_INTR_PER_PORT_STATUS_SHIFT      0
#define BCHP_ESEC_GENERAL_ESEC_IDF_INTR_PER_PORT_STATUS_DEFAULT    0x00000000

/***************************************************************************
 *ESEC_ICF_INTR - Egress input-control FIFO interrupt status Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_ICF_INTR :: reserved0 [31:04] */
#define BCHP_ESEC_GENERAL_ESEC_ICF_INTR_reserved0_MASK             0xfffffff0u
#define BCHP_ESEC_GENERAL_ESEC_ICF_INTR_reserved0_SHIFT            4

/* ESEC_GENERAL :: ESEC_ICF_INTR :: PER_PORT_STATUS [03:00] */
#define BCHP_ESEC_GENERAL_ESEC_ICF_INTR_PER_PORT_STATUS_MASK       0x0000000fu
#define BCHP_ESEC_GENERAL_ESEC_ICF_INTR_PER_PORT_STATUS_SHIFT      0
#define BCHP_ESEC_GENERAL_ESEC_ICF_INTR_PER_PORT_STATUS_DEFAULT    0x00000000

/***************************************************************************
 *ESEC_ODF_INTR - Egress output-data FIFO interrupt status Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_ODF_INTR :: reserved0 [31:04] */
#define BCHP_ESEC_GENERAL_ESEC_ODF_INTR_reserved0_MASK             0xfffffff0u
#define BCHP_ESEC_GENERAL_ESEC_ODF_INTR_reserved0_SHIFT            4

/* ESEC_GENERAL :: ESEC_ODF_INTR :: PER_PORT_STATUS [03:00] */
#define BCHP_ESEC_GENERAL_ESEC_ODF_INTR_PER_PORT_STATUS_MASK       0x0000000fu
#define BCHP_ESEC_GENERAL_ESEC_ODF_INTR_PER_PORT_STATUS_SHIFT      0
#define BCHP_ESEC_GENERAL_ESEC_ODF_INTR_PER_PORT_STATUS_DEFAULT    0x00000000

/***************************************************************************
 *ESEC_TAG_FIFO_INTR - Egress tag-FIFO interrupt status Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_TAG_FIFO_INTR :: reserved0 [31:04] */
#define BCHP_ESEC_GENERAL_ESEC_TAG_FIFO_INTR_reserved0_MASK        0xfffffff0u
#define BCHP_ESEC_GENERAL_ESEC_TAG_FIFO_INTR_reserved0_SHIFT       4

/* ESEC_GENERAL :: ESEC_TAG_FIFO_INTR :: PER_PORT_STATUS [03:00] */
#define BCHP_ESEC_GENERAL_ESEC_TAG_FIFO_INTR_PER_PORT_STATUS_MASK  0x0000000fu
#define BCHP_ESEC_GENERAL_ESEC_TAG_FIFO_INTR_PER_PORT_STATUS_SHIFT 0
#define BCHP_ESEC_GENERAL_ESEC_TAG_FIFO_INTR_PER_PORT_STATUS_DEFAULT 0x00000000

/***************************************************************************
 *ESEC_CW_FIFO_INTR - Egress CW FIFO interrupt status Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_CW_FIFO_INTR :: reserved0 [31:04] */
#define BCHP_ESEC_GENERAL_ESEC_CW_FIFO_INTR_reserved0_MASK         0xfffffff0u
#define BCHP_ESEC_GENERAL_ESEC_CW_FIFO_INTR_reserved0_SHIFT        4

/* ESEC_GENERAL :: ESEC_CW_FIFO_INTR :: PER_PORT_STATUS [03:00] */
#define BCHP_ESEC_GENERAL_ESEC_CW_FIFO_INTR_PER_PORT_STATUS_MASK   0x0000000fu
#define BCHP_ESEC_GENERAL_ESEC_CW_FIFO_INTR_PER_PORT_STATUS_SHIFT  0
#define BCHP_ESEC_GENERAL_ESEC_CW_FIFO_INTR_PER_PORT_STATUS_DEFAULT 0x00000000

/***************************************************************************
 *ESEC_SC_TABLE_ECC_STATUS - Egress SC table ECC status Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_SC_TABLE_ECC_STATUS :: reserved0 [31:10] */
#define BCHP_ESEC_GENERAL_ESEC_SC_TABLE_ECC_STATUS_reserved0_MASK  0xfffffc00u
#define BCHP_ESEC_GENERAL_ESEC_SC_TABLE_ECC_STATUS_reserved0_SHIFT 10

/* ESEC_GENERAL :: ESEC_SC_TABLE_ECC_STATUS :: ECC_ERR_ADDRESS [09:04] */
#define BCHP_ESEC_GENERAL_ESEC_SC_TABLE_ECC_STATUS_ECC_ERR_ADDRESS_MASK 0x000003f0u
#define BCHP_ESEC_GENERAL_ESEC_SC_TABLE_ECC_STATUS_ECC_ERR_ADDRESS_SHIFT 4
#define BCHP_ESEC_GENERAL_ESEC_SC_TABLE_ECC_STATUS_ECC_ERR_ADDRESS_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_SC_TABLE_ECC_STATUS :: reserved1 [03:03] */
#define BCHP_ESEC_GENERAL_ESEC_SC_TABLE_ECC_STATUS_reserved1_MASK  0x00000008u
#define BCHP_ESEC_GENERAL_ESEC_SC_TABLE_ECC_STATUS_reserved1_SHIFT 3

/* ESEC_GENERAL :: ESEC_SC_TABLE_ECC_STATUS :: MULTIPLE_ERR [02:02] */
#define BCHP_ESEC_GENERAL_ESEC_SC_TABLE_ECC_STATUS_MULTIPLE_ERR_MASK 0x00000004u
#define BCHP_ESEC_GENERAL_ESEC_SC_TABLE_ECC_STATUS_MULTIPLE_ERR_SHIFT 2
#define BCHP_ESEC_GENERAL_ESEC_SC_TABLE_ECC_STATUS_MULTIPLE_ERR_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_SC_TABLE_ECC_STATUS :: DOUBLE_BIT_ERR [01:01] */
#define BCHP_ESEC_GENERAL_ESEC_SC_TABLE_ECC_STATUS_DOUBLE_BIT_ERR_MASK 0x00000002u
#define BCHP_ESEC_GENERAL_ESEC_SC_TABLE_ECC_STATUS_DOUBLE_BIT_ERR_SHIFT 1
#define BCHP_ESEC_GENERAL_ESEC_SC_TABLE_ECC_STATUS_DOUBLE_BIT_ERR_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_SC_TABLE_ECC_STATUS :: SINGLE_BIT_ERR [00:00] */
#define BCHP_ESEC_GENERAL_ESEC_SC_TABLE_ECC_STATUS_SINGLE_BIT_ERR_MASK 0x00000001u
#define BCHP_ESEC_GENERAL_ESEC_SC_TABLE_ECC_STATUS_SINGLE_BIT_ERR_SHIFT 0
#define BCHP_ESEC_GENERAL_ESEC_SC_TABLE_ECC_STATUS_SINGLE_BIT_ERR_DEFAULT 0x00000000

/***************************************************************************
 *ESEC_SA_TABLE_ECC_STATUS - Egress SA table ECC status Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_SA_TABLE_ECC_STATUS :: reserved0 [31:11] */
#define BCHP_ESEC_GENERAL_ESEC_SA_TABLE_ECC_STATUS_reserved0_MASK  0xfffff800u
#define BCHP_ESEC_GENERAL_ESEC_SA_TABLE_ECC_STATUS_reserved0_SHIFT 11

/* ESEC_GENERAL :: ESEC_SA_TABLE_ECC_STATUS :: ECC_ERR_ADDRESS [10:04] */
#define BCHP_ESEC_GENERAL_ESEC_SA_TABLE_ECC_STATUS_ECC_ERR_ADDRESS_MASK 0x000007f0u
#define BCHP_ESEC_GENERAL_ESEC_SA_TABLE_ECC_STATUS_ECC_ERR_ADDRESS_SHIFT 4
#define BCHP_ESEC_GENERAL_ESEC_SA_TABLE_ECC_STATUS_ECC_ERR_ADDRESS_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_SA_TABLE_ECC_STATUS :: reserved1 [03:03] */
#define BCHP_ESEC_GENERAL_ESEC_SA_TABLE_ECC_STATUS_reserved1_MASK  0x00000008u
#define BCHP_ESEC_GENERAL_ESEC_SA_TABLE_ECC_STATUS_reserved1_SHIFT 3

/* ESEC_GENERAL :: ESEC_SA_TABLE_ECC_STATUS :: MULTIPLE_ERR [02:02] */
#define BCHP_ESEC_GENERAL_ESEC_SA_TABLE_ECC_STATUS_MULTIPLE_ERR_MASK 0x00000004u
#define BCHP_ESEC_GENERAL_ESEC_SA_TABLE_ECC_STATUS_MULTIPLE_ERR_SHIFT 2
#define BCHP_ESEC_GENERAL_ESEC_SA_TABLE_ECC_STATUS_MULTIPLE_ERR_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_SA_TABLE_ECC_STATUS :: DOUBLE_BIT_ERR [01:01] */
#define BCHP_ESEC_GENERAL_ESEC_SA_TABLE_ECC_STATUS_DOUBLE_BIT_ERR_MASK 0x00000002u
#define BCHP_ESEC_GENERAL_ESEC_SA_TABLE_ECC_STATUS_DOUBLE_BIT_ERR_SHIFT 1
#define BCHP_ESEC_GENERAL_ESEC_SA_TABLE_ECC_STATUS_DOUBLE_BIT_ERR_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_SA_TABLE_ECC_STATUS :: SINGLE_BIT_ERR [00:00] */
#define BCHP_ESEC_GENERAL_ESEC_SA_TABLE_ECC_STATUS_SINGLE_BIT_ERR_MASK 0x00000001u
#define BCHP_ESEC_GENERAL_ESEC_SA_TABLE_ECC_STATUS_SINGLE_BIT_ERR_SHIFT 0
#define BCHP_ESEC_GENERAL_ESEC_SA_TABLE_ECC_STATUS_SINGLE_BIT_ERR_DEFAULT 0x00000000

/***************************************************************************
 *ESEC_HASH_TABLE_ECC_STATUS - Egress Hash table ECC status Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_HASH_TABLE_ECC_STATUS :: reserved0 [31:11] */
#define BCHP_ESEC_GENERAL_ESEC_HASH_TABLE_ECC_STATUS_reserved0_MASK 0xfffff800u
#define BCHP_ESEC_GENERAL_ESEC_HASH_TABLE_ECC_STATUS_reserved0_SHIFT 11

/* ESEC_GENERAL :: ESEC_HASH_TABLE_ECC_STATUS :: ECC_ERR_ADDRESS [10:04] */
#define BCHP_ESEC_GENERAL_ESEC_HASH_TABLE_ECC_STATUS_ECC_ERR_ADDRESS_MASK 0x000007f0u
#define BCHP_ESEC_GENERAL_ESEC_HASH_TABLE_ECC_STATUS_ECC_ERR_ADDRESS_SHIFT 4
#define BCHP_ESEC_GENERAL_ESEC_HASH_TABLE_ECC_STATUS_ECC_ERR_ADDRESS_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_HASH_TABLE_ECC_STATUS :: reserved1 [03:03] */
#define BCHP_ESEC_GENERAL_ESEC_HASH_TABLE_ECC_STATUS_reserved1_MASK 0x00000008u
#define BCHP_ESEC_GENERAL_ESEC_HASH_TABLE_ECC_STATUS_reserved1_SHIFT 3

/* ESEC_GENERAL :: ESEC_HASH_TABLE_ECC_STATUS :: MULTIPLE_ERR [02:02] */
#define BCHP_ESEC_GENERAL_ESEC_HASH_TABLE_ECC_STATUS_MULTIPLE_ERR_MASK 0x00000004u
#define BCHP_ESEC_GENERAL_ESEC_HASH_TABLE_ECC_STATUS_MULTIPLE_ERR_SHIFT 2
#define BCHP_ESEC_GENERAL_ESEC_HASH_TABLE_ECC_STATUS_MULTIPLE_ERR_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_HASH_TABLE_ECC_STATUS :: DOUBLE_BIT_ERR [01:01] */
#define BCHP_ESEC_GENERAL_ESEC_HASH_TABLE_ECC_STATUS_DOUBLE_BIT_ERR_MASK 0x00000002u
#define BCHP_ESEC_GENERAL_ESEC_HASH_TABLE_ECC_STATUS_DOUBLE_BIT_ERR_SHIFT 1
#define BCHP_ESEC_GENERAL_ESEC_HASH_TABLE_ECC_STATUS_DOUBLE_BIT_ERR_DEFAULT 0x00000000

/* ESEC_GENERAL :: ESEC_HASH_TABLE_ECC_STATUS :: SINGLE_BIT_ERR [00:00] */
#define BCHP_ESEC_GENERAL_ESEC_HASH_TABLE_ECC_STATUS_SINGLE_BIT_ERR_MASK 0x00000001u
#define BCHP_ESEC_GENERAL_ESEC_HASH_TABLE_ECC_STATUS_SINGLE_BIT_ERR_SHIFT 0
#define BCHP_ESEC_GENERAL_ESEC_HASH_TABLE_ECC_STATUS_SINGLE_BIT_ERR_DEFAULT 0x00000000

/***************************************************************************
 *ESEC_ERROR_INTR_STATUS - Placeholder register for logging the egress pipeline error events Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_ERROR_INTR_STATUS :: ERR_TYPE [31:00] */
#define BCHP_ESEC_GENERAL_ESEC_ERROR_INTR_STATUS_ERR_TYPE_MASK     0xffffffffu
#define BCHP_ESEC_GENERAL_ESEC_ERROR_INTR_STATUS_ERR_TYPE_SHIFT    0
#define BCHP_ESEC_GENERAL_ESEC_ERROR_INTR_STATUS_ERR_TYPE_DEFAULT  0x00000000

/***************************************************************************
 *ESEC_ERROR_INTR_ENABLE - Interrupt enable register for the egress pipeline error events Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_ERROR_INTR_ENABLE :: ERR_TYPE [31:00] */
#define BCHP_ESEC_GENERAL_ESEC_ERROR_INTR_ENABLE_ERR_TYPE_MASK     0xffffffffu
#define BCHP_ESEC_GENERAL_ESEC_ERROR_INTR_ENABLE_ERR_TYPE_SHIFT    0
#define BCHP_ESEC_GENERAL_ESEC_ERROR_INTR_ENABLE_ERR_TYPE_DEFAULT  0x00000000

/***************************************************************************
 *ESEC_SPARE - Egress Spare Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_SPARE :: RSVD [63:00] */
#define BCHP_ESEC_GENERAL_ESEC_SPARE_RSVD_MASK                     BCHP_UINT64_C(0xffffffff, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_SPARE_RSVD_SHIFT                    0
#define BCHP_ESEC_GENERAL_ESEC_SPARE_RSVD_DEFAULT                  0

/***************************************************************************
 *ESEC_ETYPE_MAX_LEN - Programmable length value for EII packets Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_ETYPE_MAX_LEN :: reserved0 [31:16] */
#define BCHP_ESEC_GENERAL_ESEC_ETYPE_MAX_LEN_reserved0_MASK 0xffff0000u
#define BCHP_ESEC_GENERAL_ESEC_ETYPE_MAX_LEN_reserved0_SHIFT 16

/* ESEC_GENERAL :: ESEC_ETYPE_MAX_LEN :: ETYPE_MAX_LEN_E2 [15:00] */
#define BCHP_ESEC_GENERAL_ESEC_ETYPE_MAX_LEN_ETYPE_MAX_LEN_E2_MASK 0x0000ffffu
#define BCHP_ESEC_GENERAL_ESEC_ETYPE_MAX_LEN_ETYPE_MAX_LEN_E2_SHIFT 0
#define BCHP_ESEC_GENERAL_ESEC_ETYPE_MAX_LEN_ETYPE_MAX_LEN_E2_DEFAULT 0x00000600

/***************************************************************************
 *ESEC_TPID_0 - TPID 4 values for VLAN Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_TPID_0 :: TPID3 [63:48] */
#define BCHP_ESEC_GENERAL_ESEC_TPID_0_TPID3_MASK         BCHP_UINT64_C(0xffff0000, 0x00000000)
#define BCHP_ESEC_GENERAL_ESEC_TPID_0_TPID3_SHIFT        48
#define BCHP_ESEC_GENERAL_ESEC_TPID_0_TPID3_DEFAULT      0

/* ESEC_GENERAL :: ESEC_TPID_0 :: TPID2 [47:32] */
#define BCHP_ESEC_GENERAL_ESEC_TPID_0_TPID2_MASK         BCHP_UINT64_C(0x0000ffff, 0x00000000)
#define BCHP_ESEC_GENERAL_ESEC_TPID_0_TPID2_SHIFT        32
#define BCHP_ESEC_GENERAL_ESEC_TPID_0_TPID2_DEFAULT      0

/* ESEC_GENERAL :: ESEC_TPID_0 :: TPID1 [31:16] */
#define BCHP_ESEC_GENERAL_ESEC_TPID_0_TPID1_MASK         BCHP_UINT64_C(0x00000000, 0xffff0000)
#define BCHP_ESEC_GENERAL_ESEC_TPID_0_TPID1_SHIFT        16
#define BCHP_ESEC_GENERAL_ESEC_TPID_0_TPID1_DEFAULT      0x9100

/* ESEC_GENERAL :: ESEC_TPID_0 :: TPID0 [15:00] */
#define BCHP_ESEC_GENERAL_ESEC_TPID_0_TPID0_MASK         BCHP_UINT64_C(0x00000000, 0x0000ffff)
#define BCHP_ESEC_GENERAL_ESEC_TPID_0_TPID0_SHIFT        0
#define BCHP_ESEC_GENERAL_ESEC_TPID_0_TPID0_DEFAULT      0x8100

/***************************************************************************
 *ESEC_TPID_1 - TPID 5th value for VLAN Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_TPID_1 :: reserved0 [31:16] */
#define BCHP_ESEC_GENERAL_ESEC_TPID_1_reserved0_MASK 0xffff0000u
#define BCHP_ESEC_GENERAL_ESEC_TPID_1_reserved0_SHIFT 16

/* ESEC_GENERAL :: ESEC_TPID_1 :: TPID4 [15:00] */
#define BCHP_ESEC_GENERAL_ESEC_TPID_1_TPID4_MASK         0x0000ffffu
#define BCHP_ESEC_GENERAL_ESEC_TPID_1_TPID4_SHIFT        0
#define BCHP_ESEC_GENERAL_ESEC_TPID_1_TPID4_DEFAULT      0

/***************************************************************************
 *ESEC_MPLS_ETYPE - MPLS Ether Type values Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_MPLS_ETYPE :: ETYPE3 [63:48] */
#define BCHP_ESEC_GENERAL_ESEC_MPLS_ETYPE_ETYPE3_MASK         BCHP_UINT64_C(0xffff0000, 0x00000000)
#define BCHP_ESEC_GENERAL_ESEC_MPLS_ETYPE_ETYPE3_SHIFT        48
#define BCHP_ESEC_GENERAL_ESEC_MPLS_ETYPE_ETYPE3_DEFAULT      0

/* ESEC_GENERAL :: ESEC_MPLS_ETYPE :: ETYPE2 [47:32] */
#define BCHP_ESEC_GENERAL_ESEC_MPLS_ETYPE_ETYPE2_MASK         BCHP_UINT64_C(0x0000ffff, 0x00000000)
#define BCHP_ESEC_GENERAL_ESEC_MPLS_ETYPE_ETYPE2_SHIFT        32
#define BCHP_ESEC_GENERAL_ESEC_MPLS_ETYPE_ETYPE2_DEFAULT      0

/* ESEC_GENERAL :: ESEC_MPLS_ETYPE :: ETYPE1 [31:16] */
#define BCHP_ESEC_GENERAL_ESEC_MPLS_ETYPE_ETYPE1_MASK         BCHP_UINT64_C(0x00000000, 0xffff0000)
#define BCHP_ESEC_GENERAL_ESEC_MPLS_ETYPE_ETYPE1_SHIFT        16
#define BCHP_ESEC_GENERAL_ESEC_MPLS_ETYPE_ETYPE1_DEFAULT      0x8848

/* ESEC_GENERAL :: ESEC_MPLS_ETYPE :: ETYPE0 [15:00] */
#define BCHP_ESEC_GENERAL_ESEC_MPLS_ETYPE_ETYPE0_MASK         BCHP_UINT64_C(0x00000000, 0x0000ffff)
#define BCHP_ESEC_GENERAL_ESEC_MPLS_ETYPE_ETYPE0_SHIFT        0
#define BCHP_ESEC_GENERAL_ESEC_MPLS_ETYPE_ETYPE0_DEFAULT      0x8847

/***************************************************************************
 *ESEC_PBB_TPID - PBB Packet TPID values Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_PBB_TPID :: I_TPID [31:16] */
#define BCHP_ESEC_GENERAL_ESEC_PBB_TPID_I_TPID_MASK          0xffff0000u
#define BCHP_ESEC_GENERAL_ESEC_PBB_TPID_I_TPID_SHIFT         16
#define BCHP_ESEC_GENERAL_ESEC_PBB_TPID_I_TPID_DEFAULT       0x88e7

/* ESEC_GENERAL :: ESEC_PBB_TPID :: B_TPID [15:00] */
#define BCHP_ESEC_GENERAL_ESEC_PBB_TPID_B_TPID_MASK          0x0000ffffu
#define BCHP_ESEC_GENERAL_ESEC_PBB_TPID_B_TPID_SHIFT         0
#define BCHP_ESEC_GENERAL_ESEC_PBB_TPID_B_TPID_DEFAULT       0x88a8

/***************************************************************************
 *ESEC_NIV_ETYPE - VNTAG Ether Type Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_NIV_ETYPE :: reserved0 [31:16] */
#define BCHP_ESEC_GENERAL_ESEC_NIV_ETYPE_reserved0_MASK 0xffff0000u
#define BCHP_ESEC_GENERAL_ESEC_NIV_ETYPE_reserved0_SHIFT 16

/* ESEC_GENERAL :: ESEC_NIV_ETYPE :: ETYPE [15:00] */
#define BCHP_ESEC_GENERAL_ESEC_NIV_ETYPE_ETYPE_MASK         0x0000ffffu
#define BCHP_ESEC_GENERAL_ESEC_NIV_ETYPE_ETYPE_SHIFT        0
#define BCHP_ESEC_GENERAL_ESEC_NIV_ETYPE_ETYPE_DEFAULT      0x8926

/***************************************************************************
 *ESEC_IPV4_ETYPE - IPV4 Ether Type Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_IPV4_ETYPE :: reserved0 [31:16] */
#define BCHP_ESEC_GENERAL_ESEC_IPV4_ETYPE_reserved0_MASK 0xffff0000u
#define BCHP_ESEC_GENERAL_ESEC_IPV4_ETYPE_reserved0_SHIFT 16

/* ESEC_GENERAL :: ESEC_IPV4_ETYPE :: ETYPE [15:00] */
#define BCHP_ESEC_GENERAL_ESEC_IPV4_ETYPE_ETYPE_MASK         0x0000ffffu
#define BCHP_ESEC_GENERAL_ESEC_IPV4_ETYPE_ETYPE_SHIFT        0
#define BCHP_ESEC_GENERAL_ESEC_IPV4_ETYPE_ETYPE_DEFAULT      0x0800

/***************************************************************************
 *ESEC_IPV6_ETYPE - IPV4 Ether Type Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_IPV6_ETYPE :: reserved0 [31:16] */
#define BCHP_ESEC_GENERAL_ESEC_IPV6_ETYPE_reserved0_MASK 0xffff0000u
#define BCHP_ESEC_GENERAL_ESEC_IPV6_ETYPE_reserved0_SHIFT 16

/* ESEC_GENERAL :: ESEC_IPV6_ETYPE :: ETYPE [15:00] */
#define BCHP_ESEC_GENERAL_ESEC_IPV6_ETYPE_ETYPE_MASK         0x0000ffffu
#define BCHP_ESEC_GENERAL_ESEC_IPV6_ETYPE_ETYPE_SHIFT        0
#define BCHP_ESEC_GENERAL_ESEC_IPV6_ETYPE_ETYPE_DEFAULT      0x86dd

/***************************************************************************
 *ESEC_PTP_ETYPE - PTP Ether Type Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_PTP_ETYPE :: reserved0 [31:16] */
#define BCHP_ESEC_GENERAL_ESEC_PTP_ETYPE_reserved0_MASK 0xffff0000u
#define BCHP_ESEC_GENERAL_ESEC_PTP_ETYPE_reserved0_SHIFT 16

/* ESEC_GENERAL :: ESEC_PTP_ETYPE :: ETYPE [15:00] */
#define BCHP_ESEC_GENERAL_ESEC_PTP_ETYPE_ETYPE_MASK         0x0000ffffu
#define BCHP_ESEC_GENERAL_ESEC_PTP_ETYPE_ETYPE_SHIFT        0
#define BCHP_ESEC_GENERAL_ESEC_PTP_ETYPE_ETYPE_DEFAULT      0x88f7

/***************************************************************************
 *ESEC_PE_ETYPE - ETAG Ether Type Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_PE_ETYPE :: reserved0 [31:16] */
#define BCHP_ESEC_GENERAL_ESEC_PE_ETYPE_reserved0_MASK 0xffff0000u
#define BCHP_ESEC_GENERAL_ESEC_PE_ETYPE_reserved0_SHIFT 16

/* ESEC_GENERAL :: ESEC_PE_ETYPE :: ETYPE [15:00] */
#define BCHP_ESEC_GENERAL_ESEC_PE_ETYPE_ETYPE_MASK         0x0000ffffu
#define BCHP_ESEC_GENERAL_ESEC_PE_ETYPE_ETYPE_SHIFT        0
#define BCHP_ESEC_GENERAL_ESEC_PE_ETYPE_ETYPE_DEFAULT      0x893f

/***************************************************************************
 *ESEC_UDP_PROTOCOL - IP protocol value for UDP Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_UDP_PROTOCOL :: reserved0 [31:08] */
#define BCHP_ESEC_GENERAL_ESEC_UDP_PROTOCOL_reserved0_MASK 0xffffff00u
#define BCHP_ESEC_GENERAL_ESEC_UDP_PROTOCOL_reserved0_SHIFT 8

/* ESEC_GENERAL :: ESEC_UDP_PROTOCOL :: PROTOCOL_ID [07:00] */
#define BCHP_ESEC_GENERAL_ESEC_UDP_PROTOCOL_PROTOCOL_ID_MASK         0x000000ffu
#define BCHP_ESEC_GENERAL_ESEC_UDP_PROTOCOL_PROTOCOL_ID_SHIFT        0
#define BCHP_ESEC_GENERAL_ESEC_UDP_PROTOCOL_PROTOCOL_ID_DEFAULT      0x11

/***************************************************************************
 *ESEC_TCP_PROTOCOL - IP protocol value for UDP Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_TCP_PROTOCOL :: reserved0 [31:08] */
#define BCHP_ESEC_GENERAL_ESEC_TCP_PROTOCOL_reserved0_MASK           0xffffff00u
#define BCHP_ESEC_GENERAL_ESEC_TCP_PROTOCOL_reserved0_SHIFT          8

/* ESEC_GENERAL :: ESEC_TCP_PROTOCOL :: PROTOCOL_ID [07:00] */
#define BCHP_ESEC_GENERAL_ESEC_TCP_PROTOCOL_PROTOCOL_ID_MASK         0x000000ffu
#define BCHP_ESEC_GENERAL_ESEC_TCP_PROTOCOL_PROTOCOL_ID_SHIFT        0
#define BCHP_ESEC_GENERAL_ESEC_TCP_PROTOCOL_PROTOCOL_ID_DEFAULT      0x6

/***************************************************************************
 *ESEC_MGMTRULE_CFG_DA_0 - Configurable MAC DA-0 for checking of Rudimentary Management Packet Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_MGMTRULE_CFG_DA_0 :: reserved0 [63:48] */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_DA_0_reserved0_MASK         BCHP_UINT64_C(0xffff0000, 0x00000000)
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_DA_0_reserved0_SHIFT        48

/* ESEC_GENERAL :: ESEC_MGMTRULE_CFG_DA_0 :: DA [47:00] */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_DA_0_DA_MASK         BCHP_UINT64_C(0x0000ffff, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_DA_0_DA_SHIFT        0
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_DA_0_DA_DEFAULT      0

/***************************************************************************
 *ESEC_MGMTRULE_CFG_ETYPE_0 - Configurable EtherType register 0 for checking of Rudimentary Management Packet Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_MGMTRULE_CFG_ETYPE_0 :: ETYPE3 [63:48] */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_ETYPE_0_ETYPE3_MASK         BCHP_UINT64_C(0xffff0000, 0x00000000)
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_ETYPE_0_ETYPE3_SHIFT        48
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_ETYPE_0_ETYPE3_DEFAULT      0

/* ESEC_GENERAL :: ESEC_MGMTRULE_CFG_ETYPE_0 :: ETYPE2 [47:32] */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_ETYPE_0_ETYPE2_MASK         BCHP_UINT64_C(0x0000ffff, 0x00000000)
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_ETYPE_0_ETYPE2_SHIFT        32
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_ETYPE_0_ETYPE2_DEFAULT      0

/* ESEC_GENERAL :: ESEC_MGMTRULE_CFG_ETYPE_0 :: ETYPE1 [31:16] */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_ETYPE_0_ETYPE1_MASK         BCHP_UINT64_C(0x00000000, 0xffff0000)
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_ETYPE_0_ETYPE1_SHIFT        16
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_ETYPE_0_ETYPE1_DEFAULT      0

/* ESEC_GENERAL :: ESEC_MGMTRULE_CFG_ETYPE_0 :: ETYPE0 [15:00] */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_ETYPE_0_ETYPE0_MASK         BCHP_UINT64_C(0x00000000, 0x0000ffff)
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_ETYPE_0_ETYPE0_SHIFT        0
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_CFG_ETYPE_0_ETYPE0_DEFAULT      0

/***************************************************************************
 *ESEC_MGMTRULE_DA_RANGE_LOW - Programmable DA Address Range (LOWER Limit) for checking of Rudimentary Management Packet Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_MGMTRULE_DA_RANGE_LOW :: reserved0 [63:48] */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_RANGE_LOW_reserved0_MASK     BCHP_UINT64_C(0xffff0000, 0x00000000)
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_RANGE_LOW_reserved0_SHIFT    48

/* ESEC_GENERAL :: ESEC_MGMTRULE_DA_RANGE_LOW :: DA [47:00] */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_RANGE_LOW_DA_MASK            BCHP_UINT64_C(0x0000ffff, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_RANGE_LOW_DA_SHIFT           0
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_RANGE_LOW_DA_DEFAULT         0

/***************************************************************************
 *ESEC_MGMTRULE_DA_RANGE_HIGH - Programmable DA Address Range (HIGHER Limit) for checking of Rudimentary Management Packet Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_MGMTRULE_DA_RANGE_HIGH :: reserved0 [63:48] */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_RANGE_HIGH_reserved0_MASK    BCHP_UINT64_C(0xffff0000, 0x00000000)
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_RANGE_HIGH_reserved0_SHIFT   48

/* ESEC_GENERAL :: ESEC_MGMTRULE_DA_RANGE_HIGH :: DA [47:00] */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_RANGE_HIGH_DA_MASK           BCHP_UINT64_C(0x0000ffff, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_RANGE_HIGH_DA_SHIFT          0
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_RANGE_HIGH_DA_DEFAULT        0

/***************************************************************************
 *ESEC_MGMTRULE_DA_ETYPE_1ST - sets of DA and etherType for checking of Rudimentary Management Packet Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_MGMTRULE_DA_ETYPE_1ST :: ETYPE [63:48] */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_ETYPE_1ST_ETYPE_MASK         BCHP_UINT64_C(0xffff0000, 0x00000000)
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_ETYPE_1ST_ETYPE_SHIFT        48
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_ETYPE_1ST_ETYPE_DEFAULT      0

/* ESEC_GENERAL :: ESEC_MGMTRULE_DA_ETYPE_1ST :: DA [47:00] */
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_ETYPE_1ST_DA_MASK            BCHP_UINT64_C(0x0000ffff, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_ETYPE_1ST_DA_SHIFT           0
#define BCHP_ESEC_GENERAL_ESEC_MGMTRULE_DA_ETYPE_1ST_DA_DEFAULT         0

/***************************************************************************
 *ESEC_PTP_DEST_PORT_NO - TCP/UDP Destination Port Number for PTP Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_PTP_DEST_PORT_NO :: DEST_PORT_NO_2 [31:16] */
#define BCHP_ESEC_GENERAL_ESEC_PTP_DEST_PORT_NO_DEST_PORT_NO_2_MASK     0xffff0000u
#define BCHP_ESEC_GENERAL_ESEC_PTP_DEST_PORT_NO_DEST_PORT_NO_2_SHIFT    16
#define BCHP_ESEC_GENERAL_ESEC_PTP_DEST_PORT_NO_DEST_PORT_NO_2_DEFAULT  0x0140

/* ESEC_GENERAL :: ESEC_PTP_DEST_PORT_NO :: DEST_PORT_NO_1 [15:00] */
#define BCHP_ESEC_GENERAL_ESEC_PTP_DEST_PORT_NO_DEST_PORT_NO_1_MASK     0x0000ffffu
#define BCHP_ESEC_GENERAL_ESEC_PTP_DEST_PORT_NO_DEST_PORT_NO_1_SHIFT    0
#define BCHP_ESEC_GENERAL_ESEC_PTP_DEST_PORT_NO_DEST_PORT_NO_1_DEFAULT  0x013f

/***************************************************************************
 *ESEC_SC_CAM_BIST_CONFIG_A - SC CAM BIST Configuration register for Bank A (512X160) Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_SC_CAM_BIST_CONFIG_A :: reserved0 [63:37] */
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_reserved0_MASK          BCHP_UINT64_C(0xffffffe0, 0x00000000)
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_reserved0_SHIFT         37

/* ESEC_GENERAL :: ESEC_SC_CAM_BIST_CONFIG_A :: I_BIST_LPT [36:36] */
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_I_BIST_LPT_MASK         BCHP_UINT64_C(0x00000010, 0x00000000)
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_I_BIST_LPT_SHIFT        36
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_I_BIST_LPT_DEFAULT      1

/* ESEC_GENERAL :: ESEC_SC_CAM_BIST_CONFIG_A :: I_BIST_CACHE_INDEX [35:20] */
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_I_BIST_CACHE_INDEX_MASK BCHP_UINT64_C(0x0000000f, 0xfff00000)
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_I_BIST_CACHE_INDEX_SHIFT 20
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_I_BIST_CACHE_INDEX_DEFAULT 0

/* ESEC_GENERAL :: ESEC_SC_CAM_BIST_CONFIG_A :: I_BIST_CACHE_EN [19:19] */
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_I_BIST_CACHE_EN_MASK    BCHP_UINT64_C(0x00000000, 0x00080000)
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_I_BIST_CACHE_EN_SHIFT   19
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_I_BIST_CACHE_EN_DEFAULT 0

/* ESEC_GENERAL :: ESEC_SC_CAM_BIST_CONFIG_A :: I_BIST_RST_L [18:18] */
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_I_BIST_RST_L_MASK       BCHP_UINT64_C(0x00000000, 0x00040000)
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_I_BIST_RST_L_SHIFT      18
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_I_BIST_RST_L_DEFAULT    0

/* ESEC_GENERAL :: ESEC_SC_CAM_BIST_CONFIG_A :: I_BIST_MODE [17:16] */
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_I_BIST_MODE_MASK        BCHP_UINT64_C(0x00000000, 0x00030000)
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_I_BIST_MODE_SHIFT       16
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_I_BIST_MODE_DEFAULT     0

/* ESEC_GENERAL :: ESEC_SC_CAM_BIST_CONFIG_A :: I_BIST_EN [15:00] */
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_I_BIST_EN_MASK          BCHP_UINT64_C(0x00000000, 0x0000ffff)
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_I_BIST_EN_SHIFT         0
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_CONFIG_A_I_BIST_EN_DEFAULT       0

/***************************************************************************
 *ESEC_SC_CAM_BIST_STATUS_A - SC CAM BIST Status for Bank A (512X160) Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_SC_CAM_BIST_STATUS_A :: O_BIST_STATUS [31:00] */
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_STATUS_A_O_BIST_STATUS_MASK      0xffffffffu
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_STATUS_A_O_BIST_STATUS_SHIFT     0
#define BCHP_ESEC_GENERAL_ESEC_SC_CAM_BIST_STATUS_A_O_BIST_STATUS_DEFAULT   0x0

/***************************************************************************
 *ESEC_SER_CONTROL - MACSEC SER Control Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_SER_CONTROL :: reserved0 [31:04] */
#define BCHP_ESEC_GENERAL_ESEC_SER_CONTROL_reserved0_MASK               0xfffffff0u
#define BCHP_ESEC_GENERAL_ESEC_SER_CONTROL_reserved0_SHIFT              4

/* ESEC_GENERAL :: ESEC_SER_CONTROL :: SC_TCAM_LPT [03:03] */
#define BCHP_ESEC_GENERAL_ESEC_SER_CONTROL_SC_TCAM_LPT_MASK             0x00000008u
#define BCHP_ESEC_GENERAL_ESEC_SER_CONTROL_SC_TCAM_LPT_SHIFT            3
#define BCHP_ESEC_GENERAL_ESEC_SER_CONTROL_SC_TCAM_LPT_DEFAULT          1

/* ESEC_GENERAL :: ESEC_SER_CONTROL :: SC_TCAM_ATOMICITY_DISABLE [02:02] */
#define BCHP_ESEC_GENERAL_ESEC_SER_CONTROL_SC_TCAM_ATOMICITY_DISABLE_MASK         0x00000004u
#define BCHP_ESEC_GENERAL_ESEC_SER_CONTROL_SC_TCAM_ATOMICITY_DISABLE_SHIFT        2
#define BCHP_ESEC_GENERAL_ESEC_SER_CONTROL_SC_TCAM_ATOMICITY_DISABLE_DEFAULT      0

/* ESEC_GENERAL :: ESEC_SER_CONTROL :: SC_TCAM_ONE_BIT_ERR_INJECT [01:01] */
#define BCHP_ESEC_GENERAL_ESEC_SER_CONTROL_SC_TCAM_ONE_BIT_ERR_INJECT_MASK         0x00000002u
#define BCHP_ESEC_GENERAL_ESEC_SER_CONTROL_SC_TCAM_ONE_BIT_ERR_INJECT_SHIFT        1
#define BCHP_ESEC_GENERAL_ESEC_SER_CONTROL_SC_TCAM_ONE_BIT_ERR_INJECT_DEFAULT      0

/* ESEC_GENERAL :: ESEC_SER_CONTROL :: SC_TCAM_PARITY_EN [00:00] */
#define BCHP_ESEC_GENERAL_ESEC_SER_CONTROL_SC_TCAM_PARITY_EN_MASK       0x00000001u
#define BCHP_ESEC_GENERAL_ESEC_SER_CONTROL_SC_TCAM_PARITY_EN_SHIFT      0
#define BCHP_ESEC_GENERAL_ESEC_SER_CONTROL_SC_TCAM_PARITY_EN_DEFAULT    0

/***************************************************************************
 *ESEC_PCF_INTR -Egress input-control FIFO interrupt status Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_PCF_INTR :: reserved0 [31:04] */
#define BCHP_ESEC_GENERAL_ESEC_PCF_INTR_reserved0_MASK                  0xfffffff0u
#define BCHP_ESEC_GENERAL_ESEC_PCF_INTR_reserved0_SHIFT                 4

/* ESEC_GENERAL :: ESEC_PCF_INTR :: PER_PORT_STATUS [03:00] */
#define BCHP_ESEC_GENERAL_ESEC_PCF_INTR_PER_PORT_STATUS_MASK            0x0000000fu
#define BCHP_ESEC_GENERAL_ESEC_PCF_INTR_PER_PORT_STATUS_SHIFT           0
#define BCHP_ESEC_GENERAL_ESEC_PCF_INTR_PER_PORT_STATUS_DEFAULT         0

/***************************************************************************
 *ESEC_PDF_INTR -Egress input-control FIFO interrupt status Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_PDF_INTR :: reserved0 [31:04] */
#define BCHP_ESEC_GENERAL_ESEC_PDF_INTR_reserved0_MASK                  0xfffffff0u
#define BCHP_ESEC_GENERAL_ESEC_PDF_INTR_reserved0_SHIFT                 4

/* ESEC_GENERAL :: ESEC_PDF_INTR :: PER_PORT_STATUS [03:00] */
#define BCHP_ESEC_GENERAL_ESEC_PDF_INTR_PER_PORT_STATUS_MASK            0x0000000fu
#define BCHP_ESEC_GENERAL_ESEC_PDF_INTR_PER_PORT_STATUS_SHIFT           0
#define BCHP_ESEC_GENERAL_ESEC_PDF_INTR_PER_PORT_STATUS_DEFAULT         0

/***************************************************************************
 *ESEC_SC_MAP_ECC_STATUS -Egress SC MAP table ECC status Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_SC_MAP_ECC_STATUS :: reserved0 [31:11] */
#define BCHP_ESEC_GENERAL_ESEC_SC_MAP_ECC_STATUS_reserved0_MASK         0xfffff800u
#define BCHP_ESEC_GENERAL_ESEC_SC_MAP_ECC_STATUS_reserved0_SHIFT        11

/* ESEC_GENERAL :: ESEC_SC_MAP_ECC_STATUS :: ECC_ERR_ADDRESS [10:04] */
#define BCHP_ESEC_GENERAL_ESEC_SC_MAP_ECC_STATUS_ECC_ERR_ADDRESS_MASK   0x000007f0u
#define BCHP_ESEC_GENERAL_ESEC_SC_MAP_ECC_STATUS_ECC_ERR_ADDRESS_SHIFT  4
#define BCHP_ESEC_GENERAL_ESEC_SC_MAP_ECC_STATUS_ECC_ERR_ADDRESS_DEFAULT 0

/* ESEC_GENERAL :: ESEC_SC_MAP_ECC_STATUS :: RSVD [03:03] */
#define BCHP_ESEC_GENERAL_ESEC_SC_MAP_ECC_STATUS_RSVD_MASK              0x00000008u
#define BCHP_ESEC_GENERAL_ESEC_SC_MAP_ECC_STATUS_RSVD_SHIFT             3

/* ESEC_GENERAL :: ESEC_SC_MAP_ECC_STATUS :: MULTIPLE_ERR [02:02] */
#define BCHP_ESEC_GENERAL_ESEC_SC_MAP_ECC_STATUS_MULTIPLE_ERR_MASK      0x00000004u
#define BCHP_ESEC_GENERAL_ESEC_SC_MAP_ECC_STATUS_MULTIPLE_ERR_SHIFT     2
#define BCHP_ESEC_GENERAL_ESEC_SC_MAP_ECC_STATUS_MULTIPLE_ERR_DEFAULT   0

/* ESEC_GENERAL :: ESEC_SC_MAP_ECC_STATUS :: DOUBLE_BIT_ERR [01:01] */
#define BCHP_ESEC_GENERAL_ESEC_SC_MAP_ECC_STATUS_DOUBLE_BIT_ERR_MASK    0x00000002u
#define BCHP_ESEC_GENERAL_ESEC_SC_MAP_ECC_STATUS_DOUBLE_BIT_ERR_SHIFT   1
#define BCHP_ESEC_GENERAL_ESEC_SC_MAP_ECC_STATUS_DOUBLE_BIT_ERR_DEFAULT 0

/* ESEC_GENERAL :: ESEC_SC_MAP_ECC_STATUS :: SINGLE_BIT_ERR [00:00] */
#define BCHP_ESEC_GENERAL_ESEC_SC_MAP_ECC_STATUS_SINGLE_BIT_ERR_MASK    0x00000001u
#define BCHP_ESEC_GENERAL_ESEC_SC_MAP_ECC_STATUS_SINGLE_BIT_ERR_SHIFT   0
#define BCHP_ESEC_GENERAL_ESEC_SC_MAP_ECC_STATUS_SINGLE_BIT_ERR_DEFAULT 0

/***************************************************************************
 *ESEC_SER_SCAN_CONFIG - eparser Tcam Ser Engine config Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_SER_SCAN_CONFIG :: reserved0 [63:33] */
#define BCHP_ESEC_GENERAL_ESEC_SER_SCAN_CONFIG_reserved0_MASK          BCHP_UINT64_C(0xfffffffe, 0x00000000)
#define BCHP_ESEC_GENERAL_ESEC_SER_SCAN_CONFIG_reserved0_SHIFT         33

/* ESEC_GENERAL :: ESEC_SER_SCAN_CONFIG :: ENABLE [32:32] */
#define BCHP_ESEC_GENERAL_ESEC_SER_SCAN_CONFIG_ENABLE_MASK              BCHP_UINT64_C(0x00000001, 0x00000000)
#define BCHP_ESEC_GENERAL_ESEC_SER_SCAN_CONFIG_ENABLE_SHIFT             32
#define BCHP_ESEC_GENERAL_ESEC_SER_SCAN_CONFIG_ENABLE_DEFAULT           0

/* ESEC_GENERAL :: ESEC_SER_SCAN_CONFIG :: INTERVAL [31:00] */
#define BCHP_ESEC_GENERAL_ESEC_SER_SCAN_CONFIG_INTERVAL_MASK            BCHP_UINT64_C(0x00000000, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_SER_SCAN_CONFIG_INTERVAL_SHIFT           0
#define BCHP_ESEC_GENERAL_ESEC_SER_SCAN_CONFIG_INTERVAL_DEFAULT         0x3e8

/***************************************************************************
 *_ESEC_SER_SCAN_STATUS -eparser Tcam Ser Engine Status Register
 ***************************************************************************/
/* ESEC_GENERAL :: _ESEC_SER_SCAN_STATUS :: reserved0 [31:18] */
#define BCHP_ESEC_GENERAL__ESEC_SER_SCAN_STATUS_reserved0_MASK          0xfffc0000u
#define BCHP_ESEC_GENERAL__ESEC_SER_SCAN_STATUS_reserved0_SHIFT         18

/* ESEC_GENERAL :: _ESEC_SER_SCAN_STATUS :: DONE_CNT [17:02] */
#define BCHP_ESEC_GENERAL__ESEC_SER_SCAN_STATUS_DONE_CNT_MASK           0x0003fffcu
#define BCHP_ESEC_GENERAL__ESEC_SER_SCAN_STATUS_DONE_CNT_SHIFT          2
#define BCHP_ESEC_GENERAL__ESEC_SER_SCAN_STATUS_DONE_CNT_DEFAULT        0

/* ESEC_GENERAL :: _ESEC_SER_SCAN_STATUS :: TOO_LONG [01:01] */
#define BCHP_ESEC_GENERAL__ESEC_SER_SCAN_STATUS_TOO_LONG_MASK           0x00000002u
#define BCHP_ESEC_GENERAL__ESEC_SER_SCAN_STATUS_TOO_LONG_SHIFT          1
#define BCHP_ESEC_GENERAL__ESEC_SER_SCAN_STATUS_TOO_LONG_DEFAULT        0

/* ESEC_GENERAL :: _ESEC_SER_SCAN_STATUS :: IN_PROGRESS [00:00] */
#define BCHP_ESEC_GENERAL__ESEC_SER_SCAN_STATUS_IN_PROGRESS_MASK        0x00000001u
#define BCHP_ESEC_GENERAL__ESEC_SER_SCAN_STATUS_IN_PROGRESS_SHIFT       0
#define BCHP_ESEC_GENERAL__ESEC_SER_SCAN_STATUS_IN_PROGRESS_DEFAULT     0

/***************************************************************************
 *ESEC_SCTCAM_SER_STATUS - eparser SC TCAM Ser Status Register
 ***************************************************************************/
/* ESEC_GENERAL :: ESEC_SCTCAM_SER_STATUS :: reserved0 [63:50] */
#define BCHP_ESEC_GENERAL_ESEC_SCTCAM_SER_STATUS_reserved0_MASK         BCHP_UINT64_C(0xfffc0000, 0x00000000)
#define BCHP_ESEC_GENERAL_ESEC_SCTCAM_SER_STATUS_reserved0_SHIFT        50

/* ESEC_GENERAL :: ESEC_SCTCAM_SER_STATUS :: SER_BUS [49:00] */
#define BCHP_ESEC_GENERAL_ESEC_SCTCAM_SER_STATUS_SER_BUS_MASK           BCHP_UINT64_C(0x0003ffff, 0xffffffff)
#define BCHP_ESEC_GENERAL_ESEC_SCTCAM_SER_STATUS_SER_BUS_SHIFT          0
#define BCHP_ESEC_GENERAL_ESEC_SCTCAM_SER_STATUS_SER_BUS_DEFAULT        0

#endif /* #ifndef BCHP_ESEC_GENERAL_H__ */

/* End of File */
