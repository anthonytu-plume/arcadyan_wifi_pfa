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

#ifndef BCHP_ESEC_PORT_0_H__
#define BCHP_ESEC_PORT_0_H__

/***************************************************************************
 *ESEC_PORT_0
 ***************************************************************************/
#define BCHP_ESEC_PORT_0_ESEC_CONFIG             0x8a2a4004 /* [RW][32] Global 0 configuration Register */
#define BCHP_ESEC_PORT_0_ESEC_STATUS             0x8a2a400c /* [RW][32] Egress status Register */
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS         0x8a2a4014 /* [RW][32] Egress input-data FIFO status Register */
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS         0x8a2a401c /* [RW][32] Egress input-control FIFO status Register */
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS         0x8a2a4024 /* [RW][32] Egress output-data FIFO status Register */
#define BCHP_ESEC_PORT_0_ESEC_TAG_FIFO_STATUS    0x8a2a402c /* [RW][32] Egress tag-FIFO status Register */
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS     0x8a2a4034 /* [RW][32] Egress CW FIFO status Register */
#define BCHP_ESEC_PORT_0_ESEC_PCF_STATUS         0x8a2a403c /* [RW][32] Egress parser-control FIFO status Register */
#define BCHP_ESEC_PORT_0_ESEC_PDF_STATUS         0x8a2a4044 /* [RW][32] Egress parser-data FIFO status Register */
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL            0x8a2a404c /* [RW][32] Per-Port ESEC control Register */
#define BCHP_ESEC_PORT_0_ESEC_RUD_MGMT_RULE_CTRL 0x8a2a4054 /* [RW][32] Control register for the rules used in Rudimentry Management packet detection Register */
#define BCHP_ESEC_PORT_0_ESEC_SCTCAM_MIS         0x8a2a405c /* [RW][32] Default SCTCAM Miss Control Register */

#define BCHP_ESEC_PORT_0_ESEC_CONFIG_WIDTH          32 /* [RW][32] Global 0 configuration Register */
#define BCHP_ESEC_PORT_0_ESEC_STATUS_WIDTH          32 /* [RW][32] Egress status Register */
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_WIDTH      32 /* [RW][32] Egress input-data FIFO status Register */
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_WIDTH      32 /* [RW][32] Egress input-control FIFO status Register */
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_WIDTH      32 /* [RW][32] Egress output-data FIFO status Register */
#define BCHP_ESEC_PORT_0_ESEC_TAG_FIFO_STATUS_WIDTH 32 /* [RW][32] Egress tag-FIFO status Register */
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_WIDTH  32 /* [RW][32] Egress CW FIFO status Register */
#define BCHP_ESEC_PORT_0_ESEC_PCF_STATUS_WIDTH      32 /* [RW][32] Egress parser-control FIFO status Register */
#define BCHP_ESEC_PORT_0_ESEC_PDF_STATUS_WIDTH      32 /* [RW][32] Egress parser-data FIFO status Register */
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_WIDTH         32 /* [RW][32] Per-Port ESEC control Register */
#define BCHP_ESEC_PORT_0_ESEC_RUD_MGMT_RULE_CTRL_WIDTH 32 /* [RW][32] Control register for the rules used in Rudimentry Management packet detection Register */
#define BCHP_ESEC_PORT_0_ESEC_SCTCAM_MIS_WIDTH      32 /* [RW][32] Default SCTCAM Miss Control Register */

/***************************************************************************
 *ESEC_CONFIG - Global 0 configuration Register
 ***************************************************************************/
#define BCHP_ESEC_PORT_0_ESEC_CONFIG_NUM_FLDS   4

#define DROP_OR_FORWARD_BAD_SVTAG_PKTS_fld  0
#define EN_PORT_BASED_SC_fld                1
#define LAG_FAILOVER_EN_fld                 2
#define TX_THRESHOLD_fld                    3


/* ESEC_PORT_0 :: ESEC_CONFIG :: reserved0 [31:10] */
#define BCHP_ESEC_PORT_0_ESEC_CONFIG_reserved0_MASK                0xfffffc00u
#define BCHP_ESEC_PORT_0_ESEC_CONFIG_reserved0_SHIFT               10

/* ESEC_PORT_0 :: ESEC_CONFIG :: TX_THRESHOLD [09:03] */
#define BCHP_ESEC_PORT_0_ESEC_CONFIG_TX_THRESHOLD_MASK             0x000003f8u
#define BCHP_ESEC_PORT_0_ESEC_CONFIG_TX_THRESHOLD_SHIFT            3
#define BCHP_ESEC_PORT_0_ESEC_CONFIG_TX_THRESHOLD_DEFAULT          0x00000001

