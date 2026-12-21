/** \file bcm_cmd.c
 *
 * Command handlers support.
 *
 * See https://confluence.broadcom.net/display/WLAN/Command+handlers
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
 * $Id: bcm_cmd.c 878235 2026-08-30 14:13:24Z $
 */

#include <bcm_cmd.h>
#include <bcm_globals.h>

#if defined(DONGLEBUILD) && defined(RTE_CONS)
#include <rte_cons.h>
#endif /* DONGLEBUILD && RTE_CONS */

typedef struct cmd_handler cmd_handler_t;

struct cmd_handler {
	cmd_handler_t		*next;		/* Next handler */
	const char		*name;		/* Command handler name */
	cmd_handler_fn_t	fn;		/* Command handler function */
	void			*context;	/* Command handler function context data */
};

struct cmd_info {
	osl_t			*osh;
	cmd_handler_t		*handlers;	/* List of registered command handlers */
};

/**
 * Lookup command handler by name.
 *
 * @note This function is called during early init (bcm_cmd_init -> @ref bcm_cmd_add_handler)
 *	 before SW_PAGING is initialized, so it cannot be in pageable memory.
 *
 * @param ci		Pointer to command handler module instance.
 * @param name		Pointer to command name.
 * @return		Pointer to command handler entry, or NULL if not found.
 */
static cmd_handler_t*
cmd_lookup_handler(cmd_info_t *ci, const char *name)
{
	cmd_handler_t *handler = ci->handlers;

	while (handler) {
		if (!strcmp(handler->name, name)) {
			return handler;
		}
		handler = handler->next;
	}
	return NULL;
}

/**
 * Retrieve command handler module instance.
 *
 * @param osh		Pointer to OS handle.
 * @return		Pointer to command handler module instance, or NULL if module not
 *			initialized.
 */
static cmd_info_t*
bcm_cmd_get_inst(osl_t *osh)
{
	globals_t *g = globals(osh);

	/* coverity[deadcode] */
	return g ? g->cmd_instance : NULL;
}

/**
 * Invoke command handler function.
 *
 * @param ci		Pointer to command handler module instance.
 * @param name		Pointer to command name.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 * @return		BCME_OK on success.
 */
static int
BCMPAGEABLEFN(cmd_invoke_handler)(cmd_info_t *ci, const char *name, uint argc, char **argv,
	struct bcmstrbuf *buf)
{
	int ret = BCME_UNSUPPORTED;
	cmd_handler_t *handler;

	ASSERT(name && *name);

	handler = cmd_lookup_handler(ci, name);
	if (handler != NULL) {
		/* Invoke command handler */
		ret = (*handler->fn)(handler->context, argc, argv, buf);
	} else {
#if defined(DONGLEBUILD) && defined(RTE_CONS)
		int_lock_state_t saved;

		int_lock(ci->osh, saved);

		/* Try invoking RTE console command */
		printf_suppress_timestamp(TRUE);
		if (process_ccmd_ex(argc, argv, buf) == TRUE) {
			ret = BCME_OK;
		}
		printf_suppress_timestamp(FALSE);

		int_unlock(ci->osh, saved);
#endif /* DONGLEBUILD && RTE_CONS */
	}

	return ret;
}

/**
 * Handle 'list' command.
 *
 * @param context		Pointer to context as specified when registering with
 *				@ref bcm_cmd_add_handler.
 * @param argc			Argument count passed to the command.
 * @param argv			Pointer to array of argument strings.
 * @param buf			Pointer to response buffer for command output.
 * @return			BCME_OK to indicate success.
 */
