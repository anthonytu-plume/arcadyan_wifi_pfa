EXE := tcamld

LOCAL_BUILD           := objs-app
LOCAL_BUILD_SUBDIR    := $(LOCAL_BUILD)/$(ARCH)
EXE_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/private/bin
FINAL_EXE_INSTALL_DIR := $(BCM_FSINSTALL_DIR)/bin

TCAML_SRC_DIR := tcaml-src
TCAML_LIB_PATH := $(TCAML_SRC_DIR)/lib
MODEL_DIR := /etc/model

# Set model version from tcaml.hpp file (i.e. latest model)
# MODEL_VERSION := $(shell printf "\#include <stdio.h>\nint main() {printf(\"%%d.%%d.%%d\",TCAML_VERSION_MODEL_MAJOR,TCAML_VERSION_MODEL_MINOR,TCAML_VERSION_MODEL_PATCH);}" | g++ -x c++ -include $(TCAML_SRC_DIR)/lib/tcaml.hpp - && ./a.out && rm -f a.out)
MODEL_VERSION := 3.1.0

# Model type to load by default
ifneq ($(strip $(BUILD_TCAMLD_USES_TFLITE_BSTORM)),)
MODEL_TYPE := tflite 
else
MODEL_TYPE := bstm
endif

ifneq ($(strip $(BUILD_TCAMLD_USES_LITERT)),)
MODEL_TYPE := npu_tflite
endif

BSTORM_MODEL_PREFIX := tcaml.bstm
BSTORM_MODEL_FILE := $(BSTORM_MODEL_PREFIX).$(CHIP)-$(MODEL_VERSION)
TFLITE_MODEL_PREFIX := tcaml.tflite
TFLITE_MODEL_FILE := $(TFLITE_MODEL_PREFIX)-$(MODEL_VERSION)
CONF_MODEL_PREFIX := tcaml.conf
MODEL_CONF_FILE := $(CONF_MODEL_PREFIX)-$(MODEL_VERSION)
NPU_MODEL_FILE := tcaml.npu.tflite.$(CHIP)-$(MODEL_VERSION)
NPU_MODEL_PATH := $(mdir)/objs-model/$(ARCH)/$(NPU_MODEL_FILE)
ifeq ($(wildcard $(mdir)/Makefile-app.fullsrc),)
NPU_MODEL_PATH := $(mdir)/$(NPU_MODEL_FILE)
endif

ifneq ($(strip $(BUILD_TCAMLD_USES_TFLITE_BSTORM)),)
MODEL_FILE := $(TFLITE_MODEL_FILE)
else
MODEL_FILE := $(BSTORM_MODEL_FILE)
endif

ifneq ($(strip $(BUILD_TCAMLD_USES_LITERT)),)
MODEL_FILE := $(NPU_MODEL_FILE)
endif

export EXE_INSTALL_DIR MODEL_VERSION MODEL_TYPE MODEL_DIR TCAML_LIB_PATH
export BSTORM_MODEL_FILE TFLITE_MODEL_FILE MODEL_FILE MODEL_CONF_FILE BUILD_DEC
export NPU_MODEL_PATH

.PHONY: compile_npu_model
ifneq ($(strip $(BUILD_TCAMLD_USES_LITERT)),)
ifneq ($(wildcard $(mdir)/Makefile-app.fullsrc),)
TCAML_LITERT_HOST_TOOLS := $(BUILD_DIR)/packages/ai/bstorm/host_tools
compile_npu_model:
	$(MAKE) -C $(BUILD_DIR)/packages/ai/bstorm -f Bcmbuild.mk litert_build_host
	python3 $(mdir)/scripts/compile_litert.py \
		--compiler $(TCAML_LITERT_HOST_TOOLS)/bin/apply_plugin_main \
		--plugin-dir $(TCAML_LITERT_HOST_TOOLS)/lib \
		--platform "$$(cat $(TCAML_LITERT_HOST_TOOLS)/platform)" \
		--model $(TCAML_SRC_PATH)/lib/$(TFLITE_MODEL_FILE) --output $(NPU_MODEL_PATH)
