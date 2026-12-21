

#GLOBAL_RELEASE_SCRIPT_NOTOUCH


ifneq ($(wildcard Makefile.fullsrc),)
#
# This is for internal developers and customers with source code
#
EID_FILE := eid_spdsvc.txt


all install: sanity_check conditional_build generic_eid_file_install

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

export ARCH CFLAGS BCM_LD_FLAGS BCM_RPATH_LINK_OPTION BCM_LIB_PATH
export BCM_FSBUILD_DIR BCM_FSINSTALL_DIR
export BUILD_BRCM_CMS BUILD_BRCM_BDK BUILD_BRCM_OPENWRT
export BUILD_RDPACTL BUILD_ARCHERCTL BUILD_SPDSVC
export EID_FILE

include Makefile.fullsrc

binaryonly_dist_clean: clean
	rm -f Makefile.fullsrc
	rm -f *.c *.h
	rm -rf scripts


else
#
# This is for consumers with no source code
#
EXE = speedsvc
dynamic: generic_exe_install

clean:
	rm -f $(EXE)

speedsvc:
	cp $(EXE)_$(PROFILE).save $(EXE)

#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
#

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

endif


