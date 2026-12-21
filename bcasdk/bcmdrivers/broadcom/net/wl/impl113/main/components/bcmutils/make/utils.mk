#
# Copyright (C) 2026, Broadcom. All Rights Reserved.
#
# Permission to use, copy, modify, and/or distribute this software for any
# purpose with or without fee is hereby granted, provided that the above
# copyright notice and this permission notice appear in all copies.
#
# THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
# WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
# MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
# SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
# WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
# OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
# CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
#
#
# <<Broadcom-WL-IPTag/Dual:>>

################################################################################
# This GNU make include file contains generic configuration and macros
# of potential use to any WCC makefile. Be thoughtful about namespace:
# macros should have a leading dot e.g. ".macro", internal variables
# should have a leading underscore, public vars are WLAN_*, etc.
#
# It should be possible to include this file in any other makefile
# with no effect other than to define the variables and macros it
# provides. In other words this file must not define any new rules or
# targets, modify variables in a well-known namespace like CFLAGS, or
# define new variables outside of its tightly-constrained namespace.
# No change which violates this rule should be accepted.
#
# Be careful defining macros: if the invocation has a line wrap e.g.:
#
# $(call .foobar,AAA BBB, \
#   CCC DDD)
#
# whitespace will be prepended to the parameter, in the above case $2.
# If that's a concern $(strip $2) must be used within the macro body.
#
# Any tabs desired here should use $(tab) rather than a literal tab char.
################################################################################

ifndef _utils_mk_
_utils_mk_ := 1

utils_mk := $(lastword $(MAKEFILE_LIST))
UtMkdir := $(abspath $(dir $(utils_mk)))/

# Default name of the dir at base of checkout containing build products.
# May be overridden at the command line.
WLAN_BLDDIR := build

# Conventional marker file dropped at the base of the checkout.
WLAN_BASE_MARKER := .wlbase

# Path to script for generating version-identification headers.
WLAN_VERSION_SCRIPT := components/tools/bin/make_epivers.py

# Determine host type without needing a shell to invoke uname.
ifneq ($(CYGWIN),)
  WLAN_CYGWIN_HOST := 1
  WLAN_WINDOWS_HOST := 1
else ifneq ($(SYSTEMDRIVE),)
  WLAN_WINDOWS_HOST := 1
else ifneq ($(wildcard /Library),)
  WLAN_MACOS_HOST := 1
else
  WLAN_LINUX_HOST := 1
endif

# Custom variables potentially useful in complex recipes.
# E.g. $(^3) is the third prerequisite, $(^-1) is the last,
# $(^-2) is next to last, and $(^2-) is everything from 2nd through last.
.prereq = $(word $1,$^)
^1 = $(word 1,$^)
^2 = $(word 2,$^)
^3 = $(word 3,$^)
^4 = $(word 4,$^)
^5 = $(word 5,$^)
^6 = $(word 6,$^)
^7 = $(word 7,$^)
^8 = $(word 8,$^)
^9 = $(word 9,$^)
^-1 = $(word 1,$(call .reverse,$^))
^-2 = $(word 2,$(call .reverse,$^))
^-3 = $(word 3,$(call .reverse,$^))
^-4 = $(word 4,$(call .reverse,$^))
^-5 = $(word 5,$(call .reverse,$^))
^-6 = $(word 6,$(call .reverse,$^))
^-7 = $(word 7,$(call .reverse,$^))
^-8 = $(word 8,$(call .reverse,$^))
^-9 = $(word 9,$(call .reverse,$^))
^2- = $(wordlist 2,$(words $^),$^)

# Used in multiple places, defined here. Dev use only.
BINCMP_DFLAGS := -DBINCMP

# Name of the directory holding mogrified sources per customer.
WLAN_MOGSRC := SOURCE

# The standard way of defining $(space) and $(comma) variables.
# Also a few other occasionally helpful variables.
empty   :=
space   := $(empty) $(empty)
tab     := $(empty)	$(empty)
at      := @
colon   := :
comma   := ,
dollar  := $$
equals  := =
hash    := \#
lp      := (
rp      := )
dq      := "
sq      := '

# This variable evaluates to a single \n.
define newline :=
$(empty)
$(empty)
endef

# Potentially useful for makefiles needing to work on Windows (\) and Unix (/).
/ := /

# Derive the pid of the make process itself. Useful for uniqifying filenames.
# Invoke this just once and store the result in a := variable.
define .getpid
$(shell echo $$PPID)
endef

# Return the passed-in value. Useful only as a building block in other macros.
# Usage $(call .echo,text)
define .echo
$(strip $1 $2 $3 $4 $5 $6 $7 $8 $9)
endef

# Split a string $1 into words by the separator $2 (default: comma).
#
# Usage: $(call .split,xx-yy-zz,-)
#   $1: text to be split by $2
#   $2: separator (default=,)
#
.split = $(subst $(or $(strip $2),$(comma)),$(space),$(strip $1))

# Join the words in $1 into a string by the separator $2 which may be null.
# Potentially useful for line continuations:
# LONGPATH := $(call .paste,long_substring \
#   rest_of_long_substring,/)
#
# Usage: $(call .paste,word ...,-)
#   $1: text potentially containing whitespace
#   $2: optional separator [default: null]
#
.paste = $(subst $(space),$2,$(strip $1))

# Replace whitespace (including newlines) with underscores.
# Used primarily for comparing file contents inline.
#
# Usage: $(call .flatten,<text>)
#   $1: text potentially containing whitespace
#
.flatten = $(subst $(space),_,$(subst $(tab),$(space),$(subst \
  $(newline),$(space),$(strip $1))))

# Uniqify a list without sorting it.
# The $(sort ...) function will make a list unique as a side effect.
# This macro will uniqify without sorting for use cases where order
# must be preserved.
#
# Usage: $(call .uniq,<list>)
#   $1: list to be uniqified
#
define .uniq
$(strip $(if $1,$(firstword $1) $(call $0,$(filter-out $(firstword $1),$1))))
endef

# Remove words containing the $2 substring from the $1 list.
# Analogous to $(filter ...) but does not require a % pattern match;
# if the substring is present anywhere in the word it's filtered out.
#
# Usage: $(call .filter_out_substr,$(list))
#   $1: substring to look for
#   $2: list to be filtered
#
define .filter_out_substr
$(strip $(foreach x,$2,$(if $(filter $x,$(subst $1,,$x)),$x)))
endef

# Break a file path into a sorted list of its component subdirectories.
#
# Usage: $(call .subdirs,path)
#   $1: path to a file
# E.g. $(call .subdirs,A/B/C/D/file.c) returns "A A/B A/B/C A/B/C/D".
#
define .subdirs
$(strip \
  $(sort $(foreach p,$1,$(filter-out .,$(if $(filter .,$p),,$(call \
    $0,$(patsubst %/,%,$(dir $p))) $(patsubst %/,%,$(dir $p)))))))
endef

# Insert a string between the dir and file parts of each path.
#
# Usage: $(call .insert,<paths>,<string>)
# E.g. $(call .insert,basedir/aaa basedir/bbb,blah/) returns
# "basedir/blah/aaa basedir/blah/bbb".
#
.insert = $(patsubst ./%,%,$(foreach p,$1,$(dir $p)$2$(notdir $p)))

# Reverse the order of a list.
# WARNING: this recursive macro has been seen to cause a *lot* of
# slow realloc-ing when reversing very long lists. Dozens: fine.
# Hundreds: probably ok. Thousands: nyet.
#
# Usage: $(call .reverse,A B C D)
# returns "D C B A"
#   $1: list to be reversed
#
.reverse = $(strip $(if $(wordlist 2,2,$1),$(call $0,$(wordlist \
  2,$(words $1),$1)) $(firstword $1),$1))

# Macros to die or warn with a standard-format error message.
.die = $(error $(strip Error: $1))
.warn = $(if $(filter 0,$V),,$(warning $(strip Warning: $1)))
# Head off potential name confusion.
.warning = $(call .die, use .warn() for warnings)

################################################################################
# Macros for makefile debugging, e.g. $(call .show,VAR1 VAR2 VAR3)
################################################################################
# A conventional marker for easy grepping.
# Track [recursion-depth/#-of-restarts] for use in debugging messages.
_dbgmark := [$(MAKELEVEL)/$(or $(MAKE_RESTARTS),0)] =-=
# Print a custom message to stderr with the standard marker.
.dump = $(warning $(_dbgmark) $1)
# Print values of each provided variable to stdout, with marker.
# The flavor and origin of each variable is shown within [].
.show_i = $(foreach v,$1,$(info \
  $(_dbgmark) $v="$($v)" [$(flavor $v)/$(origin $v)]))
# As above but print to stderr giving file and line. If $1 is empty,
# give only file and line.
.show = $(if $1,$(foreach v,$1,$(warning \
  $(_dbgmark) $v="$($v)" [$(flavor $v)/$(origin $v)])),$(warning \
  $(_dbgmark) REACHED THIS LINE))
# As above but abort afterward.
.show_e = $(if $1,$(call .show,$1)$(error EXIT),$(error \
  $(_dbgmark) REACHED THIS LINE))

# Usage: $(call .showvars,[in-pattern],[out-pattern])
# $1 and $2 may be lists and/or %-patterns.
# Show every assigned variable matching $1 (default: %)
# with its value and type, excluding those starting with
# "." which indicates builtins (upper case) or locally
# defined macros (lower case). The optional $2 strips
# out specific matching names.
#
.showvars = $(foreach v,$(sort $(filter \
  $(or $1,%),$(filter-out .% $2,$(.VARIABLES)))),$(call .show,$v))

# Convenience wrapper over the two-stage method for deriving a
# clean (no trailing slash) dirname, even though we generally
# prefer to keep the trailing slash.
#
# Usage: $(call .dirname,<path>)
#   $1: directory path
#
.dirname = $(patsubst %/,%,$(dir $(patsubst %/,%,$1)))

