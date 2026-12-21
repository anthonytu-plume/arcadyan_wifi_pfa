VERSION = 2.18.1
SRCDIR = tensorflow-$(VERSION)
LCL_BUILD_DIR = tflite_build
LIB = $(LCL_BUILD_DIR)/libtensorflow-lite.so
LCL_FLATC_BUILD_DIR = flatc_build
FLATC = $(LCL_FLATC_BUILD_DIR)/_deps/flatbuffers-build/flatc
LCL_PROTOC_BUILD_DIR = protoc_build
LCL_PROTOBUF_SRC = protobuf-3.21.9
PROTOC = $(LCL_PROTOC_BUILD_DIR)/bin/protoc
# ARM64 protobuf library for linking examples
LCL_PROTOBUF_ARM_BUILD_DIR = protobuf_arm_build
PROTOBUF_ARM_LIB = $(LCL_PROTOBUF_ARM_BUILD_DIR)/lib/libprotobuf.so
LABEL_IMAGE = label_image
BENCHMARK_MODEL = benchmark_model
TFLOW_C_FLAGS = -Wno-psabi -fdata-sections -ffunction-sections -Wl,--gc-sections

GCC_VERSION := $(shell echo "$(TOOLCHAIN_VER)" | cut -f1 -d.)
ifneq ($(shell [ $(GCC_VERSION) -gt 12 ] && echo 1),)
TFLOW_C_FLAGS += -Wno-stringop-overflow -Wno-stringop-overread
endif
# XNNPACK NEON kernels pass int32_t*/struct* to 16-bit vld1 intrinsics (harmless on
# little-endian); gcc 14+ turned this warning into a hard error.
ifneq ($(shell [ $(GCC_VERSION) -gt 13 ] && echo 1),)
TFLOW_C_FLAGS += -Wno-error=incompatible-pointer-types
# TFLite tools sources rely on <cstdint> being pulled in transitively, which gcc 14+ headers no longer do
TFLOW_C_FLAGS += -include stdint.h
# -include stdint.h pulls in features.h before xnnpack memory.c defines _GNU_SOURCE, hiding mremap/MREMAP_MAYMOVE
TFLOW_C_FLAGS += -D_GNU_SOURCE
endif
# musl lacks strtoll_l/strtoull_l (flatbuffers selects them when _XOPEN_VERSION >= 700) and mallinfo
ifneq ($(findstring musl,$(TOOLCHAIN_SYSROOT)),)
TFLOW_C_FLAGS += -DFLATBUFFERS_LOCALE_INDEPENDENT=0 -D__NO_MALLINFO__
endif

CMAKE := CMAKE_BUILD_PARALLEL_LEVEL=$(BRCM_MAX_JOBS) $(if $(shell which cmake3),cmake3,cmake)

# XNNPACK version - sync with tensorflow/lite/tools/cmake/modules/xnnpack.cmake
XNNPACK_COMMIT := 6b83f69d4938da4dc9ad63c00bd13e9695659a51
XNNPACK_DIR := $(LCL_BUILD_DIR)/xnnpack

# ============================================================================
# Local dependency tarballs (fetch-from-web-or-use-cached pattern)
# All deps stored alongside the tensorflow zip and protobuf tarball.
# ============================================================================
DEPS_SRC_DIR := deps_src

# --- TFLite FetchContent dependencies ---
ABSEIL_CPP_COMMIT  := fb3621f4f897824c0dbe0615fa94543df6192f30
EIGEN_COMMIT       := 33d0937c6bdf5ec999939fb17f2a553183d14a74
FARMHASH_COMMIT    := 0d859a811870d10f53a594927d0d0b97573ad06d
FFT2D_VERSION      := v1.0
FLATBUFFERS_COMMIT := e6463926479bd6b330cbcf673f7e917803fd5831
GEMMLOWP_COMMIT    := 16e8662c34917be0065110bfcd9cc27d30f52fdf
RUY_COMMIT         := 3286a34cc8de6149ac6844107dfdffac91531e72
ML_DTYPES_COMMIT   := 24084d9ed2c3d45bf83b7a9bff833aa185bf9172

ABSEIL_CPP_TAR  := abseil-cpp-$(ABSEIL_CPP_COMMIT).tar.gz
EIGEN_TAR       := eigen-$(EIGEN_COMMIT).tar.gz
FARMHASH_TAR    := farmhash-$(FARMHASH_COMMIT).tar.gz
FFT2D_TAR       := OouraFFT-1.0.tar.gz
FLATBUFFERS_TAR := flatbuffers-$(FLATBUFFERS_COMMIT).tar.gz
GEMMLOWP_TAR    := gemmlowp-$(GEMMLOWP_COMMIT).tar.gz
RUY_TAR         := ruy-$(RUY_COMMIT).tar.gz
ML_DTYPES_TAR   := ml_dtypes-$(ML_DTYPES_COMMIT).tar.gz

