#!/bin/bash
# Lab 3.5: đổi root CA mà không làm chết thiết bị đang chỉ tin root cũ. Chạy sau pki.sh: bash rotate.sh
# Thiết bị cũ: trust store = R1.  Thiết bị đã cập nhật: R2 (hoặc R1+R2).
set -e
cd pki
ec() { openssl genpkey -algorithm EC -pkeyopt ec_paramgen_curve:P-256 -out $1.key; }
ext_ca='basicConstraints=critical,CA:TRUE\nkeyUsage=critical,keyCertSign,cRLSign\nsubjectKeyIdentifier=hash\nauthorityKeyIdentifier=keyid\n'

# Root mới R2 và Fleet CA 2 dưới R2; server gw.lab nhận chứng chỉ mới từ Fleet CA 2
ec root2
openssl req -x509 -new -key root2.key -sha256 -days 7300 -subj "/O=Lab Fleet/CN=Lab Root CA R2" \
  -addext "basicConstraints=critical,CA:TRUE" -addext "keyUsage=critical,keyCertSign,cRLSign" -out root2.crt
ec fleet2; openssl req -new -key fleet2.key -subj "/O=Lab Fleet/CN=Lab Fleet CA 2" -out fleet2.csr
printf "$ext_ca" | sed 's/CA:TRUE/CA:TRUE,pathlen:0/' > ca2.ext
openssl x509 -req -in fleet2.csr -CA root2.crt -CAkey root2.key -CAcreateserial -days 1825 -extfile ca2.ext -out fleet2.crt 2>/dev/null
openssl req -new -key gw.key -subj "/O=Lab Fleet/CN=gw.lab" -out gw2.csr
openssl x509 -req -in gw2.csr -CA fleet2.crt -CAkey fleet2.key -CAcreateserial -days 397 -extfile srv.ext -out gw2.crt 2>/dev/null

# Cross-sign: R1 ký một chứng chỉ cho CHÍNH khoá và tên của R2
openssl x509 -x509toreq -in root2.crt -signkey root2.key -out root2.csr 2>/dev/null
printf "$ext_ca" > x.ext
openssl x509 -req -in root2.csr -CA root.crt -CAkey root.key -CAcreateserial -days 1825 -extfile x.ext -out root2-by-r1.crt 2>/dev/null
echo "root2.crt        : $(openssl x509 -in root2.crt -noout -subject -issuer | tr '\n' ' ')"
echo "root2-by-r1.crt  : $(openssl x509 -in root2-by-r1.crt -noout -subject -issuer | tr '\n' ' ')"

v() { local l=$1 trust=$2 chain=$3; r=$(openssl verify -CAfile $trust -untrusted $chain -verify_hostname gw.lab gw2.crt 2>&1 | grep -E 'OK$|^error' | head -1 | sed 's/^error [0-9]* at [0-9]* depth lookup: //'); echo "$l -> $r"; }
cat fleet2.crt > send-a.crt                      # A: server chỉ gửi chuỗi mới
cat fleet2.crt root2-by-r1.crt > send-c.crt      # C: server gửi kèm bản cross-sign
cat root.crt root2.crt > trust-both.crt
echo "=== A. đổi thẳng sang chuỗi R2"
v "thiết bị cũ (tin R1)       " root.crt send-a.crt
v "thiết bị mới (tin R2)      " root2.crt send-a.crt
echo "=== B. cập nhật trust store trước (R1+R2), rồi đổi"
v "thiết bị đã cập nhật (R1+R2)" trust-both.crt send-a.crt
v "thiết bị lỡ đợt cập nhật (R1)" root.crt send-a.crt
echo "=== C. cross-sign: server gửi fleet2 + root2-by-r1"
v "thiết bị cũ (tin R1)       " root.crt send-c.crt
v "thiết bị mới (tin R2)      " root2.crt send-c.crt
echo "=== chuỗi mà thiết bị cũ dựng được ở C:"
openssl verify -show_chain -CAfile root.crt -untrusted send-c.crt gw2.crt | grep depth
