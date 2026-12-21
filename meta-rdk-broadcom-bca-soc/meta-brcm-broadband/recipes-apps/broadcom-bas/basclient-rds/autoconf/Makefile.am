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

bin_PROGRAMS = rdd_rds

rdd_rds_SOURCES = bas_client_rds.c rds_util.c rds_cmdtable.c
rdd_rds_LDFLAGS = -rdynamic
rdd_rds_LDADD = -ldl -lrdd-client -lcjson -luv -luriparser

