#!/bin/bash
set -e

TFLITE_DIR=$1
CHIP=$2

if [ -z "$TFLITE_DIR" ] || [ -z "$CHIP" ]; then
    echo "Usage: $0 <tflite_dir> <chip>"
    exit 1
fi

cd "$TFLITE_DIR" || exit 1

for file in tcaml.tflite-*; do
    if [[ -f "$file" && ! "$file" == *.bstm* ]]; then
        version="${file#tcaml.tflite-}"
        echo "Compiling $file for chip $CHIP..."
        rm -f "tcaml.bstm.${CHIP}-${version}"
        ../../../../bstorm/build_x86_native/bstorm_tflite_compiler "$file"
        
        if [ -f "${file}.bstm" ]; then
            mv "${file}.bstm" "tcaml.bstm.${CHIP}-${version}"
            echo "Successfully created tcaml.bstm.${CHIP}-${version}"
        else
            echo "Error: ${file}.bstm was not generated."
            exit 1
        fi
    fi
done