ABSEIL_CPP_URL  := https://github.com/abseil/abseil-cpp/archive/$(ABSEIL_CPP_COMMIT).tar.gz
EIGEN_URL       := https://gitlab.com/libeigen/eigen/-/archive/$(EIGEN_COMMIT)/eigen-$(EIGEN_COMMIT).tar.gz
FARMHASH_URL    := https://github.com/google/farmhash/archive/$(FARMHASH_COMMIT).tar.gz
FFT2D_URL       := https://storage.googleapis.com/mirror.tensorflow.org/github.com/petewarden/OouraFFT/archive/v1.0.tar.gz
FLATBUFFERS_URL := https://github.com/google/flatbuffers/archive/$(FLATBUFFERS_COMMIT).tar.gz
GEMMLOWP_URL    := https://github.com/google/gemmlowp/archive/$(GEMMLOWP_COMMIT).tar.gz
RUY_URL         := https://github.com/google/ruy/archive/$(RUY_COMMIT).tar.gz
ML_DTYPES_URL   := https://github.com/jax-ml/ml_dtypes/archive/$(ML_DTYPES_COMMIT).tar.gz

# --- XNNPACK sub-dependencies ---
XNNPACK_TAR     := xnnpack-$(XNNPACK_COMMIT).tar.gz

CPUINFO_COMMIT     := fa1c679da8d19e1d87f20175ae1ec10995cd3dd3
FP16_COMMIT        := 0a92994d729ff76a58f692d3028ca1b64b145d91
FXDIV_COMMIT       := b408327ac2a15ec3e43352421954f5b1967701d1
PTHREADPOOL_COMMIT := 4fe0e1e183925bf8cfa6aae24237e724a96479b8
KLEIDIAI_COMMIT    := cddf991af5de49fd34949fa39690e4e906e04074
PSIMD_COMMIT       := 072586a71b55b7f8c584153d223e95687148a900
# Googletest: used by KleidiAI (FetchContent) and optionally by XNNPACK (tests OFF)
GOOGLETEST_TAG     := v1.14.0
GOOGLETEST_VER     := 1.14.0

CPUINFO_TAR     := cpuinfo-$(CPUINFO_COMMIT).zip
FP16_TAR        := FP16-$(FP16_COMMIT).zip
FXDIV_TAR       := FXdiv-$(FXDIV_COMMIT).zip
PTHREADPOOL_TAR := pthreadpool-$(PTHREADPOOL_COMMIT).zip
KLEIDIAI_TAR    := kleidiai-$(KLEIDIAI_COMMIT).zip
PSIMD_TAR       := psimd-$(PSIMD_COMMIT).zip
GOOGLETEST_TAR  := googletest-$(GOOGLETEST_TAG).tar.gz

CPUINFO_URL     := https://github.com/pytorch/cpuinfo/archive/$(CPUINFO_COMMIT).zip
FP16_URL        := https://github.com/Maratyszcza/FP16/archive/$(FP16_COMMIT).zip
FXDIV_URL       := https://github.com/Maratyszcza/FXdiv/archive/$(FXDIV_COMMIT).zip
PTHREADPOOL_URL := https://github.com/Maratyszcza/pthreadpool/archive/$(PTHREADPOOL_COMMIT).zip
KLEIDIAI_URL    := https://gitlab.arm.com/kleidi/kleidiai/-/archive/$(KLEIDIAI_COMMIT)/kleidiai-$(KLEIDIAI_COMMIT).zip
PSIMD_URL       := https://github.com/Maratyszcza/psimd/archive/$(PSIMD_COMMIT).zip
GOOGLETEST_URL  := https://github.com/google/googletest/archive/refs/tags/$(GOOGLETEST_TAG).tar.gz

# Extracted source directory names (as they appear inside the archives)
ABSEIL_CPP_SRCDIR  := $(DEPS_SRC_DIR)/abseil-cpp-$(ABSEIL_CPP_COMMIT)
EIGEN_SRCDIR       := $(DEPS_SRC_DIR)/eigen-$(EIGEN_COMMIT)
FARMHASH_SRCDIR    := $(DEPS_SRC_DIR)/farmhash-$(FARMHASH_COMMIT)
FFT2D_SRCDIR       := $(DEPS_SRC_DIR)/OouraFFT-1.0
FLATBUFFERS_SRCDIR := $(DEPS_SRC_DIR)/flatbuffers-$(FLATBUFFERS_COMMIT)
GEMMLOWP_SRCDIR    := $(DEPS_SRC_DIR)/gemmlowp-$(GEMMLOWP_COMMIT)
RUY_SRCDIR         := $(DEPS_SRC_DIR)/ruy-$(RUY_COMMIT)
ML_DTYPES_SRCDIR   := $(DEPS_SRC_DIR)/ml_dtypes-$(ML_DTYPES_COMMIT)
CPUINFO_SRCDIR     := $(DEPS_SRC_DIR)/cpuinfo-$(CPUINFO_COMMIT)
FP16_SRCDIR        := $(DEPS_SRC_DIR)/FP16-$(FP16_COMMIT)
FXDIV_SRCDIR       := $(DEPS_SRC_DIR)/FXdiv-$(FXDIV_COMMIT)
PTHREADPOOL_SRCDIR := $(DEPS_SRC_DIR)/pthreadpool-$(PTHREADPOOL_COMMIT)
KLEIDIAI_SRCDIR    := $(DEPS_SRC_DIR)/kleidiai-$(KLEIDIAI_COMMIT)
PSIMD_SRCDIR       := $(DEPS_SRC_DIR)/psimd-$(PSIMD_COMMIT)
GOOGLETEST_SRCDIR  := $(DEPS_SRC_DIR)/googletest-$(GOOGLETEST_VER)

