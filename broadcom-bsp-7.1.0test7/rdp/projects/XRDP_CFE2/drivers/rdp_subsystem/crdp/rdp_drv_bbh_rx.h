/*
    <:copyright-BRCM:2015:DUAL/GPL:standard

       Copyright (c) 2015 Broadcom
       All Rights Reserved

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

#ifndef DRV_BBH_RX_H_INCLUDED
#define DRV_BBH_RX_H_INCLUDED

#ifdef __cplusplus
extern "C"
{
#endif

#include <ru.h>
#include <bdmf_interface.h>
#include <rdp_common.h>


/* >>>RDD_BBH_RX_MAC_TYPE */
typedef enum
{
	BBH_RX_MAC_TYPE_FIRST              = 0,
	BBH_RX_MAC_TYPE_OLT_1G_EPON        = 0,
	BBH_RX_MAC_TYPE_OLT_10G_EPON       = 1,
	BBH_RX_MAC_TYPE_OLT_25G_EPON       = 2,
	BBH_RX_MAC_TYPE_OLT_OPTICAL_AE     = 3,
	BBH_RX_MAC_TYPE_OLT_GPON           = 4,
	BBH_RX_MAC_TYPE_OLT_XGPON_XGS      = 5,
	BBH_RX_MAC_TYPE_OLT_HSP            = 6,
	BBH_RX_MAC_TYPE_NNI                = 7,
	BBH_RX_MAC_TYPE_ONU_NNI_WAN        = 8,
	BBH_RX_MAC_TYPE_RESERVED           = 9,
	BBH_RX_MAC_TYPE_ONU_ITU            = 10,
	BBH_RX_MAC_TYPE_ONU_ITU_WITH_TS    = 11,
	BBH_RX_MAC_TYPE_LAST               = 11
} rdd_bbh_rx_mac_type;
/* <<<RDD_BBH_RX_MAC_TYPE */

typedef struct
{
    uint16_t disp_bb_id;
    uint16_t sbpm_bb_id;
    rdd_bbh_rx_mac_type mac_type;
} bbh_rx_config;

/* BBH_RX */
#define BBH_RX_FIRST           0
#define BBH_RX_LAN             0
#define BBH_RX_WAN             1
#define BBH_RX_REPROCESSING    2
#define BBH_RX_NUM_OF_BLOCKS   3
#define BBH_RX_LAST            3

#define SBPM_PACKET_HEADER_OFFSET       8
#define NUM_OF_BBH_RX_CHANNELS          8
#define NUM_OF_BBH_RX                   1
#define EXCLUSIVE_VIQ_INVALID          -1

/* Function prototypes - only functions used in u-boot */
bdmf_error_t drv_bbh_rx_init(uint8_t bbh_id, int num_of_channels_in_this_bbhrx, bbh_rx_config *config);
bdmf_error_t drv_bbh_rx_channel_enable(uint8_t bbh_id, int channel_num, int enable);
bdmf_error_t drv_bbh_rx_set_viq(uint8_t bbh_id, uint8_t channel_num, uint8_t viq_idx, int32_t exclusive_viq_idx);

#ifdef __cplusplus
}
#endif

#endif
