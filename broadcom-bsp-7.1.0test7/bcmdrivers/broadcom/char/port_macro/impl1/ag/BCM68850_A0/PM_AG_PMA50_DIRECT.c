/*
   Copyright (c) 2026 Broadcom Limited
   All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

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

#include "PM_AG_PMA50_DIRECT.h"

/******************************************************************************
 * Register: NAME: PMA50_DIRECT_PM_DIRECT, TYPE: Type_PM_DIRECT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec PMA50_DIRECT_PM_DIRECT_DATA_FIELD =
{
	"DATA",
#if RU_INCLUDE_DESC
	"",
	"See\n",
#endif
	{ PMA50_DIRECT_PM_DIRECT_DATA_FIELD_MASK },
	{ PMA50_DIRECT_PM_DIRECT_DATA_FIELD_WIDTH },
	{ PMA50_DIRECT_PM_DIRECT_DATA_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_DIRECT_PM_DIRECT_FIELDS[] =
{
	&PMA50_DIRECT_PM_DIRECT_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_DIRECT_PM_DIRECT *****/
const ru_reg_rec PMA50_DIRECT_PM_DIRECT_REG =
{
	"PM_DIRECT",
#if RU_INCLUDE_DESC
	"PM DIRECT ACCESS TO PM 0..1 Register",
	"DIRECT ACCESS TRANSLATION TO THE PM INTERNAL REGISTER SPACE\nAn access to this register will be directed to the PM via a direct access though the Serial Bus\nThe address is translated in this way:\nUncompressed\nAddress\t31:26\t25\t24:8\t7:0\nStage ID\treg_type\treg_offset\tport_num\nCompressed\nAddress\t17\t16\t15:13\t12:03\t2:00\nStage ID\treg_type\tport_num\treg_offset\treserved\n",
#endif
	32,
	{ PMA50_DIRECT_PM_DIRECT_REG_OFFSET },
	{ PMA50_DIRECT_PM_DIRECT_REG_RAM_CNT, 4 },
	{ 0, 0 },
	112,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_DIRECT_PM_DIRECT_FIELDS,
#endif
};

unsigned long PMA50_DIRECT_ADDRS[] =
{
	0x80900000,
};

static const ru_reg_rec *PMA50_DIRECT_REGS[] =
{
	&PMA50_DIRECT_PM_DIRECT_REG,
};

const ru_block_rec PMA50_DIRECT_BLOCK =
{
	"PMA50_DIRECT",
	{ 0x00000008 },
	PMA50_DIRECT_ADDRS,
	1,
	1,
	PMA50_DIRECT_REGS,
};
