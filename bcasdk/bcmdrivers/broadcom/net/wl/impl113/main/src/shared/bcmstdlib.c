/*
 * stdlib support routines for self-contained images.
 *
 * Portions from GENAI: <Claude-Sonnet-4.5>
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id: bcmstdlib.c 877842 2026-08-24 10:32:23Z $
 */

/*
 * bcmstdlib.c file should be used only to construct an OSL or alone without any OSL
 * It should not be used with any orbitarary OSL's as there could be a conflict
 * with some of the routines defined here.
 */

#include <typedefs.h>
#include <stdarg.h>
#include <bcmutils.h>
#include <bcmstdlib.h>
#include <bcm_math64.h>

#ifdef DONGLEBUILD
#include <rte.h>	/* For hnd_get_reftime_ms */
#endif /* DONGLEBUILD */

/*
 * __SIZE_MAX__ value is depending on platform:
 * Firmware Dongle: RAMSIZE (Dongle Specific Limit).
 * LINUX NIC/Windows/MACOSX/Application: OS Native or
 * 0xFFFFFFFFu if not defined.
 */
#ifndef SIZE_MAX
#ifndef __SIZE_MAX__
#ifdef DONGLEBUILD
#define __SIZE_MAX__ RAMSIZE
#else
#define __SIZE_MAX__ 0xFFFFFFFFu
#endif /* DONGLEBUILD */
#endif /* __SIZE_MAX__ */
#define SIZE_MAX __SIZE_MAX__
#endif /* SIZE_MAX */
#define RSIZE_MAX (SIZE_MAX >> 1u)

#if !defined(BCMROMOFFLOAD_EXCLUDE_STDLIB_FUNCS)

/**
 * Wrapper for math_div_64_exact() to provide printf-compatible division with remainder.
 *
 * @param dividend	64-bit unsigned dividend
 * @param divisor	32-bit unsigned divisor
 * @param remainder	Pointer to store remainder, or NULL if not needed
 * @return		64-bit unsigned quotient
 */
static uint64
__div_u64(uint64 dividend, uint32 divisor, uint32 *remainder)
{
	uint64 quotient = math_div_64_exact(dividend >> 32, dividend & 0xFFFFFFFF, divisor);
	if (remainder) {
		*remainder = (uint32)(dividend - (quotient * divisor));
	}

	return quotient;
}

static const char hex_upper[17] = "0123456789ABCDEF";
static const char hex_lower[17] = "0123456789abcdef";

static int
__atox(char *buf, char * end, unsigned int num, unsigned int radix, int width, char fill,
       const char *digits)
{
	char buffer[16];
	char *op;
	int retval;

	op = &buffer[0];
	retval = 0;

	do {
		*op++ = digits[num % radix];
		retval++;
		num /= radix;
	} while (num != 0);

	if (width && (width > retval)) {
		width = width - retval;
		while (width) {
			*op++ = fill;
			retval++;
			width--;
		}
	}

	while (op != buffer) {
		op--;
		if (buf <= end)
			*buf = *op;
		buf++;
	}

	while ((width + retval) < 0 && (buf <= end)) {
		*buf++ = fill;
		retval++;
	}
	return retval;
}

/**
 * 64-bit version of __atox for printing uint64 values.
 *
 * Handles width specifiers and zero-padding.
 * Does NOT null-terminate result (caller is responsible).
 *
 * @param buf		Pointer to output buffer
 * @param end		Pointer to end of output buffer (exclusive)
 * @param num		64-bit unsigned number to convert
 * @param radix		Base for conversion
 * @param width		Minimum field width (negative for left-justify)
 * @param fill		Fill character for padding (typically ' ' or '0')
 * @param digits	Digit character set ("0123456789ABCDEF" or lowercase)
 * @return		Number of characters written
 */
