// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2026 Broadcom Limited
 * All Rights Reserved
 */

#ifndef __PHYMOD_CUSTOM_CONFIG_H__
#define __PHYMOD_CUSTOM_CONFIG_H__

#define PHYMOD_TSCE7_SUPPORT
#define PHYMOD_TSCBH_GEN2_SUPPORT

#define PHYMOD_CONFIG_DEFINE_SIZE_T				0
#define PHYMOD_CONFIG_EXTERNAL_INFO_TABLE_EN	0

#define PHYMOD_MALLOC				phymod_malloc
#define PHYMOD_FREE					phymod_free
#define PHYMOD_MEMSET				phymod_memset
#define PHYMOD_MEMCPY				phymod_memcpy
#define PHYMOD_USLEEP				phymod_usleep
#define PHYMOD_SLEEP				phymod_sleep
#define PHYMOD_STRCMP				phymod_strcmp
#define PHYMOD_STRNCMP				phymod_strncmp
#define PHYMOD_STRNCPY				phymod_strncpy
#define PHYMOD_STRLEN				phymod_strlen
#define PHYMOD_STRCPY				phymod_strcpy
#define PHYMOD_STRLCPY				phymod_strlcpy
#define PHYMOD_STRCAT				phymod_strcat
#define PHYMOD_STRNCAT				phymod_strncat
#define PHYMOD_STRTOUL				phymod_strtoul
#define PHYMOD_SPRINTF				phymod_sprintf
#define PHYMOD_SNPRINTF				phymod_snprintf
#define PHYMOD_SPL					phymod_spl
#define PHYMOD_SPLHI				phymod_splhi
#define PHYMOD_BIT_COUNT(val, cnt)	cnt = phymod_bit_count(val)

#define PHYMOD_DEBUG_ERROR(stuff)	do { } while(0)
#define PHYMOD_DEBUG_WARN(stuff)	do { } while(0)
#define PHYMOD_DEBUG_VERBOSE(stuff)	do { } while(0)
#define PHYMOD_DIAG_OUT(stuff)		do { } while(0)

void *phymod_malloc(size_t size, char *descr);
void phymod_free(void *ptr);
void *phymod_memset(void *dst_void, int val, size_t len);
void *phymod_memcpy(void *dst, const void *src, size_t n);
void phymod_usleep(uint32_t usecs);
void phymod_sleep(int secs);
int phymod_strcmp(const char *str1, const char *str2);
int phymod_strncmp(const char *s1, const char *s2, size_t n);
char *phymod_strncpy(char *dest, const char *src, size_t n);
size_t phymod_strlen(const char *s);
char *phymod_strcpy(char *dest, const char *src);
size_t phymod_strlcpy(char *dest, const char *src, size_t size);
char *phymod_strcat(char *dest, const char *src);
char *phymod_strncat(char *dest, const char *src, size_t n);
unsigned long phymod_strtoul(const char *cp, char **endp, unsigned int base);
int phymod_sprintf(char *buf, const char *fmt, ...);
int phymod_snprintf(char *buf, size_t size, const char *fmt, ...);
int phymod_spl(int level);
int phymod_splhi(void);
int phymod_bit_count(uint32_t value);

#endif /* __PHYMOD_CUSTOM_CONFIG_H__ */
