EXE1 := astro_fw_load
EXE2 := astro_cdr_relock
EXE3 := astro_fw_status

# Set directory paths early for use throughout Makefile
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))

CFLAGS += -Werror -Wfatal-errors

all: $(EXE1) $(EXE2) $(EXE3)

install: all
	mkdir -p $(INSTALL_DIR)/usr/sbin
	install -p -m 755 $(EXE1) $(INSTALL_DIR)/usr/sbin/
	install -p -m 755 $(EXE2) $(INSTALL_DIR)/usr/sbin/
	install -p -m 755 $(EXE3) $(INSTALL_DIR)/usr/sbin/

$(EXE1): astro_fw_load.o
	$(CC) $(BCM_LD_FLAGS) -o $@ $< $(BCM_RPATH_LINK_OPTION) $(CMS_LIB_PATH) $(BCM_LIB_PATH) -lastro

$(EXE2): astro_cdr_relock.o
	$(CC) $(BCM_LD_FLAGS) -o $@ $< $(BCM_RPATH_LINK_OPTION) $(CMS_LIB_PATH) $(BCM_LIB_PATH) -lastro

$(EXE3): astro_fw_status.o
	$(CC) $(BCM_LD_FLAGS) -o $@ $< $(BCM_RPATH_LINK_OPTION) $(CMS_LIB_PATH) $(BCM_LIB_PATH) -lastro

clean:
	rm -f *.o *.d $(EXE1) $(EXE2) $(EXE3)
	rm -f $(INSTALL_DIR)/usr/sbin/$(EXE1)
	rm -f $(INSTALL_DIR)/usr/sbin/$(EXE2)
	rm -f $(INSTALL_DIR)/usr/sbin/$(EXE3)

.PHONY: all install clean

# VPATH for source files
VPATH=$(mdir)

# Generate and use dependencies.
CFLAGS += -MD
-include astro_fw_load.d
-include astro_cdr_relock.d
-include astro_fw_status.d