# ============================================================================
# Source extraction
# ============================================================================

$(SRCDIR):
	unzip $(SRCDIR).zip

# ============================================================================
# Fetch-or-use-cached targets for all dependencies
# Same pattern as protobuf: if tarball exists, use it; if not, download.
# ============================================================================

$(LCL_PROTOBUF_SRC).tar.gz:
	@if [ ! -f $(LCL_PROTOBUF_SRC).tar.gz ]; then \
		echo "Downloading protobuf-3.21.9 for host protoc build..."; \
		wget -q https://github.com/protocolbuffers/protobuf/releases/download/v21.9/protobuf-cpp-3.21.9.tar.gz -O $(LCL_PROTOBUF_SRC).tar.gz; \
	else \
		echo "Using cached $(LCL_PROTOBUF_SRC).tar.gz"; \
	fi

$(XNNPACK_TAR):
	@if [ ! -f $(XNNPACK_TAR) ]; then \
		echo "Downloading XNNPACK $(XNNPACK_COMMIT)..."; \
		wget -q https://github.com/google/XNNPACK/archive/$(XNNPACK_COMMIT).tar.gz -O $(XNNPACK_TAR); \
	else \
		echo "Using cached $(XNNPACK_TAR)"; \
	fi

$(ABSEIL_CPP_TAR):
	@if [ ! -f $(ABSEIL_CPP_TAR) ]; then \
		echo "Downloading abseil-cpp..."; \
		wget -q $(ABSEIL_CPP_URL) -O $(ABSEIL_CPP_TAR); \
	else \
		echo "Using cached $(ABSEIL_CPP_TAR)"; \
	fi

$(EIGEN_TAR):
	@if [ ! -f $(EIGEN_TAR) ]; then \
		echo "Downloading eigen..."; \
		wget -q $(EIGEN_URL) -O $(EIGEN_TAR); \
	else \
		echo "Using cached $(EIGEN_TAR)"; \
	fi

$(FARMHASH_TAR):
	@if [ ! -f $(FARMHASH_TAR) ]; then \
		echo "Downloading farmhash..."; \
		wget -q $(FARMHASH_URL) -O $(FARMHASH_TAR); \
	else \
		echo "Using cached $(FARMHASH_TAR)"; \
	fi

$(FFT2D_TAR):
	@if [ ! -f $(FFT2D_TAR) ]; then \
		echo "Downloading fft2d (OouraFFT)..."; \
		wget -q $(FFT2D_URL) -O $(FFT2D_TAR); \
	else \
		echo "Using cached $(FFT2D_TAR)"; \
	fi

$(FLATBUFFERS_TAR):
	@if [ ! -f $(FLATBUFFERS_TAR) ]; then \
		echo "Downloading flatbuffers..."; \
		wget -q $(FLATBUFFERS_URL) -O $(FLATBUFFERS_TAR); \
	else \
		echo "Using cached $(FLATBUFFERS_TAR)"; \
	fi

$(GEMMLOWP_TAR):
	@if [ ! -f $(GEMMLOWP_TAR) ]; then \
		echo "Downloading gemmlowp..."; \
		wget -q $(GEMMLOWP_URL) -O $(GEMMLOWP_TAR); \
	else \
		echo "Using cached $(GEMMLOWP_TAR)"; \
	fi

$(RUY_TAR):
	@if [ ! -f $(RUY_TAR) ]; then \
		echo "Downloading ruy..."; \
		wget -q $(RUY_URL) -O $(RUY_TAR); \
	else \
		echo "Using cached $(RUY_TAR)"; \
	fi

$(ML_DTYPES_TAR):
	@if [ ! -f $(ML_DTYPES_TAR) ]; then \
		echo "Downloading ml_dtypes..."; \
		wget -q $(ML_DTYPES_URL) -O $(ML_DTYPES_TAR); \
	else \
		echo "Using cached $(ML_DTYPES_TAR)"; \
	fi

$(CPUINFO_TAR):
	@if [ ! -f $(CPUINFO_TAR) ]; then \
		echo "Downloading cpuinfo..."; \
		wget -q $(CPUINFO_URL) -O $(CPUINFO_TAR); \
	else \
		echo "Using cached $(CPUINFO_TAR)"; \
	fi

$(FP16_TAR):
	@if [ ! -f $(FP16_TAR) ]; then \
		echo "Downloading FP16..."; \
		wget -q $(FP16_URL) -O $(FP16_TAR); \
	else \
		echo "Using cached $(FP16_TAR)"; \
	fi

$(FXDIV_TAR):
	@if [ ! -f $(FXDIV_TAR) ]; then \
		echo "Downloading FXdiv..."; \
		wget -q $(FXDIV_URL) -O $(FXDIV_TAR); \
	else \
		echo "Using cached $(FXDIV_TAR)"; \
	fi

