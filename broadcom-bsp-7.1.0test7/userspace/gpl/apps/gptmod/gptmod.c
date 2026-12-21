/***********************************************************************
 * <:copyright-BRCM:2026:DUAL/GPL:standard
 *
 *    Copyright (c) 2026 Broadcom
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
 *
 * gptmod - add or delete a single named GPT partition on a live block
 * device, pushing the change straight into the kernel's live partition
 * table via the BLKPG ioctl instead of requiring a reboot or a full
 * "reread partition table" (BLKRRPART) of the whole disk.
 *
 * BLKPG_ADD_PARTITION never attaches partition metadata to the new kernel
 * partition object (bdev_add_partition() always passes a NULL
 * partition_meta_info), so the resulting uevent carries no PARTNAME and
 * mdev cannot create a /dev/<partition_name> node on its own. gptmod
 * therefore manages the convenience /dev/<partition_name> and
 * /dev/disk/by-label/<partition_name> symlinks itself, pointing them at
 * whatever node mdev does create for the kernel-assigned partition number
 * (e.g. /dev/mmcblk0p3), and removes them again on delete.
 *
 * Written with the assistance of an AI coding agent (Claude Code,
 * Anthropic; model: Claude Sonnet 5).
************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdbool.h>
#include <time.h>
#include <limits.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <linux/fs.h>
#include <linux/blkpg.h>
#include <libfdisk/libfdisk.h>

#define GPTMOD_ERROR(fmt, ...) fprintf(stderr, "gptmod: error: " fmt "\n", ##__VA_ARGS__)
#define GPTMOD_WARN(fmt, ...)  fprintf(stderr, "gptmod: warning: " fmt "\n", ##__VA_ARGS__)

/* How long to wait for mdev to create/remove the partition device node
 * after the BLKPG ioctl fires the uevent.
 */
#define GPTMOD_VERIFY_TIMEOUT_MS	2000
#define GPTMOD_VERIFY_POLL_MS		50

enum {
	EXIT_USAGE_ERROR = 1,
	EXIT_DEVICE_ERROR = 2,
	EXIT_VERIFY_ERROR = 3,
};

static void usage(const char *progname)
{
	fprintf(stderr,
		"Usage: %s -a <partition_name> <device_path> <size_bytes>\n"
		"       %s -d <partition_name> <device_path>\n"
		"\n"
		"  -a  create <partition_name>, sized <size_bytes> (rounded to the\n"
		"      nearest LBA), in the smallest free-space gap on <device_path>\n"
		"      that is large enough to hold it (best-fit placement)\n"
		"  -d  remove the partition named <partition_name> from <device_path>\n"
		"\n"
		"The live kernel partition table is updated directly via BLKPG. The\n"
		"resulting /dev node (created/removed by mdev) is verified, and the\n"
		"/dev/<partition_name> and /dev/disk/by-label/<partition_name>\n"
		"symlinks are (re)created on add / removed on delete.\n",
		progname, progname);
}

static int parse_size_bytes(const char *str, unsigned long long *out)
{
	char *end;
	unsigned long long val;

	errno = 0;
	val = strtoull(str, &end, 10);
	if (errno || end == str || *end != '\0' || val == 0)
		return -1;

	*out = val;

	return 0;
}

static fdisk_sector_t bytes_to_sectors_rounded(unsigned long long bytes, unsigned long sector_size)
{
	fdisk_sector_t sectors = (bytes + sector_size / 2) / sector_size;

	return sectors ? sectors : 1;
}

static struct fdisk_partition *find_partition_by_name(struct fdisk_table *tb, const char *name)
{
	struct fdisk_partition *pa = NULL;
	struct fdisk_partition *ipa = NULL;
	struct fdisk_iter *itr;
	const char *iname;

	itr = fdisk_new_iter(FDISK_ITER_FORWARD);
	if (!itr)
		return NULL;

