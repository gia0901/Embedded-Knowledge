#!/bin/bash
# Lab 11.3: dm-verity cho rootfs chỉ đọc: tạo cây hash, kiểm, sửa 1 byte trong file cấu hình, ký root hash.
# veritysetup format/verify chạy hoàn toàn ở userspace; mount thật cần kernel có dm-verity. Chạy: sudo bash verity.sh
set -e
rm -rf vt; mkdir -p vt/rootfs/etc/gw vt/rootfs/usr/bin && cd vt
printf 'token=s3cret-adm1n\nbackend=10.0.2.2\n' > rootfs/etc/gw/gw.conf
head -c 3000000 /dev/urandom > rootfs/usr/bin/gw                       # "binary" 3 MB giả
mkfs.ext4 -q -d rootfs rootfs.img 64M >/dev/null 2>&1
echo "=== 1. tạo cây hash"
veritysetup format rootfs.img rootfs.hash > fmt.txt
grep -E 'Data blocks|Hash blocks|Hash algorithm|Root hash' fmt.txt | tr -s ' \t' ' '
root=$(awk '/Root hash/{print $3}' fmt.txt)
echo "image $(( $(stat -c %s rootfs.img) / 1048576 )) MiB, cây hash $(( $(stat -c %s rootfs.hash) / 1024 )) KiB"
echo "=== 2. kiểm toàn bộ image"
s=$(date +%s.%N); veritysetup verify rootfs.img rootfs.hash $root && printf 'verify -> OK (%.3f s)\n' "$(echo "$(date +%s.%N) - $s" | bc)"
echo "=== 3. kẻ tấn công sửa 1 byte trong /etc/gw/gw.conf ngay trên image"
blk=$(debugfs -R "bmap /etc/gw/gw.conf 0" rootfs.img 2>/dev/null)
echo "gw.conf nằm ở block $blk (offset $((blk * 4096)))"
printf 'X' | dd of=rootfs.img bs=1 seek=$((blk * 4096 + 6)) conv=notrunc status=none
veritysetup verify rootfs.img rootfs.hash $root 2>&1 || echo "verify -> HỎNG (mã thoát $?)"
echo "=== 4. kẻ tấn công tạo lại cây hash cho image đã sửa"
evil=$(veritysetup format rootfs.img evil.hash | awk '/Root hash/{print $3}')
echo "root hash mới: $evil"; echo "root hash gốc: $root"
echo "=== 5. root hash phải đến từ nguồn đã ký: ký bằng khoá của Lab 11.1, kiểm lúc boot"
printf '%s' $root > roothash.txt
openssl pkeyutl -sign -inkey ../keys/vendor.key -rawin -in roothash.txt -out roothash.sig
openssl pkeyutl -verify -pubin -inkey ../keys/vendor.pub -rawin -in roothash.txt -sigfile roothash.sig
printf '%s' $evil > evil.txt                      # root hash của image đã sửa, chữ ký cũ
openssl pkeyutl -verify -pubin -inkey ../keys/vendor.pub -rawin -in evil.txt -sigfile roothash.sig || true
