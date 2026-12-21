#
# In most cases, you only need to modify this first section.
#
LIB = bcmLibIF.a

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

FULL_SOURCE_OBJS = bcmWrapper.o
FULL_SOURCE_OBJS += bcm2Config.o bcmConfig.o bcmWrapperCms.o bcmGWState.o

ifneq ($(strip $(BRCM_VOICE_SUPPORT)),)
include $(BUILD_DIR)/make.voice
endif

ifeq ($(strip $(BRCM_USER_SSP)),y)
CFLAGS += $(SSP_TYP_COMPILER_OPTS)
endif


OBJS = $(FULL_SOURCE_OBJS) $(BINARY_ONLY_OBJS)

$(LIB): $(OBJS)
	$(AR) -rcs $@ $(OBJS)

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

ifneq ($(strip $(BUILD_BRCM_CMS)),)
ALLOWED_INCLUDE_PATHS += -I$(BCM_FSBUILD_DIR)/private/include/cms_core
endif

#
#tr69c needs to call adsl driver to get DSL loop diagnostics data,
#so we need to include private driver path
#
ALLOWED_INCLUDE_PATHS += -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD)

ifneq ($(strip $(BUILD_BRCM_OPENWRT)),)
CFLAGS += -DBUILD_BRCM_OPENWRT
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

-include $(OBJS:.o=.d)


