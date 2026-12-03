#!/bin/bash
# Lab 10.2: bản FIXED, cổng UDP 502 (<1024 cần quyền). Bốn cách khởi động, xem uid, capability, PING. Chạy: sudo bash privs.sh
cd "$(dirname "$0")"
cp gw10_fixed gw10_fcap && setcap cap_net_bind_service=+ep gw10_fcap        # bản có file capability
cp gw.conf gw-gw.conf && chown root:gw gw-gw.conf && chmod 640 gw-gw.conf    # khởi động bằng gw thì gw phải đọc được khoá
PGR=/proc/sys/net/ipv4/ping_group_range; old=$(cat $PGR)
AS_GW="setpriv --reuid=gw --regid=gw --clear-groups"
run() {   # $1 = mô tả, còn lại = lệnh khởi động
  local name=$1; shift
  echo "=== $name"
  "$@" > /tmp/gw10.log 2>&1 & local pid=$!; sleep 0.6
  if ! kill -0 $pid 2>/dev/null; then sed 's/^/  /' /tmp/gw10.log; return; fi
  python3 adm.py 7000 "AUTH s3cret-adm1n" "STATUS" "PING 127.0.0.1" "PING 127.0.0.1;id" | grep -v AUTH | grep -v '^  OK'
  echo "  tiến trình: $(ps -o user=,pid=,comm= --ppid $pid | head -1 | tr -s ' ') (helper) | NoNewPrivs=$(awk '/NoNewPrivs/{print $2}' /proc/$pid/status)"
  kill $pid; wait $pid 2>/dev/null
}
run "A. user gw, không có quyền gì"             $AS_GW ./gw10_fixed -U 502 -c gw-gw.conf
echo "1 0" > $PGR
run "B1. root bind rồi tự bỏ quyền (-u gw), ping_group_range = 1 0"  ./gw10_fixed -U 502 -u gw
echo "0 2147483647" > $PGR          # giá trị systemd đặt trên Ubuntu cài đủ
run "B2. như B1, ping_group_range = 0 2147483647"  ./gw10_fixed -U 502 -u gw
run "C. user gw + file capability (setcap)"     $AS_GW ./gw10_fcap -U 502 -c gw-gw.conf
run "D. user gw + ambient capability (như systemd AmbientCapabilities=)" \
    $AS_GW --inh-caps=+net_bind_service --ambient-caps=+net_bind_service ./gw10_fixed -U 502 -c gw-gw.conf
echo "$old" > $PGR
echo "=== giải mã CapEff"
capsh --decode=0000000000000400
