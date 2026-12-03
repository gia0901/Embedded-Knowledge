#!/bin/bash
# Lab 1.2: ECB lộ mẫu; CTR giấu mẫu nhưng sửa được; encrypt-then-MAC bắt được sửa. Chạy: bash modes.sh
set -e
K=$(openssl rand -hex 16); IV=$(openssl rand -hex 16); MK=$(openssl rand -hex 32)
python3 -I blocks.py --mk img.raw
echo "=== ảnh gốc (6144 byte)";             python3 -I blocks.py img.raw
openssl enc -aes-128-ecb -nopad -K $K -in img.raw -out img.ecb
echo "=== AES-128-ECB";                      python3 -I blocks.py img.ecb
openssl enc -aes-128-ctr -K $K -iv $IV -in img.raw -out img.ctr
echo "=== AES-128-CTR";                      python3 -I blocks.py img.ctr | tail -1

echo "=== CTR bị sửa trên đường: lệnh 'RATE 10' thành 'RATE 90'"
printf 'RATE 10\n' > cmd.txt
openssl enc -aes-128-ctr -K $K -iv $IV -in cmd.txt -out cmd.ctr
TAG=$(openssl dgst -sha256 -mac HMAC -macopt hexkey:$MK cmd.ctr | awk '{print $2}')   # encrypt-then-MAC
echo "bản mã: $(od -An -tx1 cmd.ctr | tr -d ' \n')"
# kẻ tấn công không có khoá, chỉ biết định dạng lệnh: '1' (0x31) ở vị trí 5 -> '9' (0x39), XOR 0x08
python3 -I -c "b=bytearray(open('cmd.ctr','rb').read()); b[5]^=0x31^0x39; open('cmd.bad','wb').write(b)"
echo "bản mã sửa: $(od -An -tx1 cmd.bad | tr -d ' \n')"
echo "giải mã bản sửa: $(openssl enc -d -aes-128-ctr -K $K -iv $IV -in cmd.bad)"
for f in cmd.ctr cmd.bad; do
  T=$(openssl dgst -sha256 -mac HMAC -macopt hexkey:$MK $f | awk '{print $2}')
  [ "$T" = "$TAG" ] && echo "$f: MAC khớp, giải mã và chạy" || echo "$f: MAC SAI, bỏ không giải mã"
done
