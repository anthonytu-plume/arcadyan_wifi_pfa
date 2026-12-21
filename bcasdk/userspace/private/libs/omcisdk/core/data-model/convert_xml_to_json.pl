#!/usr/bin/env perl

=head1 NAME

convert_xml_to_json.pl - Convert OMCI Data Model XML to JSON format

=head1 SYNOPSIS

    convert_xml_to_json.pl [options] [xml_file] [header_file] [json_file] [schema_file]

=head1 DESCRIPTION

Converts Data Model XML files (cms-dm-gpon.xml) to JSON format for the OMCI SDK.
Handles table attributes and extracts tableEntryParameterName from table objects.

Portions of this code may have been modified by generative ai.

=head1 OPTIONS

=over 4

=item B<--xml>=FILE

XML input file (default: ../data-model/cms-dm-gpon.xml)

=item B<--header>=FILE

C header file (default: ../../cmninc/omcime_defs.h)

=item B<--json>=FILE

JSON output file (default: omci_me_data.json)

=item B<--schema>=FILE

JSON schema file for validation (default: omci_me_schema.json)

=item B<--category>=NAME

Category name for the JSON output (default: AllManagedEntities)

=item B<--validate>

Run validation after conversion (disabled by default, as manual fields are required)

=item B<--verbose>

Enable verbose output

=item B<--help>

Show this help message

=back

=head1 EXAMPLES

    # Using positional arguments
    ./convert_xml_to_json.pl ../data-model/cms-dm-gpon.xml \\
        ../../cmninc/omcime_defs.h output.json

    # Using named arguments
    ./convert_xml_to_json.pl --xml=../data-model/cms-dm-gpon.xml \\
        --json=output.json --verbose

=cut

use strict;
use warnings;
use v5.20;  # Require Perl 5.20+ for hash order preservation
use JSON::PP qw();
use Getopt::Long qw(:config no_ignore_case bundling);
use File::Basename qw(basename);
use Carp qw(croak);

# ============================================================================
# Constants
# ============================================================================

use constant {
    VERSION => '1.0.0',
    JSON_VERSION => '1.0',

    # ME Class constants
    ME_CLASS_ONUG => 256,

    # Size thresholds
    SIZE_UINT8_MAX => 255,
    SIZE_UINT16_MAX => 65535,
    SIZE_UINT32_MAX => 4294967295,

    # Default sizes
    DEFAULT_SIZE_BOOLEAN => 1,
    DEFAULT_SIZE_HEXBINARY => 1,
    DEFAULT_SIZE_UNSIGNEDINT => 4,
    DEFAULT_SIZE_INT => 4,
    DEFAULT_SIZE_UNSIGNEDLONG => 8,
    DEFAULT_SIZE_STRING => 1,
    DEFAULT_SIZE_FALLBACK => 1,

    # Exit codes
    EXIT_SUCCESS => 0,
    EXIT_ERROR => 1,
    EXIT_VALIDATION_WARNING => 0,  # Validation failure is a warning, not error
};

# Compiled regex patterns for efficiency
my $RE_OBJECT_TAG = qr/<object\s+/;
my $RE_OBJECT_END = qr/<\/object>/;
my $RE_PARAMETER_TAG = qr/<parameter\s+name="([^"]+)"/;
my $RE_ME_CLASS_PATTERN = qr/ME Class value (\d+)/;
my $RE_TABLE_OBJECT_PATTERN = qr/\.G_988\.[^.]+\.([^.]+)\.\{i\}\.([^.]+)\.\{i\}\./;
my $RE_ME_OBJECT_PATTERN = qr/\.G_988\.([^.]+)\.([^.]+)\.\{i\}\./;

# ============================================================================
# Global Variables
# ============================================================================

my @me_list;
my %table_objects;         # Map: "parentME.tableAttrName" -> { objectName, entryAttributeName }
my %me_info_from_header;   # Map: meClass -> {name, flags, nbrInstancesUpload, parent}

# ============================================================================
# Main Program
# ============================================================================