static int
__atox64(char *buf, char *end, uint64 num, unsigned int radix, int width, char fill,
	const char *digits)
{
	char tmp[32], *p = tmp;
	int len = 0, pad = 0, left_justify = 0;
	uint32 digit;

	ASSERT(radix >= 2 && radix <= 16);

	if (width < 0) {
		left_justify = 1;
		width = -width;
	}

	/* Convert number to reversed digits */
	do {
		num = __div_u64(num, radix, &digit);
		*p++ = digits[digit];
		len++;
	} while (num != 0);

	/* Determine padding length */
	if (width > len)
		pad = width - len;

	int total = len + pad;

	/* Right-justified: leading fill */
	if (!left_justify) {
		while (pad-- > 0 && buf < end)
			*buf++ = fill;
	}

	/* Write digits in correct order */
	while (p != tmp && buf < end)
		*buf++ = *--p;

	/* Left-justified: trailing fill */
	if (left_justify) {
		while (pad > 0 && buf < end) {
			*buf++ = fill;
			pad--;
		}
	}

	return total;
}

int
vsnprintf(char *buf, size_t size, const char *fmt, va_list ap)
{
	unsigned int x;
	int i;
	char *optr;			/* Output buffer write pointer */
	char *end;			/* Output buffer end pointer */
	const char *iptr;		/* Format string read pointer */
	const char *tmpptr;		/* Temporary pointer for string arguments */
	const char *scan;		/* Scan pointer for measuring string length */
	int islong;			/* Long flag (l or ll) */
	int width;			/* Minimum field width (from %*d or %10d) */
	int width2;			/* Precision (from %.*s or %.10s), -1 = not specified */
	int hashash;			/* Hash flag (#) */
	int leftjustify;		/* Left-justify flag (-) */
	int slen;			/* Measured string length (limited by precision) */
	int printed;			/* Characters printed so far */
	int pad;			/* Padding characters needed */
	char fill;			/* Fill character for padding (typically ' ' or '0') */

	optr = buf;
	end = buf + size - 1;
	iptr = fmt;

	if (end < buf - 1) {
		end = ((void *) -1);
		size = end - buf + 1;
	}

	while (*iptr) {
		if (optr > end) {
			break;
		}

		if (*iptr != '%') {
			if (optr <= end)
				*optr = *iptr;
			++optr;
			++iptr;
			continue;
		}

		iptr++;

		/* Reset flags for each format specifier */
		hashash = 0;
		leftjustify = 0;
		fill = ' ';
		width2 = -1;

		if (*iptr == '#') {
			hashash = 1;
			iptr++;
		}
		if (*iptr == '-') {
			leftjustify = 1;
			iptr++;
		}
		if (*iptr == '0') {
			fill = '0';
			iptr++;
		}

		width = 0;
		if (*iptr == '*') {
			width = va_arg(ap, int);
			if (width < 0) {
				/* Negative width means left-justify with abs(width) */
				leftjustify = 1;
				width = -width;
			}
			iptr++;
		}
		while (*iptr && bcm_isdigit(*iptr)) {
			width += (*iptr - '0');
			iptr++;
			if (bcm_isdigit(*iptr))
				width *= 10;
		}
		if (*iptr == '.') {
			iptr++;
			width2 = 0;
			if (*iptr == '*') {
				width2 = va_arg(ap, int);
				if (width2 < 0)
					width2 = -1;	/* Negative precision = no precision */
				iptr++;
			} else {
				while (*iptr && bcm_isdigit(*iptr)) {
					width2 += (*iptr - '0');
					iptr++;
					if (bcm_isdigit(*iptr)) width2 *= 10;
				}
			}
		}

		islong = 0;
		if (*iptr == 'l') {
			islong++;
			iptr++;
			if (*iptr == 'l') {
				islong++;
				iptr++;
			}
		}

		switch (*iptr) {
		case 's':
			tmpptr = va_arg(ap, const char *);
			if (!tmpptr)
				tmpptr = "(null)";
			/* Calculate string length, limited by precision (width2) */
			scan = tmpptr;
			slen = 0;
			while (*scan && (width2 < 0 || slen < width2)) {
				slen++;
				scan++;
			}
			if (leftjustify) {
				/* Print string (limited by precision) */
				printed = 0;
				while (*tmpptr && (width2 < 0 || printed < width2)) {
					if (optr <= end)
						*optr = *tmpptr;
					++optr;
					++tmpptr;
					++printed;
				}
				/* Pad with spaces to reach width */
				while (printed < width) {
					if (optr <= end)
						*optr = ' ';
					++optr;
					++printed;
				}
			} else {
				/* Right-justify: pad first, then print */
				pad = width - slen;
				while (pad > 0) {
					if (optr <= end)
						*optr = ' ';
					++optr;
					--pad;
				}
				/* Print string (limited by precision) */
				printed = 0;
				while (*tmpptr && (width2 < 0 || printed < width2)) {
					if (optr <= end)
						*optr = *tmpptr;
					++optr;
					++tmpptr;
					++printed;
				}
			}
			break;
		case 'd':
		case 'i':
			if (islong >= 2) {
				/* %lld, %lli - 64-bit signed */
				int64 ll = va_arg(ap, int64);
				if (ll < 0) {
					if (optr <= end)
						*optr = '-';
					++optr;
					ll = -ll;
				}
				optr += __atox64(optr, end, (uint64)ll, 10,
					leftjustify ? -width : width,
					leftjustify ? ' ' : fill, hex_upper);
			} else {
				/* %d, %i, %ld, %li - 32-bit signed */
				i = va_arg(ap, int);
				if (i < 0) {
					if (optr <= end)
						*optr = '-';
					++optr;
					i = -i;
				}
				optr += __atox(optr, end, i, 10,
					leftjustify ? -width : width,
					leftjustify ? ' ' : fill, hex_upper);
			}
			break;
		case 'u':
			if (islong >= 2) {
				/* %llu - 64-bit unsigned */
				uint64 llu = va_arg(ap, uint64);
				optr += __atox64(optr, end, llu, 10,
					leftjustify ? -width : width,
					leftjustify ? ' ' : fill, hex_upper);
			} else {
				/* %u, %lu - 32-bit unsigned */
				x = va_arg(ap, unsigned int);
				optr += __atox(optr, end, x, 10,
					leftjustify ? -width : width,
					leftjustify ? ' ' : fill, hex_upper);
			}
			break;
		case 'X':
		case 'x':
			if (hashash) {
				if (optr <= end)
					*optr = '0';
				++optr;
				if (optr <= end)
					*optr = *iptr;
				++optr;
			}
			if (islong >= 2) {
				/* %llx, %llX - 64-bit hex */
				uint64 llx = va_arg(ap, uint64);
				optr += __atox64(optr, end, llx, 16,
					leftjustify ? -width : width,
					leftjustify ? ' ' : fill,
					(*iptr == 'X') ? hex_upper : hex_lower);
			} else {
				/* %x, %X, %lx, %lX - 32-bit hex */
				x = va_arg(ap, unsigned int);
				optr += __atox(optr, end, x, 16,
					leftjustify ? -width : width,
					leftjustify ? ' ' : fill,
					(*iptr == 'X') ? hex_upper : hex_lower);
			}
			break;
		case 'p':
		case 'P':
			x = (unsigned int)va_arg(ap, void *);
			optr += __atox(optr, end, x, 16, 8, '0',
				(*iptr == 'P') ? hex_upper : hex_lower);
			break;
		case 'c':
			x = va_arg(ap, int);
			if (optr <= end)
				*optr = x & 0xff;
			optr++;
			break;

		default:
			if (optr <= end)
				*optr = *iptr;
			optr++;
			break;
		}
		fill = ' ';
		leftjustify = 0;
		hashash = 0;
		iptr++;
	}

	if (optr <= end) {
		*optr = '\0';
		return (int)(optr - buf);
	} else {
		*end = '\0';
		return (int)(end - buf);
	}
}

