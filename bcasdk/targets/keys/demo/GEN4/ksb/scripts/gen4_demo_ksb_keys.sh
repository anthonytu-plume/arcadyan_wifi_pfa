#!/bin/bash

#
# Usage: ./gen4_demo_ksb_keys.sh [aes128] [aes256] [rsa2k] [rsa4k] [mldsa]
#
#    Note:
#        This script is an example and it may be required to customize if needed
#
#    Description:
#        This script generate and preprocess Cryptographic Keys - AES128, AES256, RSA2048,
#        RSA4096 and ML-DSA-87 (the ML-DSA-87 keys require OpenSSL 3.5 or newer)
#        To re-generate Demo Keys execut this script from
#            SDK_root_directory/targets/keys/demo/GEN4/<SOC_FOLDER>/ksb
#
#        Without arguments all the key types are generated. Otherwise only the listed key types
#        are generated, the other keys are left untouched:
#            aes128 - AES128 keys    aes256 - AES256 keys
#            rsa2k  - RSA2048 keys   rsa4k  - RSA4096 keys
#            mldsa  - ML-DSA-87 keys
#        The keys are always re-generated, the existing files are overwritten.
#
#        ML-DSA-87 keys, for each key, for example md10
#            md10.pem, md10-pub.pem   - private and public key in PEM
#            md10-pub.bin             - the raw public key (2592B), to be specified as the key's
#                                       materials in the Key Store Blob configuration, the key
#                                       is divided into the Key Store entries by gen4_demo_ksb_blob.sh
#
#    Example:"
#        ../../scripts/gen4_demo_ksb_keys.sh
#        ../../scripts/gen4_demo_ksb_keys.sh rsa4k mldsa
#

CUST_AES_128=("a1k1")
CUST_AES_256=("a2k1" "a2k2" "a2k3" "a2k4" "a2k5")

CUST_RSA_2K=("r2k1" "r2k2" "r2k3" "r2k4" "r2k5")
CUST_RSA_4K=("r4k1" "r4k2" "r4k3" "r4k4" "r4k5")

CUST_MLDSA_87=("md10" "md20")

# ML-DSA-87 public key (FIPS 204) is 2592B, in OpenSSL it is exported as SubjectPublicKeyInfo,
# where the key is preceded by a fixed 22B header (it carries the ML-DSA-87 OID)
MLDSA_87_PUB_SIZE=2592
MLDSA_87_SPKI_HDR="30820a32300b060960864801650304031303820a2100"

function clean_up() {
	rm -f *.tmp*
	exit ${1:-0}
}

# $1 - Public in PEM
# $2 - Output file name to keep the Modulus
function get_modulus_bin() {
	openssl rsa -pubin -in $1 -modulus -noout > $1.tmp.modulus.text
	if [ $? -ne 0 ]; then
		clean_up
	fi

	cat $1.tmp.modulus.text | sed 's|.*\=\(.*\)|\1|' > $1.tmp
	if [ $? -ne 0 ]; then
		clean_up
	fi

	xxd -r -p $1.tmp $2
	if [ $? -ne 0 ]; then
		clean_up
	fi
}

# $1 - ML-DSA-87 Public in PEM
# $2 - Output file name to keep the raw public key
function get_mldsa_pub_bin() {
	openssl pkey -pubin -in $1 -pubout -outform DER -out $1.tmp.der
	if [ $? -ne 0 ]; then
		clean_up 1
	fi

	# Check the header and the size, it also confirms that this is ML-DSA-87 public key
	hdr=$(head -c 22 $1.tmp.der | xxd -p | tr -d "\n")
	size=$(stat -c "%s" $1.tmp.der)
	if [ "$hdr" != "$MLDSA_87_SPKI_HDR" ] || [ "$size" -ne $((22 + MLDSA_87_PUB_SIZE)) ]; then
		echo "$1 is not ML-DSA-87 public key"
		clean_up 1
	fi

	# Raw public key
	tail -c $MLDSA_87_PUB_SIZE $1.tmp.der > $2
	if [ $? -ne 0 ]; then
		clean_up 1
	fi
}

