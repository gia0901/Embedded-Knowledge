#!/bin/bash
# Topology F05: dev (10.0.1.2) và atk (10.0.1.66) cùng LAN br0 của gw (10.0.1.1 | 10.0.2.1) <-> srv (10.0.2.2)
# atk là máy kẻ tấn công cắm vào cùng LAN với cảm biến. Chạy bằng root: sudo bash net.sh up | down | show
set -e
up() {
  for n in dev atk gw srv; do ip netns add $n; ip -n $n link set lo up; done
  ip -n gw link add br0 type bridge; ip -n gw addr add 10.0.1.1/24 dev br0; ip -n gw link set br0 up
  for p in "dev 10.0.1.2" "atk 10.0.1.66"; do set -- $p
    ip link add veth-$1 type veth peer name gw-$1
    ip link set veth-$1 netns $1; ip link set gw-$1 netns gw
    ip -n gw link set gw-$1 master br0; ip -n gw link set gw-$1 up
    ip -n $1 addr add $2/24 dev veth-$1; ip -n $1 link set veth-$1 up
    ip -n $1 route add default via 10.0.1.1
  done
  ip link add gw-srv type veth peer name veth-srv
  ip link set gw-srv netns gw; ip link set veth-srv netns srv
  ip -n gw addr add 10.0.2.1/24 dev gw-srv; ip -n gw link set gw-srv up
  ip -n srv addr add 10.0.2.2/24 dev veth-srv; ip -n srv link set veth-srv up
  ip -n srv route add default via 10.0.2.1
  ip netns exec gw sysctl -qw net.ipv4.ip_forward=1
  echo "up: dev 10.0.1.2, atk 10.0.1.66 -- br0 gw 10.0.1.1 | 10.0.2.1 -- srv 10.0.2.2"
}
down() { for n in dev atk gw srv; do ip netns del $n 2>/dev/null || true; done; echo down; }
show() { for n in dev atk gw srv; do echo "== $n"; ip -n $n -br addr; done; }
case "$1" in up) up;; down) down;; show) show;; *) echo "dùng: $0 up|down|show"; exit 1;; esac
