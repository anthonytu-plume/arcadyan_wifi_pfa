#!/usr/bin/env perl
#package BRCM::UTIL;
package BRCM::SBI_UTIL;
use strict;
use Digest::CRC;
use POSIX qw(mkfifo);
use POSIX qw(:sys_wait_h);
#use warnings;
#use Crypt:RSA;
use File::stat;

sub new {
    my $class = shift;
    my ( $byteorder, $verbose, $ssldir ) = @_;
    if ( !( defined $byteorder ) ) {
        $byteorder = 'little';
        $verbose   = 0;
    }
    elsif ( !( defined $verbose ) ) {
        $verbose = 0;
    }

    #print "class: $class byteorder:$byteorder verbose:$verbose\n";
    my $self = bless {
        byteorder => $byteorder,
        verbose   => $verbose,
        class     => $class,
    }, $class;

    if ($ENV{SBI_OPENSSL}) {
	    $ssldir = $ENV{SBI_OPENSSL};
    }
    #print "SSL DIR is ".$ssldir."\n";
    $self->{openssl} = $ssldir? $ssldir . "/openssl":"openssl";
    $self->{fifo_rd} = "__sbi_util_fifo_rd_$$";
    $self->{fifo_wr} = "__sbi_util_fifo_wr_$$";
    $self->{tool_path} = "hostTools";
    if ($ENV{HOSTTOOLS_DIR}) {
        $self->{tool_path} = $ENV{HOSTTOOLS_DIR};
    } 
    return $self;
}

sub print_hash {
    my $arg = shift;
    for my $_k ( keys %{$arg} ) {
        if ( defined $arg->{$_k} ) {
            print "$_k => $arg->{$_k}\n";
        }
    }
}

#Dumps file to hexadecimal chars
sub f2hex {
    my $self  = shift;
    my $fname = shift;
    my $fin   = undef;
    my $data;
    my $var;
    open( $fin, "<", "$fname" ) or die "$0: Failed to open $fname $!";
    binmode $fin;
    local $/ = undef;
    $data = <$fin>;
    close($fin) or die "$0: Failed to close $fname $!";
    $var = unpack( 'H*', $data );
    return $var;
}

#hex char to binary
# $data an input of hexadecimal characters 
sub asciihex2bin {
    my $self  = shift;
    my $data   = shift;
    	
    return pack('H*', $data);
}

sub rsa_comp2bin {
    my $self  = shift;
    my $in  = shift;
    local *_2H = sub {
	my $data = shift;
	$data =~ s/[^[:xdigit:]]//g;
        #print "\n\nhex@@ $data \n\n" ;
        if ( $data =~ m/^00.*/s)  {
           # Some components may start with a 00 while others may not. Leading 
           # zeros are needed in the DER representation of positive integers     
           # whose most significant nibble is in the range from 8 to F. Otherwise 
           # the leading bit would cause the integer to be interpreted as negative
           # We will strip this out. (Original comment of B. Nay)
           # Clarifying : since we're not DER 2 leading zeros at the beginning of 
           # of the component are stripped out                                             
             #print "\n Unstripped $data \n";
             $data = substr($data, 2, (length($data)-2));
             #print "\n Stripped $data \n";
        }
        return $data; 
    };
    if (ref($in) eq 'HASH' && exists ($in->{file})) {
       $in = $self->f2var($in->{file});
    }
    my $_P = "[^[:xdigit:]:]*(.*)[^[:xdigit:]:]+";
    $in =~ m/prime1:${_P}prime2:${_P}exponent1:${_P}exponent2:${_P}coefficient:${_P}BEGIN/s;
    die "ERROR: Unable to extract components \n $1 \n  $2 \n  $3 \n $4 \n $5 \n" unless ($1 && $2 && $3 && $4 && $5);
    return {"comp",{"-p", _2H($1), "-q", _2H($2), "-dmp1", _2H($3), "-dmq1",_2H($4),"-iqmp", _2H($5)},
           "blob", pack("H*",_2H($1) . _2H($2) . _2H($3) ._2H($4) . _2H($5))};
}

