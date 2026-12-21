#!/usr/bin/perl
#
# generate_static_mapping.pl - Generate C mapping table from JSON schema
#
# Usage: perl generate_static_mapping.pl <mapping_json> <odl_file> <output_c> <output_h>
#
# $include targets are resolved relative to <mapping_json>'s own
# directory, e.g. schema/tr181_wifi/nvram_odl_mapping.json's includes
# resolve within schema/tr181_wifi/. Each WiFi datamodel owner (tr181-wifi,
# pwhm) has its own self-contained schema directory with a full root +
# fragment set -- selecting an owner means passing that directory's root
# file, not passing an owner parameter into this script.
#
# This script reads the NVRAM-ODL mapping JSON schema, resolves $include
# directives, flattens the tree into a sorted mapping table, and generates:
#   - gen_nvramodl_mapping.c: Static mapping table definition
#   - gen_nvramodl_mapping.h: Mapping table declaration
#
# It also parses the ODL definition files to cross-validate that every
# mapped TR-181 parameter actually exists in the data model.
#
# Copyright (c) 2026 Broadcom Corporation. All Rights Reserved.
#

use strict;
use warnings;
use JSON::PP;
use File::Basename;
use File::Spec;

# Load OdlParser from the same directory as this script
use lib dirname(__FILE__);
use OdlParser;

if (@ARGV < 4) {
    die "Usage: $0 <mapping_json> <odl_file> <output_c> <output_h>\n";
}

my ($mapping_json, $odl_file, $output_c, $output_h) = @ARGV;
my $schema_dir = dirname($mapping_json);

print "generate_static_mapping.pl\n";
print "  Input JSON:  $mapping_json\n";
print "  Input ODL:   $odl_file\n";
print "  Output C:    $output_c\n";
print "  Output H:    $output_h\n";

# "-" means no ODL is available to validate against (e.g. no git-tracked
# pwhm/mod-whm-brcm ODL yet) -- skip parsing/cross-validation rather than
# validating against the wrong schema.
my $skip_odl_validation = ($odl_file eq '-');

# ============================================================================
# Step 1: Parse ODL files to build a set of valid TR-181 parameters
# ============================================================================

my $odl;

if ($skip_odl_validation) {
    print "  ODL cross-validation: SKIPPED (no ODL file provided)\n";
} else {
    $odl = OdlParser->new();
    $odl->parse_file($odl_file);

    my $num_objects = scalar(keys %{$odl->objects()});
    my $num_params  = scalar(keys %{$odl->params()});
    print "  Parsed ODL: $num_objects objects, $num_params parameters\n";
}

# ============================================================================
# Step 2: Load JSON, resolve $include directives
# ============================================================================

sub load_json {
    my ($path) = @_;
    open(my $fh, '<', $path) or die "Cannot open $path: $!\n";
    local $/;
    my $content = <$fh>;
    close($fh);
    return decode_json($content);
}

sub resolve_tree {
    my ($node, $dir) = @_;
    return $node unless ref($node) eq 'HASH';

    # If this node has a $include, replace it with the included file's content,
    # carrying over any extra keys (e.g., _instance_resolver) from the
    # original $include node into the loaded data.
    if (exists $node->{'$include'}) {
        my $inc_file = File::Spec->catfile($dir, $node->{'$include'});
        print "  Resolving \$include: $inc_file\n";
        my $inc_data = load_json($inc_file);

        # The $include node (e.g. "Radio") may have keys besides $include,
        # such as _instance_resolver.  Copy those into the included data
        # so they are not lost when we replace the node below.
        for my $key (keys %$node) {
            next if $key eq '$include';
            $inc_data->{$key} = $node->{$key};
        }

        # Replace node with the merged included data
        $node = $inc_data;
    }

    # Mark whether this node explicitly defines its own _instance_resolver.
    # This is used by flatten_tree to decide whether to append .{i} to the
    # path -- only nodes that explicitly declare a resolver are multi-instance.
    if (exists $node->{_instance_resolver} && defined($node->{_instance_resolver})
        && $node->{_instance_resolver} ne '') {
        $node->{_is_multi_instance} = 1;
    }

    # Recurse into children (skip metadata, leaf entries, and value_mappers)
    for my $key (keys %$node) {
        next if $key =~ /^_/ || $key eq 'nvram_pattern' || $key eq 'value_mapper'
                || $key eq 'description' || $key eq 'metadata' || $key eq 'value_mappers';
        if (ref($node->{$key}) eq 'HASH' && !exists $node->{$key}{nvram_pattern}) {
            $node->{$key} = resolve_tree($node->{$key}, $dir);
        }
    }

    return $node;
}

