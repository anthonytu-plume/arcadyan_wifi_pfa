
#
# In most cases, you only need to modify this first section.
#
LIB = libbcm_classify.so

OBJS = bcm_classify_sender.o bcm_classify_receiver.o bcm_classify_common.o

HEADERS := bcm_classify_api.h

all dynamic: conditional_build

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

HEADER_INSTALL_DIR    := $(BCM_FSBUILD_DIR)/public/include

ifneq ($(strip $(BUILD_BCM_CLASSIFY)),)
conditional_build: generic_public_lib_install $(addprefix $(HEADER_INSTALL_DIR)/,$(HEADERS))
else
conditional_build:
	@echo "skipping $(LIB) (not configured)"
endif

CFLAGS += -Werror  -Wfatal-errors

#
# Public libs are only allowed to include header files from the
# public directory
#
# WARNING: Do not modify this section unless you understand the
# license implications of what you are doing.
#
ALLOWED_INCLUDE_PATHS := -I.\
                         -I$(BUILD_DIR)/userspace/public/include  \
                         -I$(BUILD_DIR)/userspace/public/include/$(OALDIR) \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BUILD_DIR)/userspace/public/libs/libnl/libnl/include \
                         -I$(BCM_FSBUILD_DIR)/public/include/libnl3 \
                         -I$(INC_INSTALL_KERNEL_HDR_PATH)/include \
                         $(INC_BCM_CLASSIFY_FLAGS)

#
# Implicit rule will make the .c into a .o
# Implicit rule is $(CC) -c $(CPPFLAGS) $(CFLAGS)
# See Section 10.2 of Gnu Make manual
# 
$(LIB): $(OBJS)
	$(CC) -shared $(BCM_LD_FLAGS) -Wl,--whole-archive,-soname,$(notdir $@) -o $@ $(OBJS) -Wl,--no-whole-archive

$(HEADER_INSTALL_DIR)/%.h: %.h
	install -t $(dir $@) $<

#
# Include the rule for making dependency files.
# The '-' in front of the second include suppresses
# error messages when make cannot find the .d files.
# It will just regenerate them.
# See Section 4.14 of Gnu Make.
#

include $(BUILD_DIR)/make.deprules

-include $(OBJS:.o=.d)