sub mod2bin {
	my $self  = shift;
	my $in = shift;
	my $out = shift;
        my $modulus_size = shift;
	if ($modulus_size == undef) {
		#numbers of hex chars in the modulus
		$modulus_size = 512;	
        }
	open(my $fin, "<", $in ) or die "$0: Failed to open $in $!";
	binmode $fin;
	local $/ = undef;
	#my $data = <$fin>;
	my ($preamble,$modulus) = split(/Modulus=/,<$fin>);
	$self->fdump($out, $self->asciihex2bin(substr $modulus, 0, $modulus_size));
	close($fin);
}

sub crc32 {
    my $self = shift;
    my $data = shift;
    my $ctx  = new Digest::CRC(
        width  => 32,
        poly   => 0x04c11db7,
        init   => 0xffffffff,
        xorout => 0,
        refin  => 1,
        refout => 1
    );
    $ctx->add($data);
    return $ctx->digest;
}

sub fappend {
    my $self = shift;
    my $in   = shift;
    my $data = shift;
    open( my $fhndl, ">>", "$in" ) or die "$0: Failed to open $in $!";

    #binmode $fhndl;
    #printf "Length of the data:0x%x\n", length $data;
    print $fhndl $data;
    close($fhndl) or die "$0: Failed to close $!";
}

sub fdump {
    my $self = shift;
    my $in   = shift;
    my $data = shift;
    #printf(">>>> will dump to %s\n",$in);
    open( my $fhndl, "+>", "$in" ) or die "$0: Failed to create $in $!";
    binmode $fhndl;

    #printf "Length of the data:0x%x\n", length $data;
    print $fhndl $data;
    close($fhndl) or die "$0: Failed to close $!";
}

sub fsplit {
    my $self = shift;
    my ( $split_size, $in, $split_struct ) = @_;
    open( my $fin, "<", "$in" ) or die "$0: Failed to open $in $!";
    binmode $fin;
    local $/ = undef;
    my $data = <$fin>;
    close($fin) or die "$0: Failed to close $!";
    $split_struct->{"left"} = substr $data, 0, $split_size;
    $split_struct->{"right"} = substr $data, $split_size, length $data;
}

# set value in a byte array
sub set_val_at {
    my $self = shift;

    #print_hash($self);
    my ( $bytes, $offs, $val, $type, $endian ) = @_;
    if ( !( defined $endian ) ) {

#print "Using global endianness flag: $self->{'class'} $self->{'verbose'} $self->{'byteorder'}\n";
        $endian = $self->{'byteorder'};
    }

    #print "---> $bytes $offs $val $type $endian \n";
    my $pack_args = {
        s   => { little => 'a', big => 'a' },
        u8  => { little => 'C', big => 'C' },
        u16 => { little => 'v', big => 'n' },
        u32 => { little => 'V', big => 'N' },
        u64 => { little => 'Q', big => 'Q' }
    };
    my $arg = $pack_args->{$type}->{$endian};

    #print " val =  $val	\n";
    if ( $arg eq 'a' ) {

        #printf("%s offs %d val length %d\n", $arg, $offs, length $val);
        substr( $$bytes, $offs, length $val ) = pack( "$arg*", $val );
    }
    else {
        my $_v = pack( "$arg*", $val );

#printf("val_type %s offset %d val_length %d string length %d\n", $arg, $offs, length $_v,length $$bytes);
        substr( $$bytes, $offs, length $_v ) = $_v;
    }

    #printf("new length %d\n", length $$bytes);

    return length $$bytes;
}

sub ByteAccessor {
    my $class = shift;
    my ( $bytes, $byteorder, $next_offset, $verbose ) = @_;
    defined $bytes or die "ERROR: undefined class args";
    if ( !( defined $next_offset ) ) {
        $next_offset = 0;
    }
    if ( !( defined $byteorder ) ) {
        $byteorder = 'little';
    }

    #$verbose=1;
    if ( !( defined $verbose ) ) {
        $verbose = 0;
    }
    my $self = bless {
        bytes       => $bytes,
        byteorder   => $byteorder,
        next_offset => $next_offset,
        verbose     => $verbose,
        class       => 'ByteAccessor',
    }, $class;
    if ( $verbose == 1 ) {
        print
"owner:$class obj:$self:$self->{'class'}, byteorder:$self->{'byteorder'} verbose:$verbose\n";
    }
    return $self;
}

