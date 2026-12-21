/*
 * <:copyright-BRCM:2025:DUAL/GPL:standard
 *
 *    Copyright (c) 2025 Broadcom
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

#ifndef _ITC_CHANNEL_DEFS_H_
#define _ITC_CHANNEL_DEFS_H_

/* tunnel indicies */
enum rpc_tunnel_idx {
	RPC_TUNNEL_ARM_SMC_NS = 0,	    /* ARM<->SMC NS */
	RPC_TUNNEL_VFLASH_SMC_NS = 1,	/* VFLASH<->SMC NS */
	RPC_TUNNEL_AVS_SMC_NS = 2,	    /* AVS<->SMC NS */
	RPC_TUNNEL_ARMTF_SMC_SEC = 3,	/* ARMTF<->SMC SEC */
	RPC_TUNNEL_OPTEE_SMC_SEC = 4,	/* TEE<->SMC NS */
	RPC_TUNNEL_MAX	       	    /* Total number of supported tunnels */
};

/* service indicies */
enum rpc_svc_idx {
	RPC_SERVICE_INIT = 0,	/* special channel init and handshake messages */
	RPC_SERVICE_MISC,	/* misc. messages/services */
	RPC_SERVICE_FLASH_MTD,	/* vFlash MTD */
	RPC_SERVICE_FLASH = RPC_SERVICE_FLASH_MTD,
	RPC_SERVICE_NONVOL,	/* Split mode nonvol support */
	RPC_SERVICE_EROUTER,	/* erouter - Linux user space */
	RPC_SERVICE_EROUTER_PM,	/* erouter - Linux user space power management */
	RPC_SERVICE_WPS_CTL,	/* wireless reset button */
	RPC_SERVICE_BASH_USER,	/* Linux bash shell service */
	RPC_SERVICE_TEST_USER,	/* Linux user space test service */
	RPC_SERVICE_GPIO,	/* GPIO */
	RPC_SERVICE_PINCTRL,	/* Pinctrl */
	RPC_SERVICE_LED,	/* LED */
	RPC_SERVICE_FLASH_BIO,	/* Flash block I/O */
	RPC_SERVICE_PWR,	/* Power Domains */
	RPC_SERVICE_CLK,	/* Clock Domains */
	RPC_SERVICE_SYS,	/* System-wide Info & Control */
	RPC_SERVICE_BBS,	/* BBS Control */
	RPC_SERVICE_BA,		/* Boot Assist */
	RPC_SERVICE_AVS,	/* Adaptive Voltage Scaling service */
	RPC_SERVICE_UBCAP,	/* UBUS Capture */
	RPC_SERVICE_FPM,	/* FPM */
	RPC_SERVICE_RTC,	/* Real-Time Clock */
	RPC_SERVICE_SE,     /* Secure Element (RSVD1) */
	RPC_SERVICE_CR,     /* Challenge-Response (RSVD2) */
	RPC_SERVICE_ALERT,  /* Alert */
	RPC_SERVICE_OTP,    /* One-Time Programmable */
	RPC_SERVICE_BP3,    /* BP3 */
	RPC_MAX_SERVICES	/* Total number of supported services */
};

#endif
