/*
 * daemon for configuring NVRAM
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 * <<Broadcom-WL-IPTag/Proprietary>>
 *
 * $Id: nvramd.c 391727 2013-03-19 05:53:54Z $
 */

#define _GNU_SOURCE	/* for struct ucred / SO_PEERCRED */

#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <signal.h>
#include <errno.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <sys/mman.h>
#include <semaphore.h>

#include <bcmnvram.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <bcmtimer.h>
#include <bcmstdlib_s.h>

#define NVRAM_FILE		"/tmp/NVRAM.db"

/*Macro Definitions*/
#define _MALLOC_(x)		calloc(x, sizeof(char))
#define _MFREE_(buf, size)	free(buf)

/*the following definition is from wldef.h*/
#define WL_MID_SIZE_MAX  32
#define WL_SSID_SIZE_MAX 48
#define WL_WEP_KEY_SIZE_MAX WL_MID_SIZE_MAX
#define WL_WPA_PSK_SIZE_MAX  72  // max 64 hex or 63 char
#define WL_UUID_SIZE_MAX  40

#define WL_DEFAULT_VALUE_SIZE_MAX  128
#define WL_DEFAULT_NAME_SIZE_MAX  20
#define WL_WDS_SIZE_MAX  80

/*Differennt Nvram variable has different value length. To keep the Hash table static and sequence,
when one nvrma variable is inserted into hash table, the location will not dynamic change.
This structure is used to keep nvram name and value length*/
/* When new nvram variable is defined and max length is more than WL_DEFAULT_VALUE_SIZE_MAX,
the name and max length should be added into var_len_tab*/

struct   nvram_var_len_table {
    char *name;
    unsigned int  max_len;
};

