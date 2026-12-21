/** \file bcm_dmi.c
 *
 * Direct Memory Interface (DMI) for AI-driven driver introspection.
 *
 * See https://confluence.broadcom.net/spaces/BCAWLAN/pages/1029648913/Direct+Memory+Interface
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
 * $Id: bcm_dmi.c$
 */

#include <typedefs.h>
#include <bcm_dmi.h>
#include <bcm_globals.h>
#include <bcmutils.h>
#include <bcm_cmd.h>
#include <bcmendian.h>
#include <bcm_uma.h>
#include <bcm_uma_internal.h>

/* DMI Version */
#define DMI_API_VERSION			1

/* Command-specific definitions */
#define DMI_READ_BLOCK_SIZE		64
#define DMI_WRITE_BLOCK_SIZE		64
#define DMI_WRITE_MAX_BLOCK_SIZE	1024
#define DMI_MAX_FOLLOW_DEPTH		16

/* Helper macro for checking if DMI hex character */
#define DMI_ISHEX(c)			({ char _c = bcm_tolower(c); \
					(_c >= '0' && _c <= '9') || (_c >= 'a' && _c <= 'f'); })

/* DMI error codes */
typedef enum {
	DMI_ERR_SUCCESS = 0,		/* Success */
	DMI_ERR_INVALID_PARAM,		/* Invalid parameter provided */
	DMI_ERR_ADDR_VALIDATION,	/* Address validation failed */
	DMI_ERR_FOLLOW_DEPTH,		/* Follow depth limit exceeded */
	DMI_ERR_WRITE_FAILED,		/* Write operation failed */
	DMI_ERR_WINDOW_NOT_FOUND,	/* No UMA window found for address */
	DMI_ERR_UMA_ACCESS,		/* UMA access error */
	DMI_ERR_INVALID_ADDR,		/* Invalid address encountered */
	DMI_ERR_OUT_OF_RANGE,		/* Access range exceeds window bounds */
	DMI_ERR_RSP_TOO_LARGE		/* Response exceeds available buffer space */
} dmi_error_code_t;

/**
 * DMI instance data.
 */
typedef struct dmi_info {
	osl_t		*osh;
	si_t		*sih;
	uint		version;
	uma_window_t	*follower_window;	/* Dedicated window for pointer following */
} dmi_info_t;

/**
 * Field type enumeration.
 */
typedef enum {
	DMI_FIELD_TYPE_U8 = 0,		/* Unsigned 8-bit integer */
	DMI_FIELD_TYPE_U16,		/* Unsigned 16-bit integer */
	DMI_FIELD_TYPE_U32,		/* Unsigned 32-bit integer */
	DMI_FIELD_TYPE_U64,		/* Unsigned 64-bit integer */
	DMI_FIELD_TYPE_S8,		/* Signed 8-bit integer */
	DMI_FIELD_TYPE_S16,		/* Signed 16-bit integer */
	DMI_FIELD_TYPE_S32,		/* Signed 32-bit integer */
	DMI_FIELD_TYPE_S64,		/* Signed 64-bit integer */
	DMI_FIELD_TYPE_PTR,		/* Pointer (platform word size) */
	DMI_FIELD_TYPE_BITFIELD,	/* Bitfield extraction (bits within value) */
	DMI_FIELD_TYPE_RAW,		/* Raw binary data (hex bytes) */
	DMI_FIELD_TYPE_STRING,		/* Null-terminated string */
	DMI_FIELD_TYPE_STRING_FIXED,	/* Fixed-size string (not null-terminated) */
	DMI_FIELD_TYPE_ARRAY,		/* Array of bytes (JSON array format) */
	DMI_FIELD_TYPE_INVALID		/* Invalid/unknown type */
} dmi_field_type_t;

/**
 * Field type descriptor containing all type metadata.
 */
typedef struct {
	const char	*name;		/* Type name string */
	uint8		size;		/* Expected size in bytes (0=variable) */
	uint8		size_min;	/* Minimum size (for variable types) */
	uint16		size_max;	/* Maximum size (for variable types) */
	bool		needs_swap;	/* Requires endianness conversion */
} dmi_field_type_desc_t;

/**
 * Field type descriptor table.
 */
static const dmi_field_type_desc_t dmi_field_type_table[] = {
	/* name           size  min  max    swap  */
	{ "u8",           1,    1,   1,     FALSE },  /* DMI_FIELD_TYPE_U8 */
	{ "u16",          2,    2,   2,     TRUE  },  /* DMI_FIELD_TYPE_U16 */
	{ "u32",          4,    4,   4,     TRUE  },  /* DMI_FIELD_TYPE_U32 */
	{ "u64",          8,    8,   8,     TRUE  },  /* DMI_FIELD_TYPE_U64 */
	{ "s8",           1,    1,   1,     FALSE },  /* DMI_FIELD_TYPE_S8 */
	{ "s16",          2,    2,   2,     TRUE  },  /* DMI_FIELD_TYPE_S16 */
	{ "s32",          4,    4,   4,     TRUE  },  /* DMI_FIELD_TYPE_S32 */
	{ "s64",          8,    8,   8,     TRUE  },  /* DMI_FIELD_TYPE_S64 */
	{ "pointer",      sizeof(void*), sizeof(void*), sizeof(void*), TRUE  },
						      /* DMI_FIELD_TYPE_PTR */
	{ "bitfield",     0,    1,   8,     FALSE },  /* DMI_FIELD_TYPE_BITFIELD */
	{ "raw",          0,    1,   1024,  FALSE },  /* DMI_FIELD_TYPE_RAW */
	{ "string",       0,    1,   256,   FALSE },  /* DMI_FIELD_TYPE_STRING */
	{ "string_fixed", 0,    1,   256,   FALSE },  /* DMI_FIELD_TYPE_STRING_FIXED */
	{ "array",        0,    1,   1024,  FALSE },  /* DMI_FIELD_TYPE_ARRAY */
	{ "invalid",      0,    0,   0,     FALSE }   /* DMI_FIELD_TYPE_INVALID */
};

// #region Module lifecycle and region management

/**
 * Get DMI instance.
 *
 * @param osh		Pointer to OS handle.
 * @return		Pointer to DMI instance, or NULL if not initialized.
 */
static dmi_info_t*
dmi_get_inst(osl_t *osh)
{
	return globals(osh)->dmi;
}

/**
 * Initialize DMI module.
 *
 * @param osh		Pointer to OS handle.
 * @param sih		Pointer to SI handle.
 * @return		BCME_OK on success, error code on failure.
 */
int
BCMATTACHFN(dmi_init)(osl_t *osh, si_t *sih)
{
	dmi_info_t *dmi;

	ASSERT(osh);
	ASSERT(sih);

	/* Check if already initialized */
	if (globals(osh)->dmi != NULL) {
		return BCME_OK;
	}

	/* Allocate DMI instance */
	dmi = (dmi_info_t*)MALLOCZ(osh, sizeof(dmi_info_t));
	if (dmi == NULL) {
		ASSERT(FALSE);
		return BCME_NOMEM;
	}

	dmi->version = DMI_API_VERSION;
	dmi->osh     = osh;
	dmi->sih     = sih;

	/* Create memory-backed globals window for driver introspection */
	if (uma_window_create_memory(osh, (void*)globals(osh), sizeof(globals_t), sizeof(uint8),
		UMA_WINDOW_FLAG_READONLY, globals_t, "globals") == NULL) {
		goto exit;
	}

	/* Create dedicated pointer-following window (64KB failsafe for large structures) */
	dmi->follower_window = uma_window_create_memory(osh, 0x0, 65536, sizeof(uint8),
		UMA_WINDOW_FLAG_MOVEABLE, NULL, "dmi_follower");
	if (dmi->follower_window == NULL) {
		goto exit;
	}

	globals(osh)->dmi = dmi;

	return bcm_cmd_add_handler(osh, "dmi", dmi_cmd, dmi);

exit:
	MFREE(osh, dmi, sizeof(dmi_info_t));
	ASSERT(FALSE);
	return BCME_NOMEM;
}

/**
 * Deinitialize DMI module.
 *
 * @param osh		Pointer to OS handle.
 */
void
BCMATTACHFN(dmi_deinit)(osl_t *osh)
{
	dmi_info_t *dmi;

	dmi = dmi_get_inst(osh);
	if (dmi) {
		MFREE(osh, dmi, sizeof(dmi_info_t));
		globals(osh)->dmi = NULL;
	}
}

// #endregion

// #region Internal functions

/**
 * Copy security-critical flags from source window to target window.
 *
 * Preserves access restrictions when switching windows during pointer following:
 * - READONLY flag: Prevents writes through pointer following
 * - Word size alignment: Maintains hardware access constraints
 *
 * @param target	Pointer to target window to update.
 * @param source	Pointer to source window to copy flags from.
 */