# Chop off all trailing / from each argument.
#
# Usage: $(call .chopd,dir ...)
#   $1: list of dirs which should have a trailing / removed
#
.chopd = $(strip $(if $(filter $1,$(patsubst \
  %/,%,$1)),$1,$(call $0,$(patsubst %/,%,$1))))

# Standardize each arg dir to have a single / at the end.
# Suppress multiple successive / in path except leading // (UNC path)
# under Windows (where $(OS) is set).
#
# Usage: $(call .stdd,dir ...)
#   $1: list of dirs which should have a trailing /
#
.stdd = $(strip $(foreach p,$1,$(if $(and \
  $(OS),$(filter //%,$p)),/)$(subst \
  //,/,$(subst //,/,$(if $p,$(addsuffix /,$(call .chopd,$p)))))))

# Make the specified directory paths absolute, which has the side effect
# of normalizing them to remove double slashes, trailing slashes, and
# runs of "..", then append a single trailing / to each.
#
# Usage: $(call .absd,dir)
#   $1: list of dirs to be made absolute and normalized
#
.absd = $(strip $(foreach p,$1,$(addsuffix /,$(abspath $p))))

# Expand the $2 text as many times as requested by $1.
#
# Usage: list := $(call .for,10,text ...)
#   $1: number of expansions requested
#   $2: text to expand $1 times
#
.for = $(if $1,$(foreach i,$(wordlist $(or $3,1),$1,1 2 3 4 5 6 7 8 9),$2))

################################################################################
# Custom make verbosity support.
################################################################################

# The settings below support (but do not require) a verbosity scheme in which
# recipes are made silent by default using .SILENT and V=<level> is used
# to crank up verbosity per target/recipe by selectively enabling the
# shell's -x mode. It also supports V=-1 which is regular, naive make
# verbosity (no .SILENT, no @ prefixes, no -x mode).
# The $Q variable is provided because some makefiles may choose to use
# .SILENT while others may want line by line verbosity suppression via
# "@" (.SILENT propagates to recursive makes prior to 4.3, "@" does not).
# Both may be used.

# List of supported verbosity levels (VLs):
_sh_vblevels := 1 2 3 4 5 6 7 8 9
Q := $(if $(filter-out -1 9,$V),@)
ifeq ($V,-1)
  .vb =
else # V
  # This is the main verbosity control macro. If $V < $1 it evaluates to null.
  # If $V >= $1 and no $2 is passed it returns 1; if $2 is provided it's a
  # message to be printed with either $(info $2) or $(warning $2) depending
  # on the presence of $3.
  #
  # Usage: $(call .vb,3[,message[,linenumbers]])
  #   $1: target verbosity level
  #   $2: optional message to be printed on verbosity match
  #   $3: convert $2 message to warning if set
  #
  .vb = $(strip $(if $(filter $1,$(wordlist 1,$(or \
    $V,1),$(_sh_vblevels))),$(if $2,$(if $3,$(warning $2),$(info $2)),1)))
  $(if $V,$(if $(filter $V,0 $(_sh_vblevels)),,$(call \
    .die,unknown verbosity level V=$V)))
endif # V

# This "verbose-target" macro limits shell verbosity per target
# according to $V on the assumption that make verbosity is turned
# off with .SILENT. A value of N means that the named rule becomes
# verbose when $V >= N.
#
# Usage: $(call .vbt,<target>,5)
#   $1: GNU make target or pattern
#   $2: $V level at which <target> becomes verbose (default=4)
#
.vbt = $(eval $1: xflag := $(if $(call .vb,$(or $2,4)),-x))

# This "verbose-begin" macro prints "$1" iff summary verbosity is requested.
# With MAKE_DEBUG=1 <path>:<line> data is prepended.
#
# Usage: $(call .vbb,Generating $@)
#   $1: message to print (default="Making $(@F)")
#   $2: override default vb level for this message
#
.vbb = $(if $(filter $(or $2,1 2 3 9 -1),$(or \
  $V,1)),$(eval $$($(if $(MAKE_DEBUG),warning,info) $$(or \
    $1,Making $$(@F))$(if $(filter $(or $2,2 3 9 -1),$(or \
      $V,1)),$(space)DUE TO $$(or $$?,.PHONY)))))

# Expand to as many <vbflag> options as the value of ($V - $2) iff $V >= $2.
# Usage: $(call .vbflag,<vbflag>,<floor>)
#   $1: flag to be passed N times when $V >= $2
#   $2: level to trigger this verbosity (default: 2)
#
.vbflag = $(call .for,$(subst -1,10,$(or $V,1)),$1,$(or $2,2))

# For explicit optional shell verbosity eg "$(call .shell-e,$(shell-x) cmd...)".
shell-x = $(if $(call .vb,4),set -x;)

# Translate our V=[0-9] verbosity model to the Linux kernel's
# recursive make system which understands only V= and V=1.
#
# Usage: $(call .vx2lx,$V[,suppress])
#   $1: should be literally $V or $(V)
#   $2: do not generate anything for V=0 and V=1 if set.
#
define .vx2lx
  $(strip $(if $(filter 0 1,$1),$(if $2,,-s V=),$(if \
    $(filter 9,$1),V=1 .SHELLFLAGS="-x $(.SHELLFLAGS)",$(if $1,V=1))))
endef # .vx2lx

define vb_usage
Verbosity is configured by passing V=n. Levels other than -1 are incremental.
  V=0:   Minimal output
  V=1:   Summary info only e.g. "Compiling ..." messages. (DEFAULT)
  V=2:   Add "DUE TO" explanation of rebuild reasons ($$?)
  V=3:   Add extra artificial messages: PATH=, FEATURES=, etc
  V=4:   Add full command lines for all recipes
  V=5:   Additional rule debugging data such as showing timestamps
  V=6:   Add makefile-debugging data such as $$(eval ...) commands
  V=7:   Reserved for future use
  V=8:   Reserved for future use
  V=9:   All available verbosity (includes -1 output)
  V=-1:  Standard GNU make verbosity plus summary info
endef # vb_usage

################################################################################

# Return 1 iff $(FOOBAR) == 1 after stripping potential whitespace,
# the null string otherwise.
# Pass the *name* of the variable, e.g. FOOBAR not $(FOOBAR).
# Preferred to "ifeq ($(var),1)" because it can be a one-liner and
# because the $(strip ...) handles trailing whitespace from comments.
# Usage: $(call .true,FOOBAR)
#
.true = $(if $(filter "1","$(strip $($(strip $1)))"),1)

# Older, deprecated compatibility alias:
.is1 = $(.true)

# Return 1 iff the value of *every* named variable == 1 after stripping
# potential whitespace, the null string otherwise.
# Pass the *name* of the variable, e.g. FOOBAR not $(FOOBAR).
#
# Usage: $(call .all,FOOBAR ...)
#
.all = $(if $(findstring -$(call .for,$(words $1),"1")-,-$(strip \
  $(foreach v,$1,"$(strip $($v))"))-),1)

# Return 1 iff the value of *any* named variable == 1 after stripping
# potential whitespace, the null string otherwise.
# Pass the *name* of the variable, e.g. FOOBAR not $(FOOBAR).
#
# Usage: $(call .any,FOOBAR ...)
#
.any = $(if $(findstring -1-,$(strip $(foreach v,$1,-$(strip $($v))-))),1)

# Behave like $(shell ...) but abort make if the shell exits nonzero.
# Defaults to "pipefail" mode; use explicit "set +o pipefail;" to override.
#
# Usage: $(call .shell-e,<command>)
#   $1: command text passed to shell
#
.shell-e = $(shell $(shell-x)set -o pipefail;$1)$(if $(filter \
  $(or $(.SHELLSTATUS),0),0),,$(error Error: [$(.SHELLSTATUS)] "$1"))

# In particularly tricky shell-quoting situations it may be helpful
# to url-encode arguments and have the target script decode them.
# Usage: $(call .urlencode,<text>)
#   $1: text to be url-encoded
#
.urlencode = $(strip $(call .shell-e,python3 -c \
  'import urllib.parse; \
  print(urllib.parse.quote_plus("$(subst $(sq),\047,$1)"))'))

# Usage: $(call .urldecode,<text>)
#   $1: text to be url-decoded
#
.urldecode = $(strip $(call .shell-e,python3 -c \
  'import urllib.parse; \
  print(urllib.parse.unquote_plus("$1"))'))

# Call $(eval $1) and do so verbosely if $V >= $2.
# Usage: $(call .evalx,<text>[,vblevel])
#   $1: text passed to the $(eval ...) function
#   $2: verbosity level at which $1 is echoed (default=6)
#       Any non-numeric value forces verbosity on
#   $3: optional string to bracket the optional verbosity
#   $4: optional list of make variables to show current value of
#
define .evalx
  $(if $(strip $1), \
    $(if $(or $(filter-out 0 1 2 3 4 5 6 7 8 9,$2),$(call .vb,$(or $2,6))), \
      $(and $3,$(info $3)) \
      $(warning $(_dbgmark) $$(eval $1)) \
      $(and $3,$(info $3)) \
      $(if $4,$(call .show,$4)) \
    ) \
  ) \
  $(eval $1)
endef

# Die if any of the specified variables are null.
# A variable may properly be null until the nth recursive pass,
# in which case $3 can be used to skip earlier passes.
#
# Usage: $(call .assert,var1 var2 ...)
#   $1: list of variable names to check
#   $2: optional message to die with
#   $3: list of $(MAKELEVEL) values to skip
#
.assert = $(if $(if $3,$(filter-out $3,$(or $(MAKELEVEL),0)),1),$(foreach \
  v,$1,$(if $($v),,$(call .die,$(or $(strip $2),$$($v) is null)))))

# Die if any of the specified paths does not exist.
#
# Usage: $(call .assert_exists,var1 var2 ...)
#   $1: list of paths to check
#   $2: optional message to die with
#
.assert_exists = $(foreach p,$1,$(if $$(wildcard $p),,$(call \
  .die,$(or $2,$(abspath $($p)): no such file or directory))))

# Perform a standard GNU make assignment with optional verbosity.
# Usage: $(call .assign,<name>,<value>,[<verbosity-var>],[<assignment-type>])
# Or:    $(call .assign,<assignment>,,[<verbosity-var>])
# When used as "$(call .assign,FOO,bar)" it will assign FOO:=bar.
# When used as "$(call .assign,FOO:=bar)" it will do the same thing.
# In either form, if $3 is provided it's the name of a variable which
# may enable verbosity. In the first form an assignment type other
# than ":=" may be provided as $4. The second form supports only ":="
# and disallows $4.
# A comment may be supplied as $5; it will be added to the verbosity.
#
# The macro is complex but its usage is simple; $(call .assign,foo,bar)
# is basically the same as "foo := bar". The value-added by this macro
# is the potential for debug verbosity.
#
# A brief explanation of how it works: the variable $_ is used to
# represent the passed-in variable name. It follows that $($_) will
# evaluate to its value. The variable name "__$_" holds the *previous*
# value of $_ (if any) in order to provide a warning if it changes.
# That value will be $(__$_).
define .assign
$(eval
  $(if $2,
    _=$1
    __$1 := $($1)
    $1$(or $4,:=)$2
  ,
    $(if $4,$(error Error: $0: use of $$4 without $$2))
    _=$$(firstword $$(subst :=,$$(space),$1))
    __$_ := $($_)
    $1
  )
)
$(if $(MAKE_RESTARTS),$(if $($3),$(if $(filter $(__$_),$($_)),,
$(if $($_),$(warning $(_dbgmark) $0 $_$(or $4,:=)$($_)$(if $5,$(space)($5))))
  $(if $(__$_),$(warning
  Warning: $_ $0ed from "$(__$_)" to "$($_)"$(if $5,$(space)($5)))))
))
endef # .assign

# Die or warn if the specified variable contains an unsorted list.
# Note that $1 is a variable *name*; expansion is handled internally.
#
# Usage: $(call .require_sorted,var-name,[warn],[verbose])
#   $1: *name* of variable to test
#   $2: if non-null, unsorted becomes just a warning
#   $3: print the incorrectly-sorted data if non-null
#
define .require_sorted
  $(if $(filter -$(subst \
    $(space),-,$(strip $($1)))-,-$(subst \
    $(space),-,$(strip $(sort $($1))))-),,$(call $(if
      $2,.warn,.die),$$($1) not uniquely sorted$(if $3, ($($1)))))
endef

# Compare two dotted numeric strings (e.g 2.3.16.1) for str1 >= str2.
# Return "yes" or $3 if the condition is true, else the null string.
# Supported sub-version separators are [._-].
# Alphabetic characters such as 1.3.4a are ignored.
# Up to 7 numeric levels are supported, e.g. 23.1.16.3.106_88.3x.
#
# Usage: $(call .version_ge,str1,str2)
#   $1: version string 1
#   $2: version string 2
#   $3: optional string to return if $1 >= $2 [yes]
#
.version_ge = $(shell bash -c 'echo -e "$(subst _,.,$(subst -,.,$1\n$2))" | \
  tr -d '[:alpha:]' | \
  sort -cnu -t. -k1,1 -k2,2 -k3,3 -k4,4 -k5,5 -k6,6 -k7,7 2>/dev/null || \
  echo $(or $3,yes)')

# Return an absolute path (using cygpath on Cygwin).
# Usage: $(call .abspath,<path>)
#   $1: path to be made absolute
#
define .abspath
$(if $(WLAN_CYGWIN_HOST),$(call .shell-e,$(strip \
  cygpath -a $2 $1)),$(abspath $1))
endef

# Run the realpath(1) program on a list of file paths in $1,
# optionally making the result relative to a path given as $2.
#   Xargs is used to avoid command line length limits. Actually,
# in a vanilla makefile the $(shell ...) function employs the
# same fast-path algorithm as recipes so this function wouldn't
# really invoke a shell despite the use of $(shell ...).
# However, if $(SHELL) or $(.SHELLFLAGS) are modified, which
# is often done, it would defeat fast-path and run the shell.
# Therefore it's safest to rely on xargs.
#   However, due to using xargs it may not always completely
# uniqify the input list. The output can be wrapped in $(sort ...)
# or $(call .uniq,...), depending on whether order matters,
# to ensure uniqueness.
#   This may not work on MacOS without a custom install since
# it expects GNU realpath.
#
# Usage: $(call .realpath,paths...[,directory][,options])
#   $1: list of file paths to operate on
#   $2: make paths relative to this directory
#   $3: optional custom flags to realpath(1)
#
define .realpath
$(strip \
  $(if $(filter 3.% 4.0 4.1% 4.2,$(MAKE_VERSION)), \
    $(foreach w,$1,$(shell realpath $(if $2,--relative-to="$2") $3 $w)) \
  , \
    $(eval _tmpf := $0.$(LOGNAME).$(call .getpid)) \
    $(file >$(_tmpf),$1) \
    $(call .shell-e,<$(_tmpf) xargs realpath $(if $2,--relative-to="$2") $3) \
    $(shell rm -f $(_tmpf))) \
  )
endef

# Evaluate a standard arithmetic expression in POSIX shell syntax.
# This is just a convenience wrapper over shell "$(( <expression> ))"
# so it uses the same syntax and precedence rules.
# Usage: $(call .arith,<expression>)
.arith = $(call .shell-e,$(strip echo $$(( $1 )) ))

# A frequently-used make construct for word-aligning a value.
# Usage: $(call .align,<value>)
.align = $(call .shell-e,$(strip echo $$(( (($1) + 3) & ~3 )) ))

# Search recursively up from the dir named by $1 until a parent dir
# containing one of the files named in $2 is found and return that
# path relative to $1.
# Finding /etc/passwd means the search has reached the root and failed.
#
# Usage: $(call .find_up,<start-dir>,<files>...)
#   $1: directory to start search from
#   $2: list of pathnames, any of which will end the search if found
#   $3: suppress warning for failed search if set
#
define ..find_up
$(if $(wildcard $(addprefix $(or $1,.)/,$2)),$1,$(if $(wildcard \
  $(or $1,.)/etc/passwd),$(if $3,,$(call \
  .warn,$2: not found in $0 search)),$(call $0,$(or $1,.)/..,$2,$3)))
endef
.find_up = $(strip $(call .stdd,$(if $1,$(call \
  .$0,$1,$2,$3),$(patsubst ./%,%,$(call .$0,$1,$2,$3)))))

# Use .find_up to derive the top aka base of the workspace while adapting
# to different layouts. This is the priority:
#
# 1. Where an "aux" dir is found (nic special case).
# 2. Where $(WLAN_BASE_MARKER) is found.
# 3. Where main/components/router exists (router-specific).
# 4. Where components/bcmutils exists (standard).
# 5. If all else fails look for a 'deps' dir.
#
# Internal builds should never get past #2 but customer source packages
# may not have the marker file.
#
# Usage: $(call .find_topdir,<start-dir>)
#   $1: directory to begin search from
#
define .find_topdir
$(call .stdd,$(call .relpath,$(or \
  $(call .find_up,$1,aux,1), \
  $(call .find_up,$1,$(WLAN_BASE_MARKER),1), \
  $(call .find_up,$1,main/components/router,1), \
  $(call .find_up,$1,components/bcmutils,1), \
  $(call .find_up,$1,deps))))
endef

# Generate rules for creating directories in a thread-safe manner
#
# This function generates Make rules to create directories hierarchically,
# ensuring parent directories are created before their children. It handles
# concurrent builds safely and caches processed directories to avoid
# redundant rule generation.
#
# Note that despite the fact that this design creates directories one
# by one in a threadsafe way it still uses mkdir -p. This is to account
# for the possibility of multiple make processes being run in parallel
# in the same checkout for different architectures, in which case they
# would not share a DAG and could still collide in creating a base dir.
# GNU mkdir has a builtin retry feature for such collisions but other
# mkdir programs may not.
#
# Arguments:
#   $1: target_dirs     - List of directories to potentially create
#   $2: excluded_dirs   - List of directories to exclude (for custom handling)
#   $3: error_handling  - Optional error handling suffix (e.g., " ||:"
#                         for ignoring errors)
#
# Usage Example:
#   $(call .generate_mkdir_rules,obj/arch1 obj/arch2,obj/special)
#
# Implementation Notes:
# - Uses order-only dependencies (|) to ensure correct directory creation order
# - Handles both dir and dir/ forms for compatibility
# - Caches processed directories to prevent redundant rule generation
# - Uses mkdir -p for handling parallel builds across different Make processes
#
# Directory dependencies are generated both with and without a trailing
# slash for convenience, because make does lexical matching and thus
# doesn't recognize "dir" and "dir/" as the same path.
#
# Since this macro may be used in multiple places there's a risk of
# generating redundant rules to create common parent directories, and
# unfortunately make gives spurious warnings in that case. Therefore
# the variable $(mkdir_rules_done) is used to cache directories which have
# already been processed. Directories are recorded internally with
# no trailing slash but filtering is done both with and without it.
# Note: this variable should logically be private but it's exposed
# (no underscore) because certain builds which are sometimes standalone
# and sometimes not, such as ucode, may want to check it. Thus it should
# not be renamed.
#
# If there are directories in this hierarchy which should not have a
# rule generated, presumably because a custom rule is written elsewhere,
# they may be listed as exclusions in $2.
#
# Required Setup:
# - .SECONDEXPANSION must be enabled in the Makefile
# - Targets should depend on their parent directories using: | $$(@D)
#
# This code was originally authored by a Broadcom engineer, and then was
# refactored for readability by Claude.
define .generate_mkdir_rules
  $(eval \
    # Cache excluded directories (normalized without trailing slashes)
    mkdir_rules_done := $$(sort $$(mkdir_rules_done) $(2:%/=%))

    # Normalize and collect all target directories
    _target_dirs := $$(sort $(1:%/=%))

    # Add all parent directories to the target list
    _target_dirs_with_parents := $$(sort $$(_target_dirs) \
      $$(foreach d,$$(_target_dirs),$$(call .subdirs,$$d)))

    # Filter out common parent directories that shouldn't be created
    _filtered_dirs := $$(filter-out . .. ../.. ../../.. ../../../.. \
      ../../../../.. ../../../../../.., $$(_target_dirs_with_parents))

    # Remove already processed directories (with and without trailing slash).
    _new_dirs := $$(filter-out \
      $$(mkdir_rules_done) $$(mkdir_rules_done:%=%/), $$(_filtered_dirs))

    # Update the cache with newly processed directories
    mkdir_rules_done := $$(sort $$(mkdir_rules_done) $$(_new_dirs))

    # Generate order-only dependencies on parent directories
    $$(foreach d,$$(_new_dirs),$$(eval $$d: | $$(patsubst %/,%,$$(dir $$d))))

    # Create the actual directory creation rules
    # The same rule works for both dir and dir/ forms
    $$(sort $$(_new_dirs) $$(_new_dirs:%=%/)):; +mkdir -p $$(@:%/=%)$(3)
  )
endef # .generate_mkdir_rules

# These two functions can work together to WAR a weakness in gcc
# command line parsing. Unfortunately a few gcc flags require a
# space between option and argument: -D, -U, -I allow "cuddling"
# but "-imacros foo.h" does not, and gcc doesn't implement the
# --foo=bar style either. Whitespace can cause trouble with sorting
# etc so one solution is bind them together with "=" for makefile
# purposes and split them back apart before passing to the shell.
# Update: it turns out that -imacros etc *can* be cuddled though
# it's really obfuscated: "-imacrosfoobar.h". Thus something like
# "-imacros./foobar.h" is recommended to make split/join unnecessary
# and be at least a bit more readable.

# Usage: $(call .gcc_join,<compiler-command-line>)
#
define .gcc_join
$(patsubst \
  -imacros$(space)%,-imacros=%,$(patsubst \
  -include$(space)%,-include=%,$(patsubst \
  -MF$(space)%,-MF=%,$(patsubst \
  -MT$(space)%,-MT=%,$(patsubst \
  -o$(space)%,-o=%,$1)))))
endef

# Can be used to allow the makefile to specify an = sign that gcc itself
# wouldn't accept.  For instance -imacros=<path> is an illegal gcc option
# but it's useful for avoiding whitespace and allowing "cuddling".
# This macro solves the problem but is semi-deprecated nowadays since
# we've learned that "-imacros./<path>" is supported directly by gcc.
#
# Usage: $(call .gcc_split,<compiler-command-line>)
#
define .gcc_split
$(patsubst \
  -imacros=%,-imacros$(space)%,$(patsubst \
  -include=%,-include$(space)%,$(patsubst \
  -MF=%,-MF$(space)%,$(patsubst \
  -MT=%,-MT$(space)%,$(patsubst \
  -o=%,-o$(space)%,$1)))))
endef

# This is a useful macro to wrap around a compiler command line, e.g.
# "$(CC) $(call .ccline,$(CFLAGS) $(IFLAGS) ...) -o foo.o foo.c". It
# makes the command line more readable, re-sorts and uniqifies flags
# for which that can be done safely (-D, -U) while taking care not to
# change any ordering that matters.
#
# The compiler itself $(CC) and a -o option, if any, go outside the
# macro call as shown above. Everything else can be inside or outside
# at your option.
#
# Whitespace between option and value will break this so the requirement
# is that all flags which take an argument such as -[DUI] must be "cuddled".
# GCC options like -imacros and -include should use eg "-imacros./<path>".
# For the same reason a -D assignment containing whitespace such as
# -DMESSAGE='"Hello World"' must be handled outside the macro.
#
# Note that -I paths which do not exist are removed automatically.
#
# Usage: $(call .ccline,-c -DFOO -Ixx/include -DBAR -Iyy/include -g)
#   $1: compiler command line or fragment thereof
#   $2: relativize -I paths if set
#
define .ccline
$(strip $(call .gcc_split, \
  $(filter -imacros=% -include=%,$1) \
  $(filter -O%,$1) \
  $(filter -g%,$1) \
  $(filter-out \
    -imacros=% -include=% -f% -g% -m% -O% -W% -D% -U% -I% @% -o=%,$1)) \
  $(call .uniq,$(filter -f%,$1)) \
  $(call .uniq,$(filter -m%,$1)) \
  $(call .uniq,$(filter -W%,$1)) \
  $(sort $(filter -D%,$1)) \
  $(sort $(filter -U%,$1)) \
  $(addprefix -I,$(call $(if $2,.relpath,.echo),$(wildcard \
    $(call .uniq,$(patsubst -I%,%,$(filter -I%,$1)))))) \
  $(filter @%,$1) \
  $(filter -o=%,$1))
endef

# Compare the contents of the file named by $1 with the proposed new
# contents $2. If they differ, or if $1 doesn't exist, force $1 to be
# rebuilt by marking it phony thus causing everything which depends on
# it to rebuild also.
# Optional $3 and $4 args are allowed for data which cannot go in file $1
# since it may vary per object or similar. The state in $4 is maintained
# in file $3 and triggers a (pessimistic) rebuild on any change. Any data
# (compiler flags, list of object files, etc) may be used in $4.
#
# Usage: $(call .rebuild_if_changed,<flags-file>,<flags>)
#   $1: path to file containing control data
#   $2: data to be placed in $1
#   $3: path to file containing additional data
#   $4: data to be placed in $3
#
define .rebuild_if_changed
  $(if $(filter-out $(call .flatten,$2),$(call .flatten,$(file < $1))), \
    $(info $1 has changed, forcing rebuild)$(eval .PHONY: $1), \
      $(if $3, \
        $(if $(filter-out $(call .flatten,$4),$(call .flatten,$(file < $3))), \
          $(info flags changed, forcing rebuild of $1)$(eval .PHONY: $1))))
endef

# Change case without requiring a shell.
#
# Usage: $(call .tolower,<string>) or $(call .toupper,<string>)
#   $1: string to be lowercased or uppercased
#
.tolower = $(strip \
  $(subst A,a,$(subst B,b,$(subst C,c,$(subst D,d,$(subst E,e, \
  $(subst F,f,$(subst G,g,$(subst H,h,$(subst I,i,$(subst J,j,$(subst K,k, \
  $(subst L,l,$(subst M,m,$(subst N,n,$(subst O,o,$(subst P,p,$(subst Q,q, \
  $(subst R,r,$(subst S,s,$(subst T,t,$(subst U,u,$(subst V,v,$(subst W,w, \
  $(subst X,x,$(subst Y,y,$(subst Z,z,$1)))))))))))))))))))))))))))
.toupper = $(strip \
  $(subst a,A,$(subst b,B,$(subst c,C,$(subst d,D,$(subst e,E, \
  $(subst f,F,$(subst g,G,$(subst h,H,$(subst i,I,$(subst j,J,$(subst k,K, \
  $(subst l,L,$(subst m,M,$(subst n,N,$(subst o,O,$(subst p,P,$(subst q,Q, \
  $(subst r,R,$(subst s,S,$(subst t,T,$(subst u,U,$(subst v,V,$(subst w,W, \
  $(subst x,X,$(subst y,Y,$(subst z,Z,$1)))))))))))))))))))))))))))

# Return the numeric part before the first letter.
#
# Usage: $(call .chip2num,43109b0)
#
define .chip2num
$(firstword $(subst -,$(space),$(subst a,-,$(subst b,-,$(subst c,-, \
  $(subst d,-,$(subst e,-,$(subst f,-,$(subst g,-,$(call .tolower,$1))))))))))
endef

# Return the part after and including the first letter.
#
# Usage: $(call .chip2rev,43109b0)
#
define .chip2rev
$(patsubst $(call .chip2num,$1)%,%,$1)
endef

# Unpublished support macros for the .relpath macro.
._rp_compose = $(subst $(space),$(strip $1),$(strip $2))
._rp_endlist = $(wordlist $1,$(words $2),$2)
._rp_canonpath = $(abspath $1)
# .....relpath:  Recursive macro which compares the first element
#                of two given paths, then calls itself with the next two
#                elements, and so on, until a difference is found.
#                At each step, if the first element of both paths matches,
#                that element is produced.
.....relpath = $(if $(filter $(firstword $1),$(firstword $2)), \
                $(firstword $1) \
                $(call $0,$(call ._rp_endlist,2,$1),$(call \
                ._rp_endlist,2,$2)) \
                )
# ....relpath:   This macro removes $1 from the front of both $2 and
#                $3 (removes common path prefix) and generates a relative
#                path between the locations given by $2 and $3, by
#                replacing each remaining element of $2 (after common
#                prefix removal) with '..', then appending the remainder
#                of $3 (after common prefix removal) to the string
#                of '..'s
....relpath  = $(foreach e,$(subst /,$(space),$(patsubst $(if \
                $1,/)$1/%,%,$2)),..) $(if $3,$(patsubst $(if \
                $1,/)$1/%,%,$3))
# ...relpath:    This macro runs the output of .....relpath() through
#                ....relpath(), and turns the result into an actual
#                relative path string, separated by '/'.
...relpath    = $(call ._rp_compose,/, \
                  $(call .$0,$(call ._rp_compose,/,$(call \
                    ..$0,$3,$4)),$1,$2) \
                )
# ..relpath:     This macro makes a determination about the two given
#                paths: does one strictly prefix the other?  If so, this
#                macro produces a relative path between the two inputs,
#                without calling ...relpath() and taking the "long road".
#                If $1 prefixes $2, the result is the remainder of $2
#                after removing $1.  If $2 prefixes $1, the result is the
#                remainder of $1 after removing $2, but with each element
#                in that remainder converted to '..'.
..relpath     = $(if $(filter $1,$2),., \
                $(if $(filter $1/%,$2), \
                  $(patsubst $1/%,%,$2), \
                  $(if $(filter $2/%,$1), \
                    $(call ._rp_compose,/, \
                      $(foreach e,$(subst \
                        /,$(space),$(patsubst $2/%,%,$1)),..) \
                    ), \
                    $(call .$0,$1,$2,$(subst \
                      /,$(space),$1),$(subst \
                      /,$(space),$2)) \
                  ) \
                ) \
              )

# Return the relative path from <from-dir> to <to-dir> .
# <from-dir> may be elided in which case it defaults to $(CURDIR).
#
# The parameter order in which $1 is optional and $2 is not is
# weird and dumb but historical and hard to fix.
#
# This macro loops over each element in $2, calculating
# the relative path from $1 to each element of $2.
#
# By default this works entirely in-process using make syntax but
# if $3 is set it will shell out to the GNU realpath command.
# Using the utility is slower but less mysterious.
#
# Usage: $(call .relpath,[<from-dir>,]<to-dir>,[1,[<realpath-options>]])
#   $1: make paths relative to this dir (default $(CURDIR))
#   $2: list of paths to relativize
#   $3: use realpath(1) instead if set
#   $4: optional additional flags to realpath(1)
#
define .relpath
$(strip $(if $3,$(call .realpath,$2,$1,$4), \
  $(if $1,$(strip $(if $2, \
    $(foreach d,$2,$(call \
      .$0,$(abspath $1),$(abspath $d))),$(foreach \
        d,$1,$(call .$0,$(CURDIR),$(abspath $d))))))))
endef

# Canonicalize a list of pathnames $1 to remove spurious .. and // elements.
# To remove redundant paths post-cleanup, wrap this in either $(sort ...)
# or $(call .uniq,...) depending on whether ordering matters.
#
# Usage: $(call .fixpaths,<list-of-paths>[,base-path][,1])
#   $1: list of file paths
#   $2: make paths relative to $2 (default $(CURDIR))
#   $3: preserve absolute paths if set
#
define .fixpaths
$(strip $(foreach p,$1,$(if $(filter /$(if $3,%,-),$p),$(abspath $p),$(call \
  .relpath,$(or $2,$(CURDIR)),$p))))
endef

# Clean up command line $1 such that all relative paths are
# canonicalized to remove spurious .. and // elements.
#
# Usage: $(call .normalize_cmdline,<command line>)
#   $1: a command line containing a mix of options and file paths.
#   $2: non-null if absolute paths should be relativized too.
#
define .normalize_cmdline
$(strip $(foreach w,$1,$(if $(wildcard $w),$(if $2,$(call \
  .relpath,$w),$(if $(filter /%,$w),$(abspath $w),$(call .relpath,$w))),$w)))
endef

# Wrapper over the regular include statement. This started out as a thin
# wrapper intended only to provide visual distinction from the word
# "include" which also appears in -I paths etc. but over time a number
# of other useful features have been added:
#
# 1. Visual distinction, as above.
# 2. Verbosity. A sufficient value of $V will show includes as they happen.
#    If $1 is a relative path "from $(CURDIR)" is appended to the message.
# 3. Allow a synchronous warning when the file is not found, whereas a
#    direct make include statement would defer the message and may never
#    show it if an $(error ...) is encountered first.
# 4. Automatic include-guarding. The include is skipped if $1 is present
#    in MAKEFILE_LIST, i.e. has already been included and $4 is unset.
#    Simpler and more scalable than traditional include guards in each file.
#
# The Usage example below includes <filename> and gives a synchronous
# warning if not found; passing "error" would change the warning to an
# immediate fatal error. Passing nothing leads to default behavior in
# which no message is printed until after a recipe is found and run.
#
# Usage: $(call .include,<filename>,,warning)
#   $1: pathname of file to include.
#   $2: may be "-" to use "-include".
#   $3: may be "warning" or "error", or null.
#   $4: force re-include even if $1 has already been included.
#
# All parameters besides $1 are optional.
#
define .include
  $(if $(strip $1), \
    $(if $(filter $(and $4,!)$(abspath $1),$(abspath $(MAKEFILE_LIST))), \
      $(call .vb,3,$(if $(filter \
        0,$(MAKELEVEL)),,[$(MAKELEVEL)] )NOT $(if $2,-)Including $1$(if \
        $(filter /%,$1),, from $(CURDIR)),1), \
      $(call .vb,3,$(if $(filter \
        0,$(MAKELEVEL)),,[$(MAKELEVEL)] )$(if $2,-)Including $1$(if \
        $(filter /%,$1),, from $(CURDIR)),1) \
      $(eval $(if $2,-)include $1) \
      $(if $3,$(if $2,,$(if $(filter $(abspath $1),$(abspath \
        $(MAKEFILE_LIST))),,$(eval $$($3 $3: $1: include file not found)))))))
endef

# Identical to .include except that $2 defaults to "-". By analogy with
# GNU make's "sinclude" compatibility name.
define .sinclude
  $(call .include,$1,-,$3,$4)
endef

# Naturally, the .include macro cannot be used to include the file which
# defines it. Thus verbosity for inclusion of this file is handled here.
$(call .vb,6,$(if $(filter \
  1,$(MAKELEVEL)),,[$(MAKELEVEL)] )Including from "$(abspath \
  $(word 2,$(call .reverse,$(MAKEFILE_LIST))))",1)

# This is a custom include statement which removes comments that may lead to
# extraneous whitespace. E.g. "MYVAR = 1    # ..."  causes MYVAR to be
# defined as "1    ". When this happens any string comparison such as
# "ifeq ($(MYVAR),1)" will fail which can lead to very subtle bugs. The
# 's/$/@@@@/' inserts @@@@ at the end of each line (before \n) and the
# $(shell ...) function converts \n to space so we use $(subst @@@@ ,@@@@,...)
# to remove the space before $(subst @@@@,$(newline),...) replaces
# @@@@ back with \n.
# 1. ':x; /\\[[:space:]]*$/ { N; s/\\[[:space:]]*\n//; tx }' combines
#    continued lines
# 2. '/^[[:blank:]]*#/d' deletes comment only lines
# 3. 's/[[:blank:]]*#.*//' removes trailing # ... and spaces before it
# 4. 's/$/@@@@/' inserts @@@@ before \n
# We also have to do some fancy stepping to handle no-such-file errors
# from this; if the shell fails it leaves a marker file which make later
# finds/reports/removes. Last, note that all errors from the include file
# will be reported from the line of inclusion in the parent.
# TODO: this *may* be obsolete-able since the .true() macro strips whitespace
# but that would require changing all ifeq($(FOOBAR),1) tests to use .true.
# TODO: even if still needed, since 4.x is now required it may be
# possible to rewrite this using $(file ...) instead of $(shell ...)
# which would be simpler, safer, and faster.
define ._load_cfg_file
MAKEFILE_LIST += $(abspath $(firstword $(wildcard $(addsuffix \
  /$1,$(MAKE_INCLUDE_PATH)) $1)))
$(subst @@@@,$(newline),$(subst @@@@ ,@@@@,$(shell set +x; sed \
  -e ':x; /\\[[:space:]]*$$/ { N; s/\\[[:space:]]*\n//; tx }' \
  -e '/^[[:space:]]*\#/d' \
  -e 's/[[:space:]]*\#.*//' \
  -e 's/$$/@@@@/' $(firstword $(wildcard \
    $(addsuffix /$1,$(MAKE_INCLUDE_PATH))) $1) 2>/dev/null || touch $1.FAIL)))
endef

# See full comments at helper macro above.
# Usage: $(call .include_cfg_file,filename)
#   $1: path of file to include
#
define .include_cfg_file
$(call .vb,3,INCLUDING $1,1) \
$(eval $(call ._load_cfg_file,$(abspath $1))) \
$(if $(wildcard $1.FAIL),$(shell rm -f $1.FAIL)$(call \
  .die,$1: no such file or directory))
endef

# There's a surprising and not-well-documented behavior in GNU make:
# variables overridden on the command line are implicitly exported.
# This is often a feature but if not this can used to suppress it.
#
# Usage: $(call .unexport_overrides)
#
define .unexport_overrides
  $(eval
    unexport $$(foreach x,$$(MAKEOVERRIDES),$$(firstword $$(call .split,$$x,=)))
  )
endef # .unexport_overrides

# Require GNU make X.Y.Z as a floor version.
# Versions prior to 4.2.1 are defaulted to obsolete.
#
# Usage: $(call ._require_floor_version,<floor-name>,<old-versions>)
#
define ._require_floor_version
$(if $(filter 3.% 4.0 4.1% 4.2 $2,$(MAKE_VERSION)),$(error \
  Error: GNU make $1+ required))
endef

# Require GNU make 4.2.1 as a floor version.
#
# Usage: $(call .make_4.2.1+_required)
#
define .make_4.2.1+_required
$(call ._require_floor_version,4.2.1)
endef

# Require GNU make 4.3 as a floor version.
#
# Usage: $(call .make_4.3+_required)
#
define .make_4.3+_required
$(call ._require_floor_version,4.3,4.2.1)
endef

# Require GNU make 4.4.1 as a floor version.
#
# Usage: $(call .make_4.4.1+_required)
#
define .make_4.4.1+_required
$(call ._require_floor_version,4.4.1,4.2.1 4.3)
endef

# Declare the invoking make to be one that follows our standard/preferred
# conventions for strictness, verbosity, etc. Details:
# - A default phony goal of "all" is an industry-wide convention.
# - Our verbosity model is driven by $V and may make recipes silent by default.
#   However, this cannot be done where the Linux kernel makefile system is
#   involved or in legacy makefiles which don't use that system so a $1 flag
#   is supported to suppress .SILENT.
# - Strictness is cranked up with .DELETE_ON_ERROR.
# - Our convention is to have .SECONDEXPANSION enabled for all targets.
# - Builtin defaults are cleared out with .SUFFIXES and -r.
# - Setting SHELL (and .SHELLFLAGS) disables fast-path but it's worth it to
#   get consistent verbosity behavior and shellflag enhancements.
# - .SHELLFLAGS gets extra flags to make recipes stricter: the shell is
#   always invoked with -e (errexit) and -u (nounset) to abort on unassigned
#   shell variables. Also pipefail becomes the default so pipes don't lose
#   exit status. The -x flag can be varied on a per-target basis by the
#   .vbt macro unless V=9 in which case it's always on.
# - The DEVMODE (developer mode) flag is defaulted to 1. DEVMODE affects
#   mogrification and is documented in the mogtools. It also toggles
#   automatic generation of dependency (*.d) files.
# - Force the locale and in particular sort order to "C" during the build.
#   We can't risk having subtle variations from user to user based on
#   their personal locale settings.
# - The BRCM LSF infrastructure has a way of passing LD_LIBRARY_PATH
#   values from the submission host to the execution host which can
#   cause problems if they're different arch types. Strip LSF-added paths
#   at the start of the build.
#
# Usage: $(call .bcmstd[,no_silent])
#   $1: suppress .SILENT default if non-null
#
define .bcmstd
  $(eval
    .DEFAULT_GOAL := all
    .PHONY: all

    # Remove any cruft added to this EV by LSF.
    ifneq ($$(LD_LIBRARY_PATH),)
      LD_LIBRARY_PATH := $(subst $(space),$(colon),$(filter-out \
        /tools/lsf/%,$(subst $(colon),$(space),$(LD_LIBRARY_PATH))))
    endif

    ifeq ($$(filter -1 9,$$V),)
      ifeq ($1,)
        .SILENT:
      else
        Q := @
      endif
    endif # V == -1|9

    # Suppress predefined rules and variables.
    # Takes effect only in recursive invocations.
    MAKEFLAGS += -rR
    # Still need this predefined variable.
    RM := rm -f

    .DELETE_ON_ERROR:
    .SECONDEXPANSION:
    .SUFFIXES:

    SHELL := /bin/bash
    .SHELLFLAGS = $$(strip \
      $$(if $$(filter 9,$$V),-x,$$(xflag)) -e -u -o pipefail -c)

    # Tuned for developer use by default. Automated builds should override.
    # Use ?= to allow mode to be controlled from the environment.
    DEVMODE ?= 1

    # This turns so-called "smart quotes" in gcc toolchain output back
    # to dumb ones which are ASCII and easier to work with.
    export LC_ALL := C

    # There are places (e.g. *.flist) where we require a stable sort order.
    # Standardize on C sorting in case the user has a personal locale.
    export LC_COLLATE := C

    # Bytecode cache files are annoying and in some cases may be left
    # behind by other users and be hard to remove for umask reasons.
    # They also tend to land in the mogrified source tree and complicate
    # source packaging. For dev builds, allow developers to control how
    # they want to handle them, but in fresh automated builds where scripts
    # will be run only once anyway don't write them at all.
    export PYTHONDONTWRITEBYTECODE := $$(or \
      $$(PYTHONDONTWRITEBYTECODE),$$(if $$(DEVMODE),,1))
  )
endef # .bcmstd

# Figure out who we are (default to "brcm" but allow override).
_ourselves_mk := $(dir $(utils_mk))ourselves.mk
ifeq ($(wildcard $(_ourselves_mk)),)
  ourselves := brcm
else  # ourselves.mk
  $(call .include,$(_ourselves_mk),,error)
endif # ourselves.mk

# Derive the set of customers.
_mog_cfg_dir := $(dir $(utils_mk))../../mogtools/cfg
_customers := $(sort $(filter-out _% $(ourselves), \
  $(basename $(notdir $(wildcard $(_mog_cfg_dir)/*.mog)))))
customers := $(sort $(or $(call .split,$(CUSTOMERS)),$(_customers)))

# Select $1 or $2 according to the value of DEVMODE.
#
# Usage: $(call .mogsel,<devmode-dir>,<prod-dir>)
#   $1: value to return if dev mode is ON
#   $2: value to return if dev mode is OFF
#
.mogsel = $(strip $(if $(filter 1,$(DEVMODE)),$1,$2))

# Pass the supplied command string to python3.
#
# Usage: $(call .do_python,string)
#   $1: string text
#
.do_python = $(call .shell-e,python3 -c '$1')

# Print the path of the specified tool and its version to stdout.
# Quiet for "help" and "clean" targets.
# The tool must be accessed via a variable, eg "CC" not "$(CC)" or "gcc".
#
# Usage: $(call .show_version_and_path,<tool>[,<option>[,<filter>,[evs]]])
#   $1: *name* of a make variable referring to the tool
#   $2: flag to pass for version (default: --version)
#   $3: version filtering command (default: head -n1)
#   $4: *names* of env vars to be relayed to the shell
#
define .show_version_and_path
$(call .assert,$1) \
$(if $(filter 0,$V),,$(if $($1-$0),, \
  $(if $(filter %clean clobber help,$(MAKECMDGOALS)),,$(info $(call .shell-e, \
    echo "$(notdir $1) version: \
      $$(PATH=$(PATH)$(foreach v,$4,$(space)$v=$($v)) $($1) \
      $(or $2,--version) 2>&1 | $(or $3,head -n1)) \
      $$(PATH=$(PATH) type -p $($1))"))$(eval $1-$0 := 1) \
  ) \
))
endef

# Standardized optional support for ccache.
# This macro is a NOP unless CCACHE_CMD is set. Setting it to the
# null value means ccache is available built into the toolchain.
#
# Once ccache is enabled with CCACHE_CMD all CCACHE_* environment
# variables are available for use. Some are given default values
# here, others are not, but CCACHE_* vars from the environment are
# always allowed to override. Some generic settings are deferred to
# a config file if present, others are more build-type-specific and
# are not.
#
# Usage: $(call .ccache_setup,<compiler>,[basedir],[namespace],[check-strings])
#   $1: var(s) naming compiler(s) in use, typically CC and maybe AS
#   $2: base directory to relativize paths against
#   $3: namespace to segregate cache results into
#   $4: additional variables to hash (CCACHE_COMPILERCHECK)
#
define .ccache_setup
$(eval
  ifeq ($(origin CCACHE_DISABLE),undefined)
    ifneq ($(origin CCACHE_CMD),undefined)
      ifeq ($(CCACHE_CONFIGPATH),)
        $(foreach c,$1,$$(eval $c := $(strip $(CCACHE_CMD) $$($c))))
        export CCACHE_DIR := $(or $(CCACHE_DIR),/tmp/ccache.$(LOGNAME))
        $(if $2,export CCACHE_BASEDIR := $(or $(CCACHE_BASEDIR),$2))
        $(if $3,export CCACHE_NAMESPACE := $(or $(CCACHE_NAMESPACE),$3))
        ifeq ($(wildcard $(CCACHE_DIR)/ccache.conf),)
          export CCACHE_SLOPPINESS := $(or $(CCACHE_SLOPPINESS), \
            include_file_ctime,include_file_mtime,time_macros)
          export CCACHE_UMASK := $(or $(CCACHE_UMASK),002)
        endif
      endif # CCACHE_CONFIGPATH
      # Without this ccache may sample only a wrapper script which is useless.
      $(if $4,export CCACHE_COMPILERCHECK := $(foreach v,$4,string:$v=$$($v)))
      # Mogrifier flag to potentially keep ccache direct mode from being disabled.
      MOGRIFY_TRUE_PATH := 1
      # Undocumented debugging verbosity hack.
      $(if $5,$$(call .showvars,CCACHE_%))
    endif # CCACHE_CMD
  else # CCACHE_DISABLE
    $$(info ccache use disabled via CCACHE_DISABLE=$$(CCACHE_DISABLE))
  endif # CCACHE_DISABLE
)
endef # .ccache_setup

# Print number in hex using python.
#   $1: number to format as hex
#
# Usage: $(call .print_hex,num)
#
.print_hex = print("0x%x" % ($1))

# Add uCode revid major bitmask to full bitmask of arbitrary size.
# uCode revid is a number, possibly floating point: major.minor; use major
# (integer) part. Return updated bitmask (in hex for easier debugging.)
#
# Usage: $(call .revid2mask,bitmask,uc_revid)
#   $1: bitmask
#   $1: uc_revid
#
.revid2mask = $(call .do_python,$(call .print_hex,$1 | 1 << $(firstword \
  $(subst .,$(space),$2))))

# Add uCode minor revid bitmask to full bitmask of arbitrary size.
# uCode revid is a number, possibly floating point: major.minor; use minor
# (fraction) part if any. Return updated bitmask (in hex for easier debugging.)
#
# Usage: $(call .revid_minor2mask,bitmask,uc_revid)
#   $1: bitmask
#   $1: uc_revid
#
.revid_minor2mask = $(eval _minor := \
  $(or $(wordlist 2,2,$(subst .,$(space),$2)),0)) $(call \
  .do_python,$(call .print_hex,$1 | 1 << $(_minor)))

# Select lower 32 bits of full bitmask and drop them from it.
# Return selected bits and bitmask (in hex for easier debugging.)
#
# Usage: $(call .mask2word,bitmask)
#   $1: bitmask
#
.mask2word = $(if $1,$(call .do_python,$(call \
  .print_hex,$1 & 0xffffffff); $(call \
  .print_hex,$1 >>32)),0 0)

# Return VAR='$(VAR)' for each VAR. Useful for recursive make invocations.
#
# Usage: $(call .varlist2mkvars,VAR ...)
#   $1: list of vars
#
.varlist2mkvars = $(foreach _var,$1,$(_var)='$($(_var))')

# Return 1 if $(TARGET_FEATURES) contains the named feature, else 0.
# But please don't rely on 0; test for either "1" or "" (null).
# The name of a variable to check other than TARGET_FEATURES may
# be specified as $2.
#
# Usage: $(call opt,foobar)
#   $1: name of feature to test
#   $2: override default variable name
#
opt = $(if $(filter $(foreach x,$1,"$x"),$(foreach \
  o,$($(or $2,TARGET_FEATURES)),"$o")),1,0)

################################################################################
# Compilation support with auto-dependency generation.
################################################################################

# This macro supports the traditional gcc -MD -MF -MP flags for dependency
# generation during C compilation steps combined with a pattern adapted
# from the Linux kernel designed to trigger rebuilds on recipe changes.
# See http://make.mad-scientist.us/autodep.html and
# https://gcc.gnu.org/onlinedocs/gcc-10.4.0/gcc/Preprocessor-Options.html
# for details on the former and a modern Linux kernel tree for the latter.
#
# HOW IT WORKS:
#
# The make code below looks very weird, like monkeys-on-typewriters weird,
# but it makes sense when you go through it in detail.
#
# First, the special target .SECONDEXPANSION is enabled with scope from
# where it's given to the end of the makefile. Second expansion allows
# escaped automatic variables to be referenced in the prerequisite list.
# We believe .SECONDEXPANSION should always be enabled.
#
# This implementation gives generated dependency files a .d extension and
# places them in a subdirectory. A rule is generated to create the obj
# and deps dirs on demand.
#
# A pattern-specific setting is used to define a variable $(recipe_c2o)
# for all "%.o: %.c" rules. Note that $(recipe_c2o) uses deferred (=)
# expansion which allows it to refer to automatic variables like $@ even
# though they aren't defined yet.
#
# Then a special phony target "RECIPE_CHANGED" is declared which will be
# used to force a rebuild when the recipe changes. Here is the main magic:
#
#     %.o: %.c $(<recipe-compare-logic>)
#
# The trick is that when the recipe hasn't changed the recipe comparison
# evaluates to null so this becomes just a "%.o: %.c" pattern rule, but if
# the recipe HAS changed it evaluates to "RECIPE_CHANGED". Since that's a
# phony target it's always considered out of date and thus causes the .o
# file which depends on it to be rebuilt.
#
# Now comes the recipe. The first line is $(recipe_c2o) which expands
# to the compile command. Remember this must be defined with deferred
# expansion so its references to automatic variables are only expanded
# when they have values.
#
# The special gcc -M* flags are inserted into $(recipe_c2o) to write
# prereq aka dependency data into a separate file which is assigned to $@.d,
# e.g. "foo.o.d". The last line of the recipe knows the $@.d file has
# already been made so it can append a variable assignment to it. The value
# assigned is essentially the recipe with certain special characters
# replaced by a caret (^).
#
# Finally, "-include" is used to read the *.d files if they exist. Since
# they're created by the same recipe that makes the .o files they should
# exist IFF their corresponding .o file exists.
#
# Summary: a given foo.o file will either exist or not. If it does, there
# should also be a foo.o.d file listing its prerequisites since they're
# created by the same recipe. If foo.o doesn't exist it will obviously
# need to be built no matter what. And if somehow foo.o exists and foo.o.d
# doesn't, which could only happen by manual interference, the recipe
# comparison would fail forcing a rebuild. Updates of foo.o will always
# update foo.o.d as well.
#
# The .DELETE_ON_ERROR special target is used to ensure that a corrupted
# foo.o and foo.o.d combination can never break the build. Make will delete
# only foo.o on recipe failure since it doesn't even know about foo.o.d
# (which is called a "sibling" target). But with foo.o gone, foo.o.d cannot
# cause bad build decisions even if left around since the named target
# foo.o must be rebuilt on the next pass no matter what, and when that
# happens foo.o.d will be regenerated too.

# Private support macro, not used directly. See callers for parameters.
define ._generate_x2o_rules
  $(eval \
    $$(call .generate_mkdir_rules,$4 $5)

    .SECONDEXPANSION:

    .DELETE_ON_ERROR:

    .PHONY: RECIPE_CHANGED
    RECIPE_CHANGED:

    $(if $7,$$(call .vbt,$7))
    $(call .stdd,$4)%.o: recipe_c2o = $$(strip $1 -o $$@ -c \
      $$(call .ccline,$2) \
      $$(if $$(DEVMODE),-MD -MF $(call .stdd,$5)$$(@F).d -MP))
    $(call .stdd,$4)%.o: new_recipe = $$(subst $$(space),^,$$(subst \
      $$(comma),^,$$(subst $$(dq),,$$(recipe_c2o))))
    $(call .stdd,$4)%.o: $3 $$(if $$(DEVMODE),$$$$(if $$$$(filter \
      $$$$(old_recipe_for_$$$$@),$$$$(new_recipe)),,RECIPE_CHANGED)) \
      | $$$$(@D) $5
$(tab)$(if $7,$$(call .vbb,$8))
$(tab)$$(recipe_c2o) $$<
$(tab)$$(if $$(DEVMODE),@echo -e \
$(tab)  "\nold_recipe_for_$$@ := $$(subst $$(space),^,$$(subst \
$(tab)  $$(comma),^,$$(subst $$$$,$$$$$$$$,$$(recipe_c2o))))" >> $5/$$(@F).d)

    $(if $6,$$(eval -include $(call .stdd,$5)*.d))
  )
endef # ._generate_x2o_rules

# Usage: $(call .generate_c2o_rules,<parameters>)
#   $1: path to compiler
#   $2: rest of compiler cmdline without -c and -o flags
#   $3: path to directory for *.c files with trailing / [./]
#   $4: path to directory for *.o files with trailing / [./]
#   $5: path to directory for *.d files with trailing / [./]
#   $6: automatically include generated *.d files if set
#   $7: insert .vbt and .vbb macros if set
#   $8: optional .vbb message override if $7 set
#
define .generate_c2o_rules
$(call ._generate_x2o_rules,$1,$2,$3%.c,$4,$5,$6,$7,$8)
endef

# Usage: same as above but used for .S files.
#
define .generate_s2o_rules
$(call ._generate_x2o_rules,$1,$2,$3%.S,$4,$5,$6,$7,$8)
endef

#   Define a rule to generate a version header into the object area.
# This rule is seen only if the header isn't already present as a static
# file in the path given by $1. If $1 is missing the rule is parsed and
# the recipe will run but but the header is still updated only if the
# underlying SCM state has changed.
#   This rule indirects via epivers_tgt to trick make into forgetting
# the recipe was run, otherwise it would think the target was updated
# and trigger downstream rebuilds every time. The variable $(epivers_tgt)
# evaluates to a phony target.
#   The recipe uses @ to suppress verbosity because the script itself
# will provide verbosity as needed.
#
# Parameters:
#   If the file named by $1 exists the rest of this macro does nothing.
# In other words it can be made a NOP by copying the $2 generated file
# to the $1 location.
#   The $3 parameter is a list due to packaging/layout variations which
# may cause the script to move around relative to the code. The final
# word in the list ($0._not_found_) isn't expected to be found, it's there
# to provide a clue when the list is exhausted and the build fails.
#   The $4 parameter may be the name of a make variable containing a list of
# generated source files. If the variable doesn't already exist it will be
# created. In either case the $(epivers_tgt) phony target will be added to
# the list. The variable can be used to declare an order-only dependency
# between generated objects and sources.
#   $5 is a path to a location, typically the src dir aka $(SRCBASE), from
# which to sample SCM context data like branch and revision.
#   Any text present in $6 is passed directly to the script.
#   If no SCM context is found in $5 the script may fall back to looking
# at a text file specified by $7. It will look for a HeadURL keyword in
# that file and derive further svn data starting from that.
#   $8 is a path to the base of the checkout tree. Needed by make_epivers.py.
#   Additional router-specific data will be generated if the router component
# is found relative to $8.
#
# Usage: $(call .make_epivers,<parameters>)
#   $1: path to look for a pre-existing static header
#   $2: path to the generated target header file
#   $3: list of potential paths to the generating script
#   $4: name of a variable listing generated source files [optional]
#   $5: path to component containing SCM context [optional]
#   $6: additional flags passed to the script [optional]
#   $7: path to file containing expanded svn keywords [optional]
#   $8: path to workspace base dir [optional]
#
define .make_epivers
  $(call .evalx, \
    ifeq ($$(wildcard $1),)
      epivers_tgt := $(dir $2)$(subst .,_,$(notdir $2))
      $$(epivers_tgt) := $2
      $(if $4,$(strip $4) := $$(sort $$($(strip $4)) $$(epivers_tgt)))
      .PHONY: $$(epivers_tgt)
      $$(call .vbt,$$(epivers_tgt))
      $$(epivers_tgt): $$(firstword $$(wildcard $3) $0._not_found_) | \
          $(patsubst %/,%,$(dir $2)); \
        @$(strip $$< \
          $(if $(strip $5),--key-comp-dir=$(strip $5)) \
          $(if $(strip $7),--svn-kw-file=$(strip $7)) \
          $(if $(strip $8),--workspace-base=$(strip $8)) \
          $(if $(strip $8),$(if $(wildcard \
            $(strip $8)/*/components/router/shared),--router-target)) \
          $6 $(call .vbflag,-V) $2 \
        )
    else
      $$(warning pre-generated $1 exists)
    endif
  )
endef # .make_epivers

# Returns 1 if the two arguments are equal, empty otherwise. Arguments should be
# scalar integral values.
#
# Usage: $(call .eq,<parameters>)
#   $1: first integer to compare
#   $2: second integer to compare
#
# This macro works by attempting to filter out both inputs from a list. If
# filter-out returns empty, then the result is 1. Otherwise filter-out returns
# non-empty, resulting in empty.
#
# Docstring generated using Claude 3.5 Sonnet.
.eq = $(if $(filter-out $1,$1 $2),,1)

# Returns 1 if the first integer is greater than or equal to the second,
# empty otherwise. Arguments should be scalar integral values.

#
# Usage: $(call .ge,<parameters>)
#   $1: first integer to compare
#   $2: second integer to compare
#
# This macro sorts both integers and checks if the second integer is filtered
# out when compared to the first word (smallest value). If the second integer
# isn't the smallest, it returns 1, indicating the first integer is greater
# or equal.
#
# Docstring generated using Claude 3.5 Sonnet.
.ge = $(if $(filter-out $2,$(firstword $(sort $1 $2))),,1)

# Returns 1 if the first integer is less than or equal to the second,
# empty otherwise. Arguments should be scalar integral values.
#
# Usage: $(call .le,<parameters>)
#   $1: first integer to compare
#   $2: second integer to compare
#
# This macro sorts both integers and checks if the first integer is filtered
# out when compared to the first word (smallest value). If the first integer
# isn't the smallest, it returns 1, indicating it's less than or equal.
#
# Docstring generated using Claude 3.5 Sonnet.
.le = $(if $(filter-out $1,$(firstword $(sort $1 $2))),,1)

# Returns 1 if the first integer is greater than the second, empty otherwise.
# Arguments should be scalar integral values.
#
# Usage: $(call .gt,<parameters>)
#   $1: first integer to compare
#   $2: second integer to compare
#
# This macro inverts the result of .le - if first integer is NOT less than
# or equal to second, then it must be greater than it.
#
# Docstring generated using Claude 3.5 Sonnet.
.gt = $(if $(call .le,$1,$2),,1)

# Returns 1 if the first integer is less than the second, empty otherwise.
# Arguments should be scalar integral values.
#
# Usage: $(call .lt,<parameters>)
#   $1: first integer to compare
#   $2: second integer to compare
#
# This macro inverts the result of .ge - if first integer is NOT greater than
# or equal to second, then it must be less than it.
#
# Docstring generated using Claude 3.5 Sonnet.
.lt = $(if $(call .ge,$1,$2),,1)

# Returns 1 if the two integers are not equal, empty otherwise.
# Arguments should be scalar integral values.
#
# Usage: $(call .ne,<parameters>)
#   $1: first integer to compare
#   $2: second integer to compare
#
# This macro inverts the result of .eq - if the integers are NOT equal,
# it returns 1.
#
# Docstring generated using Claude 3.5 Sonnet.
.ne = $(if $(call .eq,$1,$2),,1)

################################################################################

# Calculate paths to requested components.
# This macro uses pattern matching to pull component paths from
# their basenames (e.g. src/wl/xyz => xyz).
# It also strips out component paths which don't currently exist
# which may be required due to our "DEPS" build styles and
# the fact that linux mkdep throws an error when a directory
# specified with -I doesn't exist.
#
# Usage: $(call ._common-component-names-to-rel-paths,<base>,<in-use>,<paths>)
#   $1: dir path to be prefixed for wildcarding
#   $2: sorted list of components in use
#   $3: list of paths to all components
#
define ._common-component-names-to-rel-paths
$(strip \
  $(patsubst $(strip $1)/%,%,$(wildcard $(addprefix $(strip $1)/,$(sort \
  $(foreach name,$2,$(filter %/$(name),$3)))))))
endef

#   Loop through all components in use. If a cfg-xyz.mk file exists at the base
# of component xyz's subtree, include it and use its contents to modify the
# list of include and src dirs. Otherwise use defaults for that component.
#   While our architecture and policy normally disallow -I paths pointing
# into private (typically "src") include areas, some of our build models
# require "flattening" source files into a single directory which in turn
# may require private areas to be found via explicit -I flags vs the default
# compiler behavior of searching relative to the .c file. To support this
# an override list is supported in $2.
#
# Standard variables are generated to make componentization work
# more smoothly.  Some are available in both "A" (absolute) and "R"
# (relative) forms.  However, note that relative is preferred so names
# ending with neither are presumed relative.
#
# Usage: $(call .component_setup,<components-in-use>)
#   $1: list of components needed
#   $2: list of components that may need flattening
#
define .component_setup
  $(eval
    _component_inc_paths_in_use :=
    _component_src_paths_in_use :=

    # Translate the specified list of component names to paths.
    _new_component_paths_in_use := $$(call \
      ._common-component-names-to-rel-paths,$(WLAN_TreeBaseA),$(sort \
      $1),$(WLAN_Component_Paths))

    # Disallow redundant component requests. Most likely to happen
    # if a user requests an implicit component such as proto.
    _redundant := $$(notdir $$(filter \
      $$(_new_component_paths_in_use),$$(_component_paths_in_use)))
    $$(if $$(_redundant),$$(call .die,redundant components: $$(_redundant)))

    # Update the set of component paths required.
    _component_paths_in_use := $$(sort \
      $$(_new_component_paths_in_use) $$(_component_paths_in_use))
  )

  $(foreach p,$(_component_paths_in_use), \
    $(if $(wildcard $(WLAN_TreeBaseA)/$p/cfg-$(notdir $p).mk), \
      $(call .include,$(WLAN_TreeBaseA)/$p/cfg-$(notdir $p).mk)) \
    $(eval $(notdir $p)_IncDirs ?= include) \
    $(eval $(notdir $p)_SrcDirs ?= src) \
    $(eval _component_inc_paths_in_use += \
      $(addprefix $p/,$($(notdir $p)_IncDirs))) \
    $(if $(filter $(notdir $p),$2), \
      $(eval _component_inc_paths_in_use += \
        $(addprefix $p/,$($(notdir $p)_SrcDirs)))) \
    $(eval _component_src_paths_in_use += \
      $(addprefix $p/,$($(notdir $p)_SrcDirs))) \
  )

  $(eval
    WLAN_StdSrcDirs        = $$(addprefix $(WLAN_TreeBase)/,src/wl/sys)
    WLAN_SrcIncDirs        = $$(addprefix $(WLAN_TreeBase)/,src/wl/sys)
    WLAN_StdIncPath        = $$(addprefix -I,$$(wildcard $$(WLAN_StdIncDirsR)))
    WLAN_IncDirs           = $$(WLAN_StdIncDirsR) $$(WLAN_SrcIncDirsR)
    WLAN_IncPath           = $$(addprefix -I,$$(wildcard $$(WLAN_IncDirsR)))

    WLAN_SrcIncDirsA       = $$(addprefix $(WLAN_TreeBaseA)/,src/wl/sys)
    WLAN_IncDirsA          = $$(WLAN_StdIncDirsA) $$(WLAN_SrcIncDirsA)
    WLAN_IncPathA          = $$(addprefix -I,$$(wildcard $$(WLAN_IncDirsA)))

    WLAN_ComponentSrcDirs  = $$(addprefix \
      $(WLAN_TreeBase)/,$$(_component_src_paths_in_use))
    WLAN_ComponentIncDirs  = $$(addprefix \
      $(WLAN_TreeBase)/,$$(_component_inc_paths_in_use))
    WLAN_ComponentIncPath  = $$(addprefix \
      -I,$$(wildcard $$(WLAN_ComponentIncDirs)))

    # Legacy "R" names.
    WLAN_StdSrcDirsR       = $$(WLAN_StdSrcDirs)
    WLAN_SrcIncDirsR       = $$(WLAN_SrcIncDirs)
    WLAN_StdIncPathR       = $$(WLAN_StdIncPath)
    WLAN_IncDirsR          = $$(WLAN_IncDirs)
    WLAN_IncPathR          = $$(WLAN_IncPath)
    WLAN_ComponentSrcDirsR = $$(WLAN_ComponentSrcDirs)
    WLAN_ComponentIncDirsR = $$(WLAN_ComponentIncDirs)
    WLAN_ComponentIncPathR = $$(WLAN_ComponentIncPath)

    WLAN_ComponentSrcDirsA = $$(addprefix \
      $(WLAN_TreeBaseA)/,$$(_component_src_paths_in_use))
    WLAN_ComponentIncDirsA = $$(addprefix \
      $(WLAN_TreeBaseA)/,$$(_component_inc_paths_in_use))
    WLAN_ComponentIncPathA = $$(addprefix \
      -I,$$(wildcard $$(WLAN_ComponentIncDirsA)))
  )
endef

################################################################################

# Time a shell command and print elapsed duration.
# Print "-------- <label> -------- (X.Ys)" if >= 1s, otherwise just
# "-------- <label> --------" with no duration.
# $1 can be any valid shell syntax.
#
# Note: $(strip) is GNU Make's whitespace-trimming function, not the
# strip binary.
#
# Usage: $(call .time_cmd,<command>,<label>)
#   $1: shell command(s) to run and time
#   $2: label for the timing message
#
define .time_cmd
  _start=$$(date +%s%N); \
  set -e; $(strip $1); \
  _end=$$(date +%s%N); _dur=$$(( (_end - _start) / 1000000 )); \
  if [ $$_dur -ge 1000 ]; then \
    _sec=$$((_dur / 1000)); _frac=$$((_dur % 1000 / 100)); \
    echo "-------- $(strip $2) -------- ($${_sec}.$${_frac}s)"; \
  else \
    echo "-------- $(strip $2) --------"; \
  fi
endef

################################################################################

# Historical special case for routers: "main/" if main exists, "" otherwise.
WLAN_RTR_SHIM := $(if $(wildcard $(call .find_topdir,$(UtMkdir))/main),main/)

# Align verbosity with kernel: V=0, quiet (.SILENT); V=1, verbose.
# .bcmstd sets .SILENT for all V except -1, 9. This macro excepts 1 also.
# $(call .bcmstd1)
define .bcmstd1
$(eval \
  _bcm_verbose := -1 1 9
  ifneq ($$(filter $$(_bcm_verbose),$$V),)
    $$(call .bcmstd,1)
    Q :=
    _bcmstd1_verbose := 1
  else
    $$(call .bcmstd)
  endif
)
endef

# Non-verbose recipe progress message.
# $(call .nv_progress,tool,component)
# Example output:
# CC [bshared] bcm_stamon.o DUE TO bcm_stamon.c
# LD [bshared] libbshared.so DUE TO bcm_stamon.o bcm_steering.o
.nv_progress = $(call .vbb,$1 $(if $2,[$2] )$@,$(if \
  $(_bcmstd1_verbose),0,1))

# Basic C compile rule.
# Override standard C compile rule to add non-verbose progress message.
# $(call .std_cc_rule,component,object_directory,pre-requisites,extra-flags)
# Omitted object directory means "in-place" build, ie. put object to the
# source directory.
define .basic_cc_rule
$(eval \
  _dr := $$(call .stdd,$$(or $2,.))
  $$(_dr)%.o: %.c $3 | $$(_dr)
	$$(call .nv_progress,CC,$1)
	$$(CC) $$(call .ccline,$$(CFLAGS) $4) -c -o $$@ $$<
)
endef

endif # _utils_mk_

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# indent-tabs-mode: nil
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 et
