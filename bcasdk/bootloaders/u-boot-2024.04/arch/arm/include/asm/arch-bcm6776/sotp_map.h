/* SPDX-License-Identifier: GPL-2.0 +
 *
 *  Copyright 2020 Broadcom Ltd.
 */
#ifndef _SOTP_MAP_H
#define _SOTP_MAP_H

#define VSR_RANGE_MAX	51

/* NOTE: VSR's also need to be written in order i.e you cannot write to VSR X
 * if VSR X-1 has not been written to even once. Once a VSR has been written
 * to once, the subsequent VSR can also be written to. The code enforces this.
 */

/* Default values for VSR ranges: These are place-holders and can be changed before
 * the first write. Confirm with Broadcom and sync with linux view before using
 */
#define VSR_0_RANGE	4
#define VSR_1_RANGE	8
#define VSR_2_RANGE	16
#define VSR_3_RANGE	23

/* VSRs currently being used: undef and define correct range for use. Confirm with
 * Broadcom and synch with linux view before using
 */
#undef VSR_0_RANGE
/* For antirollback-lvl */
#define VSR_0_RANGE	4

/* Global Bounds Check: Combined VSR_SIZES <= VSR_RANGE_MAX */
#if (VSR_0_SIZE + VSR_1_SIZE + VSR_2_SIZE + VSR_3_SIZE) > VSR_RANGE_MAX
#error "Total VSR allocation exceeds VSR_RANGE_MAX!"
#endif

/* An SOTP row initializer that maps actual row number with mask and shift to a feature name;
 * this allows to use features vs. rows for common functionality,
 * such as secure keys reading and fusing
 * prevent ifdef dependencies when used outside of arch directories for common among SoCs logic
 * */
#define	DEFINE_SOTP_MAP_ROW_INITLR(__VV__)									\
static otp_hw_cmn_row_t __VV__[] = {										\
		{.feat = SOTP_MAP_FLD_ROE,          .addr = (KSR_START_ROW_ADDR + 0), .range = 8, \
			.conf = {.perm = KSR_PORTAL_PGM_DESC_SRW_PERM, .op_type = OTP_HW_CMN_CTL_OTPCMD_ECC}},	\
		{.feat = SOTP_MAP_FLD_HMID,         .addr = (KSR_START_ROW_ADDR + 1), .range = 8, \
			.conf = {.perm = KSR_PORTAL_PGM_DESC_SRW_PERM, .op_type = OTP_HW_CMN_CTL_OTPCMD_ECC}},	\
		{.feat = SOTP_MAP_FLD_ROE1,         .addr = (KSR_START_ROW_ADDR + 2), .range = 8, \
			.conf = {.perm = KSR_PORTAL_PGM_DESC_SRW_PERM, .op_type = OTP_HW_CMN_CTL_OTPCMD_ECC}},	\
		{.feat = SOTP_MAP_KEY_DEV_SPECIFIC, .addr = (KSR_START_ROW_ADDR + 3), .range = 8, \
			.conf = {.perm = (KSR_PORTAL_PGM_DESC_NRW_PERM), .op_type = OTP_HW_CMN_CTL_OTPCMD_ECC}},\
		{.feat = SOTP_MAP_KEY_SECT_1,       .addr = (KSR_START_ROW_ADDR + 4), .range = 8, \
			.conf = {.perm = (KSR_PORTAL_PGM_DESC_NRW_PERM), .op_type = OTP_HW_CMN_CTL_OTPCMD_ECC}},\
		{.feat = SOTP_MAP_KEY_SECT_2,       .addr = (KSR_START_ROW_ADDR + 5), .range = 8, \
			.conf = {.perm = (KSR_PORTAL_PGM_DESC_NRW_PERM), .op_type = OTP_HW_CMN_CTL_OTPCMD_ECC}},\
		{.feat = SOTP_MAP_RESERVED_0,       .addr = (FSR_START_ROW_ADDR + 0), .range = 4, \
			.conf = {.op_type = OTP_HW_CMN_CTL_CONF}},	\
		{.feat = SOTP_MAP_RESERVED_1,       .addr = (FSR_START_ROW_ADDR + 1), .range = 4, \
			.conf = {.op_type = OTP_HW_CMN_CTL_CONF}},	\
		{.feat = SOTP_MAP_SER_NUM,          .addr = (FSR_START_ROW_ADDR + 2), .range = 8, \
			.conf = {.op_type = OTP_HW_CMN_CTL_OTPCMD_ECC}},\
		{.feat = SOTP_MAP_UNUSED_3,         .addr = (FSR_START_ROW_ADDR + 3), .range = 8, \
			.conf = {.op_type = OTP_HW_CMN_CTL_CONF}},	\
		{.feat = SOTP_MAP_UNUSED_4,         .addr = (FSR_START_ROW_ADDR + 4), .range = 2, \
			.conf = {.op_type = OTP_HW_CMN_CTL_CONF}},	\
		{.feat = SOTP_MAP_LIC_UNIQUE_ID,    .addr = (FSR_START_ROW_ADDR + 5), .range = 4, \
			.conf = {.op_type = OTP_HW_CMN_CTL_OTPCMD_ECC}},\
		{.feat = SOTP_MAP_RESERVED_6,       .addr = (FSR_START_ROW_ADDR + 6), .range = 4, \
			.conf = {.op_type = OTP_HW_CMN_CTL_CONF}},	\
		{.feat = SOTP_MAP_RESERVED_7,       .addr = (FSR_START_ROW_ADDR + 7), .range = 2, \
			.conf = {.op_type = OTP_HW_CMN_CTL_CONF}},	\
		{.feat = SOTP_MAP_ANTI_ROLLBACK,    .addr = (VSR_START_ROW_ADDR + 0), .range = VSR_0_RANGE, \
			.conf = {.op_type = OTP_HW_CMN_CTL_CONF}},	\
		{.feat = SOTP_MAP_UNUSED_9,    .addr = (VSR_START_ROW_ADDR + 1), .range = VSR_1_RANGE, \
			.conf = {.op_type = OTP_HW_CMN_CTL_CONF}},	\
		{.feat = SOTP_MAP_UNUSED_10,   .addr = (VSR_START_ROW_ADDR + 2), .range = VSR_2_RANGE, \
			.conf = {.op_type = OTP_HW_CMN_CTL_CONF}},	\
		{.feat = SOTP_MAP_UNUSED_11,   .addr = (VSR_START_ROW_ADDR + 3), .range = VSR_3_RANGE, \
			.conf = {.op_type = OTP_HW_CMN_CTL_CONF}},	\
	}
#endif