sub main {
    # Parse command line options
    my %opts = parse_command_line();

    # Validate dependencies
    check_dependencies();

    # Display progress
    print_verbose(\%opts, "Converting $opts{xml_file} to $opts{json_file}...");
    print_verbose(\%opts, "Using C header: $opts{header_file}");

    # Parse input files
    parse_header_file_if_exists(\%opts);
    parse_table_objects($opts{xml_file}, \%opts);
    parse_me_definitions($opts{xml_file}, \%opts);

    # Generate JSON
    my $json_data = build_json_structure(\%opts);
    my ($me_count, $attr_count) = write_json_output(\%opts, $json_data);

    # Display summary
    print_summary($me_count, $attr_count, \%opts);

    # Validate output
    validate_output_if_schema_exists(\%opts);

    return EXIT_SUCCESS;
}

# ============================================================================
# Command Line Parsing
# ============================================================================

sub parse_command_line {
    # Set defaults
    my %opts = (
        xml_file    => $ARGV[0] || '../data-model/cms-dm-gpon.xml',
        header_file => $ARGV[1] || '../../cmninc/omcime_defs.h',
        json_file   => $ARGV[2] || 'omci_me_data.json',
        schema_file => $ARGV[3] || 'omci_me_schema.json',
        category    => 'AllManagedEntities',
        validate    => 0,
        verbose     => 0,
    );

    # Parse options (override positional args if provided)
    GetOptions(
        'xml=s'      => \$opts{xml_file},
        'header=s'   => \$opts{header_file},
        'json=s'     => \$opts{json_file},
        'schema=s'   => \$opts{schema_file},
        'category=s' => \$opts{category},
        'validate'   => \$opts{validate},
        'verbose'    => \$opts{verbose},
        'version'    => sub { print_version(); exit EXIT_SUCCESS; },
        'help|h'     => sub { print_usage(); exit EXIT_SUCCESS; },
    ) or die "Error parsing options. Use --help for usage information.\n";

    return %opts;
}

sub print_version {
    print basename($0) . " version " . VERSION . "\n";
}

sub print_usage {
    print <<"END_USAGE";
Usage: $0 [options] [xml_file] [header_file] [json_file] [schema_file]

Options:
  --xml=FILE      XML input file (default: ../data-model/cms-dm-gpon.xml)
  --header=FILE   C header file (default: ../../cmninc/omcime_defs.h)
  --json=FILE     JSON output file (default: omci_me_data.json)
  --schema=FILE   JSON schema file for validation (default: omci_me_schema.json)
  --category=NAME Category name for JSON output (default: AllManagedEntities)
  --validate      Run validation after conversion (disabled by default)
  --verbose       Enable verbose output
  --version       Show version information
  --help, -h      Show this help message

Examples:
  # Using positional arguments
  $0 ../data-model/cms-dm-gpon.xml ../../cmninc/omcime_defs.h output.json

  # Using named arguments
  $0 --xml=../data-model/cms-dm-gpon.xml --json=output.json --verbose

  # Specify custom category
  $0 --xml=input.xml --json=output.json --category=CustomServices

For more information, see the documentation with: perldoc $0
END_USAGE
}

# ============================================================================
# Dependency Checking
# ============================================================================

sub check_dependencies {
    # Check for jq command (used for JSON reordering)
    my $jq_check = `which jq 2>/dev/null`;
    if ($? != 0 || !$jq_check) {
        warn "Warning: 'jq' command not found. JSON field ordering may not be preserved.\n";
        warn "Install jq with: sudo apt-get install jq (or equivalent for your OS)\n";
    }
    return 1;
}

# ============================================================================
# Helper Functions
# ============================================================================

sub print_verbose {
    my ($opts, $message) = @_;
    print "  $message\n" if $opts->{verbose};
}

sub get_iso_timestamp {
    my ($sec, $min, $hour, $mday, $mon, $year) = gmtime(time);
    return sprintf("%04d-%02d-%02dT%02d:%02d:%02dZ",
                   $year + 1900, $mon + 1, $mday, $hour, $min, $sec);
}

