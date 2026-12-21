#ifndef __TKCORE_STORAGE
#define __TKCORE_STORAGE

#define TKCORE_VOLNAME_SIZE	(30)

enum tkcore_storage {
	TKCORE_STORAGE_MMC,
	TKCORE_STORAGE_MTD,
	TKCORE_STORAGE_VFBIO,
};

struct tkcore_storage_ops {
	bool (*ready)(void);
	void (*print_info)(void);
	int (*write)(loff_t to, size_t len, size_t *retlen, const u8 *buf);
	int (*read)(loff_t from, size_t len, size_t *retlen, u8 *buf);
};

struct tkcore_storage_info {
	uint blocksize;
	const struct tkcore_storage_ops *ops;
};

#ifdef CONFIG_BCM_TINY_KCORE_STORAGE_MMC
void tkcore_mmc_setup(struct tkcore_storage_info *tsi, const char *volname);
#else
static inline
void tkcore_mmc_setup(struct tkcore_storage_info *tsi, const char *volname) {}
#endif
#ifdef CONFIG_BCM_TINY_KCORE_STORAGE_MTD
void tkcore_mtd_setup(struct tkcore_storage_info *tsi, const char *volname);
#else
static inline
void tkcore_mtd_setup(struct tkcore_storage_info *tsi, const char *volname) {}
#endif
#ifdef CONFIG_BCM_TINY_KCORE_STORAGE_VFBIO
void tkcore_vfbio_setup(struct tkcore_storage_info *tsi, const char *volname);
#else
static inline
void tkcore_vfbio_setup(struct tkcore_storage_info *tsi, const char *volname) {}
#endif
static inline bool tkcore_storage_ready(struct tkcore_storage_info *tsi)
{
	return tsi->ops->ready();
}

static inline void tkcore_print_storage_info(struct tkcore_storage_info *tsi)
{
	tsi->ops->print_info();
}

static inline int tkcore_storage_write(struct tkcore_storage_info *tsi,
				       loff_t to, size_t len, size_t *retlen,
				       const u8 *buf)
{
	return tsi->ops->write(to, len, retlen, buf);
}

static inline int tkcore_storage_read(struct tkcore_storage_info *tsi,
				      loff_t from, size_t len, size_t *retlen,
				      u8 *buf)
{
	return tsi->ops->read(from, len, retlen, buf);
}

int tkcore_setup(const char *volname, size_t storage_size, bool empty_zeroes);
void tkcore_teardown(void);

#endif /* __TKCORE_STORAGE */