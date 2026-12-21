# In most cases, you only need to modify this first section.
#
LIB = libspdsvc.so

OBJS = spdsvc_api.o

all install: generic_public_lib_install

clean: generic_clean
	rm -f $(BCM_FSINSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)/$(LIB)
	rm -f $(BCM_FSBUILD_DIR)/public/lib$(BCM_INSTALL_SUFFIX_DIR)/$(LIB)
	rm -f $(BCM_FSBUILD_DIR)/public/include/spdsvc_api.h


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

# WARNING: Do not modify this section unless you understand the
# license implications of what you are doing.
#
ALLOWED_INCLUDE_PATHS := -I.\
                         -I$(BCM_FSBUILD_DIR)/include  \
                         -I$(BCM_FSBUILD_DIR)/public/include  \
                         -I$(BCM_FSBUILD_DIR)/bcmdrivers/include


# treat all warnings as errors
CFLAGS += -Werror -Wfatal-errors

ifeq ($(strip $(BUILD_TR471_MFLOW)),y)
CFLAGS += -DCONFIG_BCM_TR471_MFLOW
endif

HEADER_INSTALL_DIR := $(BCM_FSBUILD_DIR)/public/include
header_install:
	mkdir -p $(HEADER_INSTALL_DIR)
	$(INSTALL_HEADERS_WITH_CP) spdsvc_api.h $(HEADER_INSTALL_DIR)


#
# Implicit rule will make the .c into a .o
# Implicit rule is $(CC) -c $(CPPFLAGS) $(CFLAGS)
# See Section 10.2 of Gnu Make manual
# 
$(LIB): $(OBJS) header_install
	$(CC) -shared $(BCM_LD_FLAGS) -Wl,--whole-archive,-soname,$@ -o $@ $(OBJS) -Wl,--no-whole-archive


# Generate and use dependencies.
CFLAGS += -MD
-include $(OBJS:%.o=%.d)
