LIB := libnvxlate.so

# Resolve source directory from Makefile path (stable across -C invocations)
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)

SAVED := $(LIB)_$(PROFILE).save

ifneq ($(wildcard $(mdir)/Makefile.fullsrc),)

include $(mdir)/Makefile.fullsrc

else

.PHONY: $(LIB)

install default: dynamic

dynamic: generic_private_lib_install

$(LIB): $(SAVED)
	cat $< > $@

save_binaries:

delete_source:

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