static void
dmi_copy_window_properties(uma_window_t *target, uma_window_t *source)
{
	uint32 flags_to_copy;

	ASSERT(target != NULL);
	ASSERT(source != NULL);

	/* Flag copying is only allowed for memory-backed windows. */
	ASSERT(source->flags & UMA_WINDOW_FLAG_MEMORY_BACKED);
	ASSERT(target->flags & UMA_WINDOW_FLAG_MEMORY_BACKED);

	/* Define security-critical flags that must be copied */
	flags_to_copy = UMA_WINDOW_FLAG_READONLY |
		UMA_WINDOW_FLAG_MEMORY_BACKED;

	/* Clear flags in target, then copy from source */
	target->flags = (target->flags & ~flags_to_copy) | (source->flags & flags_to_copy);

	/* Update word_size field to match source */
	target->word_size = source->word_size;
}

/**
 * Format JSON error response.
 *
 * Helper function for consistent error reporting with optional suggestions, examples, and
 * UMA error details for enhanced diagnostics.
 *
 * @param buf		Pointer to response buffer for command output.
 * @param error_code	DMI error code.
 * @param category	Pointer to error category string.
 * @param message	Pointer to error message string.
 * @param suggestion	Pointer to optional suggestion (can be NULL).
 * @param example	Pointer to optional example (can be NULL).
 * @param uma_error	Pointer to optional UMA error string (can be NULL).
 */
static void
dmi_json_error(struct bcmstrbuf *buf, dmi_error_code_t error_code,
	const char *category, const char *message,
	const char *suggestion, const char *example, const char *uma_error)
{
	bcm_bprintf(buf, "{\"status\":\"ERROR\",\"error_code\":%d,"
		"\"category\":\"%s\",\"message\":\"%s\"",
		error_code, category, message);

	if (uma_error) {
		bcm_bprintf(buf, ",\"uma_error\":\"%s\"", uma_error);
	}

	if (suggestion) {
		bcm_bprintf(buf, ",\"suggestion\":\"%s\"", suggestion);
	}

	if (example) {
		bcm_bprintf(buf, ",\"example\":\"%s\"", example);
	}

	bcm_bprintf(buf, "}\n");
}

/**
 * Convert hex character to nibble.
 *
 * @param c		Hex character.
 * @return		Nibble value.
 */
static uint8
dmi_hex_to_nibble(char c)
{
	return c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10;
}

/**
 * Parse value from string.
 *
 * Supports hexadecimal (0x prefix), decimal, and octal (0 prefix) notation.
 *
 * @param p		Pointer to current position (updated to first non-digit character).
 * @return		Parsed value (cast to uintptr for platform compatibility).
 */
static uintptr
dmi_parse_number(const char **p)
{
	uint64 value;
	char *endp = NULL;

	ASSERT(p && *p);

	value = bcm_strtoull(*p, &endp, 0);
	*p = endp;

	return (uintptr)value;
}

/**
 * Read memory and output data in hex format.
 *
 * @param dmi		Pointer to DMI instance.
 * @param window	Pointer to UMA window to read from.
 * @param addr_va	Starting virtual address.
 * @param count		Number of bytes to read.
 * @param word_size	Word size (1,2,4,8).
 * @param buf		Pointer to response buffer for command output.
 * @return		DMI_ERR_SUCCESS on success, error code on failure.
 */
static dmi_error_code_t
dmi_read_memory(dmi_info_t *dmi, uma_window_t *window, uma_va_t addr_va, uint count,
	uint word_size, struct bcmstrbuf *buf)
{
	uma_va_t current_addr = addr_va;

	ASSERT(dmi);
	ASSERT(window);

	bcm_bprintf(buf, "\"data\":\"");

	while (count) {
		uint8 block[DMI_READ_BLOCK_SIZE];
		uint bytes_to_read = MIN(DMI_READ_BLOCK_SIZE, count);

		uma_read_va(window, current_addr, block, bytes_to_read);

#if !defined(IL_BIGENDIAN)
		/* Little-endian platform: swap multi-byte values to BE for output */
		switch (word_size) {
			case 1: break;
			case 2: bcmswap16_buf((uint16*)block, bytes_to_read); break;
			case 4: bcmswap32_buf((uint32*)block, bytes_to_read); break;
			case 8: bcmswap64_buf((uint64*)block, bytes_to_read); break;
			default: ASSERT(FALSE); return DMI_ERR_INVALID_PARAM;
		}
#endif /* !IL_BIGENDIAN */

		bcm_bprhex_fast(buf, block, bytes_to_read, FALSE);

		current_addr = uma_offset_va(current_addr, bytes_to_read);
		count -= bytes_to_read;
	}

	bcm_bprintf(buf, "\"");
	return DMI_ERR_SUCCESS;
}

/**
 * Parse hexadecimal string and write data to memory.
 *
 * @param dmi		Pointer to DMI instance.
 * @param window	Pointer to UMA window to write to.
 * @param addr_va	Target virtual address.
 * @param data		Pointer to hexadecimal string.
 * @param count		Size in bytes.
 * @param word_size	Word size (1, 2, 4, or 8).
 * @return		DMI_ERR_SUCCESS on success, error code on failure.
 */
static dmi_error_code_t
dmi_write_memory(dmi_info_t *dmi, uma_window_t *window, uma_va_t addr_va, const char *data,
	uint count, uint word_size)
{
	const char *pdata = data;
	uma_va_t addr_current = addr_va;
	uint count_current = count;
	int i;

	ASSERT(dmi);
	ASSERT(window);

	while (count_current > 0) {
		union {
			uint64 align;
			uint8 bytes[DMI_WRITE_BLOCK_SIZE];
		} data_buf;
		uint chunk_count = MIN(count_current, sizeof(data_buf.bytes));
		uint8 *pdata_buf = data_buf.bytes;

		for (i = 0; i < (int)chunk_count; i++) {
			*pdata_buf    = dmi_hex_to_nibble(*pdata++) << 4;
			*pdata_buf++ |= dmi_hex_to_nibble(*pdata++);
		}

#if !defined(IL_BIGENDIAN)
		/* Little-endian platform: swap multi-byte values from BE input */
		switch (word_size) {
			case 1: break;
			case 2: bcmswap16_buf((uint16*)data_buf.bytes, chunk_count); break;
			case 4: bcmswap32_buf((uint32*)data_buf.bytes, chunk_count); break;
			case 8: bcmswap64_buf((uint64*)data_buf.bytes, chunk_count); break;
			default: ASSERT(FALSE); return DMI_ERR_INVALID_PARAM;
		}
#endif /* !IL_BIGENDIAN */

		uma_write_va(window, addr_current, data_buf.bytes, chunk_count);
		addr_current = uma_offset_va(addr_current, chunk_count);
		count_current -= chunk_count;
	}

	return DMI_ERR_SUCCESS;
}

/**
 * Parse and calculate all address types from command arguments.
 *
 * Parses one of addr_pa, addr_wa, or addr_va from command arguments and calculates
 * the other two address types relative to the specified window.
 *
 * @param argc		Number of elements in arguments array.
 * @param argv		Pointer to array of argument strings.
 * @param window	Pointer to UMA window (can be NULL for memory operations).
 * @param addr		Pointer to address set structure (output).
 * @return		TRUE if address parsed successfully, FALSE otherwise.
 */
static bool
dmi_parse_and_calculate_address(uint argc, char **argv, uma_window_t *window, uma_addr_set_t *addr)
{
	uma_addr_type_t addr_type;
	uint64 addr_tmp64;
	uint32 addr_wa_tmp;

	ASSERT(window);
	ASSERT(addr);

	bzero(addr, sizeof(uma_addr_set_t));

	/* Parse address */
	if (bcm_cmd_has_option_u64(argc, argv, "addr_pa", &addr_tmp64)) {
		addr_type = UMA_ADDR_TYPE_PA;
		addr->addr_pa = (uma_pa_t)addr_tmp64;
	} else if (bcm_cmd_has_option(argc, argv, "addr_wa", &addr_wa_tmp)) {
		addr_type = UMA_ADDR_TYPE_WA;
		addr->addr_wa = addr_wa_tmp;
	} else if (bcm_cmd_has_option_u64(argc, argv, "addr_va", &addr_tmp64)) {
		addr_type = UMA_ADDR_TYPE_VA;
		addr->addr_va = (uma_va_t)(uintptr)addr_tmp64;
	} else {
		return FALSE;
	}

	return uma_window_calculate_addresses(window, addr_type, addr);
}

/**
 * Follow pointer chain through memory.
 *
 * Processes comma-separated offsets in follow_str to traverse pointer chain. Includes depth
 * limits and address validation at each step.
 *
 * When pointers escape the original window, we switch to the dedicated pointer-following
 * window that inherits the original window's security properties. This prevents security
 * bypasses where pointer following could be used to write to read-only memory or violate
 * alignment constraints.
 *
 * Examples of follow_str:
 *   "0"       - Dereference pointer at addr_va
 *   "8"       - Dereference pointer at addr_va + 8 bytes
 *   "0,16"    - Dereference pointer at addr_va, then at result + 16 bytes
 *   "8,0,24"  - Dereference at addr_va+8, then result+0, then result+24
 *
 * @param dmi		Pointer to DMI instance.
 * @param window	Pointer to window pointer (updated if pointer escapes window).
 * @param follow_str	Pointer to comma-separated list of byte offsets.
 * @param addr_va	Initial virtual address (pointer to follow from).
 * @param buf		Pointer to response buffer for command output.
 * @return		Final virtual address, or NULL on error.
 */
