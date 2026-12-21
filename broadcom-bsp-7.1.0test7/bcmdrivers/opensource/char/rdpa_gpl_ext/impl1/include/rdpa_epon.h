/*
* <:copyright-BRCM:2013:DUAL/GPL:standard
* 
*    Copyright (c) 2013 Broadcom 
*    All Rights Reserved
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
*/

#ifndef _RDPA_EPON_H
#define _RDPA_EPON_H

#include <bdmf_data_types.h>

/** \defgroup eponmanagement EPON Management
 * Objects in this group control EPON-related configuration
 */

/**
 * \defgroup epon EPON MAC Management
 * \ingroup eponmanagement
 * Epon object represent the EPON MAC. By setting its attributes EPON MAC
 * functionality can be controlled. 
 * @{
 */

/**
 * - In associate mode, each unicast link has to be associated with a mcast link. 
 * same mcast link can be associated with more than one unicast link. "ulink_map"
 * is a bitmap which records the unicast links associated with the mcast link.
 * - In standalone mode, there is no associatation between unicast link and 
 * mcast link.  so, "ulink_map" is unused.
 * The EPON MAC gets configured only when "enable" will set to "yes". 
 */
typedef struct
{
    uint32_t llid;
    uint32_t ulink_map;
    bdmf_boolean enable;
} rdpa_epon_mcast_link_t;

/**
 * Enable EPON MAC FEC in ds and/or us
 */
typedef struct
{
    bdmf_boolean ds;
    bdmf_boolean us;
} rdpa_epon_fec_enable_t;

/**
  * Tx Laser mode
  */
typedef enum
{
    rdpa_epon_laser_tx_off,
    rdpa_epon_laser_tx_burst,
    rdpa_epon_laser_tx_continuous
} rdpa_epon_laser_tx_mode;

/** Epon link MPCP regitration state */
typedef enum
{
    rdpa_epon_link_unregistered,
    rdpa_epon_link_registering,
    rdpa_epon_link_awaiting_register,
    rdpa_epon_link_in_service,
    rdpa_epon_link_awaiting_gate
} rdpa_epon_link_mpcp_state;

/** Epon holdover flags */
typedef enum
{
    rdpa_epon_holdover_noflags = 0,
    rdpa_epon_holdover_rerange = 1
} rdpa_epon_holdover_flags;

/**
 * EPON Holdover
 */
typedef struct 
{
    uint16_t time;
    rdpa_epon_holdover_flags flags;
}__attribute__((__packed__)) rdpa_epon_holdover_t;

/** EPON Rate */
typedef enum
{
    rdpa_epon_rate_1g1g,            /**< epon rate 1_1 */ 
    rdpa_epon_rate_2g1g,            /**< epon rate 2_1 */ 
    rdpa_epon_rate_10g1g,           /**< epon rate 10_1 */ 
    rdpa_epon_rate_10g10g,          /**< epon rate 10_10 */ 
#ifdef EPON_NX25G_SUPPORT
    rdpa_epon_rate_25g10g,          /**< epon rate 25_10 (25G DS / 10G US) */
    rdpa_epon_rate_25g25g,          /**< epon rate 25_25 (25G DS / 25G US, symmetric) */ 
    rdpa_epon_rate_50g25g,          /**< epon rate 50_25 (50G DS / 25G US) */
    rdpa_epon_rate_50g50g,          /**< epon rate 50_50 (50G DS / 50G US, symmetric) */
#endif
    rdpa_epon_rate_last
} rdpa_epon_rate;

/** Epon assign mcast operation */
typedef enum {
    rdpa_epon_mcast_associate_get = 0,
    rdpa_epon_mcast_standalone_get,
    rdpa_epon_mcast_associate_set,
    rdpa_epon_mcast_standalone_set,
} rdpa_epon_assign_mcast_op;

typedef struct
{
    uint16_t pon;
    uint16_t gate;
} rdpa_epon_los_t;

/**
 * a burst cap for each transmission priority
 */
typedef struct
{
    uint16_t priority_0;
    uint16_t priority_1;
    uint16_t priority_2;
    uint16_t priority_3;
    uint16_t priority_4;
    uint16_t priority_5;
    uint16_t priority_6;
    uint16_t priority_7;
} rdpa_epon_burst_cap_per_priority_t;

#ifdef EPON_NX25G_SUPPORT
/* ========== 25G/50G EPON (IEEE 802.3ca) Type Definitions ========== */

/** 25G/50G EPON link type (IEEE 802.3ca) */
typedef enum
{
    rdpa_epon_n25g_link_type_plid = 0,  /**< Physical Link ID (one per ONU) */
    rdpa_epon_n25g_link_type_mlid,      /**< Management LLID (one per ONU) */
    rdpa_epon_n25g_link_type_ulid,      /**< User LLID (multiple for data traffic) */
    rdpa_epon_n25g_link_type_last
} rdpa_epon_n25g_link_type;

/** 25G/50G EPON link state */
typedef enum
{
    rdpa_epon_n25g_link_state_inactive = 0,     /**< Link not in use */
    rdpa_epon_n25g_link_state_registering,      /**< Registration in progress */
    rdpa_epon_n25g_link_state_in_service,       /**< For PLID/MLID: registration complete */
    rdpa_epon_n25g_link_state_active,           /**< For ULID: channel active and carrying traffic */
    rdpa_epon_n25g_link_state_last
} rdpa_epon_n25g_link_state;

/** 25G/50G EPON link structure */
typedef struct
{
    uint16_t llid;                          /**< LLID value (PLID/MLID/ULID) */
    rdpa_epon_n25g_link_type type;         /**< Link type (plid/mlid/ulid) */
    rdpa_epon_n25g_link_state state;       /**< Link state */
} rdpa_epon_n25g_link_t;

/** 25G/50G EPON channel configuration */
typedef struct
{
    bdmf_boolean uc0_enabled;    /**< Upstream Channel 0 enable */
    bdmf_boolean uc1_enabled;    /**< Upstream Channel 1 enable */
    bdmf_boolean dc0_enabled;    /**< Downstream Channel 0 enable */
    bdmf_boolean dc1_enabled;    /**< Downstream Channel 1 enable */
} rdpa_epon_n25g_channel_config_t;

/** 25G/50G EPON sync pattern configuration (IEEE 802.3ca) */
typedef struct
{
    uint16_t sp1_length;   /**< Sync Pattern 1 length (in EQT: 2.56ns for 25G/50G) */
    uint16_t sp2_length;   /**< Sync Pattern 2 length (in EQT) */
    uint16_t sp3_length;   /**< Sync Pattern 3 length (in EQT) */
    uint32_t sync_time;    /**< Synchronization time */
} rdpa_epon_n25g_sync_pattern_t;

/* Channel map bit definitions (for reference) */
#define N25G_CHANNEL_MAP_UC0  0x01  /**< Bit 0: Upstream Channel 0 */
#define N25G_CHANNEL_MAP_UC1  0x02  /**< Bit 1: Upstream Channel 1 */
#define N25G_CHANNEL_MAP_DC0  0x04  /**< Bit 2: Downstream Channel 0 */
#define N25G_CHANNEL_MAP_DC1  0x08  /**< Bit 3: Downstream Channel 1 */

#endif /* EPON_NX25G_SUPPORT */

int rdpa_epon_declare_and_register_to_bdmf(void);
void rdpa_epon_bdmf_unregister(void);

/** @} end of epon Doxygen group */

/** @} end of eponmanagement Doxygen group */


#endif //_RDPA_EPON_H

