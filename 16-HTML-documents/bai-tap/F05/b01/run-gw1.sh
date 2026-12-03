#!/bin/bash
# Lab 1.4: gw1 chỉ nhận frame AES-256-GCM. Chạy: sudo bash run-gw1.sh
set -e
cd "$(dirname "$0")"
bash ../common/net.sh down >/dev/null 2>&1 || true
pkill -f '/tmp/gw|nc -lk' 2>/dev/null || true
bash ../common/net.sh up
gcc -O2 -Wno-format-truncation -o /tmp/gw1 gw1.c frame_aead.c -lcrypto
gcc -O2 -o /tmp/sensor1 sensor1.c frame_aead.c -lcrypto
mkdir -p /tmp/gw1d/keys && cd /tmp/gw1d
openssl rand -hex 32 > keys/dev7.key; chmod 600 keys/dev7.key       # khoá của thiết bị 7, gw giữ một bản
cp keys/dev7.key /tmp/dev7.key                                      # bản trong cảm biến (cấp lúc sản xuất)
printf 'token=7c1e4a90d2b35f68\napikey=sk_live_4f9a2b7e81c03d55\nbackend=10.0.2.2\n' > gw.conf
ip netns exec srv sh -c 'nc -lk 9000 >/tmp/bk.log 2>&1 &'
sleep 0.2
ip netns exec gw sh -c 'cd /tmp/gw1d; /tmp/gw1 gw.conf >/tmp/gw1.out 2>&1 & echo $! >/tmp/gw.pid'
sleep 0.3; cat /tmp/gw1.out
