VERSION := 1.13.2

#
# ninja is a fancy installer tool used by Matter.
#

ninja:
	tar -xvzf ninja-$(VERSION).tar.gz
	cd ninja-$(VERSION)/ ; CFLAGS+=" -w" ./configure.py --bootstrap
	ln -s ninja-$(VERSION)/ninja ninja

clean:
	rm -rf ninja-$(VERSION)/
	rm -f ninja

