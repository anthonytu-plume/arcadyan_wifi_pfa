all: bin/openssl

APP     := openssl
VERSION := 3.5.8

# Avoid warnings for this oss applications.
CFLAGS+=-w

CXXFLAGS = $(CFLAGS)
export CFLAGS CXXFLAGS
unexport CROSS_COMPILE

src/Configure: $(APP)-$(VERSION).tar.gz
	mkdir -p bin obj src
	tar --strip-components=1 -xf $< -C src
# --- Patch mkinstallvars.pl: remove "No value given" / "Unknown variable" warnings ---
	sed -i '/if there are missing values/,+6d' src/util/mkinstallvars.pl

obj/Makefile: src/Configure
	cd obj && ../src/Configure linux-x86_64 no-tests '-Wl,-rpath,$(abspath obj)'


bin/openssl: obj/Makefile
	cd obj && touch -t `date -d "2 minutes ago" +%Y%m%d%H%M.%S` configdata.pm && $(MAKE) && cp -f apps/openssl ../bin/

clean:
	rm -rf bin obj src 



