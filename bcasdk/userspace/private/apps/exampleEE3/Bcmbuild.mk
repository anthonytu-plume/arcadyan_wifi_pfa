EXE   := exampleEE3

all install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

ARCH :=$(PROFILE_ARCH)

#
# Private apps and libs are allowed to include from private and public.
#
# WARNING: Do not modify this section unless you understand the
# license implications of what you are doing.
#
ALLOWED_INCLUDE_PATHS := -I. -I..\
                         -I$(BUILD_DIR)/userspace/public/include  \
                         -I$(BUILD_DIR)/userspace/public/include/$(OALDIR) \
                         -I$(BUILD_DIR)/userspace/private/include  \
                         -I$(BUILD_DIR)/userspace/private/include/$(OALDIR) \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include

ALLOWED_LIB_DIRS := /lib:/lib/private:/lib/public

CFLAGS += -I$(BCM_FSBUILD_DIR)/public/lib/glib-2.0/include -I$(BCM_FSBUILD_DIR)/public/include/glib-2.0
CFLAGS += -I$(BCM_FSBUILD_DIR)/public/include/gio-unix-2.0

ifeq ($(strip $(DEBUG)),true)
CFLAGS += -DDEBUGSSL
endif

export ARCH CFLAGS BCM_LD_FLAGS BUILD_LIBCURL_WITH_HTTP2

ifneq ($(strip $(BUILD_OPEN_PLATFORM)),)
COND_BUILD_EXAMPLEEE3_PKG := 1
endif


ifeq ($(strip $(COND_BUILD_EXAMPLEEE3_PKG)),1)

conditional_build:

	@echo "building exee..."
	mkdir -p objs
	$(MAKE) -C objs -f ../Makefile all
	$(STRIP) objs/$(EXE)
	
else

conditional_build:
	@echo "Skipping $(EXE) (not configured)"

endif

clean:
	-mkdir -p objs
	-$(MAKE) -C objs -f ../Makefile clean
	rm -rf objs
	rm -f $(USERSPACE_DL_MODULES_BEEP_DIR)/$(BEEP_TAR_GZ_PREFIX)*$(PACKAGE_NAME)*$(BEEP_TAR_GZ_SUFIX) $(USERSPACE_DL_MODULES_BEEP_DIR)/Packages	


CONSUMER_RELEASE_BINARYONLY_PREPARE: binaryonly_prepare

binaryonly_prepare:
	-mkdir -p objs
	-$(MAKE) -C objs -f ../Makefile binaryonly_prepare
	rm -rf objs
	