int
snprintf(char *buf, size_t bufsize, const char *fmt, ...)
{
	va_list		ap;
	int			r;

	va_start(ap, fmt);
	r = vsnprintf(buf, bufsize, fmt, ap);
	va_end(ap);

	return r;
}
#endif	/* !BCMROMOFFLOAD_EXCLUDE_STDLIB_FUNCS */

int
vsprintf(char *buf, const char *fmt, va_list ap)
{
	return (vsnprintf(buf, INT_MAX, fmt, ap));
}

int
sprintf(char *buf, const char *fmt, ...)
{
	va_list ap;
	int count;

	va_start(ap, fmt);
	count = vsprintf(buf, fmt, ap);
	va_end(ap);

	return count;
}

void *
memmove(void *dest, const void *src, size_t n)
{
	/* only use memcpy if there is no overlap. otherwise copy each byte in a safe sequence */
	if (((const char *)src >= (char *)dest + n) || ((const char *)src + n <= (char *)dest)) {
		return memcpy(dest, src, n);
	}

	/* Overlapping copy forward or backward */
	if (src < dest) {
		unsigned char *d = (unsigned char *)dest + (n - 1);
		const unsigned char *s = (const unsigned char *)src + (n - 1);
		while (n) {
			*d-- = *s--;
			n--;
		}
	} else if (src > dest) {
		unsigned char *d = (unsigned char *)dest;
		const unsigned char *s = (const unsigned char *)src;
		while (n) {
			*d++ = *s++;
			n--;
		}
	}

	return dest;
}

