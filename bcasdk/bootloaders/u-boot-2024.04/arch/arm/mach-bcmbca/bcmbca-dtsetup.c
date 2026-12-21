#include <command.h>
#include <malloc.h>
#include <spl.h>
#include <env_internal.h>
#include <u-boot/crc.h>
#include <timestamp.h>

#if defined(CONFIG_MMC) && defined(CONFIG_SUPPORT_EMMC_BOOT)
#include <mmc.h>
#endif

#include "bcmbca-dtsetup.h"
#include "dt_helper.h"
#include "boot_flash.h"
#include "boot_blob.h"
#include "spl_env.h"
#include "bca_common.h"
#include "early_abort.h"
#include "bcm_strap_drv.h"
#include <rng.h>
#include <version.h>
#include <dm/uclass.h>
#if defined(CONFIG_BCMBCA_VFBIO)
#include "itc_rpc.h"
#include "vfbio.h"
#endif
#include "bcm_otp.h"
#include "bcm_bootstate.h"
#if defined(CONFIG_BCMBCA_BOARD_SDK)
#include "bcm_secure.h"
#endif
#if defined(CONFIG_BCMBCA_PRPL)
#include <prpl/prpl_boot.h>
#include "board_prpl.h"
#endif

DECLARE_GLOBAL_DATA_PTR;


char * get_loader_media(void);

#define FDT_PAD_BYTES 0x1000

DECLARE_GLOBAL_DATA_PTR;

#if defined(CONFIG_BCMBCA_IKOS)
int set_chosen_rng_seed(void *fdt)
{
	int   nodeoffset;
	int   err;
	char data[250];

	err = fdt_check_header(fdt);
	if (err < 0) {
		printf("fdt_chosen: %s\n", fdt_strerror(err));
		return err;
	}

	/* find or create "/chosen" node. */
	nodeoffset = fdt_path_offset(fdt, "/chosen");
	if (nodeoffset < 0)
		return nodeoffset;

	err = fdt_setprop(fdt, nodeoffset, "rng-seed",
			  data, sizeof(data));
	if (err < 0) {
		printf("WARNING: could not set rng-seed %s.\n",
		       fdt_strerror(err));
		return err;
	}
	return 0;
}
#endif

#if defined(CONFIG_DM_RNG) && defined(CONFIG_ARM64)
#if !defined(CONFIG_BCMBCA_IKOS)
static int set_kaslr_seed(void *blob)
{
	int off_chosen, ret=0;
	uint64_t value;
	char * node_name = "kaslr-seed";
	struct udevice *dev;

	if (!env_get("kaslr_enabled")) {
		printf("Kernel Address Space Randomization env not defined. Enable it by default!\n");
		env_set("kaslr_enabled", "1");
	}

	if (env_get_hex("kaslr_enabled", 0))
	{
		if (uclass_get_device(UCLASS_RNG, 0, &dev) || !dev) {
			printf("No RNG device.  KASLR will NOT work!!!\n");
			return ret;
		}

		if (dm_rng_read(dev, (void*)&value, sizeof(uint64_t))) {
			printf("Reading RNG failed.  KASLR will NOT work!!!\n");
			return ret;
		}

		off_chosen=fdt_path_offset (blob, "/chosen");
		if (off_chosen < 0) {
			return ret;
		}
		ret = fdt_setprop(blob, off_chosen, node_name, (u8*)&value, sizeof(uint64_t));
		if(ret != 0 ) {
			printf("fdt_setprop failed for %s [%d]\n", node_name, ret);
			return ret;
		}
	}

	return ret;
}
#endif
#endif

#if defined(CONFIG_SMC_BASED)
#define FIT_OFFSET SZ_32M
extern ulong image_load_addr;
int set_rootfs_key(void *blob)
{
	int off_rootfs_enc, off_linux, len, ret = 0;
	u8 *value;
	void *fit = (void *)(image_load_addr + FIT_OFFSET);

	off_linux = fdt_path_offset(blob, "/");
	if (off_linux < 0)
		return ret;

	off_rootfs_enc = fdt_path_offset(fit, "/brcm_rootfs_encrypt");
	if (off_rootfs_enc < 0) {
		printf("INFO: Did not find /brcm_rootfs_encrypt\n");
		return ret;
	}

	value = (u8 *)fdt_getprop(fit, off_rootfs_enc, "value", &len);
	if (!value) {
		printf("Could not find /brcm_rootfs_encrypt/value\n");
		return ret;
	}

	ret = fdt_setprop(blob, off_linux, "key_image_aes", value, len);
	if (ret) {
		printf("fdt_setprop failed for key_image_aes %d\n", ret);
		return ret;
	}

	value = (char *)fdt_getprop(fit, off_rootfs_enc, "key_hint", &len);
	if (!value) {
		printf("INFO: Could not find /brcm_rootfs_encrypt/key_hint\n");
		return ret;
	}

	ret = fdt_setprop_string(blob, off_linux, "key_image_aes_key_hint", value);
	if (ret)
		printf("fdt_setprop failed for key_image_aes_key_hint %d\n", ret);

	return ret;
}
#endif

#if !defined(CONFIG_BCMBCA_IKOS)
/* set chip manufacture process info */
static int set_chip_info(void *blob)
{
	int ret = -1;
	int root_node, chip_node;
	u32 val;

	root_node = fdt_path_offset (blob, "/");
	if (root_node < 0)
		return ret;

	/* Add chip_info node in linux dtb */
	chip_node = fdt_add_subnode(blob, root_node, "chip_info");
	if (chip_node < 0) {
		printf("ERROR: Could not create chip info node!\n");
		return ret;
	}

#if defined(CONFIG_BCM6765)
	/* workaround the OTP error on certain 6765 wafers */
	if (bcm_otp_get(OTP_MAP_MFG_PROG, &val))
		return ret;

	if (val == 0x2e69) {
		ret = fdt_setprop_u32(blob, chip_node, "process", 0x4);
		ret |= fdt_setprop_u32(blob, chip_node, "substrate", 0x1);
		ret |= fdt_setprop_u32(blob, chip_node, "foundry", 0x3);
		return ret;
	}
#endif

	/* Add chip serial number */
	ret = bcm_otp_get_chip_ser_num(&val);
	if (ret == 0) {
		if(val) {
			char value[64];
			sprintf(value,"%08x", val);
			ret = fdt_setprop_string(blob, chip_node, "serial-number", value);
			if (ret) {
				printf("fdt_setprop failed for serial-number %d\n", ret);
				return ret;
			}
		}
	}

	ret = bcm_otp_get_mfg_process(&val);
	if (ret == 0) {
		ret = fdt_setprop_u32(blob, chip_node, "process", val);
		if (ret) {
			printf("fdt_setprop failed for mfg process %d\n", ret);
			return ret;
		}
	}

	ret = bcm_otp_get_mfg_substrate(&val);
	if (ret == 0) {
		ret = fdt_setprop_u32(blob, chip_node, "substrate", val);
		if (ret) {
			printf("fdt_setprop failed for mfg substrate %d\n", ret);
			return ret;
		}
	}

	ret = bcm_otp_get_mfg_foundry(&val);
	if (ret == 0) {
		ret = fdt_setprop_u32(blob, chip_node, "foundry", val);
		if (ret) {
			printf("fdt_setprop failed for mfg foundry %d\n", ret);
			return ret;
		}
	}

	return 0;
}

