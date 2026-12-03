#!/bin/bash
# Lab 7.1: lỗi đọc quá biên khi tin trường độ dài. Chạy: bash overread.sh
python3 mkframes.py
gcc -O2 -g -Wall -o frame7 frame7.c
gcc -O1 -g -fsanitize=address -fno-omit-frame-pointer -o frame7_asan frame7.c
gcc -O2 -g -Wall -DFIXED -o frame7_fixed frame7.c
echo "=== bản gốc, build thường"
for f in ok short huge; do printf '%-6s ' $f; ./frame7 $f.bin; done
echo "=== bản gốc, build ASan (frame short.bin)"
./frame7_asan short.bin 2>&1 | grep -E 'ERROR|READ of|#[0-3] |is located|allocated by' | sed 's/0x[0-9a-f]*/0x…/g' | head -8
echo "=== bản sửa"
for f in ok short huge; do printf '%-6s ' $f; ./frame7_fixed $f.bin; done
