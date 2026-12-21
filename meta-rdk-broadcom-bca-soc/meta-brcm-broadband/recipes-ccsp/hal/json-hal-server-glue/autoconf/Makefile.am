#============================================================================
# Copyright (c) 2021 Broadcom. All rights reserved.
#============================================================================
#
AM_CFLAGS = -D_ANSC_LINUX
AM_CFLAGS += -D_ANSC_USER
AM_CFLAGS += -D_ANSC_LITTLE_ENDIAN_

AM_CPPFLAGS = -Wall -Werror
ACLOCAL_AMFLAGS = -I m4
hardware_platform = i686-linux-gnu

lib_LTLIBRARIES = libjson_hal_server_glue.la
libjson_hal_server_glue_la_SOURCES = generic_hal_callbacks.c json_server_callbacks.c
# Changed LDFLAGS to LIBADD to ensure proper linking of libbcm_util.so to fix undefined symbol ulog_log error
libjson_hal_server_glue_la_LIBADD = -ljson-c -ljson_hal_server -ljson_schema_validator_wrapper -lcms_util