my $root = load_json($mapping_json);
my $wifi = $root->{WiFi};
$wifi = resolve_tree($wifi, $schema_dir);

# ============================================================================
# Step 3: Flatten tree into mapping entries
# ============================================================================

sub extract_short_name {
    my ($pattern) = @_;
    # Strip prefix: "wl%d_foo" -> "foo", "wl%d[.%d]_bar" -> "bar"
    $pattern =~ s/^wl%d(?:\[\.%d\])?_//;
    return $pattern;
}

my @mappings;

sub flatten_tree {
    my ($node, $path_prefix, $inherited_resolver) = @_;

    my $resolver = $node->{_instance_resolver} // $inherited_resolver;

    for my $key (sort keys %$node) {
        next if $key =~ /^_/;
        next if $key eq '$include' || $key eq 'value_mappers';
        my $child = $node->{$key};
        next unless ref($child) eq 'HASH';

        if (exists $child->{nvram_pattern}) {
            # Leaf: parameter mapping
            my $short_name = extract_short_name($child->{nvram_pattern});
            my $vmap = $child->{value_mapper};
            my $vmap_ref = "NULL";
            $vmap_ref = "vmap_$vmap" if defined($vmap) && $vmap ne '';

            my $resolver_ref = "NULL";
            $resolver_ref = "&${resolver}" if defined($resolver) && $resolver ne '';

            push @mappings, {
                short_name        => $short_name,
                tr181_object      => "Device.$path_prefix",
                tr181_param       => $key,
                instance_resolver => $resolver_ref,
                value_mapper      => $vmap_ref,
            };
        } else {
            # Branch: sub-object.
            # If this child is explicitly marked as multi-instance
            # (i.e., it declared its own _instance_resolver), append .{i}.
            my $child_path = "${path_prefix}.${key}";
            if ($child->{_is_multi_instance}) {
                $child_path .= ".{i}";
            }
            flatten_tree($child, $child_path, $resolver);
        }
    }
}

flatten_tree($wifi, "WiFi", undef);

# Assign indices to preserve original (schema) order
for (my $i = 0; $i < @mappings; $i++) {
    $mappings[$i]->{index} = $i;
}

# Create a sorted copy for binary search (by short_name)
my @sorted_mappings = sort { $a->{short_name} cmp $b->{short_name} } @mappings;

print "  Found " . scalar(@mappings) . " mapping entries\n";

# ============================================================================
# Step 4: Cross-validate mappings against ODL definitions
# ============================================================================

my $validation_errors = 0;

unless ($skip_odl_validation) {
    for my $m (@mappings) {
        # tr181_object is "Device.WiFi.Radio.{i}" -- strip "Device." and ".{i}" for ODL lookup
        my $odl_path = $m->{tr181_object};
        $odl_path =~ s/^Device\.//;
        $odl_path =~ s/\.\{i\}//g;

        my $odl_param_path = "${odl_path}.$m->{tr181_param}";

        unless ($odl->has_param($odl_param_path)) {
            warn "  VALIDATION ERROR: $m->{tr181_object}.$m->{tr181_param} " .
                 "(nvram: $m->{short_name}) not found in ODL\n";
            $validation_errors++;
        }
    }

    if ($validation_errors > 0) {
        warn "  $validation_errors validation error(s) found -- mapped parameters missing from ODL\n";
    }

    print "  ODL cross-validation: " .
        ($validation_errors == 0 ? "PASSED" : "$validation_errors ERROR(S)") . "\n";
}

