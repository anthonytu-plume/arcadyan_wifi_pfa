#!/usr/bin/perl -w
#/***********************************************************************
# *
# *  Copyright (c) 2024 Broadcom
# *  All Rights Reserved
# *
#<:label-BRCM:2024:proprietary:standard
#
#  This program is the proprietary software of Broadcom and/or its
#  licensors, and may only be used, duplicated, modified or distributed pursuant
#  to the terms and conditions of a separate, written license agreement executed
#  between you and Broadcom (an "Authorized License").  Except as set forth in
#  an Authorized License, Broadcom grants no license (express or implied), right
#  to use, or waiver of any kind with respect to the Software, and Broadcom
#  expressly reserves all rights in and to the Software and all intellectual
#  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
#  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
#  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
#
#  Except as expressly set forth in the Authorized License,
#
#  1. This program, including its structure, sequence and organization,
#     constitutes the valuable trade secrets of Broadcom, and you shall use
#     all reasonable efforts to protect the confidentiality thereof, and to
#     use this information only in connection with your use of Broadcom
#     integrated circuit products.
#
#  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
#     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
#     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
#     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
#     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
#     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
#     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
#     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
#     PERFORMANCE OF THE SOFTWARE.
#
#  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
#     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
#     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
#     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
#     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
#     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
#     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
#     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
#     LIMITED REMEDY.
# :>


#
# This script reads data model files for WiFi configurations.
# It then generates various .h and .c files that represent the mapping tables
# between wifi data model parameters and the nvram configurations in c.
#
# Usage: See the usage function at the bottom of this file.
#
#

use strict;
use FindBin qw($Bin);
use lib "$Bin";
use NfmDmMappingNode;
use KeyParamNode;
use DmParser;


###########################################################################
#
# This first section contains helper functions.
#
###########################################################################

my $spreadsheet1Done = 0;
my %oidToNameHash;

my $value_mapping_table = "gen_value_mapping.c";
my $value_mapping_table_header = "gen_value_mapping.h";

#
# If no short object name was supplied, then
# just clean up the fully qualified (generic) object name
# and make that the MDMOBJID_name
#
sub convert_fullyQualifiedObjectName {
    my $name = $_[0];

#    print "Converting $name\n";

# get rid of trailing dot
    $name =~ s/\.$//;

# get rid of trailing instance id specifier
    $name =~ s/\.\{i\}$//;

# convert all dots ('.') or instance specifiers
# ('.{i}.') into underscores ('_')
    $name =~ s/\.\{i\}\./_/g;
    $name =~ s/\./_/g;

# convert all letters to upper case
    $name =~ tr/[a-z]/[A-Z]/;

# if there is a _INTERNETGATEWAYDEVICE_ in the middle
# of the object name, delete it.  Its redundant.
    $name =~ s/INTERNETGATEWAYDEVICE_//;

    return $name;
}



#
# Convert a short object name from the Data Model spreadsheet
# to the "all caps with underscore separator" form.
#
sub convert_shortObjectName {
    my $name = $_[0];
    my ($line, $nextWord, $restOfLine);

#
# Strip the trailing word "Object".  All of our abbreviated
# object names end with object.
#
    $name =~ s/Object$//;

#
# check for special case where the entire abbreviated name
# is all caps, e.g. IGD.  If so, just return that.
#
    if (!($name =~ /[a-z]+/)) {
        return $name;
    }

#
# Check for word that starts with multiple capitol letters,
# e.g. PPPLinkConfig
# The first ([A-Z]) should be (^[A-Z]) to force the match to the
# beginning of the shortObjectName.  Without the ^, we will match capital
# letters in the middle of shortObjectNames, such as VoiceLineCLIR.
# But fixing the pattern now would require changes to existing object
# names.  The workaround is to avoid multiple consecutive capital letters
# especially in the middle of the shortObjectName.
#

    $name =~ /([A-Z])([A-Z]+)([A-Z])([\w]*)/;

    if (defined($2)) {
#        print "Multi cap found, 3=$3 restOfLine=$4\n";
        $line = $1 . $2;
        $restOfLine = $3 . $4;
    } else
    {
        $line = "";
        $restOfLine = $name;
    }

#    print "After all caps processing, $line <-> $restOfLine\n";

    while (!($restOfLine =~ /^[A-Z][a-z0-9]*$/)) {
        $restOfLine =~ /([A-Z][a-z0-9]*)([A-Z][\w\d]*)/;
        $nextWord = $1;
        $restOfLine = $2;

#        print "nextWord=$nextWord restOfLine=$restOfLine\n";

        $nextWord =~ tr/[a-z]/[A-Z]/;
        if ($line eq "") {
            $line = $nextWord;
        } else {
            $line = $line . "_" . $nextWord;
        }

#        print "line is now $line\n";
#        print "restOfLine = $restOfLine\n";
    }


# this is the last word
#    print "last word $restOfLine\n";

    $restOfLine =~ tr/[a-z]/[A-Z]/;
    if ($line eq "") {
        $line = $restOfLine;
    } else
    {
        $line = $line . "_" . $restOfLine;
    }

    return $line;
}


