#!/bin/bash
# Lab 2.2: ECDH (X25519) + HKDF; kẻ đứng giữa thay khoá công khai; ký khoá công khai thì phát hiện được.
# Chạy: bash ecdh.sh
set -e
hexof() { od -An -tx1 "$1" | tr -d ' \n'; }
derive() { openssl pkeyutl -derive -inkey "$1" -peerkey "$2" -out "$3"; }
hkdf() { openssl kdf -keylen 32 -kdfopt digest:SHA256 -kdfopt hexkey:$(hexof "$1") \
         -kdfopt salt:gw-lab -kdfopt info:"$2" HKDF | tr -d ':' | tr 'A-F' 'a-f'; }
gen() { openssl genpkey -algorithm X25519 -out $1.key; openssl pkey -in $1.key -pubout -out $1.pub; }

echo "=== 1. dev và gw mỗi bên sinh cặp khoá tạm (ephemeral), gửi khoá công khai qua mạng"
gen dev; gen gw
echo "khoá công khai dev: $(openssl pkey -pubin -in dev.pub -outform DER | tail -c 32 | od -An -tx1 | tr -d ' \n')"
derive dev.key gw.pub dev.ss; derive gw.key dev.pub gw.ss
echo "bí mật chung tại dev: $(hexof dev.ss)"
echo "bí mật chung tại gw : $(hexof gw.ss)"
echo "khoá AEAD tại dev (HKDF, info=frame-key): $(hkdf dev.ss frame-key)"
echo "khoá AEAD tại gw  (HKDF, info=frame-key): $(hkdf gw.ss frame-key)"
echo "khoá HMAC tại dev (HKDF, info=admin-key): $(hkdf dev.ss admin-key)"

echo "=== 2. atk đứng giữa: chặn hai khoá công khai, gửi khoá của mình cho mỗi bên"
gen atk
derive dev.key atk.pub dev2.ss; derive gw.key atk.pub gw2.ss       # mỗi bên tưởng đang nói với bên kia
derive atk.key dev.pub atkd.ss; derive atk.key gw.pub atkg.ss
echo "dev tính: $(hexof dev2.ss | head -c 32)...   atk tính với dev: $(hexof atkd.ss | head -c 32)..."
echo "gw  tính: $(hexof gw2.ss | head -c 32)...   atk tính với gw : $(hexof atkg.ss | head -c 32)..."
echo "dev và gw có cùng khoá không? $( [ "$(hexof dev2.ss)" = "$(hexof gw2.ss)" ] && echo có || echo KHÔNG, nhưng không bên nào biết)"

echo "=== 3. ca âm tính: gw ký khoá công khai tạm bằng khoá danh tính Ed25519 (dev đã có gw-id.pub từ trước)"
openssl genpkey -algorithm ed25519 -out gw-id.key; openssl pkey -in gw-id.key -pubout -out gw-id.pub
openssl pkeyutl -sign -inkey gw-id.key -rawin -in gw.pub -out gw.pub.sig
v() { openssl pkeyutl -verify -pubin -inkey gw-id.pub -rawin -in "$1" -sigfile gw.pub.sig 2>&1 | head -1; }
echo "dev kiểm gw.pub thật  + chữ ký: $(v gw.pub)"
echo "dev kiểm atk.pub thay + chữ ký: $(v atk.pub)"
