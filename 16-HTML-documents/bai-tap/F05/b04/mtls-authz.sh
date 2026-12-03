#!/bin/bash
# Lab 4.4: gw bật mTLS và phân quyền theo CN trong chứng chỉ đã kiểm. Cần topology + setup.sh.
# Chạy: sudo bash mtls-authz.sh
ip netns exec gw ./tls_server -C pki/root.crt -N 5 > /tmp/gw.log &
sleep 0.4
c() { local l=$1; shift
  r=$(ip netns exec dev ./tls_client -a 10.0.1.1 -n gw.lab "$@" 2>&1 | grep -E 'server trả|thất bại|không có trả lời' | head -1)
  echo "$l -> $r"; }
c "dev-007: STATUS" -c pki/dev-007.crt -k pki/dev-007.key -K pki/fleet.crt -s STATUS
c "dev-007: ADMIN reboot" -c pki/dev-007.crt -k pki/dev-007.key -K pki/fleet.crt -s "ADMIN reboot"
c "ops-console: ADMIN reboot" -c pki/ops.crt -k pki/ops.key -K pki/fleet.crt -s "ADMIN reboot"
c "không có chứng chỉ" -s STATUS
c "dùng cert server backend.lab" -c pki/backend.crt -k pki/backend.key -K pki/fleet.crt -s STATUS
wait
echo "=== log của gw:"; cat /tmp/gw.log
