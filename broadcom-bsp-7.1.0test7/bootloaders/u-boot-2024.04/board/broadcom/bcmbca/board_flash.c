// SPDX-License-Identifier: GPL-2.0+
// Copyright 2026 Broadcom Ltd.

#include <ubi_uboot.h>
#include <version.h>
#include <command.h>
#include <part.h>
#include <memalign.h>
#include <asm/global_data.h>
#include <linux/libfdt.h>
#include "bca_common.h"
#include "bca_sdk.h"
#include "board_prpl.h"

DECLARE_GLOBAL_DATA_PTR;

int prpl_get_booted_bank(void)
{
	const void *fdt = gd->fdt_blob;
	const char *bank;
	int node, len;

	if (!fdt || fdt_check_header(fdt))
		return -1;

	node = fdt_path_offset(fdt, "/chosen");
	if (node < 0)
		return -1;

	bank = fdt_getprop(fdt, node, "u-boot,booted-bank", &len);
	if (!bank || len <= 0)
		return -1;

	if (len >= strlen(PRPL_ACTIVE_STR) &&
	    !memcmp(bank, PRPL_ACTIVE_STR, strlen(PRPL_ACTIVE_STR)))
		return 0;
	if (len >= strlen(PRPL_INACTIVE_STR) &&
	    !memcmp(bank, PRPL_INACTIVE_STR, strlen(PRPL_INACTIVE_STR)))
		return 1;

	return -1;
}

#if !defined(CONFIG_BCMBCA_VFBIO)
static char *prpl_part_base[PRPL_PART_MAX] = {
	"u-boot",
	"kernel",
	"rootfs"
};

static char *prpl_part[PRPL_PART_MAX * 2] = {
	UBOOT_ACTIVE,
	UBOOT_INACTIVE,
	KERNEL_ACTIVE,
	KERNEL_INACTIVE,
	ROOTFS_ACTIVE,
	ROOTFS_INACTIVE
};

static int swap_list[PRPL_PART_MAX];
static int uboot_update_volid = UBOOT_VOL_ID_1;
#endif
static int cur_swap;

int is_part_id_first_id(enum prpl_part part, int id)
{
	int first_id = 1;

	if (part == PRPL_PART_UBOOT)
		first_id = (id == UBOOT_VOL_ID_1) ? 1 : 0;
	else if (part == PRPL_PART_KERNEL)
		first_id = (id == KERNEL_VOL_ID_1) ? 1 : 0;
	else if (part == PRPL_PART_ROOTFS)
		first_id = (id == ROOTFS_VOL_ID_1) ? 1 : 0;

	return first_id;
}

/* return the first or second part id from the id pair */
int get_part_id(enum prpl_part part, int first_id)
{
	int part_id = -1;

	if (part == PRPL_PART_UBOOT)
		part_id = first_id ? UBOOT_VOL_ID_1 : UBOOT_VOL_ID_2;
	else if (part == PRPL_PART_KERNEL)
		part_id = first_id ? KERNEL_VOL_ID_1 : KERNEL_VOL_ID_2;
	else if (part == PRPL_PART_ROOTFS)
		part_id = first_id ? ROOTFS_VOL_ID_1 : ROOTFS_VOL_ID_2;

	return part_id;
}

/* return the unused id from the part id pair given the used id*/
int get_unused_part_id(enum prpl_part part, int id)
{
	int other_id = -1;

	if (part == PRPL_PART_UBOOT)
		other_id = (id == UBOOT_VOL_ID_1) ? UBOOT_VOL_ID_2 : UBOOT_VOL_ID_1;
	else if (part == PRPL_PART_KERNEL)
		other_id = (id == KERNEL_VOL_ID_1) ? KERNEL_VOL_ID_2 : KERNEL_VOL_ID_1;
	else if (part == PRPL_PART_ROOTFS)
		other_id = (id == ROOTFS_VOL_ID_1) ? ROOTFS_VOL_ID_2 : ROOTFS_VOL_ID_1;

	return other_id;
}

