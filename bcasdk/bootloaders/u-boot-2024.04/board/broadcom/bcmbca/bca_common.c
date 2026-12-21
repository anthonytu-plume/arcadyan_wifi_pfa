/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Copyright 2019 Broadcom Ltd.
 */

#include <image.h>
#include <time.h>
#include <linux/ctype.h>
#include <stdlib.h>
#include <string.h>
#include <mmc.h>
#include <mtd.h>
#include <spl.h>
#include <wdt.h>
#include <ubi_uboot.h>
#include <linux/io.h>
#include "bca_common.h"
#include "boot_flash.h"
#include "bcm_strap_drv.h"

DECLARE_GLOBAL_DATA_PTR;

#define CLI_CB_NUM 8

#ifndef CONFIG_BCMBCA_VFBIO
char forced_image_media[256] = {0};
char forced_boot_media[256] = {0};
#endif
/* Flag indicating whether we want to force an update and disregard any compatibility checks */
int forced_updates;

void bcmbca_wdt_reset(void)
{
#if defined(CONFIG_WDT)
	struct udevice *dev;
	struct uclass *uc;

	if(!uclass_get(UCLASS_WDT, &uc)) {
		uclass_foreach_dev(dev, uc) {
			if (!device_active(dev))
				continue;
			wdt_reset(dev);
		}
	}
#endif
}

struct cli_job_cb
{
    unsigned long last_time;
    unsigned long time_period;
    void (*job_cb)(void);
};

static unsigned long        registred_cb_count = 0;
static struct cli_job_cb    cli_job_cb_arr[CLI_CB_NUM];

void init_cli_cb_arr(void)
{
    memset(cli_job_cb_arr, 0, sizeof(struct cli_job_cb)*CLI_CB_NUM);
}

void register_cli_job_cb(unsigned long time_period, void (*job_cb)(void))
{
    int i;
    for(i=0; i<CLI_CB_NUM; i++) 
    {
        if (!cli_job_cb_arr[i].job_cb)
        {
            cli_job_cb_arr[i].job_cb = job_cb;
            cli_job_cb_arr[i].time_period = time_period;
            cli_job_cb_arr[i].last_time = get_timer(0);
            registred_cb_count++;
            break;
        }
    }
}

void unregister_cli_job_cb(void (*job_cb)(void))
{
    int i,j;
    for(i=0; i<registred_cb_count; i++) 
    {
        if (cli_job_cb_arr[i].job_cb == job_cb)
        {
            for(j=i; j<registred_cb_count; j++)
            {
                if(j+1 == registred_cb_count)
                {
                    memset(&cli_job_cb_arr[j], 0, sizeof(struct cli_job_cb));
                    break;
                }
                memcpy(&cli_job_cb_arr[j], &cli_job_cb_arr[j+1], sizeof(struct cli_job_cb));
            }
            registred_cb_count--;
            break;
        }
    }
}

void run_cli_jobs(void)
{
    int i;
    for(i=0; i<registred_cb_count; i++) 
    {
        if(cli_job_cb_arr[i].job_cb)
        {
            if(!cli_job_cb_arr[i].time_period)
            {
                cli_job_cb_arr[i].job_cb();
            }
            else
            {
                if(get_timer(cli_job_cb_arr[i].last_time) >= cli_job_cb_arr[i].time_period)
                {
                    cli_job_cb_arr[i].job_cb();
                    cli_job_cb_arr[i].last_time = get_timer(0);
                }
            }
        }
    }
}

int suffix2shift(char suffix)
{
	if (suffix == 'K')
	{
		return(10);
	} else if (suffix == 'M')
	{
		return(20);
	} else if (suffix == 'G')
	{
		return(30);
	}
	return(0);
}

/**
 * parse_env_nums - get named environment value of format FIELD=n1,n2,n3....
 * @buffer: pointer environment variable to parse
 * @maxargs: max number of arguments to parse
 * @args: pointer to array of unsigned longs for numeric arguments
 * @suffixes: pointer to array of chars for suffix characters
 *
 * returns:
 *     number of arguments total if successful
 *     0 if not found
 */
