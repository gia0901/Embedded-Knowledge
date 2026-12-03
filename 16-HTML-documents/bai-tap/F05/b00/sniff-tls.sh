#!/bin/bash
# Lab 0.2, ca âm tính: cùng "hub", cùng dòng AUTH, nhưng đi qua TLS. Chạy sau "sniff.sh hub": sudo bash sniff-tls.sh
cd /tmp
openssl req -x509 -newkey ec -pkeyopt ec_paramgen_curve:P-256 -keyout tls.key -out tls.crt \
        -days 1 -nodes -subj /CN=gw 2>/dev/null
# server TLS trên gw, in ra những gì nhận được
ip netns exec gw sh -c 'timeout 4 socat -u OPENSSL-LISTEN:7443,reuseaddr,cert=tls.crt,key=tls.key,verify=0 STDOUT >tls-srv.log 2>/dev/null &'
ip netns exec atk timeout 4 tcpdump -U -i veth-atk -s0 -w /tmp/atk-tls.pcap 'tcp port 7443' 2>/dev/null &
sleep 1
# cùng dòng AUTH, gửi qua TLS, client kiểm chứng chỉ của gw
ip netns exec dev sh -c 'printf "AUTH 7c1e4a90d2b35f68\n" | socat -u STDIN OPENSSL:10.0.1.1:7443,cafile=tls.crt,commonname=gw 2>/dev/null'
wait
echo "server TLS nhận được: $(cat tls-srv.log)"
echo "=== atk bắt được $(tcpdump -r atk-tls.pcap 2>/dev/null | wc -l) gói; số gói có token:"
tcpdump -r atk-tls.pcap -A 2>/dev/null | grep -a -c 7c1e4a90