/* ESEC_PORT_0 :: ESEC_CONFIG :: LAG_FAILOVER_EN [02:02] */
#define BCHP_ESEC_PORT_0_ESEC_CONFIG_LAG_FAILOVER_EN_MASK          0x00000004u
#define BCHP_ESEC_PORT_0_ESEC_CONFIG_LAG_FAILOVER_EN_SHIFT         2
#define BCHP_ESEC_PORT_0_ESEC_CONFIG_LAG_FAILOVER_EN_DEFAULT       0x00000001

/* ESEC_PORT_0 :: ESEC_CONFIG :: EN_PORT_BASED_SC [01:01] */
#define BCHP_ESEC_PORT_0_ESEC_CONFIG_EN_PORT_BASED_SC_MASK         0x00000002u
#define BCHP_ESEC_PORT_0_ESEC_CONFIG_EN_PORT_BASED_SC_SHIFT        1
#define BCHP_ESEC_PORT_0_ESEC_CONFIG_EN_PORT_BASED_SC_DEFAULT      0x00000000

/* ESEC_PORT_0 :: ESEC_CONFIG :: DROP_OR_FORWARD_BAD_SVTAG_PKTS [00:00] */
#define BCHP_ESEC_PORT_0_ESEC_CONFIG_DROP_OR_FORWARD_BAD_SVTAG_PKTS_MASK 0x00000001u
#define BCHP_ESEC_PORT_0_ESEC_CONFIG_DROP_OR_FORWARD_BAD_SVTAG_PKTS_SHIFT 0
#define BCHP_ESEC_PORT_0_ESEC_CONFIG_DROP_OR_FORWARD_BAD_SVTAG_PKTS_DEFAULT 0x00000000

/***************************************************************************
 *ESEC_STATUS - Egress status Register
 ***************************************************************************/
#define BCHP_ESEC_PORT_0_ESEC_STATUS_NUM_FLDS   1
#define LAG_FAILOVER_STATUS_fld                 0

/* ESEC_PORT_0 :: ESEC_STATUS :: reserved0 [31:01] */
#define BCHP_ESEC_PORT_0_ESEC_STATUS_reserved0_MASK                0xfffffffeu
#define BCHP_ESEC_PORT_0_ESEC_STATUS_reserved0_SHIFT               1

/* ESEC_PORT_0 :: ESEC_STATUS :: LAG_FAILOVER_STATUS [00:00] */
#define BCHP_ESEC_PORT_0_ESEC_STATUS_LAG_FAILOVER_STATUS_MASK      0x00000001u
#define BCHP_ESEC_PORT_0_ESEC_STATUS_LAG_FAILOVER_STATUS_SHIFT     0
#define BCHP_ESEC_PORT_0_ESEC_STATUS_LAG_FAILOVER_STATUS_DEFAULT   0x00000000

/***************************************************************************
 *ESEC_IDF_STATUS - Egress input-data FIFO status Register
 ***************************************************************************/
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_NUM_FLDS   6
#define SINGLE_BIT_ERR_fld                          0
#define DOUBLE_BIT_ERR_fld                          1
#define OVERFLOW_fld                                2
#define EMPTY_fld                                   3
#define CELL_REQ_CNT_fld                            4 
#define CELL_CNT_fld                                5 

/* ESEC_PORT_0 :: ESEC_IDF_STATUS :: reserved0 [31:22] */
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_reserved0_MASK            0xffc00000u
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_reserved0_SHIFT           22

/* ESEC_PORT_0 :: ESEC_IDF_STATUS :: CELL_CNT [21:13] */
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_CELL_CNT_MASK             0x003fe000u
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_CELL_CNT_SHIFT            13
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_CELL_CNT_DEFAULT          0x00000000

/* ESEC_PORT_0 :: ESEC_IDF_STATUS :: CELL_REQ_CNT [12:04] */
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_CELL_REQ_CNT_MASK         0x00001ff0u
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_CELL_REQ_CNT_SHIFT        4
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_CELL_REQ_CNT_DEFAULT      0x00000000

/* ESEC_PORT_0 :: ESEC_IDF_STATUS :: EMPTY [03:03] */
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_EMPTY_MASK                0x00000008u
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_EMPTY_SHIFT               3
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_EMPTY_DEFAULT             0x00000001

