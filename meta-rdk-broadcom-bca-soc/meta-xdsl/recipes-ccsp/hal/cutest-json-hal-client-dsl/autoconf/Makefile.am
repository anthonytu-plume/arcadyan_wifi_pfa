#============================================================================
# Copyright (c) 2025 Broadcom. All rights reserved.
#============================================================================
#
AM_CFLAGS = -D_ANSC_LINUX
AM_CFLAGS += -D_ANSC_USER
AM_CFLAGS += -D_ANSC_LITTLE_ENDIAN_

AM_CPPFLAGS = -Wall -Werror
ACLOCAL_AMFLAGS = -I m4
hardware_platform = i686-linux-gnu
bin_PROGRAMS = cutest_json_hal_client_dsl

cutest_json_hal_client_dsl_SOURCES = main.c suite_json_hal_client_dsl.c
cutest_json_hal_client_dsl_LDFLAGS = -ldl -rdynamic -lcutest -lbcm_util -lsys_util -lbcm_flashutil -lbcm_boardctl \
			   -lgen_util -lpthread -lcms_util -lbcm_generic_hal -lcms_core -lbcm_comp_md -ljson_hal_client -ljson-c 