sub convert_oid_to_name {
    my ($oid) = @_;

    # Direct mapping for common parent OIDs
    my %parent_map = (
        'EQUIPMENT_MANAGEMENT'    => 'EquipmentManagement',
        'LAYER2_DATA_SERVICES'    => 'Layer2DataServices',
        'LAYER3_DATA_SERVICES'    => 'Layer3DataServices',
        'ETHERNET_SERVICES'       => 'EthernetServices',
        'VOICE_SERVICES'          => 'VoiceServices',
        'MOCA_SERVICES'           => 'MocaServices',
        'GENERAL'                 => 'General',
        'MISCELLANEOUS_SERVICES'  => 'MiscellaneousServices',
        'ANI_MANAGEMENT'          => 'AniManagement',
        'TRAFFIC_MANAGEMENT'      => 'TrafficManagement',
        'TWDMTDM'                 => 'TWDMTDM',
    );

    return $parent_map{$oid} if exists $parent_map{$oid};

    # Fallback: Convert EQUIPMENT_MANAGEMENT -> EquipmentManagement
    my $name = $oid;
    $name =~ s/_([a-z])/\u$1/g;
    $name =~ s/^([a-z])/\u$1/;
    return $name;
}

sub calculate_attribute_size {
    my ($param) = @_;

    # Size calculation priority: maxLength > maxValue > type defaults
    if (defined $param->{maxLength}) {
        return $param->{maxLength};
    }

    if (defined $param->{maxValue}) {
        my $max = $param->{maxValue};
        return 1 if $max <= SIZE_UINT8_MAX;
        return 2 if $max <= SIZE_UINT16_MAX;
        return 4 if $max <= SIZE_UINT32_MAX;
        return 8;  # 64-bit
    }

    # Type-based defaults
    my $type = $param->{type} // '';
    return DEFAULT_SIZE_BOOLEAN     if $type eq 'boolean';
    return DEFAULT_SIZE_UNSIGNEDINT if $type eq 'unsignedInt';
    return DEFAULT_SIZE_INT         if $type eq 'int';
    return DEFAULT_SIZE_UNSIGNEDLONG if $type eq 'unsignedLong';
    return $param->{maxLength} // DEFAULT_SIZE_HEXBINARY if $type eq 'hexBinary';
    return $param->{maxLength} // DEFAULT_SIZE_STRING    if $type eq 'string';

    return DEFAULT_SIZE_FALLBACK;
}

# ============================================================================
# Header File Parsing
# ============================================================================

sub parse_header_file_if_exists {
    my ($opts) = @_;

    unless (-f $opts->{header_file}) {
        print_verbose($opts, "Warning: Header file $opts->{header_file} not found, using XML only");
        return;
    }

    parse_header_file($opts->{header_file});
    my $count = scalar(keys %me_info_from_header);
    print_verbose($opts, "Loaded $count ME definitions from header");
}

sub parse_header_file {
    my ($header_file) = @_;

    open my $fh, '<', $header_file
        or croak "Cannot read header file $header_file: $!";

    my $in_me_info = 0;
    my %current = ();

    while (my $line = <$fh>) {
        # Look for ME entries: [309] = {.name = "MulticastOperationsProfile",
        if ($line =~ /^\s*\[(\d+)\]\s*=\s*\{\.name\s*=\s*"([^"]+)"/) {
            %current = (
                me_class     => $1,
                name         => $2,
                flags        => [],
                nbr_upload   => -1,
                parent       => '',
            );
            $in_me_info = 1;
            next;
        }

        next unless $in_me_info;

        # Extract flags
        push @{$current{flags}}, 'DYNAMIC'    if $line =~ /OMCI_ME_FLAG_DYNAMIC/;
        push @{$current{flags}}, 'ONU'        if $line =~ /OMCI_ME_FLAG_ONU/;
        push @{$current{flags}}, 'OLT'        if $line =~ /OMCI_ME_FLAG_OLT/;
        push @{$current{flags}}, 'MIB_UPLOAD' if $line =~ /OMCI_ME_FLAG_MIB_UPLOAD/;

        # Extract nbrInstancesUpload
        if ($line =~ /\.nbrInstancesUpload\s*=\s*(-?\d+)/) {
            $current{nbr_upload} = int($1);
        }

        # Extract and convert parent
        if ($line =~ /\.parentMdmOid\s*=\s*MDMOID_([A-Z_]+)/) {
            $current{parent} = convert_oid_to_name($1);
        }

        # End of entry
        if ($line =~ /\},?\s*$/) {
            if ($current{me_class} && $current{name}) {
                $me_info_from_header{$current{me_class}} = {
                    name              => $current{name},
                    flags             => $current{flags},
                    nbrInstancesUpload => $current{nbr_upload},
                    parent            => $current{parent},
                };
            }
            $in_me_info = 0;
            %current = ();
        }
    }

    close $fh;
}