	while (!fdisk_table_next_partition(tb, itr, &ipa)) {
		iname = fdisk_partition_get_name(ipa);
		if (iname && !strcmp(iname, name)) {
			pa = ipa;
			break;
		}
	}

	fdisk_free_iter(itr);

	return pa;
}

/* Best-fit: among all free-space gaps big enough to hold "needed_sect"
 * sectors, pick the smallest one. This avoids carving a new partition out
 * of the largest remaining gap (e.g. trailing free space) when a smaller
 * gap between two existing partitions already fits it.
 */
static struct fdisk_partition *find_best_fit_freespace(struct fdisk_table *tb, fdisk_sector_t needed_sect)
{
	struct fdisk_partition *pa = NULL;
	struct fdisk_partition *best = NULL;
	struct fdisk_iter *itr;

	itr = fdisk_new_iter(FDISK_ITER_FORWARD);
	if (!itr)
		return NULL;

	while (!fdisk_table_next_partition(tb, itr, &pa)) {
		if (fdisk_partition_get_size(pa) < needed_sect)
			continue;
		if (!best || fdisk_partition_get_size(pa) < fdisk_partition_get_size(best))
			best = pa;
	}

	fdisk_free_iter(itr);

	return best;
}

/* Kernel partition device node, e.g. /dev/mmcblk0p3 or /dev/sda3. */
static char *kernel_partition_devpath(const char *device, int pno)
{
	size_t len = strlen(device);
	bool need_p = len > 0 && isdigit((unsigned char)device[len - 1]);
	char *path = malloc(len + sizeof("p") + 10 /* digits */);

	if (!path)
		return NULL;

	sprintf(path, need_p ? "%sp%d" : "%s%d", device, pno);

	return path;
}

/* Convenience node gptmod itself maintains, e.g. /dev/rootfs1, since the
 * kernel never gives mdev a PARTNAME to create one from (see header).
 */
static char *named_partition_devpath(const char *partition_name)
{
	char *path = malloc(sizeof("/dev/") - 1 + strlen(partition_name) + 1);

	if (!path)
		return NULL;

	sprintf(path, "/dev/%s", partition_name);

	return path;
}

/* Convenience by-label node gptmod itself maintains, e.g.
 * /dev/disk/by-label/rootfs1.
 */
static char *by_label_devpath(const char *partition_name)
{
	char *path = malloc(sizeof("/dev/disk/by-label/") - 1 + strlen(partition_name) + 1);

	if (!path)
		return NULL;

	sprintf(path, "/dev/disk/by-label/%s", partition_name);

	return path;
}

static void ensure_by_label_dir(void)
{
	mkdir("/dev/disk", 0755);
	mkdir("/dev/disk/by-label", 0755);
}

/* Point link_path at target_path's basename, "updirs" directories up (0 for
 * a link living alongside the target in /dev itself, 2 for one living in
 * /dev/disk/by-label/).
 */
static int make_relative_symlink(const char *link_path, const char *target_path, int updirs)
{
	const char *base = strrchr(target_path, '/');
	char target[PATH_MAX];
	int i;

	base = base ? base + 1 : target_path;

	target[0] = '\0';
	for (i = 0; i < updirs; i++)
		strcat(target, "../");
	strcat(target, base);

	unlink(link_path); /* replace any stale link from a previous instance */

	if (symlink(target, link_path) < 0)
		return -errno;

	return 0;
}

/* Create/refresh the /dev/<partition_name> and /dev/disk/by-label/<name>
 * symlinks pointing at the real kernel-assigned device node.
 */
