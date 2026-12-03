#!/bin/bash
# Lab 3.3: cấp danh tính cho thiết bị. Khoá riêng sinh trên thiết bị và không bao giờ rời khỏi nó.
# Chạy sau pki.sh: bash provision.sh
set -e
mkdir -p dev042 && cd dev042
echo "=== trên thiết bị: sinh khoá, tạo CSR (chỉ CSR rời thiết bị)"
openssl genpkey -algorithm EC -pkeyopt ec_paramgen_curve:P-256 -out dev.key; chmod 600 dev.key
openssl req -new -key dev.key -subj "/CN=dev-042" -out dev.csr
openssl req -in dev.csr -noout -text | grep -E 'Subject:|Public Key Algorithm|NIST'
cd ..
echo "=== trạm ký ở nhà máy"
bash sign-device.sh dev042/dev.csr dev042/dev.crt
echo "=== ba CSR xấu"
openssl genpkey -algorithm EC -pkeyopt ec_paramgen_curve:P-256 -out x.key
openssl req -new -key x.key -subj "/CN=gw.lab" -out bad1.csr                                  # xin tên của server
bash sign-device.sh bad1.csr bad1.crt || true
openssl req -new -key x.key -subj "/CN=dev-043" -addext "basicConstraints=critical,CA:TRUE" -out bad2.csr  # xin làm CA
bash sign-device.sh bad2.csr bad2.crt
echo "   bad2.crt thực tế có: $(openssl x509 -in bad2.crt -noout -ext basicConstraints | tail -1 | xargs)"
openssl genpkey -algorithm RSA -pkeyopt rsa_keygen_bits:1024 -out r.key 2>/dev/null
openssl req -new -key r.key -subj "/CN=dev-044" -out bad3.csr                                 # khoá RSA 1024
bash sign-device.sh bad3.csr bad3.crt || true
