#!/bin/bash
# Lab 6.4: đường hầm WireGuard giữa dev (10.0.1.2) và srv (10.0.2.2), đi xuyên qua gw.
# Dùng wireguard-go (userspace) vì kernel lab không có module wireguard; trên máy thật dùng module kernel.
# Cần topology và gói wireguard-tools, wireguard-go. Chạy: sudo bash wg.sh   (dọn: sudo bash wg.sh down)
export WG_I_PREFER_BUGGY_USERSPACE_TO_POLISHED_KMOD=1
down() { pkill -x wireguard-go; sleep 0.3; for n in dev srv atk; do ip -n $n link del wg-$n 2>/dev/null; done; rm -f /var/run/wireguard/wg-*.sock; }
[ "$1" = down ] && { down; exit; }
down
umask 077; mkdir -p wgkeys
for n in dev srv atk; do wg genkey > wgkeys/$n.key; wg pubkey < wgkeys/$n.key > wgkeys/$n.pub; done
up() {   # $1 netns, $2 địa chỉ trong hầm
  ip netns exec $1 wireguard-go wg-$1 > /dev/null 2>&1      # tên giao diện khác nhau: socket điều khiển dùng chung /var/run
  ip netns exec $1 wg set wg-$1 private-key wgkeys/$1.key listen-port 51820
  ip -n $1 addr add $2/24 dev wg-$1; ip -n $1 link set wg-$1 up
}
up dev 10.99.0.1; up srv 10.99.0.2; up atk 10.99.0.66
ip netns exec dev wg set wg-dev peer $(cat wgkeys/srv.pub) endpoint 10.0.2.2:51820 allowed-ips 10.99.0.2/32
ip netns exec srv wg set wg-srv peer $(cat wgkeys/dev.pub) allowed-ips 10.99.0.1/32    # srv chỉ biết khoá của dev
ip netns exec atk wg set wg-atk peer $(cat wgkeys/srv.pub) endpoint 10.0.2.2:51820 allowed-ips 10.99.0.2/32

echo "=== 1. dev gửi một bản tin UDP qua hầm tới srv; gw bắt gói ở giữa"
ip netns exec srv timeout 6 socat -u UDP-RECV:5000,bind=10.99.0.2 OPEN:/tmp/srv-rx.txt,creat,trunc 2>/dev/null &
ip netns exec gw timeout 3 tcpdump -i gw-srv -U -s0 -w /tmp/wg.pcap udp 2>/dev/null &
sleep 0.5
ip netns exec dev ping -c1 -W2 10.99.0.2 > /dev/null && echo "ping trong hầm: OK"
printf 'READING t=25.00\n' | ip netns exec dev socat -u - UDP:10.99.0.2:5000
wait %2
ip netns exec dev wg show wg-dev latest-handshakes | awk '{print "bắt tay gần nhất: " (systime()-$2) " s trước"}'
echo "gw thấy (mọi gói, cổng):"
tshark -r /tmp/wg.pcap -T fields -e ip.src -e ip.dst -e udp.dstport -e udp.length -e wg.type 2>/dev/null |
  awk '{t=$5==1?"handshake init":$5==2?"handshake resp":$5==4?"data":"?"; printf "  %s -> %s:%s  UDP %3d byte  %s\n",$1,$2,$3,$4,t}'
echo "tìm chữ READING trong pcap: $(grep -a -c READING /tmp/wg.pcap) lần"

echo "=== 2. atk phát lại gói data đã bắt (gửi thẳng tới srv:51820)"
pkt=$(tshark -r /tmp/wg.pcap -Y 'wg.type == 4' -T fields -e udp.payload 2>/dev/null | tail -1)
ip netns exec atk python3 -I -c "import socket,sys; s=socket.socket(socket.AF_INET,socket.SOCK_DGRAM); [s.sendto(bytes.fromhex(sys.argv[1]),('10.0.2.2',51820)) for _ in range(3)]" $pkt
sleep 0.5
echo "srv nhận được trong hầm: $(wc -l < /tmp/srv-rx.txt) dòng: $(cat /tmp/srv-rx.txt)"

echo "=== 3. atk có wireguard nhưng srv không biết khoá công khai của atk"
ip netns exec srv timeout 3 tcpdump -i veth-srv -U -s0 -w /tmp/wg2.pcap udp port 51820 2>/dev/null &
sleep 0.3
echo "atk ping 10.99.0.2 trong hầm: $(ip netns exec atk ping -c2 -W1 10.99.0.2 | grep -o "[0-9]* received")"
wait %3 2>/dev/null || wait
tshark -r /tmp/wg2.pcap -T fields -e ip.src -e wg.type 2>/dev/null | sort | uniq -c | awk '{t=$3==1?"handshake init":$3==2?"handshake resp":"data"; print "  srv thấy " $1 " gói " t " từ " $2}'
ip netns exec srv wg show wg-srv | grep -E 'peer|endpoint|transfer' | sed 's/^/  /'
