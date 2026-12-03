#!/bin/bash
# Lab 7.4: byte đệm chưa khởi tạo đi ra mạng. Chạy: bash leak.sh
gcc -O0 -g -Wall -Wpadded -o leak7 leak7.c 2>&1 | grep -E 'warning' | sed 's/^leak7.c://'
gcc -O0 -g -Wall -DFIXED -o leak7_fixed leak7.c
echo "=== bản gốc";     ./leak7
echo "=== Valgrind";     valgrind -q ./leak7 2>&1 | grep -E 'uninitialised|Address .* is|at 0x|by 0x' | sed 's/==[0-9]*== //; s/0x[0-9A-F]*: //' | head -4
echo "=== bản sửa";      ./leak7_fixed
echo "=== Valgrind";     valgrind -q ./leak7_fixed 2>&1 | grep -c uninitialised | sed 's/^/  số cảnh báo: /'
