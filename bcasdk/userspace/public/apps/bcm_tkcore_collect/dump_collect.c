/***********************************************************************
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
 *    software.	 The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 ************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>

#include <linux/elf.h>
#include <lzo/lzo1x.h>

#define REGDUMP_BUF_SZ			(1024 * 1024)
#define REGDUMP_FORMAT_VERSION_SUPPORT	2
#define REGDUMP_ID_MAX_LEN		20
#define REGDUMP_APPEND_LIMIT		50
#define TKCORE_COREDUMP_LIMIT		4096
#define BLOCKSIZE			8192

/*
 * worst-case compressed buffer size is slightly larger than uncompressed buffer
 * size.
 *
 * this formula was taken from LZO release 2.10 in examples/simple.c
 */
#define LZO_WORST_BUFSZ(bufsz)		((bufsz) + ((bufsz) / 16) + 64 + 3)

#define logmsg(fmt, ...)	printf("%s:%s: "fmt, args.app, __func__, ##__VA_ARGS__)
#define logerr(fmt, ...)	printf("%s:ERROR:%s: "fmt, args.app, __func__, ##__VA_ARGS__)

enum {
	REGDUMP_TEXT,
	REGDUMP_BINARY,
	/* keep last */
	__REGDUMP_INVALID
};

static const char *dump_ext[] = {
	[REGDUMP_TEXT] = "txt",
	[REGDUMP_BINARY] = "bin",
};

static const char *dump_mode[] = {
	[REGDUMP_TEXT] = "w",
	[REGDUMP_BINARY] = "wb",
};

struct tkc_regdump {
	uint16_t version;
	uint32_t dump_bufsz;
	uint8_t *dump_buf;
	FILE *dump_fh;
	uint8_t dump_append_count;
};

static struct {
	const char *app;
	uint16_t signature;
	const char *mtd_dump_fname;
	const char *dump_folder;
} args;

const char *usage = "Usage:\n  %s [-t] -s <hash_sign> <dump_file>\n"
	"  %s -h\n\n"
	"-h            show this help\n"
	"-s hash_sign  random two-byte hex value for dumps\n"
	"-t            store dumps under /tmp/mtd instead of current directory\n"
	"dump_file     binary file containing tkcore dumps\n";

static int parse_args(int argc, char *argv[])
{
	bool parse_sign = false;
	int i;

	args.app = argv[0];

	/* process call: bcm_tkcore_collect -s abcd mtd_tkcore.bin */
	for (i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "-h")) {
			return -1;
		}
		if (parse_sign) {
			parse_sign = false;
			if (strlen(argv[i]) != 4 || strtoul(argv[i], NULL, 16) == ULONG_MAX) {
				logerr("hash sign %s is invalid\n", argv[i]);
				return -1;
			}
			args.signature = strtoul(argv[i], NULL, 16);
			continue;
		}
		if (!strcmp(argv[i], "-s")) {
			parse_sign = true;
			continue;
		}
		if (!strcmp(argv[i], "-t")) {
			args.dump_folder = "/tmp/mtd";
		}
		args.mtd_dump_fname = argv[i];
	}
	if (!args.signature) {
		logerr("no hash sign given\n");
		return -1;
	}
	if (args.mtd_dump_fname[0] == '\0') {
		logerr("mtd dump file not given\n");
		return -1;
	}
	logmsg("process %s - store dumps using 0x%04x in %s\n",
		args.mtd_dump_fname, args.signature, args.dump_folder);
	return 0;
}

static int process_regdump(FILE *fh, struct tkc_regdump *trd)
{
	union {
		struct {
			uint8_t inst;
			uint8_t type;
		};
		uint16_t marker;
	} hdr;
	char dump_name[80];
	char id[REGDUMP_ID_MAX_LEN + 1] = { 0 };
	uint8_t id_len;
	char more = 0;
	uint32_t lzo_len;
	lzo_uint dump_len;
	void *lzo_data;
	size_t sz;
	int err, ret = -1;

	sz = fread(&hdr, 1, 2, fh);
	if (sz != 2 || hdr.marker == 0xFFFF) {
		ret = 0;
		goto dump_close;
	}

	if (hdr.type >= __REGDUMP_INVALID) {
		goto dump_close;
	}
	if (trd->version > 1) {
		sz = fread(&more, 1, 1, fh);
		if (sz != 1)
			goto dump_close;
	}
	sz = fread(&id_len, 1, 1, fh);
	if (sz != 1 || !id_len || id_len > REGDUMP_ID_MAX_LEN) {
		goto dump_close;
	}
	sz = fread(id, 1, id_len, fh);
	if (sz != id_len) {
		goto dump_close;
	}
	sz = fread(&lzo_len, 4, 1, fh);
	if (sz != 1 || !lzo_len || lzo_len > LZO_WORST_BUFSZ(trd->dump_bufsz)) {
		goto dump_close;
	}

	lzo_data = calloc(1, lzo_len);
	if (!lzo_data) {
		goto dump_close;
	}
	sz = fread(lzo_data, 1, lzo_len, fh);
	if (sz != lzo_len || ferror(fh)) {
		free(lzo_data);
		goto dump_close;
	}

	dump_len = trd->dump_bufsz;
	err = lzo1x_decompress_safe(lzo_data, lzo_len, trd->dump_buf, &dump_len, NULL);
	free(lzo_data);
	if (err) {
		goto dump_close;
	}

	if (hdr.inst == 0xFF) {
		snprintf(dump_name, sizeof(dump_name), "%s/dump_%s_%04x.%s",
			args.dump_folder ? args.dump_folder : ".",
			id, args.signature, dump_ext[hdr.type]);
	} else {
		snprintf(dump_name, sizeof(dump_name), "%s/dump_%s_wl%d_%04x.%s",
			args.dump_folder ? args.dump_folder : ".",
			id, hdr.inst, args.signature, dump_ext[hdr.type]);
	}
	if (!trd->dump_fh) {
		logmsg("creating %s len %zu\n", dump_name, (size_t)dump_len);
		trd->dump_fh = fopen(dump_name, dump_mode[hdr.type]);
		if (!trd->dump_fh) {
			return -1;
		}
		trd->dump_append_count = 0;
	} else {
		if (++trd->dump_append_count > REGDUMP_APPEND_LIMIT) {
			goto dump_close;
		}
		logmsg("[%-2u] appending %s len %zu\n", trd->dump_append_count,
			dump_name, (size_t)dump_len);
	}
	fwrite(trd->dump_buf, 1, dump_len, trd->dump_fh);
	if (!more) {
		ret = 1;
		goto dump_close;
	}
	return 1;

dump_close:
	if (trd->dump_fh) {
		fclose(trd->dump_fh);
		trd->dump_fh = NULL;
	}
	return ret;
}

