#!/bin/bash
# Lab 10.3: (1) strace liệt kê syscall gw10 dùng lúc chạy bình thường; (2) bật seccomp (-s): bản gốc bị chèn lệnh thì
# bị kernel giết; bản FIXED vẫn chạy PING nhờ helper tách trước khi khoá. Chạy: sudo bash seccomp.sh
cd "$(dirname "$0")"
udp() { python3 -c "import socket;s=socket.socket(2,2);s.settimeout(1);[s.sendto(b'\x7e\x1d'+bytes(10),('127.0.0.1',5000)) for _ in range(3)];print('  udp: 3 frame ->', s.recv(16))"; }
PGR=/proc/sys/net/ipv4/ping_group_range; old=$(cat $PGR); echo "0 2147483647" > $PGR   # như Lab 10.2 B2
echo "=== 1. syscall tiến trình chính dùng, từ execve tới khi thoát (strace -c, không theo tiến trình con)"
strace -c -o /tmp/st.txt ./gw10_fixed -u gw > /dev/null 2>&1 & sp=$!; sleep 0.8
udp >/dev/null; python3 adm.py 7000 "AUTH s3cret-adm1n" "STATUS" "PING 127.0.0.1" "QUIT" > /dev/null
pkill -P $sp -x gw10_fixed; timeout 5 tail --pid=$sp -f /dev/null
awk 'NR>2 && $NF!="total" && $NF!~/^-/{print $NF}' /tmp/st.txt | sort | tr '\n' ' '; echo
echo "   ($(awk 'NR>2 && $NF!="total" && $NF!~/^-/' /tmp/st.txt | wc -l) syscall; phần lớn chỉ dùng lúc khởi động: execve, openat, bind, setuid...)"
for bin in gw10 gw10_fixed; do
  echo "=== 2. $bin -u gw -s"
  ./$bin -u gw -s > /tmp/gw10.log 2>&1 & pid=$!; sleep 0.5
  head -1 /tmp/gw10.log; udp
  python3 adm.py 7000 "AUTH s3cret-adm1n" "STATUS" "PING 127.0.0.1" "PING 127.0.0.1 >/dev/null; id" | grep -v '^  OK' | grep -v AUTH
  sleep 0.3
  if kill -0 $pid 2>/dev/null; then echo "  gw còn chạy"; kill $pid; wait $pid 2>/dev/null
  else wait $pid; st=$?; echo "  gw đã chết, mã thoát $st = 128 + $((st-128)) ($(kill -l $((st-128))))"; fi
done
echo "$old" > $PGR
