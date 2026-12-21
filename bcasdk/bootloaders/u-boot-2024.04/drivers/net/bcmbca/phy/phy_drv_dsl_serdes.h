// SPDX-License-Identifier: GPL-2.0+
/*
   Copyright (c) 2024 Broadcom Corporation
   All Rights Reserved

 */

/*
 *  Created on: Dec 2016
 *      Author: steven.hsieh@broadcom.com
 */

#ifndef __PHY_DRV_DSL_SERDES_H__
#define __PHY_DRV_DSL_SERDES_H__

#include "phy_drv_dsl_phy.h"
#include "serdes_access.h"

//#define SERDES_REG_WRITE_LOG_CORE 0
void dsl_serdes_reg_dump(int line, phy_dev_t *phy_dev, u16 dev, u16 reg, u16 mask, u16 val);
extern struct mutex serdes_mutex;
#define MAX_SERDES_NUMBER 9
typedef enum
{
	SFP_FIXED_PHY,
	SFP_NO_MODULE,
	SFP_GPON_MODULE,
	SFP_AE_MODULE,
} serdes_sfp_type_t;

enum SERDES_POWER_LEVEL {SERDES_POWER_DOWN, SERDES_POWER_UP};
typedef enum {
	LASER_FLOAT,
	LASER_ON,
	LASER_OFF,
} laser_op_t;

typedef struct phy_serdes_s {
	phy_dsl_priv_m;
	void *priv;
	int phy_type;
	int used;
	int power_mode;

#if defined(CONFIG_BCM96775) || defined(CONFIG_BCM96776)
//#define USE_BVG_PMD_DRIVER
/*
 *  If set, change the lines in Makefile for now before menuconfig is done
 *  # Merlin8 phy1
 *  #ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_68375_68565_4918_6775_6776_),)
 *  ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_68375_68565_4918_),)
 *  # Set merlin8 include on the top over merlin16 shared for PCS
 *  # ccflags-y := -I$(CUR_DIR)/merlin8_phy1/include $(ccflags-y)
 */
#endif

	int silent_start_enabled;
	int power_admin_on;
	int sfp_status;
	int core_num;
	serdes_sfp_type_t sfp_module_type;
	int cur_power_level;
	s16 signal_detect_gpio;
	int serdes_rate_mode;
	int signal_detect_invert;
	phy_speed_t lowest_speed, highest_speed;
	phy_speed_t common_lowest_speed, common_highest_speed;  /* Hi/Lo of cascaded common */
	int lowest_speed_cap, highest_speed_cap;        /* Hi/Lo in speed_cap format */
	int common_lowest_speed_cap, common_highest_speed_cap;
	int flag;
#define FORCE_SPEED_SET_ON_SIG  BIT(0)
#define LANE_STRUCTURE          BIT(1)
#define CORE_STRUCTURE          BIT(2)
#define LINK_WARNING		BIT(3)
	int sgmii_mode;
	int sgmii_an_status;
	int serdes_speed_mode;
	int bp_intf_type;
	int inited;
	int print_log;
	int apd_inited;
	int vco;
	int laser_enable;
	int usxgmii_m_index;
	int adv_caps;

	/* Driver functions */
	char start_fun[0];
	int (*sfp_module_detected)(phy_dev_t *phy_dev);
	void (*link_stats)(phy_dev_t *phy_dev);
	int (*serdes_init)(phy_dev_t *phy_dev);
	//void (*dsl_serdes_speed_detect)(phy_dev_t *phy_dev);
	int (*speed_set)(phy_dev_t *phy_dev, phy_speed_t speed, phy_duplex_t duplex);
	int (*power_set)(phy_dev_t *phy_dev, int powerLevel);
	int (*enable_an)(phy_dev_t *phy_dev);
	int (*enable_multi_speed_an)(phy_dev_t *phy_dev);
	int (*light_detected)(phy_dev_t *phy_dev);
	int (*silent_start_light_detected)(phy_dev_t *phy_dev);   /* For PON/AE dual role device */
	int (*laser_op)(phy_dev_t *phy_dev, int enable);
	char *(*get_firmware_version)(phy_dev_t *phy_dev);
	char end_fun[0];
} phy_serdes_t;

enum {NONSGMII_MODE, SGMII_AUTO, SGMII_FORCE};

static inline char *dsl_serdes_get_firmware_version(phy_dev_t *phy_dev)
{
	phy_serdes_t *phy_serdes = phy_dev->priv;

	if (!(phy_dev->flag & PHY_FLAG_INITED) || !phy_serdes->get_firmware_version)
		return "";

	return phy_serdes->get_firmware_version(phy_dev);
}

