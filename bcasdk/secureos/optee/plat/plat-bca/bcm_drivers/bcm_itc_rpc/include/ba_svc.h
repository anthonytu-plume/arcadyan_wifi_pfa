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

#ifndef _BA_SVC_H_
#define _BA_SVC_H_

#include <stdint.h>
#include "itc_msg_defs.h"

#define SECRET_KEY_MAX_LENGTH 512

/* BA service function indices */
enum ba_svc_func_idx
{
	BA_SVC_SEC_GET_KEY = 38,
};

/* Function prototypes */
TEE_Result bcm_itc_rpc_init(void);
int bcm_rpc_sec_get_secret(uint8_t *dst, size_t *size, const uint8_t *key);

#endif /* _BA_SVC_H_ */