static int
BCMPAGEABLEFN(bcm_cmd_list)(void *context, uint argc, char **argv, struct bcmstrbuf *buf)
{
	cmd_info_t *ci = (cmd_info_t*)context;
	cmd_handler_t *handler = ci->handlers;

	/* Fill target string buffer with list of registered handlers. */
	while (handler) {
		bcm_bprintf(buf, "%s\n", handler->name);
		handler = handler->next;
	}

#if defined(DONGLEBUILD) && defined(RTE_CONS)
	bcm_bprintf(buf, "\n"
		"Commands will be executed as console commands when no matching command "
		"handler is found.\nUse 'wl cmd ?' to get a list of console commands.\n");
#endif /* DONGLEBUILD && RTE_CONS */

	return BCME_OK;
}

/**
 * Initialize command handler module.
 *
 * @param osh		Pointer to OS handle.
 * @return		BCME_OK on success.
 */
int
BCMATTACHFN(bcm_cmd_init)(osl_t *osh)
{
	cmd_info_t *ci;

	ASSERT(osh != NULL);
	ASSERT(globals(osh)->cmd_instance == NULL);	/* Only one instance allowed */

	ci = (cmd_info_t*)MALLOCZ(osh, sizeof(cmd_info_t));
	if (ci != NULL) {
		ci->osh = osh;

		/* Store handle in per-driver storage */
		globals(osh)->cmd_instance = ci;

		/* Register 'list'/'help' command handlers to provide a list of commands */
		bcm_cmd_add_handler(osh, "list", bcm_cmd_list, ci);
		bcm_cmd_add_handler(osh, "help", bcm_cmd_list, ci);

		return BCME_OK;
	}

	ASSERT(FALSE);
	return BCME_NOMEM;
}

/**
 * Deinitialize command handler module.
 *
 * @param osh		Pointer to OS handle.
 */
void
BCMATTACHFN(bcm_cmd_deinit)(osl_t *osh)
{
	cmd_info_t *ci;
	cmd_handler_t *handler, *next;

	ci = globals(osh)->cmd_instance;
	if (ci != NULL) {
		handler = ci->handlers;
		while (handler) {
			next = handler->next;
			MFREE(osh, handler, sizeof(cmd_handler_t));
			handler = next;
		}
		MFREE(osh, ci, sizeof(cmd_info_t));

		/* Clear handle in per-driver storage */
		globals(osh)->cmd_instance = NULL;
	}
}

/**
 * Register a command handler.
 *
 * @param osh		Pointer to OS handle.
 * @param name		Pointer to command handler name.
 * @param handler_fn	Command handler function.
 * @param context	Pointer to context data for command handler function.
 * @return		BCME_OK on success.
 */
int
BCMATTACHFN(bcm_cmd_add_handler)(osl_t *osh, const char *name, cmd_handler_fn_t handler_fn,
	void *context)
{
	cmd_handler_t *handler;
	cmd_info_t *ci;

	ASSERT(name && *name);
	ASSERT(handler_fn != NULL);

	ci = bcm_cmd_get_inst(osh);
	if (ci == NULL) {
		return BCME_OK;
	}

	if (cmd_lookup_handler(ci, name) == NULL) {
		handler = (cmd_handler_t*)MALLOCZ(osh, sizeof(cmd_handler_t));
		if (handler != NULL) {
			/* Initialize handler */
			handler->name = name;
			handler->fn = handler_fn;
			handler->context = context;

			/* Add to handlers list */
			handler->next = ci->handlers;
			ci->handlers = handler;

			return BCME_OK;
		}
		return BCME_NOMEM;
	}

	/* A handler is already registered */
	return BCME_BADARG;
}

/**
 * Execute a command.
 *
 * @param osh		Pointer to OS handle.
 * @param name		Pointer to command name.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 * @return		BCME_OK on success.
 */
int
bcm_cmd_execute(osl_t *osh, const char *name, uint argc, char **argv, struct bcmstrbuf *buf)
{
	cmd_info_t *ci;

	ci = globals(osh)->cmd_instance;
	ASSERT(ci != NULL);

	return cmd_invoke_handler(ci, name, argc, argv, buf);
}

