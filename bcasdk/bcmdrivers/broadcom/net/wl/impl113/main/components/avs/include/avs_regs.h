/*
 * Adaptive Voltage Scaling
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: avs_regs.h 874425 2026-06-17 02:46:48Z $
 */

/* This is the set of registers definitions used by this code */

#ifndef _REGS_H_
#define _REGS_H_

/* from: bchp_common.h */
#define BCHP_AVS_UART_REG_START                            0x28020000
#define BCHP_AVS_PMB_S_000_REG_START_16NM                  0x28025000
#define BCHP_AVS_PMB_S_001_REG_START_16NM                  0x28025080

#define BCHP_AVS_HW_MNTR_SW_CONTROLS                   0x28022000 /* Software control command registers for AVS */
#define BCHP_AVS_HW_MNTR_SW_MEASUREMENT_UNIT_BUSY      0x28022004 /* Indicate measurement unit is busy and SW should not de-assert sw_takeover while this is asserted */
#define BCHP_AVS_HW_MNTR_MEASUREMENTS_INIT_PVT_MNTR    0x28022008 /* Software to reset the pvt monitors measurements' valid bits in RO registers */
#define BCHP_AVS_HW_MNTR_MEASUREMENTS_INIT_CEN_ROSC_0  0x2802200c /* Software to reset the central roscs measurements' valid bits in RO registers */
#define BCHP_AVS_HW_MNTR_MEASUREMENTS_INIT_CEN_ROSC_1  0x28022010 /* Software to reset the central roscs measurements' valid bits in RO registers */
#define BCHP_AVS_HW_MNTR_SEQUENCER_INIT                0x28022038 /* Initialize the sensor sequencer */
#define BCHP_AVS_HW_MNTR_SEQUENCER_MASK_PVT_MNTR       0x2802203c /* Indicate which PVT Monitor measurements should  be masked(skipped) in the measurement sequence */
#define BCHP_AVS_HW_MNTR_SEQUENCER_MASK_CEN_ROSC_0     0x28022040 /* Indicate which central ring oscillators should  be masked(skipped) in the measurement sequence */
#define BCHP_AVS_HW_MNTR_SEQUENCER_MASK_CEN_ROSC_1     0x28022044 /* Indicate which central ring oscillators should  be masked(skipped) in the measurement sequence */
#define BCHP_AVS_HW_MNTR_ENABLE_DEFAULT_CEN_ROSC_0     0x2802206c /* Enabling/Disabling of central ring oscillators */
#define BCHP_AVS_HW_MNTR_ENABLE_DEFAULT_CEN_ROSC_1     0x28022070 /* Enabling/Disabling of central ring oscillators */
#define BCHP_AVS_HW_MNTR_ROSC_MEASUREMENT_TIME_CONTROL 0x28022074 /* Control the time taken for a rosc/pwd measurement */
#define BCHP_AVS_HW_MNTR_ROSC_COUNTING_MODE            0x28022078 /* Control the counting event for rosc signal counter */
#define BCHP_AVS_HW_MNTR_SW_CONTROLS_sw_sensor_idx_SHIFT           8
#define BCHP_AVS_HW_MNTR_SW_CONTROLS_sw_do_measure_MASK            0x00000002
#define BCHP_AVS_HW_MNTR_SW_CONTROLS_sw_takeover_MASK              0x00000001
#define BCHP_AVS_HW_MNTR_SW_MEASUREMENT_UNIT_BUSY_busy_MASK        0x00000001
#define BCHP_AVS_HW_MNTR_MEASUREMENTS_INIT_PVT_MNTR_m_init_pvt_mntr_MASK 0x000000ff
#define BCHP_AVS_HW_MNTR_MEASUREMENTS_INIT_CEN_ROSC_0_m_init_cen_rosc_MASK 0xffffffff
#define BCHP_AVS_HW_MNTR_MEASUREMENTS_INIT_CEN_ROSC_1_m_init_cen_rosc_MASK 0x0000000f
#define BCHP_AVS_HW_MNTR_ENABLE_DEFAULT_CEN_ROSC_0_cen_rosc_enable_default_MASK 0xffffffff
#define BCHP_AVS_HW_MNTR_ENABLE_DEFAULT_CEN_ROSC_1_cen_rosc_enable_default_MASK 0x0000000f

