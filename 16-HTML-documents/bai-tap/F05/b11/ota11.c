// Lab 11.1: phía thiết bị: kiểm gói firmware trước khi cài. Thứ tự: chữ ký manifest, hash image, chống rollback.
// Build: gcc -O2 -Wall -o ota11 ota11.c -lcrypto
// Chạy:  ./ota11 vendor.pub <thư mục gói> <thư mục trạng thái>    gói = fw.bin + manifest.txt + manifest.sig
//        OTA_DEFER=1 ./ota11 ...   chỉ kiểm, chưa nâng bộ đếm (dùng trong Lab 11.2)
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char *slurp(const char *dir, const char *name, size_t *n) {
    char p[512]; snprintf(p, sizeof p, "%s/%s", dir, name);
    FILE *f = fopen(p, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); long len = ftell(f); rewind(f);
    unsigned char *b = malloc(len + 1);
    *n = fread(b, 1, len, f); b[*n] = 0; fclose(f);
    return b;
}
static long state_get(const char *dir, const char *key) {
    size_t n; unsigned char *b = slurp(dir, key, &n);
    long v = b ? atol((char *)b) : 0; free(b); return v;
}
static void state_set(const char *dir, const char *key, long v) {
    char p[512]; snprintf(p, sizeof p, "%s/%s", dir, key);
    FILE *f = fopen(p, "w"); fprintf(f, "%ld\n", v); fclose(f);
}
static int reject(const char *why) { printf("  -> TỪ CHỐI: %s\n", why); return 1; }

int main(int argc, char **argv) {
    if (argc != 4) { fprintf(stderr, "dùng: %s vendor.pub <gói> <trạng thái>\n", argv[0]); return 2; }
    const char *pkg = argv[2], *st = argv[3];
    size_t mlen, slen, ilen;
    unsigned char *man = slurp(pkg, "manifest.txt", &mlen), *sig = slurp(pkg, "manifest.sig", &slen);
    unsigned char *img = slurp(pkg, "fw.bin", &ilen);
    if (!man || !sig || !img) return reject("gói thiếu file");

    // 1. Chữ ký trên manifest, bằng khoá công khai đã nằm sẵn trong thiết bị (ROM, rootfs chỉ đọc)
    FILE *kf = fopen(argv[1], "r");
    EVP_PKEY *pub = kf ? PEM_read_PUBKEY(kf, NULL, NULL, NULL) : NULL;
    if (kf) fclose(kf);
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    int ok = pub && EVP_DigestVerifyInit(ctx, NULL, NULL, NULL, pub) == 1
             && EVP_DigestVerify(ctx, sig, slen, man, mlen) == 1;
    EVP_MD_CTX_free(ctx); EVP_PKEY_free(pub);
    if (!ok) return reject("chữ ký manifest không hợp lệ");
    printf("  chữ ký Ed25519 -> OK\n");

    // 2. Chỉ tin manifest SAU khi chữ ký đúng. Hash của image phải khớp manifest
    char want[65] = "", ver[32] = "";
    long secver = -1, size = -1;
    for (char *l = strtok((char *)man, "\n"); l; l = strtok(NULL, "\n")) {
        sscanf(l, "version=%31s", ver); sscanf(l, "security_version=%ld", &secver);
        sscanf(l, "size=%ld", &size); sscanf(l, "sha256=%64s", want);
    }
    if (!ver[0] || secver < 0 || size < 0 || strlen(want) != 64) return reject("manifest thiếu trường");
    if ((long)ilen != size) return reject("kích thước image khác manifest");
    unsigned char h[32]; char got[65];
    EVP_Digest(img, ilen, h, NULL, EVP_sha256(), NULL);
    for (int i = 0; i < 32; i++) sprintf(got + 2 * i, "%02x", h[i]);
    if (strcmp(got, want)) return reject("sha256 của image không khớp manifest");
    printf("  sha256 image -> OK\n");

    // 3. Chống rollback: security_version không được thấp hơn bộ đếm của thiết bị (eFuse, TPM NV, RPMB)
    long ctr = state_get(st, "sec_counter");
    if (secver < ctr) {
        char m[96]; snprintf(m, sizeof m, "rollback: security_version %ld < bộ đếm %ld", secver, ctr);
        return reject(m);
    }
    printf("  security_version %ld >= bộ đếm %ld -> OK\n", secver, ctr);

    // 4. Cài (ở đây: ghi trạng thái). Thiết bị thật nâng bộ đếm SAU khi bản mới khởi động tốt (Lab 11.2)
    state_set(st, "installed_secver", secver);
    if (getenv("OTA_DEFER")) {                      // Lab 11.2: chỉ kiểm, bộ đếm nâng khi bản mới được xác nhận
        printf("  -> HỢP LỆ version %s, bộ đếm giữ %ld tới khi xác nhận\n", ver, ctr);
        return 0;
    }
    if (secver > ctr) state_set(st, "sec_counter", secver);
    printf("  -> ĐÃ CÀI version %s, bộ đếm = %ld\n", ver, state_get(st, "sec_counter"));
    free(man); free(sig); free(img);
    return 0;
}
