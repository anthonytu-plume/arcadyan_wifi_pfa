default: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common


# In menuconfig, BUILD_BCM_BSTORM is used to mean the entire AI subsystem.
# There is no separate option for the oss portion, so just use
# BUILD_BCM_BSTORM to control the build.
ifneq ($(strip $(BUILD_BCM_BSTORM)),)

conditional_build:
	$(MAKE) -C $(BCM_PKGDIR)/ai/oss

clean:
	$(MAKE) -C $(BCM_PKGDIR)/ai/oss clean

else

conditional_build:
	@echo "skipping packages/ai/oss (bstorm not configured)"

clean:

endif

