EXE := spMaster spRobot spSuperRobot

PACKAGE_NAME = spTestSuite
OBJS  = spMaster.o spRobot.o spSuperRobot.o spRobot_ping.o
BEEPPKG_INFO = $(PACKAGE_NAME)$(BEEP_PKT_INFO_SUFIX)
BEEP_TAR_GZ = $(BEEP_TAR_GZ_PREFIX)$(PACKAGE_NAME)$(BEEP_TAR_GZ_SUFIX)
BEEP_MANIFEST_SUFIX=.manifest
BEEPPKG_MANIFEST=*.manifest
EEDIRS = $(sort $(dir $(wildcard */)))

all install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

ARCH :=$(PROFILE_ARCH)

ifeq ($(strip $(BRCM_USER_SSP)),y)
LIBS   += -L$(INSTALL_DIR)/lib $(SSP_LIBS)
CFLAGS += $(SSP_TYP_COMPILER_OPTS)
endif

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

LIBS += -L$(INSTALL_DIR)/lib -lpthread
LIBS += -L$(INSTALL_DIR)/lib/public -lexpat -lffi -ldbus-1 -ljson-c
ifneq ($(findstring uclibc, $(TOOLCHAIN_PREFIX)),)
LIBS += -lintl
endif
LIBS += -lgio-2.0 -lglib-2.0 -lgmodule-2.0 -lgobject-2.0 -lgthread-2.0 -lz -lpcre2-8


export ARCH CFLAGS BCM_LD_FLAGS LIBS CMS_OPTION_RPATH

ifneq ($(strip $(BUILD_MODSW_EE)),)

COND_BUILD_SPTESTSUITE_PKG := 1

endif


ifeq ($(strip $(COND_BUILD_SPTESTSUITE_PKG)),1)

conditional_build:

	@echo "Building spTestSuite..."
	mkdir -p objs
	$(MAKE) -C objs -f ../Makefile all

	cp objs/spMaster .
	cp objs/spRobot .
	cp objs/spSuperRobot .
	
	mkdir -p $(USERSPACE_DL_MODULES_BEEP_DIR)

	#@echo "Existing EE_ directory:  $(EEDIRS))." 
	for d in ${EEDIRS}; do \
		#echo "Working on ee dir $$d ...";\
		if [ -a $$d/$(BEEPPKG_INFO) ]; then \
			if grep -q tarball $$d/$(BEEPPKG_INFO); then \
				echo "pkginfo.txt file: $$d/$(BEEPPKG_INFO)";\
				cp -fav $$d/$(BEEPPKG_MANIFEST) .;\
				$(HOSTTOOLS_DIR)/beep/beepPkgBuilder -f $$d/$(BEEPPKG_INFO);\
				rm -f $(BEEPPKG_MANIFEST);\
			else\
				echo "tarball case";\
				mkdir -p ./pkg/bin;\
				mkdir -p ./pkg/etc/apparmor.d;\
				cp spRobot ./pkg/bin/;\
				cp ./EE_OPS_HOSTEE/disallow-curl ./pkg/etc/apparmor.d/;\
				tar zcf spRobot$(BEEP_TAR_GZ_SUFIX) -C ./pkg .;\
				cp -fav $$d/$(BEEPPKG_MANIFEST) .;\
				$(HOSTTOOLS_DIR)/beep/beepPkgBuilder -f $$d/$(BEEPPKG_INFO);\
				rm -f $(BEEPPKG_MANIFEST);\
			fi;\
		fi;\
	done	

	rm spMaster
	rm spRobot
	rm spSuperRobot
	rm -f spRobot.tar.gz

	mv -f  $(BEEP_TAR_GZ_PREFIX)*$(PACKAGE_NAME)*$(BEEP_TAR_GZ_SUFIX) $(USERSPACE_DL_MODULES_BEEP_DIR)
	
else

conditional_build:
	@echo "Skipping $(EXE) (not configured)"

endif


clean:
	-mkdir -p objs
	-$(MAKE) -C objs -f ../Makefile clean
	rm -rf objs
	rm -rf pkg
	rm -f $(USERSPACE_DL_MODULES_BEEP_DIR)/$(BEEP_TAR_GZ_PREFIX)*$(PACKAGE_NAME)*$(BEEP_TAR_GZ_SUFIX) $(USERSPACE_DL_MODULES_BEEP_DIR)/Packages	


CONSUMER_RELEASE_BINARYONLY_PREPARE: binaryonly_prepare

binaryonly_prepare:
	-mkdir -p objs
	-$(MAKE) -C objs -f ../Makefile binaryonly_prepare
	rm -rf objs
	