$(PTHREADPOOL_TAR):
	@if [ ! -f $(PTHREADPOOL_TAR) ]; then \
		echo "Downloading pthreadpool..."; \
		wget -q $(PTHREADPOOL_URL) -O $(PTHREADPOOL_TAR); \
	else \
		echo "Using cached $(PTHREADPOOL_TAR)"; \
	fi

$(KLEIDIAI_TAR):
	@if [ ! -f $(KLEIDIAI_TAR) ]; then \
		echo "Downloading kleidiai..."; \
		wget -q $(KLEIDIAI_URL) -O $(KLEIDIAI_TAR); \
	else \
		echo "Using cached $(KLEIDIAI_TAR)"; \
	fi

$(PSIMD_TAR):
	@if [ ! -f $(PSIMD_TAR) ]; then \
		echo "Downloading psimd..."; \
		wget -q $(PSIMD_URL) -O $(PSIMD_TAR); \
	else \
		echo "Using cached $(PSIMD_TAR)"; \
	fi

$(GOOGLETEST_TAR):
	@if [ ! -f $(GOOGLETEST_TAR) ]; then \
		echo "Downloading googletest..."; \
		wget -q $(GOOGLETEST_URL) -O $(GOOGLETEST_TAR); \
	else \
		echo "Using cached $(GOOGLETEST_TAR)"; \
	fi

# ============================================================================
# Extraction targets (stamp-file based, extract once)
# ============================================================================

$(LCL_PROTOBUF_SRC): $(LCL_PROTOBUF_SRC).tar.gz
	tar -xzf $(LCL_PROTOBUF_SRC).tar.gz

# XNNPACK: extract from tarball, then apply kleidiai hash patch
$(XNNPACK_DIR)/.patched: $(SRCDIR)/.patched $(XNNPACK_TAR)
	mkdir -p $(LCL_BUILD_DIR)
	@if [ ! -d $(XNNPACK_DIR)/cmake ]; then \
		echo "Extracting XNNPACK from tarball..."; \
		rm -rf $(XNNPACK_DIR); \
		tar -xzf $(XNNPACK_TAR) -C $(LCL_BUILD_DIR); \
		mv $(LCL_BUILD_DIR)/XNNPACK-$(XNNPACK_COMMIT) $(XNNPACK_DIR) 2>/dev/null; \
		mv $(LCL_BUILD_DIR)/xnnpack-$(XNNPACK_COMMIT) $(XNNPACK_DIR) 2>/dev/null; \
		true; \
	fi
	@if grep -q "88233e427be6579560073267575f00f3b5fc370a31a43bbdd87a1810bd4bf1b6" $(XNNPACK_DIR)/cmake/DownloadKleidiAI.cmake 2>/dev/null; then \
		echo "Patching XNNPACK kleidiai hash..."; \
		sed -i 's/88233e427be6579560073267575f00f3b5fc370a31a43bbdd87a1810bd4bf1b6/5d4fe6b12ab999b40b26fc2760b3f1e2d134029acd9546541e118494fe11fb03/g' $(XNNPACK_DIR)/cmake/DownloadKleidiAI.cmake; \
		sed -i 's/88233e427be6579560073267575f00f3b5fc370a31a43bbdd87a1810bd4bf1b6/5d4fe6b12ab999b40b26fc2760b3f1e2d134029acd9546541e118494fe11fb03/g' $(XNNPACK_DIR)/WORKSPACE; \
	else \
		echo "XNNPACK kleidiai hash already patched"; \
	fi
	touch $(XNNPACK_DIR)/.patched

# TFLite FetchContent deps extraction
$(ABSEIL_CPP_SRCDIR)/.extracted: $(ABSEIL_CPP_TAR)
	mkdir -p $(DEPS_SRC_DIR)
	tar -xzf $(ABSEIL_CPP_TAR) -C $(DEPS_SRC_DIR)
	touch $(ABSEIL_CPP_SRCDIR)/.extracted

$(EIGEN_SRCDIR)/.extracted: $(EIGEN_TAR)
	mkdir -p $(DEPS_SRC_DIR)
	tar -xzf $(EIGEN_TAR) -C $(DEPS_SRC_DIR)
	touch $(EIGEN_SRCDIR)/.extracted

$(FARMHASH_SRCDIR)/.extracted: $(FARMHASH_TAR)
	mkdir -p $(DEPS_SRC_DIR)
	tar -xzf $(FARMHASH_TAR) -C $(DEPS_SRC_DIR)
	touch $(FARMHASH_SRCDIR)/.extracted

$(FFT2D_SRCDIR)/.extracted: $(FFT2D_TAR)
	mkdir -p $(DEPS_SRC_DIR)
	tar -xzf $(FFT2D_TAR) -C $(DEPS_SRC_DIR)
	touch $(FFT2D_SRCDIR)/.extracted

$(FLATBUFFERS_SRCDIR)/.extracted: $(FLATBUFFERS_TAR)
	mkdir -p $(DEPS_SRC_DIR)
	tar -xzf $(FLATBUFFERS_TAR) -C $(DEPS_SRC_DIR)
	touch $(FLATBUFFERS_SRCDIR)/.extracted

