APP = gpon_sbsctrl
EXE = $(APP)

#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
#
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

ifneq ($(wildcard Makefile.fullsrc),) 

include Makefile.fullsrc

else

dynamic: generic_exe_install

clean:
	rm -f $(EXE)

$(APP):
	cp $@_$(PROFILE).save $@

include $(BUILD_DIR)/make.common
endif

