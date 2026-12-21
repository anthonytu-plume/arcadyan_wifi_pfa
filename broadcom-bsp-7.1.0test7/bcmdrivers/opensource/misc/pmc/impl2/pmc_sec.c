/*
<:copyright-BRCM:2022:DUAL/GPL:standard

   Copyright (c) 2022 Broadcom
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
/****************************************************************************
 *
 * Author: Alex Malamud <alex.malamud@broadcom.com>
*****************************************************************************/

#include <linux/gfp.h>
#include <linux/kobject.h>
#include <linux/slab.h>
#include <linux/sysfs.h>
#include <linux/delay.h>
#include <linux/irqflags.h>
#include "pmc_drv.h"
#include "pmc_rpc.h"
#include "ba_rpc_svc.h"

#define SKS_CERT_MAX_SIZE (64 * 1024)

typedef int (*cert_handler_t)(const uint8_t *cert_entry, uint32_t entry_size);

int sec_process_staging_buffer(uint8_t *staging_buffer, uint32_t *staging_len, int *cert_count);
int sec_svn_process_staging_buffer(uint8_t *staging_buffer, uint32_t *staging_len, int *cert_count);

struct sec_ksm_cert_entry_header {
    uint32_t size;
    uint32_t reserved[3];
} __packed;

static int __sec_process_staging_buffer(uint8_t *staging_buffer, uint32_t *staging_len,
                                        int *cert_count, cert_handler_t handler)
{
    uint32_t offset = 0;
    int processed = 0;
    int ret;

    while (offset + sizeof(struct sec_ksm_cert_entry_header) <= *staging_len) {
        const struct sec_ksm_cert_entry_header *hdr;
        uint32_t entry_size;
        uint32_t total_entry_size;

        hdr = (const struct sec_ksm_cert_entry_header *)(staging_buffer + offset);
        entry_size = le32_to_cpu(hdr->size);

        if (entry_size == 0) {
            pr_err("certificate has zero size at offset %u\n", offset);
            return -EINVAL;
        }

        if (entry_size > SKS_CERT_MAX_SIZE) {
            pr_err("certificate size %u exceeds maximum %d\n", entry_size, SKS_CERT_MAX_SIZE);
            return -EINVAL;
        }

        total_entry_size = sizeof(struct sec_ksm_cert_entry_header) + entry_size;

        if (offset + total_entry_size > *staging_len) {
            break;
        }

        *cert_count += 1;
        ret = handler(staging_buffer + offset, total_entry_size);
        offset += total_entry_size;
        if (ret) {
            pr_err("failed to process certificate %d (%d)\n", *cert_count, ret);
            continue;
        }

        processed++;
    }

    if (offset > 0 && offset < *staging_len) {
        memmove(staging_buffer, staging_buffer + offset, *staging_len - offset);
        *staging_len -= offset;
    } else if (offset == *staging_len) {
        *staging_len = 0;
    }

    return processed;
}

int sec_process_staging_buffer(uint8_t *staging_buffer, uint32_t *staging_len, int *cert_count)
{
    return __sec_process_staging_buffer(staging_buffer, staging_len, cert_count, bcm_rpc_sec_handle_ksm_certificate);
}

int sec_svn_process_staging_buffer(uint8_t *staging_buffer, uint32_t *staging_len, int *cert_count)
{
    return __sec_process_staging_buffer(staging_buffer, staging_len, cert_count, bcm_rpc_sec_svn_validate_certificate);
}