# must be instantiated to a ByteAccessor
## Set value iteratively to the next offset
# if offset is specified it initializes internal next_offset to the 'offset'
# if next_offset is not defined - defaulted to 0
# otherwise it is being updated to the end of the next value
sub set_val {
    my $self = shift;
    my ( $val, $type, $offset ) = @_;
    $self->{'class'} eq 'ByteAccessor'
      or die "ERROR: Subclass is not supported";

    #print "Setting at offset @ $self->{'next_offset'}\n";
    if ( defined $offset ) {
        $self->{'next_offset'} = $offset;
    }
    $self->{'next_offset'} =
      $self->set_val_at( $self->{'bytes'}, $self->{'next_offset'}, $val,
        $type );

    #print "Next offset $self->{'next_offset'}\n";
    return $self->{'next_offset'};
}

sub append {
    my $self = shift;
    my $str  = shift;
    $self->{'class'} eq 'ByteAccessor'
      or die "ERROR: Subclass is not supported";
    ${ $self->{bytes} } .= $str;

    #printf ("%s length %d\n",unpack('H*',$str), length $str);
    $self->{next_offset} = length ${ $self->{bytes} };
    return $self->{'next_offset'};
}

sub cat_typed_val {
    my $self = shift;
    my ( $bytes, $val, $type, $endian ) = @_;
    if ( !( defined $endian ) ) {

        #print "Using global endianness flag: $self->{'byteorder'}\n";
        $endian = $self->{'byteorder'};
    }
    my $pack_args = {
        s   => { little => 'a', big => 'a' },
        u8  => { little => 'C', big => 'C' },
        u16 => { little => 'v', big => 'n' },
        u32 => { little => 'V', big => 'N' },
        u64 => { little => 'Q', big => 'Q' }
    };

    my $arg = $pack_args->{$type}->{$endian};

    #$$bytes .= pack("$arg*",$val);
    substr( $$bytes, length $$bytes, length $val ) = pack( "$arg*", $val );

    #printf("\n$0 length %d %s \n", length $$bytes, unpack('H*' ,$$bytes));
    return length $$bytes;
}

sub f2var {
    my $self = shift;
    my $in   = shift;
    #printf(">>>> will source from %s\n",$in);
    open( my $fin, "<", "$in" ) or die "$0: Failed to open $in $!";
    binmode $fin;
    local $/ = undef;
    my $data = <$fin>;
    close($fin) or die "$0: Failed to close $!";
    return $data;
}

sub _encrypt_aes_128_cbc {
    my $self = shift;
    my ( $ek, $iv, $in ) = @_;
    my $out;
    my $_in  = "/tmp/._tmpin_encrypt_$$";
    my $_out = "/tmp/._tmpout_encrypt_$$";

    #printf("Encrypting %s \n",unpack("H*",$in));
    $self->fdump( $_in, $in );
    $self->run_shell(
        "$self->{openssl} enc -aes-128-cbc -pbkdf2 -K $ek -iv $iv -in $_in -out $_out");
    $out = $self->f2var($_out);

    #printf("%d %s key %s iv %s \n",length $out, unpack("H*",$out),$ek,$iv );
    $self->run_shell("rm -f $_out $_in");
    return $out;
}

sub rand {
    my $self = shift;
    my $cnt = shift;
    my $__out = "/tmp/.__$1_rand_$$";
    $self->run_shell("dd if=/dev/random of=$__out bs=1 count=$cnt");
    my $res = $self->f2var($__out);
    $self->run_shell("rm -rf $__out");
    return $res;
}

