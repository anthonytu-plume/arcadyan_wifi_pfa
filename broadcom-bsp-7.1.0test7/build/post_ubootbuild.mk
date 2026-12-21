BUILD_DIR ?= $(CURDIR)
include $(BUILD_DIR)/make.common

all:
	@if [ ! -z "$(UBOOT_DIR)" ]; then \
		echo; \
		echo -------------------------------------------; \
		echo ... uboot build at bootloaders/$(UBOOT_DIR); \
		if [ -d "$(BUILD_DIR)/bootloaders/$(UBOOT_DIR)" ]; then \
			cd $(BUILD_DIR)/bootloaders/$(UBOOT_DIR); \
			if [ -f uboot_repo_msg.txt ]; then cat uboot_repo_msg.txt; rm -f uboot_repo_msg.txt; fi; \
		fi; \
	fi
