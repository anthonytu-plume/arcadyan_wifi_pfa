// SPDX-License-Identifier: GPL-2.0+
/*
 * (C) Copyright 2019  Broadcom Ltd
 *
 * Author: Farhan Ali <farhan.ali@broadcom.com>
 */

#include <mmc.h>
#include <blk.h>
#include <malloc.h>
#include <hang.h>

char temp_buff[512];

/* Copy over data from a specified offset */
void mmc_spl_load_image(uint32_t offs, unsigned int size, void *vdst)
{
	uint blk_start, blk_cnt, err;
	char * datap = vdst;
	int i=0;
	uint init_offset = 0;

	struct mmc *mmc = find_mmc_device(0);
	struct blk_desc *block_dev;
	if (!mmc) {
		puts("spl: mmc device not found!!\n");
		hang();
	}

	block_dev = mmc_get_blk_desc(mmc);

	if (mmc_init(mmc)) {
		puts("MMC init failed\n");
		return;
	}
	
	if( mmc->read_bl_len > sizeof(temp_buff) )
	{
		puts("MMC temp buffer is smaller than read_bl_len\n");
		hang();
	}

	blk_start = offs/mmc->read_bl_len;
	init_offset = offs % mmc->read_bl_len;
	blk_cnt = (init_offset+size)/mmc->read_bl_len + ((init_offset+size)%mmc->read_bl_len?1:0);

	debug("Addr:0x%08x Len:0x%08x Startb:0x%08x Numb:0x%08x Endb:0x%08x\n"
		, offs, size, blk_start, blk_cnt			
		,((offs+size)/mmc->read_bl_len + ((offs+size)%mmc->read_bl_len?1:0)));

	for( i=0; i<blk_cnt; i++ )
	{
		err = blk_dread(block_dev, blk_start, 1,
				temp_buff);
		if (err != 1) 
		{
			puts("spl: mmc read failed!!\n");
			hang();
		} 
		else
		{
			/* All data in current block, copy it over */
			if( (init_offset + size) < mmc->read_bl_len )
			{
				memcpy(datap, temp_buff+init_offset, size);
				size = 0;
				init_offset = 0;
			}
			else
			{
				/* Data spans blocks, copy all data in this block */
				memcpy(datap, temp_buff+init_offset, mmc->read_bl_len-init_offset);
				size -= mmc->read_bl_len-init_offset;
				datap += mmc->read_bl_len-init_offset;
				init_offset = 0;
			}

			blk_start++;
		}
	}
}

#if CONFIG_IS_ENABLED(MMC_WRITE)

/* eMMC hardware partition selectors for mmc_spl_write_image() */
#define EMMC_HWPART_USERDATA	0
#define EMMC_HWPART_BOOT1		1
#define EMMC_HWPART_BOOT2		2

/*
 * Write data to a specified byte offset inside a given eMMC hardware partition.
 * hwpart: EMMC_HWPART_USERDATA (0), EMMC_HWPART_BOOT1 (1), or EMMC_HWPART_BOOT2 (2)
 *
 * Blocks that are only partially covered by the write are handled with a
 * read-modify-write so that the surrounding data is not corrupted.
 * The active hardware partition is restored to EMMC_HWPART_USERDATA on exit.
 */
void mmc_spl_write_data(int hwpart, uint32_t offs, unsigned int size, const void *vsrc)
{
	uint blk_start, blk_cnt, err;
	const char *srcp = vsrc;
	uint init_offset;
	int orig_hwpart;
	int i;

	struct mmc *mmc = find_mmc_device(0);
	struct blk_desc *block_dev;

	if (!mmc) {
		puts("spl: mmc device not found!!\n");
		hang();
	}

	block_dev = mmc_get_blk_desc(mmc);

	if (mmc_init(mmc)) {
		puts("MMC init failed\n");
		return;
	}

	if (mmc->read_bl_len > sizeof(temp_buff)) {
		puts("MMC temp buffer is smaller than read_bl_len\n");
		hang();
	}

	orig_hwpart = block_dev->hwpart;

	if (blk_select_hwpart_devnum(UCLASS_MMC, 0, hwpart)) {
		puts("spl: mmc hwpart select failed!!\n");
		hang();
	}

	blk_start   = offs / mmc->read_bl_len;
	init_offset = offs % mmc->read_bl_len;
	blk_cnt     = (init_offset + size) / mmc->read_bl_len +
		      (((init_offset + size) % mmc->read_bl_len) ? 1 : 0);

	debug("Write hwpart:%d Addr:0x%08x Len:0x%08x Startb:0x%08x Numb:0x%08x\n",
	      hwpart, offs, size, blk_start, blk_cnt);

	for (i = 0; i < blk_cnt; i++) {
		uint copy_off;   /* byte offset within this block to start writing */
		uint copy_len;   /* number of bytes to write into this block */

		copy_off = (i == 0) ? init_offset : 0;
		copy_len = mmc->read_bl_len - copy_off;
		if (copy_len > size)
			copy_len = size;

		/*
		 * If the write does not cover the full block we must read the
		 * existing block content first to preserve the untouched bytes.
		 */
		if (copy_off != 0 || copy_len != mmc->read_bl_len) {
			err = blk_dread(block_dev, blk_start, 1, temp_buff);
			if (err != 1) {
				puts("spl: mmc read (for rmw) failed!!\n");
				//hang();
			}
		}

		memcpy(temp_buff + copy_off, srcp, copy_len);

		err = blk_dwrite(block_dev, blk_start, 1, temp_buff);
		if (err != 1) {
			printf("spl: mmc write failedi %d\n", err);
			//hang();
		}

		srcp      += copy_len;
		size      -= copy_len;
		blk_start++;
	}

	/* Restore the previously active hardware partition */
	blk_select_hwpart_devnum(UCLASS_MMC, 0, orig_hwpart);
}