static int set_loader_info(void *blob)
{
	int off_linux, ret=0;
	int  len = 0;
	int loader_info_offs, chosen_offs;
	int  compat_ver = 0;
	int loader_img_idx = 0;
	char * value = NULL;
	int loader_info_node;

	off_linux=fdt_path_offset (blob, "/");
	if (off_linux < 0) {
		return ret;
	}

 	chosen_offs = fdt_path_offset(gd->fdt_blob, "/chosen");
 	if (chosen_offs < 0) {
 	        debug("INFO: Didnt find /chosen node in uboot DTB\n");
 	        return ret;
 	}

	loader_info_offs = fdt_path_offset(gd->fdt_blob, "/chosen/loader_info");
	if (loader_info_offs < 0) {
		debug("INFO: Didnt find /chosen/loader_info node in uboot DTB\n");
		return ret;
	}

	/* Add loader_info node in linux dtb */
	loader_info_node = fdt_add_subnode(blob, off_linux, "loader_info");
	if( loader_info_node < 0) {
		printf("ERROR: Could not create %s node!\n", "loader_info");
		return ret;
	}

#if defined(CONFIG_BCMBCA_BOARD_SDK)
	/* Only pass active_image via dtb if non-PRPL image is being booted */
	if (prpl_get_booted_bank() < 0)
#endif
	{
		value = (char *)(fdt_getprop(gd->fdt_blob, chosen_offs, "active_image", &len));
		if (value) {
			loader_img_idx = be32_to_cpu(*(int *)value);
			ret = fdt_setprop_u32(blob, loader_info_node, "loader_img_idx", loader_img_idx);
			if (ret != 0)
				printf("fdt_setprop failed for %s [%d]\n", "loader_img_idx", ret);
		}
	}

	value = (char*)(fdt_getprop(gd->fdt_blob, loader_info_offs, "tpl_min_compat", &len));
	if( value ) {
		compat_ver = be32_to_cpu(*(int*)value);
		ret = fdt_setprop_u32(blob, loader_info_node, "tpl_min_compat", compat_ver);
		if(ret != 0 )
			printf("fdt_setprop failed for %s [%d]\n", "tpl_min_compat", ret);
	}

	value = (char*)(fdt_getprop(gd->fdt_blob, loader_info_offs, "build_date", &len));
	if( value ) {
		ret = fdt_setprop_string(blob, loader_info_node, "build_date", value);
		if(ret != 0 )
			printf("fdt_setprop failed for %s [%d]\n", "build_date", ret);
	}

	value = (char*)(fdt_getprop(gd->fdt_blob, loader_info_offs, "build_tag", &len));
	if( value ) {
		ret = fdt_setprop_string(blob, loader_info_node, "build_tag", value);
		if(ret != 0 )
			printf("fdt_setprop failed for %s [%d]\n", "build_tag", ret);
	}
#if defined(CONFIG_BCM_FAILSAFE_BOOT_SUPPORT)
	/* U-BOOT check SPL to signal failsafe boot to Linux */
	value = (char *)(fdt_getprop(gd->fdt_blob, chosen_offs, "failsafe", &len));
	if (value) {
		int linux_chosen = fdt_path_offset(blob, "/chosen");

		if (linux_chosen >= 0) {
			int ret = fdt_setprop_empty(blob, linux_chosen, "failsafe");

			if (ret < 0)
				printf("ERROR: Could not create failsafe property!\n");
		} else {
			printf("ERROR: Could not find /chosen in Linux DTB!\n");
		}
	}
#endif
	return ret;
}

static int set_sec_state(void *blob)
{
	int off_linux, ret=0;
	int  len = 0;
	int chosen_offset;
	int  sec_state = 0;
	int * value = NULL;
	int ofs_skp_uboot, ofs_skp_linux;

	off_linux=fdt_path_offset (blob, "/");
	if (off_linux < 0) {
		return ret;
	}

	chosen_offset = fdt_path_offset(gd->fdt_blob, "/chosen");
	if (chosen_offset < 0) {
		debug("INFO: Didnt find /chosen node in boot DTB\n");
		return ret;
	}

	/* Append bootrom security state */
	value = (int*)(fdt_getprop(gd->fdt_blob, chosen_offset, "brom_sec_state", &len));
	if( value )
		sec_state = be32_to_cpu(*value);

	ret = fdt_setprop_u32(blob, off_linux, "brom_sec_state", sec_state);
	if(ret != 0 ) {
		printf("fdt_setprop failed for %s [%d]\n", "brom_sec_state", ret);
	}

	/* Append antirollback level update pending flag */
	value = (int *)(fdt_getprop(gd->fdt_blob, chosen_offset, "antirollback_lvl_update_pending",
				   &len));
	if (value && *value) {
		ret = fdt_setprop_u32(blob, off_linux, "antirollback_lvl_update_pending", 1);
		if (ret != 0) {
			printf("fdt_setprop failed for %s [%d]\n",
			       "antirollback_lvl_update_pending", ret);
		}
	}

	/* Append SOTP VSR allocation state */
	ofs_skp_uboot = fdt_node_offset_by_compatible(gd->fdt_blob, -1, "brcm,skp");
	ofs_skp_linux = fdt_node_offset_by_compatible(blob, -1, "brcm,skp");
	if (ofs_skp_uboot >= 0 && ofs_skp_linux >= 0) {
		value = (int *)fdt_getprop(gd->fdt_blob, ofs_skp_uboot,
				  "vsr_allocation_bitmap", &len);
		if (len > 0) {
			ret = fdt_setprop(blob, ofs_skp_linux,
					  "vsr_allocation_bitmap", value, len);
			if (ret != 0) {
				printf("fdt_setprop failed for %s [%d]\n",
				       "vsr_allocation_bitmap", ret);
			}
		}
	}

	return ret;
}

#if defined(CONFIG_BCMBCA_BOARD_SDK)
/*
 * Split dual-signature public key into separate DTB nodes for v5d3/v5d4
 * For SEC_ARCH_VER5D3: ML-DSA87 (2592 bytes) + RSA4096 (512 bytes)
 * For SEC_ARCH_VER5D4: ML-DSA87 (2592 bytes) + ECDSA P256 (64 bytes)
 */
static int split_dual_signature_keys(void *blob, const char *node_name, const u8 *value, int len)
{
	bcm_sec_arch_ver_t arch_ver = bcm_sec_arch_ver();
	int off_linux, ret = 0;
	u32 primary_key_len = BCM_SECBT_MLDSA87_PUB_LEN;
	u32 secondary_key_len = 0;
	const u8 *primary_key = value;
	const u8 *secondary_key = NULL;

	/* Only process for v5d3 and v5d4 architectures */
	if (arch_ver != SEC_ARCH_VER5D3 && arch_ver != SEC_ARCH_VER5D4)
		return -1;

	/* Validate that we're processing the correct node */
	if (!node_name || strcasecmp(node_name, "brcm_pub_key") != 0)
		return -1;

	/* Determine secondary key size based on architecture version */
	if (arch_ver == SEC_ARCH_VER5D3) {
		secondary_key_len = BCM_SECBT_RSA4096_MOD_LEN;
		if (len != (BCM_SECBT_MLDSA87_PUB_LEN + BCM_SECBT_RSA4096_MOD_LEN)) {
			printf("ERROR: Invalid key length %d for v5d3 (expected %d)\n",
			       len, BCM_SECBT_MLDSA87_PUB_LEN + BCM_SECBT_RSA4096_MOD_LEN);
			return -1;
		}
	} else if (arch_ver == SEC_ARCH_VER5D4) {
		secondary_key_len = BCM_SECBT_ECDSAP256_PUB_LEN;
		if (len != (BCM_SECBT_MLDSA87_PUB_LEN + BCM_SECBT_ECDSAP256_PUB_LEN)) {
			printf("ERROR: Invalid key length %d for v5d4 (expected %d)\n",
			       len, BCM_SECBT_MLDSA87_PUB_LEN + BCM_SECBT_ECDSAP256_PUB_LEN);
			return -1;
		}
	}

	/* Calculate pointer to secondary key */
	secondary_key = value + primary_key_len;

	/* Get root node offset */
	off_linux = fdt_path_offset(blob, "/");
	if (off_linux < 0) {
		printf("ERROR: Cannot find root node in DTB\n");
		return off_linux;
	}

	/* Set primary key (ML-DSA87) as brcm_pub_key */
	ret = fdt_setprop(blob, off_linux, "brcm_pub_key", primary_key, primary_key_len);
	if (ret != 0) {
		printf("ERROR: fdt_setprop failed for brcm_pub_key [%d]\n", ret);
		return ret;
	}

	/* Set secondary key (RSA4096 or ECDSA P256) as brcm_pub_key_secondary */
	ret = fdt_setprop(blob, off_linux, "brcm_pub_key_secondary", secondary_key, secondary_key_len);
	if (ret != 0) {
		printf("ERROR: fdt_setprop failed for brcm_pub_key_secondary [%d]\n", ret);
		return ret;
	}

	debug("INFO: Split dual-signature keys - primary: %d bytes, secondary: %d bytes\n",
	      primary_key_len, secondary_key_len);

	return 0;
}
#endif

