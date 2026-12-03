#!/bin/bash
# Lab 10.4: chấm điểm ba unit file bằng systemd-analyze security --offline (không cần cài unit). Chạy: bash systemd.sh
cd "$(dirname "$0")"
for u in gw-basic gw-user gw-hardened; do
  out=$(systemd-analyze security --offline=yes ./$u.service 2>&1)
  echo "$u.service -> $(grep -o 'exposure level.*' <<< "$out" | sed 's/exposure level for [^:]*: //') | mục chưa đạt: $(grep -c '^✗' <<< "$out")"
done
echo "=== các mục còn lại của gw-hardened (cột cuối là điểm trừ)"
systemd-analyze security --offline=yes ./gw-hardened.service 2>&1 | grep '^✗' | awk '{w=$NF; $1=""; $NF=""; printf "  %s -> %s\n", substr($0,1,90), w}' | sed 's/  */ /g'