sub sha256 {
    my $self = shift;
    my $in = shift;
    my $hash_type = shift;
    my $inf;
    my $tmp_inf  = "/tmp/._$1__shxxxx_$$";
    my $tmp_outf  = "/tmp/._$1__shxxxx_out$$";
    if (!defined ( $hash_type)) {
           $hash_type = "sha256";
    } elsif ($hash_type =~ m/shake256/) {
             $hash_type .= " -xoflen +32 ";
    }


    #printf("Encrypting %s \n",unpack("H*",$in));
    if (ref($in) eq "HASH" && exists $in->{file}) {
       $inf =  $in->{file};
    } else {
       $inf = $tmp_inf;
       $self->fdump( $inf, $in );
    } 
    $self->run_shell( "cat $inf|$self->{openssl} dgst -" . $hash_type . " -binary > ".$inf."dgst");
    #my $res = $self->f2var($tmp_outf);
    my $res = $self->f2var($inf."dgst");
    #printf("len %d hash %s \n",length $tmp_outf, $self->f2hex($tmp_outf));
    printf("len %d hash %s \n",length $tmp_outf, $self->f2hex($inf."dgst"));
    $self->run_shell("rm -f $tmp_outf $tmp_inf");
    return $res;
}

sub aes_cbc {
    my $self = shift;
    my ($in, $key, $decrypt, $block_len, $aes_opt) = @_;
    my $out;
    my $ek = "";
    my $iv = "";
    my $__in  = "/tmp/._aes".$block_len."cbc_in_$$";
    my $__out = "/tmp/._aes".$block_len."cbc_out_$$";
    #printf(" data len %d \n",length($in));
    #printf("Encrypting %s \n",unpack("H*",$in));
    if (ref($in) eq "HASH" && exists $in->{file}) {
       $__in =  $in->{file};
    } else {
       $self->fdump( $__in, $in );
    } 
    if (ref($key->{ek}) eq "HASH" && exists $key->{ek}->{file}) {
       $ek = "-K " . $self->f2hex($key->{ek}->{file});
    } elsif ($key->{ek} && !$key->{iv}) {
       $ek = "-k " . $key->{ek};
    } elsif ($key->{ek} && $key->{iv}) {
       $ek = "-K " . $key->{ek};
    }
    if (ref($key->{iv}) eq "HASH" && exists $key->{iv}->{file}) {
       $iv ="-iv " . $self->f2hex($key->{iv}->{file});
    } elsif ($key->{iv}) {
       $iv = "-iv " . $key->{iv};
    } 

    $decrypt = ($decrypt =~ m/(true|dec)/g)? "-d" : "";
    #if (!$block_len) {
    #$block_len = 128;
    #}
    
    #if ek and iv are empty - openssl will wait for password from STDIN 
    print "Running $self->{openssl}";
    if (!$aes_opt) {
        $aes_opt = "-pbkdf2";
    }
    $self->run_shell(
          "$self->{openssl} enc $decrypt -aes-".$block_len."-cbc $aes_opt $ek $iv -in $__in -out $__out");
    my $res = $self->f2var($__out);

    #printf("%d %s key %s iv %s \n",length $out, unpack("H*",$out),$ek,$iv );
    $self->run_shell("rm -f $__out $__in");
    return $res;
}


sub aes_128_cbc {
    my $self = shift;
    my ($in, $key, $decrypt) = @_;
    return $self->aes_cbc($in, $key, $decrypt,"128");

}


sub _sign_sha256 {
    my $self = shift;
    my $pem  = shift;
    my $in   = shift;
    my $out;
    my $tmpin  = "/tmp/.tmpin_sha_$$";
    my $tmpout = "/tmp/.tmpout_sha_$$";
    if ( !( -e $pem ) ) {
        die "Not existing $pem";
    }
    $self->fdump( $tmpin, $in );

    #print "Signing $if with $pem res $of\n";
    $self->run_shell(
"$self->{openssl} dgst -sign $pem -keyform pem -sha256 -sigopt rsa_padding_mode:pss -sigopt rsa_pss_saltlen:-1 -out $tmpout $tmpin"
    );
    $out = $self->f2var($tmpout);
    $self->run_shell("rm -f $tmpout $tmpin");
    return $out;
}

sub cat {
	my ($self, @fls) = @_;
	my $str = undef;
	foreach (@fls) {
		if (ref ($_) eq 'HASH' && exists ($_->{data})) { 
		    $str .= $_->{data};
                } else {
		    $str .= $self->f2var($_);
                }
        }
	return $str;
}