/* ESEC_PORT_0 :: ESEC_IDF_STATUS :: OVERFLOW [02:02] */
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_OVERFLOW_MASK             0x00000004u
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_OVERFLOW_SHIFT            2
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_OVERFLOW_DEFAULT          0x00000000

/* ESEC_PORT_0 :: ESEC_IDF_STATUS :: DOUBLE_BIT_ERR [01:01] */
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_DOUBLE_BIT_ERR_MASK       0x00000002u
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_DOUBLE_BIT_ERR_SHIFT      1
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_DOUBLE_BIT_ERR_DEFAULT    0x00000000

/* ESEC_PORT_0 :: ESEC_IDF_STATUS :: SINGLE_BIT_ERR [00:00] */
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_SINGLE_BIT_ERR_MASK       0x00000001u
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_SINGLE_BIT_ERR_SHIFT      0
#define BCHP_ESEC_PORT_0_ESEC_IDF_STATUS_SINGLE_BIT_ERR_DEFAULT    0x00000000

/***************************************************************************
 *ESEC_ICF_STATUS - Egress input-control FIFO status Register
 ***************************************************************************/
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_NUM_FLDS   5
#define ICF_CELL_CNT_fld                            4

/* ESEC_PORT_0 :: ESEC_ICF_STATUS :: reserved0 [31:13] */
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_reserved0_MASK            0xffffe000u
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_reserved0_SHIFT           13

/* ESEC_PORT_0 :: ESEC_ICF_STATUS :: CELL_CNT [12:04] */
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_CELL_CNT_MASK             0x00001ff0u
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_CELL_CNT_SHIFT            4
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_CELL_CNT_DEFAULT          0x00000000

/* ESEC_PORT_0 :: ESEC_ICF_STATUS :: EMPTY [03:03] */
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_EMPTY_MASK                0x00000008u
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_EMPTY_SHIFT               3
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_EMPTY_DEFAULT             0x00000001

/* ESEC_PORT_0 :: ESEC_ICF_STATUS :: OVERFLOW [02:02] */
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_OVERFLOW_MASK             0x00000004u
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_OVERFLOW_SHIFT            2
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_OVERFLOW_DEFAULT          0x00000000

/* ESEC_PORT_0 :: ESEC_ICF_STATUS :: DOUBLE_BIT_ERR [01:01] */
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_DOUBLE_BIT_ERR_MASK       0x00000002u
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_DOUBLE_BIT_ERR_SHIFT      1
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_DOUBLE_BIT_ERR_DEFAULT    0x00000000

/* ESEC_PORT_0 :: ESEC_ICF_STATUS :: SINGLE_BIT_ERR [00:00] */
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_SINGLE_BIT_ERR_MASK       0x00000001u
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_SINGLE_BIT_ERR_SHIFT      0
#define BCHP_ESEC_PORT_0_ESEC_ICF_STATUS_SINGLE_BIT_ERR_DEFAULT    0x00000000

/***************************************************************************
 *ESEC_ODF_STATUS - Egress output-data FIFO status Register
 ***************************************************************************/
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_NUM_FLDS   7
#define CREDIT_RESIDUE_fld                          6

/* ESEC_PORT_0 :: ESEC_ODF_STATUS :: reserved0 [31:23] */
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_reserved0_MASK            0xff800000u
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_reserved0_SHIFT           23

/* ESEC_PORT_0 :: ESEC_ODF_STATUS :: CREDIT_RESIDUE [22:20] */
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_CREDIT_RESIDUE_MASK       0x00700000u
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_CREDIT_RESIDUE_SHIFT      20
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_CREDIT_RESIDUE_DEFAULT    0x00000000

/* ESEC_PORT_0 :: ESEC_ODF_STATUS :: CELL_CNT [19:12] */
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_CELL_CNT_MASK             0x000ff000u
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_CELL_CNT_SHIFT            12
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_CELL_CNT_DEFAULT          0x00000000

/* ESEC_PORT_0 :: ESEC_ODF_STATUS :: CELL_REQ_CNT [11:04] */
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_CELL_REQ_CNT_MASK         0x00000ff0u
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_CELL_REQ_CNT_SHIFT        4
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_CELL_REQ_CNT_DEFAULT      0x00000000

/* ESEC_PORT_0 :: ESEC_ODF_STATUS :: EMPTY [03:03] */
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_EMPTY_MASK                0x00000008u
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_EMPTY_SHIFT               3
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_EMPTY_DEFAULT             0x00000001