$(GEMMLOWP_SRCDIR)/.extracted: $(GEMMLOWP_TAR)
	mkdir -p $(DEPS_SRC_DIR)
	tar -xzf $(GEMMLOWP_TAR) -C $(DEPS_SRC_DIR)
	touch $(GEMMLOWP_SRCDIR)/.extracted

$(RUY_SRCDIR)/.extracted: $(RUY_TAR)
	mkdir -p $(DEPS_SRC_DIR)
	tar -xzf $(RUY_TAR) -C $(DEPS_SRC_DIR)
	touch $(RUY_SRCDIR)/.extracted

$(ML_DTYPES_SRCDIR)/.extracted: $(ML_DTYPES_TAR)
	mkdir -p $(DEPS_SRC_DIR)
	tar -xzf $(ML_DTYPES_TAR) -C $(DEPS_SRC_DIR)
	touch $(ML_DTYPES_SRCDIR)/.extracted

# XNNPACK sub-deps extraction
$(CPUINFO_SRCDIR)/.extracted: $(CPUINFO_TAR)
	mkdir -p $(DEPS_SRC_DIR)
	unzip -qo $(CPUINFO_TAR) -d $(DEPS_SRC_DIR)
	touch $(CPUINFO_SRCDIR)/.extracted

$(FP16_SRCDIR)/.extracted: $(FP16_TAR)
	mkdir -p $(DEPS_SRC_DIR)
	unzip -qo $(FP16_TAR) -d $(DEPS_SRC_DIR)
	touch $(FP16_SRCDIR)/.extracted

$(FXDIV_SRCDIR)/.extracted: $(FXDIV_TAR)
	mkdir -p $(DEPS_SRC_DIR)
	unzip -qo $(FXDIV_TAR) -d $(DEPS_SRC_DIR)
	touch $(FXDIV_SRCDIR)/.extracted

$(PTHREADPOOL_SRCDIR)/.extracted: $(PTHREADPOOL_TAR)
	mkdir -p $(DEPS_SRC_DIR)
	unzip -qo $(PTHREADPOOL_TAR) -d $(DEPS_SRC_DIR)
	touch $(PTHREADPOOL_SRCDIR)/.extracted

$(KLEIDIAI_SRCDIR)/.extracted: $(KLEIDIAI_TAR)
	mkdir -p $(DEPS_SRC_DIR)
	unzip -qo $(KLEIDIAI_TAR) -d $(DEPS_SRC_DIR)
	touch $(KLEIDIAI_SRCDIR)/.extracted

$(PSIMD_SRCDIR)/.extracted: $(PSIMD_TAR)
	mkdir -p $(DEPS_SRC_DIR)
	unzip -qo $(PSIMD_TAR) -d $(DEPS_SRC_DIR)
	touch $(PSIMD_SRCDIR)/.extracted

$(GOOGLETEST_SRCDIR)/.extracted: $(GOOGLETEST_TAR)
	mkdir -p $(DEPS_SRC_DIR)
	tar -xzf $(GOOGLETEST_TAR) -C $(DEPS_SRC_DIR)
	touch $(GOOGLETEST_SRCDIR)/.extracted

# Convenience target: all deps extracted
DEPS_EXTRACTED := \
	$(ABSEIL_CPP_SRCDIR)/.extracted \
	$(EIGEN_SRCDIR)/.extracted \
	$(FARMHASH_SRCDIR)/.extracted \
	$(FFT2D_SRCDIR)/.extracted \
	$(FLATBUFFERS_SRCDIR)/.extracted \
	$(GEMMLOWP_SRCDIR)/.extracted \
	$(RUY_SRCDIR)/.extracted \
	$(ML_DTYPES_SRCDIR)/.extracted \
	$(CPUINFO_SRCDIR)/.extracted \
	$(FP16_SRCDIR)/.extracted \
	$(FXDIV_SRCDIR)/.extracted \
	$(PTHREADPOOL_SRCDIR)/.extracted \
	$(KLEIDIAI_SRCDIR)/.extracted \
	$(PSIMD_SRCDIR)/.extracted \
	$(GOOGLETEST_SRCDIR)/.extracted

# ============================================================================
# flatc (host) build
# ============================================================================

FLATC_CMAKE_CONFIGURED := $(LCL_FLATC_BUILD_DIR)/.cmake_configured

$(FLATC_CMAKE_CONFIGURED): $(SRCDIR)
	mkdir -p $(LCL_FLATC_BUILD_DIR)
	cd $(LCL_FLATC_BUILD_DIR) && \
	   CC=gcc CXX=g++ AR=ar $(CMAKE) -DCMAKE_VERBOSE_MAKEFILE:BOOL=OFF \
	    -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ -DCMAKE_AR=/usr/bin/ar \
	    -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=x86_64 \
	    ../$(SRCDIR)/tensorflow/lite/tools/cmake/native_tools/flatbuffers
	touch $(FLATC_CMAKE_CONFIGURED)

$(FLATC): $(FLATC_CMAKE_CONFIGURED)
	CC=gcc CXX=g++ AR=ar $(MAKE) -C $(LCL_FLATC_BUILD_DIR) flatc