static uma_va_t
dmi_follow_pointers(dmi_info_t *dmi, uma_window_t **window, const char *follow_str,
	uma_va_t addr_va, struct bcmstrbuf *buf)
{
	uma_access_error_t error;
	const char *p = follow_str;
	uint depth = 0;
	bool last;

	ASSERT(dmi);
	ASSERT(window && *window);

	/* Pointer following using register-backed windows is not allowed. */
	ASSERT((*window)->flags & UMA_WINDOW_FLAG_MEMORY_BACKED);

	/* Iterate all offsets in the follow string */
	while (*p) {
		uintptr offset = dmi_parse_number(&p);

		while (*p == ',') p++;
		last = !*p;

		/* Check depth limit */
		if (++depth > DMI_MAX_FOLLOW_DEPTH) {
			dmi_json_error(buf, DMI_ERR_FOLLOW_DEPTH, "follow_error",
				"Maximum pointer chain depth exceeded",
				"Reduce pointer chain depth", NULL, NULL);
			return NULL;
		}

		addr_va = uma_offset_va(addr_va, offset);

		/* On last iteration, just return the address (don't dereference) */
		if (last) {
			break;
		}

		/* Dereference pointer */
		uma_read_va(*window, addr_va, &addr_va, sizeof(uintptr));

		/* Check if followed pointer is outside current window */
		if (!uma_window_check_range_va(*window, addr_va, sizeof(uintptr))) {
#if !(defined(BCMDBG) || defined(WLTEST))
			/* Production builds: confine follow chain to the originating window */
			dmi_json_error(buf, DMI_ERR_INVALID_ADDR, "follow_error",
				"Followed pointer escapes window boundary",
				"Pointer following outside the originating UMA window is "
				"disabled in production builds",
				NULL, NULL);
			return NULL;
#endif /* !(BCMDBG || WLTEST) */
			/* Validate target address */
			error = uma_validate_address_range(dmi->osh, addr_va, sizeof(uintptr));
			if (error != UMA_ACCESS_OK) {
				dmi_json_error(buf, DMI_ERR_INVALID_ADDR, "follow_error",
					"Invalid pointer address encountered during pointer "
					"following",
					"Check pointer chain integrity - pointer may be NULL, "
					"corrupted, or point to invalid memory",
					NULL, uma_access_error_to_string(error));
				return NULL;
			}

			/* Pointer escaped window boundaries, switch to pointer-following window */
			if (*window != dmi->follower_window) {
				dmi_copy_window_properties(dmi->follower_window, *window);
				*window = dmi->follower_window;
			}

			/*
			* Move the follower window to the start of the followed structure.
			* Window size is large (64KB failsafe) to accommodate unknown struct sizes.
			*/
			uma_window_set(*window, (uma_pa_t)(uintptr)addr_va);
		}
	}

	return addr_va;
}

/**
 * Get field type descriptor.
 *
 * @param field_type	Field type enum.
 * @return		Pointer to type descriptor.
 */
static const dmi_field_type_desc_t*
dmi_field_type_get_desc(dmi_field_type_t field_type)
{
	ASSERT(field_type < DMI_FIELD_TYPE_INVALID);

	return &dmi_field_type_table[field_type];
}

/**
 * Validate field size against type descriptor.
 *
 * @param desc		Pointer to type descriptor.
 * @param size		Field size in bytes.
 * @return		TRUE if valid, FALSE if mismatch.
 */
static bool
dmi_field_type_validate_size(const dmi_field_type_desc_t *desc, uint size)
{
	if (desc->size != 0) {
		return size == desc->size;
	}
	return size >= desc->size_min && size <= desc->size_max;
}

/**
 * Skip to next field in comma-separated field list.
 *
 * Safe against unterminated strings and malformed input. Stops at null terminator.
 *
 * @param p		Pointer to current position in string (updated).
 */
static void
dmi_skip_to_next_field(const char **p)
{
	ASSERT(p != NULL && *p != NULL);

	/* Skip to comma or end of string (safe - null terminator stops loop) */
	while (**p && **p != ',') (*p)++;

	/* Skip comma if present */
	if (**p == ',') (*p)++;

	/* Skip leading spaces */
	while (**p == ' ') (*p)++;
}

/**
 * Parse field name from field specification.
 *
 * Safe against buffer overflow. Ensures null termination. Validates delimiter presence.
 *
 * @param p		Pointer to current position (updated).
 * @param name		Pointer to output buffer for name.
 * @param name_size	Size of name buffer (must be > 0).
 * @return		TRUE on success, FALSE on error (no delimiter or empty name).
 */
static bool
dmi_parse_field_name(const char **p, char *name, uint name_size)
{
	uint i = 0;

	ASSERT(p != NULL && *p != NULL);
	ASSERT(name != NULL);
	ASSERT(name_size > 0);

	/* Parse name until ':' delimiter (buffer overflow protected) */
	while (**p && **p != ':' && i < name_size - 1) {
		name[i++] = *(*p)++;
	}

	/* Always null-terminate */
	name[i] = '\0';

	/* Validate: must have delimiter and non-empty name */
	if (**p == ':' && i > 0) {
		(*p)++;
		return TRUE;
	}

	return FALSE;
}

/**
 * Format field value for output.
 *
 * @param buf		Pointer to response buffer for command output.
 * @param value		Field value to format.
 * @param size		Field size in bytes.
 */
static void
dmi_field_type_format_value(struct bcmstrbuf *buf, uint64 value, uint size)
{
	switch (size) {
		case 1: {
			uint8 val = (uint8)value;
			bcm_bprhex_fast(buf, &val, 1, TRUE);
			break;
		}
		case 2: {
			uint16 val = hton16((uint16)value);
			bcm_bprhex_fast(buf, (uint8*)&val, 2, TRUE);
			break;
		}
		case 4: {
			uint32 val = hton32((uint32)value);
			bcm_bprhex_fast(buf, (uint8*)&val, 4, TRUE);
			break;
		}
		case 8: {
			uint64 val = hton64(value);
			bcm_bprhex_fast(buf, (uint8*)&val, 8, TRUE);
			break;
		}
		default: ASSERT(0); break;
	}
}

/**
 * Parse and validate field type from field specification.
 *
 * Safe against buffer overflow and invalid input. Validates both type name and size compatibility.
 *
 * @param p		Pointer to current position (updated).
 * @param size		Field size in bytes.
 * @return		Field type enum, or DMI_FIELD_TYPE_INVALID on error.
 */
static dmi_field_type_t
dmi_parse_and_validate_field_type(const char **p, uint size)
{
	char type_str[16];
	uint i = 0, type_idx;

	ASSERT(p != NULL && *p != NULL);

	/* Parse type name until delimiter (buffer overflow protected) */
	while (**p && **p != ':' && **p != ',' && i < sizeof(type_str) - 1) {
		type_str[i++] = *(*p)++;
	}

	/* Always null-terminate */
	type_str[i] = '\0';

	/* Empty type string is invalid */
	if (i == 0) {
		return DMI_FIELD_TYPE_INVALID;
	}

	/* Skip optional delimiter */
	if (**p == ':') (*p)++;

	/* Search descriptor table for matching type name */
	for (type_idx = 0; type_idx < DMI_FIELD_TYPE_INVALID; type_idx++) {
		const dmi_field_type_desc_t *desc = &dmi_field_type_table[type_idx];

		if (strncmp(type_str, desc->name, INT_MAX) == 0) {
			/* Found type, validate size compatibility */
			if (dmi_field_type_validate_size(desc, size)) {
				return (dmi_field_type_t)type_idx;
			}
			return DMI_FIELD_TYPE_INVALID;
		}
	}

	return DMI_FIELD_TYPE_INVALID;
}

/**
 * Compute minimum and maximum accessed range from field specifications.
 *
 * Parses field specification string to determine the smallest and largest offsets accessed by
 * all fields. Enables single validation call for entire accessed range instead of per-field
 * validation.
 *
 * @param fields_str	Pointer to comma-separated field specifications.
 * @param min_offset	Pointer to minimum offset accessed (smallest field offset).
 * @param max_offset	Pointer to maximum offset end (largest offset + size).
 * @return		TRUE if parsing succeeded, FALSE if field spec malformed.
 */
