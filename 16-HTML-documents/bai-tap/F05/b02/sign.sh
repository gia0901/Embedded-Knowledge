#!/bin/bash
# Lab 2.1: ký firmware bằng Ed25519; thiết bị chỉ giữ khoá công khai. Chạy: bash sign.sh
set -e
echo "=== nhà sản xuất: sinh cặp khoá (một lần, khoá riêng cất kỹ)"
openssl genpkey -algorithm ed25519 -out vendor.key
openssl pkey -in vendor.key -pubout -out vendor.pub
openssl pkey -in vendor.key -noout -text | head -1
echo "khoá riêng PEM: $(wc -c < vendor.key) byte, khoá công khai PEM: $(wc -c < vendor.pub) byte"
cat vendor.pub
head -c 1048576 /dev/urandom > fw.bin
openssl pkeyutl -sign -inkey vendor.key -rawin -in fw.bin -out fw.sig
echo "chữ ký: $(wc -c < fw.sig) byte cho firmware $(wc -c < fw.bin) byte"
echo "=== thiết bị: chỉ có vendor.pub"
v() { openssl pkeyutl -verify -pubin -inkey "$1" -rawin -in "$2" -sigfile "$3" 2>&1 | head -1; }
echo "firmware gốc          : $(v vendor.pub fw.bin fw.sig)"
cp fw.bin fw-mod.bin; python3 -I -c "b=bytearray(open('fw-mod.bin','rb').read()); b[4096]^=1; open('fw-mod.bin','wb').write(b)"
echo "firmware sửa 1 bit    : $(v vendor.pub fw-mod.bin fw.sig)"
openssl genpkey -algorithm ed25519 -out atk.key; openssl pkey -in atk.key -pubout -out atk.pub
openssl pkeyutl -sign -inkey atk.key -rawin -in fw-mod.bin -out fw-mod.sig
echo "kẻ tấn công tự ký     : $(v vendor.pub fw-mod.bin fw-mod.sig)"
echo "(cùng chữ ký, kiểm bằng khoá của chính kẻ tấn công: $(v atk.pub fw-mod.bin fw-mod.sig))"
