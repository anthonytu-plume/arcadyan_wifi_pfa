#
# Makefile for test_nvramodl
#
# Copyright (C) 2026 Broadcom
#

LIB = nvramodl
SRC_DIR := ..
ALLOWED_LIB_DIRS := /lib:/public/lib:/private/lib

all: test_nvramodl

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

include $(SRC_DIR)/nvramodl_owner.mk

ALLOWED_INCLUDE_PATHS := -I$(SRC_DIR)/src \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include \
                         -I$(BUILD_DIR)/userspace/private/libs/staged

test_nvramodl: ../lib$(LIB).so test_nvramodl.c
	$(CC) $(CFLAGS) $(ALLOWED_INCLUDE_PATHS) -I$(SRC_DIR)/src -L$(SRC_DIR) -o test_nvramodl test_nvramodl.c \
       -l$(LIB) -lnvxlate -lbcm_util -lamxc \
       $(BCM_LIB_PATH) $(BCM_RPATH_LINK_OPTION)
	mkdir -p $(BCM_FSINSTALL_DIR)/usr/sbin
	$(INSTALL) test_nvramodl $(BCM_FSINSTALL_DIR)/usr/sbin

../lib$(LIB).so: FORCE
	$(MAKE) -C $(SRC_DIR) -f Bcmbuild.mk

clean:
	rm -f test_nvramodl *.o *.d

FORCE:

.PHONY: all clean FORCE
