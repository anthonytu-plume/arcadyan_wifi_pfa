#!/bin/bash

#
# Usage: 
#   ./gen4_sign_openssl_simple.sh <key_map> <options: pss|pkcs1> <key_name_hint> <file_to_sign> <file_to_store_signature>
#
# Description:
#	This a reference Bash shell script, designed to obtain from user input for the parameters required to perform RSA signing using OpenSSL.
#	User should provide:
#		1. Path to Key Map Configuration File (Key Name Hint to Key Material )
#		2. RSA Signature Scheme
#		3. RSA Key Name Hint
#			This hint could be utilized to retrieve the RSA private key from a secure location or to provide additional context to the user about the key being used.
#		4. Path to the file that the user intends to sign.
#		5. Path to the file where the resulting digital signature should be stored after the signing operation.
#

#for arg in "$@"; do
#	echo "Argument: $arg"
#done

source $1
signature_scheme=$2
signing_key_hint=$3
file_to_sign=$4
file_to_store_signature=$5

if [[ $# != 5 ]]; then
	exit -1
fi

if [ -f "$file_to_store_signature" ]; then
	rm $file_to_store_signature
fi

key_file="undefined"
for hint in "${!KEYS_MAP_RSA[@]}"; do
  if [ "$hint" == "$signing_key_hint" ]; then
  	key_file="${KEYS_MAP_RSA[$hint]}"
	break
  fi
done

if [ "$key_file" != "undefined" ]; then
	openssl rsa -in $key_file -noout -text | grep 2048

	if [ $? -ne 0 ]; then
		sha="sha512"
	else
		sha="sha256"
	fi

	echo "gen4 signer - fin:$file_to_sign, fout:$file_to_store_signature, k:$key_file, sha:$sha"
	if [ "$signature_scheme" == "pss" ]; then
		openssl dgst -$sha -sign $key_file -keyform pem -sigopt rsa_padding_mode:pss -sigopt rsa_pss_saltlen:-1 -out $file_to_store_signature $file_to_sign
	else
		openssl dgst -$sha -sign $key_file -keyform pem -sigopt rsa_padding_mode:pkcs1 -out $file_to_store_signature $file_to_sign
	fi

	if [ $? -ne 0 ]; then
		exit -1
	fi

	exit 0
fi

# Not an RSA key hint - fall back to the ML-DSA (PQC) key map.
#
# The device verifies ML-DSA (ba_sbi_mldsa_authenticate) via the FIPS 204
# HashML-DSA construction with SHA-512 as the pre-hash function: the signed
# message representative is
#     M' = 0x01 || IntegerToBytes(len(ctx),1) || ctx || OID(SHA-512) || SHA-512(data)
# (domain separator 0x01, marking this as pre-hashed - NOT the same as
# OpenSSL's "pure" ML-DSA mode, whose message representative starts with
# domain separator 0x00 instead and has no OID field at all).
#
# OpenSSL itself does not implement HashML-DSA (see EVP_SIGNATURE-ML-DSA(7):
# "OpenSSL does not support Pre Hash ML-DSA Signature Generation, but this
# may be done by the user by doing Pre hash encoding externally and then
# choosing the option to not encode the message"). So M' is constructed by
# hand below, and signed with "-pkeyopt message-encoding:0", which tells
# OpenSSL to sign the given bytes completely raw - no internal wrapping at
# all - rather than its default "pure" mode. This "message-encoding"
# parameter was added in OpenSSL 3.5; older OpenSSL builds cannot do this
# at all (see the version/capability checks below).
mldsa_key_file="undefined"
for hint in "${!KEYS_MAP_MLDSA[@]}"; do
  if [ "$hint" == "$signing_key_hint" ]; then
  	mldsa_key_file="${KEYS_MAP_MLDSA[$hint]}"
	break
  fi
done

if [ "$mldsa_key_file" == "undefined" ]; then
	exit -1
fi

# --- OpenSSL version check ---
# Fast, friendly first check so SDK customers building on an older/vendor
# OpenSSL get a clear "you need to upgrade" message instead of a cryptic
# provider error buried in build output.
ossl_ver_str=$(openssl version | awk '{print $2}')
ossl_major=$(echo $ossl_ver_str | cut -d. -f1)
ossl_minor=$(echo $ossl_ver_str | cut -d. -f2)

if [ -z "$ossl_major" ] || [ -z "$ossl_minor" ] || [ "$ossl_major" -lt 3 ] || { [ "$ossl_major" -eq 3 ] && [ "$ossl_minor" -lt 5 ]; }; then
	echo "gen4 signer: OpenSSL '$ossl_ver_str' is too old for ML-DSA (PQC) signing - requires OpenSSL >= 3.5.0 with ML-DSA 'message-encoding' parameter support" >&2
	exit -1
fi

# --- OpenSSL functional capability check ---
# A version number alone doesn't guarantee a specific vendor/distro build
# actually has this facility (build-time config, backports, etc.), so
# confirm it directly by exercising the exact mechanism on a throwaway
# probe before doing any real work.
probe_dir=$(dirname "$file_to_store_signature")
probe_msg="$probe_dir/.gen4_mldsa_probe_msg.$$"
probe_sig="$probe_dir/.gen4_mldsa_probe_sig.$$"
probe_err="$probe_dir/.gen4_mldsa_probe_err.$$"

echo -n "gen4-mldsa-capability-probe" > $probe_msg
openssl pkeyutl -sign -inkey $mldsa_key_file -keyform pem -pkeyopt message-encoding:0 -in $probe_msg -out $probe_sig >$probe_err 2>&1
probe_rc=$?
rm -f $probe_msg $probe_sig

if [ $probe_rc -ne 0 ]; then
	echo "gen4 signer: this OpenSSL build (version '$ossl_ver_str') does not support the ML-DSA 'message-encoding' parameter required to build a FIPS 204 HashML-DSA (SHA-512 prehash) signature:" >&2
	cat $probe_err >&2
	rm -f $probe_err
	exit -1
fi
rm -f $probe_err

# --- Real signing ---
# Build M' = 0x01 || 0x00 (empty context) || OID(SHA-512) || SHA-512(data).
# OID(SHA-512) = 06 09 60 86 48 01 65 03 04 02 03 (DER encoding of
# 2.16.840.1.101.3.4.2.3, confirmed against OpenSSL's own object registry).
digest_file="${file_to_store_signature}.sha512"
mprime_file="${file_to_store_signature}.mprime"

openssl dgst -sha512 -binary -out $digest_file $file_to_sign
if [ $? -ne 0 ]; then
	rm -f $digest_file
	exit -1
fi

printf '\x01\x00\x06\x09\x60\x86\x48\x01\x65\x03\x04\x02\x03' > $mprime_file
cat $digest_file >> $mprime_file
rm -f $digest_file

echo "gen4 signer - fin:$file_to_sign, fout:$file_to_store_signature, k:$mldsa_key_file, alg:mldsa(sha512 HashML-DSA prehash, FIPS 204, message-encoding:0)"
openssl pkeyutl -sign -inkey $mldsa_key_file -keyform pem -pkeyopt message-encoding:0 -in $mprime_file -out $file_to_store_signature
rc=$?

rm -f $mprime_file

if [ $rc -ne 0 ]; then
	exit -1
fi

exit 0
