/* SPDX-License-Identifier: GPL-2.0+
 *
 *  Copyright 2019 Broadcom Ltd.
 */

#ifndef _ACCESS_LOGGING_H_
#define _ACCESS_LOGGING_H_

#include <linux/types.h>

typedef enum
{
    ACCESS_LOG_OP_WRITE,
    ACCESS_LOG_OP_MWRITE,
    ACCESS_LOG_OP_MEMSET,
    ACCESS_LOG_OP_MEMSET_32,
    ACCESS_LOG_OP_SLEEP,
    ACCESS_LOG_OP_SET_CORE_ADDR,
    ACCESS_LOG_OP_STOP,
    ACCESS_LOG_OP_MEMSET_ADAPTIVE_32,
    ACCESS_LOG_OP_WRITE_6BYTE_ADDR,
    ACCESS_LOG_OP_POLL,
	ACCESS_LOG_OP_MEMSET_8,
#if defined(CONFIG_BCM68850)
	ACCESS_LOG_OP_WRITE_A2,
	ACCESS_LOG_OP_WRITE_B0,
	ACCESS_LOG_OP_WRITE_B1,
	ACCESS_LOG_OP_WRITE_B2,
	ACCESS_LOG_OP_SET_CORE_ADDR_B2,
#endif
} access_log_op_t;

typedef union os_size_st_union {
    uint32_t value;
    struct {
        uint32_t addr:24;
        uint32_t op_code : 4;
        uint32_t size : 4;
    };
    struct {
        uint32_t addr_1 : 24;
        uint32_t op_code_1 : 4;
        uint32_t poll_mode : 4;
    };
} addr_op_size_st;

typedef struct access_log_tuple
{
    uint32_t addr_op_size;
    uint32_t value;
} access_log_tuple_t;

extern int access_log_restore(const access_log_tuple_t *entry_array);

/* BCM6885/BCM68850 (CRDP/GEN100) hardware registers are at 0xA1xxxxxx.
 * All other XRDP chips have hardware registers at 0x82xxxxxx.
 */
#if defined(CONFIG_BCM68850)
#define ACCESS_LOG_BASE_ADDR 0xA1000000
#else
#define ACCESS_LOG_BASE_ADDR 0x82000000
#endif

#endif /* _ACCESS_LOGGING_H_ */

