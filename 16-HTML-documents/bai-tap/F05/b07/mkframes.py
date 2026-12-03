#!/usr/bin/env python3
"""Lab 7.1: sinh frame thử cho frame7. Chạy: python3 mkframes.py"""
import struct
def frame(len_field, payload):
    return struct.pack(">HHIBBH", 0x7E1D, 7, 1, 3, 0, len_field) + payload
open("ok.bin", "wb").write(frame(4, b"ping"))
open("short.bin", "wb").write(frame(200, b"ping"))        # header nói 200 byte, thật ra chỉ có 4
open("huge.bin", "wb").write(frame(65535, b""))           # len lớn nhất có thể
print("ok.bin 16 byte, short.bin 16 byte (len=200), huge.bin 12 byte (len=65535)")
