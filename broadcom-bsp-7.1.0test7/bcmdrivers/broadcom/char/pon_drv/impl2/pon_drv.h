/*
  <:copyright-BRCM:2021:proprietary:standard
  
     Copyright (c) 2021 Broadcom 
     All Rights Reserved
  
   This program is the proprietary software of Broadcom and/or its
   licensors, and may only be used, duplicated, modified or distributed pursuant
   to the terms and conditions of a separate, written license agreement executed
   between you and Broadcom (an "Authorized License").  Except as set forth in
   an Authorized License, Broadcom grants no license (express or implied), right
   to use, or waiver of any kind with respect to the Software, and Broadcom
   expressly reserves all rights in and to the Software and all intellectual
   property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
   NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
   BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
  
   Except as expressly set forth in the Authorized License,
  
   1. This program, including its structure, sequence and organization,
      constitutes the valuable trade secrets of Broadcom, and you shall use
      all reasonable efforts to protect the confidentiality thereof, and to
      use this information only in connection with your use of Broadcom
      integrated circuit products.
  
   2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
      AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
      WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
      RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
      ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
      FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
      COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
      TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
      PERFORMANCE OF THE SOFTWARE.
  
   3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
      ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
      INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
      WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
      IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
      OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
      SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
      SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
      LIMITED REMEDY.
  :>
*/


#ifndef __PON_DRV_H_INCLUDED__
#define __PON_DRV_H_INCLUDED__

#include <linux/bcm_log.h>

enum onu_pon_type
{
    ONU_ITUT_INIT,
    ONU_IEEE_INIT,
    ONU_INVALID_VI = 0xFF
};

enum onu_itut
{
    ITUT_XGS = 0,
    ITUT_XGPON = 1,
    ITUT_GPON = 2,
    ITUT_HSP = 3
};

#define IEEE_INVALID_VALUE 0xFF

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
enum onu_ieee
{
    IEEE_EPON_10_10 = 10,
    IEEE_EPON_10_1 = 11,
    IEEE_EPON_2_1 = 12,
    IEEE_EPON_1_1 = 13,
    IEEE_AE_10G = 4, /* deprecated */
    IEEE_AE_5G = 5, /* deprecated */
    IEEE_AE_2_5G = 6, /* deprecated */
    IEEE_AE_1G = 7, /* deprecated */
    IEEE_MPCS_10G = IEEE_INVALID_VALUE, /* Invalid in 68375 */
    IEEE_MPCS_5G = IEEE_INVALID_VALUE,  /* Invalid in 68375 */
    IEEE_MPCS_2_5G = IEEE_INVALID_VALUE,/* Invalid in 68375 */
    IEEE_MPCS_1G = IEEE_INVALID_VALUE,  /* Invalid in 68375 */
    IEEE_EPON_25_25 = IEEE_INVALID_VALUE,
    IEEE_EPON_25_10 = IEEE_INVALID_VALUE
};
#elif defined(CONFIG_BCM968850)
enum onu_ieee
{
    IEEE_EPON_10_10 = IEEE_INVALID_VALUE,
    IEEE_EPON_10_1  = IEEE_INVALID_VALUE,
    IEEE_EPON_2_1   = IEEE_INVALID_VALUE,
    IEEE_EPON_1_1   = IEEE_INVALID_VALUE,
    IEEE_AE_10G     = IEEE_INVALID_VALUE, 
    IEEE_AE_5G      = IEEE_INVALID_VALUE, 
    IEEE_AE_2_5G    = IEEE_INVALID_VALUE, 
    IEEE_AE_1G      = IEEE_INVALID_VALUE, 
    IEEE_MPCS_10G   = IEEE_INVALID_VALUE, 
    IEEE_MPCS_5G    = IEEE_INVALID_VALUE,  
    IEEE_MPCS_2_5G  = IEEE_INVALID_VALUE,
    IEEE_MPCS_1G    = IEEE_INVALID_VALUE,
    IEEE_EPON_25_25 = IEEE_INVALID_VALUE,
    IEEE_EPON_25_10 = IEEE_INVALID_VALUE
};
#else
enum onu_ieee
{
    IEEE_EPON_10_10 = 0,
    IEEE_EPON_10_1 = 1,
    IEEE_EPON_2_1 = 2,
    IEEE_EPON_1_1 = 3,
    IEEE_AE_10G = 4, /* deprecated */
    IEEE_AE_5G = 5, /* deprecated */
    IEEE_AE_2_5G = 6, /* deprecated */
    IEEE_AE_1G = 7, /* deprecated */
    IEEE_MPCS_10G = 8,
    IEEE_MPCS_5G = 9,
    IEEE_MPCS_2_5G = 10,
    IEEE_MPCS_1G = 11,
    IEEE_EPON_25_25 = IEEE_INVALID_VALUE,
    IEEE_EPON_25_10 = IEEE_INVALID_VALUE
};
#endif

