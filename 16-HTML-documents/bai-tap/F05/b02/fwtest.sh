#!/bin/bash
# Lab 2.4: bảy bản cập nhật, một bản hợp lệ. Chạy: bash fwtest.sh
set -e
openssl genpkey -algorithm ed25519 -out vendor.key; openssl genpkey -algorithm ed25519 -out atk.key
PUB=$(openssl pkey -in vendor.key -pubout -outform DER | tail -c 32 | od -An -tx1 | tr -d ' \n')
echo "khoá công khai nhúng vào thiết bị: $PUB"
gcc -O2 -Wall -Wextra -o fwverify fwverify.c -lcrypto -DVENDOR_PUB=\"$PUB\"
head -c 2000000 /dev/urandom > fw6.bin; head -c 1500000 /dev/urandom > fw3.bin
bash release.sh fw6.bin 6 gw-01 vendor.key ok                  # bản hợp lệ: v6, thiết bị đang chạy v5
cp -r ok img;  python3 -I -c "b=bytearray(open('img/fw.bin','rb').read()); b[123456]^=1; open('img/fw.bin','wb').write(b)"
cp -r ok man;  sed -i 's/version=6/version=9/' man/manifest.txt  # sửa manifest sau khi ký
bash release.sh fw6.bin 6 gw-01 atk.key atk                    # kẻ tấn công tự ký
bash release.sh fw3.bin 3 gw-01 vendor.key old                 # bản cũ có lỗ hổng, chữ ký thật
bash release.sh fw6.bin 6 cam-02 vendor.key other              # chữ ký thật, cho thiết bị khác
cp -r ok big;  head -c 100 /dev/urandom >> big/fw.bin          # nối thêm dữ liệu vào cuối
for d in ok img man atk old other big; do printf '%-6s ' $d; ./fwverify $d/manifest.txt $d/manifest.sig $d/fw.bin 5 || true; done