int
memcmp(const void *s1, const void *s2, size_t n)
{
	const unsigned char *ss1;
	const unsigned char *ss2;

	ss1 = (const unsigned char *)s1;
	ss2 = (const unsigned char *)s2;

	while (n) {
		if (*ss1 < *ss2)
			return -1;
		if (*ss1 > *ss2)
			return 1;
		ss1++;
		ss2++;
		n--;
	}

	return 0;
}

/* Skip over functions that are being used from DriverLibrary to save space */
char *
strncpy(char *dest, const char *src, size_t n)
{
	char *endp;
	char *p;

	p = dest;
	endp = p + n;

	while (p != endp && (*p++ = *src++) != '\0')
		;

	/* zero fill remainder */
	bzero(p, (endp - p));

	return dest;
}

size_t
strlen(const char *s)
{
	size_t n = 0;

	while (*s) {
		s++;
		n++;
	}

	return n;
}

int
strcmp(const char *s1, const char *s2)
{
	while (*s2 && *s1) {
		if (*s1 < *s2)
			return -1;
		if (*s1 > *s2)
			return 1;
		s1++;
		s2++;
	}

	if (*s1 && !*s2)
		return 1;
	if (!*s1 && *s2)
		return -1;
	return 0;
}

int
strncmp(const char *s1, const char *s2, size_t n)
{
	while (*s2 && *s1 && n) {
		if (*s1 < *s2)
			return -1;
		if (*s1 > *s2)
			return 1;
		s1++;
		s2++;
		n--;
	}

	if (!n)
		return 0;
	if (*s1 && !*s2)
		return 1;
	if (!*s1 && *s2)
		return -1;
	return 0;
}

char *
strchr(const char *str, int c)
{
	const char *x = str;

	while (*x != (char)c) {
		if (*x++ == '\0')
			return (NULL);
	}

	return DISCARD_QUAL(x, char);
}

char *
strrchr(const char *str, int c)
{
	const char *save = NULL;

	do {
		if (*str == (char)c)
			save = str;
	} while (*str++ != '\0');

	return DISCARD_QUAL(save, char);
}

char *
strstr(const char *s, const char *substr)
{
	int substr_len = strlen(substr);

	for (; *s; s++)
		if (strncmp(s, substr, substr_len) == 0)
			return DISCARD_QUAL(s, char);

	return NULL;
}

size_t
strspn(const char *s, const char *accept)
{
	uint count = 0;

	while (s[count] && strchr(accept, s[count]))
		count++;

	return count;
}

