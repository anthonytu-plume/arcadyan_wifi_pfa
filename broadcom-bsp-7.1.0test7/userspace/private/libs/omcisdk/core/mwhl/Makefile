#
# In most cases, you only need to modify this first section.
#
LIB = omcimwhl.a

OBJS = omcimwhl_eth.o omcimwhl_eqpt.o omcimwhl_gen.o omcimwhl_misc.o \
	omcimwhl_ani.o omcimwhl_l2.o omcimwhl_l3.o omcimwhl_voice.o \
	rut_gpon_l3.o rut_gpon_tm.o rut_gpon_cmn.o \
        rut_mcast_admctl.o rut_mcast_host.o \
        rut_gpon_model.o rut_gpon_proc.o rut_gpon_voice.o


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
