// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2026 Broadcom Limited
 * All Rights Reserved
 */

#include <stddef.h>
#include <stdint.h>

/* =========================================================================
 * PURE NATIVE CODE PRIMITIVES (Hidden Visibility)
 * Forces the compiler to resolve implicit and explicit memory clears/copies
 * locally inside the binary text space, breaking all external dependencies
 * ========================================================================= */
#pragma GCC visibility push(hidden)
void *memset(void *s, int c, size_t n)
{
	char *p = (char *)s;

	while (n--) {
		*p++ = (char)c;
	}

	return s;
}

void *memcpy(void *dest, const void *src, size_t n)
{
	char *d = (char *)dest;
	const char *s = (const char *)src;

	while (n--) {
		*d++ = *s++;
	}

	return dest;
}
#pragma GCC visibility pop

/* =========================================================================
 * CORE OS INTERFACE IMPLEMENTATIONS
 * ========================================================================= */
#define PHYMOD_LOCAL_HEAP_SIZE (32 * 1024) /* 32 KB internal arena */
static uint8_t phymod_heap_arena[PHYMOD_LOCAL_HEAP_SIZE] __attribute__((aligned(16)));
static size_t phymod_heap_idx = 0;

void *phymod_malloc(size_t size, char *descr)
{
	void *ptr = NULL;

	/* Enforce strict 16-byte architectural pointer alignment */
	size = (size + 15) & ~15;
	if (phymod_heap_idx + size > PHYMOD_LOCAL_HEAP_SIZE) {
		return NULL; /* Out of tracking blocks */
	}
	ptr = &phymod_heap_arena[phymod_heap_idx];
	phymod_heap_idx += size;

	return ptr;
}

void phymod_free(void *ptr)
{
	/* Standalone arenas clear synchronously during core resets; individual free can be a NOP */
}

void *phymod_memset(void *dst_void, int val, size_t len)
{
	/* Calls our local, alignment-immune memset primitive */
	return memset(dst_void, val, len);
}

void *phymod_memcpy(void *dst, const void *src, size_t n)
{
	/* Calls our local, alignment-immune memcpy primitive */
	return memcpy(dst, src, n);
}

void phymod_usleep(uint32_t usecs)
{
	/* A self-contained volatile spin loop that the compiler cannot optimize away
	 * Calibrated roughly for a 1-microsecond baseline block depending on CPU clock */
	volatile unsigned long count = usecs * 100;

	while (count--) {
		__asm__ volatile("nop");
	}
}

void phymod_sleep(int secs)
{
	int i;

	for (i = 0; i < secs; i++) {
		phymod_usleep(1000000);
	}
}

int phymod_strcmp(const char *s1, const char *s2)
{
	while (*s1 && (*s1 == *s2)) {
		s1++;
		s2++;
	}

	return *(unsigned char *)s1 - *(unsigned char *)s2;
}

int phymod_strncmp(const char *s1, const char *s2, size_t n)
{
	while (n && *s1 && (*s1 == *s2)) {
		s1++;
		s2++;
		n--;
	}
	if (n == 0)
		return 0;

	return *(unsigned char *)s1 - *(unsigned char *)s2;
}

char *phymod_strncpy(char *dest, const char *src, size_t n)
{
	char *d = dest;

	while (n && (*d++ = *src++)) n--;
	while (n--) *d++ = '\0';

	return dest;
}

size_t phymod_strlen(const char *s)
{
	const char *p = s;

	while (*p) p++;

	return p - s;
}

char *phymod_strcpy(char *dest, const char *src)
{
	char *d = dest;

	while ((*d++ = *src++));

	return dest;
}

size_t phymod_strlcpy(char *dest, const char *src, size_t size)
{
	size_t i = 0;

	if (size > 0) {
		for (i = 0; i < size - 1 && src[i] != '\0'; i++) {
			dest[i] = src[i];
		}
		dest[i] = '\0';
	}
	while (src[i] != '\0') i++;

	return i;
}

char *phymod_strcat(char *dest, const char *src)
{
	char *d = dest;

	while (*d) d++;
	while ((*d++ = *src++));

	return dest;
}

char *phymod_strncat(char *dest, const char *src, size_t n)
{
	char *d = dest;

	while (*d) d++;
	while (n && (*d++ = *src++)) n--;
	if (n == 0) *d = '\0';

	return dest;
}

unsigned long phymod_strtoul(const char *cp, char **endp, unsigned int base)
{
	unsigned long result = 0, value;

	if (!base) {
		base = 10;
		if (*cp == '0') {
			base = 8;
			cp++;
			if ((*cp == 'x' || *cp == 'X')) {
				base = 16;
				cp++;
			}
		}
	} else if (base == 16) {
		if (cp[0] == '0' && (cp[1] == 'x' || cp[1] == 'X')) cp += 2;
	}
	while (1) {
		if (*cp >= '0' && *cp <= '9') value = *cp - '0';
		else if (*cp >= 'a' && *cp <= 'f') value = *cp - 'a' + 10;
		else if (*cp >= 'A' && *cp <= 'F') value = *cp - 'A' + 10;
		else break;
		if (value >= base) break;
		result = result * base + value;
		cp++;
	}
	if (endp) *endp = (char *)cp;

	return result;
}

int phymod_sprintf(char *buf, const char *fmt, ...)
{
	return 0;
}

int phymod_snprintf(char *buf, size_t size, const char *fmt, ...)
{
	return 0;
}

int phymod_spl(int level)
{
	return 0;
}

int phymod_splhi(void)
{
	return 0;
}

int phymod_bit_count(uint32_t value)
{
	int count = 0;

	while (value) {
		count += value & 1;
		value >>= 1;
	}
	return count;
}