sub convert_vmapper_name {
    my $vmapper = shift;
    my $vmapper_name;

    $vmapper_name = "value_mapper_".uc($vmapper);

    return $vmapper_name;
}

#
# Open a filehandle and return a reference to it.
# This is useful when we want to output the MDM tree to multiple files.
# See Chapter 2, page 51, of Programming Perl
#
sub open_filehandle_for_output
{
    my $filename = $_[0];
    my $overWriteFilename = ">" . $filename;
    local *FH;

    open (FH, $overWriteFilename) || die "Could not open $filename";

    return *FH;
}

sub open_filehandle_for_input
{
    my $filename = $_[0];
    local *FH;

    open (FH, $filename) || die "Could not open $filename";

    return *FH;
}

#
# Take the type string from the MDM spreadsheet and transform it
# to a MdmParamTypes enumeration.
sub fixupMdmParamType {
    my $type = shift;

    if ($type eq "string") {
        return "MPT_STRING";
    } elsif ($type eq "int") {
        return "MPT_INTEGER";
    } elsif ($type eq "unsignedInt") {
        return "MPT_UNSIGNED_INTEGER";
    } elsif ($type eq "long")
    {
        return "MPT_LONG64";
    } elsif ($type eq "unsignedLong") {
        return "MPT_UNSIGNED_LONG64";
    } elsif ($type eq "boolean") {
        return "MPT_BOOLEAN";
    } elsif ($type eq "dateTime" || $type eq "DateTime") {
        return "MPT_DATE_TIME";
    } elsif ($type eq "base64") {
        return "MPT_BASE64";
    } elsif ($type eq "hexBinary") {
        return "MPT_HEX_BINARY";
    } elsif ($type eq "UUID") {
        return "MPT_UUID";
    } elsif ($type eq "IPAddress") {
        return "MPT_IP_ADDR";
    } elsif ($type eq "MACAddress") {
        return "MPT_MAC_ADDR";
    } elsif ($type eq "StatsCounter32") {
        return "MPT_STATS_COUNTER32";
    } elsif ($type eq "StatsCounter64") {
        return "MPT_STATS_COUNTER64";
    } else {
        die "fixupMdmParamType: Unrecognized param type $type\n";
    }
}

sub fixupWfaParamType {
    my $type = shift;

    if ($type eq "string") {
        return "json_type_string", "json_type_null";
    } elsif ($type eq "integer") {
        return "json_type_int", "json_type_null";
    } elsif ($type eq "boolean") {
        return "json_type_boolean", "json_type_null";
    } elsif ($type eq "array:integer") {
        return "json_type_array", "json_type_int";
    } elsif ($type eq "array:object") {
		return "json_type_array", "json_type_object";
	}
	elsif ($type eq "array") {
        return "json_type_array", "json_type_string";
    }
    else {
        die "fixupWfaParamType: Unrecognized param type $type\n";
    }
}

