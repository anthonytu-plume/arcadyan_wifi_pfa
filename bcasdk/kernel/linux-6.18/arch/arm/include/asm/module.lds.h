/* SPDX-License-Identifier: GPL-2.0 */
#ifdef CONFIG_ARM_MODULE_PLTS
SECTIONS {
#ifdef CONFIG_BCM_KF_ARM_BCM963XX
	.plt 0 : { BYTE(0) }
	.init.plt 0 : { BYTE(0) }
#else
	.plt : { BYTE(0) }
	.init.plt : { BYTE(0) }
#endif
}
#endif
