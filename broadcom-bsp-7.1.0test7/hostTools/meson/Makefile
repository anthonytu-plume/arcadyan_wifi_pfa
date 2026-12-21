#
# Meson is a new style autoconfig tool used by systemd, glib and lxc
#

meson:
	tar -xvzf meson-1.12.0.tar.gz --exclude="manual tests" --exclude="test cases"
	patch -d meson-1.12.0 -p1 < patch.rpath-link
	ln -s meson-1.12.0/meson.py meson

clean:
	rm -rf meson-1.12.0/
	rm -f meson