# ============================================================================
# XML Parsing - Table Objects (First Pass)
# ============================================================================

sub parse_table_objects {
    my ($xml_file, $opts) = @_;

    open my $fh, '<', $xml_file
        or croak "Cannot read XML file $xml_file: $!";

    my $in_table_object = 0;
    my $table_object_path = '';
    my $found_managed_entity_id = 0;

    while (my $line = <$fh>) {
        # Handle multi-line object tags
        if ($line =~ $RE_OBJECT_TAG) {
            my $obj_line = read_complete_tag($fh, $line);

            # Check if this is a table object
            if ($obj_line =~ /name="([^"]+)"/) {
                my $object_name = $1;

                # Pattern: ...{meName}.{i}.{tableAttrName}.{i}.
                if ($object_name =~ $RE_TABLE_OBJECT_PATTERN) {
                    my ($me_name, $table_attr_name) = ($1, $2);
                    $table_object_path = "$me_name.$table_attr_name";
                    $in_table_object = 1;
                    $found_managed_entity_id = 0;
                    # Store shortObjectName for tableObject.name (e.g. MacFilterTableObject)
                    my $short_obj_name = $1 if $obj_line =~ /shortObjectName="([^"]+)"/;
                    $table_objects{$table_object_path} = {
                        objectName         => $short_obj_name || "${table_attr_name}Object",
                        entryAttributeName => undef,
                    };

                    print_verbose($opts, "Found table object: $table_object_path");
                    next;
                }
            }
            next;
        }

        # Collect entry parameter name from table object
        if ($in_table_object && $line =~ $RE_PARAMETER_TAG) {
            my $param_name = $1;

            if ($param_name eq 'ManagedEntityId') {
                $found_managed_entity_id = 1;
            } elsif ($found_managed_entity_id) {
                # First parameter after ManagedEntityId
                $table_objects{$table_object_path}{entryAttributeName} = $param_name;
                print_verbose($opts, "  Entry parameter: $param_name");
                $in_table_object = 0;
            }
        }

        # Reset on end of object
        if ($line =~ $RE_OBJECT_END || ($line =~ $RE_OBJECT_TAG && $in_table_object)) {
            $in_table_object = 0;
        }
    }

    close $fh;
}

# ============================================================================
# XML Parsing - ME Definitions (Second Pass)
# ============================================================================

sub parse_me_definitions {
    my ($xml_file, $opts) = @_;

    open my $fh, '<', $xml_file
        or croak "Cannot read XML file $xml_file: $!";

    my %state = (
        in_me_object => 0,
        me_class     => '',
        me_name      => '',
        parent_name  => '',
        description  => '',
        flags        => [],
        nbr_instances_upload => -1,
        attributes   => [],
    );

    while (my $line = <$fh>) {
        if ($line =~ $RE_OBJECT_TAG) {
            my $obj_line = read_complete_tag($fh, $line);
            process_object_tag($fh, $obj_line, \%state, $opts);
            next;
        }

        if ($state{in_me_object} && $line =~ $RE_PARAMETER_TAG) {
            process_parameter($fh, $line, \%state, $opts);
        }

        # Check for end of file - finalize last ME
        if (eof($fh) && $state{in_me_object}) {
            finalize_me(\%state, $opts);
        }
    }

    close $fh;
}

sub process_object_tag {
    my ($fh, $obj_line, $state, $opts) = @_;

    my ($is_table_object, $is_me_object, $me_class) = classify_object($fh, $obj_line);

    # Finalize previous ME if starting a new object
    if (($is_table_object || $is_me_object || $obj_line =~ $RE_OBJECT_TAG)
        && $state->{in_me_object}
        && !$is_me_object) {
        finalize_me($state, $opts);
    }

    # Skip non-ME objects
    return if $is_table_object || (!$is_me_object && $obj_line =~ $RE_OBJECT_TAG);

    # Process ME object
    if ($is_me_object) {
        finalize_me($state, $opts) if $state->{in_me_object};
        initialize_me($obj_line, $me_class, $state, $opts);
        # Read ME-level description (next line after object tag, e.g. "Clause 9.3.6, ME Class value 49.")
        my $next_line = <$fh>;
        if (defined $next_line && $next_line =~ /<description[^>]*>([^<]+)</) {
            $state->{description} = $1;
            $state->{description} =~ s/^\s+|\s+$//g;
        }
        # line consumed; main loop will not see it
    }
}

