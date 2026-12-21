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

APP := LiteRT-2.3.0

.PHONY: conditional_build

ifneq ($(strip $(BUILD_BCM_BSTORM)),)
ifneq ($(strip $(BUILD_BCM_BSTORM_LITERT)),)
conditional_build:
	$(MAKE) -f Makefile install
	@echo "Done building $(APP)"
else
conditional_build:
	@echo "skipping $(APP) (BUILD_BCM_BSTORM_LITERT not configured)"
endif
else
conditional_build:
	@echo "skipping $(APP) (not configured)"
endif

clean:
	$(MAKE) -f Makefile clean

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

bcm_dorel_distclean: distclean

CONSUMER_RELEASE_BINARYONLY_PREPARE: distclean