static int create_partition_symlinks(const char *kpath, const char *partition_name)
{
	char *npath = named_partition_devpath(partition_name);
	char *blpath = by_label_devpath(partition_name);
	int ret = 0, r;

	if (!npath || !blpath) {
		GPTMOD_ERROR("out of memory");
		ret = -1;
		goto out;
	}

	r = make_relative_symlink(npath, kpath, 0);
	if (r) {
		GPTMOD_WARN("failed to create %s -> %s: %s", npath, kpath, strerror(-r));
		ret = -1;
	}

	ensure_by_label_dir();
	r = make_relative_symlink(blpath, kpath, 2);
	if (r) {
		GPTMOD_WARN("failed to create %s -> %s: %s", blpath, kpath, strerror(-r));
		ret = -1;
	}

out:
	free(npath);
	free(blpath);
	return ret;
}

/* Remove the /dev/<partition_name> and /dev/disk/by-label/<name> symlinks. */
static void remove_partition_symlinks(const char *partition_name)
{
	char *npath = named_partition_devpath(partition_name);
	char *blpath = by_label_devpath(partition_name);

	if (npath && unlink(npath) < 0 && errno != ENOENT)
		GPTMOD_WARN("failed to remove %s: %s", npath, strerror(errno));

	if (blpath && unlink(blpath) < 0 && errno != ENOENT)
		GPTMOD_WARN("failed to remove %s: %s", blpath, strerror(errno));

	free(npath);
	free(blpath);
}

static long elapsed_ms(const struct timespec *start, const struct timespec *now)
{
	return (now->tv_sec - start->tv_sec) * 1000L +
	       (now->tv_nsec - start->tv_nsec) / 1000000L;
}

/* Poll for mdev to finish creating/removing the partition device node(s). */
static int wait_for_devnode(const char *path_a, const char *path_b, bool want_present)
{
	struct timespec start, now;

	clock_gettime(CLOCK_MONOTONIC, &start);

	for (;;) {
		bool present = (path_a && access(path_a, F_OK) == 0) ||
			       (path_b && access(path_b, F_OK) == 0);

		if (present == want_present)
			return 0;

		clock_gettime(CLOCK_MONOTONIC, &now);
		if (elapsed_ms(&start, &now) >= GPTMOD_VERIFY_TIMEOUT_MS)
			return -1;

		usleep(GPTMOD_VERIFY_POLL_MS * 1000);
	}
}

static int blkpg_add_partition(int fd, int pno, long long start, long long length)
{
	struct blkpg_partition p;
	struct blkpg_ioctl_arg a;

	memset(&p, 0, sizeof(p));
	p.pno = pno;
	p.start = start;
	p.length = length;

	memset(&a, 0, sizeof(a));
	a.op = BLKPG_ADD_PARTITION;
	a.data = &p;
	a.datalen = sizeof(p);

	if (ioctl(fd, BLKPG, &a) < 0)
		return -errno;

	return 0;
}

static int blkpg_del_partition(int fd, int pno)
{
	struct blkpg_partition p;
	struct blkpg_ioctl_arg a;

	memset(&p, 0, sizeof(p));
	p.pno = pno;

	memset(&a, 0, sizeof(a));
	a.op = BLKPG_DEL_PARTITION;
	a.data = &p;
	a.datalen = sizeof(p);

	if (ioctl(fd, BLKPG, &a) < 0)
		return -errno;

	return 0;
}