/*
 * Read data from a byte offset in the given eMMC hardware partition.
 * Selects hwpart, calls mmc_spl_load_image(), then restores hwpart.
 */
void mmc_spl_read_data(int hwpart, uint32_t offs, unsigned int size, void *vdst)
{
	struct mmc *mmc = find_mmc_device(0);
	struct blk_desc *block_dev;
	int orig_hwpart;

	if (!mmc) {
		puts("spl: mmc device not found!!\n");
		hang();
	}

	block_dev = mmc_get_blk_desc(mmc);

	if (mmc_init(mmc)) {
		puts("MMC init failed\n");
		return;
	}

	orig_hwpart = block_dev->hwpart;

	if (blk_select_hwpart_devnum(UCLASS_MMC, 0, hwpart)) {
		puts("spl: mmc hwpart select failed!!\n");
		hang();
	}

	mmc_spl_load_image(offs, size, vdst);

	blk_select_hwpart_devnum(UCLASS_MMC, 0, orig_hwpart);
}

/* CUSTOMIZE: Pick a sector offset & size that is unused by linux */
#define LOG_MMC_OFFSET_SECTOR		1499136
#define LOG_REGION_NUM_SECTORS		32

#define LOG_METADATA_MAGIC \
	((uint32_t)'B' | ((uint32_t)'R' << 8) | \
	 ((uint32_t)'C' << 16) | ((uint32_t)'M' << 24))

struct log_mmc_metadata {
	u32 magic;
	u32 wp;
};

/*
 * Contiguous userdata log: 8 B header (BRCM + wp) at LOG_METADATA_BYTE_OFFS,
 * then ring of LOG_RING_BYTE_SIZE bytes. wp is offset into that ring only.
 */
#define LOG_RING_BYTE_SIZE			(((LOG_REGION_NUM_SECTORS * 512) - sizeof(struct log_mmc_metadata)))
#define LOG_METADATA_BYTE_OFFS		(LOG_MMC_OFFSET_SECTOR * 512U)
#define LOG_RING_DATA_BYTE_OFFS		(LOG_METADATA_BYTE_OFFS + sizeof(struct log_mmc_metadata))
#define LOG_RING_ENABLE_WRAPAROUND	0

/*
 * Only magic + wp live in RAM; mmc_spl_{read,write}_data use 8-byte spans at
 * LOG_METADATA_BYTE_OFFS so bytes 8..511 of the first LBA (and the rest of the
 * region) are preserved via write-path RMW.
 */
static struct log_mmc_metadata log_mmc_metadata;

/*
 * Stream append: read 8 B header, append into the ring after the prefix,
 * write 8 B header back. Ring may wrap in one call (tail then head).
 */
int log_to_mmc_userdata(const void *buff, unsigned int size)
{
	const unsigned char *src = buff;
	u32 wp;
	u32 first_len, second_len;

	if (!buff || !size)
		return -EINVAL;

	if (size > LOG_RING_BYTE_SIZE)
		return -EINVAL;

	mmc_spl_read_data(EMMC_HWPART_USERDATA, LOG_METADATA_BYTE_OFFS, sizeof(log_mmc_metadata), &log_mmc_metadata);

	if (log_mmc_metadata.magic != LOG_METADATA_MAGIC)
		wp = 0;
	else
		wp = log_mmc_metadata.wp;

	if (wp >= LOG_RING_BYTE_SIZE)
#if LOG_RING_ENABLE_WRAPAROUND
		wp = 0;
#else
		return -ENOSPC;
#endif

	first_len = LOG_RING_BYTE_SIZE - wp;
	if (first_len > size)
		first_len = size;

	if (first_len)
		mmc_spl_write_data(EMMC_HWPART_USERDATA, LOG_RING_DATA_BYTE_OFFS + wp, first_len, src);

	second_len = size - first_len;
#if LOG_RING_ENABLE_WRAPAROUND
	if (second_len)
		mmc_spl_write_data(EMMC_HWPART_USERDATA, LOG_RING_DATA_BYTE_OFFS, second_len, src + first_len);

	wp = (wp + (uint32_t)size) % (uint32_t)LOG_RING_BYTE_SIZE;
#else
	if (second_len)
		puts("Warning: End of eMMC userdata log reached. Future writes silently discarded.\n");

	wp = (wp + (uint32_t)first_len);
#endif

	log_mmc_metadata.magic = LOG_METADATA_MAGIC;
	log_mmc_metadata.wp = wp;

	mmc_spl_write_data(EMMC_HWPART_USERDATA, LOG_METADATA_BYTE_OFFS, sizeof(log_mmc_metadata), &log_mmc_metadata);

	return 0;
}
#endif
