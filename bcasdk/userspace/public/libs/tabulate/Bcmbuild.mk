LIB := libtabulate
Q	:= $(if $(filter 1 y,$(V)),,@)

all install: conditional_build

TABULATE_VERSION := 1.5
TABULATE_SRC := tabulate-$(TABULATE_VERSION).tar.gz
TABULATE_SRC_EXTRACTED := tabulate-$(TABULATE_VERSION)

CURR_DIR :=$(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

PUBLIC_INC_PATH := $(BCM_FSBUILD_DIR)/public/include

ifneq ($(strip $(BUILD_LIBTABULATE)),)
conditional_build:
	$(Q)set -e; if [ ! -e $(TABULATE_SRC_EXTRACTED)/LICENSE ]; then \
    	echo "Untarring original $(TABULATE_SRC) source"; \
    	tar -xzf $(TABULATE_SRC); \
        rm -rf $(PUBLIC_INC_PATH)/tabulate && cp -r $(TABULATE_SRC_EXTRACTED)/include/tabulate $(PUBLIC_INC_PATH); \
	fi
else
conditional_build:
	@echo "skipping $(LIB) (not configured)"
endif

clean:
	$(Q)rm -rf $(TABULATE_SRC_EXTRACTED)
	$(Q)rm -rf $(PUBLIC_INC_PATH)/tabulate
