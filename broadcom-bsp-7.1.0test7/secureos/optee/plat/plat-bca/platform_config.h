/*
 * <:copyright-BRCM:2019:DUAL/GPL:standard
 *
 *    Copyright (c) 2019 Broadcom
 *    All Rights Reserved
 *
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 *
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 */

#ifndef PLATFORM_CONFIG_H
#define PLATFORM_CONFIG_H

#include <stdint.h>
#include <bcm_mem_reserve.h>

/* Make stacks aligned to data cache line length */
#define STACK_ALIGNMENT		64

/* Idenify the TEE code space */
#define SECRAM_BASE		(CFG_OPTEE_AREA_ADDR)
#define SECRAM_SIZE		(CFG_OPTEE_CORE_SIZE)
/* Define 1MB of reserved memory */
#define CFG_SHMEM_START		(CFG_OPTEE_SHRM_ADDR)
#define CFG_SHMEM_SIZE		(CFG_OPTEE_SHRM_SIZE)

#define TZDRAM_BASE		SECRAM_BASE
#define TZDRAM_SIZE		SECRAM_SIZE

#if defined(PLATFORM_FLAVOR_6856) || defined(PLATFORM_FLAVOR_6846) || defined (PLATFORM_FLAVOR_63146)
#define CFG_TEE_CORE_NB_CORE     2
#else
#define CFG_TEE_CORE_NB_CORE     4
#endif

#define PER_BASE                 0xff800000
#define UART0_PHYS_BASE          PER_BASE
#if defined(PLATFORM_FLAVOR_6858) || defined(PLATFORM_FLAVOR_6856) || defined(PLATFORM_FLAVOR_6846)
#define UART0_PHYS_OFFSET        0x00000640  /* uart registers */
#else
#define UART0_PHYS_OFFSET        0x00012000  /* uart registers */
#endif

#define GIC_BASE		0x81000000
#define PCSC_BASE		0x09100000

#define IT_UART1		40
#define IT_PCSC			37

#define GICC_OFFSET		0x00002000
#if defined(PLATFORM_FLAVOR_6846) || defined(PLATFORM_FLAVOR_6858) || defined(PLATFORM_FLAVOR_6856)
#define GICD_OFFSET		0x00000000
#else
#define GICD_OFFSET		0x00001000
#endif

#if defined(PLATFORM_FLAVOR_68880) || defined(PLATFORM_FLAVOR_68850) || defined(PLATFORM_FLAVOR_68375) || defined(PLATFORM_FLAVOR_68565)
#define SYSTEM_WITH_SMC
#endif

#if defined(PLATFORM_FLAVOR_68880) || \
    defined(PLATFORM_FLAVOR_68850) || \
    defined(PLATFORM_FLAVOR_68375) || \
    defined(PLATFORM_FLAVOR_6837)  || \
    defined(PLATFORM_FLAVOR_68565)
#define CONSOLE_UART_BASE	0x84210000
#define CONSOLE_UART_OFFSET	0x0000C000
#else
#define CONSOLE_UART_BASE	UART0_PHYS_BASE
#define CONSOLE_UART_OFFSET	UART0_PHYS_OFFSET
#endif

#define BOOT_LOOKUP_BASE	0xFFFF0000
#define BOOT_LUT_RESET_OFFSET	0x20
#define BOOT_LOOKUP_SIZE	0x00001000

/* Secure Range Checkers Registers. */
#if defined(PLATFORM_FLAVOR_6888) || \
    defined(PLATFORM_FLAVOR_6765) || \
    defined(PLATFORM_FLAVOR_6766) || \
    defined(PLATFORM_FLAVOR_6775) || \
    defined(PLATFORM_FLAVOR_6776) || \
    defined(PLATFORM_FLAVOR_6764) || \
    defined(PLATFORM_FLAVOR_4918)
#define RANGE_CHK_VERSION           1
#define RANGE_CHK_SRC_PORT_COUNT    8
#define RANGE_CHK_PHYS_BASE         0x80042000

#define RANGE_CHK_CONTROL_OFFSET(range)		(0x10 + ((range) * 0x40))
#define RANGE_CHK_START_ADDR_OFFSET(range)	(0x14 + ((range) * 0x40))
#define RANGE_CHK_END_ADDR_OFFSET(range)	(0x18 + ((range) * 0x40))
#define RANGE_CHK_SRC_PORT_OFFSET(range, port)	(0x30 + ((range) * 0x40) + (port * 0x4))
#define RANGE_CHK_ACCESS_SECURE    0xCC
#else
#define RANGE_CHK_VERSION           0
#define RANGE_CHK_SRC_PORT_COUNT    2
#define RANGE_CHK_PHYS_BASE         0x80181000

