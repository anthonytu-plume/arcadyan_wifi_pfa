default: all


# libs
libxdslctl:
	$(MAKE) -C $@ -f Bcmbuild.mk

libxtmctl:
	$(MAKE) -C $@ -f Bcmbuild.mk

libseltctl:
	$(MAKE) -C $@ -f Bcmbuild.mk

# apps
xdslctl: libxdslctl
	$(MAKE) -C $@ -f Bcmbuild.mk

xtmctl: libxtmctl
	$(MAKE) -C $@ -f Bcmbuild.mk

dsldiagd: libxtmctl libxdslctl
	$(MAKE) -C $@ -f Bcmbuild.mk

seltctl: libxdslctl libseltctl
	$(MAKE) -C $@ -f Bcmbuild.mk


# List all apps here, they will ensure libs are built.
all: xdslctl xtmctl dsldiagd seltctl


clean:
	$(MAKE) -C libxdslctl -f Bcmbuild.mk $@
	$(MAKE) -C libxtmctl -f Bcmbuild.mk $@
	$(MAKE) -C libseltctl -f Bcmbuild.mk $@
	$(MAKE) -C xdslctl -f Bcmbuild.mk $@
	$(MAKE) -C xtmctl -f Bcmbuild.mk $@
	$(MAKE) -C dsldiagd -f Bcmbuild.mk $@
	$(MAKE) -C seltctl -f Bcmbuild.mk $@


CONSUMER_RELEASE_BINARYONLY_PREPARE:
	$(MAKE) -C libxdslctl -f Bcmbuild.mk $@
	$(MAKE) -C libxtmctl -f Bcmbuild.mk $@
	$(MAKE) -C libseltctl -f Bcmbuild.mk $@
	$(MAKE) -C xdslctl -f Bcmbuild.mk $@
	$(MAKE) -C xtmctl -f Bcmbuild.mk $@
	$(MAKE) -C dsldiagd -f Bcmbuild.mk $@
	$(MAKE) -C seltctl -f Bcmbuild.mk $@


.PHONY: libxdslctl libxtmctl libseltctl
.PHONY: xdslctl xtmctl dsldiagd seltctl