/*
 * Handles special cases like dual-signature key splitting
 * Returns: 0 if property was handled (no further processing needed)
 *          -1 if property should be processed normally
 */
static int set_sec_exports_special(void *blob, const char *node_name, const u8 *value, int len)
{
#if defined(CONFIG_BCMBCA_BOARD_SDK)
	bcm_sec_arch_ver_t arch_ver = SEC_ARCH_VER1;

	/* Check for brcm_pub_key that needs dual-signature splitting */
	if (node_name && strcasecmp(node_name, "brcm_pub_key") == 0) {
		arch_ver = bcm_sec_arch_ver();
		if (arch_ver == SEC_ARCH_VER5D3 || arch_ver == SEC_ARCH_VER5D4) {
			/* This is a dual-signature key - split it */
			return split_dual_signature_keys(blob, node_name, value, len);
		}
	}
#endif

	/* No special processing needed - return -1 to indicate normal processing */
	return -1;
}

static int set_sec_exports(void *blob)
{
	int off_linux, ret=0;
	int  len = 0;
	u8 * value;
	int trust_offset,exp_item_offset;
	char * exp_flag;
	char * node_name;
	int ndepth;

	off_linux=fdt_path_offset (blob, "/");
	if (off_linux < 0) {
		return ret;
	}

	trust_offset = fdt_path_offset(gd->fdt_blob, "/trust");
	if (trust_offset < 0) {
		debug("INFO: Didnt find /trust node in boot DTB\n");
		return ret;
	}

	for (ndepth = 0, exp_item_offset = fdt_next_node(gd->fdt_blob, trust_offset, &ndepth);
		(exp_item_offset >= 0) && (ndepth > 0);
		exp_item_offset = fdt_next_node(gd->fdt_blob, exp_item_offset, &ndepth)) {
		if (ndepth == 1) {
				/*
				 * Direct child node of the trust parent node,
				 * i.e. item node.
				 */
			node_name = (char*)fdt_get_name(gd->fdt_blob, exp_item_offset, &len);
			exp_flag = (char*)(fdt_getprop(gd->fdt_blob, exp_item_offset, "export", &len));
			value = (u8 *)(fdt_getprop(gd->fdt_blob, exp_item_offset, "value", &len));

			if (exp_flag && len && value && node_name && (strcasecmp(exp_flag, "yes") == 0)) {
				/* handle exports with special handling requirements */
				ret = set_sec_exports_special(blob, node_name, value, len);
				if (ret == -1) {
					/* No special processing - handle normally */
					ret = fdt_setprop(blob, off_linux, node_name, value, len);
					if (ret != 0) {
						printf("fdt_setprop failed for %s [%d]\n", node_name, ret);
						return ret;
					}
				} else if (ret != 0) {
					/* Special processing failed */
					printf("ERROR: Pre-processing failed for %s [%d]\n", node_name, ret);
					return ret;
				}
				/* If ret == 0, pre-processing succeeded and property was handled */
			}
		}
	}

	return ret;
}

#define U_BOOT_TERSE_VERSION_STRING PLAIN_VERSION "(" U_BOOT_DATE "-" \
U_BOOT_TIME "" U_BOOT_TZ ")"

#ifndef BUILD_TAG
#define BUILD_TAG "\0"
#endif


static int set_uboot_version(void *blob)
{
	char version[64];
	int offset, ret=-1;

	snprintf(version,sizeof(version),"%s%s", U_BOOT_TERSE_VERSION_STRING, BUILD_TAG);
	version[sizeof(version)-1] = '\0';
	offset=fdt_path_offset (blob, "/");
	if(offset >= 0 )
	{
		ret = fdt_setprop(blob, offset, "uboot-version", version, strlen(version));
		if(ret != 0 )
			printf("fdt_setprop failed [%d]\n", ret);
	}
	return ret;
}
#endif

#if !defined(CONFIG_BCMBCA_IKOS)
#if defined(CONFIG_MMC) && defined(CONFIG_SUPPORT_EMMC_BOOT) && defined(CONFIG_BCMBCA_BOARD_SDK)
static int set_emmc_boot_partition(void *blob)
{

	int mmc_boot_part = 0, ret=-1, offset;
	char mmc_boot_part_str[10];
	struct mmc *mmc = NULL;

	mmc = find_mmc_device(0);
	if( !mmc ) {
		printf("Error: Cannot access mmc device!\n");
		return ret;
	}

	/* Get active boot partition */
	mmc_boot_part = EXT_CSD_EXTRACT_BOOT_PART(mmc->part_config);

	/* Default to first boot partition if nothing is set */
	if( !mmc_boot_part )
		mmc_boot_part = 1;

	mmc_boot_part_str[0]='0'+mmc_boot_part;
	mmc_boot_part_str[1]='\0';
	offset=fdt_path_offset (blob, "/");
	if(offset >= 0 )
	{
		ret = fdt_setprop(blob, offset, "emmc_boot_part", mmc_boot_part_str, strlen(mmc_boot_part_str));
		if(ret != 0 )
			printf("fdt_setprop failed [%d]\n", ret);
	}
	return ret;
}
#endif

static void clear_transient_uboot_env(void)
{
	/* Clear transient uboot env variables */
	env_set("bootargs", NULL);
	env_set("rootfs_opts", NULL);
	env_set("part_num", NULL);
	env_set("part_size_blk", NULL);
	env_set("part_start_blk", NULL);
	env_set("curr_parts", NULL);
	env_set("filesize", NULL);
	env_set("fileaddr", NULL);
}