int parse_env_nums(const char *buffer, const int maxargs, unsigned long *args, char *suffixes)
{
	int ret = 0;
	char *b = NULL;
	char *p;
	int i;
	int l;
	char *tok;
	if (NULL != buffer)
	{
		l = strlen(buffer);
		b = malloc(l+1); 
		strncpy(b, buffer, l+1);
		p = b;
		for (i = 0 ; i < maxargs ; i++)
		{
			tok = strtok(p,",");
			p = NULL;
			if (NULL != tok)
			{
				char *cp = NULL;
				args[i] = simple_strtoul(tok, &cp, 0);
				if (suffixes)
					suffixes[i] = '\0';
				if (NULL != cp)
				{
					if (isalpha(*cp) && (NULL != suffixes))
					{
						suffixes[i] = toupper(*cp);
					}
				}
				ret++;
			}
			else
			{
				break;
			}
		}
	}
	if (b) free(b);
	return ret;
}


/**
 * parse_env_string_plus_nums - get named environment value of format FIELD=name:n1,n2,n3....
 * @buffer: pointer environment variable to parse
 * @name: pointer to buffer to which name will be copied [ caller is required to free this pointer ]
 * @maxargs: max number of arguments to parse
 * @args: pointer to array of unsigned longs for numeric arguments
 * @suffixes: pointer to array of chars for suffix characters
 *
 * returns:
 *     number of arguments total  (name + args) if successful
 *     0 if not found
 */
int parse_env_string_plus_nums(const char *buffer, char **name, const int maxargs, unsigned long *args, char *suffixes)
{
	int ret = 0;
	char *b;
	int i;
	int l;
	char *tok;
	if (NULL != buffer)
	{
		l = strlen(buffer);
		b = malloc(l+1); 
		if (NULL == b) {
			return(0);
		}
		strncpy(b, buffer, l+1);
		tok = strtok(b,":");
		*name = b; 
		ret++;
		for (i = 0 ; i < maxargs ; i++)
		{
			tok = strtok(NULL,",");
			if (NULL != tok)
			{
				char *cp = NULL;
				args[i] = simple_strtoul(tok, &cp, 0);
				if (suffixes)
					suffixes[i] = '\0';
				if (NULL != cp)
				{
					if (isalpha(*cp) && (NULL != suffixes))
					{
						suffixes[i] = toupper(*cp);
					}
				}
				ret++;
			}
			else
			{
				break;
			}
		}
	}
	return ret;
}

#ifdef CONFIG_MTD
#define UBOOT_NAND_MTD_ID		"nand%d"
#define BRCM_NAND_DRV_NAME		"brcm-nand"
#define SPI_NAND_DRV_NAME		"spi_nand"

static struct mtd_info *check_nand_driver(char* drv_name)
{
	struct mtd_info *mtd = NULL;
#ifdef CONFIG_NAND_BRCMNAND
	int i;
	char nand_mtd[16];

	for (i = 0; i < CONFIG_SYS_MAX_NAND_DEVICE; i++) {
		sprintf(nand_mtd, UBOOT_NAND_MTD_ID, i);
		mtd = get_mtd_device_nm(nand_mtd);
		if (!IS_ERR_OR_NULL(mtd)) {
			if (strcmp(mtd->dev->driver->name, drv_name) == 0) {
				break;
			} else {
				put_mtd_device(mtd);
				mtd = NULL;
			}
		}
	}
#endif
	return mtd;
}

struct mtd_info *bcmbca_get_nand_mtd_dev(void)
{
	return check_nand_driver(BRCM_NAND_DRV_NAME);
}

struct mtd_info *bcmbca_get_spinand_mtd_dev(void)
{
	return check_nand_driver(SPI_NAND_DRV_NAME);
}

struct mtd_info * bcmbca_get_spinor_mtd_dev(void)
{
	return get_mtd_device_nm(SPIFLASH_MTDNAME);
}

int bcmbca_is_nand_detected(void)
{
	struct mtd_info *mtd = NULL;
	int ret = 0;

	mtd = check_nand_driver(BRCM_NAND_DRV_NAME);
	if (!IS_ERR_OR_NULL(mtd)) {
		put_mtd_device(mtd);
		ret = 1;
	}
	debug("bcmbca_is_nand_detected %p\n", mtd);
	return ret;
}

int bcmbca_is_spinand_detected(void)
{
	struct mtd_info *mtd = NULL;
	int ret = 0;

	mtd = check_nand_driver(SPI_NAND_DRV_NAME);
	if (!IS_ERR_OR_NULL(mtd)) {
		put_mtd_device(mtd);
		ret = 1;
	}

	debug("bcmbca_is_spinand_detected %p\n", mtd);
	return ret;
}

int bcmbca_is_spinor_detected(void)
{
	struct mtd_info *mtd = NULL;
	int ret = 0;

	mtd = get_mtd_device_nm(SPIFLASH_MTDNAME);
	if (!IS_ERR_OR_NULL(mtd)) {
		put_mtd_device(mtd);
		ret = 1;
	}

	debug("bcmbca_is_spinor_detected %p\n", mtd);
	return ret;
}

