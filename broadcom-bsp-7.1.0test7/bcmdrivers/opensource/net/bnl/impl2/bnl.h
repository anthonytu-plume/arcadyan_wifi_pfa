/*
   <:copyright-BRCM:2024:DUAL/GPL:standard

      Copyright (c) 2024 Broadcom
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

#ifndef ___BNL_H___
#define ___BNL_H___

#define isLogDebug bcmLog_logIsEnabled(BCM_LOG_ID_BNL, BCM_LOG_LEVEL_ERROR)
#define __logDebug(fmt, arg...)   BCM_LOG_DEBUG(BCM_LOG_ID_BNL, fmt, ##arg)
#define __logInfo(fmt, arg...)    BCM_LOG_INFO(BCM_LOG_ID_BNL, fmt, ##arg)
#define __logNotice(fmt, arg...)  BCM_LOG_NOTICE(BCM_LOG_ID_BNL, fmt, ##arg)
#define __logError(fmt, arg...)   BCM_LOG_ERROR(BCM_LOG_ID_BNL, fmt, ##arg)

typedef struct  {
	uint16_t profile_id;
	uint16_t rsvd[4];
} bnl_profile_state_t;

int bnl_cdev_init(void);
void bnl_cdev_uninit(void);
int bcm_score_bnl_request(score_ioctl_t cmd, score_ioctl_data_t *score_data);
int bcm_bnl_get_stats_by_streamid(bnlctl_stream_stats_t *stats);
int bcm_bnl_get_stream_dump_by_streamid(bnlctl_stream_dump_t *stream_dump);
int bcm_bnl_stream_tbl_dump_get_next(bnlctl_stream_dump_t *stream_dump);
int bcm_bnl_get_profile_stats(bnlctl_profile_stats_t *stats);
int bcm_bnl_profile_add(bnlctl_profile_cfg_t *cfg);
int bcm_bnl_profile_delete(bnlctl_profile_cfg_t *cfg);
int bcm_bnl_profile_config_set(bnlctl_profile_cfg_t *cfg);
int bcm_bnl_profile_config_get(bnlctl_profile_cfg_t *cfg);
int bnl_process_profile_mmap(uint8_t profile_id, struct file *file, struct vm_area_struct *vma);
int bnl_profile_claim(uint8_t profile_id, struct file *file);
int bnl_profile_queue_eventfd_set(uint8_t profile_id, uint8_t queue_type, int event_fd);
bool is_valid_bnl_profile(uint8_t profile_id);

int bcm_bnl_ct_start_trace(score_mon_start_data_t *start_cfg);
int bcm_bnl_ct_stop_trace(score_mon_stop_data_t *stop_cfg);
#endif /* ___BNL_H___ */
