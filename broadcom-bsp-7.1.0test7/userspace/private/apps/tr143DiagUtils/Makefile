EXE_DOWNLOADDIAG=tr143DownloadDiag
EXE_UPLOADDIAG=tr143UploadDiag
EXE_UDPECHO=tr143EchoCfgServer
EXE_UDPECHOCLIENT=tr143EchoCfgClient
EXE_SERVERSELECTION=tr143ServerSelection

SAVED_DOWNLOADDIAG=tr143DownloadDiag_$(PROFILE_ARCH_PREBUILT).shipped
SAVED_UPLOADDIAG=tr143UploadDiag_$(PROFILE_ARCH_PREBUILT).shipped
SAVED_UDPECHO=tr143EchoCfgServer_$(PROFILE_ARCH_PREBUILT).shipped
SAVED_UDPECHOCLIENT=tr143EchoCfgClient_$(PROFILE_ARCH_PREBUILT).shipped
SAVED_SERVERSELECTION=tr143ServerSelection_$(PROFILE_ARCH_PREBUILT).shipped


all: $(EXE_DOWNLOADDIAG) $(EXE_UPLOADDIAG) $(EXE_UDPECHO) $(EXE_UDPECHOCLIENT) $(EXE_SERVERSELECTION)

# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)


ifneq ($(wildcard $(mdir)/Makefile.fullsrc),)

include $(mdir)/Makefile.fullsrc

else

$(EXE_DOWNLOADDIAG): $(SAVED_DOWNLOADDIAG)
	cat $< > $@

$(EXE_UPLOADDIAG): $(SAVED_UPLOADDIAG)
	car $< > $@

$(EXE_UDPECHO): $(SAVED_UDPECHO)
	car $< > $@

$(EXE_UDPECHOCLIENT): $(SAVED_UDPECHOCLIENT)
	car $< > $@

$(EXE_SERVERSELECTION): $(SAVED_SERVERSELECTION)
	car $< > $@

save_binaries:

delete_source:

endif


install_exe: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE_DOWNLOADDIAG)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE_UPLOADDIAG)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE_UDPECHO)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE_UDPECHOCLIENT)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE_SERVERSELECTION)

install_scripts: install_exe

install: install_scripts

clean:
	rm -f $(EXE_DOWNLOADDIAG) $(EXE_UPLOADDIAG) $(EXE_UDPECHO) $(EXE_UDPECHOCLIENT) $(EXE_SERVERSELECTION)
	rm -f *.o *.d

