#!/bin/sh
while true
do
  rm -rf /local/openplat_crash
  send_cms_msg -c openplat 268436049 313 -e -D "openplat"
  rdd_client_openplat  &
  pid=$!
  wait $pid
  echo $? > /local/openplat_crash
  while true
  do
    pidof rdd_client_openplat  > /dev/null
    if [ $? -eq 1 ]; then
       break
    fi
    sleep 1
  done
  value=$(cat /local/openplat_crash)
  send_cms_msg -c openplat 268437516 313 -e -d $value -D "openplat"
done