static int set_uboot_env(void *blob)
{
	env_t *ep;
	char *envbuf = NULL;
	int ret = -2;
	int elen = CONFIG_ENV_SIZE;
	uint32_t new;
	int i;
	int offset;
#if !defined(CONFIG_BCMBCA_VFBIO)
	char *config;

	config = env_get("env_boot_magic");
	if (NULL == config)
	{
		printf("env_boot_magic missing in the env\n");
		return -1;
	}
	elen = simple_strtoul(config, NULL, 0);
	if (elen <= 0 || elen > ENV_MAGIC_MAX_SIZE) {
		printf("env_boot_magic length %d out of range\n", elen);
		return -1;
	}

#endif
	envbuf = malloc(max(elen + 12, CONFIG_ENV_SIZE + 12));
	if (!envbuf)
	{
		printf("memory allocation failed\n");
		return -2;
	}
	ep = (env_t *) (envbuf + 8);

	clear_transient_uboot_env();
	ret = env_export(ep);
	for (i = CONFIG_ENV_SIZE; i < elen; i++) {
		envbuf[12 + i] = 0xff;
	}
	new = crc32(0, ep->data, elen - 4);
	memcpy(&ep->crc, &new, sizeof(new));

	offset=fdt_path_offset (blob, "/");
	if(offset >= 0 )
	{
		((int*)envbuf)[1]=elen;
		//add 0x1000 (4096) padding bytes, 12 bytes for env header
		ret=fdt_increase_size(blob, max(elen + 12, CONFIG_ENV_SIZE + 12)+FDT_PAD_BYTES);
		ret = fdt_setprop(blob, offset, "uboot_env", envbuf, max(elen + 12, CONFIG_ENV_SIZE + 12));
		if(ret != 0 )
			printf("fdt_setprop failed [%d]\n", ret);
	}
	else
	{
		printf("can't append uboot env to dtb, / node not found\n");
		ret=-4;
	}

	free(envbuf);

	return ret;
}

/**
 * board_fdt_chosen_bootargs - overwrite board_fdt_chosen_bootargs() to let
 *                             set_bootargs() handles the bootargs.
 */
char *board_fdt_chosen_bootargs(void)
{
	return NULL;
}

/* Todo: port the remaining code from cfe dtb_set_bootcmd(void) */
static int set_bootargs(void *blob)
{
	char *boot_args;
	char *extra_args, *mtd_parts, *rootfs, *pcie_aer;
	int len = 0, update_bootargs = 1, aer;
#if defined(CONFIG_BCMBCA_PRPL)
	char *prpl_bootargs = NULL;
#endif

	boot_args = env_get("bootargs");
	if (boot_args) {
		if(IS_ENABLED(CONFIG_SILENT_CONSOLE) && strcmp(boot_args, "console=") == 0)
                {

			printf("current bootargs set to console=\n");
		}
		else
		{
			printf("bootargs overridden from env variable:\n");
			printf("   %s\n", boot_args);
#if defined(CONFIG_BCMBCA_PRPL)
			prpl_bootargs = boot_args;
#else
			update_bootargs = 0;
			dtb_set_bootargs(blob, boot_args, 0);
#endif
		}
	}

	if(update_bootargs)
	{
		boot_args = malloc(1024);
		if (boot_args == NULL) {
			printf("Failed to allocate memory for bootargs!\n");
			return -1;
		}

		memset(boot_args, 0x0, 1024);

		/* append the required bootargs saved in the env variables */
		mtd_parts = env_get("mtdparts");
		if (mtd_parts)
			len = snprintf(boot_args, 1024, "mtdparts=%s ", mtd_parts);

#if defined(CONFIG_BCMBCA_PRPL)
		if (prpl_bootargs)
			strlcat(boot_args, prpl_bootargs, 1024);

		rootfs = get_prpl_rootfs_opts();
#else
		rootfs = env_get("rootfs_opts");
#endif
		if (rootfs) {
			strlcat(boot_args, rootfs, 1024);
			if (strlen(rootfs) > 128)
				env_set("rootfs_opts","");

			/* If pstore block device is configured add it to kernel commandline */
			char *pstore_blkdev = env_get("pstore_blkdev");

			if (pstore_blkdev && strlen(pstore_blkdev) > 0) {
				char pstore_param[256];

				snprintf(pstore_param, sizeof(pstore_param),
					 " pstore_blk.blkdev=%s", pstore_blkdev);
				strlcat(boot_args, pstore_param, 1024);
				printf("pstore: appending [pstore_blk.blkdev=%s] to boot args\n",
				       pstore_blkdev);
			}

			/* see if need to add gpt parameter */
			if (((bcmbca_get_old_boot_reason() & BCM_BOOT_PHASE_MASK)) ==
			    BCM_BOOT_PHASE_LINUX_START) {
				/* If we are running a fallback image which failed after the
				 * LINUX_START phase add 'gpt' parameter to allow for parsing of
				 * alternate GPT headers just incase last reboot was due to
				 * primary GPT header corruption
				 */
				if (strstr(rootfs, "mmc")) {
					/* Only pass 'gpt' if we detect bad GPT headers */
					if (run_command("gpt verify mmc 0", 0)) {
						strlcat(boot_args, " gpt", 1024);
						printf("gpt: appending [gpt] to boot args\n");
					}
				}
			}
		}

		/* Add 'pci=noaer' to bootargs if user disabled 'pcie_aer' */
		aer = 0;
		/* Get user choice of PCIe AER */
		pcie_aer = env_get("pcie_aer");
		if (pcie_aer)
			aer = simple_strtoul(pcie_aer, NULL, 0);

		/* Set bootargs if aer is not needed */
		if (aer == 0) {
			strlcat(boot_args, " pci=noaer", 1024);
			printf("AER: appending [pci=noaer] to boot args\n");
		}

		/* any other argment to append? */
		extra_args = env_get("bootargs_append");
		if (extra_args) {
			strlcat(boot_args, " ", 1024);
			strlcat(boot_args, extra_args, 1024);
			printf("appending extra boot args to linux boot command line:\n");
			printf("   %s\n", extra_args);
		}

		dtb_set_bootargs(blob, boot_args, 1);

		free(boot_args);
	}

	return 0;
}

static int is_cma_rsvmem_enabled(void *fdt_ptr)
{
	char dt_node_name[64];
	int len;
	int ret = 0;

	sprintf(dt_node_name, "/%s/%s%s", DT_RSVD_NODE_STR, DT_RSVD_PREFIX_STR, CMA_BASE_ADDR_STR);
	if (dtb_get_prop(fdt_ptr, dt_node_name, "reg", &len)) {
		ret = 1;
	}
	return ret;
}

static void del_all_cma_nodes(void *dtb_ptr)
{
	char dt_node_name[64];

	sprintf(dt_node_name, "%s%s", DT_RSVD_PREFIX_STR, CMA_BASE_ADDR_STR);
	dtb_del_reserved_memory(dtb_ptr, dt_node_name);
	dtb_del_cma_rsvmem_device(dtb_ptr);

	return;
}

static int get_dsl_excl_range(void *dtb_ptr, char *name, uint64_t* low, uint64_t* high)
{
    int ret = -1;

    ret = dtb_getprop_cma_rsv_param(dtb_ptr, name, "excl-addr-low", low);
    if (ret != 0)
        return ret;
    ret = dtb_getprop_cma_rsv_param(dtb_ptr, name, "excl-addr-high", high);

    return ret;
}

static int get_cma_alignment_from_dt(void *dtb_ptr)
{
	char dt_node_name[64];
	const uint32_t *val;

	sprintf(dt_node_name, "/%s/%s%s", DT_RSVD_NODE_STR, DT_RSVD_PREFIX_STR, CMA_BASE_ADDR_STR);
	val = dtb_get_prop(dtb_ptr, dt_node_name, "align", NULL);

	return val ? be32_to_cpup(val) : SZ_1M;
}

#define RSVD_MEM_SRC_ENV       0
#define RSVD_MEM_SRC_DTS       1
#define RSVD_MEM_SRC_AUTO      2

char *rsv_mem_src[] = {
	"ENV",
	"DT",
	"AUTO"
};

struct mem_reserv_prm {
	u64   size;
	int   size_in_mb;
	char  *of_str;
	char  *env_str;
	int   source;
};

