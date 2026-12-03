#!/usr/bin/env python3
# In file nhị phân dạng hex, 16 byte một dòng, kèm ASCII. Thay cho xxd (không có sẵn trên mọi máy). Chạy: python3 hexd.py <file>...
import sys
for fn in sys.argv[1:]:
    d = open(fn, 'rb').read()
    print(f"{fn.split('/')[-1][:20]}: {len(d)} byte")
    for i in range(0, len(d), 16):
        c = d[i:i+16]
        print(f"  {i:04x}  {c.hex(' '):<47}  {''.join(chr(b) if 32 <= b < 127 else '.' for b in c)}")