else
compile_npu_model:
	@test -s $(NPU_MODEL_PATH) || { echo "Missing shipped TCAML LiteRT model: $(NPU_MODEL_PATH)"; exit 1; }
endif
else
compile_npu_model:
endif


all install: conditional_build


ifneq ($(strip $(BUILD_TCAMLD)),)
conditional_build: compile_npu_model
	mkdir -p $(LOCAL_BUILD_SUBDIR)
	$(MAKE) -C $(LOCAL_BUILD_SUBDIR) -r -f $(mdir)/Makefile-app install
ifeq ($(wildcard $(mdir)/Makefile-app.fullsrc),)
ifneq ($(strip $(BUILD_TCAMLD_USES_LITERT)),)
	mkdir -p $(INSTALL_DIR)/etc/model $(BCM_FSBUILD_DIR)/private/include
	install -m 644 $(NPU_MODEL_PATH) $(INSTALL_DIR)/etc/model/$(MODEL_FILE)
	install -m 644 $(mdir)/$(MODEL_CONF_FILE) $(INSTALL_DIR)/etc/model/$(MODEL_CONF_FILE)
	install -m 444 $(mdir)/tcaml_ipc_defs.h.shipped $(BCM_FSBUILD_DIR)/private/include/tcaml_ipc_defs.h
endif
endif
	mkdir -p $(FINAL_EXE_INSTALL_DIR)
	install -p -t $(FINAL_EXE_INSTALL_DIR) $(EXE_INSTALL_DIR)/$(EXE)
	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
	install $(mdir)/scripts/tcamld.sh $(INSTALL_DIR)/etc/init.d
	sed -i 's/__TFLITE_MODEL_FILE__/\/etc\/model\/$(TFLITE_MODEL_FILE)/g' $(INSTALL_DIR)/etc/init.d/tcamld.sh
	sed -i 's/__MODEL_FILE__/\/etc\/model\/$(MODEL_FILE)/g' $(INSTALL_DIR)/etc/init.d/tcamld.sh
	sed -i 's/__MODEL_CONFIG__/\/etc\/model\/$(MODEL_CONF_FILE)/g' $(INSTALL_DIR)/etc/init.d/tcamld.sh
	install $(mdir)/scripts/tcamld-nft.sh $(INSTALL_DIR)/bin/tcamld-nft.sh
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S98tcamld; ln -s ../init.d/tcamld.sh S98tcamld)
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f K10tcamld; ln -s ../init.d/tcamld.sh K10tcamld)

save_binaries:
	$(MAKE) -C $(LOCAL_BUILD_SUBDIR) -f $(mdir)/Makefile-app $@
ifneq ($(strip $(BUILD_TCAMLD_USES_LITERT)),)
ifneq ($(wildcard $(mdir)/Makefile-app.fullsrc),)
	install -m 644 $(NPU_MODEL_PATH) $(mdir)/$(NPU_MODEL_FILE)
	install -m 644 $(TCAML_SRC_PATH)/lib/$(MODEL_CONF_FILE) $(mdir)/$(MODEL_CONF_FILE)
	install -m 444 $(TCAML_SRC_PATH)/app/tcaml_ipc_defs.h $(mdir)/tcaml_ipc_defs.h.shipped
endif
endif

else
conditional_build:
	@echo "Skipping $(EXE) (not configured)"
endif


clean:
	set -e; if [ -e $(LOCAL_BUILD_SUBDIR) ]; then \
	$(MAKE) -C $(LOCAL_BUILD_SUBDIR) -f $(mdir)/Makefile-app clean; \
	rm -rf $(LOCAL_BUILD); \
	fi
	rm -f $(INSTALL_DIR)/etc/init.d/tcamld.sh
	rm -f $(INSTALL_DIR)/etc/rc3.d/S97tcamld
	rm -f $(INSTALL_DIR)/bin/tcamld-nft.sh
