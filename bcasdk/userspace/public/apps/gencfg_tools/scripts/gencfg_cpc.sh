#!/bin/bash

if [ -f /data/ipaddr ]
then
 	echo "configure  network address from /data/ipaddr "
 	ip=`cat /data/ipaddr | awk '{print $1}'`
 	mask=`cat /data/ipaddr | awk '{print $3}'`

	echo "Assigning ip address $ip netmask $mask to br0 "
	brctl addbr br0
	brctl stp br0 off
	brctl setfd br0 0
	ifconfig br0 $ip netmask $mask up
fi

[ -f /usr/sbin/inetd ] && /usr/sbin/inetd
[ -f /bin/sshd ] &&  /bin/sshd -r /data/dropbear_rsa_host_key -r /data/dropbear_dss_host_key > /dev/null 2>&1


if [ -f /data/route.conf ]
then
echo "add default gw from /data/route.conf"
	route add default gw `cat /data/route.conf`
fi