static int
extract_tinykcore(FILE *fh, uint32_t end_offset)
{
	char path[50];
	FILE *tkcore;
	char *block;
	size_t sz;

	/*
	 * when end_offset is smaller than limit this means
	 * the tinykcore is stored on MTD as "register dump" and
	 * we can bail out here without an error.
	 */
	if (end_offset < TKCORE_COREDUMP_LIMIT)
		return 0;

	snprintf(path, sizeof(path), "%s/dump_tkcore_%04x.bin",
		args.dump_folder ? args.dump_folder : ".", args.signature);
	tkcore = fopen(path, "wb");
	if (!tkcore)
		return -1;

	block = calloc(1, BLOCKSIZE);
	if (!block)
		end_offset = 0;

	while (end_offset) {
		sz = fread(block, 1, BLOCKSIZE, fh);
		fwrite(block, 1, sz, tkcore);
		if (end_offset < sz || sz == 0) {
			end_offset = 0;
		} else {
			end_offset -= sz;
		}
	}

	free(block);
	fclose(tkcore);
	return 0;
}

static int
check_mtd_tinykcore(void)
{
	struct {
		uint16_t version;
		union {
			struct _v1 {
				uint16_t compress;
			} v1;
			struct _v2 {
				uint8_t compress;
				uint8_t blocksize;
			} v2;
		};
		uint32_t start_offset;
	} regdump_offset;
	struct tkc_regdump trd = {
		.dump_bufsz = REGDUMP_BUF_SZ
	};
	FILE *fh;
	uint8_t elf_magic[SELFMAG];
	size_t sz;
	int ret = -1;

	fh = fopen(args.mtd_dump_fname, "rb");
	if (!fh) {
		logerr("unable to open mtd dump %s\n", args.mtd_dump_fname);
		return ret;
	}

	sz = fread(&regdump_offset, sizeof(regdump_offset), 1, fh);
	if (sz != 1) {
		goto close;
	}

	sz = fread(elf_magic, sizeof(elf_magic), 1, fh);
	if (sz == 1 && memcmp(elf_magic, ELFMAG, sizeof(elf_magic)) == 0) {
		logmsg("ELF magic found\n");

		/* from here on we want raw mtd if processing fails */
		ret = 1;

		if (fseek(fh, sizeof(regdump_offset), SEEK_SET) < 0) {
			goto close;
		}
		if (extract_tinykcore(fh, regdump_offset.start_offset) != 0) {
			goto close;
		}
	} else {
		logmsg("No ELF magic found\n");
		goto close;
	}

	logmsg("regdump offset info found: version=%u compression=%u start=%x\n",
		regdump_offset.version,
		regdump_offset.version == 1 ? regdump_offset.v1.compress : regdump_offset.v2.compress,
		regdump_offset.start_offset);

	if (regdump_offset.version > REGDUMP_FORMAT_VERSION_SUPPORT ||
		regdump_offset.start_offset == 0) {
		goto close;
	}

	/* proceed with register dump extraction */
	if (fseek(fh, regdump_offset.start_offset, SEEK_SET) < 0) {
		goto close;
	}

	trd.version = regdump_offset.version;
	if (trd.version > 1) {
		trd.dump_bufsz = 1 << (20 + regdump_offset.v2.blocksize);
	}
	trd.dump_buf = calloc(trd.dump_bufsz, 1);
	if (!trd.dump_buf) {
		logerr("allocation failure for dump buffer\n");
		goto close;
	}

	while (!feof(fh)) {
		ret = process_regdump(fh, &trd);
		if (ret <= 0)
			break;
	}
	free(trd.dump_buf);
	ret = ret ? 1 : 0;
close:
	fclose(fh);
	return ret;
}

int main(int argc, char *argv[])
{
	if (parse_args(argc, argv) < 0) {
		printf(usage, args.app, args.app);
		return -1;
	}

	return check_mtd_tinykcore();
}
