#GLOBAL_RELEASE_SCRIPT_NOTOUCH


ifneq ($(wildcard Makefile.fullsrc),)

include Makefile.fullsrc

else

EXE = exampleEE

PACKAGE_NAME = exampleEE
BEEPPKG_INFO = $(PACKAGE_NAME)$(BEEP_PKT_INFO_SUFIX)
BEEP_TAR_GZ = $(BEEP_TAR_GZ_PREFIX)$(PACKAGE_NAME)$(BEEP_TAR_GZ_SUFIX)
EENAME = ExampleEE

all dynamic install: conditional_build
clean: generic_clean
	rm -f $(USERSPACE_DL_MODULES_BEEP_DIR)/$(BEEP_TAR_GZ_PREFIX)*$(EENAME)*$(BEEP_TAR_GZ_SUFIX) $(USERSPACE_DL_MODULES_BEEP_DIR)/Packages

#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
#

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

ifneq ($(strip $(BUILD_MODSW_EXAMPLEEE)),)
conditional_build: $(BEEP_TAR_GZ)

$(EXE):
	cp $(EXE)_$(PROFILE).save $(EXE)

$(BEEP_TAR_GZ): $(EXE) $(BEEPPKG_INFO)
	mkdir -p $(USERSPACE_DL_MODULES_BEEP_DIR)
	$(STRIP) $(EXE)

else
conditional_build:
	@echo "skipping  $(EXE) (not configured)"

endif

endif
