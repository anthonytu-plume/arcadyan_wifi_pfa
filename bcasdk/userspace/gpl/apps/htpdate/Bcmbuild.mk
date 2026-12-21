
all dynamic install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common


CFLAGS += -w
export CFLAGS

APP = htpdate-2.0.0
export APP

.PHONY: conditional_build 

ifneq ($(strip $(BUILD_HTPDATE)),)
conditional_build:
	@echo "Making $(APP)"
	$(MAKE) -f Makefile install
	mkdir -p $(INSTALL_DIR)/usr/bin ; \
	$(INSTALL) -m 755 $(APP)/htpdate $(INSTALL_DIR)/usr/bin/htpdate ; \
	$(STRIP) $(INSTALL_DIR)/usr/bin/htpdate ;
else
conditional_build: sanity_check
	@echo "skipping $(APP) (not configured)"
endif

# NOTE: make clean from within app does not do a proper job, so wiping out
# entire directory to ensure consistency.
clean:
	$(MAKE) -f Makefile clean
	rm -f $(INSTALL_DIR)/usr/bin/htpdate

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

bcm_dorel_distclean: distclean

