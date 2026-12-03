#!/bin/bash
# Bài 4: chuẩn bị PKI (dùng lại pki.sh của Bài 3) và build. Chạy: bash setup.sh
# Thêm: backend.lab (một server KHÁC cùng Fleet CA, dùng ở Lab 4.3), ops-console (client quản trị, Lab 4.4).
set -e
[ -d pki ] || bash ../b03/pki.sh > /dev/null
cd pki
issue() {  # $1 tên file, $2 CN, $3 nội dung extfile
  openssl genpkey -algorithm EC -pkeyopt ec_paramgen_curve:P-256 -out $1.key; chmod 600 $1.key
  openssl req -new -key $1.key -subj "/O=Lab Fleet/CN=$2" -out $1.csr
  printf "$3" > $1.ext
  openssl x509 -req -in $1.csr -CA fleet.crt -CAkey fleet.key -CAcreateserial -days 397 -sha256 -extfile $1.ext -out $1.crt 2>/dev/null
}
issue backend backend.lab 'basicConstraints=critical,CA:FALSE\nkeyUsage=critical,digitalSignature\nextendedKeyUsage=serverAuth\nsubjectAltName=DNS:backend.lab\n'
issue ops ops-console 'basicConstraints=critical,CA:FALSE\nkeyUsage=critical,digitalSignature\nextendedKeyUsage=clientAuth\n'
cd ..
for f in tls_client tls_server; do gcc -O2 -Wall -Wextra -o $f $f.c -lssl -lcrypto; done
echo "pki: $(ls pki/*.crt | xargs -n1 basename | tr '\n' ' ')"
