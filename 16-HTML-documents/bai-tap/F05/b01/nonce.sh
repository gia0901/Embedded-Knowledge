#!/bin/bash
# Lab 1.3: dùng lại nonce với cùng khoá. Chạy: bash nonce.sh
set -e
K=$(openssl rand -hex 16); N1=$(openssl rand -hex 16)
xor3() { python3 -I -c "
import sys
a, b, c = (open(f, 'rb').read() for f in sys.argv[1:4])
n = min(len(a), len(b), len(c))
r = bytes(x ^ y ^ z for x, y, z in zip(a[:n], b[:n], c[:n]))
print(''.join(chr(x) if 32 <= x < 127 else '.' for x in r))" "$@"; }
# gw mã hoá hai bản tin bằng cùng khoá và CÙNG nonce (lỗi: nonce là hằng số trong code)
printf 'STATUS frames=1532 bad=0 rate=10 uid=0\n' > m1.txt      # trả lời STATUS: định dạng ai cũng biết
printf 'AUTH 7c1e4a90d2b35f68 user=admin role=root\n' > m2.txt  # bí mật
openssl enc -aes-128-ctr -K $K -iv $N1 -in m1.txt -out c1.bin
openssl enc -aes-128-ctr -K $K -iv $N1 -in m2.txt -out c2.bin
echo "c1: $(od -An -tx1 -N16 c1.bin | tr -d ' \n')..."
echo "c2: $(od -An -tx1 -N16 c2.bin | tr -d ' \n')..."
echo "=== kẻ nghe lén có c1, c2 (bắt trên dây) và đoán được m1 (định dạng STATUS):"
echo "c1 XOR c2 XOR m1 = $(xor3 c1.bin c2.bin m1.txt)"
echo "=== ca âm tính: bản tin thứ hai dùng nonce MỚI"
N2=$(openssl rand -hex 16)
openssl enc -aes-128-ctr -K $K -iv $N2 -in m2.txt -out c2b.bin
echo "c1 XOR c2' XOR m1 = $(xor3 c1.bin c2b.bin m1.txt)"