#define BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_RO_EN_S		0x00000001 /* Ring Oscillator Enable */
#define BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_RO_EN_H		0x00000002 /* Ring Oscillator Enable */
#define BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_ECTR_EN_S		0x00000004 /* Event Counter Enable */
#define BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_ECTR_EN_H		0x00000008 /* Event Counter Enable */
#define BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_THRSH_EN_S		0x00000010 /* Threshold Enable */
#define BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_THRSH_EN_H		0x00000020 /* Threshold Enable */
#define BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_CONTINUOUS_S	0x00000040 /* Continuous Count Mode Enable */
#define BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_CONTINUOUS_H	0x00000080 /* Continuous Count Mode Enable */
#define BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_TEST_INTERVAL_MASK	0xffff0080
#define BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_TEST_INTERVAL_SHIFT	16
#define BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_VALID_S		0x00001000
#define BCHP_AVS_PMB_S_000_AVS_ROSC_CONTROL_VALID_H		0x00004000

#define BCHP_AVS_PMB_S_000_AVS_ROSC_COUNT_COUNT_H_MASK             0xffff0000
#define BCHP_AVS_PMB_S_000_AVS_ROSC_COUNT_COUNT_H_SHIFT            16
#define BCHP_AVS_PMB_S_000_AVS_ROSC_COUNT_COUNT_S_MASK             0x0000ffff
#define BCHP_AVS_PMB_S_000_AVS_ROSC_COUNT_COUNT_S_SHIFT            0

#define BCHP_AVS_PMB_S_000U_AVS_ROSC_CONTROL			0x28025010 /* Ring Ocsillator Control Register ULVT sensors */
#define BCHP_AVS_PMB_S_000U_AVS_ROSC_COUNT			0x2802501c /* Event Counter Count Register ULVT sensors */
#define BCHP_AVS_PMB_S_000L_AVS_ROSC_CONTROL			0x28025020 /* Ring Ocsillator Control Register LVT sensors */
#define BCHP_AVS_PMB_S_000L_AVS_ROSC_COUNT			0x2802502c /* Event Counter Count Register LVT sensors */
#define BCHP_AVS_PMB_S_000S_AVS_ROSC_CONTROL			0x28025030 /* Ring Ocsillator Control Register SVT sensors */
#define BCHP_AVS_PMB_S_000S_AVS_ROSC_COUNT			0x2802503c /* Event Counter Count Register SVT sensors */

#define BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL   0x28022100 /* Control bits for PVT monitor */

#define BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_DAC_ENABLE		0x1000
#define BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_VTMON		0x0
#define BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_VTMON_DAC		0x1
#define BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_BURNIN		0x2
#define BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_DAC_DRIVE		0x3
#define BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_MEASURE_PAD_ADC	0x4
#define BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_MEASURE_PAD_DAC	0x5
#define BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_RMON		0x6
#define BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_EXPERT		0x7
#define BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_MASK		0x380
#define BCHP_AVS_PVT_MNTR_CONFIG_PVT_MNTR_CTRL_MODE_SHIFT		7

#define BCHP_AVS_PVT_MNTR_CONFIG_DAC_CODE_PROGRAMMING_ENABLE 0x28022110 /* SW must set this bit to 1 to modify DAC_CODE, MIN_DAC_CODE and MAX_DAC_CODE */
#define BCHP_AVS_PVT_MNTR_CONFIG_DAC_CODE        0x28022114 /* Represents the input code of the DAC */
#define BCHP_AVS_PVT_MNTR_CONFIG_MIN_DAC_CODE    0x28022118 /* SW may set this to a lower value to prevent the DAC from driving too high of a voltage */
#define BCHP_AVS_PVT_MNTR_CONFIG_MAX_DAC_CODE    0x2802211c /* SW may set this to a higher value to prevent the DAC from driving too low of a voltage */
#define BCHP_AVS_PVT_MNTR_CONFIG_DAC_CODE_dac_code_MASK            0x000003ff

