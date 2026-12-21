#!/bin/bash
set -xe

TCAML_SRC_DIR=tcaml-src

TCAML_RELEASE_SCRIPT=`realpath $0`
TCAML_DIR=`dirname $TCAML_RELEASE_SCRIPT`

in_param="$1"

WORK_DIR=`pwd`

cd $TCAML_DIR

git clone $TCAML_GIT_REPO $TCAML_SRC_DIR
TCAML_SRC_PATH=`realpath ${TCAML_SRC_DIR}`
cd $TCAML_SRC_DIR
git checkout $TCAML_GIT_SHA

cd $TCAML_DIR
if [[ $in_param == "model22" ]]; then
  TCAML_VER=`printf "#include <stdio.h>\nint main() {printf(\"%%d.%%d.%%d.%%d\",2,2,3,TCAML_VERSION_APP_PATCH);}"|gcc -x c++ -include $TCAML_SRC_DIR/app/tcaml_version.hpp - && ./a.out && rm -f a.out`
else
  TCAML_VER=`(\
    cat $TCAML_SRC_DIR/lib/tcaml.hpp | grep TCAML_VERSION_MODEL ;\
    printf "#include <stdio.h>\nint main() {printf(\"%%d.%%d.%%d.%%d\",TCAML_VERSION_MODEL_MAJOR,TCAML_VERSION_MODEL_MINOR,TCAML_VERSION_MODEL_PATCH,TCAML_VERSION_APP_PATCH);}" \
    ) \
  | gcc -x c++ -include $TCAML_SRC_DIR/app/tcaml_version.hpp - \
  && ./a.out && rm -f a.out`
fi
cd $WORK_DIR

RELEASE_BUILD_DIR=brcm_tcaml_v${TCAML_VER}

mkdir -p $RELEASE_BUILD_DIR

if [[ $in_param == "model22" ]]; then
  make -C $RELEASE_BUILD_DIR -f $TCAML_SRC_PATH/Makefile prepare_release_src TCAML_V2_2_MODEL='y'
else
  make -C $RELEASE_BUILD_DIR -f $TCAML_SRC_PATH/Makefile prepare_release_src
fi

for curr_profile in $PROFILES; do

make PROFILE=${curr_profile}_TCAML &> make.${curr_profile}.log

LAST_PROFILE=`cat .last_profile`
CHIP=`awk -e '/^BRCM_CHIP=/ {print substr($0,11); }'  targets/$LAST_PROFILE/$LAST_PROFILE`
cp targets/${curr_profile}_TCAML/fs.install/lib/libtcaml.so $RELEASE_BUILD_DIR/lib/libtcaml.so_${CHIP}.shipped 

make clean &> make.${curr_profile}.clean.log

done

tar czf brcm_tcaml_v${TCAML_VER}.tgz $RELEASE_BUILD_DIR