size_t
strcspn(const char *s, const char *reject)
{
	uint count = 0;

	while (s[count] && !strchr(reject, s[count]))
		count++;

	return count;
}

void *
memchr(const void *s, int c, size_t n)
{
	if (n != 0) {
		const unsigned char *ptr = s;

		do {
			if (*ptr == (unsigned char)c)
				return DISCARD_QUAL(ptr, void);
			ptr++;
			n--;
		} while (n != 0);
	}
	return NULL;
}

unsigned long
strtoul(const char *cp, char **endp, int base)
{
	ulong result, value;
	bool minus;

	minus = FALSE;

	while (bcm_isspace(*cp))
		cp++;

	if (cp[0] == '+')
		cp++;
	else if (cp[0] == '-') {
		minus = TRUE;
		cp++;
	}

	if (base == 0) {
		if (cp[0] == '0') {
			if ((cp[1] == 'x') || (cp[1] == 'X')) {
				base = 16;
				cp = &cp[2];
			} else {
				base = 8;
				cp = &cp[1];
			}
		} else
			base = 10;
	} else if (base == 16 && (cp[0] == '0') && ((cp[1] == 'x') || (cp[1] == 'X'))) {
		cp = &cp[2];
	}

	result = 0;

	while (bcm_isxdigit(*cp) &&
	       (value = bcm_isdigit(*cp) ? *cp - '0' : bcm_toupper(*cp) - 'A' + 10) <
	       (ulong) base) {
		result = result * base + value;
		cp++;
	}

	if (minus)
		result = (ulong)(result * -1);

	if (endp)
		*endp = DISCARD_QUAL(cp, char);

	return (result);
}

/* memset is not in ROM offload because it is used directly by the compiler in
 * structure assignments/character array initialization with "".
 */
void *
memset(void *dest, int c, size_t n)
{
	uint32 w, *dw;
	unsigned char *d;

	dw = (uint32 *)dest;

	/* 8 min because we have to create w */
	if ((n >= 8) && (((uintptr)dest & 3) == 0)) {
		if (c == 0)
			w = 0;
		else {
			unsigned char ch;

			ch = (unsigned char)(c & 0xff);
			w = (ch << 8) | ch;
			w |= w << 16;
		}
		while (n >= 4) {
			*dw++ = w;
			n -= 4;
		}
	}
	d = (unsigned char *)dw;

	while (n) {
		*d++ = (unsigned char)c;
		n--;
	}

	return dest;
}

/* memcpy is not in ROM offload because it is used directly by the compiler in
 * structure assignments.
 */
void *
memcpy(void *dest, const void *src, size_t n)
{
	uint32 *dw;
	const uint32 *sw;
	unsigned char *d;
	const unsigned char *s;

	sw = (const uint32 *)src;
	dw = (uint32 *)dest;

	if ((n >= 4) && (((uintptr)src & 3) == ((uintptr)dest & 3))) {
		int i = (4 - ((uintptr)src & 3)) % 4;
		n -= i;
		d = (unsigned char *)dw;
		s = (const unsigned char *)sw;
		while (i--) {
			*d++ = *s++;
		}

		sw = (const uint32 *)s;
		dw = (uint32 *)d;
		while (n >= 4) {
			*dw++ = *sw++;
			n -= 4;
		}
	}
	d = (unsigned char *)dw;
	s = (const unsigned char *)sw;
	while (n--) {
		*d++ = *s++;
	}

	return dest;
}

#if !defined(BCM_STDLIB_BZERO_OPT)
uint32 bzerocmp(void *s, size_t n)
{
	uint32 *sw;
	uint8 *sc;
	uint32 accum = 0;

	sw = (uint32 *)s;
	sc = (uint8 *)s;

	if (n >= 4) {
		int i = (4 - ((uintptr)s & 3)) % 4;
		n -= i;

		while (i) {
			accum |= *sc++;
			i -= 1;
		}

		sw = (uint32 *)sc;

		while (n >= 4) {
			accum |= *sw++;
			n -= 4;
		}
	}

	sc = (uint8 *)sw;

	while (n) {
		accum |= *sc++;
		n -= 1;
	}

	return accum;
}
#endif /* !BCM_STDLIB_BZERO_OPT */

