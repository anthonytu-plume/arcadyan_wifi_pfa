/* SPDX-License-Identifier: GPL-2.0+
 *
 *  Copyright 2019 Broadcom Ltd.
 */

#ifndef _TPL_COMMON_H
#define _TPL_COMMON_H


#include <ubispl.h>
#include <part.h>
#include <image.h>
#include <bca_sdk.h>

typedef union
{
	struct ubispl_info ubi_info;
	struct disk_partition gpt_info;
} bcaspl_part_info;


int tpl_get_ubi_info( bcaspl_part_info * part_info);
char * tpl_get_imgdev_name(void);
u32 tpl_get_loaded_fit_vol_size(u8 *fit_hdr);
int get_fit_load_vol_id_by_name(bcaspl_part_info *info, struct bcasdk_ctx *sdk_ctx);
#endif