sub cipher {
    my ( $self, $data, $key, $decrypt, $block_len, $aes_opt ) = @_;
    my %enc_key = ( "ek", undef, "iv", undef );
    if (! (ref ($key) eq 'HASH') ) {
        $enc_key{ek} = $key;
    } else {
        ($enc_key{ek}, $enc_key{iv}) = ($key->{ek}, $key->{iv});
    }
    #printf("block_len %s\n", $block_len,);
    # if flag is set - decrypting
    return $self->aes_cbc( $data, \%enc_key, $decrypt, $block_len, $aes_opt );
}

sub sign {
    my ( $self, $pr_key, $in, $ver, $hash_type) = @_;
    my $out;
    my $ifl  = "/tmp/./.___sign_1_sha_$$";
    my $ofl = "/tmp/./.___sign_2_sha_$$";
    my $pem_fl;
    my $cmd;
    my $res;

    if (ref($in) eq 'HASH' && exists($in->{file})) {
        $ifl = $in->{file};
    } else {
        $self->fdump( $ifl, $in );
    }

    if (ref ($pr_key) eq 'HASH' && exists($pr_key->{cmd})) {
        $cmd = "cat $ifl" . $pr_key->{cmd} . $ofl;
    } else {
        $pem_fl = "/tmp/./.___sign_3_sha_$$";
        $self->fdump( $pem_fl, $pr_key );
        #print "Signing $ifl with $pem res $ofl\n";
       	$cmd = "$self->{openssl} dgst -sign $pem_fl -keyform pem -sha256 -sigopt rsa_padding_mode:pss -sigopt rsa_pss_saltlen:-1 -out $ofl $ifl"
    }
    if (defined($ver) && $ver =~ m/(ecdsa|mldsa)/g) {
		$self->sign_sha({$ver, $pem_fl}, $ifl, $ofl, $hash_type); 
    } else {
            $res = system($cmd);
    }
    $out = $self->f2var($ofl);
    $self->run_shell("rm -f $ofl $ifl");
    if ($pem_fl) {
        $self->run_shell("rm -f $pem_fl");
    }
    die "ERROR: $cmd had failed" unless ($res == 0 ); 
    return $out;
}

sub asn1_int {
     my $self = shift;
     my $txt = shift;
     my $d = shift;
     if ($txt =~ m/\W*l=\s+(\b[0-9]+\b).*\bINTEGER\b.*:\b([0-9A-F]*)\b/g) {
	$d->{"d"} = $2;
	return 0;
     }
     return 1;
}

sub sign_ecdsa {
    my ($self, $pr_key, $img, $sig, $hash_type) = @_; 
    my $dgst;
    my $ifl  = "/tmp/./.___sign_1_sha_$$";
    my $ofl = "/tmp/./.___sign_2_sha_$$";
    my $dump_fl = "/tmp/./.___sign_3_sha_$$";
    my $res; 
	my $out; my $t; my $cmd, my $i = 0;
    my @a;
    $dgst = $self->sha256({"file", $img}, $hash_type);
    $self->fdump( $ifl, $dgst );
    #print "Signing $ifl with $pem res $ofl\n";
    $cmd = "$self->{openssl} pkeyutl -sign -inkey $pr_key  -out $ofl -in $ifl";
    $res = system($cmd);
    if ($res == 0) {
	$cmd = "cat $ofl|$self->{openssl} asn1parse -inform der -dump > $dump_fl";
        $res = system($cmd);
    }
    #$out = $self->f2var($dump_fl);
    $out = `cat $dump_fl`;
    my $ddd = `cat $dump_fl`;
    #print "dgst ".$self->f2hex($ifl) . "  ".  $ddd."\n" ;
    $self->run_shell("rm -f $ofl $ifl $dump_fl");
    die "ERROR: $cmd had failed" unless ($res == 0);
    my @rs = split(/\n/, $out), $t = undef;  
    foreach (@rs) {
        $a[$i] = {"d",""};
        if (!$self->asn1_int($_, $a[$i])) {
		$t .= $a[$i]->{d};
	}
	$i++;
    }
    print "RS ". $t ."\n";
    $self->fdump($sig, $self->asciihex2bin($t));
}

