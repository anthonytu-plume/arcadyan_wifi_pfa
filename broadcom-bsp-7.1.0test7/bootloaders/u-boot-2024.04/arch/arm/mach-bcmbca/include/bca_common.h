/* SPDX-License-Identifier: GPL-2.0+
 *
 *  Copyright 2019 Broadcom Ltd.
 */

#ifndef _BCMBCA_COMMON_H
#define _BCMBCA_COMMON_H

int suffix2shift(char suffix);
int parse_env_string_plus_nums(const char *buffer, char **name, const int maxargs, unsigned long  *args, char *suffixes);
int parse_env_nums(const char *buffer, const int maxargs, unsigned long  *args, char *suffixes);

struct mtd_info *bcmbca_get_image_mtd_device(void);
struct mtd_info *bcmbca_get_nand_mtd_dev(void);
struct mtd_info *bcmbca_get_spinand_mtd_dev(void);
struct mtd_info *bcmbca_get_spinor_mtd_dev(void);
int bcmbca_is_nand_detected(void);
int bcmbca_is_spinand_detected(void);
int bcmbca_is_spinor_detected(void);
int bcmbca_is_emmc_detected(void);

#ifndef CONFIG_BCMBCA_VFBIO
extern char forced_image_media[256];
extern char forced_boot_media[256];

int strcasecmp_image_media(const char *s);
char *get_image_media(void);
char *get_loader_media(void);

u64 nand_get_part_extra_bytes(char *partition_prefix);
u64 nand_get_avail_space(char *update_vol_name);

int nand_get_vol_info(char *vol_name, int *vol_id, u64 *vol_size);
int emmc_get_vol_info(char *vol_name, int *vol_id, u64 *vol_size);
int emmc_rdwr_userdata_part(char *part_name, ulong addr, ulong size, int write);

#endif
extern int forced_updates;
int get_active_img_idx(void);
int set_active_img_idx(int img_idx);
int prpl_get_booted_bank(void);

u32 bcmbca_get_chipid(void);
u32 bcmbca_get_chiprev(void);
int bcmbca_misc_io_drv_reg(void);
void __iomem *bcmbca_get_ioreg(const char *name);
int bcmbca_get_prop32(const char *name, u32 *value);

void bcmbca_enable_memc_sram(u64 addr, u64 size);
void bcmbca_disable_memc_sram(void);

void print_chipinfo(void);
void boost_cpu_clock(void);
int set_cpu_freq(int freqMHz);

void bcm_board_boot_fdt_fixup_from_fit(void *fit_img_ptr);
int get_binary_from_bundle(ulong bundle, const char *conf_name, const char *name, char **bin_name, ulong *addr, ulong *size);
u32 get_image_bundle_type(ulong bundle_addr);
int get_img_linux_boot_config(void *fit, char *bid, char *config, int size);
void init_cli_cb_arr(void);
void register_cli_job_cb(unsigned long time_period, void (*job_cb)(void));
void unregister_cli_job_cb(void (*job_cb)(void));
void run_cli_jobs(void);

void board_boot_smp(void);
void jump_to_image_linux_nosec(void *image_entry, void *dtb_addr);

#define BRCM_ROOTFS_SHA256_PROP      "brcm_rootfs_sha256"
#define BRCM_ROOTFS_IMGLEN_PROP      "brcm_rootfs_imglen"

#define IMAGE_BUNDLE_TYPE_BRCM       0
#define IMAGE_BUNDLE_TYPE_PRPL       1
#define IMAGE_BUNDLE_TYPE            "image_type"

#endif
