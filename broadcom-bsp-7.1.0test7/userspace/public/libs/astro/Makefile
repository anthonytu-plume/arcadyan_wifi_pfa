# In most cases, you only need to modify this first section.
#
LIB = libastro.so

# Object files - complete set including elfloader
OBJS = addrmapper.o elfloader.o elfparser.o error.o host_msg.o astro_hw_access.o crc32.o

# Public headers to install
HEADERS := astro_redwood_a0_api.h \
           astro_redwood_a0_defines.h \
           astro_redwood_a0_dependencies.h

all install: generic_public_lib_install

clean: generic_clean
	rm -f $(BCM_FSINSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)/$(LIB)
	rm -f $(BCM_FSBUILD_DIR)/public/lib$(BCM_INSTALL_SUFFIX_DIR)/$(LIB)
	rm -f $(addprefix $(BCM_FSBUILD_DIR)/public/include/,$(HEADERS))
	rm -f $(INSTALL_DIR)/etc/astro/astro.fpexe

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
# Public libs are only allowed to include header files from the
# public directory
#
# WARNING: Do not modify this section unless you understand the
# license implications of what you are doing.
#
# Include paths - adapted for api/ directory structure  
# Note: fw headers are included with "fw/" prefix, so parent directory is added
ALLOWED_INCLUDE_PATHS := -I. \
                         -I$(CURR_DIR)/api/include \
                         -I$(CURR_DIR)/api/src \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)

# Compiler flags
CFLAGS += -Werror -Wfatal-errors

# VPATH for source files - api/src for most files, root for astro_hw_access.c
VPATH := $(CURR_DIR)/api/src:$(CURR_DIR)

# Header installation
HEADER_INSTALL_DIR := $(BCM_FSBUILD_DIR)/public/include

header_install:
	mkdir -p $(HEADER_INSTALL_DIR)
	$(INSTALL_HEADERS_WITH_CP) $(addprefix $(CURR_DIR)/api/include/,$(HEADERS)) $(HEADER_INSTALL_DIR)

#
# Implicit rule will make the .c into a .o
# Implicit rule is $(CC) -c $(CPPFLAGS) $(CFLAGS)
# See Section 10.2 of Gnu Make manual
#
$(LIB): $(OBJS) header_install
	$(CC) -shared $(BCM_LD_FLAGS) -Wl,--whole-archive,-soname,$@ -o $@ $(OBJS) -Wl,--no-whole-archive

# Install firmware binary
install_ucode:
	mkdir -p $(INSTALL_DIR)/etc/astro
	install -m 644 $(CURR_DIR)/ucode/astro.fpexe $(INSTALL_DIR)/etc/astro/

# Override generic_public_lib_install to add ucode installation
generic_public_lib_install: $(LIB) install_ucode
	mkdir -p $(BCM_FSINSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
	install -p -m 755 $(LIB) $(BCM_FSINSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)

#
# Include the rule for making dependency files.
# The '-' in front of the second include suppresses
# error messages when make cannot find the .d files.
# It will just regenerate them.
# See Section 4.14 of Gnu Make.
#

include $(BUILD_DIR)/make.deprules

-include $(OBJS:.o=.d)

# Generate and use dependencies
CFLAGS += -MD
