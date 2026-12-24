# The makefile.inc has a naive dependency check
# where it iterates over EXECUTABLES it derives
# from a bunch of static keywords, and $(CC), and
# $(AR). However CC can be multi-word and contain
# things like -mcpu=cortex-a53, which breaks the
# tokenization. The makefile ended up checking
# `which -mcpu=cortex-a53` and failing.
#
# Override the EXECUTABLES to skip the tests
# entirely. Bitbake recipe is already taking care
# of the dependency checks.

EXTRA_OEMAKE += "EXECUTABLES="
do_compile() {
  cd ${S}/src
  make EXECUTABLES=
}