#define PHY_IS_SERDES(phy_dev) ( \
		phy_dev->phy_drv->phy_type == PHY_TYPE_138CLASS_SERDES || \
		phy_dev->phy_drv->phy_type == PHY_TYPE_158CLASS_SERDES || \
		phy_dev->phy_drv->phy_type == PHY_TYPE_146CLASS_SERDES)

static inline int dsl_serdes_sfp_laser_op(phy_dev_t *phy_dev,  int enable)
{
	int ret;

	phy_serdes_t *phy_serdes = phy_dev->priv;

	if (!phy_serdes->laser_op)
		return -1;

	if (phy_serdes->laser_enable == enable)
		return 0;

	ret = phy_serdes->laser_op(phy_dev, enable);
	phy_serdes->laser_enable = enable;
	return ret;
}

enum {
	SERDES_OP_RD_PCS,
	SERDES_OP_RD_PMD,
	SERDES_OP_WR_PCS,
	SERDES_OP_WR_PMD,
};

void phy_serdes_polarity_config(phy_dev_t *phy_dev);

static inline void dsl_powerup_serdes(phy_dev_t *phy_dev)
{
	phy_serdes_t *phy_serdes = phy_dev->priv;

	if (phy_serdes->power_set)
		phy_serdes->power_set(phy_dev, SERDES_POWER_UP);
}

static inline void dsl_powerdown_serdes(phy_dev_t *phy_dev)
{
	phy_serdes_t *phy_serdes = phy_dev->priv;

	phy_serdes->link_changed = phy_serdes->cur_power_level == SERDES_POWER_UP;

	if (phy_serdes->power_set && !PhyIsSharedRefClkSet(phy_dev))
		phy_serdes->power_set(phy_dev, SERDES_POWER_DOWN);
}

static inline void dsl_serdes_power_set(phy_dev_t *phy_dev, int enable)
{
	phy_serdes_t *phy_serdes = phy_dev->priv;

	if (!phy_serdes->power_set)
		return;

	if (enable) {
		if (phy_serdes->power_mode == SERDES_NO_POWER_SAVING)
			dsl_powerup_serdes(phy_dev);
	} else {
		dsl_powerdown_serdes(phy_dev);
	}
}


static inline int phy_serdes_sfp_module_detected(phy_dev_t *phy_dev)
{
	phy_serdes_t *phy_serdes = phy_dev->priv;

	if (!phy_serdes->sfp_module_detected)
		return 0;
	return phy_serdes->sfp_module_detected(phy_dev);
}

static inline int phy_dsl_serdes_is_cl49_pcs(phy_dev_t *phy_dev)
{
	int mode;

	mode = (1 << phy_dev_current_inter_phy_type_get(phy_dev));
	if (mode & (INTER_PHY_TYPE_USXGMII_M | INTER_PHY_TYPE_USXGMII_MP_M | INTER_PHY_TYPE_10GBASE_R_M |
				INTER_PHY_TYPE_5GBASE_R_M | INTER_PHY_TYPE_2P5GBASE_R_M | INTER_PHY_TYPE_1GBASE_R_M))
		return 1;

	return 0;
}

static inline void phy_dsl_serdes_access_get_an_status(phy_dev_t *phy_dev)
{
	phy_serdes_t *phy_serdes = phy_dev->priv;
	int lane_index = phy_dev->lane_index;
	u8 an_link_status;

	if (phy_dev->usxgmii_m_type != USXGMII_M_NONE)
		phy_dev->lane_index = phy_serdes->usxgmii_m_index;
	serdes_access_get_an_status(phy_dev, &an_link_status);
	phy_dev->lane_index = lane_index;
	phy_dev->link = an_link_status;
}

static inline void phy_dsl_serdes_access_get_speed(phy_dev_t *phy_dev)
{
	int lane_index = phy_dev->lane_index;
	phy_serdes_t *phy_serdes = phy_dev->priv;

	if (phy_dev->usxgmii_m_type != USXGMII_M_NONE)
		phy_dev->lane_index = phy_serdes->usxgmii_m_index;
	serdes_access_get_speed(phy_dev, &phy_dev->speed);
	phy_dev->lane_index = lane_index;
}

