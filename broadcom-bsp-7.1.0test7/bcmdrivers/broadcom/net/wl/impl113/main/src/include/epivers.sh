#! /bin/bash
#
# Create the epivers.h file from epivers.h.in
#
# Epivers.h version support svn/sparse/gclient workspaces
#
#
#
# Version generation works off of svn property HeadURL, if
# not set it keys its versions from current svn workspace or
# via .gclient_info deps contents
#
# GetCompVer.py return value and action needed
#    i. trunk => use current date as version string
#   ii. local => use SVNURL expanded by HeadURL keyword
#  iii. <tag> => use it as as is
#                (some components can override and say give me native ver)
#   iv. empty =>
#             a) If TAG is specified use it
#             a) If no TAG is specified use date

# If the version header file already exists, just exit.
# Otherwise, create a new file.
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
# <<Broadcom-WL-IPTag/Proprietary:>>
#
# $Id: epivers.sh 868866 2026-03-05 17:02:06Z $
### provide patching distance from svn id keyword above ###
### provide patching distance from svn id keyword above ###
### provide patching distance from svn id keyword above ###

src_include=$(dirname $0)
# Extra option used only for routers.
if [[ -d $src_include/../../components/router/shared ]]; then
    router_flag=--router-target
fi
workspace_base=$(cd $src_include/../.. && pwd)
workspace_base=${workspace_base%/main}  # remove extra path component for routers
set -- --workspace-base=$workspace_base --key-comp-dir=$src_include/.. --bsp-patch-support --custom-vers-support --legacy $router_flag
echo "Warning: epivers.sh is obsolete, use make_epivers.py directly" >&2
set -x; exec $src_include/../../components/tools/bin/make_epivers.py "$@" $src_include/epivers.h; exit 2

################################################################################################
# EVERYTHING FROM HERE DOWN IS OBSOLETE AND UNUSED.
################################################################################################

# if git is installed, try to extract a git log.
# If found, create epicustomver.h with the last git hash if different
if command -v git &> /dev/null;	then
	GIT_ID=$(git describe --always 2> /dev/null)
fi
if [ -n "$GIT_ID" ]; then
	echo "git hash is $GIT_ID"
	if [ ! -f epicustomver.h ] || [ `grep -c $GIT_ID epicustomver.h` -eq 0 ]; then
		echo -e "#undef  EPI_CUSTOM_VER\n#define EPI_CUSTOM_VER \" [$GIT_ID]\"" > epicustomver.h
	fi
fi

if [ -f epivers.h ]; then
	echo "Previous epivers.h exists. Exiting."
	exit 0

fi # epivers.h
