#
# wlconf.h make file
#
# Copyright 2026 Broadcom
#
# This program is the proprietary software of Broadcom and/or
# its licensors, and may only be used, duplicated, modified or distributed
# pursuant to the terms and conditions of a separate, written license
# agreement executed between you and Broadcom (an "Authorized License").
# Except as set forth in an Authorized License, Broadcom grants no license
# (express or implied), right to use, or waiver of any kind with respect to
# the Software, and Broadcom expressly reserves all rights in and to the
# Software and all intellectual property rights therein.  IF YOU HAVE NO
# AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
# WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
# THE SOFTWARE.
#
# Except as expressly set forth in the Authorized License,
#
# 1. This program, including its structure, sequence and organization,
# constitutes the valuable trade secrets of Broadcom, and you shall use
# all reasonable efforts to protect the confidentiality thereof, and to
# use this information only in connection with your use of Broadcom
# integrated circuit products.
#
# 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
# "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
# REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
# OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
# DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
# NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
# ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
# CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
# OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
#
# 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
# BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
# SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
# IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
# IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
# ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
# OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
# NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
#
#
# <<Broadcom-WL-IPTag/Proprietary>>
#
# Create wlconf.h from either wltunable.h specified via variable WLTUNEFILE
# or brand make file.
#
# Default *CONF* in variable WLTUNECONFS to 0 if not present.
#

# when WLTUNEFILE is not specified the following variables are used to
# create a file wltunable.h in which these variables are converted to
# a list of #define <variable> <value>
WLTUNECONFS = D11CONF D11CONF2 D11CONF3 D11CONF4 D11CONF5
WLTUNECONFS += ACCONF ACCONF2 ACCONF5 HECONF

WLTUNEPARMS = NTXD NRXD NRXBUFPOST RXBND
WLTUNEPARMS += MAXSCB

wlconf.h: TMPFILE=tmp.$@
wlconf.h: wltunable.h
ifneq ($(CHIP),43xx)
	@cp $< $(TMPFILE) && \
	( \
	echo ''; \
	echo '/* Makefile added tunables */'; \
	$(foreach CONF,$(WLTUNECONFS), \
		$(if $(shell grep -e "^#define\\b[^\\S]\\+\\b$(CONF)\\b" $<), \
			, \
			echo '#define $(CONF) 0'; \
		) \
	) \
	echo ''; \
	) >> $(TMPFILE) && \
	$(WLCFGDIR)/diffupdate.sh $(TMPFILE) $@
else
	@cp $< $(TMPFILE) && \
	$(WLCFGDIR)/diffupdate.sh $(TMPFILE) $@
endif

ifdef WLCFGDIR
wltunable.h: TMPFILE=tmp.$@
ifdef WLTUNEFILE
wltunable.h: FROMFILE=$(notdir $<)
wltunable.h: $(WLCFGDIR)/$(WLTUNEFILE)
	@( \
	echo '/* Makefile generated wltunable file (from $(notdir $<)). */'; \
	echo ''; \
	echo '#ifndef __$(FROMFILE:.h=_h)__'; \
	echo '#define __$(FROMFILE:.h=_h)__'; \
	echo ''; \
	cat $< ; \
	echo ''; \
	echo '#endif	/* __$(FROMFILE:.h=_h)__ */'; \
	) > $(TMPFILE) && \
	$(WLCFGDIR)/diffupdate.sh $(TMPFILE) $@
else	# !WLTUNEFILE
wltunable.h: FORCE
	@( \
	echo '/* Makefile generated wltunable file */'; \
	echo ''; \
	echo '#ifndef __$(@:.h=_h)__'; \
	echo '#define __$(@:.h=_h)__'; \
	echo ''; \
	echo '/* dot11 mac/phy config */'; \
	$(foreach CONF,$(WLTUNECONFS),echo '#define $(CONF) $(if $($(CONF)),$($(CONF)),0)';) \
	echo ''; \
	echo '/* wl driver config */'; \
	$(foreach PARM,$(WLTUNEPARMS),$(if $($(PARM)),echo '#define $(PARM) $($(PARM))';)) \
	echo ''; \
	echo '#endif	/* __$(@:.h=_h)__ */'; \
	) > $(TMPFILE) && \
	$(WLCFGDIR)/diffupdate.sh $(TMPFILE) $@
endif	# !WLTUNEFILE

endif	# WLCFGDIR

# Tell emacs to use Makefile mode since it does not know from the filename:
#       Local Variables:
#       mode: makefile
#       End:

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
