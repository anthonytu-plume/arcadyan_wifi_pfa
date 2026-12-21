default: install


ifeq ($(BCM_MODULAR_BUILD),)
  # Old way: infer location of make.common based on pwd.
  CURR_DIR := $(shell pwd)
  BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
  BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
  include $(BUILD_DIR)/make.common
else
  # New Modular Build way: EXT_BUILD_DIR must be set.
  # Also point BUILD_DIR to EXT_BUILD_DIR
  BUILD_DIR := $(EXT_BUILD_DIR)
  include $(EXT_BUILD_DIR)/make.common
endif


export BCM_FSINSTALL_DIR

all dynamic install: conditional_build

ifneq ($(strip $(BCM_CGROUPS)),)
conditional_build:
	$(MAKE) -f Makefile install
else
conditional_build:
	@echo "Skipping cgroupctl (not configured)"
endif

clean:
	$(MAKE) -f Makefile clean


# No action needed, just need no-op target here.
CONSUMER_RELEASE_BINARYONLY_PREPARE:


shell:
	bash -i
