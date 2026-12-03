#!/usr/bin/env python3
# Bài 10: client cổng quản trị của gw10: gửi từng dòng, in câu trả lời. Chạy: python3 adm.py <port> "AUTH ..." "STATUS" ...
import socket, sys, time
s = socket.create_connection(("127.0.0.1", int(sys.argv[1])), timeout=3)
s.recv(256)                                   # bỏ dòng chào
for cmd in sys.argv[2:]:
    s.sendall(cmd.encode() + b"\n")
    time.sleep(1.2 if cmd.startswith("PING") else 0.2)
    try:
        s.settimeout(0.3); out = s.recv(4096).decode(errors="replace").rstrip("\n")
    except (socket.timeout, ConnectionResetError):
        out = "(không có trả lời)"
    except OSError as e:
        out = f"(lỗi: {e.strerror})"
    print(f"> {cmd}")
    for line in (out.split("\n") if out else ["(kết nối đã đóng)"]):
        print(f"  {line}")