#define BCHP_AVS_RO_REGISTERS_0_PVT_TEMPERATURE_MNTR_STATUS 0x28022200 /* Indicate PVT monitor sel 000(Temperature Monitoring) measurements data, validity of data and measurement done status */
#define BCHP_AVS_RO_REGISTERS_0_PVT_0P85V_0_MNTR_STATUS     0x28022204 /* Indicate PVT monitor sel 001(0p85V_0 Monitoring) measurements data, validity of data and measurement done status */
#define BCHP_AVS_RO_REGISTERS_0_PVT_0P85V_1_MNTR_STATUS     0x28022208 /* Indicate PVT monitor sel 010(0p85V_1 Monitoring) measurements data, validity of data and measurement done status */
#define BCHP_AVS_RO_REGISTERS_0_PVT_1V_0_MNTR_STATUS        0x2802220c /* Indicate PVT monitor sel 011(1V_0 Monitoring) measurements data, validity of data and measurement done status */
#define BCHP_AVS_RO_REGISTERS_0_PVT_1V_1_MNTR_STATUS        0x28022210 /* Indicate PVT monitor sel 100(1V_1 Monitoring) measurements data, validity of data and measurement done status */
#define BCHP_AVS_RO_REGISTERS_0_PVT_1p8V_MNTR_STATUS        0x28022214 /* Indicate PVT monitor sel 101(1p8V Monitoring) measurements data, validity of data and measurement done status */
#define BCHP_AVS_RO_REGISTERS_0_PVT_3p3V_MNTR_STATUS        0x28022218 /* Indicate PVT monitor sel 110(3p3V Monitoring) measurements data, validity of data and measurement done status */
#define BCHP_AVS_RO_REGISTERS_0_PVT_TESTMODE_MNTR_STATUS    0x2802221c /* Indicate PVT monitor sel 111(Testmode Monitoring) measurements data, validity of data and measurement done status */
#define BCHP_AVS_RO_REGISTERS_0_CEN_ROSC_STATUS_0           0x28022220 /* Indicate central rosc 0 measurement data and validity of data */
#define BCHP_AVS_RO_REGISTERS_0_PVT_TESTMODE_MNTR_STATUS_done_MASK 0x00010000
#define BCHP_AVS_RO_REGISTERS_0_PVT_TESTMODE_MNTR_STATUS_valid_data_MASK 0x00000400
#define BCHP_AVS_RO_REGISTERS_0_PVT_TESTMODE_MNTR_STATUS_data_MASK 0x000003ff
#define BCHP_AVS_RO_REGISTERS_0_CEN_ROSC_STATUS_0_data_MASK        0x00007fff

#define BCHP_AVS_PMB_KEYHOLE_CTRL		0x28020110
#define BCHP_AVS_PMB_KEYHOLE_WR_DATA		0x28020114
#define BCHP_AVS_PMB_KEYHOLE_RD_DATA		0x2802011C
#define BCHP_AVS_PMB_KEYHOLE_DELAY_US		10

#define BCHP_AVS_PMB_BASE_ADDR_S0		0x00001300
#define BCHP_AVS_PMB_BASE_ADDR_S1		0x00001400

/* Define Command Bits */
#define BCHP_AVS_PMB_WRITE_MODE			0
#define BCHP_AVS_PMB_READ_MODE			1
#define BCHP_AVS_PMB_WRITE_CMND			0x81000000
#define BCHP_AVS_PMB_READ_CMND			0x80000000
#define BCHP_AVS_PMB_REMOTE_ROSC_CTR1		0x7FFF0001
#define BCHP_AVS_PMB_REMOTE_ROSC_CTR2		0x7FFF000B
#define BCHP_AVS_PMB_REMOTE_ROSC_VALID_MASK	0x10
#define BCHP_AVS_PMB_REMOTE_ROSC_VALID_SHIFT	4