static void set_bufmem_def_memory(struct mem_reserv_prm *params_ptr, uint64_t mem_size)
{
#if defined(CONFIG_BCM6846) || defined(CONFIG_BCM6856) || defined(CONFIG_BCM6858) || defined(CONFIG_BCM63158)
	if (mem_size <= 512 * SZ_1M)
		params_ptr->size = 64 * SZ_1M;
	else
		params_ptr->size = 128 * SZ_1M;
#else
	if (mem_size <= 512 * SZ_1M)
		params_ptr->size = 64 * SZ_1M;
	else if (mem_size <= 1024 * SZ_1M)
		params_ptr->size = 128 * SZ_1M;
	else
		params_ptr->size = 256 * SZ_1M;
#endif
	params_ptr->source = RSVD_MEM_SRC_AUTO;
}

u64 dsl_set_rsvd_mem_end(void *dtb_ptr, u64 rsrv_mem_end, u64 size)
{
	u64 adsl_excl_low = 0, adsl_excl_high;
	int rc;
	u64 new_rsvd_mem_end = rsrv_mem_end;

	rc = get_dsl_excl_range(dtb_ptr, ADSL_BASE_ADDR_STR, &adsl_excl_low, &adsl_excl_high);
	if (rc == 0 && adsl_excl_low != 0) {
		printf("adsl_excl_memory_range: low=0x%llX high=0x%llX rsv_size=0x%llX rsrv_mem_end=0x%llX\n",
		       adsl_excl_low, adsl_excl_high, size, rsrv_mem_end);
		if (rsrv_mem_end > adsl_excl_low && ((rsrv_mem_end - size) < adsl_excl_high))
			new_rsvd_mem_end = adsl_excl_low;
	} else {
		if (rsrv_mem_end > 256 * SZ_1M)
			new_rsvd_mem_end = 256 * SZ_1M;
	}
	return new_rsvd_mem_end;
}

static int set_reserved_memory(void *dtb_ptr, struct bd_info *bd)
{
	uint64_t rsrv_mem_end = bd->bi_dram[0].size + bd->bi_dram[0].start;
	uint64_t mem_size = rsrv_mem_end;
	uint64_t rsrv_mem_required = 0, rsrv_mem_start;
	uint64_t cma_required = 0, cma_start = (uint64_t)(-1);
	char dt_node_name[64];
	int use_max_from_env_and_dt = 0;
	uint64_t size, ba_mem = 0;
	char *bootargs, *pmem, *endp;
	int hw_req = 0;
#ifdef CONFIG_RSVD_USE_MAX_FROM_ENV_AND_DT
	use_max_from_env_and_dt = 1;
#endif

	struct mem_reserv_prm params[] = {
				  /* DSL memory must be reserved first toward end of 256MB */
				 {0, 0, ADSL_BASE_ADDR_STR, NULL, 0},
				 {0, 1, BUFMEM_BASE_ADDR_STR, ENV_BUFMEM, 0}, {0, 1, RNRMEM_BASE_ADDR_STR, ENV_RNRMEM, 0},
				 {0, 1, DDOSMEM_BASE_ADDR_STR, ENV_DDOSMEM, 0},
				 {0, 1, DHD_BASE_ADDR_STR, ENV_DHD0, 0}, {0, 1, DHD_BASE_ADDR_STR_1, ENV_DHD1, 0},
				 {0, 1, DHD_BASE_ADDR_STR_2, ENV_DHD2, 0}, {0, 1, DHD_BASE_ADDR_STR_3, ENV_DHD3, 0},
				 {0, 1, WLAN_CMA_BASE_ADDR_STR, ENV_WLAN_CMA, 0},
				 {0, 1, NULL, NULL, 0}}, *params_ptr = params;

	if(!dtb_ptr){
		printf("RSVD: ERROR  NULL dtb pointer!");
		return -1;
	}

	if ((bootargs = env_get("bootargs_append"))) {
		/* check if bootargs has mem arg that override the total memory for linux */
		if ((pmem = strstr(bootargs, "mem="))) {
			pmem += 4;
			ba_mem = ustrtoull(pmem, &endp, 0);
			if (ba_mem != 0 && ba_mem < rsrv_mem_end)
				mem_size = rsrv_mem_end = ba_mem;
		}

		/* check if system cma is reserved */
		if ((pmem = strstr(bootargs, "cma="))) {
			pmem += 4;
			cma_required = ustrtoull(pmem, &endp, 0);
			if (*endp == '@') {
				cma_start = ustrtoull(endp + 1, &endp, 0);
			}
		}
	}

#if defined(CONFIG_ARM) && !defined(CONFIG_ARM64)
	if (rsrv_mem_end > 768 * SZ_1M) {
		rsrv_mem_end = 768 * SZ_1M;
		hw_req = 1;
	}
#endif

	/* We support only alocation using CMA */
	/* Some device like 63178, 47622 don't use CMA, just exit here */
	if (!is_cma_rsvmem_enabled(dtb_ptr)){
		return 0;
	}

	/*compute alocation memory*/
	while (params_ptr->of_str){
		size = 0;
		/* get size from environment */
		if (params_ptr->env_str){
			if((strcmp(params_ptr->of_str, BUFMEM_BASE_ADDR_STR) == 0) && (env_get_ulong(ENV_RDP1, 0, 0))) {
				params_ptr->size = env_get_ulong(ENV_RDP1, 0, 0);
				params_ptr->env_str = ENV_BUFMEM;
				printf("Found deprecated %s parameter in the environment. This parameter is migrated to %s\n", ENV_RDP1, params_ptr->of_str);
			} else if( (strcmp(params_ptr->of_str, RNRMEM_BASE_ADDR_STR) == 0) && (env_get_ulong(ENV_RDP2, 0, 0))) {
				params_ptr->size = env_get_ulong(ENV_RDP2, 0, 0);
				params_ptr->env_str = ENV_RNRMEM;
				printf("Found deprecated %s parameter in the environment. This parameter is migrated to %s\n", ENV_RDP2, params_ptr->of_str);
			} else {
				params_ptr->size = env_get_ulong(params_ptr->env_str, 0, 0);
			}

			if (params_ptr->size_in_mb)
				params_ptr->size *= SZ_1M;
		}

		/* if no environment for bufmem and its dts value is zero, use the default setting */
		if (!params_ptr->size && strcmp(params_ptr->of_str, BUFMEM_BASE_ADDR_STR) == 0 &&
		    dtb_getprop_cma_rsvmem_size(dtb_ptr, params_ptr->of_str, &size) == 0 && size == 0) {
			set_bufmem_def_memory(params_ptr, mem_size);
		} else {
			/*
			 * if no environment for the parameter or CONFIG_RSVD_USE_MAX_FROM_ENV_AND_DT defined,
			 * get size from DT
			 */
			if (!params_ptr->size || use_max_from_env_and_dt) {
				if (dtb_getprop_cma_rsvmem_size(dtb_ptr, params_ptr->of_str, &size) != 0) {
					params_ptr->size = 0;
					printf("RSVD: not found enrty for %s\n", params_ptr->of_str);
				} else if (strcmp(params_ptr->of_str, ADSL_BASE_ADDR_STR) == 0) {
					hw_req = 1;
					rsrv_mem_end = dsl_set_rsvd_mem_end(dtb_ptr, rsrv_mem_end, size);
				}
			}

			if (size && (!use_max_from_env_and_dt || params_ptr->size < size)) {
				params_ptr->source = RSVD_MEM_SRC_DTS;
				params_ptr->size = size;
			}
		}

		if (!params_ptr->size){
			params_ptr++;
			continue;
		}

		params_ptr->size = ALIGN(params_ptr->size, get_cma_alignment_from_dt(dtb_ptr));

		/* make sure we don't reserve too much memory in total that can cause
		 * conflict with linux. Print big warining */
		if ((rsrv_mem_required + params_ptr->size) > (rsrv_mem_end - (32 * SZ_1M))) {
			/* out of the range, worning and skip it */
			printf("RSVD: Not enough memory %s skipped!\n", params_ptr->of_str);
			printf("Requested 0x%llx already alocated 0x%llx, rsrv_mem_end 0x%llx\n",
			       params_ptr->size, rsrv_mem_required, rsrv_mem_end);
			dtb_del_cma_rsvmem(dtb_ptr, params_ptr->of_str);
			params_ptr->size = 0;
		}
		else
			rsrv_mem_required += params_ptr->size;
		params_ptr++;
	}
	if (rsrv_mem_required == 0 ) {
		/* remove the cma nodes if no rsvmem is needed */
		del_all_cma_nodes(dtb_ptr);
		printf("RSVD: No CMA memory reserved\n");
		return 0;
	}
	/* update DTB and environmet */
	params_ptr = params;

	while (params_ptr->of_str){
		if (!params_ptr->size){
			params_ptr++;
			continue;
		}
		if (params_ptr->source != RSVD_MEM_SRC_DTS) {
			/* update DT */
			dtb_setprop_cma_rsvmem_size(dtb_ptr, params_ptr->of_str, params_ptr->size);
		}
#if !defined (CONFIG_BCMBCA_XRDP_PON)
		else if (params_ptr->env_str){
			/* propogate in env, make it visible in linux proc */
			env_set_ulong(params_ptr->env_str,
				      params_ptr->size_in_mb ? params_ptr->size / SZ_1M : params_ptr->size);
		}
#endif
		printf("RSVD: Allocated for %s    %uMB(value from %s)\n",
		       params_ptr->of_str, (uint32_t)(params_ptr->size / SZ_1M), rsv_mem_src[params_ptr->source]);
		params_ptr++;
	}

	/* kernel want 4MB aligned in both start address and size
	   rsrv_mem_end already aligned so need care only of rsrv_mem_required*/
	rsrv_mem_required = ALIGN(rsrv_mem_required, SZ_4M);
	rsrv_mem_start = rsrv_mem_end - rsrv_mem_required;

	if (cma_required) {
		printf("System CMA memory 0x%08x bytes", (uint32_t)cma_required);
		if (cma_start != (uint64_t)(-1))
			printf(" @ 0x%08x", (uint32_t)cma_start);
		printf("\n");
	}
	/* check if there is any conflict with system cma reserveation at specific location */
	if (cma_start != (uint64_t)(-1)) {
		if (rsrv_mem_end > cma_start && rsrv_mem_start < (cma_start + cma_required)) {
			/* 
			  If brcm mem reservation is required by hw, nothing we can do here. Let kernel
			  fail the system cma allocation and user has to change the cma setting. Otherwise
			  try to move the brcm mem reservation location
			*/
			if (!hw_req) {
				if (cma_start - rsrv_mem_required > (32 * SZ_1M))
					rsrv_mem_start = cma_start - rsrv_mem_required;
				else if (cma_start + cma_required < mem_size -rsrv_mem_required)
					rsrv_mem_start  = mem_size -rsrv_mem_required;
				else
					hw_req = 1;
			}
			if (hw_req) {
				printf("System CMA overlap with device CMA! System CMA allocation will fail!\n"
					"Adjust system CMA location if possible\n");
				return -1;
			}
		}
	}

	/* check if the starting reserved memory conflict with linux kernel for v7 platform*/
#if defined(CONFIG_ARM) && !defined(CONFIG_ARM64)
	if (rsrv_mem_start < CFG_SYS_BOOTMAPSZ) {
		printf("RSVD: ERROR Device CMA reserved memory overlaps with kernel memory!!!\n");
		printf("RSVD: ERROR Reduce the CMA memory size!!!\n");
		return -1;
	}
#endif
	sprintf(dt_node_name, "%s%s", DT_RSVD_PREFIX_STR, CMA_BASE_ADDR_STR);
	if (!dtb_set_reserved_memory(dtb_ptr, dt_node_name, rsrv_mem_start, rsrv_mem_required)) {
		printf("RSVD: Total 0x%08x bytes Device CMA reserved memory @ 0x%08x\n",
		   (uint32_t)rsrv_mem_required, (uint32_t)rsrv_mem_start);
	} else {
		printf("RSVD: ERROR set CMA reserved memory!\n");
		return -1;
	}

	return 0;
}

