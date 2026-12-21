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

bin_PROGRAMS = rdd_power

rdd_power_SOURCES = bas_cpu.c bas_network.c bas_power.c power_event.c power_main.c power_telemetry.c power_vendor.c
if BUILD_WIFI
rdd_power_SOURCES += bas_wifi.c
endif
rdd_power_CFLAGS = $(PTHREAD_CFLAGS)
rdd_power_LDFLAGS = 
rdd_power_LDADD = -lrdd-client -lcjson -luv -luriparser $(PTHREAD_LIBS)
rdd_power_LDADD += -lm -lsys_util -lbcm_util -lgen_util
