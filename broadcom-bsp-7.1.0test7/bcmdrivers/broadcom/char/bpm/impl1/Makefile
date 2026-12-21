# File: bcmdrivers/char/bpm/bcm963xx/Makefile
#
# Makefile for the BCM63xx BPM module
#

bcm_bpm-objs := bpm.o bpm_ut.o

# SW-ONLY
ifneq ($(strip $(CONFIG_BCM_BPM_SW_ONLY)),)
bcm_bpm-objs += bpm_sw.o
endif

# HW-enabled
ifneq ($(strip $(CONFIG_BCM_BPM_HW_ENABLED)),)
bcm_bpm-objs += bpm_hw_pool.o

# SW-BACKUP
ifneq ($(strip $(CONFIG_BCM_BPM_SW_BACKUP)),)
bcm_bpm-objs += bpm_sw.o
endif
endif

ifneq ($(strip $(CONFIG_BCM_BPM_BUF_TRACKING)),)
bcm_bpm-objs += bpm_track.o
endif


bcm_bpm-objs += bpm_common.o
ccflags-y += -DCC_BPM_COMMON_CODE

obj-$(CONFIG_BCM_BPM) += bcm_bpm.o

ccflags-y += -I. -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD) -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD)
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/net/enet/shared

ccflags-y += -Werror -Wfatal-errors

# Support to make sure that BPM buffers are from low-memory i,e only 32 bit
# physical address on CPE with 4GB or more DDR
ifeq ($(findstring _$(strip $(BRCM_CHIP))_,_6765_),_$(strip $(BRCM_CHIP))_)
ccflags-y += -DSUPPORT_32B_BPMBUF_PHYSADDR
endif

clean:
	rm -f core *.ko *.o *.a *.s

