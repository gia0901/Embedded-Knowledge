#!/bin/bash
# Lab 3.4: thu hồi chứng chỉ dev-007 (thiết bị bị đánh cắp) bằng CRL. Chạy sau pki.sh: bash revoke.sh
set -e
cd pki
# openssl ca cần một "sổ" (index.txt) ghi các chứng chỉ đã ký/đã thu hồi
mkdir -p ca-db && : > ca-db/index.txt && echo 1000 > ca-db/crlnumber
cat > ca.cnf <<'CNF'
[ ca ]
default_ca = fleet
[ fleet ]
database = ca-db/index.txt
crlnumber = ca-db/crlnumber
certificate = fleet.crt
private_key = fleet.key
default_md = sha256
default_crl_days = 7
CNF
V="openssl verify -CAfile root.crt -untrusted fleet.crt"
echo "trước khi thu hồi : $($V dev-007.crt 2>&1 | tail -1)"
openssl ca -config ca.cnf -revoke dev-007.crt -crl_reason keyCompromise 2>&1 | tail -1
openssl ca -config ca.cnf -gencrl -out fleet.crl 2>/dev/null
openssl crl -in fleet.crl -noout -text | grep -E 'Last Update|Next Update|Serial Number|Revocation Date|Key Compromise' | sed 's/^ *//'
echo "kiểm có CRL        : $($V -crl_check -CRLfile fleet.crl dev-007.crt 2>&1 | grep -E '^error|OK$' | head -1)"
echo "thiết bị khác      : $($V -crl_check -CRLfile fleet.crl gw.crt 2>&1 | grep -E '^error|OK$' | head -1)"
echo "CRL quá hạn (8 ngày sau): $($V -crl_check -CRLfile fleet.crl -attime $(( $(date +%s) + 8*86400 )) gw.crt 2>&1 | grep -E '^error|OK$' | head -1)"
wc -c fleet.crl