sub create_static_mapping_table  {
    my $input_ref = shift;
    my $rowHash;
    my $closePrevRow = 0;
    my $printParams=1;
    my $oid;
    my $seqOid;
    my $objName;
    my $obj_wfa;
    my $wfa_fake_list;
    my $wfa_name;
    my $wfa_type;
    my $param_path;
    my $param_name;
    my $param_type;
    my @static_mapping_table;
    my @wfa_fake_list_table;

    my $row = <$input_ref>;
    while ($row) {
        $rowHash = parse_row($row);

        if (!defined($rowHash->{type})) {
            next;
        }

        if ($rowHash->{type} =~ /object/i)
        {
            if (defined($rowHash->{oid})) {
                # object has specified its own OID, so use it and
                # make subsequent objects sequential to this one.
                $oid = $rowHash->{oid};
                $seqOid = $oid;
            } else {
                $oid = $seqOid;
            }
            $seqOid++;

            if (($rowHash->{supportLevel} ne "NotSupported") &&
                (!defined($oidToNameHash{$oid}))) {
				my $wfa_mandatory;

                $oidToNameHash{$oid} = $rowHash->{name};
                $printParams = 1;
                $obj_wfa = $rowHash->{wfa};
                $wfa_fake_list = $rowHash->{wfa_fake_list};
                if (defined($wfa_fake_list) && $wfa_fake_list eq "true") {
                    push (@wfa_fake_list_table, $obj_wfa);
                    $obj_wfa = $obj_wfa . "{i}."
                }

				$wfa_mandatory = $rowHash->{wfa_mandatory};
				if (defined($wfa_mandatory) && $wfa_mandatory eq "true") {
                    my $static_mapping;
					my $obj_wfa_type;
					my $obj_wfa_subtype;
					my $obj_mdm_path;
					my $vmapper_name;

                    ($obj_wfa_type, $obj_wfa_subtype) = fixupWfaParamType($rowHash->{wfa_type});
					$obj_mdm_path = $rowHash->{name};
                    $vmapper_name = convert_vmapper_name($rowHash->{vmapper});
                    $static_mapping = new NfmDmMappingNode($obj_wfa,
                                                           $obj_wfa_type,
                                                           $obj_wfa_subtype,
                                                           $obj_mdm_path,
                                                           $oid,
                                                           "",
                                                           "MPT_STRING",
                                                           $vmapper_name,
                                                           "D2N");
                    push (@static_mapping_table, $static_mapping);
				}
                $closePrevRow = 1;
            } else {
                # the current object is not supported, don't print out any
                # of its params.
                $printParams = 0;
                $closePrevRow = 0;
            }
        } elsif ($rowHash->{type} eq "parameter") {
            #
            ## we are dealing with a parameter node which is under
            # the current object node.
            if ($printParams == 1) {
                my $param_wfa;
                my $param_wfa_type;
                my $param_wfa_subtype;
                my $vmapper_name = "NULL";
                my $mapping_dir = "both";

                $param_path = $oidToNameHash{$oid} . $rowHash->{name};
                $param_name = $rowHash->{name};
                $param_type = fixupMdmParamType($rowHash->{paramType});
                if ($rowHash->{supportLevel} ne "NotSupported") {
                    if (defined($rowHash->{vmapper})) {
                        $vmapper_name = convert_vmapper_name($rowHash->{vmapper});
                    }

                    if (defined($rowHash->{wfa})) {
                        $param_wfa = $rowHash->{wfa};
                        ($param_wfa_type, $param_wfa_subtype) = fixupWfaParamType($rowHash->{wfa_type});
                    }

                    if (defined($rowHash->{mapping_dir})) {
						$mapping_dir = $rowHash->{mapping_dir};
                    } else {
						$mapping_dir = "both"
					}

                    if (defined($param_wfa)) {
                        my $static_mapping;
                        my $wfa;
                        if ($param_wfa eq "_") {
                            $param_wfa = $param_name;
                        }
                        $wfa = $obj_wfa . $param_wfa;
                        $static_mapping = new NfmDmMappingNode($wfa,
                                                               $param_wfa_type,
                                                               $param_wfa_subtype,
                                                               $param_path,
                                                               $oid,
                                                               $param_name,
                                                               $param_type,
                                                               $vmapper_name,
                                                               $mapping_dir);
                        push (@static_mapping_table, $static_mapping);
                    }
                }
            }
        }
    } continue {
        $row = <$input_ref>;
    }

    return (\@static_mapping_table, \@wfa_fake_list_table);
}