/* a hook to send printf output to the host */
static printf_sendup_output_fn_t g_printf_sendup_output_fn = NULL;
static void *g_printf_sendup_output_ctx = NULL;

#ifdef DONGLEBUILD
static bool _timestamp_suppress = FALSE;
#endif /* DONGLEBUILD */

void
printf_set_sendup_output_fn(printf_sendup_output_fn_t fn, void *ctx)
{
	g_printf_sendup_output_fn = fn;
	g_printf_sendup_output_ctx = ctx;
}

#ifdef DONGLEBUILD
extern uint wl_msg_level2;

#define WL_TIMESTAMP_VAL	0x80000000
#define USECS_IN_SECS		1000000
#define SECS_IN_MINS		60

void
printf_suppress_timestamp(bool suppress)
{
	_timestamp_suppress = suppress;
}
#endif /* DONGLEBUILD */

/* Include printf if it has already not been defined as NULL */
#ifndef printf
static bool last_nl = FALSE;
int
printf(const char *fmt, ...)
{
	va_list ap;
	int count = 0, i;
	char buffer[PRINTF_BUFLEN + 1];

	/* Block printing of invalid or reclaimed format strings */
	if (fmt == NULL) {
		return 0;
	}

#ifdef DONGLEBUILD
	if (last_nl && !_timestamp_suppress && ((wl_msg_level2 & WL_TIMESTAMP_VAL) == 0)) {
		/* add the dongle ref time */
		uint32 dongle_time_ms = hnd_get_reftime_ms();
		count = sprintf(buffer, "%06u.%03u ", dongle_time_ms / 1000, dongle_time_ms % 1000);
	}
	if (last_nl && (wl_msg_level2 & WL_TIMESTAMP_VAL)) {
		uint32 dongle_time_us = (uint32)hnd_arm_gt_get_count() + 5;
		uint32 secs = dongle_time_us / USECS_IN_SECS;
		count = sprintf(buffer, "[%d:%02d.%05d]:", secs / SECS_IN_MINS, secs % SECS_IN_MINS,
			((dongle_time_us - (secs * USECS_IN_SECS)) / 10));

	}
#endif /* DONGLEBUILD */

	va_start(ap, fmt);
	count += vsnprintf(buffer + count, sizeof(buffer) - count, fmt, ap);
	va_end(ap);

	for (i = 0; i < count; i++) {
		putc(buffer[i]);
	}

	/* send the output up to the host */
	if (g_printf_sendup_output_fn != NULL) {
		g_printf_sendup_output_fn(g_printf_sendup_output_ctx, buffer, count);
	}

	if (buffer[count - 1] == '\n')
		last_nl = TRUE;
	else
		last_nl = FALSE;

	return count;
}
#endif /* printf */

int
fputs(const char *s, FILE *stream /* UNUSED */)
{
	char c;

	UNUSED_PARAMETER(stream);
	while ((c = *s++))
		putchar(c);
	return 0;
}

int
puts(const char *s)
{
	fputs(s, stdout);
	putchar('\n');
	return 0;
}

int
fputc(int c, FILE *stream /* UNUSED */)
{
	UNUSED_PARAMETER(stream);
	putc(c);
	return (int)(unsigned char)c;
}

unsigned long
rand(void)
{
	static unsigned long seed = 1;
	long x, hi, lo, t;

	x = seed;
	hi = x / 127773;
	lo = x % 127773;
	t = 16807 * lo - 2836 * hi;
	if (t <= 0) t += 0x7fffffff;
	seed = t;
	return t;
}

size_t
strnlen(const char *s, size_t maxlen)
{
	const char *b = s;
	const char *e = s + maxlen;

	while (s < e && *s) {
		s++;
	}

	return s - b;
}
