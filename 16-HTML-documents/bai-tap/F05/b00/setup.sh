#!/bin/bash
# Dựng topology và chạy gw v0 "hở". Chạy: sudo bash setup.sh
cd "$(dirname "$0")"
bash ../common/net.sh up
gcc -O2 -g -o /tmp/gw ../common/gw.c 2>/dev/null
gcc -O2 -o /tmp/sensor ../common/sensor.c
printf 'token=7c1e4a90d2b35f68\napikey=sk_live_4f9a2b7e81c03d55\nbackend=10.0.2.2\n' > /tmp/gw.conf
chmod 644 /tmp/gw.conf                       # cố ý "hở": ai cũng đọc được
ip netns exec srv sh -c 'nc -lk 9000 >/tmp/bk.log 2>&1 &'
sleep 0.2
ip netns exec gw sh -c 'cd /tmp; ./gw gw.conf >/tmp/gw.out 2>&1 & echo $! >/tmp/gw.pid'
sleep 0.4; echo "gw pid $(cat /tmp/gw.pid)"