# ============================================================================
# protoc (host x86_64) and ARM64 protobuf library
# ============================================================================

PROTOC_CONFIGURED := $(LCL_PROTOC_BUILD_DIR)/.configured

$(PROTOC_CONFIGURED): $(LCL_PROTOBUF_SRC)
	mkdir -p $(LCL_PROTOC_BUILD_DIR)
	cd $(LCL_PROTOC_BUILD_DIR) && \
	CC=gcc CXX=g++ AR=ar RANLIB=ranlib ../$(LCL_PROTOBUF_SRC)/configure \
		--prefix=$(CURDIR)/$(LCL_PROTOC_BUILD_DIR) \
		CC=gcc CXX=g++ AR=ar RANLIB=ranlib CPP="gcc -E" LD=ld NM=nm OBJDUMP=objdump
	touch $(PROTOC_CONFIGURED)

$(PROTOC): $(PROTOC_CONFIGURED)
	$(MAKE) -j$(BRCM_MAX_JOBS) -C $(LCL_PROTOC_BUILD_DIR) CC=gcc CXX=g++ AR=ar RANLIB=ranlib CPP="gcc -E" LD=ld NM=nm OBJDUMP=objdump && \
	$(MAKE) -C $(LCL_PROTOC_BUILD_DIR) install CC=gcc CXX=g++ AR=ar RANLIB=ranlib CPP="gcc -E" LD=ld NM=nm OBJDUMP=objdump

PROTOBUF_ARM_CONFIGURED := $(LCL_PROTOBUF_ARM_BUILD_DIR)/.configured

$(PROTOBUF_ARM_CONFIGURED): $(LCL_PROTOBUF_SRC) $(PROTOC)
	mkdir -p $(LCL_PROTOBUF_ARM_BUILD_DIR)
	cd $(LCL_PROTOBUF_ARM_BUILD_DIR) && \
	CC="$(CROSS_COMPILE)gcc" \
	CXX="$(CROSS_COMPILE)g++" \
	AR="$(CROSS_COMPILE)ar" \
	RANLIB="$(CROSS_COMPILE)ranlib" \
	CFLAGS="$(if $(RDKB_BCALINUX_SYSROOT),--sysroot=$(RDKB_BCALINUX_SYSROOT))$(if $(TOOLCHAIN_SYSROOT), --sysroot=$(TOOLCHAIN_SYSROOT)) -fPIC" \
	CXXFLAGS="$(if $(RDKB_BCALINUX_SYSROOT),--sysroot=$(RDKB_BCALINUX_SYSROOT))$(if $(TOOLCHAIN_SYSROOT), --sysroot=$(TOOLCHAIN_SYSROOT)) -fPIC" \
	LDFLAGS="$(if $(RDKB_BCALINUX_SYSROOT),--sysroot=$(RDKB_BCALINUX_SYSROOT))$(if $(TOOLCHAIN_SYSROOT), --sysroot=$(TOOLCHAIN_SYSROOT))" \
	../$(LCL_PROTOBUF_SRC)/configure \
		--build=x86_64-linux-gnu \
		--host=aarch64-buildroot-linux-gnu \
		--prefix=$(CURDIR)/$(LCL_PROTOBUF_ARM_BUILD_DIR) \
		--with-protoc=$(CURDIR)/$(PROTOC) \
		--enable-shared \
		--disable-static \
		--with-zlib=no
	touch $(PROTOBUF_ARM_CONFIGURED)

$(PROTOBUF_ARM_LIB): $(PROTOBUF_ARM_CONFIGURED)
	$(MAKE) -j$(BRCM_MAX_JOBS) -C $(LCL_PROTOBUF_ARM_BUILD_DIR)/src libprotobuf.la libprotobuf-lite.la
	mkdir -p $(LCL_PROTOBUF_ARM_BUILD_DIR)/lib $(LCL_PROTOBUF_ARM_BUILD_DIR)/include
	cp -f $(LCL_PROTOBUF_ARM_BUILD_DIR)/src/.libs/libprotobuf.so* $(LCL_PROTOBUF_ARM_BUILD_DIR)/lib/
	cp -f $(LCL_PROTOBUF_ARM_BUILD_DIR)/src/.libs/libprotobuf-lite.so* $(LCL_PROTOBUF_ARM_BUILD_DIR)/lib/
	$(MAKE) -C $(LCL_PROTOBUF_ARM_BUILD_DIR)/src install-nobase_includeHEADERS

# ============================================================================
# TFLite patch and CMake configuration
# ============================================================================

$(SRCDIR)/.patched: $(SRCDIR)
	patch -p0 < tflite_so.patch
	patch -p0 < tflite_flatc_no_default_path.patch
	touch $(SRCDIR)/.patched

TFLITE_CMAKE_CONFIGURED := $(LCL_BUILD_DIR)/.cmake_configured

