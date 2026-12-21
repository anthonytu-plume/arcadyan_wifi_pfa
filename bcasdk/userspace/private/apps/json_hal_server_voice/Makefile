EXE := json_hal_server_voice

SAVED := $(EXE)_$(PROFILE_ARCH_PREBUILT).shipped

all: $(EXE)


# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)


ifneq ($(wildcard $(mdir)/Makefile.fullsrc),)

include $(mdir)/Makefile.fullsrc

else

$(EXE): $(SAVED)
	cat $< > $@

save_binaries:

delete_source:

endif


install_exe: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE)


install_scripts: install_exe
	mkdir -p $(INSTALL_DIR)/etc/json_hal
	install $(mdir)/scripts/json_hal_server_voice_config.json $(INSTALL_DIR)/etc/json_hal
	install $(mdir)/scripts/telcovoice_hal_schema_v1.json $(INSTALL_DIR)/etc/json_hal
	install $(mdir)/scripts/telcovoice_hal_schema_v2.json $(INSTALL_DIR)/etc/json_hal



# first build the exe, then install the startup scripts
install: install_scripts


clean:
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)
	rm -f $(INSTALL_DIR)/etc/json_hal/json_hal_server_voice_config.json
	rm -f $(INSTALL_DIR)/etc/json_hal/telcovoice_hal_schema_v1.json
	rm -f $(INSTALL_DIR)/etc/json_hal/telcovoice_hal_schema_v2.json