sub sign_mldsa {
    my $self = shift;
    my $pr_key  = shift;
    my $img = shift; 
    my $sig = shift; 
    my $res; 
    my $cmd;
    #$dgst = $self->sha256({"file", $img});
    #$self->fdump( $ifl, $dgst );
    print "Signing $img with $pr_key to get $sig \n";
    $cmd = "cat $img|$self->{openssl} dgst -sign $pr_key -out $sig ";
    $res = system($cmd);
    return $res;
}

sub asn1_bitstr {
	my $self = shift;	
	my $txt = shift;
	my $d = shift;
	if ($txt =~ m/BIT STRING/g) {
		$d->{s} = join('',(substr($txt, $+[0]) =~ m/\b[0-9a-f]{2}\b/g));
		print length($d->{s})." ". $d->{s} ."\n";
		return 0;
	}
	return 1;
}

sub build_ecdsa_pub {
    my $self = shift;
    my $pr_key  = shift;
    my $ifl  = "/tmp/./.___ky_1__$$";
    my $ofl = "/tmp/./.___ky_2__$$";
    my $res; 
    my $t;
    my $out;
    my $cmd;
    $self->fdump( $ifl, $pr_key );
    #print "Signing $ifl with $pem res $ofl\n";
    $cmd = "$self->{openssl} ec -in $ifl -param_enc named_curve  -pubout -outform DER -out $ofl";
    $res = system($cmd); 
    $out = $self->f2var($ofl);
    $self->run_shell("rm -f $ofl $ifl");
    die "ERROR: $cmd had failed" unless ($res == 0);
    my $a = {"d","",};
    if (!$self->asn1_bitstr($out, $a)) {
		$t .= $a->{d};
    }
    return $a;
}

sub build_mldsa_pub {
    my $self = shift;
    my $pub_der_key  = shift;
    my $ofl = "/tmp/./.___ky_2__$$";
    my $res; 
    my $t;
    my $out;
    my $cmd;
    #$self->fdump( $ifl, $pub_der_key );
    #print "Signing $ifl with $pem res $ofl\n";
    $cmd = "$self->{openssl} asn1parse -inform DER -dump -in $pub_der_key -out $ofl";
    $res = system($cmd); 
    $out = $self->f2var($pub_der_key);
    $self->run_shell("rm -f $ofl");
    die "ERROR: $cmd had failed" unless ($res == 0);
    my $a = {"d","",};
    if (!$self->asn1_bitstr($out, $a)) {
		$t .= $a->{d};
    }
    return $a;
}


sub authenticate {
    my $self = shift;
    my $pem  = shift;
    my $in   = shift;
    my $sig   = shift;
    my $_in  = "/tmp/./.___verify_1_sha_$$";
    my $_sig  = "/tmp/./.___verify_3_sha_$$";
    my $_pem;
    my $cmd; 
    if (ref($in) eq 'HASH' && exists($in->{file})) {
        $_in = $in->{file};
    } else {
        $self->fdump( $_in, $in );
    }

        $self->fdump( $_sig, $sig );
    if (ref ($pem) eq 'HASH' && exists($pem->{cmd})) {
        $cmd = "cat $_in" . $pem->{cmd} ;
    }else {
        $_pem = "/tmp/./.___verify_2_sha_$$";
        $self->fdump( $_pem, $pem );
        #print "Signing $if with $pem res $of\n";
        $cmd = "$self->{openssl} dgst -sha256 -sigopt rsa_padding_mode:pss -prverify $_pem -signature $_sig $_in";
    }

    my $res = system($cmd); 
    $self->run_shell("rm -f $_in");
    if ($_pem) {
        $self->run_shell("rm -f $_pem");
    }
    die "ERROR: $cmd had failed" unless ($res == 0 ); 
    return $res;
}

sub encrypt_aes_128_cbc {
    my $self     = shift;
    my $key_file = shift;
    my $iv_file  = shift;
    my $if       = shift;
    my $of       = shift;
    my $bek      = $self->f2hex("$key_file");
    my $biv      = $self->f2hex("$iv_file");
    $self->run_shell(
        "$self->{openssl} enc -aes-128-cbc -pbkdf2 -K $bek -iv $biv -in $if -out $of");
}
sub encrypt_aes_cbc {
    my $self     = shift;
    my $key_len  = shift;
    my $key_file = shift;
    my $iv_file  = shift;
    my $if       = shift;
    my $of       = shift;
    my $bek      = $self->f2hex("$key_file");
    my $biv      = $self->f2hex("$iv_file");
    $self->run_shell(
        "$self->{openssl} enc -aes-".$key_len."-cbc -pbkdf2 -K $bek -iv $biv -in $if -out $of");
}