#if defined(CONFIG_BCMBCA_VFBIO)
int prpl_flash_vfbio(enum prpl_part part, ulong addr, ulong size)
{
	return 0;
}
#else
/*
 * Find PRPL update target part's info: volume id, inactive or active part
 * and deletion required or not
 * return value: 0       - success
 *               nonzero - invalid request or failure
 */
static int nand_get_update_info(enum prpl_part part, int *update_inact, int *volid, int *del)
{
	int ret = 0, first_id;
	int inact_exist = 0, act_exist = 0;
	char cmd[128];
	char *act_name, *inact_name;

	if (part >= PRPL_PART_MAX)
		return -1;

	act_name = prpl_part[part * 2];
	inact_name = prpl_part[part * 2 + 1];

	snprintf(cmd, 128, "ubi check %s", act_name);
	if (run_command(cmd, 0) == 0)
		act_exist = 1;

	snprintf(cmd, 128, "ubi check %s", inact_name);
	if (run_command(cmd, 0) == 0)
		inact_exist = 1;

	if (act_exist) {
		if (inact_exist) {
			/* If both partitions exist, flash to the non-booted partition */
			int booted_bank;
			char *target_vol_name;

			/* defaults: assume booted from active volume */
			target_vol_name = inact_name;
			*update_inact = 1;
			*del = 1;

			/* get booted bank */
			booted_bank = prpl_get_booted_bank();
			if (booted_bank < 0) {
				printf("%s: ERROR: Failed to retrieve the booted bank in U-Boot's device tree\n",
				       __func__);
				ret = -1;
				return ret;
			}

			/* we booted from inactive --> update active */
			if (booted_bank == 1) {
				*update_inact = 0;
				target_vol_name = act_name;
			}

			ret = nand_get_vol_info(target_vol_name, volid, NULL);
			if (ret)
				return ret;
		} else {
			*update_inact = 1;
			*del = 0;
			/* inactive vol id is unused id after the active one */
			ret = nand_get_vol_info(act_name, volid, NULL);
			if (ret == 0)
				*volid = get_unused_part_id(part, *volid);
			else
				return ret;
		}
	} else {
		/* if act part does not exist, simply create the active part with no swap */
		*update_inact = 0;
		*del = 0;
		if (inact_exist) {
			/* active vol id is unused id after the inactive one */
			ret = nand_get_vol_info(inact_name, volid, NULL);
			if (ret == 0)
				*volid = get_unused_part_id(part, *volid);
			else
				return ret;
		} else {
			/*
			 * follow u-boot update vol id if both active and inactive part are not found for
			 * kernel/rootfs. uboot_update_volid must be valid because any image update have to
			 * contain u-boot part and it is updated first
			 */
			first_id = is_part_id_first_id(PRPL_PART_UBOOT, uboot_update_volid);
			*volid = get_part_id(part, first_id);
		}
	}

	return 0;
}

