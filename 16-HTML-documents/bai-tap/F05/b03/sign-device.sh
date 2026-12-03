#!/bin/bash
# Trạm ký ở nhà máy: nhận CSR từ thiết bị, áp chính sách, ký bằng Fleet CA.
# Chạy: bash sign-device.sh <file.csr> <file.crt>     (cần pki/ từ pki.sh)
# Chính sách: CN phải dạng dev-NNN, khoá EC P-256, chữ ký CSR hợp lệ.
# Mọi extension thiết bị xin trong CSR bị bỏ qua: trạm tự đặt CA:FALSE, clientAuth, hạn 730 ngày.
set -e
csr=$1; out=$2
openssl req -in $csr -noout -verify 2>/dev/null || { echo "TỪ CHỐI: chữ ký CSR sai"; exit 1; }
cn=$(openssl req -in $csr -noout -subject -nameopt multiline | awk -F' = ' '/commonName/{print $2}')
[[ $cn =~ ^dev-[0-9]{3}$ ]] || { echo "TỪ CHỐI: CN '$cn' không đúng dạng dev-NNN"; exit 1; }
openssl req -in $csr -noout -text | grep -q 'NIST CURVE: P-256' || { echo "TỪ CHỐI: khoá không phải EC P-256"; exit 1; }
printf 'basicConstraints=critical,CA:FALSE\nkeyUsage=critical,digitalSignature\nextendedKeyUsage=clientAuth\n' > /tmp/dev.ext
openssl x509 -req -in $csr -CA pki/fleet.crt -CAkey pki/fleet.key -CAcreateserial -days 730 -sha256 \
  -subj "/O=Lab Fleet/CN=$cn" -extfile /tmp/dev.ext -out $out 2>/dev/null
echo "ĐÃ KÝ: CN=$cn, hạn $(openssl x509 -in $out -noout -enddate | cut -d= -f2)"
