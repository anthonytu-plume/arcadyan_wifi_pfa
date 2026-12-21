# SPDX-License-Identifier: GPL-2.0
spinand-objs := core.o otp.o
spinand-objs += alliancememory.o ato.o esmt.o fmsh.o foresee.o gigadevice.o macronix.o
spinand-objs += micron.o paragon.o skyhigh.o toshiba.o winbond.o xtx.o
ifdef BCM_KF # defined(CONFIG_BCM_KF_MTD_BCMSPINAND)
spinand-objs += etron.o fm.o
endif # BCM_KF # defined(CONFIG_BCM_KF_MTD_BCMSPINAND)
obj-$(CONFIG_MTD_SPI_NAND) += spinand.o
