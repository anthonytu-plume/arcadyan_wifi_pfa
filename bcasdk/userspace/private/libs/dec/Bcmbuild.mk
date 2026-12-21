# TODO set dependancies

default: all

name	:= $(lastword $(MAKEFILE_LIST))
mdir	:= $(realpath $(dir $(name)))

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

DEC_SRC         := bas-d
DEC_BUILD_DIR   := bas-d/out.dec/
DEC_BUILD_ITEMS := bas-d/out.dec/target
DEC_SRC_PATH    := $(mdir)/$(DEC_SRC)
BSTORM_LIBS     := bstorm_libs
BSTORM_LIBS_PATH := $(shell realpath bstorm_libs)

LIB             := libdec_client.so
NJOBS := $(shell nproc)
DIRRR := $(shell pwd)

ifneq ($(wildcard make.remote),)
# Get source code from git.  Used by Broadcom internal builds.
include make.remote
else ifneq ($(wildcard tcaml-src*.tgz),)
$(DEC_SRC):
	tar zxf $(wildcard tcaml-src*.tgz)
else ifneq ($(DEC_RELEASE_TAR),)
	cd $(DEC_SRC) && tar --strip-components=1 -z -x -f ../$(DEC_RELEASE_TAR)
endif

export DEC_GIT_SHA DEC_GIT_REPO

.PHONY: all install clean clean-soft

$(BSTORM_LIBS)/libbstorm_core.so:

ifneq ($(strip $(BUILD_DEC)),)
ifneq ($(strip $(BUILD_BCM_BSTORM)),)

BSTORM_OPTION := -B $(BSTORM_LIBS_PATH)

$(BSTORM_LIBS)/libbstorm_core.so:
	mkdir -p $(BSTORM_LIBS)
	cp $(BCM_FSINSTALL_DIR)/lib/libbstorm_external_delegate.so $(BSTORM_LIBS)
	cp $(BCM_FSINSTALL_DIR)/lib/libbstorm_core.so  $(BSTORM_LIBS)
	cp $(BCM_FSBUILD_DIR)/private/include/bstorm_delegate.h $(BSTORM_LIBS)
	# Copy BSTM model support headers from bstorm package
	-cp $(BRCMDRIVERS_DIR)/../packages/ai/bstorm/bstorm/core/include/bstorm_init.h $(BSTORM_LIBS) 2>/dev/null || true
	-cp $(BRCMDRIVERS_DIR)/../packages/ai/bstorm/bstorm/core/include/bstorm_operations.h $(BSTORM_LIBS) 2>/dev/null || true
	-cp $(BRCMDRIVERS_DIR)/../packages/ai/bstorm/bstorm/core/include/bstorm_common.h $(BSTORM_LIBS) 2>/dev/null || true
	-cp $(BRCMDRIVERS_DIR)/../packages/ai/bstorm/bstorm/core/include/bstorm_types.h $(BSTORM_LIBS) 2>/dev/null || true
	-cp $(BRCMDRIVERS_DIR)/../packages/ai/bstorm/bstorm/core/include/bstorm_bstm_version.h $(BSTORM_LIBS) 2>/dev/null || true
	-cp $(BRCMDRIVERS_DIR)/../packages/ai/bstorm/bstorm/core/include/bstorm_printbuf.h $(BSTORM_LIBS) 2>/dev/null || true
	-cp $(BRCMDRIVERS_DIR)/../packages/ai/bstorm/bstorm/core/include/bstorm_operations_list.h $(BSTORM_LIBS) 2>/dev/null || true
endif

$(DEC_SRC)/cmake/aarch64.cmake: $(DEC_SRC)
	cp aarch64.cmake $(DEC_SRC)/cmake

