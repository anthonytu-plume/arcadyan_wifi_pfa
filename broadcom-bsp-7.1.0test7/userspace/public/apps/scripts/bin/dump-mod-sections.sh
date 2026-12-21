#!/bin/sh
MODS=$*

SECTION_LIST="text data data..read_mostly rodata bss text.hot text.unlikely \
  ARM.exidx ARM.extab ARM.exidx.text.unlikely ARM.exidx.init.text ARM.exidx.exit.text"

function get_section() {
  local result

  result=$(cat ${SECTIONS}/.${1})
  if [ ! -z "${result}" ]; then
    result="-s .${1} ${result}"
  else
    result=""
  fi
  echo ${result}
}

if [ -z "${MODS}" ]; then
  MODS=$(cat /proc/modules | cut -d" " -f1)
fi

for MOD in ${MODS}; do
  SECTIONS=/sys/module/${MOD}/sections

  ARGS=""
  CONCAT=""
  for s in ${SECTION_LIST}; do
    S=$(get_section ${s})
    ARGS="${ARGS} ${S}"
    CONCAT="${CONCAT}${S}"
  done

  if [ ! -z "${CONCAT}" ]; then
    echo "${MOD}.ko${ARGS}"
  fi
done