sub classify_object {
    my ($fh, $obj_line) = @_;

    my $is_table_object = 0;
    my $is_me_object = 0;
    my $me_class = '';

    # Check if table object
    if ($obj_line =~ /name="([^"]+)"/) {
        $is_table_object = 1 if $1 =~ $RE_TABLE_OBJECT_PATTERN;
    }

    # Check if ME object
    if ($obj_line =~ /meClass="([^"]+)"/) {
        $is_me_object = 1;
        $me_class = $1;
    } elsif ($obj_line =~ /specSource="G_988"/ && $obj_line =~ /\.G_988\./) {
        # Check description for ME Class value
        my $pos = tell($fh);
        my $next_line = <$fh>;
        if (defined $next_line && $next_line =~ $RE_ME_CLASS_PATTERN) {
            $is_me_object = 1;
            $me_class = $1;
        }
        seek($fh, $pos, 0) if defined $next_line;  # Restore position
    }

    return ($is_table_object, $is_me_object, $me_class);
}

sub initialize_me {
    my ($obj_line, $me_class, $state, $opts) = @_;

    $state->{me_class} = $me_class;
    $state->{in_me_object} = 1;
    $state->{attributes} = [];
    $state->{description} = '';

    # Extract ME name and parent
    extract_me_info($obj_line, $state);

    # Override with header info if available
    if (exists $me_info_from_header{$me_class}) {
        my $header_info = $me_info_from_header{$me_class};
        $state->{me_name}              = $header_info->{name}              if $header_info->{name};
        $state->{flags}                = $header_info->{flags}             if $header_info->{flags};
        $state->{nbr_instances_upload} = $header_info->{nbrInstancesUpload}
            if defined $header_info->{nbrInstancesUpload};
        $state->{parent_name}          = $header_info->{parent}            if $header_info->{parent};
        print_verbose($opts, "Using header info for ME $me_class: $state->{me_name}");
    } else {
        extract_flags_from_xml($obj_line, $state);
    }

    print_verbose($opts, "Parsing ME: $state->{me_name} (class $me_class)");
}

sub extract_me_info {
    my ($obj_line, $state) = @_;

    my $me_object_name = '';
    if ($obj_line =~ /name="([^"]+)"/) {
        $me_object_name = $1;
    }

    # Extract parent from path
    if ($me_object_name =~ $RE_ME_OBJECT_PATTERN) {
        $state->{parent_name} = $1;
    }

    # Extract ME name from shortObjectName
    if ($obj_line =~ /shortObjectName="([^"]+)"/) {
        my $short_name = $1;
        $state->{me_name} = ($short_name =~ /^(.+)Object$/) ? $1 : $short_name;
    } elsif ($me_object_name =~ $RE_ME_OBJECT_PATTERN) {
        # Fallback: use path name
        $state->{me_name} = $2;
        $state->{me_name} =~ s/_([a-z])/\u$1/g;
        $state->{me_name} =~ s/^([a-z])/\u$1/;
    }
}

sub extract_flags_from_xml {
    my ($obj_line, $state) = @_;

    my @flags = ();
    push @flags, 'DYNAMIC'    if $obj_line =~ /supportLevel="DynamicInstances"/;
    push @flags, 'ONU'        if $obj_line =~ /meCreatedByOnu="true"/;
    push @flags, 'OLT'        if $obj_line =~ /meCreatedByOnu="false"/;
    push @flags, 'MIB_UPLOAD' if $obj_line =~ /meMibUpload="true"/;

    $state->{flags} = \@flags;
    $state->{nbr_instances_upload} = -1;
}

