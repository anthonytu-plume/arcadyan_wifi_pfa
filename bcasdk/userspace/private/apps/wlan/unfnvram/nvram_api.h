/***********************************************************************
 *
 *  Copyright (c) 2018  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:standard

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
 ************************************************************************/

#ifndef __NVRAM_API_H__
#define __NVRAM_API_H__


typedef struct {
    const char *name;
    const char *value;
} nvram_tuple_t;

/*
 * Migrate unmapped NVRAM entries to their newly-mapped MDM parameters.
 * Called once during boot (from wlssk_init) on image upgrade when existing
 * configuration is present.  Returns 0 on success, -1 on failure.
 */
int nvram_migrate(void);
int nvram_commit(void);
char *nvram_get(const char *name);
char *nvram_unf_get(const char *name);
int nvram_set(const char *name, const char *value);
int _nvram_set(const char *name, const char *value);
int nvram_set_multi(const nvram_tuple_t *tuples, int count);
int _nvram_set_multi(const nvram_tuple_t *tuples, int count);
int nvram_set_bitflag(const char *name, const int bit, const int value);
#if !defined(CUSTOMER_BUILD) && !defined(BASESHELL_BUILD)
int nvram_pending(void);
#endif
int nvram_dump(void);
int nvram_kdump(void);
int nvram_unset(const char *name);
char *nvram_get_bitflag(const char *name, const int bit);
int nvram_ugetall(char *buf, int count);
int nvram_getall(char *buf, int count);
int nvram_kset(const char *name, const char *value);
int nvram_kunset(const char *name);
char *nvram_kget(const char *name);
char *nvram_unf_kget(const char *name);
int nvram_kcommit(void);
int nvram_populate(char* file_name);

#ifdef BUILD_RDKWIFI
#ifndef WLAN_CM_NVRAM_EXT
extern unsigned int  g_nvram_set_count;
#define nvram_count() do { g_nvram_set_count++; } while (0)
#define nvram_count_clear() do { g_nvram_set_count = 0; } while (0)
#else
#include <nvram_ext.h>
#define nvram_count() do { nvram_set_count_inc();  } while (0)
#define nvram_count_clear() do { nvram_set_count_clear(); } while (0)
#endif
#else
#define nvram_count(a)
#define nvram_count_clear()
#endif /* BUILD_RDKWIFI */
#endif /* __NVRAM_API_H__ */
