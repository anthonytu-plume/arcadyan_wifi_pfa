#
# In most cases, you only need to modify this first section.
#
LIB = stun.a
OBJS = stun_packet.o stun_cms.o stun_udp.o

all: $(LIB)

clean: generic_clean

$(LIB): $(OBJS)
	$(AR) -rcs $@ $(OBJS)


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

#
# Private apps and libs are allowed to include from private and public.
#
# WARNING: Do not modify this section unless you understand the
# license implications of what you are doing.
#
ALLOWED_INCLUDE_PATHS := -I. -I.. -I../inc \
                         -I$(BUILD_DIR)/userspace/public/include  \
                         -I$(BUILD_DIR)/userspace/public/include/$(OALDIR) \
                         -I$(BUILD_DIR)/userspace/private/include  \
                         -I$(BUILD_DIR)/userspace/private/include/$(OALDIR) \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include



# Set flags if user wants to link with OpenSSL
ifneq ($(strip $(BUILD_TR69C_SSL)),)
CFLAGS += -DUSE_SSL -DORIGINAL_OPENSSL -I$(BCM_FSBUILD_DIR)/public/include
endif

ifeq ($(strip $(DEBUG)),true)
CFLAGS+=-DDEBUGSSL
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


