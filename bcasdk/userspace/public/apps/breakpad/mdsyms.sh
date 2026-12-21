#!/bin/bash
SCRIPT=mdsyms.sh

usage() {
   echo "This script is used to generate symbol tar file for breakpad use"
   echo "note: dump_syms regard as put in the same directory as this script"
   echo ""
   echo "usage: $SCRIPT <fsdir> <outfile>"\\n
   echo "Where:"
   echo " fsdir                 --Specify the debug fs folder"
   echo " outfile                --Specify the output file"
   exit 1
}

# if user put an illegal arguments - print usage and exit
if [ $# -ne 2 ]; then
    usage
fi

FS_PATH=$1
OUT_FILE=$2
TOOL_PATH="$(dirname $(which $0))"
DUMP_SYMS=dump_syms.v2024.02.16
SYM_TAR=breakpad_symbols.gz


bas_bcas_dump_syms() {
    pushd $tdir 1> /dev/null
    local IFS=$'\n'

    local src=$1
    local dest=$2
    local new=$1
    if [ $# -ge 3 ]; then
        new=$3
    fi
#   echo dump_syms src=$src, dest=$dest, new=$new

    for i in $(find -L $src -type d \( -name 'run' -o -name 'tmp' \) -prune -o \
        -not -type d ! -name '*.ko' -exec file -L -F ' ' {} \; | grep ELF | grep 'not stripped' | awk '{ print $1 }')
    do
        s=$dest/${i/$src/$new}.sym
        s=${s/.debug}
        mkdir -p $(dirname $s)
#       echo Dumping $i to $s
        $TOOL_PATH/$DUMP_SYMS -d  $i > $s
    done
    popd 1> /dev/null
}

bas_bcas_link_syms() {
    pushd $tdir 1> /dev/null
    local IFS=$'\n'

    local src=$1
    local dest=$2
    local new=$1
    if [ $# -ge 3 ]; then
        new=$3
    fi
#   echo link_syms src=$src, dest=$dest, new=$new
    for i in $(find -L $src -type d \( -name 'run' -o -name 'tmp' \) -prune -o \
    -xtype l -print);
    do
        j=$(readlink $i)
        j=${j#/}
#       echo $i is linked to $j
        s=$dest/${i/$src/$new}
        s=${s/.debug}
        if [ -d $dest/$j ]; then
#           echo Linking directory $j to $s
            rm -rf $s
            ln -s $j $s
        elif [ -e $(dirname $s)/$j.sym ]; then
            s=$s.sym
#           echo Linking file $s to $j.sym
            rm -f $s
            ln -s $j.sym $s
        fi
    done
    popd 1> /dev/null
}

bas_bcas_tar_syms() {
    pushd $tdir 1> /dev/null
    cd out
    tar -czf ../$SYM_TAR *
    popd 1> /dev/null
    mv $tdir/$SYM_TAR $1
    echo $OUT_FILE is generated.
    rm -rf $tdir
}



tdir="$(mktemp -d)"
echo using temp dir $tdir
bas_bcas_dump_syms $FS_PATH out ""
bas_bcas_link_syms $FS_PATH out ""
bas_bcas_tar_syms $OUT_FILE