static int prpl_flash_nand(enum prpl_part part, ulong addr, ulong size)
{
	char cmd[128], *part_name;
	int ret = CMD_RET_FAILURE;
	int volid, delete, update_inact;
	u64 avail_bytes = 0;
	u64 extra_space_bytes;

	if (!addr || !size || part >= PRPL_PART_MAX)
		return CMD_RET_USAGE;

	extra_space_bytes = nand_get_part_extra_bytes(prpl_part_base[part]);

	ret = run_command("ubi part image", 0);
	if (ret && part == PRPL_PART_UBOOT) {
		/* Attach failed, check if we are running bootstrap code */
		if (get_active_img_idx() == ACTIVE_IMGIDX_BOOTSTRAP) {
			/* We are running bootstrap image, wipe Image partition and retry */
			printf("UBI attach fails for bootstrap image --> erasing IMAGE MTD partition\n");
			run_command("mtd erase image", 0);
			ret = run_command("ubi part image", 0);
		}
	}

	if (ret == 0) {
		ret = nand_get_update_info(part, &update_inact, &volid, &delete);
		if (ret == 0) {
			part_name = prpl_part[part * 2 + update_inact];
			printf("update %s (part %d inactive %d) vol id %d need delete %d\n",
			       part_name, part, update_inact, volid, delete);
			/* check if new part will fit in flash */
			snprintf(cmd, 128, part_name);
			avail_bytes =  nand_get_avail_space(cmd);
			if (avail_bytes < size + extra_space_bytes) {
				printf("Error: Insufficient space in NAND for 0x%llx Bytes . Available size is 0x%llx\n",
				       size + extra_space_bytes, avail_bytes);
				return -1;
			}

			if (delete) {
				snprintf(cmd, 128, "ubi remove %s", part_name);
				run_command(cmd, 0);
			}

			/* Create uboot volume */
			snprintf(cmd, 128, "ubi create %s %llx %s %d",
				 part_name, size + extra_space_bytes,
				 part == PRPL_PART_ROOTFS ? "dynamic" : "static", volid);
			ret = run_command(cmd, 0);

			/* Write img data */
			if (ret == 0) {
				snprintf(cmd, 128, "ubi write %lx %s %lx\n", addr, part_name, size);
				ret = run_command(cmd, 0);
			}

			/* add to the swap list if update inactive part*/
			if (update_inact) {
				swap_list[cur_swap] = part;
				cur_swap++;
			}

			if (part == PRPL_PART_UBOOT)
				uboot_update_volid = volid;
		} else {
			printf("nand_get_update_info failed ret %d\n", ret);
		}

		run_command("ubi detach", 0);
	} else {
		printf("Error! UBI attach failed!\n");
	}

	return ret;
}

static int prpl_flash_emmc(enum prpl_part part, ulong addr, ulong size)
{
	char *part_name;
	int ret = CMD_RET_FAILURE;
	int update_inact = 1;
	int vol_id;
	u64 vol_size = 0;
	int booted_bank;

	if (!addr || !size || part >= PRPL_PART_MAX)
		return CMD_RET_USAGE;

	booted_bank = prpl_get_booted_bank();
	if (booted_bank < 0) {
		printf("%s: ERROR: Failed to retrieve the booted bank in U-Boot's device tree\n",
		       __func__);
		ret = -1;
		return -1;
	}

	/* booted from inactive partition --> update active partition */
	if (booted_bank == 1)
		update_inact = 0;

	part_name = prpl_part[part * 2 + update_inact];

	ret = emmc_get_vol_info(part_name, &vol_id, &vol_size);
	if (ret) {
		printf("Error: Cannot find GPT partition %s\n", part_name);
		return ret;
	}

	if (size > vol_size) {
		printf("Error: Insufficient space in eMMC for 0x%lx Bytes. Partition %s size is 0x%llx\n",
		       size, part_name, vol_size);
		return -1;
	}

	printf("update %s (part %d inactive %d)\n", part_name, part, update_inact);

	ret = emmc_rdwr_userdata_part(part_name, addr, size, 1);

	if (ret == 0 && update_inact) {
		swap_list[cur_swap] = part;
		cur_swap++;
	}

	return ret;
}
#endif

#if defined(CONFIG_BCMBCA_VFBIO)
int prpl_flash_swap_bank_vfbio(void)
{
	return 0;
}
#else
int prpl_flash_swap_bank_nand(void)
{
	char cmd[128], *part_name1, *part_name2;
	int ret = 0, len, i, part;

	run_command("ubi part image", 0);
	len = snprintf(cmd, 128, "ubi swap");
	for (i = 0; i < cur_swap && len < 128; i++) {
		part = swap_list[i];
		part_name1 = prpl_part[part * 2];
		part_name2 = prpl_part[part * 2 + 1];
		len += snprintf(&cmd[len], 128 - len, " %s %s", part_name1, part_name2);
	}

	ret = run_command(cmd, 0);

	return ret;
}

