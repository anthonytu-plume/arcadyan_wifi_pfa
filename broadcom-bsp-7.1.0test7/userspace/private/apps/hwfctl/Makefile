#
# Makefile for hwf Control Utility.
# Program Executable: hwf, hwfctl
# Set custom variables in this first section
#
EXE = hwfctl
OBJS = hwfctl.o hwfctl_cmds.o

PROGRAM_NAME_ALT:=hwf

all dynamic install: conditional_build

clean: generic_clean
	rm -f $(OBJS)
	rm -f $(INSTALL_DIR)/bin/$(EXE)
	rm -f $(INSTALL_DIR)/bin/$(PROGRAM_NAME_ALT)


#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
#
CURR_DIR :=$(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

ifneq ($(strip $(BRCM_HW_FIREWALL)),)
	BUILD_HWFCTL := y
endif

ifeq ($(strip $(BUILD_HWFCTL)),y)
conditional_build: $(EXE) generic_exe_install
	ln -sf $(EXE) $(INSTALL_DIR)/bin/$(PROGRAM_NAME_ALT)
else
conditional_build:
	@echo "skipping $(EXE) (not configured)"
endif

ALLOWED_INCLUDE_PATHS := -I. -I$(KERNEL_LINKS_DIR) -I$(INC_INSTALL_KERNEL_HDR_PATH)/include \
                         -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD) \
                         -I$(BCM_FSBUILD_DIR)/bcmdrivers/include

ALLOWED_LIB_DIRS := /lib:/lib/private:/lib/public

#
# Implicit rule will make the .c into a .o
# Implicit rule is $(CC) -c $(CPPFLAGS) $(CFLAGS)
# See Section 10.2 of Gnu Make manual
#
$(EXE): $(OBJS)
	$(CC) $(BCM_LD_FLAGS) -o $@ $(OBJS) $(CMS_RPATH_OPTION) $(CMS_LIB_PATH) $(LIBS)

include $(BUILD_DIR)/make.deprules

-include $(OBJS:.o=.d)


