#!/bin/sh -ex

encryptor=$1
key_map=$2
key_hint=$3
options=$4
keydir=$5
keys="${@:6}"

keyring=obj/binaries/image_key.keyring

for key_entry in $keys; do
    if [[ $key_entry =~ ^([^:]+):(.+)$ ]]; then
        name=${BASH_REMATCH[1]}
        keyfile=${BASH_REMATCH[2]}

        if [ ! -f $keyfile ]; then
            echo "Error: Key file $keyfile not found"
            exit 1
        fi

        keyfile_size=$(stat -c %s $keyfile)
        encfile="$keydir/$(basename $keyfile).enc"
        $encryptor $key_map "$options" $key_hint $key_hint $keyfile $encfile

        encrypted_hex=$(xxd -p "$encfile" | tr -d '\n')

        # Append to keyring file
        echo "${name}:${encrypted_hex}" >> $keyring
        echo "${name}_SIZE:${keyfile_size}" >> $keyring
        echo "${name}_FILE:${keyfile}" >> $keyring
    fi
done
