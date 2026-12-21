/** \file bcm_cmd.c
 *
 * Command handlers support.
 *
 * See https://confluence.broadcom.net/display/WLAN/Command+handlers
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
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: bcm_cmd.c 829909 2023-09-10 10:40:09Z $
 */

#include <bcm_cmd.h>
#include <bcm_globals.h>
#include <wlc.h>

#if defined(DONGLEBUILD) && defined(RTE_CONS)
#include <rte_cons.h>
#endif /* DONGLEBUILD && RTE_CONS */

enum {
	IOV_CMD = 1,				/* Invoke command handler */
	IOV_LAST
};

static const bcm_iovar_t cmd_iovars[] = {
	{"cmd",	IOV_CMD, 0, 0, IOVT_BUFFER, 0},
	{NULL, 0, 0, 0, 0, 0}
};

typedef struct cmd_handler cmd_handler_t;

struct cmd_handler {
	cmd_handler_t		*next;		/* Next handler */
	const char		*name;		/* Command handler name */
	cmd_handler_fn_t	fn;		/* Command handler function */
	void			*context;	/* Command handler function context data */
};

struct cmd_info {
	osl_t			*osh;
	wlc_info_t		*wlc;
	cmd_handler_t		*handlers;	/* List of registered command handlers */
};

/**
 * Lookup command handler by name.
 *
 * @param ci		Command handler module info.
 * @param name		Command handler name.
 * @return		Pointer to command handler info, or NULL if not found.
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
 * Invoke command handler function.
 *
 * @param ci		Command handler module info.
 * @param name		Command handler name.
 * @param argc		Argument count.
 * @param argv		Pointer to argument array.
 * @param buf		Target string buffer.
 * @return		BCME_OK on success.
 */

static int
cmd_invoke_handler(cmd_info_t *ci, const char *name, uint argc, char **argv, struct bcmstrbuf *buf)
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
 * Handle 'list' module command.
 *
 * @param context		Context as specified to @see bcm_cmd_add_handler.
 * @param argc			Argument count.
 * @param argv			Pointer to argument strings.
 * @param buf			Pointer to response buffer.
 * @return			BCME_OK to indicate success.
 */

static int
bcm_cmd_list(void *context, uint argc, char **argv, struct bcmstrbuf *buf)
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
 * Process IOVAR.
 *
 * @param context	IOVAR context.
 * @param actionid	Action ID.
 * @param params	Pointer to parameters.
 * @param plen		Parameters length.
 * @param arg		Pointer to arguments.
 * @param alen		Arguments length.
 * @param vsize		Total IOVAR buffer size.
 * @param wlcif		WL interface.
 * @return		BCME_OK on success.
 */

static int
cmd_doiovar(void *context, uint32 actionid,
	void *params, uint plen, void *arg, uint alen, uint vsize, struct wlc_if *wlcif)
{
	cmd_info_t *ci = (cmd_info_t*)context;
	uint argc;
	char *args[32], **argv = args;
	struct bcmstrbuf buf;
	int consumed;

	switch (actionid) {
		case IOV_GVAL(IOV_CMD):
			consumed = bcm_tokenize_zsv(arg, alen, argv, &argc, 32);
			if (consumed == -1) {
				return BCME_BUFTOOLONG;
			}
			if (argc < 2) {
				return BCME_BUFTOOSHORT;
			}

			bcm_binit(&buf, (char*)arg + consumed + 1, alen - consumed - 1);
			return cmd_invoke_handler(ci, argv[1], argc-1, argv+1, &buf);

		default:
			return BCME_UNSUPPORTED;
	}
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

		/* Register a 'list' command handler to provide a list of registered handlers */
		return bcm_cmd_add_handler(osh, "list", bcm_cmd_list, ci);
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
 * Attach command handler module.
 *
 * @param wlc		Pointer to wlc context.
 * @return		BCME_OK on success.
 */

int
BCMATTACHFN(bcm_cmd_attach)(wlc_info_t *wlc)
{
	ASSERT(globals(wlc->osh)->cmd_instance != NULL);

	return wlc_module_register(wlc->pub, cmd_iovars, "cmd",
		globals(wlc->osh)->cmd_instance,
		cmd_doiovar, NULL, NULL, NULL);
}

/**
 * Detach command handler module.
 *
 * @param wlc		Pointer to wlc context.
 */

void
BCMATTACHFN(bcm_cmd_detach)(wlc_info_t *wlc)
{
	ASSERT(globals(wlc->osh)->cmd_instance != NULL);

	wlc_module_unregister(wlc->pub, "cmd", globals(wlc->osh)->cmd_instance);
}

/**
 * Register a command handler.
 *
 * @param osh		Pointer to OS handle.
 * @param name		Command handler name.
 * @param handler_fn	Command handler function.
 * @param context	Command handler function context data.
 * @return		BCME_OK on success.
 */

int
bcm_cmd_add_handler(osl_t *osh, const char *name, cmd_handler_fn_t handler_fn, void *context)
{
	cmd_handler_t *handler;
	cmd_info_t *ci;

	ASSERT(name && *name);
	ASSERT(handler_fn != NULL);

	ci = globals(osh)->cmd_instance;
	ASSERT(ci != NULL);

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
 * @param name		Command name.
 * @param argc		Argument count.
 * @param argv		Pointer to argument array.
 * @param buf		Target string buffer.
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