#if CONFIG_IS_ENABLED(EFI_PARTITION)
static void emmc_gpt_get_name(const gpt_entry *e, char *s, size_t n)
{
	size_t i;

	for (i = 0; i < n - 1 && e->partition_name[i]; i++)
		s[i] = (char)le16_to_cpu(e->partition_name[i]);
	s[i] = '\0';
}

static void emmc_gpt_set_name(gpt_entry *e, const char *s)
{
	size_t i;

	memset(e->partition_name, 0, sizeof(e->partition_name));
	for (i = 0; s[i] && i < ARRAY_SIZE(e->partition_name); i++)
		e->partition_name[i] = cpu_to_le16(s[i]);
}

/*
 * Verify the primary and backup GPT headers/entries are present and
 * mutually consistent (CRC32-checked). If not, attempt to repair the
 * damaged copy from the good one via gpt_repair_headers() and
 * re-verify once before giving up.
 *
 * gpt_verify_headers()'s documented contract (include/part.h) only
 * says it "sets gpt_pte" on success; it does not document what
 * happens to *gpt_pte on failure. Reading its current implementation,
 * on failure *gpt_pte ends up either untouched or already-freed, but
 * never left pointing at a live, un-freed allocation - so freeing it
 * here would risk a double free, and leaving that undocumented
 * behavior relied upon implicitly is fragile. To avoid depending on
 * that implementation detail, success is required to also leave
 * *gpt_e non-NULL; any other outcome is treated as failure and the
 * pointer is unconditionally reset to NULL, never freed.
 */
static int emmc_gpt_verify_or_repair(struct blk_desc *desc, gpt_header *gpt_h,
				     gpt_entry **gpt_e)
{
	if (gpt_verify_headers(desc, gpt_h, gpt_e) == 0 && *gpt_e)
		return 0;
	*gpt_e = NULL;

	printf("Warning: GPT primary/backup inconsistent, attempting repair...\n");
	if (gpt_repair_headers(desc) != 0) {
		printf("Error: GPT repair failed!\n");
		return -1;
	}

	if (gpt_verify_headers(desc, gpt_h, gpt_e) != 0 || !*gpt_e) {
		*gpt_e = NULL;
		printf("Error: GPT still inconsistent after repair!\n");
		return -1;
	}

	printf("GPT repaired and re-verified successfully.\n");
	return 0;
}

/*
 * Swap the names of "num_pairs" partition pairs on the eMMC user data GPT
 * in a single read-modify-write of the partition table, so that swapping
 * several pairs at once (one prpl bank swap) is atomic.
 *
 * The primary header/entries are read blindly (signature checked only,
 * no CRC/backup validation) before editing. Validation (and repair, via
 * gpt_repair_headers(), if needed) only happens after the write, confirming
 * the table this function actually produced is primary/backup-consistent
 * before reporting success.
 *
 * Only the two matched partitions' name fields are edited in place,
 * and the whole entries array is written back verbatim via
 * write_gpt_table(). No entry's geometry is ever regenerated, so
 * partition numbers are preserved exactly, and any numbering gap
 * keeps whatever bytes it already had on disk.
 */
