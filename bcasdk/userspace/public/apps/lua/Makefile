all dynamic install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

PREFIX = $(BCM_FSBUILD_DIR)/public

APP = lua
VER = 5.5.1
APPV=$(APP)-$(VER)

LUA_A_NAME = liblua.a
LUA_LIB_SO = liblua.so
LUA_MAJOR := $(word 1, $(subst ., ,$(VER)))
LUA_LIB_SONAME = $(LUA_LIB_SO).$(LUA_MAJOR)
LUA_LIB_REALNAME = $(LUA_LIB_SO).$(VER)

.PHONY: check_untar conditional_build $(APP)

ifneq ($(strip $(BUILD_LUA)),)
conditional_build: $(APP)
else
conditional_build:
	@echo "skipping $(APP) (not configured)"
endif

check_untar: $(APPV).tar.gz
	if [ ! -d $(APPV) ]; then \
		echo "untarring $(APPV).tar.gz..."; \
		tar -xvf $(APPV).tar.gz; \
	fi

# Stage 1: compile with -fPIC, producing liblua.a (with PIC objects), lua, luac
$(APPV)/src/$(LUA_A_NAME): check_untar
	$(MAKE) -C $(APPV) clean
	$(MAKE) -C $(APPV) linux CC=$(CC) LD=$(LD) AR="$(AR) rcu" RANLIB=$(RANLIB) MYCFLAGS=-fPIC

# Stage 2: link shared library from PIC static archive — no manual object list needed
$(APPV)/src/$(LUA_LIB_REALNAME): $(APPV)/src/$(LUA_A_NAME)
	$(CC) -shared -Wl,-soname,$(LUA_LIB_SONAME) \
		-o $@ \
		-Wl,--whole-archive $< -Wl,--no-whole-archive \
		-lm -ldl

# Staging install: liblua.a + headers + binaries via Lua's own install, then .so + symlinks
$(PREFIX)/lib/$(LUA_LIB_REALNAME): $(APPV)/src/$(LUA_LIB_REALNAME)
	$(MAKE) -C $(APPV) install INSTALL_TOP=$(PREFIX)
	$(INSTALL) -m 755 $< $@
	ln -sf $(LUA_LIB_REALNAME) $(PREFIX)/lib/$(LUA_LIB_SONAME)
	ln -sf $(LUA_LIB_SONAME) $(PREFIX)/lib/$(LUA_LIB_SO)

# Rootfs lib install
$(INSTALL_DIR)/lib/$(LUA_LIB_REALNAME): $(PREFIX)/lib/$(LUA_LIB_REALNAME)
	$(INSTALL) -m 755 $< $@
	ln -sf $(LUA_LIB_REALNAME) $(INSTALL_DIR)/lib/$(LUA_LIB_SONAME)
	ln -sf $(LUA_LIB_SONAME) $(INSTALL_DIR)/lib/$(LUA_LIB_SO)

# Rootfs binary install (staging complete guarantees $(PREFIX)/bin/lua and luac exist)
$(INSTALL_DIR)/bin/lua $(INSTALL_DIR)/bin/luac: $(PREFIX)/lib/$(LUA_LIB_REALNAME)
	$(INSTALL) -m 755 $(PREFIX)/bin/$(@F) $@

$(APP): $(INSTALL_DIR)/lib/$(LUA_LIB_REALNAME) \
        $(INSTALL_DIR)/bin/lua \
        $(INSTALL_DIR)/bin/luac

clean:
	if [ -e $(APPV)/Makefile ]; then \
		$(MAKE) -C $(APPV) clean; \
	fi
	rm -f $(PREFIX)/lib/$(LUA_LIB_SO)*
	rm -f $(INSTALL_DIR)/lib/$(LUA_LIB_SO)*

bcm_dorel_distclean: distclean

distclean:
	rm -rf $(APPV)
	rm -f .patch_complete

shell:
	bash -i
