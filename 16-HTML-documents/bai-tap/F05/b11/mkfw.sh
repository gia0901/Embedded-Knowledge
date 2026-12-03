#!/bin/bash
# Lab 11.1: phía nhà sản xuất: tạo khoá ký, build 5 bản firmware giả, viết manifest và ký. Chạy: bash mkfw.sh
# "Firmware" ở đây là một script nhỏ để Lab 11.2 chạy thử được; 2.2 là bản lỗi, không khởi động nổi.
set -e
mkdir -p keys pkgs
[ -f keys/vendor.key ] || openssl genpkey -algorithm ed25519 -out keys/vendor.key
openssl pkey -in keys/vendor.key -pubout -out keys/vendor.pub
mkpkg() {   # $1 = version, $2 = security_version, $3 = mã thoát khi "khởi động" (0 = tốt)
  local d=pkgs/fw-$1; mkdir -p $d
  printf '#!/bin/sh\n# gw-fw %s\n[ %s = 0 ] && echo "gw-fw %s: dịch vụ chạy" || echo "gw-fw %s: không mount được /data"\nexit %s\n' \
    "$1" "$3" "$1" "$1" "$3" > $d/fw.bin
  printf 'name=gw-fw\nversion=%s\nsecurity_version=%s\nsize=%s\nsha256=%s\n' \
    "$1" "$2" "$(stat -c %s $d/fw.bin)" "$(sha256sum $d/fw.bin | cut -d' ' -f1)" > $d/manifest.txt
  openssl pkeyutl -sign -inkey keys/vendor.key -rawin -in $d/manifest.txt -out $d/manifest.sig
  echo "$d: version $1, security_version $2, chữ ký $(stat -c %s $d/manifest.sig) byte"
}
mkpkg 1.0 1 0; mkpkg 1.1 1 0; mkpkg 2.0 2 0; mkpkg 2.1 2 0; mkpkg 2.2 2 1
