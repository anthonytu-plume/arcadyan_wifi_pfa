all dynamic install: conditional_build


ifeq ($(BCM_MODULAR_BUILD),)
  # Old way: infer location of make.common based on pwd.
  CURR_DIR := $(shell pwd)
  BUILD_DIR:=$(subst /packages, /packages,$(CURR_DIR))
  BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
  include $(BUILD_DIR)/make.common
else
  # New Modular Build way: EXT_BUILD_DIR must be set.
  # Also point BUILD_DIR to EXT_BUILD_DIR
  BUILD_DIR := $(EXT_BUILD_DIR)
  include $(EXT_BUILD_DIR)/make.common
endif

APP := tensorflow-2.18.1
LIBNAME := libtensorflowlite

PUBLIC_LIB_PATH := $(BCM_FSBUILD_DIR)/public/lib
PUBLIC_INC_PATH := $(BCM_FSBUILD_DIR)/public/include
export PUBLIC_LIB_PATH PUBLIC_INC_PATH TOOLCHAIN_VER

.PHONY: conditional_build 

ifneq ($(strip $(BUILD_BCM_BSTORM)),)
conditional_build: 
	$(MAKE) -f Makefile install  BUILD_BCM_BSTORM_TFLITE_EXAMPLES=$(BUILD_BCM_BSTORM_TFLITE_EXAMPLES)
	@echo "Done building $(APP)"
else
conditional_build:
	@echo "skipping $(LIBNAME) (not configured)"
endif

# NOTE: make clean from within app does not do a proper job, so wiping out
# entire directory to ensure consistency.
clean:
	$(MAKE) -f Makefile clean

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

bcm_dorel_distclean: distclean

CONSUMER_RELEASE_BINARYONLY_PREPARE: distclean

