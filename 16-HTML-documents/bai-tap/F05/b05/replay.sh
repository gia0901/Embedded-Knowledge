#!/bin/bash
# Lab 5.2: kẻ nghe lén bắt câu trả lời của dev-007 trên dây rồi gửi lại y nguyên.
# Token tĩnh: lần gửi lại được nhận. Challenge–response: bị từ chối.
# gw chạy trong netns gw, dev và atk trong netns của mình (topology Bài 0). Chạy: sudo bash replay.sh
gcc -O2 -Wall -Wextra -o crauth crauth.c -lcrypto || exit 1
mkdir -p keys
head -c 32 /dev/urandom > keys/dev-007.key; head -c 32 /dev/urandom > fake.key; chmod 600 keys/*.key fake.key
for mode in -s ""; do
  echo "=== $([ -n "$mode" ] && echo 'TOKEN TĨNH' || echo 'CHALLENGE–RESPONSE')"
  ip netns exec gw ./crauth server $mode -N 3 > srv.log &
  ip netns exec gw timeout 1.5 tcpdump -i br0 -U -s0 -w /tmp/cr.pcap tcp port 7100 2>/dev/null &
  sleep 0.5
  echo "-- dev-007 thật:";           ip netns exec dev env GW_IP=10.0.1.1 ./crauth client dev-007 keys/dev-007.key
  wait %2 2>/dev/null                                      # tcpdump tự dừng sau 1,5 s
  sniffed=$(tshark -r /tmp/cr.pcap -Y tcp.payload -T fields -e tcp.payload 2>/dev/null | python3 -c 'import sys; [sys.stdout.buffer.write(bytes.fromhex(l.strip())) for l in sys.stdin if l.strip()]' | grep -a '^RESP')
  echo "-- atk bắt được (cổng mirror, Lab 0.2): ${sniffed:0:40}..."
  echo "-- atk gửi lại y nguyên:";   ip netns exec atk env GW_IP=10.0.1.1 ./crauth replay "$sniffed"
  echo "-- atk đoán bằng khoá khác:"; ip netns exec atk env GW_IP=10.0.1.1 ./crauth client dev-007 fake.key
  wait %1; cat srv.log
done