/* Register Offsets */
#define BCHP_AVS_PMB_PVTMON_ID			0x00001300
#define BCHP_AVS_PMB_SLAVE_CONFIG_OFFSET	0x00000000
#define BCHP_AVS_ANA_CTRL_LO_OFFSET		0x10
#define BCHP_AVS_ANA_CFG_STS_OFFSET		0x12
#define BCHP_AVS_ANA_DATA_OFFSET		0x13
#define BCHP_AVS_ANA_ACQ_CFG_OFFSET		0x14
#define BCHP_AVS_ANA_ACQ_TMON_OFFSET		0x18
#define BCHP_AVS_ANA_ACQ_VMON_1P8V0_OFFSET	0x19
#define BCHP_AVS_ANA_ACQ_VMON_1V2_OFFSET	0x1A
#define BCHP_AVS_ANA_ACQ_VMON_1V0_OFFSET	0x1B
#define BCHP_AVS_ANA_ACQ_VMON_1V1_OFFSET	0x1C
#define BCHP_AVS_ANA_ACQ_VMON_1P8V1_OFFSET	0x1D
#define BCHP_AVS_ANA_ACQ_VMON_3P3V_OFFSET	0x1E
#define BCHP_AVS_PMB_PVTMONRO_ROSC_CTRL_STS	0x20
#define BCHP_AVS_PMB_PVTMONRO_ROSC_EN_LO	0x21
#define BCHP_AVS_PMB_PVTMONRO_ROSC_EN_HI	0x22
#define BCHP_AVS_PMB_PVTMONRO_ROSC_IDLE_LO	0x23
#define BCHP_AVS_PMB_PVTMONRO_ROSC_AUTOSCAN	0x27
#define BCHP_AVS_PMB_PVTMONRO_ECNTR_CTRL	0x28
#define BCHP_AVS_PMB_PVTMONRO_ECNTR_THRESH	0x29

/* Masks & Configuration Values */
#define BCHP_AVS_TEST_INTERVAL			0xE0000000
#define BCHP_AVS_ECNTR_CTRL_STS_ECTR_EN_MASK	0x05000000
#define BCHP_AVS_AUTOSCAN_MASK_CLEAR		0x7FFFFFFF
#define BCHP_AVS_ANA_CFG_STS_CLKEN		0x00000008
#define BCHP_AVS_ANA_CFG_STS_PWRUP		0x00000004
#define BCHP_AVS_ANA_CFG_STS_VTMON_RST		0x00000002
#define BCHP_AVS_ANA_CFG_STS_RST		0x00000001
#define BCHP_AVS_ANA_ACQ_CFG_MASK		0xFFFFFDFF
#define BCHP_AVS_ANA_ACQ_CFG_SKIP_LEN		0x00000500
#define BCHP_AVS_ANA_ACQ_CFG_ACCUM_EN		0x00000001
#define BCHP_AVS_ANA_ACQ_ENABLE_BITS		0x86000000
#define BCHP_AVS_ANA_ACQ_VALID_SHIFT		18
#define BCHP_AVS_ANA_ACQ_TMON_MASK		0x000003FF
#define BCHP_AVS_ANA_ACQ_VMON_MASK		0x0000FFFF
#define BCHP_AVS_ANA_ADC_CODE_MASK		0x000007FF
#define BCHP_AVS_ANA_ADC_DATA_VALID_MASK	0x04000000
#define BCHP_AVS_ANA_ADC_DATA_MASK		0x3FF
#define BCHP_AVS_ANA_ADC_DATA_SHIFT		16
#define BCHP_AVS_ANA_ADC_DATA_INIT		0x0000026F
#define BCHP_AVS_ANA_ADC_DATA_CTRL		0x00000C00
#define BCHP_AVS_ANA_ADC_CFG_STS_DATA		0x00000A1F
#define BCHP_AVS_ANA_COUNT_MASK			0xFFFF

/* All of the PMB blocks are fixed sizes of this amount */
#define BCHP_AVS_PMB_OFFSET	(BCHP_AVS_PMB_S_001_REG_START_16NM - BCHP_AVS_PMB_S_000_REG_START_16NM)

#endif /*_REGS_H_*/