/* ESEC_PORT_0 :: ESEC_ODF_STATUS :: OVERFLOW [02:02] */
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_OVERFLOW_MASK             0x00000004u
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_OVERFLOW_SHIFT            2
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_OVERFLOW_DEFAULT          0x00000000

/* ESEC_PORT_0 :: ESEC_ODF_STATUS :: DOUBLE_BIT_ERR [01:01] */
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_DOUBLE_BIT_ERR_MASK       0x00000002u
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_DOUBLE_BIT_ERR_SHIFT      1
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_DOUBLE_BIT_ERR_DEFAULT    0x00000000

/* ESEC_PORT_0 :: ESEC_ODF_STATUS :: SINGLE_BIT_ERR [00:00] */
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_SINGLE_BIT_ERR_MASK       0x00000001u
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_SINGLE_BIT_ERR_SHIFT      0
#define BCHP_ESEC_PORT_0_ESEC_ODF_STATUS_SINGLE_BIT_ERR_DEFAULT    0x00000000

/***************************************************************************
 *ESEC_TAG_FIFO_STATUS - Egress tag-FIFO status Register
 ***************************************************************************/
#define BCHP_ESEC_PORT_0_ESEC_TAG_FIFO_STATUS_NUM_FLDS   4

/* ESEC_PORT_0 :: ESEC_TAG_FIFO_STATUS :: reserved0 [31:04] */
#define BCHP_ESEC_PORT_0_ESEC_TAG_FIFO_STATUS_reserved0_MASK       0xfffffff0u
#define BCHP_ESEC_PORT_0_ESEC_TAG_FIFO_STATUS_reserved0_SHIFT      4

/* ESEC_PORT_0 :: ESEC_TAG_FIFO_STATUS :: EMPTY [03:03] */
#define BCHP_ESEC_PORT_0_ESEC_TAG_FIFO_STATUS_EMPTY_MASK           0x00000008u
#define BCHP_ESEC_PORT_0_ESEC_TAG_FIFO_STATUS_EMPTY_SHIFT          3
#define BCHP_ESEC_PORT_0_ESEC_TAG_FIFO_STATUS_EMPTY_DEFAULT        0x00000001

/* ESEC_PORT_0 :: ESEC_TAG_FIFO_STATUS :: OVERFLOW [02:02] */
#define BCHP_ESEC_PORT_0_ESEC_TAG_FIFO_STATUS_OVERFLOW_MASK        0x00000004u
#define BCHP_ESEC_PORT_0_ESEC_TAG_FIFO_STATUS_OVERFLOW_SHIFT       2
#define BCHP_ESEC_PORT_0_ESEC_TAG_FIFO_STATUS_OVERFLOW_DEFAULT     0x00000000

/* ESEC_PORT_0 :: ESEC_TAG_FIFO_STATUS :: DOUBLE_BIT_ERR [01:01] */
#define BCHP_ESEC_PORT_0_ESEC_TAG_FIFO_STATUS_DOUBLE_BIT_ERR_MASK  0x00000002u
#define BCHP_ESEC_PORT_0_ESEC_TAG_FIFO_STATUS_DOUBLE_BIT_ERR_SHIFT 1
#define BCHP_ESEC_PORT_0_ESEC_TAG_FIFO_STATUS_DOUBLE_BIT_ERR_DEFAULT 0x00000000

/* ESEC_PORT_0 :: ESEC_TAG_FIFO_STATUS :: SINGLE_BIT_ERR [00:00] */
#define BCHP_ESEC_PORT_0_ESEC_TAG_FIFO_STATUS_SINGLE_BIT_ERR_MASK  0x00000001u
#define BCHP_ESEC_PORT_0_ESEC_TAG_FIFO_STATUS_SINGLE_BIT_ERR_SHIFT 0
#define BCHP_ESEC_PORT_0_ESEC_TAG_FIFO_STATUS_SINGLE_BIT_ERR_DEFAULT 0x00000000

/***************************************************************************
 *ESEC_CW_FIFO_STATUS - Egress CW FIFO status Register
 ***************************************************************************/
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_NUM_FLDS   7

/* ESEC_PORT_0 :: ESEC_CW_FIFO_STATUS :: reserved0 [31:13] */
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_reserved0_MASK        0xffffe000u
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_reserved0_SHIFT       13

/* ESEC_PORT_0 :: ESEC_CW_FIFO_STATUS :: CREDIT_RESIDUE [12:12] */
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_CREDIT_RESIDUE_MASK   0x00001000u
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_CREDIT_RESIDUE_SHIFT  12
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_CREDIT_RESIDUE_DEFAULT 0x00000000

