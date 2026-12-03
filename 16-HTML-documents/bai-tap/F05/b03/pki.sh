#!/bin/bash
# Lab 3.1: PKI 3 tầng cho đội thiết bị. Chạy: bash pki.sh   (tạo thư mục pki/)
#   root CA (tự ký, 20 năm, cất offline) -> intermediate "fleet" (5 năm, ký hằng ngày)
#   -> leaf: server gw.lab (serverAuth) và thiết bị dev-007 (clientAuth)
set -e
mkdir -p pki && cd pki
ec() { openssl genpkey -algorithm EC -pkeyopt ec_paramgen_curve:P-256 -out $1.key; }

# 1. Root: tự ký, CA:TRUE, chỉ được ký chứng chỉ (keyCertSign, cRLSign)
ec root
openssl req -x509 -new -key root.key -sha256 -days 7300 -subj "/O=Lab Fleet/CN=Lab Root CA R1" \
  -addext "basicConstraints=critical,CA:TRUE" -addext "keyUsage=critical,keyCertSign,cRLSign" -out root.crt

# 2. Intermediate: do root ký, pathlen:0 (không được tạo CA con nữa)
ec fleet
openssl req -new -key fleet.key -subj "/O=Lab Fleet/CN=Lab Fleet CA 1" -out fleet.csr
printf 'basicConstraints=critical,CA:TRUE,pathlen:0\nkeyUsage=critical,keyCertSign,cRLSign\nsubjectKeyIdentifier=hash\nauthorityKeyIdentifier=keyid\n' > ca.ext
openssl x509 -req -in fleet.csr -CA root.crt -CAkey root.key -CAcreateserial -days 1825 -sha256 -extfile ca.ext -out fleet.crt 2>/dev/null

# 3a. Server gw.lab: SAN có tên và IP, chỉ dùng cho server
ec gw
openssl req -new -key gw.key -subj "/O=Lab Fleet/CN=gw.lab" -out gw.csr
printf 'basicConstraints=critical,CA:FALSE\nkeyUsage=critical,digitalSignature\nextendedKeyUsage=serverAuth\nsubjectAltName=DNS:gw.lab,IP:10.0.1.1\n' > srv.ext
openssl x509 -req -in gw.csr -CA fleet.crt -CAkey fleet.key -CAcreateserial -days 397 -sha256 -extfile srv.ext -out gw.crt 2>/dev/null

# 3b. Thiết bị dev-007: chỉ dùng làm client, CN là số serial
ec dev-007
openssl req -new -key dev-007.key -subj "/O=Lab Fleet/CN=dev-007" -out dev-007.csr
printf 'basicConstraints=critical,CA:FALSE\nkeyUsage=critical,digitalSignature\nextendedKeyUsage=clientAuth\n' > dev.ext
openssl x509 -req -in dev-007.csr -CA fleet.crt -CAkey fleet.key -CAcreateserial -days 730 -sha256 -extfile dev.ext -out dev-007.crt 2>/dev/null

cat gw.crt fleet.crt > gw-chain.crt          # server gửi leaf + intermediate; root nằm sẵn ở thiết bị
chmod 600 *.key
openssl verify -CAfile root.crt -untrusted fleet.crt gw.crt dev-007.crt
wc -c gw.crt gw-chain.crt root.crt
