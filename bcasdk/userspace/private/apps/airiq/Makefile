#GLOBAL_RELEASE_SCRIPT_NOTOUCH

ifneq ($(wildcard Makefile.fullsrc),)

include Makefile.fullsrc

else

EXE = airiqc airiqd

all dynamic install: conditional_build

#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
#

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

ifneq ($(strip $(BUILD_MODSW_EE)),)

conditional_build: $(EXE) generic_exe_install

clean:
	rm -f $(EXE)

else

conditional_build:
	@echo "skipping  $(EXE) (not configured)"

clean:

endif # BUILD_MODSW_EE

airiqc:
	cp $@_$(PROFILE).save $@
airiqd:
	cp $@_$(PROFILE).save $@

endif # NO_Makefile.fullsrc

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean
	
bcm_dorel_distclean: distclean
