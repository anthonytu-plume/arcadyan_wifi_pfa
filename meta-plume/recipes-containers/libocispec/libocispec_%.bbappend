# Fix non-deterministic parallel build failure in libocispec.
#
# The four codegen stamp targets all write into the same build/src/
# directory and race to create it under make -j, causing:
#   FileExistsError: [Errno 17] File exists: '.../build/src'

SRC_URI += "file://0001-Makefile.am-serialise-codegen-stamp-targets-to-fix-p.patch"
