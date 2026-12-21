/*
  <:copyright-BRCM:2025:DUAL/GPL:standard

  Copyright (c) 2025 Broadcom 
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
* File Name  : crossbow_gpl_vrq.h
*
* Description: The Crossbow VRQ transport, as reached from a GPL module.
*
*******************************************************************************
*/

#ifndef __CROSSBOW_GPL_VRQ_H__
#define __CROSSBOW_GPL_VRQ_H__

#include <linux/errno.h>
#include <linux/stddef.h>

#include "crossbow_vrq.h"

struct device;

/* crossbow.ko is MODULE_LICENSE("Proprietary"); the kernel refuses to resolve
 * one of its symbols for any module (like GPL SCORE) that has also resolved
 * an EXPORT_SYMBOL_GPL symbol. So GPL consumers link only these function
 * pointers, which crossbow.ko fills via crossbow_gpl_vrq_bind(). Only the
 * calls SCORE makes are here -- the rest of crossbow_vrq.h is reachable from
 * inside the driver and from /proc. */
typedef struct {
    int (* vrq_create)(int vrq_id, const crossbow_vrq_cfg_t *cfg);
    int (* vrq_delete)(int vrq_id);
    int (* vrq_avail)(int vrq_id);
    int (* vrq_read_inplace)(int vrq_id, int max_records,
                             crossbow_vrq_rec_fn fn, void *ctx);
    int (* vrq_handler_register)(int vrq_id, crossbow_vrq_rec_fn fn,
                                 crossbow_vrq_batch_fn batch_fn, void *ctx,
                                 int batch_size);
    int (* vrq_handler_unregister)(int vrq_id);
    int (* vrq_notify_register)(int vrq_id, crossbow_vrq_notify_fn fn,
                                void *ctx);
    int (* vrq_notify_unregister)(int vrq_id);
    int (* vrq_consume)(int vrq_id, int n_records);
    int (* vrq_rearm)(int vrq_id);
    int (* vrq_origin)(int vrq_id);
    int (* dcp_create)(int dcp_id, const struct crossbow_dcp_config *config);
    int (* dcp_delete)(int dcp_id);
    void (* vrq_work_flush)(void);
} crossbow_gpl_vrq_hooks_t;

extern crossbow_gpl_vrq_hooks_t crossbow_gpl_vrq_hooks_g;

/* Called by crossbow.ko; a NULL hooks_p unbinds (done on teardown) so a
 * consumer outliving the driver gets -ENODEV, not a stale pointer. */
int crossbow_gpl_vrq_bind(const crossbow_gpl_vrq_hooks_t *hooks_p);

/* True once crossbow.ko has bound; test before a create sequence, since
 * there is no symbol dependency forcing crossbow.ko to load first. */
static inline int crossbow_gpl_vrq_is_bound(void)
{
    return crossbow_gpl_vrq_hooks_g.vrq_create != NULL;
}

#define CROSSBOW_GPL_VRQ_CALL(_hook, ...)                       \
    (crossbow_gpl_vrq_hooks_g._hook ?                           \
     crossbow_gpl_vrq_hooks_g._hook(__VA_ARGS__) : -ENODEV)

static inline int crossbow_gpl_vrq_create(int vrq_id,
                                          const crossbow_vrq_cfg_t *cfg)
{
    return CROSSBOW_GPL_VRQ_CALL(vrq_create, vrq_id, cfg);
}

static inline int crossbow_gpl_vrq_delete(int vrq_id)
{
    return CROSSBOW_GPL_VRQ_CALL(vrq_delete, vrq_id);
}

static inline int crossbow_gpl_vrq_avail(int vrq_id)
{
    return CROSSBOW_GPL_VRQ_CALL(vrq_avail, vrq_id);
}

static inline int crossbow_gpl_vrq_read_inplace(int vrq_id, int max_records,
                                                crossbow_vrq_rec_fn fn,
                                                void *ctx)
{
    return CROSSBOW_GPL_VRQ_CALL(vrq_read_inplace, vrq_id, max_records, fn, ctx);
}

static inline int crossbow_gpl_vrq_handler_register(int vrq_id,
                                                    crossbow_vrq_rec_fn fn,
                                                    crossbow_vrq_batch_fn batch_fn,
                                                    void *ctx, int batch_size)
{
    return CROSSBOW_GPL_VRQ_CALL(vrq_handler_register, vrq_id, fn, batch_fn, ctx,
                                 batch_size);
}

static inline int crossbow_gpl_vrq_handler_unregister(int vrq_id)
{
    return CROSSBOW_GPL_VRQ_CALL(vrq_handler_unregister, vrq_id);
}

static inline int crossbow_gpl_vrq_notify_register(int vrq_id,
                                                   crossbow_vrq_notify_fn fn,
                                                   void *ctx)
{
    return CROSSBOW_GPL_VRQ_CALL(vrq_notify_register, vrq_id, fn, ctx);
}

static inline int crossbow_gpl_vrq_notify_unregister(int vrq_id)
{
    return CROSSBOW_GPL_VRQ_CALL(vrq_notify_unregister, vrq_id);
}

static inline int crossbow_gpl_vrq_consume(int vrq_id, int n_records)
{
    return CROSSBOW_GPL_VRQ_CALL(vrq_consume, vrq_id, n_records);
}

static inline int crossbow_gpl_vrq_rearm(int vrq_id)
{
    return CROSSBOW_GPL_VRQ_CALL(vrq_rearm, vrq_id);
}

/* Process context only.  See crossbow_vrq_origin(). */
static inline int crossbow_gpl_vrq_origin(int vrq_id)
{
    return CROSSBOW_GPL_VRQ_CALL(vrq_origin, vrq_id);
}

/* The Crossbow platform device, which every Crossbow DMA buffer is allocated
 * against (crossbow_coherent_mem_alloc()), so an external ring must be allocated
 * (and mmap'd) against it for PFR to reach it. NULL before the platform device
 * has probed. Exported by crossbow_gpl.c; declared here so a user of this
 * header does not need crossbow_gpl.h and the register headers it includes. */
struct device *crossbow_gpl_dma_dev_get(void);

static inline int crossbow_gpl_dcp_create(int dcp_id,
                                          const struct crossbow_dcp_config *config)
{
    return CROSSBOW_GPL_VRQ_CALL(dcp_create, dcp_id, config);
}

static inline int crossbow_gpl_dcp_delete(int dcp_id)
{
    return CROSSBOW_GPL_VRQ_CALL(dcp_delete, dcp_id);
}

/* Process context only.  See crossbow_vrq_work_flush(). */
static inline void crossbow_gpl_vrq_work_flush(void)
{
    if (crossbow_gpl_vrq_hooks_g.vrq_work_flush)
    {
        crossbow_gpl_vrq_hooks_g.vrq_work_flush();
    }
}

#endif /* __CROSSBOW_GPL_VRQ_H__ */