sub process_parameter {
    my ($fh, $line, $state, $opts) = @_;

    return if $line =~ $RE_PARAMETER_TAG && $1 eq 'ManagedEntityId';

    my $param = extract_parameter_attributes($line);
    return unless $param->{name};

    # Read description if parameter is self-closing
    if ($line =~ /\/>/) {
        my $desc_line = <$fh>;
        if (defined $desc_line && $desc_line =~ /<description[^>]*>([^<]+)</) {
            $param->{description} = $1;
            $param->{description} =~ s/^\s+|\s+$//g;
        }

        finalize_parameter($param, $state, $opts);
    }
}

sub extract_parameter_attributes {
    my ($line) = @_;

    my %param;

    $param{name}         = $1 if $line =~ /name="([^"]+)"/;
    $param{type}         = $1 if $line =~ /type="([^"]+)"/;
    $param{supportLevel} = $1 if $line =~ /supportLevel="([^"]+)"/;
    $param{mo}           = $1 if $line =~ /MO="([^"]+)"/;
    $param{defaultValue} = $1 if $line =~ /defaultValue="([^"]+)"/;

    # Boolean attributes
    $param{supported}   = JSON::PP::true if $line =~ /supported="true"/;
    $param{setByCreate} = JSON::PP::true if $line =~ /setByCreate="true"/;
    $param{isTableAttr} = JSON::PP::true if $line =~ /isTableAttr="true"/;
    $param{uploadSkip}  = JSON::PP::true if $line =~ /uploadSkip="true"/;

    # Numeric attributes
    $param{minValue}  = int($1) if $line =~ /minValue="([^"]+)"/;
    $param{maxValue}  = int($1) if $line =~ /maxValue="([^"]+)"/;
    $param{maxLength} = int($1) if $line =~ /maxLength="([^"]+)"/;

    return \%param;
}

sub finalize_parameter {
    my ($param, $state, $opts) = @_;

    # Calculate size
    $param->{size} = calculate_attribute_size($param);

    # Format maxValue as hex string if greater than 255
    if (defined $param->{maxValue}) {
        my $max_val = $param->{maxValue};
        if ($max_val > 255) {
            # Format as hex string for values > 255
            if ($max_val == 65535) {
                $param->{maxValue} = '0xFFFF';
            } elsif ($max_val == 4294967295) {
                $param->{maxValue} = '0xFFFFFFFF';
            } elsif ($max_val > 4294967295) {
                $param->{maxValue} = '0xFFFFFFFFFFFFFFFF';
            } else {
                # For other values, format as hex
                $param->{maxValue} = sprintf("0x%X", $max_val);
            }
        } elsif ($max_val == 255) {
            # Format 255 as 0xFF
            $param->{maxValue} = '0xFF';
        }
        # else: keep as integer for values < 255
    }

    # Handle table attributes: infer from table_objects when XML has no isTableAttr
    my $table_key = "$state->{me_name}.$param->{name}";
    if (exists $table_objects{$table_key} && $table_objects{$table_key}{entryAttributeName}) {
        $param->{isTable} = JSON::PP::true;
        $param->{tableObject} = {
            name                => $table_objects{$table_key}{objectName},
            entryAttributeName  => $table_objects{$table_key}{entryAttributeName},
        };
        print_verbose($opts,
            "  Table attribute: $param->{name} -> $table_objects{$table_key}{entryAttributeName}");
    } elsif ($param->{isTableAttr} && $param->{supported}) {
        # XML had isTableAttr="true" but no table object mapping
        print_verbose($opts, "  Warning: Table attribute $param->{name} has no table object mapping");
    }

    push @{$state->{attributes}}, $param;
}

sub finalize_me {
    my ($state, $opts) = @_;

    return unless $state->{me_class}
               && $state->{me_name}
               && @{$state->{attributes}} > 0;

    # Create deep copy of attributes
    my @attrs_copy = map { {%{$_}} } @{$state->{attributes}};

    my %me = (
        meClass            => int($state->{me_class}),
        name               => $state->{me_name},
        parent             => $state->{parent_name},
        flags              => [@{$state->{flags}}],
        nbrInstancesUpload => $state->{nbr_instances_upload},
        attributes         => \@attrs_copy,
    );
    $me{description} = $state->{description} if $state->{description} ne '';
    # Defaults (XML does not provide these)
    $me{createdByOnu}      = JSON::PP::false;
    $me{includedInMibUpload} = JSON::PP::true;
    push @me_list, \%me;

    my $attr_count = scalar(@{$state->{attributes}});
    print_verbose($opts, "  Added ME with $attr_count attributes");

    $state->{in_me_object} = 0;
    $state->{attributes} = [];
}

