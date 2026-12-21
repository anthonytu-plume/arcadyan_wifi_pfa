package OdlParser;
#
# OdlParser.pm - Parse Ambiorix ODL definition files
#
# Extracts object and parameter definitions from ODL files, building
# lookup hashes that can be used for cross-validation against mapping
# schemas.
#
# ODL syntax (simplified):
#   %define { ... }
#   object Name { ... }            -- single-instance sub-object
#   object Name[] { ... }          -- multi-instance sub-object
#   select Path.To.Object { ... }  -- extends an existing object
#   [%read-only] [%volatile] [%unique] [%key] type ParamName [{ ... }];
#   include "filename.odl";
#
# Usage:
#   use OdlParser;
#   my $parser = OdlParser->new();
#   $parser->parse_file("/path/to/tr181-wifi_definition.odl");
#   my $params  = $parser->params();   # { "WiFi.Radio.Enable" => 1, ... }
#   my $objects = $parser->objects();   # { "WiFi.Radio" => 1, ... }
#
# Copyright (c) 2026 Broadcom Corporation. All Rights Reserved.
#

use strict;
use warnings;
use File::Basename;
use File::Spec;

sub new {
    my ($class, %opts) = @_;
    return bless {
        params  => {},   # "WiFi.Radio.Enable" => 1
        objects => {},   # "WiFi.Radio" => 1
        parsed  => {},   # track already-parsed files to avoid cycles
        odl_dir => $opts{odl_dir} || undef,
    }, $class;
}

# Accessors
sub params  { return $_[0]->{params}  }
sub objects { return $_[0]->{objects} }

# ------------------------------------------------------------------
# parse_file($filepath)
#   Entry point: parse an ODL file and all its includes recursively.
# ------------------------------------------------------------------
sub parse_file {
    my ($self, $filepath) = @_;

    return if $self->{parsed}{$filepath};
    $self->{parsed}{$filepath} = 1;

    # Set odl_dir from the first file parsed if not already set
    $self->{odl_dir} //= dirname($filepath);

    unless (-f $filepath) {
        warn "  WARNING: ODL file not found: $filepath\n";
        return;
    }

    open(my $fh, '<', $filepath) or die "Cannot open ODL file $filepath: $!\n";
    my $content = do { local $/; <$fh> };
    close($fh);

    # Remove C-style comments
    $content =~ s{/\*.*?\*/}{}gs;
    $content =~ s{//[^\n]*}{}g;

    # Process includes
    while ($content =~ /include\s+"([^"]+)"\s*;/g) {
        my $inc = $1;
        # Skip macro-based includes like "${plugin_definition_file}"
        next if $inc =~ /\$/;
        my $inc_path = File::Spec->catfile($self->{odl_dir}, $inc);
        $self->parse_file($inc_path);
    }

    # Parse the content to extract object/parameter structure
    $self->_parse_content($content, "");
}