static int do_add(struct fdisk_context *cxt, const char *device, const char *partition_name,
		   unsigned long long size_bytes)
{
	struct fdisk_table *freetb = NULL;
	struct fdisk_partition *freepa, *pa = NULL;
	unsigned long sector_size;
	fdisk_sector_t needed_sect, start_sect, size_sect;
	size_t partno;
	char *kpath = NULL;
	int fd, ret, exitcode = EXIT_DEVICE_ERROR;

	sector_size = fdisk_get_sector_size(cxt);
	needed_sect = bytes_to_sectors_rounded(size_bytes, sector_size);

	if (needed_sect * sector_size != size_bytes)
		GPTMOD_WARN("rounded requested size %llu bytes to %llu bytes (%lu-byte LBA)",
			    size_bytes, (unsigned long long)needed_sect * sector_size, sector_size);

	if (fdisk_get_freespaces(cxt, &freetb) || !freetb) {
		GPTMOD_ERROR("failed to read free space on %s", device);
		goto out;
	}

	freepa = find_best_fit_freespace(freetb, needed_sect);
	if (!freepa) {
		GPTMOD_ERROR("no free-space gap on %s is large enough for %llu bytes",
			      device, (unsigned long long)needed_sect * sector_size);
		goto out_freetable;
	}

	pa = fdisk_new_partition();
	if (!pa) {
		GPTMOD_ERROR("failed to allocate partition");
		goto out_freetable;
	}

	fdisk_partition_partno_follow_default(pa, 1);

	ret = fdisk_partition_set_name(pa, partition_name);
	if (ret) {
		GPTMOD_ERROR("failed to set partition name '%s'", partition_name);
		goto out_partition;
	}

	/* Place at the start of the chosen gap; any remainder of the gap
	 * is left as free space for future partitions.
	 */
	ret = fdisk_partition_set_start(pa, fdisk_partition_get_start(freepa));
	if (ret) {
		GPTMOD_ERROR("failed to set partition start");
		goto out_partition;
	}

	fdisk_partition_size_explicit(pa, 1);
	ret = fdisk_partition_set_size(pa, needed_sect);
	if (ret) {
		GPTMOD_ERROR("failed to set partition size");
		goto out_partition;
	}

	ret = fdisk_add_partition(cxt, pa, &partno);
	if (ret) {
		GPTMOD_ERROR("failed to add partition '%s': %s", partition_name, strerror(-ret));
		goto out_partition;
	}

	ret = fdisk_write_disklabel(cxt);
	if (ret) {
		GPTMOD_ERROR("partition table cannot be written on disk");
		goto out_partition;
	}

	sector_size = fdisk_get_sector_size(cxt);
	start_sect = fdisk_partition_get_start(pa);
	size_sect = fdisk_partition_get_size(pa);

	/* Kernel partition numbers are 1-based; libfdisk's partno is a
	 * 0-based table index.
	 */
	ret = blkpg_add_partition(fdisk_get_devfd(cxt), (int)partno + 1,
				   (long long)start_sect * sector_size,
				   (long long)size_sect * sector_size);
	if (ret) {
		GPTMOD_ERROR("BLKPG add-partition ioctl failed: %s", strerror(-ret));
		goto out_partition;
	}

	kpath = kernel_partition_devpath(device, (int)partno + 1);
	fd = fdisk_get_devfd(cxt);
	if (fd >= 0)
		fsync(fd);

	if (wait_for_devnode(kpath, NULL, true)) {
		GPTMOD_WARN("timed out waiting for mdev to create %s", kpath);
		exitcode = EXIT_VERIFY_ERROR;
	} else if (create_partition_symlinks(kpath, partition_name)) {
		GPTMOD_WARN("partition created but failed to create convenience symlinks for '%s'",
			    partition_name);
		exitcode = EXIT_VERIFY_ERROR;
	} else {
		printf("gptmod: added partition '%s' (%s, /dev/%s)\n",
		       partition_name, kpath, partition_name);
		exitcode = EXIT_SUCCESS;
	}

out_partition:
	free(kpath);
	fdisk_unref_partition(pa);
out_freetable:
	fdisk_unref_table(freetb);
out:
	return exitcode;
}