static int emmc_swap_gpt_part_names(int num_pairs, char *const names[])
{
	struct blk_desc *desc;
	gpt_header *gpt_h;
	gpt_entry *gpt_e = NULL;
	char pname[PART_NAME_LEN];
	u32 num_entries, entry_size;
	int hdr_size, pte_size;
	int ret = -1, p, i;

	if (run_command("mmc dev 0 0", 0)) {
		printf("Error: Cannot switch to userdata partition!\n");
		return -1;
	}

	desc = blk_get_dev("mmc", 0);
	if (!desc) {
		printf("Error: Cannot access mmc device!\n");
		return -1;
	}

	hdr_size = ALIGN(sizeof(gpt_header), desc->blksz);
	gpt_h = malloc_cache_aligned(hdr_size);
	if (!gpt_h)
		return -1;

	/* blind read of the primary header/entries: only the signature
	 * is checked here, not the header/entries CRC or the backup -
	 * gpt_verify_headers()/gpt_repair_headers() run only after the
	 * write below, to confirm (and if needed, fix) the table this
	 * function actually produced
	 */
	if (blk_dread(desc, GPT_PRIMARY_PARTITION_TABLE_LBA, 1, gpt_h) != 1 ||
	    le64_to_cpu(gpt_h->signature) != GPT_HEADER_SIGNATURE_UBOOT) {
		printf("Error: Cannot read GPT header!\n");
		goto free_hdr;
	}

	num_entries = le32_to_cpu(gpt_h->num_partition_entries);
	entry_size = le32_to_cpu(gpt_h->sizeof_partition_entry);
	if (entry_size != sizeof(gpt_entry)) {
		printf("Error: Unsupported GPT entry size %u!\n", entry_size);
		goto free_hdr;
	}

	pte_size = ALIGN(num_entries * entry_size, desc->blksz);
	gpt_e = malloc_cache_aligned(pte_size);
	if (!gpt_e)
		goto free_hdr;

	if (blk_dread(desc, le64_to_cpu(gpt_h->partition_entry_lba),
		      pte_size / desc->blksz, gpt_e) != pte_size / desc->blksz) {
		printf("Error: Cannot read GPT partition entries!\n");
		goto free_pte;
	}

	for (i = 0; i < num_pairs; i++) {
		char *name1 = names[2 * i];
		char *name2 = names[2 * i + 1];
		int ctr1 = 0, ctr2 = 0;

		for (p = 0; p < num_entries; p++) {
			emmc_gpt_get_name(&gpt_e[p], pname, sizeof(pname));
			if (!strcmp(pname, name1)) {
				emmc_gpt_set_name(&gpt_e[p], name2);
				ctr1++;
			} else if (!strcmp(pname, name2)) {
				emmc_gpt_set_name(&gpt_e[p], name1);
				ctr2++;
			}
		}
		if ((ctr1 + ctr2 < 2) || ctr1 != ctr2) {
			printf("Error: Cannot swap partitions %s/%s\n", name1, name2);
			goto free_pte;
		}
	}

	/* single write of the modified table (primary + backup, CRCs
	 * recomputed): every pair swaps atomically and every other
	 * entry - including gaps - is written back exactly as read
	 */
	gpt_h->header_crc32 = 0;
	gpt_h->partition_entry_array_crc32 = 0;
	ret = write_gpt_table(desc, gpt_h, gpt_e);
	if (ret < 0) {
		printf("Error: Failed to write new GPT partition table!\n");
		goto free_pte;
	}

	/* write_gpt_table() mutates gpt_h into the backup header's own
	 * fields in place (see prepare_backup_gpt_header()), so it can't
	 * be reused here. Re-verify the just-written table from scratch
	 * (repairing one copy from the other first if needed) before
	 * reporting success, so a write that leaves primary and backup
	 * inconsistent (e.g. a power loss between the primary and backup
	 * writes inside write_gpt_table()) is caught and fixed here
	 * instead of being silently reported as a success and only
	 * discovered later (e.g. by the kernel's own GPT auto-repair at
	 * the next boot).
	 */
	free(gpt_e);
	gpt_e = NULL;
	if (emmc_gpt_verify_or_repair(desc, gpt_h, &gpt_e) != 0) {
		printf("Error: GPT verification failed after write!\n");
		ret = -1;
		goto free_hdr;
	}

free_pte:
	free(gpt_e);
free_hdr:
	free(gpt_h);
	return ret;
}

int prpl_flash_swap_bank_emmc(void)
{
	char *names[PRPL_PART_MAX * 2];
	int i, part;

	if (!cur_swap)
		return 0;

	for (i = 0; i < cur_swap; i++) {
		part = swap_list[i];
		names[2 * i] = prpl_part[part * 2];
		names[2 * i + 1] = prpl_part[part * 2 + 1];
	}

	return emmc_swap_gpt_part_names(cur_swap, names);
}
#endif
#endif

