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

#include "PM_AG_PMA10_PMA_LED.h"

/******************************************************************************
 * Register: NAME: PMA10_PMA_LED_LED_ENABLE_CNTRL, TYPE: Type_PMA_LED_ENABLE_CNTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: LED_ENABLE *****/
const ru_field_rec PMA10_PMA_LED_LED_ENABLE_CNTRL_LED_ENABLE_FIELD =
{
	"LED_ENABLE",
#if RU_INCLUDE_DESC
	"",
	"Enable. When disabled, it will reset the PMA LED logic\n",
#endif
	{ PMA10_PMA_LED_LED_ENABLE_CNTRL_LED_ENABLE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_ENABLE_CNTRL_LED_ENABLE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_ENABLE_CNTRL_LED_ENABLE_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LED_AGGREGATE_ENABLE *****/
const ru_field_rec PMA10_PMA_LED_LED_ENABLE_CNTRL_LED_AGGREGATE_ENABLE_FIELD =
{
	"LED_AGGREGATE_ENABLE",
#if RU_INCLUDE_DESC
	"",
	"Enable. When disabled, it will reset the PMA LED Aggregator logic\n",
#endif
	{ PMA10_PMA_LED_LED_ENABLE_CNTRL_LED_AGGREGATE_ENABLE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_ENABLE_CNTRL_LED_AGGREGATE_ENABLE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_ENABLE_CNTRL_LED_AGGREGATE_ENABLE_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PMA_LED_LED_ENABLE_CNTRL_FIELDS[] =
{
	&PMA10_PMA_LED_LED_ENABLE_CNTRL_LED_ENABLE_FIELD,
	&PMA10_PMA_LED_LED_ENABLE_CNTRL_LED_AGGREGATE_ENABLE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PMA_LED_LED_ENABLE_CNTRL *****/
const ru_reg_rec PMA10_PMA_LED_LED_ENABLE_CNTRL_REG =
{
	"LED_ENABLE_CNTRL",
#if RU_INCLUDE_DESC
	"LED Enable Control Register",
	"",
#endif
	32,
	{ PMA10_PMA_LED_LED_ENABLE_CNTRL_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	13,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	2,
	PMA10_PMA_LED_LED_ENABLE_CNTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PMA_LED_AGGREGATE_LED_CNTRL, TYPE: Type_AGGREGATE_LED_CNTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PORT_EN *****/
const ru_field_rec PMA10_PMA_LED_AGGREGATE_LED_CNTRL_PORT_EN_FIELD =
{
	"PORT_EN",
#if RU_INCLUDE_DESC
	"",
	"When the corresponding bit is set, port LEDs are included in aggregate LED signals. When all bits are cleared, aggregate LED interface is disabled.\n",
#endif
	{ PMA10_PMA_LED_AGGREGATE_LED_CNTRL_PORT_EN_FIELD_MASK },
	{ PMA10_PMA_LED_AGGREGATE_LED_CNTRL_PORT_EN_FIELD_WIDTH },
	{ PMA10_PMA_LED_AGGREGATE_LED_CNTRL_PORT_EN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ACT_SEL *****/
const ru_field_rec PMA10_PMA_LED_AGGREGATE_LED_CNTRL_ACT_SEL_FIELD =
{
	"ACT_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects behavior for aggregate ACT_LED. Encoded as:0 : LED is 0 when aggregate link is up and blinks when there is activity.     LED is 1 when aggregate link is down.\n1 : LED is 1 and blinks when there is activity, regardless of the aggregate link status.\n",
#endif
	{ PMA10_PMA_LED_AGGREGATE_LED_CNTRL_ACT_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_AGGREGATE_LED_CNTRL_ACT_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_AGGREGATE_LED_CNTRL_ACT_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ACT_POL_SEL *****/
const ru_field_rec PMA10_PMA_LED_AGGREGATE_LED_CNTRL_ACT_POL_SEL_FIELD =
{
	"ACT_POL_SEL",
#if RU_INCLUDE_DESC
	"",
	"When set to 1'b1 inverts polarity of the activity signal that is used for aggregate ACT_LED.\n",
#endif
	{ PMA10_PMA_LED_AGGREGATE_LED_CNTRL_ACT_POL_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_AGGREGATE_LED_CNTRL_ACT_POL_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_AGGREGATE_LED_CNTRL_ACT_POL_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LNK_POL_SEL *****/
const ru_field_rec PMA10_PMA_LED_AGGREGATE_LED_CNTRL_LNK_POL_SEL_FIELD =
{
	"LNK_POL_SEL",
#if RU_INCLUDE_DESC
	"",
	"When set to 1'b1 inverts polarity of the link signal that is used for aggregate LNK_LED.\n",
#endif
	{ PMA10_PMA_LED_AGGREGATE_LED_CNTRL_LNK_POL_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_AGGREGATE_LED_CNTRL_LNK_POL_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_AGGREGATE_LED_CNTRL_LNK_POL_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PMA_LED_AGGREGATE_LED_CNTRL_FIELDS[] =
{
	&PMA10_PMA_LED_AGGREGATE_LED_CNTRL_PORT_EN_FIELD,
	&PMA10_PMA_LED_AGGREGATE_LED_CNTRL_ACT_SEL_FIELD,
	&PMA10_PMA_LED_AGGREGATE_LED_CNTRL_ACT_POL_SEL_FIELD,
	&PMA10_PMA_LED_AGGREGATE_LED_CNTRL_LNK_POL_SEL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PMA_LED_AGGREGATE_LED_CNTRL *****/
const ru_reg_rec PMA10_PMA_LED_AGGREGATE_LED_CNTRL_REG =
{
	"AGGREGATE_LED_CNTRL",
#if RU_INCLUDE_DESC
	"Aggregate LED Control Register",
	"",
#endif
	32,
	{ PMA10_PMA_LED_AGGREGATE_LED_CNTRL_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	14,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	4,
	PMA10_PMA_LED_AGGREGATE_LED_CNTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PMA_LED_AGGREGATE_LED_BLINK_RATE_CNTRL, TYPE: Type_LED_BLINK_RATE_CNTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: LED_OFF_TIME *****/
const ru_field_rec PMA10_PMA_LED_AGGREGATE_LED_BLINK_RATE_CNTRL_LED_OFF_TIME_FIELD =
{
	"LED_OFF_TIME",
#if RU_INCLUDE_DESC
	"",
	"Led OFF time. Expressed in 50us  units.\n",
#endif
	{ PMA10_PMA_LED_AGGREGATE_LED_BLINK_RATE_CNTRL_LED_OFF_TIME_FIELD_MASK },
	{ PMA10_PMA_LED_AGGREGATE_LED_BLINK_RATE_CNTRL_LED_OFF_TIME_FIELD_WIDTH },
	{ PMA10_PMA_LED_AGGREGATE_LED_BLINK_RATE_CNTRL_LED_OFF_TIME_FIELD_SHIFT },
	800,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LED_ON_TIME *****/
const ru_field_rec PMA10_PMA_LED_AGGREGATE_LED_BLINK_RATE_CNTRL_LED_ON_TIME_FIELD =
{
	"LED_ON_TIME",
#if RU_INCLUDE_DESC
	"",
	"Led ON time. Expressed in 50us units.\n",
#endif
	{ PMA10_PMA_LED_AGGREGATE_LED_BLINK_RATE_CNTRL_LED_ON_TIME_FIELD_MASK },
	{ PMA10_PMA_LED_AGGREGATE_LED_BLINK_RATE_CNTRL_LED_ON_TIME_FIELD_WIDTH },
	{ PMA10_PMA_LED_AGGREGATE_LED_BLINK_RATE_CNTRL_LED_ON_TIME_FIELD_SHIFT },
	800,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PMA_LED_AGGREGATE_LED_BLINK_RATE_CNTRL_FIELDS[] =
{
	&PMA10_PMA_LED_AGGREGATE_LED_BLINK_RATE_CNTRL_LED_OFF_TIME_FIELD,
	&PMA10_PMA_LED_AGGREGATE_LED_BLINK_RATE_CNTRL_LED_ON_TIME_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PMA_LED_AGGREGATE_LED_BLINK_RATE_CNTRL *****/
const ru_reg_rec PMA10_PMA_LED_AGGREGATE_LED_BLINK_RATE_CNTRL_REG =
{
	"AGGREGATE_LED_BLINK_RATE_CNTRL",
#if RU_INCLUDE_DESC
	"LED Blink Rate Control Register",
	"",
#endif
	32,
	{ PMA10_PMA_LED_AGGREGATE_LED_BLINK_RATE_CNTRL_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	15,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	2,
	PMA10_PMA_LED_AGGREGATE_LED_BLINK_RATE_CNTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PMA_LED_LED_BLINK_RATE_CNTRL, TYPE: Type_LED_BLINK_RATE_CNTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: LED_OFF_TIME *****/
const ru_field_rec PMA10_PMA_LED_LED_BLINK_RATE_CNTRL_LED_OFF_TIME_FIELD =
{
	"LED_OFF_TIME",
#if RU_INCLUDE_DESC
	"",
	"Led OFF time. Expressed in 50us  units.\n",
#endif
	{ PMA10_PMA_LED_LED_BLINK_RATE_CNTRL_LED_OFF_TIME_FIELD_MASK },
	{ PMA10_PMA_LED_LED_BLINK_RATE_CNTRL_LED_OFF_TIME_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_BLINK_RATE_CNTRL_LED_OFF_TIME_FIELD_SHIFT },
	800,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LED_ON_TIME *****/
const ru_field_rec PMA10_PMA_LED_LED_BLINK_RATE_CNTRL_LED_ON_TIME_FIELD =
{
	"LED_ON_TIME",
#if RU_INCLUDE_DESC
	"",
	"Led ON time. Expressed in 50us units.\n",
#endif
	{ PMA10_PMA_LED_LED_BLINK_RATE_CNTRL_LED_ON_TIME_FIELD_MASK },
	{ PMA10_PMA_LED_LED_BLINK_RATE_CNTRL_LED_ON_TIME_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_BLINK_RATE_CNTRL_LED_ON_TIME_FIELD_SHIFT },
	800,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PMA_LED_LED_BLINK_RATE_CNTRL_FIELDS[] =
{
	&PMA10_PMA_LED_LED_BLINK_RATE_CNTRL_LED_OFF_TIME_FIELD,
	&PMA10_PMA_LED_LED_BLINK_RATE_CNTRL_LED_ON_TIME_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PMA_LED_LED_BLINK_RATE_CNTRL *****/
const ru_reg_rec PMA10_PMA_LED_LED_BLINK_RATE_CNTRL_REG =
{
	"LED_BLINK_RATE_CNTRL",
#if RU_INCLUDE_DESC
	"LED Blink Rate Control Register",
	"",
#endif
	32,
	{ PMA10_PMA_LED_LED_BLINK_RATE_CNTRL_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	16,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	2,
	PMA10_PMA_LED_LED_BLINK_RATE_CNTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PMA_LED_LED_0_CNTRL, TYPE: Type_LED_CNTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RX_ACT_EN *****/
const ru_field_rec PMA10_PMA_LED_LED_0_CNTRL_RX_ACT_EN_FIELD =
{
	"RX_ACT_EN",
#if RU_INCLUDE_DESC
	"",
	"Enables RX_SOP event to contribute to the activity.\n",
#endif
	{ PMA10_PMA_LED_LED_0_CNTRL_RX_ACT_EN_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_CNTRL_RX_ACT_EN_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_CNTRL_RX_ACT_EN_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TX_ACT_EN *****/
const ru_field_rec PMA10_PMA_LED_LED_0_CNTRL_TX_ACT_EN_FIELD =
{
	"TX_ACT_EN",
#if RU_INCLUDE_DESC
	"",
	"Enables TX_SOP event to contribute to the activity.\n",
#endif
	{ PMA10_PMA_LED_LED_0_CNTRL_TX_ACT_EN_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_CNTRL_TX_ACT_EN_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_CNTRL_TX_ACT_EN_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED0_ACT_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD =
{
	"SPDLNK_LED0_ACT_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects source of the activity for SPDLNK_LED[0]:\n0 : LED is 0 when link is up and blinks when there is activity.\n1 : LED is 1 and blinks when there is activity.\n",
#endif
	{ PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED1_ACT_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD =
{
	"SPDLNK_LED1_ACT_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects source of activity for SPDLNK_LED[1]. For encoding see description for spdlnk_led0_act_sel.\n",
#endif
	{ PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED2_ACT_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD =
{
	"SPDLNK_LED2_ACT_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects source of activity for SPDLNK_LED[2]. For encoding see description for spdlnk_led0_act_sel.\n",
#endif
	{ PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ACT_LED_ACT_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_0_CNTRL_ACT_LED_ACT_SEL_FIELD =
{
	"ACT_LED_ACT_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects source of activity for ACT_LED. For encoding see description for spdlnk_led0_act_sel.\n",
#endif
	{ PMA10_PMA_LED_LED_0_CNTRL_ACT_LED_ACT_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_CNTRL_ACT_LED_ACT_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_CNTRL_ACT_LED_ACT_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED0_ACT_POL_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD =
{
	"SPDLNK_LED0_ACT_POL_SEL",
#if RU_INCLUDE_DESC
	"",
	"When set to 1'b1 inverts polarity of the activity signal that is used for SPDLNK_LED[0]. Applicable only when the activity drives this LED.\n",
#endif
	{ PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED1_ACT_POL_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD =
{
	"SPDLNK_LED1_ACT_POL_SEL",
#if RU_INCLUDE_DESC
	"",
	"When set to 1'b1 inverts polarity of the activity signal that is used for SPDLNK_LED[1]. Applicable only when the activity drives this LED.\n",
#endif
	{ PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED2_ACT_POL_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD =
{
	"SPDLNK_LED2_ACT_POL_SEL",
#if RU_INCLUDE_DESC
	"",
	"When set to 1'b1 inverts polarity of the activity signal that is used for SPDLNK_LED[2]. Applicable only when the activity drives this LED.\n",
#endif
	{ PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ACT_LED_POL_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_0_CNTRL_ACT_LED_POL_SEL_FIELD =
{
	"ACT_LED_POL_SEL",
#if RU_INCLUDE_DESC
	"",
	"When set to 1'b1 inverts polarity of the activity signal that is used for ACT_LED.\n",
#endif
	{ PMA10_PMA_LED_LED_0_CNTRL_ACT_LED_POL_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_CNTRL_ACT_LED_POL_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_CNTRL_ACT_LED_POL_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LED_SPD_OVRD *****/
const ru_field_rec PMA10_PMA_LED_LED_0_CNTRL_LED_SPD_OVRD_FIELD =
{
	"LED_SPD_OVRD",
#if RU_INCLUDE_DESC
	"",
	"LED speed override. Default encoding is:\n000 : 10Mb/s.\n001 : 100Mb/s.\n010 : 1000Mb/s.\n011 : 2.5Gb/s.\n100 : 10Gb/s or higher.\n101 : 5Gb/s.\n110 : Custom speed 2.\n111 : no-link.\nUsing this register LED speeds can be encoded in any way that suits customer application.\n",
#endif
	{ PMA10_PMA_LED_LED_0_CNTRL_LED_SPD_OVRD_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_CNTRL_LED_SPD_OVRD_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_CNTRL_LED_SPD_OVRD_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LNK_STATUS_OVRD *****/
const ru_field_rec PMA10_PMA_LED_LED_0_CNTRL_LNK_STATUS_OVRD_FIELD =
{
	"LNK_STATUS_OVRD",
#if RU_INCLUDE_DESC
	"",
	"Link status override. Used only for LED.\n",
#endif
	{ PMA10_PMA_LED_LED_0_CNTRL_LNK_STATUS_OVRD_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_CNTRL_LNK_STATUS_OVRD_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_CNTRL_LNK_STATUS_OVRD_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPD_OVRD_EN *****/
const ru_field_rec PMA10_PMA_LED_LED_0_CNTRL_SPD_OVRD_EN_FIELD =
{
	"SPD_OVRD_EN",
#if RU_INCLUDE_DESC
	"",
	"When this bit is set MAC/PHY provided speed indications are overridden using led_spd_ovrd[2:0].\n",
#endif
	{ PMA10_PMA_LED_LED_0_CNTRL_SPD_OVRD_EN_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_CNTRL_SPD_OVRD_EN_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_CNTRL_SPD_OVRD_EN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LNK_OVRD_EN *****/
const ru_field_rec PMA10_PMA_LED_LED_0_CNTRL_LNK_OVRD_EN_FIELD =
{
	"LNK_OVRD_EN",
#if RU_INCLUDE_DESC
	"",
	"When this bit is set MAC/PHY provided link indication is overridden using lnk_status_ovrd.\n",
#endif
	{ PMA10_PMA_LED_LED_0_CNTRL_LNK_OVRD_EN_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_CNTRL_LNK_OVRD_EN_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_CNTRL_LNK_OVRD_EN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PMA_LED_LED_0_CNTRL_FIELDS[] =
{
	&PMA10_PMA_LED_LED_0_CNTRL_RX_ACT_EN_FIELD,
	&PMA10_PMA_LED_LED_0_CNTRL_TX_ACT_EN_FIELD,
	&PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD,
	&PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD,
	&PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD,
	&PMA10_PMA_LED_LED_0_CNTRL_ACT_LED_ACT_SEL_FIELD,
	&PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD,
	&PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD,
	&PMA10_PMA_LED_LED_0_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD,
	&PMA10_PMA_LED_LED_0_CNTRL_ACT_LED_POL_SEL_FIELD,
	&PMA10_PMA_LED_LED_0_CNTRL_LED_SPD_OVRD_FIELD,
	&PMA10_PMA_LED_LED_0_CNTRL_LNK_STATUS_OVRD_FIELD,
	&PMA10_PMA_LED_LED_0_CNTRL_SPD_OVRD_EN_FIELD,
	&PMA10_PMA_LED_LED_0_CNTRL_LNK_OVRD_EN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PMA_LED_LED_0_CNTRL *****/
const ru_reg_rec PMA10_PMA_LED_LED_0_CNTRL_REG =
{
	"LED_0_CNTRL",
#if RU_INCLUDE_DESC
	"LED 0 Control Register",
	"",
#endif
	32,
	{ PMA10_PMA_LED_LED_0_CNTRL_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	17,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	14,
	PMA10_PMA_LED_LED_0_CNTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL, TYPE: Type_PMA_LINK_AND_SPEED_ENCODING_SEL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_NO_LINK_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD =
{
	"SEL_NO_LINK_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for the no-link state.\n",
#endif
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_10M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD =
{
	"SEL_10M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 10Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_100M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD =
{
	"SEL_100M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 100Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_1000M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD =
{
	"SEL_1000M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 1000Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_2500M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD =
{
	"SEL_2500M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 2500Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_10G_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD =
{
	"SEL_10G_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 10Gb/s and higher link speed.\nWhen SPDLNK_LED_SEL[x] = 1'b0, SPDLNK_LED[x] is driven by bits [23:0] of Link and Speed Encoding Register.\nWhen SPDLNK_LED_SEL[x] = 1'b1, SPDLNK_LED[x] is driven by the activity.\n",
#endif
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_5000M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD =
{
	"SEL_5000M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 5000Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RSVD_SEL_SPD_ENCODE_2 *****/
const ru_field_rec PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD =
{
	"RSVD_SEL_SPD_ENCODE_2",
#if RU_INCLUDE_DESC
	"",
	"Reserved SPDLNK_LED_SEL[2:0] encoding select.\n",
#endif
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_FIELDS[] =
{
	&PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL *****/
const ru_reg_rec PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_REG =
{
	"LED_0_LINK_AND_SPEED_ENCODING_SEL",
#if RU_INCLUDE_DESC
	"LED Port 0 Link And Speed Encoding Selection Register",
	"",
#endif
	32,
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	18,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	8,
	PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING, TYPE: Type_PMA_LINK_AND_SPEED_ENCODING
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: NO_LINK_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD =
{
	"NO_LINK_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for the no-link state.\n",
#endif
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD_SHIFT },
	7,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M10_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD =
{
	"M10_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 10Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD_SHIFT },
	6,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M100_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD =
{
	"M100_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 100Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD_SHIFT },
	5,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M1000_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD =
{
	"M1000_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 1Gb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD_SHIFT },
	3,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M2500_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD =
{
	"M2500_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 2.5Gb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD_SHIFT },
	4,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M10G_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD =
{
	"M10G_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 10Gb/s and higherlink speed.\n",
#endif
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M5000_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD =
{
	"M5000_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 5.0Gb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD_SHIFT },
	7,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RSVD_SPD_ENCODE_2 *****/
const ru_field_rec PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD =
{
	"RSVD_SPD_ENCODE_2",
#if RU_INCLUDE_DESC
	"",
	"Reserved SPDLNK_LED_SEL[2:0] encoding.\n",
#endif
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD_MASK },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD_SHIFT },
	7,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_FIELDS[] =
{
	&PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING *****/
const ru_reg_rec PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_REG =
{
	"LED_0_LINK_AND_SPEED_ENCODING",
#if RU_INCLUDE_DESC
	"LED Port 0 Link And Speed Encoding Register",
	"",
#endif
	32,
	{ PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	19,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	8,
	PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PMA_LED_LED_1_CNTRL, TYPE: Type_LED_CNTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RX_ACT_EN *****/
const ru_field_rec PMA10_PMA_LED_LED_1_CNTRL_RX_ACT_EN_FIELD =
{
	"RX_ACT_EN",
#if RU_INCLUDE_DESC
	"",
	"Enables RX_SOP event to contribute to the activity.\n",
#endif
	{ PMA10_PMA_LED_LED_1_CNTRL_RX_ACT_EN_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_CNTRL_RX_ACT_EN_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_CNTRL_RX_ACT_EN_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TX_ACT_EN *****/
const ru_field_rec PMA10_PMA_LED_LED_1_CNTRL_TX_ACT_EN_FIELD =
{
	"TX_ACT_EN",
#if RU_INCLUDE_DESC
	"",
	"Enables TX_SOP event to contribute to the activity.\n",
#endif
	{ PMA10_PMA_LED_LED_1_CNTRL_TX_ACT_EN_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_CNTRL_TX_ACT_EN_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_CNTRL_TX_ACT_EN_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED0_ACT_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD =
{
	"SPDLNK_LED0_ACT_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects source of the activity for SPDLNK_LED[0]:\n0 : LED is 0 when link is up and blinks when there is activity.\n1 : LED is 1 and blinks when there is activity.\n",
#endif
	{ PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED1_ACT_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD =
{
	"SPDLNK_LED1_ACT_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects source of activity for SPDLNK_LED[1]. For encoding see description for spdlnk_led0_act_sel.\n",
#endif
	{ PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED2_ACT_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD =
{
	"SPDLNK_LED2_ACT_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects source of activity for SPDLNK_LED[2]. For encoding see description for spdlnk_led0_act_sel.\n",
#endif
	{ PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ACT_LED_ACT_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_1_CNTRL_ACT_LED_ACT_SEL_FIELD =
{
	"ACT_LED_ACT_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects source of activity for ACT_LED. For encoding see description for spdlnk_led0_act_sel.\n",
#endif
	{ PMA10_PMA_LED_LED_1_CNTRL_ACT_LED_ACT_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_CNTRL_ACT_LED_ACT_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_CNTRL_ACT_LED_ACT_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED0_ACT_POL_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD =
{
	"SPDLNK_LED0_ACT_POL_SEL",
#if RU_INCLUDE_DESC
	"",
	"When set to 1'b1 inverts polarity of the activity signal that is used for SPDLNK_LED[0]. Applicable only when the activity drives this LED.\n",
#endif
	{ PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED1_ACT_POL_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD =
{
	"SPDLNK_LED1_ACT_POL_SEL",
#if RU_INCLUDE_DESC
	"",
	"When set to 1'b1 inverts polarity of the activity signal that is used for SPDLNK_LED[1]. Applicable only when the activity drives this LED.\n",
#endif
	{ PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED2_ACT_POL_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD =
{
	"SPDLNK_LED2_ACT_POL_SEL",
#if RU_INCLUDE_DESC
	"",
	"When set to 1'b1 inverts polarity of the activity signal that is used for SPDLNK_LED[2]. Applicable only when the activity drives this LED.\n",
#endif
	{ PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ACT_LED_POL_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_1_CNTRL_ACT_LED_POL_SEL_FIELD =
{
	"ACT_LED_POL_SEL",
#if RU_INCLUDE_DESC
	"",
	"When set to 1'b1 inverts polarity of the activity signal that is used for ACT_LED.\n",
#endif
	{ PMA10_PMA_LED_LED_1_CNTRL_ACT_LED_POL_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_CNTRL_ACT_LED_POL_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_CNTRL_ACT_LED_POL_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LED_SPD_OVRD *****/
const ru_field_rec PMA10_PMA_LED_LED_1_CNTRL_LED_SPD_OVRD_FIELD =
{
	"LED_SPD_OVRD",
#if RU_INCLUDE_DESC
	"",
	"LED speed override. Default encoding is:\n000 : 10Mb/s.\n001 : 100Mb/s.\n010 : 1000Mb/s.\n011 : 2.5Gb/s.\n100 : 10Gb/s or higher.\n101 : 5Gb/s.\n110 : Custom speed 2.\n111 : no-link.\nUsing this register LED speeds can be encoded in any way that suits customer application.\n",
#endif
	{ PMA10_PMA_LED_LED_1_CNTRL_LED_SPD_OVRD_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_CNTRL_LED_SPD_OVRD_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_CNTRL_LED_SPD_OVRD_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LNK_STATUS_OVRD *****/
const ru_field_rec PMA10_PMA_LED_LED_1_CNTRL_LNK_STATUS_OVRD_FIELD =
{
	"LNK_STATUS_OVRD",
#if RU_INCLUDE_DESC
	"",
	"Link status override. Used only for LED.\n",
#endif
	{ PMA10_PMA_LED_LED_1_CNTRL_LNK_STATUS_OVRD_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_CNTRL_LNK_STATUS_OVRD_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_CNTRL_LNK_STATUS_OVRD_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPD_OVRD_EN *****/
const ru_field_rec PMA10_PMA_LED_LED_1_CNTRL_SPD_OVRD_EN_FIELD =
{
	"SPD_OVRD_EN",
#if RU_INCLUDE_DESC
	"",
	"When this bit is set MAC/PHY provided speed indications are overridden using led_spd_ovrd[2:0].\n",
#endif
	{ PMA10_PMA_LED_LED_1_CNTRL_SPD_OVRD_EN_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_CNTRL_SPD_OVRD_EN_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_CNTRL_SPD_OVRD_EN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LNK_OVRD_EN *****/
const ru_field_rec PMA10_PMA_LED_LED_1_CNTRL_LNK_OVRD_EN_FIELD =
{
	"LNK_OVRD_EN",
#if RU_INCLUDE_DESC
	"",
	"When this bit is set MAC/PHY provided link indication is overridden using lnk_status_ovrd.\n",
#endif
	{ PMA10_PMA_LED_LED_1_CNTRL_LNK_OVRD_EN_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_CNTRL_LNK_OVRD_EN_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_CNTRL_LNK_OVRD_EN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PMA_LED_LED_1_CNTRL_FIELDS[] =
{
	&PMA10_PMA_LED_LED_1_CNTRL_RX_ACT_EN_FIELD,
	&PMA10_PMA_LED_LED_1_CNTRL_TX_ACT_EN_FIELD,
	&PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD,
	&PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD,
	&PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD,
	&PMA10_PMA_LED_LED_1_CNTRL_ACT_LED_ACT_SEL_FIELD,
	&PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD,
	&PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD,
	&PMA10_PMA_LED_LED_1_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD,
	&PMA10_PMA_LED_LED_1_CNTRL_ACT_LED_POL_SEL_FIELD,
	&PMA10_PMA_LED_LED_1_CNTRL_LED_SPD_OVRD_FIELD,
	&PMA10_PMA_LED_LED_1_CNTRL_LNK_STATUS_OVRD_FIELD,
	&PMA10_PMA_LED_LED_1_CNTRL_SPD_OVRD_EN_FIELD,
	&PMA10_PMA_LED_LED_1_CNTRL_LNK_OVRD_EN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PMA_LED_LED_1_CNTRL *****/
const ru_reg_rec PMA10_PMA_LED_LED_1_CNTRL_REG =
{
	"LED_1_CNTRL",
#if RU_INCLUDE_DESC
	"LED 0 Control Register",
	"",
#endif
	32,
	{ PMA10_PMA_LED_LED_1_CNTRL_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	20,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	14,
	PMA10_PMA_LED_LED_1_CNTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL, TYPE: Type_PMA_LINK_AND_SPEED_ENCODING_SEL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_NO_LINK_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD =
{
	"SEL_NO_LINK_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for the no-link state.\n",
#endif
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_10M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD =
{
	"SEL_10M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 10Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_100M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD =
{
	"SEL_100M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 100Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_1000M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD =
{
	"SEL_1000M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 1000Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_2500M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD =
{
	"SEL_2500M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 2500Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_10G_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD =
{
	"SEL_10G_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 10Gb/s and higher link speed.\nWhen SPDLNK_LED_SEL[x] = 1'b0, SPDLNK_LED[x] is driven by bits [23:0] of Link and Speed Encoding Register.\nWhen SPDLNK_LED_SEL[x] = 1'b1, SPDLNK_LED[x] is driven by the activity.\n",
#endif
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_5000M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD =
{
	"SEL_5000M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 5000Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RSVD_SEL_SPD_ENCODE_2 *****/
const ru_field_rec PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD =
{
	"RSVD_SEL_SPD_ENCODE_2",
#if RU_INCLUDE_DESC
	"",
	"Reserved SPDLNK_LED_SEL[2:0] encoding select.\n",
#endif
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_FIELDS[] =
{
	&PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL *****/
const ru_reg_rec PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_REG =
{
	"LED_1_LINK_AND_SPEED_ENCODING_SEL",
#if RU_INCLUDE_DESC
	"LED Port 1 Link And Speed Encoding Selection Register",
	"",
#endif
	32,
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	21,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	8,
	PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING, TYPE: Type_PMA_LINK_AND_SPEED_ENCODING
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: NO_LINK_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD =
{
	"NO_LINK_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for the no-link state.\n",
#endif
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD_SHIFT },
	7,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M10_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD =
{
	"M10_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 10Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD_SHIFT },
	6,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M100_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD =
{
	"M100_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 100Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD_SHIFT },
	5,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M1000_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD =
{
	"M1000_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 1Gb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD_SHIFT },
	3,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M2500_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD =
{
	"M2500_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 2.5Gb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD_SHIFT },
	4,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M10G_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD =
{
	"M10G_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 10Gb/s and higherlink speed.\n",
#endif
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M5000_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD =
{
	"M5000_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 5.0Gb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD_SHIFT },
	7,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RSVD_SPD_ENCODE_2 *****/
const ru_field_rec PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD =
{
	"RSVD_SPD_ENCODE_2",
#if RU_INCLUDE_DESC
	"",
	"Reserved SPDLNK_LED_SEL[2:0] encoding.\n",
#endif
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD_MASK },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD_SHIFT },
	7,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_FIELDS[] =
{
	&PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING *****/
const ru_reg_rec PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_REG =
{
	"LED_1_LINK_AND_SPEED_ENCODING",
#if RU_INCLUDE_DESC
	"LED Port 1 Link And Speed Encoding Register",
	"",
#endif
	32,
	{ PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	22,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	8,
	PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PMA_LED_LED_2_CNTRL, TYPE: Type_LED_CNTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RX_ACT_EN *****/
const ru_field_rec PMA10_PMA_LED_LED_2_CNTRL_RX_ACT_EN_FIELD =
{
	"RX_ACT_EN",
#if RU_INCLUDE_DESC
	"",
	"Enables RX_SOP event to contribute to the activity.\n",
#endif
	{ PMA10_PMA_LED_LED_2_CNTRL_RX_ACT_EN_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_CNTRL_RX_ACT_EN_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_CNTRL_RX_ACT_EN_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TX_ACT_EN *****/
const ru_field_rec PMA10_PMA_LED_LED_2_CNTRL_TX_ACT_EN_FIELD =
{
	"TX_ACT_EN",
#if RU_INCLUDE_DESC
	"",
	"Enables TX_SOP event to contribute to the activity.\n",
#endif
	{ PMA10_PMA_LED_LED_2_CNTRL_TX_ACT_EN_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_CNTRL_TX_ACT_EN_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_CNTRL_TX_ACT_EN_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED0_ACT_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD =
{
	"SPDLNK_LED0_ACT_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects source of the activity for SPDLNK_LED[0]:\n0 : LED is 0 when link is up and blinks when there is activity.\n1 : LED is 1 and blinks when there is activity.\n",
#endif
	{ PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED1_ACT_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD =
{
	"SPDLNK_LED1_ACT_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects source of activity for SPDLNK_LED[1]. For encoding see description for spdlnk_led0_act_sel.\n",
#endif
	{ PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED2_ACT_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD =
{
	"SPDLNK_LED2_ACT_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects source of activity for SPDLNK_LED[2]. For encoding see description for spdlnk_led0_act_sel.\n",
#endif
	{ PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ACT_LED_ACT_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_2_CNTRL_ACT_LED_ACT_SEL_FIELD =
{
	"ACT_LED_ACT_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects source of activity for ACT_LED. For encoding see description for spdlnk_led0_act_sel.\n",
#endif
	{ PMA10_PMA_LED_LED_2_CNTRL_ACT_LED_ACT_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_CNTRL_ACT_LED_ACT_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_CNTRL_ACT_LED_ACT_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED0_ACT_POL_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD =
{
	"SPDLNK_LED0_ACT_POL_SEL",
#if RU_INCLUDE_DESC
	"",
	"When set to 1'b1 inverts polarity of the activity signal that is used for SPDLNK_LED[0]. Applicable only when the activity drives this LED.\n",
#endif
	{ PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED1_ACT_POL_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD =
{
	"SPDLNK_LED1_ACT_POL_SEL",
#if RU_INCLUDE_DESC
	"",
	"When set to 1'b1 inverts polarity of the activity signal that is used for SPDLNK_LED[1]. Applicable only when the activity drives this LED.\n",
#endif
	{ PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED2_ACT_POL_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD =
{
	"SPDLNK_LED2_ACT_POL_SEL",
#if RU_INCLUDE_DESC
	"",
	"When set to 1'b1 inverts polarity of the activity signal that is used for SPDLNK_LED[2]. Applicable only when the activity drives this LED.\n",
#endif
	{ PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ACT_LED_POL_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_2_CNTRL_ACT_LED_POL_SEL_FIELD =
{
	"ACT_LED_POL_SEL",
#if RU_INCLUDE_DESC
	"",
	"When set to 1'b1 inverts polarity of the activity signal that is used for ACT_LED.\n",
#endif
	{ PMA10_PMA_LED_LED_2_CNTRL_ACT_LED_POL_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_CNTRL_ACT_LED_POL_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_CNTRL_ACT_LED_POL_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LED_SPD_OVRD *****/
const ru_field_rec PMA10_PMA_LED_LED_2_CNTRL_LED_SPD_OVRD_FIELD =
{
	"LED_SPD_OVRD",
#if RU_INCLUDE_DESC
	"",
	"LED speed override. Default encoding is:\n000 : 10Mb/s.\n001 : 100Mb/s.\n010 : 1000Mb/s.\n011 : 2.5Gb/s.\n100 : 10Gb/s or higher.\n101 : 5Gb/s.\n110 : Custom speed 2.\n111 : no-link.\nUsing this register LED speeds can be encoded in any way that suits customer application.\n",
#endif
	{ PMA10_PMA_LED_LED_2_CNTRL_LED_SPD_OVRD_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_CNTRL_LED_SPD_OVRD_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_CNTRL_LED_SPD_OVRD_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LNK_STATUS_OVRD *****/
const ru_field_rec PMA10_PMA_LED_LED_2_CNTRL_LNK_STATUS_OVRD_FIELD =
{
	"LNK_STATUS_OVRD",
#if RU_INCLUDE_DESC
	"",
	"Link status override. Used only for LED.\n",
#endif
	{ PMA10_PMA_LED_LED_2_CNTRL_LNK_STATUS_OVRD_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_CNTRL_LNK_STATUS_OVRD_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_CNTRL_LNK_STATUS_OVRD_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPD_OVRD_EN *****/
const ru_field_rec PMA10_PMA_LED_LED_2_CNTRL_SPD_OVRD_EN_FIELD =
{
	"SPD_OVRD_EN",
#if RU_INCLUDE_DESC
	"",
	"When this bit is set MAC/PHY provided speed indications are overridden using led_spd_ovrd[2:0].\n",
#endif
	{ PMA10_PMA_LED_LED_2_CNTRL_SPD_OVRD_EN_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_CNTRL_SPD_OVRD_EN_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_CNTRL_SPD_OVRD_EN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LNK_OVRD_EN *****/
const ru_field_rec PMA10_PMA_LED_LED_2_CNTRL_LNK_OVRD_EN_FIELD =
{
	"LNK_OVRD_EN",
#if RU_INCLUDE_DESC
	"",
	"When this bit is set MAC/PHY provided link indication is overridden using lnk_status_ovrd.\n",
#endif
	{ PMA10_PMA_LED_LED_2_CNTRL_LNK_OVRD_EN_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_CNTRL_LNK_OVRD_EN_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_CNTRL_LNK_OVRD_EN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PMA_LED_LED_2_CNTRL_FIELDS[] =
{
	&PMA10_PMA_LED_LED_2_CNTRL_RX_ACT_EN_FIELD,
	&PMA10_PMA_LED_LED_2_CNTRL_TX_ACT_EN_FIELD,
	&PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD,
	&PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD,
	&PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD,
	&PMA10_PMA_LED_LED_2_CNTRL_ACT_LED_ACT_SEL_FIELD,
	&PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD,
	&PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD,
	&PMA10_PMA_LED_LED_2_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD,
	&PMA10_PMA_LED_LED_2_CNTRL_ACT_LED_POL_SEL_FIELD,
	&PMA10_PMA_LED_LED_2_CNTRL_LED_SPD_OVRD_FIELD,
	&PMA10_PMA_LED_LED_2_CNTRL_LNK_STATUS_OVRD_FIELD,
	&PMA10_PMA_LED_LED_2_CNTRL_SPD_OVRD_EN_FIELD,
	&PMA10_PMA_LED_LED_2_CNTRL_LNK_OVRD_EN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PMA_LED_LED_2_CNTRL *****/
const ru_reg_rec PMA10_PMA_LED_LED_2_CNTRL_REG =
{
	"LED_2_CNTRL",
#if RU_INCLUDE_DESC
	"LED 2 Control Register",
	"",
#endif
	32,
	{ PMA10_PMA_LED_LED_2_CNTRL_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	23,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	14,
	PMA10_PMA_LED_LED_2_CNTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL, TYPE: Type_PMA_LINK_AND_SPEED_ENCODING_SEL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_NO_LINK_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD =
{
	"SEL_NO_LINK_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for the no-link state.\n",
#endif
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_10M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD =
{
	"SEL_10M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 10Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_100M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD =
{
	"SEL_100M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 100Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_1000M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD =
{
	"SEL_1000M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 1000Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_2500M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD =
{
	"SEL_2500M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 2500Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_10G_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD =
{
	"SEL_10G_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 10Gb/s and higher link speed.\nWhen SPDLNK_LED_SEL[x] = 1'b0, SPDLNK_LED[x] is driven by bits [23:0] of Link and Speed Encoding Register.\nWhen SPDLNK_LED_SEL[x] = 1'b1, SPDLNK_LED[x] is driven by the activity.\n",
#endif
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_5000M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD =
{
	"SEL_5000M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 5000Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RSVD_SEL_SPD_ENCODE_2 *****/
const ru_field_rec PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD =
{
	"RSVD_SEL_SPD_ENCODE_2",
#if RU_INCLUDE_DESC
	"",
	"Reserved SPDLNK_LED_SEL[2:0] encoding select.\n",
#endif
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_FIELDS[] =
{
	&PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL *****/
const ru_reg_rec PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_REG =
{
	"LED_2_LINK_AND_SPEED_ENCODING_SEL",
#if RU_INCLUDE_DESC
	"LED Port 2 Link And Speed Encoding Selection Register",
	"",
#endif
	32,
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	24,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	8,
	PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING, TYPE: Type_PMA_LINK_AND_SPEED_ENCODING
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: NO_LINK_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD =
{
	"NO_LINK_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for the no-link state.\n",
#endif
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD_SHIFT },
	7,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M10_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD =
{
	"M10_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 10Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD_SHIFT },
	6,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M100_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD =
{
	"M100_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 100Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD_SHIFT },
	5,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M1000_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD =
{
	"M1000_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 1Gb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD_SHIFT },
	3,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M2500_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD =
{
	"M2500_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 2.5Gb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD_SHIFT },
	4,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M10G_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD =
{
	"M10G_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 10Gb/s and higherlink speed.\n",
#endif
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M5000_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD =
{
	"M5000_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 5.0Gb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD_SHIFT },
	7,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RSVD_SPD_ENCODE_2 *****/
const ru_field_rec PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD =
{
	"RSVD_SPD_ENCODE_2",
#if RU_INCLUDE_DESC
	"",
	"Reserved SPDLNK_LED_SEL[2:0] encoding.\n",
#endif
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD_MASK },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD_SHIFT },
	7,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_FIELDS[] =
{
	&PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING *****/
const ru_reg_rec PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_REG =
{
	"LED_2_LINK_AND_SPEED_ENCODING",
#if RU_INCLUDE_DESC
	"LED Port 2 Link And Speed Encoding Register",
	"",
#endif
	32,
	{ PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	25,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	8,
	PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PMA_LED_LED_3_CNTRL, TYPE: Type_LED_CNTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RX_ACT_EN *****/
const ru_field_rec PMA10_PMA_LED_LED_3_CNTRL_RX_ACT_EN_FIELD =
{
	"RX_ACT_EN",
#if RU_INCLUDE_DESC
	"",
	"Enables RX_SOP event to contribute to the activity.\n",
#endif
	{ PMA10_PMA_LED_LED_3_CNTRL_RX_ACT_EN_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_CNTRL_RX_ACT_EN_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_CNTRL_RX_ACT_EN_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TX_ACT_EN *****/
const ru_field_rec PMA10_PMA_LED_LED_3_CNTRL_TX_ACT_EN_FIELD =
{
	"TX_ACT_EN",
#if RU_INCLUDE_DESC
	"",
	"Enables TX_SOP event to contribute to the activity.\n",
#endif
	{ PMA10_PMA_LED_LED_3_CNTRL_TX_ACT_EN_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_CNTRL_TX_ACT_EN_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_CNTRL_TX_ACT_EN_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED0_ACT_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD =
{
	"SPDLNK_LED0_ACT_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects source of the activity for SPDLNK_LED[0]:\n0 : LED is 0 when link is up and blinks when there is activity.\n1 : LED is 1 and blinks when there is activity.\n",
#endif
	{ PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED1_ACT_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD =
{
	"SPDLNK_LED1_ACT_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects source of activity for SPDLNK_LED[1]. For encoding see description for spdlnk_led0_act_sel.\n",
#endif
	{ PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED2_ACT_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD =
{
	"SPDLNK_LED2_ACT_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects source of activity for SPDLNK_LED[2]. For encoding see description for spdlnk_led0_act_sel.\n",
#endif
	{ PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ACT_LED_ACT_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_3_CNTRL_ACT_LED_ACT_SEL_FIELD =
{
	"ACT_LED_ACT_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects source of activity for ACT_LED. For encoding see description for spdlnk_led0_act_sel.\n",
#endif
	{ PMA10_PMA_LED_LED_3_CNTRL_ACT_LED_ACT_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_CNTRL_ACT_LED_ACT_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_CNTRL_ACT_LED_ACT_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED0_ACT_POL_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD =
{
	"SPDLNK_LED0_ACT_POL_SEL",
#if RU_INCLUDE_DESC
	"",
	"When set to 1'b1 inverts polarity of the activity signal that is used for SPDLNK_LED[0]. Applicable only when the activity drives this LED.\n",
#endif
	{ PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED1_ACT_POL_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD =
{
	"SPDLNK_LED1_ACT_POL_SEL",
#if RU_INCLUDE_DESC
	"",
	"When set to 1'b1 inverts polarity of the activity signal that is used for SPDLNK_LED[1]. Applicable only when the activity drives this LED.\n",
#endif
	{ PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPDLNK_LED2_ACT_POL_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD =
{
	"SPDLNK_LED2_ACT_POL_SEL",
#if RU_INCLUDE_DESC
	"",
	"When set to 1'b1 inverts polarity of the activity signal that is used for SPDLNK_LED[2]. Applicable only when the activity drives this LED.\n",
#endif
	{ PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ACT_LED_POL_SEL *****/
const ru_field_rec PMA10_PMA_LED_LED_3_CNTRL_ACT_LED_POL_SEL_FIELD =
{
	"ACT_LED_POL_SEL",
#if RU_INCLUDE_DESC
	"",
	"When set to 1'b1 inverts polarity of the activity signal that is used for ACT_LED.\n",
#endif
	{ PMA10_PMA_LED_LED_3_CNTRL_ACT_LED_POL_SEL_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_CNTRL_ACT_LED_POL_SEL_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_CNTRL_ACT_LED_POL_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LED_SPD_OVRD *****/
const ru_field_rec PMA10_PMA_LED_LED_3_CNTRL_LED_SPD_OVRD_FIELD =
{
	"LED_SPD_OVRD",
#if RU_INCLUDE_DESC
	"",
	"LED speed override. Default encoding is:\n000 : 10Mb/s.\n001 : 100Mb/s.\n010 : 1000Mb/s.\n011 : 2.5Gb/s.\n100 : 10Gb/s or higher.\n101 : 5Gb/s.\n110 : Custom speed 2.\n111 : no-link.\nUsing this register LED speeds can be encoded in any way that suits customer application.\n",
#endif
	{ PMA10_PMA_LED_LED_3_CNTRL_LED_SPD_OVRD_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_CNTRL_LED_SPD_OVRD_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_CNTRL_LED_SPD_OVRD_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LNK_STATUS_OVRD *****/
const ru_field_rec PMA10_PMA_LED_LED_3_CNTRL_LNK_STATUS_OVRD_FIELD =
{
	"LNK_STATUS_OVRD",
#if RU_INCLUDE_DESC
	"",
	"Link status override. Used only for LED.\n",
#endif
	{ PMA10_PMA_LED_LED_3_CNTRL_LNK_STATUS_OVRD_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_CNTRL_LNK_STATUS_OVRD_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_CNTRL_LNK_STATUS_OVRD_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPD_OVRD_EN *****/
const ru_field_rec PMA10_PMA_LED_LED_3_CNTRL_SPD_OVRD_EN_FIELD =
{
	"SPD_OVRD_EN",
#if RU_INCLUDE_DESC
	"",
	"When this bit is set MAC/PHY provided speed indications are overridden using led_spd_ovrd[2:0].\n",
#endif
	{ PMA10_PMA_LED_LED_3_CNTRL_SPD_OVRD_EN_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_CNTRL_SPD_OVRD_EN_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_CNTRL_SPD_OVRD_EN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LNK_OVRD_EN *****/
const ru_field_rec PMA10_PMA_LED_LED_3_CNTRL_LNK_OVRD_EN_FIELD =
{
	"LNK_OVRD_EN",
#if RU_INCLUDE_DESC
	"",
	"When this bit is set MAC/PHY provided link indication is overridden using lnk_status_ovrd.\n",
#endif
	{ PMA10_PMA_LED_LED_3_CNTRL_LNK_OVRD_EN_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_CNTRL_LNK_OVRD_EN_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_CNTRL_LNK_OVRD_EN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PMA_LED_LED_3_CNTRL_FIELDS[] =
{
	&PMA10_PMA_LED_LED_3_CNTRL_RX_ACT_EN_FIELD,
	&PMA10_PMA_LED_LED_3_CNTRL_TX_ACT_EN_FIELD,
	&PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED0_ACT_SEL_FIELD,
	&PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED1_ACT_SEL_FIELD,
	&PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED2_ACT_SEL_FIELD,
	&PMA10_PMA_LED_LED_3_CNTRL_ACT_LED_ACT_SEL_FIELD,
	&PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED0_ACT_POL_SEL_FIELD,
	&PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED1_ACT_POL_SEL_FIELD,
	&PMA10_PMA_LED_LED_3_CNTRL_SPDLNK_LED2_ACT_POL_SEL_FIELD,
	&PMA10_PMA_LED_LED_3_CNTRL_ACT_LED_POL_SEL_FIELD,
	&PMA10_PMA_LED_LED_3_CNTRL_LED_SPD_OVRD_FIELD,
	&PMA10_PMA_LED_LED_3_CNTRL_LNK_STATUS_OVRD_FIELD,
	&PMA10_PMA_LED_LED_3_CNTRL_SPD_OVRD_EN_FIELD,
	&PMA10_PMA_LED_LED_3_CNTRL_LNK_OVRD_EN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PMA_LED_LED_3_CNTRL *****/
const ru_reg_rec PMA10_PMA_LED_LED_3_CNTRL_REG =
{
	"LED_3_CNTRL",
#if RU_INCLUDE_DESC
	"LED 3 Control Register",
	"",
#endif
	32,
	{ PMA10_PMA_LED_LED_3_CNTRL_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	26,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	14,
	PMA10_PMA_LED_LED_3_CNTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL, TYPE: Type_PMA_LINK_AND_SPEED_ENCODING_SEL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_NO_LINK_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD =
{
	"SEL_NO_LINK_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for the no-link state.\n",
#endif
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_10M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD =
{
	"SEL_10M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 10Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_100M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD =
{
	"SEL_100M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 100Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_1000M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD =
{
	"SEL_1000M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 1000Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_2500M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD =
{
	"SEL_2500M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 2500Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_10G_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD =
{
	"SEL_10G_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 10Gb/s and higher link speed.\nWhen SPDLNK_LED_SEL[x] = 1'b0, SPDLNK_LED[x] is driven by bits [23:0] of Link and Speed Encoding Register.\nWhen SPDLNK_LED_SEL[x] = 1'b1, SPDLNK_LED[x] is driven by the activity.\n",
#endif
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEL_5000M_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD =
{
	"SEL_5000M_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED_SEL[2:0] encoding for 5000Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RSVD_SEL_SPD_ENCODE_2 *****/
const ru_field_rec PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD =
{
	"RSVD_SEL_SPD_ENCODE_2",
#if RU_INCLUDE_DESC
	"",
	"Reserved SPDLNK_LED_SEL[2:0] encoding select.\n",
#endif
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_FIELDS[] =
{
	&PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_NO_LINK_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_10M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_100M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_1000M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_2500M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_10G_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_SEL_5000M_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_RSVD_SEL_SPD_ENCODE_2_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL *****/
const ru_reg_rec PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_REG =
{
	"LED_3_LINK_AND_SPEED_ENCODING_SEL",
#if RU_INCLUDE_DESC
	"LED Port 3 Link And Speed Encoding Selection Register",
	"",
#endif
	32,
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	27,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	8,
	PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING, TYPE: Type_PMA_LINK_AND_SPEED_ENCODING
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: NO_LINK_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD =
{
	"NO_LINK_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for the no-link state.\n",
#endif
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD_SHIFT },
	7,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M10_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD =
{
	"M10_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 10Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD_SHIFT },
	6,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M100_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD =
{
	"M100_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 100Mb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD_SHIFT },
	5,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M1000_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD =
{
	"M1000_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 1Gb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD_SHIFT },
	3,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M2500_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD =
{
	"M2500_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 2.5Gb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD_SHIFT },
	4,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M10G_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD =
{
	"M10G_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 10Gb/s and higherlink speed.\n",
#endif
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: M5000_ENCODE *****/
const ru_field_rec PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD =
{
	"M5000_ENCODE",
#if RU_INCLUDE_DESC
	"",
	"SPDLNK_LED[2:0] encoding for 5.0Gb/s link speed.\n",
#endif
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD_SHIFT },
	7,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RSVD_SPD_ENCODE_2 *****/
const ru_field_rec PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD =
{
	"RSVD_SPD_ENCODE_2",
#if RU_INCLUDE_DESC
	"",
	"Reserved SPDLNK_LED_SEL[2:0] encoding.\n",
#endif
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD_MASK },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD_WIDTH },
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD_SHIFT },
	7,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_FIELDS[] =
{
	&PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_NO_LINK_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M10_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M100_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M1000_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M2500_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M10G_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_M5000_ENCODE_FIELD,
	&PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_RSVD_SPD_ENCODE_2_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING *****/
const ru_reg_rec PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_REG =
{
	"LED_3_LINK_AND_SPEED_ENCODING",
#if RU_INCLUDE_DESC
	"LED Port 3 Link And Speed Encoding Register",
	"",
#endif
	32,
	{ PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	28,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	8,
	PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_FIELDS,
#endif
};

unsigned long PMA10_PMA_LED_ADDRS[] =
{
	0x80880800,
};

static const ru_reg_rec *PMA10_PMA_LED_REGS[] =
{
	&PMA10_PMA_LED_LED_ENABLE_CNTRL_REG,
	&PMA10_PMA_LED_AGGREGATE_LED_CNTRL_REG,
	&PMA10_PMA_LED_AGGREGATE_LED_BLINK_RATE_CNTRL_REG,
	&PMA10_PMA_LED_LED_BLINK_RATE_CNTRL_REG,
	&PMA10_PMA_LED_LED_0_CNTRL_REG,
	&PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_SEL_REG,
	&PMA10_PMA_LED_LED_0_LINK_AND_SPEED_ENCODING_REG,
	&PMA10_PMA_LED_LED_1_CNTRL_REG,
	&PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_SEL_REG,
	&PMA10_PMA_LED_LED_1_LINK_AND_SPEED_ENCODING_REG,
	&PMA10_PMA_LED_LED_2_CNTRL_REG,
	&PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_SEL_REG,
	&PMA10_PMA_LED_LED_2_LINK_AND_SPEED_ENCODING_REG,
	&PMA10_PMA_LED_LED_3_CNTRL_REG,
	&PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_SEL_REG,
	&PMA10_PMA_LED_LED_3_LINK_AND_SPEED_ENCODING_REG,
};

const ru_block_rec PMA10_PMA_LED_BLOCK =
{
	"PMA10_PMA_LED",
	{ 0x00000040 },
	PMA10_PMA_LED_ADDRS,
	1,
	16,
	PMA10_PMA_LED_REGS,
};
