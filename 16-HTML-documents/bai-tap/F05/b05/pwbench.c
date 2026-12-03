/* Lab 5.1: lưu mật khẩu. Đo số lần "đoán" mỗi giây của kẻ có bản sao DB, với 4 cách lưu.
 * Build: gcc -O2 -Wall -o pwbench pwbench.c -lcrypto -largon2 -lcrypt
 * Chạy:  ./pwbench
 */
#include <argon2.h>
#include <crypt.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }

static void hex(const unsigned char *b, int n, char *out) { for (int i = 0; i < n; i++) sprintf(out + 2 * i, "%02x", b[i]); }

static void sha256(const char *salt, const char *pw, unsigned char out[32])
{
    EVP_MD_CTX *c = EVP_MD_CTX_new();
    EVP_DigestInit_ex(c, EVP_sha256(), NULL);
    EVP_DigestUpdate(c, salt, strlen(salt));
    EVP_DigestUpdate(c, pw, strlen(pw));
    EVP_DigestFinal_ex(c, out, NULL);
    EVP_MD_CTX_free(c);
}

int main(void)
{
    const char *users[][2] = {{"an", "gw@2024"}, {"binh", "gw@2024"}, {"chi", "Tr0ub4dor&3"}};
    unsigned char h[32], salt[16]; char hx[65], enc[256];

    puts("=== sai: sha256(mật khẩu), không salt");
    for (int i = 0; i < 3; i++) { sha256("", users[i][1], h); hex(h, 8, hx); printf("  %-5s %s...\n", users[i][0], hx); }
    puts("=== đúng: argon2id, salt ngẫu nhiên 16 byte mỗi user (t=3, m=64 MiB, p=1)");
    for (int i = 0; i < 3; i++) {
        RAND_bytes(salt, sizeof salt);
        argon2id_hash_encoded(3, 1 << 16, 1, users[i][1], strlen(users[i][1]), salt, sizeof salt, 32, enc, sizeof enc);
        printf("  %-5s %.60s...\n", users[i][0], enc);
    }
    printf("  kiểm đúng: %s, kiểm sai: %s\n",
           argon2id_verify(enc, "Tr0ub4dor&3", 11) == ARGON2_OK ? "OK" : "SAI",
           argon2id_verify(enc, "Tr0ub4dor&4", 11) == ARGON2_OK ? "OK" : "SAI");

    puts("=== tốc độ đoán trên MỘT nhân của máy lab (kẻ tấn công có GPU: nhân thêm hàng nghìn lần cho sha256)");
    char guess[32]; double t0, dt; int n;
    t0 = now(); for (n = 0; (dt = now() - t0) < 1.0; n++) { snprintf(guess, sizeof guess, "pw%d", n); sha256("", guess, h); }
    double r1 = n / dt;
    printf("  sha256 không salt   : %10.0f lần/s\n", r1);
    t0 = now(); for (n = 0; (dt = now() - t0) < 1.0; n++) { snprintf(guess, sizeof guess, "pw%d", n); sha256("e1c4b0a7d2f9", guess, h); }
    printf("  sha256 có salt      : %10.0f lần/s  (cùng tốc độ, nhưng phải đoán riêng từng user)\n", n / dt);
    struct crypt_data cd; memset(&cd, 0, sizeof cd);
    const char *setting = crypt_gensalt("$y$", 0, NULL, 0);   /* yescrypt: mặc định của /etc/shadow trên Ubuntu */
    t0 = now(); for (n = 0; (dt = now() - t0) < 2.0; n++) crypt_r("gw@2024", setting, &cd);
    double r3 = n / dt;
    printf("  yescrypt (shadow)   : %10.1f lần/s\n", r3);
    t0 = now(); for (n = 0; (dt = now() - t0) < 2.0; n++)
        argon2id_hash_raw(3, 1 << 16, 1, "gw@2024", 7, salt, sizeof salt, h, 32);
    double r4 = n / dt;
    printf("  argon2id 64 MiB     : %10.1f lần/s\n", r4);
    puts("=== thử 10 triệu mật khẩu phổ biến cho MỘT user");
    printf("  sha256: %.1f s   yescrypt: %.1f ngày   argon2id: %.1f ngày\n", 1e7 / r1, 1e7 / r3 / 86400, 1e7 / r4 / 86400);
    return 0;
}
