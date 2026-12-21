#!/bin/sh
while true
do
  rm -rf /local/lcm/rds_crash
  send_cms_msg -c openplat 268436049 313 -e -D "rds"
  rdd_rds  &
  pid=$!
  wait $pid
  echo $? > /local/lcm/rds_crash
  while true
  do
    pidof rdd_rds  > /dev/null
    if [ $? -eq 1 ]; then
       break
    fi
    sleep 1
  done
  value=$(cat /local/lcm/rds_crash)
  send_cms_msg -c openplat 268437516 313 -e -d $value -D "rds"
done
