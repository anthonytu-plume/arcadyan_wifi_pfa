default: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common


ifneq ($(strip $(BUILD_BCM_BSTORM)),)

ifneq ($(strip $(RDK_BUILD)),)
# For RDK bstorm, the kernel part is compiled from kernelmod.
# Here handle the userspace only.
conditional_build:
	$(MAKE) -C $(BCM_PKGDIR)/ai/bstorm -f Bcmbuild.mk default_app
else
conditional_build:
	$(MAKE) -C $(BCM_PKGDIR)/ai/bstorm -f Bcmbuild.mk
endif

clean:
	$(MAKE) -C $(BCM_PKGDIR)/ai/bstorm -f Bcmbuild.mk clean
else

conditional_build:
	@echo "skipping packages/ai/bstorm (not configured)"

clean:

endif

