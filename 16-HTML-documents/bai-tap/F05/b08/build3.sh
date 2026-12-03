#!/bin/bash
# Lab 8.1: build gw (Bài 0, ../common/gw.c) ba kiểu rồi so. Chạy: bash build3.sh
SRC=../common/gw.c
# 1. "toolchain trần": giống nhiều SDK nhà cung cấp hay toolchain cross tự build, không có mặc định nào
gcc -O2 -o gw_bare $SRC -fno-stack-protector -no-pie -U_FORTIFY_SOURCE -fcf-protection=none \
    -fno-stack-clash-protection -Wl,-z,norelro -Wl,-z,lazy -Wl,-z,execstack 2>/dev/null
# (2>/dev/null: bỏ cảnh báo -Wformat-truncation của gw.c, chuyện của Bài 10)
# 2. mặc định của GCC trên Ubuntu 24.04 (không thêm cờ nào)
gcc -O2 -o gw_ubuntu $SRC 2>/dev/null
# 3. khuyến nghị (OpenSSF Compiler Options Hardening Guide), ghi rõ để không phụ thuộc toolchain
HARD="-O2 -D_FORTIFY_SOURCE=3 -D_GLIBCXX_ASSERTIONS -fstack-protector-strong -fstack-clash-protection \
 -fcf-protection=full -fPIE -pie -ftrivial-auto-var-init=zero -fstrict-flex-arrays=3 -fno-delete-null-pointer-checks \
 -Wl,-z,relro -Wl,-z,now -Wl,-z,noexecstack -Wl,--as-needed"
gcc $HARD -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3 -o gw_hard $SRC 2>/dev/null
bash hardcheck.sh gw_bare gw_ubuntu gw_hard
