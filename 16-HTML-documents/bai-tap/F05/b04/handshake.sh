#!/bin/bash
# Lab 4.1: nhìn một lần bắt tay TLS trên dây, rồi giải mã nó bằng file khoá phiên.
# Cần topology (sudo bash ../common/net.sh up) và setup.sh. Chạy: sudo bash handshake.sh [1.2]
V=${1:-1.3}
rm -f /tmp/hs.pcap /tmp/keys.log
ip netns exec gw ./tls_server -N 1 > /tmp/hs-srv.log &
ip netns exec gw tcpdump -i br0 -U -s0 -w /tmp/hs.pcap tcp port 8443 2>/dev/null &
sleep 0.5
ip netns exec dev env SSLKEYLOGFILE=/tmp/keys.log ./tls_client -a 10.0.1.1 -n gw.lab -s "STATUS token=7c1e4a90" $([ $V = 1.2 ] && echo -V 1.2)
sleep 0.5; kill %2 2>/dev/null; wait 2>/dev/null
echo "=== trên dây (không có khoá): $(tshark -r /tmp/hs.pcap 2>/dev/null | wc -l) gói, $(stat -c %s /tmp/hs.pcap) byte pcap"
tshark -r /tmp/hs.pcap -Y tls -T fields -e frame.number -e ip.src -e frame.len -e _ws.col.Info 2>/dev/null
names=$(tshark -r /tmp/hs.pcap -Y tls.handshake.certificate -T fields -e x509sat.printableString -e x509sat.uTF8String 2>/dev/null | tr '\t\n,' '   ' | xargs)
echo "=== tên trong chứng chỉ đọc được trên dây: ${names:-(không thấy, chứng chỉ đã được mã hoá)}"
echo "=== tìm chuỗi token trong pcap: $(grep -c -a 'token=' /tmp/hs.pcap) lần"
echo "=== có file khoá phiên ($(wc -l < /tmp/keys.log) dòng), cùng pcap đó:"
tshark -r /tmp/hs.pcap -o tls.keylog_file:/tmp/keys.log -Y tls -T fields -e frame.number -e ip.src -e _ws.col.Info 2>/dev/null
tshark -r /tmp/hs.pcap -o tls.keylog_file:/tmp/keys.log -q -z follow,tls,ascii,0 2>/dev/null | grep -E 'token'
rm -f /tmp/keys.log            # file khoá phiên = bản rõ của phiên: xoá ngay sau khi debug