# ------------------------------------------------------------------
# _parse_content($content, $context_path)
#   Find all %define blocks and process their contents.
#   Uses brace-counting instead of regex to handle arbitrary nesting.
# ------------------------------------------------------------------
sub _parse_content {
    my ($self, $content, $context_path) = @_;

    while ($content =~ /%define\s*\{/g) {
        my $start = pos($content);
        my $inner = _extract_braced_block($content, $start);
        $self->_parse_block($inner, $context_path);
    }
}

# ------------------------------------------------------------------
# _parse_block($block, $parent_path)
#   Walk through an ODL block extracting objects and parameters.
# ------------------------------------------------------------------
sub _parse_block {
    my ($self, $block, $parent_path) = @_;

    my $pos = 0;
    my $len = length($block);

    while ($pos < $len) {
        # Skip whitespace
        if (substr($block, $pos) =~ /^(\s+)/) {
            $pos += length($1);
            next;
        }

        # Match "select Path.To.Object {"
        if (substr($block, $pos) =~ /^select\s+([\w.]+)\s*\{/) {
            my $obj_path = $1;
            $pos += length($&);
            my $inner = _extract_braced_block($block, $pos);
            $pos += length($inner) + 1;  # +1 for closing brace
            $self->{objects}{$obj_path} = 1;
            $self->_parse_block($inner, $obj_path);
            next;
        }

        # Match "object Name[] {" or "object Name {"
        if (substr($block, $pos) =~ /^(?:%read-only\s+)?object\s+(\w+)\s*(\[\])?\s*\{/) {
            my $obj_name = $1;
            $pos += length($&);
            my $inner = _extract_braced_block($block, $pos);
            $pos += length($inner) + 1;
            my $obj_path = $parent_path ? "${parent_path}.${obj_name}" : $obj_name;
            $self->{objects}{$obj_path} = 1;
            $self->_parse_block($inner, $obj_path);
            next;
        }

        # Match parameter declarations:
        #   [modifiers...] type ParamName [{ ... }] ;
        # By this point we've already matched select, object, counted, on action,
        # etc., so any remaining "type Name" pattern is a parameter.
        my @odl_types = qw(bool string uint32 int32 uint64 int64 datetime double csv_string ssv_string);
        my $types_re = join('|', @odl_types);
        if (substr($block, $pos) =~ /^(?:%\w+\s+)*(?:$types_re)\s+(\w+)/) {
            my $param_name = $1;
            if ($parent_path) {
                $self->{params}{"${parent_path}.${param_name}"} = 1;
            }
            # Skip past this declaration (find the next semicolon, accounting for nested braces)
            my $rest = substr($block, $pos);
            if ($rest =~ /^[^{;]*\{/) {
                # Has a block (e.g., default, on action, etc.)
                $pos += $-[0] + length($&) - 1;
                $pos++;
                my $inner = _extract_braced_block($block, $pos);
                $pos += length($inner) + 1;
                # Skip to semicolon after closing brace
                if (substr($block, $pos) =~ /^(\s*;)/) {
                    $pos += length($1);
                }
            } elsif ($rest =~ /^[^;]*;/) {
                $pos += length($&);
            } else {
                $pos++;
            }
            next;
        }

        # Match "counted with XXX;" and register it as a parameter of the parent object
        if (substr($block, $pos) =~ /^counted\s+with\s+(\w+)\s*;/) {
            my $cnt_param = $1;
            if ($parent_path) {
                my $cnt_parent = $parent_path;
                $cnt_parent =~ s/\.[^.]+$//; # strip the last component (e.g. ".Radio")
                $self->{params}{"${cnt_parent}.${cnt_param}"} = 1;
            }
            $pos += length($&);
            next;
        }

        # Match "on action ..." or other directives -- skip
        if (substr($block, $pos) =~ /^(?:on\s+[^;]*;|entry-point\s+[^;]*;|import\s+[^;]*;|filter\s+[^;]*;)/) {
            $pos += length($&);
            next;
        }

        # Skip any other character
        $pos++;
    }
}

# ------------------------------------------------------------------
# _extract_braced_block($text, $start)
#   Extract text between braces starting at $start (after opening brace).
#   Returns the inner content (not including the closing brace).
# ------------------------------------------------------------------
sub _extract_braced_block {
    my ($text, $start) = @_;
    my $depth = 1;
    my $pos = $start;
    my $len = length($text);

    while ($pos < $len && $depth > 0) {
        my $ch = substr($text, $pos, 1);
        if ($ch eq '{') {
            $depth++;
        } elsif ($ch eq '}') {
            $depth--;
            last if $depth == 0;
        }
        $pos++;
    }

    return substr($text, $start, $pos - $start);
}

# ------------------------------------------------------------------
# has_param($path)
#   Check if a parameter path exists in the parsed ODL.
#   e.g., $parser->has_param("WiFi.Radio.Enable")
# ------------------------------------------------------------------
sub has_param {
    my ($self, $path) = @_;
    return exists $self->{params}{$path};
}

# ------------------------------------------------------------------
# has_object($path)
#   Check if an object path exists in the parsed ODL.
#   e.g., $parser->has_object("WiFi.Radio")
# ------------------------------------------------------------------
sub has_object {
    my ($self, $path) = @_;
    return exists $self->{objects}{$path};
}

1;
