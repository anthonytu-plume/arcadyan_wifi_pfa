#!/bin/sh
while true
do
  rm -rf /local/rg_crash
  bas_rg  &
  pid=$!
  wait $pid
  echo $? > /local/rg_crash
  while true
  do
    pidof bas_rg  > /dev/null
    if [ $? -eq 1 ]; then
       break
    fi
    sleep 1
  done
  value=$(cat /local/rg_crash)
  send_cms_msg -c openplat 268437516 313 -e -d $value -D "rg"
done
