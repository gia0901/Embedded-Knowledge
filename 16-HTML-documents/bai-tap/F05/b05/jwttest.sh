#!/bin/bash
# Lab 5.3: tám token thử, kiểm bằng bản chặt và bản ngây thơ. Chạy: bash jwttest.sh
set -e
python3 mkjwt.py
echo "=== payload của token hợp lệ: ai cầm token cũng đọc được (JWT ký, KHÔNG mã hoá)"
cut -d. -f2 tokens/1-hop-le.jwt | python3 -c "import sys,base64; s=sys.stdin.read().strip(); print(base64.urlsafe_b64decode(s+'='*(-len(s)%4)).decode())"
gcc -O2 -Wall -Wextra -o jwtcheck jwtcheck.c -lcrypto -lcjson
echo "=== bản CHẶT (chấp nhận: in sub và role; từ chối: in lý do)"
./jwtcheck auth.pub tokens/*.jwt
echo "=== bản NGÂY THƠ (tin alg trong header, không kiểm exp/iss/aud)"
./jwtcheck -n auth.pub tokens/*.jwt