int phy_dsl_serdes_read_status_lock(phy_dev_t *phy_dev);
int phy_dsl_serdes_read_status(phy_dev_t *phy_dev);
int dsl_serdes_caps_get(phy_dev_t *phy_dev, int caps_type, uint32_t *caps);
int phy_dsl_serdes_init(phy_dev_t *phy_dev);
int phy_dsl_serdes_post_init(phy_dev_t *phy_dev);
int phy_dsl_serdes_power_set_lock(phy_dev_t *phy_dev, int enable);
int phy_dsl_serdes_power_get(phy_dev_t *phy_dev, int *enable);
int dsl_phy_enable_an(phy_dev_t *phy_dev);
#if defined(PHY_138CLASS_SERDES)
void serdes_work_around(phy_dev_t *phy_dev);
#else
#define serdes_work_around(phy)
#endif
enum {SFP_MODULE_NOT_DETECTED, SFP_MODULE_DETECTED, SFP_MODULE_I2C_CONF_DETECTED};

int phy_drv_serdes_adjust_speed(phy_dev_t *phy_dev, phy_speed_t max_speed);
int phy_i2c_module_detect(phy_dev_t *phy_dev);
void phy_i2c_module_type_detect(phy_dev_t *phy_dev);
int phy_dev_sltstt_get(phy_dev_t *phy_dev, int *mode);
int phy_dev_sltstt_set(phy_dev_t *phy_dev, int mode);
int dsl_serdes_power_mode_get(phy_dev_t *phy_dev, int *mode);
int dsl_serdes_power_mode_set(phy_dev_t *phy_dev, int mode);
int dsl_serdes_apd_get(phy_dev_t *phy_dev, int *enable);
int dsl_serdes_apd_set_lock(phy_dev_t *phy_dev, int enable);
int dsl_serdes_cfg_speed_set(phy_dev_t *phy_dev, phy_speed_t speed, phy_duplex_t duplex);
int dsl_serdes_cfg_speed_set_lock(phy_dev_t *phy_dev, phy_speed_t speed, phy_duplex_t duplex);
int dsl_serdes_speed_get_lock(phy_dev_t *phy_dev, phy_speed_t *speed, phy_duplex_t *duplex);
int dsl_serdes_inter_phy_types_get(phy_dev_t *phy_dev, inter_phy_types_dir_t if_dir, uint32_t *types);
int phy_dsl_serdes_dt_priv(dt_handle_t handle, uint32_t addr, uint32_t phy_mode, void **_priv);
int phy_dsl_serdes_dev_add_lock(phy_dev_t *phy_dev);
char *dsl_serdes_get_phy_name(phy_dev_t *phy_dev);
int dsl_serdes_check_power(phy_dev_t *phy_dev);

static inline int dsl_serdes_silent_start_supported(phy_dev_t *phy_dev)
{
	phy_serdes_t *phy_serdes = (phy_serdes_t *)phy_dev->priv;

	return phy_serdes->silent_start_light_detected != 0;
}

static inline int dsl_serdes_is_silent_start_enabled(phy_dev_t *phy_dev)
{
	phy_serdes_t *phy_serdes = (phy_serdes_t *)phy_dev->priv;

	return phy_serdes->silent_start_enabled;
}

static inline int dsl_serdes_silent_start_light_detected(phy_dev_t *phy_dev)
{
	phy_serdes_t *phy_serdes = (phy_serdes_t *)phy_dev->priv;
	phy_dev_t *phy_next = phy_dev->cascade_next;

	/* Always return detected for Copper PHY or Copper SFP connection */
	if (phy_serdes->sfp_module_type == SFP_FIXED_PHY || (phy_next->flag & PHY_FLAG_COPPER_SFP_TYPE) ||
	    !dsl_serdes_is_silent_start_enabled(phy_dev))
		return 1;

	if (!phy_serdes->silent_start_light_detected)
		return 1;
	return phy_serdes->silent_start_light_detected(phy_dev);
}

static inline int dsl_serdes_light_detected(phy_dev_t *phy_dev)
{
	phy_serdes_t *phy_serdes = (phy_serdes_t *)phy_dev->priv;
	phy_dev_t *phy_next = phy_dev->cascade_next;

	if (phy_serdes->sfp_module_type == SFP_FIXED_PHY || (phy_next->flag & PHY_FLAG_COPPER_SFP_TYPE))
		return 1;

	if (!phy_serdes->light_detected)
		return 1;
	return phy_serdes->light_detected(phy_dev);
}
#if defined(CONFIG_I2C) && defined(CONFIG_BCM_OPTICALDET)
int phy_drv_dsl_i2c_create_lock(phy_dev_t *phy_dev);
#endif

#endif //__PHY_DRV_DSL_SERDES_H__
