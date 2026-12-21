#
# In most cases, you only need to modify this first section.
#
LIB = onudata.a

OBJS = common_ellist.o omci_service_llist.o \
       omci_cfg_lkup.o omci_mib_init.o \
       omci_dm_res.o omci_dm_util.o \
       omci_dm_ani.o omci_dm_uni.o omci_dm_svc.o \
       rut_mib_lkup.o rut_mib_cfg.o \
       rut_mib_flow.o rut_mib_l2svc.o rut_mib_vlan.o \
       rut_mib_misc.o rut_mib_mcast.o rut_mib_tbl.o \
       rut_mib_ethflow.o rut_mib_insight.o

all: $(LIB)

clean: generic_clean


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

OMCISDK_DIR:=$(subst /omcisdk, /omcisdk,$(CURR_DIR))
OMCISDK_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(OMCISDK_DIR)),x $(OMCISDK_DIR)))/omcisdk

include $(OMCISDK_DIR)/make.defs

#
# Private apps and libs are allowed to include header files from the
# private and public directories
#
# WARNING: Do not modify this section unless you understand the
# license implications of what you are doing.
#
ALLOWED_INCLUDE_PATHS := -I. $(INC_USERSPACE_PATH) $(INC_BRCMDRIVER_PATH) \
                        $(INC_OMCISDK_PUBLIC_PATH) $(INC_OMCISDK_PRIVATE_PATH)


#
# Implicit rule will make the .c into a .o
# Implicit rule is $(CC) -c $(CPPFLAGS) $(CFLAGS)
# See Section 10.2 of Gnu Make manual
#


#
# Generic rule makes the library
# see make.common
#

$(LIB): $(OBJS)
	$(AR) -rcs $@ $(OBJS)


#
# Include the rule for making dependency files.
# The '-' in front of the second include suppresses
# error messages when make cannot find the .d files.
# It will just regenerate them.
# See Section 4.14 of Gnu Make.
#

include $(BUILD_DIR)/make.deprules

-include $(OBJS:.o=.d)
