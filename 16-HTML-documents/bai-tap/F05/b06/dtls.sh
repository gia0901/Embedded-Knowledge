#!/bin/bash
# Lab 6.3: DTLS 1.2 với PSK (không chứng chỉ) giữa dev và gw: bắt tay qua UDP, cookie chống giả IP, chi phí mỗi bản tin.
# Cần topology. Chạy: sudo bash dtls.sh   (s_client DTLS không tự thoát khi hết stdin, nên bọc timeout)
PSK=$(openssl rand -hex 32)                               # khoá chung riêng cho dev-007, cấp lúc sản xuất
rm -f /tmp/d.pcap
ip netns exec gw timeout 4 tcpdump -i br0 -U -s0 -w /tmp/d.pcap udp port 4444 2>/dev/null &
sleep 0.3
(sleep 3) | timeout 4 ip netns exec gw openssl s_server -dtls1_2 -listen -naccept 1 -accept 4444 -nocert -psk $PSK -psk_identity dev-007 \
   -cipher PSK-AES128-GCM-SHA256 -quiet > /tmp/dsrv.log 2>&1 &
sleep 0.5
(echo "READING t=25.00"; sleep 1) | timeout 2 ip netns exec dev openssl s_client -dtls1_2 -connect 10.0.1.1:4444 -psk $PSK \
   -psk_identity dev-007 -cipher PSK-AES128-GCM-SHA256 -quiet > /dev/null 2>&1
wait
echo "=== gw nhận: $(grep -a READING /tmp/dsrv.log)"
echo "=== trên dây:"
tshark -r /tmp/d.pcap -T fields -e frame.number -e ip.src -e udp.length -e _ws.col.Info 2>/dev/null | sed 's/\t/  /g'
echo "=== bản tin 16 byte \"READING t=25.00\\n\" thành bao nhiêu byte UDP:"
tshark -r /tmp/d.pcap -Y 'dtls.record.content_type == 23' -T fields -e udp.length 2>/dev/null | head -1 | awk '{print "  UDP payload " $1-8 " byte = 16 dữ liệu + " $1-8-16 " byte DTLS (header 13 + nonce 8 + tag 16)"}'
echo "=== khoá sai (atk đoán PSK):"
ip netns exec gw timeout 4 tcpdump -i br0 -U -s0 -w /tmp/d2.pcap udp port 4444 2>/dev/null &
sleep 0.3
(sleep 3) | timeout 3.5 ip netns exec gw openssl s_server -dtls1_2 -listen -naccept 1 -accept 4444 -nocert -psk $PSK -psk_identity dev-007 \
   -cipher PSK-AES128-GCM-SHA256 -quiet > /tmp/dsrv2.log 2>&1 &
sleep 0.5
(echo "READING t=99.00"; sleep 3) | timeout 3 ip netns exec atk openssl s_client -dtls1_2 -connect 10.0.1.1:4444 \
   -psk $(openssl rand -hex 32) -psk_identity dev-007 -cipher PSK-AES128-GCM-SHA256 -quiet > /dev/null 2>&1
wait
tshark -r /tmp/d2.pcap -T fields -e frame.time_relative -e ip.src -e _ws.col.Info 2>/dev/null | awk -F'\t' '{printf "  %5.2f s  %s  %s\n", $1, $2, $3}'
echo "  gw nhận: $(grep -a READING /tmp/dsrv2.log || echo '(không gì)')"