#if defined(CONFIG_BCMBCA_VFBIO)
int prpl_flash_prepare_vfbio(void)
{
	return 0;
}
#else
int prpl_flash_prepare_nand(void)
{
	int ret;

	ret = run_command("ubi part image", 0);
	if (ret == 0)
		ret = run_command("ubi list", 0);
	return ret;
}

int prpl_flash_prepare_emmc(void)
{
	return 0;
}
#endif

int prpl_flash_uboot(ulong addr, ulong size, int img_index)
{
	int ret = -1;

#if defined(CONFIG_BCMBCA_VFBIO)
		ret = prpl_flash_vfbio(PRPL_PART_UBOOT, addr, size);
#else
	if (strcasecmp_image_media(FLASH_DEV_STR_NAND) == 0)
		ret = prpl_flash_nand(PRPL_PART_UBOOT, addr, size);

	if (strcasecmp_image_media(FLASH_DEV_STR_EMMC) == 0)
		ret = prpl_flash_emmc(PRPL_PART_UBOOT, addr, size);

	if (ret)
		printf("ERROR: Failed to flash prpl u-boot binary!\n");
#endif

	return ret;
}

int prpl_flash_kernel(ulong addr, ulong size, int img_index)
{
	int ret = -1;

#if defined(CONFIG_BCMBCA_VFBIO)
	ret = prpl_flash_vfbio(PRPL_PART_KERNEL, addr, size);
#else
	if (strcasecmp_image_media(FLASH_DEV_STR_NAND) == 0)
		ret = prpl_flash_nand(PRPL_PART_KERNEL, addr, size);

	if (strcasecmp_image_media(FLASH_DEV_STR_EMMC) == 0)
		ret = prpl_flash_emmc(PRPL_PART_KERNEL, addr, size);
#endif

	if (ret)
		printf("ERROR: Failed to flash prpl kernel binary!\n");

	return ret;
}

int prpl_flash_rootfs(ulong addr, ulong size, int img_index)
{
	int ret = -1;

#if defined(CONFIG_BCMBCA_VFBIO)
		ret = prpl_flash_vfbio(PRPL_PART_ROOTFS, addr, size);
#else
	if (strcasecmp_image_media(FLASH_DEV_STR_NAND) == 0)
		ret = prpl_flash_nand(PRPL_PART_ROOTFS, addr, size);

	if (strcasecmp_image_media(FLASH_DEV_STR_EMMC) == 0)
		ret = prpl_flash_emmc(PRPL_PART_ROOTFS, addr, size);
#endif

	if (ret)
		printf("ERROR: Failed to flash prpl rootfs binary!\n");

	return ret;
}

int prpl_flash_swap_bank(void)
{
	int ret = -1;

#if defined(CONFIG_BCMBCA_VFBIO)
	ret = prpl_flash_swap_bank_vfbio();
#else
	if (strcasecmp_image_media(FLASH_DEV_STR_NAND) == 0)
		ret = prpl_flash_swap_bank_nand();
#if CONFIG_IS_ENABLED(EFI_PARTITION)
	if (strcasecmp_image_media(FLASH_DEV_STR_EMMC) == 0)
		ret = prpl_flash_swap_bank_emmc();
#endif
#endif

	if (ret)
		printf("ERROR: Failed to swap prpl image bank ret %d!\n", ret);

	return ret;
}

int prpl_flash_prepare(void)
{
	int ret = -1;

	cur_swap = 0;

#if defined(CONFIG_BCMBCA_VFBIO)
	ret = prpl_flash_prepare_vfbio();
#else
	if (strcasecmp_image_media(FLASH_DEV_STR_NAND) == 0)
		ret = prpl_flash_prepare_nand();
	if (strcasecmp_image_media(FLASH_DEV_STR_EMMC) == 0)
		ret = prpl_flash_prepare_emmc();
#endif

	if (ret)
		printf("ERROR: Failed to prepare prpl flash ret %d!\n", ret);

	return ret;
}
