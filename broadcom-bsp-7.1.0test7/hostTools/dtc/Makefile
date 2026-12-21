
DTC = dtc-1.7.2
DTC_BINS = dtc fdtget fdtput fdtdump

all:
	if [ ! -e $(DTC) ]; then \
		tar --skip-old-files -xf $(DTC).tar.gz; \
		patch -d $(DTC) -p1 < 9a1c801.patch; \
	fi
	$(MAKE) -C $(DTC) NO_PYTHON=1 STATIC_BUILD=1 EXTRA_CFLAGS=-Wno-error=sign-compare
	mkdir -p ../local_install
	cp -f $(addprefix $(DTC)/,$(DTC_BINS)) ../local_install/

clean:
	-[ ! -d $(DTC) ] || $(MAKE) -C $(DTC) clean
	rm -rf $(DTC)
	rm -f $(addprefix ../local_install/,$(DTC_BINS))
