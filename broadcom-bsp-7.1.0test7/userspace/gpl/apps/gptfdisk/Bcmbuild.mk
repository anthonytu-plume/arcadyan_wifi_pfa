
gptfdisk: conditional_build 

# BRCM_SUPPORTS_MULTIARCH_BUILD

APP := gptfdisk-1.0.10
BIN := sgdisk
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

export LINUX_VER_STR TOOLCHAIN_PREFIX

ifneq ($(strip $(BUILD_GPTFDISK)),)
conditional_build: all
else
conditional_build:
ifneq ($(strip $(BCM_COND_HAVE_GPTFDISK)),)
	@echo "$(BIN) will be provided externally (not built by BDK build system)"
else
	@echo "skipping $(BIN) (not configured)"
endif
endif

# For MUSL 1.24
ifeq ($(BRCM_GLIBC),)
CFLAGS = -D_LARGEFILE64_SOURCE
# OpenWRT-style toolchain require STAGING_DIR in its gcc spec.
ifneq ($(findstring openwrt,$(TOOLCHAIN_PREFIX)),)
export STAGING_DIR := $(TOOLCHAIN_TOP)
endif
else
# gptfdisk-1.0.10's diskio-unix.cc aliases off64_t/lseek64/stat64 to the
# plain off_t/lseek/stat on Linux, so their width now depends on
# _FILE_OFFSET_BITS. The CXXFLAGS override below replaces the package
# Makefile's own -D_FILE_OFFSET_BITS=64, so it must be supplied here or
# backup-GPT-header reads overflow on disks >2GB with a 32-bit off_t.
CFLAGS = -D_FILE_OFFSET_BITS=64
endif

all: check_config
	mkdir -p $(INSTALL_DIR)/bin
	$(MAKE) -C $(APP) $(BIN) CXX="$(CXX)" LDFLAGS="-std=gnu++98 -lpthread -lm -L$(BCM_FSBUILD_DIR)/public/lib $(BCM_LD_FLAGS)" CFLAGS="-std=gnu++98 -I$(BCM_FSBUILD_DIR)/public/include" CXXFLAGS="-std=gnu++98 -I$(BCM_FSBUILD_DIR)/public/include $(CFLAGS)"
	cp $(APP)/sgdisk $(INSTALL_DIR)/bin/

check_config: $(APP)/Makefile

$(APP)/Makefile: configure

configure: $(APP).tar.gz 
	(tar xkzf $(APP).tar.gz 2> /dev/null || true)
	if [ -f $(APP).patch ]; then \
		echo "Applying patches to $(APP)" ; \
		patch -p1 -b -N -s -d$(APP) < $(APP).patch ; \
	fi ; \
	echo "gptfdisk is untarred"

clean:
	rm -f $(INSTALL_DIR)/bin/$(BIN)
	rm -rf $(APP)

bcm_dorel_distclean: distclean

distclean: clean

shell:
	bash -i

