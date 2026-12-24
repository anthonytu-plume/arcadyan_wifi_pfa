#!/bin/sh

SRC=/usr/ccsp/EasyMesh/Data_Elements_JSON_Schema_v3.0.json
DST=/nvram/Data_Elements_JSON_Schema_v3.0.json

if [ ! -f "$SRC" ]; then
	echo_t "Error: File Data_Elements_JSON_Schema_v3.0.json not Found"
	exit 1
fi

if [ ! -f "$DST" ]; then
	cp -f "$SRC" "$DST"
fi