#define RANGE_CHK_CONTROL_OFFSET(range)		(0x810 + ((range) * 0x18))
#define RANGE_CHK_SRC_PORT_OFFSET(range, port)	(0x814 + ((range) * 0x18) + (port * 0x4))
#define RANGE_CHK_BASE_OFFSET(range)		(0x81c + ((range) * 0x18))
#endif

#define RANGE_CHK_ACCESS_OFFSET     0x000
#define RANGE_CHK_PHYS_SIZE         0x1000

/* Secure Range Checkers Register Values. */
#if (CFG_OPTEE_AREA_SIZE == 0x00F00000)
#define RANGE_CHK_BASE_1_START     0x00000000  /* Start address of DDR */
#define RANGE_CHK_BASE_1_SIZE_16MB 0x0C        /* 16MB. */
#define RANGE_CHK_BASE_1_VAL       (RANGE_CHK_BASE_1_START | RANGE_CHK_BASE_1_SIZE_16MB)

#define RANGE_CHK_BASE_2_START     (15 * 1024 * 1024) /* Start shared address with Linux */
#define RANGE_CHK_BASE_2_SIZE_1MB  0x08        /* 1MB */
#define RANGE_CHK_BASE_2_VAL       (RANGE_CHK_BASE_2_START | RANGE_CHK_BASE_2_SIZE_1MB)

#define RANGE_CHK_BASE_3_START     PMC_RESERVED_MEM_START /* Start address PMC */
#define RANGE_CHK_BASE_3_SIZE_256K 0x06        /* 256KB */
#define RANGE_CHK_BASE_3_VAL       (RANGE_CHK_BASE_3_START | RANGE_CHK_BASE_3_SIZE_256K)

#define RANGE_CHK_BASE_4_START     0x00000000
#define RANGE_CHK_BASE_4_SIZE_16K  0x2         /* 16KB */
#define RANGE_CHK_BASE_4_VAL       (RANGE_CHK_BASE_4_START | RANGE_CHK_BASE_4_SIZE_16K)
#elif (CFG_OPTEE_AREA_SIZE == 0x00500000)
#define RANGE_CHK_BASE_1_START     0x00000000  /* Start address of DDR */
#define RANGE_CHK_BASE_1_SIZE_4MB  0x0A        /* 4MB. */
#define RANGE_CHK_BASE_1_VAL       (RANGE_CHK_BASE_1_START | RANGE_CHK_BASE_1_SIZE_4MB)

#define RANGE_CHK_BASE_2_START     (4 * 1024 * 1024)
#define RANGE_CHK_BASE_2_SIZE_1MB  0x08        /* 1MB. */
#define RANGE_CHK_BASE_2_VAL       (RANGE_CHK_BASE_2_START | RANGE_CHK_BASE_2_SIZE_1MB)

#define RANGE_CHK_BASE_3_START     (5 * 1024 * 1024)
#define RANGE_CHK_BASE_3_SIZE_512K 0x07        /* Half MB. */
#define RANGE_CHK_BASE_3_VAL       (RANGE_CHK_BASE_3_START | RANGE_CHK_BASE_3_SIZE_512K)

#define RANGE_CHK_BASE_4_START     PMC_RESERVED_MEM_START /* Start address PMC */
#define RANGE_CHK_BASE_4_SIZE_256K 0x06        /* 256KB */
#define RANGE_CHK_BASE_4_VAL       (RANGE_CHK_BASE_4_START | RANGE_CHK_BASE_4_SIZE_256K)

#define RANGE_CHK_BASE_5_START     0x00000000
#define RANGE_CHK_BASE_5_SIZE_16K  0x2         /* 16KB */
#define RANGE_CHK_BASE_5_VAL       (RANGE_CHK_BASE_5_START | RANGE_CHK_BASE_5_SIZE_16K)
#else
#error "Configured OPTEE memory needs to be protected"
#endif

