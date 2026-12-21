#!/bin/bash
set -e

usage() {
    echo "Usage: $0 -d <input_dtb> -k <public_key.pem> -o <output_dtb> [-n <node_path>]"
    echo "  -d  Input DTB file"
    echo "  -k  RSA public key PEM file"
    echo "  -o  Output DTB file"
    echo "  -n  FDT node path (default: /image/pre-load/sig)"
    exit 1
}

NODE=/image/pre-load/sig

while getopts "d:k:o:n:" opt; do
    case $opt in
        d) DTB_SRC="$OPTARG" ;;
        k) PEM="$OPTARG"     ;;
        o) DTB_OUT="$OPTARG" ;;
        n) NODE="$OPTARG"    ;;
        *) usage ;;
    esac
done

[ -z "$DTB_SRC" ] && { echo "ERROR: missing -d"; usage; }
[ -z "$PEM"     ] && { echo "ERROR: missing -k"; usage; }
[ -z "$DTB_OUT" ] && { echo "ERROR: missing -o"; usage; }

DER=$(mktemp /tmp/preload-pub-XXXXXX.der)
trap "rm -f $DER" EXIT

# Extract DER-encoded RSAPublicKey (PKCS#1) from public key
# U-Boot's rsa_parse_pub_key expects SEQUENCE{INTEGER,INTEGER}, not SPKI
openssl rsa -pubin -in "$PEM" -RSAPublicKey_out -outform DER -out "$DER" 2>/dev/null \
    || { echo "ERROR: could not parse RSA public key $PEM"; exit 1; }

# Derive algorithm and signature size from key bit-width
BITS=$(openssl rsa -pubin -in "$PEM" -text -noout 2>/dev/null \
       | grep -o '[0-9]* bit' | grep -o '[0-9]*')
[ -z "$BITS" ] && { echo "ERROR: could not determine key size from $PEM"; exit 1; }

ALGO="sha256,rsa${BITS}"
SIG_SIZE=$((BITS / 8))

FINAL_NODE="/pre-load-export${NODE}"
 
echo "Key: ${BITS}-bit RSA"
echo "  algo-name:      $ALGO"
echo "  padding-name:   pss"
echo "  signature-size: $SIG_SIZE bytes"
echo "  node:           $FINAL_NODE"

# Copy and pad DTB to make room for the new node + binary key blob
PADDED=$(mktemp /tmp/dtb-padded-XXXXXX.dtb)
trap "rm -f $DER $PADDED" EXIT
dtc -q -I dtb -O dtb -p 1024 "$DTB_SRC" -o "$PADDED"
cp "$PADDED" "$DTB_OUT"

# Create node hierarchy and set all properties
fdtput -cp "$DTB_OUT" "$FINAL_NODE"

# Mark every node in the path with bootph-all so fdtgrep preserves the full subtree
node=""
for part in $(echo "$FINAL_NODE" | tr '/' ' '); do
    node="$node/$part"
    fdtput "$DTB_OUT" "$node" bootph-all
done

fdtput -ts "$DTB_OUT" "$FINAL_NODE" algo-name      "$ALGO"
fdtput -ts "$DTB_OUT" "$FINAL_NODE" padding-name   "pss"
fdtput -tu "$DTB_OUT" "$FINAL_NODE" signature-size "$SIG_SIZE"
fdtput -ts "$DTB_OUT" "$FINAL_NODE" mandatory      "yes"
fdtput -t hhx "$DTB_OUT" "$FINAL_NODE" public-key \
    $(hexdump -v -e '1/1 "0x%02x "' "$DER")

echo ""
echo "Output: $DTB_OUT"
echo ""
echo "Injected node:"
fdtdump "$DTB_OUT" 2>/dev/null | grep -A 12 "pre-load"