enum onu_gearbox_type
{
    GEARBOX_EPON_AH = 1,
    GEARBOX_EPON_AV = 2,
    GEARBOX_GPON = 3,
    GEARBOX_XGS_XGPON1 = 4
};

#define __logDebug(fmt, arg...)   BCM_LOG_DEBUG(BCM_LOG_ID_GPON_SERDES, "SERDES: "fmt, ##arg)
#define __logInfo(fmt, arg...)    BCM_LOG_INFO(BCM_LOG_ID_GPON_SERDES, "SERDES: "fmt, ##arg)
#define __logNotice(fmt, arg...)  BCM_LOG_NOTICE(BCM_LOG_ID_GPON_SERDES, "SERDES: "fmt, ##arg)
#define __logError(fmt, arg...)   BCM_LOG_ERROR(BCM_LOG_ID_GPON_SERDES, "SERDES: "fmt, ##arg)
#define __logLevelSet(level)      bcmLog_setLogLevel(BCM_LOG_ID_GPON_SERDES, level)
#define __logLevelGet()           bcmLog_getLogLevel(BCM_LOG_ID_GPON_SERDES)

int serdes_proc_init(void);
void serdes_proc_uninit(void);
void serdes_eye_graph_display(void);
void reset_ngpon_rx_fifo(void);
void reset_ngpon_tx_fifo(void);
uint16_t get_serdes_vi_pon_type(void);
uint16_t get_serdes_vi_pon_mode(void);
uint8_t get_serdes_vi_gearbox_type(void);
void mark_prbs_generator_enabled(uint32_t enabled);
/* Number of tx-fir values parsed from DT/NVRAM and held in the driver */
#if defined(CONFIG_BCM968850)
#define TX_FIR_ARR_LEN 6
#else
#define TX_FIR_ARR_LEN 5
#endif

/* Number of tx-fir types accepted by get/set_tx_fir_by_type() */
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#define TX_FIR_PAR_NUM 4
#elif defined(CONFIG_BCM968850)
#define TX_FIR_PAR_NUM 6
#else
#define TX_FIR_PAR_NUM 5
#endif

int16_t get_tx_fir_by_type(int tx_fir_type);
int set_tx_fir_by_type(int tx_fir_type, int16_t value);
void start_sd_timer(void);
void stop_sd_timer(void);
int pon_serdes_lof_fixup_cfg(int enable);
void onu_sgb_gbox_tx_fifo_ptr_wr_rd__tx_looptime_reset(int sleep_flag);
void onu_cdr_relock__sgb_gbox_rx_fifo_ptr_wr_rd(int sleep_flag);
#if defined(CONFIG_BCM968850)
int  wan_serdes_uses_wan50(void);
void hsp_on_sync_loss(void);
void hsp_on_sync_detect(void);
void pon_wan_pfb_tx_flush_set(uint8_t tcont, int enable);
#endif

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#define LOAD_MERLIN_UCODE
#endif

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#ifdef LOAD_MERLIN_UCODE
#include "phy_drv.h"
/* Function to get phy_dev for MDIO operations */
phy_dev_t *get_pon_phy_dev(void);
#endif
#endif

#include <linux/serdes_vi_comm.h>

/* Legacy string-based wrappers for backward compatibility */
int netlink_invoke_serdes_job_with_output(const char *msg, uint32_t *results, uint64_t job_timeout_ns);
int netlink_invoke_serdes_job(const char *msg);

#endif  /* __PON_DRV_H_INCLUDED__ */
