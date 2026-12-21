all dynamic install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

.PHONY: conditional_build

ifeq ($(strip $(BUILD_DLNA)),y)
conditional_build:
	@echo "Making minidlna"
	$(MAKE) -f Makefile install
else
conditional_build:
	@echo "skipping minidlna (BUILD_DLNA not set)"
endif

clean:
	$(MAKE) -f Makefile clean

distclean: clean
	$(MAKE) -f Makefile distclean

bcm_dorel_distclean: distclean