int bcmbca_is_emmc_detected(void)
{
#ifdef CONFIG_DM_MMC
	debug("bcmbca_is_emmc detected %d\n", get_mmc_num());
	return get_mmc_num();
#else
	return 0;
#endif
}

/* currently we only support image and loader mtds that are on the same flash device
   so look for image mtd that comes from the boot device */
struct mtd_info *bcmbca_get_image_mtd_device(void)
{
	struct mtd_info *mtd = NULL;
	int bdev;

	bdev = bcm_get_boot_device();
	if (bdev == BOOT_DEVICE_NAND)
		mtd = bcmbca_get_nand_mtd_dev();
	else if (bdev == BOOT_DEVICE_SPI)
		mtd = bcmbca_get_spinand_mtd_dev();
	else if (bdev == BOOT_DEVICE_NOR)
		mtd = bcmbca_get_spinor_mtd_dev();

	return mtd;
}
#endif

#ifndef CONFIG_BCMBCA_VFBIO
#define SIZE_OVERHEAD		0x100000UL	//1M
#define EXTRA_SPC_SUFFIX_STR "_extra_space"
u64 nand_get_part_extra_bytes(char *partition_prefix)
{
	char var_name[128];
	char *extra_space_str = NULL;
	u64 extra_bytes = 0;
	unsigned long iargs[4] = {0};
	char units[4] = {0};

	sprintf(var_name, "%s%s", partition_prefix, EXTRA_SPC_SUFFIX_STR);
	extra_space_str = env_get(var_name);
	if (extra_space_str) {
		parse_env_nums(extra_space_str, 1, iargs, units);
		extra_bytes = ((long long)iargs[0]) << suffix2shift(units[0]);
	}
	if (extra_bytes < SIZE_OVERHEAD)
		extra_bytes = SIZE_OVERHEAD;

	return extra_bytes;
}

u64 nand_get_avail_space(char *update_vol_name)
{
	struct ubi_device *ubi;
	u64 vol_size = 0;
	u64 avail_space = 0;

	nand_get_vol_info(update_vol_name, NULL, &vol_size);
	ubi = ubi_devices[0];
	avail_space = ubi->avail_pebs * ubi->leb_size + vol_size;

	return avail_space;
}

int nand_get_vol_info(char *vol_name, int *vol_id, u64 *vol_size)
{
	int i = 0;
	struct ubi_device *ubi;
	struct ubi_volume *vol;
	int ret = 0;

	ret = run_command("ubi part image", 0);
	if (ret == 0) {
		ubi = ubi_devices[0];
		for (i = 0; i < (ubi->vtbl_slots + 1); i++) {
			if (!ubi->volumes[i])
				continue; /* Empty record */

			vol = ubi->volumes[i];
			if (strcmp(vol->name, vol_name) == 0) {
				if (vol_size)
					*vol_size = (u64)vol->reserved_pebs * vol->usable_leb_size;
				if (vol_id)
					*vol_id = vol->vol_id;
				break;
			}
		}

		/* volume not found, return special error code */
		if (i == (ubi->vtbl_slots + 1))
			ret = -1;
	}

	return ret;
}

int emmc_get_vol_info(char *vol_name, int *vol_id, u64 *vol_size)
{
	char cmd[128];
	int ret = -1;

	ret = run_command("mmc dev 0 0", 0);
	if (ret == 0) {
		env_set("part_size_blk", NULL);
		sprintf(cmd, "part size mmc 0 %s part_size_blk", vol_name);
		run_command(cmd, 0);
		*vol_size = env_get_hex("part_size_blk", 0);
		*vol_size *= 512;

		env_set("part_num", NULL);
		sprintf(cmd, "part number mmc 0 %s part_num", vol_name);
		run_command(cmd, 0);
		*vol_id = env_get_hex("part_num", 0);
	}
	return ret;
}

