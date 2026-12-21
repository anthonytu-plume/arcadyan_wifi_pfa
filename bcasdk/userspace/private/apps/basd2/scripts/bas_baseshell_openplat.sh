#!/bin/sh

### Use uboot environment parameters first.
if [ -e /proc/environment/baspurl ]
then
    url=`cat /proc/environment/baspurl`
fi

if [ -e /proc/environment/basdbglevel ]
then
    basdbglevel=`cat /proc/environment/basdbglevel`
fi

if [ -e /proc/environment/ethaddr ]
then
    id=`cat /proc/environment/ethaddr`
fi

# Validate required variables and commands before starting the loop
if [ -z "$url" ]; then
    echo "$(basename "$0"): Error: baspurl not found or empty"
    exit 1
fi

if [ -z "$id" ]; then
    echo "$(basename "$0"): Error: ethaddr not found or empty"
    exit 1
fi

if ! command -v send_cms_msg >/dev/null 2>&1; then
    echo "$(basename "$0"): Error: send_cms_msg command not found"
    exit 1
fi

if ! command -v rdd >/dev/null 2>&1; then
    echo "$(basename "$0"): Error: bas command not found"
    exit 1
fi

while true
do
  rm -rf /local/lcm/bas_crash
  send_cms_msg -c openplat 268436049 313 -e -D "basd"
  rdd run -d $basdbglevel -b $url -t rg-eth -i $id -c /etc/bas/ca.crt -p /var/bas/bas.cache &
  pid=$!
  wait $pid
  echo $? > /local/lcm/bas_crash
  while true
  do
    pidof rdd > /dev/null
    if [ $? -eq 1 ]; then
       break
    fi
    sleep 1
  done
  value=$(cat /local/lcm/bas_crash)
  send_cms_msg -c openplat 268437516 313 -e -d $value -D "basd"
done
