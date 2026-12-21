ifndef CURR_DIR
# Fallback: detect Makefile directory
CURR_DIR := $(dir $(lastword $(MAKEFILE_LIST)))
# Remove trailing slash if present
CURR_DIR := $(patsubst %/,%,$(CURR_DIR))
# If empty, use current directory
ifeq ($(strip $(CURR_DIR)),)
CURR_DIR := .
endif
endif
# Check for Makefile.fullsrc in the source directory
FULLSRC_MAKEFILE := $(wildcard $(CURR_DIR)/Makefile.fullsrc)

ifneq ($(FULLSRC_MAKEFILE),)

include $(FULLSRC_MAKEFILE)

else

LIB := libnvramodl.so

.PHONY: $(LIB)

default: dynamic

dynamic: generic_private_lib_install

$(LIB):
	if [ -a $(LIB)_$(PROFILE).save ]; then cp $(LIB)_$(PROFILE).save $(LIB); fi;

clean:
	rm -f $(LIB)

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