static int set_avs_mode(void *dtb_ptr)
{
	char *env_var = env_get("avs_mode");
	char *node_path = "/cpufreq";
	int offset;

	if (!dtb_ptr) {
		printf("AVS_MODE: ERROR NULL dtb pointer\n");
		return -1;
	}

	if (!env_var)
		return 0;

	if ((strcmp(env_var, "dvfs") != 0) &&
	    (strcmp(env_var, "dfs") != 0) &&
	    (strcmp(env_var, "avs") != 0)) {
		printf("AVS_MODE: ERROR Wrong avs_mode = %s\n", env_var);
		return -1;
	}

	offset = fdt_path_offset(dtb_ptr, node_path);
	if (offset == -FDT_ERR_NOTFOUND) {
		printf("AVS_MODE: ERROR Wrong node = %s\n", node_path);
		return -1;
	}
	if (strcmp(env_var, "avs") == 0)
		fdt_setprop_string(dtb_ptr, offset, "compatible", "brcm,donotrun");
	else
		fdt_setprop_string(dtb_ptr, offset, "op-mode", env_var);

	return 0;
}
#endif

#if !defined(CONFIG_BCMBCA_IKOS)
static int set_flash_node(void* fdt_addr)
{
	int rc = 0;
#if defined(CONFIG_BCMBCA_VFBIO)
	char *name;
	uint32_t rpc_ph = 0;
	char str[80];
	uint32_t blk_s, blk_n;
	int node, subnode, id;

	rc = rpc_tunnel_get_name(RPC_TUNNEL_VFLASH_SMC_NS, &name);
	if(rc)
		return -1;
	sprintf(str, "/rpc/%s", name);
	node = fdt_path_offset(fdt_addr, str);
	if(node > 0)
		rpc_ph = fdt_get_phandle(fdt_addr, node);
	if(!rpc_ph)
	{
		printf("Failed to find VFLASH->SMC RPC channel, device may not boot properly\n");
		return -1;
	}
	node = fdt_path_offset(fdt_addr, "/flash");
	if(node < 0) {
		printf("Failed to set flash node properties, device may not boot properly\n");
		return -1;
	}

	rc = vfbio_lun_get_next(-1, &id);
	for(; rc == 0; rc = vfbio_lun_get_next(id, &id))
	{
		rc = vfbio_lun_get_blk_size(id, &blk_s);
		if(!rc)
			rc = vfbio_lun_get_blk_num(id, &blk_n);
		if(rc)
		{
			printf("Failed to get LUN info, device may not boot properly\n");
			return -1;
		}
		sprintf(str, "lun@%d", id);
		subnode = fdt_add_subnode(fdt_addr, node, str);
		if(subnode < 0)
		{
			printf("Failed to create LUN node, device may not boot properly\n");
			return -1;
		}
		rc = fdt_setprop_u32(fdt_addr, subnode, "rpc-channel", rpc_ph);
		if(!rc)
			rc = fdt_setprop_string(fdt_addr, subnode, "lun-name", vfbio_lun_get_name(id));
		if(!rc)
			rc = fdt_setprop_u32(fdt_addr, subnode, "reg", id);
		if(!rc)
			rc = fdt_setprop_string(fdt_addr, subnode, "compatible", "brcm,vfbio");
		if(rc)
		{
			printf("Failed to set LUN node properties, device may not boot properly\n");
			return -1;
		}
	}
	rc = 0;
#else
	/* 
	 * Spi nand and spi nor can not coexist on cs0. Only one of them can be
	 * physically connected to cs0. Remove the non-connected node in case both
	 * flashes are enabled in dts
	 */
	if (!bcmbca_is_spinor_detected())
		fdt_status_disabled_by_alias(fdt_addr, "spinor0");

	if (!bcmbca_is_spinand_detected())
		fdt_status_disabled_by_alias(fdt_addr, "spinand0");

	/* emmc and nand can not coexit as they share the same pins in 63138*/
	if (!bcmbca_is_nand_detected())
		fdt_status_disabled_by_alias(fdt_addr, "nand0");

	if (!bcmbca_is_emmc_detected())
		fdt_status_disabled_by_alias(fdt_addr, "/sdhci");
#endif

	return rc;
}
#endif

