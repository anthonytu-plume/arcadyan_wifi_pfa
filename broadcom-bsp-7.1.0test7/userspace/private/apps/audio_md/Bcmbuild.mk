EXE    := audio_md

all install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

ARCH                  := $(PROFILE_ARCH)
EXE_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/private/bin
ALLOWED_INCLUDE_PATHS := -I.                                               \
                         -I$(BCM_FSBUILD_DIR)/public/include               \
                         -I$(BCM_FSBUILD_DIR)/private/include              \
                         -I$(BCM_FSBUILD_DIR)/public/lib/glib-2.0/include  \
                         -I$(BCM_FSBUILD_DIR)/public/include/glib-2.0      \
                         -I$(BCM_FSBUILD_DIR)/public/include/gio-unix-2.0  

ALLOWED_LIB_DIRS := /lib:/lib/private:/lib/public
LIB_RPATH = $(BCM_FSINSTALL_DIR)$(subst :,:$(BCM_FSINSTALL_DIR),$(ALLOWED_LIB_DIRS))

ifneq ($(strip $(BUILD_BCM_FFV)),)
CFLAGS += -DBRCM_FFV_BUILD
endif

ifneq ($(strip $(BUILD_PIPEWIRE)),)
CFLAGS += -DBRCM_PIPEWIRE_BUILD
endif

export ARCH CFLAGS BCM_LD_FLAGS CMS_LIB_PATH CMS_LIB_RPATH LIB_RPATH
export BCM_FSINSTALL_DIR EXE_INSTALL_DIR
export BUILD_DBUS BUILD_UBUS
export CMS_COMMON_LIBS 

# Final location of EXE for system image.  Only the BRCM build system needs to
# know about this.
FINAL_EXE_INSTALL_DIR := $(INSTALL_DIR)/bin

ifneq ($(strip $(BUILD_AUDIO_SUPPORT)),)
conditional_build:
	mkdir -p objs
	$(MAKE) -C objs -f ../Makefile install
	mkdir -p $(FINAL_EXE_INSTALL_DIR)
	cp -p $(EXE_INSTALL_DIR)/$(EXE) $(FINAL_EXE_INSTALL_DIR)
else
conditional_build:
	@echo "Skipping $(EXE) (not configured)"
endif

clean:
	rm -f $(FINAL_EXE_INSTALL_DIR)/$(EXE)
	-mkdir -p objs
	-$(MAKE) -C objs -f ../Makefile clean
	rm -rf objs

distclean: clean

bcm_dorel_distclean: distclean
