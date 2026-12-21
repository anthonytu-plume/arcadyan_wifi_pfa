#!/usr/bin/perl
#
# Copyright (c) 2025 Broadcom Corporation
# All Rights Reserved
#
# Unless you and Broadcom execute a separate written software license
# agreement governing use of this software, this software is licensed
# to you under the terms of the GNU General Public License version 2
# (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
#  with the following added to such license:
#
#    As a special exception, the copyright holders of this software give
#    you permission to link this software with independent modules, and
#    to copy and distribute the resulting executable under terms of your
#    choice, provided that you also meet, for each linked independent
#    module, the terms and conditions of the license of that module.
#    An independent module is a module which is not derived from this
#    software.  The special exception does not apply to any modifications
#   of the software.
#
# Not withstanding the above, under no circumstances may you combine
# this software in any way with any other Broadcom software provided
# under a license other than the GPL, without Broadcom's express prior
# written consent.
#
# Verify that all applications in this release do not break GPL license terms.
#
# This script is based on the logic from update_license.pl
#

# use strict;
use warnings;
use Getopt::Long;
use File::Find;
use File::Basename;

$myName = $0;


# force flush stdout
$| = 1;


# We need to find the readelf app in the toolchain.
# The best practice is to specify the toolchaindir on the command line.
# However, if not specified, default to a hardcoded path (which will only work
# until we upgrade to the next version of the toolchain.)
my $defaulttoolchaindir="/opt/toolchains/crosstools-aarch64-gcc-13.2-linux-5.15-glibc-2.38-binutils-2.41";

# readelfapp is where we found the app.
my $readelfapp;


#
# The licenseHash uses the app and lib filename as the key, and the values are:
# BCMPROP : Broadcom Proprietary
# BCMDUAL : Broadcom Dual Proprietary + GPLv2
# GPL : GPLv2 or earlier (Note that GPLv3, LGPLv3, and AGPL are not allowed).
# OTHER: Other permissive Open Source License, such as LGPLv2 or earlier, MIT, BSD, etc.
#
# Note for libs, the version number after .so will be stripped out.  So libssl.so.3
# will have key=libssl.so
#
# At startup, the licenseHash is populated from a text file (do_gpl_link_check_licenses.txt)
# and by scanning Manifest.brcmoss and BcmManifest.yaml files in the source code dirs.
# Do not add data directly to licenseHash in this file.
my %licenseHash;

my %violationHash;
my %noVerdictHash;
my %separateWorkHash;
my %compliantHash;
my %unknownLicenseHash;

my $manifestdirs;
my $predefinedfile;
my $toolchaindir;
my $dumplicenses=0;
my $verbose=0;
my $brief=0;
my $strict=0;
my $help=0;

GetOptions(
    'help', \$help,
    'verbose', \$verbose,
    'brief', \$brief,
    'dumplicenses', \$dumplicenses,
    'strict', \$strict,
    'manifestdirs=s', \$manifestdirs,
    'predefinedfile=s', \$predefinedfile,
    'toolchaindir=s', \$toolchaindir,
);


#
# Example command line (from the top of the build tree):
# release/do_gpl_link_check.pl \
#    --dumplicenses \
#    --predefinedfile release/do_gpl_link_check_predefined.txt \
#    --manifestdirs userspace,packages
#    targets/963158G/fs
#
if ($help) {
    print "do_gpl_link_check.pl [options] dirs_to_scan\n";
    print "  --verbose\n";
    print "  --brief\n";
    print "  --dumplicenses\n";
    print "  --strict (fail if any apps or libs have UNKNOWN license or 0 results)\n";
    print "  --predefinedfile <file containing predefined binary to license mappings\n";
    print "  --manifestdirs <comma separated list of dirs containing manifest files>\n";
    print "  --toolchaindir <location of toolchain>\n";
    exit(0);
}

if (!$ARGV[0]) {
  die("must specify at least one directory to scan");
}

print "\n\ndo_gpl_link_check starting......\n\n";

