CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common
PUBLIC_INC_DIR   := $(BUILD_DIR)/userspace/public/include
PUBLIC_LIBS_DIR  := $(BUILD_DIR)/userspace/public/libs
PRIVATE_APPS_DIR := $(BUILD_DIR)/userspace/private/apps
PRIVATE_INC_DIR  := $(BUILD_DIR)/userspace/private/include
DRIVER_INC_DIR   := $(BUILD_DIR)/bcmdrivers/opensource/include/bcm963xx
DATA_MODEL_DIR   := $(BUILD_DIR)/data-model
PUBLIC_APPS_DIR  := $(BUILD_DIR)/userspace/public/apps
PUBLIC_LIBS_DIR  := $(BUILD_DIR)/userspace/public/libs
PRIVATE_APPS_DIR := $(BUILD_DIR)/userspace/private/apps
PRIVATE_LIBS_DIR := $(BUILD_DIR)/userspace/private/libs
LIB_DIRS := $(PUBLIC_LIBS_DIR)/gen_util \
$(PUBLIC_LIBS_DIR)/sys_util \
$(PUBLIC_LIBS_DIR)/bcm_util \
$(PUBLIC_LIBS_DIR)/cms_util \
$(PUBLIC_LIBS_DIR)/cms_msg \
$(PRIVATE_LIBS_DIR)/beeputil
APP_DIRS := $(PRIVATE_APPS_DIR)/bas_client_lcm \
$(PRIVATE_APPS_DIR)/bas_client_rds \
$(PRIVATE_APPS_DIR)/bas_client_rg_lite \
$(PRIVATE_APPS_DIR)/bas_client_tr471 \
$(PRIVATE_APPS_DIR)/bcm_msgd \
$(PRIVATE_APPS_DIR)/lcm_md \
$(PRIVATE_APPS_DIR)/lcmTestSuite \
$(PRIVATE_APPS_DIR)/bbcd_lcm \
$(PUBLIC_APPS_DIR)/send_cms_msg
all: prebuild $(LIB_DIRS) $(APP_DIRS)
	for dir in $(LIB_DIRS) ; do \
		$(MAKE) -C $$dir -f Bcmbuild.mk ; \
	done; \
	for dir in $(APP_DIRS) ; do \
		$(MAKE) -C $$dir -f Bcmbuild.mk ; \
	done
	rm -rf $(BCM_FSINSTALL_DIR)/etc
prebuild:
	cp -f $(PUBLIC_INC_DIR)/*.h $(FSBUILD_PUBLIC_INC_DIR)
	cp -f $(PUBLIC_INC_DIR)/linux/*.h $(FSBUILD_PUBLIC_INC_DIR)
	mkdir -p $(FSBUILD_DRIVER_INC_DIR)
	cp -f $(DRIVER_INC_DIR)/*.h $(FSBUILD_DRIVER_INC_DIR)
	mkdir -p $(FSBUILD_SHARED_INC_DIR)
	cp -f $(PUBLIC_LIBS_DIR)/bcm_flashutil/*.h $(FSBUILD_PUBLIC_INC_DIR)
	cp -f $(PUBLIC_LIBS_DIR)/cms_msg/cms_msg.h $(FSBUILD_PUBLIC_INC_DIR)
	cp -f $(PUBLIC_LIBS_DIR)/cms_msg/cms_msg_modsw.h $(FSBUILD_PUBLIC_INC_DIR)
	cp -f $(PUBLIC_LIBS_DIR)/cms_util/*.h $(FSBUILD_PUBLIC_INC_DIR)
	cp -f $(DATA_MODEL_DIR)/mdm_validstrings.h $(FSBUILD_PUBLIC_INC_DIR)
	cp -f $(PRIVATE_INC_DIR)/*.h $(FSBUILD_PRIVATE_INC_DIR)
clean: $(LIB_DIRS) $(APP_DIRS)
	for dir in $(LIB_DIRS) ; do \
		$(MAKE) -C $$dir -f Bcmbuild.mk clean ; \
	done; \
	for dir in $(APP_DIRS) ; do \
		$(MAKE) -C $$dir -f Bcmbuild.mk clean ; \
	done
	rm -rf $(BCM_FSBUILD_DIR)
	rm -rf $(BCM_FSINSTALL_DIR)
