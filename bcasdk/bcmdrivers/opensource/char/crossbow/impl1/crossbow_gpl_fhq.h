/*
  <:copyright-BRCM:2026:DUAL/GPL:standard

  Copyright (c) 2026 Broadcom 
  All Rights Reserved

  Unless you and Broadcom execute a separate written software license
  agreement governing use of this software, this software is licensed
  to you under the terms of the GNU General Public License version 2
  (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
  with the following added to such license:

  As a special exception, the copyright holders of this software give
  you permission to link this software with independent modules, and
  to copy and distribute the resulting executable under terms of your
  choice, provided that you also meet, for each linked independent
  module, the terms and conditions of the license of that module.
  An independent module is a module which is not derived from this
  software.  The special exception does not apply to any modifications
  of the software.

  Not withstanding the above, under no circumstances may you combine
  this software in any way with any other Broadcom software provided
  under a license other than the GPL, without Broadcom's express prior
  written consent.

  :>
*/

/*
*******************************************************************************
* File Name  : crossbow_gpl_fhq.h
*
* Description: The Crossbow TDMA FHQ, as reached from a GPL module.
*
*******************************************************************************
*/

#ifndef __CROSSBOW_GPL_FHQ_H__
#define __CROSSBOW_GPL_FHQ_H__

#include <linux/compiler.h>
#include <linux/errno.h>
#include <linux/stddef.h>

#include "crossbow_fhq.h"

/* crossbow.ko is proprietary, so GPL consumers (SCORE) reach the FHQ through
 * this table, which crossbow.ko fills via crossbow_gpl_fhq_bind(). Same
 * reasoning as crossbow_gpl_vrq.h. */
typedef struct {
    int (* notify_register)(crossbow_fhq_notify_fn fn, void *ctx);
    int (* notify_unregister)(void);
    int (* read_inplace)(int max_records, crossbow_fhq_rec_fn fn, void *ctx);
    int (* level)(void);
    uint32_t (* drops)(void);
} crossbow_gpl_fhq_hooks_t;

extern crossbow_gpl_fhq_hooks_t crossbow_gpl_fhq_hooks_g;

/* Called by crossbow.ko; a NULL hooks_p unbinds (done on teardown). */
int crossbow_gpl_fhq_bind(const crossbow_gpl_fhq_hooks_t *hooks_p);

/* The hook is loaded once, so an unbind between the test and the call
 * cannot turn it into a NULL call. */
#define CROSSBOW_GPL_FHQ_CALL(_hook, ...)                                \
    ({                                                                   \
        typeof(crossbow_gpl_fhq_hooks_g._hook) _fn =                     \
            READ_ONCE(crossbow_gpl_fhq_hooks_g._hook);                   \
        _fn ? _fn(__VA_ARGS__) : -ENODEV;                                \
    })

static inline int crossbow_gpl_fhq_notify_register(crossbow_fhq_notify_fn fn,
                                                   void *ctx)
{
    return CROSSBOW_GPL_FHQ_CALL(notify_register, fn, ctx);
}

static inline int crossbow_gpl_fhq_notify_unregister(void)
{
    return CROSSBOW_GPL_FHQ_CALL(notify_unregister);
}

static inline int crossbow_gpl_fhq_read_inplace(int max_records,
                                                crossbow_fhq_rec_fn fn, void *ctx)
{
    return CROSSBOW_GPL_FHQ_CALL(read_inplace, max_records, fn, ctx);
}

static inline int crossbow_gpl_fhq_level(void)
{
    int (* level)(void) = READ_ONCE(crossbow_gpl_fhq_hooks_g.level);

    return level ? level() : 0;
}

static inline uint32_t crossbow_gpl_fhq_drops(void)
{
    uint32_t (* drops)(void) = READ_ONCE(crossbow_gpl_fhq_hooks_g.drops);

    return drops ? drops() : 0;
}

#endif /* __CROSSBOW_GPL_FHQ_H__ */
