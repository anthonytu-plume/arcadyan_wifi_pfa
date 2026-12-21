/******************************************************************************
 *
 * <:copyright-BRCM:2025:proprietary:standard
 *
 *    Copyright (c) 2025 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 *****************************************************************************/
#ifndef __FIELD_PRINTER_H
#define __FIELD_PRINTER_H

struct field_printer {
	char *cur;
	char *sep_start;
	char *separator;
	char *fields_start;
	char *fields_end;
	char *buf;
};

#define DEFINE_FIELD_PRINTER(__name, __size, __separator) \
	char __##__name##_buf[__size]; \
	struct field_printer __name = { \
		.cur = __##__name##_buf, \
		.sep_start = __##__name##_buf, \
		.separator = __separator, \
		.fields_start = __##__name##_buf, \
		.fields_end = __##__name##_buf, \
		.buf = __##__name##_buf, \
	}

static inline void field_init(struct field_printer *printer)
{
	printer->cur = printer->buf;
	printer->sep_start = printer->buf;
}

static inline void field_restart_separator(struct field_printer *printer)
{
	printer->sep_start = printer->cur;
}

#define field_start(__printer, __fmt, ...) \
	do { \
		field_init(__printer); \
		field_sprintf(__printer, __fmt, ##__VA_ARGS__); \
		field_restart_separator(__printer); \
		(__printer)->fields_start = (__printer)->cur; \
		(__printer)->fields_end = (__printer)->cur; \
	} while (0)

#define field_end(__printer, __fmt, ...) \
	do { \
		(__printer)->fields_end = (__printer)->cur; \
		field_restart_separator(__printer); \
		field_sprintf(__printer, __fmt, ##__VA_ARGS__); \
	} while (0)

static inline void field_set_separator(struct field_printer *printer,
				       char *separator)
{
	printer->separator = separator;
}

static inline char *field_str(struct field_printer *printer)
{
	return printer->buf;
}

static inline int field_is_empty(struct field_printer *printer)
{
	return printer->fields_start == printer->fields_end;
}

void field_sprintf(struct field_printer *printer, char *fmt, ...);
void __field(char **pcur, const char *start, const char *sep, char *fmt, ...);

#endif /* __FIELD_PRINTER_H */
