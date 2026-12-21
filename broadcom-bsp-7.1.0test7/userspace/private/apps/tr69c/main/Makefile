# In most cases, you only need to modify this first section.
#
LIB = main.a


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

FULL_SOURCE_OBJS = main.o
BINARY_ONLY_OBJS = acsListener.o informer.o httpDownload.o

FULL_SOURCE_OBJS += mainCms.o eventCms.o
BINARY_ONLY_OBJS += informerCms.o httpDownloadCms.o httpUploadCms.o

OBJS = $(FULL_SOURCE_OBJS) $(BINARY_ONLY_OBJS)

$(LIB): $(OBJS)
	$(AR) -rcs $@ $(OBJS)

HAVESRC= $(wildcard informer.c)

#
# Private apps and libs are allowed to include from private and public.
#
# WARNING: Do not modify this section unless you understand the
# license implications of what you are doing.
#
ALLOWED_INCLUDE_PATHS := -I. -I.. \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include \
                         -I$(BCM_FSBUILD_DIR)/private/include/cms_core



# Set flags if user wants to link with OpenSSL
ifneq ($(strip $(BUILD_TR69C_SSL)),)
CFLAGS += -DUSE_SSL -DORIGINAL_OPENSSL -I$(BCM_FSBUILD_DIR)/public/include
endif

ifeq ($(strip $(DEBUG)),true)
CFLAGS+=-DDEBUGSSL
endif

# add strophe include directory to support XMPP
ifneq ($(strip $(BUILD_XMPP)),)
CFLAGS += -I$(BCM_FSBUILD_DIR)/public/include/strophe
endif

ifeq ($(strip $(BRCM_USER_SSP)),y)
CFLAGS += $(SSP_TYP_COMPILER_OPTS)
endif

ifneq ($(strip $(BUILD_BRCM_BDK)),)
ifneq ($(strip $(BUILD_BRCM_OPENWRT)),)
CFLAGS += -DSUPPORT_SWMOD_BUS_PROXY
endif
endif

ifneq ($(strip $(BUILD_OPEN_PLATFORM)),)
CFLAGS += -DSUPPORT_SWMOD_BUS_PROXY
endif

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
acsListener.o: acsListener.o.$(PROFILE_ARCH_PREBUILT).save
	cat $< >$@

httpDownload.o: httpDownload.o.$(PROFILE_ARCH_PREBUILT).save
	cat $< >$@

httpDownloadCms.o: httpDownloadCms.o.$(PROFILE_ARCH_PREBUILT).save
	cat $< >$@

httpUpload.o: httpUpload.o.$(PROFILE_ARCH_PREBUILT).save
	cat $< >$@
	
httpUploadCms.o: httpUploadCms.o.$(PROFILE_ARCH_PREBUILT).save
	cat $< >$@

informer.o: informer.o.$(PROFILE_ARCH_PREBUILT).save
	cat $< >$@

informerCms.o: informerCms.o.$(PROFILE_ARCH_PREBUILT).save
	cat $< >$@

-include $(FULL_SOURCE_OBJS:.o=.d)

else
-include $(OBJS:.o=.d)
endif


