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

#include "PM_AG.h"

/******************************************************************************
 * Chip: BCM68850_A0
 ******************************************************************************/

const ru_block_rec *RU_PMA_BLOCKS[] =
{
	&PMA10_DIRECT_BLOCK,
	&PMA10_PFB_BLOCK,
	&PMA10_PMA_LED_BLOCK,
	&PMA10_PMA_TOP_BLOCK,
	&PMA10_PM_REGS_BLOCK,
	&PMA10_PM_SBUS_BLOCK,
	&PMA50_DIRECT_BLOCK,
	&PMA50_PFB_BLOCK,
	&PMA50_PMA_LED_BLOCK,
	&PMA50_PMA_TOP_BLOCK,
	&PMA50_PM_REGS_BLOCK,
	&PMA50_PM_SBUS_BLOCK,
	NULL,
};
