#
# LiteRT source package for the BStorm LiteRT (AOT) runtime build.
#
# This package only unpacks the LiteRT source tree and builds the host-side
# FlatBuffers compiler (flatc). The actual LiteRT host/target builds are done
# by packages/ai/bstorm/Makefile.fullsrc, which needs the bstorm core sources
# for the Broadcom vendor plugin.
#

VERSION = 2.3.0
TARBALL = LiteRT-$(VERSION).tar.gz
SRCDIR = LiteRT-$(VERSION)
SRC_STAMP = $(SRCDIR)/.untared

HOST_TOOLS_BUILD := $(CURDIR)/host_tools_build
FLATC_CONFIGURED := $(HOST_TOOLS_BUILD)/.cmake_configured
FLATC_BINARY := $(HOST_TOOLS_BUILD)/flatbuffers-flatc/bin/flatc

CMAKE := CMAKE_BUILD_PARALLEL_LEVEL=$(BRCM_MAX_JOBS) $(if $(shell which cmake3),cmake3,cmake)

# Abseil needs GCC>=10; fall back to clang when the host gcc is older.
HOST_GCC_MAJOR := $(shell cc -dumpversion 2>/dev/null | cut -d. -f1)
ifeq ($(shell test $(or $(HOST_GCC_MAJOR),0) -ge 10 2>/dev/null && echo y),y)
HOST_CC := cc
HOST_CXX := c++
else
HOST_CC := clang
HOST_CXX := clang++
endif

# Host-native builds must not inherit the exported cross toolchain settings.
HOST_ENV := env -u CC -u CXX -u CFLAGS -u CXXFLAGS -u LDFLAGS

all install: $(FLATC_BINARY)
	@echo "====== done building: $(SRCDIR) ======"

# The tarball is the official GitHub release archive (v$(VERSION)); its
# members are under a top-level LiteRT-$(VERSION)/ directory, which is stripped.
$(SRC_STAMP): $(TARBALL)
	rm -rf $(SRCDIR)
	mkdir -p $(SRCDIR)
	tar xzf $(TARBALL) --strip-components=1 -C $(SRCDIR)
	touch $(SRC_STAMP)

$(FLATC_CONFIGURED): $(SRC_STAMP)
	mkdir -p $(HOST_TOOLS_BUILD)
	$(HOST_ENV) $(CMAKE) -DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_C_COMPILER=$(HOST_CC) \
		-DCMAKE_CXX_COMPILER=$(HOST_CXX) \
		-DTFLITE_SOURCE_DIR=$(CURDIR)/$(SRCDIR)/tflite \
		-S $(CURDIR)/$(SRCDIR)/tflite/tools/cmake/native_tools/flatbuffers \
		-B $(HOST_TOOLS_BUILD)
	touch $(FLATC_CONFIGURED)

$(FLATC_BINARY): $(FLATC_CONFIGURED)
	$(HOST_ENV) cmake --build $(HOST_TOOLS_BUILD) --target flatbuffers-flatc

clean:
	rm -rf $(SRCDIR) $(HOST_TOOLS_BUILD)

.PHONY: all install clean