/**
 * Handle command IOVAR.
 *
 * This function processes command IOVARs from wl.ko, tokenizes the command string,
 * and executes the appropriate command handler.
 *
 * @param osh		Pointer to OS handle.
 * @param actionid	IOVAR action ID.
 * @param arg		Pointer to arguments.
 * @param alen		Arguments length.
 * @param vsize		Total IOVAR buffer size.
 * @return		BCME_OK on success.
 */
int
BCMPAGEABLEFN(bcm_cmd_handle_iovar)(osl_t *osh, uint32 actionid, void *arg, uint alen, uint vsize)
{
	cmd_info_t *ci = globals(osh)->cmd_instance;
	uint argc, consumed = 0;
	char *args[64], **argv = args;
	struct bcmstrbuf buf;
	int ret;

	/* Commands are query-only - reject SET operations */
	if (IOV_ISSET(actionid)) {
		return BCME_UNSUPPORTED;
	}

	ret = bcm_cmd_tokenize_zsv(arg, alen, argv, &argc, 64, &consumed);
	bcm_binit(&buf, (char*)arg, vsize);

	if (ret == BCME_BUFTOOSHORT) {
		bcm_bprintf(&buf, "ERROR: Command buffer truncated. "
			"Verify command format and message size.\n");
		return ret;
	}

	if (ret == BCME_RANGE) {
		bcm_bprintf(&buf, "ERROR: Too many arguments (limit: 62). "
			"Split into multiple commands.\n");
		return ret;
	}

	if (ret != BCME_OK) {
		bcm_bprintf(&buf, "ERROR: Invalid or incomplete command.\n");
		return ret;
	}

	if (argc < 2) {
		bcm_bprintf(&buf, "ERROR: No command specified.\n");
		return BCME_BUFTOOSHORT;
	}

	/* Guard against unsigned underflow: if consumed+1 >= alen, the response buffer
	 * length (alen - consumed - 1) would wrap to ~UINT_MAX or be zero.
	 */
	if (consumed + 1 >= alen) {
		bcm_bprintf(&buf, "ERROR: Invalid or incomplete command.\n");
		return BCME_BUFTOOSHORT;
	}

	/* Execute command - argv[0] is "cmd", argv[1] is actual command name */
	bcm_binit(&buf, (char*)arg + consumed + 1, alen - consumed - 1);
	ret = cmd_invoke_handler(ci, argv[1], argc-1, argv+1, &buf);
	if (ret != BCME_OK) {
		bcm_binit(&buf, (char*)arg, vsize);
		bcm_bprintf(&buf, "ERROR: Command handler not found.\n");
	}

	return ret;
}

/**
 * Dump command arguments to the console for debugging.
 *
 * Prints argc followed by all argument values in square brackets. This is useful
 * for debugging command parsing and argument handling in command handlers.
 *
 * @param argc		Number of elements in arguments array.
 * @param argv		Pointer to array of argument strings.
 */
void
BCMPAGEABLEFN(bcm_cmd_dump_options)(int argc, char *argv[])
{
#if defined(BCMDBG)
	int i;

	printf("argc=%d", argc);
	for (i = 0; i < argc; i++) {
		printf(" [%s]", argv[i] ? argv[i] : "NULL");
	}
	printf("\n");
#endif /* BCMDBG */
}

/**
 * Check if an argument at a specific index matches a given name.
 *
 * @param argc		Number of elements in arguments array.
 * @param argv		Pointer to array of argument strings.
 * @param index		Index of argument to check.
 * @param name		Pointer to name to compare against.
 * @return		TRUE if index is valid and argument matches name exactly.
 */
bool
BCMPAGEABLEFN(bcm_cmd_is_arg)(int argc, char *argv[], uint index, const char *name)
{
	if (index < argc) {
		return !strncmp(argv[index], name, INT_MAX);
	}
	return FALSE;
}

