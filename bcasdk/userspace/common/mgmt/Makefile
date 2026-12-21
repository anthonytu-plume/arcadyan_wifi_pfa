default: all

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common


all install:
	$(MAKE) -C $(BCM_PKGDIR)/common/mgmt

clean:
	$(MAKE) -C $(BCM_PKGDIR)/common/mgmt clean
