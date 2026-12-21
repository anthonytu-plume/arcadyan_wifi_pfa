cli11: conditional_build 
Q	:= $(if $(filter 1 y,$(V)),,@)

# CLI11.hpp is renamed to CLI.hpp during installation on purpose! 
CLI11_SOURCE := CLI11.hpp

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

HEADER_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/public/include/CLI

ifneq ($(strip $(BUILD_LIBCLI11)),)
conditional_build: all
else
conditional_build:
	$(Q)echo "skipping CLI11 (not configured)"
endif

all:
	$(Q)set -e; if [ ! -e $(HEADER_INSTALL_DIR) ]; then \
	mkdir -p  $(HEADER_INSTALL_DIR); \
	$(INSTALL_HEADERS_WITH_CP) CLI11.hpp $(HEADER_INSTALL_DIR)/CLI.hpp; \
	fi

clean:
	$(Q)rm -rf $(HEADER_INSTALL_DIR)

bcm_dorel_distclean: distclean

distclean: clean
