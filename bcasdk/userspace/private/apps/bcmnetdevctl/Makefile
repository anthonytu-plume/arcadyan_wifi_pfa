#
# Makefile for bcmnetdev Control Utility.
# Program Executable: bcmnetdev, bcmnetdevctl
# Set custom variables in this first section
#
EXE = bcmnetdevctl
OBJS = bcmnetdev_cli.o

PROGRAM_NAME_ALT:=bcmnetdev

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
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

CFLAGS += -Werror -Wfatal-errors

conditional_build: $(EXE) generic_exe_install
	ln -sf $(EXE) $(INSTALL_DIR)/bin/$(PROGRAM_NAME_ALT)

ALLOWED_INCLUDE_PATHS := -I. -I$(KERNEL_LINKS_DIR) -I$(INC_INSTALL_KERNEL_HDR_PATH)/include \
                         -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD) \
                         -I$(BCM_FSBUILD_DIR)/bcmdrivers/include \
                         -I$(BCM_FSBUILD_DIR)/public/include

ALLOWED_LIB_DIRS := /lib:/lib/private:/lib/public

CMS_LIB_PATH += -L$(BCM_FSBUILD_DIR)/public/lib

LIBS = -lgen_util

#
# Implicit rule will make the .c into a .o
# Implicit rule is $(CC) -c $(CPPFLAGS) $(CFLAGS)
# See Section 10.2 of Gnu Make manual
#
$(EXE): $(OBJS)
	$(CC) $(BCM_LD_FLAGS) -o $@ $(OBJS) $(CMS_RPATH_OPTION) $(CMS_LIB_PATH) $(LIBS)

include $(BUILD_DIR)/make.deprules

-include $(OBJS:.o=.d)


