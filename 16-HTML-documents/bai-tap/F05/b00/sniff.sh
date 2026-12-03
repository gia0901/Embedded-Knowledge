#!/bin/bash
# Lab 0.2: nghe lén cổng quản trị 7000 từ máy atk cùng LAN. Chạy sau setup.sh: sudo bash sniff.sh [hub]
# "hub": chép mọi frame vào/ra cổng của dev sang cổng của atk (tc mirred), như một hub cũ,
#        một cổng SPAN/mirror quên tắt, hay một switch bị tràn bảng MAC.
G="ip netns exec gw"
$G tc qdisc del dev gw-dev clsact 2>/dev/null
if [ "$1" = hub ]; then
  $G tc qdisc add dev gw-dev clsact
  $G tc filter add dev gw-dev ingress u32 match u32 0 0 action mirred egress mirror dev gw-atk
  $G tc filter add dev gw-dev egress  u32 match u32 0 0 action mirred egress mirror dev gw-atk
fi
ip netns exec atk timeout 4 tcpdump -U -i veth-atk -s0 -w /tmp/atk.pcap 'tcp port 7000' 2>/dev/null &
sleep 1
# người vận hành đăng nhập từ dev và xem trạng thái
ip netns exec dev sh -c 'printf "AUTH 7c1e4a90d2b35f68\nSTATUS\nQUIT\n" | nc -q1 10.0.1.1 7000'
wait
echo "=== atk bắt được $(tcpdump -r /tmp/atk.pcap 2>/dev/null | wc -l) gói, trong đó:"
tcpdump -r /tmp/atk.pcap -A 2>/dev/null | grep -a -o -E 'AUTH [0-9a-f]+|frames=[^ ]+ bad=[^ ]+' || echo "(không đọc được gì của phiên)"
