# ============================================================================
# Copyright (c) 2025 Broadcom. All rights reserved.
# ============================================================================
#
#                                              -*- Autoconf -*-
# Process this file with autoconf to produce configure script.
#

AC_PREREQ([2.65])
AC_INIT([bas_client_power], [1.0], [BUG-REPORT-ADDRESS])
AM_INIT_AUTOMAKE([foreign])
LT_INIT

AC_PREFIX_DEFAULT(`pwd`)
AC_ENABLE_SHARED
AC_DISABLE_STATIC

AC_CONFIG_HEADERS([config.h])
AC_CONFIG_MACRO_DIR([m4])

# Checks for programs.
AC_PROG_CC
AC_PROG_INSTALL
AM_PROG_CC_C_O
AM_PROG_LIBTOOL(libtool)

# Check for POSIX threads support
AX_PTHREAD

# Checks for header files.
AC_CHECK_HEADERS([stdlib.h string.h unistd.h])

# build_wifi
AC_ARG_ENABLE([wifi],
    AS_HELP_STRING([--enable-wifi], [Build WiFi support]),
    [build_wifi=$enableval],
    [build_wifi=no])

AM_CONDITIONAL([BUILD_WIFI], [test "x$build_wifi" = "xyes"])

# Checks for typedefs, structures, and compiler characteristics.
AC_HEADER_STDBOOL
AC_C_INLINE

# Checks for library functions.
AC_FUNC_MALLOC

LDFLAGS="$LDFLAGS -Wl,--no-as-needed"

AC_CONFIG_FILES(Makefile)


AC_OUTPUT

