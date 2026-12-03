#!/bin/bash
# Lab 3.3 (tiếp): gw đòi chứng chỉ client (mTLS). Thiết bị dev-042 vào được; chứng chỉ tự ký thì không.
# Chạy sau provision.sh: bash mtls.sh
P=4433
try() {   # $1 = nhãn, phần còn lại = tham số chứng chỉ cho s_client
  local l=$1; shift
  sleep 2 | openssl s_server -naccept 1 -accept $P -cert pki/gw.crt -key pki/gw.key -cert_chain pki/fleet.crt \
    -CAfile pki/root.crt -Verify 2 -verify_return_error > srv.log 2>&1 &   # sleep: giữ stdin mở cho s_server
  sleep 0.4
  (echo "hello from $l"; sleep 0.5) | openssl s_client -quiet -connect 127.0.0.1:$P -CAfile pki/root.crt \
    -verify_hostname gw.lab -verify_return_error "$@" > cli.log 2>&1
  wait
  echo "--- $l"
  local who=$(grep -m1 -E '^depth=0' srv.log | sed 's/^depth=0 //')
  echo "  client xưng là: ${who:-(không gửi chứng chỉ)}"
  echo "  server nhận: $(grep -m1 'hello from' srv.log || echo '(không có dữ liệu)')"
  grep -h -o -E 'verify error:num=[0-9]+:[a-z -]+|peer did not return a certificate|alert [a-z ]+' srv.log cli.log | grep -v 'alert number' | sort -u | sed 's/^/  lỗi: /' 
}
try dev-042   -cert dev042/dev.crt -key dev042/dev.key -cert_chain pki/fleet.crt
openssl req -x509 -newkey ec -pkeyopt ec_paramgen_curve:P-256 -keyout self.key -out self.crt -days 30 -nodes \
  -subj "/O=Lab Fleet/CN=dev-042" 2>/dev/null
try "tự ký, cùng CN dev-042"  -cert self.crt -key self.key
try "không có chứng chỉ"
