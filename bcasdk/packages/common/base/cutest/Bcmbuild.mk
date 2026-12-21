LIB := libcutest.so

TARFILE    := cutest.tar.bz2
PATCHFILE  := cutest.patch_brcm

all install: conditional_build


ifeq ($(BCM_MODULAR_BUILD),)
  # Old way: infer location of make.common based on pwd.
  CURR_DIR := $(shell pwd)
  BUILD_DIR:=$(subst /packages, /packages,$(CURR_DIR))
  BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
  include $(BUILD_DIR)/make.common
else
  # New Modular Build way: EXT_BUILD_DIR must be set.
  # Also point BUILD_DIR to EXT_BUILD_DIR
  BUILD_DIR := $(EXT_BUILD_DIR)
  include $(EXT_BUILD_DIR)/make.common
endif


ARCH=$(PROFILE_ARCH)
LIB_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/public/lib
HEADER_INSTALL_DIR    := $(BCM_FSBUILD_DIR)/public/include
ALLOWED_INCLUDE_PATHS := -I . \
                         -I $(BCM_FSBUILD_DIR)/include \
                         -I $(BCM_FSBUILD_DIR)/public/include

ALLOWED_LIB_DIRS := /lib:/public/lib

export ARCH CFLAGS BCM_LIB_PATH
export LIB_INSTALL_DIR HEADER_INSTALL_DIR


# Final location of LIB for system image.  Only the BRCM build system needs to
# know about this.
FINAL_LIB_INSTALL_DIR := $(EXT_DEVICEFS_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)


ifneq ($(strip $(BUILD_CUTEST)),)
COND_BUILD_CUTEST := 1
endif

ifneq ($(strip $(COND_BUILD_CUTEST)),)

untar_and_patch:
	@if [ ! -e CuTest.c ]; then \
		echo "Untarring $(TARFILE) and patch..."; \
		tar -jxf $(TARFILE); \
		patch -p1 -s -d. < $(PATCHFILE); \
	fi

conditional_build: untar_and_patch
	mkdir -p objs
	$(MAKE) -C objs -f ../Makefile install
	mkdir -p $(FINAL_LIB_INSTALL_DIR)
	cp -p $(LIB_INSTALL_DIR)/$(LIB) $(FINAL_LIB_INSTALL_DIR)


clean:
	rm -f AllTests.c CuTestTest.c CuTest.h.contrib license.txt make-tests.sh README
	rm -f CuTest.c CuTest.h
	rm -f $(FINAL_LIB_INSTALL_DIR)/$(LIB)
	-mkdir -p objs
	-$(MAKE) -C objs -f ../Makefile clean
	rm -rf objs

else

conditional_build:
	@echo "Skipping $(LIB)"

clean:

endif


# The source code in this directory is released to everyone,
# so binaryonly_prepare is the same as clean
CONSUMER_RELEASE_BINARYONLY_PREPARE: clean


shell:
	bash -i
