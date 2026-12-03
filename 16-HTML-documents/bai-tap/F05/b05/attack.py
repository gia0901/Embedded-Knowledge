#!/usr/bin/env python3
"""Lab 5.4: thử login như kẻ tấn công trực tuyến. Chạy: python3 attack.py <guess|timing> [giây]
guess : thử danh sách 60 mật khẩu cho user 'an' trong tối đa N giây (mặc định 20), in kết quả.
timing: đo thời gian trả lời trung bình cho user có thật và user không tồn tại."""
import socket, sys, time
s = socket.create_connection(("127.0.0.1", 7200)); f = s.makefile("rw")
def login(u, p):
    f.write(f"LOGIN {u} {p}\n"); f.flush(); return f.readline().strip()
if sys.argv[1] == "guess":
    budget = float(sys.argv[2]) if len(sys.argv) > 2 else 20
    words = [f"gw{i:04d}" for i in range(1, 60)] + ["gw@2024"]        # mật khẩu thật nằm cuối danh sách
    t0, tried, locked = time.time(), 0, 0
    for w in words:
        while True:
            if time.time() - t0 > budget:
                print(f"hết {budget:.0f} s: thử được {tried}/{len(words)}, bị LOCKED {locked} lần, CHƯA tìm ra"); sys.exit()
            r = login("an", w)
            if r != "LOCKED": break
            locked += 1; time.sleep(0.2)
        tried += 1
        if r == "OK":
            print(f"TÌM RA sau {tried} lần thử, {time.time() - t0:.1f} s, bị LOCKED {locked} lần"); sys.exit()
else:
    for u in ("an", "khongco"):
        t0 = time.time()
        for i in range(4): login(u, f"sai{i}")          # 4 < ngưỡng khoá 5
        print(f"user {u:8s}: {(time.time() - t0) / 4 * 1000:6.1f} ms mỗi lần")