static bool
dmi_compute_field_range(const char *fields_str, uintptr *min_offset, uintptr *max_offset)
{
	const char *p = fields_str;
	char name[32];
	uintptr offset, size;
	uintptr min_seen = (uintptr)-1, max_seen = 0;

	ASSERT(fields_str != NULL);
	ASSERT(min_offset != NULL);
	ASSERT(max_offset != NULL);

	while (*p) {
		/* Parse field name */
		if (!dmi_parse_field_name(&p, name, sizeof(name))) {
			return FALSE;
		}

		/* Parse offset and size */
		offset = dmi_parse_number(&p);
		if (*p == ':') p++;
		size = dmi_parse_number(&p);
		if (*p == ':') p++;

		/* Update min/max tracked offsets */
		if (offset < min_seen) {
			min_seen = offset;
		}
		if (offset + size > max_seen) {
			max_seen = offset + size;
		}

		/* Skip to next field (type, bitfield params, next field delimiter) */
		dmi_skip_to_next_field(&p);
	}

	/* Check if any fields were parsed */
	if (min_seen == (uintptr)-1) {
		return FALSE;
	}

	*min_offset = min_seen;
	*max_offset = max_seen;
	return TRUE;
}

/**
 * Extract fields from structure using stream processing.
 *
 * Processes field specifications on-the-fly without buffering. Automatically caches values when
 * multiple bitfields reference the same offset.
 *
 * Format: name:offset:size:type[:start_bit:end_bit]
 *
 * @param dmi		Pointer to DMI instance.
 * @param window	Pointer to UMA window for accessing memory.
 * @param base_addr	Base virtual address of structure.
 * @param fields_str	Pointer to comma-separated field specifications.
 * @param buf		Pointer to response buffer for command output.
 */
static void
dmi_extract_fields_stream(dmi_info_t *dmi, uma_window_t *window, uma_va_t base_addr,
	const char *fields_str, struct bcmstrbuf *buf)
{
	const char *p = fields_str;
	char name[32];
	uintptr offset, size;
	uint32 start_bit = 0, end_bit = 0;
	uintptr prev_offset = (uintptr)-1;
	uint64 cached = 0;
	uint field_count = 0;
	dmi_field_type_t field_type;
	const dmi_field_type_desc_t *desc;
	bool first = TRUE;
	uint8 raw_buf[DMI_READ_BLOCK_SIZE];
	uint bytes_remaining, chunk_size;
	uint32 chunk_offset;

	ASSERT(window);

	/* Output fields array header */
	bcm_bprintf(buf, "\"fields\":[");

	while (*p) {
		/* Parse: name:offset:size:type[:start:end] */
		if (!dmi_parse_field_name(&p, name, sizeof(name))) {
			break;
		}

		offset = dmi_parse_number(&p);
		if (*p == ':') p++;
		size   = dmi_parse_number(&p);
		if (*p == ':') p++;

		field_type = dmi_parse_and_validate_field_type(&p, size);
		if (field_type == DMI_FIELD_TYPE_INVALID) {
			bcm_bprintf(buf, "%s{\"error\":\"invalid_type\",\"field\":\"%s\"}",
				first ? "" : ",", name);
			dmi_skip_to_next_field(&p);
			continue;
		}

		desc = dmi_field_type_get_desc(field_type);

		if (field_type == DMI_FIELD_TYPE_BITFIELD) {
			start_bit = dmi_parse_number(&p);
			if (*p == ':') p++;
			end_bit   = dmi_parse_number(&p);
		}

		/* Read value if offset changed (automatic caching for bitfields)
		 * Caching enables multiple bitfields to extract from same parent field
		 * without re-reading.
		 */
		if (offset != prev_offset) {
			uma_va_t field_addr = uma_offset_va(base_addr, offset);

			/* RAW type never uses cache */
			if (field_type != DMI_FIELD_TYPE_RAW) {
				cached = 0;
				uma_read_va(window, field_addr, &cached,
					MIN(size, sizeof(cached)));
#if !defined(IL_BIGENDIAN)
				/* Endianness conversion for multi-byte integer types */
				if (desc->needs_swap) {
					switch (size) {
						case 2: cached = bcmswap16((uint16)cached); break;
						case 4: cached = bcmswap32((uint32)cached); break;
						case 8: cached = bcmswap64(cached); break;
					}
				}
#endif /* !IL_BIGENDIAN */
				prev_offset = offset;
			} else {
				/* RAW field, invalidate cache */
				prev_offset = (uintptr)-1;
			}
		}

		/* Output field value */
		if (field_type == DMI_FIELD_TYPE_BITFIELD) {
			uint64 mask      = (1ULL << (end_bit - start_bit + 1)) - 1;
			uint64 extracted = (cached >> start_bit) & mask;
			uint   out_size  = (end_bit - start_bit + 1) <= 32 ? 4 : 8;

			bcm_bprintf(buf,
				"%s{\"name\":\"%s\",\"type\":\"bitfield\","
				"\"bits\":\"%u-%u\",\"value\":\"",
				first ? "" : ",", name, start_bit, end_bit);
			dmi_field_type_format_value(buf, extracted, out_size);
			bcm_bprintf(buf, "\"}");
		} else if (field_type == DMI_FIELD_TYPE_RAW) {
			bcm_bprintf(buf,
				"%s{\"name\":\"%s\",\"type\":\"raw\","
				"\"offset\":\"0x%lx\",\"size\":%u,\"value\":\"",
				first ? "" : ",", name, (unsigned long)offset, size);

			bytes_remaining = size;
			chunk_offset = 0;

			while (bytes_remaining > 0) {
				uma_va_t chunk_addr;

				chunk_size = MIN(bytes_remaining, sizeof(raw_buf));
				chunk_addr = uma_offset_va(base_addr, offset + chunk_offset);

				uma_read_va(window, chunk_addr, raw_buf, chunk_size);
				bcm_bprhex_fast(buf, raw_buf, chunk_size, FALSE);

				bytes_remaining -= chunk_size;
				chunk_offset    += chunk_size;
			}
			bcm_bprintf(buf, "\"}");
		} else if (field_type >= DMI_FIELD_TYPE_S8 && field_type <= DMI_FIELD_TYPE_S64) {
			/* Signed integer types */
			int64 signed_val = 0;

			/* Sign-extend based on size */
			switch (size) {
				case 1: signed_val = (int8)cached; break;
				case 2: signed_val = (int16)cached; break;
				case 4: signed_val = (int32)cached; break;
				case 8: signed_val = (int64)cached; break;
			}

			bcm_bprintf(buf,
				"%s{\"name\":\"%s\",\"type\":\"%s\","
				"\"offset\":\"0x%lx\",\"size\":%u,\"value\":\"%lld\"}",
				first ? "" : ",", name, desc->name,
				(unsigned long)offset, size, (long long)signed_val);
		} else if (field_type == DMI_FIELD_TYPE_STRING) {
			/* Null-terminated string */
			char str_buf[257];
			uint str_len, max_len = MIN(size, sizeof(str_buf) - 1);
			uma_va_t str_addr = uma_offset_va(base_addr, offset);

			uma_read_va(window, str_addr, str_buf, max_len);
			str_buf[max_len] = '\0';

			/* Find actual string length (up to first null or max_len) */
			for (str_len = 0; str_len < max_len && str_buf[str_len] != '\0'; str_len++);
			str_buf[str_len] = '\0';

			bcm_bprintf(buf,
				"%s{\"name\":\"%s\",\"type\":\"string\","
				"\"offset\":\"0x%lx\",\"size\":%u,\"value\":\"%s\"}",
				first ? "" : ",", name, (unsigned long)offset, size, str_buf);
		} else if (field_type == DMI_FIELD_TYPE_STRING_FIXED) {
			/* Fixed-size string (not null-terminated) */
			char str_buf[257];
			uint str_len = MIN(sizeof(str_buf) - 1, size);
			uma_va_t str_addr = uma_offset_va(base_addr, offset);

			uma_read_va(window, str_addr, str_buf, str_len);
			str_buf[str_len] = '\0';

			bcm_bprintf(buf,
				"%s{\"name\":\"%s\",\"type\":\"string_fixed\","
				"\"offset\":\"0x%lx\",\"size\":%u,\"value\":\"%s\"}",
				first ? "" : ",", name, (unsigned long)offset, size, str_buf);
		} else if (field_type == DMI_FIELD_TYPE_ARRAY) {
			/* Array of values */
			uint i;
			uint stored_offset = (uint)offset;
			uint stored_size = size;
			uma_va_t array_addr = uma_offset_va(base_addr, offset);
			uint8 array_buf[256];

			bytes_remaining = stored_size;
			chunk_offset = 0;

			bcm_bprintf(buf,
				"%s{\"name\":\"%s\",\"type\":\"array\","
				"\"offset\":\"0x%lx\",\"size\":%u,\"value\":[",
				first ? "" : ",", name, (unsigned long)stored_offset, stored_size);

			/* Read array in chunks */
			while (bytes_remaining > 0) {
				chunk_size = MIN(bytes_remaining, sizeof(array_buf));

				uma_read_va(window, uma_offset_va(array_addr, chunk_offset),
					array_buf, chunk_size);

				for (i = 0; i < chunk_size; i++) {
					bcm_bprintf(buf, "%s\"0x%02x\"",
						(chunk_offset + i) > 0 ? "," : "", array_buf[i]);
				}

				bytes_remaining -= chunk_size;
				chunk_offset    += chunk_size;
			}

			bcm_bprintf(buf, "]}");
		} else {
			/* Standard unsigned integer types */
			bcm_bprintf(buf,
				"%s{\"name\":\"%s\",\"type\":\"%s\","
				"\"offset\":\"0x%lx\",\"size\":%u,\"value\":\"",
				first ? "" : ",", name, desc->name, (unsigned long)offset, size);
			dmi_field_type_format_value(buf, cached, size);
			bcm_bprintf(buf, "\"}");
		}

		field_count++;
		first = FALSE;
		dmi_skip_to_next_field(&p);
	}

	bcm_bprintf(buf, "],\"field_count\":%u", field_count);
}

