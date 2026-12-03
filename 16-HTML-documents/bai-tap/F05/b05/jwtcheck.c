/* Lab 5.3: kiểm JWT (ES256) trong C bằng OpenSSL + cJSON, bản chặt và bản "ngây thơ" để so.
 * Build: gcc -O2 -Wall -o jwtcheck jwtcheck.c -lcrypto -lcjson
 * Chạy:  ./jwtcheck [-n] auth.pub token...      (-n: bản ngây thơ, tin "alg" trong header, không kiểm claim)
 * Bản chặt: alg cố định ES256 (cấu hình, không lấy từ token); kiểm chữ ký TRƯỚC khi đọc payload;
 *           exp bắt buộc và chưa qua, nbf, iss = auth.lab, aud chứa "gw"; token <= 4 KiB.
 */
#include <cjson/cJSON.h>
#include <openssl/crypto.h>
#include <openssl/ec.h>
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/pem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define LEEWAY 30                                    /* giây lệch đồng hồ chấp nhận được */

static int b64url_dec(const char *in, size_t n, unsigned char *out, size_t cap)
{
    if (n > 4096 || cap < n) return -1;
    char t[4100]; size_t m = 0;
    for (size_t i = 0; i < n; i++) {
        char c = in[i];
        if (c == '-') c = '+'; else if (c == '_') c = '/';
        else if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) return -1;
        t[m++] = c;
    }
    int pad = (4 - m % 4) % 4;
    if (pad == 3) return -1;
    for (int i = 0; i < pad; i++) t[m++] = '=';
    int r = EVP_DecodeBlock(out, (unsigned char *)t, m);
    return r < 0 ? -1 : r - pad;
}

static cJSON *dec_json(const char *p, size_t n)
{
    unsigned char b[4096]; int len = b64url_dec(p, n, b, sizeof b - 1);
    if (len < 0) return NULL;
    b[len] = 0;
    return cJSON_ParseWithLength((char *)b, len);
}

static int es256_verify(EVP_PKEY *pub, const char *si, size_t silen, const unsigned char sig[64])
{
    ECDSA_SIG *s = ECDSA_SIG_new();                  /* JWS ES256 = r||s thô; OpenSSL cần DER */
    ECDSA_SIG_set0(s, BN_bin2bn(sig, 32, NULL), BN_bin2bn(sig + 32, 32, NULL));
    unsigned char *der = NULL; int dl = i2d_ECDSA_SIG(s, &der);
    EVP_MD_CTX *c = EVP_MD_CTX_new();
    int ok = EVP_DigestVerifyInit(c, NULL, EVP_sha256(), NULL, pub) == 1 &&
             EVP_DigestVerify(c, der, dl, (const unsigned char *)si, silen) == 1;
    EVP_MD_CTX_free(c); OPENSSL_free(der); ECDSA_SIG_free(s);
    return ok;
}

