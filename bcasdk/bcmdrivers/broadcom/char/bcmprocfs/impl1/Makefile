# File: bcmdrivers/char/bcmprocfs/bcm963xx/Makefile
#
# Makefile for the BCM63xx bcmprocfs
#

obj-$(CONFIG_BCM_PROCFS) += bcmprocfs.o

ccflags-y += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD) -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD)

-include $(TOPDIR)/Rules.make

clean:
	rm -f core *.o *.a *.s

