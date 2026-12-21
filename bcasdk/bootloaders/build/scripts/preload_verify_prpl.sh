#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause-Patent
#
# SPDX-FileCopyrightText: Copyright (c) 2025 SoftAtHome
#
# Description: Host-side utility to authenticate a U-Boot pre-load signature
#   header prepended to a rootfs FIT binary. Verifies both the header metadata
#   signature and the data payload signature using OpenSSL (RSA-PSS/SHA-256).
#
# Usage: rootfs-sig-preload-host.sh <public-key.pem> <rootfs.bin>

set -e

PRELOAD_MAGIC="55425348"
HEADER_METADATA_LENGTH=64

usage() {
	echo "Usage: $0 <public-key.pem> <rootfs.bin>"
	exit 1
}

[ $# -eq 2 ] || usage

pubkey_path="$1"
rootfs_file="$2"

[ -f "$pubkey_path" ] || { echo "ERROR: public key not found: $pubkey_path"; exit 1; }
[ -f "$rootfs_file" ] || { echo "ERROR: rootfs binary not found: $rootfs_file"; exit 1; }

# $1 infile
# $2 value size in 4-byte blocks
# $3 value offset in 4-byte blocks
# returns value as hex string
read_header_metadata_value() {
	echo $(dd if="$1" bs=4 count="$2" skip="$3" 2>/dev/null | hexdump -n 32 -e '32/1 "%02x"')
}

read_header_metadata_int() {
	echo $((0x$(read_header_metadata_value "$@")))
}

# $1 input file
# $2 data offset in bytes
# $3 data length in bytes
extract_raw_blob() {
	dd "if=$1" bs=65536 iflag=skip_bytes,count_bytes skip=$2 count=$3 2>/dev/null
}

# $1 signature algorithm
# $2 padding mode
# $3 hash algorithm
parse_algo_properties() {
	case "$1" in
		rsa1024) signature_length=128;;
		rsa2048) signature_length=256;;
		rsa4096) signature_length=512;;
		*) echo "ERROR: unsupported signature algorithm: $1"; exit 1;;
	esac

	case "$2" in
		pss) padding_algo_name=pss; openssl_options="$openssl_options -sigopt rsa_pss_saltlen:-2";;
		*) echo "ERROR: unsupported padding mode: $2"; exit 1;;
	esac

	case "$3" in
		sha256) hash_algo_name=sha256; checksum_len=256;;
		sha384) hash_algo_name=sha384; checksum_len=384;;
		sha512) hash_algo_name=sha512; checksum_len=512;;
		*) echo "ERROR: unsupported hash algorithm: $3"; exit 1;;
	esac
}

# --- Check magic ---
rootfs_magic=$(read_header_metadata_value "$rootfs_file" 1 0)
if [ "$rootfs_magic" != "$PRELOAD_MAGIC" ]; then
	echo "ERROR: pre-load signature magic not found (got 0x$rootfs_magic, expected 0x$PRELOAD_MAGIC)"
	exit 1
fi
echo "Magic: OK (0x$PRELOAD_MAGIC)"

# --- Temp dir for signature blobs and key conversion ---
tmpdir=$(mktemp -d)
trap "rm -rf '$tmpdir'" EXIT

# --- Hardcoded sig spec (matches target-side script) ---
sig_algo=rsa4096
sig_padding_mode=pss
hash_algo=sha256
pubkey_format=pem

parse_algo_properties "$sig_algo" "$sig_padding_mode" "$hash_algo"

# --- Normalise public key to SubjectPublicKeyInfo (SPKI) format ---
# openssl dgst -verify requires SPKI ("BEGIN PUBLIC KEY").
# Convert from PKCS#1 ("BEGIN RSA PUBLIC KEY") if needed.
if grep -q "BEGIN RSA PUBLIC KEY" "$pubkey_path"; then
	echo "Key is PKCS#1 format, converting to SPKI..."
	openssl rsa -RSAPublicKey_in -in "$pubkey_path" -pubout -out "$tmpdir/pubkey.pem"
	pubkey_path="$tmpdir/pubkey.pem"
fi

# --- Parse header metadata ---
version=$(read_header_metadata_int "$rootfs_file" 1 1)
full_header_size=$(read_header_metadata_int "$rootfs_file" 1 2)
data_size=$(read_header_metadata_int "$rootfs_file" 1 3)
data_sig_offset=$(read_header_metadata_int "$rootfs_file" 1 4)

header_sig_offset=$HEADER_METADATA_LENGTH
# Both sigs are the same RSA key size; derive from offset_img_sig rather than
# the hardcoded algo — offset_img_sig = HEADER_METADATA_LENGTH + sig_size
sig_size=$((data_sig_offset - HEADER_METADATA_LENGTH))
rsa_bits=$((sig_size * 8))
header_sig_size=$sig_size
data_sig_size=$sig_size
data_offset=$full_header_size

echo "Header: version=$version full_header_size=$full_header_size data_offset=$data_offset data_size=$data_size"
echo "Signature: RSA-$rsa_bits (sig_size=$sig_size data_sig_offset=$data_sig_offset)"

# --- Authenticate header metadata ---
echo "Verifying header metadata signature..."
extract_raw_blob "$rootfs_file" $header_sig_offset $header_sig_size > "$tmpdir/header_metadata.sig"
extract_raw_blob "$rootfs_file" 0 $HEADER_METADATA_LENGTH | \
	openssl dgst -verify "$pubkey_path" -keyform "$pubkey_format" \
	-$hash_algo_name -sigopt rsa_padding_mode:$padding_algo_name \
	$openssl_options -signature "$tmpdir/header_metadata.sig"

# --- Check data signature checksum stored in header metadata ---
# Bytes 32-63 of the struct hold SHA-256(payload_sig). Verify it matches
# the actual bytes at data_sig_offset before doing the expensive RSA verify.
echo "Verifying data signature checksum..."
data_sig_shasum=$(read_header_metadata_value "$rootfs_file" $((checksum_len/8/4)) 8)
data_sig_actual_shasum=$(extract_raw_blob "$rootfs_file" $data_sig_offset $data_sig_size | sha256sum - | cut -d ' ' -f 1)
if [ "$data_sig_shasum" != "$data_sig_actual_shasum" ]; then
	echo "ERROR: data signature checksum mismatch"
	echo "  expected: $data_sig_shasum"
	echo "  actual:   $data_sig_actual_shasum"
	exit 1
fi
echo "Data signature checksum: OK"

# --- Authenticate data payload ---
echo "Verifying data payload signature..."
extract_raw_blob "$rootfs_file" $data_sig_offset $data_sig_size > "$tmpdir/data.sig"
extract_raw_blob "$rootfs_file" $data_offset $data_size | \
	openssl dgst -verify "$pubkey_path" -keyform "$pubkey_format" \
	-$hash_algo_name -sigopt rsa_padding_mode:$padding_algo_name \
	$openssl_options -signature "$tmpdir/data.sig"

echo "Authentication successful."