#define RANGE_CHK_CONTROL_INTF_EN  (0x3f << 16)/* interface enable. */
#define RANGE_CHK_CONTROL_EN       (0x3f << 8) /* interface range check enable. */
#define RANGE_CHK_CONTROL_SEC_ACC  (0x0c << 4) /* secure read-write access settings. */
#define RANGE_CHK_CONTROL_NSEC_ACC (0x0d << 4) /* secure read-write and non-secure read access settings. */
#define RANGE_CHK_CONTROL_ALL_ACC  (0x0f << 4) /* all access settings. */
#define RANGE_CHK_CONTROL_ABT      (0x01 << 0) /* transaction abort enable. */
#define RANGE_CHK_CONTROL_SEC_RW   (RANGE_CHK_CONTROL_INTF_EN | RANGE_CHK_CONTROL_EN | RANGE_CHK_CONTROL_SEC_ACC | RANGE_CHK_CONTROL_ABT)
#define RANGE_CHK_CONTROL_NSEC_RD  (RANGE_CHK_CONTROL_INTF_EN | RANGE_CHK_CONTROL_EN | RANGE_CHK_CONTROL_NSEC_ACC | RANGE_CHK_CONTROL_ABT)
#define RANGE_CHK_CONTROL_ALL_RW   (RANGE_CHK_CONTROL_INTF_EN | RANGE_CHK_CONTROL_EN | RANGE_CHK_CONTROL_ALL_ACC | RANGE_CHK_CONTROL_ABT)

#define RANGE_CHK_UBUS_EN          0xffffffff  /* Enable the UBUS PORTx checker. */

#define RANGE_CHK_LOCK_EN          (0x1 << 31) /* Lock enable. */
#define RANGE_CHK_RANGE_LOCK_ALL   0xff        /* lock range checkers 0:7. */
#define RANGE_CHK_LOCK_VAL         (RANGE_CHK_LOCK_EN | RANGE_CHK_RANGE_LOCK_ALL)
#define RANGE_CHK_LOCK(n)          (1 << n)    /* Lock for n th range checker */


/*
 * Assumes that either TZSRAM isn't large enough or TZSRAM doesn't exist,
 * everything is in TZDRAM.
 * +------------------+
 * |        | TEE_RAM | <-- CFG_TEE_RAM_PH_SIZE
 * | TZDRAM +---------+
 * |        | TA_RAM  | <-- CFG_TA_RAM_SIZE
 * +--------+---------+
 */
#define CFG_TEE_RAM_PH_SIZE	(2 * 1024 * 1024)
#define CFG_TEE_RAM_VA_SIZE	CFG_TEE_RAM_PH_SIZE
#define CFG_TEE_RAM_START	TZDRAM_BASE
#define CFG_TEE_LOAD_ADDR	CFG_TEE_RAM_START

#define CFG_TA_RAM_START	(CFG_TEE_RAM_START + CFG_TEE_RAM_PH_SIZE)
#define CFG_TA_RAM_SIZE		(TZDRAM_SIZE - CFG_TEE_RAM_PH_SIZE)

#ifndef UART_BAUDRATE
#define UART_BAUDRATE		115200
#endif
#ifndef CONSOLE_BAUDRATE
#define CONSOLE_BAUDRATE	UART_BAUDRATE
#endif

/* For virtual platforms where there isn't a clock */
#ifndef CONSOLE_UART_CLK_IN_HZ
#define CONSOLE_UART_CLK_IN_HZ	1
#endif

#endif /*PLATFORM_CONFIG_H*/
#define SOTP_KEY_SEC_SIZE		(8+1+3)
#define SOTP_KEY_SEC_START	28
#define SOTP_BASE		0xff800c00
#define SOTP_SIZE		0x00001000

/* Renamed the defines in OPTEE 3.7.0 */
#define TEE_RAM_START		CFG_TEE_RAM_START
#define TEE_RAM_PH_SIZE		CFG_TEE_RAM_PH_SIZE
#define TEE_SHMEM_START		CFG_SHMEM_START
#define TEE_SHMEM_SIZE		CFG_SHMEM_SIZE
#define TA_RAM_START		CFG_TA_RAM_START
#define TA_RAM_SIZE		CFG_TA_RAM_SIZE

/* DQM base address - must be page aligned */
#define DQM_BASE 0x84100000
#define DQM_SIZE 0x21000  /* 132KB rounded up to 4KB boundary (135168 bytes) */

/* DQM Queue configuration */
#define DQM_QUEUE_COUNT 32
#define DQM_Q_STATUS_BASE_OFFSET 0x2800
#define DQM_Q_DATA_BASE_OFFSET 0x5000
