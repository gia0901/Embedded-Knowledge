#!/bin/bash
# Lab 1.1: hash, HMAC, và vì sao hash không có khoá không chống được kẻ sửa file. Chạy: bash hash.sh
set -e
flip() { python3 -I -c "import sys; p=sys.argv[1]; b=bytearray(open(p,'rb').read()); b[1000]^=1; open(p,'wb').write(b)" "$1"; }  # đảo bit thấp của byte 1000
bitdiff() { python3 -I -c "import sys; a,b=(int(x,16) for x in sys.argv[1:]); print(bin(a^b).count('1'))" "$1" "$2"; }
head -c 65536 /dev/urandom > fw.bin
cp fw.bin fw-mod.bin
flip fw-mod.bin                                                        # đổi đúng 1 bit
echo "--- 1. đổi 1 bit trong 65536 byte:"
cmp -l fw.bin fw-mod.bin | awk '{printf "byte %d: %s -> %s (bát phân)\n", $1-1, $2, $3}'
H1=$(sha256sum fw.bin | cut -d' ' -f1); H2=$(sha256sum fw-mod.bin | cut -d' ' -f1)
echo "sha256 gốc : $H1"; echo "sha256 sửa : $H2"
echo "số bit khác nhau giữa hai hash: $(bitdiff $H1 $H2) / 256"

echo "--- 2. nhà sản xuất đăng fw.bin kèm fw.bin.sha256 trên cùng server"
sha256sum fw.bin > fw.bin.sha256
echo "kẻ tấn công sửa firmware rồi tính lại hash, ghi đè cả hai file:"
cp fw-mod.bin fw.bin; sha256sum fw.bin > fw.bin.sha256
sha256sum -c fw.bin.sha256                                             # thiết bị kiểm: vẫn OK

echo "--- 3. thay bằng HMAC: khoá K chỉ nhà sản xuất và thiết bị biết"
K=$(openssl rand -hex 32)                            # khoá 256 bit
head -c 65536 /dev/urandom > fw.bin
TAG=$(openssl dgst -sha256 -mac HMAC -macopt hexkey:$K fw.bin | awk '{print $2}')
echo "tag do nhà sản xuất tính: ${TAG:0:16}..."
cp fw.bin fw-mod.bin; flip fw-mod.bin
BADKEY=$(openssl rand -hex 32)                       # kẻ tấn công không có K, đoán bừa
FORGED=$(openssl dgst -sha256 -mac HMAC -macopt hexkey:$BADKEY fw-mod.bin | awk '{print $2}')
check() { local t=$(openssl dgst -sha256 -mac HMAC -macopt hexkey:$K "$1" | awk '{print $2}')
          [ "$t" = "$2" ] && echo "$1 + tag ${2:0:16}...: HỢP LỆ" || echo "$1 + tag ${2:0:16}...: TỪ CHỐI"; }
check fw.bin "$TAG"          # bản gốc
check fw-mod.bin "$TAG"      # sửa 1 bit, giữ tag cũ
check fw-mod.bin "$FORGED"   # sửa 1 bit, tag tự tính bằng khoá đoán
