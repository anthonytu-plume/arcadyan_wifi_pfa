/*
 * <:copyright-BRCM:2025:DUAL/GPL:standard
 *
 *    Copyright (c) 2025 Broadcom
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

#ifndef __THIN_DQM_H__
#define __THIN_DQM_H__

#define SMC_WORDS_PER_TOKEN	4

enum dqm_dev_idx {
	DQM_DEV_SMC,
	NUM_DQM_DEVS
};

void bcm_dqm_init(void);
int dqm_open(enum dqm_dev_idx dev_idx, int q_idx);
int dqm_read(int q_id, unsigned char *buffer, int count);
int dqm_write(int q_id, unsigned char *buffer, int count);

#endif
