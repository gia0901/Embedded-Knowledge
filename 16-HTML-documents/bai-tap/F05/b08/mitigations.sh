#!/bin/bash
# Lab 8.2: một lỗi, ba build. Chạy: bash mitigations.sh
gcc -O2 -o smash_bare   smash8.c -fno-stack-protector -U_FORTIFY_SOURCE
gcc -O2 -o smash_canary smash8.c -fstack-protector-strong -U_FORTIFY_SOURCE
gcc -O2 -o smash_full   smash8.c -fstack-protector-strong -D_FORTIFY_SOURCE=3 2>/dev/null
run() { "$@" 2>&1; rc=$?; [ $rc -ge 128 ] && echo "  -> chết bởi tín hiệu $(kill -l $((rc-128)))" || echo "  -> mã thoát $rc"; }
echo "=== build bare, chỉ tràn 8 byte (24 byte vào mảng 16): không ai phát hiện"
run ./smash_bare loop 24 2>/dev/null
for v in memcpy loop; do
  for b in bare canary full; do
    echo "=== $v, build $b, 40 byte vào mảng 16"
    run ./smash_$b $v 40 2>/dev/null | grep -v '^\s*$' | sed 's/^\*\*\*/  ***/'
  done
done
