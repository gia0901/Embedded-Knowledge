#!/bin/bash
# Lab 6.2: ba chế độ chống phát lại trên mạng đảo thứ tự và lặp gói, rồi atk phát lại frame đã bắt.
# Cần topology (sudo bash ../common/net.sh up). Chạy: sudo bash window.sh
set -e
gcc -O2 -Wall -Wextra -o rx6 rx6.c ../b01/frame_aead.c -I../b01 -lcrypto
gcc -O2 -Wall -Wextra -o tx6 tx6.c ../b01/frame_aead.c -I../b01 -lcrypto
openssl rand -hex 32 > dev7.key
for mode in none strict window; do
  ip netns exec gw ./rx6 $mode dev7.key 1 &
  ip netns exec gw timeout 2 tcpdump -i br0 -U -s0 -w /tmp/w.pcap udp port 5000 2>/dev/null &
  sleep 0.4
  ip netns exec dev ./tx6 10.0.1.1 7 200 dev7.key > /tmp/tx.out
  wait %2 || true
  ip netns exec atk python3 -I ../b01/replay.py /tmp/w.pcap 10.0.1.1 5000 > /dev/null   # atk phát lại tất cả
  wait %1
done
cat /tmp/tx.out