/* ESEC_PORT_0 :: ESEC_CW_FIFO_STATUS :: CELL_CNT [11:08] */
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_CELL_CNT_MASK         0x00000f00u
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_CELL_CNT_SHIFT        8
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_CELL_CNT_DEFAULT      0x00000000

/* ESEC_PORT_0 :: ESEC_CW_FIFO_STATUS :: CELL_REQ_CNT [07:04] */
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_CELL_REQ_CNT_MASK     0x000000f0u
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_CELL_REQ_CNT_SHIFT    4
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_CELL_REQ_CNT_DEFAULT  0x00000000

/* ESEC_PORT_0 :: ESEC_CW_FIFO_STATUS :: EMPTY [03:03] */
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_EMPTY_MASK            0x00000008u
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_EMPTY_SHIFT           3
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_EMPTY_DEFAULT         0x00000001

/* ESEC_PORT_0 :: ESEC_CW_FIFO_STATUS :: OVERFLOW [02:02] */
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_OVERFLOW_MASK         0x00000004u
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_OVERFLOW_SHIFT        2
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_OVERFLOW_DEFAULT      0x00000000

/* ESEC_PORT_0 :: ESEC_CW_FIFO_STATUS :: DOUBLE_BIT_ERR [01:01] */
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_DOUBLE_BIT_ERR_MASK   0x00000002u
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_DOUBLE_BIT_ERR_SHIFT  1
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_DOUBLE_BIT_ERR_DEFAULT 0x00000000

/* ESEC_PORT_0 :: ESEC_CW_FIFO_STATUS :: SINGLE_BIT_ERR [00:00] */
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_SINGLE_BIT_ERR_MASK   0x00000001u
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_SINGLE_BIT_ERR_SHIFT  0
#define BCHP_ESEC_PORT_0_ESEC_CW_FIFO_STATUS_SINGLE_BIT_ERR_DEFAULT 0x00000000

/***************************************************************************
 *ESEC_PCF_FIFO_STATUS - Egress parser-control FIFO status Register
 ***************************************************************************/
#define BCHP_ESEC_PORT_0_ESEC_PCF_FIFO_STATUS_NUM_FLDS   6

/* ESEC_PORT_0 :: ESEC_PCF_FIFO_STATUS :: reserved0 [31:11] */
#define BCHP_ESEC_PORT_0_ESEC_PCF_FIFO_STATUS_reserved0_MASK        0xfffff800u
#define BCHP_ESEC_PORT_0_ESEC_PCF_FIFO_STATUS_reserved0_SHIFT       11

/* ESEC_PORT_0 :: ESEC_PCF_FIFO_STATUS :: CELL_CNT [10:04] */
#define BCHP_ESEC_PORT_0_ESEC_PCF_FIFO_STATUS_CELL_CNT_MASK         0x000007f0u
#define BCHP_ESEC_PORT_0_ESEC_PCF_FIFO_STATUS_CELL_CNT_SHIFT        4
#define BCHP_ESEC_PORT_0_ESEC_PCF_FIFO_STATUS_CELL_CNT_DEFAULT      0x00000000

/* ESEC_PORT_0 :: ESEC_PCF_FIFO_STATUS :: EMPTY [03:03] */
#define BCHP_ESEC_PORT_0_ESEC_PCF_FIFO_STATUS_EMPTY_MASK            0x00000008u
#define BCHP_ESEC_PORT_0_ESEC_PCF_FIFO_STATUS_EMPTY_SHIFT           3
#define BCHP_ESEC_PORT_0_ESEC_PCF_FIFO_STATUS_EMPTY_DEFAULT         0x00000001

/* ESEC_PORT_0 :: ESEC_PCF_FIFO_STATUS :: OVERFLOW [02:02] */
#define BCHP_ESEC_PORT_0_ESEC_PCF_FIFO_STATUS_OVERFLOW_MASK         0x00000004u
#define BCHP_ESEC_PORT_0_ESEC_PCF_FIFO_STATUS_OVERFLOW_SHIFT        2
#define BCHP_ESEC_PORT_0_ESEC_PCF_FIFO_STATUS_OVERFLOW_DEFAULT      0x00000000