sub read_complete_tag {
    my ($fh, $line) = @_;

    my $obj_line = $line;
    while ($obj_line !~ /\/>/) {
        my $next_line = <$fh>;
        last unless defined $next_line;
        $obj_line .= $next_line;
    }
    return $obj_line;
}

# ============================================================================
# JSON Generation
# ============================================================================

sub build_json_structure {
    my ($opts) = @_;
    my %seen_classes;
    my @unique_list;
    my $onu_g_me;

    # Deduplicate and separate OnuG ME
    foreach my $me (@me_list) {
        my $me_class = $me->{meClass};
        next if exists $seen_classes{$me_class};
        $seen_classes{$me_class} = 1;

        if ($me_class == ME_CLASS_ONUG) {
            $onu_g_me = $me;
        } else {
            push @unique_list, $me;
        }
    }

    # Sort by meClass and put OnuG first
    @unique_list = sort { $a->{meClass} <=> $b->{meClass} } @unique_list;
    unshift @unique_list, $onu_g_me if $onu_g_me;

    return {
        category        => $opts->{category},
        version         => JSON_VERSION,
        generatedDate   => get_iso_timestamp(),
        managedEntities => [map { convert_me_to_json($_) } @unique_list],
    };
}

sub convert_me_to_json {
    my ($me) = @_;

    my %json_me = (
        meClass    => $me->{meClass},
        name       => $me->{name},
        createdByOnu      => $me->{createdByOnu},
        includedInMibUpload => $me->{includedInMibUpload},
        attributes => [map { convert_attr_to_json($_) } @{$me->{attributes}}],
    );
    $json_me{description} = $me->{description} if defined $me->{description} && $me->{description} ne '';
    return \%json_me;
}

sub convert_attr_to_json {
    my ($attr) = @_;

    my %json_attr = (
        name         => $attr->{name},
        type         => $attr->{type},
        size         => $attr->{size},
    );

    # Optional fields in canonical order (schema / generate_from_json.py)
    for my $field (qw(
        supportLevel defaultValue mo supported setByCreate isTable tableObject
        uploadSkip minValue maxValue
    )) {
        next unless defined $attr->{$field};
        if ($field eq 'mo' && ref($attr->{mo}) eq '') {
            $json_attr{mo} = lc($attr->{mo});  # schema expects "mandatory" / "optional"
        } elsif ($field eq 'tableObject' && ref($attr->{tableObject}) eq 'HASH') {
            $json_attr{tableObject} = { %{ $attr->{tableObject} } };
        } else {
            $json_attr{$field} = $attr->{$field};
        }
    }

    return \%json_attr;
}

# ============================================================================
# JSON Output
# ============================================================================

sub write_json_output {
    my ($opts, $json_data) = @_;

    my $me_count = scalar(@{$json_data->{managedEntities}});
    my $attr_count = 0;
    foreach my $me (@{$json_data->{managedEntities}}) {
        $attr_count += scalar(@{$me->{attributes}});
    }

    # Write temporary JSON file
    my $temp_file = $opts->{json_file} . '.tmp';
    write_json_to_file($temp_file, $json_data);

    # Reorder fields with jq if available
    if (system('which jq >/dev/null 2>&1') == 0) {
        reorder_json_with_jq($temp_file, $opts->{json_file});
        unlink $temp_file or warn "Cannot remove temp file $temp_file: $!\n";
    } else {
        # Fallback: just rename temp file
        rename $temp_file, $opts->{json_file}
            or croak "Cannot rename $temp_file to $opts->{json_file}: $!";
    }

    return ($me_count, $attr_count);
}

sub write_json_to_file {
    my ($filename, $data) = @_;

    open my $fh, '>', $filename
        or croak "Cannot write $filename: $!";

    my $json = JSON::PP->new->pretty->indent->space_before->space_after;
    $json->canonical(0);  # Preserve field order
    print {$fh} $json->encode($data);

    close $fh
        or croak "Cannot close $filename: $!";
}