int ft_system_setup(void *blob, struct bd_info *bd)
{
	int ret = 0;
#if !defined(CONFIG_BCMBCA_IKOS)
	ret |= set_flash_node(blob);
	ret |= ft_update_cpu_nodes(blob, bd);
	ret |= set_reserved_memory(blob, bd);
	ret |= set_bootargs(blob);
	ret |= set_uboot_env(blob);
	ret |= set_uboot_version(blob);
#if defined(CONFIG_MMC) && defined(CONFIG_SUPPORT_EMMC_BOOT) && defined(CONFIG_BCMBCA_BOARD_SDK)
	if( strcasecmp(get_loader_media(), FLASH_DEV_STR_EMMC) == 0 )
		ret |= set_emmc_boot_partition(blob);
#endif
	ret |= set_sec_exports(blob);
	ret |= set_sec_state(blob);
	ret |= set_loader_info(blob);
	ret |= set_chip_info(blob);
#if defined(CONFIG_DM_RNG) && defined(CONFIG_ARM64)
	ret |= set_kaslr_seed(blob);
#endif
#if defined(CONFIG_SMC_BASED)
	ret |= set_rootfs_key(blob);
#endif
	ret |= set_avs_mode(blob);
#if defined(CONFIG_BCMBCA_PRPL)
	ret |= prpl_ft_system_setup(blob, bd);
#endif
#else
	ret = set_chosen_rng_seed(blob);
#endif
	if (ret) {
		printf("\nERROR: %s return error %d!\n", __func__, ret);
		printf("STOP in u-boot to fix the err and recover the board!\n\n");
	}

	return ret;
}

static inline char * dev_to_string(int bdevice)
{
	char *device_str=NULL;
	switch(bdevice)
	{
		case BOOT_DEVICE_NAND:
		case BOOT_DEVICE_SPI:	/* SPI NAND */
			device_str=FLASH_DEV_STR_NAND;
			break;

		case BOOT_DEVICE_NOR:
			device_str=FLASH_DEV_STR_SPINOR;
			break;
		case BOOT_DEVICE_MMC1:
		case BOOT_DEVICE_MMC2:
		case BOOT_DEVICE_MMC2_2:
			device_str=FLASH_DEV_STR_EMMC;
			break;
	}
	return device_str;
}

#if !defined(CONFIG_ARM64)
static int fill_memory_reg32(uint32_t *reg, uint32_t total)
{
	reg[0] = cpu_to_fdt32(0);
	reg[1] = cpu_to_fdt32(total);

	return 8;
}
#endif

static int fill_memory_reg64(uint64_t *reg, uint64_t total, uint64_t split, uint64_t second_base)
{
	int regsize;

	reg[0] = cpu_to_fdt64(0);
	if (total <= split) {
		reg[1] = cpu_to_fdt64(total);
		regsize = 16;
	} else {
		reg[1] = cpu_to_fdt64(split);
		reg[2] = cpu_to_fdt64(second_base);
		reg[3] = cpu_to_fdt64(total - split);
		regsize = 32;
	}

	return regsize;
}

static void update_uboot_mem_fdt(void *fdt_addr, uint64_t total_size)
{
	int offset, regsize;
	uint64_t reg[4];
	uint64_t split_size = CFG_PHYS_SDRAM_1_SIZE;
#if defined(CFG_PHYS_SDRAM_2)
	uint64_t second_base = CFG_PHYS_SDRAM_2;
#else
	uint64_t second_base = CFG_PHYS_SDRAM_1_SIZE;
#endif

	offset=fdt_path_offset (fdt_addr, "/memory");
	if(offset >= 0) {
#if defined(CONFIG_ARM64)
		regsize = fill_memory_reg64(reg, total_size, split_size, second_base);
#else
		/*
		 * check the default memory node size to determine if lpae is used
		 * in u-boot/linux dtb
		 */
		if (!fdt_getprop(fdt_addr, offset, "reg", &regsize))
			return;

		if (total_size > SZ_2G && regsize < 16) {
			printf("To support more than 2GB DDR on v7 chip, LPAE image is required\n");
			printf("Limit the DDR size to 2GB\n");
			total_size = SZ_2G;
		}

#if defined(CONFIG_ARMV7_LPAE)
		if (regsize < 16) {
			printf("LPAE TPL fixing up bootfs dtb memory node for non-LPAE u-Boot!\n");		  
			regsize = fill_memory_reg32((uint32_t*)reg, (uint32_t)total_size);
		} else {
			regsize = fill_memory_reg64(reg, total_size, split_size, second_base);
		}
#else
		if (regsize > 8) {
			printf("non-LPAE TPL fixing up bootfs dtb memory node for LPAE u-Boot!\n");
			regsize = fill_memory_reg64(reg, total_size, split_size, second_base);
		} else {
			regsize = fill_memory_reg32((uint32_t*)reg, (uint32_t)total_size);
		}
#endif
#endif
		if(fdt_setprop(fdt_addr, offset, "reg", reg, regsize)) {
			printf("Could not set memory node in the fdt, device may not boot properly\n");
		}
	}
}

/* TPL update u-boot/linux dtb */
void update_uboot_fdt(void *fdt_addr, tpl_params *tplp)
{
	int offset;

	update_uboot_mem_fdt(fdt_addr, ((uint64_t)tplp->ddr_size)*SZ_1M);

	/*get boot device from tplparams */
	offset=fdt_path_offset (fdt_addr, "/chosen");
	if(offset >= 0)
	{
		char *dev_string=dev_to_string(tplp->boot_device);
		if(dev_string != NULL)
		{
			if(fdt_setprop_string(fdt_addr, offset, "boot_device", dev_string))
			{
				printf("Could not set boot device node in the fdt, device may not boot properly\n");
			}
		}

#if defined(CONFIG_BCMBCA_PMC)
		char *avs_disable =
			find_spl_env_val(tplp->environment, ENV_AVS_DISABLE);
		if (avs_disable && *avs_disable == '1' &&
			fdt_setprop(fdt_addr, offset, ENV_AVS_DISABLE,
				avs_disable, sizeof(*avs_disable)))
		{
			printf("Could not set avs_disable=1 in the fdt, "
					"device may not boot properly\n");
		}

		char *avs_show_bootlog =
			find_spl_env_val(tplp->environment, ENV_AVS_SHOW_BOOTLOG);
		if (avs_show_bootlog && *avs_show_bootlog == '1') {
			int ret =
				fdt_setprop(fdt_addr, offset, ENV_AVS_SHOW_BOOTLOG, avs_show_bootlog, sizeof(char));
			if (ret)
				printf("Error: %d, failed to set avs_show_bootlog=1 in the fdt\n", ret);
		}
#endif
		if (tplp->early_flags&SPL_EA_DDR_SAFE_MODE_MASK) {
			if(fdt_setprop_u32(fdt_addr, offset, "safemode", 1))
				printf("Could not set ddr safe mode in the fdt, "
					"device may not boot properly\n");
		}
	}
}

