/*
 * Broadcom SDK
 * Copyright (c) 2026 Broadcom Limited
 * Broadcom Proprietary and Confidential. All rights reserved
 */

#ifndef __PHYMOD_CUSTOM_CONFIG_H__
#define __PHYMOD_CUSTOM_CONFIG_H__

#include "pm_drv_log.h"
#include "linux/version.h"
#include "linux/kernel.h"
#include "linux/string.h"
#undef current

#define PHYMOD_TSCBH_GEN2_SUPPORT
#define PHYMOD_TSCBH_SUPPORT
#define PHYMOD_BLACKHAWK_SUPPORT
#define PHYMOD_BLACKHAWK7_L8P2_SUPPORT

#define PHYMOD_TSCE7_SUPPORT
#define PHYMOD_TSCE16_SUPPORT
#define PHYMOD_MERLIN7_SUPPORT
#define PHYMOD_MERLIN16_SUPPORT

#define PHYMOD_DIAG

#define PHYMOD_DEBUG_ERROR(str)     PM_PRINT str
#define PHYMOD_DEBUG_VERBOSE(str)   PM_DEBUG str
#define PHYMOD_DEBUG_WARN(str)      PM_DEBUG str
#define PHYMOD_DIAG_OUT(str)        PM_PRINT str

#define PHYMOD_CONFIG_DEFINE_PRIx32 1
#define PHYMOD_CONFIG_DEFINE_PRIu32 1
#define PHYMOD_CONFIG_DEFINE_PRIu64 1
#define PHYMOD_CONFIG_DEFINE_SIZE_T 0
#define PHYMOD_CONFIG_EXTERNAL_INFO_TABLE_EN 0

#define sal_memcpy						memcpy
#define bcmos_sleep(t)					bcmos_usleep(1000*(t))
#define PHYMOD_USLEEP					bcmos_usleep 
#define PHYMOD_SLEEP(_t)				bcmos_sleep
#define PHYMOD_MEMSET					bcmos_memset
#define PHYMOD_MEMCPY					bcmos_memcpy
#define PHYMOD_STRCMP					strcmp
#define PHYMOD_SPRINTF					sprintf
#define PHYMOD_STRNCMP					strncmp
#define PHYMOD_STRNCPY					strncpy
#define PHYMOD_STRCHR					strchr
#define PHYMOD_STRSTR					strstr
#define PHYMOD_STRLEN					strlen
#define PHYMOD_STRCPY					strcpy
/* In newer kernels (6.18+), strscpy is preferred over strlcpy.
 * strscpy returns ssize_t (negative on truncation), strlcpy returns size_t.
 * Convert strscpy return value to match strlcpy semantics:
 * - strlcpy returns length of src (even if truncated)
 * - strscpy returns number of chars copied, or -E2BIG on truncation */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 18, 0)
#define PHYMOD_STRLCPY					strscpy
#else   /* KERNEL_VERSION(6, 18, 0) < LINUX_VERSION_CODE */
#define PHYMOD_STRLCPY					strlcpy
#endif /* KERNEL_VERSION(6, 18, 0) < LINUX_VERSION_CODE */  
#define PHYMOD_STRCAT					strcat
#define PHYMOD_STRNCAT					strncat
#define PHYMOD_STRTOUL					kstrtoul
#define PHYMOD_SNPRINTF					snprintf
#define PHYMOD_TIME_USECS				bcmos_timestamp
#define PHYMOD_SRAND					srand
#define PHYMOD_RAND						rand
#define PHYMOD_SPL						bcmos_spl
#define PHYMOD_SPLHI					bcmos_splhi
#define PHYMOD_MALLOC					bcmos_malloc
#define PHYMOD_FREE						bcmos_free
#define PHYMOD_BIT_COUNT(val, count)	count = bcmos_popcount(val)

extern void PHYMOD_USLEEP(uint32_t usecs);
extern void PHYMOD_SLEEP(int secs);
extern void *PHYMOD_MALLOC(size_t size, char *descr);
extern void PHYMOD_FREE(void *ptr);
extern void *bcmos_memset(void *dst_void, int val, size_t len);
extern void *bcmos_memcpy(void *dst, const void *src, size_t n);
extern int PHYMOD_STRCMP(const char *str1, const char *str2);
extern int PHYMOD_SPL(int level);
extern int PHYMOD_SPLHI(void);
extern uint32_t bcmos_popcount(uint32_t n);

#endif /* __PHYMOD_CUSTOM_CONFIG_H__ */
