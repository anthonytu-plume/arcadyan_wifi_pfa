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
* File Name  : crossbow_gpl_fhq.c
*
* Description: Owns the FHQ hook table that GPL consumers of the Crossbow
*              TDMA FHQ link against.  See crossbow_gpl_fhq.h.
*
*******************************************************************************
*/

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>

#include "crossbow_gpl_fhq.h"

crossbow_gpl_fhq_hooks_t crossbow_gpl_fhq_hooks_g;
EXPORT_SYMBOL(crossbow_gpl_fhq_hooks_g);

/* Field by field, so a caller's single load of a hook is never torn. */
int crossbow_gpl_fhq_bind(const crossbow_gpl_fhq_hooks_t *hooks_p)
{
    WRITE_ONCE(crossbow_gpl_fhq_hooks_g.notify_register,
               hooks_p ? hooks_p->notify_register : NULL);
    WRITE_ONCE(crossbow_gpl_fhq_hooks_g.notify_unregister,
               hooks_p ? hooks_p->notify_unregister : NULL);
    WRITE_ONCE(crossbow_gpl_fhq_hooks_g.read_inplace,
               hooks_p ? hooks_p->read_inplace : NULL);
    WRITE_ONCE(crossbow_gpl_fhq_hooks_g.level,
               hooks_p ? hooks_p->level : NULL);
    WRITE_ONCE(crossbow_gpl_fhq_hooks_g.drops,
               hooks_p ? hooks_p->drops : NULL);

    return 0;
}
EXPORT_SYMBOL(crossbow_gpl_fhq_bind);
