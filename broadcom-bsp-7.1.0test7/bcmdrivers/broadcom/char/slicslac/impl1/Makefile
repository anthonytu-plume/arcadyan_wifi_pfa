# File: bcmdrivers/char/slicslac/impl1/Makefile
#
# Makefile for the SLIC/SLAC driver
#
obj-$(CONFIG_BCM_SLICSLAC) += slicslac.o
slicslac-objs := slicslac_api.o slicslac_debug.o

subdir-ccflags-y += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)
subdir-ccflags-y += -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD)
subdir-ccflags-y += -I$(src)/inc
subdir-ccflags-y += -I$(BUILD_DIR)/kernel/bcmkernel/include/uapi
subdir-ccflags-y += -I$(BUILD_DIR)/kernel/bcmkernel/include
subdir-ccflags-y += -Wno-implicit-fallthrough -Wno-error=missing-braces -Wno-error=undef -Wno-error=format

# Zarlink build configs
include $(src)/zarlink/Makefile

# Silabs build
include $(src)/silabs/Makefile

# Voice defs
include $(BUILD_DIR)/make.voice
subdir-ccflags-y += $(VOICE_CFLAGS)

-include $(TOPDIR)/Rules.make

