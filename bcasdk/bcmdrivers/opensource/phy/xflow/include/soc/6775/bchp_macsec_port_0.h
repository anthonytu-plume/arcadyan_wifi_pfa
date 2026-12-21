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

#ifndef BCHP_MACSEC_PORT_0_H__
#define BCHP_MACSEC_PORT_0_H__

/***************************************************************************
 *MACSEC_PORT_0
 ***************************************************************************/
#define BCHP_MACSEC_PORT_0_MACSEC_CTRL              0x8a2a4804 /* [RW][32] MACsec control Register */
#define BCHP_MACSEC_PORT_0_MACSEC_ESEC_ISEC_STATUS  0x8a2a480c /* [RW][32] MACsec ESEC and ISEC status Register */

#define BCHP_MACSEC_PORT_0_MACSEC_CTRL_WIDTH                32 /* [RW][32] MACsec control Register */
#define BCHP_MACSEC_PORT_0_MACSEC_ESEC_ISEC_STATUS_WIDTH    32 /* [RW][32] MACsec ESEC and ISEC status Register */

/***************************************************************************
 *MACSEC_CTRL - MACsec control Register
 ***************************************************************************/
#define BCHP_MACSEC_PORT_0_MACSEC_CTRL_NUM_FLDS                     2
#define SOFT_RESET_fld                                              0
#define BYPASS_EN_fld                                               1
 
/* MACSEC_PORT_0 :: MACSEC_CTRL :: reserved0 [31:02] */
#define BCHP_MACSEC_PORT_0_MACSEC_CTRL_reserved0_MASK              0xfffffffcu
#define BCHP_MACSEC_PORT_0_MACSEC_CTRL_reserved0_SHIFT             2

/* MACSEC_PORT_0 :: MACSEC_CTRL :: SOFT_RESET [01:01] */
#define BCHP_MACSEC_PORT_0_MACSEC_CTRL_SOFT_RESET_MASK             0x00000002u
#define BCHP_MACSEC_PORT_0_MACSEC_CTRL_SOFT_RESET_SHIFT            1
#define BCHP_MACSEC_PORT_0_MACSEC_CTRL_SOFT_RESET_DEFAULT          0x00000001

/* MACSEC_PORT_0 :: MACSEC_CTRL :: BYPASS_EN [00:00] */
#define BCHP_MACSEC_PORT_0_MACSEC_CTRL_BYPASS_EN_MASK              0x00000001u
#define BCHP_MACSEC_PORT_0_MACSEC_CTRL_BYPASS_EN_SHIFT             0
#define BCHP_MACSEC_PORT_0_MACSEC_CTRL_BYPASS_EN_DEFAULT           0x00000001

/***************************************************************************
 *MACSEC_ESEC_ISEC_STATUS - MACsec ESEC and ISEC status Register
 ***************************************************************************/
#define BCHP_MACSEC_PORT_0_MACSEC_ESEC_ISEC_STATUS_NUM_FLDS        2
#define ISEC_STATUS_fld                                            0
#define ESEC_STATUS_fld                                            1

/* MACSEC_PORT_0 :: MACSEC_ESEC_ISEC_STATUS :: reserved0 [31:02] */
#define BCHP_MACSEC_PORT_0_MACSEC_ESEC_ISEC_STATUS_reserved0_MASK  0xfffffffcu
#define BCHP_MACSEC_PORT_0_MACSEC_ESEC_ISEC_STATUS_reserved0_SHIFT 2

/* MACSEC_PORT_0 :: MACSEC_ESEC_ISEC_STATUS :: ISEC_STATUS [01:01] */
#define BCHP_MACSEC_PORT_0_MACSEC_ESEC_ISEC_STATUS_ISEC_STATUS_MASK 0x00000002u
#define BCHP_MACSEC_PORT_0_MACSEC_ESEC_ISEC_STATUS_ISEC_STATUS_SHIFT 1
#define BCHP_MACSEC_PORT_0_MACSEC_ESEC_ISEC_STATUS_ISEC_STATUS_DEFAULT 0x00000000

/* MACSEC_PORT_0 :: MACSEC_ESEC_ISEC_STATUS :: ESEC_STATUS [00:00] */
#define BCHP_MACSEC_PORT_0_MACSEC_ESEC_ISEC_STATUS_ESEC_STATUS_MASK 0x00000001u
#define BCHP_MACSEC_PORT_0_MACSEC_ESEC_ISEC_STATUS_ESEC_STATUS_SHIFT 0
#define BCHP_MACSEC_PORT_0_MACSEC_ESEC_ISEC_STATUS_ESEC_STATUS_DEFAULT 0x00000000

#endif /* #ifndef BCHP_MACSEC_PORT_0_H__ */

/* End of File */