# ============================================================================
# Step 5: Collect value mapper names referenced by mappings
# ============================================================================

my %vmap_names;
for my $m (@mappings) {
    if ($m->{value_mapper} ne 'NULL') {
        my $name = $m->{value_mapper};
        $name =~ s/^vmap_//;
        $vmap_names{$name} = 1;
    }
}

# ============================================================================
# Step 6: Generate header file
# ============================================================================

open(my $hfh, '>', $output_h) or die "Cannot write $output_h: $!\n";
print $hfh <<'HEADER_TOP';
/*
 * gen_nvramodl_mapping.h - Auto-generated mapping table declaration
 *
 * THIS FILE IS AUTO-GENERATED by generate_static_mapping.pl. DO NOT EDIT.
 */

#ifndef __GEN_NVRAMODL_MAPPING_H__
#define __GEN_NVRAMODL_MAPPING_H__

#include "nvramodl_mapping.h"

/* Original mapping table (schema order) */
extern const NvramodlMapping nvramodl_mapping_table[];
extern const int nvramodl_mapping_table_size;

/* Sorted pointer array (by nvram_short_name, for binary search) */
extern const NvramodlMapping *nvramodl_mapping_sorted_by_nvram[];
extern const int nvramodl_mapping_sorted_size;

#endif /* __GEN_NVRAMODL_MAPPING_H__ */
HEADER_TOP
close($hfh);

# ============================================================================
# Step 7: Generate C file
# ============================================================================

open(my $cfh, '>', $output_c) or die "Cannot write $output_c: $!\n";
print $cfh <<'C_TOP';
/*
 * gen_nvramodl_mapping.c - Auto-generated mapping table
 *
 * THIS FILE IS AUTO-GENERATED by generate_static_mapping.pl. DO NOT EDIT.
 */

#include "gen_nvramodl_mapping.h"
#include "gen_value_mappers.h"
#include "nvramodl_instance_resolver.h"

C_TOP

print $cfh "/* Original mapping table (schema order) */\n";
print $cfh "const NvramodlMapping nvramodl_mapping_table[] = {\n";
print $cfh "    /* nvram_short_name, tr181_object, tr181_param, instance_resolver, value_mapper */\n";

for my $m (@mappings) {
    printf $cfh "    { \"%s\", \"%s\", \"%s\", %s, %s },\n",
        $m->{short_name},
        $m->{tr181_object},
        $m->{tr181_param},
        $m->{instance_resolver},
        $m->{value_mapper};
}

print $cfh "};\n\n";
print $cfh "const int nvramodl_mapping_table_size =\n";
print $cfh "    sizeof(nvramodl_mapping_table) / sizeof(nvramodl_mapping_table[0]);\n\n";

print $cfh "/* Sorted pointer array (by nvram_short_name, for binary search) */\n";
print $cfh "const NvramodlMapping *nvramodl_mapping_sorted_by_nvram[] = {\n";

for (my $i = 0; $i < @sorted_mappings; $i++) {
    my $idx = $sorted_mappings[$i]->{index};
    printf $cfh "    &nvramodl_mapping_table[%d]", $idx;
    print $cfh "," if $i < @sorted_mappings - 1;
    printf $cfh "  /* %s */\n", $sorted_mappings[$i]->{short_name};
}

print $cfh "};\n\n";
print $cfh "const int nvramodl_mapping_sorted_size =\n";
print $cfh "    sizeof(nvramodl_mapping_sorted_by_nvram) / sizeof(nvramodl_mapping_sorted_by_nvram[0]);\n";

close($cfh);

print "  Generated $output_c and $output_h\n";
exit($validation_errors > 0 ? 1 : 0);
