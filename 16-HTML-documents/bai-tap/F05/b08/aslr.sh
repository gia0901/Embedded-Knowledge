#!/bin/bash
# Lab 8.3: ASLR + PIE. Chạy: bash aslr.sh
gcc -O2 -o aslr_pie aslr8.c
gcc -O2 -no-pie -o aslr_nopie aslr8.c
echo "kernel.randomize_va_space = $(cat /proc/sys/kernel/randomize_va_space)   (2 = stack, mmap, heap đều ngẫu nhiên)"
echo "=== PIE, 3 lần";      for i in 1 2 3; do ./aslr_pie; done
echo "=== không PIE, 3 lần"; for i in 1 2 3; do ./aslr_nopie; done
echo "=== PIE nhưng tắt ASLR cho tiến trình này (setarch -R), 2 lần"; for i in 1 2; do setarch -R ./aslr_pie; done