/*nvram variable vs max length table*/
struct nvram_var_len_table var_len_tab[] =
{
#ifdef NVRAM_PREFIX_PARSE
        {"ssid",     WL_SSID_SIZE_MAX+1},
        {"uuid",    WL_UUID_SIZE_MAX+1},
#else
        {"wsc_ssid",     WL_SSID_SIZE_MAX+1},
        {"wsc_uuid",    WL_UUID_SIZE_MAX+1},
        {"wps_ssid",     WL_SSID_SIZE_MAX+1},
        {"wps_uuid",    WL_UUID_SIZE_MAX+1},
#endif
        {"radius_key",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
        {"wpa_psk",    WL_WPA_PSK_SIZE_MAX+1},
        {"key1",          WL_MID_SIZE_MAX+1 },
        {"key2",          WL_MID_SIZE_MAX+1 },
        {"key3",          WL_MID_SIZE_MAX+1 },
        {"key4",          WL_MID_SIZE_MAX+1 },
        {"wds",            WL_WDS_SIZE_MAX },
#ifdef NVRAM_PREFIX_PARSE
        {"ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
#else
        {"lan_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
        {"lan1_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
        {"lan2_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
        {"lan3_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
        {"lan4_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
        {"br0_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
        {"br1_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
        {"br2_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
        {"br3_ifnames",  WL_DEFAULT_VALUE_SIZE_MAX * 3},
#endif
/*This nvram variavle is used for debug*/
        {"wldbg",            1024 },
};

#define VAR_LEN_COUNT (sizeof(var_len_tab) /sizeof(struct nvram_var_len_table))

#ifdef NVRAM_PREFIX_PARSE
/* defines the nvram prefix structure */
struct   prefix_table {
    char *name;
};

/* Defines nvram variable needing to filter out following prefix.
   Such as wl1.0_ssid, will be filtered to be ssid.

   This is a simple Pattern/Syntax mapping case.
   More complicate mapping could be implemented if necessary
 */
struct prefix_table prefix_tab[] =
{
	{"wl"},
	{"br"},
	{"lan"},
	{"eth"},
	{"usb"},
	{"wsc"},
	{"wps"},
};

#define PREFIX_CNT (sizeof(prefix_tab) /sizeof(struct prefix_table))
#endif

#define  NVRAMD_SOCK_PATH           "/tmp/nvramd.sock"  /* unix domain socket path      */

#define NSECS_PER_MSEC	1000*1000

typedef struct nvram_info {
	int nvram_max_size;      /* Max size of envram space available              */
	struct nvram_header *nvh; /* points to the nvram header in envram	     */
} nvram_info_t;

typedef struct cons_dev {
	char *devname;
	int  cns_fd;
} cons_dev_t;

typedef struct nvramd_info {
	nvram_info_t nvinfo;		/* envram info at server side				*/
	int listen_fd;			/* server listens on this fd				*/
	int fdmax;
	fd_set rfds;
	cons_dev_t cons;
	char *buf;
	char *resp_buf;
} nvramd_info_t;

nvramd_info_t nvramd_info = {
	nvinfo: {
		nvram_max_size: MAX_NVRAM_SPACE,
		nvh: NULL,
	},
	listen_fd: -1,
};

/* internal structure */
static struct nvram_header nv_header = { 0x48534C46, 0x14, 0x52565344, 0, 0xffffffff };
static struct nvram_tuple * nvram_hash[512] = { NULL };
static sem_t mutex;

/*
 * Peer credentials (uid) of each connected client, indexed by fd. Populated
 * via SO_PEERCRED at accept() time and checked before mutating commands
 * (set/unset/commit) are allowed to run.
 */
static uid_t nvramd_peer_uid[FD_SETSIZE];
static char commitfile[256];
static char backupfile[256];

/* Debug-related definition */
#define DBG_NVRAM_SET		0x00000001
#define DBG_NVRAM_GET		0x00000002
#define DBG_NVRAM_GETALL	0x00000004
#define DBG_NVRAM_UNSET		0x00000008
#define DBG_NVRAM_COMMIT	0x00000010
#define DBG_NVRAM_UPDATE	0x00000020
#define DBG_NVRAM_INFO		0x00000040
#define DBG_NVRAM_ERROR		0x00000080

#ifdef BCMDBG

static int debug_nvram_level = DBG_NVRAM_SET| DBG_NVRAM_GET| DBG_NVRAM_INFO | DBG_NVRAM_ERROR;

#define DBG_SET(fmt, arg...) \
        do { if (debug_nvram_level & DBG_NVRAM_SET) \
                printf("%s@%d: "fmt , __FUNCTION__ , __LINE__, ##arg); } while(0)

#define DBG_GET(fmt, arg...) \
        do { if (debug_nvram_level & DBG_NVRAM_GET) \
                printf("%s@%d: "fmt , __FUNCTION__ , __LINE__,##arg); } while(0)

#define DBG_GETALL(fmt, arg...) \
        do { if (debug_nvram_level & DBG_NVRAM_GETALL) \
                printf("%s@%d: "fmt , __FUNCTION__ , __LINE__,##arg); } while(0)

#define DBG_UNSET(fmt, arg...) \
        do { if (debug_nvram_level & DBG_NVRAM_UNSET) \
                printf("%s@%d: "fmt , __FUNCTION__ , __LINE__,##arg); } while(0)

#define DBG_SET_BITFLAG(fmt, arg...) \
	do { if (debug_nvram_level & DBG_NVRAM_SET) \
		printf("%s@%d: "fmt , __FUNCTION__ , __LINE__, ##arg); } while(0)

#define DBG_GET_BITFLAG(fmt, arg...) \
	do { if (debug_nvram_level & DBG_NVRAM_GET) \
		printf("%s@%d: "fmt , __FUNCTION__ , __LINE__,##arg); } while(0)

#define DBG_COMMIT(fmt, arg...) \
        do { if (debug_nvram_level & DBG_NVRAM_COMMIT) \
                printf("%s@%d: "fmt , __FUNCTION__ , __LINE__,##arg); } while(0)

#define DBG_UPDATE(fmt, arg...) \
        do { if (debug_nvram_level & DBG_NVRAM_UPDATE) \
                printf("%s@%d: "fmt , __FUNCTION__ , __LINE__, ##arg); } while(0)

#define DBG_INFO(fmt, arg...) \
        do { if (debug_nvram_level & DBG_NVRAM_INFO) \
                printf("%s@%d: "fmt , __FUNCTION__ , __LINE__, ##arg); } while(0)

#define DBG_ERROR(fmt, arg...) \
        do { if (debug_nvram_level & DBG_NVRAM_ERROR) \
                printf("%s@%d: "fmt , __FUNCTION__ , __LINE__, ##arg); } while(0)
#else
#define DBG_SET(fmt, arg...)
#define DBG_GET(fmt, arg...)
#define DBG_GETALL(fmt, arg...)
#define DBG_UNSET(fmt, arg...)
#define DBG_SET_BITFLAG(fmt, arg...)
#define DBG_GET_BITFLAG(fmt, arg...)
#define DBG_COMMIT(fmt, arg...)
#define DBG_UPDATE(fmt, arg...)
#define DBG_INFO(fmt, arg...)
#define DBG_ERROR(fmt, arg...)
#endif

static void usage(void)
{
	printf(" \nnvramd for accesing the nvram data\n"
		"Options:				       \n"
		"	-f				-run this server in forground\n"
		"	-v				-console output\n"
		"	-i ifile			-take initial text file\n"
		"	-o ofile			-the target nvram repository\n"
		"	-c commitfile			-the committed text file\n"
		"	-b backupfile			-the backup text file before committing\n"
		"	-h				-usage\n"
		"\n"
		"usage: nvramd [-f] [-v] [-h] [-i ifile] [-o ofile]\n");
	exit(0);
}

/* nvram file memory mapping */
static void * _nvram_file_mmap(char *fname, int size)
{
	int fd;
	void *va = NULL;

	if((fd = open(fname, O_CREAT|O_SYNC|O_RDWR, 0600)) < 0) {
		DBG_ERROR(" nvram: file %s open error\n", NVRAM_FILE);
		return 0;
	}
	/*
	 * This file holds sensitive nvram values (e.g. wpa_psk, radius_key)
	 * in plaintext. Explicitly re-assert owner-only permissions here so
	 * an existing file created by an older build (or a permissive
	 * process umask) can't leave it world-readable. Fail closed: a file
	 * we can't confirm is owner-only should not be used.
	 */
	if (fchmod(fd, 0600) != 0) {
		DBG_ERROR(" nvram: fail to set permissions on %s: %d/%s\n",
			fname, errno, strerror(errno));
		close(fd);
		return 0;
	}
	ftruncate(fd, size);

	va = mmap(0, size, PROT_READ|PROT_WRITE, MAP_SHARED|MAP_LOCKED, fd, 0);
	if(va == ((caddr_t) - 1)) {
		DBG_ERROR(" nvram: mmap errorr\n");
		return 0;
	}
	DBG_INFO("va addr=0x%x %d bytes\n",(uint32)va, ((struct nvram_header*)va)->len);
	close(fd);

	return va;
}

/* Release nvrma file memory mapping */
static int _nvram_file_update(void *va, int size)
{
	int fd;

	if((fd = open(NVRAM_FILE, O_SYNC|O_RDWR, 0600)) < 0) {
		DBG_ERROR("file %s open error\n", NVRAM_FILE);
		return -1;
	}
	/*flush*/
	DBG_INFO("close file with %d bytes\n",((struct nvram_header*)va)->len);
	ftruncate(fd,((struct nvram_header*)va)->len);
	msync((caddr_t)va, ((struct nvram_header*)va)->len, MS_SYNC);
	munmap((caddr_t)va, size);
	close(fd);
	return 0;
}

/* Check nvram variable and return itsmax  value length */
static unsigned int check_var(char *name)
{
	int idx =0;
	char short_name[64];
#ifdef NVRAM_PREFIX_PARSE
	int cnt = 0;
#endif

	//DBG_INFO("Check_var name=[%s]\n", name );
	memset(short_name, 0, sizeof(short_name));
	if (strlen(name) >= sizeof(short_name)) {
		DBG_ERROR(" nvram: check_var name too long\n");
		return WL_DEFAULT_VALUE_SIZE_MAX;
	}

#ifdef NVRAM_PREFIX_PARSE
	/* Remove the Prefix defined in prefix_tab[]. such as, from wl0_ssid to ssid */
	//DBG_INFO ( "prefix_tab cnt=%d", PREFIX_CNT );

	strcpy(short_name, name );
	for (cnt=0; cnt<PREFIX_CNT; cnt++) {
		if (!strncmp(name, prefix_tab[cnt].name, strlen(prefix_tab[cnt].name))) {
			/* Skip the chars between prefix_tab[cnt] and "_" */
			for (idx=strlen(prefix_tab[cnt].name); name[idx] !='\0' && name[idx]!='_'; idx++)
				;
			if (name[idx] == '_')
			        strcpy(short_name, name+idx+1);
		}
	}
	//DBG_INFO("name=[%s] short_name=[%s]\n", name, short_name );
#else
	if ( !strncmp(name, "wl_", 3) ) {
		strcpy(short_name, name+3);
		DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
	}
	else if ( !strncmp(name, "wl0_", 4) ) {
		strcpy( short_name, name+4 );
		DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
	}
	else if ( !strncmp(name, "wl1_", 4) ) {
		strcpy( short_name, name+4 );
		DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
	}
	else if ( !strncmp(name, "wl0.1_", 6) ) {
		strcpy(short_name, name+6);
		DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
	}
	else if ( !strncmp(name, "wl0.2_", 6) ) {
		strcpy(short_name, name+6);
		DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
	}
	else if ( !strncmp(name, "wl0.3_", 6) ) {
		strcpy(short_name, name+6);
		DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
	}
	else if ( !strncmp(name, "wl1.1_", 6) ) {
		strcpy(short_name, name+6);
		DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
	}
	else if ( !strncmp(name, "wl1.2_", 6) ) {
		strcpy(short_name, name+6);
		DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
	}
	else if ( !strncmp(name, "wl1.3_", 6) ) {
		strcpy(short_name, name+6);
		DBG_INFO ( "name=[%s] short_name=[%s]\n", name, short_name );
	}
	else {
		strcpy(short_name, name );
	}
#endif

	for ( idx=0; idx < VAR_LEN_COUNT && var_len_tab[idx].name[0] !='\0'; idx++ ) {
		if ( !strcmp( var_len_tab[idx].name, short_name) ) {
			//DBG_INFO("[%s] Max Len [%d]\n", name, var_len_tab[idx].max_len );
			return var_len_tab[idx].max_len;
		}
	}
	//DBG_INFO("[%s] Default Max Len [%d]\n", name, WL_DEFAULT_VALUE_SIZE_MAX );
	return WL_DEFAULT_VALUE_SIZE_MAX;
}

/* hash Function */
static INLINE uint hash(const char *s)
{
	uint hash = 0;

	while (*s) {
		hash = 31 * hash + *s++;
	}
	return hash;
}

/* Tuple allocation */
static struct nvram_tuple * _nvram_alloc(struct nvram_tuple *t, const char *name, const char *value)
{
	int len;

	len = check_var( (char *)name );

	if (!(t = _MALLOC_(sizeof(struct nvram_tuple) + strlen(name) + 1 + len + 1))) {
		DBG_ERROR ( "malloc failed\n");
		return NULL;
	}
	memset( &t[1], 0, strlen(name)+1+len+1 );
	/* Copy name and value to tuple */
	t->name = (char *) &t[1];
	strcpy(t->name, name);
	t->value = t->name + strlen(name) + 1;

	/* Here: Check value size not larger than sizeof(value) */
	if ( value && strlen(value) > len ) {
		DBG_INFO("%s is too large than allocated size[%d]\n", value, len );
		strncpy(t->value, value, len);
	}
	else
		strcpy(t->value, value?:"");

	return t;
}

/* Tuple free */
static void _nvram_free(struct nvram_tuple *t)
{
	if (t) {
		_MFREE_(t, sizeof(struct nvram_tuple) + strlen(t->name) + 1 + check_var( (char *)name ) + 1);
	}
}

static int _nvram_read(void *buf)
{
        uint32 *src, *dst;
        uint i;
	int ret=0;

        if (!nv_header.magic)
                return -19; /* -ENODEV */

        src = (uint32 *) &nv_header;
        dst = (uint32 *) buf;

	if (((struct nvram_header *)dst)->magic == NVRAM_MAGIC &&
		((struct nvram_header *)dst)->len != sizeof(struct nvram_header)) {
		/* nvram exists */
		DBG_INFO("nvram exist, len=%d\n", ((struct nvram_header *)dst)->len);
		nv_header.len = ((struct nvram_header *)dst)->len;
	} else {
		/* nvram is empty */
		DBG_INFO("nvram empty\n");
		nv_header.len = sizeof(struct nvram_header);
	        for (i = 0; i < sizeof(struct nvram_header); i += 4)
			*dst++ = *src++;
		ret = 0;
	}

        return ret;
}

/* Get the value of an NVRAM variable from harsh table */
char *
nvramd_get(const char *name)
{
	uint i;
	struct nvram_tuple *t;
	char *value= NULL;

	if (!name)
		return NULL;

	/* Hash the name */
	i = hash(name) % ARRAYSIZE(nvram_hash);
	/* Find the associated tuple in the hash table */
	for (t = nvram_hash[i]; t && strcmp(t->name, name); t = t->next) {
		;
	}

	value = t ? t->value : NULL;

	return value;
}

/* Get all NVRAM variables from hash table */
int nvramd_getall(char *buf, int count)
{
	uint i;
	struct nvram_tuple *t;
	int len = 0;

	bzero(buf, count);
	/* Write name=value\0 ... \0\0 */
	for (i = 0; i < ARRAYSIZE(nvram_hash); i++) {
		for (t = nvram_hash[i]; t; t = t->next) {
			if ((count - len) > (strlen(t->name) + 1 + strlen(t->value) + 1))
				len += sprintf(buf + len, "%s=%s", t->name, t->value) + 1;
			else
				break;
		}
	}

	return len;
}

static int nvramd_commit()
{
	char *ptr, *end;
	int i, sret;
	struct nvram_tuple *t;
	struct nvram_header *header = nvramd_info.nvinfo.nvh;
	FILE *ptFile = NULL;
	char tempfile[256];

	if (commitfile[0]) {
		snprintf(tempfile, sizeof(tempfile) - 1, "%s.tmp", commitfile);
		ptFile = fopen(tempfile, "w");
	}

	/* Regenerate header */
	header->magic = NVRAM_MAGIC;

	/* Clear data area */
	ptr = (char *) header + sizeof(struct nvram_header);
	bzero(ptr, nvramd_info.nvinfo.nvram_max_size - sizeof(struct nvram_header));

	/* Leave space for a double NUL at the end */
	end = (char *) header + nvramd_info.nvinfo.nvram_max_size - 2;

	sret = sem_trywait(&mutex);
	if (sret != 0) {
		DBG_ERROR("commit sem_trywait: failed!\n");
		if (ptFile)
			fclose(ptFile);
		return -1;
	}
	/* Write out all tuples */
	for (i = 0; i < ARRAYSIZE(nvram_hash); i++) {
		for (t = nvram_hash[i]; t; t = t->next) {
			if ((ptr + strlen(t->name) + 1 + strlen(t->value) + 1) > end)
				break;
			ptr += sprintf(ptr, "%s=%s", t->name, t->value) + 1;
			if (ptFile)
				fprintf(ptFile, "%s=%s\n", t->name, t->value);
			DBG_COMMIT("nvramd_commit writing %s=%s\n", t->name, t->value);
		}
	}

	/* End with a double NUL */
	ptr += 2;

	/* Set new length */
	header->len = ROUNDUP(ptr - (char *) header, 4);
	sem_post(&mutex);

	if (ptFile) {
		fclose(ptFile);

		/* Backup the file */
		if (backupfile[0]) {
			if (rename(commitfile, backupfile) < 0)
				DBG_COMMIT("Rename %s to %s failed %d/%s!\n", commitfile, backupfile, errno, strerror(errno));
		}

		if (rename(tempfile, commitfile) < 0)
			DBG_COMMIT("Rename %s to %s failed %d/%s!\n", tempfile, commitfile, errno, strerror(errno));
	}

	DBG_COMMIT("header->len=%d\n", header->len);
	return 0;
}

/* nvram variable set */
static int
nvramd_set(char *name, char *value)
{
	uint i, sret;
	int len;
	struct nvram_tuple *t, *u, *curr/*, *prev = NULL*/;

	sret = sem_trywait(&mutex);
	if (sret != 0) {
		DBG_ERROR("set %s to %s: sem_trywait: failed!\n", name, value);
		return -1;
	}
	/* Hash the name */
	i = hash(name) % ARRAYSIZE(nvram_hash);
	for (curr = nvram_hash[i]; curr && strcmp(curr->name, name);
		/*prev = curr,*/ curr = curr->next) {
	}
	if ( curr != NULL ) { /* found the tuple */
		DBG_SET("<== _nvramd_set Found [%s]\n", name );
		len = check_var( (char *)name );  /* return the max value size */

		/* Here: Check value size not larger than sizeof(value) */
		if ( value && strlen(value) > len ) {
			DBG_INFO("%s is too large than allocated size[%d]\n", value, len );
			strncpy(curr->value, value, len);
		}
		else
			strcpy(curr->value, value?:"" );
	}
	else { /* this is a new tuple */
		if (!(u = _nvram_alloc(t, name, value))) {
			DBG_ERROR("no memory\n");
			sem_post(&mutex);
			return -12; /* -ENOMEM */
		}
		//DBG_SET("after _nvram_alloc u=%x\n", (uint32)u);

		/* add new tuple to the hash table */
		u->next = nvram_hash[i];
		nvram_hash[i] = u;
	}
	sem_post(&mutex);

	return 0;
}

/* nvram variable unset */
static int
nvramd_unset(char *name)
{
	uint i, sret;
	struct nvram_tuple *curr, *prev = NULL;
	sret = sem_trywait(&mutex);
	if (sret != 0) {
		DBG_ERROR("unset sem_trywait: failed!\n");
		return -1;
	}
	/* Hash the name */
	i = hash(name) % ARRAYSIZE(nvram_hash);
	for (curr = nvram_hash[i]; curr && strcmp(curr->name, name);
		prev = curr, curr = curr->next) {
	}

	if ( curr != NULL ) { /* found the tuple */
		DBG_SET("<== _nvramd_unset Found [%s]\n", name );

		/* free the unset entity */
		if (prev == NULL) {
			nvram_hash[i] = curr->next;
		} else {
			prev->next = curr->next;
		}
		_nvram_free(curr);
	}
	sem_post(&mutex);

	return 0;
}

/* (Re)initialize the hash table */
static int nvram_rehash(struct nvram_header *header)
{
	char *name, *value, *end, *eq;

	/* Parse and set "name=value\0 ... \0\0" */
	name = (char *) &header[1];
	end = (char *) header + nvramd_info.nvinfo.nvram_max_size - 2;
	end[0] = end[1] = '\0';
	for (; *name; name = value + strlen(value) + 1) {
		if (!(eq = strchr(name, '=')))
			break;
		*eq = '\0';
		value = eq + 1;
		nvramd_set(name, value);
		*eq = '=';
	}
	return 0;
}

static int
nvramd_load_file(char *ifile, char *ofile)
{
	nvram_info_t *nv_info = &nvramd_info.nvinfo;
	struct nvram_header **envh = &nv_info->nvh;
	int ret;

	if (!(*envh = (struct nvram_header *) _nvram_file_mmap(ofile,
		nvramd_info.nvinfo.nvram_max_size))) {
		DBG_ERROR("find_envram: out of memory\n");
		return -12; /* -ENOMEM */
	}

	if (*ifile) {
		FILE *ptFile;

		if ((ptFile = fopen(ifile, "r")) == NULL)
			printf(" nvram: input text file %s open error %d/%s\n", ifile, errno, strerror(errno));
		else {
			char *pcEnd, *pcValue, readbuf[128];

			while (fgets(readbuf, sizeof(readbuf), ptFile) != NULL) {
				if (readbuf[0] == '#')
					continue;
				pcValue = strchr(readbuf, '=');
				if (pcValue == NULL)
					continue;
				pcEnd = strpbrk(readbuf, "\n\r");
				if (pcEnd)
					*pcEnd = '\0'; /* Remove '\n' or '\r' */
				*pcValue++ = '\0';
				nvramd_set(readbuf, pcValue);
			}
			fclose(ptFile);
		}
	}

	if ((ret = _nvram_read(*envh)) == 0 &&
			((struct nvram_header *)*envh)->magic == NVRAM_MAGIC) {
		/* empty */
		nvram_rehash(*envh);
	}

	return ret;
}

/* free all tuples */
static void nvram_free(void)
{
	uint i, sret;
	struct nvram_tuple *t, *next;

	DBG_INFO("free hashtable\n");
	sret = sem_trywait(&mutex);
	if (sret != 0) {
		DBG_ERROR("free sem_trywait: failed!\n");
		return;
	}
	/* free hash table */
	for (i = 0; i < ARRAYSIZE(nvram_hash); i++) {
		for (t = nvram_hash[i]; t; t = next) {
			next = t->next;
			_nvram_free(t);
		}
		nvram_hash[i] = NULL;
	}
	sem_post(&mutex);
}

/*
 * set nvramd running state in shared memory object
 */
static int nvramd_started(int state)
{
	int shm_fd;
	void *attach;
	int value;

	mkdir("/dev/shm", 0777);
	if ((shm_fd = shm_open("nvram", O_CREAT|O_RDWR, 0644)) < 0) {
		DBG_ERROR("nvramd: shm file open error %d/%s\n", errno, strerror(errno));
		return -1;
	}
	ftruncate(shm_fd, sizeof(int));
	attach = mmap(NULL, sizeof(int), PROT_READ|PROT_WRITE, MAP_SHARED|MAP_LOCKED, shm_fd, (off_t)0);
	*((int *)attach) = state;
	if (munmap(attach, sizeof(int)))
		DBG_ERROR("munmap()\n");
	close(shm_fd);
	return value;
}

static void nvramd_sigterm_handler(int signum)
{
	int i;

	DBG_INFO("free resource\n");
	for(i = nvramd_info.listen_fd; i <= nvramd_info.fdmax; i++) {
		if(FD_ISSET(i, &nvramd_info.rfds)) {
			DBG_INFO("close fd %d\n", i);
			close(i);
		}
	}
	FD_ZERO(&nvramd_info.rfds);
	nvramd_info.listen_fd = -1;
	if (nvramd_info.buf) {
		_MFREE_(nvramd_info.buf, nvramd_info.nvinfo.nvram_max_size);
		nvramd_info.buf = NULL;
	}
	if (nvramd_info.resp_buf) {
		_MFREE_(nvramd_info.resp_buf, nvramd_info.nvinfo.nvram_max_size);
		nvramd_info.resp_buf = NULL;
	}
	nvram_free();
	if (nvramd_info.nvinfo.nvh) {
		if (!_nvram_file_update(nvramd_info.nvinfo.nvh, nvramd_info.nvinfo.nvram_max_size))
			nvramd_info.nvinfo.nvh = NULL;
	}
	nvramd_started(0);
	exit (0);
}

/* Run in background */
static void
daemonize(unsigned int console_log)
{
	int i;

	i = fork();
	if (i<0) {  /* fork error */
		DBG_ERROR("Fork failed: %d/%s\n", errno, strerror(errno));
		exit(1);
	}
	if (i > 0)
		exit(0); /* parent exits */
	/* child (daemon) continues */
	setsid(); /* obtain a new process group */
	if (!console_log) {
		for (i = getdtablesize(); i >= 0; --i)
			close(i);  /* close all descriptors */
		nvramd_info.cons.devname = "/dev/null";
		nvramd_info.cons.cns_fd = open(nvramd_info.cons.devname, O_RDWR);
		dup(nvramd_info.cons.cns_fd);
		dup(nvramd_info.cons.cns_fd); /* handle standart I/O */
	}

	umask(027); /* set newly created file permissions */
	signal(SIGCHLD, SIG_IGN); /* ignore child */
	signal(SIGTSTP, SIG_IGN); /* ignore tty signals */
	signal(SIGTTOU, SIG_IGN);
	signal(SIGTTIN, SIG_IGN);
}

/*
 * Initialize the unix domain socket for clients to connect.
 *
 * A unix domain socket (rather than a TCP loopback socket) is required so
 * that SO_PEERCRED can be used to authenticate callers before mutating
 * commands (set/unset/commit) are allowed to run - see
 * nvramd_proc_client_req().  TCP loopback sockets have no equivalent way to
 * identify which local process is on the other end of a connection.
 */
static int
nvramd_sock_init(void)
{
	struct sockaddr_un serveraddr;

	nvramd_info.listen_fd = socket(AF_UNIX, SOCK_STREAM, 0);
	if (nvramd_info.listen_fd < 0) {
		DBG_ERROR("Socket open failed: %d/%s\n", errno, strerror(errno));
		return -1;
	}

	/* Remove a stale socket file left behind by a previous instance. */
	unlink(NVRAMD_SOCK_PATH);

	if (memset_s(&serveraddr, sizeof(serveraddr), 0, sizeof(serveraddr)) != 0) {
		DBG_ERROR("memset_s failed on serveraddr\n");
		return -1;
	}
	serveraddr.sun_family = AF_UNIX;
	strlcpy(serveraddr.sun_path, NVRAMD_SOCK_PATH, sizeof(serveraddr.sun_path));
	{
		/*
		 * Any local process may connect (matching prior behavior);
		 * mutating commands are gated separately via SO_PEERCRED, not
		 * socket perms. Set permissions via umask around bind() itself,
		 * rather than chmod()'ing the path afterward -- /tmp is
		 * world-writable, so a chmod()-after-bind() has a TOCTOU window
		 * where the path could be swapped for a symlink to an arbitrary
		 * file before chmod() runs.
		 */
		mode_t old_umask = umask(0111);
		int bind_ret = bind(nvramd_info.listen_fd, (struct sockaddr *)&serveraddr,
			sizeof(serveraddr));

		umask(old_umask);
		if (bind_ret < 0) {
			DBG_ERROR("Socket bind failed: %d/%s\n", errno, strerror(errno));
			return -1;
		}
	}

	if (listen(nvramd_info.listen_fd, 5) < 0) {
		DBG_ERROR("Socket listen failed: %d/%s\n", errno, strerror(errno));
		return -1;
	}
	return 0;
}

/*
 * Bounded equivalent of !strcmp(cmd, name): checks the length first so a
 * longer string that merely starts with "name" (e.g. "unsetx") can't match
 * as a false positive, then compares only "len" bytes rather than reading
 * cmd until a NUL with no upper bound.
 */
static int
cmd_is(const char *cmd, const char *name)
{
	size_t len = strlen(name);

	return (!strncmp(cmd, name, len) && cmd[len] == '\0');
}

/*
 * Receivs and processes the commands from client
 * o Wait for connection from client
 * o Process the command and respond back to client
 */
static int
nvramd_proc_client_req()
{
	struct sockaddr_un clientaddr;
	int addrlen;
	fd_set read_fds;
	int listener;
	int newfd;
	int i;
	char *buf;
	char *resp_buf;
	int resp_size = 0, rcount = 0;
	char *c, *data, *resp_msg;
	int noresp = 0;
	int left;
	static int nvramd_rx_last_fd = -1;
	int offset;
	int authorized;

	FD_ZERO(&nvramd_info.rfds);
	FD_ZERO(&read_fds);
	listener = nvramd_info.listen_fd;
	FD_SET(listener, &nvramd_info.rfds);
	nvramd_info.fdmax = listener;

	if (!(buf = (char *)_MALLOC_(nvramd_info.nvinfo.nvram_max_size))) {
		DBG_ERROR("Failed malloc: %d/%s\n", errno, strerror(errno));
		return -1;
	}
	/*
	 * A separate buffer for outgoing responses, distinct from buf (which
	 * doubles as the receive/command-parsing buffer): buf can hold more
	 * than one pipelined command per recv(), and writing a response
	 * into buf would clobber a not-yet-parsed command still sitting
	 * later in it.
	 */
	if (!(resp_buf = (char *)_MALLOC_(nvramd_info.nvinfo.nvram_max_size))) {
		DBG_ERROR("Failed malloc: %d/%s\n", errno, strerror(errno));
		_MFREE_(buf, nvramd_info.nvinfo.nvram_max_size);
		return -1;
	}

	nvramd_info.buf = buf;
	nvramd_info.resp_buf = resp_buf;
	nvramd_started(1);

	offset = 0;
	while (1) {
		read_fds = nvramd_info.rfds;
		if(select(nvramd_info.fdmax+1, &read_fds, NULL, NULL, NULL) == -1) {
			if (errno == EINTR) {
				DBG_INFO("ignoring select errno=%d\n", errno);
				continue;
			}
			DBG_ERROR("select() error errno=%d %s!\n", errno, strerror(errno));
			break;
		}

		/* run through the existing connections looking for data to be read */
		for(i = 0; i <= nvramd_info.fdmax; i++) {
			if(FD_ISSET(i, &read_fds)) {
				/* we got one... */
				if(i == listener) {
					 /* handle new connections */
					addrlen = sizeof(clientaddr);
					if((newfd = accept(listener, (struct sockaddr *)&clientaddr, (socklen_t *)&addrlen)) == -1) {
						DBG_ERROR("accept() error!\n");
					} else if (newfd >= FD_SETSIZE) {
						/*
						 * FD_SET()/nvramd_peer_uid[] are both bounded to
						 * FD_SETSIZE; a raised RLIMIT_NOFILE can hand
						 * accept() a larger fd than that, so reject rather
						 * than write out of bounds.
						 */
						DBG_ERROR("socket %d exceeds FD_SETSIZE %d, closing\n",
							newfd, FD_SETSIZE);
						close(newfd);
					} else {
						struct ucred cred;
						socklen_t credlen = sizeof(cred);

						/*
						 * Authenticate the caller via SO_PEERCRED so
						 * mutating commands (set/unset/commit) can later
						 * be restricted to root/same-uid callers. Reject
						 * the connection outright if credentials can't
						 * be obtained.
						 */
						if (getsockopt(newfd, SOL_SOCKET, SO_PEERCRED,
							&cred, &credlen) < 0) {
							DBG_ERROR("SO_PEERCRED failed on socket %d: %d/%s\n",
								newfd, errno, strerror(errno));
							close(newfd);
							break;
						}
						nvramd_peer_uid[newfd] = cred.uid;

						FD_SET(newfd, &nvramd_info.rfds); /* add to nvramd_info.rfds set */
						if(newfd > nvramd_info.fdmax) {
							/* keep track of the maximum */
							nvramd_info.fdmax = newfd;
						}
						DBG_INFO("New connection from uid=%u pid=%d on socket %d\n",
							cred.uid, cred.pid, newfd);
					}
					break;
				} else {
					/* handle data from a client */
					/* Security Fix: Per-FD offset management to prevent race
					 * conditions. Reset offset when switching between different
					 * file descriptors to ensure each client connection has its
					 * own command reassembly state. This prevents cross-client
					 * command could be completed by data from another client.
					 */
					if (i != nvramd_rx_last_fd) {
						offset = 0;
						nvramd_rx_last_fd = i;
					}
					if((rcount = recv(i, &buf[offset], nvramd_info.nvinfo.nvram_max_size-offset, 0)) <= 0) {
						/* got error or connection closed by client */
						if(rcount == 0)
							/* connection closed */
							DBG_INFO("socket %d hung up\n", i);
						else
							DBG_ERROR("recv() error!\n");
						/* close it... */
						/* Clean up per-FD state when connection closes
						 * Reset the global offset tracking when the
						 * currently tracked FD closes to prevent stale
						 * state from affecting future connections. This
						 * ensures that command reassembly state is properly
						 * isolated per connection.
						 */
						if (i == nvramd_rx_last_fd) {
							nvramd_rx_last_fd = -1;
							offset = 0;
						}
						close(i);
						/* remove from nvramd_info.rfds set */
						FD_CLR(i, &nvramd_info.rfds);
					} else {
						/* Prevent buffer overflow by limiting
						 * the maximum size of the received data to the
						 * maximum size of the buffer.
						 */
						if (rcount >= nvramd_info.nvinfo.nvram_max_size) {
							rcount = nvramd_info.nvinfo.nvram_max_size - 1;
						}
						buf[rcount] = '\0';
						if (offset) {
							rcount += offset;
							offset = 0;
						}
						while (rcount > offset) {
							noresp = 0;
							left = strlen(&buf[offset]);
							if (offset+left+1>rcount) {
								noresp = 1;
								memcpy(&buf[0], &buf[offset], left);
								offset = left;
								buf[offset] = '\0';
								break;
							}
							/* Check if we have command and data in the expected order */
							if ((c = strchr(&buf[offset], ':'))) {
								*c++ = '\0';
								data = c;

								/*
								 * Mutating commands are restricted to
								 * callers running as root or as the same
								 * uid as nvramd itself; SO_PEERCRED
								 * credentials were captured at accept()
								 * time.
								 */
								authorized = (nvramd_peer_uid[i] == 0 ||
									nvramd_peer_uid[i] == getuid());

								if (cmd_is(&buf[offset], "unset")) {
									if (!authorized) {
										DBG_ERROR("unset denied for uid=%u\n", nvramd_peer_uid[i]);
										noresp = 1;
									} else {
										nvramd_unset(c);
										noresp = 1;
									}
								} else if (cmd_is(&buf[offset], "set")) {
									if (!authorized) {
										DBG_ERROR("set denied for uid=%u\n", nvramd_peer_uid[i]);
										resp_size = snprintf(resp_buf, nvramd_info.nvinfo.nvram_max_size,
											"permission denied");
									} else {
										c = strsep(&data, "=");
										if (nvramd_set(c, data)) {
											resp_size = snprintf(resp_buf,
												nvramd_info.nvinfo.nvram_max_size, "set failed");
										} else {
											resp_size = 0;
										}
									}
								} else if (cmd_is(&buf[offset], "get")) {
									if ((resp_msg = nvramd_get(data))) {
										resp_size = snprintf(resp_buf, nvramd_info.nvinfo.nvram_max_size, "%s", resp_msg);
									} else /* not found */
										resp_size = -1;
								} else if (cmd_is(&buf[offset], "show")) {
									if ((resp_size = nvramd_getall(resp_buf, nvramd_info.nvinfo.nvram_max_size))) {
									} else /* Error */
										resp_size = -1;
								} else if (cmd_is(&buf[offset], "commit")) {
									if (!authorized) {
										DBG_ERROR("commit denied for uid=%u\n", nvramd_peer_uid[i]);
										resp_size = snprintf(resp_buf, nvramd_info.nvinfo.nvram_max_size,
											"permission denied");
									} else if (nvramd_commit() < 0) {
										resp_size = snprintf(resp_buf, nvramd_info.nvinfo.nvram_max_size,
											"Error on commit nvram");
									} else {
										resp_size = 0;
									}
								} else {
									resp_size = snprintf(resp_buf, nvramd_info.nvinfo.nvram_max_size, "Invalid nvram command");
								}
								offset += (left+1);
							} else {
								noresp = 1;
								memcpy(&buf[0], &buf[offset], left);
								offset = left;
								break;
							}
							if (!noresp) {
								if (resp_size < 0) {
									resp_size = sizeof(unsigned long) - 1;
									if (memset_s(resp_buf, nvramd_info.nvinfo.nvram_max_size,
											0, resp_size) != 0) {
										DBG_ERROR("memset_s failed on resp_buf\n");
									}
								} else if (resp_size >= nvramd_info.nvinfo.nvram_max_size) {
									resp_size = nvramd_info.nvinfo.nvram_max_size - 1;
								}
								resp_buf[resp_size++] = '\0';
								resp_msg = resp_buf;
								if (send(i, resp_msg, resp_size, 0) < 0)
									DBG_ERROR("Failed sending message: %d/%s\n", errno, strerror(errno));
							}
						}
						if (!noresp)
							offset = 0;
						else
							if (offset >= rcount)
								offset = 0;
					}
				}
			}
		}
	}
	return 0;
}

int main(int argc, char **argv)
{
	unsigned int background = 1;
	unsigned int console_log = 0;
	nvram_info_t *nv_info = &nvramd_info.nvinfo;
	sigset_t block_mask;
	struct sigaction sig_action;
	char ifile[256], ofile[256];

	ifile[0] = ofile[0] = commitfile[0] = backupfile[0] = '\0';
	while (*++argv) {
		if (!strcmp(*argv, "-v")) {
			console_log = 1;
		} else if (!strcmp(*argv, "-f")) {
			background = 0;
		} else if (!strcmp(*argv, "-h")) {
			usage();
		} else if (!strcmp(*argv, "-i")) {
			strncpy(ifile, *++argv, sizeof(ifile) - 1);
		} else if (!strcmp(*argv, "-o")) {
			strncpy(ofile, *++argv, sizeof(ofile) - 1);
		} else if (!strcmp(*argv, "-c")) {
			strncpy(commitfile, *++argv, sizeof(commitfile) - 1);
		} else if (!strcmp(*argv, "-b")) {
			strncpy(backupfile, *++argv, sizeof(backupfile) - 1);
		}
	}

	/* create, initialize semaphore */
	if (sem_init(&mutex, 1, 1) < 0)
	{
		DBG_ERROR("semaphore initilization\n");
		exit(0);
	}
	/* Establish the signal handler. */
	sigfillset(&block_mask);
	sig_action.sa_handler = nvramd_sigterm_handler;
	sig_action.sa_mask = block_mask;
	sig_action.sa_flags = 0;
	sigaction(SIGTERM, &sig_action, NULL);
	if (ofile[0] == '\0')
		strncpy(ofile, NVRAM_FILE, sizeof(ofile) - 1);
	/* Extract nvram data info from file */
	if (nvramd_load_file(ifile, ofile))
		return -1;

	printf("nvramd: listening on %s\n", NVRAMD_SOCK_PATH);
	printf("nvram size: 0x%x\n"
		"nvram magic: 0x%08x\n"
		"len: 0x%08x\n",
		nv_info->nvram_max_size,
		nv_info->nvh->magic,
		nv_info->nvh->len);

	/* Run in background by default */
	if (background)
		daemonize(console_log);

	/* Initialize the connection for clients to connect */
	if (nvramd_sock_init() < 0) return -1;

	/* Process commands from client and respond back */
	nvramd_proc_client_req();

	return 0;
}