// #endregion

// #region Command handlers

/**
 * Check if buffer overflowed during response generation and report error.
 *
 * Call this after generating a response to detect buffer overflow. If overflow
 * is detected, reinitializes buffer and writes error response.
 *
 * @param buf		Pointer to response buffer for command output.
 * @param suggestion	Pointer to suggestion for resolving overflow.
 * @return		TRUE if overflow detected, FALSE if buffer OK.
 */
static bool
dmi_check_buffer_overflow(struct bcmstrbuf *buf, const char *suggestion)
{
	if (BCMSTRBUF_FULL(buf)) {
		bcm_binit(buf, buf->origbuf, buf->origsize);
		dmi_json_error(buf, DMI_ERR_RSP_TOO_LARGE, "response_too_large",
			"Response exceeded available buffer space",
			suggestion,
			NULL, NULL);
		return TRUE;
	}
	return FALSE;
}

/**
 * Handle 'dmi status' sub-command.
 *
 * @param dmi		Pointer to DMI instance.
 * @param buf		Pointer to response buffer for command output.
 */
static void
dmi_cmd_status(dmi_info_t *dmi, struct bcmstrbuf *buf)
{
	uma_window_t *window;
	uma_info_t *uma;
	bool first;
	uint count = 0;

	/* Print basic DMI status */
	bcm_bprintf(buf,
		"{\"status\":\"SUCCESS\","
		"\"api_version\":%d,"
		"\"platform\":\"%s\","
		"\"pointer_size\":%u,"
		"\"endianness\":\"%s\","
		"\"validation\":\"enabled\"",
		DMI_API_VERSION,
#if defined(DONGLEBUILD)
		"FD",
#else /* !DONGLEBUILD  */
		"NIC",
#endif /* !DONGLEBUILD */
		(uint)sizeof(void*),
#if defined(IL_BIGENDIAN)
		"BE"
#else /* defined(IL_BIGENDIAN) */
		"LE"
#endif /* defined(IL_BIGENDIAN) */
	);

	/* List all UMA windows */
	bcm_bprintf(buf, ",\"windows\":[");
	first = TRUE;

	uma = uma_get_inst(dmi->osh);
	if (uma != NULL) {
		int ch;
		for (ch = 0; ch < UMA_CHANNEL_COUNT; ch++) {
			window = uma->channel_info[ch].windows;
			for (; window != NULL; window = window->next) {
				bcm_bprintf(buf, "%s{\"id\":\"%s\",\"type\":\"%s\","
					"\"window_type\":\"%s\",\"addr_pa\":\"0x%08x\","
					"\"size\":%u,\"flags\":\"0x%04x\"}",
					first ? "" : ",",
					window->id,
					window->struct_type ? window->struct_type : "",
					(window->flags & UMA_WINDOW_FLAG_MEMORY_BACKED) ?
						"memory" : "register",
					window->addr_pa,
					window->size,
					window->flags);
				first = FALSE;
				count++;
			}
		}
	}

	bcm_bprintf(buf, "],\"window_count\":%u}\n", count);

	dmi_check_buffer_overflow(buf, "Too many windows to list in single response");
}

/**
 * Handle 'dmi read_mem' sub-command.
 *
 * Supports pointer following and field extraction.
 *
 * Example commands:
 * - `dmi read_mem window:globals count:16`
 * - `dmi read_mem addr:0x12345678 count:32`
 * - `dmi read_mem window:globals offset:0x10 count:8`
 * - `dmi read_mem window:globals follow:0x8 count:8`
 * - `dmi read_mem window:globals fields:magic:0:4:u32,version:4:4:u32`
 *
 * @param dmi		Pointer to DMI instance.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 */
static void
dmi_cmd_read_mem(dmi_info_t *dmi, uint argc, char **argv, struct bcmstrbuf *buf)
{
	uma_addr_set_t addr;
	uma_window_t *window = NULL;
	uma_access_error_t error;
	uint count = 16, word_size = 1;
	const char *follow_str = NULL, *fields_str = NULL, *window_id = NULL;

	if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, TRUE)) {
		bcm_bprintf(buf,
			"{\"command\":\"%s %s\",\"parameters\":["
			"{\"name\":\"window\",\"type\":\"string\",\"required\":true,"
			"\"note\":\"Window ID for the target region\"},"
			"{\"name\":\"addr_pa\",\"type\":\"address\",\"required\":false,"
			"\"note\":\"Physical address, ONE of: addr_pa, addr_wa, or addr_va\"},"
			"{\"name\":\"addr_wa\",\"type\":\"hex\",\"required\":false,"
			"\"note\":\"Window address (offset from window base)\"},"
			"{\"name\":\"addr_va\",\"type\":\"address\",\"required\":false,"
			"\"note\":\"Virtual address\"},"
			"{\"name\":\"count\",\"type\":\"uint\",\"required\":false,\"default\":16},"
			"{\"name\":\"word_size\",\"type\":\"uint\",\"required\":false,"
			"\"default\":1},"
			"{\"name\":\"follow\",\"type\":\"offset_list\",\"required\":false},"
			"{\"name\":\"fields\",\"type\":\"field_spec\",\"required\":false,"
			"\"format\":\"name:offset:size:type[:start_bit:end_bit]\"}]}\n",
			argv[0], argv[1]);
		return;
	}

	if (!bcm_cmd_has_option_str(argc-2, argv+2, "window", &window_id)) {
		dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "window_required",
			"window parameter is mandatory",
			"Specify window:<id> for the target region",
			"dmi read_mem window:globals addr_wa:0x0 count:16", NULL);
		return;
	}

	window = uma_window_find_by_id(dmi->osh, window_id);
	if (window == NULL) {
		dmi_json_error(buf, DMI_ERR_WINDOW_NOT_FOUND, "window_not_found",
			"Specified window ID not found",
			"Check window name using 'dmi status' or 'uma status'",
			"dmi read_mem window:globals addr_wa:0x100 count:16", NULL);
		return;
	}

	if (!dmi_parse_and_calculate_address(argc-2, argv+2, window, &addr)) {
		dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "missing_address",
			"Must specify one of: addr_pa, addr_wa, or addr_va",
			"Provide addr_pa:<addr>, addr_wa:<offset>, or addr_va:<addr>",
			"dmi read_mem window:globals addr_va:0x12345678 count:16", NULL);
		return;
	}

	(void)bcm_cmd_has_option(argc-2, argv+2, "count", &count);
	(void)bcm_cmd_has_option(argc-2, argv+2, "word_size", &word_size);
	(void)bcm_cmd_has_option_str(argc-2, argv+2, "follow", &follow_str);
	(void)bcm_cmd_has_option_str(argc-2, argv+2, "fields", &fields_str);

	if (!(word_size == 1 || word_size == 2 || word_size == 4 || word_size == 8)) {
		dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "invalid_word_size",
			"word_size must be 1, 2, 4, or 8",
			"Use word_size:1, word_size:2, word_size:4, or word_size:8",
			"dmi read_mem addr_va:0x... count:8 word_size:4", NULL);
		return;
	}

	if (count % word_size != 0) {
		dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "invalid_count_alignment",
			"count must be a multiple of word_size",
			"Adjust count to be a multiple of the requested word_size",
			"dmi read_mem addr_va:0x... count:8 word_size:4", NULL);
		return;
	}

	/* Execute pointer following if requested */
	if (follow_str) {
		uma_va_t final_va;

		/* Pointer following is only allowed for memory-backed windows. */
		if ((window->flags & UMA_WINDOW_FLAG_MEMORY_BACKED) == 0) {
			dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "register_window",
				"Pointer following not allowed on register windows",
				"Use memory-backed window (globals, wlc, or memory region)",
				"dmi read_mem window:globals follow:0x8 count:8", NULL);
			return;
		}

		final_va = dmi_follow_pointers(dmi, &window, follow_str, addr.addr_va, buf);
		if (final_va == NULL) {
			return;
		}

		/* Update address structure with final addresses */
		addr.addr_va = final_va;
		uma_window_calculate_addresses(window, UMA_ADDR_TYPE_VA, &addr);
	}

	if (fields_str) {
		/* Field extraction */
		uintptr min_offset, max_offset, range_size;
		uma_va_t field_base;

		if (!dmi_compute_field_range(fields_str, &min_offset, &max_offset)) {
			dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "field_spec_parse_error",
				"Failed to parse field specification format",
				"Check field spec format: name:offset:size:type[:start:end]",
				"dmi read_mem window:globals addr_wa:0x0 "
				"fields:'magic:0x0:4:u32,size:0x4:4:u32' count:0", NULL);
			return;
		}

		range_size = max_offset - min_offset;
		field_base = uma_offset_va(addr.addr_va, min_offset);

		/* Validate entire accessed range once */
		error = uma_validate_access_params(window, uma_va_to_wa(window, field_base),
			range_size, UMA_ACCESS_BULK, UMA_OP_READ);
		if (error != UMA_ACCESS_OK) {
			dmi_json_error(buf, DMI_ERR_OUT_OF_RANGE, "field_range_validation",
				"Field extraction range validation failed",
				"Check field offsets, sizes, and alignment requirements",
				NULL, uma_access_error_to_string(error));
			return;
		}

		bcm_bprintf(buf,
			"{\"status\":\"READ_SUCCESS\","
			"\"addr_pa\":\"" FORMAT_PA "\",\"addr_va\":\"" FORMAT_VA "\","
			"\"addr_wa\":\"0x%x\",\"endian\":\"BE\",",
			addr.addr_pa, addr.addr_va, addr.addr_wa);

		dmi_extract_fields_stream(dmi, window, addr.addr_va, fields_str, buf);
		bcm_bprintf(buf, "}\n");

		dmi_check_buffer_overflow(buf,
			"Reduce field count, read fields in batches, or read as raw memory block");
	} else {
		/* Regular read */
		error = uma_validate_access_params(window, addr.addr_wa, count,
			UMA_ACCESS_BULK, UMA_OP_READ);
		if (error != UMA_ACCESS_OK) {
			dmi_json_error(buf, DMI_ERR_UMA_ACCESS, "read_validation_failed",
				"Memory read validation failed",
				"Check address, size, word_size, and alignment",
				NULL, uma_access_error_to_string(error));
			return;
		}

		bcm_bprintf(buf,
			"{\"status\":\"READ_SUCCESS\","
			"\"addr_pa\":\"" FORMAT_PA "\",\"addr_va\":\"" FORMAT_VA "\","
			"\"addr_wa\":\"0x%x\",\"count\":%u,\"word_size\":%u,\"endian\":\"BE\",",
			addr.addr_pa, addr.addr_va, addr.addr_wa, count, word_size);

		dmi_read_memory(dmi, window, addr.addr_va, count, word_size, buf);
		bcm_bprintf(buf, "}\n");

		dmi_check_buffer_overflow(buf,
			"Reduce count parameter or read in smaller chunks");
	}
}

