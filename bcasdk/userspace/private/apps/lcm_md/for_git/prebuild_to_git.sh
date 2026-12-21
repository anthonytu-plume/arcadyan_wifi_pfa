#!/bin/bash
#this script file copies necessary opensource prebuilt libraries to
#the git build directory.   This is used for testing the openplat-lite code
#before releasing to the customers.   This file can also used as a reference
#on all the opensource dependency of openplat-lite core code.
#
if [ $# -eq 0 ]; then
  echo "Usage: prebuild_to_git.sh <source directory> <git directory>"
  exit 1
fi
if [ $# -lt 2 ]; then
  BUILD_DIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )
else
  BUILD_DIR=$2
fi
SRC_DIR=$1
SRC_LIBS_DIR=$SRC_DIR/userspace/public/libs
BAS_DIR=$SRC_DIR/userspace/private/apps/basd2/bas
BCM_FSBUILD_DIR=$BUILD_DIR/fs.build
BCM_FSINSTALL_DIR=$BUILD_DIR/fs.install
FSBUILD_PUBLIC_INC_DIR=$BCM_FSBUILD_DIR/public/include
FSBUILD_PUBLIC_LIB_DIR=$BCM_FSBUILD_DIR/public/lib
FSBUILD_PRIVATE_INC_DIR=$BCM_FSBUILD_DIR/private/include
FSBUILD_PRIVATE_LIB_DIR=$BCM_FSBUILD_DIR/private/lib
CURL_SRC_DIR=$SRC_LIBS_DIR/curl/libcurl
CURL_LIB_DIR=$CURL_SRC_DIR/lib/.libs
NGHTTP2_LIB_DIR=$SRC_LIBS_DIR/nghttp2/libnghttp2/lib/.libs
EXPAT_SRC_DIR=$SRC_LIBS_DIR/expat/expat-2.5.0/lib
EXPAT_LIB_DIR=$EXPAT_SRC_DIR/.libs
CJSON_SRC_DIR=$SRC_LIBS_DIR/cjson/cjson
CJSON_LIB_DIR=$CJSON_SRC_DIR
JSONC_SRC_DIR=$SRC_LIBS_DIR/jsonc/json-c-0.17
JSONC_LIB_DIR=$JSONC_SRC_DIR/../obj
UV_SRC_DIR=$SRC_LIBS_DIR/libuv/uv/include
UV_LIB_DIR=$SRC_LIBS_DIR/libuv/uv/.libs/
URIPARSER_SRC_DIR=$SRC_LIBS_DIR/uriparser/uriparser/include
URIPARSER_LIB_DIR=$SRC_LIBS_DIR/uriparser/uriparser
OPENSSL_SRC_DIR=$SRC_LIBS_DIR/openssl/openssl-3.1.2
OPENSSL_LIB_DIR=$OPENSSL_SRC_DIR
PAHOMQTT_SRC_DIR=$SRC_LIBS_DIR/paho.mqtt.c/paho-mqtt3/src
PAHOMQTT_LIB_DIR=$PAHOMQTT_SRC_DIR
SQLITE_SRC_DIR=$SRC_LIBS_DIR/sqlite/sqlite
SQLITE_LIB_DIR=$SRC_LIBS_DIR/sqlite/objs/armhfp/.libs
WEBSOCKETS_SRC_DIR=$SRC_LIBS_DIR/websockets/libwebsockets
WEBSOCKETS_LIB_DIR=$WEBSOCKETS_SRC_DIR/lib
mkdir -p $FSBUILD_PUBLIC_INC_DIR
mkdir -p $FSBUILD_PUBLIC_LIB_DIR
mkdir -p $FSBUILD_PRIVATE_INC_DIR
mkdir -p $FSBUILD_PRIVATE_LIB_DIR
cp -rf $CURL_SRC_DIR/include/curl $FSBUILD_PUBLIC_INC_DIR
cp -P $CURL_LIB_DIR/libcurl.so* $FSBUILD_PUBLIC_LIB_DIR
cp -P $NGHTTP2_LIB_DIR/libnghttp2.so* $FSBUILD_PUBLIC_LIB_DIR
mkdir -p $FSBUILD_PUBLIC_INC_DIR/expat
cp -f $EXPAT_SRC_DIR/expat.h $FSBUILD_PUBLIC_INC_DIR/expat
cp -f $EXPAT_SRC_DIR/expat_external.h $FSBUILD_PUBLIC_INC_DIR/expat
cp -P $EXPAT_LIB_DIR/libexpat.so* $FSBUILD_PUBLIC_LIB_DIR
mkdir -p $FSBUILD_PUBLIC_INC_DIR/cjson
cp -f $CJSON_SRC_DIR/cJSON.h $FSBUILD_PUBLIC_INC_DIR/cjson
cp -P $CJSON_LIB_DIR/libcjson.so* $FSBUILD_PUBLIC_LIB_DIR
mkdir -p $FSBUILD_PUBLIC_INC_DIR/json-c
cp -f $JSONC_SRC_DIR/*.h $FSBUILD_PUBLIC_INC_DIR/json-c
cp -f $JSONC_LIB_DIR/*.h $FSBUILD_PUBLIC_INC_DIR/json-c
cp -P $JSONC_LIB_DIR/libjson-c.so* $FSBUILD_PUBLIC_LIB_DIR
cp -f $UV_SRC_DIR/uv.h $FSBUILD_PUBLIC_INC_DIR
cp -rf $UV_SRC_DIR/uv $FSBUILD_PUBLIC_INC_DIR
cp -P $UV_LIB_DIR/libuv.so* $FSBUILD_PUBLIC_LIB_DIR
cp -rf $URIPARSER_SRC_DIR/uriparser $FSBUILD_PUBLIC_INC_DIR
cp -P $URIPARSER_LIB_DIR/*.* $FSBUILD_PUBLIC_LIB_DIR
cp -rf $OPENSSL_SRC_DIR/include/openssl $FSBUILD_PUBLIC_INC_DIR
cp -P $OPENSSL_LIB_DIR/libcrypto.so* $FSBUILD_PUBLIC_LIB_DIR
cp -P $OPENSSL_LIB_DIR/libssl.so* $FSBUILD_PUBLIC_LIB_DIR
cp -f $PAHOMQTT_SRC_DIR/MQTT*.h $FSBUILD_PUBLIC_INC_DIR
cp -P $PAHOMQTT_LIB_DIR/libpaho-mqtt3*.so* $FSBUILD_PUBLIC_LIB_DIR
cp -f $SQLITE_SRC_DIR/*.h $FSBUILD_PUBLIC_INC_DIR
cp -P $SQLITE_LIB_DIR/libsqlite3.so* $FSBUILD_PUBLIC_LIB_DIR
cp -f $WEBSOCKETS_SRC_DIR/include/libwebsockets.h $FSBUILD_PUBLIC_INC_DIR
cp -f $WEBSOCKETS_SRC_DIR/include/lws_config.h $FSBUILD_PUBLIC_INC_DIR
cp -rf $WEBSOCKETS_SRC_DIR/include/libwebsockets $FSBUILD_PUBLIC_INC_DIR
cp -P $WEBSOCKETS_LIB_DIR/libwebsockets.so* $FSBUILD_PUBLIC_LIB_DIR
cp -f $BAS_DIR/core/include/*.h $FSBUILD_PRIVATE_INC_DIR
cp -f $BAS_DIR/core/common/*.h $FSBUILD_PRIVATE_INC_DIR
cp -f $BAS_DIR/out.rg/core/libbas-client.so $FSBUILD_PRIVATE_LIB_DIR
