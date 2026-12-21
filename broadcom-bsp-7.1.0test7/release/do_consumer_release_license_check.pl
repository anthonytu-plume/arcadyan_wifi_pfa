#!/usr/bin/perl

# Copyright (c) 2024 Broadcom Corporation
# All Rights Reserved

#
# Customers should run this script on their consumer release before releasing
# to the public.
#
# This script is based on the logic from update_license.pl
#

use strict;
use warnings;
use Getopt::Long;
use File::Find;
use File::Basename;

# force flush stdout
$| = 1;

my $showUnknownLicenses=0;
my $whitefilesfile;
my $whitedirsfile;
my $whitetarballsfile;
my $verbose=0;
my $help=0;

# Add files to do_consumer_release.metadata/whitefiles.txt instead of
# directly modifying the array in this script.
my @whitefiles;
my %whitefilesHash;  # use hash for lookups, faster and avoids regex matching problems.

# Add dirs to do_consumer_release.metadata/whitedirs.txt instead of
# directly modifying the array in this script.
my @whitedirs;

# Add tarballs to do_consumer_release.metadata/whitetarballs.txt instead of
# directly modifying the array in this script.
my @whitetarballs;

GetOptions(
    'verbose', \$verbose,
    'help', \$help,
    'showunknown', \$showUnknownLicenses,
    'whitefilesfile=s', \$whitefilesfile,
    'whitedirsfile=s', \$whitedirsfile,
    'whitetarballsfile=s', \$whitetarballsfile,
);

my $totalFiles=0;
my $scanned=0;
my $binariesSkipped=0;
my $tarballsSkipped=0;
my $hugeFilesSkipped=0;
my $errorCount=0;
my @violations;
my @unknownLicense;

#
# Example command line:
# ./do_consumer_release_license_check.pl \
#    --whitedirsfile=do_consumer_release.metadata/whitedirs.txt \
#    --whitefilesfile=do_consumer_release.metadata/whitefiles.txt \
#    --whitetarballsfile=do_consumer_release.metadata/whitetarballs.txt \
#    ~/consumer/bcm963xx
#
if ($help) {
    print "do_consumer_release_license_check [options] dir_to_scan\n";
    print "  --verbose\n";
    print "  --showunknown\n";
    print "  --whitefiles file_containing_whitelist_of_filenames\n";
    print "  --whitedirs file_containing_directories_to_skip\n";
    print "  --whitetarballs file_containing_directories_to_skip\n";
    exit(0);
}

if (!$ARGV[0]) {
  die("must specify at least one directory to scan");
}

print "\n\ndo_consumer_release_license_check starting......\n\n";

if (defined $whitefilesfile)
{
    parse_file_and_insert($whitefilesfile, \@whitefiles);
    # make mirror copy of whitefiles in hash
    %whitefilesHash = map { $_ => 1 } @whitefiles;
}
print "Whitelist files (exact name match):\n";
for ( @whitefiles ) {
    print "$_\n";
}
print "\n\n";

if (defined $whitedirsfile)
{
    parse_file_and_insert($whitedirsfile, \@whitedirs);
}
print "Whitelist dirs pattern:\n";
for ( @whitedirs ) {
    print "$_\n";
}
print "\n\n";

if (defined $whitetarballsfile)
{
    parse_file_and_insert($whitetarballsfile, \@whitetarballs);
}
print "whitetarball pattern:\n";
for ( @whitetarballs ) {
    print "$_\n";
}
print "\n\n";


print "\n======= Scanning the following files and dirs: ================\n";
my @scanTargs;  #validated files or dirs to scan
for ( @ARGV ) {
    if ( -f $_ || -d $_ ) {
        print "$_\n";
        push( @scanTargs, $_ );
    }
    else {
        print "=> $_ is not a file or dir or does not exist, skip it.\n";
        next;
    }
}
print "==========\n\n";

# Use the find command to process each file under @ARGV
find( \&find_callback_func, @scanTargs );

# print results
my $vCount = @violations;
my $uCount = @unknownLicense;