/**
 * Handle 'dmi write_mem' sub-command.
 *
 * Writes data to memory directly. Supports pointer following.
 *
 * Example commands:
 * - `dmi write_mem addr:0x12345678 data:deadbeef`
 * - `dmi write_mem window:test offset:0x10 data:cafebabe`
 * - `dmi write_mem window:test follow:0x8 data:12345678`
 *
 * @param dmi		Pointer to DMI instance.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 */
static void
dmi_cmd_write_mem(dmi_info_t *dmi, uint argc, char **argv, struct bcmstrbuf *buf)
{
	uma_addr_set_t addr;
	uma_window_t *window = NULL;
	uma_access_error_t error;
	dmi_error_code_t write_error;
	const char *hex_data = NULL, *follow_str = NULL, *window_id = NULL;
	uint count, word_size = 1;

	if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, TRUE)) {
		bcm_bprintf(buf,
			"{\"command\":\"%s %s\",\"parameters\":["
			"{\"name\":\"window\",\"type\":\"string\",\"required\":false,"
			"\"note\":\"Window ID (optional for memory, uses shared window "
			"if omitted)\"},"
			"{\"name\":\"addr_pa\",\"type\":\"address\",\"required\":false,"
			"\"note\":\"Physical address, ONE of: addr_pa, addr_wa, or addr_va\"},"
			"{\"name\":\"addr_wa\",\"type\":\"hex\",\"required\":false,"
			"\"note\":\"Window address (offset from window base)\"},"
			"{\"name\":\"addr_va\",\"type\":\"address\",\"required\":false,"
			"\"note\":\"Virtual address\"},"
			"{\"name\":\"data\",\"type\":\"hex_string\",\"required\":true},"
			"{\"name\":\"word_size\",\"type\":\"uint\",\"required\":false,"
			"\"default\":1},"
			"{\"name\":\"follow\",\"type\":\"offset_list\",\"required\":false}]}\n",
			argv[0], argv[1]);
		return;
	}

	if (!bcm_cmd_has_option_str(argc-2, argv+2, "window", &window_id)) {
		dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "window_required",
			"window parameter is mandatory",
			"Specify window:<id> for the target region",
			"dmi write_mem window:globals addr_wa:0x100 data:deadbeef", NULL);
		return;
	}

	window = uma_window_find_by_id(dmi->osh, window_id);
	if (window == NULL) {
		dmi_json_error(buf, DMI_ERR_WINDOW_NOT_FOUND, "window_not_found",
			"Specified window ID not found",
			"Check window name using 'dmi status' or 'uma status'",
			"dmi write_mem window:globals addr_wa:0x100 data:deadbeef", NULL);
		return;
	}

	if (!dmi_parse_and_calculate_address(argc-2, argv+2, window, &addr)) {
		dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "missing_address",
			"Must specify one of: addr_pa, addr_wa, or addr_va",
			"Provide addr_pa:<addr>, addr_wa:<offset>, or addr_va:<addr>",
			"dmi write_mem window:globals addr_va:0x12345678 data:deadbeef", NULL);
		return;
	}

	(void)bcm_cmd_has_option_str(argc-2, argv+2, "data", &hex_data);
	if (!hex_data) {
		dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "missing_data",
			"data parameter required",
			"Provide data:<hex_string>",
			"dmi write_mem addr:0x... data:deadbeef", NULL);
		return;
	}

	(void)bcm_cmd_has_option(argc-2, argv+2, "word_size", &word_size);
	(void)bcm_cmd_has_option_str(argc-2, argv+2, "follow", &follow_str);

	if (!(word_size == 1 || word_size == 2 || word_size == 4 || word_size == 8)) {
		dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "invalid_word_size",
			"word_size must be 1, 2, 4, or 8",
			"Use word_size:1, word_size:2, word_size:4, or word_size:8",
			"dmi write_mem addr:0x... data:deadbeef word_size:4", NULL);
		return;
	}

	if (hex_data[0] == '0' && bcm_toupper(hex_data[1]) == 'X') {
		hex_data += 2;
	}

	count = strlen(hex_data);
	if (count == 0 || (count & 1)) {
		dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "invalid_hex_data",
			"Hex data must have even number of digits",
			"Provide complete byte pairs",
			"dmi write_mem addr:0x... data:deadbeef (not data:deadbee)", NULL);
		return;
	}
	count /= 2;

	if (count % word_size != 0) {
		dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "invalid_data_alignment",
			"data length in bytes must be a multiple of word_size",
			"Adjust data to be a multiple of the requested word_size",
			"dmi write_mem addr:0x... data:deadbeef word_size:4", NULL);
		return;
	}

	if (count > DMI_WRITE_MAX_BLOCK_SIZE) {
		dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "data_too_large",
			"Data size exceeds maximum (1024 bytes)",
			"Reduce data size",
			"dmi write_mem addr:0x... data:<max_2048_hex_chars>", NULL);
		return;
	}

	/* Execute pointer following if requested */
	if (follow_str) {
		uma_va_t final_va;

		/* Pointer following is only allowed for memory-backed windows. */
		if ((window->flags & UMA_WINDOW_FLAG_MEMORY_BACKED) == 0) {
			dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "register_window",
				"Pointer following not allowed on register windows",
				"Use memory-backed window (globals, wlc, or memory region)",
				"dmi write_mem window:globals follow:0x8 data:deadbeef", NULL);
			return;
		}

		final_va = dmi_follow_pointers(dmi, &window, follow_str, addr.addr_va, buf);
		if (final_va == NULL) {
			return;
		}

		addr.addr_va = final_va;
		uma_window_calculate_addresses(window, UMA_ADDR_TYPE_VA, &addr);
	}

	error = uma_validate_access_params(window, addr.addr_wa, count,
		UMA_ACCESS_BULK, UMA_OP_WRITE);
	if (error != UMA_ACCESS_OK) {
		dmi_json_error(buf, DMI_ERR_UMA_ACCESS, "write_validation_failed",
			"Memory write validation failed",
			"Check address, size, word_size, alignment, and READONLY flag",
			NULL, uma_access_error_to_string(error));
		return;
	}

	write_error = dmi_write_memory(dmi, window, addr.addr_va, hex_data, count, word_size);
	if (write_error != DMI_ERR_SUCCESS) {
		dmi_json_error(buf, write_error, "write_error",
			write_error == DMI_ERR_ADDR_VALIDATION ?
				"Address validation failed" : "Failed to write data to memory",
			"Check address validity and alignment",
			"dmi write_mem window:globals addr_wa:0x... data:deadbeef", NULL);
		return;
	}

	bcm_bprintf(buf, "{\"status\":\"WRITE_SUCCESS\","
		"\"addr_pa\":\"" FORMAT_PA "\",\"addr_va\":\"" FORMAT_VA "\","
		"\"addr_wa\":\"0x%x\",\"count\":%u,\"word_size\":%u,\"endian\":\"BE\"}\n",
		addr.addr_pa, addr.addr_va, addr.addr_wa, count, word_size);
}

