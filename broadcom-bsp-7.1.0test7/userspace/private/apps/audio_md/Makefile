EXE := audio_md

all: $(EXE)

# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)

ifneq ($(wildcard $(mdir)/Makefile.fullsrc),)
include $(mdir)/Makefile.fullsrc
endif

install_exe: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE)


install_scripts: install_exe
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/init.d
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/rc3.d
	install $(mdir)/scripts/audio_md.sh $(BCM_FSINSTALL_DIR)/etc/init.d
	(cd $(BCM_FSINSTALL_DIR)/etc/rc3.d; rm -f S80audio_md; ln -s ../init.d/audio_md.sh S80audio_md)
	(cd $(BCM_FSINSTALL_DIR)/etc/rc3.d; rm -f K23audio_md; ln -s ../init.d/audio_md.sh K23audio_md)


# first build the exe, then install the startup scripts
install: install_scripts


clean:
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)
	rm -f $(BCM_FSINSTALL_DIR)/etc/init.d/audio_md.sh
	rm -f $(BCM_FSINSTALL_DIR)/etc/rc3.d/S80audio_md
	rm -f $(BCM_FSINSTALL_DIR)/etc/rc3.d/K23audio_md
