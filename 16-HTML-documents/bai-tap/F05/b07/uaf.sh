#!/bin/bash
# Lab 7.3: use-after-free: build thường im lặng, ASan và Valgrind thấy. Chạy: bash uaf.sh
echo "=== build bản gốc: GCC 12+ đôi khi tự thấy"
gcc -O2 -g -Wall -o uaf7 uaf7.c 2>&1 | grep -m1 "warning"
gcc -O1 -g -fsanitize=address -fno-omit-frame-pointer -o uaf7_asan uaf7.c
gcc -O2 -g -Wall -DFIXED -o uaf7_fixed uaf7.c
echo "=== bản gốc, build thường";  ./uaf7
echo "=== bản gốc, Valgrind";      valgrind -q ./uaf7 2>&1 | grep -E 'Invalid read|at 0x|by 0x|Address .* inside' | sed 's/==[0-9]*== //; s/0x[0-9A-F]*: //' | head -5
echo "=== bản gốc, ASan";          ./uaf7_asan 2>&1 | grep -E 'ERROR|READ of|#[0-1] |freed by|previously allocated' | sed 's/0x[0-9a-f]*/0x…/g' | head -6
echo "=== bản sửa, ASan";          gcc -O1 -g -fsanitize=address -DFIXED -o uaf7_fixed_asan uaf7.c && ./uaf7_fixed_asan
