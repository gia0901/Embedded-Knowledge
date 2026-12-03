#!/bin/bash
# Lab 11.1: cài lần lượt các gói, kể cả gói bị sửa, ký bằng khoá lạ, và bản cũ đã ký đúng. Chạy: bash attack.sh
gcc -O2 -Wall -o ota11 ota11.c -lcrypto
rm -rf state evil; mkdir -p state evil
try() { echo "=== $1"; ./ota11 keys/vendor.pub "$2" state; }
try "cài 1.0"                                   pkgs/fw-1.0
try "cài 2.0 (bản vá bảo mật)"                  pkgs/fw-2.0
cp -r pkgs/fw-2.0 evil/img; printf '\x01' | dd of=evil/img/fw.bin bs=1 seek=20 conv=notrunc status=none
try "2.0 bị sửa 1 byte trong image"             evil/img
cp -r pkgs/fw-2.0 evil/man; sed -i 's/^version=2.0/version=9.9/' evil/man/manifest.txt
try "2.0 bị sửa version trong manifest"         evil/man
cp -r pkgs/fw-2.0 evil/key; openssl genpkey -algorithm ed25519 -out evil/k.pem
openssl pkeyutl -sign -inkey evil/k.pem -rawin -in evil/key/manifest.txt -out evil/key/manifest.sig
try "2.0 ký lại bằng khoá của kẻ tấn công"      evil/key
try "1.0 gốc, chữ ký đúng (hạ cấp về bản có lỗ hổng)" pkgs/fw-1.0
try "1.1 gốc, chữ ký đúng, security_version 1"  pkgs/fw-1.1
try "2.1 (cùng security_version 2)"             pkgs/fw-2.1
try "2.0 lại (hạ cấp trong cùng mức bảo mật)"   pkgs/fw-2.0