int emmc_rdwr_userdata_part(char *part_name, ulong addr, ulong size, int write)
{
	char cmd[128];
	ulong num_blocks = 0;
	ulong block_addr = 0;
	ulong part_size_blk = 0;
	int ret = -1;
	struct mmc *mmc = NULL;

#ifdef CONFIG_DM_MMC
	mmc = find_mmc_device(0);
#endif
	if (!mmc) {
		printf("Error: Cannot access mmc device!\n");
		goto emmc_rdwr_usrdata_part_exit;
	}

	/* Calculate number of blocks */
	num_blocks = size / mmc->read_bl_len + (size % mmc->read_bl_len ? 1 : 0);

	/* Switch to user data partition */
	if (run_command("mmc dev 0 0", 0)) {
		printf("Error: Cannot switch to userdata partition!\n");
		goto emmc_rdwr_usrdata_part_exit;
	}

	/* Get GPT partition size in blocks */
	env_set("part_size_blk", NULL);
	sprintf(cmd, "part size mmc 0 %s part_size_blk", part_name);
	if (run_command(cmd, 0) == 0) {
		part_size_blk = env_get_hex("part_size_blk", 0);
		if (num_blocks > part_size_blk) {
			printf("Error: Insufficient space in partition %s for 0x%lx blocks. Partition size is 0x%lx\n",
			       part_name, num_blocks, part_size_blk);
			goto emmc_rdwr_usrdata_part_exit;
		}
	} else {
		printf("Error: Cannot determine size of GPT partition %s\n", part_name);
		goto emmc_rdwr_usrdata_part_exit;
	}

	/* Get start block address of partition */
	sprintf(cmd, "part start mmc 0 %s part_start_blk", part_name);
	env_set("part_start_blk", NULL);
	if (run_command(cmd, 0) == 0) {
		block_addr = env_get_hex("part_start_blk", 0);
		sprintf(cmd, "mmc %s 0x%lx 0x%lx 0x%lx", (write ? "write" : "read"),
			addr, block_addr, num_blocks);
		ret = run_command(cmd, 0);
		printf("%s: %s (%s)\n", __func__, cmd, part_name);
	} else {
		printf("Error: Cannot determine start block of GPT partition %s\n", part_name);
		goto emmc_rdwr_usrdata_part_exit;
	}

emmc_rdwr_usrdata_part_exit:
	if (ret)
		printf("Error: Failed %s 0x%lx blocks from/to GPT partition %s!\n",
		       (write ? "writing" : "reading"), num_blocks, part_name);
	return ret;
}

__weak char *get_loader_media(void)
{
	int node, len;
	char *media = NULL;

	if (forced_updates && strlen(forced_boot_media)) {
		media = forced_boot_media;
		printf("WARNING: forced_updates == 1, forcing boot media to %s!\n", media);
	} else {
		node = fdt_path_offset(gd->fdt_blob, "/chosen");
		if (node < 0) {
			printf("ERROR: Can't find /chosen node in cboot DTB! Cannot determine boot media!\n");
			return media;
		}
		media = (char *)(fdt_getprop(gd->fdt_blob, node, "boot_device", &len));
	}
	return media;
}

int strcasecmp_image_media(const char *s)
{
	char *media = NULL;
	int ret = -2;

	media = get_image_media();
	if (media) {
		ret = strcasecmp(media, s);
		free(media);
	}
	return(ret);
}

char *get_image_media(void)
{
	char *cp = NULL;
	char *media = NULL;

	if (forced_updates && strlen(forced_image_media)) {
		/* strdup to allocate memory, mirror non forced case */
		media = strdup(forced_image_media);
		printf("WARNING: forced_updates == 1, forcing image media to %s!\n", media);
	} else {
		cp = env_get("IMAGE");
		if (cp) {
			unsigned long iargs[4];
			char units[4];
			int n = parse_env_string_plus_nums(cp, &media, 4, iargs, units);

			if (!n)
				printf("ERROR: Can't parse IMAGE env parameter! Cannot determine image media!\n");
		} else {
			printf("ERROR: Can't find IMAGE env parameter! Cannot determine image media!\n");
		}
	}

	return media;
}
#endif
int get_active_img_idx(void)
{
	int node, len;
	unsigned int active_img_idx = 0;
	fdt32_t *nodep = NULL;

	node = fdt_path_offset(gd->fdt_blob, "/chosen");
	if (node < 0) {
		printf("Can't find /chosen node in uboot DTB\n");
		return node;
	}
	nodep = (fdt32_t *)fdt_getprop(gd->fdt_blob, node, "active_image", &len);
	if (nodep)
		active_img_idx = fdt32_to_cpu(*(fdt32_t *)nodep);

	return active_img_idx;
}

int set_active_img_idx(int img_idx)
{
	int node;
	int ret = -1;

	node = fdt_path_offset(gd->fdt_blob, "/chosen");
	if (node < 0) {
		printf("Can't find /chosen node in uboot DTB, device may not boot properly!\n");
	} else {
		ret = fdt_setprop_u32((char *)gd->fdt_blob, node, "active_image", img_idx);
		if (ret)
			printf("Could not set active image node in the fdt, device may not boot properly!\n");
	}
	return ret;
}