#
# First load licenses from predefined file.
#
if (defined $predefinedfile)
{
    open my $FH, $predefinedfile or die "Could not open $predefinedfile: $!";
    
    print "\nScanning $predefinedfile ...\n";

    while(<$FH>)  {
        # skip comment and blank lines
        if ($_ =~ /^#/) { next; }
        if ($_ =~ /^\s*$/) { next; }

        $_ =~ /([\w\d\-\.\+]+)[\s]+([\w]+)/;
        if ( $2 ne "BCMPROP" && $2 ne "BCMDUAL" && $2 ne "GPL" && $2 ne "OTHER" ) {
            die "Invalid license type $2";
        }
        print "inserting predefined $1 => $2 \n" if $verbose;
        $licenseHash{$1} = $2;
    }
    close $FH;
    print "\n\n" if $verbose;
}

#
# Find and parse Manifest files in source directories.
#
if (defined $manifestdirs)
{
    print "\ngot cmdLine manifestdirs: $manifestdirs\n" if $verbose;

    my @manifests = split(',', $manifestdirs);
    foreach my $d (@manifests) {
        if ( ! -d $d ) {
            print "Not a directory: $d , please fix.\n";
            exit(1);
        }
        print "scanning $d for Manifest files...\n";
        find ( \&manifest_callback_func, $d );
    }
}

#
# At this point, licenseHash contains all the app/lib => license mappings
# that we know of.
#
if ( $dumplicenses > 0 ) {
    my @keys = keys %licenseHash;
    my $keyCount = @keys;
    print "\n\nAll known licenses (from predefined and scanning manifests) $keyCount: \n";
    for ( sort @keys ) {
        print "$_ = $licenseHash{$_} \n";
    }
}
print "\n\n";

{
    my @keys = keys %licenseHash;
    my $keyCount = @keys;
    if ( $keyCount == 0 ) {
        printf "\n\n$myName: No licenses detected.  Check manifest dirs and predefined file\n";
        exit ( $strict > 0 ? 5 : 0);
    }
    print "\n\n$myName: licenses detected (from predefined and scanning manifests) = $keyCount \n";
}


print "\n======= Scanning the following files and dirs: ================\n";
for ( @ARGV ) {
    print "$_\n";
}
print "==========\n\n";


#
# Make sure we can find the readelf app
#
print "\n$myName: searching for readelf crosstool app...\n";
if ( defined($toolchaindir) ) {
    my $path64 = $toolchaindir . "/bin/aarch64-linux-readelf";
    print "    check $path64 \n";
    if ( -x $path64 ) {
        $readelfapp = $path64;
    }

    if ( ! defined($readelfapp) ) {
        $path64 = $toolchaindir . "/usr/bin/aarch64-linux-readelf";
        print "    check $path64 \n";
        if ( -x $path64 ) {
            $readelfapp = $path64;
        }
    }

    if ( ! defined($readelfapp) ) {
        my $path32 = $toolchaindir . "/bin/arm-linux-readelf";
        print "    check $path32 \n";
        if ( -x $path32 ) {
            $readelfapp = $path32;
        }
    }

    if ( ! defined($readelfapp) ) {
        my $path32 = $toolchaindir . "/usr/bin/arm-linux-readelf";
        print "    check $path32 \n";
        if ( -x $path32 ) {
            $readelfapp = $path32;
        }
    }
}

if ( ! defined($readelfapp) )
{
    # It seems like readelf64 will still work correctly on a 32bit userspace app.
    # So if we are down to the default path, just look for the 64bit readelf.
    my $path64 = $defaulttoolchaindir . "/bin/aarch64-linux-readelf";
    print "    check default $path64 \n";
    if ( -x $path64 ) {
        $readelfapp = $path64;
    }
}

if ( defined($readelfapp) ) {
    print "\n$myName: using $readelfapp \n";
}
else {
    print "\n$myName: could not find readelf app, cannot scan apps!\n";
    exit ( $strict > 0 ? 15 : 0);
}

#
# Use the find command to scan each App under @ARGV
#
my $totalAppsScanned=0;

find( \&exe_callback_func, @ARGV );


print "\n\n\n==================================================\n";

if ( $totalAppsScanned == 0 ) {
    printf "\n$myName: No apps scanned!  Check dirs: @ARGV \n";
    exit ( $strict > 0 ? 4 : 0);
}


print "$myName: FINAL RESULTS\n\n";
print "$myName: Total Apps scanned : $totalAppsScanned\n";

print "\n\n";

my $uCount = keys %unknownLicenseHash;
if ( $uCount > 0 ) {
    print "Apps and libs with UNKNOWN licenses : $uCount \n";
    print "$_ \n" for (sort keys %unknownLicenseHash);
    if ($strict > 0) {
        print "\n$myName: FAILED!! due to strict mode (all apps and libs must have a known license).\n";
        exit (7);
    }
}
print "\n\n";

my $noVerdictCount = keys %noVerdictHash;
print "$myName: Apps with NO VERDICT because of UNKNOWN license : $noVerdictCount \n";
if ( $noVerdictCount > 0 ) {
    print "$_ \n" for (sort keys %noVerdictHash);
}
print "\n\n";

my $sepWorkCount = keys %separateWorkHash;
if ( $brief || $verbose ) {
    print "$myName: BLACK DUCK Separate Work : $sepWorkCount \n";
    if ( $sepWorkCount > 0 ) {
        print "$_ \n" for (sort keys %separateWorkHash);
    }
    print "\n\n";

    my $compliantCount = keys %compliantHash;
    print "$myName: Apps compliant with Broadcom policy : $compliantCount \n";
    if ( $compliantCount > 0 ) {
        print "$_ \n" for (sort keys %compliantHash);
    }
    print "\n\n";
}

my $vCount = keys %violationHash;
print "$myName: license violations : $vCount\n";

if ( $vCount > 0 ) {
    print "\n$myName: FAILED!! $vCount GPL+BCM linking violations found!!\n";
    print "$_ $violationHash{$_}" for (keys %violationHash);
    print "\n==========================================================\n\n";
    exit (200);
}
else {
    print "$myName: PASS\n";
    print "==========================================================\n\n";
    exit (0);
}


#
# Shorten a shared library name with version numbers to a name without version numbers.
# e.g. libssl.so.6 to libssl.so
#
sub shorten_libname {
    my ($input_string) = @_;
    # Find the position of ".so"
    my $so_position = index($input_string, ".so");
    # If ".so" is found, truncate the string after it
    if ($so_position != -1) {
        return substr($input_string, 0, $so_position + length(".so"));
    } else {
        # If ".so" is not found, return the original string
        return $input_string;
    }
}

#
# This function contains the main logic of the script
#
sub exe_callback_func {
    my $p = $_;
    my $info = "$File::Find::name ";

    print "Detected $info \n" if ($verbose);

    # must be a file.
    return unless -f $p;

    # Ignore if symlink.
    return if -l $p;

    # Ignore anything that is not executable.
    # in Perl, "unless" is equivalent to "if not"
    return unless -x $p;

    # Must be ELF (this will filter out shell scripts)
    # EXE's will have interpreter /lib/ld-linux- or /lib/ld-musl in fout.  Shared libs will not.
    # but for some weird reason, libc.so and libcap.so also have this interpreter text, filter out.
    my $fout = `/usr/bin/file $p`;
    print $fout if ($verbose);
    if ( $fout =~ /ELF/ ) {
        if ( $fout =~ /interpreter \/lib\/ld\-linux\-/ || $fout =~ /interpreter \/lib\/ld\-musl\-/ ) {
            if ( $p =~ /libc.so./ || $p =~ /libcap.so/ ) {
                # these are libs, not exe
                return;
            }
            else {
                print ("EXE detected\n") if ($verbose);
            }
        }
        else {
            print "Not an EXE file, skip it.\n\n" if ($verbose);
            return;
        }
    }
    else {
        print "Not an ELF file, skip it.\n\n" if ($verbose);
        return;
    }

    my $appLicense;
    my $bcmPropCount = 0;
    my $bcmDualCount = 0;
    my $gplCount = 0;
    my $otherCount = 0;
    my $unknownCount = 0;

    # $p is just the filename
    # $info is the entire path, including filename
    print "Scanning app $info\n" if ($verbose);

    # do a license lookup for the app itself
    if ( exists($licenseHash{$p}) ) {
        print "  app license: $licenseHash{$p} \n" if $verbose;
        if ( $licenseHash{$p} eq "BCMPROP" ) {
            $appLicense = "BCMPROP";
            $bcmPropCount++;
        }
        elsif ( $licenseHash{$p} eq "BCMDUAL" ) {
            $appLicense = "BCMDUAL";
            $bcmDualCount++;
        }
        elsif ( $licenseHash{$p} eq "GPL" ) {
            $appLicense = "GPL";
            $gplCount++;
        }
        elsif ( $licenseHash{$p} eq "OTHER" ) {
            $appLicense = "OTHER";
            $otherCount++;
        }
        else {
           # This invalid license type should have never gotten into the
           # licenseHash in the first place.
           print "\n$myName: invalid license type $licenseHash{$p} for $p ";
           if ( $strict > 0 ) {
               print " ABORT! \n\n";
               exit (99);
           }
           else {
               print " treat as UNKNOWN.\n\n";
               $appLicense = "UNKNOWN";
               $unknownCount++;
               $unknownLicenseHash{$p} = 1;
           }
        }
    }
    else {
        print "  app $p license: UNKNOWN \n" if $verbose;
        $appLicense = "UNKNOWN";
        $unknownCount++;
        $unknownLicenseHash{$p} = 1;
    }

    my @linkArr;
    my $cmd = $readelfapp . " -d " . $p;
    print "executing cmd $cmd \n" if $verbose;
    open (my $FH, "-|", $cmd) or return;
    while (<$FH>) {
        if ($_ =~ /\(NEEDED\)/) {
           # print "libline: $_ ";
           # A typical line: 0x00000001 (NEEDED)    Shared library: [libcurl.so.4]
           $_ =~ /\[([\w\d\.\-\+]+)\]/;
           my $shortened = shorten_libname($1);
           my $linkStr = "    link: $1 ($shortened) :";
           print "$linkStr " if $verbose;
           if ( exists($licenseHash{$shortened}) ) {
               print "$licenseHash{$shortened}" if $verbose;
               if ( $licenseHash{$shortened} eq "BCMPROP" ) {
                   $bcmPropCount++;
               }
               elsif ( $licenseHash{$shortened} eq "BCMDUAL" ) {
                   $bcmDualCount++;
               }
               elsif ( $licenseHash{$shortened} eq "GPL" ) {
                   $gplCount++;
               }
               elsif ( $licenseHash{$shortened} eq "OTHER" ) {
                   $otherCount++;
               }
               else {
                   # This invalid license type should have never gotten into the
                   # licenseHash in the first place.
                   print "invalid license type $licenseHash{$shortened} for $shortened, abort!!";
                   exit(99);
               }
               push ( @linkArr, "$linkStr $licenseHash{$shortened}" );
           }
           else {
               print "UNKNOWN" if $verbose;
               $unknownCount++;
               $unknownLicenseHash{$shortened} = 1;
               push ( @linkArr, "$linkStr UNKNOWN" );
           }
           print "\n" if $verbose;
        }
    }
    close $FH;

    my $finalCounts = "BCMPROP=$bcmPropCount, BCMDUAL=$bcmDualCount, GPL=$gplCount, OTHER=$otherCount UNKNOWN=$unknownCount ";

    if ( $p eq "debug_monitor" && $gplCount == 1 ) {
        # According to Wifi team, only internal builds will link with libzo, which is GPL.
        # External builds will not link with it.
        print "==>EXCEPTION for $p, ignore possible violations: \n";
        print "$p [$appLicense] : $finalCounts\n";
    }
    elsif ($bcmPropCount > 0 && $gplCount > 0) {
        print "==> LINKING VIOLATION detected on $info [$appLicense]: $finalCounts \n";
        $violationHash{$p} = $finalCounts;
    }
    elsif ( $unknownCount > 0 ) {
        if ( $appLicense eq "UNKNOWN" ) {
            print "$p has UNKNOWN license, NO VERDICT possible ( $finalCounts )\n";
            $noVerdictHash{$p} = "App license UNKNOWN";
        }
        else {
            print "$p [$appLicense] links with libs with UNKNOWN license, NO VERDICT possible ( $finalCounts )\n";
            $noVerdictHash{$p} = "App links with libs with UNKNOWN license ( $finalCounts )";
        }
    }
    else {
        if ( $bcmPropCount == 0 && $bcmDualCount == 0 ) {
            $separateWorkHash{$p} = "TRUE";
        }
        if ( $brief || $verbose ) {
            print "$p [$appLicense]: $finalCounts : linking COMPLIANT with Broadcom policy.\n";
            $compliantHash{$p} = "TRUE";
            print "    BLACKDUCK: Separate work = ";
            if ( defined($separateWorkHash{$p}) ) { print "TRUE\n"; } else { print "FALSE\n"; };
        }
    }

    # show all libs that this app links with
    if ( $brief || $verbose ) {
        print "$_ \n" for ( @linkArr );
        print "\n\n" if ( $brief || $verbose );
    }

    $totalAppsScanned++;
}


#===========================================================================
#
# This section is for parsing Manifest.brcmoss and BcmManifest.yaml
#
#===========================================================================

sub trim_spaces
{
    # discard spaces on left and right side, $1=string in the middle
    $_[0] =~ /^\s*(.*?)\s*$/;
    return $1;
}

sub classify_license
{
    my $info = $_[0];
    my $str = $_[1];
    chomp($str);

    # The order of the checks are important.  Checks for words which can
    # uniquely identify the license first.
    if ( $str =~ /DUAL/i ) {
        print "detected DUAL ($str), return OTHER\n" if ($verbose);
        return "BCMDUAL";
    }
    elsif ( $str =~ /NONE/i ) {
        print "detected $str , treat as Broadcom Proprietary\n" if ($verbose);
        return "BCMPROP";
    }
    elsif ( $str =~ /RED/i ) {
        print "detected $str , treat as Broadcom Proprietary\n" if ($verbose);
        return "BCMPROP";
    }
    elsif ( $str =~ /Broadcom/i ) {
        print "detected Broadcom ($str)\n" if ($verbose);
        return "BCMPROP";
    }
    elsif ( $str =~ /LGPL/i ) {
        if ( $str =~ /3/ ) {
            print "$info : LGPLv3 ($str) is NOT allowed.\n";
            exit(5);
        }
        else {
            print "non-v3 LGPL ($str)\n" if ($verbose);
            return "OTHER";
        }
    }
    elsif ( $str =~ /GPL/i ) {
        if ( $str =~ /3/ ) {
            print "$info : GPLv3 ($str) is NOT allowed.\n";
            exit(5);
        }
        else {
            print "non-v3 GPL ($str)\n" if ($verbose);
            return "GPL";
        }
    }
    elsif ( $str =~ /AGPL/i || $str =~ /Affero/i ) {
        print "$info : AGPL or Affero GPL ($str) is NOT allowed.\n";
        exit(5);
    }

    # All other licenses (MIT, BSD, etc) fall into the OTHER category, which
    # means "permissive open source"
    print "all other licenses ($str) return OTHER\n" if ($verbose);
    return "OTHER";
}

sub parse_manifest_brcmoss
{
    my $info = $_[0];
    my $p = $_[1];
    my $FH;
    my $name;
    my @keys;
    my $lic;

    print "Parsing $info \n" if ($verbose);

    # I guess perl is trying to be helpful by putting us in the directory of
    # the manifest file, so just open the filename itself.
    # my $pwd = `pwd`;
    # print "$pwd \n";
    open ( $FH, $p ) || die "could not open $info $!";
    while (<$FH>) {
        if ( $_ =~ /OSS_REFERENCE_BinaryName:[\s]*([\w\s\,\.\-\+]+)/ ) {
            my $bnames = $1;
            chomp($bnames);
            print "$info BinaryName==>$bnames<==\n" if ($verbose);
            if ( $bnames =~ /\,/ ) {
                # print "splitting comma separated list\n";
                for ( split ( /,/, $bnames ) ) {
                    # print "push into keys ==>$_<==\n";
                    push ( @keys, $_ );
                }
            }
            else {
                # only a single name in bnames
                push ( @keys, $bnames );
            }
        }
        elsif ( $_ =~ /OSS_REFERENCE_Name:[\s]*([\w\.\-\+]+)/ ) {
            $name = $1;
            chomp($name);
            print "$info name==>$name<==\n" if ($verbose);
        }
        elsif ( $_ =~ /OSS_REFERENCE_License:([\w\s\.\-\/]+)/ ) {
            print "license= $1\n" if ($verbose);
            $lic = classify_license($info, $1);
            # Do not "last" here: OSS_REFERENCE_BinaryName may appear later
            # in the file, after OSS_REFERENCE_License.  Keep reading to EOF
            # so field order in the manifest doesn't matter.
        }
    }
    close $FH;

    if ( !defined($name) || !defined($lic) ) {
        print "Could not find name or license in $info \n";
        exit(6);
    }

    my $keyCount = @keys;
    if ( $keyCount > 0) {
        # Use binaryNames if it was specified
        for ( @keys ) {
            my $trimmed = trim_spaces($_);
            print "insert $trimmed => $lic \n" if ($verbose);
            $licenseHash{$trimmed} = $lic;
        }
    }
    else {
        # use the standard name
        my $trimmed = trim_spaces($name);
        print "insert $trimmed => $lic \n" if ($verbose);
        $licenseHash{$trimmed} = $lic;
    }
}

sub parse_bcmmanifest_yaml
{
    my $info = $_[0];
    my $p = $_[1];
    my $FH;
    my @keys;
    my $lic;

    print "Parsing $info \n" if ($verbose);
    # I guess perl is trying to be helpful by putting us in the directory of
    # the manifest file, so just open the filename itself.
    # my $pwd = `pwd`;
    # print "$pwd \n";
    open ( $FH, $p ) || die "could not open $info $!";
    while (<$FH>) {
        if ( $_ =~ /BinaryName:[\s]*([\w\s\,\.\-\+]+)/ ) {
            my $bnames = $1;
            chomp($bnames);
            print "$info BinaryName==>$bnames<==\n" if ($verbose);
            if ( $bnames =~ /\,/ ) {
                # print "splitting comma separated list\n";
                for ( split ( /,/, $bnames ) ) {
                    # print "push into keys ==>$_<==\n";
                    push ( @keys, $_ );
                }
            }
            else {
                # only a single name in bnames
                push ( @keys, $bnames );
            }
        }
        elsif ( $_ =~ /License:([\w\s\.\-\/]+)/ ) {
            print "license string= $1\n" if ($verbose);
            $lic = classify_license($info, $1);
            # Do not "last" here: BinaryName may appear later in the file,
            # after License.  Keep reading to EOF so field order doesn't matter.
        }
    }
    close $FH;

    my $keyCount = @keys;
    if ( $keyCount == 0 || !defined($lic) ) {
        print "Could not find name or license in $info \n";
        exit(6);
    }

    for ( @keys ) {
        my $trimmed = trim_spaces($_);
        print "adding $trimmed => $lic \n" if ($verbose);
        $licenseHash{$trimmed} = $lic;
    }
}

#
# Detect manifest files and parse them.  Add info to the licenseHash.
#
sub manifest_callback_func
{
    my $p = $_;
    my $info = "$File::Find::name ";

    # $p is just the filename
    # $info is the entire path, including filename

    if ( $p =~ /BcmManifest.yaml/ ) {
        parse_bcmmanifest_yaml($info, $p);
    }
    elsif ( $p =~ /Manifest.brcmoss/ ) {
        parse_manifest_brcmoss($info, $p);
    }
    else {
        # Not a manifest file, ignore.
        return;
    }
}