sub sign_sha {
    my $self = shift;
    my ( $pem, $if, $of, $hash_type ) = @_;
    if ( (ref($pem) ne 'HASH' && !( -e $pem )) || !( -e $if ) ) {
        die "Not existing $pem or $if";
    }
 
    if (ref($pem) eq 'HASH' ) {
        if ($pem->{ecdsa}) {
            die  "Not existing $pem->{ecdsa}" unless  (-e $pem->{ecdsa});
	    $self->sign_ecdsa($pem->{ecdsa}, $if, $of, $hash_type);
        } elsif ($pem->{mldsa}) {
            die  "Not existing $pem->{mldsa}" unless  (-e $pem->{mldsa});
	    $self->sign_mldsa($pem->{mldsa}, $if, $of);
        }

    } else {	
    #print "Signing $if with $pem res $of\n";
    	$self->run_shell("$self->{openssl} dgst -sign $pem -keyform pem -sha256 -sigopt rsa_padding_mode:pss -sigopt rsa_pss_saltlen:-1 -out $of $if");
    }
}

sub pipe_init {
    my $self = shift;
    POSIX::mkfifo($self->{fifo_wr},700) || 
                  die "cant' mkfifo $self->{fifo_wr}";
    POSIX::mkfifo($self->{fifo_rd},700) || 
                  die "cant' mkfifo $self->{fifo_rd}";
}

sub pipe_write {
    my $self = shift;
    my $data = shift;
    open (FO,"> $self->{fifo_wr}") || die "can't open $self->{fifo_rd}";
    print FO $data;
    close(FO) || die "can't close $self->{fifo}";
}

sub pipe_read {
    my $self = shift;
    my $data = shift;
    open (FO,"< $self->{fifo_rd}") || die "can't open $self->{fifo_rd}";
    $data = <FO>;
    close(FO) || die "can't close $self->{fifo}";
}

sub pipe_run_cmd {
    my $self = shift;
    my $in = $_[1];
    my $out = $_[2];
    my $cmd = "cat $self->{fifo_wr}|" . $_[3] . "|$self->{fifo_rd} ";
    my %cld;
    $SIG{CHLD} = sub {
        # don't change $! and $? outside handler
        local ($!, $?);
        while ( (my $pid = waitpid(-1, WNOHANG)) > 0 ) {
            delete $cld{$pid};
            cleanup_child($pid, $?);
        }
    };

    my $pid = fork();
            die "cannot fork" unless defined $pid;
    if ($pid == 0) {
        #child 
        system($cmd);
	exit(0);
     } else {
       #parent 
            $cld{$pid} = 1;
            $self->pipe_write($in); 
            $self->pipe_read($out);
            while(  waitpid($pid, WNOHANG) == 0)  {}; 
            return $out;
     }
}

sub lzma_deflate {
    my $self = shift;
    my $if = shift;
    my $__in = "/tmp/__.$$.lzma_in.$$";
    my $__out = "/tmp/__.$$.lzma_defl.$$";
    $self->fdump($__in, $if);
    $self->run_shell("$self->{tool_path}/lzmacmd e $__in $__out -d22 -lp2 -lc1");
    my $res = $self->f2var($__out);
    `rm -rf  $__in $__out`;
    return $res;
}

sub compress_lzma {
    my $self = shift;
    my ( $if, $of, $tools ) = @_;
    $self->run_shell("$tools/lzmacmd e $if $of -d22 -lp2 -lc1");
    my $fi = stat($of);
    return $fi->size;
}

sub run_shell {
    my $self = shift;
    my $cmd  = shift;
    if ( $self->{'verbose'} > 1 ) {
        print "$0: $cmd\n";
    }
    system($cmd) == 0 or die "ERROR: $cmd had failed";
}
1;