sub output_static_mapping_table {
    my $static_mapping_table = shift;
    my $wfa_fake_list_table = shift;
    my $output_ref = shift;

    autogen_warning($output_ref);

    print $output_ref "#include \<json-c/json_types.h>\n";
    print $output_ref "#include \"static_mapping.h\"\n";
    print $output_ref "#include \"value_mapping.h\"\n\n";
    print $output_ref "NfmDmMappingParam static_mapping_table_sorted_by_nfm_path[] =\n";
    print $output_ref "{\n";

    my @static_mapping_table_sorted_by_nfm = quick_sort_by_wfa_name(@{$static_mapping_table});

    my $href;
    # Print out the sorted mapping table
    for $href (@static_mapping_table_sorted_by_nfm) {
        $href->format_print($output_ref);
    }
    print $output_ref "};\n\n";

    print $output_ref "NfmDmMappingParam static_mapping_table_sorted_by_dm_path[] =\n";
    print $output_ref "{\n";

    my @static_mapping_table_sorted_by_dm = quick_sort_by_dm_name(@{$static_mapping_table});

    # Print out the sorted mapping table
    for $href (@static_mapping_table_sorted_by_dm) {
        $href->format_print($output_ref);
    }
    print $output_ref "};\n\n";

    # Print out the mapping table
    print $output_ref "NfmDmMappingParam static_mapping_table[] =\n";
    print $output_ref "{\n";
    for $href (@{$static_mapping_table}) {
        $href->format_print($output_ref);
    }
    print $output_ref "};\n\n";

    print $output_ref "const unsigned int static_mapping_table_size = sizeof(static_mapping_table) / sizeof(NfmDmMappingParam);\n";

    # Print out wfa fake list table
    print $output_ref "const char *wfa_fake_list_table[] =\n";
    print $output_ref "{\n";
    for $href (@{$wfa_fake_list_table}) {
        print $output_ref "\t\"" . $href . "\",\n";
        print $output_ref "\t\"" . $href . "{i}.\",\n";
    }
    print $output_ref "};\n\n";
    print $output_ref "const unsigned int wfa_fake_list_table_size = sizeof(wfa_fake_list_table) / sizeof(char *);\n";
}

sub output_dm_index_table {
    my $mapping_table = shift;
    my $output_ref = shift;
    my $href;

    print $output_ref "#include \<json-c/json_types.h>\n";
    print $output_ref "#include \"instance_mapping.h\"\n\n";
    print $output_ref "KeyParamEntry dm_key_param_table[] = \n";
    print $output_ref "{\n";

    # Print out the sorted mapping table
    for $href (@{$mapping_table}) {
        $href->format_print($output_ref);
    }
    print $output_ref "};\n\n";
    print $output_ref "const unsigned int dm_key_param_table_size = sizeof(dm_key_param_table) / sizeof(KeyParamEntry);\n";
}

sub create_index_mapping_table {
    my $input_ref = shift;
    my $rowHash;
    my $closePrevRow = 0;
    my $processParams=1;
    my $oid;
    my $seqOid;
    my $mdm_obj_path;
    my $nfm_obj_path;
    my $wfa_fake_list;
    my $mdm_oid;
    my @mdm_obj_index_table;

    my $row = <$input_ref>;
    while ($row) {
        $rowHash = parse_row($row);
        if (!defined($rowHash->{type})) {
            next;
        }
        if ($rowHash->{type} =~ /object/i)
        {
            if (defined($rowHash->{oid})) {
                # object has specified its own OID, so use it and
                # make subsequent objects sequential to this one.
                $oid = $rowHash->{oid};
                $seqOid = $oid;
            } else {
                $oid = $seqOid;
            }
            $seqOid++;

            if ($rowHash->{supportLevel} ne "NotSupported") {
                $mdm_obj_path = $rowHash->{name};
                $nfm_obj_path = $rowHash->{wfa};
                $wfa_fake_list = $rowHash->{wfa_fake_list};
                if (defined($wfa_fake_list) && $wfa_fake_list eq "true") {
                    $nfm_obj_path = $nfm_obj_path . "{i}."
                }
                $mdm_oid = $oid;
                $processParams = 1;
                $closePrevRow = 1;
            } else {
                # the current object is not supported, don't process any
                # of its params.
                $processParams = 0;
                $closePrevRow = 0;
            }
        } elsif ($rowHash->{type} eq "parameter") {
            #
            ## we are dealing with a parameter node which is under
            # the current object node.
            if ($processParams == 1) {
                if ($rowHash->{supportLevel} ne "NotSupported") {
                    if ($rowHash->{is_index} eq "true") {
                        my $key_param_entry;
                        my $mdm_param_type = fixupMdmParamType($rowHash->{paramType});
                        my $mdm_param_name = $rowHash->{name};
                        my $wfa_param_name = $rowHash->{wfa};
                        my $wfa_param_type;
                        my $wfa_param_subtype;
                        my $vmapper_name = "NULL";

                        if (defined($wfa_param_name)) {
                            ($wfa_param_type, $wfa_param_subtype) = fixupWfaParamType($rowHash->{wfa_type});
                            if (defined($rowHash->{vmapper})) {
                                $vmapper_name = convert_vmapper_name($rowHash->{vmapper});
                            }
                            for my $p (@mdm_obj_index_table) {
                                if ($p->{mdm_obj_path} eq $mdm_obj_path) {
                                    $key_param_entry = $p;
                                    last;
                                }
                            }
                            if (!defined($key_param_entry)) {
                                $key_param_entry = new KeyParamNode($mdm_obj_path,
                                    $nfm_obj_path, $mdm_oid);
                                push (@mdm_obj_index_table, $key_param_entry);
                            }
                            $key_param_entry->add_key_pair($mdm_param_type,
                                                           $mdm_param_name,
                                                           $wfa_param_name,
                                                           $wfa_param_type,
                                                           $wfa_param_subtype,
                                                           $vmapper_name);
                        }
                    }
                }
            }
        }
    } continue {
        $row = <$input_ref>;
    }
    return \@mdm_obj_index_table;
}

