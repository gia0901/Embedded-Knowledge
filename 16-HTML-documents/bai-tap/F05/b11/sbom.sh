#!/bin/bash
# Lab 11.5: SBOM cho ota11 (Lab 11.1) và cho curl của hệ thống; xem thành phần nào có bản cập nhật. Chạy: bash sbom.sh
cd "$(dirname "$0")"
[ -x ota11 ] || gcc -O2 -Wall -o ota11 ota11.c -lcrypto
sudo apt-get update -qq 2>/dev/null || apt-get update -qq     # danh sách gói mới nhất của kho Ubuntu
python3 sbom.py ./ota11
python3 sbom.py /usr/bin/curl
echo "=== một thành phần trong file SBOM"
python3 -c "import json;c=json.load(open('ota11.cdx.json'))['components'][0];print(json.dumps({k:c[k] for k in ('name','version','purl')},ensure_ascii=False,indent=1))"
echo "=== bản mới của libssl3t64 sửa gì? (changelog của gói Ubuntu)"
apt-get changelog libssl3t64 2>/dev/null | sed -n '1,/^ --/p' | grep -E '^openssl|CVE-' | head -6 | sed 's#debian/patches/##'