$(TFLITE_CMAKE_CONFIGURED): $(SRCDIR)/.patched $(FLATC) $(PROTOC) $(PROTOBUF_ARM_LIB) $(XNNPACK_DIR)/.patched $(DEPS_EXTRACTED)
	mkdir -p $(LCL_BUILD_DIR)
	cd $(LCL_BUILD_DIR) && \
	   $(CMAKE) \
	    -DCMAKE_SYSTEM_NAME=Linux \
	    -DCMAKE_SYSTEM_PROCESSOR=$(if $(filter $(USER_ARCH),aarch64),aarch64,armv8) \
	    -DCMAKE_C_COMPILER=$(CROSS_COMPILE)gcc \
	    -DCMAKE_CXX_COMPILER=$(CROSS_COMPILE)g++ \
	    $(if $(RDKB_BCALINUX_SYSROOT),-DCMAKE_SYSROOT=$(RDKB_BCALINUX_SYSROOT)) \
	    $(if $(TOOLCHAIN_SYSROOT),-DCMAKE_SYSROOT=$(TOOLCHAIN_SYSROOT)) \
	    -DCMAKE_C_FLAGS="$(TFLOW_C_FLAGS) -L$(CURDIR)/$(LCL_PROTOBUF_ARM_BUILD_DIR)/lib" \
	    -DCMAKE_CXX_FLAGS="$(TFLOW_C_FLAGS) -L$(CURDIR)/$(LCL_PROTOBUF_ARM_BUILD_DIR)/lib" \
	    -DCMAKE_EXE_LINKER_FLAGS="-L$(CURDIR)/$(LCL_PROTOBUF_ARM_BUILD_DIR)/lib -Wl,-rpath-link,$(CURDIR)/$(LCL_PROTOBUF_ARM_BUILD_DIR)/lib" \
	    -DCMAKE_PREFIX_PATH="$(CURDIR)/$(LCL_PROTOBUF_ARM_BUILD_DIR)" \
	    -DProtobuf_INCLUDE_DIR="$(CURDIR)/$(LCL_PROTOBUF_ARM_BUILD_DIR)/include" \
	    -DProtobuf_LIBRARY="$(CURDIR)/$(PROTOBUF_ARM_LIB)" \
	    -DProtobuf_PROTOC_EXECUTABLE="$(CURDIR)/$(PROTOC)" \
	    -DFETCHCONTENT_SOURCE_DIR_PROTOBUF="$(CURDIR)/$(LCL_PROTOBUF_SRC)" \
	    -DFETCHCONTENT_SOURCE_DIR_XNNPACK="$(CURDIR)/$(XNNPACK_DIR)" \
	    '-DFETCHCONTENT_SOURCE_DIR_ABSEIL-CPP=$(CURDIR)/$(ABSEIL_CPP_SRCDIR)' \
	    -DFETCHCONTENT_SOURCE_DIR_EIGEN="$(CURDIR)/$(EIGEN_SRCDIR)" \
	    -DFETCHCONTENT_SOURCE_DIR_FARMHASH="$(CURDIR)/$(FARMHASH_SRCDIR)" \
	    -DFETCHCONTENT_SOURCE_DIR_FFT2D="$(CURDIR)/$(FFT2D_SRCDIR)" \
	    -DFETCHCONTENT_SOURCE_DIR_FLATBUFFERS="$(CURDIR)/$(FLATBUFFERS_SRCDIR)" \
	    -DFETCHCONTENT_SOURCE_DIR_GEMMLOWP="$(CURDIR)/$(GEMMLOWP_SRCDIR)" \
	    -DFETCHCONTENT_SOURCE_DIR_RUY="$(CURDIR)/$(RUY_SRCDIR)" \
	    -DFETCHCONTENT_SOURCE_DIR_ML_DTYPES="$(CURDIR)/$(ML_DTYPES_SRCDIR)" \
	    -DFETCHCONTENT_SOURCE_DIR_CPUINFO="$(CURDIR)/$(CPUINFO_SRCDIR)" \
	    -DCPUINFO_SOURCE_DIR="$(CURDIR)/$(CPUINFO_SRCDIR)" \
	    -DFP16_SOURCE_DIR="$(CURDIR)/$(FP16_SRCDIR)" \
	    -DFXDIV_SOURCE_DIR="$(CURDIR)/$(FXDIV_SRCDIR)" \
	    -DPTHREADPOOL_SOURCE_DIR="$(CURDIR)/$(PTHREADPOOL_SRCDIR)" \
	    -DKLEIDIAI_SOURCE_DIR="$(CURDIR)/$(KLEIDIAI_SRCDIR)" \
	    -DPSIMD_SOURCE_DIR="$(CURDIR)/$(PSIMD_SRCDIR)" \
	    -DFETCHCONTENT_SOURCE_DIR_GOOGLETEST="$(CURDIR)/$(GOOGLETEST_SRCDIR)" \
	    -DGOOGLETEST_SOURCE_DIR="$(CURDIR)/$(GOOGLETEST_SRCDIR)" \
	    -DXNNPACK_BUILD_TESTS=OFF \
	    -DXNNPACK_BUILD_BENCHMARKS=OFF \
	    -DFETCHCONTENT_FULLY_DISCONNECTED=ON \
	    -Dprotobuf_BUILD_TESTS=OFF \
	    -Dprotobuf_BUILD_SHARED_LIBS=OFF \
	    -DTFLITE_ENABLE_INSTALL=OFF \
	    -DTFLITE_ENABLE_EXTERNAL_DELEGATE=ON \
	    -DTFLITE_HOST_TOOLS_DIR=$(CURDIR)/$(LCL_FLATC_BUILD_DIR)/_deps/flatbuffers-build \
	    ../$(SRCDIR)/tensorflow/lite
	@echo "$(SRCDIR) is configured"
	touch $(TFLITE_CMAKE_CONFIGURED)

