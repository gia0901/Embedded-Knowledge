#!/usr/bin/env python3
# Giả một frame số đo gửi tới gw. Chạy: python3 -I spoof.py <ip gw> <dev> <temp> [--bad]
import socket, struct, sys
ip, dev, temp = sys.argv[1], int(sys.argv[2]), float(sys.argv[3])
magic = 0x0000 if "--bad" in sys.argv else 0x7E1D
body = struct.pack("!hI", int(temp * 100), 999999)      # temp x100, value bịa
frame = struct.pack("!HHIBBH", magic, dev, 1, 1, 0, len(body)) + body
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
s.sendto(frame, (ip, 5000))
print(f"đã gửi dev={dev} temp={temp} magic={magic:#06x} ({len(frame)} byte)")