static const char *check(const char *tok, EVP_PKEY *pub, const char *pubpem, int naive, char *who, size_t wn)
{
    size_t n = strlen(tok);
    if (n > 4096) return "token quá dài";
    const char *d1 = strchr(tok, '.'), *d2 = d1 ? strchr(d1 + 1, '.') : NULL;
    if (!d1 || !d2 || strchr(d2 + 1, '.')) return "không đủ 3 phần";
    size_t silen = d2 - tok;
    unsigned char sig[512]; int sl = b64url_dec(d2 + 1, strlen(d2 + 1), sig, sizeof sig);
    if (sl < 0) return "chữ ký không phải base64url";

    cJSON *h = dec_json(tok, d1 - tok);
    const cJSON *alg = cJSON_GetObjectItemCaseSensitive(h, "alg");
    if (!cJSON_IsString(alg)) { cJSON_Delete(h); return "header hỏng"; }
    int sig_ok = 0;
    if (!naive) {
        if (strcmp(alg->valuestring, "ES256")) { cJSON_Delete(h); return "alg không phải ES256"; }  /* danh sách trắng */
        if (cJSON_GetObjectItemCaseSensitive(h, "crit")) { cJSON_Delete(h); return "có crit không hỗ trợ"; }
        sig_ok = sl == 64 && es256_verify(pub, tok, silen, sig);
    } else {                                          /* LỖI CỐ Ý: làm theo token bảo */
        if (!strcmp(alg->valuestring, "none")) sig_ok = 1;
        else if (!strcmp(alg->valuestring, "HS256")) {
            unsigned char m[32]; unsigned int ml = 32;
            HMAC(EVP_sha256(), pubpem, strlen(pubpem), (const unsigned char *)tok, silen, m, &ml);
            sig_ok = sl == 32 && CRYPTO_memcmp(m, sig, 32) == 0;
        } else if (!strcmp(alg->valuestring, "ES256")) sig_ok = sl == 64 && es256_verify(pub, tok, silen, sig);
    }
    cJSON_Delete(h);
    if (!sig_ok) return "chữ ký sai";

    cJSON *p = dec_json(d1 + 1, d2 - d1 - 1);       /* chỉ đọc payload SAU khi chữ ký đúng */
    if (!p) return "payload hỏng";
    const cJSON *sub = cJSON_GetObjectItemCaseSensitive(p, "sub"), *role = cJSON_GetObjectItemCaseSensitive(p, "role");
    snprintf(who, wn, "%s role=%s", cJSON_IsString(sub) ? sub->valuestring : "?", cJSON_IsString(role) ? role->valuestring : "?");
    const char *err = NULL;
    if (!naive) {
        time_t now = time(NULL);
        const cJSON *exp = cJSON_GetObjectItemCaseSensitive(p, "exp"), *nbf = cJSON_GetObjectItemCaseSensitive(p, "nbf");
        const cJSON *iss = cJSON_GetObjectItemCaseSensitive(p, "iss"), *aud = cJSON_GetObjectItemCaseSensitive(p, "aud");
        int aud_ok = cJSON_IsString(aud) && !strcmp(aud->valuestring, "gw");
        if (cJSON_IsArray(aud)) { const cJSON *a; cJSON_ArrayForEach(a, aud) if (cJSON_IsString(a) && !strcmp(a->valuestring, "gw")) aud_ok = 1; }
        if (!cJSON_IsNumber(exp)) err = "thiếu exp";
        else if (exp->valuedouble < now - LEEWAY) err = "hết hạn";
        else if (cJSON_IsNumber(nbf) && nbf->valuedouble > now + LEEWAY) err = "chưa hiệu lực";
        else if (!cJSON_IsString(iss) || strcmp(iss->valuestring, "auth.lab")) err = "sai iss";
        else if (!aud_ok) err = "sai aud";
    }
    cJSON_Delete(p);
    return err;
}

int main(int argc, char **argv)
{
    int naive = argc > 1 && !strcmp(argv[1], "-n"), a = 1 + naive;
    if (argc < a + 2) { fprintf(stderr, "dùng: %s [-n] auth.pub token-file...\n", argv[0]); return 2; }
    FILE *f = fopen(argv[a], "r");
    char pem[1024] = ""; size_t pl = f ? fread(pem, 1, sizeof pem - 1, f) : 0; pem[pl] = 0;
    if (f) fclose(f);
    BIO *bio = BIO_new_mem_buf(pem, -1);
    EVP_PKEY *pub = PEM_read_bio_PUBKEY(bio, NULL, NULL, NULL); BIO_free(bio);
    if (!pub) { fprintf(stderr, "không đọc được khoá công khai\n"); return 1; }
    for (int i = a + 1; i < argc; i++) {
        char tok[8192] = "", who[128] = "";
        FILE *t = fopen(argv[i], "r");
        if (!t) continue;
        size_t tl = fread(tok, 1, sizeof tok - 1, t); fclose(t);
        tok[tl] = 0; tok[strcspn(tok, "\r\n")] = 0;
        const char *e = check(tok, pub, pem, naive, who, sizeof who);
        const char *base = strrchr(argv[i], '/') ? strrchr(argv[i], '/') + 1 : argv[i];
        printf("%-16s %s\n", base, e ? e : who);
    }
    EVP_PKEY_free(pub);
    return 0;
}