/**
 * Handle 'dmi read_reg' sub-command.
 *
 * Example commands:
 * - `dmi read_reg window:PCIE_0 addr_pa:0x18000000`
 * - `dmi read_reg window:PCIE_0 addr_wa:0x100 count:4`
 *
 * @param dmi		Pointer to DMI instance.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 */
static void
dmi_cmd_read_reg(dmi_info_t *dmi, uint argc, char **argv, struct bcmstrbuf *buf)
{
	uma_addr_set_t addr;
	uma_window_t *window;
	uma_access_error_t error;
	const char *window_id = NULL;
	uint32 count = 1, i;

	if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, TRUE)) {
		bcm_bprintf(buf,
			"{\"command\":\"%s %s\",\"parameters\":["
			"{\"name\":\"window\",\"type\":\"string\",\"required\":true,"
			"\"note\":\"Window ID (e.g., PCIE_0, PCIE_1)\"},"
			"{\"name\":\"addr_pa\",\"type\":\"address\",\"required\":false,"
			"\"note\":\"Physical address, ONE of: addr_pa, addr_wa, or addr_va\"},"
			"{\"name\":\"addr_wa\",\"type\":\"hex\",\"required\":false,"
			"\"note\":\"Window address (offset from window base)\"},"
			"{\"name\":\"addr_va\",\"type\":\"address\",\"required\":false,"
			"\"note\":\"Virtual address\"},"
			"{\"name\":\"count\",\"type\":\"uint\",\"required\":false,\"default\":1}"
			"]}\n",
			argv[0], argv[1]);
		return;
	}

	if (!bcm_cmd_has_option_str(argc-2, argv+2, "window", &window_id)) {
		dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "window_required",
			"Window parameter is mandatory for register access",
			"Specify window:<id> for the register core",
			"dmi read_reg window:PCIE_0 addr_pa:0x18000000", NULL);
		return;
	}

	window = uma_window_find_by_id(dmi->osh, window_id);
	if (window == NULL) {
		dmi_json_error(buf, DMI_ERR_WINDOW_NOT_FOUND, "window_not_found",
			"Specified window ID not found",
			"Check window name using 'dmi status' or 'uma status'",
			"dmi read_reg window:PCIE_0 addr_pa:0x18000000", NULL);
		return;
	}

	if (!dmi_parse_and_calculate_address(argc-2, argv+2, window, &addr)) {
		dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "missing_address",
			"Must specify one of: addr_pa, addr_wa, or addr_va",
			"Provide addr_pa:<addr>, addr_wa:<offset>, or addr_va:<addr>",
			"dmi read_reg window:PCIE_0 addr_pa:0x18000000", NULL);
		return;
	}

	(void)bcm_cmd_has_option(argc-2, argv+2, "count", &count);
	if (count == 0) {
		dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "invalid_count",
			"count must be at least 1",
			"Provide valid count",
			"dmi read_reg window:PCIE_0 addr_pa:0x18000000 count:4", NULL);
		return;
	}

	if (window->word_size == 1) {
		dmi_json_error(buf, DMI_ERR_UMA_ACCESS, "reg_read_word_size_invalid",
			"Register read requires a window with word_size 2, 4, or 8",
			"Use read_mem for memory windows (word_size=1)",
			NULL, "window->word_size == 1");
		return;
	}

	error = uma_validate_access_params(window, addr.addr_wa, count * window->word_size,
		UMA_ACCESS_BULK, UMA_OP_READ);
	if (error != UMA_ACCESS_OK) {
		dmi_json_error(buf, DMI_ERR_UMA_ACCESS, "reg_read_validation_failed",
			"Register read validation failed",
			"Check window, address, and count",
			NULL, uma_access_error_to_string(error));
		return;
	}

	bcm_bprintf(buf, "{\"status\":\"REG_READ_SUCCESS\","
		"\"window_id\":\"%s\",\"addr_pa\":\"" FORMAT_PA "\",\"addr_va\":\"" FORMAT_VA "\","
		"\"addr_wa\":\"0x%x\",\"count\":%u,\"values\":[",
		window->id, addr.addr_pa, addr.addr_va, addr.addr_wa, count);

	for (i = 0; i < count; i++) {
		uma_pa_t current_addr_pa = uma_offset_pa(addr.addr_pa, i * window->word_size);
		uint64 value = 0;

		switch (window->word_size) {
			case 2: value = uma_read16_pa(window, current_addr_pa); break;
			case 4: value = uma_read32_pa(window, current_addr_pa); break;
			case 8: value = uma_read64_pa(window, current_addr_pa); break;
			default: ASSERT(FALSE); break;
		}

		if (window->word_size == 8) {
			bcm_bprintf(buf, "%s\"0x%016llx\"", i > 0 ? "," : "",
				(unsigned long long)value);
		} else {
			bcm_bprintf(buf, "%s\"0x%0*x\"", i > 0 ? "," : "",
				window->word_size * 2, (uint32)value);
		}
	}

	bcm_bprintf(buf, "]}\n");

	dmi_check_buffer_overflow(buf,
		"Reduce count parameter or read registers in smaller batches");
}

/**
 * Handle 'dmi write_reg' sub-command.
 *
 * Example commands:
 * - `dmi write_reg window:PCIE_0 addr_pa:0x18000100 value:0xdeadbeef`
 * - `dmi write_reg window:PCIE_0 addr_wa:0x100 value:0xdeadbeef`
 *
 * @warning Not all registers are writable. Hardware protection may cause firmware traps.
 *
 * @param dmi		Pointer to DMI instance.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 */
static void
dmi_cmd_write_reg(dmi_info_t *dmi, uint argc, char **argv, struct bcmstrbuf *buf)
{
	uma_addr_set_t addr;
	uma_window_t *window;
	uma_access_error_t error;
	const char *window_id = NULL;
	uint64 value;

	if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, TRUE)) {
		bcm_bprintf(buf,
			"{\"command\":\"%s %s\",\"parameters\":["
			"{\"name\":\"window\",\"type\":\"string\",\"required\":true,"
			"\"note\":\"Window ID (e.g., PCIE_0, PCIE_1)\"},"
			"{\"name\":\"addr_pa\",\"type\":\"address\",\"required\":false,"
			"\"note\":\"Physical address, ONE of: addr_pa, addr_wa, or addr_va\"},"
			"{\"name\":\"addr_wa\",\"type\":\"hex\",\"required\":false,"
			"\"note\":\"Window address (offset from window base)\"},"
			"{\"name\":\"addr_va\",\"type\":\"address\",\"required\":false,"
			"\"note\":\"Virtual address\"},"
			"{\"name\":\"value\",\"type\":\"uint64\",\"required\":true}]}\n",
			argv[0], argv[1]);
		return;
	}

	if (!bcm_cmd_has_option_str(argc-2, argv+2, "window", &window_id)) {
		dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "window_required",
			"Window parameter is mandatory for register access",
			"Specify window:<id> for the register core",
			"dmi write_reg window:PCIE_0 addr_pa:0x18000100 value:0xdeadbeef", NULL);
		return;
	}

	window = uma_window_find_by_id(dmi->osh, window_id);
	if (window == NULL) {
		dmi_json_error(buf, DMI_ERR_WINDOW_NOT_FOUND, "window_not_found",
			"Specified window ID not found",
			"Check window name using 'dmi status' or 'uma status'",
			"dmi write_reg window:PCIE_0 addr_pa:0x18000100 value:0xdeadbeef", NULL);
		return;
	}

	if (!dmi_parse_and_calculate_address(argc-2, argv+2, window, &addr)) {
		dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "missing_address",
			"Must specify one of: addr_pa, addr_wa, or addr_va",
			"Provide addr_pa:<addr>, addr_wa:<offset>, or addr_va:<addr>",
			"dmi write_reg window:PCIE_0 addr_pa:0x18000100 value:0xdeadbeef", NULL);
		return;
	}

	if (!bcm_cmd_has_option_u64(argc-2, argv+2, "value", &value)) {
		dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "missing_value",
			"value parameter required",
			"Provide value:<hex>",
			"dmi write_reg window:PCIE_0 addr_pa:0x... value:0xdeadbeef", NULL);
		return;
	}

	if (window->word_size == 1) {
		dmi_json_error(buf, DMI_ERR_UMA_ACCESS, "reg_write_word_size_invalid",
			"Register write requires a window with word_size 2, 4, or 8",
			"Use write_mem for memory windows (word_size=1)",
			NULL, "window->word_size == 1");
		return;
	}

	error = uma_validate_access_params(window, addr.addr_wa, window->word_size,
		UMA_ACCESS_SCALAR, UMA_OP_WRITE);
	if (error != UMA_ACCESS_OK) {
		dmi_json_error(buf, DMI_ERR_UMA_ACCESS, "reg_write_validation_failed",
			"Register write validation failed",
			"Check window, address, and READONLY flag",
			NULL, uma_access_error_to_string(error));
		return;
	}

	switch (window->word_size) {
		case 2: uma_write16_pa(window, addr.addr_pa, (uint16)value); break;
		case 4: uma_write32_pa(window, addr.addr_pa, (uint32)value); break;
		case 8: uma_write64_pa(window, addr.addr_pa, value); break;
		default: ASSERT(FALSE); break;
	}

	if (window->word_size == 8) {
		bcm_bprintf(buf, "{\"status\":\"REG_WRITE_SUCCESS\","
			"\"window_id\":\"%s\",\"addr_pa\":\"" FORMAT_PA
			"\",\"addr_va\":\"" FORMAT_VA "\","
			"\"addr_wa\":\"0x%x\",\"value\":\"0x%016llx\"}\n",
			window->id, addr.addr_pa, addr.addr_va, addr.addr_wa,
			(unsigned long long)value);
	} else {
		bcm_bprintf(buf, "{\"status\":\"REG_WRITE_SUCCESS\","
			"\"window_id\":\"%s\",\"addr_pa\":\"" FORMAT_PA
			"\",\"addr_va\":\"" FORMAT_VA "\","
			"\"addr_wa\":\"0x%x\",\"value\":\"0x%0*x\"}\n",
			window->id, addr.addr_pa, addr.addr_va, addr.addr_wa,
			window->word_size * 2, (uint32)value);
	}
}

