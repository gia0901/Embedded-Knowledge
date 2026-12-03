#!/bin/bash
# Lab 3.2: mười cách chứng chỉ bị từ chối (và một ca đúng), mỗi ca một dòng lệnh. Chạy sau pki.sh: bash errors.sh
cd pki
V="openssl verify -CAfile root.crt"
t() { local l="$1"; shift; r=$("$@" 2>&1 | grep -E '^error|: OK$' | head -1 | sed 's/^error [0-9]* at [0-9]* depth lookup: //'); echo "$l -> $r"; }
ec() { openssl genpkey -algorithm EC -pkeyopt ec_paramgen_curve:P-256 -out $1.key; }

t "0. đúng: đủ chuỗi, đúng tên"          $V -untrusted fleet.crt -verify_hostname gw.lab gw.crt
t "1. server không gửi intermediate"     $V gw.crt
t "2. hết hạn (đồng hồ năm 2030)"        $V -untrusted fleet.crt -attime $(date -d 2030-01-01 +%s) gw.crt
t "3. chưa hiệu lực (đồng hồ 1970)"      $V -untrusted fleet.crt -attime 0 gw.crt
t "4. gọi bằng tên khác SAN"             $V -untrusted fleet.crt -verify_hostname backend.lab gw.crt
t "5. gọi bằng IP không có trong SAN"    $V -untrusted fleet.crt -verify_ip 10.0.2.2 gw.crt
t "6. chứng chỉ client dùng làm server"  $V -untrusted fleet.crt -purpose sslserver dev-007.crt

# 7. leaf (CA:FALSE) đi ký chứng chỉ khác
ec evil; openssl req -new -key evil.key -subj "/CN=evil.lab" -out evil.csr
openssl x509 -req -in evil.csr -CA gw.crt -CAkey gw.key -CAcreateserial -days 30 -out evil.crt 2>/dev/null
cat fleet.crt gw.crt > fleet+gw.crt
t "7. leaf CA:FALSE ký chứng chỉ khác"   $V -untrusted fleet+gw.crt evil.crt

# 8. kẻ tấn công tự dựng CA trùng TÊN với root thật
ec fakeroot
openssl req -x509 -new -key fakeroot.key -days 365 -subj "/O=Lab Fleet/CN=Lab Root CA R1" \
  -addext "basicConstraints=critical,CA:TRUE" -addext "keyUsage=critical,keyCertSign" -out fakeroot.crt
openssl req -new -key evil.key -subj "/O=Lab Fleet/CN=gw.lab" -out evil2.csr
printf 'subjectAltName=DNS:gw.lab\n' > e2.ext
openssl x509 -req -in evil2.csr -CA fakeroot.crt -CAkey fakeroot.key -CAcreateserial -days 30 -extfile e2.ext -out evil2.crt 2>/dev/null
t "8. CA giả trùng tên root thật"         $V -verify_hostname gw.lab evil2.crt
printf 'subjectAltName=DNS:gw.lab\nauthorityKeyIdentifier=none\nsubjectKeyIdentifier=none\n' > e3.ext   # bỏ "gợi ý" AKID
openssl x509 -req -in evil2.csr -CA fakeroot.crt -CAkey fakeroot.key -CAcreateserial -days 30 -extfile e3.ext -out evil3.crt 2>/dev/null
t "8b. như 8, bỏ Authority Key Id"       $V -verify_hostname gw.lab evil3.crt
t "9. chứng chỉ tự ký không ai tin"      $V fakeroot.crt
