#!/bin/bash
#
# jail_install.sh install -m 755 python3 //bin
# invoke
# install -m 755 python3 ${INSTALL_DIR}/bin
# see comment in the Makefile (look up the jail_install.sh), for more information
#
arr=("$@")
N=0
while [ $N -lt $# ]; do
  N=$((N+1))
  if [ "${arr[${N}]:0:2}" == "//" ]; then
    arr[${N}]=${INSTALL_DIR}${arr[${N}]:1}
  fi
done
${arr[@]}