/**
 * Check if user is requesting help from command arguments.
 *
 * This function detects help requests by checking for "help" or "?" in the
 * argument list. It supports two modes: checking only the first argument
 * (for main command handlers) or checking all arguments (for subcommands).
 * It can optionally show help when no arguments are provided.
 *
 * Expected argv[0] to be the command or subcommand name.
 *
 * @param argc			Number of elements in arguments array.
 * @param argv			Pointer to array of argument strings.
 * @param check_all_args	TRUE to check all arguments, FALSE to only check the first argument.
 * @param help_on_no_args	TRUE to show help when no arguments are provided.
 * @return			TRUE if help should be displayed.
 */
bool
BCMPAGEABLEFN(bcm_cmd_is_cry_for_help)(int argc, char *argv[], bool check_all_args,
	bool help_on_no_args)
{
	int i;

	if (argc < 2) return help_on_no_args;

	for (i = 1; i < argc && argv[i]; i++) {
		if (!strncmp(argv[i], "help", INT_MAX) || !strncmp(argv[i], "?", INT_MAX)) {
			return TRUE;
		}
		if (!check_all_args) {
			break;
		}
	}

	return FALSE;
}

/**
 * Helper function for parsing console commands with string values.
 *
 * Searches specified argument list for the specified option and extracts the string argument
 * if specified. Options are in the format [option]:[value] or [option]=[value].
 *
 * @param argc		Number of elements in arguments array.
 * @param argv		Pointer to array of argument strings.
 * @param option	Pointer to option to search for.
 * @param value		Pointer to location for storing found value, can be NULL.
 * @return		TRUE if option was found.
 */
bool
BCMPAGEABLEFN(bcm_cmd_has_option_str)(int argc, char *argv[], const char *option,
	const char **value)
{
	uint len = strlen(option);

	while (argc) {
		char *offset = argv[argc-1];
		if (!strncmp(offset, option, len)) {
			if (value) {
				offset += len;
				*value = (strchr(":=", *offset) ? ++offset : NULL);
			}
			return TRUE;
		}
		argc--;
	}
	return FALSE;
}

/**
 * Helper function for parsing console commands with numeric values.
 *
 * Searches specified argument list for the specified option and extracts the numeric argument
 * if specified. Options are in the format [option]:[value] or [option]=[value]. Value can have
 * a '0x' prefix to indicate a hexadecimal value.
 *
 * @param argc		Number of elements in arguments array.
 * @param argv		Pointer to array of argument strings.
 * @param option	Pointer to option to search for.
 * @param value		Pointer to location for storing found value, can be NULL.
 * @return		TRUE if option was found.
 */
bool
BCMPAGEABLEFN(bcm_cmd_has_option)(int argc, char *argv[], const char *option, uint *value)
{
	const char *argument = NULL;

	if (bcm_cmd_has_option_str(argc, argv, option, &argument)) {
		if (value && argument && *argument) {
			if (argument[0] == '0' && argument[1] == 'x') {
				*value = (uint)bcm_strtoul(argument+2, NULL, 16);
			} else {
				*value = (uint)bcm_strtoul(argument, NULL, 10);
			}
		}
		return TRUE;
	}

	return FALSE;
}

/**
 * Helper function for parsing console commands with 64-bit numeric values.
 *
 * Searches specified argument list for the specified option and extracts the numeric argument
 * if specified. Options are in the format [option]:[value] or [option]=[value]. Value can have
 * a '0x' prefix to indicate a hexadecimal value.
 *
 * @param argc		Number of elements in arguments array.
 * @param argv		Pointer to array of argument strings.
 * @param option	Pointer to option to search for.
 * @param value		Pointer to location for storing found value, can be NULL.
 * @return		TRUE if option was found.
 */
bool
BCMPAGEABLEFN(bcm_cmd_has_option_u64)(int argc, char *argv[], const char *option, uint64 *value)
{
	const char *argument = NULL;

	if (bcm_cmd_has_option_str(argc, argv, option, &argument)) {
		if (value && argument && *argument) {
			if (argument[0] == '0' && argument[1] == 'x') {
				*value = (uint64)bcm_strtoull(argument+2, NULL, 16);
			} else {
				*value = (uint64)bcm_strtoull(argument, NULL, 10);
			}
		}
		return TRUE;
	}

	return FALSE;
}

