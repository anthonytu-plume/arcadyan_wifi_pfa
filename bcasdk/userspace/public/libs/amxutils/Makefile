LIB = libamxutils
VERSION = 0.1.0

# Source files
OBJS := amx_utils.o

# Compiler flags
CFLAGS += -I. -I$(BCM_FSBUILD_DIR)/public/include -I$(BCM_FSBUILD_DIR)/public/include/prplos
CFLAGS += -Wall -Wextra -Werror \
          -Wformat=2 -Wshadow -Wwrite-strings -Wredundant-decls -fPIC \
          -Wmissing-declarations -Wno-attributes -Wno-format-nonliteral

# Library dependencies
LDLIBS = -L$(LIB_INSTALL_DIR) -L$(INSTALL_DIR)/lib -L$(BCM_FSBUILD_DIR)/public/lib -L$(INSTALL_DIR)/usr/lib
LDLIBS += -lamxc -lamxp -lamxd -lsahtrace

# These are public API headers needed by other apps which want to call this lib.
HEADERS := amx_utils.h

all: $(LIB).so

$(LIB).so: $(OBJS)
	$(CC) -shared $(BCM_LD_FLAGS) -Wl,-soname,$(LIB).so.$(VERSION) -o $(LIB).so.$(VERSION) $(OBJS) $(LDLIBS)
	ln -sf $(LIB).so.$(VERSION) $(LIB).so

# Compatibility target for external builds that expect $(LIB) without .so extension
$(LIB): $(OBJS)
	$(CC) -shared $(BCM_LD_FLAGS) -Wl,--whole-archive,-soname,$(notdir $@) -o $@ $(OBJS) -Wl,--no-whole-archive $(LDLIBS)

install: all
	mkdir -p $(LIB_INSTALL_DIR)
	mkdir -p $(HEADER_INSTALL_DIR)/amxutils
	install -m 755 $(LIB).so.$(VERSION) $(LIB_INSTALL_DIR)/
	ln -sf $(LIB).so.$(VERSION) $(LIB_INSTALL_DIR)/$(LIB).so
	install -m 644 $(HEADERS) $(HEADER_INSTALL_DIR)/amxutils/

clean:
	rm -f $(OBJS) $(LIB).so* $(LIB) *.d
	rm -f $(LIB_INSTALL_DIR)/$(LIB).so*
	rm -f $(HEADER_INSTALL_DIR)/amxutils/$(HEADERS)

# Generate and use dependencies.
CFLAGS += -MD
-include $(OBJS:%.o=%.d)

.PHONY: all install clean
