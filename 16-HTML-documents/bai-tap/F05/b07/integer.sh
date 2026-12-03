#!/bin/bash
# Lab 7.2: lỗi số nguyên: thấy bằng cảnh báo trình biên dịch, UBSan, ASan; rồi sửa. Chạy: bash integer.sh
echo "=== cảnh báo khi build với -Wall -Wextra -Wconversion (bản gốc)"
gcc -O2 -Wall -Wextra -Wconversion -c int7.c -o /dev/null 2>&1 | grep -E 'warning' | sed 's/^int7.c://'
gcc -O2 -g -o int7 int7.c
gcc -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -o int7_san int7.c
gcc -O2 -g -DFIXED -o int7_fixed int7.c
echo "=== bản gốc, build thường"
for a in "reg 3" "reg -1" "batch 100 16" "batch 65535 65535"; do echo "$a:"; ./int7 $a; done
echo "=== bản gốc, ASan + UBSan"
./int7_san reg -1 2>&1 | grep -E 'ERROR|READ of|#[0-2] |is located' | sed 's/0x[0-9a-f]*/0x…/g' | head -5
./int7_san batch 65535 65535 2>&1 | grep -E 'runtime error|cấp' | sed 's/^/  /'
echo "=== bản sửa"
for a in "reg 3" "reg -1" "batch 100 16" "batch 65535 65535"; do echo "$a:"; ./int7_fixed $a; done