$(DEC_BUILD_DIR): $(BSTORM_LIBS)/libbstorm_core.so $(DEC_SRC)/cmake/aarch64.cmake
	cd $(DEC_SRC) && \
	BAS_CMAKE_DEFINES="-DOPENSSL_ROOT_DIR=$(BCM_FSBUILD_DIR)/public/ -DOPENSSL_INCLUDE_DIR=$(BCM_FSBUILD_DIR)/public/include -DTFLITE_SRC_DIR=$(BCM_FSBUILD_DIR)/public/include -DTFLITE_LIB_DIR=$(BCM_FSBUILD_DIR)/public/lib/tensorflow -DCMAKE_EXE_LINKER_FLAGS='-L$(BCM_FSBUILD_DIR)/public/lib/tensorflow' -DCMAKE_SHARED_LINKER_FLAGS='-L$(BCM_FSBUILD_DIR)/public/lib/tensorflow'" \
	./configure.sh -v dec -a aarch64 -o $(BCM_FSINSTALL_DIR)/lib -r $(BCM_FSBUILD_DIR)/public/ $(BSTORM_OPTION)

# Define build targets based on BSTORM availability
# tflite_app requires TensorFlow Lite headers which are only available when BUILD_BCM_BSTORM is set
# dec_client is always needed for tcaml library
ifneq ($(strip $(BUILD_BCM_BSTORM)),)
DEC_BUILD_TARGETS := bas dec_client tflite_app dec_hub
else
DEC_BUILD_TARGETS := bas dec_client dec_hub
endif

$(DEC_BUILD_ITEMS)/$(LIB): $(DEC_BUILD_DIR)
	$(MAKE) -C $(DEC_BUILD_DIR) -j$(NJOBS) $(DEC_BUILD_TARGETS)

# Install target - skip CMake install which rebuilds all targets including tflite_app
# Instead, manually install the built artifacts
install: $(DEC_BUILD_ITEMS)/$(LIB)
	# Create target directory for CMake install artifacts
	mkdir -p $(DEC_BUILD_ITEMS)/lib $(DEC_BUILD_ITEMS)/bin $(DEC_BUILD_ITEMS)/include
	# Copy built libraries to target directory (including libdec_client.so from vendors/dec/client)
	-find $(DEC_BUILD_DIR) -maxdepth 4 -name "*.a" -exec cp {} $(DEC_BUILD_ITEMS)/lib/ \; 2>/dev/null || true
	-find $(DEC_BUILD_DIR) -maxdepth 4 -name "*.so" -exec cp {} $(DEC_BUILD_ITEMS)/lib/ \; 2>/dev/null || true
	-find $(DEC_BUILD_DIR) -maxdepth 4 -name "*.so.*" -exec cp {} $(DEC_BUILD_ITEMS)/lib/ \; 2>/dev/null || true
	# Copy built executables (dec_hub, etc.) to target directory
	-cp $(DEC_BUILD_DIR)/vendors/dec/server/dec_hub $(DEC_BUILD_ITEMS)/bin/ 2>/dev/null || true
ifneq ($(strip $(BUILD_BCM_BSTORM)),)
	-cp $(DEC_BUILD_DIR)/vendors/dec/server/tflite_app $(DEC_BUILD_ITEMS)/bin/ 2>/dev/null || true
endif
	# Copy headers
	-cp $(DEC_SRC)/vendors/dec/include/dec.h $(DEC_BUILD_ITEMS)/include/ 2>/dev/null || true
	# Install to final destination
	-install -p -m 755 -t $(BCM_FSINSTALL_DIR)/lib $(DEC_BUILD_ITEMS)/lib/*.a 2>/dev/null || true
	-install -p -m 755 -t $(BCM_FSINSTALL_DIR)/lib $(DEC_BUILD_ITEMS)/lib/*.so 2>/dev/null || true
	-install -p -m 755 -t $(BCM_FSINSTALL_DIR)/lib $(DEC_BUILD_ITEMS)/lib/*.so.* 2>/dev/null || true
	-install -p -m 755 -t $(BCM_FSINSTALL_DIR)/bin $(DEC_BUILD_ITEMS)/bin/* 2>/dev/null || true
	-install -p -m 444 -t $(BCM_FSINSTALL_DIR)/include $(DEC_BUILD_ITEMS)/include/dec.h 2>/dev/null || true

all: install

clean:
	-rm -rf $(DEC_BUILD_DIR)

clean-soft:
	-$(MAKE) -C $(DEC_BUILD_DIR) clean


else
all install clean clean-soft:
	@echo "Skipping $@ (not configured)"

endif
