// fwverify: phía thiết bị kiểm một bản cập nhật có ký trước khi cài.
//   manifest.txt (văn bản): version=N / target=... / size=N / sha256=<64 hex>
//   manifest.sig: chữ ký Ed25519 của nhà sản xuất trên toàn bộ manifest.txt
// Thiết bị chỉ giữ khoá công khai (32 byte, biên dịch sẵn) và phiên bản đang chạy.
// Build: gcc -O2 -Wall -Wextra -o fwverify fwverify.c -lcrypto -DVENDOR_PUB=\"<64 hex>\"
// Chạy:  ./fwverify <manifest.txt> <manifest.sig> <fw.bin> <phiên bản đang chạy>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TARGET "gw-01"

static int reject(const char *why) { printf("TỪ CHỐI: %s\n", why); return 1; }

static long readall(const char *path, unsigned char *buf, long cap) {
    FILE *f = fopen(path, "rb"); if (!f) return -1;
    long n = fread(buf, 1, cap, f); int more = fgetc(f) != EOF; fclose(f);
    return more ? -1 : n;                        // file lớn hơn bộ đệm: coi như hỏng
}

static int hex2bin(const char *hex, unsigned char *out, int n) {
    for (int i = 0; i < n; i++) if (sscanf(hex + 2 * i, "%2hhx", &out[i]) != 1) return -1;
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 5) { fprintf(stderr, "dùng: %s manifest sig fw running_version\n", argv[0]); return 2; }
    unsigned char man[1024], sig[64], pub[32];
    long mlen = readall(argv[1], man, sizeof man - 1), slen = readall(argv[2], sig, sizeof sig);
    if (mlen <= 0 || slen != 64) return reject("manifest hoặc chữ ký hỏng");
    man[mlen] = 0;

    // 1. Kiểm chữ ký TRƯỚC khi đọc bất cứ trường nào trong manifest.
    hex2bin(VENDOR_PUB, pub, 32);
    EVP_PKEY *pk = EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, NULL, pub, 32);
    EVP_MD_CTX *c = EVP_MD_CTX_new();
    int ok = pk && c && EVP_DigestVerifyInit(c, NULL, NULL, NULL, pk) == 1
                     && EVP_DigestVerify(c, sig, 64, man, mlen) == 1;
    EVP_MD_CTX_free(c); EVP_PKEY_free(pk);
    if (!ok) return reject("chữ ký manifest không hợp lệ");

    // 2. Manifest đã được nhà sản xuất ký: giờ mới tin các trường.
    long version = -1, size = -1; char target[32] = "", shahex[65] = "";
    for (char *ln = strtok((char *)man, "\n"); ln; ln = strtok(NULL, "\n")) {
        sscanf(ln, "version=%ld", &version); sscanf(ln, "size=%ld", &size);
        sscanf(ln, "target=%31s", target); sscanf(ln, "sha256=%64s", shahex);
    }
    if (version < 0 || size < 0 || strlen(shahex) != 64) return reject("manifest thiếu trường");
    if (strcmp(target, TARGET)) return reject("firmware cho thiết bị khác");
    if (version <= atol(argv[4])) return reject("phiên bản không mới hơn bản đang chạy (rollback)");

    // 3. Ảnh firmware phải đúng kích thước và đúng hash ghi trong manifest.
    FILE *fw = fopen(argv[3], "rb"); if (!fw) return reject("không mở được firmware");
    EVP_MD_CTX *h = EVP_MD_CTX_new(); EVP_DigestInit_ex(h, EVP_sha256(), NULL);
    unsigned char buf[65536], got[32], want[32]; size_t r; long total = 0;
    while ((r = fread(buf, 1, sizeof buf, fw)) > 0) { EVP_DigestUpdate(h, buf, r); total += r; }
    fclose(fw); EVP_DigestFinal_ex(h, got, NULL); EVP_MD_CTX_free(h);
    if (total != size) return reject("kích thước firmware không khớp manifest");
    if (hex2bin(shahex, want, 32) || CRYPTO_memcmp(got, want, 32)) return reject("hash firmware không khớp manifest");

    printf("CHẤP NHẬN: firmware v%ld cho %s, %ld byte\n", version, target, size);
    return 0;
}
