# In most cases, you only need to modify this first section.
#
LIB = libvlansubif-linux_std.so

all install: generic_public_lib_install

clean: generic_clean
	rm -f $(INSTALL_DIR)/lib/public/$(LIB)



#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
# You do not need to modify this part.
#
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

ifneq ($(strip $(RDK_BUILD)),)
OBJS = vlan_subif-linux_std_vlandev.o
else
OBJS = vlan_subif-linux_std.o
CFLAGS += -DCONFIG_BCM_KF_ENHANCED_TC
endif
OBJS += vlan_subif_netlink.o

ifneq ($(strip $(BRCM_VLAN_ROUTED_WAN_USES_ROOT_DEV_MAC)),)
CFLAGS += -DSUPPORT_BCM_VLAN_ROUTED_WAN_USES_ROOT_DEV_MAC
endif

ifneq ($(strip $(BUILD_NF_TABLES)),)
CFLAGS += -DSUPPORT_NF_TABLES
endif

# WARNING: Do not modify this section unless you understand the
# license implications of what you are doing.
#
ALLOWED_INCLUDE_PATHS := -I.\
                         -I$(BCM_FSBUILD_DIR)/shared/opensource/include/bcm963xx \
                         -I$(BCM_FSBUILD_DIR)/bcmdrivers/include \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/kernel/$(USER_ARCH)/include \
                         -I$(BUILD_DIR)/userspace/public/include  \
                         -I$(BUILD_DIR)/userspace/public/include/$(OALDIR) \
                         -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)

CFLAGS += -Werror -Wfatal-errors

#
# Implicit rule will make the .c into a .o
# Implicit rule is $(CC) -c $(CPPFLAGS) $(CFLAGS)
# See Section 10.2 of Gnu Make manual
#
$(LIB): $(OBJS)
	$(CC) -shared $(BCM_LD_FLAGS) -Wl,--whole-archive,-soname,$(notdir $@) -o $@ $(OBJS) -Wl,--no-whole-archive



#
# Include the rule for making dependency files.
# The '-' in front of the second include suppresses
# error messages when make cannot find the .d files.
# It will just regenerate them.
# See Section 4.14 of Gnu Make.
#

include $(BUILD_DIR)/make.deprules

-include $(OBJS:.o=.d)
