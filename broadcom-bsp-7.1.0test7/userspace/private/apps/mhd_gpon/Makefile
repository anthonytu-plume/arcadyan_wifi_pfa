EXE := mhd_gpon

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

install: all web_install
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE)

clean: web_clean
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)

web_install:
	mkdir -p $(INSTALL_DIR)/webs
	cp -f $(mdir)/gpon_main.html $(INSTALL_DIR)/webs
	cp -f $(mdir)/gpon_menu.html $(INSTALL_DIR)/webs
	cp -f $(mdir)/gpon_blank.html $(INSTALL_DIR)/webs
	cp -f $(mdir)/gpon_omciswdl.html $(INSTALL_DIR)/webs
	cp -f $(mdir)/gpon_menuTree.js $(INSTALL_DIR)/webs
	cp -f $(mdir)/gpon_menu.js $(INSTALL_DIR)/webs
	cp -f $(mdir)/gpon_menuTitle.js $(INSTALL_DIR)/webs
	cp -f $(mdir)/gpon_stylemain.css $(INSTALL_DIR)/webs
	cp -f $(mdir)/gpon_colors.css $(INSTALL_DIR)/webs

web_clean:
	rm -f $(INSTALL_DIR)/webs/gpon_main.html
	rm -f $(INSTALL_DIR)/webs/gpon_menu.html
	rm -f $(INSTALL_DIR)/webs/gpon_blank.html
	rm -f $(INSTALL_DIR)/webs/gpon_omciswdl.html
	rm -f $(INSTALL_DIR)/webs/gpon_menuTree.js
	rm -f $(INSTALL_DIR)/webs/gpon_menu.js
	rm -f $(INSTALL_DIR)/webs/gpon_menuTitle.js
	rm -f $(INSTALL_DIR)/webs/gpon_stylemain.css
	rm -f $(INSTALL_DIR)/webs/gpon_colors.css