# Key types to generate, all if none is given
KEY_TYPES=("aes128" "aes256" "rsa2k" "rsa4k" "mldsa")

for arg in "$@"
do
	if [[ ! " ${KEY_TYPES[*]} " == *" $arg "* ]]; then
		echo "Usage: ./gen4_demo_ksb_keys.sh [${KEY_TYPES[*]}]"
		exit 1
	fi
done

# $1 - Key type, returns 0 if it has to be generated
function want() {
	[ $# -eq 0 ] && return 0
	[[ " ${SELECTED[*]} " == *" $1 "* ]]
}
SELECTED=("$@")
[ ${#SELECTED[@]} -eq 0 ] && SELECTED=("${KEY_TYPES[@]}")

#
# RoT RSA2048
#
if want rsa2k; then
for key in "${CUST_RSA_2K[@]}"
do
	openssl genrsa -out $key.pem 2048 && openssl rsa -in $key.pem -pubout -out $key-pub.pem
	get_modulus_bin $key-pub.pem $key-pub.bin

	# No need to keep public part in pem - if otherwise, comment the line below
	rm $key-pub.pem
done

fi

#
# RoT RSA4096
#
if want rsa4k; then
for key in "${CUST_RSA_4K[@]}"
do
	openssl genrsa -out $key.pem 4096 && openssl rsa -in $key.pem -pubout -out $key-pub.pem
	get_modulus_bin $key-pub.pem $key-pub.bin

	# No need to keep public part in pem - if otherwise, comment the line below
	rm $key-pub.pem
done

fi

#
# RoE AES128
#
if want aes128; then
for key in "${CUST_AES_128[@]}"
do
	openssl rand -hex 16 | tr -d "\n" > $key-ek.hex
	xxd -r -p $key-ek.hex > $key-ek.bin # && xxd -i $key-ek.bin > $key-ek.h

	openssl rand -hex 16 | tr -d "\n" > $key-iv.hex
	xxd -r -p $key-iv.hex > $key-iv.bin # && xxd -i $key-iv.bin > $key-iv.h

	# Prepare AES 128b (EK 16B + IV 16B ==> 32B)
	cat $key-ek.bin $key-iv.bin > $key.bin

	# No need to keep ek and iv in bin - if otherwise, comment the line below
	rm $key-ek.bin $key-iv.bin
done

fi

#
# RoE AES256
#
if want aes256; then
for key in "${CUST_AES_256[@]}"
do
	openssl rand -hex 32 | tr -d "\n" > $key-ek.hex
	xxd -r -p $key-ek.hex > $key-ek.bin # && xxd -i $key-ek.bin > $key-ek.h

	openssl rand -hex 16 | tr -d "\n" > $key-iv.hex
	xxd -r -p $key-iv.hex > $key-iv.bin # && xxd -i $key-iv.bin > $key-iv.h

	# Prepare AES 256b (EK 32B + IV 16B ==> 48B)
	cat $key-ek.bin $key-iv.bin > $key.bin

	# No need to keep ek and iv in bin - if otherwise, comment the line below
	rm $key-ek.bin $key-iv.bin
done
fi

#
# RoT ML-DSA-87
#
if want mldsa; then
if ! openssl list -signature-algorithms 2>/dev/null | grep -q "ML-DSA-87"; then
	echo "ML-DSA-87 is not supported by $(openssl version), OpenSSL 3.5 or newer is required"
	clean_up 1
fi

for key in "${CUST_MLDSA_87[@]}"
do
	openssl genpkey -algorithm ML-DSA-87 -out $key.pem
	if [ $? -ne 0 ]; then
		clean_up 1
	fi

	openssl pkey -in $key.pem -pubout -out $key-pub.pem
	if [ $? -ne 0 ]; then
		clean_up 1
	fi

	# Public part in pem is kept, the raw public key is stored for the Key Store Blob
	get_mldsa_pub_bin $key-pub.pem $key-pub.bin
done
fi

echo "done"
clean_up
