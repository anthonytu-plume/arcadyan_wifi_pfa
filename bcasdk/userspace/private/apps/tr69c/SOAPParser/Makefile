# In most cases, you only need to modify this first section.
#
LIB = SOAPParser.a
FULL_SOURCE_OBJS = vendorRpc.o xmlVendorRpcTables.o
BINARY_ONLY_OBJS = RPCState.o xmlParserSM.o xmlTables.o dmCommon.o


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

ifneq ($(strip $(BRCM_VOICE_SUPPORT)),)
include $(BUILD_DIR)/make.voice
endif

ifeq ($(strip $(BRCM_USER_SSP)),y)
CFLAGS += $(SSP_TYP_COMPILER_OPTS)
endif

BINARY_ONLY_OBJS += dmCms.o

OBJS = $(FULL_SOURCE_OBJS) $(BINARY_ONLY_OBJS)

$(LIB): $(OBJS)
	$(AR) -rcs $@ $(OBJS)

HAVESRC= $(wildcard RPCState.c)




#
# Private apps and libs are allowed to include from private and public.
#
# WARNING: Do not modify this section unless you understand the
# license implications of what you are doing.
#
ALLOWED_INCLUDE_PATHS := -I. -I.. \
                         -I$(BUILD_DIR)/userspace/public/include  \
                         -I$(BUILD_DIR)/userspace/public/include/$(OALDIR) \
                         -I$(BUILD_DIR)/userspace/private/include  \
                         -I$(BUILD_DIR)/userspace/private/include/$(OALDIR) \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include
#
#tr69c needs to call adsl driver to get DSL loop diagnostics data,
#so we need to include private driver path
#
ALLOWED_INCLUDE_PATHS += -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD)


ifneq ($(strip $(BUILD_TR69_VENDOR_RPC)),)
CFLAGS += -DSUPPORT_TR69C_VENDOR_RPC
endif

# treat all warnings as errors
CUSTOM_CFLAGS += -Werror -Wfatal-errors


#
# Implicit rule will make the .c into a .o
# Implicit rule is $(CC) -c $(CPPFLAGS) $(CFLAGS)
# See Section 10.2 of Gnu Make manual
#


#
# generic rule makes the library oal.a
# see make.common
#


#
# Include the rule for making dependency files.
# The '-' in front of the second include suppresses
# error messages when make cannot find the .d files.
# It will just regenerate them.
# See Section 4.14 of Gnu Make.
#

include $(BUILD_DIR)/make.deprules

ifeq ($(strip $(HAVESRC)),)
RPCState.o: RPCState.o.$(PROFILE_ARCH_PREBUILT).save
	cat $< >$@

xmlParserSM.o: xmlParserSM.o.$(PROFILE_ARCH_PREBUILT).save
	cat $< >$@

xmlTables.o: xmlTables.o.$(PROFILE_ARCH_PREBUILT).save
	cat $< >$@

dmCms.o: dmCms.o.$(PROFILE_ARCH_PREBUILT).save
	cat $< >$@

dmCommon.o: dmCommon.o.$(PROFILE_ARCH_PREBUILT).save
	cat $< >$@

-include $(FULL_SOURCE_OBJS:.o=.d)

else
-include $(OBJS:.o=.d)
endif


