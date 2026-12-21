#!/bin/sh
# usage: sign_openssl_simple.sh signable_file_in signature_file_out  key_in_pem_format [secondary_key_in_pem_format]
VER=0
set -- `getopt v: $*`
for i in $*
do
	case $i in
		-v) VER=$2; shift; shift;;
		--) shift; break;;
	esac
done

IMG=$1
SIG=$2
KEY=$3
SECONDARY_KEY=$4

# Get the directory where this script is located
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_DER2SIG="${SCRIPT_DIR}/build_der2sig"

OSLVER=`$OPENSSL version|sed -r "s/.*([0-9])\.([0-9])\.([0-9]).*/\1\2\3/"`
echo "got version $VER"
if [ "$VER" == "v4" -o "$VER" == "v5" ]
then
	if [ $OSLVER -lt 350 ]
	then
		echo "$OPENSSL  version must be higher than $OSLVER"
		exit 1
	fi
fi

if [ "$VER" == "v4" ]
then
	echo "Signing $VER(ECDSA)  $IMG: cat $IMG|$OPENSSL dgst -binary -sha256 > $IMG.sha256"
	cat $IMG|$OPENSSL dgst -binary -sha256 > $IMG.sha256
	cat $IMG.sha256|$OPENSSL pkeyutl -sign -inkey $KEY > $SIG.der
	$BUILD_DER2SIG --in $SIG.der --out $SIG
elif [ "$VER" == "v5" -o "$VER" == "v5d3" -o "$VER" == "v5d4" ]
then
	echo "Signing $VER(MLDSA) $IMG: $OPENSSL dgst -sign  $KEY  -out $SIG $IMG"
	$OPENSSL  dgst -sign  $KEY  -out $SIG $IMG
	
	# Handle secondary key for v5d3 (RSA 4096) and v5d4 (ECDSA p256)
	if [ "$VER" == "v5d3" -a -n "$SECONDARY_KEY" ]
	then
		echo "Adding secondary signature (RSA 4096) for $VER $SECONDARY_KEY"
		echo "$OPENSSL dgst -sign $SECONDARY_KEY -keyform pem -sha256 -sigopt rsa_padding_mode:pss -sigopt rsa_pss_saltlen:-1 -out $SIG.secondary $IMG"
		$OPENSSL dgst -sign $SECONDARY_KEY -keyform pem -sha256 -sigopt rsa_padding_mode:pss -sigopt rsa_pss_saltlen:-1 -out $SIG.secondary $IMG
		cat $SIG $SIG.secondary > $SIG.tmp
		cat $SIG >  $SIG.primary 
		mv -f $SIG.tmp $SIG
	elif [ "$VER" == "v5d4" -a -n "$SECONDARY_KEY" ]
	then
		echo "Adding secondary signature (ECDSA p256) for $VER"
		cat $IMG|$OPENSSL dgst -binary -sha256 > $IMG.sha256
		cat $IMG.sha256|$OPENSSL pkeyutl -sign -inkey $SECONDARY_KEY > $SIG.secondary.der
		$BUILD_DER2SIG --in $SIG.secondary.der --out $SIG.secondary
		cat $SIG >  $SIG.primary 
		cat $SIG $SIG.secondary > $SIG.tmp
		mv $SIG.tmp $SIG
	fi
else
	echo "Signing RSA $IMG: $OPENSSL dgst -sign $KEY -keyform pem -sha256 -sigopt rsa_padding_mode:pss -sigopt rsa_pss_saltlen:-1 -out $SIG $IMG"
	$OPENSSL dgst -sign $KEY -keyform pem -sha256 -sigopt rsa_padding_mode:pss -sigopt rsa_pss_saltlen:-1 -out $SIG $IMG
fi
echo "Done"
