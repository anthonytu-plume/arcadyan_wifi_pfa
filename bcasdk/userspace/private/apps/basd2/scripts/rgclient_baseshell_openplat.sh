#!/bin/sh

# Validate required commands before starting the loop
if ! command -v send_cms_msg >/dev/null 2>&1; then
    echo "$(basename "$0"): Error: send_cms_msg command not found"
    exit 1
fi

if ! command -v rgclient >/dev/null 2>&1; then
    echo "$(basename "$0"): Error: rgclient command not found"
    exit 1
fi

while true
do
  rm -rf /local/lcm/rgclient_crash
  send_cms_msg -c openplat 268436049 313 -e -D "rgclient"
  rgclient &
  pid=$!
  wait $pid
  echo $? > /local/lcm/rgclient_crash
  while true
  do
    pidof rgclient > /dev/null
    if [ $? -eq 1 ]; then
       break
    fi
    sleep 1
  done
  value=$(cat /local/lcm/rgclient_crash)
  send_cms_msg -c openplat 268437516 313 -e -d $value -D "rgclient"
done
