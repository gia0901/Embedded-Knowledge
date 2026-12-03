#!/usr/bin/env python3
# Lab 9.2: tạo một cấu hình hợp lệ làm hạt giống (seed) cho fuzzer. Chạy: python3 mkseed.py seeds/valid.bin
import sys
tlv = lambda t, v: bytes([t, len(v)]) + v
cfg = b"GWC\x02" + tlv(0x01, b"gw-lab") + tlv(0x02, bytes.fromhex("001601bb")) \
    + tlv(0x10, b"op-admin") + tlv(0x7e, bytes(range(16)))
open(sys.argv[1], "wb").write(cfg)
print(f"{sys.argv[1]}: {len(cfg)} byte = magic + HOST + PORTS(22,443) + AUTH + KEY(16)")
