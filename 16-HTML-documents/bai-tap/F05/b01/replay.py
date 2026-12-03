#!/usr/bin/env python3
# Phát lại nguyên văn các frame UDP đã bắt được trong một file pcap. Chạy: python3 -I replay.py <pcap> <ip> <cổng>
import socket, struct, sys
data = open(sys.argv[1], "rb").read()
off, s, n = 24, socket.socket(socket.AF_INET, socket.SOCK_DGRAM), 0      # bỏ header toàn cục 24 byte của pcap
while off + 16 <= len(data):
    incl = struct.unpack("<I", data[off + 8:off + 12])[0]
    pkt = data[off + 16:off + 16 + incl]; off += 16 + incl
    if len(pkt) < 14 + 20 + 8: continue
    ihl = (pkt[14] & 0x0F) * 4                                          # Ethernet 14 byte, rồi IPv4
    payload = pkt[14 + ihl + 8:]
    s.sendto(payload, (sys.argv[2], int(sys.argv[3]))); n += 1
print(f"đã phát lại {n} frame")
