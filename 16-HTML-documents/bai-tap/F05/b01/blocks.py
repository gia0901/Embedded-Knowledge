#!/usr/bin/env python3
# In một file như lưới 32 x 12 "điểm ảnh", mỗi điểm là một khối 16 byte.
# Khối giống nhau thì cùng ký hiệu: thấy được mẫu lặp mà không cần giải mã.
# Chạy: python3 -I blocks.py <file> [--mk out]   (--mk: tạo ảnh gốc hình mũi tên)
import sys
W, H, B = 32, 12, 16
if "--mk" in sys.argv:
    art = ["................................",
           "...........#....................",
           "...........##...................",
           "...........###..................",
           "...........####.................",
           "...######################.......",
           "...#######################......",
           "...######################.......",
           "...........####.................",
           "...........###..................",
           "...........##...................",
           "...........#...................."]
    with open(sys.argv[sys.argv.index("--mk") + 1], "wb") as f:
        for row in art:
            for c in row:
                f.write((b"\xff" if c == "#" else b"\x00") * B)   # mỗi điểm ảnh = 16 byte giống nhau
    sys.exit()
data = open(sys.argv[1], "rb").read()[: W * H * B]
sym, out = {}, []
glyphs = ".#@%&*+=-:ox"
for i in range(0, len(data), B):
    blk = data[i:i + B]
    if blk not in sym:
        sym[blk] = glyphs[len(sym)] if len(sym) < len(glyphs) else "?"
    out.append(sym[blk])
for r in range(H):
    print("".join(out[r * W:(r + 1) * W]))
print(f"{len(data) // B} khối, {len(sym)} khối khác nhau")