int get_binary_from_bundle(ulong bundle_addr, const char * conf_name, const char * name, char ** bin_name, ulong * addr, ulong * size)
{
	char path[128];
	int conf_nodeoffset = 0;
	int nodeoffset = 0;
	int len;
	int ret = -1;

	if ( !conf_name || !name || !bin_name ) {
		printf("ERROR: Invalid conf_name %p, bin_name %p, name %p\n",
			conf_name, bin_name, name);
		return ret;
	}

	/* retrieve configuration node */
	sprintf(path, "/configurations/%s", conf_name);
	conf_nodeoffset = fdt_path_offset((void *)bundle_addr, path);
	if( conf_nodeoffset < 0 ) {
		printf("ERROR: %s node not found in bundle!\n", conf_name);
		return ret;
	}

	/* Get actual name of fit node for bundle component */
	*bin_name = (char *)fdt_getprop( (void *)bundle_addr, conf_nodeoffset, name, &len);
	if( !*bin_name ) {
		printf("INFO: %s not found in configuration %s ...skipping!\n", name, conf_name);
		return ret;
	}

	/* Retrieve node offset for bundle component */
	sprintf(path, "/images/%s", *bin_name);
	nodeoffset = fdt_path_offset((void *)bundle_addr, path);
	if( nodeoffset < 0 ) {
		printf("ERROR: %s node not found in bundle!\n", path);
		return ret;
	}

	/* Get location and size of binary's data */
	ret=fit_image_get_data_and_size((void *)bundle_addr, nodeoffset, (const void**)addr, (size_t*)size);
	if( ret != 0 ||  !*size ) {
		printf("ERROR: %s data not found in bundle!\n", *bin_name);
		return ret;
	}
	return 0;
}

u32 get_image_bundle_type(ulong bundle_addr)
{
	return fdt_getprop_u32_default((const void *)bundle_addr, "/", IMAGE_BUNDLE_TYPE, IMAGE_BUNDLE_TYPE_BRCM);
}

#define BOARDID_WARN_LEN	32
#define BOARDID_MAX_LEN		48
#define BOARDID_VALID_CHARS	"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-"
int get_img_linux_boot_config(void *fit, char *bid, char *config, int size)
{
	char *board_id, *voice_board_id = NULL;
	char cmd[128];
	int ret = 0;

	if (!bid)
		board_id = env_get("boardid");
	else
		board_id = bid;

	if (board_id && strlen(board_id) > BOARDID_WARN_LEN) {
		printf("WARNING: Boardid length:%d approaching maximum:%d!\n",
		       (int)strlen(board_id), (int)BOARDID_MAX_LEN);
	}

	if (board_id && (strlen(board_id) > BOARDID_MAX_LEN ||
			 board_id[strspn(board_id, BOARDID_VALID_CHARS)])) {
		printf("ERROR: Invalid boardid, ignoring!\n");
		board_id = NULL;
	}

	ret = 0;
	if (fit) {
		snprintf(cmd, sizeof(cmd), "/configurations/conf_lx_%s", board_id);
		ret = fdt_path_offset(fit, cmd);
	}
	if (board_id && ret >= 0) {
		voice_board_id = env_get("voiceboardid");
		if (voice_board_id && strlen(voice_board_id) > BOARDID_WARN_LEN) {
			printf("WARNING: Voice boardid length:%d approaching maximum:%d!\n",
			       (int)strlen(voice_board_id), (int)BOARDID_MAX_LEN);
		}
		if (voice_board_id && (strlen(voice_board_id) > BOARDID_MAX_LEN ||
				       voice_board_id[strspn(voice_board_id, BOARDID_VALID_CHARS)])) {
			printf("ERROR: Invalid voiceboardid, ignoring!\n");
			voice_board_id = NULL;
		}
		ret = 0;
		if (fit) {
			snprintf(cmd, sizeof(cmd), "/configurations/conf_ovl_%s", voice_board_id);
			ret = fdt_path_offset(fit, cmd);
		}
		if (voice_board_id && ret >= 0)
			snprintf(config, size, "conf_lx_%s#conf_ovl_%s", board_id, voice_board_id);
		else
			snprintf(config, size, "conf_lx_%s", board_id);
	} else {
		snprintf(config, size, "conf_linux");
	}

	return 0;
}