print "\n\n\n==================================================\n";
print "FINAL RESULTS\n\n";
print "Total files       : $totalFiles\n";
print "Files scanned     : $scanned\n";
print "binaries skipped  : $binariesSkipped\n";
print "tarballs skipped  : $tarballsSkipped\n";
print "huge files skipped: $hugeFilesSkipped\n";
print "\n\n";
if ( $uCount > 0 ) {
    print "Files with No or Unknown licenses: $uCount\n";
    if ( $showUnknownLicenses > 0 ) {
        print @unknownLicense;
    }
}

if ( $totalFiles == 0 ) {
    printf "No files scanned!  Probably wrong input dir.\n";
    exit (4);
}

print "\n\n";
print "license violations: $vCount\n";

if ( $vCount == 0 ) {
    print "PASS\n";
    exit (0);
}
else {
    print @violations;
    print "FAIL!! $vCount violations found!!\n";
    exit (1);
}
print "==========================================================\n\n";

sub parse_file_and_insert
{
    my ($filename, $arrayRef) = @_;

    print "parsing $filename\n";
    open my $FH, $filename or die "Could not open $filename: $!";

    while(<$FH>)  {

        # skip comment and blank lines
        if ($_ =~ /^#/) { next; }
        if ($_ =~ /^\s*$/) { next; }

        $_ =~ /^([\w\d\-\.\/]+)/;
        # print "pat=$1 \n";
        push(@$arrayRef, $1);
    }
    close $FH;
}

#
# This function contains the main logic of the script
#
sub find_callback_func {
    my $p = $_;
    my $info = "$File::Find::name ";

    # Ignore anything that is not a file.
    return unless -f $p;

    # apparently, symlinks are considered as files, so need to test for
    # them separately.
    return if -l $p;

    # $p is just the filename
    # $info is the entire path, including filename
    print "Found: $info\n" if ($verbose);
    $totalFiles++;

    # filter out whitedirs
    for ( @whitedirs ) {
        return if ($info =~ /$_/)
    }

    # filter out whitefiles
    return if ( defined $whitefilesHash{$p} );

    # All tarballs must be in the whitelist.  Any tarball not in whitelist is
    # considered an error because it might contain proprietary files.
    if ( $p =~ /\.(gz|tgz|zip|bz2|xz)$/ ) {
        # try to mach file against whitetarball patterns, and return if found
        for ( @whitetarballs ) {
            # print "matching $p against $_\n";
            if ( $p =~ $_ ) {
                $tarballsSkipped++;
                return;
            }
        }

        $info .= " ==> unknown tarball.  Run this script on contents of tarball.  if ok, add to whitetarballs.txt\n";
        push @violations, $info;
        return;
    }

    # Filter out files based on filename or extension
    return if $p =~ /\.(sh|pl|py|txt|log|pdf|config|conf|cfg|md)$/;
    return if $p =~ /\.(htm|html|js|css|png|svg|bmp|ico|ttf)$/;
    return if $p =~ /\.(bin|exe|o|a|d|so|shipped|save|o_save)$/;
    return if $p =~ /\.(arm\-relocation)$/;
    return if $p =~ /\.(patch)$/;
    return if $p =~ /Manifest.brcmoss/i;
    return if $p =~ /\.manifest$/i;
    return if $p =~ /\.yaml$/i;

    if ($p =~ /Makefile.fullsrc$/) {
        $info .= "==> not allowed in consumer release\n";
        push @violations, $info;
        return;
    }
    return if $p =~ /Makefile/;
    return if $p =~ /make.[\w]+$/;
    return if $p =~ /\.mk$/;

    # serdes_vi has a lot of these files, seems harmless
    return if $p =~ /\.(vi|job)$/;

    my @stats = stat($p);
    if ( $stats[7] > 30000000 ) {
        print "$info ==> skip huge\n" if ($verbose);
        $hugeFilesSkipped++;
        return;
    }



    # Read the file and look for a license
    print "scanning: $info\n" if ($verbose);
    $scanned++;

    open( F, "<", $p );
    my $l = '';
    my $firstLine = 1;

    while ( $l = <F> ) {
        if ( length($l) > 2000 ) {
            # A very long line, probably a binary.
            print "$info ==> skip binary (longline)\n" if ($verbose);
            $binariesSkipped++;
            return;
        }
        if ( $firstLine == 1 ) {
            # First line
            my @start = unpack( "CCCCCC", $l );
            if ( $start[0] == 0x7f ) {
                # I guess seeing a 0x7f indicates it is a binary?
                # print "file $File::Find::name starts with 0x7f -- skipping\n";
                print "$info ==> skip binary (0x7f)\n" if ($verbose);
                $binariesSkipped++;
                return;
            }
            if ( $l =~ /#!\/bin\/sh/) {
                return;
            }

            $firstLine = 0;
        }

        if ($l) {
            # Broadcom license tags
            if ( $l =~ /^(.*)<:(copyright|label)-(?:BRCM|3PIP):([\w\s,-]*):([\w\/-]+):(\w*)\s*$/ ) {
                $info .= "==> $l";
                print "$info" if ($verbose);

                if ( $l =~ /proprietary/i) {
                    push @violations, $info;
                    return;
                }
                elsif ( $l =~ /(NONE:RED)/i ) {
                    push @violations, $info;
                    return;
                }
                elsif ( $l =~ /(NONE:standard)/i ) {
                    # This means Broadcom does not assert its own license on this file.  So not proprietary and allowed to be in consumer release.
                    return;
                }
                elsif ( $l =~ /DUAL\/GPL/ ) {
                    # DUAL/GPL license is allowed to be in consumer release
                    return;
                }
                elsif ( $l =~ /GPL\/GPL/ ) {
                    # GPL/GPL license is allowed to be in consumer release
                    return;
                }
            }
            elsif ( $l =~ /proprietary software of Broadcom/i )
            {
                $info .= "==> $l";
                push @violations, $info;
                return;
            }
            elsif ( $l =~ /Broadcom Proprietary/i )
            {
                $info .= "==> $l";
                push @violations, $info;
                return;
            }
            elsif ( $l =~ /IPTag\/Proprietary/i )
            {
                $info .= "==> $l";
                push @violations, $info;
                return;
            }
            
            # The order is important: before checking for GPLv3, check for BSD-3.
            if ( $l =~ /BSD\-3/i ) {
                return;
            } elsif ( $l =~ /3\-clause BSD/i ) {
                return;
            } elsif ( $l =~ /BSD or GPL/i ) {
                return;
            }
            # check for GPLv2 or v3, which is ok since we can choose v2
            if ( $l =~ /Licensed under the GPL v2, or/ ) {
                return;
            }
            elsif ( $l =~ /GNU General Public License, version 2 or 3/ ) {
                return;
            }

            # Check for specific GPL-compatible dual licenses with copyleft-next-0.3.1
            # The "3" in "0.3.1" is a version number, not GPLv3
            if ( $l =~ /SPDX-License-Identifier:\s+GPL-2\.0-only OR copyleft-next[- ]0\.3\.1/i ) {
                return;
            }
            elsif ( $l =~ /SPDX-License-Identifier:\s+GPL-2\.0-or-later OR copyleft-next-0\.3\.1/i ) {
                return;
            }

            # Look for GPLv3, LGPLv3, and AGPLv3 tags, which are prohibited
            if ( $l =~ /License/i || $l =~ /terms/i ) {
                if ( $l =~ /GPL/ || $l =~ /General Public License/ ) {
                    if ( $l =~ /3/ ) {
                        $info .= " ==> $l (GPLv3/LGPLv3/AGPLv3)";
                        push @violations, $info;
                        return;
                    }
                }
            }

            # Look for other GPLv2, LGPLv2, and other permissive OSS licenses,
            # which are allowed.  The logic is copied from update_licenses.pl,
            # so they should be kept in sync.
            if ( $l =~ /GNU\s+(Lesser\s+)?General/i ) {
                return;
            }
            elsif ( $l =~ /SPDX-License-Identifier:\s+GPL/i ) {
                return;
            }
            elsif ( $l =~ /Licensed under (the )?\S*GPL/i ) {
                return;
            }
            elsif ( $l =~ /SPDX-License-Identifier:\s+GFDL/i ) {
                return;
            }
            elsif ( $l =~ /Permission is hereby granted for the distribution of this firmware/i ) {
                return;
            }
            elsif ( $l =~ /Permission to use, copy, modify, and.or distribute this software for any/i ) {
                return;
            }
            elsif ( $l =~ /Licensed under the Apache License/i ) {
                return;
            }
        }
    }

    $info .=  "==> no or unknown license\n";
    push @unknownLicense, $info;
}