sub quick_sort_by_wfa_name {
    my @list = @_;

    if ( scalar @list <= 1 ) {
        return (@list);
    }

    my $pivot   = shift @list;

    my @less    = grep($_->{wfa_name} lt $pivot->{wfa_name}, @list);
    my @greater = grep($_->{wfa_name} ge $pivot->{wfa_name}, @list);

    return (quick_sort_by_wfa_name(@less), $pivot, quick_sort_by_wfa_name(@greater));
}

sub quick_sort_by_dm_name {
    my @list = @_;

    if ( scalar @list <= 1 ) {
        return (@list);
    }

    my $pivot   = shift @list;

    my @less    = grep($_->{pv_path} lt $pivot->{pv_path}, @list);
    my @greater = grep($_->{pv_path} ge $pivot->{pv_path}, @list);

    return (quick_sort_by_dm_name(@less), $pivot, quick_sort_by_dm_name(@greater));
}

sub autogen_warning {
    my $fileRef = shift;

    print $fileRef "/*\n";
    print $fileRef " * This file is automatically generated from the data-model spreadsheet.\n";
    print $fileRef " * Do not modify this file directly - You will lose all your changes the\n";
    print $fileRef " * next time this file is generated!\n";
    print $fileRef " */\n\n\n";
}


###########################################################################
#
# Begin of main
#
###########################################################################

sub usage {
    print "Usage: generate_from_dm.pl <command> <DMFILE> <path_to_CommEngine_dir>\n";
    print "command is one of: smap, imap, vmap\n";
}

use Getopt::Long;
my %args;
GetOptions(\%args,
           "action=s",
           "in=s",
           "out=s",
) or die "Invalid arguments!";
die "Missing -action!" unless $args{action};
die "Missing -in!" unless $args{in};
die "Missing -out!" unless $args{out};


if ($args{action} eq "smap") {
    my $wifi_datamodel = $args{in};
    my $target_file = $args{out};
    my $input_ref;
    my $output_ref;

    $input_ref = open_filehandle_for_input("$wifi_datamodel");
    $output_ref = open_filehandle_for_output("$target_file");

    my ($static_mapping_table, $wfa_fake_list_table) = create_static_mapping_table($input_ref);
    output_static_mapping_table($static_mapping_table, $wfa_fake_list_table, $output_ref);
    close $input_ref;
    close $output_ref;
} elsif ($args{action} eq "imap") {
    my $wifi_datamodel = $args{in};
    my $target_file = $args{out};
    my $input_ref;
    my $output_ref;

    $input_ref = open_filehandle_for_input("$wifi_datamodel");
    $output_ref = open_filehandle_for_output("$target_file");

    my $dm_index_table = create_index_mapping_table($input_ref);
    autogen_warning($output_ref);

    output_dm_index_table($dm_index_table, $output_ref);
    close $input_ref;
    close $output_ref;
} else {
    usage();
    die "unrecognized command";
}