sub reorder_json_with_jq {
    my ($input_file, $output_file) = @_;

    my $jq_filter = q{.managedEntities[] |= (
  . as $me | {
    meClass: $me.meClass,
    name: $me.name,
    description: $me.description,
    createdByOnu: $me.createdByOnu,
    includedInMibUpload: $me.includedInMibUpload,
    attributes: ($me.attributes | map(
      . as $attr | {
        name: $attr.name,
        type: $attr.type,
        size: $attr.size,
        supportLevel: $attr.supportLevel,
        defaultValue: $attr.defaultValue,
        mo: $attr.mo,
        supported: $attr.supported,
        setByCreate: $attr.setByCreate,
        isTable: $attr.isTable,
        tableObject: $attr.tableObject,
        uploadSkip: $attr.uploadSkip,
        minValue: $attr.minValue,
        maxValue: $attr.maxValue
      } | with_entries(select(.value != null))
    ))
  }
)};

    my $cmd = qq{jq '$jq_filter' "$input_file" > "$output_file"};
    system($cmd) == 0
        or croak "jq reordering failed with exit code " . ($? >> 8);
}

# ============================================================================
# Summary and Validation
# ============================================================================

sub print_summary {
    my ($me_count, $attr_count, $opts) = @_;

    print "Conversion complete!\n";
    print "  Managed Entities: $me_count\n";
    print "  Total Attributes: $attr_count\n";
    print_verbose($opts, "Table Objects Mapped: " . scalar(keys %table_objects));

    # Print post-conversion guidance
    print "\n";
    print "=" x 70 . "\n";
    print "IMPORTANT: Manual fields required for schema compliance\n";
    print "=" x 70 . "\n";
    print "\nThe generated JSON is missing required fields from the XML source.\n";
    print "Please manually add/update the following to each ME:\n\n";
    print "  1. \"description\": \"G.988 Clause X.Y.Z - ME description\"\n";
    print "  2. \"createdByOnu\": true/false (true if ONU creates instances)\n";
    print "  3. \"includedInMibUpload\": true/false (include in MIB upload)\n";
    print "\nFor each attribute, add:\n\n";
    print "  1. \"mo\": \"mandatory\" or \"optional\" (from G.988 spec)\n";
    print "  2. \"supported\": true/false (implementation status)\n";
    print "\nExample ME structure:\n";
    print "  {\n";
    print "    \"meClass\": 256,\n";
    print "    \"name\": \"OnuG\",\n";
    print "    \"description\": \"G.988 Clause 9.2.1 - ONU-G\",\n";
    print "    \"createdByOnu\": true,\n";
    print "    \"includedInMibUpload\": true,\n";
    print "    \"attributes\": [ ... ]\n";
    print "  }\n";
    print "\nAfter adding these fields, validate with:\n";
    print "  python3 validate_schema.py $opts->{json_file}\n";
    print "=" x 70 . "\n";
}

sub validate_output_if_schema_exists {
    my ($opts) = @_;

    # Only validate if explicitly requested
    return unless $opts->{validate};
    return unless -f $opts->{schema_file};

    print "\nRunning validation (--validate flag enabled)...\n";
    print_verbose($opts, "Validating against schema: $opts->{schema_file}...");

    my $validate_cmd = qq{python3 validate_schema.py "$opts->{json_file}" "$opts->{schema_file}" 2>&1};
    my $output = `$validate_cmd`;
    my $result = $?;

    if ($result == 0) {
        print "✓ Validation successful!\n";
    } else {
        print "✗ Validation failed:\n";
        print $output;
        print "\nThis is expected if manual fields have not been added yet.\n";
        print "See the guidance above for required fields.\n";
    }
}

# ============================================================================
# Entry Point
# ============================================================================

exit main() unless caller;

__END__

=head1 DEPENDENCIES

=over 4

=item * Perl 5.20 or later

=item * JSON::PP (core module)

=item * Getopt::Long (core module)

=item * File::Basename (core module)

=item * jq command-line tool (optional, for field ordering)

=back

=head1 EXIT STATUS

Returns 0 on success, 1 on error.

=head1 SEE ALSO

L<generate_from_json.py>, L<validate_schema.py>

=cut