/**
 * Handle 'dmi batch' sub-command.
 *
 * Executes a batch of DMI commands and returns results as JSON array.
 * Default: continues on error (AI-friendly for exploratory operations).
 * Use stop_on_error:1 flag to stop on first error.
 *
 * Example commands:
 * - `dmi batch "read_mem window:globals count:16" "read_mem window:wlc count:8"`
 * - `dmi batch "status" "read_mem window:globals count:4"`
 *
 * @param dmi		Pointer to DMI instance.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 */
static void
dmi_cmd_batch(dmi_info_t *dmi, uint argc, char **argv, struct bcmstrbuf *buf)
{
	uint cmd_count = 0, success_count = 0, i, stop_on_error = 0;

	if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, TRUE)) {
		bcm_bprintf(buf,
			"{\"command\":\"%s %s\",\"description\":"
			"\"Execute multiple DMI commands in sequence\","
			"\"usage\":\"Commands follow as additional arguments after 'batch'. "
			"Use stop_on_error:1 to stop on first error.\"}\n",
			argv[0], argv[1]);
		return;
	}

	(void)bcm_cmd_has_option(argc-1, argv+1, "stop_on_error", &stop_on_error);

	bcm_bprintf(buf, "{\"batch_status\":\"PROCESSING\",\"results\":[\n");

	/* Execute each command */
	for (i = 2; i < argc; i++) {
		char *cmd = argv[i];
		char *cmd_argv[11];	/* Max 11 tokens: "dmi" + command + 9 args */
		uint cmd_argc = 0;
		char *p = cmd;
		char *token_start;

		/* Skip empty commands */
		if (!cmd || !*cmd) {
			continue;
		}

		/* Prepend "dmi" to match expected argv format */
		cmd_argv[cmd_argc++] = "dmi";

		/* Parse command string into tokens (space-separated) */
		while (*p && cmd_argc < 11) {
			/* Skip whitespace */
			while (*p == ' ' || *p == '\t') p++;
			if (!*p) break;

			token_start = p;
			while (*p && *p != ' ' && *p != '\t') p++;
			if (*p) {
				*p = '\0';
				p++;
			}

			cmd_argv[cmd_argc++] = token_start;
		}

		if (cmd_argc == 0) {
			continue;
		}

		/* Execute the command, output directly to batch buffer */
		cmd_count++;
		if (i > 2) {
			bcm_bprintf(buf, ",\n");
		}

		if (cmd_argc < 2) {
			bcm_bprintf(buf,
				"{\"status\":\"ERROR\",\"error_code\":%d,"
				"\"reason\":\"invalid_command\","
				"\"details\":\"empty_command\"}",
				BCME_BADARG);
			if (stop_on_error) break;
		} else if (strncmp(cmd_argv[1], "read_mem", INT_MAX) == 0) {
			dmi_cmd_read_mem(dmi, cmd_argc, cmd_argv, buf);
			success_count++;
		} else if (strncmp(cmd_argv[1], "write_mem", INT_MAX) == 0) {
			dmi_cmd_write_mem(dmi, cmd_argc, cmd_argv, buf);
			success_count++;
		} else if (strncmp(cmd_argv[1], "read_reg", INT_MAX) == 0) {
			dmi_cmd_read_reg(dmi, cmd_argc, cmd_argv, buf);
			success_count++;
		} else if (strncmp(cmd_argv[1], "write_reg", INT_MAX) == 0) {
			dmi_cmd_write_reg(dmi, cmd_argc, cmd_argv, buf);
			success_count++;
		} else if (strncmp(cmd_argv[1], "status", INT_MAX) == 0) {
			dmi_cmd_status(dmi, buf);
			success_count++;
		} else {
			bcm_bprintf(buf,
				"{\"status\":\"ERROR\",\"error_code\":%d,"
				"\"reason\":\"unknown_command\","
				"\"details\":\"command_not_recognized\"}",
				DMI_ERR_INVALID_PARAM);
			if (stop_on_error) break;
		}
	}

	bcm_bprintf(buf, "\n],\"batch_result\":\"COMPLETE\","
		"\"total_operations\":%u,\"successful\":%u,\"failed\":%u}\n",
		cmd_count, success_count, cmd_count - success_count);

	dmi_check_buffer_overflow(buf, "Reduce number of batch commands or execute separately");
}

// #endregion

/**
 * Handle 'dmi' command.
 *
 * dmi status
 *	Returns globals_t structure information (address, size, magic, version).
 *	Output: JSON format for AI automation.
 *
 * dmi read_mem addr:<address> [count:<count>] [word_size:<size>]
 *	Read memory from specified virtual address.
 *	- Option 'count' specifies bytes to read (default: 16).
 *	- Option 'word_size' controls array element size for endianness conversion
 *	  (1, 2, 4, or 8, default: 1).
 *	Output: JSON format with hex data in BE format.
 *
 * dmi write_mem addr:<address> data:0x<hex_string> [word_size:<size>]
 *	Write data to specified virtual address.
 *	- Data must be provided as hex string in BE format.
 *	- Option 'word_size' controls array element size for endianness conversion
 *	  (1, 2, 4, or 8, default: 1).
 *	Output: JSON format confirmation.
 *
 * dmi read_reg addr:<address>
 *	Read register via si_backplane_access.
 *	- Address is physical address from AXI backplane perspective.
 *	- Warning: Not all registers are readable.
 *	Output: JSON format with register value.
 *
 * dmi write_reg addr:<address> value:<value>
 *	Write register via si_backplane_access.
 *	- Address is physical address from AXI backplane perspective.
 *	- Value is 32-bit register value.
 *	- Warning: Not all registers are writable.
 *	Output: JSON format confirmation.
 *
 * dmi batch <command1> <command2> ...
 *	Execute multiple DMI commands in sequence.
 *	- Returns array of results in JSON format.
 *	- Continues on error by default (use stop_on_error:1 to stop on first error).
 *
 * @param context	Pointer to context as specified when registering with @ref
 *			bcm_cmd_add_handler.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 * @return		BCME_OK on success.
 */
int
dmi_cmd(void *context, uint argc, char **argv, struct bcmstrbuf *buf)
{
	dmi_info_t *dmi = (dmi_info_t*)context;

	if (!bcm_cmd_is_cry_for_help(argc, argv, FALSE, TRUE)) {
		if (bcm_cmd_is_arg(argc, argv, 1, "status")) {
			dmi_cmd_status(dmi, buf);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "read_mem")) {
			dmi_cmd_read_mem(dmi, argc, argv, buf);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "write_mem")) {
			dmi_cmd_write_mem(dmi, argc, argv, buf);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "read_reg")) {
			dmi_cmd_read_reg(dmi, argc, argv, buf);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "write_reg")) {
			dmi_cmd_write_reg(dmi, argc, argv, buf);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "batch")) {
			dmi_cmd_batch(dmi, argc, argv, buf);
		} else {
			dmi_json_error(buf, DMI_ERR_INVALID_PARAM, "unknown_command",
				"Command not recognized",
				"Use: status, read_mem, write_mem, read_reg, write_reg, or batch",
				"dmi status", NULL);
		}
	} else {
		bcm_bprintf(buf,
			"{\"command\":\"dmi\",\"subcommands\":["
			"\"status\",\"read_mem\",\"write_mem\",\"read_reg\",\"write_reg\","
			"\"batch\"]}\n");
	}

	return BCME_OK;
}
