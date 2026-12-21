#
# The purpose of this directory is to wait for all the MDM related directories
# to build.  Applications which link against the various MDM libraries should
# just put this directory in their autodetect file.  Using this one directory
# will ensure that all needed MDM libs are built, which is much easier to
# maintain then listing all the individual directories.
# This directory replaces cms_qdm in previous releases (prior to 6.1.1))
#

default: install

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common



all install:
	@echo "===== All MDM related libs are built! ====="


clean:


CONSUMER_RELEASE_BINARYONLY_PREPARE:

