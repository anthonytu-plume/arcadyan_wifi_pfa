EXE := dhcpe

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

all install: conditional_build

include $(BUILD_DIR)/make.common

EXE_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/bin
EXE_INSTALL_SUFFIX_DIR := $(BCM_INSTALL_SUFFIX_DIR)
ALLOWED_INCLUDE_PATHS := -I$(BCM_FSBUILD_DIR)/public/include

CFLAGS += -Werror -Wfatal-errors

export CFLAGS EXE_INSTALL_DIR ALLOWED_INCLUDE_PATHS

ifneq ($(strip $(RDK_BUILD)),)
  conditional_build:
	$(MAKE) -f Makefile install
else
  conditional_build:
	@echo "Skipping $(EXE) (not supported for non-RDK build)"
endif

clean:
	$(MAKE) -f Makefile clean