static int do_delete(struct fdisk_context *cxt, const char *device, const char *partition_name)
{
	struct fdisk_table *tb = NULL;
	struct fdisk_partition *pa;
	char *kpath = NULL;
	size_t partno;
	int pno, ret, exitcode = EXIT_DEVICE_ERROR;

	if (fdisk_get_partitions(cxt, &tb) || !tb) {
		GPTMOD_ERROR("failed to read partition table of %s", device);
		goto out;
	}

	pa = find_partition_by_name(tb, partition_name);
	if (!pa) {
		GPTMOD_ERROR("partition '%s' not found on %s", partition_name, device);
		goto out_table;
	}

	partno = fdisk_partition_get_partno(pa);
	pno = (int)partno + 1;

	kpath = kernel_partition_devpath(device, pno);

	ret = fdisk_delete_partition(cxt, partno);
	if (ret) {
		GPTMOD_ERROR("failed to delete partition '%s': %s", partition_name, strerror(-ret));
		goto out_table;
	}

	ret = fdisk_write_disklabel(cxt);
	if (ret) {
		GPTMOD_ERROR("partition table cannot be written on disk");
		goto out_table;
	}

	ret = blkpg_del_partition(fdisk_get_devfd(cxt), pno);
	if (ret) {
		GPTMOD_ERROR("BLKPG del-partition ioctl failed: %s", strerror(-ret));
		goto out_table;
	}

	/* These are ours alone (mdev never created them), so clean them up
	 * immediately rather than waiting on anything.
	 */
	remove_partition_symlinks(partition_name);

	if (wait_for_devnode(kpath, NULL, false)) {
		GPTMOD_WARN("timed out waiting for mdev to remove %s", kpath);
		exitcode = EXIT_VERIFY_ERROR;
	} else {
		printf("gptmod: deleted partition '%s'\n", partition_name);
		exitcode = EXIT_SUCCESS;
	}

out_table:
	free(kpath);
	fdisk_unref_table(tb);
out:
	return exitcode;
}

int main(int argc, char *argv[])
{
	const char *progname = argv[0];
	const char *partition_name, *device;
	struct fdisk_context *cxt = NULL;
	char *path;
	bool adding;
	unsigned long long size_bytes = 0;
	int ret, exitcode;

	if (argc < 2) {
		usage(progname);
		return EXIT_USAGE_ERROR;
	}

	if (!strcmp(argv[1], "-a")) {
		adding = true;
		if (argc != 5) {
			usage(progname);
			return EXIT_USAGE_ERROR;
		}
		if (parse_size_bytes(argv[4], &size_bytes)) {
			GPTMOD_ERROR("invalid size '%s'", argv[4]);
			usage(progname);
			return EXIT_USAGE_ERROR;
		}
	} else if (!strcmp(argv[1], "-d")) {
		adding = false;
		if (argc != 4) {
			usage(progname);
			return EXIT_USAGE_ERROR;
		}
	} else {
		usage(progname);
		return EXIT_USAGE_ERROR;
	}

	partition_name = argv[2];
	device = argv[3];

	cxt = fdisk_new_context();
	if (!cxt) {
		GPTMOD_ERROR("failed to allocate libfdisk context");
		return EXIT_DEVICE_ERROR;
	}

	ret = fdisk_disable_dialogs(cxt, 1);
	if (ret) {
		GPTMOD_ERROR("failed to disable dialogs");
		exitcode = EXIT_DEVICE_ERROR;
		goto out;
	}

	path = realpath(device, NULL);
	if (!path)
		path = strdup(device);

	ret = fdisk_assign_device(cxt, path, 0);
	free(path);
	if (ret < 0) {
		GPTMOD_ERROR("device %s cannot be opened: %s", device, strerror(-ret));
		exitcode = EXIT_DEVICE_ERROR;
		goto out;
	}

	if (!fdisk_has_label(cxt) || !fdisk_is_label(cxt, GPT)) {
		GPTMOD_ERROR("%s does not contain a GPT partition table", device);
		exitcode = EXIT_DEVICE_ERROR;
		goto out_deassign;
	}

	if (fdisk_device_is_used(cxt))
		GPTMOD_WARN("%s: device is in use", fdisk_get_devname(cxt));

	exitcode = adding ? do_add(cxt, device, partition_name, size_bytes) :
			     do_delete(cxt, device, partition_name);

out_deassign:
	fdisk_deassign_device(cxt, 0);
out:
	fdisk_unref_context(cxt);

	return exitcode;
}
