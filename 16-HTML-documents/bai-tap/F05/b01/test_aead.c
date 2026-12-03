// Kiểm frame_aead: một frame hợp lệ, năm cách sửa/giả, và một lần phát lại. Build:
//   gcc -O2 -Wall -Wextra -fsanitize=address,undefined -o test_aead test_aead.c frame_aead.c -lcrypto
#include "frame_aead.h"
#include <arpa/inet.h>
#include <openssl/rand.h>
#include <stdio.h>
#include <string.h>

static size_t mkframe(uint8_t *f, uint16_t dev, uint32_t seq, const char *pl) {
    uint16_t m = htons(0x7E1D), d = htons(dev), l = htons(strlen(pl)); uint32_t s = htonl(seq);
    memcpy(f, &m, 2); memcpy(f + 2, &d, 2); memcpy(f + 4, &s, 4); f[8] = 1; f[9] = 0x80; memcpy(f + 10, &l, 2);
    memcpy(f + HDR, pl, strlen(pl));
    return strlen(pl);
}
static void hex(const char *t, const uint8_t *p, size_t n) {
    printf("%-8s", t); for (size_t i = 0; i < n; i++) printf("%02x", p[i]); printf("\n");
}

int main(void) {
    uint8_t key[32], guess[32], f[128], g[128];
    RAND_bytes(key, 32); RAND_bytes(guess, 32);
    size_t len = mkframe(f, 7, 1001, "temp=25.01");
    hex("header", f, HDR); hex("ban ro", f + HDR, len);
    frame_seal(key, f, len);
    size_t n = HDR + len + TAG;
    hex("ban ma", f + HDR, len); hex("tag", f + HDR + len, TAG);

    const char *name[] = { "1. frame dung, khoa dung", "2. sua 1 bit trong ban ma",
                           "3. doi dev 7 -> 8 trong header (AAD)", "4. sua 1 bit trong tag",
                           "5. ke tan cong dung khoa doan", "6. cat bot 1 byte cuoi" };
    for (int i = 0; i < 6; i++) {
        memcpy(g, f, n);
        const uint8_t *k = key; size_t m = n;
        if (i == 1) g[HDR + 3] ^= 0x01;
        if (i == 2) g[3] = 8;
        if (i == 3) g[HDR + len] ^= 0x80;
        if (i == 4) k = guess;
        if (i == 5) m = n - 1;
        int r = frame_open(k, g, m);
        if (r >= 0) printf("%-38s CHAP NHAN \"%.*s\"\n", name[i], r, (char *)g + HDR);
        else        printf("%-38s TU CHOI\n", name[i]);
    }
    uint8_t s[18] = { 0x7e, 0x1d, 0, 7, 0, 0, 0, 1, 1, 0, 0, 6, 0x27, 0x06, 0, 0x0f, 0x42, 0x3f };
    printf("%-38s %s\n", "7. frame gia khong tag (kieu spoof.py)", frame_open(key, s, sizeof s) >= 0 ? "CHAP NHAN" : "TU CHOI");
    memcpy(g, f, n);                                   // 8. gửi lại nguyên frame đã bắt được
    int r = frame_open(key, g, n);
    printf("%-38s %s \"%.*s\"\n", "8. phat lai dung frame da bat duoc", r >= 0 ? "CHAP NHAN" : "TU CHOI", r > 0 ? r : 0, (char *)g + HDR);
    return 0;
}
