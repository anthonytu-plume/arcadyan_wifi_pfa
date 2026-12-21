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
bin_PROGRAMS = json_hal_server_dsl

json_hal_server_dsl_SOURCES = json_hal_server_dsl.c
json_hal_server_dsl_LDFLAGS = -ldl -rdynamic -ljson_hal_server_glue -lbcm_generic_dsl_hal -lmdm_cbk_dsl -lbcm_util -lbcm_comp_md -lcms_core

