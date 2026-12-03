#!/bin/bash
# Phía nhà sản xuất: tạo manifest cho một firmware và ký. Chạy: bash release.sh <fw.bin> <version> <target> <khoá riêng> <thư mục ra>
set -e
fw=$1; ver=$2; tgt=$3; key=$4; out=$5; mkdir -p $out
cp $fw $out/fw.bin
printf 'version=%s\ntarget=%s\nsize=%s\nsha256=%s\n' $ver $tgt $(stat -c %s $fw) $(sha256sum $fw | cut -d' ' -f1) > $out/manifest.txt
openssl pkeyutl -sign -inkey $key -rawin -in $out/manifest.txt -out $out/manifest.sig
