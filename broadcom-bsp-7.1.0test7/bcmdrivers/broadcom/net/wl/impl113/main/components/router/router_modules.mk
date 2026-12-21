# Define router modules for Perforce bcmdrivers/Makefile.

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

# $Id$

# bcmdriver/Makefile file in the router platform/bsp system code includes
# this file to define the list of WLAN router modules. Prior to inclusion
# It sets the variable used here to determine whether the hnd_dhd module
# is to be built.
ROUTER_MODULES := hnd hnd_emf hnd_igs hnd_wl $(if $(strip \
  $(BUILD_HND_NIC)),,hnd_dhd)

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# indent-tabs-mode: nil
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 et
