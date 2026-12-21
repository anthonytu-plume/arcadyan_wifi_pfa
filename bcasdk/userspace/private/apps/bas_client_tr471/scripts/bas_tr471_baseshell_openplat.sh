#!/bin/sh
while true
do
  rm -rf /local/lcm/tr471_crash
  send_cms_msg -c openplat 268436049 313 -e -D "tr471"
  rdd_tr471  &
  pid=$!
  wait $pid
  echo $? > /local/lcm/tr471_crash
  while true
  do
    pidof rdd_tr471  > /dev/null
    if [ $? -eq 1 ]; then
       break
    fi
    sleep 1
  done
  value=$(cat /local/lcm/tr471_crash)
  send_cms_msg -c openplat 268437516 313 -e -d $value -D "tr471"
done