/**
 * Helper function for parsing console commands from string buffer.
 *
 * Searches specified string for the specified option and extracts the numeric option
 * value if specified. Numeric options are in the format [option]:[value] or [option]=[value].
 *
 * @param option	Pointer to option to search for.
 * @param args		Pointer to null-terminated argument string.
 * @param value		Pointer to location for storing found value, can be NULL.
 * @return		TRUE if option was found.
 */
bool
BCMPAGEABLEFN(bcm_cmd_has_option_ex)(const char *option, char *args, uint *value)
{
	char *next;
	uint len = strlen(option);

	if (args != NULL) {
		while (*args) {
			next = args;
			while (*next && !bcm_isspace(*next)) {
				++next;
			}

			if (!strncmp(args, option, len)) {
				if (value) {
					args += len;
					*value = (strchr(":=", *args) ? bcm_atoi(++args) : 0);
				}
				return TRUE;
			}

			args = next;
			while (*args && bcm_isspace(*args)) {
				++args;
			}
		}
	}
	return FALSE;
}

/**
 * Convert from zero-separated string to string pointer array.
 *
 * Input string is assumed to be in the format [elem0]\0[elem1]\0 ... [elemN]\0
 * Parsing of the input string stops when length is reached or a zero-sized element is found.
 *
 * Elements in the target string array will point to the corresponding elements in the
 * input string. A final entry pointing to NULL will be added. When the return value of this
 * function indicates success, all strings pointed to by argv are guaranteed to be zero-terminated.
 *
 * @param buffer	Pointer to input buffer.
 * @param length	Input buffer length.
 * @param argv		Pointer to array of argument strings. This array is assumed to have a
 *			minimum capacity of 'num' elements.
 * @param argc		Pointer for storing target string array element count.
 * @param num		Maximum number of arguments (array capacity - 1 for NULL terminator).
 * @param consumed	Pointer for storing number of bytes consumed from buffer.
 * @return		BCME_OK on success, BCME_BUFTOOSHORT if buffer truncated,
 *			BCME_RANGE if too many arguments (>num).
 */
int
BCMPAGEABLEFN(bcm_cmd_tokenize_zsv)(char *buffer, uint length, char **argv, uint *argc, uint num,
	uint *consumed)
{
	char *offset = buffer, *end = buffer + length;

	ASSERT(argv != NULL);
	ASSERT(argc != NULL);
	ASSERT(consumed != NULL);
	ASSERT(num > 0);

	*argc = 0;
	*consumed = 0;

	while (offset < end && *offset && *argc < num - 1) {
		*argv++ = offset;
		(*argc)++;
		while (*offset++) {
			if (offset == end) {
				/* Buffer ended unexpectedly (missing null terminator) */
				*consumed = offset - buffer;
				return BCME_BUFTOOSHORT;
			}
		}
	}
	*argv = NULL;
	*consumed = offset - buffer;

	if (*consumed < length && buffer[*consumed]) {
		return BCME_RANGE;
	}

	return BCME_OK;
}

/**
 * Generate consistent paging footer for command handlers.
 *
 * @param page		Current page number (1-based).
 * @param page_count	Total number of pages.
 * @param desc		Pointer to page description.
 * @param buf		Pointer to response buffer for command output.
 */
void
BCMPAGEABLEFN(bcm_cmd_paging_footer)(uint page, uint page_count, const char *desc,
	struct bcmstrbuf *buf)
{
	bcm_bprintf(buf, "\nPage %u of %u (%s).", page, page_count, desc ? desc : "data");
	if (page < page_count) {
		bcm_bprintf(buf, " More pages available, use page:<n> to view them\n");
	} else {
		bcm_bprintf(buf, "\n");
	}
}
