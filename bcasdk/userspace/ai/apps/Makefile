default: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common


# This makefile just links the packages/ai/apps folder with the userspace/ai/apps
# tree.  All the config conditional checks are in packages/ai/apps/Makefile.
# The only check here is that the packages/ai/apps folder exists: not every
# source tree ships packages/ai (for example the RDK bcm-userspace source).
ifneq ($(wildcard $(BCM_PKGDIR)/ai/apps/Makefile),)

conditional_build:
	$(MAKE) -C $(BCM_PKGDIR)/ai/apps

clean:
	$(MAKE) -C $(BCM_PKGDIR)/ai/apps clean

else

conditional_build:
	@echo "skipping packages/ai/apps (not present in this source tree)"

clean:

endif