/* ESEC_PORT_0 :: ESEC_PCF_FIFO_STATUS :: DOUBLE_BIT_ERR [01:01] */
#define BCHP_ESEC_PORT_0_ESEC_PCF_FIFO_STATUS_DOUBLE_BIT_ERR_MASK   0x00000002u
#define BCHP_ESEC_PORT_0_ESEC_PCF_FIFO_STATUS_DOUBLE_BIT_ERR_SHIFT  1
#define BCHP_ESEC_PORT_0_ESEC_PCF_FIFO_STATUS_DOUBLE_BIT_ERR_DEFAULT 0x00000000

/* ESEC_PORT_0 :: ESEC_PCF_FIFO_STATUS :: SINGLE_BIT_ERR [00:00] */
#define BCHP_ESEC_PORT_0_ESEC_PCF_FIFO_STATUS_SINGLE_BIT_ERR_MASK   0x00000001u
#define BCHP_ESEC_PORT_0_ESEC_PCF_FIFO_STATUS_SINGLE_BIT_ERR_SHIFT  0
#define BCHP_ESEC_PORT_0_ESEC_PCF_FIFO_STATUS_SINGLE_BIT_ERR_DEFAULT 0x00000000

/***************************************************************************
 *ESEC_PDF_FIFO_STATUS - Egress parser-data FIFO status Register
 ***************************************************************************/
#define BCHP_ESEC_PORT_0_ESEC_PDF_FIFO_STATUS_NUM_FLDS   6

/* ESEC_PORT_0 :: ESEC_PDF_FIFO_STATUS :: reserved0 [31:13] */
#define BCHP_ESEC_PORT_0_ESEC_PDF_FIFO_STATUS_reserved0_MASK        0xffffe000u
#define BCHP_ESEC_PORT_0_ESEC_PDF_FIFO_STATUS_reserved0_SHIFT       13

/* ESEC_PORT_0 :: ESEC_PDF_FIFO_STATUS :: CELL_CNT [12:04] */
#define BCHP_ESEC_PORT_0_ESEC_PDF_FIFO_STATUS_CELL_CNT_MASK         0x00001ff0u
#define BCHP_ESEC_PORT_0_ESEC_PDF_FIFO_STATUS_CELL_CNT_SHIFT        4
#define BCHP_ESEC_PORT_0_ESEC_PDF_FIFO_STATUS_CELL_CNT_DEFAULT      0x00000000

/* ESEC_PORT_0 :: ESEC_PDF_FIFO_STATUS :: EMPTY [03:03] */
#define BCHP_ESEC_PORT_0_ESEC_PDF_FIFO_STATUS_EMPTY_MASK            0x00000008u
#define BCHP_ESEC_PORT_0_ESEC_PDF_FIFO_STATUS_EMPTY_SHIFT           3
#define BCHP_ESEC_PORT_0_ESEC_PDF_FIFO_STATUS_EMPTY_DEFAULT         0x00000001

/* ESEC_PORT_0 :: ESEC_PDF_FIFO_STATUS :: OVERFLOW [02:02] */
#define BCHP_ESEC_PORT_0_ESEC_PDF_FIFO_STATUS_OVERFLOW_MASK         0x00000004u
#define BCHP_ESEC_PORT_0_ESEC_PDF_FIFO_STATUS_OVERFLOW_SHIFT        2
#define BCHP_ESEC_PORT_0_ESEC_PDF_FIFO_STATUS_OVERFLOW_DEFAULT      0x00000000

/* ESEC_PORT_0 :: ESEC_PDF_FIFO_STATUS :: DOUBLE_BIT_ERR [01:01] */
#define BCHP_ESEC_PORT_0_ESEC_PDF_FIFO_STATUS_DOUBLE_BIT_ERR_MASK    0x00000002u
#define BCHP_ESEC_PORT_0_ESEC_PDF_FIFO_STATUS_DOUBLE_BIT_ERR_SHIFT   1
#define BCHP_ESEC_PORT_0_ESEC_PDF_FIFO_STATUS_DOUBLE_BIT_ERR_DEFAULT 0x00000000

/* ESEC_PORT_0 :: ESEC_PDF_FIFO_STATUS :: SINGLE_BIT_ERR [00:00] */
#define BCHP_ESEC_PORT_0_ESEC_PDF_FIFO_STATUS_SINGLE_BIT_ERR_MASK    0x00000001u
#define BCHP_ESEC_PORT_0_ESEC_PDF_FIFO_STATUS_SINGLE_BIT_ERR_SHIFT   0
#define BCHP_ESEC_PORT_0_ESEC_PDF_FIFO_STATUS_SINGLE_BIT_ERR_DEFAULT 0x00000000

