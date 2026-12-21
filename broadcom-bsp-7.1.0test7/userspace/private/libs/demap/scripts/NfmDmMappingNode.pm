#/***********************************************************************
# *
# *  Copyright (c) 2024 Broadcom
# *  All Rights Reserved
# *
#<:label-BRCM:2024:proprietary:standard
#
# This program is the proprietary software of Broadcom and/or its
# licensors, and may only be used, duplicated, modified or distributed pursuant
# to the terms and conditions of a separate, written license agreement executed
# between you and Broadcom (an "Authorized License").  Except as set forth in
# an Authorized License, Broadcom grants no license (express or implied), right
# to use, or waiver of any kind with respect to the Software, and Broadcom
# expressly reserves all rights in and to the Software and all intellectual
# property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
# NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
# BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
#
# Except as expressly set forth in the Authorized License,
#
# 1. This program, including its structure, sequence and organization,
#    constitutes the valuable trade secrets of Broadcom, and you shall use
#    all reasonable efforts to protect the confidentiality thereof, and to
#    use this information only in connection with your use of Broadcom
#    integrated circuit products.
#
# 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
#    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
#    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
#    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
#    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
#    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
#    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
#    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
#    PERFORMANCE OF THE SOFTWARE.
#
# 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
#    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
#    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
#    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
#    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
#    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
#    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
#    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
#    LIMITED REMEDY.
#:>
# *
# ************************************************************************/
#
# This is a perl class.
# It stores data in a NfmDmMapping entry.
# It provides below functions:
# 1. Construct a new instance of NfmDmMappingNode.
# 2. Format print proper C format code to be compiled.
#

package NfmDmMappingNode;
use strict;
use parent 'Exporter';
our @EXPORT = qw(format_print);

#
# constructor
#
sub new {
    my $class = shift;
    my $self = {
        wfa_name => shift,
        wfa_type => shift,
        wfa_subtype => shift,
        pv_path => shift,
        pv_oid => shift,
        pv_name => shift,
        pv_type => shift,
        vmapper => shift,
        mapping_dir => shift
    };

    $self->{pv_type} = $self->{pv_type};

    bless $self, $class;
    return $self;
}

#
# format print out the NvmParamMapping entry.
sub format_print {
    my ($this, $fh) = @_;
	my $mapping_dir;

	if (${$this}{mapping_dir} eq "D2N") {
		$mapping_dir = "2";
	} elsif (${$this}{mapping_dir} eq "N2D") {
		$mapping_dir = "1";
	} else {
		$mapping_dir = "3";
	}
    print $fh sprintf("\t{\n\t  {%-20s, %s, %s},\n\t  {%-20s %-5s %-10s %s},\n\t  %s, %s\n\t},\n",
                      "\"" . ${$this}{wfa_name} . "\"",
                      ${$this}{wfa_type},
                      ${$this}{wfa_subtype},
                      "\"" . ${$this}{pv_path} . "\",",
                      ${$this}{pv_oid} . ',',
                      "\"".${$this}{pv_name} . "\"" . ',',
                      ${$this}{pv_type}, ${$this}{vmapper},
                      $mapping_dir
                  );
}


1;
