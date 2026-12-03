#!/usr/bin/env python3
"""Lab 5.3: sinh bộ token thử cho jwtcheck. Chạy: python3 mkjwt.py  (tạo auth.key, auth.pub, tokens/*.jwt)
auth.lab là dịch vụ cấp token (giữ auth.key); gw chỉ có auth.pub."""
import base64, hashlib, hmac, json, os, time
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import ec
from cryptography.hazmat.primitives.asymmetric.utils import decode_dss_signature

b64 = lambda b: base64.urlsafe_b64encode(b).rstrip(b"=").decode()
enc = lambda o: b64(json.dumps(o, separators=(",", ":")).encode())

def es256(key, h, p):
    si = f"{enc(h)}.{enc(p)}".encode()
    r, s = decode_dss_signature(key.sign(si, ec.ECDSA(hashes.SHA256())))
    return si.decode() + "." + b64(r.to_bytes(32, "big") + s.to_bytes(32, "big"))   # JWS: r||s, 64 byte

key = ec.generate_private_key(ec.SECP256R1())
open("auth.key", "wb").write(key.private_bytes(serialization.Encoding.PEM, serialization.PrivateFormat.PKCS8, serialization.NoEncryption()))
os.chmod("auth.key", 0o600)
pub_pem = key.public_key().public_bytes(serialization.Encoding.PEM, serialization.PublicFormat.SubjectPublicKeyInfo)
open("auth.pub", "wb").write(pub_pem)
other = ec.generate_private_key(ec.SECP256R1())

now = int(time.time())
H = {"alg": "ES256", "typ": "JWT"}
P = {"iss": "auth.lab", "aud": "gw", "sub": "user:an", "role": "viewer", "iat": now, "exp": now + 600}
T = {}
T["1-hop-le"] = es256(key, H, P)
T["2-het-han"] = es256(key, H, {**P, "iat": now - 7200, "exp": now - 3600})
T["3-sai-aud"] = es256(key, H, {**P, "aud": "backend"})
h, p, s = T["1-hop-le"].split(".")
T["4-sua-role"] = f"{h}.{enc({**P, 'role': 'admin'})}.{s}"                      # sửa payload, giữ chữ ký cũ
T["5-alg-none"] = f"{enc({'alg': 'none', 'typ': 'JWT'})}.{enc({**P, 'role': 'admin'})}."
si = f"{enc({'alg': 'HS256', 'typ': 'JWT'})}.{enc({**P, 'role': 'admin'})}"
T["6-nham-alg"] = si + "." + b64(hmac.new(pub_pem, si.encode(), hashlib.sha256).digest())  # HMAC bằng khoá CÔNG KHAI
T["7-khoa-khac"] = es256(other, H, {**P, "role": "admin"})
T["8-khong-exp"] = es256(key, H, {k: v for k, v in P.items() if k != "exp"})
os.makedirs("tokens", exist_ok=True)
for name, tok in T.items():
    open(f"tokens/{name}.jwt", "w").write(tok)
print(f"{len(T)} token, ví dụ hợp lệ ({len(T['1-hop-le'])} ký tự):\n{T['1-hop-le']}")