/***************************************************************************
 *ESEC_PP_CTRL - Per-Port ESEC control Register
 ***************************************************************************/
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_NUM_FLDS   15

/* ESEC_PORT_0 :: ESEC_PP_CTRL :: reserved0 [31:25] */
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_reserved0_MASK        0xfe000000u
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_reserved0_SHIFT       25

/* ESEC_PORT_0 :: ESEC_PP_CTRL :: SECTAG_ETYPE_SEL [24:23] */
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_SECTAG_ETYPE_SEL_MASK         0x01800000u
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_SECTAG_ETYPE_SEL_SHIFT        23
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_SECTAG_ETYPE_SEL_DEFAULT      0x00000000

/* ESEC_PORT_0 :: ESEC_PP_CTRL :: PTP_MATCH_RULE_EN [22:19] */
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_PTP_MATCH_RULE_EN_MASK        0x00780000u
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_PTP_MATCH_RULE_EN_SHIFT       19
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_PTP_MATCH_RULE_EN_DEFAULT     0x00000000

/* ESEC_PORT_0 :: ESEC_PP_CTRL :: VXLAN_IPV6_W_UDP_SPTCAM_UDF_PAYLD_SEL [18:18] */
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_VXLAN_IPV6_W_UDP_SPTCAM_UDF_PAYLD_SEL_MASK            0x00040000u
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_VXLAN_IPV6_W_UDP_SPTCAM_UDF_PAYLD_SEL_SHIFT           18
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_VXLAN_IPV6_W_UDP_SPTCAM_UDF_PAYLD_SEL_DEFAULT         0x00000000

/* ESEC_PORT_0 :: ESEC_PP_CTRL :: PTP_DEST_PORT_EN [17:17] */
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_PTP_DEST_PORT_EN_MASK         0x00020000u
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_PTP_DEST_PORT_EN_SHIFT        17
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_PTP_DEST_PORT_EN_DEFAULT      0x00000000

/* ESEC_PORT_0 :: ESEC_PP_CTRL :: TCP_PROTO_EN [16:16] */
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_TCP_PROTO_EN_MASK             0x00010000u
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_TCP_PROTO_EN_SHIFT            16
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_TCP_PROTO_EN_DEFAULT          0x00000000

/* ESEC_PORT_0 :: ESEC_PP_CTRL :: UDP_PROTO_EN [15:15] */
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_UDP_PROTO_EN_MASK             0x00008000u
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_UDP_PROTO_EN_SHIFT            15
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_UDP_PROTO_EN_DEFAULT          0x00000000

/* ESEC_PORT_0 :: ESEC_PP_CTRL :: PE_ETYPE_EN [14:14] */
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_PE_ETYPE_EN_MASK              0x00004000u
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_PE_ETYPE_EN_SHIFT             14
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_PE_ETYPE_EN_DEFAULT           0x00000000

/* ESEC_PORT_0 :: ESEC_PP_CTRL :: NIV_ETYPE_EN [13:13] */
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_NIV_ETYPE_EN_MASK             0x00002000u
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_NIV_ETYPE_EN_SHIFT            13
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_NIV_ETYPE_EN_DEFAULT          0x00000000

/* ESEC_PORT_0 :: ESEC_PP_CTRL :: PTP_ETYPE_EN [12:12] */
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_PTP_ETYPE_EN_MASK             0x00001000u
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_PTP_ETYPE_EN_SHIFT            12
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_PTP_ETYPE_EN_DEFAULT          0x00000000

/* ESEC_PORT_0 :: ESEC_PP_CTRL :: IPV6_ETYPE_EN [11:11] */
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_IPV6_ETYPE_EN_MASK            0x00000800u
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_IPV6_ETYPE_EN_SHIFT           11
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_IPV6_ETYPE_EN_DEFAULT         0x00000000

/* ESEC_PORT_0 :: ESEC_PP_CTRL :: IPV4_ETYPE_EN [10:10] */
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_IPV4_ETYPE_EN_MASK            0x00000400u
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_IPV4_ETYPE_EN_SHIFT           10
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_IPV4_ETYPE_EN_DEFAULT         0x00000000

/* ESEC_PORT_0 :: ESEC_PP_CTRL :: PBB_EN [09:09] */
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_PBB_EN_MASK                   0x00000200u
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_PBB_EN_SHIFT                  9
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_PBB_EN_DEFAULT                0x00000000

