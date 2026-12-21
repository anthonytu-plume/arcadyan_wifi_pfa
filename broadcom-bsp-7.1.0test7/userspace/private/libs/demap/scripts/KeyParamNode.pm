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
# It stores data as a MdmObjIndexNode.
# It provides below functions:
# 1. Construct a new MdmObjIndexNode.
# 2. Format print proper C format code for index table.
#

package KeyParamNode;
use strict;

sub new {
    my $class = shift;
    my $self = {
        mdm_obj_path => shift,
        nfm_obj_path => shift,
        mdm_oid => shift,
        index_pairs => []
    };

    bless $self, $class;
    return $self;
}

sub add_key_pair {
    my ($self, $dm_param_type, $dm_param_name, $nfm_param_name, $nfm_param_type, $nfm_param_subtype, $vmapper_name) = @_;
    my $new_index_pair = {
        dm_param_type => $dm_param_type,
        dm_param_name => $dm_param_name,
        nfm_param_name => $nfm_param_name,
        nfm_param_type => $nfm_param_type,
        nfm_param_subtype => $nfm_param_subtype,
        vmapper_name => $vmapper_name,
    };
    push(@{$self->{index_pairs}}, $new_index_pair);
}

sub format_print {
    my ($this, $fh) = @_;
    my $index_string;
    my $params_string = "";
    my $param_string;
    my $num_index;
    my $nfm_param_name;

    $num_index = @{$this->{index_pairs}};

    for my $p (@{$this->{index_pairs}}) {
        if ($p->{nfm_param_name} eq "_") {
            $nfm_param_name = $p->{dm_param_name};
        } else {
            $nfm_param_name = $p->{nfm_param_name};
        }
        $param_string = sprintf("{%s, \"%s\", %s, %s, \"%s\", %s}, ",
            $p->{dm_param_type},
            $p->{dm_param_name},
            $p->{nfm_param_type},
            $p->{nfm_param_subtype},
            $nfm_param_name,
            $p->{vmapper_name});
        $params_string = $params_string . $param_string;
    }

    # if num_index is smaller than 2, fill the remaining entry with default empty value.
    for (my $i=$num_index; $i<2; $i+=1) {
        $param_string = sprintf("{MPT_STRING, \"\", json_type_string, json_type_null, \"\", NULL},");
        $params_string = $params_string . $param_string;
    }

    print $fh "\t{\n\t\t";
    $index_string = sprintf("\"%-20s\", \"%-20s\", %u, {%u, {%s}},",
                            ${$this}{mdm_obj_path},
                            ${$this}{nfm_obj_path},
                            ${$this}{mdm_oid},
                            $num_index,
                            $params_string);
    print $fh $index_string; 
    print $fh "\n\t},\n";
}

1;