# ============================================================================
# Build targets
# ============================================================================

$(LIB): $(TFLITE_CMAKE_CONFIGURED)
	PATH=$(CURDIR)/$(LCL_PROTOC_BUILD_DIR)/bin:$$PATH $(CMAKE) --build $(LCL_BUILD_DIR) --target libprotobuf -j8 -- VERBOSE=0 || true
	PATH=$(CURDIR)/$(LCL_PROTOC_BUILD_DIR)/bin:$$PATH $(CMAKE) --build $(LCL_BUILD_DIR) --target profiling_info_proto -j8 -- VERBOSE=0 || true
	PATH=$(CURDIR)/$(LCL_PROTOC_BUILD_DIR)/bin:$$PATH $(CMAKE) --build $(LCL_BUILD_DIR) --target feature_proto -j8 -- VERBOSE=0 || true
	PATH=$(CURDIR)/$(LCL_PROTOC_BUILD_DIR)/bin:$$PATH $(CMAKE) --build $(LCL_BUILD_DIR) --target example_proto -j8 -- VERBOSE=0 || true
	PATH=$(CURDIR)/$(LCL_PROTOC_BUILD_DIR)/bin:$$PATH $(CMAKE) --build $(LCL_BUILD_DIR) --target tensorflow-lite -- VERBOSE=0

$(LABEL_IMAGE): $(LIB)
	PATH=$(CURDIR)/$(LCL_PROTOC_BUILD_DIR)/bin:$$PATH \
	LD_LIBRARY_PATH=$(CURDIR)/$(LCL_PROTOBUF_ARM_BUILD_DIR)/lib:$$LD_LIBRARY_PATH \
	$(CMAKE) --build $(LCL_BUILD_DIR) --target label_image -- VERBOSE=0

$(BENCHMARK_MODEL): $(LIB)
	PATH=$(CURDIR)/$(LCL_PROTOC_BUILD_DIR)/bin:$$PATH \
	LD_LIBRARY_PATH=$(CURDIR)/$(LCL_PROTOBUF_ARM_BUILD_DIR)/lib:$$LD_LIBRARY_PATH \
	$(CMAKE) --build $(LCL_BUILD_DIR) --target benchmark_model -- VERBOSE=0	

# ============================================================================
# Install and clean
# ============================================================================

.PHONY: install clean

install: | $(LIB) $(BENCHMARK_MODEL) $(LABEL_IMAGE)
	mkdir -p $(PUBLIC_LIB_PATH)/tensorflow
	find . -name "*.so" -exec cp -p {} $(PUBLIC_LIB_PATH)/tensorflow \;
	cd $(SRCDIR) ; find tensorflow/lite -name "*.h" -exec cp -p --parents {} $(PUBLIC_INC_PATH) \;
	cd $(SRCDIR) ; find tensorflow/compiler/mlir/lite -name "*.h" -exec cp -p --parents {} $(PUBLIC_INC_PATH) \;
	cd $(SRCDIR) ; find tensorflow/core/platform tensorflow/core/util -name "*.h" -exec cp -p --parents {} $(PUBLIC_INC_PATH) \; 2>/dev/null || true
	cd $(FLATBUFFERS_SRCDIR)/include ; find flatbuffers -name "*.h" -exec cp -p --parents {} $(PUBLIC_INC_PATH) \;
	install -m 755 $(LIB) $(BCM_FSINSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
	install -m 755 $(PROTOBUF_ARM_LIB)* $(BCM_FSINSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
ifneq ($(strip $(BUILD_BCM_BSTORM_TFLITE_EXAMPLES)),)
	install -m 755 $(LCL_BUILD_DIR)/tools/benchmark/benchmark_model $(BCM_FSINSTALL_DIR)/bin
	install -m 755 $(LCL_BUILD_DIR)/examples/label_image/label_image $(BCM_FSINSTALL_DIR)/bin
endif
clean:
	rm -rf $(SRCDIR)
	rm -rf $(LCL_BUILD_DIR)
	rm -rf $(LCL_FLATC_BUILD_DIR)
	rm -rf $(LCL_PROTOC_BUILD_DIR)
	rm -rf $(LCL_PROTOBUF_ARM_BUILD_DIR)
	chmod -R u+w $(LCL_PROTOBUF_SRC) 2>/dev/null || true
	rm -rf $(LCL_PROTOBUF_SRC)
	rm -rf $(DEPS_SRC_DIR)
	rm -rf $(PUBLIC_LIB_PATH)/tensorflow
	rm -rf $(PUBLIC_INC_PATH)/tensorflow
	rm -rf $(PUBLIC_INC_PATH)/flatbuffers