/* ESEC_PORT_0 :: ESEC_PP_CTRL :: MPLS_ETYPE_EN [08:05] */
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_MPLS_ETYPE_EN_MASK            0x000001e0u
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_MPLS_ETYPE_EN_SHIFT           5
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_MPLS_ETYPE_EN_DEFAULT         0x00000000

/* ESEC_PORT_0 :: ESEC_PP_CTRL :: TPID_EN [04:00] */
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_TPID_EN_MASK                  0x0000001fu
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_TPID_EN_SHIFT                 0
#define BCHP_ESEC_PORT_0_ESEC_PP_CTRL_TPID_EN_DEFAULT               0x00000000

/***************************************************************************
 *ESEC_RUD_MGMT_RULE_CTRL - Control register for the rules used in Rudimentry Management packet detection Register
 ***************************************************************************/
#define BCHP_ESEC_PORT_0_ESEC_RUD_MGMT_RULE_CTRL_NUM_FLDS   3

/* ESEC_PORT_0 :: ESEC_RUD_MGMT_RULE_CTRL :: reserved0 [31:29] */
#define BCHP_ESEC_PORT_0_ESEC_RUD_MGMT_RULE_CTRL_reserved0_MASK     0xe0000000u
#define BCHP_ESEC_PORT_0_ESEC_RUD_MGMT_RULE_CTRL_reserved0_SHIFT    29

/* ESEC_PORT_0 :: ESEC_RUD_MGMT_RULE_CTRL :: RULE_SC_IDX [28:23] */
#define BCHP_ESEC_PORT_0_ESEC_RUD_MGMT_RULE_CTRL_RULE_SC_IDX_MASK   0x1f800000u
#define BCHP_ESEC_PORT_0_ESEC_RUD_MGMT_RULE_CTRL_RULE_SC_IDX_SHIFT  23
#define BCHP_ESEC_PORT_0_ESEC_RUD_MGMT_RULE_CTRL_RULE_SC_IDX_DEFAULT 0x00000000

/* ESEC_PORT_0 :: ESEC_RUD_MGMT_RULE_CTRL :: RULE_EN [22:00] */
#define BCHP_ESEC_PORT_0_ESEC_RUD_MGMT_RULE_CTRL_RULE_EN_MASK       0x007fffffu
#define BCHP_ESEC_PORT_0_ESEC_RUD_MGMT_RULE_CTRL_RULE_EN_SHIFT      0
#define BCHP_ESEC_PORT_0_ESEC_RUD_MGMT_RULE_CTRL_RULE_EN_DEFAULT    0x00000000

/***************************************************************************
 *ESEC_SCTCAM_MIS - Control register for the rules used in Rudimentry Management packet detection Register
 ***************************************************************************/
#define BCHP_ESEC_PORT_0_ESEC_SCTCAM_MIS_NUM_FLDS   3

/* ESEC_PORT_0 :: ESEC_SCTCAM_MIS :: reserved0 [31:08] */
#define BCHP_ESEC_PORT_0_ESEC_SCTCAM_MIS_reserved0_MASK     0xffffff00u
#define BCHP_ESEC_PORT_0_ESEC_SCTCAM_MIS_reserved0_SHIFT    8

/* ESEC_PORT_0 :: ESEC_SCTCAM_MIS :: PKT_TYPE_SCTCAM_MIS [07:06] */
#define BCHP_ESEC_PORT_0_ESEC_SCTCAM_MIS_PKT_TYPE_SCTCAM_MIS_MASK   0x000000c0u
#define BCHP_ESEC_PORT_0_ESEC_SCTCAM_MIS_PKT_TYPE_SCTCAM_MIS_SHIFT  6
#define BCHP_ESEC_PORT_0_ESEC_SCTCAM_MIS_PKT_TYPE_SCTCAM_MIS_DEFAULT 0x00000000

/* ESEC_PORT_0 :: ESEC_SCTCAM_MIS :: SC_IDX_SCTCAM_MIS [05:00] */
#define BCHP_ESEC_PORT_0_ESEC_SCTCAM_MIS_SC_IDX_SCTCAM_MIS_MASK       0x0000003fu
#define BCHP_ESEC_PORT_0_ESEC_SCTCAM_MIS_SC_IDX_SCTCAM_MIS_SHIFT      0
#define BCHP_ESEC_PORT_0_ESEC_SCTCAM_MIS_SC_IDX_SCTCAM_MIS_DEFAULT    0x00000000

#endif /* #ifndef BCHP_ESEC_PORT_0_H__ */

/* End of File */
