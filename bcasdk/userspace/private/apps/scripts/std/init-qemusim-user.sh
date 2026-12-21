#!/bin/sh
bs /d/rdd/cso off # cso : not supported by simulator
echo "4 4 1 7" > /proc/sys/kernel/printk
if [ -f /data/init-qemusim-user.sh ] ; then
  echo exec /data/init-qemusim-user.sh
  /data/init-qemusim-user.sh
fi