u32 cpus_phandle[QUAD_CPUS] = {0, 0, 0, 0};
u32 intr_vals[] = {
					0x0, 0x0, cpu_to_fdt32(0x4),
					0x0, 0x0, cpu_to_fdt32(0x4),
					0x0, 0x0, cpu_to_fdt32(0x4),
					0x0, 0x0, cpu_to_fdt32(0x4),
					};

static int fdt_add_pmu(void *dtb, uint32_t cpu_num)
{
	int offs;
	int err;

	offs = fdt_path_offset(dtb, "/pmu");
	if (offs < 0) {
		printf("Eerror reading /pmu node: %s\n", fdt_strerror(offs));
		return offs;
	}

	err = fdt_del_node(dtb, offs);
	if (err < 0) {
		printf("[%s:%d]ERROR:\n", __func__, __LINE__);
		return -EINVAL;
	}

	/* Add pmu node to dtb */
	offs = fdt_add_subnode(dtb, fdt_path_offset(dtb, "/"), "pmu");
	if (offs < 0) {
		printf("[%s:%d]ERROR:\n", __func__, __LINE__);
		return -EINVAL;
	}

	err = fdt_setprop_string(dtb, offs, "compatible", "arm,armv8-pmuv3");
	if (err < 0) {
		printf("[%s:%d]ERROR:\n", __func__, __LINE__);
		return err;
	}

	err = fdt_setprop(dtb, offs, "interrupts", intr_vals, sizeof(intr_vals) / QUAD_CPUS * cpu_num);
	if (err < 0) {
		printf("[%s:%d]ERROR:\n", __func__, __LINE__);
		return err;
	}

	err = fdt_setprop(dtb, offs, "interrupt-affinity", cpus_phandle, sizeof(intr_vals) / QUAD_CPUS * cpu_num);
	if (err < 0) {
		printf("[%s:%d]ERROR:\n", __func__, __LINE__);
		return err;
	}

	return 0;
}

static int fdt_add_cpu(void *dtb, int parent, uint32_t cpuid, int mpidr_step, int cashe_phandle)
{
	int cpu_offs;
	int err;
	char snode_name[16] = {0};

	snprintf(snode_name, sizeof(snode_name), "cpu@%x", cpuid);

	cpu_offs = fdt_add_subnode(dtb, parent, snode_name);
	if (cpu_offs < 0)
		return cpu_offs;

	cpus_phandle[cpuid] = fdt_create_phandle(dtb, cpu_offs);
	if (!cpus_phandle[cpuid]) {
		printf("ERROR:[%s:%d] create phandle\n", __func__, __LINE__);
		return -FDT_ERR_NOPHANDLES;
	}

	err =  fdt_setprop_string(dtb, cpu_offs, "device_type", "cpu");
	err |= fdt_setprop_string(dtb, cpu_offs, "compatible", "arm,cortex-a55");
	err |= fdt_setprop_u64(dtb, cpu_offs, "reg", cpuid * mpidr_step);
	err |= fdt_setprop_string(dtb, cpu_offs, "enable-method", "psci");
	err |= fdt_setprop_u32(dtb, cpu_offs, "next-level-cache", cashe_phandle);
	err |= fdt_setprop_u32(dtb, cpu_offs, "dev-handle", cpus_phandle[cpuid]);
	if (err)
		return err;

	return 0;
}

static int fdt_update_cpus_node(void *dtb, int offs, uint32_t cpu_num)
{
	int err;
	int cpuid;
	int cpu_offs;
	u32 dev_handle;
	int mpidr_step = 0;
	int isr_base  = 0;
	const u32 *prop_ptr;
	int cache_phandle = 0;

	prop_ptr = fdt_getprop(dtb, offs, "mpidr_step", NULL);
	if (!prop_ptr) {
		printf("[%s:%d]ERROR:\n", __func__, __LINE__);
		return -1;
	}
	mpidr_step = fdt32_to_cpu(prop_ptr[0]);

	prop_ptr = fdt_getprop(dtb, offs, "pmu_core_spi", NULL);
	if (!prop_ptr) {
		printf("[%s:%d]ERROR:\n", __func__, __LINE__);
		return -1;
	}
	isr_base = fdt32_to_cpu(prop_ptr[0]);

	cpu_offs = fdt_path_offset(dtb, "/cpus/cpu@0");
	if (!cpu_offs) {
		printf("[%s:%d]ERROR:\n", __func__, __LINE__);
		return -1;
	}

	dev_handle = fdt_get_phandle(dtb, cpu_offs);
	if (!dev_handle) {
		printf("ERROR:[%s:%d]\n", __func__, __LINE__);
		return -1;
	}
	cpus_phandle[0] = dev_handle;

	prop_ptr = fdt_getprop(dtb, cpu_offs, "next-level-cache", NULL);
	if (!prop_ptr) {
		printf("[%s:%d]ERROR:\n", __func__, __LINE__);
		return -1;
	}
	cache_phandle = fdt32_to_cpu(prop_ptr[0]);

	for (cpuid = cpu_num - 1; cpuid > 0; cpuid--) {
		err = fdt_add_cpu(dtb, offs, cpuid, mpidr_step, cache_phandle);
		if (err < 0) {
			printf("[%s:%d]ERROR:\n", __func__, __LINE__);
			return err;
		}
	}

	for (int i = 0; i < cpu_num; i++)
		intr_vals[i * 3 + 1] = cpu_to_fdt32(isr_base + i);

	/* Update PMU with new cores */
	err = fdt_add_pmu(dtb, cpu_num);
	if (err < 0) {
		printf("[%s:%d]ERROR:\n", __func__, __LINE__);
		return err;
	}

	return 0;
}

__attribute__ ((weak))
int get_nr_cpus(void)
{
	return -1;
}

#define CPU_STR "/cpus/cpu@"
int ft_update_cpu_nodes(void *blob, struct bd_info *bd)
{
	int nr_cpus = get_nr_cpus(), cpu = 0;
	int offset = 0;
	char cpu_node_str[30];
	const u32 *nr_defined_cpus_ptr = NULL;
	int cores_num = 1;

	if (nr_cpus < 1)
		return 0;

	offset = fdt_path_offset(blob, "/cpus");
	if (!offset) {
		printf("Malformed device tree: error reading /cpus node:\n");
		return -1;
	}

	nr_defined_cpus_ptr = fdt_getprop(blob, offset, "cores_num", NULL);

	if (nr_defined_cpus_ptr) {
		cores_num = fdt32_to_cpu(nr_defined_cpus_ptr[0]);
		if (cores_num == 1) {
			fdt_update_cpus_node(blob, offset, nr_cpus);
			return 0;
		}

		printf("Malformed device tree: in /cpus node cores_num not eq 1\n");
		return -1;
	}

	for (cpu = QUAD_CPUS - 1; cpu >= nr_cpus; cpu--)
	{
		if (snprintf(cpu_node_str, sizeof(cpu_node_str), "%s%d", CPU_STR, cpu) != -1)
		{
			offset = fdt_path_offset(blob, cpu_node_str);
			if (offset >= 0)
				fdt_del_node(blob, offset);
		}
	}

	return 0;
}

