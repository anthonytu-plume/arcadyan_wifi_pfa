#
# In most cases, you only need to modify this first section.
#
LIB = omcidb.a

# omci_mib_wrapx.c is backend-agnostic (calls only mibWrapper_* APIs).
FULL_SOURCE_OBJS = omci_mib_wrapx.o

# Select DT (data tree) or MDM-lite backend.
#CONFIG_OMCI_MIB_DT := y

ifdef CONFIG_OMCI_MIB_DT
# DT backend
# mdmlite_core.c:       DT backend mibLL_*.
# omci_mib_wrap_dt.c:   mibWrapper_* implementation on top of mibLL_*.
# mdmlite_obj/print/omci: MDM-lite support files still required because
#   mdmlite_core.c's MDM-lite half has internal dependencies on them.
#   Remove this group when the MDM-lite backend is fully deprecated.
FULL_SOURCE_OBJS += omci_mib_wrap_dt.o
FULL_SOURCE_OBJS += mdmlite_obj.o mdmlite_print.o mdmlite_omci.o
BINARY_ONLY_OBJS = mdmlite_core.o
else
# MDM-lite backend
# mdmlite_obj/print/omci: MDM-lite support files.
# omci_mib_wrap.c:  mibWrapper_* implementation on top of mdmlite.
FULL_SOURCE_OBJS += mdmlite_obj.o mdmlite_print.o mdmlite_omci.o \
                    omci_mib_wrap.o
BINARY_ONLY_OBJS = mdmlite_core.o
endif

OBJS = $(FULL_SOURCE_OBJS) $(BINARY_ONLY_OBJS)

all: $(LIB)

clean: generic_clean

HAVESRC := $(wildcard mdmlite_core.c)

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

# -DCONFIG_OMCI_MIB_DT must be appended AFTER make.common/make.defs since
# those files reset CFLAGS with :=.
ifdef CONFIG_OMCI_MIB_DT
CFLAGS += -DCONFIG_OMCI_MIB_DT
endif


#
# Private apps and libs are allowed to include header files from the
# private and public directories
#
# WARNING: Do not modify this section unless you understand the
# license implications of what you are doing.
#
ALLOWED_INCLUDE_PATHS := -I. -I../inc \
                         -I$(BCM_FSBUILD_DIR)/include \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         $(INC_USERSPACE_PATH) $(INC_OMCISDK_PUBLIC_PATH)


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

ifeq ($(strip $(HAVESRC)),)
mdmlite_core.o: mdmlite_core.o.$(PROFILE_ARCH_PREBUILT).save
	cat $< > $@

-include $(FULL_SOURCE_OBJS:.o=.d)

else
-include $(OBJS:.o=.d)
endif
